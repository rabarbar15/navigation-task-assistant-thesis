#pragma once

#include "task/TaskNavigationData.h"

namespace task {
namespace leeway {

enum class PointOfSail {
    None,
    CloseHauled,
    BeamReach,
    BroadReach,
    Running
};


enum class WindSide {
    Centerline,
    Port,
    Starboard
};


struct LeewayResolution {
    bool found = false;

    PointOfSail pointOfSail =
        PointOfSail::None;

    WindSide windSide =
        WindSide::Centerline;

    /*
     * Normalized inputs.
     */
    double trueCourseDeg = 0.0;
    double windFromDeg = 0.0;

    /*
     * Signed relative wind angle measured from
     * the vessel's bow:
     *
     *   positive -> wind source on starboard
     *   negative -> wind source on port
     *
     * Range: [-180, 180].
     */
    double signedRelativeWindDeg = 0.0;

    /*
     * Absolute relative wind angle used to select
     * the task's leeway range.
     *
     * Range: [0, 180].
     */
    double relativeWindAngleDeg = 0.0;

    /*
     * Magnitude stored by the task's leeway table.
     */
    double leewayMagnitudeDeg = 0.0;

    /*
     * Correction added to KR to obtain KDw.
     *
     * Wind from starboard -> negative correction.
     * Wind from port      -> positive correction.
     */
    double correctionDeg = 0.0;

    /*
     * KDw - course through water.
     */
    double courseThroughWaterDeg = 0.0;
};


class LeewayResolver {
public:
    /*
     * Resolve:
     *
     *     KR + wind-from direction
     *          ↓
     *     relative wind angle
     *          ↓
     *     point of sail
     *          ↓
     *     signed leeway
     *          ↓
     *         KDw
     *
     * windFromDeg is the TRUE direction FROM which
     * the wind is blowing.
     */
    static LeewayResolution Resolve(
        const LeewayData& leeway,
        double trueCourseDeg,
        double windFromDeg
    );
};

} // namespace leeway
} // namespace task
