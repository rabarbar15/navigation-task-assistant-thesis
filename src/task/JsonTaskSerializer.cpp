#include "task/JsonTaskSerializer.h"

#include <fstream>
#include <string>

namespace task {

namespace {

using json = nlohmann::json;

std::string ToUtf8(
    const wxString& value
)
{
    return std::string(
        value.utf8_str()
    );
}

const char* StepTypeToString(
    TaskStepType type
)
{
    switch (type) {
        case TaskStepType::ReadTask:
            return "read_task";

        case TaskStepType::PositionMarker:
            return "position_marker";

        case TaskStepType::MagneticVariation:
            return "magnetic_variation";

        case TaskStepType::CourseConversion:
            return "course_conversion";

        case TaskStepType::LeewaySelection:
            return "leeway_selection";

        case TaskStepType::SpeedTimeDistance:
            return "speed_time_distance";

        case TaskStepType::DeadReckoningLeg:
            return "dead_reckoning_leg";

        case TaskStepType::CourseToObject:
            return "course_to_object";

        case TaskStepType::PassingObject:
            return "passing_object";

        case TaskStepType::BearingLine:
            return "bearing_line";

        case TaskStepType::BearingFix:
            return "bearing_fix";

        case TaskStepType::RouteSegment:
            return "route_segment";

        case TaskStepType::ManualPlot:
            return "manual_plot";

        case TaskStepType::Summary:
            return "summary";

        case TaskStepType::CalculationForm:
            return "calculation_form";

        case TaskStepType::None:
        default:
            return "none";
    }
}

const char* ToolHintToString(
    ToolHint toolHint
)
{
    switch (toolHint) {
        case ToolHint::PositionMarkerTool:
            return "PositionMarkerTool";

        case ToolHint::CourseLineTool:
            return "CourseLineTool";

        case ToolHint::BearingLineTool:
            return "BearingLineTool";

        case ToolHint::BearingFixTool:
            return "BearingFixTool";

        case ToolHint::NauticalDividerTool:
            return "NauticalDividerTool";

        case ToolHint::CourseConversionTool:
            return "CourseConversionTool";

        case ToolHint::LeewayTool:
            return "LeewayTool";

        case ToolHint::SpeedTimeDistanceTool:
            return "SpeedTimeDistanceTool";

        case ToolHint::PlottingTriangleTool:
            return "PlottingTriangleTool";

        case ToolHint::ParallelRulerTool:
            return "ParallelRulerTool";

        case ToolHint::CalculationFormTool:
            return "CalculationFormTool";

        case ToolHint::None:
        default:
            return nullptr;
    }
}

json SerializeLeewayRange(
    const LeewayRange& range
)
{
    return {
        {
            "range",
            {
                { "min_deg", range.minDeg },
                { "max_deg", range.maxDeg }
            }
        },
        { "value_deg", range.valueDeg }
    };
}

json SerializeMeta(
    const TaskMeta& meta
)
{
    return {
        { "title", ToUtf8(meta.title) },
        { "desc", ToUtf8(meta.description) },
        { "author", ToUtf8(meta.author) },
        { "content_md", ToUtf8(meta.contentMd) }
    };
}

json SerializeChart(
    const TaskDefinition& definition
)
{
    const GeoBounds& bounds =
        definition.chartBounds;

    json chartJson =
        json::object();

    if (definition.hasChartFileName) {
        chartJson["file_name"] =
            ToUtf8(
                definition.chartFileName
            );
    }

    chartJson["bounds"] = {
        {
            "north_lat_deg",
            bounds.northLatDeg
        },
        {
            "south_lat_deg",
            bounds.southLatDeg
        },
        {
            "west_lon_deg",
            bounds.westLonDeg
        },
        {
            "east_lon_deg",
            bounds.eastLonDeg
        }
    };

    chartJson["margins"] = {
        { "top", bounds.marginTopNm },
        { "bottom", bounds.marginBottomNm },
        { "left", bounds.marginLeftNm },
        { "right", bounds.marginRightNm }
    };

    return chartJson;
}

json SerializeNavigation(
    const TaskNavigationData& navigation
)
{
    json navigationJson =
        json::object();

    if (navigation.timezone.isValid) {
        navigationJson["timezone"] = {
            {
                "name",
                ToUtf8(
                    navigation.timezone.name
                )
            },
            {
                "offset",
                ToUtf8(
                    navigation.timezone.offset
                )
            }
        };
    }

    json magneticVariationJson =
        json::array();

    for (const MagneticVariationEntry& entry :
        navigation.magneticVariationList) {

        if (!entry.isValid) {
            continue;
        }

        magneticVariationJson.push_back({
            {
                "base_deg",
                entry.baseDeg
            },
            {
                "base_year",
                entry.baseYear
            },
            {
                "annual_change_deg",
                entry.annualChangeDeg
            },
            {
                "lat",
                entry.lat
            },
            {
                "lon",
                entry.lon
            },
            {
                "range_nm",
                entry.rangeNm
            }
        });
    }

    navigationJson["magnetic_variation_list"] =
        std::move(magneticVariationJson);

    json deviationTableJson =
        json::array();

    for (const CompassDeviationEntry& entry :
         navigation.compassDeviationTable) {

        deviationTableJson.push_back({
            { "heading_deg", entry.headingDeg },
            { "deviation_deg", entry.deviationDeg }
        });
    }

    navigationJson["compass_deviation_table"] =
        deviationTableJson;

    json leewayJson =
        json::object();

    if (navigation.leeway.closeHauled.isValid) {
        leewayJson["close_hauled"] =
            SerializeLeewayRange(
                navigation.leeway.closeHauled
            );
    }

    if (navigation.leeway.beamReach.isValid) {
        leewayJson["beam_reach"] =
            SerializeLeewayRange(
                navigation.leeway.beamReach
            );
    }

    if (navigation.leeway.broadReach.isValid) {
        leewayJson["broad_reach"] =
            SerializeLeewayRange(
                navigation.leeway.broadReach
            );
    }

    if (navigation.leeway.running.isValid) {
        leewayJson["running"] =
            SerializeLeewayRange(
                navigation.leeway.running
            );
    }

    navigationJson["leeway"] =
        leewayJson;

    return navigationJson;
}

json SerializePois(
    const std::vector<TaskPoi>& pois
)
{
    json poisJson =
        json::array();

    for (const TaskPoi& poi : pois) {
        json itemJson = {
            { "id", poi.id },
            { "name", poi.name },
            { "type", poi.type },
            { "description", poi.description },
            { "lat", poi.point.lat },
            { "lon", poi.point.lon }
        };

        poisJson.push_back(
            std::move(itemJson)
        );
    }

    return poisJson;
}

json SerializePositions(
    const TaskSolution& solution
)
{
    json positionsJson =
        json::array();

    for (const SolutionPosition& position :
         solution.positions) {

        json itemJson = {
            { "id", position.id },
            { "label", ToUtf8(position.label) },
            {
                "position",
                {
                    { "lat", position.point.lat },
                    { "lon", position.point.lon }
                }
            }
        };

        if (position.hasLogNm) {
            itemJson["log_nm"] =
                position.logNm;
        }

        positionsJson.push_back(
            std::move(itemJson)
        );
    }

    return positionsJson;
}

json SerializeLegs(
    const TaskSolution& solution
)
{
    json legsJson =
        json::array();

    for (const SolutionLeg& leg :
         solution.legs) {

        json itemJson = {
            { "id", leg.id },
            {
                "from_position_id",
                leg.fromPositionId
            },
            {
                "to_position_id",
                leg.toPositionId
            }
        };

        if (leg.hasCourseOverGroundDeg) {
            itemJson["course_over_ground_deg"] =
                leg.courseOverGroundDeg;
        }

        if (leg.hasDistanceNm) {
            itemJson["distance_nm"] =
                leg.distanceNm;
        }

        legsJson.push_back(
            std::move(itemJson)
        );
    }

    return legsJson;
}

json SerializeExpectedValues(
    const TaskStep& step
)
{
    json expectedValuesJson =
        json::array();

    for (const CalculationExpectedValue& value :
         step.expectedValues) {

        json valueJson = {
            { "id", value.id },
            { "label", ToUtf8(value.label) },
            { "unit", ToUtf8(value.unit) },
            {
                "value_type",
                CalculationValueTypeToString(
                    value.valueType
                )
            },
            { "value", value.value },
            { "tolerance", value.tolerance }
        };

        if (value.UsesReferenceLeg()) {
            valueJson["expected_source"] = {
                {
                    "type",
                    CalculationExpectedValueSourceToString(
                        value.source
                    )
                },
                {
                    "leg_id",
                    value.referenceLegId
                }
            };
        }
        else if (value.UsesMagneticVariation()) {
            valueJson["expected_source"] = {
                {
                    "type",
                    CalculationExpectedValueSourceToString(
                        value.source
                    )
                },
                {
                    "position_id",
                    value.magneticVariationPositionId
                },
                {
                    "year",
                    value.magneticVariationYear
                }
            };
        }
        else if (value.UsesCourseConversion()) {
            json sourceJson = {
                {
                    "type",
                    CalculationExpectedValueSourceToString(
                        value.source
                    )
                },
                {
                    "input",
                    CourseConversionInputToString(
                        value.courseConversionInput
                    )
                },
                {
                    "output",
                    CourseConversionOutputToString(
                        value.courseConversionOutput
                    )
                }
            };

            const bool reverseConversion =
                value.courseConversionInput ==
                CourseConversionInput::
                    CourseThroughWater;

            if (reverseConversion) {
                sourceJson["course_through_water_deg"] =
                    value
                        .courseConversionCourseThroughWaterDeg;
            }
            else {
                sourceJson["compass_course_deg"] =
                    value.courseConversionCompassCourseDeg;
            }

            const bool needsPositionAndYear =
                reverseConversion ||
                value.courseConversionOutput ==
                    CourseConversionOutput::TrueCourse ||
                value.courseConversionOutput ==
                    CourseConversionOutput::
                        CourseThroughWater;

            if (needsPositionAndYear) {
                sourceJson["position_id"] =
                    value.courseConversionPositionId;

                sourceJson["year"] =
                    value.courseConversionYear;
            }

            const bool needsWind =
                reverseConversion ||
                value.courseConversionOutput ==
                    CourseConversionOutput::
                        CourseThroughWater;

            if (needsWind) {
                sourceJson["wind_from_deg"] =
                    value.courseConversionWindFromDeg;
            }

            valueJson["expected_source"] =
                std::move(sourceJson);
        }

        expectedValuesJson.push_back(
            valueJson
        );
    }

    return expectedValuesJson;
}

const char* CourseLineInteractionModeToString(
    CourseLineInteractionMode mode
)
{
    switch (mode) {
        case CourseLineInteractionMode::
            CourseThenDistance:

            return "course_then_distance";

        case CourseLineInteractionMode::FullLeg:
        default:

            return "full_leg";
    }
}

json SerializeSteps(
    const std::vector<TaskStep>& steps
)
{
    json stepsJson =
        json::array();

    for (const TaskStep& step : steps) {
        json itemJson = {
            { "id", step.id },
            {
                "type",
                StepTypeToString(
                    step.type
                )
            },
            {
                "title",
                ToUtf8(
                    step.title
                )
            },
            {
                "instruction",
                ToUtf8(
                    step.instruction
                )
            },
            {
                "show_expected_to_user",
                step.showExpectedToUser
            }
        };

        if (
            step.showResultLabel ||
            !step.resultLabel.IsEmpty()
        ) {
            itemJson["display"] = {
                {
                    "show_result_label",
                    step.showResultLabel
                },
                {
                    "result_label",
                    ToUtf8(
                        step.resultLabel
                    )
                }
            };
        }

        const char* toolHint =
            ToolHintToString(
                step.toolHint
            );

        if (toolHint != nullptr) {
            itemJson["tool_hint"] =
                toolHint;
        }

        if (step.hasExpectedPositionId) {
            itemJson["expected_position_id"] =
                step.expectedPositionId;
        }

        if (
            step.type ==
                TaskStepType::DeadReckoningLeg &&
            step.courseLineInteractionMode !=
                CourseLineInteractionMode::FullLeg
        ) {
            itemJson["course_line_mode"] =
                CourseLineInteractionModeToString(
                    step.courseLineInteractionMode
                );
        }

        if (step.hasLockedStartPositionId) {
            itemJson[
                "locked_start_position_id"
            ] =
                step.lockedStartPositionId;
        }

        if (
            step.hasCourseValueReference &&
            step.courseValueReference.IsValid()
        ) {
            itemJson[
                "course_value_reference"
            ] = {
                {
                    "source_step_id",
                    step.courseValueReference
                        .sourceStepId
                },
                {
                    "value_id",
                    step.courseValueReference
                        .valueId
                }
            };
        }

        if (
            step.hasDistanceValueReference &&
            step.distanceValueReference.IsValid()
        ) {
            itemJson[
                "distance_value_reference"
            ] = {
                {
                    "source_step_id",
                    step.distanceValueReference
                        .sourceStepId
                },
                {
                    "value_id",
                    step.distanceValueReference
                        .valueId
                }
            };
        }

        if (step.hasExpectedLegId) {
            itemJson["expected_leg_id"] =
                step.expectedLegId;
        }

        if (step.hasExpectedObservationId) {
            itemJson["expected_observation_id"] =
                step.expectedObservationId;
        }

        if (!step.sourceObservationIds.empty()) {
            itemJson["source_observation_ids"] =
                step.sourceObservationIds;
        }

        if (step.hasExpectedPoiId) {
            itemJson["expected_poi_id"] =
                step.expectedPoiId;
        }

        if (step.hasExpectedCourseDeg) {
            itemJson["expected_angle_deg"] =
                step.expectedCourseDeg;
        }

        if (step.hasToleranceM) {
            itemJson["tolerance_m"] =
                step.toleranceM;
        }

        if (step.hasToleranceDeg) {
            itemJson["tolerance_deg"] =
                step.toleranceDeg;
        }

        if (step.hasToleranceNumeric) {
            itemJson["tolerance_numeric"] =
                step.toleranceNumeric;
        }

        if (!step.expectedValues.empty()) {
            itemJson["expected_values"] =
                SerializeExpectedValues(step);
        }

        stepsJson.push_back(
            std::move(itemJson)
        );
    }

    return stepsJson;
}

}

nlohmann::json JsonTaskSerializer::ToJson(
    const TaskDefinition& definition
)
{
    json root;

    root["schema_version"] =
        definition.schemaVersion.empty()
            ? "2.0.0"
            : definition.schemaVersion;

    root["task"] = {
        {
            "meta",
            SerializeMeta(definition.meta)
        },
        {
            "navigation",
            SerializeNavigation(
                definition.navigation
            )
        },
        {
            "chart",
            SerializeChart(
                definition
            )
        }
    };

    root["poi"] =
        SerializePois(
            definition.pois
        );

    json solutionJson = {
        {
            "positions",
            SerializePositions(
                definition.solution
            )
        },
        {
            "legs",
            SerializeLegs(
                definition.solution
            )
        },
        {
            "steps",
            SerializeSteps(
                definition.steps
            )
        }
    };

    if (definition.solution.hasComment) {
        solutionJson["comment"] =
            ToUtf8(
                definition.solution.comment
            );
    } else {

        solutionJson["comment"] =
            nullptr;
    }

    root["solution"] =
        solutionJson;

    return root;
}

bool JsonTaskSerializer::SaveToFile(
    const TaskDefinition& definition,
    const wxString& filePath,
    wxString* errorMessage
)
{
    try {
        if (filePath.IsEmpty()) {
            if (errorMessage) {
                *errorMessage =
                    "JSON output path is empty";
            }

            return false;
        }

        std::ofstream file(
            filePath.ToStdString(),
            std::ios::binary |
            std::ios::trunc
        );

        if (!file.is_open()) {
            if (errorMessage) {
                *errorMessage =
                    wxString::Format(
                        "Cannot create JSON task file: %s",
                        filePath.c_str()
                    );
            }

            return false;
        }

        const std::string serialized =
            ToJson(definition).dump(2);

        file.write(
            serialized.data(),
            static_cast<std::streamsize>(
                serialized.size()
            )
        );

        file.put('\n');

        if (!file.good()) {
            if (errorMessage) {
                *errorMessage =
                    wxString::Format(
                        "Failed while writing JSON task file: %s",
                        filePath.c_str()
                    );
            }

            return false;
        }

        return true;
    } catch (const std::exception& exception) {
        if (errorMessage) {
            const wxString exceptionText =
                wxString::FromUTF8(
                    exception.what()
                );

            *errorMessage =
                wxString::Format(
                    "Failed to serialize JSON task: %s",
                    exceptionText.c_str()
                );
        }

        return false;
    }
}

}
