#include "taskcreator/TaskDraftSerializer.h"

#include <fstream>
#include <string>

namespace taskcreator {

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
    task::TaskStepType type
)
{
    using Type = task::TaskStepType;

    switch (type) {
        case Type::ReadTask:
            return "read_task";
        case Type::PositionMarker:
            return "position_marker";
        case Type::MagneticVariation:
            return "magnetic_variation";
        case Type::CourseConversion:
            return "course_conversion";
        case Type::LeewaySelection:
            return "leeway_selection";
        case Type::SpeedTimeDistance:
            return "speed_time_distance";
        case Type::DeadReckoningLeg:
            return "dead_reckoning_leg";
        case Type::CourseToObject:
            return "course_to_object";
        case Type::PassingObject:
            return "passing_object";
        case Type::BearingLine:
            return "bearing_line";
        case Type::BearingFix:
            return "bearing_fix";
        case Type::RouteSegment:
            return "route_segment";
        case Type::ManualPlot:
            return "manual_plot";
        case Type::Summary:
            return "summary";
        case Type::CalculationForm:
            return "calculation_form";
        case Type::None:
        default:
            return "none";
    }
}

const char* ToolHintToString(
    task::ToolHint toolHint
)
{
    using Hint = task::ToolHint;

    switch (toolHint) {
        case Hint::PositionMarkerTool:
            return "PositionMarkerTool";
        case Hint::CourseLineTool:
            return "CourseLineTool";
        case Hint::BearingLineTool:
            return "BearingLineTool";
        case Hint::BearingFixTool:
            return "BearingFixTool";
        case Hint::NauticalDividerTool:
            return "NauticalDividerTool";
        case Hint::CourseConversionTool:
            return "CourseConversionTool";
        case Hint::LeewayTool:
            return "LeewayTool";
        case Hint::SpeedTimeDistanceTool:
            return "SpeedTimeDistanceTool";
        case Hint::PlottingTriangleTool:
            return "PlottingTriangleTool";
        case Hint::ParallelRulerTool:
            return "ParallelRulerTool";
        case Hint::CalculationFormTool:
            return "CalculationFormTool";
        case Hint::None:
        default:
            return "None";
    }
}

json SerializePoint(
    const task::GeoPoint& point
)
{
    return {
        { "lat", point.lat },
        { "lon", point.lon }
    };
}

json SerializeBounds(
    const task::GeoBounds& bounds
)
{
    return {
        { "north_lat_deg", bounds.northLatDeg },
        { "south_lat_deg", bounds.southLatDeg },
        { "west_lon_deg", bounds.westLonDeg },
        { "east_lon_deg", bounds.eastLonDeg },
        { "margin_top_nm", bounds.marginTopNm },
        { "margin_bottom_nm", bounds.marginBottomNm },
        { "margin_left_nm", bounds.marginLeftNm },
        { "margin_right_nm", bounds.marginRightNm },
        { "is_valid", bounds.isValid }
    };
}

json SerializeLeewayRange(
    const task::LeewayRange& range
)
{
    return {
        { "min_deg", range.minDeg },
        { "max_deg", range.maxDeg },
        { "value_deg", range.valueDeg },
        { "is_valid", range.isValid }
    };
}

json SerializeSolution(
    const task::TaskSolution& solution
)
{
    json positions = json::array();

    for (const task::SolutionPosition& position :
         solution.positions) {

        positions.push_back({
            { "id", position.id },
            { "label", ToUtf8(position.label) },
            { "point", SerializePoint(position.point) },
            { "is_valid", position.isValid },
            { "log_nm", position.logNm },
            { "has_log_nm", position.hasLogNm }
        });
    }

    json legs = json::array();

    for (const task::SolutionLeg& leg :
         solution.legs) {

        legs.push_back({
            { "id", leg.id },
            {
                "from_position_id",
                leg.fromPositionId
            },
            {
                "to_position_id",
                leg.toPositionId
            },
            {
                "course_over_ground_deg",
                leg.courseOverGroundDeg
            },
            {
                "distance_nm",
                leg.distanceNm
            },
            {
                "has_course_over_ground_deg",
                leg.hasCourseOverGroundDeg
            },
            {
                "has_distance_nm",
                leg.hasDistanceNm
            },
            { "is_valid", leg.isValid }
        });
    }

    return {
        { "comment", ToUtf8(solution.comment) },
        { "has_comment", solution.hasComment },
        { "positions", std::move(positions) },
        { "legs", std::move(legs) }
    };
}

json SerializeExpectedValues(
    const task::TaskStep& step
)
{
    json values = json::array();

    for (const task::CalculationExpectedValue& value :
         step.expectedValues) {

        json item = {
            { "id", value.id },
            { "label", ToUtf8(value.label) },
            { "unit", ToUtf8(value.unit) },
            {
                "value_type",
                task::CalculationValueTypeToString(
                    value.valueType
                )
            },
            { "value", value.value },
            { "tolerance", value.tolerance },
            { "is_valid", value.isValid }
        };

        if (value.UsesReferenceLeg()) {
            item["expected_source"] = {
                {
                    "type",
                    task::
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
            item["expected_source"] = {
                {
                    "type",
                    task::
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
            nlohmann::json sourceJson = {
                {
                    "type",
                    task::
                        CalculationExpectedValueSourceToString(
                            value.source
                        )
                },
                {
                    "input",
                    task::CourseConversionInputToString(
                        value.courseConversionInput
                    )
                },
                {
                    "output",
                    task::CourseConversionOutputToString(
                        value.courseConversionOutput
                    )
                }
            };

            const bool reverseConversion =
                value.courseConversionInput ==
                task::CourseConversionInput::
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
                    task::CourseConversionOutput::
                        TrueCourse ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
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
                    task::CourseConversionOutput::
                        CourseThroughWater;

            if (needsWind) {
                sourceJson["wind_from_deg"] =
                    value.courseConversionWindFromDeg;
            }

            item["expected_source"] =
                std::move(sourceJson);
        }

        values.push_back(item);
    }

    return values;
}

const char* CourseLineInteractionModeToString(
    task::CourseLineInteractionMode mode
)
{
    using Mode =
        task::CourseLineInteractionMode;

    switch (mode) {
        case Mode::CourseThenDistance:
            return "course_then_distance";

        case Mode::FullLeg:
        default:
            return "full_leg";
    }
}

json SerializeSteps(
    const std::vector<task::TaskStep>& steps
)
{
    json result = json::array();

    for (const task::TaskStep& step : steps) {
        result.push_back({
            { "id", step.id },
            {
                "type",
                StepTypeToString(step.type)
            },
            {
                "tool_hint",
                ToolHintToString(step.toolHint)
            },
            { "title", ToUtf8(step.title) },
            {
                "instruction",
                ToUtf8(step.instruction)
            },

            {
                "expected_position_id",
                step.expectedPositionId
            },
            {
                "expected_leg_id",
                step.expectedLegId
            },
            {
                "expected_observation_id",
                step.expectedObservationId
            },
            {
                "expected_poi_id",
                step.expectedPoiId
            },

            {
                "has_expected_position_id",
                step.hasExpectedPositionId
            },
            {
                "has_expected_leg_id",
                step.hasExpectedLegId
            },
            {
                "has_expected_observation_id",
                step.hasExpectedObservationId
            },
            {
                "source_observation_ids",
                step.sourceObservationIds
            },
            {
                "has_expected_poi_id",
                step.hasExpectedPoiId
            },

            {
                "locked_start_position_id",
                step.lockedStartPositionId
            },
            {
                "has_locked_start_position_id",
                step.hasLockedStartPositionId
            },
            {
                "course_line_mode",
                CourseLineInteractionModeToString(
                    step.courseLineInteractionMode
                )
            },

            {
                "resolved_expected_start",
                SerializePoint(
                    step.resolvedExpectedStart
                )
            },
            {
                "has_resolved_expected_start",
                step.hasResolvedExpectedStart
            },
            {
                "resolved_expected_end",
                SerializePoint(
                    step.resolvedExpectedEnd
                )
            },
            {
                "has_resolved_expected_end",
                step.hasResolvedExpectedEnd
            },

            {
                "expected_course_deg",
                step.expectedCourseDeg
            },
            {
                "has_expected_course_deg",
                step.hasExpectedCourseDeg
            },
            {
                "expected_distance_nm",
                step.expectedDistanceNm
            },
            {
                "has_expected_distance_nm",
                step.hasExpectedDistanceNm
            },

            { "tolerance_m", step.toleranceM },
            {
                "has_tolerance_m",
                step.hasToleranceM
            },
            {
                "tolerance_deg",
                step.toleranceDeg
            },
            {
                "has_tolerance_deg",
                step.hasToleranceDeg
            },
            {
                "tolerance_numeric",
                step.toleranceNumeric
            },
            {
                "has_tolerance_numeric",
                step.hasToleranceNumeric
            },

            {
                "show_result_label",
                step.showResultLabel
            },
            {
                "result_label",
                ToUtf8(
                    step.resultLabel
                )
            },
            {
                "show_expected_to_user",
                step.showExpectedToUser
            },
            { "is_valid", step.isValid },

            {
                "expected_values",
                SerializeExpectedValues(step)
            }
        });
    }

    return result;
}

json SerializeNavigation(
    const task::TaskNavigationData& navigation
)
{
    json variationList = json::array();

    for (const task::MagneticVariationEntry& entry :
         navigation.magneticVariationList) {

        variationList.push_back({
            { "base_deg", entry.baseDeg },
            { "base_year", entry.baseYear },
            {
                "annual_change_deg",
                entry.annualChangeDeg
            },
            { "lat", entry.lat },
            { "lon", entry.lon },
            { "range_nm", entry.rangeNm },
            { "is_valid", entry.isValid }
        });
    }

    json deviationTable = json::array();

    for (const task::CompassDeviationEntry& entry :
         navigation.compassDeviationTable) {

        deviationTable.push_back({
            {
                "heading_deg",
                entry.headingDeg
            },
            {
                "deviation_deg",
                entry.deviationDeg
            }
        });
    }

    return {
        {
            "timezone",
            {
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
                },
                {
                    "is_valid",
                    navigation.timezone.isValid
                }
            }
        },
        {
            "magnetic_variation_list",
            std::move(variationList)
        },
        {
            "compass_deviation_table",
            std::move(deviationTable)
        },
        {
            "leeway",
            {
                {
                    "close_hauled",
                    SerializeLeewayRange(
                        navigation.leeway.closeHauled
                    )
                },
                {
                    "beam_reach",
                    SerializeLeewayRange(
                        navigation.leeway.beamReach
                    )
                },
                {
                    "broad_reach",
                    SerializeLeewayRange(
                        navigation.leeway.broadReach
                    )
                },
                {
                    "running",
                    SerializeLeewayRange(
                        navigation.leeway.running
                    )
                }
            }
        }
    };
}

json SerializePois(
    const std::vector<task::TaskPoi>& pois
)
{
    json result = json::array();

    for (const task::TaskPoi& poi : pois) {
        result.push_back({
            { "id", poi.id },
            { "name", poi.name },
            { "type", poi.type },
            {
                "description",
                poi.description
            },
            {
                "point",
                SerializePoint(poi.point)
            },
            { "is_valid", poi.isValid }
        });
    }

    return result;
}

json SerializeDefinition(
    const task::TaskDefinition& definition
)
{
    return {
        {
            "schema_version",
            definition.schemaVersion
        },
        {
            "meta",
            {
                {
                    "title",
                    ToUtf8(
                        definition.meta.title
                    )
                },
                {
                    "description",
                    ToUtf8(
                        definition.meta.description
                    )
                },
                {
                    "author",
                    ToUtf8(
                        definition.meta.author
                    )
                },
                {
                    "content_md",
                    ToUtf8(
                        definition.meta.contentMd
                    )
                }
            }
        },
        {
            "chart_file_name",
            ToUtf8(
                definition.chartFileName
            )
        },
        {
            "has_chart_file_name",
            definition.hasChartFileName
        },
        {
            "chart_bounds",
            SerializeBounds(
                definition.chartBounds
            )
        },
        {
            "solution",
            SerializeSolution(
                definition.solution
            )
        },
        {
            "steps",
            SerializeSteps(
                definition.steps
            )
        },
        {
            "navigation",
            SerializeNavigation(
                definition.navigation
            )
        },
        {
            "pois",
            SerializePois(
                definition.pois
            )
        },
        { "is_valid", definition.isValid }
    };
}

}

nlohmann::json TaskDraftSerializer::ToJson(
    const task::TaskDefinition& definition
)
{
    return {
        {
            "draft_format",
            "navigation_task_creator_draft"
        },
        {
            "draft_format_version",
            "1.0.0"
        },
        {
            "task_definition",
            SerializeDefinition(definition)
        }
    };
}

bool TaskDraftSerializer::SaveToFile(
    const task::TaskDefinition& definition,
    const wxString& filePath,
    wxString* errorMessage
)
{
    try {
        if (filePath.IsEmpty()) {
            if (errorMessage) {
                *errorMessage =
                    "Draft output path is empty.";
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
                        "Cannot create draft file: %s",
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
                        "Failed while writing draft: %s",
                        filePath.c_str()
                    );
            }

            return false;
        }

        return true;
    } catch (const std::exception& exception) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    "Failed to serialize draft: %s",
                    wxString::FromUTF8(
                        exception.what()
                    ).c_str()
                );
        }

        return false;
    }
}

}
