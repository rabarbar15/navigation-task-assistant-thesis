#include "task/SolutionValidator.h"
#include "navigation/NavigationEngine.h"
#include "navigation/CoordinateFormatter.h"

#include <wx/wx.h>
#include <cmath>

namespace {

double AngleDiffDeg(double a, double b)
{
    double diff = std::fmod(a - b + 540.0, 360.0) - 180.0;
    return std::fabs(diff);
}

wxString StatusText(bool ok)
{
    return ok ? _("OK") : _("wrong");
}

}

namespace task {

ValidationResult SolutionValidator::ValidateLastLegEnd(
    const UserSolution& solution,
    const GeoPoint& expectedEnd,
    double toleranceNm)
{
    ValidationResult result;
    result.toleranceNm = toleranceNm;

    const Leg* leg = solution.GetLastLeg();

    if (!leg || !leg->end.isValid) {
        result.hasResult = false;
        result.isCorrect = false;
        result.message = _("No course line result to validate");
        return result;
    }

    result.hasResult = true;

    const GeoPoint& userEnd = leg->end.point;

    result.errorNm = NavigationEngine::DistanceNm(userEnd, expectedEnd);
    result.isCorrect = result.errorNm <= toleranceNm;

    result.message = wxString::Format(
        "%s\nExpected: %s\nError: %.3f NM / tolerance %.3f NM",
        result.isCorrect ? _("Status: OK") : _("Status: too far"),
        CoordinateFormatter::FormatPositionDMM(expectedEnd.lat, expectedEnd.lon),
        result.errorNm,
        toleranceNm
    );

    return result;
}

CourseValidationResult
SolutionValidator::ValidateDeadReckoningCourse(
    double courseDeg,
    const TaskStep& step
)
{
    CourseValidationResult result;

    if (!step.hasExpectedCourseDeg) {
        result.message =
            _("No expected course configured");

        return result;
    }

    result.hasResult = true;
    result.toleranceDeg =
        step.CourseToleranceDeg();

    if (!std::isfinite(courseDeg)) {
        result.isCorrect = false;
        result.message =
            _("Course value is not valid");

        return result;
    }

    result.errorDeg =
        AngleDiffDeg(
            courseDeg,
            step.expectedCourseDeg
        );

    result.isCorrect =
        result.errorDeg <=
        result.toleranceDeg;

    result.message =
        wxString::Format(
            wxString::FromUTF8(
                "Course: %s, error %.2f° / "
                "tolerance %.2f°"
            ),
            StatusText(result.isCorrect),
            result.errorDeg,
            result.toleranceDeg
        );

    return result;
}

ValidationResult SolutionValidator::ValidateDeadReckoningLeg(
    const UserSolution& solution,
    const TaskStep& step)
{
    ValidationResult result;

    const Leg* leg = solution.GetLastLeg();

    if (!leg || !leg->isValid || !leg->end.isValid) {
        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No course line result to validate");

        return result;
    }

    result.hasResult = true;

    bool allGradedChecksOk = true;
    bool hasAnyGradedCheck = false;

    wxString details;

    if (step.hasLockedStartPositionId) {
        hasAnyGradedCheck = true;

        details += wxString::Format(
            _("Start locked: %s\n"),
            StatusText(true)
        );
    } else if (step.hasResolvedExpectedStart) {
        hasAnyGradedCheck = true;

        const double startErrorNm =
            NavigationEngine::DistanceNm(
                leg->start.point,
                step.resolvedExpectedStart
            );

        const bool startOk =
            startErrorNm <= step.PositionToleranceNm();

        allGradedChecksOk =
            allGradedChecksOk && startOk;

        details += wxString::Format(
            _(
                "Start: %s, error %.3f NM / "
                "tolerance %.3f NM\n"
            ),
            StatusText(startOk),
            startErrorNm,
            step.PositionToleranceNm()
        );
    } else {
        details += _("Start: unchecked\n");
    }

    const CourseValidationResult courseValidation =
        ValidateDeadReckoningCourse(
            leg->courseDeg,
            step
        );

    if (courseValidation.hasResult) {
        hasAnyGradedCheck = true;

        allGradedChecksOk =
            allGradedChecksOk &&
            courseValidation.isCorrect;

        details +=
            courseValidation.message +
            "\n";
    }
    else {
        details += _("Course: unchecked\n");
    }

    if (step.hasExpectedDistanceNm) {
        hasAnyGradedCheck = true;

        const double distanceErrorNm =
            std::fabs(
                leg->distanceNm -
                step.expectedDistanceNm
            );

        const bool distanceOk =
            distanceErrorNm <=
            step.DistanceToleranceNm();

        allGradedChecksOk =
            allGradedChecksOk && distanceOk;

        details += wxString::Format(
            _(
                "Distance: %s, error %.3f NM / "
                "tolerance %.3f NM\n"
            ),
            StatusText(distanceOk),
            distanceErrorNm,
            step.DistanceToleranceNm()
        );
    } else {
        details += _("Distance: unchecked\n");
    }

    if (step.hasExpectedCourseDeg &&
        step.hasExpectedDistanceNm) {

        const GeoPoint expectedLocalEnd =
            NavigationEngine::ProjectRhumbPosition(
                leg->start.point,
                step.expectedCourseDeg,
                step.expectedDistanceNm
            );

        const double localEndErrorNm =
            NavigationEngine::DistanceNm(
                leg->end.point,
                expectedLocalEnd
            );

        result.localErrorNm = localEndErrorNm;
        result.hasLocalErrorNm = true;

        details += wxString::Format(
            _(
                "Endpoint consistency: %.3f NM "
                "(diagnostic only)\n"
            ),
            localEndErrorNm
        );
    } else {
        details += _(
            "Endpoint consistency: unchecked\n"
        );
    }

    if (step.hasResolvedExpectedEnd) {
        const double globalEndErrorNm =
            NavigationEngine::DistanceNm(
                leg->end.point,
                step.resolvedExpectedEnd
            );

        result.globalErrorNm = globalEndErrorNm;
        result.hasGlobalErrorNm = true;

        details += wxString::Format(
            _(
                "Global offset from reference: "
                "%.3f NM"
            ),
            globalEndErrorNm
        );
    } else {
        details += _(
            "Global offset from reference: unchecked"
        );
    }

    result.isCorrect =
        hasAnyGradedCheck &&
        allGradedChecksOk;

    result.message = wxString::Format(
        "%s\n%s",
        result.isCorrect
            ? _("Status: OK")
            : _("Status: check details"),
        details
    );

    return result;
}

ValidationResult SolutionValidator::ValidatePositionMarker(
    const UserSolution& solution,
    const TaskStep& step)
{
    ValidationResult result;

    if (!solution.hasObservedPosition ||
        !solution.observedPosition.isValid) {

        result.hasResult = false;
        result.isCorrect = false;
        result.message = _("No position marker to validate");
        return result;
    }

    if (!step.hasResolvedExpectedEnd) {
        result.hasResult = false;
        result.isCorrect = false;
        result.message = _("No expected position for this step");
        return result;
    }

    result.hasResult = true;

    const double errorNm = NavigationEngine::DistanceNm(
        solution.observedPosition.point,
        step.resolvedExpectedEnd
    );

    result.errorNm = errorNm;
    result.toleranceNm = step.PositionToleranceNm();
    result.isCorrect = errorNm <= step.PositionToleranceNm();

    result.localErrorNm = errorNm;
    result.hasLocalErrorNm = true;

    result.globalErrorNm = errorNm;
    result.hasGlobalErrorNm = true;

    result.message = wxString::Format(
        "%s\nPosition: %s, error %.3f NM / tolerance %.3f NM",
        result.isCorrect ? _("Status: OK") : _("Status: check details"),
        result.isCorrect ? _("OK") : _("wrong"),
        errorNm,
        step.PositionToleranceNm()
    );

    return result;
}

ValidationResult
SolutionValidator::ValidateBearingLine(
    const UserSolution& solution,
    const TaskStep& step,
    const TaskPoi* expectedPoi
)
{
    ValidationResult result;

    if (!solution.hasBearingObservation ||
        !solution.bearingObservation.isValid) {

        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No bearing line result to validate");

        return result;
    }

    if (!step.hasExpectedPoiId ||
        !expectedPoi) {

        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No expected navigation object for this step");

        return result;
    }

    if (!step.hasExpectedObservationId ||
        step.expectedObservationId.empty()) {

        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No observation id for this bearing line");

        return result;
    }

    if (!step.hasExpectedCourseDeg) {
        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No expected bearing for this step");

        return result;
    }

    result.hasResult = true;

    const BearingObservation& observation =
        solution.bearingObservation;

    const bool observationIdOk =
        observation.id ==
        step.expectedObservationId;

    const bool objectIdOk =
        observation.poiId ==
        step.expectedPoiId;

    const double originErrorNm =
        NavigationEngine::DistanceNm(
            observation.origin,
            expectedPoi->point
        );

    const double originToleranceNm =
        step.PositionToleranceNm();

    const bool originOk =
        originErrorNm <=
        originToleranceNm;

    const double bearingErrorDeg =
        AngleDiffDeg(
            observation.observedBearingDeg,
            step.expectedCourseDeg
        );

    const double bearingToleranceDeg =
        step.CourseToleranceDeg();

    const bool bearingOk =
        bearingErrorDeg <=
        bearingToleranceDeg;

    result.errorNm =
        originErrorNm;

    result.toleranceNm =
        originToleranceNm;

    result.isCorrect =
        observationIdOk &&
        objectIdOk &&
        originOk &&
        bearingOk;

    result.message =
        wxString::Format(
            wxString::FromUTF8(
                "%s\n"
                "Object: %s\n"
                "Object position: %s, "
                "error %.3f NM / tolerance %.3f NM\n"
                "Bearing: %s, "
                "observed %.2f°, expected %.2f°, "
                "error %.2f° / tolerance %.2f°"
            ),
            result.isCorrect
                ? _("Status: OK")
                : _("Status: check details"),
            StatusText(objectIdOk),
            StatusText(originOk),
            originErrorNm,
            originToleranceNm,
            StatusText(bearingOk),
            observation.observedBearingDeg,
            step.expectedCourseDeg,
            bearingErrorDeg,
            bearingToleranceDeg
        );

    return result;
}

ValidationResult SolutionValidator::ValidateCalculationForm(
    const TaskStep& step,
    const UserSolution& userSolution
)
{
    ValidationResult result;
    result.toleranceNm = 0.0;

    if (!userSolution.hasCalculationAnswers) {
        result.hasResult = false;
        result.isCorrect = false;
        result.message = _("No calculation result yet");
        return result;
    }

    result.hasResult = true;
    result.isCorrect = true;

    wxString message = _("Calculation results:\n");

    for (const CalculationExpectedValue& expected : step.expectedValues) {
        const CalculationAnswer* answer = nullptr;

        for (const CalculationAnswer& candidate : userSolution.calculationAnswers) {
            if (candidate.id == expected.id && candidate.isValid) {
                answer = &candidate;
                break;
            }
        }

        if (!answer) {
            result.isCorrect = false;
            message += wxString::Format(
                _("Missing value: %s\n"),
                expected.label
            );
            continue;
        }

        const double error = std::fabs(answer->value - expected.value);
        const bool fieldOk = error <= expected.tolerance;

        if (!fieldOk) {
            result.isCorrect = false;
        }

        message += wxString::Format(
            _("%s: %.2f %s | error %.2f | tolerance %.2f | %s\n"),
            expected.label,
            answer->value,
            expected.unit,
            error,
            expected.tolerance,
            fieldOk ? _("OK") : _("Wrong")
        );
    }

    result.message = message;
    return result;
}

ValidationResult
SolutionValidator::ValidateBearingFix(
    const UserSolution& solution,
    const TaskStep& step,
    const BearingIntersectionResult& intersection
)
{
    ValidationResult result;

    if (!intersection.isValid ||
        intersection.status !=
            BearingIntersectionStatus::Ok) {

        result.hasResult = false;
        result.isCorrect = false;

        if (intersection.status ==
            BearingIntersectionStatus::
                IntersectionBehindObservation) {

            if (intersection
                    .isBehindFirstObservation &&
                intersection
                    .isBehindSecondObservation) {

                result.message =
                    _(
                        "The bearing lines intersect "
                        "only behind both selected "
                        "objects. Correct both bearings."
                    );
            }
            else if (
                intersection
                    .isBehindFirstObservation
            ) {
                result.message =
                    _(
                        "The bearing lines intersect "
                        "behind the first selected "
                        "object. Correct the first "
                        "bearing."
                    );
            }
            else {
                result.message =
                    _(
                        "The bearing lines intersect "
                        "behind the second selected "
                        "object. Correct the second "
                        "bearing."
                    );
            }
        }
        else if (
            intersection.status ==
            BearingIntersectionStatus::
                InsufficientCrossingAngle
        ) {
            result.message =
                _(
                    "The bearing lines have an "
                    "insufficient crossing angle."
                );
        }
        else {
            result.message =
                _(
                    "The source bearing lines do not "
                    "produce a valid intersection."
                );
        }

        return result;
    }

    if (!solution.hasObservedPosition ||
        !solution.observedPosition.isValid) {

        result.hasResult = false;
        result.isCorrect = false;
        result.message =
            _("No bearing fix position to validate");

        return result;
    }

    result.hasResult = true;
    result.toleranceNm =
        step.PositionToleranceNm();

    const GeoPoint& userPoint =
        solution.observedPosition.point;

    const double localErrorNm =
        NavigationEngine::DistanceNm(
            userPoint,
            intersection.point
        );

    const bool localOk =
        localErrorNm <=
        result.toleranceNm;

    result.errorNm =
        localErrorNm;

    result.localErrorNm =
        localErrorNm;

    result.hasLocalErrorNm =
        true;

    result.isCorrect =
        localOk;

    wxString details =
        wxString::Format(
            wxString::FromUTF8(
                "Intersection position: %s\n"
                "Local error: %.3f NM / "
                "tolerance %.3f NM\n"
                "Crossing angle: %.1f°"
            ),
            StatusText(localOk),
            localErrorNm,
            result.toleranceNm,
            intersection.crossingAngleDeg
        );

    if (step.hasResolvedExpectedEnd) {
        const double globalErrorNm =
            NavigationEngine::DistanceNm(
                userPoint,
                step.resolvedExpectedEnd
            );

        result.globalErrorNm =
            globalErrorNm;

        result.hasGlobalErrorNm =
            true;

        details +=
            wxString::Format(
                _(
                    "\nGlobal offset from reference: "
                    "%.3f NM"
                ),
                globalErrorNm
            );
    } else {
        details += _(
            "\nGlobal offset from reference: "
            "unchecked"
        );
    }

    result.message =
        wxString::Format(
            "%s\n%s",
            result.isCorrect
                ? _("Status: OK")
                : _("Status: check details"),
            details
        );

    return result;
}

}
