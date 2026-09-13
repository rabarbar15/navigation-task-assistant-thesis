#include "taskcreator/TaskDraftValidator.h"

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

bool HasIssueContaining(
    const taskcreator::DraftValidationResult& result,
    const wxString& fragment
)
{
    for (
        const taskcreator::DraftIssue& issue :
        result.issues
    ) {
        if (
            issue.message.Find(fragment) !=
            wxNOT_FOUND
        ) {
            return true;
        }
    }

    return false;
}

task::TaskDefinition CreateValidDefinition()
{
    task::TaskDefinition definition;

    definition.meta.title =
        "Test task";

    definition.meta.description =
        "Test description";

    definition.meta.author =
        "UJ 2026";

    definition.meta.contentMd =
        "Mark the initial position.";

    definition.chartBounds.northLatDeg =
        56.0;

    definition.chartBounds.southLatDeg =
        55.0;

    definition.chartBounds.westLonDeg =
        10.0;

    definition.chartBounds.eastLonDeg =
        11.0;

    definition.chartBounds.isValid =
        true;

    definition.navigation.timezone.name =
        "Europe/Warsaw";

    definition.navigation.timezone.offset =
        "+01:00";

    definition.navigation.timezone.isValid =
        true;

    task::LeewayRange closeHauled;
    closeHauled.minDeg = 0.0;
    closeHauled.maxDeg = 45.0;
    closeHauled.valueDeg = 4.0;
    closeHauled.isValid = true;

    task::LeewayRange beamReach;
    beamReach.minDeg = 45.0;
    beamReach.maxDeg = 90.0;
    beamReach.valueDeg = 3.0;
    beamReach.isValid = true;

    task::LeewayRange broadReach;
    broadReach.minDeg = 90.0;
    broadReach.maxDeg = 135.0;
    broadReach.valueDeg = 2.0;
    broadReach.isValid = true;

    task::LeewayRange running;
    running.minDeg = 135.0;
    running.maxDeg = 180.0;
    running.valueDeg = 1.0;
    running.isValid = true;

    definition.navigation.leeway.closeHauled =
        closeHauled;

    definition.navigation.leeway.beamReach =
        beamReach;

    definition.navigation.leeway.broadReach =
        broadReach;

    definition.navigation.leeway.running =
        running;

    task::SolutionPosition position;
    position.id = "pos-001";
    position.label = "PZ 0848";
    position.point =
        task::GeoPoint(
            55.5,
            10.5
        );
    position.isValid = true;

    definition.solution.positions.push_back(
        position
    );

    task::TaskStep step;
    step.id = "step-001";
    step.type =
        task::TaskStepType::PositionMarker;
    step.toolHint =
        task::ToolHint::PositionMarkerTool;
    step.title =
        "Mark start position";
    step.instruction =
        "Mark PZ 0848 on the chart.";
    step.expectedPositionId =
        "pos-001";
    step.hasExpectedPositionId =
        true;
    step.toleranceM =
        500.0;
    step.hasToleranceM =
        true;
    step.isValid =
        true;

    definition.steps.push_back(
        step
    );

    return definition;
}

task::TaskDefinition
CreateValidCalculationReferenceDefinition()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::SolutionPosition endPosition;

    endPosition.id =
        "pos-002";

    endPosition.label =
        "PZ end";

    endPosition.point =
        task::GeoPoint(
            55.6,
            10.6
        );

    endPosition.isValid =
        true;

    definition.solution.positions.push_back(
        endPosition
    );

    task::SolutionLeg leg;

    leg.id =
        "leg-001";

    leg.fromPositionId =
        "pos-001";

    leg.toPositionId =
        "pos-002";

    leg.courseOverGroundDeg =
        319.94;

    leg.hasCourseOverGroundDeg =
        true;

    leg.distanceNm =
        8.16;

    leg.hasDistanceNm =
        true;

    leg.isValid =
        true;

    definition.solution.legs.push_back(
        leg
    );

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::CalculationForm;

    step.toolHint =
        task::ToolHint::CalculationFormTool;

    step.expectedPositionId.clear();
    step.hasExpectedPositionId =
        false;

    step.hasToleranceM =
        false;

    task::CalculationExpectedValue value;

    value.id =
        "course";

    value.label =
        "Course over ground";

    value.unit =
        "deg";

    value.value =
        0.0;

    value.tolerance =
        1.0;

    value.source =
        task::
            CalculationExpectedValueSource::
                ReferenceLegCourse;

    value.referenceLegId =
        "leg-001";

    value.isValid =
        true;

    step.expectedValues.push_back(
        value
    );

    return definition;
}

void TestValidCalculationReference()
{
    const task::TaskDefinition definition =
        CreateValidCalculationReferenceDefinition();

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        !result.HasErrors(),
        "Valid calculation reference should "
        "not produce errors"
    );
}

void TestCalculationReferenceRequiresExistingLeg()
{
    task::TaskDefinition definition =
        CreateValidCalculationReferenceDefinition();

    definition.steps.front()
        .expectedValues.front()
        .referenceLegId =
            "leg-999";

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "Reference leg does not exist"
        ),
        "Missing calculation reference leg "
        "should produce an error"
    );
}

void TestCalculationCourseReferenceRequiresCourse()
{
    task::TaskDefinition definition =
        CreateValidCalculationReferenceDefinition();

    definition.solution.legs.front()
        .hasCourseOverGroundDeg =
            false;

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "does not provide course over ground"
        ),
        "Course reference should require "
        "course over ground on the reference leg"
    );
}

void TestValidDefinition()
{
    const task::TaskDefinition definition =
        CreateValidDefinition();

    const taskcreator::DraftValidationResult result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        !result.HasErrors(),
        "Valid task should not contain errors"
    );
}

void TestDuplicatePositionId()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::SolutionPosition duplicate =
        definition.solution.positions.front();

    duplicate.label =
        "Duplicate position";

    definition.solution.positions.push_back(
        duplicate
    );

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Duplicate position ID should produce an error"
    );
}

void TestBrokenLegReference()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::SolutionLeg leg;
    leg.id = "leg-001";
    leg.fromPositionId = "pos-001";
    leg.toPositionId = "pos-999";
    leg.courseOverGroundDeg = 90.0;
    leg.hasCourseOverGroundDeg = true;
    leg.distanceNm = 5.0;
    leg.hasDistanceNm = true;
    leg.isValid = true;

    definition.solution.legs.push_back(
        leg
    );

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Missing leg position reference should produce an error"
    );
}

void TestUnsupportedStepType()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.steps.front().type =
        task::TaskStepType::BearingFix;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Unsupported runtime step should produce an error"
    );
}

void TestValidBearingLine()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskPoi poi;
    poi.id = "poi-001";
    poi.name = "Test lighthouse";
    poi.type = "lighthouse";
    poi.description =
        "Bearing line object";
    poi.point =
        task::GeoPoint(
            55.5,
            10.5
        );
    poi.isValid = true;

    definition.pois.push_back(
        poi
    );

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::BearingLine;

    step.toolHint =
        task::ToolHint::BearingLineTool;

    step.expectedPositionId.clear();
    step.hasExpectedPositionId = false;

    step.expectedPoiId =
        "poi-001";

    step.hasExpectedPoiId = true;

    step.expectedCourseDeg =
        45.0;

    step.hasExpectedCourseDeg = true;

    step.toleranceM =
        100.0;

    step.hasToleranceM = true;

    step.toleranceDeg =
        2.0;

    step.hasToleranceDeg = true;

    step.expectedObservationId =
        "obs-001";

    step.hasExpectedObservationId =
        true;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        !result.HasErrors(),
        "Valid bearing line step should not produce errors"
    );
}

void TestBearingLineRequiresConfiguration()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::BearingLine;

    step.toolHint =
        task::ToolHint::BearingLineTool;

    step.expectedPositionId.clear();
    step.hasExpectedPositionId = false;

    step.expectedPoiId.clear();
    step.hasExpectedPoiId = false;

    step.hasExpectedCourseDeg = false;
    step.hasToleranceM = false;
    step.hasToleranceDeg = false;

    step.expectedObservationId.clear();
    step.hasExpectedObservationId = false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Incomplete bearing line step should produce errors"
    );
}

void TestCalculationFormWithoutValues()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::CalculationForm;

    step.toolHint =
        task::ToolHint::CalculationFormTool;

    step.hasExpectedPositionId =
        false;

    step.expectedPositionId.clear();

    step.hasToleranceM =
        false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Calculation form without expected values should produce an error"
    );
}

void TestPoiOutsideBoundsProducesWarning()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskPoi poi;
    poi.id = "poi-001";
    poi.name = "Test lighthouse";
    poi.type = "lighthouse";
    poi.description = "Outside bounds";
    poi.point = task::GeoPoint(
        60.0,
        15.0
    );
    poi.isValid = true;

    definition.pois.push_back(
        poi
    );

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        !result.HasErrors(),
        "POI outside bounds should not block export"
    );

    Require(
        result.Count(
            taskcreator::DraftIssueSeverity::Warning
        ) > 0,
        "POI outside bounds should produce a warning"
    );
}

void TestDeadReckoningRequiresTolerances()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::SolutionPosition endPosition;
    endPosition.id = "pos-002";
    endPosition.label = "PZ end";
    endPosition.point =
        task::GeoPoint(
            55.6,
            10.6
        );
    endPosition.isValid = true;

    definition.solution.positions.push_back(
        endPosition
    );

    task::SolutionLeg leg;
    leg.id = "leg-001";
    leg.fromPositionId = "pos-001";
    leg.toPositionId = "pos-002";
    leg.courseOverGroundDeg = 45.0;
    leg.hasCourseOverGroundDeg = true;
    leg.distanceNm = 8.0;
    leg.hasDistanceNm = true;
    leg.isValid = true;

    definition.solution.legs.push_back(
        leg
    );

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::DeadReckoningLeg;

    step.toolHint =
        task::ToolHint::CourseLineTool;

    step.expectedLegId =
        "leg-001";

    step.hasExpectedLegId =
        true;

    step.hasToleranceM =
        false;

    step.hasToleranceDeg =
        false;

    step.hasToleranceNumeric =
        false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Dead reckoning step without tolerances should produce errors"
    );
}

void TestValidExtendedMetadata()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.chartFileName =
        "demo";

    definition.hasChartFileName =
        true;

    definition.solution.comment =
        "Reference solution.";

    definition.solution.hasComment =
        true;

    definition.navigation.timezone.name =
        "Europe/Warsaw";

    definition.navigation.timezone.offset =
        "+01:00";

    definition.navigation.timezone.isValid =
        true;

    task::MagneticVariationEntry variation;

    variation.baseDeg = 4.0;
    variation.baseYear = 2026;
    variation.annualChangeDeg = 0.1;
    variation.lat = 55.6;
    variation.lon = 10.1;
    variation.rangeNm = 50.0;
    variation.isValid = true;

    definition.navigation
        .magneticVariationList
        .push_back(variation);

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        !result.HasErrors(),
        "Valid extended metadata should not produce errors"
    );
}

void TestUnsupportedSchemaVersion()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.schemaVersion =
        "1.0.0";

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Unsupported schema version should produce an error"
    );
}

void TestInvalidTimezoneOffset()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.navigation.timezone.name =
        "Invalid timezone";

    definition.navigation.timezone.offset =
        "+15:00";

    definition.navigation.timezone.isValid =
        true;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Invalid timezone offset should produce an error"
    );
}

void TestInvalidMagneticVariation()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::MagneticVariationEntry variation;

    variation.baseDeg = 4.0;
    variation.baseYear = 1800;
    variation.annualChangeDeg = 0.1;
    variation.lat = 95.0;
    variation.lon = 10.1;
    variation.rangeNm = -1.0;
    variation.isValid = true;

    definition.navigation
        .magneticVariationList
        .push_back(variation);

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Invalid magnetic variation should produce errors"
    );
}

void TestMultipleMagneticVariationsAccepted()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::MagneticVariationEntry firstVariation;

    firstVariation.baseDeg = 4.0;
    firstVariation.baseYear = 2026;
    firstVariation.annualChangeDeg = 0.1;
    firstVariation.lat = 55.6;
    firstVariation.lon = 10.1;
    firstVariation.rangeNm = 50.0;
    firstVariation.isValid = true;

    task::MagneticVariationEntry secondVariation =
        firstVariation;

    secondVariation.lat = 56.0;
    secondVariation.lon = 11.0;

    definition.navigation
        .magneticVariationList
        .push_back(firstVariation);

    definition.navigation
        .magneticVariationList
        .push_back(secondVariation);

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        !result.HasErrors(),
        "Multiple valid magnetic variation entries should be accepted"
    );
}

void TestChartFileNameFlagMismatch()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.chartFileName =
        "demo";

    definition.hasChartFileName =
        false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Chart file name flag mismatch should produce an error"
    );
}

void TestSolutionCommentFlagMismatch()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.solution.comment =
        "This comment would be lost.";

    definition.solution.hasComment =
        false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Solution comment flag mismatch should produce an error"
    );
}

void TestBearingLineRequiresObservationId()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskPoi poi;
    poi.id = "poi-001";
    poi.name = "Test lighthouse";
    poi.type = "lighthouse";
    poi.description = "Bearing object";
    poi.point =
        task::GeoPoint(
            55.5,
            10.5
        );
    poi.isValid = true;

    definition.pois.push_back(
        poi
    );

    task::TaskStep& step =
        definition.steps.front();

    step.type =
        task::TaskStepType::BearingLine;

    step.toolHint =
        task::ToolHint::BearingLineTool;

    step.expectedPositionId.clear();
    step.hasExpectedPositionId = false;

    step.expectedPoiId = "poi-001";
    step.hasExpectedPoiId = true;

    step.expectedCourseDeg = 45.0;
    step.hasExpectedCourseDeg = true;

    step.toleranceM = 100.0;
    step.hasToleranceM = true;

    step.toleranceDeg = 2.0;
    step.hasToleranceDeg = true;

    step.expectedObservationId.clear();
    step.hasExpectedObservationId = false;

    const auto result =
        taskcreator::TaskDraftValidator::Validate(
            definition
        );

    Require(
        result.HasErrors(),
        "Bearing line without observation id should produce an error"
    );
}

void TestValidBearingFix()
    {
        task::TaskDefinition definition =
            CreateValidDefinition();

        definition.steps.clear();

        task::TaskPoi firstPoi;
        firstPoi.id = "poi-001";
        firstPoi.name = "First lighthouse";
        firstPoi.type = "lighthouse";
        firstPoi.description =
            "First bearing object";
        firstPoi.point =
            task::GeoPoint(
                55.6,
                10.1
            );
        firstPoi.isValid = true;

        task::TaskPoi secondPoi;
        secondPoi.id = "poi-002";
        secondPoi.name = "Second lighthouse";
        secondPoi.type = "lighthouse";
        secondPoi.description =
            "Second bearing object";
        secondPoi.point =
            task::GeoPoint(
                55.7,
                10.3
            );
        secondPoi.isValid = true;

        definition.pois.push_back(firstPoi);
        definition.pois.push_back(secondPoi);

        task::TaskStep firstLine;
        firstLine.id = "step-001";
        firstLine.type =
            task::TaskStepType::BearingLine;
        firstLine.toolHint =
            task::ToolHint::BearingLineTool;
        firstLine.title = "First bearing";
        firstLine.instruction =
            "Plot the first bearing line.";
        firstLine.expectedPoiId = "poi-001";
        firstLine.hasExpectedPoiId = true;
        firstLine.expectedObservationId =
            "obs-step-001";
        firstLine.hasExpectedObservationId =
            true;
        firstLine.expectedCourseDeg = 293.8426;
        firstLine.hasExpectedCourseDeg = true;
        firstLine.toleranceM = 100.0;
        firstLine.hasToleranceM = true;
        firstLine.toleranceDeg = 2.0;
        firstLine.hasToleranceDeg = true;
        firstLine.isValid = true;

        task::TaskStep secondLine =
            firstLine;

        secondLine.id = "step-002";
        secondLine.title = "Second bearing";
        secondLine.expectedPoiId = "poi-002";
        secondLine.expectedObservationId =
            "obs-step-002";
        secondLine.expectedCourseDeg = 330.5351;

        task::TaskStep bearingFix;
        bearingFix.id = "step-003";
        bearingFix.type =
            task::TaskStepType::BearingFix;
        bearingFix.toolHint =
            task::ToolHint::BearingFixTool;
        bearingFix.title = "Determine position";
        bearingFix.instruction =
            "Mark the intersection of the two "
            "bearing lines.";
        bearingFix.expectedPositionId =
            "pos-001";
        bearingFix.hasExpectedPositionId =
            true;
        bearingFix.sourceObservationIds = {
            "obs-step-001",
            "obs-step-002"
        };
        bearingFix.toleranceM = 100.0;
        bearingFix.hasToleranceM = true;
        bearingFix.isValid = true;

        definition.steps.push_back(firstLine);
        definition.steps.push_back(secondLine);
        definition.steps.push_back(bearingFix);

        const auto result =
            taskcreator::TaskDraftValidator::
                Validate(definition);

        Require(
            !result.HasErrors(),
            "Valid bearing fix should not "
            "produce errors"
        );

        definition.steps[0]
            .expectedCourseDeg = 45.0;

        definition.steps[1]
            .expectedCourseDeg = 315.0;

        const auto invalidGeometryResult =
            taskcreator::TaskDraftValidator::
                Validate(definition);

        Require(
            invalidGeometryResult.HasErrors(),
            "Bearing fix with backward-only "
            "intersection should produce an error"
        );
}

    void TestBearingFixRequiresTwoEarlierObservations()
    {
        task::TaskDefinition definition =
            CreateValidDefinition();

        task::TaskStep& step =
            definition.steps.front();

        step.type =
            task::TaskStepType::BearingFix;

        step.toolHint =
            task::ToolHint::BearingFixTool;

        step.sourceObservationIds = {
            "obs-missing"
        };

        step.toleranceM = 100.0;
        step.hasToleranceM = true;

        const auto result =
            taskcreator::TaskDraftValidator::
                Validate(definition);

        Require(
            result.HasErrors(),
            "Bearing fix without two earlier "
            "observations should produce errors"
        );
    }

task::SolutionPosition MakeTestPosition(
    const std::string& id,
    double lat,
    double lon
)
{
    task::SolutionPosition position;

    position.id = id;
    position.label =
        wxString::FromUTF8(
            id.c_str()
        );

    position.point =
        task::GeoPoint(
            lat,
            lon
        );

    position.isValid = true;

    return position;
}

task::SolutionLeg MakeTestLeg(
    const std::string& id,
    const std::string& fromPositionId,
    const std::string& toPositionId
)
{
    task::SolutionLeg leg;

    leg.id = id;

    leg.fromPositionId =
        fromPositionId;

    leg.toPositionId =
        toPositionId;

    leg.courseOverGroundDeg =
        45.0;

    leg.hasCourseOverGroundDeg =
        true;

    leg.distanceNm =
        5.0;

    leg.hasDistanceNm =
        true;

    leg.isValid =
        true;

    return leg;
}

task::TaskStep MakeTestDeadReckoningStep(
    const std::string& stepId,
    const std::string& legId,
    const std::string& startPositionId,
    const std::string& endPositionId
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

    step.toleranceM =
        500.0;

    step.hasToleranceM =
        true;

    step.toleranceDeg =
        2.0;

    step.hasToleranceDeg =
        true;

    step.toleranceNumeric =
        0.2;

    step.hasToleranceNumeric =
        true;

    step.isValid =
        true;

    return step;
}

void TestDuplicateProducedPosition()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    task::TaskStep bearingFix;

    bearingFix.id =
        "step-fix";

    bearingFix.type =
        task::TaskStepType::BearingFix;

    bearingFix.toolHint =
        task::ToolHint::BearingFixTool;

    bearingFix.title =
        "Bearing fix";

    bearingFix.instruction =
        "Mark the bearing intersection.";

    bearingFix.expectedPositionId =
        "pos-001";

    bearingFix.hasExpectedPositionId =
        true;

    bearingFix.sourceObservationIds = {
        "obs-first",
        "obs-second"
    };

    bearingFix.toleranceM =
        100.0;

    bearingFix.hasToleranceM =
        true;

    bearingFix.isValid =
        true;

    definition.steps.push_back(
        bearingFix
    );

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "Position pos-001 is produced by "
            "more than one student step"
        ),
        "Duplicate output position should "
        "produce a specific validation error"
    );
}

void TestDuplicateProducedLeg()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.solution.positions.push_back(
        MakeTestPosition(
            "pos-002",
            55.6,
            10.6
        )
    );

    definition.solution.legs.push_back(
        MakeTestLeg(
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    definition.steps.push_back(
        MakeTestDeadReckoningStep(
            "step-dr-001",
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    definition.steps.push_back(
        MakeTestDeadReckoningStep(
            "step-dr-002",
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "Leg leg-001 is produced by "
            "more than one student step"
        ),
        "Duplicate output leg should produce "
        "a specific validation error"
    );
}

void TestLockedStartCannotReferenceFutureOutput()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.solution.positions.push_back(
        MakeTestPosition(
            "pos-002",
            55.6,
            10.6
        )
    );

    definition.solution.legs.push_back(
        MakeTestLeg(
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    const task::TaskStep positionStep =
        definition.steps.front();

    definition.steps.clear();

    definition.steps.push_back(
        MakeTestDeadReckoningStep(
            "step-dr-001",
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    definition.steps.push_back(
        positionStep
    );

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "Locked start position pos-001 "
            "is not produced by an earlier "
            "student step"
        ),
        "Locked start referencing a future "
        "output should produce an error"
    );
}

void TestDeadReckoningOutputMustMatchLegEnd()
{
    task::TaskDefinition definition =
        CreateValidDefinition();

    definition.solution.positions.push_back(
        MakeTestPosition(
            "pos-002",
            55.6,
            10.6
        )
    );

    definition.solution.positions.push_back(
        MakeTestPosition(
            "pos-003",
            55.7,
            10.7
        )
    );

    definition.solution.legs.push_back(
        MakeTestLeg(
            "leg-001",
            "pos-001",
            "pos-002"
        )
    );

    definition.steps.push_back(
        MakeTestDeadReckoningStep(
            "step-dr-001",
            "leg-001",
            "pos-001",
            "pos-003"
        )
    );

    const auto result =
        taskcreator::TaskDraftValidator::
            Validate(definition);

    Require(
        HasIssueContaining(
            result,
            "does not match the selected "
            "leg end position"
        ),
        "Dead reckoning output should match "
        "the selected leg end"
    );
}

}

int main()
{
    try {
        TestValidDefinition();
        TestDuplicatePositionId();
        TestBrokenLegReference();
        TestUnsupportedStepType();
        TestCalculationFormWithoutValues();
        TestValidCalculationReference();
        TestCalculationReferenceRequiresExistingLeg();
        TestCalculationCourseReferenceRequiresCourse();
        TestPoiOutsideBoundsProducesWarning();
        TestDeadReckoningRequiresTolerances();

        TestValidExtendedMetadata();
        TestInvalidMagneticVariation();
        TestMultipleMagneticVariationsAccepted();
        TestUnsupportedSchemaVersion();
        TestInvalidTimezoneOffset();
        TestSolutionCommentFlagMismatch();
        TestChartFileNameFlagMismatch();

        TestValidBearingLine();
        TestBearingLineRequiresConfiguration();
        TestBearingLineRequiresObservationId();

        TestValidBearingFix();
        TestBearingFixRequiresTwoEarlierObservations();

        TestDuplicateProducedPosition();
        TestDuplicateProducedLeg();
        TestLockedStartCannotReferenceFutureOutput();
        TestDeadReckoningOutputMustMatchLegEnd();

        std::cout
            << "TaskDraftValidatorTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr
            << "TaskDraftValidatorTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
