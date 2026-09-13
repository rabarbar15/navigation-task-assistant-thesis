#pragma once

#include <vector>

#include "task/TaskNavigationData.h"

namespace task {
namespace compass {

/*
 * Result of resolving compass deviation for one
 * compass heading.
 *
 * Deviation convention:
 *   east  = positive
 *   west  = negative
 */
struct CompassDeviationResolution {
    bool found = false;

    double deviationDeg = 0.0;

    /*
     * Requested heading normalized to [0, 360).
     */
    double normalizedHeadingDeg = 0.0;

    /*
     * Table headings used for the result.
     *
     * For an exact match both values are equal.
     * For wrap-around interpolation they may for
     * example be 350 and 0.
     */
    double lowerHeadingDeg = 0.0;
    double upperHeadingDeg = 0.0;

    /*
     * 0 = lower point
     * 1 = upper point
     */
    double interpolationFraction = 0.0;

    bool interpolated = false;
};


class CompassDeviationResolver {
public:
    static CompassDeviationResolution Resolve(
        const std::vector<
            CompassDeviationEntry
        >& entries,
        double compassHeadingDeg
    );
};

} // namespace compass
} // namespace task
