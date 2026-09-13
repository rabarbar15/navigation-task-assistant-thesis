#include "task/TaskSession.h"

#include "task/TaskStepResolver.h"
#include "navigation/magnetic/MagneticVariationResolver.h"
#include "navigation/course/CourseConversionSolver.h"
#include "task/DemoTaskFactory.h"

#include <cmath>

#include <wx/log.h>
#include <wx/wx.h>

namespace task {

namespace {

std::string WxStringToUtf8(
    const wxString& value
)
{
    const wxCharBuffer utf8 =
        value.utf8_str();

    if (!utf8.data()) {
        return {};
    }

    return std::string(
        utf8.data()
    );
}

void ApplyStepResultLabel(
    Position& acceptedPosition,
    const TaskStep& step
)
{

    acceptedPosition.label.clear();

    if (
        !step.showResultLabel ||
        step.resultLabel.IsEmpty()
    ) {
        return;
    }

    acceptedPosition.label =
        WxStringToUtf8(
            step.resultLabel
        );
}

}

void TaskSession::LoadDemoTask()
{
    LoadTask(DemoTaskFactory::CreateDemoTask());
}

void TaskSession::LoadTask(const TaskDefinition& taskDefinition)
{
    wxLogMessage("TaskSession::LoadTask");

    m_taskDefinition = taskDefinition;

    for (TaskStep& step :
         m_taskDefinition.steps) {

        TaskStepResolver::ResolveStepExpectations(
            step,
            m_taskDefinition.solution
        );
    }

    m_taskSolution = m_taskDefinition.solution;
    m_userSolution.ClearAll();
    m_notes.clear();
    m_lastValidation = ValidationResult{};

    ClearAcceptedPositions();

    m_taskCompleted = false;

    m_steps = m_taskDefinition.steps;

    m_currentStepIndex = 0;
    LoadCurrentStepFromIndex();

    ValidateCurrentStep();
}

bool TaskSession::LoadCurrentStepFromIndex()
{
    if (m_steps.empty()) {
        wxLogWarning("TaskSession::LoadCurrentStepFromIndex: no steps");
        m_currentStep = TaskStep{};
        return false;
    }

    if (m_currentStepIndex >= m_steps.size()) {
        wxLogWarning(
            "TaskSession::LoadCurrentStepFromIndex: invalid index=%lu size=%lu",
            static_cast<unsigned long>(m_currentStepIndex),
            static_cast<unsigned long>(m_steps.size())
        );

        m_currentStepIndex = 0;
    }

    m_currentStep = m_steps[m_currentStepIndex];

    wxLogMessage(
        "TaskSession::LoadCurrentStepFromIndex: index=%lu id=%s title=%s type=%d valid=%d",
        static_cast<unsigned long>(m_currentStepIndex),
        m_currentStep.id.c_str(),
        m_currentStep.title,
        static_cast<int>(m_currentStep.type),
        m_currentStep.isValid
    );

    return m_currentStep.isValid;
}

const TaskStep& TaskSession::GetCurrentStep() const
{
    return m_currentStep;
}

const UserSolution& TaskSession::GetUserSolution() const
{
    return m_userSolution;
}

const ValidationResult& TaskSession::GetLastValidation() const
{
    return m_lastValidation;
}

bool TaskSession::HasCurrentStep() const
{
    return m_currentStep.isValid;
}

bool TaskSession::IsToolAllowed(ToolHint toolHint) const
{
    if (!m_currentStep.isValid) {
        return false;
    }

    return m_currentStep.toolHint == toolHint;
}

void TaskSession::SetObservedPosition(const Position& position)
{
    m_userSolution.SetObservedPosition(position);
    ValidateCurrentStep();
}

void TaskSession::ClearObservedPosition()
{
    m_userSolution.ClearObservedPosition();
    ValidateCurrentStep();
}

void TaskSession::SetCourseLineLeg(const Leg& leg)
{
    m_userSolution.AddOrReplaceLastLeg(leg);
    ValidateCurrentStep();
}

void TaskSession::ClearCourseLineLeg()
{
    m_userSolution.ClearLegs();
    ValidateCurrentStep();
}

std::optional<CourseValidationResult>
TaskSession::GetCoursePhaseFeedback(double courseDeg) const
{
    if (m_progressionPolicy != StepProgressionPolicy::RequireCorrectResult ||
        !m_currentStep.isValid ||
        m_currentStep.type != TaskStepType::DeadReckoningLeg ||
        m_currentStep.courseLineInteractionMode !=
            CourseLineInteractionMode::CourseThenDistance) {
        return std::nullopt;
    }

    return ValidateCurrentStepCourse(courseDeg);
}

CourseValidationResult
TaskSession::ValidateCurrentStepCourse(
    double courseDeg
) const
{
    CourseValidationResult result;

    if (
        !m_currentStep.isValid ||
        m_currentStep.type !=
            TaskStepType::DeadReckoningLeg
    ) {
        result.message =
            _("No active dead-reckoning step");

        return result;
    }

    TaskStep validationStep =
        m_currentStep;

    if (
        m_currentStep.hasCourseValueReference
    ) {
        double boundCourseDeg = 0.0;

        if (
            !GetCurrentStepBoundCourseDeg(
                boundCourseDeg
            )
        ) {
            result.message =
                _(
                    "Required course result is "
                    "not available.\n"
                    "Complete the referenced "
                    "calculation step first."
                );

            return result;
        }

        validationStep.expectedCourseDeg =
            boundCourseDeg;

        validationStep.hasExpectedCourseDeg =
            true;
    }

    return
        SolutionValidator::
            ValidateDeadReckoningCourse(
                courseDeg,
                validationStep
            );
}

void TaskSession::SetBearingObservation(
    const BearingObservation& observation
)
{
    m_userSolution.SetBearingObservation(
        observation
    );

    ValidateCurrentStep();
}

void TaskSession::ClearBearingObservation()
{
    m_userSolution.ClearBearingObservation();

    ValidateCurrentStep();
}

const TaskPoi*
TaskSession::GetCurrentStepExpectedPoi() const
{
    if (!m_currentStep.isValid ||
        !m_currentStep.hasExpectedPoiId) {

        return nullptr;
    }

    for (const TaskPoi& poi :
         m_taskDefinition.pois) {

        if (poi.id ==
                m_currentStep.expectedPoiId &&
            poi.isValid) {

            return &poi;
        }
    }

    return nullptr;
}

ValidationResult TaskSession::ValidateCurrentStep()
{
    if (!m_currentStep.isValid) {
        m_lastValidation = ValidationResult{};
        m_lastValidation.message = _("No active task step");
        return m_lastValidation;
    }

    if (m_currentStep.type == TaskStepType::PositionMarker) {
        m_lastValidation =
            SolutionValidator::ValidatePositionMarker(
                m_userSolution,
                m_currentStep
            );

        return m_lastValidation;
    }

    if (
        m_currentStep.type ==
        TaskStepType::DeadReckoningLeg
    ) {
        TaskStep validationStep =
            m_currentStep;

        wxString bindingDetails;

        if (
            m_currentStep
                .hasCourseValueReference
        ) {
            double boundCourseDeg = 0.0;

            if (
                !GetCurrentStepBoundCourseDeg(
                    boundCourseDeg
                )
            ) {
                m_lastValidation =
                    ValidationResult{};

                m_lastValidation.hasResult =
                    false;

                m_lastValidation.isCorrect =
                    false;

                m_lastValidation.message =
                    _(
                        "Required course result is "
                        "not available.\n"
                        "Complete the referenced "
                        "calculation step first."
                    );

                return m_lastValidation;
            }

            validationStep.expectedCourseDeg =
                boundCourseDeg;

            validationStep.hasExpectedCourseDeg =
                true;

            bindingDetails +=
                wxString::Format(
                    _(
                        "Course source: accepted "
                        "answer %s / %s = %.2f deg"
                    ),
                    wxString::FromUTF8(
                        m_currentStep
                            .courseValueReference
                            .sourceStepId
                            .c_str()
                    ),
                    wxString::FromUTF8(
                        m_currentStep
                            .courseValueReference
                            .valueId
                            .c_str()
                    ),
                    boundCourseDeg
                );
        }

        if (
            m_currentStep
                .hasDistanceValueReference
        ) {
            double boundDistanceNm = 0.0;

            if (
                !GetCurrentStepBoundDistanceNm(
                    boundDistanceNm
                )
            ) {
                m_lastValidation =
                    ValidationResult{};

                m_lastValidation.hasResult =
                    false;

                m_lastValidation.isCorrect =
                    false;

                m_lastValidation.message =
                    _(
                        "Required distance result is "
                        "not available.\n"
                        "Complete the referenced "
                        "calculation step first."
                    );

                return m_lastValidation;
            }

            validationStep.expectedDistanceNm =
                boundDistanceNm;

            validationStep
                .hasExpectedDistanceNm =
                    true;

            if (!bindingDetails.IsEmpty()) {
                bindingDetails += "\n";
            }

            bindingDetails +=
                wxString::Format(
                    _(
                        "Distance source: accepted "
                        "answer %s / %s = %.3f NM"
                    ),
                    wxString::FromUTF8(
                        m_currentStep
                            .distanceValueReference
                            .sourceStepId
                            .c_str()
                    ),
                    wxString::FromUTF8(
                        m_currentStep
                            .distanceValueReference
                            .valueId
                            .c_str()
                    ),
                    boundDistanceNm
                );
        }

        m_lastValidation =
            SolutionValidator::
                ValidateDeadReckoningLeg(
                    m_userSolution,
                    validationStep
                );

        if (
            m_lastValidation.hasResult &&
            !bindingDetails.IsEmpty()
        ) {
            m_lastValidation.message +=
                "\n" + bindingDetails;
        }

        return m_lastValidation;
    }

    if (m_currentStep.type ==
        TaskStepType::BearingLine) {

        m_lastValidation =
            SolutionValidator::ValidateBearingLine(
                m_userSolution,
                m_currentStep,
                GetCurrentStepExpectedPoi()
            );

        return m_lastValidation;
    }

    if (m_currentStep.type ==
        TaskStepType::BearingFix) {

        const BearingIntersectionResult
            intersection =
                GetCurrentBearingFixIntersection();

        m_lastValidation =
            SolutionValidator::
                ValidateBearingFix(
                    m_userSolution,
                    m_currentStep,
                    intersection
                );

        return m_lastValidation;
    }

    if (m_currentStep.type == TaskStepType::CalculationForm) {

        TaskStep validationStep =
            m_currentStep;

        for (
            CalculationExpectedValue& expectedValue :
            validationStep.expectedValues
        ) {
            if (expectedValue.UsesCourseConversion()) {
                if (
                    expectedValue.courseConversionOutput ==
                    CourseConversionOutput::None
                ) {
                    m_lastValidation =
                        ValidationResult{};

                    m_lastValidation.message =
                        _(
                            "Course conversion output is "
                            "not configured."
                        );

                    return m_lastValidation;
                }

                const bool reverseConversion =
                    expectedValue.courseConversionInput ==
                    CourseConversionInput::
                        CourseThroughWater;

                if (reverseConversion) {
                    if (
                        !std::isfinite(
                            expectedValue
                                .courseConversionCourseThroughWaterDeg
                        ) ||
                        expectedValue
                            .courseConversionCourseThroughWaterDeg < 0.0 ||
                        expectedValue
                            .courseConversionCourseThroughWaterDeg >= 360.0
                    ) {
                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Course-through-water input "
                                "is invalid."
                            );

                        return m_lastValidation;
                    }
                }
                else {
                    if (
                        !std::isfinite(
                            expectedValue
                                .courseConversionCompassCourseDeg
                        ) ||
                        expectedValue
                            .courseConversionCompassCourseDeg < 0.0 ||
                        expectedValue
                            .courseConversionCompassCourseDeg >= 360.0
                    ) {
                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Compass-course input is invalid."
                            );

                        return m_lastValidation;
                    }
                }

                const bool needsPositionAndYear =
                    reverseConversion ||
                    expectedValue.courseConversionOutput ==
                        CourseConversionOutput::TrueCourse ||
                    expectedValue.courseConversionOutput ==
                        CourseConversionOutput::
                            CourseThroughWater;

                const bool needsWind =
                    reverseConversion ||
                    expectedValue.courseConversionOutput ==
                        CourseConversionOutput::
                            CourseThroughWater;

                const GeoPoint* positionPoint =
                    nullptr;

                if (needsPositionAndYear) {
                    if (
                        expectedValue
                            .courseConversionPositionId
                            .empty() ||
                        !std::isfinite(
                            expectedValue
                                .courseConversionYear
                        ) ||
                        expectedValue
                            .courseConversionYear < 1900.0 ||
                        expectedValue
                            .courseConversionYear > 2100.0
                    ) {
                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Course conversion position "
                                "or year is incomplete."
                            );

                        return m_lastValidation;
                    }

                    const Position* acceptedPosition =
                        GetAcceptedPosition(
                            expectedValue
                                .courseConversionPositionId
                        );

                    if (
                        acceptedPosition &&
                        acceptedPosition->isValid
                    ) {
                        positionPoint =
                            &acceptedPosition->point;
                    }

                    if (!positionPoint) {
                        const SolutionPosition*
                            referencePosition =
                                m_taskSolution
                                    .FindPositionById(
                                        expectedValue
                                            .courseConversionPositionId
                                    );

                        if (
                            referencePosition &&
                            referencePosition->isValid
                        ) {
                            positionPoint =
                                &referencePosition->point;
                        }
                    }

                    if (!positionPoint) {
                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Course conversion position is "
                                "not available."
                            );

                        return m_lastValidation;
                    }
                }

                if (needsWind) {
                    if (
                        !std::isfinite(
                            expectedValue
                                .courseConversionWindFromDeg
                        ) ||
                        expectedValue
                            .courseConversionWindFromDeg < 0.0 ||
                        expectedValue
                            .courseConversionWindFromDeg >= 360.0
                    ) {
                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Course conversion wind "
                                "direction is invalid."
                            );

                        return m_lastValidation;
                    }
                }

                course::CourseConversionResult
                    conversion;

                if (reverseConversion) {

                    conversion =
                        course::
                            CourseConversionSolver::
                                FromCourseThroughWater(
                                    m_taskDefinition.navigation,
                                    expectedValue
                                        .courseConversionCourseThroughWaterDeg,
                                    *positionPoint,
                                    expectedValue
                                        .courseConversionYear,
                                    expectedValue
                                        .courseConversionWindFromDeg
                                );
                }
                else {
                    switch (
                        expectedValue.courseConversionOutput
                    ) {
                        case CourseConversionOutput::
                            CompassCourse:

                            conversion.compassCourseDeg =
                                expectedValue
                                    .courseConversionCompassCourseDeg;

                            break;

                        case CourseConversionOutput::
                            MagneticCourse:

                            conversion =
                                course::
                                    CourseConversionSolver::
                                        FromCompassCourseToMagnetic(
                                            m_taskDefinition.navigation,
                                            expectedValue
                                                .courseConversionCompassCourseDeg
                                        );

                            break;

                        case CourseConversionOutput::
                            TrueCourse:

                            conversion =
                                course::
                                    CourseConversionSolver::
                                        FromCompassCourse(
                                            m_taskDefinition.navigation,
                                            expectedValue
                                                .courseConversionCompassCourseDeg,
                                            *positionPoint,
                                            expectedValue
                                                .courseConversionYear
                                        );

                            break;

                        case CourseConversionOutput::
                            CourseThroughWater:

                            conversion =
                                course::
                                    CourseConversionSolver::
                                        FromCompassCourseWithWind(
                                            m_taskDefinition.navigation,
                                            expectedValue
                                                .courseConversionCompassCourseDeg,
                                            *positionPoint,
                                            expectedValue
                                                .courseConversionYear,
                                            expectedValue
                                                .courseConversionWindFromDeg
                                        );

                            break;

                        case CourseConversionOutput::None:
                        default:

                            m_lastValidation =
                                ValidationResult{};

                            m_lastValidation.message =
                                _(
                                    "Course conversion output is "
                                    "not configured."
                                );

                            return m_lastValidation;
                    }
                }

                if (!conversion.IsValid()) {
                    m_lastValidation =
                        ValidationResult{};

                    m_lastValidation.message =
                        _(
                            "Course conversion could not "
                            "be resolved."
                        );

                    return m_lastValidation;
                }

                switch (
                    expectedValue.courseConversionOutput
                ) {
                    case CourseConversionOutput::
                        CompassCourse:

                        expectedValue.value =
                            conversion.compassCourseDeg;

                        break;

                    case CourseConversionOutput::
                        MagneticCourse:

                        expectedValue.value =
                            conversion.magneticCourseDeg;

                        break;

                    case CourseConversionOutput::
                        TrueCourse:

                        expectedValue.value =
                            conversion.trueCourseDeg;

                        break;

                    case CourseConversionOutput::
                        CourseThroughWater:

                        expectedValue.value =
                            conversion.courseThroughWaterDeg;

                        break;

                    case CourseConversionOutput::None:
                    default:

                        m_lastValidation =
                            ValidationResult{};

                        m_lastValidation.message =
                            _(
                                "Course conversion output is "
                                "not configured."
                            );

                        return m_lastValidation;
                }

                expectedValue.valueType =
                    CalculationValueType::CourseBearing;

                expectedValue.unit =
                    "deg";

                continue;
            }

            if (!expectedValue.UsesMagneticVariation()) {
                continue;
            }

            if (
                expectedValue
                    .magneticVariationPositionId
                    .empty() ||
                !std::isfinite(
                    expectedValue.magneticVariationYear
                )
            ) {
                m_lastValidation =
                    ValidationResult{};

                m_lastValidation.message =
                    _(
                        "Magnetic variation source is "
                        "incomplete."
                    );

                return m_lastValidation;
            }

            const GeoPoint* positionPoint =
                nullptr;

            const Position* acceptedPosition =
                GetAcceptedPosition(
                    expectedValue
                        .magneticVariationPositionId
                );

            if (
                acceptedPosition &&
                acceptedPosition->isValid
            ) {
                positionPoint =
                    &acceptedPosition->point;
            }

            if (!positionPoint) {
                const SolutionPosition*
                    referencePosition =
                        m_taskSolution
                            .FindPositionById(
                                expectedValue
                                    .magneticVariationPositionId
                            );

                if (
                    referencePosition &&
                    referencePosition->isValid
                ) {
                    positionPoint =
                        &referencePosition->point;
                }
            }

            if (!positionPoint) {
                m_lastValidation =
                    ValidationResult{};

                m_lastValidation.message =
                    _(
                        "Magnetic variation position is "
                        "not available."
                    );

                return m_lastValidation;
            }

            const magnetic::
                MagneticVariationResolution resolution =
                    magnetic::
                        MagneticVariationResolver::
                            Resolve(
                                m_taskDefinition
                                    .navigation
                                    .magneticVariationList,
                                *positionPoint,
                                expectedValue
                                    .magneticVariationYear
                            );

            if (
                !resolution.found ||
                !std::isfinite(
                    resolution.variationDeg
                )
            ) {
                m_lastValidation =
                    ValidationResult{};

                m_lastValidation.message =
                    _(
                        "No magnetic variation area "
                        "covers the configured position."
                    );

                return m_lastValidation;
            }

            expectedValue.value =
                resolution.variationDeg;

            expectedValue.valueType =
                CalculationValueType::
                    AngularCorrection;

            expectedValue.unit =
                "deg";
        }

        m_lastValidation =
            SolutionValidator::ValidateCalculationForm(
                validationStep,
                m_userSolution
            );

        return m_lastValidation;
    }

    m_lastValidation = ValidationResult{};
    m_lastValidation.message = _("No validation for current step");

    return m_lastValidation;
}

bool TaskSession::CanGoToNextStep() const
{
    if (m_taskCompleted) {
        return false;
    }

    if (m_steps.empty()) {
        return false;
    }

    if (!m_lastValidation.hasResult) {
        return false;
    }

    switch (m_progressionPolicy) {
        case StepProgressionPolicy::RequireResult:
            return true;

        case StepProgressionPolicy::RequireCorrectResult:
        default:
            return m_lastValidation.isCorrect;
    }
}

void TaskSession::SetProgressionPolicy(
    StepProgressionPolicy policy
)
{
    m_progressionPolicy = policy;
}

StepProgressionPolicy
TaskSession::GetProgressionPolicy() const
{
    return m_progressionPolicy;
}

bool TaskSession::GoToNextStep()
{
    if (!CanGoToNextStep()) {
        wxLogMessage(
            "TaskSession::GoToNextStep: progression policy does not allow advancing"
        );
        return false;
    }

    if (m_steps.empty()) {
        wxLogWarning("TaskSession::GoToNextStep: no steps");
        return false;
    }

    if (!AcceptCurrentStepResult()) {
        wxLogWarning(
            "TaskSession::GoToNextStep: failed to accept current step result"
        );
        return false;
    }

    if (IsLastStep()) {
        m_taskCompleted = true;

        wxLogMessage("TaskSession::GoToNextStep: task completed");

        return true;
    }

    ++m_currentStepIndex;

    m_userSolution.ClearAll();

    const bool loaded =
    LoadCurrentStepFromIndex();

    ValidateCurrentStep();

    return loaded;
}

void TaskSession::ClearTask()
{
    m_taskDefinition = TaskDefinition{};
    m_taskSolution = TaskSolution{};
    m_userSolution.ClearAll();
    m_notes.clear();

    ClearAcceptedPositions();

    m_steps.clear();
    m_currentStepIndex = 0;
    m_currentStep = TaskStep{};

    m_lastValidation = ValidationResult{};
    m_lastValidation.message = _("No task loaded");

    m_taskCompleted = false;

    m_acceptedBearingObservations.clear();
}

void TaskSession::SetNotes(
    const wxString& notes
)
{
    m_notes = notes;
}

const wxString& TaskSession::GetNotes() const
{
    return m_notes;
}

const TaskDefinition& TaskSession::GetTaskDefinition() const
{
    return m_taskDefinition;
}

const GeoBounds& TaskSession::GetChartBounds() const
{
    return m_taskDefinition.chartBounds;
}

size_t TaskSession::GetCurrentStepIndex() const
{
    return m_currentStepIndex;
}

size_t TaskSession::GetStepCount() const
{
    return m_steps.size();
}

void TaskSession::ClearAcceptedPositions()
{
    m_acceptedPositions.clear();
    m_acceptedLegs.clear();
    m_acceptedBearingObservations.clear();
    m_acceptedStepResults.clear();
}

const std::map<std::string, Leg>& TaskSession::GetAcceptedLegs() const
{
    return m_acceptedLegs;
}

const std::vector<AcceptedStepResult>& TaskSession::GetAcceptedStepResults() const
{
    return m_acceptedStepResults;
}

bool TaskSession::HasAcceptedPosition(const std::string& positionId) const
{
    return m_acceptedPositions.find(positionId) != m_acceptedPositions.end();
}

const Position* TaskSession::GetAcceptedPosition(const std::string& positionId) const
{
    auto it = m_acceptedPositions.find(positionId);

    if (it == m_acceptedPositions.end()) {
        return nullptr;
    }

    return &it->second;
}

bool TaskSession::AcceptCurrentStepResult()
{
    ValidateCurrentStep();

    if (!m_lastValidation.hasResult) {
        return false;
    }

    if (
        m_progressionPolicy ==
            StepProgressionPolicy::RequireCorrectResult &&
        !m_lastValidation.isCorrect
    ) {
        return false;
    }

    for (
        const AcceptedStepResult& previousResult :
        m_acceptedStepResults
    ) {
        if (
            !m_currentStep.id.empty() &&
            previousResult.stepId ==
                m_currentStep.id
        ) {
            wxLogWarning(
                "TaskSession::AcceptCurrentStepResult: "
                "duplicate accepted step output, "
                "step=%s",
                m_currentStep.id.c_str()
            );

            return false;
        }
    }

    if (
        m_currentStep.hasExpectedPositionId &&
        !m_currentStep.expectedPositionId.empty() &&
        m_acceptedPositions.find(
            m_currentStep.expectedPositionId
        ) != m_acceptedPositions.end()
    ) {
        wxLogWarning(
            "TaskSession::AcceptCurrentStepResult: "
            "accepted position ID already exists: %s",
            m_currentStep
                .expectedPositionId
                .c_str()
        );

        return false;
    }

    if (
        m_currentStep.hasExpectedLegId &&
        !m_currentStep.expectedLegId.empty() &&
        m_acceptedLegs.find(
            m_currentStep.expectedLegId
        ) != m_acceptedLegs.end()
    ) {
        wxLogWarning(
            "TaskSession::AcceptCurrentStepResult: "
            "accepted leg ID already exists: %s",
            m_currentStep
                .expectedLegId
                .c_str()
        );

        return false;
    }

    if (
        m_currentStep
            .hasExpectedObservationId &&
        !m_currentStep
             .expectedObservationId
             .empty() &&
        m_acceptedBearingObservations.find(
            m_currentStep
                .expectedObservationId
        ) !=
        m_acceptedBearingObservations.end()
    ) {
        wxLogWarning(
            "TaskSession::AcceptCurrentStepResult: "
            "accepted observation ID already "
            "exists: %s",
            m_currentStep
                .expectedObservationId
                .c_str()
        );

        return false;
    }

    AcceptedStepResult acceptedResult;
    acceptedResult.stepId = m_currentStep.id;
    acceptedResult.stepTitle = m_currentStep.title;
    acceptedResult.stepType = m_currentStep.type;
    acceptedResult.validation = m_lastValidation;
    acceptedResult.acceptedAt = wxDateTime::Now();
    acceptedResult.isValid = true;

    acceptedResult.localErrorNm = m_lastValidation.localErrorNm;
    acceptedResult.hasLocalErrorNm = m_lastValidation.hasLocalErrorNm;
    acceptedResult.globalErrorNm = m_lastValidation.globalErrorNm;
    acceptedResult.hasGlobalErrorNm = m_lastValidation.hasGlobalErrorNm;

    if (m_currentStep.type ==
        TaskStepType::PositionMarker) {

        if (!m_userSolution.hasObservedPosition ||
            !m_userSolution.observedPosition.isValid) {

            return false;
        }

        Position acceptedPosition =
            m_userSolution.observedPosition;

        ApplyStepResultLabel(
            acceptedPosition,
            m_currentStep
        );

        if (m_currentStep.hasExpectedPositionId) {

            m_acceptedPositions[
                m_currentStep.expectedPositionId
            ] = acceptedPosition;

            acceptedResult.acceptedPositionId =
                m_currentStep.expectedPositionId;

            acceptedResult.hasAcceptedPositionId =
                true;
        }

        acceptedResult.acceptedPosition =
            acceptedPosition;

        acceptedResult.hasAcceptedPosition =
            true;
    }
    else if (m_currentStep.type ==
            TaskStepType::DeadReckoningLeg) {

        const Leg* leg =
            m_userSolution.GetLastLeg();

        if (!leg || !leg->isValid) {
            return false;
        }

        Leg acceptedLeg = *leg;

        ApplyStepResultLabel(
            acceptedLeg.end,
            m_currentStep
        );

        if (m_currentStep.hasExpectedPositionId) {
        }

        if (m_currentStep.hasExpectedLegId) {
            m_acceptedLegs[
                m_currentStep.expectedLegId
            ] = acceptedLeg;

            acceptedResult.acceptedLegId =
                m_currentStep.expectedLegId;

            acceptedResult.hasAcceptedLegId =
                true;
        }

        acceptedResult.acceptedLeg =
            acceptedLeg;

        acceptedResult.hasAcceptedLeg =
            true;

        if (m_currentStep.hasExpectedPositionId) {
            m_acceptedPositions[
                m_currentStep.expectedPositionId
            ] = acceptedLeg.end;

            acceptedResult.acceptedPositionId =
                m_currentStep.expectedPositionId;

            acceptedResult.hasAcceptedPositionId =
                true;

            acceptedResult.acceptedPosition =
                acceptedLeg.end;

            acceptedResult.hasAcceptedPosition =
                true;
        }
    }
    else if (
        m_currentStep.type ==
        TaskStepType::BearingLine
    ) {
        if (!m_userSolution
                .hasBearingObservation ||
            !m_userSolution
                .bearingObservation
                .isValid) {

            return false;
        }

        if (!m_currentStep
                .hasExpectedObservationId ||
            m_currentStep
                .expectedObservationId
                .empty()) {

            return false;
        }

        BearingObservation acceptedObservation =
            m_userSolution.bearingObservation;

        acceptedObservation.id =
            m_currentStep
                .expectedObservationId;

        acceptedObservation.isValid =
            true;

        m_acceptedBearingObservations[
            acceptedObservation.id
        ] = acceptedObservation;

        acceptedResult
            .acceptedBearingObservation =
                acceptedObservation;

        acceptedResult
            .hasAcceptedBearingObservation =
                true;
    }
    else if (
        m_currentStep.type ==
        TaskStepType::BearingFix
    ) {
        if (!m_userSolution
                .hasObservedPosition ||
            !m_userSolution
                .observedPosition
                .isValid) {

            return false;
        }

        if (!m_currentStep
                .hasExpectedPositionId ||
            m_currentStep
                .expectedPositionId
                .empty()) {

            return false;
        }

        Position acceptedPosition =
            m_userSolution
                .observedPosition;

        ApplyStepResultLabel(
            acceptedPosition,
            m_currentStep
        );

        m_acceptedPositions[
            m_currentStep
                .expectedPositionId
        ] = acceptedPosition;

        acceptedResult.acceptedPositionId =
            m_currentStep
                .expectedPositionId;

        acceptedResult.hasAcceptedPositionId =
            true;

        acceptedResult.acceptedPosition =
            acceptedPosition;

        acceptedResult.hasAcceptedPosition =
            true;
    }
    else if (m_currentStep.type == TaskStepType::CalculationForm) {
        if (!m_userSolution.hasCalculationAnswers) {
            return false;
        }

        acceptedResult.acceptedCalculationAnswers =
            m_userSolution.calculationAnswers;
        acceptedResult.hasAcceptedCalculationAnswers = true;
    }
    else {
        return false;
    }

    m_acceptedStepResults.push_back(acceptedResult);

    wxLogMessage(
        "TaskSession::AcceptCurrentStepResult: accepted step=%s type=%d history=%lu calcAnswers=%zu",
        acceptedResult.stepId.c_str(),
        static_cast<int>(acceptedResult.stepType),
        static_cast<unsigned long>(m_acceptedStepResults.size()),
        acceptedResult.acceptedCalculationAnswers.size()
    );

    return true;
}

const Position* TaskSession::GetCurrentStepLockedStartPosition() const
{
    if (!m_currentStep.isValid ||
        !m_currentStep.hasLockedStartPositionId) {
        return nullptr;
    }

    return GetAcceptedPosition(m_currentStep.lockedStartPositionId);
}

bool TaskSession::IsLastStep() const
{
    if (m_steps.empty()) {
        return false;
    }

    return m_currentStepIndex + 1 >= m_steps.size();
}

bool TaskSession::IsTaskCompleted() const
{
    return m_taskCompleted;
}

bool TaskSession::UndoLastAcceptedStep()
{
    if (m_acceptedStepResults.empty()) {
        wxLogMessage("TaskSession::UndoLastAcceptedStep: no accepted steps");
        return false;
    }

    const AcceptedStepResult lastResult =
        m_acceptedStepResults.back();

    wxLogMessage(
        "TaskSession::UndoLastAcceptedStep: undo step=%s",
        lastResult.stepId.c_str()
    );

    if (lastResult.hasAcceptedLegId) {
        m_acceptedLegs.erase(lastResult.acceptedLegId);

        wxLogMessage(
            "TaskSession::UndoLastAcceptedStep: removed accepted leg %s",
            lastResult.acceptedLegId.c_str()
        );
    }

    if (lastResult.hasAcceptedPositionId) {
        m_acceptedPositions.erase(lastResult.acceptedPositionId);

        wxLogMessage(
            "TaskSession::UndoLastAcceptedStep: removed accepted position %s",
            lastResult.acceptedPositionId.c_str()
        );
    }

    if (lastResult
            .hasAcceptedBearingObservation &&
        !lastResult
            .acceptedBearingObservation
            .id
            .empty()) {

        m_acceptedBearingObservations.erase(
            lastResult
                .acceptedBearingObservation
                .id
        );

        wxLogMessage(
            "TaskSession::UndoLastAcceptedStep: "
            "removed accepted observation %s",
            lastResult
                .acceptedBearingObservation
                .id
                .c_str()
        );
    }

    m_acceptedStepResults.pop_back();

    m_taskCompleted = false;

    bool foundStep = false;

    for (size_t i = 0; i < m_steps.size(); ++i) {
        if (m_steps[i].id == lastResult.stepId) {
            m_currentStepIndex = i;
            foundStep = true;
            break;
        }
    }

    if (!foundStep) {
        wxLogWarning(
            "TaskSession::UndoLastAcceptedStep: could not find step id=%s",
            lastResult.stepId.c_str()
        );

        if (!m_steps.empty()) {
            m_currentStepIndex = 0;
        }
    }

    LoadCurrentStepFromIndex();

    m_userSolution.ClearAll();

    if (
        lastResult
            .hasAcceptedCalculationAnswers
    ) {
        m_userSolution.SetCalculationAnswers(
            lastResult
                .acceptedCalculationAnswers
        );
    }

    m_lastValidation = ValidationResult{};
    ValidateCurrentStep();

    wxLogMessage(
        "TaskSession::UndoLastAcceptedStep: accepted history count=%lu",
        static_cast<unsigned long>(m_acceptedStepResults.size())
    );

    return true;
}

bool TaskSession::CanUndoLastAcceptedStep() const
{
    return !m_acceptedStepResults.empty();
}

void TaskSession::SetCalculationAnswers(
    const std::vector<CalculationAnswer>& answers
)
{
    m_userSolution.SetCalculationAnswers(answers);
    ValidateCurrentStep();
}

void TaskSession::ClearCalculationAnswers()
{
    m_userSolution.ClearCalculationAnswers();
    ValidateCurrentStep();
}

const CalculationAnswer*
TaskSession::GetAcceptedCalculationAnswer(
    const std::string& stepId,
    const std::string& valueId
) const
{
    if (stepId.empty() || valueId.empty()) {
        return nullptr;
    }

    for (const AcceptedStepResult& result :
         m_acceptedStepResults) {

        if (
            result.stepId != stepId ||
            !result.hasAcceptedCalculationAnswers
        ) {
            continue;
        }

        for (const CalculationAnswer& answer :
             result.acceptedCalculationAnswers) {

            if (
                answer.id == valueId &&
                answer.isValid &&
                std::isfinite(answer.value)
            ) {
                return &answer;
            }
        }
    }

    return nullptr;
}

bool TaskSession::GetCurrentStepBoundCourseDeg(
    double& value
) const
{
    if (
        !m_currentStep.isValid ||
        !m_currentStep.hasCourseValueReference ||
        !m_currentStep.courseValueReference.IsValid()
    ) {
        return false;
    }

    const CalculationAnswer* answer =
        GetAcceptedCalculationAnswer(
            m_currentStep
                .courseValueReference
                .sourceStepId,
            m_currentStep
                .courseValueReference
                .valueId
        );

    if (!answer) {
        return false;
    }

    wxString unit = answer->unit;

    unit.Trim(true);
    unit.Trim(false);
    unit.MakeLower();

    const bool isCourseUnit =
        unit == "deg" ||
        unit == "degree" ||
        unit == "degrees" ||
        unit == wxString::FromUTF8("°");

    if (
        !isCourseUnit ||
        answer->value < 0.0 ||
        answer->value >= 360.0
    ) {
        return false;
    }

    value = answer->value;
    return true;
}

bool TaskSession::GetCurrentStepBoundDistanceNm(
    double& value
) const
{
    if (
        !m_currentStep.isValid ||
        !m_currentStep.hasDistanceValueReference ||
        !m_currentStep.distanceValueReference.IsValid()
    ) {
        return false;
    }

    const CalculationAnswer* answer =
        GetAcceptedCalculationAnswer(
            m_currentStep
                .distanceValueReference
                .sourceStepId,
            m_currentStep
                .distanceValueReference
                .valueId
        );

    if (!answer) {
        return false;
    }

    wxString unit = answer->unit;

    unit.Trim(true);
    unit.Trim(false);
    unit.MakeLower();

    const bool isDistanceUnit =
        unit == "nm" ||
        unit == "nmi" ||
        unit == "mm" ||
        unit == "nautical mile" ||
        unit == "nautical miles";

    if (
        !isDistanceUnit ||
        answer->value <= 0.0
    ) {
        return false;
    }

    value = answer->value;
    return true;
}

wxString BuildDeadReckoningPointLabel(
    const TaskStep& step,
    const TaskSolution& solution,
    const Leg& leg
)
{
    wxString label = "PZ";

    if (step.hasExpectedPositionId) {
        const SolutionPosition* expectedPosition =
            solution.FindPositionById(step.expectedPositionId);

        if (expectedPosition && !expectedPosition->label.IsEmpty()) {
            label = expectedPosition->label;
        }
    }

    label += wxString::Format(
        "\ns = %.1f NM",
        leg.distanceNm
    );

    return label;
}

const std::map<std::string, Position>&
TaskSession::GetAcceptedPositions() const
{
    return m_acceptedPositions;
}

const std::map<
    std::string,
    BearingObservation
>&
TaskSession::GetAcceptedBearingObservations()
    const
{
    return m_acceptedBearingObservations;
}

const BearingObservation*
TaskSession::GetAcceptedBearingObservation(
    const std::string& observationId
) const
{
    const auto iterator =
        m_acceptedBearingObservations.find(
            observationId
        );

    if (iterator ==
        m_acceptedBearingObservations.end()) {

        return nullptr;
    }

    return &iterator->second;
}

BearingIntersectionResult
TaskSession::GetCurrentBearingFixIntersection()
    const
{
    BearingIntersectionResult result;

    if (!m_currentStep.isValid ||
        m_currentStep.type !=
            TaskStepType::BearingFix) {

        return result;
    }

    if (m_currentStep
            .sourceObservationIds
            .size() != 2) {

        return result;
    }

    const BearingObservation* first =
        GetAcceptedBearingObservation(
            m_currentStep
                .sourceObservationIds[0]
        );

    const BearingObservation* second =
        GetAcceptedBearingObservation(
            m_currentStep
                .sourceObservationIds[1]
        );

    if (!first || !second) {
        return result;
    }

    return
        BearingIntersectionCalculator::
            Calculate(
                *first,
                *second
            );
}

}
