#pragma once

#include "ocpn_plugin.h"
#include "task/TaskPoi.h"

#include <string>
#include <vector>

namespace task {

class PoiRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const std::vector<TaskPoi>& pois,
        const std::string& highlightedPoiId,
        double scale,
        bool teacherMode
    );
};

} // namespace task
