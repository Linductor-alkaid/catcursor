#pragma once
#include <functional>
#include <string>
#include <vector>
#include <gtk/gtk.h>

using std::string;
using std::to_string;
using Send = std::function<void(const string &)>;

namespace desktop {
bool start(GtkWidget *window, Send send, void (*toggle)());
void stop();
void tick(bool active, int mode);
void shape(const std::vector<int> &ball);
void resize();
void place(bool flash);
void watchVolume(Send send);
void stopVolume();
} // namespace desktop
