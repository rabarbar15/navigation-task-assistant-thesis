#include "task/JsonTaskLoader.h"

#include "task/TaskStepResolver.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <wx/log.h>

namespace task {

namespace {

using json = nlohmann::json;

wxString ToWxString(const std::string& value)
{
    return wxString::FromUTF8(value.c_str());
}

bool IsStringAndNotNull(const json& object, const char* key)
{
    return object.contains(key) &&
           !object.at(key).is_null() &&
           object.at(key).is_string();
}

TaskStepType ParseStepType(const std::string& value)
{
    if (value == "read_task") return TaskStepType::ReadTask;
    if (value == "position_marker") return TaskStepType::PositionMarker;
    if (value == "magnetic_variation") return TaskStepType::MagneticVariation;
    if (value == "course_conversion") return TaskStepType::CourseConversion;
    if (value == "leeway_selection") return TaskStepType::LeewaySelection;
    if (value == "speed_time_distance") return TaskStepType::SpeedTimeDistance;
    if (value == "dead_reckoning_leg") return TaskStepType::DeadReckoningLeg;
    if (value == "course_to_object") return TaskStepType::CourseToObject;
    if (value == "passing_object") return TaskStepType::PassingObject;
    if (value == "bearing_line") return TaskStepType::BearingLine;
    if (value == "bearing_fix") return TaskStepType::BearingFix;
    if (value == "route_segment") return TaskStepType::RouteSegment;
    if (value == "manual_plot") return TaskStepType::ManualPlot;
    if (value == "summary") return TaskStepType::Summary;
    if (value == "calculation_form") return TaskStepType::CalculationForm;

    return TaskStepType::None;
}

bool TryParseCourseLineInteractionMode(
    const std::string& value,
    CourseLineInteractionMode& outMode
)
{
    if (value == "full_leg") {
        outMode =
            CourseLineInteractionMode::FullLeg;

        return true;
    }

    if (value == "course_then_distance") {
        outMode =
            CourseLineInteractionMode::
                CourseThenDistance;

        return true;
    }

    return false;
}

bool ParseSolutionComment(
    const json& root,
    TaskDefinition& task,
    wxString* error
)
{
    if (!root.contains("solution") ||
        !root.at("solution").is_object()) {

        if (error) {
            *error = "Missing or invalid solution";
        }

        return false;
    }

    const json& solution =
        root.at("solution");

    if (!solution.contains("comment") ||
        solution.at("comment").is_null()) {

        task.solution.comment.clear();
        task.solution.hasComment = false;

        return true;
    }

    if (!solution.at("comment").is_string()) {
        if (error) {
            *error =
                "Invalid solution.comment: "
                "expected string or null";
        }

        return false;
    }

    task.solution.comment =
        ToWxString(
            solution.at("comment")
                .get<std::string>()
        );

    task.solution.hasComment = true;

    return true;
}

ToolHint ParseToolHint(const json& value)
{
    if (value.is_null()) {
        return ToolHint::None;
    }

    const std::string tool = value.get<std::string>();

    if (tool == "PositionMarkerTool") return ToolHint::PositionMarkerTool;
    if (tool == "CourseLineTool") return ToolHint::CourseLineTool;
    if (tool == "BearingLineTool") return ToolHint::BearingLineTool;
    if (tool == "BearingFixTool") return ToolHint::BearingFixTool;
    if (tool == "NauticalDividerTool") return ToolHint::NauticalDividerTool;
    if (tool == "CourseConversionTool") return ToolHint::CourseConversionTool;
    if (tool == "LeewayTool") return ToolHint::LeewayTool;
    if (tool == "SpeedTimeDistanceTool") return ToolHint::SpeedTimeDistanceTool;
    if (tool == "PlottingTriangleTool") return ToolHint::PlottingTriangleTool;
    if (tool == "ParallelRulerTool") return ToolHint::ParallelRulerTool;
    if (tool == "CalculationFormTool") return ToolHint::CalculationFormTool;

    return ToolHint::None;
}

bool ParseMeta(const json& root, TaskDefinition& task, wxString* error)
{
    if (!root.contains("task") || !root["task"].contains("meta")) {
        if (error) *error = "Missing task.meta";
        return false;
    }

    const json& meta = root["task"]["meta"];

    task.meta.title = ToWxString(meta.value("title", ""));
    task.meta.description = ToWxString(meta.value("desc", ""));
    task.meta.author = ToWxString(meta.value("author", ""));
    task.meta.contentMd = ToWxString(meta.value("content_md", ""));

    return true;
}

bool ParseChartBounds(
    const json& root,
    TaskDefinition& task,
    wxString* error
)
{
    if (!root.contains("task") ||
        !root.at("task").is_object() ||
        !root.at("task").contains("chart") ||
        !root.at("task").at("chart").is_object() ||
        !root.at("task")
             .at("chart")
             .contains("bounds") ||
        !root.at("task")
             .at("chart")
             .at("bounds")
             .is_object()) {

        if (error) {
            *error =
                "Missing or invalid task.chart.bounds";
        }

        return false;
    }

    const json& chart =
        root.at("task").at("chart");

    task.chartFileName.clear();
    task.hasChartFileName = false;

    if (IsStringAndNotNull(
            chart,
            "file_name"
        )) {

        const std::string fileName =
            chart.at("file_name")
                .get<std::string>();

        if (!fileName.empty()) {
            task.chartFileName =
                ToWxString(fileName);

            task.hasChartFileName = true;
        }
    }

    const json& bounds =
        chart.at("bounds");

    task.chartBounds.northLatDeg =
        bounds.at("north_lat_deg")
            .get<double>();

    task.chartBounds.southLatDeg =
        bounds.at("south_lat_deg")
            .get<double>();

    task.chartBounds.westLonDeg =
        bounds.at("west_lon_deg")
            .get<double>();

    task.chartBounds.eastLonDeg =
        bounds.at("east_lon_deg")
            .get<double>();

    task.chartBounds.isValid = true;

    if (chart.contains("margins") &&
        chart.at("margins").is_object()) {

        const json& margins =
            chart.at("margins");

        task.chartBounds.marginTopNm =
            margins.value("top", 0.0);

        task.chartBounds.marginBottomNm =
            margins.value("bottom", 0.0);

        task.chartBounds.marginLeftNm =
            margins.value("left", 0.0);

        task.chartBounds.marginRightNm =
            margins.value("right", 0.0);
    }

    return true;
}

bool ParsePositions(const json& root, TaskDefinition& task, wxString* error)
{
    if (!root.contains("solution") ||
        !root["solution"].contains("positions") ||
        !root["solution"]["positions"].is_array()) {

        if (error) *error = "Missing solution.positions";
        return false;
    }

    for (const json& item : root["solution"]["positions"]) {
        SolutionPosition position;

        position.id = item.at("id").get<std::string>();
        position.label = ToWxString(item.value("label", ""));

        if (item.contains("log_nm") &&
            item.at("log_nm").is_number()) {

            position.logNm =
                item.at("log_nm").get<double>();

            position.hasLogNm = true;
        }

        const json& pos = item.at("position");

        position.point = GeoPoint(
            pos.at("lat").get<double>(),
            pos.at("lon").get<double>()
        );

        position.isValid = true;

        task.solution.positions.push_back(position);
    }

    return true;
}

bool ParseLegs(const json& root, TaskDefinition& task, wxString* error)
{
    if (!root.contains("solution") ||
        !root["solution"].contains("legs") ||
        !root["solution"]["legs"].is_array()) {

        if (error) *error = "Missing solution.legs";
        return false;
    }

    for (const json& item : root["solution"]["legs"]) {
        SolutionLeg leg;

        leg.id = item.at("id").get<std::string>();
        leg.fromPositionId = item.at("from_position_id").get<std::string>();
        leg.toPositionId = item.at("to_position_id").get<std::string>();

        if (item.contains("course_over_ground_deg")) {
            leg.courseOverGroundDeg =
                item.at("course_over_ground_deg").get<double>();
            leg.hasCourseOverGroundDeg = true;
        }

        if (item.contains("distance_nm")) {
            leg.distanceNm = item.at("distance_nm").get<double>();
            leg.hasDistanceNm = true;
        }

        leg.isValid = true;

        task.solution.legs.push_back(leg);
    }

    return true;
}

bool ParseSteps(const json& root, TaskDefinition& task, wxString* error)
{
    if (!root.contains("solution") ||
        !root["solution"].contains("steps") ||
        !root["solution"]["steps"].is_array()) {

        if (error) *error = "Missing solution.steps";
        return false;
    }

    for (const json& item : root["solution"]["steps"]) {
        TaskStep step;

        step.id = item.at("id").get<std::string>();
        step.type = ParseStepType(item.at("type").get<std::string>());

        step.title = ToWxString(item.value("title", ""));
        step.instruction = ToWxString(item.value("instruction", ""));

        if (item.contains("course_line_mode")) {
            if (
                !item.at(
                    "course_line_mode"
                ).is_string()
            ) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: "
                            "course_line_mode must "
                            "be a string",
                            step.id
                        );
                }

                return false;
            }

            const std::string modeText =
                item.at(
                    "course_line_mode"
                ).get<std::string>();

            if (
                !TryParseCourseLineInteractionMode(
                    modeText,
                    step.courseLineInteractionMode
                )
            ) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: "
                            "unsupported "
                            "course_line_mode %s",
                            step.id,
                            modeText
                        );
                }

                return false;
            }
        }

        if (item.contains("tool_hint")) {
            step.toolHint = ParseToolHint(item.at("tool_hint"));
        }

        if (IsStringAndNotNull(item, "expected_position_id")) {
            step.expectedPositionId =
                item.at("expected_position_id").get<std::string>();
            step.hasExpectedPositionId = true;
        }

        if (IsStringAndNotNull(item, "expected_leg_id")) {
            step.expectedLegId =
                item.at("expected_leg_id").get<std::string>();
            step.hasExpectedLegId = true;
        }

        if (IsStringAndNotNull(
                item,
                "locked_start_position_id"
            )) {

            step.lockedStartPositionId =
                item.at(
                    "locked_start_position_id"
                ).get<std::string>();

            step.hasLockedStartPositionId =
                true;
        }

        if (
            item.contains(
                "course_value_reference"
            ) &&
            item.at(
                "course_value_reference"
            ).is_object()
        ) {
            const json& referenceJson =
                item.at(
                    "course_value_reference"
                );

            step.courseValueReference
                .sourceStepId =
                    referenceJson.value(
                        "source_step_id",
                        std::string()
                    );

            step.courseValueReference
                .valueId =
                    referenceJson.value(
                        "value_id",
                        std::string()
                    );

            step.hasCourseValueReference =
                true;
        }

        if (
            item.contains(
                "distance_value_reference"
            ) &&
            item.at(
                "distance_value_reference"
            ).is_object()
        ) {
            const json& referenceJson =
                item.at(
                    "distance_value_reference"
                );

            step.distanceValueReference
                .sourceStepId =
                    referenceJson.value(
                        "source_step_id",
                        std::string()
                    );

            step.distanceValueReference
                .valueId =
                    referenceJson.value(
                        "value_id",
                        std::string()
                    );

            step.hasDistanceValueReference =
                true;
        }

        if (IsStringAndNotNull(item, "expected_observation_id")) {
            step.expectedObservationId =
                item.at("expected_observation_id").get<std::string>();
            step.hasExpectedObservationId = true;
        }

        step.sourceObservationIds.clear();

        const auto sourceObservationsIterator =
            item.find(
                "source_observation_ids"
            );

        if (sourceObservationsIterator !=
                item.end() &&
            sourceObservationsIterator->is_array()) {

            for (const json& observationIdJson :
                *sourceObservationsIterator) {

                if (!observationIdJson.is_string()) {
                    continue;
                }

                const std::string observationId =
                    observationIdJson
                        .get<std::string>();

                if (!observationId.empty()) {
                    step.sourceObservationIds
                        .push_back(
                            observationId
                        );
                }
            }
        }

        if (IsStringAndNotNull(item, "expected_poi_id")) {
            step.expectedPoiId =
                item.at("expected_poi_id").get<std::string>();
            step.hasExpectedPoiId = true;
        }

        if (item.contains("expected_angle_deg") &&
            !item.at("expected_angle_deg").is_null()) {

            step.expectedCourseDeg =
                item.at("expected_angle_deg").get<double>();
            step.hasExpectedCourseDeg = true;
        }

        if (item.contains("tolerance_m") &&
            !item.at("tolerance_m").is_null()) {

            step.toleranceM = item.at("tolerance_m").get<double>();
            step.hasToleranceM = true;
        }

        if (item.contains("tolerance_deg") &&
            !item.at("tolerance_deg").is_null()) {

            step.toleranceDeg = item.at("tolerance_deg").get<double>();
            step.hasToleranceDeg = true;
        }

        if (item.contains("tolerance_numeric") &&
            !item.at("tolerance_numeric").is_null()) {

            step.toleranceNumeric =
                item.at("tolerance_numeric").get<double>();
            step.hasToleranceNumeric = true;
        }

        if (item.contains("expected_values") &&
            item.at("expected_values").is_array()) {

            const json& expectedValuesJson = item.at("expected_values");

            for (const json& valueJson : expectedValuesJson) {
                CalculationExpectedValue expectedValue;

                expectedValue.id = valueJson.at("id").get<std::string>();
                expectedValue.label = ToWxString(valueJson.value("label", ""));
                expectedValue.unit = ToWxString(valueJson.value("unit", ""));

                bool hasExplicitValueType = false;

                const std::string valueTypeText =
                    valueJson.value(
                        "value_type",
                        std::string()
                    );

                CalculationValueType parsedValueType;

                if (
                    TryParseCalculationValueType(
                        valueTypeText,
                        parsedValueType
                    )
                ) {
                    expectedValue.valueType =
                        parsedValueType;

                    expectedValue
                        .hasExplicitValueType =
                            true;

                    hasExplicitValueType = true;
                }

                expectedValue.value =
                    valueJson.value(
                        "value",
                        0.0
                    );

                expectedValue.tolerance =
                    valueJson.value(
                        "tolerance",
                        0.0
                    );

                if (
                    valueJson.contains(
                        "expected_source"
                    ) &&
                    valueJson.at(
                        "expected_source"
                    ).is_object()
                ) {
                    const json& sourceJson =
                        valueJson.at(
                            "expected_source"
                        );

                    const std::string sourceType =
                        sourceJson.value(
                            "type",
                            std::string()
                        );

                    CalculationExpectedValueSource
                        parsedSource;

                    if (
                        TryParseCalculationExpectedValueSource(
                            sourceType,
                            parsedSource
                        )
                    ) {
                        expectedValue.source =
                            parsedSource;

                        if (expectedValue.UsesReferenceLeg()) {
                            expectedValue.referenceLegId =
                                sourceJson.value(
                                    "leg_id",
                                    std::string()
                                );
                        }
                        else if (
                            expectedValue.UsesMagneticVariation()
                        ) {
                            expectedValue.magneticVariationPositionId =
                                sourceJson.value(
                                    "position_id",
                                    std::string()
                                );

                            expectedValue.magneticVariationYear =
                                sourceJson.value(
                                    "year",
                                    0.0
                                );
                        }
                        else if (
                            expectedValue.UsesCourseConversion()
                        ) {
                            const std::string courseInputText =
                                sourceJson.value(
                                    "input",
                                    std::string()
                                );

                            if (!courseInputText.empty()) {
                                TryParseCourseConversionInput(
                                    courseInputText,
                                    expectedValue.courseConversionInput
                                );
                            }

                            expectedValue.courseConversionCompassCourseDeg =
                                sourceJson.value(
                                    "compass_course_deg",
                                    0.0
                                );

                            expectedValue.courseConversionCourseThroughWaterDeg =
                                sourceJson.value(
                                    "course_through_water_deg",
                                    0.0
                                );

                            expectedValue.courseConversionPositionId =
                                sourceJson.value(
                                    "position_id",
                                    std::string()
                                );

                            expectedValue.courseConversionYear =
                                sourceJson.value(
                                    "year",
                                    0.0
                                );

                            expectedValue.courseConversionWindFromDeg =
                                sourceJson.value(
                                    "wind_from_deg",
                                    0.0
                                );

                            const std::string outputText =
                                sourceJson.value(
                                    "output",
                                    std::string()
                                );

                            TryParseCourseConversionOutput(
                                outputText,
                                expectedValue.courseConversionOutput
                            );
                        }
                    }
                }

                if (!hasExplicitValueType) {
                    expectedValue.valueType =
                        InferLegacyCalculationValueType(
                            expectedValue.unit,
                            expectedValue.source
                        );
                }

                expectedValue.isValid = true;

                step.expectedValues.push_back(expectedValue);
            }
        }

        wxLogMessage(
            "JsonTaskLoader: step %s expected_values=%zu",
            step.id,
            step.expectedValues.size()
        );

        const auto displayIterator =
            item.find("display");

        if (
            displayIterator != item.end() &&
            displayIterator->is_object()
        ) {
            step.showResultLabel =
                displayIterator->value(
                    "show_result_label",
                    false
                );

            step.resultLabel =
                ToWxString(
                    displayIterator->value(
                        "result_label",
                        std::string()
                    )
                );
        }

        step.showExpectedToUser =
            item.value(
                "show_expected_to_user",
                false
            );

        step.isValid =
            step.type != TaskStepType::None;

        task.steps.push_back(step);
    }

    return true;
}

bool ValidateChartBounds(const TaskDefinition& task, wxString* error)
{
    const GeoBounds& bounds = task.chartBounds;

    if (!bounds.isValid) {
        if (error) *error = "Invalid chart bounds: bounds are not marked valid";
        return false;
    }

    if (bounds.northLatDeg <= bounds.southLatDeg) {
        if (error) *error = "Invalid chart bounds: north_lat_deg must be greater than south_lat_deg";
        return false;
    }

    if (bounds.eastLonDeg <= bounds.westLonDeg) {
        if (error) *error = "Invalid chart bounds: east_lon_deg must be greater than west_lon_deg";
        return false;
    }

    return true;
}

bool ValidateReferences(TaskDefinition& task, wxString* error)
{
    if (task.solution.positions.empty()) {
        if (error) *error = "Invalid task: solution.positions is empty";
        return false;
    }

    if (task.steps.empty()) {
        if (error) *error = "Invalid task: solution.steps is empty";
        return false;
    }

    for (const SolutionLeg& leg : task.solution.legs) {
        if (!task.solution.FindPositionById(leg.fromPositionId)) {
            if (error) {
                *error = wxString::Format(
                    "Invalid leg %s: missing from_position_id %s",
                    leg.id,
                    leg.fromPositionId
                );
            }
            return false;
        }

        if (!task.solution.FindPositionById(leg.toPositionId)) {
            if (error) {
                *error = wxString::Format(
                    "Invalid leg %s: missing to_position_id %s",
                    leg.id,
                    leg.toPositionId
                );
            }
            return false;
        }
    }

    for (TaskStep& step : task.steps) {
        if (!step.isValid || step.type == TaskStepType::None) {
            if (error) {
                *error = wxString::Format(
                    "Invalid step %s: unsupported or missing step type",
                    step.id
                );
            }
            return false;
        }

        if (step.hasExpectedPositionId &&
            !task.solution.FindPositionById(step.expectedPositionId)) {

            if (error) {
                *error = wxString::Format(
                    "Invalid step %s: missing expected_position_id %s",
                    step.id,
                    step.expectedPositionId
                );
            }
            return false;
        }

        if (step.hasExpectedLegId &&
            !task.solution.FindLegById(step.expectedLegId)) {

            if (error) {
                *error = wxString::Format(
                    "Invalid step %s: missing expected_leg_id %s",
                    step.id,
                    step.expectedLegId
                );
            }
            return false;
        }

        if (step.hasLockedStartPositionId &&
            !task.solution.FindPositionById(
                step.lockedStartPositionId
            )) {

            if (error) {
                *error = wxString::Format(
                    "Invalid step %s: missing "
                    "locked_start_position_id %s",
                    step.id,
                    step.lockedStartPositionId
                );
            }

            return false;
        }

        for (
            const CalculationExpectedValue&
                expectedValue :
                    step.expectedValues
        ) {
            if (!expectedValue.UsesReferenceLeg()) {
                continue;
            }

            if (expectedValue.referenceLegId.empty()) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: calculation "
                            "expected value %s has no "
                            "reference leg ID",
                            step.id,
                            expectedValue.id
                        );
                }

                return false;
            }

            const SolutionLeg* referenceLeg =
                task.solution.FindLegById(
                    expectedValue.referenceLegId
                );

            if (!referenceLeg) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: calculation "
                            "expected value %s references "
                            "missing leg %s",
                            step.id,
                            expectedValue.id,
                            expectedValue.referenceLegId
                        );
                }

                return false;
            }

            if (
                expectedValue.source ==
                    CalculationExpectedValueSource::
                        ReferenceLegCourse &&
                !referenceLeg->hasCourseOverGroundDeg
            ) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: reference "
                            "leg %s has no course over "
                            "ground",
                            step.id,
                            expectedValue.referenceLegId
                        );
                }

                return false;
            }

            if (
                expectedValue.source ==
                    CalculationExpectedValueSource::
                        ReferenceLegDistance &&
                !referenceLeg->hasDistanceNm
            ) {
                if (error) {
                    *error =
                        wxString::Format(
                            "Invalid step %s: reference "
                            "leg %s has no distance",
                            step.id,
                            expectedValue.referenceLegId
                        );
                }

                return false;
            }
        }

        if (step.type == TaskStepType::CalculationForm &&
            step.expectedValues.empty()) {

            if (error) {
                *error = wxString::Format(
                    "Invalid step %s: calculation_form step has no expected_values",
                    step.id
                );
            }

            return false;
        }
    }

    return true;
}

static void LoadPois(
    const nlohmann::json& rootJson,
    task::TaskDefinition& taskDefinition
)
{
    taskDefinition.pois.clear();

    if (!rootJson.contains("poi") || !rootJson["poi"].is_array()) {
        return;
    }

    const auto& poiJson = rootJson["poi"];

    for (const auto& itemJson : poiJson) {
        if (
            !itemJson.contains("id") ||
            !itemJson.contains("name") ||
            !itemJson.contains("type") ||
            !itemJson.contains("description") ||
            !itemJson.contains("lat") ||
            !itemJson.contains("lon")
        ) {
            continue;
        }

        task::TaskPoi poi;
        poi.id = itemJson.at("id").get<std::string>();
        poi.name = itemJson.at("name").get<std::string>();
        poi.type = itemJson.at("type").get<std::string>();
        poi.description = itemJson.at("description").get<std::string>();

        const double lat = itemJson.at("lat").get<double>();
        const double lon = itemJson.at("lon").get<double>();

        poi.point = GeoPoint(lat, lon);
        poi.isValid = true;

        taskDefinition.pois.push_back(poi);
    }
}

LeewayRange LoadLeewayRange(
    const json& leewayJson,
    const char* key
)
{
    LeewayRange result;

    if (!leewayJson.contains(key) || !leewayJson.at(key).is_object()) {
        return result;
    }

    const auto& itemJson = leewayJson.at(key);

    if (!itemJson.contains("range") ||
        !itemJson.at("range").is_object() ||
        !itemJson.contains("value_deg")) {
        return result;
    }

    const auto& rangeJson = itemJson.at("range");

    if (!rangeJson.contains("min_deg") ||
        !rangeJson.contains("max_deg")) {
        return result;
    }

    result.minDeg = rangeJson.at("min_deg").get<double>();
    result.maxDeg = rangeJson.at("max_deg").get<double>();
    result.valueDeg = itemJson.at("value_deg").get<double>();
    result.isValid = true;

    return result;
}

void LoadNavigationData(
    const json& taskJson,
    TaskDefinition& taskDefinition
)
{
    taskDefinition.navigation.timezone =
        TaskTimezone{};

    taskDefinition.navigation.compassDeviationTable.clear();

    taskDefinition.navigation.leeway =
        LeewayData{};

    taskDefinition.navigation
        .magneticVariationList
        .clear();

    if (!taskJson.contains("navigation") || taskJson.at("navigation").is_null()) {
        return;
    }

    const auto& navigationJson = taskJson.at("navigation");

    if (navigationJson.contains("timezone") &&
        navigationJson.at("timezone").is_object()) {

        const json& timezoneJson =
            navigationJson.at("timezone");

        if (IsStringAndNotNull(
                timezoneJson,
                "name"
            ) &&
            IsStringAndNotNull(
                timezoneJson,
                "offset"
            )) {

            taskDefinition.navigation.timezone.name =
                ToWxString(
                    timezoneJson.at("name")
                        .get<std::string>()
                );

            taskDefinition.navigation.timezone.offset =
                ToWxString(
                    timezoneJson.at("offset")
                        .get<std::string>()
                );

            taskDefinition.navigation.timezone.isValid =
                true;
        }
    }

    if (navigationJson.contains(
        "magnetic_variation_list"
        ) &&
        navigationJson.at(
            "magnetic_variation_list"
        ).is_array()) {

        const json& variationListJson =
            navigationJson.at(
                "magnetic_variation_list"
            );

        for (const json& itemJson :
            variationListJson) {

            if (!itemJson.is_object()) {
                continue;
            }

            if (!itemJson.contains("base_deg") ||
                !itemJson.at("base_deg").is_number() ||
                !itemJson.contains("base_year") ||
                !itemJson.at("base_year")
                    .is_number_integer() ||
                !itemJson.contains(
                    "annual_change_deg"
                ) ||
                !itemJson.at(
                    "annual_change_deg"
                ).is_number() ||
                !itemJson.contains("lat") ||
                !itemJson.at("lat").is_number() ||
                !itemJson.contains("lon") ||
                !itemJson.at("lon").is_number() ||
                !itemJson.contains("range_nm") ||
                !itemJson.at("range_nm").is_number()) {

                continue;
            }

            MagneticVariationEntry entry;

            entry.baseDeg =
                itemJson.at("base_deg")
                    .get<double>();

            entry.baseYear =
                itemJson.at("base_year")
                    .get<int>();

            entry.annualChangeDeg =
                itemJson.at("annual_change_deg")
                    .get<double>();

            entry.lat =
                itemJson.at("lat")
                    .get<double>();

            entry.lon =
                itemJson.at("lon")
                    .get<double>();

            entry.rangeNm =
                itemJson.at("range_nm")
                    .get<double>();

            entry.isValid = true;

            taskDefinition.navigation
                .magneticVariationList
                .push_back(entry);
        }
    }

    if (navigationJson.contains("compass_deviation_table") &&
        navigationJson.at("compass_deviation_table").is_array()) {

        const auto& deviationTableJson =
            navigationJson.at("compass_deviation_table");

        for (const auto& rowJson : deviationTableJson) {
            if (!rowJson.contains("heading_deg") ||
                !rowJson.contains("deviation_deg")) {
                continue;
            }

            CompassDeviationEntry entry;
            entry.headingDeg = rowJson.at("heading_deg").get<double>();
            entry.deviationDeg = rowJson.at("deviation_deg").get<double>();

            taskDefinition.navigation.compassDeviationTable.push_back(entry);
        }

        std::sort(
            taskDefinition.navigation.compassDeviationTable.begin(),
            taskDefinition.navigation.compassDeviationTable.end(),
            [](const CompassDeviationEntry& a,
               const CompassDeviationEntry& b) {
                return a.headingDeg < b.headingDeg;
            }
        );
    }

    if (navigationJson.contains("leeway") &&
        navigationJson.at("leeway").is_object()) {

        const auto& leewayJson = navigationJson.at("leeway");

        taskDefinition.navigation.leeway.closeHauled =
            LoadLeewayRange(leewayJson, "close_hauled");

        taskDefinition.navigation.leeway.beamReach =
            LoadLeewayRange(leewayJson, "beam_reach");

        taskDefinition.navigation.leeway.broadReach =
            LoadLeewayRange(leewayJson, "broad_reach");

        taskDefinition.navigation.leeway.running =
            LoadLeewayRange(leewayJson, "running");
    }
}

}

bool JsonTaskLoader::LoadFromFile(const wxString& filePath,
                                  TaskDefinition& outDefinition,
                                  wxString* errorMessage)
{
    std::ifstream file(filePath.ToStdString());
    if (!file.is_open()) {
        if (errorMessage) {
            *errorMessage = wxString::Format(
                "Cannot open JSON task file: %s", filePath);
        }
        return false;
    }
    return LoadFromStream(file, outDefinition, errorMessage);
}

bool JsonTaskLoader::LoadFromStream(std::istream& input,
                                    TaskDefinition& outDefinition,
                                    wxString* errorMessage)
{
    try {
        json root;
        input >> root;

        TaskDefinition task;

        if (!root.contains("schema_version") ||
            !root.at("schema_version").is_string()) {

            if (errorMessage) {
                *errorMessage =
                    "Missing or invalid schema_version";
            }

            return false;
        }

        task.schemaVersion =
            root.at("schema_version")
                .get<std::string>();

        if (task.schemaVersion != "2.0.0") {
            if (errorMessage) {
                *errorMessage =
                    wxString::Format(
                        "Unsupported schema_version: %s",
                        wxString::FromUTF8(
                            task.schemaVersion.c_str()
                        ).c_str()
                    );
            }

            return false;
        }

        if (!ParseMeta(root, task, errorMessage)) return false;
        if (!ParseChartBounds(root, task, errorMessage)) return false;

        LoadNavigationData(root.at("task"), task);
        LoadPois(root, task);

        wxLogMessage(
            "JsonTaskLoader: navigation data: deviation=%zu leeway=%d pois=%zu",
            task.navigation.compassDeviationTable.size(),
            task.navigation.leeway.HasData() ? 1 : 0,
            task.pois.size()
        );

        if (!ParseSolutionComment(
                root,
                task,
                errorMessage
            )) {

            return false;
        }

        if (!ParsePositions(root, task, errorMessage)) return false;
        if (!ParseLegs(root, task, errorMessage)) return false;
        if (!ParseSteps(root, task, errorMessage)) return false;

    if (!ValidateChartBounds(task, errorMessage)) {
        return false;
    }

    if (!ValidateReferences(task, errorMessage)) {
        return false;
    }

    for (TaskStep& step : task.steps) {
        TaskStepResolver::ResolveStepExpectations(
            step,
            task.solution
        );
    }

    for (const TaskStep& step : task.steps) {
        if (step.type == TaskStepType::PositionMarker &&
            !step.hasResolvedExpectedEnd) {

            if (errorMessage) {
                *errorMessage = wxString::Format(
                    "Invalid step %s: position marker step has no resolved expected position",
                    step.id
                );
            }

            return false;
        }

        if (step.type == TaskStepType::DeadReckoningLeg) {
            if (!step.hasResolvedExpectedStart) {
                if (errorMessage) {
                    *errorMessage = wxString::Format(
                        "Invalid step %s: dead reckoning step has no resolved start position",
                        step.id
                    );
                }

                return false;
            }

            if (!step.hasResolvedExpectedEnd) {
                if (errorMessage) {
                    *errorMessage = wxString::Format(
                        "Invalid step %s: dead reckoning step has no resolved end position",
                        step.id
                    );
                }

                return false;
            }

            if (!step.hasExpectedCourseDeg) {
                if (errorMessage) {
                    *errorMessage = wxString::Format(
                        "Invalid step %s: dead reckoning step has no expected course",
                        step.id
                    );
                }

                return false;
            }

            if (!step.hasExpectedDistanceNm) {
                if (errorMessage) {
                    *errorMessage = wxString::Format(
                        "Invalid step %s: dead reckoning step has no expected distance",
                        step.id
                    );
                }

                return false;
            }
        }
    }

    task.isValid = true;
    outDefinition = task;

    return true;
    } catch (const std::exception& ex) {
        if (errorMessage) {
            *errorMessage = wxString::Format(
                "Failed to load JSON task: %s",
                ex.what()
            );
        }

        return false;
    }
}

}
