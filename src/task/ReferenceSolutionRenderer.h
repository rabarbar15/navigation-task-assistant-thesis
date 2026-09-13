#pragma once

#include "ocpn_plugin.h"
#include "task/TaskDefinition.h"

namespace task {

class ReferenceSolutionRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const TaskDefinition& definition,
        double scale
    );
};

} // namespace task
