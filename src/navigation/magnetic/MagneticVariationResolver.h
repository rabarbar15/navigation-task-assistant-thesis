#pragma once

#include <cstddef>
#include <vector>

#include "navigation/GeoPoint.h"
#include "task/TaskNavigationData.h"

namespace task {
namespace magnetic {

struct MagneticVariationResolution {
    bool found = false;

    std::size_t entryIndex = 0;

    double distanceNm = 0.0;

    /*
     * Magnetic variation evaluated for the requested year.
     *
     * East is positive, west is negative.
     */
    double variationDeg = 0.0;
};

class MagneticVariationResolver {
public:
    /*
     * Selects the magnetic-variation area applicable to
     * `position`.
     *
     * Rules:
     *
     * - invalid entries are ignored,
     * - the position must lie within entry.rangeNm,
     * - if multiple areas overlap, the nearest centre wins,
     * - if distances are equal, the earlier list entry wins,
     * - the returned variation is adjusted from baseYear
     *   using annualChangeDeg.
     */
    static MagneticVariationResolution Resolve(
        const std::vector<MagneticVariationEntry>& entries,
        const GeoPoint& position,
        double decimalYear
    );
};

} // namespace magnetic
} // namespace task
