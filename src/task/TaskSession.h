#pragma once

#include "task/TaskSolution.h"
#include "task/TaskStep.h"
#include "task/UserSolution.h"
#include "task/SolutionValidator.h"
#include "task/TaskDefinition.h"
#include "task/AcceptedStepResult.h"
#include "navigation/BearingIntersectionCalculator.h"

#include <vector>
#include <map>
#include <optional>
#include <string>

#include <wx/string.h>

namespace task {

enum class StepProgressionPolicy {
    RequireCorrectResult,
    RequireResult
};

class TaskSession {
public:
    void LoadDemoTask();
    void LoadTask(const TaskDefinition& taskDefinition);

    const TaskStep& GetCurrentStep() const;
    const UserSolution& GetUserSolution() const;
    const ValidationResult& GetLastValidation() const;

    bool HasCurrentStep() const;
    bool IsToolAllowed(ToolHint toolHint) const;

    void SetObservedPosition(const Position& position);
    void ClearObservedPosition();

    void SetCourseLineLeg(const Leg& leg);
    void ClearCourseLineLeg();

    /*
     * Validates only the course phase of the current
     * DeadReckoningLeg.
     *
     * The expected course is resolved through TaskSession
     * so courseValueReference uses the accepted calculation
     * answer exactly like final full-leg validation.
     */
    CourseValidationResult ValidateCurrentStepCourse(
        double courseDeg
    ) const;

    // No immediate feedback in Independent Practice, or outside
    // a CourseThenDistance step. Final scoring remains unchanged.
    std::optional<CourseValidationResult> GetCoursePhaseFeedback(
        double courseDeg
    ) const;

    void ClearTask();

    void SetNotes(const wxString& notes);
    const wxString& GetNotes() const;

    ValidationResult ValidateCurrentStep();

    bool CanGoToNextStep() const;
    bool GoToNextStep();

    void SetProgressionPolicy(
        StepProgressionPolicy policy
    );

    StepProgressionPolicy
    GetProgressionPolicy() const;

    size_t GetCurrentStepIndex() const;
    size_t GetStepCount() const;

    const TaskDefinition& GetTaskDefinition() const;
    const GeoBounds& GetChartBounds() const;

    bool HasAcceptedPosition(const std::string& positionId) const;
    const Position* GetAcceptedPosition(const std::string& positionId) const;
    const Position* GetCurrentStepLockedStartPosition() const;
    bool IsLastStep() const;
    bool IsTaskCompleted() const;
    const std::map<std::string, Leg>& GetAcceptedLegs() const;
    const std::map<std::string, Position>& GetAcceptedPositions() const;
    const std::vector<AcceptedStepResult>& GetAcceptedStepResults() const;
    bool CanUndoLastAcceptedStep() const;
    bool UndoLastAcceptedStep();
    void SetCalculationAnswers(
        const std::vector<CalculationAnswer>& answers
    );

    void ClearCalculationAnswers();

    const CalculationAnswer*
    GetAcceptedCalculationAnswer(
        const std::string& stepId,
        const std::string& valueId
    ) const;

    bool GetCurrentStepBoundCourseDeg(
        double& value
    ) const;

    bool GetCurrentStepBoundDistanceNm(
        double& value
    ) const;

    void SetBearingObservation(
        const BearingObservation& observation
    );

    void ClearBearingObservation();

    const TaskPoi*
    GetCurrentStepExpectedPoi() const;

    const std::map<
        std::string,
        BearingObservation
    >& GetAcceptedBearingObservations() const;

    const BearingObservation*
    GetAcceptedBearingObservation(
        const std::string& observationId
    ) const;

    BearingIntersectionResult
    GetCurrentBearingFixIntersection() const;

private:
    bool LoadCurrentStepFromIndex();
    bool AcceptCurrentStepResult();
    void ClearAcceptedPositions();

private:
    TaskSolution m_taskSolution;
    UserSolution m_userSolution;
    wxString m_notes;

    std::vector<TaskStep> m_steps;
    size_t m_currentStepIndex = 0;

    TaskStep m_currentStep;
    ValidationResult m_lastValidation;
    TaskDefinition m_taskDefinition;
    std::map<std::string, Position> m_acceptedPositions;
    bool m_taskCompleted = false;

    StepProgressionPolicy m_progressionPolicy =
        StepProgressionPolicy::RequireCorrectResult;

    std::map<std::string, Leg> m_acceptedLegs;
    std::vector<AcceptedStepResult> m_acceptedStepResults;
    std::map<
        std::string,
        BearingObservation
    > m_acceptedBearingObservations;
};

} // namespace task
