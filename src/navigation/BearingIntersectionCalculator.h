#pragma once

#include "navigation/GeoPoint.h"
#include "task/BearingObservation.h"

namespace task {

enum class BearingIntersectionStatus {
    Ok,
    InvalidObservation,
    SameObservation,
    InvalidMinimumCrossingAngle,
    InsufficientCrossingAngle,
    IntersectionBehindObservation,
    NumericalFailure
};

struct BearingIntersectionResult {
    GeoPoint point;

    double crossingAngleDeg = 0.0;

    /*
     * Parametry przecięcia półprostych:
     *
     * point = origin + parameter * direction
     *
     * Wartość ujemna oznacza przecięcie
     * po przeciwnej stronie obiektu.
     */
    double firstRayParameter = 0.0;
    double secondRayParameter = 0.0;

    bool isBehindFirstObservation = false;
    bool isBehindSecondObservation = false;

    BearingIntersectionStatus status =
        BearingIntersectionStatus::
            InvalidObservation;

    bool isValid = false;
};

class BearingIntersectionCalculator {
public:
    static constexpr double
        kDefaultMinimumCrossingAngleDeg =
            10.0;

    static BearingIntersectionResult Calculate(
        const BearingObservation& first,
        const BearingObservation& second,
        double minimumCrossingAngleDeg =
            kDefaultMinimumCrossingAngleDeg
    );
};

} // namespace task
