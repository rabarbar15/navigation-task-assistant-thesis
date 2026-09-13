#include "task/JsonTaskLoader.h"
#include "task/JsonTaskSerializer.h"
#include "task/TaskStepResolver.h"
#include "taskcreator/TaskDraftLoader.h"
#include "taskcreator/TaskDraftSerializer.h"

#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/init.h>
#include <wx/string.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include <fstream>
#include <nlohmann/json.hpp>

namespace {

constexpr double kDoubleTolerance = 1e-9;

std::string ToUtf8(const wxString& value)
{
    return std::string(value.utf8_str());
}

void Require(bool condition, const std::string& message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

nlohmann::json LoadRawJson(
    const wxString& filePath
)
{
    const std::string pathUtf8(
        filePath.utf8_str()
    );

    std::ifstream input(
        pathUtf8
    );

    if (!input.is_open()) {
        throw std::runtime_error(
            "Could not open raw JSON file: " +
            pathUtf8
        );
    }

    nlohmann::json result;
    input >> result;

    return result;
}

void RequireNear(
    double first,
    double second,
    const std::string& fieldName
)
{
    if (std::fabs(first - second) > kDoubleTolerance) {
        throw std::runtime_error(
            fieldName +
            " differs: " +
            std::to_string(first) +
            " != " +
            std::to_string(second)
        );
    }
}

void TestCalculationExpectedReferenceRoundTrip()
{
    task::TaskDefinition definition;

    definition.schemaVersion =
        "2.0.0";

    definition.meta.title =
        "Calculation reference test";

    definition.meta.description =
        "Reference source round-trip";

    definition.meta.author =
        "UJ 2026";

    definition.meta.contentMd =
        "Calculate course and distance.";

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

    task::SolutionPosition startPosition;

    startPosition.id =
        "pos-001";

    startPosition.label =
        "PZ A";

    startPosition.point =
        task::GeoPoint(
            55.5,
            10.5
        );

    startPosition.isValid =
        true;

    task::SolutionPosition endPosition;

    endPosition.id =
        "pos-002";

    endPosition.label =
        "PZ B";

    endPosition.point =
        task::GeoPoint(
            55.6,
            10.6
        );

    endPosition.isValid =
        true;

    definition.solution.positions.push_back(
        startPosition
    );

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

    task::TaskStep step;

    step.id =
        "step-calc";

    step.type =
        task::TaskStepType::CalculationForm;

    step.toolHint =
        task::ToolHint::CalculationFormTool;

    step.title =
        "Calculate";

    step.instruction =
        "Calculate course and distance.";

    step.isValid =
        true;

    task::CalculationExpectedValue course;

    course.id =
        "course";

    course.label =
        "Course over ground";

    course.unit =
        "deg";

    course.value =
        0.0;

    course.tolerance =
        1.0;

    course.source =
        task::
            CalculationExpectedValueSource::
                ReferenceLegCourse;

    course.referenceLegId =
        "leg-001";

    course.isValid =
        true;

    task::CalculationExpectedValue distance;

    distance.id =
        "distance";

    distance.label =
        "Distance";

    distance.unit =
        "NM";

    distance.value =
        0.0;

    distance.tolerance =
        0.1;

    distance.source =
        task::
            CalculationExpectedValueSource::
                ReferenceLegDistance;

    distance.referenceLegId =
        "leg-001";

    distance.isValid =
        true;

    step.expectedValues.push_back(
        course
    );

    step.expectedValues.push_back(
        distance
    );

    step.showResultLabel =
        true;

    step.resultLabel =
        "Round-trip result label";

    definition.steps.push_back(
        step
    );

    task::TaskStep resolvedStep =
        definition.steps.front();

    const bool resolved =
        task::TaskStepResolver::
            ResolveStepExpectations(
                resolvedStep,
                definition.solution
            );

    Require(
        resolved,
        "Calculation references were not resolved"
    );

    RequireNear(
        resolvedStep.expectedValues[0].value,
        319.94,
        "directly resolved course value"
    );

    RequireNear(
        resolvedStep.expectedValues[1].value,
        8.16,
        "directly resolved distance value"
    );

    const nlohmann::json serialized =
        task::JsonTaskSerializer::ToJson(
            definition
        );

    const nlohmann::json& valuesJson =
        serialized
            .at("solution")
            .at("steps")
            .at(0)
            .at("expected_values");

    Require(
        valuesJson.at(0)
            .at("expected_source")
            .value(
                "type",
                std::string()
            ) ==
            "reference_leg_course",
        "Course reference type was not serialized"
    );

    Require(
        valuesJson.at(1)
            .at("expected_source")
            .value(
                "type",
                std::string()
            ) ==
            "reference_leg_distance",
        "Distance reference type was not serialized"
    );

    Require(
        valuesJson.at(0)
            .at("expected_source")
            .value(
                "leg_id",
                std::string()
            ) ==
            "leg-001",
        "Reference leg ID was not serialized"
    );

    const wxString temporaryPath =
        wxFileName::CreateTempFileName(
            "calculation_reference_"
        );

    Require(
        !temporaryPath.IsEmpty(),
        "Could not create temporary calculation "
        "reference file"
    );

    wxString errorMessage;

    Require(
        task::JsonTaskSerializer::SaveToFile(
            definition,
            temporaryPath,
            &errorMessage
        ),
        "Calculation reference save failed: " +
            ToUtf8(errorMessage)
    );

    task::TaskDefinition loadedDefinition;

    const bool loaded =
        task::JsonTaskLoader::LoadFromFile(
            temporaryPath,
            loadedDefinition,
            &errorMessage
        );

    wxRemoveFile(
        temporaryPath
    );

    Require(
        loaded,
        "Calculation reference load failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        loadedDefinition.steps.size() == 1,
        "Loaded calculation step count differs"
    );

    const task::TaskStep& loadedStep =
        loadedDefinition.steps.front();

    Require(
        loadedStep.showResultLabel,
        "Result-label visibility was not loaded"
    );

    Require(
        loadedStep.resultLabel ==
            "Round-trip result label",
        "Result label changed after JSON round-trip"
    );

    Require(
        loadedStep.expectedValues.size() == 2,
        "Loaded calculation expected-value count differs"
    );

    const auto& loadedCourse =
        loadedStep.expectedValues[0];

    const auto& loadedDistance =
        loadedStep.expectedValues[1];

    Require(
        loadedCourse.source ==
            task::
                CalculationExpectedValueSource::
                    ReferenceLegCourse,
        "Course source changed after load"
    );

    Require(
        loadedDistance.source ==
            task::
                CalculationExpectedValueSource::
                    ReferenceLegDistance,
        "Distance source changed after load"
    );

    Require(
        loadedCourse.referenceLegId ==
            "leg-001",
        "Course reference leg changed after load"
    );

    Require(
        loadedDistance.referenceLegId ==
            "leg-001",
        "Distance reference leg changed after load"
    );

    RequireNear(
        loadedCourse.value,
        319.94,
        "loaded resolved course"
    );

    RequireNear(
        loadedDistance.value,
        8.16,
        "loaded resolved distance"
    );
}

void TestCalculationExpectedMagneticVariationRoundTrip()
{
    task::TaskDefinition definition;

    definition.schemaVersion =
        "2.0.0";

    definition.meta.title =
        "Magnetic variation calculation test";

    definition.meta.description =
        "Magnetic variation expected source round-trip";

    definition.meta.author =
        "UJ 2026";

    definition.meta.contentMd =
        "Calculate magnetic variation.";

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

    task::SolutionPosition position;

    position.id =
        "pos-001";

    position.label =
        "Calculation position";

    position.point =
        task::GeoPoint(
            55.5,
            10.5
        );

    position.isValid =
        true;

    definition.solution.positions.push_back(
        position
    );

    task::TaskStep step;

    step.id =
        "step-magnetic";

    step.type =
        task::TaskStepType::CalculationForm;

    step.toolHint =
        task::ToolHint::CalculationFormTool;

    step.title =
        "Magnetic variation";

    step.instruction =
        "Calculate magnetic variation for 2026.";

    step.isValid =
        true;

    task::CalculationExpectedValue value;

    value.id =
        "variation";

    value.label =
        "Magnetic variation";

    value.unit =
        "deg";

    value.valueType =
        task::CalculationValueType::
            AngularCorrection;

    value.value =
        0.0;

    value.tolerance =
        0.1;

    value.source =
        task::
            CalculationExpectedValueSource::
                MagneticVariation;

    value.magneticVariationPositionId =
        "pos-001";

    value.magneticVariationYear =
        2026.0;

    value.isValid =
        true;

    step.expectedValues.push_back(
        value
    );

    definition.steps.push_back(
        step
    );

    const nlohmann::json serialized =
        task::JsonTaskSerializer::ToJson(
            definition
        );

    const nlohmann::json& sourceJson =
        serialized
            .at("solution")
            .at("steps")
            .at(0)
            .at("expected_values")
            .at(0)
            .at("expected_source");

    Require(
        sourceJson.value(
            "type",
            std::string()
        ) == "magnetic_variation",
        "Magnetic variation source type was not serialized"
    );

    Require(
        sourceJson.value(
            "position_id",
            std::string()
        ) == "pos-001",
        "Magnetic variation position_id was not serialized"
    );

    RequireNear(
        sourceJson.value(
            "year",
            0.0
        ),
        2026.0,
        "serialized magnetic variation year"
    );

    Require(
        !sourceJson.contains("leg_id"),
        "Magnetic variation source must not serialize leg_id"
    );

    const wxString temporaryPath =
        wxFileName::CreateTempFileName(
            "magnetic_variation_round_trip_"
        );

    Require(
        !temporaryPath.IsEmpty(),
        "Could not create magnetic variation temporary file"
    );

    wxString errorMessage;

    Require(
        task::JsonTaskSerializer::SaveToFile(
            definition,
            temporaryPath,
            &errorMessage
        ),
        "Magnetic variation save failed: " +
            ToUtf8(errorMessage)
    );

    task::TaskDefinition loadedDefinition;

    const bool loaded =
        task::JsonTaskLoader::LoadFromFile(
            temporaryPath,
            loadedDefinition,
            &errorMessage
        );

    wxRemoveFile(
        temporaryPath
    );

    Require(
        loaded,
        "Magnetic variation load failed: " +
            ToUtf8(errorMessage)
    );

    Require(
        loadedDefinition.steps.size() == 1,
        "Loaded magnetic variation step count differs"
    );

    const task::TaskStep& loadedStep =
        loadedDefinition.steps.front();

    Require(
        loadedStep.expectedValues.size() == 1,
        "Loaded magnetic variation expected-value count differs"
    );

    const task::CalculationExpectedValue&
        loadedValue =
            loadedStep.expectedValues.front();

    Require(
        loadedValue.source ==
            task::
                CalculationExpectedValueSource::
                    MagneticVariation,
        "Magnetic variation source changed after load"
    );

    Require(
        loadedValue.magneticVariationPositionId ==
            "pos-001",
        "Magnetic variation position changed after load"
    );

    RequireNear(
        loadedValue.magneticVariationYear,
        2026.0,
        "loaded magnetic variation year"
    );

    Require(
        loadedValue.referenceLegId.empty(),
        "Magnetic variation incorrectly loaded a reference leg"
    );
}

void TestCalculationExpectedCourseConversionRoundTrip()
{
    task::TaskDefinition definition;

    definition.schemaVersion =
        "2.0.0";

    definition.meta.title =
        "Course conversion calculation test";

    definition.meta.description =
        "Course conversion expected source round-trip";

    definition.meta.author =
        "UJ 2026";

    definition.meta.contentMd =
        "Convert compass course to true course.";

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

    task::SolutionPosition position;

    position.id =
        "pos-001";

    position.label =
        "Course conversion position";

    position.point =
        task::GeoPoint(
            55.668333,
            10.106667
        );

    position.isValid =
        true;

    definition.solution.positions.push_back(
        position
    );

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
        "Course conversion";

    step.instruction =
        "Calculate KR from KK.";

    step.isValid =
        true;

    task::CalculationExpectedValue value;

    value.id =
        "kr";

    value.label =
        "KR";

    value.unit =
        "deg";

    value.valueType =
        task::CalculationValueType::
            CourseBearing;

    value.value =
        999.0;

    value.tolerance =
        1.0;

    value.source =
        task::
            CalculationExpectedValueSource::
                CourseConversion;

    value.courseConversionCompassCourseDeg =
        66.0;

    value.courseConversionPositionId =
        "pos-001";

    value.courseConversionYear =
        2021.0;

    value.courseConversionOutput =
        task::CourseConversionOutput::
            TrueCourse;

    value.isValid =
        true;

    step.expectedValues.push_back(
        value
    );

    definition.steps.push_back(
        step
    );

    const nlohmann::json serialized =
        task::JsonTaskSerializer::ToJson(
            definition
        );

    const nlohmann::json& sourceJson =
        serialized
            .at("solution")
            .at("steps")
            .at(0)
            .at("expected_values")
            .at(0)
            .at("expected_source");

    Require(
        sourceJson.value(
            "type",
            std::string()
        ) == "course_conversion",
        "Course conversion source type was not serialized"
    );

    RequireNear(
        sourceJson.value(
            "compass_course_deg",
            0.0
        ),
        66.0,
        "serialized course conversion compass course"
    );

    Require(
        sourceJson.value(
            "position_id",
            std::string()
        ) == "pos-001",
        "Course conversion position_id was not serialized"
    );

    RequireNear(
        sourceJson.value(
            "year",
            0.0
        ),
        2021.0,
        "serialized course conversion year"
    );

    Require(
        sourceJson.value(
            "output",
            std::string()
        ) == "true_course",
        "Course conversion output was not serialized"
    );

    const wxString runtimePath =
        wxFileName::CreateTempFileName(
            "course_conversion_round_trip_"
        );

    wxString errorMessage;

    Require(
        task::JsonTaskSerializer::SaveToFile(
            definition,
            runtimePath,
            &errorMessage
        ),
        "Course conversion runtime save failed: " +
            ToUtf8(errorMessage)
    );

    task::TaskDefinition loadedRuntime;

    const bool runtimeLoaded =
        task::JsonTaskLoader::LoadFromFile(
            runtimePath,
            loadedRuntime,
            &errorMessage
        );

    wxRemoveFile(runtimePath);

    Require(
        runtimeLoaded,
        "Course conversion runtime load failed: " +
            ToUtf8(errorMessage)
    );

    const task::CalculationExpectedValue&
        loadedRuntimeValue =
            loadedRuntime.steps.front()
                .expectedValues.front();

    Require(
        loadedRuntimeValue.source ==
            task::
                CalculationExpectedValueSource::
                    CourseConversion,
        "Course conversion source changed after runtime load"
    );

    RequireNear(
        loadedRuntimeValue
            .courseConversionCompassCourseDeg,
        66.0,
        "loaded runtime compass course"
    );

    Require(
        loadedRuntimeValue
            .courseConversionPositionId ==
            "pos-001",
        "Loaded runtime course position changed"
    );

    RequireNear(
        loadedRuntimeValue.courseConversionYear,
        2021.0,
        "loaded runtime course year"
    );

    Require(
        loadedRuntimeValue.courseConversionOutput ==
            task::CourseConversionOutput::
                TrueCourse,
        "Loaded runtime course output changed"
    );

    const nlohmann::json draftJson =
        taskcreator::TaskDraftSerializer::ToJson(
            definition
        );

    const nlohmann::json& draftSourceJson =
        draftJson
            .at("task_definition")
            .at("steps")
            .at(0)
            .at("expected_values")
            .at(0)
            .at("expected_source");

    Require(
        draftSourceJson.value(
            "type",
            std::string()
        ) == "course_conversion",
        "Draft course source type was not serialized"
    );

    Require(
        draftSourceJson.value(
            "output",
            std::string()
        ) == "true_course",
        "Draft course output was not serialized"
    );

    const wxString draftPath =
        wxFileName::CreateTempFileName(
            "course_conversion_draft_"
        );

    Require(
        taskcreator::
            TaskDraftSerializer::SaveToFile(
                definition,
                draftPath,
                &errorMessage
            ),
        "Course conversion draft save failed: " +
            ToUtf8(errorMessage)
    );

    task::TaskDefinition loadedDraft;

    const bool draftLoaded =
        taskcreator::
            TaskDraftLoader::LoadFromFile(
                draftPath,
                loadedDraft,
                &errorMessage
            );

    wxRemoveFile(draftPath);

    Require(
        draftLoaded,
        "Course conversion draft load failed: " +
            ToUtf8(errorMessage)
    );

    const task::CalculationExpectedValue&
        loadedDraftValue =
            loadedDraft.steps.front()
                .expectedValues.front();

    Require(
        loadedDraftValue.source ==
            task::
                CalculationExpectedValueSource::
                    CourseConversion,
        "Course conversion source changed after draft load"
    );

    RequireNear(
        loadedDraftValue
            .courseConversionCompassCourseDeg,
        66.0,
        "loaded draft compass course"
    );

    Require(
        loadedDraftValue
            .courseConversionPositionId ==
            "pos-001",
        "Loaded draft course position changed"
    );

    RequireNear(
        loadedDraftValue.courseConversionYear,
        2021.0,
        "loaded draft course year"
    );

    Require(
        loadedDraftValue.courseConversionOutput ==
            task::CourseConversionOutput::
                TrueCourse,
        "Loaded draft course output changed"
    );
}

void CompareMeta(
    const task::TaskDefinition& first,
    const task::TaskDefinition& second
)
{
    Require(
        first.meta.title == second.meta.title,
        "task.meta.title differs"
    );

    Require(
        first.meta.description == second.meta.description,
        "task.meta.desc differs"
    );

    Require(
        first.meta.author == second.meta.author,
        "task.meta.author differs"
    );

    Require(
        first.meta.contentMd == second.meta.contentMd,
        "task.meta.content_md differs"
    );
}

void CompareBounds(
    const task::GeoBounds& first,
    const task::GeoBounds& second
)
{
    RequireNear(
        first.northLatDeg,
        second.northLatDeg,
        "north_lat_deg"
    );

    RequireNear(
        first.southLatDeg,
        second.southLatDeg,
        "south_lat_deg"
    );

    RequireNear(
        first.westLonDeg,
        second.westLonDeg,
        "west_lon_deg"
    );

    RequireNear(
        first.eastLonDeg,
        second.eastLonDeg,
        "east_lon_deg"
    );

    RequireNear(
        first.marginTopNm,
        second.marginTopNm,
        "margin top"
    );

    RequireNear(
        first.marginBottomNm,
        second.marginBottomNm,
        "margin bottom"
    );

    RequireNear(
        first.marginLeftNm,
        second.marginLeftNm,
        "margin left"
    );

    RequireNear(
        first.marginRightNm,
        second.marginRightNm,
        "margin right"
    );

    Require(
        first.isValid == second.isValid,
        "chart bounds validity differs"
    );
}

void ComparePositions(
    const task::TaskSolution& first,
    const task::TaskSolution& second
)
{
    Require(
        first.positions.size() == second.positions.size(),
        "position count differs"
    );

    for (std::size_t index = 0;
         index < first.positions.size();
         ++index) {

        const task::SolutionPosition& firstPosition =
            first.positions[index];

        const task::SolutionPosition& secondPosition =
            second.positions[index];

        Require(
            firstPosition.id == secondPosition.id,
            "position ID differs"
        );

        Require(
            firstPosition.label == secondPosition.label,
            "position label differs"
        );

        RequireNear(
            firstPosition.point.lat,
            secondPosition.point.lat,
            "position latitude"
        );

        RequireNear(
            firstPosition.point.lon,
            secondPosition.point.lon,
            "position longitude"
        );

        Require(
            firstPosition.hasLogNm ==
                secondPosition.hasLogNm,
            "position hasLogNm differs"
        );

        if (firstPosition.hasLogNm) {
            RequireNear(
                firstPosition.logNm,
                secondPosition.logNm,
                "position log_nm"
            );
        }
    }
}

void CompareLegs(
    const task::TaskSolution& first,
    const task::TaskSolution& second
)
{
    Require(
        first.legs.size() == second.legs.size(),
        "leg count differs"
    );

    for (std::size_t index = 0;
         index < first.legs.size();
         ++index) {

        const task::SolutionLeg& firstLeg =
            first.legs[index];

        const task::SolutionLeg& secondLeg =
            second.legs[index];

        Require(
            firstLeg.id == secondLeg.id,
            "leg ID differs"
        );

        Require(
            firstLeg.fromPositionId ==
                secondLeg.fromPositionId,
            "leg from_position_id differs"
        );

        Require(
            firstLeg.toPositionId ==
                secondLeg.toPositionId,
            "leg to_position_id differs"
        );

        Require(
            firstLeg.hasCourseOverGroundDeg ==
                secondLeg.hasCourseOverGroundDeg,
            "leg course presence differs"
        );

        Require(
            firstLeg.hasDistanceNm ==
                secondLeg.hasDistanceNm,
            "leg distance presence differs"
        );

        if (firstLeg.hasCourseOverGroundDeg) {
            RequireNear(
                firstLeg.courseOverGroundDeg,
                secondLeg.courseOverGroundDeg,
                "leg course_over_ground_deg"
            );
        }

        if (firstLeg.hasDistanceNm) {
            RequireNear(
                firstLeg.distanceNm,
                secondLeg.distanceNm,
                "leg distance_nm"
            );
        }
    }
}

void CompareExpectedValues(
    const task::TaskStep& first,
    const task::TaskStep& second
)
{
    Require(
        first.expectedValues.size() ==
            second.expectedValues.size(),
        "expected value count differs"
    );

    for (std::size_t index = 0;
         index < first.expectedValues.size();
         ++index) {

        const task::CalculationExpectedValue& firstValue =
            first.expectedValues[index];

        const task::CalculationExpectedValue& secondValue =
            second.expectedValues[index];

        Require(
            firstValue.id == secondValue.id,
            "expected value ID differs"
        );

        Require(
            firstValue.label == secondValue.label,
            "expected value label differs"
        );

        Require(
            firstValue.unit == secondValue.unit,
            "expected value unit differs"
        );

        RequireNear(
            firstValue.value,
            secondValue.value,
            "expected value"
        );

        RequireNear(
            firstValue.tolerance,
            secondValue.tolerance,
            "expected value tolerance"
        );

        Require(
            firstValue.source ==
                secondValue.source,
            "expected value source differs"
        );

        Require(
            firstValue.referenceLegId ==
                secondValue.referenceLegId,
            "expected value reference leg differs"
        );

        Require(
            firstValue.magneticVariationPositionId ==
                secondValue.magneticVariationPositionId,
            "expected value magnetic variation "
            "position differs"
        );

        RequireNear(
            firstValue.magneticVariationYear,
            secondValue.magneticVariationYear,
            "expected value magnetic variation year"
        );
    }
}

void CompareSteps(
    const std::vector<task::TaskStep>& first,
    const std::vector<task::TaskStep>& second
)
{
    Require(
        first.size() == second.size(),
        "step count differs"
    );

    for (std::size_t index = 0;
         index < first.size();
         ++index) {

        const task::TaskStep& firstStep =
            first[index];

        const task::TaskStep& secondStep =
            second[index];

        Require(firstStep.id == secondStep.id, "step ID differs");
        Require(firstStep.type == secondStep.type, "step type differs");
        Require(
            firstStep.toolHint == secondStep.toolHint,
            "step tool hint differs"
        );

        Require(
            firstStep.courseLineInteractionMode ==
                secondStep.courseLineInteractionMode,
            "course_line_mode differs"
        );

        Require(
            firstStep.title == secondStep.title,
            "step title differs"
        );

        Require(
            firstStep.instruction == secondStep.instruction,
            "step instruction differs"
        );

        Require(
            firstStep.hasExpectedPositionId ==
                secondStep.hasExpectedPositionId,
            "expected position presence differs"
        );

        if (firstStep.hasExpectedPositionId) {
            Require(
                firstStep.expectedPositionId ==
                    secondStep.expectedPositionId,
                "expected_position_id differs"
            );
        }

        Require(
            firstStep.hasExpectedLegId ==
                secondStep.hasExpectedLegId,
            "expected leg presence differs"
        );

        if (firstStep.hasExpectedLegId) {
            Require(
                firstStep.expectedLegId ==
                    secondStep.expectedLegId,
                "expected_leg_id differs"
            );
        }

        Require(
            firstStep.sourceObservationIds ==
                secondStep.sourceObservationIds,
            "Step source observation IDs "
            "changed after JSON round-trip"
        );

        Require(
            firstStep.expectedObservationId ==
                secondStep.expectedObservationId,
            "Step expected observation ID "
            "changed after JSON round-trip"
        );

        Require(
            firstStep.hasExpectedObservationId ==
                secondStep.hasExpectedObservationId,
            "Step expected observation flag "
            "changed after JSON round-trip"
);

        Require(
            firstStep.hasLockedStartPositionId ==
                secondStep.hasLockedStartPositionId,
            "locked start presence differs"
        );

        if (firstStep.hasLockedStartPositionId) {
            Require(
                firstStep.lockedStartPositionId ==
                    secondStep.lockedStartPositionId,
                "locked_start_position_id differs"
            );
        }

        Require(
            firstStep.showExpectedToUser ==
                secondStep.showExpectedToUser,
            "show_expected_to_user differs"
        );

        Require(
            firstStep.showResultLabel ==
                secondStep.showResultLabel,
            "show_result_label differs"
        );

        Require(
            firstStep.resultLabel ==
                secondStep.resultLabel,
            "result_label differs"
        );

        Require(
            firstStep.hasExpectedPoiId ==
                secondStep.hasExpectedPoiId,
            "expected POI presence differs"
        );

        if (firstStep.hasExpectedPoiId) {
            Require(
                firstStep.expectedPoiId ==
                    secondStep.expectedPoiId,
                "expected_poi_id differs"
            );
        }

        Require(
            firstStep.hasToleranceM ==
                secondStep.hasToleranceM,
            "tolerance_m presence differs"
        );

        if (firstStep.hasToleranceM) {
            RequireNear(
                firstStep.toleranceM,
                secondStep.toleranceM,
                "tolerance_m"
            );
        }

        Require(
            firstStep.hasToleranceDeg ==
                secondStep.hasToleranceDeg,
            "tolerance_deg presence differs"
        );

        if (firstStep.hasToleranceDeg) {
            RequireNear(
                firstStep.toleranceDeg,
                secondStep.toleranceDeg,
                "tolerance_deg"
            );
        }

        Require(
            firstStep.hasToleranceNumeric ==
                secondStep.hasToleranceNumeric,
            "tolerance_numeric presence differs"
        );

        if (firstStep.hasToleranceNumeric) {
            RequireNear(
                firstStep.toleranceNumeric,
                secondStep.toleranceNumeric,
                "tolerance_numeric"
            );
        }

        CompareExpectedValues(
            firstStep,
            secondStep
        );
    }
}

void CompareDefinitions(
    const task::TaskDefinition& first,
    const task::TaskDefinition& second
)
{
    Require(
        first.schemaVersion ==
            second.schemaVersion,
        "schema_version differs"
    );

    CompareMeta(first, second);
    Require(
        first.hasChartFileName ==
            second.hasChartFileName,
        "task.chart.file_name presence differs"
    );

    if (first.hasChartFileName) {
        Require(
            first.chartFileName ==
                second.chartFileName,
            "task.chart.file_name differs"
        );
    }
    CompareBounds(first.chartBounds, second.chartBounds);

    Require(
        first.solution.hasComment ==
            second.solution.hasComment,
        "solution.comment presence differs"
    );

    if (first.solution.hasComment) {
        Require(
            first.solution.comment ==
                second.solution.comment,
            "solution.comment differs"
        );
    }

    ComparePositions(first.solution, second.solution);
    CompareLegs(first.solution, second.solution);
    CompareSteps(first.steps, second.steps);

    Require(
        first.pois.size() == second.pois.size(),
        "POI count differs"
    );

        Require(
            first.navigation.timezone.isValid ==
                second.navigation.timezone.isValid,
            "navigation.timezone presence differs"
        );

        if (first.navigation.timezone.isValid) {
            Require(
                first.navigation.timezone.name ==
                    second.navigation.timezone.name,
                "navigation.timezone.name differs"
            );

            Require(
                first.navigation.timezone.offset ==
                    second.navigation.timezone.offset,
                "navigation.timezone.offset differs"
            );
        }

        Require(
        first.navigation
                .magneticVariationList
                .size() ==
            second.navigation
                .magneticVariationList
                .size(),
        "Magnetic variation list size differs"
    );

    for (std::size_t index = 0;
        index <
            first.navigation
                .magneticVariationList
                .size();
        ++index) {

        const task::MagneticVariationEntry&
            firstEntry =
                first.navigation
                    .magneticVariationList[index];

        const task::MagneticVariationEntry&
            secondEntry =
                second.navigation
                    .magneticVariationList[index];

        Require(
            firstEntry.isValid ==
                secondEntry.isValid,
            "Magnetic variation validity differs"
        );

        Require(
            firstEntry.baseDeg ==
                secondEntry.baseDeg,
            "Magnetic variation base_deg differs"
        );

        Require(
            firstEntry.baseYear ==
                secondEntry.baseYear,
            "Magnetic variation base_year differs"
        );

        Require(
            firstEntry.annualChangeDeg ==
                secondEntry.annualChangeDeg,
            "Magnetic variation annual_change_deg differs"
        );

        Require(
            firstEntry.lat ==
                secondEntry.lat,
            "Magnetic variation latitude differs"
        );

        Require(
            firstEntry.lon ==
                secondEntry.lon,
            "Magnetic variation longitude differs"
        );

        Require(
            firstEntry.rangeNm ==
                secondEntry.rangeNm,
            "Magnetic variation range_nm differs"
        );
    }

    Require(
        first.navigation.compassDeviationTable.size() ==
            second.navigation.compassDeviationTable.size(),
        "compass deviation entry count differs"
    );
}

}

int main(int argc, char** argv)
{
    wxInitializer wxInitializer;

    if (!wxInitializer.IsOk()) {
        std::cerr << "Could not initialize wxWidgets.\n";
        return EXIT_FAILURE;
    }

    if (argc != 2) {
        std::cerr
            << "Usage: JsonTaskRoundTripTest "
            << "<input-task.json>\n";

        return EXIT_FAILURE;
    }

    try {
        TestCalculationExpectedReferenceRoundTrip();
        TestCalculationExpectedMagneticVariationRoundTrip();
        TestCalculationExpectedCourseConversionRoundTrip();

        const wxString sourcePath =
            wxString::FromUTF8(argv[1]);

        task::TaskDefinition firstDefinition;
        wxString errorMessage;

        Require(
            task::JsonTaskLoader::LoadFromFile(
                sourcePath,
                firstDefinition,
                &errorMessage
            ),
            "First load failed: " +
                ToUtf8(errorMessage)
        );

        const nlohmann::json serializedJson =
            task::JsonTaskSerializer::ToJson(
                firstDefinition
            );

        const nlohmann::json originalJson =
            LoadRawJson(sourcePath);

        const nlohmann::json canonicalJson =
            task::JsonTaskSerializer::ToJson(
                firstDefinition
            );

        Require(
            originalJson == canonicalJson,
            "Input fixture is not canonical: "
            "loader and serializer would change or remove fields"
        );

        Require(
            serializedJson.value(
                "schema_version",
                std::string{}
            ) == "2.0.0",
            "Serializer did not write schema_version 2.0.0"
        );

        Require(
            serializedJson.contains("solution"),
            "Serialized JSON has no solution object"
        );

        Require(
            !serializedJson.at("solution").contains("trk"),
            "Serializer wrote obsolete solution.trk"
        );

        Require(
            serializedJson.at("solution").contains("positions"),
            "Serialized JSON has no solution.positions"
        );

        Require(
            serializedJson.at("solution").contains("legs"),
            "Serialized JSON has no solution.legs"
        );

        Require(
            serializedJson.at("solution").contains("steps"),
            "Serialized JSON has no solution.steps"
        );

        const wxString temporaryPath =
            wxFileName::CreateTempFileName(
                "navigation_task_round_trip_"
            );

        Require(
            !temporaryPath.IsEmpty(),
            "Could not create temporary file"
        );

        Require(
            task::JsonTaskSerializer::SaveToFile(
                firstDefinition,
                temporaryPath,
                &errorMessage
            ),
            "Save failed: " +
                ToUtf8(errorMessage)
        );

        task::TaskDefinition secondDefinition;

        const bool secondLoadSucceeded =
            task::JsonTaskLoader::LoadFromFile(
                temporaryPath,
                secondDefinition,
                &errorMessage
            );

        wxRemoveFile(temporaryPath);

        Require(
            secondLoadSucceeded,
            "Second load failed: " +
                ToUtf8(errorMessage)
        );

        CompareDefinitions(
            firstDefinition,
            secondDefinition
        );

        std::cout
            << "JsonTaskRoundTripTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr
            << "JsonTaskRoundTripTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
