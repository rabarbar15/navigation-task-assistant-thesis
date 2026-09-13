#include "taskcreator/TaskDraftLoader.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <string>

namespace taskcreator {

namespace {

using json = nlohmann::json;

wxString FromUtf8(
    const std::string& value
)
{
    return wxString::FromUTF8(
        value.c_str()
    );
}

bool ReadJsonFile(
    const wxString& filePath,
    json& outJson,
    wxString* errorMessage
)
{
    try {
        std::ifstream file(
            filePath.ToStdString(),
            std::ios::binary
        );

        if (!file.is_open()) {
            if (errorMessage) {
                *errorMessage =
                    wxString::Format(
                        "Cannot open draft file: %s",
                        filePath.c_str()
                    );
            }

            return false;
        }

        file >> outJson;
        return true;
    } catch (const std::exception& exception) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    "Invalid draft JSON: %s",
                    wxString::FromUTF8(
                        exception.what()
                    ).c_str()
                );
        }

        return false;
    }
}

bool IsDraftRoot(
    const json& root
)
{
    return root.is_object() &&
           root.value(
               "draft_format",
               std::string()
           ) ==
               "navigation_task_creator_draft";
}

task::GeoPoint ParsePoint(
    const json& value
)
{
    task::GeoPoint point;

    if (!value.is_object()) {
        return point;
    }

    point.lat =
        value.value("lat", 0.0);

    point.lon =
        value.value("lon", 0.0);

    return point;
}

task::GeoBounds ParseBounds(
    const json& value
)
{
    task::GeoBounds bounds;

    if (!value.is_object()) {
        return bounds;
    }

    bounds.northLatDeg =
        value.value(
            "north_lat_deg",
            0.0
        );

    bounds.southLatDeg =
        value.value(
            "south_lat_deg",
            0.0
        );

    bounds.westLonDeg =
        value.value(
            "west_lon_deg",
            0.0
        );

    bounds.eastLonDeg =
        value.value(
            "east_lon_deg",
            0.0
        );

    bounds.marginTopNm =
        value.value(
            "margin_top_nm",
            0.0
        );

    bounds.marginBottomNm =
        value.value(
            "margin_bottom_nm",
            0.0
        );

    bounds.marginLeftNm =
        value.value(
            "margin_left_nm",
            0.0
        );

    bounds.marginRightNm =
        value.value(
            "margin_right_nm",
            0.0
        );

    bounds.isValid =
        value.value(
            "is_valid",
            false
        );

    return bounds;
}

task::LeewayRange ParseLeewayRange(
    const json& value
)
{
    task::LeewayRange range;

    if (!value.is_object()) {
        return range;
    }

    range.minDeg =
        value.value("min_deg", 0.0);

    range.maxDeg =
        value.value("max_deg", 0.0);

    range.valueDeg =
        value.value("value_deg", 0.0);

    range.isValid =
        value.value("is_valid", false);

    return range;
}

bool ParseStepType(
    const std::string& text,
    task::TaskStepType& outType
)
{
    using Type = task::TaskStepType;

    if (text == "none") {
        outType = Type::None;
    } else if (text == "read_task") {
        outType = Type::ReadTask;
    } else if (text == "position_marker") {
        outType = Type::PositionMarker;
    } else if (text == "magnetic_variation") {
        outType = Type::MagneticVariation;
    } else if (text == "course_conversion") {
        outType = Type::CourseConversion;
    } else if (text == "leeway_selection") {
        outType = Type::LeewaySelection;
    } else if (text == "speed_time_distance") {
        outType = Type::SpeedTimeDistance;
    } else if (text == "dead_reckoning_leg") {
        outType = Type::DeadReckoningLeg;
    } else if (text == "course_to_object") {
        outType = Type::CourseToObject;
    } else if (text == "passing_object") {
        outType = Type::PassingObject;
    } else if (text == "bearing_line") {
        outType = Type::BearingLine;
    } else if (text == "bearing_fix") {
        outType = Type::BearingFix;
    } else if (text == "route_segment") {
        outType = Type::RouteSegment;
    } else if (text == "manual_plot") {
        outType = Type::ManualPlot;
    } else if (text == "summary") {
        outType = Type::Summary;
    } else if (text == "calculation_form") {
        outType = Type::CalculationForm;
    } else {
        return false;
    }

    return true;
}

bool ParseCourseLineInteractionMode(
    const std::string& text,
    task::CourseLineInteractionMode& outMode
)
{
    using Mode =
        task::CourseLineInteractionMode;

    if (text == "full_leg") {
        outMode = Mode::FullLeg;
        return true;
    }

    if (text == "course_then_distance") {
        outMode =
            Mode::CourseThenDistance;

        return true;
    }

    return false;
}

bool ParseToolHint(
    const std::string& text,
    task::ToolHint& outHint
)
{
    using Hint = task::ToolHint;

    if (text == "None") {
        outHint = Hint::None;
    } else if (text == "PositionMarkerTool") {
        outHint = Hint::PositionMarkerTool;
    } else if (text == "CourseLineTool") {
        outHint = Hint::CourseLineTool;
    } else if (text == "BearingLineTool") {
        outHint = Hint::BearingLineTool;
    } else if (text == "BearingFixTool") {
        outHint = Hint::BearingFixTool;
    } else if (text == "NauticalDividerTool") {
        outHint = Hint::NauticalDividerTool;
    } else if (text == "CourseConversionTool") {
        outHint = Hint::CourseConversionTool;
    } else if (text == "LeewayTool") {
        outHint = Hint::LeewayTool;
    } else if (text == "SpeedTimeDistanceTool") {
        outHint = Hint::SpeedTimeDistanceTool;
    } else if (text == "PlottingTriangleTool") {
        outHint = Hint::PlottingTriangleTool;
    } else if (text == "ParallelRulerTool") {
        outHint = Hint::ParallelRulerTool;
    } else if (text == "CalculationFormTool") {
        outHint = Hint::CalculationFormTool;
    } else {
        return false;
    }

    return true;
}

void ParseSolution(
    const json& value,
    task::TaskSolution& solution
)
{
    if (!value.is_object()) {
        return;
    }

    solution.comment =
        FromUtf8(
            value.value(
                "comment",
                std::string()
            )
        );

    solution.hasComment =
        value.value(
            "has_comment",
            false
        );

    const auto positionsIterator =
        value.find("positions");

    if (positionsIterator != value.end() &&
        positionsIterator->is_array()) {

        for (const json& item :
             *positionsIterator) {

            task::SolutionPosition position;

            position.id =
                item.value(
                    "id",
                    std::string()
                );

            position.label =
                FromUtf8(
                    item.value(
                        "label",
                        std::string()
                    )
                );

            const auto pointIterator =
                item.find("point");

            if (pointIterator != item.end()) {
                position.point =
                    ParsePoint(
                        *pointIterator
                    );
            }

            position.isValid =
                item.value(
                    "is_valid",
                    false
                );

            position.logNm =
                item.value(
                    "log_nm",
                    0.0
                );

            position.hasLogNm =
                item.value(
                    "has_log_nm",
                    false
                );

            solution.positions.push_back(
                position
            );
        }
    }

    const auto legsIterator =
        value.find("legs");

    if (legsIterator != value.end() &&
        legsIterator->is_array()) {

        for (const json& item :
             *legsIterator) {

            task::SolutionLeg leg;

            leg.id =
                item.value(
                    "id",
                    std::string()
                );

            leg.fromPositionId =
                item.value(
                    "from_position_id",
                    std::string()
                );

            leg.toPositionId =
                item.value(
                    "to_position_id",
                    std::string()
                );

            leg.courseOverGroundDeg =
                item.value(
                    "course_over_ground_deg",
                    0.0
                );

            leg.distanceNm =
                item.value(
                    "distance_nm",
                    0.0
                );

            leg.hasCourseOverGroundDeg =
                item.value(
                    "has_course_over_ground_deg",
                    false
                );

            leg.hasDistanceNm =
                item.value(
                    "has_distance_nm",
                    false
                );

            leg.isValid =
                item.value(
                    "is_valid",
                    false
                );

            solution.legs.push_back(
                leg
            );
        }
    }
}

bool ParseSteps(
    const json& value,
    std::vector<task::TaskStep>& steps,
    wxString* errorMessage
)
{
    if (!value.is_array()) {
        return true;
    }

    for (const json& item : value) {
        task::TaskStep step;

        step.id =
            item.value(
                "id",
                std::string()
            );

        if (!ParseStepType(
                item.value(
                    "type",
                    std::string("none")
                ),
                step.type
            )) {

            if (errorMessage) {
                *errorMessage =
                    "Draft contains an unknown step type.";
            }

            return false;
        }

        if (!ParseToolHint(
                item.value(
                    "tool_hint",
                    std::string("None")
                ),
                step.toolHint
            )) {

            if (errorMessage) {
                *errorMessage =
                    "Draft contains an unknown tool hint.";
            }

            return false;
        }

        step.title =
            FromUtf8(
                item.value(
                    "title",
                    std::string()
                )
            );

        step.instruction =
            FromUtf8(
                item.value(
                    "instruction",
                    std::string()
                )
            );

        step.expectedPositionId =
            item.value(
                "expected_position_id",
                std::string()
            );

        step.expectedLegId =
            item.value(
                "expected_leg_id",
                std::string()
            );

        step.expectedObservationId =
            item.value(
                "expected_observation_id",
                std::string()
            );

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

        step.expectedPoiId =
            item.value(
                "expected_poi_id",
                std::string()
            );

        step.hasExpectedPositionId =
            item.value(
                "has_expected_position_id",
                false
            );

        step.hasExpectedLegId =
            item.value(
                "has_expected_leg_id",
                false
            );

        step.hasExpectedObservationId =
            item.value(
                "has_expected_observation_id",
                false
            );

        step.hasExpectedPoiId =
            item.value(
                "has_expected_poi_id",
                false
            );

        step.lockedStartPositionId =
            item.value(
                "locked_start_position_id",
                std::string()
            );

        step.hasLockedStartPositionId =
            item.value(
                "has_locked_start_position_id",
                false
            );

        const std::string courseLineModeText =
            item.value(
                "course_line_mode",
                std::string("full_leg")
            );

        if (
            !ParseCourseLineInteractionMode(
                courseLineModeText,
                step.courseLineInteractionMode
            )
        ) {

            step.courseLineInteractionMode =
                task::CourseLineInteractionMode::
                    FullLeg;
        }

        const auto startIterator =
            item.find(
                "resolved_expected_start"
            );

        if (startIterator != item.end()) {
            step.resolvedExpectedStart =
                ParsePoint(*startIterator);
        }

        step.hasResolvedExpectedStart =
            item.value(
                "has_resolved_expected_start",
                false
            );

        const auto endIterator =
            item.find(
                "resolved_expected_end"
            );

        if (endIterator != item.end()) {
            step.resolvedExpectedEnd =
                ParsePoint(*endIterator);
        }

        step.hasResolvedExpectedEnd =
            item.value(
                "has_resolved_expected_end",
                false
            );

        step.expectedCourseDeg =
            item.value(
                "expected_course_deg",
                0.0
            );

        step.hasExpectedCourseDeg =
            item.value(
                "has_expected_course_deg",
                false
            );

        step.expectedDistanceNm =
            item.value(
                "expected_distance_nm",
                0.0
            );

        step.hasExpectedDistanceNm =
            item.value(
                "has_expected_distance_nm",
                false
            );

        step.toleranceM =
            item.value(
                "tolerance_m",
                0.0
            );

        step.hasToleranceM =
            item.value(
                "has_tolerance_m",
                false
            );

        step.toleranceDeg =
            item.value(
                "tolerance_deg",
                0.0
            );

        step.hasToleranceDeg =
            item.value(
                "has_tolerance_deg",
                false
            );

        step.toleranceNumeric =
            item.value(
                "tolerance_numeric",
                0.0
            );

        step.hasToleranceNumeric =
            item.value(
                "has_tolerance_numeric",
                false
            );

        step.showResultLabel =
            item.value(
                "show_result_label",
                false
            );

        step.resultLabel =
            FromUtf8(
                item.value(
                    "result_label",
                    std::string()
                )
            );

        step.showExpectedToUser =
            item.value(
                "show_expected_to_user",
                false
            );

        step.isValid =
            item.value(
                "is_valid",
                false
            );

        const auto valuesIterator =
            item.find("expected_values");

        if (valuesIterator != item.end() &&
            valuesIterator->is_array()) {

            for (const json& valueItem :
                 *valuesIterator) {

                task::CalculationExpectedValue
                    expectedValue;

                expectedValue.id =
                    valueItem.value(
                        "id",
                        std::string()
                    );

                expectedValue.label =
                    FromUtf8(
                        valueItem.value(
                            "label",
                            std::string()
                        )
                    );

                expectedValue.unit =
                    FromUtf8(
                        valueItem.value(
                            "unit",
                            std::string()
                        )
                    );

                bool hasExplicitValueType = false;

                const std::string valueTypeText =
                    valueItem.value(
                        "value_type",
                        std::string()
                    );

                task::CalculationValueType parsedValueType;

                if (
                    task::TryParseCalculationValueType(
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
                    valueItem.value(
                        "value",
                        0.0
                    );

                expectedValue.tolerance =
                    valueItem.value(
                        "tolerance",
                        0.0
                    );

                const auto sourceIterator =
                    valueItem.find(
                        "expected_source"
                    );

                if (
                    sourceIterator !=
                        valueItem.end() &&
                    sourceIterator->is_object()
                ) {
                    const std::string sourceType =
                        sourceIterator->value(
                            "type",
                            std::string()
                        );

                    task::
                        CalculationExpectedValueSource
                            parsedSource;

                    if (
                        task::
                            TryParseCalculationExpectedValueSource(
                                sourceType,
                                parsedSource
                            )
                    ) {
                        expectedValue.source =
                            parsedSource;

                        if (expectedValue.UsesReferenceLeg()) {
                            expectedValue.referenceLegId =
                                sourceIterator->value(
                                    "leg_id",
                                    std::string()
                                );
                        }
                        else if (
                            expectedValue.UsesMagneticVariation()
                        ) {
                            expectedValue.magneticVariationPositionId =
                                sourceIterator->value(
                                    "position_id",
                                    std::string()
                                );

                            expectedValue.magneticVariationYear =
                                sourceIterator->value(
                                    "year",
                                    0.0
                                );
                        }
                        else if (
                            expectedValue.UsesCourseConversion()
                        ) {
                            const std::string courseInputText =
                                sourceIterator->value(
                                    "input",
                                    std::string()
                                );

                            if (!courseInputText.empty()) {
                                task::TryParseCourseConversionInput(
                                    courseInputText,
                                    expectedValue.courseConversionInput
                                );
                            }

                            expectedValue.courseConversionCompassCourseDeg =
                                sourceIterator->value(
                                    "compass_course_deg",
                                    0.0
                                );

                            expectedValue.courseConversionCourseThroughWaterDeg =
                                sourceIterator->value(
                                    "course_through_water_deg",
                                    0.0
                                );

                            expectedValue.courseConversionPositionId =
                                sourceIterator->value(
                                    "position_id",
                                    std::string()
                                );

                            expectedValue.courseConversionYear =
                                sourceIterator->value(
                                    "year",
                                    0.0
                                );

                            expectedValue.courseConversionWindFromDeg =
                                sourceIterator->value(
                                    "wind_from_deg",
                                    0.0
                                );

                            const std::string outputText =
                                sourceIterator->value(
                                    "output",
                                    std::string()
                                );

                            task::TryParseCourseConversionOutput(
                                outputText,
                                expectedValue.courseConversionOutput
                            );
                        }
                    }
                }

                if (!hasExplicitValueType) {
                    expectedValue.valueType =
                        task::
                            InferLegacyCalculationValueType(
                                expectedValue.unit,
                                expectedValue.source
                            );
                }

                expectedValue.isValid =
                    valueItem.value(
                        "is_valid",
                        false
                    );

                step.expectedValues.push_back(
                    expectedValue
                );
            }
        }

        steps.push_back(step);
    }

    return true;
}

void ParseNavigation(
    const json& value,
    task::TaskNavigationData& navigation
)
{
    if (!value.is_object()) {
        return;
    }

    const auto timezoneIterator =
        value.find("timezone");

    if (timezoneIterator != value.end() &&
        timezoneIterator->is_object()) {

        navigation.timezone.name =
            FromUtf8(
                timezoneIterator->value(
                    "name",
                    std::string()
                )
            );

        navigation.timezone.offset =
            FromUtf8(
                timezoneIterator->value(
                    "offset",
                    std::string()
                )
            );

        navigation.timezone.isValid =
            timezoneIterator->value(
                "is_valid",
                false
            );
    }

    const auto variationIterator =
        value.find(
            "magnetic_variation_list"
        );

    if (variationIterator != value.end() &&
        variationIterator->is_array()) {

        for (const json& item :
             *variationIterator) {

            task::MagneticVariationEntry entry;

            entry.baseDeg =
                item.value("base_deg", 0.0);

            entry.baseYear =
                item.value("base_year", 0);

            entry.annualChangeDeg =
                item.value(
                    "annual_change_deg",
                    0.0
                );

            entry.lat =
                item.value("lat", 0.0);

            entry.lon =
                item.value("lon", 0.0);

            entry.rangeNm =
                item.value("range_nm", 0.0);

            entry.isValid =
                item.value(
                    "is_valid",
                    false
                );

            navigation
                .magneticVariationList
                .push_back(entry);
        }
    }

    const auto deviationIterator =
        value.find(
            "compass_deviation_table"
        );

    if (deviationIterator != value.end() &&
        deviationIterator->is_array()) {

        for (const json& item :
             *deviationIterator) {

            task::CompassDeviationEntry entry;

            entry.headingDeg =
                item.value(
                    "heading_deg",
                    0.0
                );

            entry.deviationDeg =
                item.value(
                    "deviation_deg",
                    0.0
                );

            navigation
                .compassDeviationTable
                .push_back(entry);
        }
    }

    const auto leewayIterator =
        value.find("leeway");

    if (leewayIterator != value.end() &&
        leewayIterator->is_object()) {

        const auto closeIterator =
            leewayIterator->find(
                "close_hauled"
            );

        if (closeIterator !=
            leewayIterator->end()) {

            navigation.leeway.closeHauled =
                ParseLeewayRange(
                    *closeIterator
                );
        }

        const auto beamIterator =
            leewayIterator->find(
                "beam_reach"
            );

        if (beamIterator !=
            leewayIterator->end()) {

            navigation.leeway.beamReach =
                ParseLeewayRange(
                    *beamIterator
                );
        }

        const auto broadIterator =
            leewayIterator->find(
                "broad_reach"
            );

        if (broadIterator !=
            leewayIterator->end()) {

            navigation.leeway.broadReach =
                ParseLeewayRange(
                    *broadIterator
                );
        }

        const auto runningIterator =
            leewayIterator->find(
                "running"
            );

        if (runningIterator !=
            leewayIterator->end()) {

            navigation.leeway.running =
                ParseLeewayRange(
                    *runningIterator
                );
        }
    }
}

void ParsePois(
    const json& value,
    std::vector<task::TaskPoi>& pois
)
{
    if (!value.is_array()) {
        return;
    }

    for (const json& item : value) {
        task::TaskPoi poi;

        poi.id =
            item.value(
                "id",
                std::string()
            );

        poi.name =
            item.value(
                "name",
                std::string()
            );

        poi.type =
            item.value(
                "type",
                std::string()
            );

        poi.description =
            item.value(
                "description",
                std::string()
            );

        const auto pointIterator =
            item.find("point");

        if (pointIterator != item.end()) {
            poi.point =
                ParsePoint(*pointIterator);
        }

        poi.isValid =
            item.value(
                "is_valid",
                false
            );

        pois.push_back(poi);
    }
}

bool ParseDefinition(
    const json& value,
    task::TaskDefinition& definition,
    wxString* errorMessage
)
{
    if (!value.is_object()) {
        if (errorMessage) {
            *errorMessage =
                "Draft does not contain a valid task definition.";
        }

        return false;
    }

    definition.schemaVersion =
        value.value(
            "schema_version",
            std::string("2.0.0")
        );

    const auto metaIterator =
        value.find("meta");

    if (metaIterator != value.end() &&
        metaIterator->is_object()) {

        definition.meta.title =
            FromUtf8(
                metaIterator->value(
                    "title",
                    std::string()
                )
            );

        definition.meta.description =
            FromUtf8(
                metaIterator->value(
                    "description",
                    std::string()
                )
            );

        definition.meta.author =
            FromUtf8(
                metaIterator->value(
                    "author",
                    std::string()
                )
            );

        definition.meta.contentMd =
            FromUtf8(
                metaIterator->value(
                    "content_md",
                    std::string()
                )
            );
    }

    definition.chartFileName =
        FromUtf8(
            value.value(
                "chart_file_name",
                std::string()
            )
        );

    definition.hasChartFileName =
        value.value(
            "has_chart_file_name",
            false
        );

    const auto boundsIterator =
        value.find("chart_bounds");

    if (boundsIterator != value.end()) {
        definition.chartBounds =
            ParseBounds(*boundsIterator);
    }

    const auto solutionIterator =
        value.find("solution");

    if (solutionIterator != value.end()) {
        ParseSolution(
            *solutionIterator,
            definition.solution
        );
    }

    const auto stepsIterator =
        value.find("steps");

    if (stepsIterator != value.end()) {
        if (!ParseSteps(
                *stepsIterator,
                definition.steps,
                errorMessage
            )) {

            return false;
        }
    }

    const auto navigationIterator =
        value.find("navigation");

    if (navigationIterator != value.end()) {
        ParseNavigation(
            *navigationIterator,
            definition.navigation
        );
    }

    const auto poisIterator =
        value.find("pois");

    if (poisIterator != value.end()) {
        ParsePois(
            *poisIterator,
            definition.pois
        );
    }

    definition.isValid =
        value.value(
            "is_valid",
            false
        );

    return true;
}

}

bool TaskDraftLoader::IsDraftFile(
    const wxString& filePath
)
{
    json root;

    if (!ReadJsonFile(
            filePath,
            root,
            nullptr
        )) {

        return false;
    }

    return IsDraftRoot(root);
}

bool TaskDraftLoader::LoadFromFile(
    const wxString& filePath,
    task::TaskDefinition& outDefinition,
    wxString* errorMessage
)
{
    json root;

    if (!ReadJsonFile(
            filePath,
            root,
            errorMessage
        )) {

        return false;
    }

    if (!IsDraftRoot(root)) {
        if (errorMessage) {
            *errorMessage =
                "The selected file is not a Task Creator draft.";
        }

        return false;
    }

    const std::string version =
        root.value(
            "draft_format_version",
            std::string()
        );

    if (version != "1.0.0") {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    "Unsupported draft format version: %s",
                    wxString::FromUTF8(
                        version.c_str()
                    ).c_str()
                );
        }

        return false;
    }

    const auto definitionIterator =
        root.find("task_definition");

    if (definitionIterator == root.end()) {
        if (errorMessage) {
            *errorMessage =
                "Draft does not contain task_definition.";
        }

        return false;
    }

    task::TaskDefinition definition;

    if (!ParseDefinition(
            *definitionIterator,
            definition,
            errorMessage
        )) {

        return false;
    }

    outDefinition =
        std::move(definition);

    return true;
}

}
