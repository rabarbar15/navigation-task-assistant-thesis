#include "navigation/BearingIntersectionCalculator.h"
#include "navigation/NavigationEngine.h"
#include "task/SolutionValidator.h"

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

task::UserSolution MakeSolution(
    const task::GeoPoint& point
)
{
    task::UserSolution solution;

    solution.SetObservedPosition(
        task::Position(
            task::PositionType::
                ObservedPosition,
            point,
            "PO"
        )
    );

    return solution;
}

task::TaskStep MakeStep(
    const task::GeoPoint& reference
)
{
    task::TaskStep step;

    step.type =
        task::TaskStepType::BearingFix;

    step.toolHint =
        task::ToolHint::BearingFixTool;

    step.expectedPositionId =
        "pos-fix-001";

    step.hasExpectedPositionId =
        true;

    step.resolvedExpectedEnd =
        reference;

    step.hasResolvedExpectedEnd =
        true;

    step.toleranceM =
        100.0;

    step.hasToleranceM =
        true;

    step.isValid =
        true;

    return step;
}

task::BearingIntersectionResult
MakeIntersection(
    const task::GeoPoint& point
)
{
    task::BearingIntersectionResult result;

    result.point = point;
    result.crossingAngleDeg = 90.0;
    result.status =
        task::BearingIntersectionStatus::Ok;
    result.isValid = true;

    return result;
}

void TestCorrectLocalFixIsAccepted()
{
    const task::GeoPoint intersection(
        55.7,
        10.15
    );

    const auto result =
        task::SolutionValidator::
            ValidateBearingFix(
                MakeSolution(intersection),
                MakeStep(intersection),
                MakeIntersection(intersection)
            );

    Require(
        result.hasResult,
        "Valid bearing fix should have result"
    );

    Require(
        result.isCorrect,
        "Marker on intersection should pass"
    );

    Require(
        result.hasLocalErrorNm,
        "Local error should be available"
    );

    Require(
        result.localErrorNm < 0.001,
        "Local error should be close to zero"
    );
}

void TestGlobalOffsetDoesNotFailLocalFix()
{
    const task::GeoPoint intersection(
        55.7,
        10.15
    );

    const task::GeoPoint reference =
        task::NavigationEngine::
            ProjectRhumbPosition(
                intersection,
                90.0,
                1.0
            );

    const auto result =
        task::SolutionValidator::
            ValidateBearingFix(
                MakeSolution(intersection),
                MakeStep(reference),
                MakeIntersection(intersection)
            );

    Require(
        result.isCorrect,
        "Global offset should not reject "
        "a correctly plotted local intersection"
    );

    Require(
        result.hasGlobalErrorNm,
        "Global error should be diagnostic"
    );

    Require(
        result.globalErrorNm > 0.9,
        "Global offset should be about one NM"
    );
}

void TestMarkerAwayFromIntersectionFails()
{
    const task::GeoPoint intersection(
        55.7,
        10.15
    );

    const task::GeoPoint wrongPoint =
        task::NavigationEngine::
            ProjectRhumbPosition(
                intersection,
                90.0,
                1.0
            );

    const auto result =
        task::SolutionValidator::
            ValidateBearingFix(
                MakeSolution(wrongPoint),
                MakeStep(intersection),
                MakeIntersection(intersection)
            );

    Require(
        result.hasResult,
        "Wrong marker should still have result"
    );

    Require(
        !result.isCorrect,
        "Marker away from intersection "
        "should fail"
    );
}

void TestInvalidIntersectionCannotBeValidated()
{
    const task::GeoPoint point(
        55.7,
        10.15
    );

    task::BearingIntersectionResult
        intersection;

    const auto result =
        task::SolutionValidator::
            ValidateBearingFix(
                MakeSolution(point),
                MakeStep(point),
                intersection
            );

    Require(
        !result.hasResult,
        "Invalid source-line intersection "
        "should not produce a result"
    );
}

}

int main()
{
    try {
        TestCorrectLocalFixIsAccepted();
        TestGlobalOffsetDoesNotFailLocalFix();
        TestMarkerAwayFromIntersectionFails();
        TestInvalidIntersectionCannotBeValidated();

        std::cout
            << "BearingFixValidationTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (
        const std::exception& exception
    ) {
        std::cerr
            << "BearingFixValidationTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
