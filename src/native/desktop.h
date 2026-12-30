#pragma once
#include "engine.h"

namespace cat {
// Called with the executable directory as working directory. Root implements main.
int desktop(const std::vector<std::string>& args);
}
