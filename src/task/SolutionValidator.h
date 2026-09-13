#pragma once

#include "navigation/GeoPoint.h"
#include "task/UserSolution.h"
#include "task/TaskStep.h"
#include "task/TaskPoi.h"
#include "navigation/BearingIntersectionCalculator.h"
#include <wx/string.h>

namespace task {

struct ValidationResult {
    bool hasResult = false;
    bool isCorrect = false;

    double errorNm = 0.0;
    double toleranceNm = 0.2;

    double localErrorNm = 0.0;
    bool hasLocalErrorNm = false;

    double globalErrorNm = 0.0;
    bool hasGlobalErrorNm = false;

    wxString message;
};

/*
 * Result of validating only the direction/course phase
 * of a dead-reckoning course line.
 *
 * Kept separate from ValidationResult because the error
 * and tolerance are angular values, not nautical miles.
 */
struct CourseValidationResult {
    bool hasResult = false;
    bool isCorrect = false;

    double errorDeg = 0.0;
    double toleranceDeg = 0.0;

    wxString message;
};


class SolutionValidator {
public:
    static ValidationResult ValidateLastLegEnd(
        const UserSolution& solution,
        const GeoPoint& expectedEnd,
        double toleranceNm
    );

    static CourseValidationResult
    ValidateDeadReckoningCourse(
        double courseDeg,
        const TaskStep& step
    );

    static ValidationResult ValidateDeadReckoningLeg(
        const UserSolution& solution,
        const TaskStep& step
    );
    static ValidationResult ValidatePositionMarker(
        const UserSolution& solution,
        const TaskStep& step
    );
    static ValidationResult ValidateCalculationForm(
        const TaskStep& step,
        const UserSolution& userSolution
    );
    static ValidationResult ValidateBearingLine(
        const UserSolution& solution,
        const TaskStep& step,
        const TaskPoi* expectedPoi
    );
    static ValidationResult ValidateBearingFix(
        const UserSolution& solution,
        const TaskStep& step,
        const BearingIntersectionResult& intersection
    );
};

} // namespace task