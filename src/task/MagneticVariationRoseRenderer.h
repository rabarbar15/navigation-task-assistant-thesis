#pragma once

#include "ocpn_plugin.h"
#include "task/TaskNavigationData.h"

namespace task {

class MagneticVariationRoseRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const TaskNavigationData& navigationData,
        double scale
    );
};

} // namespace task
