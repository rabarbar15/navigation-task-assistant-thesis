#include "navigation/magnetic/MagneticVariationResolver.h"

#include "navigation/NavigationEngine.h"

#include <cmath>
#include <limits>

namespace task {
namespace magnetic {

namespace {

constexpr double kDistanceEpsilonNm =
    1e-9;

bool IsValidPosition(
    const GeoPoint& point
)
{
    return
        std::isfinite(point.lat) &&
        std::isfinite(point.lon) &&
        point.lat >= -90.0 &&
        point.lat <= 90.0 &&
        point.lon >= -180.0 &&
        point.lon <= 180.0;
}

bool IsUsableEntry(
    const MagneticVariationEntry& entry
)
{
    return
        entry.isValid &&
        std::isfinite(entry.baseDeg) &&
        std::isfinite(entry.annualChangeDeg) &&
        std::isfinite(entry.lat) &&
        std::isfinite(entry.lon) &&
        std::isfinite(entry.rangeNm) &&
        entry.baseYear > 0 &&
        entry.lat >= -90.0 &&
        entry.lat <= 90.0 &&
        entry.lon >= -180.0 &&
        entry.lon <= 180.0 &&
        entry.rangeNm >= 0.0;
}

double VariationAtYear(
    const MagneticVariationEntry& entry,
    double decimalYear
)
{
    const double elapsedYears =
        decimalYear -
        static_cast<double>(
            entry.baseYear
        );

    return
        entry.baseDeg +
        elapsedYears *
            entry.annualChangeDeg;
}

}

MagneticVariationResolution
MagneticVariationResolver::Resolve(
    const std::vector<MagneticVariationEntry>& entries,
    const GeoPoint& position,
    double decimalYear
)
{
    MagneticVariationResolution result;

    if (!IsValidPosition(position) ||
        !std::isfinite(decimalYear)) {

        return result;
    }

    double bestDistanceNm =
        std::numeric_limits<double>::infinity();

    for (std::size_t index = 0;
         index < entries.size();
         ++index) {

        const MagneticVariationEntry& entry =
            entries[index];

        if (!IsUsableEntry(entry)) {
            continue;
        }

        const GeoPoint centre{
            entry.lat,
            entry.lon
        };

        const double distanceNm =
            NavigationEngine::DistanceNm(
                position,
                centre
            );

        if (!std::isfinite(distanceNm)) {
            continue;
        }

        if (distanceNm >
            entry.rangeNm +
                kDistanceEpsilonNm) {

            continue;
        }

        if (result.found &&
            distanceNm >=
                bestDistanceNm -
                    kDistanceEpsilonNm) {

            continue;
        }

        result.found = true;

        result.entryIndex =
            index;

        result.distanceNm =
            distanceNm;

        result.variationDeg =
            VariationAtYear(
                entry,
                decimalYear
            );

        bestDistanceNm =
            distanceNm;
    }

    return result;
}

}
}
