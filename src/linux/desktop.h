#pragma once
#include "engine.h"
#include <gtk/gtk.h>

namespace desktop {
// GTK dispatches the desktop adapters and the renderer on the same thread.
struct Input {
    cat::Engine engine;
    bool dirty = true, placed = false, aim = false;
};

bool start(GtkWidget *window, Input &input, void (*toggle)());
void stop();
void tick(bool active, int mode);
void updateShape();
void resize();
void place(bool flash);
void watchVolume(void (*notify)(int));
void stopVolume();
} // namespace desktop
