#include "desktop.h"
#include <gdk/gdkx.h>
#include <gdk/gdkwayland.h>
#include <unistd.h>
#include <X11/Xatom.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/Xfixes.h>
#include <atomic>
#include <cmath>
#include <sstream>
#include <thread>

namespace desktop {
static GtkWidget *layer;
static Display *display;
static Window root;
static int xi, fixes, hotkey, buttons, x, y, scale;
static bool wayland, enabled, ctrl, busy, arrow = true, aim, onDesktop;
static Window lastWindow = ~0UL;
static Send send;
static void (*toggle)();
static std::vector<int> yarn;
static std::vector<GdkRectangle> work, shellWork;
static guint shellSource;
static int shellWidth, shellHeight;
static bool pendingPlace, pendingFlash;
static std::atomic<gint64> lease{0};
static std::thread guard;

// The X server undoes HideCursor on disconnect (even after SIGKILL). A separate
// connection also lets us restore it if either GTK or the web process stalls.
static void watchCursor() {
    Display *d = XOpenDisplay(nullptr);
    if (!d) return;
    bool hidden = false;
    while (lease >= 0) {
        bool hide = lease > g_get_monotonic_time();
        if (hide != hidden) {
            if (hide)
                XFixesHideCursor(d, DefaultRootWindow(d));
            else
                XFixesShowCursor(d, DefaultRootWindow(d));
            XFlush(d);
            hidden = hide;
        }
        g_usleep(30000);
    }
    XCloseDisplay(d);
}

static void cursor() {
    auto *image = XFixesGetCursorImage(display);
    if (!image) return;
    string name = image->name ? image->name : "";
    // Preserve centered hotspots (text, crosshair, resize) on unnamed cursors.
    arrow = name == "left_ptr" || name == "default" || name == "arrow" ||
            (name.empty() && image->xhot <= 2 && image->yhot <= 2);
    XFree(image);
    bool next = name == "watch" || name == "wait" || name == "progress" || name == "left_ptr_watch";
    if (enabled && busy != next) send(next ? "busy 1" : "busy 0");
    busy = next;
}

// Only the ball and samples of the thread receive clicks. An empty input
// shape, unlike a null shape, passes through the whole window.
static void applyShape() {
    cairo_region_t *region = cairo_region_create();
    if (enabled && !ctrl && yarn.size() >= 3) {
        auto circle = [&](int cx, int cy, int radius) {
            int r = std::max(1, radius / scale);
            for (int j = -r; j <= r; ++j) {
                int w = std::sqrt(r * r - j * j);
                cairo_rectangle_int_t row{cx / scale - w, cy / scale + j, 2 * w + 1, 1};
                cairo_region_union_rectangle(region, &row);
            }
        };
        circle(yarn[0], yarn[1], yarn[2]);
        for (size_t i = 3; i + 1 < yarn.size(); i += 2)
            circle(yarn[i], yarn[i + 1], std::max(4, yarn[2] / 3));
    }
    gtk_widget_input_shape_combine_region(layer, region);
    cairo_region_destroy(region);
}

void shape(const std::vector<int> &ball) {
    yarn = ball;
    applyShape();
}

void resize() {
    auto *gdk = gtk_widget_get_display(layer);
    scale = gtk_widget_get_scale_factor(layer);
    std::ostringstream areas;
    areas << "areas";
    work.clear();
    int width = shellWidth, height = shellHeight;
    auto monitors = shellWork;
    if (monitors.empty()) {
        for (int i = 0; i < gdk_display_get_n_monitors(gdk); ++i) {
            auto *monitor = gdk_display_get_monitor(gdk, i);
            GdkRectangle r;
            gdk_monitor_get_geometry(monitor, &r);
            width = std::max(width, r.x + r.width);
            height = std::max(height, r.y + r.height);
            gdk_monitor_get_workarea(monitor, &r);
            monitors.push_back(r);
        }
    }
    for (auto r : monitors) {
        r.x *= scale;
        r.y *= scale;
        r.width *= scale;
        r.height *= scale;
        work.push_back(r);
        areas << ' ' << r.x << ' ' << r.y << ' ' << r.x + r.width << ' ' << r.y + r.height;
    }
    if (work.empty()) return;
    if (wayland) {
        gtk_widget_set_size_request(layer, width, height);
    } else {
        gtk_window_move(GTK_WINDOW(layer), 0, 0);
        gtk_window_resize(GTK_WINDOW(layer), width, height);
    }
    send(areas.str());
    applyShape();
}

void place(bool flash) {
    if (work.empty()) return;
    // Shell stops sampling during pause. Wait for the first fresh position
    // instead of recalling to a stale monitor (also applies at startup).
    if (wayland && !enabled) {
        pendingPlace = true;
        pendingFlash = flash;
        return;
    }
    Window a, b;
    int u, v;
    unsigned state;
    int px = x, py = y;
    if (!wayland) XQueryPointer(display, root, &a, &b, &px, &py, &u, &v, &state);
    auto r = work.front();
    for (auto area : work)
        if (px >= area.x && px < area.x + area.width && py >= area.y && py < area.y + area.height) r = area;
    shape({});
    send("yarn 1 reset " + to_string(r.x + r.width * (flash ? 50 : 70) / 100) + " " +
         to_string(r.y + r.height * (flash ? 50 : 72) / 100) + (flash ? " 1" : " 0"));
}

static void pointer(const char *kind, int button) {
    send(string(kind) + " " + to_string(x) + " " + to_string(y) + " " + to_string(button) + " " +
         to_string(buttons) + (ctrl ? " 1" : " 0"));
}

static bool desktopWindow(Window id) {
    if (!id || id == root) return true;
    auto *gdk = gtk_widget_get_display(layer);
    gdk_x11_display_error_trap_push(gdk);
    Atom type;
    int format;
    unsigned long count, left;
    unsigned char *data = nullptr;
    XGetWindowProperty(display, id, XInternAtom(display, "_NET_WM_WINDOW_TYPE", False), 0, 1, False, XA_ATOM,
                       &type, &format, &count, &left, &data);
    bool desktop =
        data && count && type == XA_ATOM && format == 32 &&
        *reinterpret_cast<Atom *>(data) == XInternAtom(display, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    if (data) XFree(data);
    gdk_x11_display_error_trap_pop_ignored(gdk);
    return desktop;
}

// XI raw buttons have no screen coordinates. Read the current position and
// modifiers at each edge, even if a move and click fit inside one timer tick.
static bool sample(bool force = false) {
    Window dummy, window;
    int localX, localY, oldX = x, oldY = y;
    unsigned mask;
    if (!XQueryPointer(display, root, &dummy, &window, &x, &y, &localX, &localY, &mask)) {
        return false;
    }
    if (window != lastWindow) {
        lastWindow = window;
        onDesktop = desktopWindow(window);
    }
    bool control = mask & ControlMask;
    if (control != ctrl || force) {
        ctrl = control;
        applyShape();
    }
    if (force || oldX != x || oldY != y) pointer("move", -1);
    return true;
}

static void click(int button, bool down) {
    if (!wayland && !sample()) return;
    if (button >= 1 && button <= 3) {
        const int bits[] = {0, 1, 4, 2};
        if (down)
            buttons |= bits[button];
        else
            buttons &= ~bits[button];
        pointer(down ? "down" : "up", button - 1);
    } else if (!ctrl && down && button >= 4 && button <= 7) {
        const char *wheel[] = {"0 -100", "0 100", "-100 0", "100 0"};
        send(string("wheel ") + wheel[button - 4]);
    }
}

// Only the Shell-launched child receives this pipe. Parse numeric fields here;
// never pass an arbitrary input line to the WebKit JavaScript bridge.
static void shellEvent(const char *line) {
    std::istringstream fields(line);
    string verb;
    fields >> verb;
    int a, b, control;
    if (verb == "layout" && fields >> a >> b && a > 0 && b > 0) {
        shellWidth = a;
        shellHeight = b;
        shellWork.clear();
        GdkRectangle r;
        while (fields >> r.x >> r.y >> r.width >> r.height)
            shellWork.push_back(r);
        resize();
    } else if (verb == "toggle") {
        toggle();
    } else if (verb == "move" && fields >> a >> b >> control) {
        int desktop;
        if (fields >> desktop) onDesktop = desktop;
        x = a * scale;
        y = b * scale;
        if (ctrl != bool(control)) {
            ctrl = control;
            applyShape();
        }
        if (enabled && pendingPlace) {
            pendingPlace = false;
            place(pendingFlash);
        }
        if (enabled) pointer("move", -1);
    } else if (enabled && verb == "button" && fields >> a >> b && a >= 1 && a <= 3) {
        click(a, b);
    } else if (enabled && verb == "wheel" && !ctrl && fields >> a >> b) {
        send("wheel " + to_string(a) + " " + to_string(b));
    } else if (verb == "cancel") {
        buttons = 0;
        send("cancel 0 0 0 0 0");
    }
}

static gboolean shellInput(GIOChannel *in, GIOCondition, gpointer) {
    for (;;) {
        g_autofree char *line = nullptr;
        auto status = g_io_channel_read_line(in, &line, nullptr, nullptr, nullptr);
        if (status == G_IO_STATUS_AGAIN) return G_SOURCE_CONTINUE;
        if (status != G_IO_STATUS_NORMAL) {
            shellSource = 0;
            g_application_quit(g_application_get_default());
            return G_SOURCE_REMOVE;
        }
        shellEvent(line);
    }
}

void tick(bool active, int mode) {
    if (wayland) {
        static int last = -2;
        static gint64 next;
        auto now = g_get_monotonic_time();
        int state = active ? mode : -1;
        if (last != state || now >= next) {
            g_print("mode %d\n", state);
            fflush(stdout);
            last = state;
            next = now + 300000;
        }
    }
    bool changed = active != enabled;
    enabled = active;
    if (changed) {
        buttons = 0;
        send("cancel 0 0 0 0 0");
        if (active) send(busy ? "busy 1" : "busy 0");
    }
    if (!active) {
        lease = 0;
        if (changed) applyShape();
        return;
    }
    if (wayland && changed) {
        applyShape();
        pointer("move", -1);
    }
    if (!wayland && !sample(changed)) {
        lease = 0;
        return;
    }
    bool dot = mode == 2 || (mode == 1 && (onDesktop || (buttons & 1)));
    if (dot != aim) send(dot ? "aim 1" : "aim 0");
    aim = dot;
    lease = mode && arrow ? g_get_monotonic_time() + 1000000 : 0;
}

// GDK already owns and dispatches the X event queue; observe its raw events
// without draining GTK's events or grabbing normal applications' mouse input.
static GdkFilterReturn filter(GdkXEvent *raw, GdkEvent *, gpointer) {
    auto &e = *static_cast<XEvent *>(raw);
    if (e.type == GenericEvent && e.xcookie.extension == xi && e.xcookie.data &&
        (e.xcookie.evtype == XI_RawButtonPress || e.xcookie.evtype == XI_RawButtonRelease)) {
        if (enabled)
            click(static_cast<XIRawEvent *>(e.xcookie.data)->detail, e.xcookie.evtype == XI_RawButtonPress);
    } else if (e.type == fixes + XFixesCursorNotify)
        cursor();
    else if (e.type == KeyPress && int(e.xkey.keycode) == hotkey &&
             (e.xkey.state & (ShiftMask | ControlMask)) == (ShiftMask | ControlMask)) {
        toggle();
        return GDK_FILTER_REMOVE;
    }
    return GDK_FILTER_CONTINUE;
}

bool start(GtkWidget *window, Send output, void (*pause)()) {
    layer = window;
    send = output;
    toggle = pause;
    auto *gdk = gtk_widget_get_display(layer);
    wayland = GDK_IS_WAYLAND_DISPLAY(gdk);
    if (wayland) {
        auto *input = g_io_channel_unix_new(STDIN_FILENO);
        g_io_channel_set_flags(input, G_IO_FLAG_NONBLOCK, nullptr);
        shellSource = g_io_add_watch(input, GIOCondition(G_IO_IN | G_IO_HUP | G_IO_ERR), shellInput, nullptr);
        g_io_channel_unref(input);
        g_signal_connect(layer, "notify::scale-factor",
                         G_CALLBACK(+[](GtkWidget *, GParamSpec *, gpointer) { resize(); }), nullptr);
        resize();
        return true;
    }
    display = GDK_DISPLAY_XDISPLAY(gdk);
    root = DefaultRootWindow(display);
    resize();
    // Controller tests drive the renderer directly; don't grab the user's hotkey.
    if (!toggle) return true;
    int event, error;
    if (!XQueryExtension(display, "XInputExtension", &xi, &event, &error) ||
        !XFixesQueryExtension(display, &fixes, &error))
        return false;
    unsigned char bits[XIMaskLen(XI_RawButtonRelease)] = {};
    XISetMask(bits, XI_RawButtonPress);
    XISetMask(bits, XI_RawButtonRelease);
    XIEventMask mask{XIAllMasterDevices, sizeof(bits), bits};
    XISelectEvents(display, root, &mask, 1);
    XFixesSelectCursorInput(display, root, XFixesDisplayCursorNotifyMask);
    cursor();
    hotkey = XKeysymToKeycode(display, XK_F8);
    gdk_x11_display_error_trap_push(gdk);
    for (int locks : {0, LockMask, Mod2Mask, LockMask | Mod2Mask})
        XGrabKey(display, hotkey, ControlMask | ShiftMask | locks, root, False, GrabModeAsync, GrabModeAsync);
    if (gdk_x11_display_error_trap_pop(gdk)) g_warning("Ctrl+Shift+F8 unavailable; use --toggle");
    gdk_window_add_filter(nullptr, filter, nullptr);
    g_signal_connect(gtk_widget_get_screen(layer), "monitors-changed",
                     G_CALLBACK(+[](GdkScreen *, gpointer) { resize(); }), nullptr);
    g_signal_connect(layer, "notify::scale-factor",
                     G_CALLBACK(+[](GtkWidget *, GParamSpec *, gpointer) { resize(); }), nullptr);
    guard = std::thread(watchCursor);
    return true;
}

void stop() {
    if (shellSource) g_source_remove(shellSource);
    lease = -1;
    if (guard.joinable()) {
        guard.join();
        gdk_window_remove_filter(nullptr, filter, nullptr);
    }
    stopVolume();
}
} // namespace desktop
