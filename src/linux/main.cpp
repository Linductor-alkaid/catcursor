#include "desktop.h"
#include <webkit2/webkit2.h>
#include <libayatana-appindicator/app-indicator.h>
#include <glib-unix.h>
#include <X11/Xlib.h>
#include <gdk/gdkx.h>
#include <gdk/gdkwayland.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
namespace {
const fs::path root = fs::read_symlink("/proc/self/exe").parent_path();
const fs::path config = fs::path(g_get_user_config_dir()) / "catcursor/settings.txt";
const fs::path output = root.parent_path() / "test-output";
const std::vector<string> coats{"black", "orange", "dog", "pug", "dachshund", "hamster", "rabbit"};
const std::vector<string> sizes{"50", "75", "100", "125", "150", "200"};
const std::vector<string> actions{"move",   "left", "right",  "both", "drag", "load",
                                  "scroll", "meow", "gentle", "hard", "rest"};
constexpr char desktopId[] = "io.github.catcursor.Desktop";
bool gnome;
GtkApplication *app;
GtkWidget *layer, *preview;
WebKitWebView *web, *viewer;
AppIndicator *tray;
guint trayWatch;
string site, coat = "black", size = "100", scene;
int mode = 1, failure;
bool sound = true, yarn = true, paused, online, attached, active, shown, viewerReady, testing;
gint64 heartbeat;

bool contains(const std::vector<string> &values, const string &s) {
    return std::find(values.begin(), values.end(), s) != values.end();
}
void load() {
    string pet, percent;
    int s, y, m;
    if (std::ifstream(config) >> pet >> s >> y >> percent >> m && contains(coats, pet) &&
        contains(sizes, percent) && m >= 0 && m <= 2) {
        coat = pet;
        sound = s;
        yarn = y;
        size = percent;
        mode = m;
    }
}
void save() {
    if (testing) return;
    std::ostringstream data;
    data << coat << '\n' << sound << '\n' << yarn << '\n' << size << '\n' << mode << '\n';
    if (g_mkdir_with_parents(config.parent_path().c_str(), 0700) ||
        !g_file_set_contents(config.c_str(), data.str().c_str(), -1, nullptr))
        g_warning("Cannot save %s", config.c_str());
}
void fail(const string &reason) {
    g_printerr("Cat Cursor: %s\n", reason.c_str());
    failure = 1;
    g_application_quit(G_APPLICATION(app));
}
void run(WebKitWebView *view, const string &js) {
#if WEBKIT_CHECK_VERSION(2, 40, 0)
    webkit_web_view_evaluate_javascript(view, js.c_str(), -1, nullptr, nullptr, nullptr, nullptr, nullptr);
#else
    webkit_web_view_run_javascript(view, js.c_str(), nullptr, nullptr, nullptr);
#endif
}
// Only validated identifiers, integers and literal commands cross this bridge.
void post(WebKitWebView *view, const string &command) { run(view, "Host.receive('" + command + "')"); }
void send(const string &command) {
    if (online) post(web, command);
}
string settings() { return "settings " + coat + (sound ? " 1" : " 0"); }
void updateMenu();
void openView(const string &hash);
void refresh() {
    if (!layer || testing) return;
    bool show = !paused && !(preview && gtk_window_is_active(GTK_WINDOW(preview)));
    if (show != shown) {
        shown = show;
        gtk_widget_set_visible(layer, show);
        if (show) {
            desktop::resize();
            send("resume");
            heartbeat = 0;
        }
    }
    active = shown && attached && g_get_monotonic_time() - heartbeat < 1600000;
    desktop::tick(active, mode);
}
void toggle() {
    paused = !paused;
    refresh();
    updateMenu();
}
void recall() {
    if (preview) gtk_window_iconify(GTK_WINDOW(preview));
    paused = false;
    yarn = true;
    refresh();
    desktop::place(true);
    save();
    updateMenu();
}

// The test host shares the controller checks with Windows and captures the
// actual WebKit pixels, not a second rendering of the rig.
void testMessage(WebKitWebView *view, const string &msg) {
    if (msg == "sheet")
        openView("#sheet");
    else if (msg == "done")
        g_application_quit(G_APPLICATION(app));
    else if (msg.rfind("result ", 0) == 0) {
        std::ofstream(output / "result.json") << msg.substr(7);
        g_print("%s\n", msg.c_str());
    } else if (contains({"intro", "desktop", "recall", "sheet-view", "bones", "play"}, msg)) {
        webkit_web_view_get_snapshot(
            view, WEBKIT_SNAPSHOT_REGION_VISIBLE, WEBKIT_SNAPSHOT_OPTIONS_TRANSPARENT_BACKGROUND, nullptr,
            [](GObject *object, GAsyncResult *res, gpointer data) {
                auto *image = webkit_web_view_get_snapshot_finish(WEBKIT_WEB_VIEW(object), res, nullptr);
                if (!image ||
                    cairo_surface_write_to_png(image, static_cast<char *>(data)) != CAIRO_STATUS_SUCCESS)
                    fail("Screenshot failed");
                if (image) cairo_surface_destroy(image);
                g_free(data);
            },
            g_strdup((output / (msg + ".png")).c_str()));
    }
}
void message(WebKitUserContentManager *, WebKitJavascriptResult *result, gpointer data) {
    auto *view = WEBKIT_WEB_VIEW(data);
    if (view != web && view != viewer) return;
    g_autofree char *raw = jsc_value_to_string(webkit_javascript_result_get_js_value(result));
    string msg(raw);
    std::istringstream parts(msg);
    string cmd, arg;
    parts >> cmd >> arg;
    if (cmd == "error") {
        fail(msg);
        return;
    }
    if (testing && cmd == "test") {
        testMessage(view, msg.substr(5));
        return;
    }
    if (cmd == "ready") {
        if (view == web) {
            online = true;
            send(settings());
            send("size " + size);
            desktop::resize();
            if (yarn)
                desktop::place(false);
            else
                send("yarn 0");
        } else {
            viewerReady = true;
            post(viewer, settings());
            post(viewer, "view " + scene);
        }
        if (testing) {
            std::ifstream script(root.parent_path() / "tests/linux.js");
            std::ifstream check(root.parent_path() / "tests/check.js");
            std::ostringstream js;
            if (!script || !check) {
                fail("Run --test from a source build with tests/ present");
                return;
            }
            if (view == web) js << "const checkDesktop=()=>{\n" << check.rdbuf() << "\n};\n";
            js << script.rdbuf();
            run(view, js.str());
        }
    } else if (view == web && cmd == "alive") {
        heartbeat = g_get_monotonic_time();
        parts >> attached;
    } else if (view == web && cmd == "ball" && !testing) {
        std::vector<int> ball;
        if (arg != "-") {
            std::istringstream values(msg.substr(5));
            for (int n; values >> n;)
                ball.push_back(n);
        }
        desktop::shape(ball);
    } else if (view == viewer && cmd == "settings" && contains(coats, arg)) {
        coat = arg;
        parts >> sound;
        save();
        send(settings());
        updateMenu();
    }
}

gboolean policy(WebKitWebView *view, WebKitPolicyDecision *decision, WebKitPolicyDecisionType type,
                gpointer) {
    if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) return FALSE;
    auto *action =
        webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(decision));
    string uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
    if (type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION &&
        uri.substr(0, uri.find_first_of("?#")) == site)
        return FALSE;
    if (view == viewer && uri == "https://x.com/bitan_builds" &&
        webkit_navigation_action_is_user_gesture(action))
        gtk_show_uri_on_window(GTK_WINDOW(preview), uri.c_str(), GDK_CURRENT_TIME, nullptr);
    webkit_policy_decision_ignore(decision);
    return TRUE;
}
// WebKitGTK's Skia ShareableBitmap::paint ignored CompositeOperator::Copy
// until 2.52.6. Transparent updates accumulate inside its software backing
// store, before GTK sees the frame. Check the installed library, not the SDK.
bool needsTransparencyFix() {
    const auto minor = webkit_get_minor_version();
    return webkit_get_major_version() == 2 && minor >= 46 &&
           (minor < 52 || (minor == 52 && webkit_get_micro_version() < 6));
}

// When GL is also unavailable, bypass that backing store with a transparent
// snapshot of the WebView itself (never the desktop). Bound in-flight work to
// one frame and stop requesting frames when GTK unmaps the overlay.
gboolean snapshotTick(GtkWidget *widget, GdkFrameClock *, gpointer) {
    static bool pending = false;
    if (!online || pending) return G_SOURCE_CONTINUE;
    pending = true;
    webkit_web_view_get_snapshot(
        WEBKIT_WEB_VIEW(widget), WEBKIT_SNAPSHOT_REGION_VISIBLE,
        WEBKIT_SNAPSHOT_OPTIONS_TRANSPARENT_BACKGROUND, nullptr,
        [](GObject *object, GAsyncResult *res, gpointer) {
            pending = false;
            auto *frame = webkit_web_view_get_snapshot_finish(WEBKIT_WEB_VIEW(object), res, nullptr);
            if (!frame) return fail("Cannot render transparent overlay");
            // Snapshot pixels are already at device resolution, but the returned
            // Cairo surface has scale 1 even on HiDPI displays.
            const int scale = gtk_widget_get_scale_factor(GTK_WIDGET(object));
            cairo_surface_set_device_scale(frame, scale, scale);
            g_object_set_data_full(object, "cat-frame", frame, [](gpointer data) {
                cairo_surface_destroy(static_cast<cairo_surface_t *>(data));
            });
            gtk_widget_queue_draw(GTK_WIDGET(object));
        }, nullptr);
    return G_SOURCE_CONTINUE;
}

gboolean paintSnapshot(GtkWidget *widget, cairo_t *cr, gpointer) {
    auto *frame = static_cast<cairo_surface_t *>(g_object_get_data(G_OBJECT(widget), "cat-frame"));
    if (frame) {
        cairo_set_source_surface(cr, frame, 0, 0);
        cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
        cairo_paint(cr);
    }
    return TRUE;
}

WebKitWebView *create(GtkWidget *window, bool desktop) {
    auto *policies = webkit_website_policies_new_with_policies("autoplay", WEBKIT_AUTOPLAY_ALLOW, nullptr);
    auto *view = WEBKIT_WEB_VIEW(
        g_object_new(WEBKIT_TYPE_WEB_VIEW, "website-policies", policies, "is-ephemeral", TRUE, nullptr));
    g_object_unref(policies);
    auto *options = webkit_web_view_get_settings(view);
    if (testing) webkit_settings_set_enable_write_console_messages_to_stdout(options, TRUE);
    webkit_settings_set_media_playback_requires_user_gesture(options, FALSE);
    webkit_settings_set_allow_file_access_from_file_urls(options, TRUE);
    if (desktop) {
        // The overlay is almost entirely transparent. Compositing a full
        // desktop texture on every frame is expensive, especially on HiDPI
        // and software GL. Keep WebKit's incremental Cairo paint path here;
        // the standalone viewer retains its normal acceleration policy.
        const bool affected = needsTransparencyFix();
        webkit_settings_set_hardware_acceleration_policy(
            options, affected ? WEBKIT_HARDWARE_ACCELERATION_POLICY_ALWAYS
                              : WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER);
        if (affected && webkit_settings_get_hardware_acceleration_policy(options) ==
                            WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER) {
            gtk_widget_add_tick_callback(GTK_WIDGET(view), snapshotTick, nullptr, nullptr);
            g_signal_connect(view, "draw", G_CALLBACK(paintSnapshot), nullptr);
        }
        GdkRGBA transparent{};
        webkit_web_view_set_background_color(view, &transparent);
        gtk_widget_set_can_focus(GTK_WIDGET(view), FALSE);
    }
    auto *manager = webkit_web_view_get_user_content_manager(view);
    g_signal_connect(manager, "script-message-received::cat", G_CALLBACK(message), view);
    webkit_user_content_manager_register_script_message_handler(manager, "cat");
    g_signal_connect(view, "decide-policy", G_CALLBACK(policy), nullptr);
    g_signal_connect(view, "context-menu", G_CALLBACK(gtk_true), nullptr);
    g_signal_connect(view, "web-process-terminated",
                     G_CALLBACK(+[](WebKitWebView *, WebKitWebProcessTerminationReason, gpointer) {
                         fail("WebKit web process terminated");
                     }),
                     nullptr);
    gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(view));
    gtk_widget_show_all(window);
    string url =
        site + (desktop ? "?desktop" : "?viewer") + (testing ? "&test" : "") + (desktop ? "" : scene);
    webkit_web_view_load_uri(view, url.c_str());
    return view;
}
void openView(const string &hash) {
    scene = hash;
    if (!preview) {
        preview = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(preview), "Cat Cursor · 试玩与图鉴");
        gtk_window_set_default_size(GTK_WINDOW(preview), 1100, 740);
        gtk_window_set_icon_from_file(GTK_WINDOW(preview), (root / "web/cat.png").c_str(), nullptr);
        g_signal_connect(preview, "destroy", G_CALLBACK(+[](GtkWidget *, gpointer) {
                             viewer = nullptr;
                             preview = nullptr;
                             viewerReady = false;
                             if (!layer) g_application_quit(G_APPLICATION(app));
                         }),
                         nullptr);
        viewer = create(preview, false);
    } else if (viewerReady)
        post(viewer, "view " + scene);
    gtk_window_present(GTK_WINDOW(preview));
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
void sync() {
    save();
    send(settings());
    if (viewerReady) post(viewer, settings());
}
void makeTray() {
    auto *menu = gtk_menu_new();
    auto *play = entry(menu, "Cat Cursor · 试玩", [] { openView("#play"); });
    auto *pets = group(menu, "切换角色");
    const char *names[] = {"黑猫", "橘色虎斑猫", "棕色小狗", "巴哥犬", "腊肠犬", "金丝熊", "灰兔"};
    for (size_t i = 0; i < coats.size(); ++i)
        entry(
            pets, names[i],
            [i] {
                coat = coats[i];
                sync();
            },
            [i] { return coat == coats[i]; });
    auto *scales = group(menu, "宠物大小");
    for (auto value : sizes)
        entry(
            scales, value + "%",
            [value] {
                size = value;
                send("size " + size);
                save();
            },
            [value] { return size == value; });
    auto *modes = group(menu, "指针样式");
    const char *labels[] = {"系统箭头", "仅显示宠物", "定位圆点"};
    for (int i : {1, 2, 0})
        entry(
            modes, labels[i],
            [i] {
                mode = i;
                save();
            },
            [i] { return mode == i; });
    entry(
        menu, "音效",
        [] {
            sound = !sound;
            sync();
        },
        [] { return sound; });
    entry(
        menu, "毛线球",
        [] {
            yarn = !yarn;
            if (yarn)
                desktop::place(false);
            else {
                desktop::shape({});
                send("yarn 0");
            }
            save();
        },
        [] { return yarn; });
    entry(menu, "找回毛线球", recall);
    auto *demos = group(menu, "演示动作");
    const char *titles[] = {"走动", "左爪",   "右爪",          "双爪",        "拖毛线球", "加载",
                            "翻滚", "叫一声", "轻摇 · 打呼噜", "猛摇 · 转晕", "趴下休息"};
    for (size_t i = 0; i < actions.size(); ++i)
        entry(demos, titles[i], [i] {
            if (paused) toggle();
            if (actions[i] == "drag" && !yarn) {
                yarn = true;
                desktop::place(false);
                save();
            }
            send("action " + actions[i]);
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
    tray = app_indicator_new("catcursor", (root / "web/cat.png").c_str(),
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
    // App-paintable windows do not erase their background. Clear the GTK
    // damage clip before drawing the transparent WebView, otherwise painting
    // transparent pixels OVER the previous frame can leave trails on X11.
    g_signal_connect(layer, "draw", G_CALLBACK(+[](GtkWidget *, cairo_t *cr, gpointer) -> gboolean {
                         cairo_save(cr);
                         cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
                         cairo_paint(cr);
                         cairo_restore(cr);
                         return FALSE;
                     }), nullptr);
    gtk_widget_set_visual(layer, gdk_screen_get_rgba_visual(gtk_widget_get_screen(layer)));
    g_signal_connect(layer, "composited-changed", G_CALLBACK(+[](GtkWidget *widget, gpointer) {
                         if (!gdk_screen_is_composited(gtk_widget_get_screen(widget)))
                             fail("X11 compositing stopped; restoring system cursor.");
                     }),
                     nullptr);
    gtk_widget_realize(layer);
    if (!desktop::start(layer, send, testing ? nullptr : toggle)) {
        fail("XInput2 or XFixes unavailable");
        return;
    }
    if (testing) {
        sound = false;
        g_mkdir_with_parents(output.c_str(), 0755);
        g_timeout_add_seconds(
            60,
            [](gpointer) -> gboolean {
                fail("Test timeout");
                return G_SOURCE_REMOVE;
            },
            nullptr);
    } else {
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
            if (active) send(cmd);
        });
        g_timeout_add(
            12,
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
    web = create(layer, true);
    shown = true;
    g_timeout_add_seconds(
        15,
        [](gpointer) -> gboolean {
            if (!online) fail("Animation did not load. Check WebKitGTK and dist/web.");
            return G_SOURCE_REMOVE;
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
        if (!testing) load();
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
    g_autofree char *uri = g_filename_to_uri((root / "web/index.html").c_str(), nullptr, nullptr);
    site = uri;
    app = gtk_application_new(testing ? "io.github.catcursor.Test" : desktopId,
                              G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(command), nullptr);
    g_unix_signal_add(SIGTERM, quit, nullptr);
    g_unix_signal_add(SIGINT, quit, nullptr);
    int code = g_application_run(G_APPLICATION(app), argc, argv);
    if (layer) desktop::stop();
    if (trayWatch) g_bus_unwatch_name(trayWatch);
    if (tray) g_object_unref(tray);
    g_object_unref(app);
    return failure ? failure : code;
}
