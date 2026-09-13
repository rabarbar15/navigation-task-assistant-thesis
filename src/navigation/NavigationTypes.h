#pragma once

#include "navigation/GeoPoint.h"

#include <string>

namespace task {

enum class PositionType {
    Unknown,
    ObservedPosition,        // PO
    DeadReckoningPosition,   // PZ
    StartPosition,
    TurningPoint,
    PassingPoint,
    Buoy,
    Custom
};

struct Position {
    PositionType type = PositionType::Unknown;
    GeoPoint point;
    std::string label;
    bool isValid = false;

    Position() = default;

    Position(PositionType positionType,
             const GeoPoint& geoPoint,
             const std::string& positionLabel)
        : type(positionType),
          point(geoPoint),
          label(positionLabel),
          isValid(true)
    {
    }
};

struct Leg {
    Position start;
    Position end;

    double courseDeg = 0.0;
    double distanceNm = 0.0;

    std::string label;
    bool isValid = false;

    Leg() = default;

    Leg(const Position& startPosition,
        const Position& endPosition,
        double course,
        double distance,
        const std::string& legLabel)
        : start(startPosition),
          end(endPosition),
          courseDeg(course),
          distanceNm(distance),
          label(legLabel),
          isValid(true)
    {
    }
};

inline const char* PositionTypeCode(PositionType type)
{
    switch (type) {
        case PositionType::ObservedPosition:
            return "PO";

        case PositionType::DeadReckoningPosition:
            return "PZ";

        case PositionType::StartPosition:
            return "START";

        case PositionType::TurningPoint:
            return "TURN";

        case PositionType::PassingPoint:
            return "PASS";

        case PositionType::Buoy:
            return "BUOY";

        case PositionType::Custom:
            return "CUSTOM";

        case PositionType::Unknown:
        default:
            return "UNKNOWN";
    }
}

} // namespace task