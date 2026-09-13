#include "navigation/NavigationEngine.h"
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

task::TaskPoi MakePoi(
    const std::string& id,
    const std::string& name,
    const task::GeoPoint& point
)
{
    task::TaskPoi poi;

    poi.id = id;
    poi.name = name;
    poi.type = "lighthouse";
    poi.description =
        "Bearing-flow test object";

    poi.point = point;
    poi.isValid = true;

    return poi;
}

task::TaskStep MakeBearingLineStep(
    const std::string& stepId,
    const std::string& poiId,
    const std::string& observationId,
    double expectedBearingDeg
)
{
    task::TaskStep step;

    step.id = stepId;

    step.type =
        task::TaskStepType::
            BearingLine;

    step.toolHint =
        task::ToolHint::
            BearingLineTool;

    step.title =
        wxString::FromUTF8(
            stepId.c_str()
        );

    step.instruction =
        "Plot the bearing line.";

    step.expectedPoiId =
        poiId;

    step.hasExpectedPoiId =
        true;

    step.expectedObservationId =
        observationId;

    step.hasExpectedObservationId =
        true;

    step.expectedCourseDeg =
        expectedBearingDeg;

    step.hasExpectedCourseDeg =
        true;

    step.toleranceM =
        100.0;

    step.hasToleranceM =
        true;

    step.toleranceDeg =
        1.0;

    step.hasToleranceDeg =
        true;

    step.isValid =
        true;

    return step;
}

task::TaskStep MakeBearingFixStep(
    const task::GeoPoint& expectedFix,
    const wxString& resultLabel
)
{
    task::TaskStep step;

    step.id =
        "step-fix";

    step.type =
        task::TaskStepType::
            BearingFix;

    step.toolHint =
        task::ToolHint::
            BearingFixTool;

    step.title =
        "Determine observed position";

    step.instruction =
        "Mark the intersection of the "
        "two accepted bearing lines.";

    step.showResultLabel =
        true;

    step.resultLabel =
        resultLabel;

    step.expectedPositionId =
        "pos-fix";

    step.hasExpectedPositionId =
        true;

    step.sourceObservationIds = {
        "obs-first",
        "obs-second"
    };

    step.resolvedExpectedEnd =
        expectedFix;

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

task::BearingObservation MakeObservation(
    const std::string& userId,
    const std::string& poiId,
    const task::GeoPoint& origin,
    double observedBearingDeg,
    double lineCourseDeg
)
{
    task::BearingObservation observation;

    observation.id =
        userId;

    observation.poiId =
        poiId;

    observation.origin =
        origin;

    observation.observedBearingDeg =
        observedBearingDeg;

    observation.lineCourseDeg =
        lineCourseDeg;

    observation.direction =
        task::
        BearingObservationDirection::
            ToObject;

    observation.isValid =
        true;

    return observation;
}

task::Position MakePosition(
    const task::GeoPoint& point
)
{
    task::Position position;

    position.point =
        point;

    position.isValid =
        true;

    return position;
}

task::TaskDefinition
CreateBearingFlowDefinition(
    task::GeoPoint& outExpectedFix,
    task::GeoPoint& outFirstPoi,
    task::GeoPoint& outSecondPoi
)
{

    outExpectedFix =
        task::GeoPoint(
            55.700000,
            10.150000
        );

    outFirstPoi =
        task::NavigationEngine::
            ProjectRhumbPosition(
                outExpectedFix,
                45.0,
                10.0
            );

    outSecondPoi =
        task::NavigationEngine::
            ProjectRhumbPosition(
                outExpectedFix,
                315.0,
                12.0
            );

    task::TaskDefinition definition;

    definition.pois.push_back(
        MakePoi(
            "poi-first",
            "First lighthouse",
            outFirstPoi
        )
    );

    definition.pois.push_back(
        MakePoi(
            "poi-second",
            "Second lighthouse",
            outSecondPoi
        )
    );

    task::SolutionPosition fixPosition;

    fixPosition.id =
        "pos-fix";

    fixPosition.label =
        "PO 1312";

    fixPosition.point =
        outExpectedFix;

    fixPosition.isValid =
        true;

    definition.solution.positions.push_back(
        fixPosition
    );

    definition.steps.push_back(
        MakeBearingLineStep(
            "step-bearing-first",
            "poi-first",
            "obs-first",
            45.0
        )
    );

    definition.steps.push_back(
        MakeBearingLineStep(
            "step-bearing-second",
            "poi-second",
            "obs-second",
            315.0
        )
    );

    definition.steps.push_back(
        MakeBearingFixStep(
            outExpectedFix,
            "Student fix 1312"
        )
    );

    definition.isValid =
        true;

    return definition;
}

void AcceptFirstBearing(
    task::TaskSession& session,
    const task::GeoPoint& firstPoi
)
{
    Require(
        session.GetCurrentStepIndex() == 0,
        "First bearing step should be active"
    );

    session.SetBearingObservation(
        MakeObservation(
            "obs-first",
            "poi-first",
            firstPoi,
            45.0,
            225.0
        )
    );

    Require(
        session.CanGoToNextStep(),
        "First bearing should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "First bearing should be accepted"
    );

    Require(
        session.GetAcceptedBearingObservations()
            .size() == 1,
        "Exactly one bearing should be accepted"
    );

    const task::BearingObservation* accepted =
        session.GetAcceptedBearingObservation(
            "obs-first"
        );

    Require(
        accepted != nullptr,
        "First accepted observation should "
        "use the expected observation ID"
    );

    Require(
        accepted->poiId == "poi-first",
        "First accepted observation should "
        "preserve its POI ID"
    );
}

void AcceptSecondBearing(
    task::TaskSession& session,
    const task::GeoPoint& secondPoi
)
{
    Require(
        session.GetCurrentStepIndex() == 1,
        "Second bearing step should be active"
    );

    session.SetBearingObservation(
        MakeObservation(
            "obs-second",
            "poi-second",
            secondPoi,
            315.0,
            135.0
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Second bearing should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Second bearing should be accepted"
    );

    Require(
        session.GetAcceptedBearingObservations()
            .size() == 2,
        "Two distinct bearings should be accepted"
    );

    Require(
        session.GetAcceptedBearingObservation(
            "obs-first"
        ) != nullptr,
        "First bearing should remain accepted"
    );

    Require(
        session.GetAcceptedBearingObservation(
            "obs-second"
        ) != nullptr,
        "Second bearing should use its own ID"
    );
}

task::GeoPoint RequireValidIntersection(
    const task::TaskSession& session,
    const task::GeoPoint& expectedFix
)
{
    const task::BearingIntersectionResult
        intersection =
            session
                .GetCurrentBearingFixIntersection();

    Require(
        intersection.isValid,
        "Accepted bearing lines should produce "
        "a valid intersection"
    );

    const double errorNm =
        task::NavigationEngine::DistanceNm(
            intersection.point,
            expectedFix
        );

    Require(
        errorNm < 0.01,
        "Bearing intersection should be close "
        "to the expected vessel position"
    );

    return intersection.point;
}

void AcceptBearingFix(
    task::TaskSession& session,
    const task::GeoPoint& expectedFix
)
{
    Require(
        session.GetCurrentStepIndex() == 2,
        "Bearing fix step should be active"
    );

    const task::GeoPoint intersection =
        RequireValidIntersection(
            session,
            expectedFix
        );

    session.SetObservedPosition(
        MakePosition(
            intersection
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Marker on accepted-line intersection "
        "should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Bearing fix should be accepted"
    );

    Require(
        session.IsTaskCompleted(),
        "Task should be completed after "
        "the bearing fix"
    );

    const task::Position* acceptedFix =
        session.GetAcceptedPosition(
            "pos-fix"
        );

    Require(
        acceptedFix != nullptr,
        "Accepted bearing fix should be stored "
        "under its own position ID"
    );

    RequireNear(
        acceptedFix->point.lat,
        intersection.lat,
        1e-10,
        "Accepted fix latitude changed"
    );

    RequireNear(
        acceptedFix->point.lon,
        intersection.lon,
        1e-10,
        "Accepted fix longitude changed"
    );

    Require(
        acceptedFix->label == "Student fix 1312",
        "Accepted fix should use the public "
        "TaskStep result label"
    );

    Require(
        session.GetAcceptedStepResults()
            .size() == 3,
        "Three accepted results were expected"
    );
}

void TestBearingFlowWithUndoAndRedo()
{
    task::GeoPoint expectedFix;
    task::GeoPoint firstPoi;
    task::GeoPoint secondPoi;

    const task::TaskDefinition definition =
        CreateBearingFlowDefinition(
            expectedFix,
            firstPoi,
            secondPoi
        );

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    Require(
        session.GetStepCount() == 3,
        "Bearing-flow task should contain "
        "three steps"
    );

    AcceptFirstBearing(
        session,
        firstPoi
    );

    AcceptSecondBearing(
        session,
        secondPoi
    );

    AcceptBearingFix(
        session,
        expectedFix
    );

    Require(
        session.UndoLastAcceptedStep(),
        "Undo bearing fix should succeed"
    );

    Require(
        !session.IsTaskCompleted(),
        "Undo should reopen the task"
    );

    Require(
        session.GetCurrentStepIndex() == 2,
        "Undo fix should return to Bearing Fix"
    );

    Require(
        !session.HasAcceptedPosition(
            "pos-fix"
        ),
        "Undo fix should remove only "
        "the accepted fix position"
    );

    Require(
        session.GetAcceptedBearingObservations()
            .size() == 2,
        "Undo fix must preserve both "
        "bearing observations"
    );

    Require(
        session.GetAcceptedStepResults()
            .size() == 2,
        "Undo fix should leave two "
        "accepted results"
    );

    Require(
        session.UndoLastAcceptedStep(),
        "Undo second bearing should succeed"
    );

    Require(
        session.GetCurrentStepIndex() == 1,
        "Undo second bearing should return "
        "to its step"
    );

    Require(
        session.GetAcceptedBearingObservations()
            .size() == 1,
        "Exactly one bearing should remain"
    );

    Require(
        session.GetAcceptedBearingObservation(
            "obs-first"
        ) != nullptr,
        "First bearing should remain after "
        "undoing the second bearing"
    );

    Require(
        session.GetAcceptedBearingObservation(
            "obs-second"
        ) == nullptr,
        "Second bearing should be removed"
    );

    Require(
        session.GetAcceptedStepResults()
            .size() == 1,
        "Only the first accepted step "
        "should remain"
    );

    AcceptSecondBearing(
        session,
        secondPoi
    );

    AcceptBearingFix(
        session,
        expectedFix
    );

    Require(
        session.GetAcceptedBearingObservations()
            .size() == 2,
        "Redo should restore exactly "
        "two bearing observations"
    );

    Require(
        session.GetAcceptedPositions()
            .size() == 1,
        "Redo should produce exactly "
        "one accepted fix position"
    );

    Require(
        session.GetAcceptedStepResults()
            .size() == 3,
        "Redo should restore exactly "
        "three history entries"
    );
}

task::SolutionPosition MakeSolutionPosition(
    const std::string& id,
    const wxString& label,
    const task::GeoPoint& point
)
{
    task::SolutionPosition position;

    position.id = id;
    position.label = label;
    position.point = point;
    position.isValid = true;

    return position;
}

task::SolutionLeg MakeSolutionLeg(
    const std::string& id,
    const std::string& fromPositionId,
    const std::string& toPositionId,
    double courseDeg,
    double distanceNm
)
{
    task::SolutionLeg leg;

    leg.id = id;

    leg.fromPositionId =
        fromPositionId;

    leg.toPositionId =
        toPositionId;

    leg.courseOverGroundDeg =
        courseDeg;

    leg.hasCourseOverGroundDeg =
        true;

    leg.distanceNm =
        distanceNm;

    leg.hasDistanceNm =
        true;

    leg.isValid =
        true;

    return leg;
}

task::TaskStep MakePositionMarkerStep(
    const std::string& stepId,
    const std::string& positionId,
    const task::GeoPoint& expectedPoint,
    const wxString& resultLabel
)
{
    task::TaskStep step;

    step.id = stepId;

    step.type =
        task::TaskStepType::
            PositionMarker;

    step.toolHint =
        task::ToolHint::
            PositionMarkerTool;

    step.title =
        wxString::FromUTF8(
            stepId.c_str()
        );

    step.instruction =
        "Mark the position.";

    step.showResultLabel =
        true;

    step.resultLabel =
        resultLabel;

    step.expectedPositionId =
        positionId;

    step.hasExpectedPositionId =
        true;

    step.resolvedExpectedEnd =
        expectedPoint;

    step.hasResolvedExpectedEnd =
        true;

    step.toleranceM =
        300.0;

    step.hasToleranceM =
        true;

    step.isValid =
        true;

    return step;
}

task::TaskStep MakeDeadReckoningStep(
    const std::string& stepId,
    const std::string& legId,
    const std::string& startPositionId,
    const std::string& endPositionId,
    const task::GeoPoint& expectedStart,
    const task::GeoPoint& expectedEnd,
    double courseDeg,
    double distanceNm,
    const wxString& resultLabel
)
{
    task::TaskStep step;

    step.id = stepId;

    step.type =
        task::TaskStepType::
            DeadReckoningLeg;

    step.toolHint =
        task::ToolHint::
            CourseLineTool;

    step.title =
        wxString::FromUTF8(
            stepId.c_str()
        );

    step.instruction =
        "Plot the dead reckoning leg.";

    step.showResultLabel =
        true;

    step.resultLabel =
        resultLabel;

    step.expectedLegId =
        legId;

    step.hasExpectedLegId =
        true;

    step.expectedPositionId =
        endPositionId;

    step.hasExpectedPositionId =
        true;

    step.lockedStartPositionId =
        startPositionId;

    step.hasLockedStartPositionId =
        true;

    step.resolvedExpectedStart =
        expectedStart;

    step.hasResolvedExpectedStart =
        true;

    step.resolvedExpectedEnd =
        expectedEnd;

    step.hasResolvedExpectedEnd =
        true;

    step.expectedCourseDeg =
        courseDeg;

    step.hasExpectedCourseDeg =
        true;

    step.expectedDistanceNm =
        distanceNm;

    step.hasExpectedDistanceNm =
        true;

    step.toleranceM =
        300.0;

    step.hasToleranceM =
        true;

    step.toleranceDeg =
        0.1;

    step.hasToleranceDeg =
        true;

    step.toleranceNumeric =
        0.01;

    step.hasToleranceNumeric =
        true;

    step.isValid =
        true;

    return step;
}

task::Leg MakeRuntimeLeg(
    const task::GeoPoint& startPoint,
    double courseDeg,
    double distanceNm
)
{
    const task::GeoPoint endPoint =
        task::NavigationEngine::
            ProjectRhumbPosition(
                startPoint,
                courseDeg,
                distanceNm
            );

    task::Position startPosition(
        task::PositionType::StartPosition,
        startPoint,
        "Accepted locked start"
    );

    task::Position endPosition(
        task::PositionType::
            DeadReckoningPosition,
        endPoint,
        "PZ"
    );

    return task::Leg(
        startPosition,
        endPosition,
        courseDeg,
        distanceNm,
        "Course line"
    );
}

void RequireSamePoint(
    const task::GeoPoint& actual,
    const task::GeoPoint& expected,
    const std::string& message
)
{
    const double distanceNm =
        task::NavigationEngine::
            DistanceNm(
                actual,
                expected
            );

    Require(
        distanceNm < 0.000001,
        message
    );
}

void AcceptBearingAtCurrentStep(
    task::TaskSession& session,
    std::size_t expectedStepIndex,
    const std::string& observationId,
    const std::string& poiId,
    const task::GeoPoint& poiPoint,
    double observedBearingDeg,
    double lineCourseDeg
)
{
    Require(
        session.GetCurrentStepIndex() ==
            expectedStepIndex,
        "Unexpected bearing step index"
    );

    session.SetBearingObservation(
        MakeObservation(
            observationId,
            poiId,
            poiPoint,
            observedBearingDeg,
            lineCourseDeg
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Bearing observation should "
        "pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Bearing observation should "
        "be accepted"
    );
}

void TestMixedFlowUsesAcceptedLockedStarts()
{
    constexpr double firstCourseDeg =
        70.0;

    constexpr double firstDistanceNm =
        5.0;

    constexpr double secondCourseDeg =
        120.0;

    constexpr double secondDistanceNm =
        3.0;

    const task::GeoPoint
        startReference(
            55.650000,
            10.050000
        );

    const task::GeoPoint
        firstEndReference =
            task::NavigationEngine::
                ProjectRhumbPosition(
                    startReference,
                    firstCourseDeg,
                    firstDistanceNm
                );

    const task::GeoPoint
        fixReference(
            55.700000,
            10.150000
        );

    const task::GeoPoint
        secondEndReference =
            task::NavigationEngine::
                ProjectRhumbPosition(
                    fixReference,
                    secondCourseDeg,
                    secondDistanceNm
                );

    const task::GeoPoint firstPoi =
        task::NavigationEngine::
            ProjectRhumbPosition(
                fixReference,
                45.0,
                10.0
            );

    const task::GeoPoint secondPoi =
        task::NavigationEngine::
            ProjectRhumbPosition(
                fixReference,
                315.0,
                12.0
            );

    task::TaskDefinition definition;

    definition.solution.positions = {
        MakeSolutionPosition(
            "pos-start",
            "PZ START",
            startReference
        ),
        MakeSolutionPosition(
            "pos-dr-001",
            "PZ DR 1",
            firstEndReference
        ),
        MakeSolutionPosition(
            "pos-fix",
            "PO FIX",
            fixReference
        ),
        MakeSolutionPosition(
            "pos-after-fix",
            "PZ AFTER FIX",
            secondEndReference
        )
    };

    definition.solution.legs = {
        MakeSolutionLeg(
            "leg-dr-001",
            "pos-start",
            "pos-dr-001",
            firstCourseDeg,
            firstDistanceNm
        ),
        MakeSolutionLeg(
            "leg-after-fix",
            "pos-fix",
            "pos-after-fix",
            secondCourseDeg,
            secondDistanceNm
        )
    };

    definition.pois = {
        MakePoi(
            "poi-first",
            "First lighthouse",
            firstPoi
        ),
        MakePoi(
            "poi-second",
            "Second lighthouse",
            secondPoi
        )
    };

    definition.steps.push_back(
        MakePositionMarkerStep(
            "step-start",
            "pos-start",
            startReference,
            "Student start"
        )
    );

    definition.steps.push_back(
        MakeDeadReckoningStep(
            "step-dr-001",
            "leg-dr-001",
            "pos-start",
            "pos-dr-001",
            startReference,
            firstEndReference,
            firstCourseDeg,
            firstDistanceNm,
            "Student DR 1"
        )
    );

    definition.steps.push_back(
        MakeBearingLineStep(
            "step-bearing-first",
            "poi-first",
            "obs-first",
            45.0
        )
    );

    definition.steps.push_back(
        MakeBearingLineStep(
            "step-bearing-second",
            "poi-second",
            "obs-second",
            315.0
        )
    );

    definition.steps.push_back(
        MakeBearingFixStep(
            fixReference,
            "Student observed fix"
        )
    );

    definition.steps.push_back(
        MakeDeadReckoningStep(
            "step-after-fix",
            "leg-after-fix",
            "pos-fix",
            "pos-after-fix",
            fixReference,
            secondEndReference,
            secondCourseDeg,
            secondDistanceNm,
            "Student DR 2"
        )
    );

    definition.isValid = true;

    task::TaskSession session;

    session.LoadTask(
        definition
    );

    Require(
        session.GetStepCount() == 6,
        "Mixed flow should contain six steps"
    );

    const task::GeoPoint startAttempt =
        task::NavigationEngine::
            ProjectRhumbPosition(
                startReference,
                180.0,
                0.02
            );

    session.SetObservedPosition(
        MakePosition(
            startAttempt
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Initial position should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Initial position should be accepted"
    );

    const task::Position* acceptedStart =
        session.GetAcceptedPosition(
            "pos-start"
        );

    Require(
        acceptedStart != nullptr,
        "Accepted initial position is missing"
    );

    RequireSamePoint(
        acceptedStart->point,
        startAttempt,
        "Initial accepted point was replaced "
        "with the hidden reference point"
    );

    Require(
        acceptedStart->label == "Student start",
        "Initial accepted position should use "
        "its TaskStep result label"
    );

    const task::Position* firstLockedStart =
        session
            .GetCurrentStepLockedStartPosition();

    Require(
        firstLockedStart != nullptr,
        "First DR locked start is missing"
    );

    RequireSamePoint(
        firstLockedStart->point,
        startAttempt,
        "First DR did not use the accepted "
        "student position"
    );

    session.SetCourseLineLeg(
        MakeRuntimeLeg(
            firstLockedStart->point,
            firstCourseDeg,
            firstDistanceNm
        )
    );

    Require(
        session.CanGoToNextStep(),
        "First DR should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "First DR should be accepted"
    );

    Require(
        session.GetAcceptedLegs().count(
            "leg-dr-001"
        ) == 1,
        "First accepted leg is missing"
    );

    Require(
        session.HasAcceptedPosition(
            "pos-dr-001"
        ),
        "First DR end position is missing"
    );

    AcceptBearingAtCurrentStep(
        session,
        2,
        "obs-first",
        "poi-first",
        firstPoi,
        45.0,
        225.0
    );

    AcceptBearingAtCurrentStep(
        session,
        3,
        "obs-second",
        "poi-second",
        secondPoi,
        315.0,
        135.0
    );

    Require(
        session.GetCurrentStepIndex() == 4,
        "Bearing Fix should now be active"
    );

    const task::BearingIntersectionResult
        intersection =
            session
                .GetCurrentBearingFixIntersection();

    Require(
        intersection.isValid,
        "Accepted bearings should produce "
        "a valid fix"
    );

    const task::GeoPoint fixAttempt =
        task::NavigationEngine::
            ProjectRhumbPosition(
                intersection.point,
                90.0,
                0.02
            );

    session.SetObservedPosition(
        MakePosition(
            fixAttempt
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Bearing Fix marker should "
        "pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Bearing Fix should be accepted"
    );

    const task::Position* acceptedFix =
        session.GetAcceptedPosition(
            "pos-fix"
        );

    Require(
        acceptedFix != nullptr,
        "Accepted Bearing Fix is missing"
    );

    RequireSamePoint(
        acceptedFix->point,
        fixAttempt,
        "Bearing Fix was replaced with "
        "the hidden reference position"
    );

    Require(
        acceptedFix->label == "Student observed fix",
        "Bearing Fix should use its "
        "TaskStep result label"
    );

    const task::Position* secondLockedStart =
        session
            .GetCurrentStepLockedStartPosition();

    Require(
        secondLockedStart != nullptr,
        "Second DR locked start is missing"
    );

    RequireSamePoint(
        secondLockedStart->point,
        fixAttempt,
        "Second DR did not use the accepted "
        "Bearing Fix position"
    );

    session.SetCourseLineLeg(
        MakeRuntimeLeg(
            secondLockedStart->point,
            secondCourseDeg,
            secondDistanceNm
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Second DR should pass validation"
    );

    Require(
        session.GoToNextStep(),
        "Second DR should be accepted"
    );

    Require(
        session.IsTaskCompleted(),
        "Mixed task should now be completed"
    );

    Require(
        session.GetAcceptedPositions().size() ==
            4,
        "Four separate accepted positions "
        "were expected"
    );

    Require(
        session.GetAcceptedLegs().size() ==
            2,
        "Two separate accepted legs "
        "were expected"
    );

    Require(
        session
            .GetAcceptedBearingObservations()
            .size() == 2,
        "Two accepted bearings were expected"
    );

    Require(
        session.GetAcceptedStepResults().size() ==
            6,
        "Six accepted history entries "
        "were expected"
    );

    Require(
        session.UndoLastAcceptedStep(),
        "Undo second DR should succeed"
    );

    Require(
        session.GetCurrentStepIndex() == 5,
        "Undo second DR should return "
        "to the last step"
    );

    Require(
        session.GetAcceptedLegs().size() ==
            1,
        "Undo second DR should preserve "
        "the first leg"
    );

    Require(
        !session.HasAcceptedPosition(
            "pos-after-fix"
        ),
        "Undo second DR should remove "
        "only its end position"
    );

    Require(
        session.HasAcceptedPosition(
            "pos-fix"
        ),
        "Undo second DR must preserve "
        "the Bearing Fix"
    );

    Require(
        session.UndoLastAcceptedStep(),
        "Undo Bearing Fix should succeed"
    );

    Require(
        session.GetCurrentStepIndex() == 4,
        "Undo Bearing Fix should return "
        "to its step"
    );

    Require(
        !session.HasAcceptedPosition(
            "pos-fix"
        ),
        "Undo Bearing Fix should remove "
        "the accepted fix"
    );

    Require(
        session
            .GetAcceptedBearingObservations()
            .size() == 2,
        "Undo Bearing Fix must preserve "
        "both bearing lines"
    );

    Require(
        session.HasAcceptedPosition(
            "pos-start"
        ),
        "Undo must preserve the initial position"
    );

    Require(
        session.HasAcceptedPosition(
            "pos-dr-001"
        ),
        "Undo must preserve the first DR position"
    );

    const auto redoIntersection =
        session
            .GetCurrentBearingFixIntersection();

    Require(
        redoIntersection.isValid,
        "Bearing intersection should remain "
        "available after Undo"
    );

    session.SetObservedPosition(
        MakePosition(
            fixAttempt
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Redo Bearing Fix should validate"
    );

    Require(
        session.GoToNextStep(),
        "Redo Bearing Fix should succeed"
    );

    const task::Position* redoLockedStart =
        session
            .GetCurrentStepLockedStartPosition();

    Require(
        redoLockedStart != nullptr,
        "Redo second DR locked start is missing"
    );

    RequireSamePoint(
        redoLockedStart->point,
        fixAttempt,
        "Redo second DR lost the accepted "
        "Bearing Fix point"
    );

    session.SetCourseLineLeg(
        MakeRuntimeLeg(
            redoLockedStart->point,
            secondCourseDeg,
            secondDistanceNm
        )
    );

    Require(
        session.CanGoToNextStep(),
        "Redo second DR should validate"
    );

    Require(
        session.GoToNextStep(),
        "Redo second DR should succeed"
    );

    Require(
        session.IsTaskCompleted(),
        "Redo should complete the task"
    );

    Require(
        session.GetAcceptedPositions().size() ==
            4,
        "Redo created duplicate or missing positions"
    );

    Require(
        session.GetAcceptedLegs().size() ==
            2,
        "Redo created duplicate or missing legs"
    );

    Require(
        session.GetAcceptedStepResults().size() ==
            6,
        "Redo created duplicate or missing "
        "history entries"
    );

    Require(
        session.GetAcceptedPosition(
            "pos-start"
        )->label == "Student start",
        "Initial TaskStep result label changed "
        "during the mixed flow"
    );

    Require(
        session.GetAcceptedPosition(
            "pos-dr-001"
        )->label == "Student DR 1",
        "First DR TaskStep result label changed "
        "during the mixed flow"
    );

    Require(
        session.GetAcceptedPosition(
            "pos-fix"
        )->label == "Student observed fix",
        "Bearing Fix TaskStep result label changed "
        "during the mixed flow"
    );

    Require(
        session.GetAcceptedPosition(
            "pos-after-fix"
        )->label == "Student DR 2",
        "Final DR TaskStep result label is incorrect"
    );
}

}

int main()
{
    try {
        TestBearingFlowWithUndoAndRedo();

        TestMixedFlowUsesAcceptedLockedStarts();

        std::cout
            << "TaskSessionBearingFlowTest: PASS\n";

        return EXIT_SUCCESS;
    }
    catch (
        const std::exception& exception
    ) {
        std::cerr
            << "TaskSessionBearingFlowTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
