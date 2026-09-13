#include "navigation/BearingIntersectionCalculator.h"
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
        throw std::runtime_error(
            message
        );
    }
}

void RequireNear(
    double actual,
    double expected,
    double tolerance,
    const std::string& message
)
{
    if (std::fabs(
            actual - expected
        ) > tolerance) {

        throw std::runtime_error(
            message
        );
    }
}

task::BearingObservation MakeObservation(
    const std::string& id,
    const task::GeoPoint& origin,
    double lineCourseDeg
)
{
    task::BearingObservation observation;

    observation.id = id;
    observation.poiId =
        "poi-" + id;

    observation.origin = origin;

    observation.lineCourseDeg =
        lineCourseDeg;

    observation.observedBearingDeg =
        std::fmod(
            lineCourseDeg + 180.0,
            360.0
        );

    observation.direction =
        task::
        BearingObservationDirection::
            ToObject;

    observation.isValid = true;

    return observation;
}

void TestPerpendicularLinesIntersectAtTarget()
{
    const task::GeoPoint target(
        55.700000,
        10.150000
    );

    const task::GeoPoint firstOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                45.0,
                10.0
            );

    const task::GeoPoint secondOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                315.0,
                12.0
            );

    const auto first =
        MakeObservation(
            "obs-001",
            firstOrigin,
            225.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            secondOrigin,
            135.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        result.isValid,
        "Perpendicular bearing lines "
        "should produce an intersection"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::Ok,
        "Valid intersection should have "
        "status Ok"
    );

    const double errorNm =
        task::NavigationEngine::
            DistanceNm(
                result.point,
                target
            );

    Require(
        errorNm < 0.01,
        "Calculated intersection should "
        "be close to the expected target"
    );

    RequireNear(
        result.crossingAngleDeg,
        90.0,
        0.001,
        "Crossing angle should be 90 degrees"
    );
}

void TestNearlyParallelLinesAreRejected()
{
    const auto first =
        MakeObservation(
            "obs-001",
            task::GeoPoint(
                55.0,
                10.0
            ),
            10.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            task::GeoPoint(
                55.1,
                10.1
            ),
            15.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "Nearly parallel lines should "
        "be rejected"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::
                InsufficientCrossingAngle,
        "Nearly parallel lines should report "
        "insufficient crossing angle"
    );

    RequireNear(
        result.crossingAngleDeg,
        5.0,
        0.001,
        "Crossing angle should be five degrees"
    );
}

void TestSameObservationIsRejected()
{
    const auto first =
        MakeObservation(
            "obs-001",
            task::GeoPoint(
                55.0,
                10.0
            ),
            45.0
        );

    auto second =
        MakeObservation(
            "obs-001",
            task::GeoPoint(
                55.1,
                10.1
            ),
            135.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "One observation cannot be used twice"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::
                SameObservation,
        "Duplicate observation should report "
        "SameObservation"
    );
}

void TestInvalidObservationIsRejected()
{
    auto first =
        MakeObservation(
            "obs-001",
            task::GeoPoint(
                55.0,
                10.0
            ),
            45.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            task::GeoPoint(
                55.1,
                10.1
            ),
            135.0
        );

    first.isValid = false;

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "Invalid observation should "
        "be rejected"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::
                InvalidObservation,
        "Invalid observation should report "
        "InvalidObservation"
    );
}

void TestIntersectionBehindSecondObservationIsRejected()
{
    const task::GeoPoint target(
        55.700000,
        10.150000
    );

    const task::GeoPoint firstOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                45.0,
                10.0
            );

    const task::GeoPoint secondOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                315.0,
                12.0
            );

    const auto first =
        MakeObservation(
            "obs-001",
            firstOrigin,
            225.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            secondOrigin,
            315.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "Intersection behind an observation "
        "must be rejected"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::
                IntersectionBehindObservation,
        "Intersection behind a ray should "
        "have the dedicated status"
    );

    Require(
        !result.isBehindFirstObservation,
        "Intersection should be in front of "
        "the first observation"
    );

    Require(
        result.isBehindSecondObservation,
        "Intersection should be behind the "
        "second observation"
    );

    Require(
        result.firstRayParameter > 0.0,
        "First ray parameter should be positive"
    );

    Require(
        result.secondRayParameter < 0.0,
        "Second ray parameter should be negative"
    );

    RequireNear(
        result.crossingAngleDeg,
        90.0,
        0.001,
        "Supporting lines should still cross "
        "at ninety degrees"
    );
}

void TestIntersectionBehindBothObservationsIsRejected()
{
    const task::GeoPoint target(
        55.700000,
        10.150000
    );

    const task::GeoPoint firstOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                45.0,
                10.0
            );

    const task::GeoPoint secondOrigin =
        task::NavigationEngine::
            ProjectRhumbPosition(
                target,
                315.0,
                12.0
            );

    const auto first =
        MakeObservation(
            "obs-001",
            firstOrigin,
            45.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            secondOrigin,
            315.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "Intersection behind both observations "
        "must be rejected"
    );

    Require(
        result.status ==
            task::
            BearingIntersectionStatus::
                IntersectionBehindObservation,
        "Intersection behind both rays should "
        "have the dedicated status"
    );

    Require(
        result.isBehindFirstObservation,
        "Intersection should be behind the "
        "first observation"
    );

    Require(
        result.isBehindSecondObservation,
        "Intersection should be behind the "
        "second observation"
    );
}

void TestOppositeCoursesDescribeParallelLines()
{
    const auto first =
        MakeObservation(
            "obs-001",
            task::GeoPoint(
                55.0,
                10.0
            ),
            0.0
        );

    const auto second =
        MakeObservation(
            "obs-002",
            task::GeoPoint(
                55.1,
                10.1
            ),
            180.0
        );

    const auto result =
        task::
        BearingIntersectionCalculator::
            Calculate(
                first,
                second
            );

    Require(
        !result.isValid,
        "Opposite courses describe "
        "parallel line orientations"
    );

    RequireNear(
        result.crossingAngleDeg,
        0.0,
        0.001,
        "Opposite courses should have "
        "zero line crossing angle"
    );
}

}

int main()
{
    try {
        TestPerpendicularLinesIntersectAtTarget();
        TestNearlyParallelLinesAreRejected();
        TestSameObservationIsRejected();
        TestInvalidObservationIsRejected();
        TestIntersectionBehindSecondObservationIsRejected();
        TestIntersectionBehindBothObservationsIsRejected();
        TestOppositeCoursesDescribeParallelLines();

        std::cout
            << "BearingIntersectionCalculatorTest: "
            << "PASS\n";

        return EXIT_SUCCESS;
    } catch (
        const std::exception& exception
    ) {
        std::cerr
            << "BearingIntersectionCalculatorTest: "
            << "FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
