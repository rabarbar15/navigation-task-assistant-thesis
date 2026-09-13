#include "navigation/leeway/LeewayResolver.h"

#include <array>
#include <cmath>
#include <limits>

namespace task {
namespace leeway {

namespace {

constexpr double kAngleEpsilonDeg =
    1e-9;

double Normalize360(
    double angleDeg
)
{
    double result =
        std::fmod(
            angleDeg,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    if (result >= 360.0) {
        result -= 360.0;
    }

    return result;
}

double SignedRelativeWindDeg(
    double trueCourseDeg,
    double windFromDeg
)
{
    double relative =
        Normalize360(
            windFromDeg -
            trueCourseDeg
        );

    if (relative > 180.0) {
        relative -= 360.0;
    }

    return relative;
}

bool IsUsableRange(
    const LeewayRange& range
)
{
    return
        range.isValid &&
        std::isfinite(range.minDeg) &&
        std::isfinite(range.maxDeg) &&
        std::isfinite(range.valueDeg) &&
        range.minDeg >= 0.0 &&
        range.maxDeg <= 180.0 &&
        range.minDeg <= range.maxDeg &&
        range.valueDeg >= 0.0;
}

bool ContainsAngle(
    const LeewayRange& range,
    double angleDeg
)
{
    return
        angleDeg >=
            range.minDeg -
            kAngleEpsilonDeg &&
        angleDeg <=
            range.maxDeg +
            kAngleEpsilonDeg;
}

struct RangeCandidate {
    PointOfSail pointOfSail;
    const LeewayRange* range;
};

}

LeewayResolution
LeewayResolver::Resolve(
    const LeewayData& leeway,
    double trueCourseDeg,
    double windFromDeg
)
{
    LeewayResolution result;

    if (
        !std::isfinite(trueCourseDeg) ||
        !std::isfinite(windFromDeg)
    ) {
        return result;
    }

    result.trueCourseDeg =
        Normalize360(
            trueCourseDeg
        );

    result.windFromDeg =
        Normalize360(
            windFromDeg
        );

    result.signedRelativeWindDeg =
        SignedRelativeWindDeg(
            result.trueCourseDeg,
            result.windFromDeg
        );

    result.relativeWindAngleDeg =
        std::fabs(
            result.signedRelativeWindDeg
        );

    const std::array<
        RangeCandidate,
        4
    > candidates = {{
        {
            PointOfSail::CloseHauled,
            &leeway.closeHauled
        },
        {
            PointOfSail::BeamReach,
            &leeway.beamReach
        },
        {
            PointOfSail::BroadReach,
            &leeway.broadReach
        },
        {
            PointOfSail::Running,
            &leeway.running
        }
    }};

    const RangeCandidate*
        selectedCandidate = nullptr;

    double selectedMinDeg =
        -std::numeric_limits<double>::
            infinity();

    for (
        const RangeCandidate& candidate :
        candidates
    ) {
        if (
            !candidate.range ||
            !IsUsableRange(
                *candidate.range
            ) ||
            !ContainsAngle(
                *candidate.range,
                result.relativeWindAngleDeg
            )
        ) {
            continue;
        }

        if (
            candidate.range->minDeg >=
            selectedMinDeg
        ) {
            selectedCandidate =
                &candidate;

            selectedMinDeg =
                candidate.range->minDeg;
        }
    }

    if (!selectedCandidate) {
        return result;
    }

    result.pointOfSail =
        selectedCandidate->pointOfSail;

    result.leewayMagnitudeDeg =
        selectedCandidate
            ->range
            ->valueDeg;

    const bool onCenterline =
        std::fabs(
            result.signedRelativeWindDeg
        ) <= kAngleEpsilonDeg ||
        std::fabs(
            result.relativeWindAngleDeg -
            180.0
        ) <= kAngleEpsilonDeg;

    if (onCenterline) {
        result.windSide =
            WindSide::Centerline;

        result.correctionDeg =
            0.0;
    }
    else if (
        result.signedRelativeWindDeg >
        0.0
    ) {

        result.windSide =
            WindSide::Starboard;

        result.correctionDeg =
            -result.leewayMagnitudeDeg;
    }
    else {

        result.windSide =
            WindSide::Port;

        result.correctionDeg =
            result.leewayMagnitudeDeg;
    }

    result.courseThroughWaterDeg =
        Normalize360(
            result.trueCourseDeg +
            result.correctionDeg
        );

    result.found =
        true;

    return result;
}

}
}
