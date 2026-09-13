#pragma once

#include "navigation/GeoPoint.h"

#include <wx/string.h>
#include <string>
#include <vector>

namespace task {

enum class TaskStepType {
    None,
    ReadTask,
    PositionMarker,
    MagneticVariation,
    CourseConversion,
    LeewaySelection,
    SpeedTimeDistance,
    DeadReckoningLeg,
    CourseToObject,
    PassingObject,
    BearingLine,
    BearingFix,
    RouteSegment,
    ManualPlot,
    Summary,
    CalculationForm,
};

enum class ToolHint {
    None,
    PositionMarkerTool,
    CourseLineTool,
    BearingLineTool,
    BearingFixTool,
    NauticalDividerTool,
    CourseConversionTool,
    LeewayTool,
    SpeedTimeDistanceTool,
    PlottingTriangleTool,
    ParallelRulerTool,
    CalculationFormTool,
};

enum class CalculationExpectedValueSource {
    Manual,
    ReferenceLegCourse,
    ReferenceLegDistance,
    MagneticVariation,
    CourseConversion,
};

inline const char*
CalculationExpectedValueSourceToString(
    CalculationExpectedValueSource source
)
{
    switch (source) {
        case CalculationExpectedValueSource::
            ReferenceLegCourse:

            return "reference_leg_course";

        case CalculationExpectedValueSource::
            ReferenceLegDistance:

            return "reference_leg_distance";

        case CalculationExpectedValueSource::
            MagneticVariation:

            return "magnetic_variation";

        case CalculationExpectedValueSource::
            CourseConversion:

            return "course_conversion";

        case CalculationExpectedValueSource::Manual:
        default:
            return "manual";
    }
}

inline bool
TryParseCalculationExpectedValueSource(
    const std::string& text,
    CalculationExpectedValueSource& source
)
{
    if (text == "manual") {
        source =
            CalculationExpectedValueSource::
                Manual;

        return true;
    }

    if (text == "reference_leg_course") {
        source =
            CalculationExpectedValueSource::
                ReferenceLegCourse;

        return true;
    }

    if (text == "reference_leg_distance") {
        source =
            CalculationExpectedValueSource::
                ReferenceLegDistance;

        return true;
    }

    if (text == "magnetic_variation") {
        source =
            CalculationExpectedValueSource::
                MagneticVariation;

        return true;
    }

    if (text == "course_conversion") {
        source =
            CalculationExpectedValueSource::
                CourseConversion;

        return true;
    }

    return false;
}


enum class CourseConversionInput {
    CompassCourse,
    CourseThroughWater
};


inline const char* CourseConversionInputToString(
    CourseConversionInput input
)
{
    switch (input) {
        case CourseConversionInput::CourseThroughWater:
            return "course_through_water";

        case CourseConversionInput::CompassCourse:
        default:
            return "compass_course";
    }
}


inline bool TryParseCourseConversionInput(
    const std::string& text,
    CourseConversionInput& input
)
{
    if (text == "compass_course") {
        input =
            CourseConversionInput::CompassCourse;

        return true;
    }

    if (text == "course_through_water") {
        input =
            CourseConversionInput::CourseThroughWater;

        return true;
    }

    return false;
}


enum class CourseConversionOutput {
    None,
    CompassCourse,
    MagneticCourse,
    TrueCourse,
    CourseThroughWater
};


inline const char* CourseConversionOutputToString(
    CourseConversionOutput output
)
{
    switch (output) {
        case CourseConversionOutput::CompassCourse:
            return "compass_course";

        case CourseConversionOutput::MagneticCourse:
            return "magnetic_course";

        case CourseConversionOutput::TrueCourse:
            return "true_course";

        case CourseConversionOutput::CourseThroughWater:
            return "course_through_water";

        case CourseConversionOutput::None:
        default:
            return "none";
    }
}


inline bool TryParseCourseConversionOutput(
    const std::string& text,
    CourseConversionOutput& output
)
{
    if (text == "compass_course") {
        output =
            CourseConversionOutput::CompassCourse;

        return true;
    }

    if (text == "magnetic_course") {
        output =
            CourseConversionOutput::MagneticCourse;

        return true;
    }

    if (text == "true_course") {
        output =
            CourseConversionOutput::TrueCourse;

        return true;
    }

    if (text == "course_through_water") {
        output =
            CourseConversionOutput::CourseThroughWater;

        return true;
    }

    output =
        CourseConversionOutput::None;

    return false;
}


enum class CalculationValueType {
    Number,

    /*
     * Generic direction/course/bearing expressed
     * as 0..360 degrees.
     *
     * Examples include:
     * KK, KM, KR, KDw and a bearing.
     *
     * This does NOT imply course over ground.
     */
    CourseBearing,

    /*
     * Course over ground:
     *
     * KDd / COG.
     *
     * This is the semantic type which may be used as
     * DeadReckoningLeg::courseValueReference.
     */
    CourseOverGround,

    AngularCorrection,
    Distance,
    Speed,
    TimeHHMM
};


inline const char* CalculationValueTypeToString(
    CalculationValueType type
)
{
    switch (type) {
        case CalculationValueType::CourseBearing:
            return "course_bearing";

        case CalculationValueType::CourseOverGround:
            return "course_over_ground";

        case CalculationValueType::AngularCorrection:
            return "angular_correction";

        case CalculationValueType::Distance:
            return "distance";

        case CalculationValueType::Speed:
            return "speed";

        case CalculationValueType::TimeHHMM:
            return "time_hhmm";

        case CalculationValueType::Number:
        default:
            return "number";
    }
}


inline bool TryParseCalculationValueType(
    const std::string& text,
    CalculationValueType& type
)
{
    if (text == "number") {
        type = CalculationValueType::Number;
        return true;
    }

    if (text == "course_bearing") {
        type = CalculationValueType::CourseBearing;
        return true;
    }

    if (text == "course_over_ground") {
        type =
            CalculationValueType::
                CourseOverGround;

        return true;
    }

    if (text == "angular_correction") {
        type = CalculationValueType::AngularCorrection;
        return true;
    }

    if (text == "distance") {
        type = CalculationValueType::Distance;
        return true;
    }

    if (text == "speed") {
        type = CalculationValueType::Speed;
        return true;
    }

    if (text == "time_hhmm") {
        type = CalculationValueType::TimeHHMM;
        return true;
    }

    return false;
}


inline wxString CalculationValueTypeDefaultUnit(
    CalculationValueType type
)
{
    switch (type) {
        case CalculationValueType::CourseBearing:
        case CalculationValueType::CourseOverGround:
        case CalculationValueType::AngularCorrection:
            return "deg";

        case CalculationValueType::Distance:
            return "NM";

        case CalculationValueType::Speed:
            return "kn";

        case CalculationValueType::TimeHHMM:
            return "HHMM";

        case CalculationValueType::Number:
        default:
            return wxString();
    }
}


/*
 * Old task files have only "unit".
 *
 * "deg" is intentionally NOT inferred automatically:
 * an old degree value may be a course, bearing,
 * variation, deviation or another angular correction.
 * Keeping it as Number preserves old behaviour until
 * the author explicitly chooses its semantics.
 */
inline CalculationValueType
InferLegacyCalculationValueType(
    const wxString& sourceUnit,
    CalculationExpectedValueSource source
)
{
    if (
        source ==
        CalculationExpectedValueSource::
            ReferenceLegCourse
    ) {
        return
            CalculationValueType::
                CourseOverGround;
    }

    if (
        source ==
        CalculationExpectedValueSource::
            ReferenceLegDistance
    ) {
        return CalculationValueType::Distance;
    }

    if (
        source ==
        CalculationExpectedValueSource::
            MagneticVariation
    ) {
        return CalculationValueType::AngularCorrection;
    }

    if (
        source ==
        CalculationExpectedValueSource::
            CourseConversion
    ) {
        return CalculationValueType::CourseBearing;
    }

    wxString unit = sourceUnit;

    unit.Trim(true);
    unit.Trim(false);
    unit.MakeLower();

    if (
        unit == "nm" ||
        unit == "nmi" ||
        unit == "mm" ||
        unit == "nautical mile" ||
        unit == "nautical miles"
    ) {
        return CalculationValueType::Distance;
    }

    if (
        unit == "kn" ||
        unit == "knot" ||
        unit == "knots"
    ) {
        return CalculationValueType::Speed;
    }

    if (
        unit == "hhmm" ||
        unit == "time"
    ) {
        return CalculationValueType::TimeHHMM;
    }

    return CalculationValueType::Number;
}


struct CalculationExpectedValue {
    std::string id;
    wxString label;
    wxString unit;

    CalculationValueType valueType =
        CalculationValueType::Number;

    /*
     * True when value_type semantics were explicitly
     * declared by the task author / serialized file.
     *
     * False preserves compatibility with older v2.0.0
     * task files which had only a textual unit.
     *
     * This flag is runtime/editor metadata and is not
     * itself serialized.
     */
    bool hasExplicitValueType = false;

    double value = 0.0;
    double tolerance = 0.0;

    CalculationExpectedValueSource source =
        CalculationExpectedValueSource::Manual;

    std::string referenceLegId;

    /*
     * Logical position used to resolve magnetic variation.
     * Runtime prefers the accepted student position with
     * this ID and can fall back to the reference position.
     */
    std::string magneticVariationPositionId;
    double magneticVariationYear = 0.0;

    /*
     * Runtime course conversion source:
     *
     * KK -> KM -> KR
     *
     * The source stores the compass-course input together
     * with the logical position/year required to resolve
     * deviation and magnetic variation.
     */
    CourseConversionInput courseConversionInput =
        CourseConversionInput::CompassCourse;

    double courseConversionCompassCourseDeg = 0.0;

    /*
     * Used when courseConversionInput ==
     * CourseThroughWater.
     */
    double courseConversionCourseThroughWaterDeg = 0.0;

    std::string courseConversionPositionId;
    double courseConversionYear = 0.0;

    /*
     * True direction FROM which the wind blows.
     * Used only when courseConversionOutput ==
     * CourseThroughWater.
     */
    double courseConversionWindFromDeg = 0.0;

    CourseConversionOutput courseConversionOutput =
        CourseConversionOutput::None;

    bool UsesReferenceLeg() const
    {
        return
            source ==
                CalculationExpectedValueSource::
                    ReferenceLegCourse ||
            source ==
                CalculationExpectedValueSource::
                    ReferenceLegDistance;
    }

    bool UsesMagneticVariation() const
    {
        return source ==
            CalculationExpectedValueSource::
                MagneticVariation;
    }

    bool UsesCourseConversion() const
    {
        return source ==
            CalculationExpectedValueSource::
                CourseConversion;
    }

    bool isValid = false;
};

struct CalculationValueReference {
    std::string sourceStepId;
    std::string valueId;

    bool IsValid() const
    {
        return !sourceStepId.empty() &&
               !valueId.empty();
    }
};

/*
 * Controls how a DeadReckoningLeg is solved interactively.
 *
 * FullLeg
 * -------
 * Historical behaviour. The CourseLineTool collects course
 * and distance as one interaction and the complete Leg is
 * validated afterwards.
 *
 * CourseThenDistance
 * ------------------
 * The course is validated before the student is allowed to
 * continue to the distance phase.
 *
 * This is an interaction/teaching policy only. It does not
 * change the reference SolutionLeg representation.
 */
enum class CourseLineInteractionMode {
    FullLeg,
    CourseThenDistance
};


struct TaskStep {
    std::string id;

    TaskStepType type = TaskStepType::None;
    ToolHint toolHint = ToolHint::None;

    wxString title;
    wxString instruction;

    std::string expectedPositionId;
    std::string expectedLegId;
    std::string expectedObservationId;
    std::string expectedPoiId;

    std::vector<std::string> sourceObservationIds;
    std::vector<CalculationExpectedValue> expectedValues;

    bool hasExpectedPositionId = false;
    bool hasExpectedLegId = false;
    bool hasExpectedObservationId = false;
    bool hasExpectedPoiId = false;

    std::string lockedStartPositionId;
    bool hasLockedStartPositionId = false;

    GeoPoint resolvedExpectedStart;
    bool hasResolvedExpectedStart = false;

    GeoPoint resolvedExpectedEnd;
    bool hasResolvedExpectedEnd = false;

    /*
     * DeadReckoningLeg interaction policy.
     *
     * Default is FullLeg for backward compatibility with
     * all existing tasks.
     */
    CourseLineInteractionMode courseLineInteractionMode =
        CourseLineInteractionMode::FullLeg;

    double expectedCourseDeg = 0.0;
    bool hasExpectedCourseDeg = false;

    double expectedDistanceNm = 0.0;
    bool hasExpectedDistanceNm = false;

    CalculationValueReference
        courseValueReference;

    bool hasCourseValueReference = false;

    CalculationValueReference
        distanceValueReference;

    bool hasDistanceValueReference = false;

    double toleranceM = 0.0;
    bool hasToleranceM = false;

    double toleranceDeg = 0.0;
    bool hasToleranceDeg = false;

    double toleranceNumeric = 0.0;
    bool hasToleranceNumeric = false;

    bool showExpectedToUser = false;

    /*
     * Public presentation of the student's committed
     * result on the chart.
     *
     * This must never be populated from ExpectedSolution.
     */
    bool showResultLabel = false;
    wxString resultLabel;

    bool isValid = false;

    double PositionToleranceNm() const
    {
        if (!hasToleranceM) {
            return 0.2;
        }

        return toleranceM / 1852.0;
    }

    double CourseToleranceDeg() const
    {
        if (!hasToleranceDeg) {
            return 1.0;
        }

        return toleranceDeg;
    }

    double DistanceToleranceNm() const
    {
        if (!hasToleranceNumeric) {
            return 0.1;
        }

        return toleranceNumeric;
    }

    static TaskStep DemoDeadReckoningStep()
    {
        TaskStep step;

        step.id = "step-002";
        step.type = TaskStepType::DeadReckoningLeg;
        step.toolHint = ToolHint::CourseLineTool;

        step.title = wxString::FromUTF8("Dead reckoning position");

        step.instruction = wxString::FromUTF8(
            "From: PZ 0848\n"
            "Course: KR 066°\n"
            "Distance: 15.5 Mm\n"
            "Goal: mark dead reckoning position."
        );

        step.expectedPositionId = "pos-002";
        step.expectedLegId = "leg-001";
        step.hasExpectedPositionId = true;
        step.hasExpectedLegId = true;

        step.toleranceM = 500.0;
        step.hasToleranceM = true;

        step.toleranceDeg = 1.0;
        step.hasToleranceDeg = true;

        step.toleranceNumeric = 0.1;
        step.hasToleranceNumeric = true;

        step.showExpectedToUser = false;
        step.isValid = true;

        return step;
    }

    static TaskStep DemoStartPositionStep()
    {
        TaskStep step;

        step.id = "step-001";
        step.type = TaskStepType::PositionMarker;
        step.toolHint = ToolHint::PositionMarkerTool;

        step.title = wxString::FromUTF8("Mark start position");

        step.instruction = wxString::FromUTF8(
            "Mark position PZ 0848 on the chart.\n"
            "Use the Observed Position tool."
        );

        step.expectedPositionId = "pos-001";
        step.hasExpectedPositionId = true;

        step.toleranceM = 500.0;
        step.hasToleranceM = true;

        step.showExpectedToUser = false;
        step.isValid = true;

        return step;
    }

    static TaskStep DemoSecondDeadReckoningStep()
    {
        TaskStep step;

        step.id = "step-003";
        step.type = TaskStepType::DeadReckoningLeg;
        step.toolHint = ToolHint::CourseLineTool;

        step.title = wxString::FromUTF8("Second dead reckoning leg");

        step.instruction = wxString::FromUTF8(
            "From: previous accepted position\n"
            "Course: KR 090°\n"
            "Distance: 5.0 Mm\n"
            "Goal: mark next dead reckoning position."
        );

        step.expectedPositionId = "pos-003";
        step.expectedLegId = "leg-002";
        step.hasExpectedPositionId = true;
        step.hasExpectedLegId = true;

        step.toleranceM = 500.0;
        step.hasToleranceM = true;

        step.toleranceDeg = 1.0;
        step.hasToleranceDeg = true;

        step.toleranceNumeric = 0.1;
        step.hasToleranceNumeric = true;

        step.showExpectedToUser = false;
        step.isValid = true;

        return step;
    }

    bool HasExpectedValues() const
    {
        return !expectedValues.empty();
    }
};

} // namespace task