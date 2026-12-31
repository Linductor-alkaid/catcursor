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
#include <utility>

namespace desktop {
using std::string;
static GtkWidget *layer;
static Display *display;
static Window root;
static int xi, fixes, hotkey, x, y, scale;
static bool wayland, enabled, ctrl, busy, arrow = true, leftDown, onDesktop;
static Window lastWindow = ~0UL;
static Input *input;
static void (*toggle)();
static std::vector<int> yarn;
static std::vector<GdkRectangle> work, shellWork;
static guint shellSource;
static int shellWidth, shellHeight;
static bool pendingPlace, pendingFlash;
static std::atomic<gint64> lease{0};
static std::thread guard;

// The X server undoes HideCursor on disconnect (even after SIGKILL). A separate
// connection also lets us restore it if the desktop client stalls.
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
    if (enabled && busy != next) {
        input->engine.busy(next);
        input->dirty = true;
    }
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

void updateShape() {
    const auto &scene = input->engine.scene;
    static unsigned revision;
    if (!input->placed || !input->engine.settings.yarn) {
        if (!yarn.empty()) {
            yarn.clear();
            applyShape();
        }
        return;
    }
    if (!yarn.empty() && revision == scene.ballRevision) return;
    revision = scene.ballRevision;
    // Reuse both buffers. Flash and lift can change the pixels without moving
    // the hit region, in which case GTK need not submit a new input shape.
    static std::vector<int> next;
    next = {int(scene.ball.x), int(scene.ball.y), int(scene.radius)};
    for (auto p : scene.tail) {
        next.push_back(int(p.x));
        next.push_back(int(p.y));
    }
    if (next == yarn) return;
    yarn.swap(next);
    applyShape();
}

void resize() {
    auto *gdk = gtk_widget_get_display(layer);
    scale = gtk_widget_get_scale_factor(layer);
    std::vector<cat::Area> areas;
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
        areas.push_back({float(r.x), float(r.y), float(r.x + r.width), float(r.y + r.height)});
    }
    if (work.empty()) return;
    if (wayland) {
        gtk_widget_set_size_request(layer, width, height);
    } else {
        gtk_window_move(GTK_WINDOW(layer), 0, 0);
        gtk_window_resize(GTK_WINDOW(layer), width, height);
    }
    // Only the ball is confined to work areas. The pet can follow into panels.
    input->engine.bounds(std::move(areas), scale, {0, 0, float(width * scale), float(height * scale)});
    input->dirty = true;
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
    input->engine.recall({float(r.x + r.width * (flash ? 50 : 70) / 100),
                          float(r.y + r.height * (flash ? 50 : 72) / 100)}, flash);
    input->placed = input->dirty = true;
}

static cat::Point pointer() { return {float(x), float(y)}; }

static void moved() {
    input->engine.move(pointer());
    input->dirty = true;
}

static void cancel() {
    // A press can still be inside the controller's grip delay when we pause.
    if (leftDown || input->engine.scene.dragging) {
        input->engine.button(input->engine.scene.pointer, 0, false);
        leftDown = false;
        input->dirty = true;
    }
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
    if (force || oldX != x || oldY != y) moved();
    return true;
}

static void click(int button, bool down) {
    if (!wayland && !sample()) return;
    if (button >= 1 && button <= 3) {
        if (button == 1) leftDown = down;
        input->engine.button(pointer(), button - 1, down, ctrl);
        input->dirty = true;
    } else if (!ctrl && down && button >= 4 && button <= 7) {
        input->engine.wheel(button % 2 ? 100 : -100);
        input->dirty = true;
    }
}

// Only the Shell-launched child receives this pipe. Parse numeric fields here;
// never forward an arbitrary line to the input handler.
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
        if (enabled) moved();
    } else if (enabled && verb == "button" && fields >> a >> b && a >= 1 && a <= 3) {
        click(a, b);
    } else if (enabled && verb == "wheel" && !ctrl && fields >> a >> b) {
        input->engine.wheel(b ? b : a);
        input->dirty = true;
    } else if (verb == "cancel") {
        cancel();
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
        cancel();
        if (active) input->engine.busy(busy);
    }
    if (!active) {
        lease = 0;
        if (changed) applyShape();
        return;
    }
    if (wayland && changed) applyShape();
    if (!wayland && !sample(changed)) {
        lease = 0;
        return;
    }
    bool dot = mode == 2 || (mode == 1 && (onDesktop || leftDown));
    if (dot != input->aim) input->dirty = true;
    input->aim = dot;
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

bool start(GtkWidget *window, Input &state, void (*pause)()) {
    layer = window;
    input = &state;
    toggle = pause;
    auto *gdk = gtk_widget_get_display(layer);
    wayland = GDK_IS_WAYLAND_DISPLAY(gdk);
    if (wayland) {
        auto *channel = g_io_channel_unix_new(STDIN_FILENO);
        g_io_channel_set_flags(channel, G_IO_FLAG_NONBLOCK, nullptr);
        shellSource = g_io_add_watch(channel, GIOCondition(G_IO_IN | G_IO_HUP | G_IO_ERR), shellInput, nullptr);
        g_io_channel_unref(channel);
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
