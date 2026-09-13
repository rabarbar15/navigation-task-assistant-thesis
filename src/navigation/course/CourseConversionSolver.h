#pragma once

#include "navigation/GeoPoint.h"
#include "task/TaskNavigationData.h"

namespace task {
namespace course {

enum class CourseConversionError {
    None,

    InvalidCompassCourse,
    InvalidCourseThroughWater,
    InvalidWindDirection,

    CompassDeviationUnavailable,
    CompassCourseUnavailable,

    MagneticVariationUnavailable,

    LeewayUnavailable,
    LeewayReverseAmbiguous
};


struct CourseConversionResult {
    CourseConversionError error =
        CourseConversionError::None;

    /*
     * KK - compass course.
     */
    double compassCourseDeg = 0.0;

    /*
     * East positive, west negative.
     */
    double compassDeviationDeg = 0.0;

    /*
     * KM - magnetic course.
     */
    double magneticCourseDeg = 0.0;

    /*
     * East positive, west negative.
     */
    double magneticVariationDeg = 0.0;

    /*
     * KR - true course.
     */
    double trueCourseDeg = 0.0;

    /*
     * Optional leeway part of the chain.
     */
    bool hasLeeway = false;

    /*
     * TRUE direction FROM which wind blows.
     */
    double windFromDeg = 0.0;

    double relativeWindAngleDeg = 0.0;
    double leewayMagnitudeDeg = 0.0;

    /*
     * Signed correction:
     *
     * KDw = KR + leewayCorrectionDeg
     */
    double leewayCorrectionDeg = 0.0;

    /*
     * KDw - course through water.
     */
    double courseThroughWaterDeg = 0.0;

    bool IsValid() const
    {
        return
            error ==
            CourseConversionError::None;
    }
};


class CourseConversionSolver {
public:
    /*
     * Partial forward conversion:
     *
     * KK
     *  ↓ compass deviation
     * KM
     *
     * This operation deliberately does NOT require
     * position, year or magnetic-variation data.
     */
    static CourseConversionResult
    FromCompassCourseToMagnetic(
        const TaskNavigationData& navigation,
        double compassCourseDeg
    );


    /*
     * Existing basic forward conversion:
     *
     * KK -> KM -> KR
     */
    static CourseConversionResult
    FromCompassCourse(
        const TaskNavigationData& navigation,
        double compassCourseDeg,
        const GeoPoint& position,
        double decimalYear
    );


    /*
     * Full forward conversion:
     *
     * KK
     *  ↓ deviation
     * KM
     *  ↓ magnetic variation
     * KR
     *  ↓ leeway
     * KDw
     */
    static CourseConversionResult
    FromCompassCourseWithWind(
        const TaskNavigationData& navigation,
        double compassCourseDeg,
        const GeoPoint& position,
        double decimalYear,
        double windFromDeg
    );


    /*
     * Reverse conversion:
     *
     * KDw
     *  ↓ reverse leeway
     * KR
     *  ↓ reverse magnetic variation
     * KM
     *  ↓ solve deviation-dependent KK
     * KK
     *
     * Compass deviation depends on KK itself, so the
     * last operation is solved numerically instead of
     * treating deviation as a fixed correction.
     */
    static CourseConversionResult
    FromCourseThroughWater(
        const TaskNavigationData& navigation,
        double courseThroughWaterDeg,
        const GeoPoint& position,
        double decimalYear,
        double windFromDeg
    );
};

} // namespace course
} // namespace task
