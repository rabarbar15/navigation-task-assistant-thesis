#pragma once

#include "task/BearingObservation.h"
#include "ocpn_plugin.h"

#include <map>
#include <string>

namespace task {

class AcceptedBearingRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const std::map<
            std::string,
            BearingObservation
        >& observations,
        double scale,
        bool showLabels
    );
};

} // namespace task
