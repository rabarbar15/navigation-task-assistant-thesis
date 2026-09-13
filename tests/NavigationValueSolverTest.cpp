#include "taskcreator/navigation/NavigationValueSolver.h"

#include "navigation/NavigationEngine.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(
    bool condition,
    const std::string& message
)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void RequireNear(
    double actual,
    double expected,
    double tolerance,
    const std::string& message
)
{
    if (std::fabs(actual - expected) >
        tolerance) {

        throw std::runtime_error(
            message +
            ": expected " +
            std::to_string(expected) +
            ", got " +
            std::to_string(actual)
        );
    }
}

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

task::GeoPoint TestStartPoint()
{
    return task::GeoPoint(
        55.668333,
        10.106667
    );
}

void TestSpeedAndDurationCalculateDistance()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.speedOverGroundKn =
        3.4;

    input.durationHours =
        2.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "SOG + duration should be valid"
    );

    Require(
        result.distanceNm.has_value(),
        "SOG + duration should calculate distance"
    );

    RequireNear(
        *result.distanceNm,
        8.16,
        1e-9,
        "Calculated distance is incorrect"
    );
}

void TestDistanceAndDurationCalculateSpeed()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.distanceNm =
        8.16;

    input.durationHours =
        2.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Distance + duration should be valid"
    );

    Require(
        result.speedOverGroundKn.has_value(),
        "Distance + duration should calculate SOG"
    );

    RequireNear(
        *result.speedOverGroundKn,
        3.4,
        1e-9,
        "Calculated SOG is incorrect"
    );
}

void TestDistanceAndSpeedCalculateDuration()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.distanceNm =
        8.16;

    input.speedOverGroundKn =
        3.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Distance + SOG should be valid"
    );

    Require(
        result.durationHours.has_value(),
        "Distance + SOG should calculate duration"
    );

    RequireNear(
        *result.durationHours,
        2.4,
        1e-9,
        "Calculated duration is incorrect"
    );
}

void TestInconsistentValuesAreRejected()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.distanceNm =
        10.0;

    input.speedOverGroundKn =
        5.0;

    input.durationHours =
        3.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InconsistentMotionValues,
        "Inconsistent values should be rejected"
    );

    RequireNear(
        result.consistencyExpectedDistanceNm,
        15.0,
        1e-9,
        "Expected consistency distance is incorrect"
    );

    RequireNear(
        result.consistencyDifferenceNm,
        5.0,
        1e-9,
        "Consistency difference is incorrect"
    );
}

void TestRoundedValuesAreAccepted()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.distanceNm =
        8.2;

    input.speedOverGroundKn =
        3.4;

    input.durationHours =
        2.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Reasonably rounded values should be accepted"
    );
}

void TestCourseAndDistanceCalculateEndPosition()
{
    const task::GeoPoint start =
        TestStartPoint();

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.courseDeg =
        320.0;

    input.distanceNm =
        8.16;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "COG + distance should be valid"
    );

    Require(
        result.endPoint.has_value(),
        "COG + distance should calculate end position"
    );

    const task::GeoPoint end =
        *result.endPoint;

    const double inverseDistance =
        task::NavigationEngine::
            RhumbDistanceNm(
                start,
                end
            );

    const double inverseCourse =
        task::NavigationEngine::
            RhumbBearingDeg(
                start,
                end
            );

    RequireNear(
        inverseDistance,
        8.16,
        0.001,
        "Projected rhumb distance is incorrect"
    );

    Require(
        AngularDifferenceDeg(
            inverseCourse,
            320.0
        ) < 0.01,
        "Projected rhumb course is incorrect"
    );
}

void TestInvalidCourseIsRejected()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.courseDeg =
        360.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InvalidCourse,
        "Course 360 should be rejected"
    );
}

void TestInvalidDistanceIsRejected()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.distanceNm =
        0.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InvalidDistance,
        "Zero distance should be rejected"
    );
}

void TestInvalidSpeedIsRejected()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.speedOverGroundKn =
        -1.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InvalidSpeedOverGround,
        "Negative SOG should be rejected"
    );
}

void TestInvalidDurationIsRejected()
{
    taskcreator::NavigationValueInput input;

    input.startPoint =
        TestStartPoint();

    input.durationHours =
        0.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InvalidDuration,
        "Zero duration should be rejected"
    );
}

void TestKnownEndCalculatesCourseAndDistance()
{
    const task::GeoPoint start =
        TestStartPoint();

    const task::GeoPoint end =
        task::NavigationEngine::
            ProjectRhumbPosition(
                start,
                320.0,
                8.16
            );

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.endPoint =
        end;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Known end should be valid"
    );

    Require(
        result.courseDeg.has_value(),
        "Known end should calculate COG"
    );

    Require(
        result.distanceNm.has_value(),
        "Known end should calculate distance"
    );

    Require(
        result.endPoint.has_value(),
        "Known end should be preserved"
    );

    Require(
        AngularDifferenceDeg(
            *result.courseDeg,
            320.0
        ) < 0.01,
        "Known end calculated wrong COG"
    );

    RequireNear(
        *result.distanceNm,
        8.16,
        0.001,
        "Known end calculated wrong distance"
    );
}

void TestKnownEndAndSpeedCalculateDuration()
{
    const task::GeoPoint start =
        TestStartPoint();

    const task::GeoPoint end =
        task::NavigationEngine::
            ProjectRhumbPosition(
                start,
                320.0,
                8.16
            );

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.endPoint =
        end;

    input.speedOverGroundKn =
        3.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Known end + SOG should be valid"
    );

    Require(
        result.durationHours.has_value(),
        "Known end + SOG should calculate duration"
    );

    RequireNear(
        *result.durationHours,
        2.4,
        0.001,
        "Known end + SOG calculated wrong duration"
    );
}

void TestKnownEndAndDurationCalculateSpeed()
{
    const task::GeoPoint start =
        TestStartPoint();

    const task::GeoPoint end =
        task::NavigationEngine::
            ProjectRhumbPosition(
                start,
                320.0,
                8.16
            );

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.endPoint =
        end;

    input.durationHours =
        2.4;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Known end + duration should be valid"
    );

    Require(
        result.speedOverGroundKn.has_value(),
        "Known end + duration should calculate SOG"
    );

    RequireNear(
        *result.speedOverGroundKn,
        3.4,
        0.001,
        "Known end + duration calculated wrong SOG"
    );
}

void TestKnownEndAcceptsRoundedGeometry()
{
    const task::GeoPoint start =
        TestStartPoint();

    const task::GeoPoint end =
        task::NavigationEngine::
            ProjectRhumbPosition(
                start,
                319.94,
                8.16
            );

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.endPoint =
        end;

    input.courseDeg =
        320.0;

    input.distanceNm =
        8.2;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::None,
        "Rounded geometry should be accepted"
    );
}

void TestKnownEndRejectsConflictingGeometry()
{
    const task::GeoPoint start =
        TestStartPoint();

    const task::GeoPoint end =
        task::NavigationEngine::
            ProjectRhumbPosition(
                start,
                320.0,
                8.16
            );

    taskcreator::NavigationValueInput input;

    input.startPoint =
        start;

    input.endPoint =
        end;

    input.courseDeg =
        270.0;

    input.distanceNm =
        20.0;

    const auto result =
        taskcreator::NavigationValueSolver::
            Solve(input);

    Require(
        result.error ==
            taskcreator::NavigationValueError::
                InconsistentGeometryValues,
        "Conflicting geometry should be rejected"
    );
}

}

int main()
{
    try {
        TestSpeedAndDurationCalculateDistance();
        TestDistanceAndDurationCalculateSpeed();
        TestDistanceAndSpeedCalculateDuration();

        TestInconsistentValuesAreRejected();
        TestRoundedValuesAreAccepted();

        TestCourseAndDistanceCalculateEndPosition();

        TestKnownEndCalculatesCourseAndDistance();
        TestKnownEndAndSpeedCalculateDuration();
        TestKnownEndAndDurationCalculateSpeed();
        TestKnownEndAcceptsRoundedGeometry();
        TestKnownEndRejectsConflictingGeometry();

        TestInvalidCourseIsRejected();
        TestInvalidDistanceIsRejected();
        TestInvalidSpeedIsRejected();
        TestInvalidDurationIsRejected();

        std::cout
            << "NavigationValueSolver tests passed"
            << std::endl;

        return EXIT_SUCCESS;
    }
    catch (const std::exception& error) {
        std::cerr
            << "NavigationValueSolver test failed: "
            << error.what()
            << std::endl;

        return EXIT_FAILURE;
    }
}
