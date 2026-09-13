#pragma once

#include "ocpn_plugin.h"
#include "task/TaskDefinition.h"
#include "task/TaskAreaRenderer.h"
#include "tool/render/GlLabelRenderer.h"

namespace task {

class TaskAreaRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const GeoBounds& bounds,
        double scale
    );
};

} // namespace task