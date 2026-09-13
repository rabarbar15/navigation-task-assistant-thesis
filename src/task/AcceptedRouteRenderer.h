#pragma once

#include "navigation/NavigationTypes.h"
#include "ocpn_plugin.h"

#include <map>
#include <string>

namespace task {

class AcceptedRouteRenderer {
public:
    static void RenderGL(
        const PlugIn_ViewPort& vp,
        const std::map<std::string, Position>& acceptedPositions,
        const std::map<std::string, Leg>& acceptedLegs,
        double scale
    );
};

} // namespace task