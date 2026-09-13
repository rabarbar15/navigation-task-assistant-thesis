#include "navigation/compass/CompassDeviationResolver.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

namespace task {
namespace compass {

namespace {

constexpr double kHeadingEpsilonDeg =
    1e-9;

struct UsableDeviationEntry {
    double headingDeg = 0.0;
    double deviationDeg = 0.0;
};

double NormalizeHeadingDeg(
    double headingDeg
)
{
    double result =
        std::fmod(
            headingDeg,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    return result;
}

bool IsUsableEntry(
    const CompassDeviationEntry& entry
)
{
    return
        std::isfinite(entry.headingDeg) &&
        std::isfinite(entry.deviationDeg) &&
        entry.headingDeg >= 0.0 &&
        entry.headingDeg < 360.0;
}

std::vector<UsableDeviationEntry>
BuildUsableEntries(
    const std::vector<
        CompassDeviationEntry
    >& entries
)
{
    std::vector<UsableDeviationEntry>
        result;

    result.reserve(
        entries.size()
    );

    for (
        const CompassDeviationEntry& entry :
        entries
    ) {
        if (!IsUsableEntry(entry)) {
            continue;
        }

        result.push_back({
            entry.headingDeg,
            entry.deviationDeg
        });
    }

    std::sort(
        result.begin(),
        result.end(),
        [](
            const UsableDeviationEntry& a,
            const UsableDeviationEntry& b
        ) {
            return
                a.headingDeg <
                b.headingDeg;
        }
    );

    result.erase(
        std::unique(
            result.begin(),
            result.end(),
            [](
                const UsableDeviationEntry& a,
                const UsableDeviationEntry& b
            ) {
                return std::fabs(
                    a.headingDeg -
                    b.headingDeg
                ) <=
                    kHeadingEpsilonDeg;
            }
        ),
        result.end()
    );

    return result;
}

CompassDeviationResolution
BuildExactResult(
    const UsableDeviationEntry& entry,
    double normalizedHeadingDeg
)
{
    CompassDeviationResolution result;

    result.found = true;
    result.deviationDeg =
        entry.deviationDeg;

    result.normalizedHeadingDeg =
        normalizedHeadingDeg;

    result.lowerHeadingDeg =
        entry.headingDeg;

    result.upperHeadingDeg =
        entry.headingDeg;

    result.interpolationFraction =
        0.0;

    result.interpolated =
        false;

    return result;
}

}

CompassDeviationResolution
CompassDeviationResolver::Resolve(
    const std::vector<
        CompassDeviationEntry
    >& entries,
    double compassHeadingDeg
)
{
    CompassDeviationResolution result;

    if (!std::isfinite(
            compassHeadingDeg
        )) {

        return result;
    }

    const double heading =
        NormalizeHeadingDeg(
            compassHeadingDeg
        );

    result.normalizedHeadingDeg =
        heading;

    const std::vector<
        UsableDeviationEntry
    > points =
        BuildUsableEntries(
            entries
        );

    if (points.empty()) {
        return result;
    }

    for (
        const UsableDeviationEntry& point :
        points
    ) {
        if (
            std::fabs(
                heading -
                point.headingDeg
            ) <=
            kHeadingEpsilonDeg
        ) {
            return BuildExactResult(
                point,
                heading
            );
        }
    }

    if (points.size() < 2) {
        return result;
    }

    const auto upperIterator =
        std::upper_bound(
            points.begin(),
            points.end(),
            heading,
            [](
                double value,
                const UsableDeviationEntry& point
            ) {
                return
                    value <
                    point.headingDeg;
            }
        );

    const UsableDeviationEntry*
        lowerPoint = nullptr;

    const UsableDeviationEntry*
        upperPoint = nullptr;

    double lowerHeading =
        0.0;

    double upperHeading =
        0.0;

    if (upperIterator ==
        points.begin()) {

        lowerPoint =
            &points.back();

        upperPoint =
            &points.front();

        lowerHeading =
            lowerPoint->headingDeg -
            360.0;

        upperHeading =
            upperPoint->headingDeg;
    }
    else if (
        upperIterator ==
        points.end()
    ) {
        lowerPoint =
            &points.back();

        upperPoint =
            &points.front();

        lowerHeading =
            lowerPoint->headingDeg;

        upperHeading =
            upperPoint->headingDeg +
            360.0;
    }
    else {
        upperPoint =
            &(*upperIterator);

        lowerPoint =
            &(*std::prev(
                upperIterator
            ));

        lowerHeading =
            lowerPoint->headingDeg;

        upperHeading =
            upperPoint->headingDeg;
    }

    const double span =
        upperHeading -
        lowerHeading;

    if (
        !std::isfinite(span) ||
        span <=
            kHeadingEpsilonDeg
    ) {
        return result;
    }

    const double fraction =
        (heading - lowerHeading) /
        span;

    if (
        !std::isfinite(fraction)
    ) {
        return result;
    }

    result.found =
        true;

    result.normalizedHeadingDeg =
        heading;

    result.lowerHeadingDeg =
        lowerPoint->headingDeg;

    result.upperHeadingDeg =
        upperPoint->headingDeg;

    result.interpolationFraction =
        fraction;

    result.interpolated =
        true;

    result.deviationDeg =
        lowerPoint->deviationDeg +
        fraction *
            (
                upperPoint->deviationDeg -
                lowerPoint->deviationDeg
            );

    return result;
}

}
}
