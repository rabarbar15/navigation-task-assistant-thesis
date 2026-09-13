#include "task/TaskSession.h"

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

task::TaskStep MakePositionStep(
    const std::string& id,
    const task::GeoPoint& expectedPoint
)
{
    task::TaskStep step;

    step.id = id;

    step.type =
        task::TaskStepType::
            PositionMarker;

    step.toolHint =
        task::ToolHint::
            PositionMarkerTool;

    step.title =
        wxString::FromUTF8(
            id.c_str()
        );

    step.instruction =
        "Mark the expected position.";

    step.expectedPositionId =
        "pos-001";

    step.hasExpectedPositionId =
        true;

    step.resolvedExpectedEnd =
        expectedPoint;

    step.hasResolvedExpectedEnd =
        true;

    step.toleranceM =
        2000.0;

    step.hasToleranceM =
        true;

    step.isValid =
        true;

    return step;
}

task::Position MakeObservedPosition(
    double lat,
    double lon
)
{
    task::Position position;

    position.point =
        task::GeoPoint(
            lat,
            lon
        );

    position.isValid =
        true;

    return position;
}

task::MagneticVariationEntry
MakeMagneticVariationEntry(
    double lat,
    double lon,
    double rangeNm,
    double variationDeg
)
{
    task::MagneticVariationEntry entry;

    entry.lat = lat;
    entry.lon = lon;
    entry.rangeNm = rangeNm;

    entry.baseDeg = variationDeg;
    entry.baseYear = 2026;
    entry.annualChangeDeg = 0.0;

    entry.isValid = true;

    return entry;
}

task::CompassDeviationEntry
MakeCompassDeviationEntry(
    double headingDeg,
    double deviationDeg
)
{
    task::CompassDeviationEntry entry;

    entry.headingDeg =
        headingDeg;

    entry.deviationDeg =
        deviationDeg;

    return entry;
}

task::TaskStep
MakeMagneticVariationCalculationStep()
{
    task::TaskStep step;

    step.id =
        "step-magnetic-variation";

    step.type =
        task::TaskStepType::
            CalculationForm;

    step.toolHint =
        task::ToolHint::
            CalculationFormTool;

    step.title =
        "Calculate magnetic variation";

    step.instruction =
        "Enter magnetic variation.";

    task::CalculationExpectedValue expected;

    expected.id =
        "magnetic-variation";

    expected.label =
        "Magnetic variation";

    expected.unit =
        "deg";

    expected.valueType =
        task::CalculationValueType::
            AngularCorrection;

    expected.value =
        999.0;

    expected.tolerance =
        0.01;

    expected.source =
        task::
            CalculationExpectedValueSource::
                MagneticVariation;

    expected.magneticVariationPositionId =
        "pos-001";

    expected.magneticVariationYear =
        2026.0;

    expected.isValid =
        true;

    step.expectedValues.push_back(
        expected
    );

    step.isValid =
        true;

    return step;
}

task::CalculationAnswer
MakeMagneticVariationAnswer(
    double value
)
{
    task::CalculationAnswer answer;

    answer.id =
        "magnetic-variation";

    answer.label =
        "Magnetic variation";

    answer.unit =
        "deg";

    answer.value =
        value;

    answer.isValid =
        true;

    return answer;
}

task::TaskStep
MakeCourseConversionCalculationStep()
{
    task::TaskStep step;

    step.id =
        "step-course-conversion";

    step.type =
        task::TaskStepType::
            CalculationForm;

    step.toolHint =
        task::ToolHint::
            CalculationFormTool;

    step.title =
        "Calculate true course";

    step.instruction =
        "Convert KK to KR.";

    task::CalculationExpectedValue expected;

    expected.id =
        "kr";

    expected.label =
        "KR";

    expected.unit =
        "deg";

    expected.valueType =
        task::CalculationValueType::
            CourseBearing;

    expected.value =
        999.0;

    expected.tolerance =
        0.001;

    expected.source =
        task::
            CalculationExpectedValueSource::
                CourseConversion;

    expected.courseConversionCompassCourseDeg =
        66.0;

    expected.courseConversionPositionId =
        "pos-001";

    expected.courseConversionYear =
        2021.0;

    expected.courseConversionOutput =
        task::CourseConversionOutput::
            TrueCourse;

    expected.isValid =
        true;

    step.expectedValues.push_back(
        expected
    );

    step.isValid =
        true;

    return step;
}

task::CalculationAnswer
MakeCourseConversionAnswer(
    double value
)
{
    task::CalculationAnswer answer;

    answer.id =
        "kr";

    answer.label =
        "KR";

    answer.unit =
        "deg";

    answer.value =
        value;

    answer.isValid =
        true;

    return answer;
}

void TestAcceptedPositionCannotBeOverwritten()
{
    const task::GeoPoint expectedPoint(
        55.5,
        10.5
    );

    task::TaskDefinition definition;

    task::SolutionPosition expectedPosition;

    expectedPosition.id =
        "pos-001";

    expectedPosition.label =
        "Original accepted position";

    expectedPosition.point =
        expectedPoint;

    expectedPosition.isValid =
        true;

    definition.solution.positions.push_back(
        expectedPosition
    );

    definition.steps.push_back(
        MakePositionStep(
            "step-001",
            expectedPoint
        )
    );

    definition.steps.push_back(
        MakePositionStep(
            "step-002",
            expectedPoint
        )
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    const task::Position firstAttempt =
        MakeObservedPosition(
            55.5,
            10.5
        );

    session.SetObservedPosition(
        firstAttempt
    );

    Require(
        session.CanGoToNextStep(),
        "First position should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "First position should be accepted"
    );

    Require(
        session.GetAcceptedStepResults().size() ==
            1,
        "Exactly one accepted result was expected"
    );

    const task::Position* acceptedBefore =
        session.GetAcceptedPosition(
            "pos-001"
        );

    Require(
        acceptedBefore != nullptr,
        "Accepted position should exist"
    );

    Require(
        std::abs(
            acceptedBefore->point.lat -
            firstAttempt.point.lat
        ) < 1e-12,
        "Unexpected accepted latitude"
    );

    const task::Position secondAttempt =
        MakeObservedPosition(
            55.501,
            10.5
        );

    session.SetObservedPosition(
        secondAttempt
    );

    Require(
        session.CanGoToNextStep(),
        "Second attempt should pass geometric validation"
    );

    Require(
        !session.GoToNextStep(),
        "TaskSession should reject overwriting "
        "an accepted position ID"
    );

    Require(
        session.GetAcceptedStepResults().size() ==
            1,
        "Rejected overwrite must not add history"
    );

    const task::Position* acceptedAfter =
        session.GetAcceptedPosition(
            "pos-001"
        );

    Require(
        acceptedAfter != nullptr,
        "Original accepted position should remain"
    );

    Require(
        std::abs(
            acceptedAfter->point.lat -
            firstAttempt.point.lat
        ) < 1e-12,
        "Original accepted position was overwritten"
    );

    Require(
        session.GetCurrentStepIndex() ==
            1,
        "Session should remain on the conflicting step"
    );

    Require(
        !session.IsTaskCompleted(),
        "Rejected overwrite must not complete the task"
    );
}

void TestIndependentModeAcceptsIncorrectResult()
{
    const task::GeoPoint expectedPoint(
        55.5,
        10.5
    );

    task::TaskDefinition definition;

    task::SolutionPosition expectedPosition;
    expectedPosition.id =
        "pos-001";

    expectedPosition.label =
        "Reference position";

    expectedPosition.point =
        expectedPoint;

    expectedPosition.isValid =
        true;

    definition.solution.positions.push_back(
        expectedPosition
    );

    definition.steps.push_back(
        MakePositionStep(
            "step-independent",
            expectedPoint
        )
    );

    definition.steps.back().showResultLabel =
        true;

    definition.steps.back().resultLabel =
        "Student PZ";

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    const task::Position incorrectAttempt =
        MakeObservedPosition(
            55.55,
            10.5
        );

    session.SetObservedPosition(
        incorrectAttempt
    );

    const task::ValidationResult guidedValidation =
        session.GetLastValidation();

    Require(
        guidedValidation.hasResult,
        "Incorrect attempt should still count as a result"
    );

    Require(
        !guidedValidation.isCorrect,
        "Test setup error: attempt should be outside tolerance"
    );

    Require(
        session.GetProgressionPolicy() ==
            task::StepProgressionPolicy::
                RequireCorrectResult,
        "Guided progression should remain the default"
    );

    Require(
        !session.CanGoToNextStep(),
        "Guided mode must block an incorrect result"
    );

    session.SetProgressionPolicy(
        task::StepProgressionPolicy::
            RequireResult
    );

    Require(
        session.CanGoToNextStep(),
        "Independent mode should allow an incorrect result"
    );

    Require(
        session.GoToNextStep(),
        "Independent mode should commit the incorrect result"
    );

    Require(
        session.IsTaskCompleted(),
        "Single-step independent task should be completed"
    );

    const auto& history =
        session.GetAcceptedStepResults();

    Require(
        history.size() == 1,
        "Independent mode should create one history entry"
    );

    Require(
        history.front().validation.hasResult,
        "Committed result should preserve validation state"
    );

    Require(
        !history.front().validation.isCorrect,
        "Committed result should preserve failed validation"
    );

    Require(
        history.front().hasAcceptedPosition,
        "Committed result should contain the user position"
    );

    Require(
        std::abs(
            history.front()
                .acceptedPosition
                .point
                .lat -
            incorrectAttempt.point.lat
        ) < 1e-12,
        "History should preserve the incorrect user latitude"
    );

    Require(
        std::abs(
            history.front()
                .acceptedPosition
                .point
                .lon -
            incorrectAttempt.point.lon
        ) < 1e-12,
        "History should preserve the incorrect user longitude"
    );

    const task::Position* acceptedPosition =
        session.GetAcceptedPosition(
            "pos-001"
        );

    Require(
        acceptedPosition != nullptr,
        "Independent result should be available to later steps"
    );

    Require(
        acceptedPosition->label ==
            "Student PZ",
        "Accepted label should come from TaskStep"
    );

    Require(
        std::abs(
            acceptedPosition->point.lat -
            incorrectAttempt.point.lat
        ) < 1e-12,
        "Accepted position map should contain the user's result"
    );

    Require(
        std::abs(
            acceptedPosition->point.lon -
            incorrectAttempt.point.lon
        ) < 1e-12,
        "Accepted position map should preserve longitude"
    );
}

void TestIndependentModePropagatesIncorrectPositionToLockedStart()
{

    const task::GeoPoint expectedStart(
        55.5,
        10.5
    );

    const task::GeoPoint expectedEnd(
        55.5,
        10.6
    );

    task::TaskDefinition definition;

    task::SolutionPosition startReference;
    startReference.id =
        "pos-001";

    startReference.label =
        "Reference start";

    startReference.point =
        expectedStart;

    startReference.isValid =
        true;

    task::SolutionPosition endReference;
    endReference.id =
        "pos-002";

    endReference.label =
        "Reference DR end";

    endReference.point =
        expectedEnd;

    endReference.isValid =
        true;

    definition.solution.positions = {
        startReference,
        endReference
    };

    task::SolutionLeg referenceLeg;
    referenceLeg.id =
        "leg-001";

    referenceLeg.fromPositionId =
        "pos-001";

    referenceLeg.toPositionId =
        "pos-002";

    referenceLeg.courseOverGroundDeg =
        90.0;

    referenceLeg.hasCourseOverGroundDeg =
        true;

    referenceLeg.distanceNm =
        3.0;

    referenceLeg.hasDistanceNm =
        true;

    referenceLeg.isValid =
        true;

    definition.solution.legs.push_back(
        referenceLeg
    );

    definition.steps.push_back(
        MakePositionStep(
            "step-position",
            expectedStart
        )
    );

    task::TaskStep drStep;

    drStep.id =
        "step-dr";

    drStep.type =
        task::TaskStepType::
            DeadReckoningLeg;

    drStep.toolHint =
        task::ToolHint::
            CourseLineTool;

    drStep.title =
        "Continue from accepted position";

    drStep.instruction =
        "Plot the next course line.";

    drStep.expectedLegId =
        "leg-001";

    drStep.hasExpectedLegId =
        true;

    drStep.expectedPositionId =
        "pos-002";

    drStep.hasExpectedPositionId =
        true;

    drStep.lockedStartPositionId =
        "pos-001";

    drStep.hasLockedStartPositionId =
        true;

    drStep.resolvedExpectedStart =
        expectedStart;

    drStep.hasResolvedExpectedStart =
        true;

    drStep.resolvedExpectedEnd =
        expectedEnd;

    drStep.hasResolvedExpectedEnd =
        true;

    drStep.expectedCourseDeg =
        90.0;

    drStep.hasExpectedCourseDeg =
        true;

    drStep.expectedDistanceNm =
        3.0;

    drStep.hasExpectedDistanceNm =
        true;

    drStep.toleranceM =
        2000.0;

    drStep.hasToleranceM =
        true;

    drStep.isValid =
        true;

    definition.steps.push_back(
        drStep
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    session.SetProgressionPolicy(
        task::StepProgressionPolicy::
            RequireResult
    );

    const task::Position incorrectStart =
        MakeObservedPosition(
            55.55,
            10.5
        );

    session.SetObservedPosition(
        incorrectStart
    );

    const task::ValidationResult validation =
        session.GetLastValidation();

    Require(
        validation.hasResult,
        "Incorrect start should still be a usable result"
    );

    Require(
        !validation.isCorrect,
        "Propagation test requires an incorrect Step 1 result"
    );

    Require(
        session.CanGoToNextStep(),
        "Independent should allow committing incorrect start"
    );

    Require(
        session.GoToNextStep(),
        "Independent should commit incorrect start"
    );

    Require(
        !session.IsTaskCompleted(),
        "DR step should now be active"
    );

    Require(
        session.GetCurrentStepIndex() == 1,
        "Expected DR step after committing start"
    );

    const task::Position* acceptedStart =
        session.GetAcceptedPosition(
            "pos-001"
        );

    Require(
        acceptedStart != nullptr,
        "Incorrect student start was not committed"
    );

    Require(
        std::abs(
            acceptedStart->point.lat -
            incorrectStart.point.lat
        ) < 1e-12 &&
        std::abs(
            acceptedStart->point.lon -
            incorrectStart.point.lon
        ) < 1e-12,
        "Committed position differs from student result"
    );

    const task::Position* lockedStart =
        session.GetCurrentStepLockedStartPosition();

    Require(
        lockedStart != nullptr,
        "Independent DR locked start is missing"
    );

    Require(
        std::abs(
            lockedStart->point.lat -
            incorrectStart.point.lat
        ) < 1e-12 &&
        std::abs(
            lockedStart->point.lon -
            incorrectStart.point.lon
        ) < 1e-12,
        "DR locked start did not propagate "
        "the student's incorrect position"
    );

    Require(
        std::abs(
            lockedStart->point.lat -
            expectedStart.lat
        ) > 1e-6 ||
        std::abs(
            lockedStart->point.lon -
            expectedStart.lon
        ) > 1e-6,
        "DR locked start unexpectedly fell back "
        "to the hidden reference position"
    );
}

void TestMagneticVariationUsesReferencePositionFallback()
{

    task::TaskDefinition definition;

    task::SolutionPosition referencePosition;

    referencePosition.id =
        "pos-001";

    referencePosition.label =
        "Reference position";

    referencePosition.point =
        task::GeoPoint(
            0.0,
            0.0
        );

    referencePosition.isValid =
        true;

    definition.solution.positions.push_back(
        referencePosition
    );

    definition.navigation
        .magneticVariationList
        .push_back(
            MakeMagneticVariationEntry(
                0.0,
                0.0,
                20.0,
                2.0
            )
        );

    definition.steps.push_back(
        MakeMagneticVariationCalculationStep()
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    session.SetCalculationAnswers({
        MakeMagneticVariationAnswer(
            2.0
        )
    });

    const task::ValidationResult validation =
        session.GetLastValidation();

    Require(
        validation.hasResult,
        "Reference magnetic variation should produce "
        "a validation result"
    );

    Require(
        validation.isCorrect,
        "Magnetic variation did not use the "
        "reference-position fallback"
    );

    session.SetCalculationAnswers({
        MakeMagneticVariationAnswer(
            999.0
        )
    });

    Require(
        session.GetLastValidation().hasResult,
        "Wrong fallback answer should still be a result"
    );

    Require(
        !session.GetLastValidation().isCorrect,
        "Runtime magnetic variation was not resolved "
        "from the reference position"
    );
}

void TestIndependentMagneticVariationUsesAcceptedPosition()
{

    const task::GeoPoint referencePoint(
        0.0,
        0.0
    );

    const task::GeoPoint studentPoint(
        0.0,
        1.0
    );

    task::TaskDefinition definition;

    task::SolutionPosition referencePosition;

    referencePosition.id =
        "pos-001";

    referencePosition.label =
        "Reference position";

    referencePosition.point =
        referencePoint;

    referencePosition.isValid =
        true;

    definition.solution.positions.push_back(
        referencePosition
    );

    definition.navigation
        .magneticVariationList = {
            MakeMagneticVariationEntry(
                0.0,
                0.0,
                20.0,
                2.0
            ),
            MakeMagneticVariationEntry(
                0.0,
                1.0,
                20.0,
                5.0
            )
        };

    definition.steps.push_back(
        MakePositionStep(
            "step-position",
            referencePoint
        )
    );

    definition.steps.push_back(
        MakeMagneticVariationCalculationStep()
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    session.SetProgressionPolicy(
        task::StepProgressionPolicy::
            RequireResult
    );

    session.SetObservedPosition(
        MakeObservedPosition(
            studentPoint.lat,
            studentPoint.lon
        )
    );

    const task::ValidationResult
        positionValidation =
            session.GetLastValidation();

    Require(
        positionValidation.hasResult,
        "Student position should be a usable result"
    );

    Require(
        !positionValidation.isCorrect,
        "Test setup error: student position should "
        "differ from reference"
    );

    Require(
        session.CanGoToNextStep(),
        "Independent mode should allow the "
        "incorrect position"
    );

    Require(
        session.GoToNextStep(),
        "Independent mode should commit the "
        "student position"
    );

    Require(
        session.GetCurrentStepIndex() == 1,
        "Magnetic variation calculation step "
        "should now be active"
    );

    const task::Position* acceptedPosition =
        session.GetAcceptedPosition(
            "pos-001"
        );

    Require(
        acceptedPosition != nullptr,
        "Student pos-001 was not committed"
    );

    Require(
        std::abs(
            acceptedPosition->point.lon -
            studentPoint.lon
        ) < 1e-12,
        "Committed pos-001 differs from "
        "the student's position"
    );

    session.SetCalculationAnswers({
        MakeMagneticVariationAnswer(
            5.0
        )
    });

    const task::ValidationResult
        studentVariationValidation =
            session.GetLastValidation();

    Require(
        studentVariationValidation.hasResult,
        "Magnetic variation answer should "
        "produce a result"
    );

    Require(
        studentVariationValidation.isCorrect,
        "CalculationForm did not resolve magnetic "
        "variation from the accepted student position"
    );

    session.SetCalculationAnswers({
        MakeMagneticVariationAnswer(
            2.0
        )
    });

    const task::ValidationResult
        referenceVariationValidation =
            session.GetLastValidation();

    Require(
        referenceVariationValidation.hasResult,
        "Reference-position answer should still "
        "be a usable result"
    );

    Require(
        !referenceVariationValidation.isCorrect,
        "Magnetic variation unexpectedly used "
        "the hidden reference position instead "
        "of the accepted student position"
    );
}

void TestCourseConversionResolvesRuntimeExpectedValue()
{
    task::TaskDefinition definition;

    task::SolutionPosition referencePosition;

    referencePosition.id =
        "pos-001";

    referencePosition.label =
        "PZ 0848";

    referencePosition.point =
        task::GeoPoint(
            55.668333,
            10.106667
        );

    referencePosition.isValid =
        true;

    definition.solution.positions.push_back(
        referencePosition
    );

    definition.navigation
        .compassDeviationTable = {
            MakeCompassDeviationEntry(
                60.0,
                2.0
            ),
            MakeCompassDeviationEntry(
                90.0,
                -3.0
            )
        };

    task::MagneticVariationEntry variation;

    variation.lat =
        55.668333;

    variation.lon =
        10.106667;

    variation.rangeNm =
        80.0;

    variation.baseDeg =
        1.8333;

    variation.baseYear =
        2017;

    variation.annualChangeDeg =
        0.1333;

    variation.isValid =
        true;

    definition.navigation
        .magneticVariationList
        .push_back(
            variation
        );

    definition.steps.push_back(
        MakeCourseConversionCalculationStep()
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    session.SetCalculationAnswers({
        MakeCourseConversionAnswer(
            69.3665
        )
    });

    const task::ValidationResult
        correctValidation =
            session.GetLastValidation();

    Require(
        correctValidation.hasResult,
        "Course conversion answer should "
        "produce a validation result"
    );

    Require(
        correctValidation.isCorrect,
        "TaskSession did not resolve "
        "KK -> KM -> KR at runtime"
    );

    session.SetCalculationAnswers({
        MakeCourseConversionAnswer(
            999.0
        )
    });

    const task::ValidationResult
        placeholderValidation =
            session.GetLastValidation();

    Require(
        placeholderValidation.hasResult,
        "Wrong course conversion answer should "
        "still produce a result"
    );

    Require(
        !placeholderValidation.isCorrect,
        "Course conversion unexpectedly used "
        "the persisted placeholder value"
    );
}

void TestCourseConversionResolvesCourseThroughWater()
{
    task::TaskDefinition definition;

    task::SolutionPosition referencePosition;

    referencePosition.id =
        "pos-001";

    referencePosition.label =
        "PZ 0848";

    referencePosition.point =
        task::GeoPoint(
            55.668333,
            10.106667
        );

    referencePosition.isValid =
        true;

    definition.solution.positions.push_back(
        referencePosition
    );

    definition.navigation.compassDeviationTable = {
        MakeCompassDeviationEntry(60.0, 2.0),
        MakeCompassDeviationEntry(90.0, -3.0)
    };

    task::MagneticVariationEntry variation;

    variation.lat =
        55.668333;

    variation.lon =
        10.106667;

    variation.rangeNm =
        80.0;

    variation.baseDeg =
        1.8333;

    variation.baseYear =
        2017;

    variation.annualChangeDeg =
        0.1333;

    variation.isValid =
        true;

    definition.navigation
        .magneticVariationList
        .push_back(
            variation
        );

    auto makeRange =
        [](
            double minDeg,
            double maxDeg,
            double valueDeg
        ) {
            task::LeewayRange range;

            range.minDeg = minDeg;
            range.maxDeg = maxDeg;
            range.valueDeg = valueDeg;
            range.isValid = true;

            return range;
        };

    definition.navigation.leeway.closeHauled =
        makeRange(30.0, 60.0, 10.0);

    definition.navigation.leeway.beamReach =
        makeRange(60.0, 120.0, 5.0);

    definition.navigation.leeway.broadReach =
        makeRange(120.0, 160.0, 3.0);

    definition.navigation.leeway.running =
        makeRange(160.0, 180.0, 0.0);

    task::TaskStep step =
        MakeCourseConversionCalculationStep();

    task::CalculationExpectedValue&
        expected =
            step.expectedValues.front();

    expected.id =
        "kdw";

    expected.label =
        "KDw";

    expected.courseConversionOutput =
        task::CourseConversionOutput::
            CourseThroughWater;

    expected.courseConversionWindFromDeg =
        225.0;

    expected.value =
        999.0;

    expected.tolerance =
        0.001;

    definition.steps.push_back(
        step
    );

    definition.isValid =
        true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    task::CalculationAnswer answer;

    answer.id =
        "kdw";

    answer.label =
        "KDw";

    answer.unit =
        "deg";

    answer.value =
        66.3665;

    answer.isValid =
        true;

    session.SetCalculationAnswers({
        answer
    });

    const task::ValidationResult validation =
        session.GetLastValidation();

    Require(
        validation.hasResult,
        "KDw course conversion should validate"
    );

    Require(
        validation.isCorrect,
        "Runtime did not resolve KK -> KM -> KR -> KDw"
    );

    task::TaskDefinition reverseDefinition =
        definition;

    task::CalculationExpectedValue&
        reverseExpected =
            reverseDefinition
                .steps
                .front()
                .expectedValues
                .front();

    reverseExpected.id =
        "kr-reverse";

    reverseExpected.label =
        "KR";

    reverseExpected.courseConversionInput =
        task::CourseConversionInput::
            CourseThroughWater;

    reverseExpected
        .courseConversionCourseThroughWaterDeg =
            320.0;

    reverseExpected.courseConversionOutput =
        task::CourseConversionOutput::
            TrueCourse;

    reverseExpected.courseConversionWindFromDeg =
        225.0;

    reverseExpected.value =
        999.0;

    reverseExpected.tolerance =
        0.001;

    task::TaskSession reverseSession;

    reverseSession.LoadTask(
        reverseDefinition
    );

    task::CalculationAnswer reverseAnswer;

    reverseAnswer.id =
        "kr-reverse";

    reverseAnswer.label =
        "KR";

    reverseAnswer.unit =
        "deg";

    reverseAnswer.value =
        315.0;

    reverseAnswer.isValid =
        true;

    reverseSession.SetCalculationAnswers({
        reverseAnswer
    });

    const task::ValidationResult
        reverseValidation =
            reverseSession.GetLastValidation();

    Require(
        reverseValidation.hasResult,
        "Reverse KDw course conversion should validate"
    );

    Require(
        reverseValidation.isCorrect,
        "Runtime did not resolve KDw -> KR"
    );
}

}

int main()
{
    try {
        TestAcceptedPositionCannotBeOverwritten();
        TestIndependentModeAcceptsIncorrectResult();

        TestIndependentModePropagatesIncorrectPositionToLockedStart();

        TestMagneticVariationUsesReferencePositionFallback();

        TestIndependentMagneticVariationUsesAcceptedPosition();

        TestCourseConversionResolvesRuntimeExpectedValue();
        TestCourseConversionResolvesCourseThroughWater();

        std::cout
            << "TaskSessionOutputConsistencyTest: PASS\n";

        return EXIT_SUCCESS;
    }
    catch (
        const std::exception& exception
    ) {
        std::cerr
            << "TaskSessionOutputConsistencyTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
