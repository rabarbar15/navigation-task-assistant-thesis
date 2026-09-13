#include "taskcreator/navigation/NavigationValueSolver.h"

#include "navigation/NavigationEngine.h"

#include <cmath>

namespace {

double AngularDifferenceDeg(
    double a,
    double b
)
{
    double difference =
        std::fmod(
            std::fabs(a - b),
            360.0
        );

    if (difference > 180.0) {
        difference =
            360.0 - difference;
    }

    return difference;
}

bool IsValidPoint(
    const task::GeoPoint& point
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

}

namespace taskcreator {

NavigationValueResult NavigationValueSolver::Solve(
    const NavigationValueInput& input
)
{
    NavigationValueResult result;

    result.courseDeg =
        input.courseDeg;

    result.distanceNm =
        input.distanceNm;

    result.speedOverGroundKn =
        input.speedOverGroundKn;

    result.durationHours =
        input.durationHours;

    if (result.courseDeg.has_value()) {
        const double value =
            *result.courseDeg;

        if (!std::isfinite(value) ||
            value < 0.0 ||
            value >= 360.0) {

            result.error =
                NavigationValueError::
                    InvalidCourse;

            return result;
        }
    }

    if (result.distanceNm.has_value()) {
        const double value =
            *result.distanceNm;

        if (!std::isfinite(value) ||
            value <= 0.0) {

            result.error =
                NavigationValueError::
                    InvalidDistance;

            return result;
        }
    }

    if (result.speedOverGroundKn.has_value()) {
        const double value =
            *result.speedOverGroundKn;

        if (!std::isfinite(value) ||
            value <= 0.0) {

            result.error =
                NavigationValueError::
                    InvalidSpeedOverGround;

            return result;
        }
    }

    if (result.durationHours.has_value()) {
        const double value =
            *result.durationHours;

        if (!std::isfinite(value) ||
            value <= 0.0) {

            result.error =
                NavigationValueError::
                    InvalidDuration;

            return result;
        }
    }

    if (input.endPoint.has_value()) {
        const task::GeoPoint& endPoint =
            *input.endPoint;

        if (!IsValidPoint(endPoint)) {
            result.error =
                NavigationValueError::
                    InvalidEndPosition;

            return result;
        }

        const double geometryDistanceNm =
            task::NavigationEngine::
                RhumbDistanceNm(
                    input.startPoint,
                    endPoint
                );

        const double geometryCourseDeg =
            task::NavigationEngine::
                RhumbBearingDeg(
                    input.startPoint,
                    endPoint
                );

        if (!std::isfinite(geometryDistanceNm) ||
            geometryDistanceNm <= 0.0 ||
            !std::isfinite(geometryCourseDeg)) {

            result.error =
                NavigationValueError::
                    InvalidEndPosition;

            return result;
        }

        result.geometryExpectedCourseDeg =
            geometryCourseDeg;

        result.geometryExpectedDistanceNm =
            geometryDistanceNm;

        if (input.courseDeg.has_value()) {
            result.geometryCourseDifferenceDeg =
                AngularDifferenceDeg(
                    *input.courseDeg,
                    geometryCourseDeg
                );

            if (result.geometryCourseDifferenceDeg >
                1.0) {

                result.error =
                    NavigationValueError::
                        InconsistentGeometryValues;

                return result;
            }
        }
        else {
            result.courseDeg =
                geometryCourseDeg;
        }

        if (input.distanceNm.has_value()) {
            result.geometryDistanceDifferenceNm =
                std::fabs(
                    *input.distanceNm -
                    geometryDistanceNm
                );

            double geometryToleranceNm =
                geometryDistanceNm *
                0.01;

            if (geometryToleranceNm < 0.05) {
                geometryToleranceNm = 0.05;
            }

            if (result.geometryDistanceDifferenceNm >
                geometryToleranceNm) {

                result.error =
                    NavigationValueError::
                        InconsistentGeometryValues;

                return result;
            }
        }
        else {
            result.distanceNm =
                geometryDistanceNm;
        }

        result.endPoint =
            endPoint;
    }

    if (result.distanceNm.has_value() &&
        input.speedOverGroundKn.has_value() &&
        input.durationHours.has_value()) {

        const double expectedDistanceNm =
            *input.speedOverGroundKn *
            *input.durationHours;

        const double differenceNm =
            std::fabs(
                *result.distanceNm -
                expectedDistanceNm
            );

        double toleranceNm =
            expectedDistanceNm *
            0.01;

        if (toleranceNm < 0.05) {
            toleranceNm = 0.05;
        }

        if (differenceNm > toleranceNm) {
            result.error =
                NavigationValueError::
                    InconsistentMotionValues;

            result.consistencyExpectedDistanceNm =
                expectedDistanceNm;

            result.consistencyDifferenceNm =
                differenceNm;

            return result;
        }
    }

    if (!result.distanceNm.has_value() &&
        result.speedOverGroundKn.has_value() &&
        result.durationHours.has_value()) {

        result.distanceNm =
            *result.speedOverGroundKn *
            *result.durationHours;
    }

    if (!result.speedOverGroundKn.has_value() &&
        result.distanceNm.has_value() &&
        result.durationHours.has_value()) {

        result.speedOverGroundKn =
            *result.distanceNm /
            *result.durationHours;
    }

    if (!result.durationHours.has_value() &&
        result.distanceNm.has_value() &&
        result.speedOverGroundKn.has_value()) {

        result.durationHours =
            *result.distanceNm /
            *result.speedOverGroundKn;
    }

    if (!result.endPoint.has_value() &&
        result.courseDeg.has_value() &&
        result.distanceNm.has_value()) {

        const task::GeoPoint point =
            task::NavigationEngine::
                ProjectRhumbPosition(
                    input.startPoint,
                    *result.courseDeg,
                    *result.distanceNm
                );

        if (!std::isfinite(point.lat) ||
            !std::isfinite(point.lon) ||
            point.lat < -90.0 ||
            point.lat > 90.0 ||
            point.lon < -180.0 ||
            point.lon > 180.0) {

            result.error =
                NavigationValueError::
                    InvalidCalculatedPosition;

            return result;
        }

        result.endPoint =
            point;
    }

    return result;
}

}
