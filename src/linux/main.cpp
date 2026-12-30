#include "desktop.h"
#include "engine.h"
#include <cmath>
#include <sys/socket.h>
#include <unistd.h>
#include <libayatana-appindicator/app-indicator.h>
#include <glib-unix.h>
#include <X11/Xlib.h>
#include <gdk/gdkx.h>
#include <gdk/gdkwayland.h>
#include <algorithm>
#include <filesystem>

#include <sstream>

namespace fs = std::filesystem;
namespace {
const fs::path root = fs::read_symlink("/proc/self/exe").parent_path();
constexpr char desktopId[] = "io.github.catcursor.Desktop";
bool gnome;
GtkApplication *app;
GtkWidget *layer;
AppIndicator *tray;
guint trayWatch;
cat::Engine engine;
cat::Renderer renderer;
auto& prefs=engine.settings;
auto& scene=engine.scene;
bool paused, active, shown, testing, aim, placed, needsUpdate=true, initialized;
int failure;
GSubprocess* preview;
int studioFd=-1;
guint studioWatch;
bool studioActive;
gint64 nextFrame, previousTime;
std::vector<int> shape;

void fail(const string &reason) {
    g_printerr("Cat Cursor: %s\n", reason.c_str());
    failure=1;
    g_application_quit(G_APPLICATION(app));
}
void updateMenu();
void save() {
    if (!testing) prefs.save();
    needsUpdate=true;
}
bool contains(const std::vector<string> &values, const string &s) {
    return std::find(values.begin(),values.end(),s)!=values.end();
}

// The X11 and Shell adapters provide physical coordinates in the same space
// as the shared native engine. Only GTK damage rectangles are logical pixels.
void input(const string& cmd) {
    std::istringstream fields(cmd);
    string op;
    fields>>op;
    int a,b,button,buttons,ctrl;
    needsUpdate=true;
    if(op=="areas") {
        std::vector<cat::Area> regions;
        cat::Area area;
        while(fields>>area.left>>area.top>>area.right>>area.bottom)
            regions.push_back(area);
        engine.bounds(std::move(regions),gtk_widget_get_scale_factor(layer));
    } else if(op=="yarn") {
        string reset;
        if((fields>>a>>reset>>b>>button>>ctrl) && reset=="reset") {
            // desktop::place cleared the actual input region, even on a repeat recall.
            shape.clear();
            engine.recall({float(b),float(button)},ctrl);
            placed=true;
        }
    } else if(op=="cancel") {
        if(scene.dragging) engine.button(scene.pointer,0,false);
    } else if((op=="move" || op=="down" || op=="up") && fields>>a>>b>>button>>buttons>>ctrl) {
        cat::Point p{float(a),float(b)};
        if(!initialized) { engine.reset(p); initialized=true; }
        if(op=="move") engine.move(p);
        else engine.button(p,button,op=="down",ctrl);
    } else if(op=="wheel" && fields>>a>>b) engine.wheel(float(b?b:a));
    else if(op=="volume" && fields>>a) engine.volume(a);
    else if(op=="busy" && fields>>a) engine.busy(a);
    else if(op=="aim" && fields>>a) aim=a;
}

struct LayerImage {
    const cat::Bitmap* image=nullptr;
    unsigned revision=0;
    int x=0,y=0,w=0,h=0;
    void damage() const {
        if (!w) return;
        int k=gtk_widget_get_scale_factor(layer);
        gtk_widget_queue_draw_area(layer,x/k-2,y/k-2,w/k+5,h/k+5);
    }
    void update(const cat::Bitmap* next,cat::Point position) {
        int left=next?int(std::round(position.x))+next->x:0;
        int top=next?int(std::round(position.y))+next->y:0;
        if(image==next && x==left && y==top && (!next || revision==next->revision)) return;
        damage();
        image=next; x=left; y=top;
        w=next?next->width:0; h=next?next->height:0;
        revision=next?next->revision:0;
        damage();
    }
    void paint(cairo_t* cr) const {
        if(!image || !w) return;
        auto* surface=cairo_image_surface_create_for_data(
            const_cast<unsigned char*>(image->pixels.data()),CAIRO_FORMAT_ARGB32,w,h,4*w);
        cairo_set_source_surface(cr,surface,x,y);
        cairo_paint(cr);
        cairo_set_source_rgba(cr,0,0,0,0);
        cairo_surface_destroy(surface);
    }
};
LayerImage petImage,yarnImage;
cat::Point dot;
bool showDot;
gboolean paint(GtkWidget* widget,cairo_t* cr,gpointer) {
    cairo_save(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
    double scale=gtk_widget_get_scale_factor(widget);
    cairo_scale(cr,1/scale,1/scale);
    if(scene.ballBehind) yarnImage.paint(cr);
    petImage.paint(cr);
    if(!scene.ballBehind) yarnImage.paint(cr);
    if(showDot) {
        cairo_arc(cr,dot.x,dot.y,3*scale,0,2*G_PI);
        cairo_set_source_rgb(cr,.08,.08,.08);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr,1.4*scale);
        cairo_set_source_rgb(cr,1,1,1);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
    return TRUE;
}
void render() {
    auto now=g_get_monotonic_time();
    if (!needsUpdate && now<nextFrame) return;
    needsUpdate=false;
    engine.tick(previousTime ? float(now-previousTime)/1000000 : .016f);
    previousTime=now;
    nextFrame=now+1000*engine.delay();
    try {
        petImage.update(initialized ? &renderer.pet(engine):nullptr,scene.pet);
        yarnImage.update(placed && prefs.yarn ? &renderer.yarn(engine):nullptr,scene.ball);
    } catch(const std::exception& ex) { fail(ex.what()); return; }
    auto mark=[](cat::Point p) {
        int k=gtk_widget_get_scale_factor(layer);
        gtk_widget_queue_draw_area(layer,int(p.x)/k-6,int(p.y)/k-6,13,13);
    };
    if(showDot!=aim || (aim && (dot.x!=scene.pointer.x || dot.y!=scene.pointer.y))) {
        if(showDot) mark(dot);
        dot=scene.pointer;
        if(aim) mark(dot);
        showDot=aim;
    }
    std::vector<int> hit;
    if(placed && prefs.yarn) {
        hit={int(scene.ball.x),int(scene.ball.y),int(scene.radius)};
        for(auto p:scene.tail) { hit.push_back(int(p.x)); hit.push_back(int(p.y)); }
    }
    if(hit!=shape) { desktop::shape(hit); shape=std::move(hit); }
}
void refresh() {
    if(!layer || testing) return;
    bool show=!paused && !studioActive;
    if(show!=shown) {
        shown=show;
        gtk_widget_set_visible(layer,show);
        if(show) {
            previousTime=0;
            desktop::resize();
            needsUpdate=true;
            shape.clear();
        }
    }
    active=shown;
    desktop::tick(active,prefs.cursor);
    if(active) render();
}
void toggle() {
    paused=!paused;
    refresh();
    updateMenu();
}
void recall() {
    // Wayland cannot reliably unminimize a client on a later tray request.
    // Resume the overlay until Studio reports its next focus change.
    studioActive=false;
    paused=false;
    prefs.yarn=true;
    refresh();
    desktop::place(true);
    save(); updateMenu();
}
void syncPreview() {
    bool enabled=prefs.yarn;
    prefs.load();
    if(!enabled && prefs.yarn && layer) desktop::place(false);
    needsUpdate=true;
    updateMenu();
}
void closeChannel() {
    if(studioWatch) g_source_remove(studioWatch);
    studioWatch=0;
    if(studioFd>=0) close(studioFd);
    studioFd=-1;
    studioActive=false;
}
void openView(const string& hash) {
    char page=hash=="#sheet"?'1':hash=="#x-mechanism"?'2':'0';
    if(preview) {
        if(studioFd>=0) send(studioFd,&page,1,MSG_NOSIGNAL);
        return;
    }
    int pair[2];
    if(socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,pair)<0) { fail("Studio channel unavailable"); return; }
    g_autoptr(GSubprocessLauncher) launcher=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_NONE);
    g_subprocess_launcher_unsetenv(launcher,"WAYLAND_SOCKET");
    g_subprocess_launcher_unsetenv(launcher,"CATCURSOR_GNOME");
    g_subprocess_launcher_setenv(launcher,"CATCURSOR_STUDIO_FD","3",TRUE);
    g_subprocess_launcher_take_fd(launcher,pair[1],3);
    g_autoptr(GError) error=nullptr;
    preview=g_subprocess_launcher_spawn(launcher,&error,(root/"CatCursorStudio").c_str(),
        page=='1'?"--sheet":page=='2'?"--bones":"--play",nullptr);
    if(!preview) {
        close(pair[0]);
        if(!layer) fail(error->message);
        else g_printerr("Cat Cursor Studio: %s\n",error->message);
        return;
    }
    studioFd=pair[0];
    studioWatch=g_unix_fd_add(studioFd,GIOCondition(G_IO_IN|G_IO_HUP|G_IO_ERR),
        [](gint fd,GIOCondition,gpointer)->gboolean {
            char message;
            if(recv(fd,&message,1,0)!=1) { studioWatch=0; return G_SOURCE_REMOVE; }
            studioActive=message=='1';
            syncPreview();
            refresh();
            return G_SOURCE_CONTINUE;
        },nullptr);
    g_subprocess_wait_async(preview,nullptr,[](GObject* child,GAsyncResult* result,gpointer) {
        if(!g_subprocess_wait_finish(G_SUBPROCESS(child),result,nullptr) ||
           !g_subprocess_get_successful(G_SUBPROCESS(child))) {
            g_printerr("Cat Cursor Studio exited unsuccessfully. Check OpenGL support.\n");
            if(!layer) failure=1;
        }
        closeChannel();
        g_clear_object(&preview);
        syncPreview();
        if(!layer) g_application_quit(G_APPLICATION(app));
        else refresh();
    },nullptr);
}

struct Item {
    GtkWidget *widget;
    std::function<bool()> checked;
};
std::vector<Item> checks;
bool syncing;
void updateMenu() {
    syncing = true;
    for (const auto &item : checks)
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item.widget), item.checked());
    syncing = false;
}
using Action = std::function<void()>;
GtkWidget *entry(GtkWidget *menu, const string &label, Action action = {},
                 std::function<bool()> checked = {}) {
    GtkWidget *item = checked ? gtk_check_menu_item_new_with_label(label.c_str())
                              : gtk_menu_item_new_with_label(label.c_str());
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    if (checked) checks.push_back({item, checked});
    if (action)
        g_signal_connect_data(
            item, "activate", G_CALLBACK(+[](GtkWidget *, gpointer data) {
                if (syncing) return;
                (*static_cast<Action *>(data))();
                updateMenu();
            }),
            new Action(action), [](gpointer data, GClosure *) { delete static_cast<Action *>(data); },
            GConnectFlags(0));
    return item;
}
GtkWidget *group(GtkWidget *menu, const char *label) {
    auto *sub = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(entry(menu, label)), sub);
    return sub;
}
void makeTray() {
    auto *menu = gtk_menu_new();
    auto *play = entry(menu, "Cat Cursor · 试玩", [] { openView("#play"); });
    auto *pets = group(menu, "切换角色");
    for(int i=0;i<7;++i)
        entry(pets,cat::names[i],[i]{ prefs.coat=i; save(); },[i]{ return prefs.coat==i; });
    auto *scales=group(menu,"宠物大小");
    for(int n:{50,75,100,125,150,200})
        entry(scales,to_string(n)+"%",[n]{ prefs.scale=n; save(); },[n]{ return prefs.scale==n; });
    auto *modes=group(menu,"指针样式");
    const char *labels[]={"系统箭头","仅显示宠物","定位圆点"};
    for(int i:{1,2,0})
        entry(modes,labels[i],[i]{ prefs.cursor=i; save(); },[i]{ return prefs.cursor==i; });
    entry(menu,"音效",[]{ prefs.sound=!prefs.sound; save(); },[]{ return prefs.sound; });
    entry(menu,"毛线球",[]{
        prefs.yarn=!prefs.yarn;
        if(prefs.yarn) desktop::place(false);
        save();
    },[]{ return prefs.yarn; });
    entry(menu,"找回毛线球",recall);
    auto *demos=group(menu,"演示动作");
    for(int i=0;i<11;++i)
        entry(demos,cat::labels[i],[i]{
            if(paused) toggle();
            if(i==4 && !prefs.yarn) {
                prefs.yarn=true;
                desktop::place(false);
                save();
            }
            engine.action(i);
            needsUpdate=true;
        });
    entry(menu, "动作图鉴", [] { openView("#sheet"); });
    entry(menu, "方形视图与骨骼", [] { openView("#x-mechanism"); });
    entry(menu, "支持原版 · 打开官网", [] {
        gtk_show_uri_on_window(nullptr, "https://cat-cursor-xi.vercel.app/", GDK_CURRENT_TIME, nullptr);
    });
    entry(menu, "暂停跟随  Ctrl+Shift+F8", toggle, [] { return paused; });
    entry(menu, "退出并恢复箭头", [] { g_application_quit(G_APPLICATION(app)); });
    updateMenu();
    gtk_widget_show_all(menu);
    tray = app_indicator_new("catcursor", (root / "assets/cat.png").c_str(),
                             APP_INDICATOR_CATEGORY_APPLICATION_STATUS);
    app_indicator_set_title(tray, "Cat Cursor");
    app_indicator_set_menu(tray, GTK_MENU(menu));
    app_indicator_set_secondary_activate_target(tray, play);
    app_indicator_set_status(tray, APP_INDICATOR_STATUS_ACTIVE);
}

void start() {
    layer = gtk_window_new(gnome ? GTK_WINDOW_TOPLEVEL : GTK_WINDOW_POPUP);
    auto *window = GTK_WINDOW(layer);
    gtk_window_set_title(window, "Cat Cursor · Desktop");
    if (gnome) {
        gtk_window_set_resizable(window, FALSE);
        gtk_window_set_focus_on_map(window, FALSE);
        g_signal_connect(layer, "delete-event",
                         G_CALLBACK(+[](GtkWidget *, GdkEvent *, gpointer) -> gboolean {
                             g_application_quit(G_APPLICATION(app));
                             return TRUE;
                         }),
                         nullptr);
    }
    gtk_window_set_accept_focus(window, FALSE);
    gtk_window_set_keep_above(window, TRUE);
    gtk_window_set_skip_taskbar_hint(window, TRUE);
    gtk_window_set_skip_pager_hint(window, TRUE);
    gtk_window_set_decorated(window, FALSE);
    gtk_widget_set_app_paintable(layer, TRUE);
    g_signal_connect(layer,"draw",G_CALLBACK(paint),nullptr);
    gtk_widget_set_visual(layer, gdk_screen_get_rgba_visual(gtk_widget_get_screen(layer)));
    g_signal_connect(layer, "composited-changed", G_CALLBACK(+[](GtkWidget *widget, gpointer) {
                         if (!gdk_screen_is_composited(gtk_widget_get_screen(widget)))
                             fail("X11 compositing stopped; restoring system cursor.");
                     }),
                     nullptr);
    gtk_widget_realize(layer);
    if (!desktop::start(layer, input, testing ? nullptr : toggle)) {
        fail("XInput2 or XFixes unavailable");
        return;
    }
    if(testing) {
        prefs.sound=false;
        initialized=true;
        engine.reset({240,240});
        desktop::place(false);
        gtk_widget_show(layer);
        render();
        g_timeout_add(300,[](gpointer)->gboolean{
            g_application_quit(G_APPLICATION(app));
            return G_SOURCE_REMOVE;
        },nullptr);
        return;
    }
    if(prefs.yarn) desktop::place(false);
    refresh();
    // The indicator library's legacy XEmbed fallback has no Wayland window.
    if (gnome) {
        trayWatch = g_bus_watch_name(
            G_BUS_TYPE_SESSION, "org.kde.StatusNotifierWatcher", G_BUS_NAME_WATCHER_FLAGS_NONE,
            [](GDBusConnection *, const gchar *, const gchar *, gpointer) {
                if (!tray) makeTray();
            },
            nullptr, nullptr, nullptr);
    } else {
        makeTray();
    }
    desktop::watchVolume([](const string &cmd) {
        if (active) input(cmd);
    });
    g_timeout_add(
        16,
        [](gpointer) -> gboolean {
            refresh();
            return G_SOURCE_CONTINUE;
        },
        nullptr);
    g_timeout_add_seconds(
        1,
        [](gpointer) -> gboolean {
            if (shown && !gnome) gdk_window_raise(gtk_widget_get_window(layer));
            return G_SOURCE_CONTINUE;
        },
        nullptr);
}
int command(GApplication *application, GApplicationCommandLine *line, gpointer) {
    int argc;
    g_auto(GStrv) args = g_application_command_line_get_arguments(line, &argc);
    string arg = argc > 1 ? args[1] : "";
    if (arg == "--active") return !layer ? 1 : active ? 0 : 2;
    if (arg == "--exit") {
        if (!layer && !preview) return 1;
        g_application_quit(application);
        return 0;
    }
    if (arg == "--toggle" || arg == "--recall") {
        if (!layer) return 1;
        if (arg == "--toggle")
            toggle();
        else
            recall();
        return 0;
    }
    if (!layer && !preview) {
        g_application_hold(application);
        if (!testing) prefs.load();
        auto *screen = gdk_screen_get_default();
        if (arg != "--play" && arg != "--sheet" && arg != "--bones") {
            if (gnome && GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default())) {
                start();
                return failure;
            }
            if (GDK_IS_X11_DISPLAY(gdk_display_get_default()) &&
                g_strcmp0(g_getenv("XDG_SESSION_TYPE"), "wayland") && gdk_screen_is_composited(screen) &&
                gdk_screen_get_rgba_visual(screen)) {
                start();
                return failure;
            }
            if (testing) {
                fail("Test requires composited X11");
                return 1;
            }
            g_application_command_line_printerr(line, "Desktop mode requires the Cat Cursor GNOME extension "
                                                      "or composited X11. Opening Playground instead.\n");
        }
    }
    openView(arg == "--sheet" ? "#sheet" : arg == "--bones" ? "#x-mechanism" : "#play");
    return 0;
}
gboolean quit(gpointer) {
    g_application_quit(G_APPLICATION(app));
    return G_SOURCE_REMOVE;
}
} // namespace

int main(int argc, char **argv) {
    if (argc > 2 || (argc == 2 && !contains({"--test", "--exit", "--toggle", "--active", "--recall", "--play",
                                             "--sheet", "--bones"},
                                            argv[1]))) {
        g_print("catcursor [--play|--sheet|--bones|--toggle|--recall|--active|--exit|--test]\n");
        return argc == 2 && string(argv[1]) == "--help" ? 0 : 1;
    }
    // Ask the extension before acquiring the GtkApplication name. Its child
    // owns the private Wayland connection and handles subsequent CLI commands.
    gnome = g_strcmp0(g_getenv("CATCURSOR_GNOME"), "1") == 0 && g_getenv("WAYLAND_SOCKET");
    const bool control = argc == 2 && contains({"--active", "--toggle", "--exit", "--recall"}, argv[1]);
    if (control || (argc == 1 && !gnome && g_getenv("WAYLAND_DISPLAY"))) {
        g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
        // A status probe during startup must not become the primary instance.
        gboolean owned = FALSE;
        if (bus) {
            g_autoptr(GVariant) owner = g_dbus_connection_call_sync(
                bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameHasOwner",
                g_variant_new("(s)", desktopId), G_VARIANT_TYPE("(b)"), G_DBUS_CALL_FLAGS_NONE, 3000, nullptr,
                nullptr);
            if (owner) g_variant_get(owner, "(b)", &owned);
        }
        if (control && !owned) return 1;
        if (bus && !owned) {
            g_autoptr(GVariant) reply = g_dbus_connection_call_sync(
                bus, "org.gnome.Shell", "/org/gnome/Shell/Extensions/CatCursor",
                "org.gnome.Shell.Extensions.CatCursor", "Launch", nullptr, G_VARIANT_TYPE("(b)"),
                G_DBUS_CALL_FLAGS_NO_AUTO_START, 3000, nullptr, nullptr);
            gboolean launched = FALSE;
            if (reply) g_variant_get(reply, "(b)", &launched);
            if (launched) return 0;
        }
    }
    testing = argc == 2 && string(argv[1]) == "--test";
    XInitThreads();
    g_set_application_name("Cat Cursor");
    fs::current_path(root);
    app = gtk_application_new(testing ? "io.github.catcursor.Test" : desktopId,
                              G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(command), nullptr);
    g_unix_signal_add(SIGTERM, quit, nullptr);
    g_unix_signal_add(SIGINT, quit, nullptr);
    int code = g_application_run(G_APPLICATION(app), argc, argv);
    closeChannel();
    if(preview) {
        g_subprocess_send_signal(preview,SIGTERM);
        g_object_unref(preview);
    }
    if (layer) desktop::stop();
    if (trayWatch) g_bus_unwatch_name(trayWatch);
    if (tray) g_object_unref(tray);
    g_object_unref(app);
    return failure ? failure : code;
}
