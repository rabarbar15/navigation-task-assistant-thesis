#include "navigation/BearingIntersectionCalculator.h"

#include <algorithm>
#include <cmath>

namespace task {
namespace {

constexpr double kPi =
    3.14159265358979323846;

constexpr double kTwoPi =
    2.0 * kPi;

constexpr double kDeterminantEpsilon =
    1e-12;

constexpr double kRayParameterEpsilon =
    1e-10;

struct MercatorPoint {
    double x = 0.0;
    double y = 0.0;

    MercatorPoint() = default;

    MercatorPoint(
        double xValue,
        double yValue
    )
        : x(xValue),
          y(yValue)
    {
    }
};

double DegreesToRadians(
    double degrees
)
{
    return degrees * kPi / 180.0;
}

double RadiansToDegrees(
    double radians
)
{
    return radians * 180.0 / kPi;
}

double NormalizeCourseDeg(
    double courseDeg
)
{
    double result =
        std::fmod(
            courseDeg,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    return result;
}

double NormalizeLongitudeDeg(
    double longitudeDeg
)
{
    double result =
        std::fmod(
            longitudeDeg + 180.0,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    return result - 180.0;
}

bool IsFinitePoint(
    const GeoPoint& point
)
{
    return
        std::isfinite(point.lat) &&
        std::isfinite(point.lon) &&
        point.lat > -89.999999 &&
        point.lat < 89.999999;
}

bool IsUsableObservation(
    const BearingObservation& observation
)
{
    return
        observation.isValid &&
        !observation.id.empty() &&
        IsFinitePoint(
            observation.origin
        ) &&
        std::isfinite(
            observation.lineCourseDeg
        );
}

double CalculateCrossingAngleDeg(
    double firstCourseDeg,
    double secondCourseDeg
)
{
    double difference =
        std::fabs(
            NormalizeCourseDeg(
                firstCourseDeg
            ) -
            NormalizeCourseDeg(
                secondCourseDeg
            )
        );

    if (difference > 180.0) {
        difference =
            360.0 - difference;
    }

    return std::min(
        difference,
        180.0 - difference
    );
}

MercatorPoint ToMercator(
    const GeoPoint& point
)
{
    const double latitudeRad =
        DegreesToRadians(
            point.lat
        );

    const double longitudeRad =
        DegreesToRadians(
            NormalizeLongitudeDeg(
                point.lon
            )
        );

    MercatorPoint result;
    result.x = longitudeRad;

    result.y =
        std::log(
            std::tan(
                kPi / 4.0 +
                latitudeRad / 2.0
            )
        );

    return result;
}

double UnwrapLongitudeNear(
    double longitudeRad,
    double referenceLongitudeRad
)
{
    while (
        longitudeRad -
            referenceLongitudeRad >
        kPi
    ) {
        longitudeRad -= kTwoPi;
    }

    while (
        longitudeRad -
            referenceLongitudeRad <
        -kPi
    ) {
        longitudeRad += kTwoPi;
    }

    return longitudeRad;
}

double CrossProduct(
    const MercatorPoint& first,
    const MercatorPoint& second
)
{
    return
        first.x * second.y -
        first.y * second.x;
}

}

BearingIntersectionResult
BearingIntersectionCalculator::Calculate(
    const BearingObservation& first,
    const BearingObservation& second,
    double minimumCrossingAngleDeg
)
{
    BearingIntersectionResult result;

    if (!std::isfinite(
            minimumCrossingAngleDeg
        ) ||
        minimumCrossingAngleDeg < 0.0 ||
        minimumCrossingAngleDeg > 90.0) {

        result.status =
            BearingIntersectionStatus::
                InvalidMinimumCrossingAngle;

        return result;
    }

    if (!IsUsableObservation(first) ||
        !IsUsableObservation(second)) {

        result.status =
            BearingIntersectionStatus::
                InvalidObservation;

        return result;
    }

    if (first.id == second.id) {
        result.status =
            BearingIntersectionStatus::
                SameObservation;

        return result;
    }

    result.crossingAngleDeg =
        CalculateCrossingAngleDeg(
            first.lineCourseDeg,
            second.lineCourseDeg
        );

    if (result.crossingAngleDeg <
        minimumCrossingAngleDeg) {

        result.status =
            BearingIntersectionStatus::
                InsufficientCrossingAngle;

        return result;
    }

    MercatorPoint firstOrigin =
        ToMercator(
            first.origin
        );

    MercatorPoint secondOrigin =
        ToMercator(
            second.origin
        );

    secondOrigin.x =
        UnwrapLongitudeNear(
            secondOrigin.x,
            firstOrigin.x
        );

    const double firstCourseRad =
        DegreesToRadians(
            NormalizeCourseDeg(
                first.lineCourseDeg
            )
        );

    const double secondCourseRad =
        DegreesToRadians(
            NormalizeCourseDeg(
                second.lineCourseDeg
            )
        );

    const MercatorPoint firstDirection{
        std::sin(firstCourseRad),
        std::cos(firstCourseRad)
    };

    const MercatorPoint secondDirection{
        std::sin(secondCourseRad),
        std::cos(secondCourseRad)
    };

    const double determinant =
        CrossProduct(
            firstDirection,
            secondDirection
        );

    if (!std::isfinite(determinant) ||
        std::fabs(determinant) <
            kDeterminantEpsilon) {

        result.status =
            BearingIntersectionStatus::
                InsufficientCrossingAngle;

        return result;
    }

    const MercatorPoint originDifference{
        secondOrigin.x -
            firstOrigin.x,
        secondOrigin.y -
            firstOrigin.y
    };

    const double firstParameter =
        CrossProduct(
            originDifference,
            secondDirection
        ) /
        determinant;

    const double secondParameter =
        CrossProduct(
            originDifference,
            firstDirection
        ) /
        determinant;

    if (!std::isfinite(
            firstParameter
        ) ||
        !std::isfinite(
            secondParameter
        )) {

        result.status =
            BearingIntersectionStatus::
                NumericalFailure;

        return result;
    }

    result.firstRayParameter =
        firstParameter;

    result.secondRayParameter =
        secondParameter;

    result.isBehindFirstObservation =
        firstParameter <
            -kRayParameterEpsilon;

    result.isBehindSecondObservation =
        secondParameter <
            -kRayParameterEpsilon;

    if (result.isBehindFirstObservation ||
        result.isBehindSecondObservation) {

        result.status =
            BearingIntersectionStatus::
                IntersectionBehindObservation;

        return result;
    }

    const double usableFirstParameter =
        std::max(
            0.0,
            firstParameter
        );

    const MercatorPoint intersection{
        firstOrigin.x +
            usableFirstParameter *
                firstDirection.x,

        firstOrigin.y +
            usableFirstParameter *
                firstDirection.y
    };

    if (!std::isfinite(intersection.x) ||
        !std::isfinite(intersection.y)) {

        result.status =
            BearingIntersectionStatus::
                NumericalFailure;

        return result;
    }

    const double latitudeRad =
        2.0 *
            std::atan(
                std::exp(
                    intersection.y
                )
            ) -
        kPi / 2.0;

    result.point =
        GeoPoint(
            RadiansToDegrees(
                latitudeRad
            ),
            NormalizeLongitudeDeg(
                RadiansToDegrees(
                    intersection.x
                )
            )
        );

    if (!IsFinitePoint(result.point)) {
        result.status =
            BearingIntersectionStatus::
                NumericalFailure;

        return result;
    }

    result.status =
        BearingIntersectionStatus::Ok;

    result.isValid = true;

    return result;
}

}
