#include "desktop.h"
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#include <algorithm>

// Follow the default output rather than the first enumerated sound card.
// Both PulseAudio and pipewire-pulse expose these subscription events.
namespace desktop {
static pa_glib_mainloop *loop;
static pa_context *context;
static string sink;
static int last = -2;
static Send notify;
static guint retry;

static void release(pa_operation *op) {
    if (op) pa_operation_unref(op);
}

static void readLevel(pa_context *, const pa_sink_info *info, int, void *) {
    if (!info || sink != info->name) return;
    int level =
        info->mute
            ? -1
            : std::min(100u, (pa_cvolume_avg(&info->volume) * 100u + PA_VOLUME_NORM / 2) / PA_VOLUME_NORM);
    if (last != -2 && last != level) notify("volume " + to_string(level) + (level > last ? " 1" : " 0"));
    last = level;
}

static void readDefault(pa_context *c, const pa_server_info *info, void *) {
    if (!info || !info->default_sink_name) return;
    sink = info->default_sink_name;
    release(pa_context_get_sink_info_by_name(c, sink.c_str(), readLevel, nullptr));
}

static void changed(pa_context *c, pa_subscription_event_type_t type, uint32_t index, void *) {
    if ((type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK) == PA_SUBSCRIPTION_EVENT_SERVER)
        release(pa_context_get_server_info(c, readDefault, nullptr));
    else if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) != PA_SUBSCRIPTION_EVENT_REMOVE)
        release(pa_context_get_sink_info_by_index(c, index, readLevel, nullptr));
}

static gboolean connectAudio(gpointer) {
    retry = 0;
    if (context) pa_context_unref(context);
    last = -2;
    context = pa_context_new(pa_glib_mainloop_get_api(loop), "Cat Cursor");
    pa_context_set_state_callback(
        context,
        [](pa_context *c, void *) {
            switch (pa_context_get_state(c)) {
            case PA_CONTEXT_READY:
                pa_context_set_subscribe_callback(c, changed, nullptr);
                release(pa_context_subscribe(
                    c, pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SERVER),
                    nullptr, nullptr));
                release(pa_context_get_server_info(c, readDefault, nullptr));
                break;
            case PA_CONTEXT_FAILED:
            case PA_CONTEXT_TERMINATED:
                retry = g_timeout_add_seconds(5, connectAudio, nullptr);
                break;
            default:
                break;
            }
        },
        nullptr);
    pa_context_connect(context, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr);
    return G_SOURCE_REMOVE;
}

void watchVolume(Send send) {
    notify = send;
    loop = pa_glib_mainloop_new(nullptr);
    connectAudio(nullptr);
}

void stopVolume() {
    if (retry) g_source_remove(retry);
    if (context) {
        pa_context_set_state_callback(context, nullptr, nullptr);
        pa_context_disconnect(context);
        pa_context_unref(context);
    }
    if (loop) pa_glib_mainloop_free(loop);
}
} // namespace desktop
