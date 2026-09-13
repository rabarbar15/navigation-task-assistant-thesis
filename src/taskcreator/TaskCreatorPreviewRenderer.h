#pragma once

#include "ocpn_plugin.h"
#include "task/TaskDefinition.h"

#include <string>

namespace taskcreator {

class TaskCreatorPreviewRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const task::TaskDefinition& definition,
        const std::string& selectedPositionId,
        const std::string& selectedLegId,
        const std::string& selectedPoiId,
        double scale
    );
};

} // namespace taskcreator
