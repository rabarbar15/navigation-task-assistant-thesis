#pragma once

#include "navigation/GeoPoint.h"

#include <optional>

namespace taskcreator {

enum class NavigationValueError {
    None,
    InvalidCourse,
    InvalidDistance,
    InvalidSpeedOverGround,
    InvalidDuration,
    InvalidEndPosition,
    InconsistentMotionValues,
    InconsistentGeometryValues,
    InvalidCalculatedPosition
};

struct NavigationValueInput {
    task::GeoPoint startPoint;

    std::optional<task::GeoPoint> endPoint;

    std::optional<double> courseDeg;
    std::optional<double> distanceNm;
    std::optional<double> speedOverGroundKn;
    std::optional<double> durationHours;
};

struct NavigationValueResult {
    NavigationValueError error =
        NavigationValueError::None;

    std::optional<double> courseDeg;
    std::optional<double> distanceNm;
    std::optional<double> speedOverGroundKn;
    std::optional<double> durationHours;

    std::optional<task::GeoPoint> endPoint;

    double consistencyExpectedDistanceNm =
        0.0;

    double consistencyDifferenceNm =
        0.0;

    double geometryExpectedCourseDeg =
        0.0;

    double geometryExpectedDistanceNm =
        0.0;

    double geometryCourseDifferenceDeg =
        0.0;

    double geometryDistanceDifferenceNm =
        0.0;

    bool HasEndPosition() const
    {
        return endPoint.has_value();
    }
};

class NavigationValueSolver {
public:
    static NavigationValueResult Solve(
        const NavigationValueInput& input
    );
};

} // namespace taskcreator
