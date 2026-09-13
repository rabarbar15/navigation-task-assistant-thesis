#pragma once

#include "navigation/GeoPoint.h"

#include <string>

namespace task {

enum class BearingObservationDirection {
    ToObject,
    FromObject
};

struct BearingObservation {
    std::string id;
    std::string poiId;

    GeoPoint origin;

    double observedBearingDeg = 0.0;
    double lineCourseDeg = 0.0;

    BearingObservationDirection direction =
        BearingObservationDirection::ToObject;

    bool isValid = false;
};

} // namespace task
