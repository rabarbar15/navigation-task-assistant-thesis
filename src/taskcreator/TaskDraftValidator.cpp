#include "taskcreator/TaskDraftValidator.h"
#include "navigation/BearingIntersectionCalculator.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace taskcreator {

namespace {

constexpr double kComparisonTolerance = 1e-9;

wxString ToWxString(
    const std::string& value
)
{
    return wxString::FromUTF8(
        value.c_str()
    );
}

bool IsBlank(
    const wxString& value
)
{
    wxString trimmed = value;

    trimmed.Trim(true);
    trimmed.Trim(false);

    return trimmed.IsEmpty();
}

wxString MakeIndexedPath(
    const char* collection,
    std::size_t index,
    const char* field = ""
)
{
    wxString result =
        wxString::FromUTF8(collection);

    result += wxString::Format(
        "[%llu]",
        static_cast<unsigned long long>(
            index
        )
    );

    result += wxString::FromUTF8(field);

    return result;
}

void AddIssue(
    DraftValidationResult& result,
    DraftIssueSeverity severity,
    const wxString& path,
    const wxString& message
)
{
    DraftIssue issue;
    issue.severity = severity;
    issue.path = path;
    issue.message = message;

    result.issues.push_back(
        std::move(issue)
    );
}

bool IsLatitudeValid(
    double latitude
)
{
    return std::isfinite(latitude) &&
           latitude >= -90.0 &&
           latitude <= 90.0;
}

bool IsLongitudeValid(
    double longitude
)
{
    return std::isfinite(longitude) &&
           longitude >= -180.0 &&
           longitude <= 180.0;
}

bool IsAngle360Valid(
    double angle
)
{
    return std::isfinite(angle) &&
           angle >= 0.0 &&
           angle < 360.0;
}

double NormalizeAngleDeg(
    double angleDeg
)
{
    double result =
        std::fmod(
            angleDeg,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    return result;
}

bool BuildExpectedBearingObservation(
    const task::TaskStep& producerStep,
    const std::unordered_map<
        std::string,
        const task::TaskPoi*
    >& poisById,
    task::BearingObservation& observation
)
{
    if (producerStep.type !=
            task::TaskStepType::BearingLine ||
        !producerStep.hasExpectedObservationId ||
        producerStep.expectedObservationId.empty() ||
        !producerStep.hasExpectedPoiId ||
        producerStep.expectedPoiId.empty() ||
        !producerStep.hasExpectedCourseDeg ||
        !IsAngle360Valid(
            producerStep.expectedCourseDeg
        )) {

        return false;
    }

    const auto poiIterator =
        poisById.find(
            producerStep.expectedPoiId
        );

    if (poiIterator == poisById.end() ||
        poiIterator->second == nullptr ||
        !poiIterator->second->isValid) {

        return false;
    }

    observation =
        task::BearingObservation{};

    observation.id =
        producerStep.expectedObservationId;

    observation.poiId =
        producerStep.expectedPoiId;

    observation.origin =
        poiIterator->second->point;

    observation.observedBearingDeg =
        producerStep.expectedCourseDeg;

    observation.lineCourseDeg =
        NormalizeAngleDeg(
            producerStep.expectedCourseDeg +
            180.0
        );

    observation.direction =
        task::
        BearingObservationDirection::
            ToObject;

    observation.isValid = true;

    return true;
}

bool IsTimezoneOffsetValid(
    const wxString& value
)
{
    const std::string offset(
        value.utf8_str()
    );

    if (offset.size() != 6) {
        return false;
    }

    if (offset[0] != '+' &&
        offset[0] != '-') {

        return false;
    }

    if (offset[3] != ':') {
        return false;
    }

    const auto isDigit =
        [](char character) {
            return character >= '0' &&
                   character <= '9';
        };

    if (!isDigit(offset[1]) ||
        !isDigit(offset[2]) ||
        !isDigit(offset[4]) ||
        !isDigit(offset[5])) {

        return false;
    }

    const int hours =
        (offset[1] - '0') * 10 +
        (offset[2] - '0');

    const int minutes =
        (offset[4] - '0') * 10 +
        (offset[5] - '0');

    if (minutes > 59) {
        return false;
    }

    if (hours < 14) {
        return true;
    }

    return hours == 14 &&
           minutes == 0;
}

bool IsRuntimeSupportedStepType(
    task::TaskStepType type
)
{
    return
        type ==
            task::TaskStepType::PositionMarker ||
        type ==
            task::TaskStepType::DeadReckoningLeg ||
        type ==
            task::TaskStepType::BearingLine ||
        type ==
            task::TaskStepType::BearingFix ||
        type ==
            task::TaskStepType::CalculationForm;
}

void ValidateSchemaVersion(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (definition.schemaVersion.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "schema_version",
            "Schema version is required."
        );

        return;
    }

    if (definition.schemaVersion != "2.0.0") {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "schema_version",
            wxString::Format(
                "Unsupported schema version: %s",
                ToWxString(
                    definition.schemaVersion
                ).c_str()
            )
        );
    }
}

void ValidateMeta(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (IsBlank(definition.meta.title)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.meta.title",
            "Task title is required."
        );
    }

    if (IsBlank(definition.meta.description)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.meta.desc",
            "Task description is required."
        );
    }

    if (IsBlank(definition.meta.author)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.meta.author",
            "Task author is required."
        );
    }

    if (IsBlank(definition.meta.contentMd)) {
        AddIssue(
            result,
            DraftIssueSeverity::Warning,
            "task.meta.content_md",
            "The full task instruction is empty."
        );
    }
}

void ValidateChartMetadata(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (definition.hasChartFileName) {
        if (IsBlank(
                definition.chartFileName
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                "task.chart.file_name",
                "Chart file name cannot be empty when enabled."
            );
        }
    } else if (!IsBlank(
                   definition.chartFileName
               )) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.file_name",
            "Chart file name exists, but hasChartFileName is false."
        );
    }
}

void ValidateSolutionMetadata(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (definition.solution.hasComment) {
        if (IsBlank(
                definition.solution.comment
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                "solution.comment",
                "Solution comment is enabled but empty."
            );
        }

        return;
    }

    if (!IsBlank(
            definition.solution.comment
        )) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "solution.comment",
            "Solution comment exists, but hasComment is false."
        );
    }
}

void ValidateTimezone(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    const task::TaskTimezone& timezone =
        definition.navigation.timezone;

    if (!timezone.isValid) {
        if (!IsBlank(timezone.name) ||
            !IsBlank(timezone.offset)) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                "task.navigation.timezone",
                "Timezone data is incomplete."
            );
        } else {
            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                "task.navigation.timezone",
                "Timezone has not been set."
            );
        }

        return;
    }

    if (IsBlank(timezone.name)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.navigation.timezone.name",
            "Timezone name is required."
        );
    }

    if (!IsTimezoneOffsetValid(
            timezone.offset
        )) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.navigation.timezone.offset",
            "Timezone offset must use the format +HH:MM or -HH:MM and cannot exceed 14:00."
        );
    }
}

void ValidateMagneticVariationList(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    const auto& magneticVariationList =
        definition.navigation
            .magneticVariationList;

    for (std::size_t index = 0;
        index < magneticVariationList.size();
        ++index) {

        const task::MagneticVariationEntry& entry =
            magneticVariationList[index];

        const wxString basePath =
            MakeIndexedPath(
                "task.navigation.magnetic_variation_list",
                index
            );

        if (!entry.isValid) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath,
                "Magnetic variation entry is incomplete."
            );

            continue;
        }

        if (!std::isfinite(entry.baseDeg)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".base_deg",
                "Base magnetic variation must be numeric."
            );
        }

        if (entry.baseYear < 1900 ||
            entry.baseYear > 2100) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".base_year",
                "Base year must be between 1900 and 2100."
            );
        }

        if (!std::isfinite(
                entry.annualChangeDeg
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".annual_change_deg",
                "Annual magnetic variation change must be numeric."
            );
        }

        if (!IsLatitudeValid(entry.lat)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".lat",
                "Magnetic variation latitude must be between -90 and 90 degrees."
            );
        }

        if (!IsLongitudeValid(entry.lon)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".lon",
                "Magnetic variation longitude must be between -180 and 180 degrees."
            );
        }

        if (!std::isfinite(entry.rangeNm) ||
            entry.rangeNm < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".range_nm",
                "Magnetic variation range cannot be negative."
            );
        }
    }
}

void ValidateChartBounds(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    const task::GeoBounds& bounds =
        definition.chartBounds;

    if (!bounds.isValid) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds",
            "Task chart bounds have not been set."
        );

        return;
    }

    if (!IsLatitudeValid(bounds.northLatDeg)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds.north_lat_deg",
            "North latitude must be between -90 and 90 degrees."
        );
    }

    if (!IsLatitudeValid(bounds.southLatDeg)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds.south_lat_deg",
            "South latitude must be between -90 and 90 degrees."
        );
    }

    if (!IsLongitudeValid(bounds.westLonDeg)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds.west_lon_deg",
            "West longitude must be between -180 and 180 degrees."
        );
    }

    if (!IsLongitudeValid(bounds.eastLonDeg)) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds.east_lon_deg",
            "East longitude must be between -180 and 180 degrees."
        );
    }

    if (bounds.northLatDeg <=
        bounds.southLatDeg) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds",
            "North latitude must be greater than south latitude."
        );
    }

    if (bounds.eastLonDeg <=
        bounds.westLonDeg) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.bounds",
            "East longitude must be greater than west longitude."
        );
    }

    if (bounds.marginTopNm < 0.0 ||
        bounds.marginBottomNm < 0.0 ||
        bounds.marginLeftNm < 0.0 ||
        bounds.marginRightNm < 0.0) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "task.chart.margins",
            "Chart margins cannot be negative."
        );
    }
}

void ValidatePois(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    std::unordered_set<std::string>
        knownIds;

    for (std::size_t index = 0;
         index < definition.pois.size();
         ++index) {

        const task::TaskPoi& poi =
            definition.pois[index];

        const wxString basePath =
            MakeIndexedPath(
                "poi",
                index
            );

        if (poi.id.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                "POI ID is required."
            );
        } else if (!knownIds.insert(
                       poi.id
                   ).second) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                wxString::Format(
                    "Duplicate POI ID: %s",
                    ToWxString(poi.id).c_str()
                )
            );
        }

        if (poi.name.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".name",
                "POI name is required."
            );
        }

        if (poi.type.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".type",
                "POI type is required."
            );
        }

        if (!IsLatitudeValid(poi.point.lat) ||
            !IsLongitudeValid(poi.point.lon)) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath,
                "POI coordinates are invalid."
            );
        }

        if (definition.chartBounds.isValid &&
            !definition.chartBounds.Contains(
                poi.point
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                basePath,
                wxString::Format(
                    "POI '%s' is outside the task chart bounds.",
                    ToWxString(poi.name).c_str()
                )
            );
        }
    }
}

void ValidatePositions(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (definition.solution.positions.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "solution.positions",
            "At least one solution position is required."
        );

        return;
    }

    std::unordered_set<std::string>
        knownIds;

    for (std::size_t index = 0;
         index <
             definition.solution.positions.size();
         ++index) {

        const task::SolutionPosition& position =
            definition.solution.positions[index];

        const wxString basePath =
            MakeIndexedPath(
                "solution.positions",
                index
            );

        if (position.id.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                "Position ID is required."
            );
        } else if (!knownIds.insert(
                       position.id
                   ).second) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                wxString::Format(
                    "Duplicate position ID: %s",
                    ToWxString(position.id).c_str()
                )
            );
        }

        if (IsBlank(position.label)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".label",
                "Position label is required."
            );
        }

        if (!IsLatitudeValid(
                position.point.lat
            ) ||
            !IsLongitudeValid(
                position.point.lon
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".position",
                "Position coordinates are invalid."
            );
        }

        if (position.hasLogNm &&
            position.logNm < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".log_nm",
                "Log value cannot be negative."
            );
        }

        if (definition.chartBounds.isValid &&
            !definition.chartBounds.Contains(
                position.point
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                basePath,
                wxString::Format(
                    "Position '%s' is outside the task chart bounds.",
                    position.label.c_str()
                )
            );
        }
    }
}

void ValidateLegs(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    std::unordered_set<std::string>
        knownLegIds;

    std::unordered_set<std::string>
        knownPositionIds;

    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        if (!position.id.empty()) {
            knownPositionIds.insert(
                position.id
            );
        }
    }

    for (std::size_t index = 0;
         index <
             definition.solution.legs.size();
         ++index) {

        const task::SolutionLeg& leg =
            definition.solution.legs[index];

        const wxString basePath =
            MakeIndexedPath(
                "solution.legs",
                index
            );

        if (leg.id.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                "Leg ID is required."
            );
        } else if (!knownLegIds.insert(
                       leg.id
                   ).second) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                wxString::Format(
                    "Duplicate leg ID: %s",
                    ToWxString(leg.id).c_str()
                )
            );
        }

        if (knownPositionIds.find(
                leg.fromPositionId
            ) == knownPositionIds.end()) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".from_position_id",
                wxString::Format(
                    "Start position does not exist: %s",
                    ToWxString(
                        leg.fromPositionId
                    ).c_str()
                )
            );
        }

        if (knownPositionIds.find(
                leg.toPositionId
            ) == knownPositionIds.end()) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".to_position_id",
                wxString::Format(
                    "End position does not exist: %s",
                    ToWxString(
                        leg.toPositionId
                    ).c_str()
                )
            );
        }

        if (!leg.fromPositionId.empty() &&
            leg.fromPositionId ==
                leg.toPositionId) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath,
                "A leg cannot start and end at the same position."
            );
        }

        if (leg.hasCourseOverGroundDeg) {
            if (!IsAngle360Valid(
                    leg.courseOverGroundDeg
                )) {

                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".course_over_ground_deg",
                    "Leg course must be in the range 0 <= course < 360."
                );
            }
        } else {
            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                basePath +
                    ".course_over_ground_deg",
                "Leg course has not been set."
            );
        }

        if (leg.hasDistanceNm) {
            if (!std::isfinite(
                    leg.distanceNm
                ) ||
                leg.distanceNm <= 0.0) {

                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath + ".distance_nm",
                    "Leg distance must be greater than zero."
                );
            }
        } else {
            AddIssue(
                result,
                DraftIssueSeverity::Warning,
                basePath + ".distance_nm",
                "Leg distance has not been set."
            );
        }
    }
}

void ValidateCalculationValues(
    const task::TaskDefinition& definition,
    const task::TaskStep& step,
    const wxString& basePath,
    DraftValidationResult& result
)
{
    if (step.expectedValues.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            basePath + ".expected_values",
            "Calculation form has no expected values."
        );

        return;
    }

    std::unordered_set<std::string>
        knownIds;

    for (std::size_t index = 0;
         index < step.expectedValues.size();
         ++index) {

        const task::CalculationExpectedValue&
            value =
                step.expectedValues[index];

        const wxString valuePath =
            basePath +
            ".expected_values" +
            wxString::Format(
                "[%llu]",
                static_cast<unsigned long long>(
                    index
                )
            );

        if (value.id.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                valuePath + ".id",
                "Expected value ID is required."
            );
        } else if (!knownIds.insert(
                       value.id
                   ).second) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                valuePath + ".id",
                wxString::Format(
                    "Duplicate expected value ID: %s",
                    ToWxString(value.id).c_str()
                )
            );
        }

        if (IsBlank(value.label)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                valuePath + ".label",
                "Expected value label is required."
            );
        }

        if (value.UsesReferenceLeg()) {
            if (value.referenceLegId.empty()) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.leg_id",
                    "Reference leg ID is required."
                );
            }
            else {
                const task::SolutionLeg*
                    referenceLeg =
                        definition.solution.FindLegById(
                            value.referenceLegId
                        );

                if (!referenceLeg) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source.leg_id",
                        wxString::Format(
                            "Reference leg does not exist: %s",
                            ToWxString(
                                value.referenceLegId
                            ).c_str()
                        )
                    );
                }
                else if (
                    value.source ==
                        task::
                            CalculationExpectedValueSource::
                                ReferenceLegCourse &&
                    !referenceLeg->
                        hasCourseOverGroundDeg
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source",
                        "Reference leg does not provide "
                        "course over ground."
                    );
                }
                else if (
                    value.source ==
                        task::
                            CalculationExpectedValueSource::
                                ReferenceLegDistance &&
                    !referenceLeg->hasDistanceNm
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source",
                        "Reference leg does not provide "
                        "distance."
                    );
                }
            }
        }

        if (value.UsesMagneticVariation()) {
            if (
                value
                    .magneticVariationPositionId
                    .empty()
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.position_id",
                    "Magnetic variation position ID "
                    "is required."
                );
            }
            else if (
                !definition.solution.FindPositionById(
                    value
                        .magneticVariationPositionId
                )
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.position_id",
                    wxString::Format(
                        "Magnetic variation position "
                        "does not exist: %s",
                        ToWxString(
                            value
                                .magneticVariationPositionId
                        ).c_str()
                    )
                );
            }

            if (
                !std::isfinite(
                    value.magneticVariationYear
                ) ||
                value.magneticVariationYear < 1900.0 ||
                value.magneticVariationYear > 2100.0
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.year",
                    "Magnetic variation year must be "
                    "between 1900 and 2100."
                );
            }

            if (
                definition.navigation
                    .magneticVariationList
                    .empty()
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    "navigation.magnetic_variation_list",
                    "At least one magnetic variation "
                    "entry is required by this "
                    "calculation source."
                );
            }
        }

        if (value.UsesCourseConversion()) {
            const bool reverseConversion =
                value.courseConversionInput ==
                task::CourseConversionInput::
                    CourseThroughWater;

            if (reverseConversion) {
                if (
                    !IsAngle360Valid(
                        value
                            .courseConversionCourseThroughWaterDeg
                    )
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source."
                            "course_through_water_deg",
                        "Course through water must be in the "
                        "range 0 <= course < 360."
                    );
                }
            }
            else {
                if (
                    !IsAngle360Valid(
                        value.courseConversionCompassCourseDeg
                    )
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source.compass_course_deg",
                        "Compass course must be in the range "
                        "0 <= course < 360."
                    );
                }
            }

            if (
                value.courseConversionOutput ==
                    task::CourseConversionOutput::None
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.output",
                    "Course conversion output is required."
                );
            }

            const bool needsCompassDeviation =
                reverseConversion ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        MagneticCourse ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        TrueCourse ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        CourseThroughWater;

            if (
                needsCompassDeviation &&
                definition.navigation
                    .compassDeviationTable
                    .empty()
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    "navigation.compass_deviation_table",
                    "Compass deviation data is required by "
                    "this course conversion."
                );
            }

            const bool needsTrueReference =
                reverseConversion ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        TrueCourse ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        CourseThroughWater;

            if (needsTrueReference) {
                if (
                    value.courseConversionPositionId.empty()
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source.position_id",
                        "Course conversion position ID "
                        "is required."
                    );
                }
                else if (
                    !definition.solution.FindPositionById(
                        value.courseConversionPositionId
                    )
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source.position_id",
                        wxString::Format(
                            "Course conversion position "
                            "does not exist: %s",
                            ToWxString(
                                value.courseConversionPositionId
                            ).c_str()
                        )
                    );
                }

                if (
                    !std::isfinite(
                        value.courseConversionYear
                    ) ||
                    value.courseConversionYear < 1900.0 ||
                    value.courseConversionYear > 2100.0
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        valuePath +
                            ".expected_source.year",
                        "Course conversion year must be "
                        "between 1900 and 2100."
                    );
                }

                if (
                    definition.navigation
                        .magneticVariationList
                        .empty()
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        "navigation.magnetic_variation_list",
                        "Magnetic variation data is required by "
                        "this course conversion."
                    );
                }
            }

            const bool needsWind =
                reverseConversion ||
                value.courseConversionOutput ==
                    task::CourseConversionOutput::
                        CourseThroughWater;

            if (
                needsWind &&
                !IsAngle360Valid(
                    value.courseConversionWindFromDeg
                )
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    valuePath +
                        ".expected_source.wind_from_deg",
                    "Wind-from direction must be in the range "
                    "0 <= direction < 360."
                );
            }
        }

        if (!std::isfinite(value.value)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                valuePath + ".value",
                "Expected value must be numeric."
            );
        }

        if (!std::isfinite(
                value.tolerance
            ) ||
            value.tolerance < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                valuePath + ".tolerance",
                "Expected value tolerance cannot be negative."
            );
        }
    }
}

enum class CalculationReferenceKind {
    Course,
    Distance,
};

void ValidateCalculationValueReference(
    const task::TaskDefinition& definition,
    std::size_t consumerStepIndex,
    const task::CalculationValueReference& reference,
    CalculationReferenceKind kind,
    const wxString& referencePath,
    DraftValidationResult& result
)
{
    if (reference.sourceStepId.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".source_step_id",
            "Calculation reference source step ID "
            "is required."
        );
    }

    if (reference.valueId.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            "Calculation reference value ID "
            "is required."
        );
    }

    if (
        reference.sourceStepId.empty() ||
        reference.valueId.empty()
    ) {
        return;
    }

    const task::TaskStep* sourceStep = nullptr;
    std::size_t sourceStepIndex = 0;

    for (
        std::size_t index = 0;
        index < definition.steps.size();
        ++index
    ) {
        if (
            definition.steps[index].id ==
            reference.sourceStepId
        ) {
            sourceStep =
                &definition.steps[index];

            sourceStepIndex = index;
            break;
        }
    }

    if (!sourceStep) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".source_step_id",
            wxString::Format(
                "Referenced calculation step "
                "does not exist: %s",
                ToWxString(
                    reference.sourceStepId
                ).c_str()
            )
        );

        return;
    }

    if (sourceStepIndex >= consumerStepIndex) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".source_step_id",
            "Calculation binding must reference "
            "an earlier step."
        );

        return;
    }

    if (
        sourceStep->type !=
        task::TaskStepType::CalculationForm
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".source_step_id",
            wxString::Format(
                "Calculation binding source %s "
                "is not a Calculation Form step.",
                ToWxString(
                    reference.sourceStepId
                ).c_str()
            )
        );

        return;
    }

    const task::CalculationExpectedValue*
        sourceValue = nullptr;

    for (
        const task::CalculationExpectedValue& value :
        sourceStep->expectedValues
    ) {
        if (value.id == reference.valueId) {
            sourceValue = &value;
            break;
        }
    }

    if (!sourceValue) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            wxString::Format(
                "Calculation value %s does not "
                "exist in source step %s.",
                ToWxString(
                    reference.valueId
                ).c_str(),
                ToWxString(
                    reference.sourceStepId
                ).c_str()
            )
        );

        return;
    }

    wxString sourceUnit =
        sourceValue->unit;

    sourceUnit.Trim(true);
    sourceUnit.Trim(false);
    sourceUnit.MakeLower();

    const bool isCourseUnit =
        sourceUnit == "deg" ||
        sourceUnit == "degree" ||
        sourceUnit == "degrees" ||
        sourceUnit == wxString::FromUTF8("°");

    const bool isDistanceUnit =
        sourceUnit == "nm" ||
        sourceUnit == "nmi" ||
        sourceUnit == "mm" ||
        sourceUnit == "nautical mile" ||
        sourceUnit == "nautical miles";

    if (
        kind ==
            CalculationReferenceKind::Course &&
        !isCourseUnit
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            "Course binding must reference a "
            "value with a degree unit."
        );

        return;
    }

    if (
        kind ==
            CalculationReferenceKind::Distance &&
        !isDistanceUnit
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            "Distance binding must reference a "
            "value with a nautical-mile unit."
        );

        return;
    }

    if (
        kind ==
            CalculationReferenceKind::Course &&
        !IsAngle360Valid(sourceValue->value)
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            "Course binding must reference a "
            "value in the range "
            "0 <= value < 360."
        );
    }

    if (
        kind ==
            CalculationReferenceKind::Distance &&
        (
            !std::isfinite(sourceValue->value) ||
            sourceValue->value <= 0.0
        )
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            referencePath + ".value_id",
            "Distance binding must reference a "
            "value greater than zero."
        );
    }
}

void ValidateStepOutputConsistency(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{

    std::unordered_map<
        std::string,
        const task::SolutionLeg*
    > legsById;

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        legsById[leg.id] =
            &leg;
    }

    std::unordered_map<
        std::string,
        std::size_t
    > positionProducerIndices;

    std::unordered_map<
        std::string,
        std::size_t
    > legProducerIndices;

    for (
        std::size_t index = 0;
        index < definition.steps.size();
        ++index
    ) {
        const task::TaskStep& step =
            definition.steps[index];

        const wxString basePath =
            MakeIndexedPath(
                "solution.steps",
                index
            );

        if (step.hasLockedStartPositionId) {
            if (
                step.lockedStartPositionId.empty()
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".locked_start_position_id",
                    "Locked start position ID "
                    "cannot be empty."
                );
            }
            else if (
                positionProducerIndices.find(
                    step.lockedStartPositionId
                ) ==
                positionProducerIndices.end()
            ) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".locked_start_position_id",
                    wxString::Format(
                        "Locked start position %s "
                        "is not produced by an "
                        "earlier student step.",
                        ToWxString(
                            step.lockedStartPositionId
                        ).c_str()
                    )
                );
            }
        }

        if (
            step.type ==
                task::TaskStepType::
                    DeadReckoningLeg
        ) {
            const task::SolutionLeg*
                expectedLeg = nullptr;

            if (
                step.hasExpectedLegId &&
                !step.expectedLegId.empty()
            ) {
                const auto iterator =
                    legsById.find(
                        step.expectedLegId
                    );

                if (iterator != legsById.end()) {
                    expectedLeg =
                        iterator->second;
                }

                const auto inserted =
                    legProducerIndices.emplace(
                        step.expectedLegId,
                        index
                    );

                if (!inserted.second) {
                    const std::size_t
                        previousIndex =
                            inserted
                                .first
                                ->second;

                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_leg_id",
                        wxString::Format(
                            "Leg %s is produced by "
                            "more than one student step. "
                            "It was already produced by "
                            "step %llu.",
                            ToWxString(
                                step.expectedLegId
                            ).c_str(),
                            static_cast<
                                unsigned long long
                            >(
                                previousIndex + 1
                            )
                        )
                    );
                }
            }

            if (expectedLeg) {
                if (
                    step.hasExpectedPositionId &&
                    !step.expectedPositionId.empty() &&
                    step.expectedPositionId !=
                        expectedLeg->toPositionId
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_position_id",
                        wxString::Format(
                            "Dead reckoning output "
                            "position %s does not match "
                            "the selected leg end "
                            "position %s.",
                            ToWxString(
                                step.expectedPositionId
                            ).c_str(),
                            ToWxString(
                                expectedLeg
                                    ->toPositionId
                            ).c_str()
                        )
                    );
                }

                if (
                    step.hasLockedStartPositionId &&
                    !step
                         .lockedStartPositionId
                         .empty() &&
                    step.lockedStartPositionId !=
                        expectedLeg->fromPositionId
                ) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".locked_start_position_id",
                        wxString::Format(
                            "Locked start %s does not "
                            "match the selected leg start "
                            "position %s.",
                            ToWxString(
                                step
                                    .lockedStartPositionId
                            ).c_str(),
                            ToWxString(
                                expectedLeg
                                    ->fromPositionId
                            ).c_str()
                        )
                    );
                }
            }
        }

        const bool producesPosition =
            step.type ==
                task::TaskStepType::
                    PositionMarker ||
            step.type ==
                task::TaskStepType::
                    DeadReckoningLeg ||
            step.type ==
                task::TaskStepType::
                    BearingFix;

        if (
            producesPosition &&
            step.hasExpectedPositionId &&
            !step.expectedPositionId.empty()
        ) {
            const auto inserted =
                positionProducerIndices.emplace(
                    step.expectedPositionId,
                    index
                );

            if (!inserted.second) {
                const std::size_t previousIndex =
                    inserted
                        .first
                        ->second;

                const task::TaskStep&
                    previousStep =
                        definition.steps[
                            previousIndex
                        ];

                const wxString previousLabel =
                    previousStep.id.empty()
                        ? wxString::Format(
                              "step %llu",
                              static_cast<
                                  unsigned long long
                              >(
                                  previousIndex + 1
                              )
                          )
                        : wxString::Format(
                              "step %s",
                              ToWxString(
                                  previousStep.id
                              ).c_str()
                          );

                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".expected_position_id",
                    wxString::Format(
                        "Position %s is produced by "
                        "more than one student step. "
                        "It is already produced by %s. "
                        "Each position-producing step "
                        "must use a unique output "
                        "position ID.",
                        ToWxString(
                            step.expectedPositionId
                        ).c_str(),
                        previousLabel.c_str()
                    )
                );
            }
        }
    }
}

void ValidateSteps(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    if (definition.steps.empty()) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            "solution.steps",
            "At least one student step is required."
        );

        return;
    }

    std::unordered_set<std::string>
        knownStepIds;

    std::unordered_map<
        std::string,
        const task::SolutionPosition*
    > positionsById;

    std::unordered_map<
        std::string,
        const task::SolutionLeg*
    > legsById;

    std::unordered_map<
        std::string,
        std::size_t
    > positionProducerIndices;

    std::unordered_set<std::string>
        poiIds;

    std::unordered_map<
        std::string,
        const task::TaskPoi*
    > poisById;

    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        positionsById[position.id] =
            &position;
    }

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        legsById[leg.id] =
            &leg;
    }

    for (const task::TaskPoi& poi :
        definition.pois) {

        poiIds.insert(poi.id);

        poisById.emplace(
            poi.id,
            &poi
        );
    }

    std::unordered_map<
        std::string,
        std::size_t
    > observationProducerIndices;

    for (std::size_t stepIndex = 0;
        stepIndex < definition.steps.size();
        ++stepIndex) {

        const task::TaskStep& candidate =
            definition.steps[stepIndex];

        if (candidate.type !=
                task::TaskStepType::BearingLine ||
            !candidate.hasExpectedObservationId ||
            candidate.expectedObservationId.empty()) {

            continue;
        }

        const auto inserted =
            observationProducerIndices.emplace(
                candidate.expectedObservationId,
                stepIndex
            );

        if (!inserted.second) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                MakeIndexedPath(
                    "solution.steps",
                    stepIndex,
                    ".expected_observation_id"
                ),
                wxString::Format(
                    "Duplicate observation ID: %s",
                    ToWxString(
                        candidate.expectedObservationId
                    ).c_str()
                )
            );
        }
    }

    for (std::size_t index = 0;
        index < definition.steps.size();
        ++index) {

        const task::TaskStep& step =
            definition.steps[index];

        const wxString basePath =
            MakeIndexedPath(
                "solution.steps",
                index
            );

        if (step.id.empty()) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                "Step ID is required."
            );
        } else if (!knownStepIds.insert(
                       step.id
                   ).second) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".id",
                wxString::Format(
                    "Duplicate step ID: %s",
                    ToWxString(step.id).c_str()
                )
            );
        }

        if (step.type ==
            task::TaskStepType::None) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".type",
                "Step type has not been selected."
            );
        } else if (!IsRuntimeSupportedStepType(
                       step.type
                   )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".type",
                "This step type is not currently supported by TaskSession."
            );
        }

        if (IsBlank(step.title)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".title",
                "Step title is required."
            );
        }

        if (IsBlank(step.instruction)) {
            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".instruction",
                "Step instruction is required."
            );
        }

        if (step.hasExpectedPositionId &&
            positionsById.find(
                step.expectedPositionId
            ) == positionsById.end()) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".expected_position_id",
                wxString::Format(
                    "Expected position does not exist: %s",
                    ToWxString(
                        step.expectedPositionId
                    ).c_str()
                )
            );
        }

        if (step.hasExpectedLegId &&
            legsById.find(
                step.expectedLegId
            ) == legsById.end()) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".expected_leg_id",
                wxString::Format(
                    "Expected leg does not exist: %s",
                    ToWxString(
                        step.expectedLegId
                    ).c_str()
                )
            );
        }

        std::string producedPositionId;
        wxString producedPositionPath;

        if (
            step.type ==
                task::TaskStepType::
                    PositionMarker ||
            step.type ==
                task::TaskStepType::
                    BearingFix
        ) {
            if (
                step.hasExpectedPositionId &&
                !step.expectedPositionId.empty()
            ) {
                producedPositionId =
                    step.expectedPositionId;

                producedPositionPath =
                    basePath +
                    ".expected_position_id";
            }
        }
        else if (
            step.type ==
                task::TaskStepType::
                    DeadReckoningLeg &&
            step.hasExpectedLegId
        ) {
            const auto legIterator =
                legsById.find(
                    step.expectedLegId
                );

            if (
                legIterator != legsById.end() &&
                legIterator->second != nullptr &&
                !legIterator
                     ->second
                     ->toPositionId
                     .empty()
            ) {
                producedPositionId =
                    legIterator
                        ->second
                        ->toPositionId;

                producedPositionPath =
                    basePath +
                    ".expected_leg_id";
            }
        }

        if (!producedPositionId.empty()) {
            const auto inserted =
                positionProducerIndices.emplace(
                    producedPositionId,
                    index
                );

            if (!inserted.second) {
                const std::size_t
                    previousStepIndex =
                        inserted
                            .first
                            ->second;

                const task::TaskStep&
                    previousStep =
                        definition.steps[
                            previousStepIndex
                        ];

                const wxString
                    previousStepName =
                        previousStep.id.empty()
                            ? wxString::Format(
                                  "step %llu",
                                  static_cast<
                                      unsigned long long
                                  >(
                                      previousStepIndex +
                                      1
                                  )
                              )
                            : wxString::Format(
                                  "step %s",
                                  ToWxString(
                                      previousStep.id
                                  ).c_str()
                              );

                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    producedPositionPath,
                    wxString::Format(
                        "Position %s is produced by "
                        "more than one student step. "
                        "It is already produced by %s. "
                        "Each position-producing step "
                        "must use a unique output "
                        "position ID.",
                        ToWxString(
                            producedPositionId
                        ).c_str(),
                        previousStepName.c_str()
                    )
                );
            }
        }

        if (step.hasExpectedPoiId &&
            poiIds.find(
                step.expectedPoiId
            ) == poiIds.end()) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".expected_poi_id",
                wxString::Format(
                    "Expected POI does not exist: %s",
                    ToWxString(
                        step.expectedPoiId
                    ).c_str()
                )
            );
        }

        if (step.hasExpectedCourseDeg &&
            !IsAngle360Valid(
                step.expectedCourseDeg
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".expected_angle_deg",
                "Expected angle must be in the range 0 <= angle < 360."
            );
        }

        if (step.hasToleranceM &&
            step.toleranceM < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".tolerance_m",
                "Position tolerance cannot be negative."
            );
        }

        if (step.hasToleranceDeg &&
            step.toleranceDeg < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".tolerance_deg",
                "Angle tolerance cannot be negative."
            );
        }

        if (step.hasToleranceNumeric &&
            step.toleranceNumeric < 0.0) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".tolerance_numeric",
                "Numeric tolerance cannot be negative."
            );
        }

        const bool
            courseReferenceConfigured =
                step.hasCourseValueReference ||
                !step.courseValueReference
                     .sourceStepId
                     .empty() ||
                !step.courseValueReference
                     .valueId
                     .empty();

        const bool
            distanceReferenceConfigured =
                step.hasDistanceValueReference ||
                !step.distanceValueReference
                     .sourceStepId
                     .empty() ||
                !step.distanceValueReference
                     .valueId
                     .empty();

        if (
            step.type !=
                task::TaskStepType::
                    DeadReckoningLeg
        ) {
            if (courseReferenceConfigured) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".course_value_reference",
                    "Course calculation binding is "
                    "only supported by dead "
                    "reckoning steps."
                );
            }

            if (distanceReferenceConfigured) {
                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath +
                        ".distance_value_reference",
                    "Distance calculation binding is "
                    "only supported by dead "
                    "reckoning steps."
                );
            }
        }

        switch (step.type) {
            case task::TaskStepType::PositionMarker:
                if (!step.hasExpectedPositionId) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_position_id",
                        "Position marker step requires an expected position."
                    );
                }

                if (!step.hasToleranceM) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_m",
                        "Position marker step requires a position tolerance."
                    );
                }

                break;

            case task::TaskStepType::DeadReckoningLeg:
                if (!step.hasExpectedLegId) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_leg_id",
                        "Dead reckoning step requires an expected leg."
                    );
                } else {
                    const auto legIterator =
                        legsById.find(
                            step.expectedLegId
                        );

                    if (legIterator !=
                        legsById.end()) {

                        const task::SolutionLeg*
                            expectedLeg =
                                legIterator->second;

                        if (!expectedLeg
                                 ->hasCourseOverGroundDeg) {

                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                basePath +
                                    ".expected_leg_id",
                                "Expected leg has no course."
                            );
                        }

                        if (!expectedLeg
                                 ->hasDistanceNm) {

                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                basePath +
                                    ".expected_leg_id",
                                "Expected leg has no distance."
                            );
                        }
                    }
                }

                if (!step.hasToleranceM) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_m",
                        "Dead reckoning step requires a position tolerance."
                    );
                }

                if (!step.hasToleranceDeg) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_deg",
                        "Dead reckoning step requires an angle tolerance."
                    );
                }

                if (!step.hasToleranceNumeric) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_numeric",
                        "Dead reckoning step requires a distance tolerance."
                    );
                }

                if (
                    courseReferenceConfigured
                ) {
                    ValidateCalculationValueReference(
                        definition,
                        index,
                        step.courseValueReference,
                        CalculationReferenceKind::
                            Course,
                        basePath +
                            ".course_value_reference",
                        result
                    );
                }

                if (
                    distanceReferenceConfigured
                ) {
                    ValidateCalculationValueReference(
                        definition,
                        index,
                        step.distanceValueReference,
                        CalculationReferenceKind::
                            Distance,
                        basePath +
                            ".distance_value_reference",
                        result
                    );
                }

                break;

            case task::TaskStepType::BearingLine:
                if (!step.hasExpectedPoiId) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_poi_id",
                        "Bearing line step requires an expected POI."
                    );
                }

                if (!step.hasExpectedCourseDeg) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_angle_deg",
                        "Bearing line step requires an expected bearing."
                    );
                }

                if (!step.hasToleranceM) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_m",
                        "Bearing line step requires an object position tolerance."
                    );
                }

                if (!step.hasToleranceDeg) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".tolerance_deg",
                        "Bearing line step requires an angle tolerance."
                    );
                }

                if (!step.hasExpectedObservationId ||
                    step.expectedObservationId.empty()) {

                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_observation_id",
                        "Bearing line step requires an observation id."
                    );
                }

                break;

            case task::TaskStepType::BearingFix:
            {
                if (!step.hasExpectedPositionId ||
                    step.expectedPositionId.empty()) {

                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".expected_position_id",
                        "Bearing fix step requires an "
                        "expected position."
                    );
                }

                if (step.sourceObservationIds.size() != 2) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath +
                            ".source_observation_ids",
                        "Bearing fix step requires exactly "
                        "two source observations."
                    );
                } else {
                    std::unordered_set<std::string>
                        uniqueSourceIds;

                    for (std::size_t sourceIndex = 0;
                        sourceIndex <
                            step.sourceObservationIds.size();
                        ++sourceIndex) {

                        const std::string& observationId =
                            step.sourceObservationIds[
                                sourceIndex
                            ];

                        const wxString sourcePath =
                            wxString::Format(
                                "%s.source_observation_ids[%llu]",
                                basePath.c_str(),
                                static_cast<
                                    unsigned long long
                                >(sourceIndex)
                            );

                        if (observationId.empty()) {
                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                sourcePath,
                                "Source observation ID "
                                "cannot be empty."
                            );

                            continue;
                        }

                        if (!uniqueSourceIds
                                .insert(observationId)
                                .second) {

                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                sourcePath,
                                "Bearing fix cannot use the "
                                "same observation twice."
                            );

                            continue;
                        }

                        const auto producerIterator =
                            observationProducerIndices.find(
                                observationId
                            );

                        if (producerIterator ==
                            observationProducerIndices.end()) {

                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                sourcePath,
                                wxString::Format(
                                    "Source observation does not "
                                    "exist: %s",
                                    ToWxString(
                                        observationId
                                    ).c_str()
                                )
                            );

                            continue;
                        }

                        if (producerIterator->second >= index) {
                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                sourcePath,
                                "Bearing fix must reference an "
                                "earlier bearing line step."
                            );
                        }
                    }
                }

                if (step.sourceObservationIds.size() == 2) {
                    task::BearingObservation
                        expectedObservations[2];

                    bool canValidateGeometry = true;

                    for (std::size_t sourceIndex = 0;
                        sourceIndex < 2;
                        ++sourceIndex) {

                        const std::string&
                            observationId =
                                step.sourceObservationIds[
                                    sourceIndex
                                ];

                        const auto producerIterator =
                            observationProducerIndices.find(
                                observationId
                            );

                        if (producerIterator ==
                                observationProducerIndices.end() ||
                            producerIterator->second >= index) {

                            canValidateGeometry = false;
                            break;
                        }

                        const task::TaskStep&
                            producerStep =
                                definition.steps[
                                    producerIterator->second
                                ];

                        if (!BuildExpectedBearingObservation(
                                producerStep,
                                poisById,
                                expectedObservations[
                                    sourceIndex
                                ]
                            )) {

                            canValidateGeometry = false;
                            break;
                        }
                    }

                    if (canValidateGeometry) {
                        const task::
                            BearingIntersectionResult
                                intersection =
                                    task::
                                    BearingIntersectionCalculator::
                                        Calculate(
                                            expectedObservations[0],
                                            expectedObservations[1]
                                        );

                        if (!intersection.isValid) {
                            wxString message;

                            if (intersection.status ==
                                task::
                                BearingIntersectionStatus::
                                    IntersectionBehindObservation) {

                                if (intersection
                                        .isBehindFirstObservation &&
                                    intersection
                                        .isBehindSecondObservation) {

                                    message =
                                        "Expected bearing rays "
                                        "intersect only behind both "
                                        "selected objects.";
                                }
                                else if (
                                    intersection
                                        .isBehindFirstObservation
                                ) {
                                    message =
                                        "Expected bearing rays "
                                        "intersect behind the first "
                                        "selected object.";
                                }
                                else {
                                    message =
                                        "Expected bearing rays "
                                        "intersect behind the second "
                                        "selected object.";
                                }
                            }
                            else if (
                                intersection.status ==
                                task::
                                BearingIntersectionStatus::
                                    InsufficientCrossingAngle
                            ) {
                                message =
                                    wxString::Format(
                                        "Expected bearing lines "
                                        "have an insufficient "
                                        "crossing angle: %.1f degrees.",
                                        intersection
                                            .crossingAngleDeg
                                    );
                            }
                            else {
                                message =
                                    "Expected bearing observations "
                                    "do not produce a valid "
                                    "intersection.";
                            }

                            AddIssue(
                                result,
                                DraftIssueSeverity::Error,
                                basePath +
                                    ".source_observation_ids",
                                message
                            );
                        }
                    }
                }

                if (!step.hasToleranceM) {
                    AddIssue(
                        result,
                        DraftIssueSeverity::Error,
                        basePath + ".tolerance_m",
                        "Bearing fix step requires a "
                        "position tolerance."
                    );
                }

                break;
            }

            case task::TaskStepType::CalculationForm:
                ValidateCalculationValues(
                    definition,
                    step,
                    basePath,
                    result
                );
                break;

            default:
                break;
        }
    }
}

void ValidateDeviationTable(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    const auto& table =
        definition.navigation
            .compassDeviationTable;

    for (std::size_t index = 0;
         index < table.size();
         ++index) {

        const task::CompassDeviationEntry&
            entry = table[index];

        const wxString basePath =
            MakeIndexedPath(
                "task.navigation.compass_deviation_table",
                index
            );

        if (!IsAngle360Valid(
                entry.headingDeg
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath + ".heading_deg",
                "Compass heading must be in the range 0 <= heading < 360."
            );
        }

        if (!std::isfinite(
                entry.deviationDeg
            )) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                basePath +
                    ".deviation_deg",
                "Compass deviation must be numeric."
            );
        }

        for (std::size_t previous = 0;
             previous < index;
             ++previous) {

            if (std::fabs(
                    table[previous].headingDeg -
                    entry.headingDeg
                ) <
                kComparisonTolerance) {

                AddIssue(
                    result,
                    DraftIssueSeverity::Error,
                    basePath + ".heading_deg",
                    "Duplicate compass heading."
                );

                break;
            }
        }
    }
}

void ValidateLeewayRange(
    const task::LeewayRange& range,
    const wxString& path,
    DraftValidationResult& result
)
{
    if (!range.isValid) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            path,
            "Leeway range is required."
        );

        return;
    }

    if (!std::isfinite(range.minDeg) ||
        !std::isfinite(range.maxDeg) ||
        range.minDeg < 0.0 ||
        range.maxDeg > 180.0) {

        AddIssue(
            result,
            DraftIssueSeverity::Error,
            path + ".range",
            "Leeway angle range must be between 0 and 180 degrees."
        );
    }

    if (range.minDeg > range.maxDeg) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            path + ".range",
            "Leeway minimum angle cannot exceed maximum angle."
        );
    }

    if (
        !std::isfinite(range.valueDeg) ||
        range.valueDeg < 0.0 ||
        range.valueDeg > 90.0
    ) {
        AddIssue(
            result,
            DraftIssueSeverity::Error,
            path + ".value_deg",
            "Leeway magnitude must be between "
            "0 and 90 degrees."
        );
    }
}

void ValidateLeeway(
    const task::TaskDefinition& definition,
    DraftValidationResult& result
)
{
    const task::LeewayData& leeway =
        definition.navigation.leeway;

    ValidateLeewayRange(
        leeway.closeHauled,
        "task.navigation.leeway.close_hauled",
        result
    );

    ValidateLeewayRange(
        leeway.beamReach,
        "task.navigation.leeway.beam_reach",
        result
    );

    ValidateLeewayRange(
        leeway.broadReach,
        "task.navigation.leeway.broad_reach",
        result
    );

    ValidateLeewayRange(
        leeway.running,
        "task.navigation.leeway.running",
        result
    );

    struct NamedRange {
        const task::LeewayRange* range;
        wxString path;
    };

    std::vector<NamedRange> ranges = {
        {
            &leeway.closeHauled,
            "task.navigation.leeway.close_hauled"
        },
        {
            &leeway.beamReach,
            "task.navigation.leeway.beam_reach"
        },
        {
            &leeway.broadReach,
            "task.navigation.leeway.broad_reach"
        },
        {
            &leeway.running,
            "task.navigation.leeway.running"
        }
    };

    ranges.erase(
        std::remove_if(
            ranges.begin(),
            ranges.end(),
            [](const NamedRange& item) {
                return !item.range->isValid;
            }
        ),
        ranges.end()
    );

    std::sort(
        ranges.begin(),
        ranges.end(),
        [](const NamedRange& first,
           const NamedRange& second) {

            return
                first.range->minDeg <
                second.range->minDeg;
        }
    );

    for (std::size_t index = 1;
         index < ranges.size();
         ++index) {

        const NamedRange& previous =
            ranges[index - 1];

        const NamedRange& current =
            ranges[index];

        if (current.range->minDeg <
            previous.range->maxDeg -
                kComparisonTolerance) {

            AddIssue(
                result,
                DraftIssueSeverity::Error,
                current.path + ".range",
                "Leeway angle ranges overlap."
            );
        }
    }
}

}

bool DraftValidationResult::HasErrors() const
{
    return Count(
        DraftIssueSeverity::Error
    ) > 0;
}

std::size_t DraftValidationResult::Count(
    DraftIssueSeverity severity
) const
{
    return static_cast<std::size_t>(
        std::count_if(
            issues.begin(),
            issues.end(),
            [severity](
                const DraftIssue& issue
            ) {
                return
                    issue.severity ==
                    severity;
            }
        )
    );
}

DraftValidationResult
TaskDraftValidator::Validate(
    const task::TaskDefinition& definition
)
{
    DraftValidationResult result;

    ValidateSchemaVersion(
        definition,
        result
    );

    ValidateMeta(
        definition,
        result
    );

    ValidateChartMetadata(
        definition,
        result
    );

    ValidateChartBounds(
        definition,
        result
    );

    ValidateSolutionMetadata(
        definition,
        result
    );

    ValidatePois(
        definition,
        result
    );

    ValidatePositions(
        definition,
        result
    );

    ValidateLegs(
        definition,
        result
    );

    ValidateSteps(
        definition,
        result
    );

    ValidateStepOutputConsistency(
        definition,
        result
    );

    ValidateTimezone(
        definition,
        result
    );

    ValidateMagneticVariationList(
        definition,
        result
    );

    ValidateDeviationTable(
        definition,
        result
    );

    ValidateLeeway(
        definition,
        result
    );

    return result;
}

}
