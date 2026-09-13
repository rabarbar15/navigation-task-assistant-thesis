#pragma once

#include "navigation/NavigationTypes.h"
#include "task/SolutionValidator.h"
#include "task/TaskStep.h"
#include "task/UserSolution.h"
#include "task/BearingObservation.h"

#include <string>
#include <wx/datetime.h>

namespace task {

struct AcceptedStepResult {
    std::string stepId;
    wxString stepTitle;
    TaskStepType stepType = TaskStepType::None;

    std::string acceptedPositionId;
    bool hasAcceptedPositionId = false;

    bool hasAcceptedPosition = false;
    Position acceptedPosition;

    std::string acceptedLegId;
    bool hasAcceptedLegId = false;

    bool hasAcceptedCalculationAnswers = false;
    std::vector<CalculationAnswer> acceptedCalculationAnswers;

    bool hasAcceptedLeg = false;
    Leg acceptedLeg;

    ValidationResult validation;

    double localErrorNm = 0.0;
    bool hasLocalErrorNm = false;

    double globalErrorNm = 0.0;
    bool hasGlobalErrorNm = false;

    wxDateTime acceptedAt;

    bool isValid = false;

    BearingObservation acceptedBearingObservation;
    bool hasAcceptedBearingObservation = false;
};

} // namespace task