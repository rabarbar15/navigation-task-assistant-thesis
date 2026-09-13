#pragma once

#include "navigation/NavigationTypes.h"

#include <string>

namespace task {

struct TaskPoi {
    std::string id;
    std::string name;
    std::string type;
    std::string description;
    GeoPoint point;
    bool isValid = false;
};

}