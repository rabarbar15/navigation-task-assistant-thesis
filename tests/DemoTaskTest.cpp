#include "task/DemoTaskFactory.h"
#include "task/JsonTaskLoader.h"
#include "task/JsonTaskSerializer.h"
#include "task/TaskSession.h"
#include "taskcreator/TaskDraftValidator.h"
#include "navigation/NavigationEngine.h"

#include <wx/init.h>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void Require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

task::Position PositionAt(const task::GeoPoint& point)
{
    return {task::PositionType::ObservedPosition, point, "Student position"};
}

void CheckStudentAnswerBinding(const task::TaskDefinition& definition)
{
    for (const auto policy : {task::StepProgressionPolicy::RequireCorrectResult,
                              task::StepProgressionPolicy::RequireResult}) {
        task::TaskSession session;
        session.SetProgressionPolicy(policy);
        session.LoadTask(definition);
        session.SetObservedPosition(PositionAt(session.GetCurrentStep().resolvedExpectedEnd));
        Require(session.GoToNextStep(), "Cannot start calculation step");
        std::vector<task::CalculationAnswer> answers;
        for (const auto& expected : session.GetCurrentStep().expectedValues) {
            task::CalculationAnswer answer;
            answer.id = expected.id;
            answer.label = expected.label;
            answer.unit = expected.unit;
            answer.value = expected.value + 5.0;
            answer.isValid = true;
            answers.push_back(answer);
        }
        session.SetCalculationAnswers(answers);
        Require(!session.ValidateCurrentStep().isCorrect, "Incorrect calculation was marked correct");
        if (policy == task::StepProgressionPolicy::RequireCorrectResult) {
            Require(!session.GoToNextStep(), "Guided mode accepted an incorrect calculation");
        } else {
            Require(session.GoToNextStep(), "Independent mode rejected a complete calculation");
            double course = 0, distance = 0;
            Require(session.GetCurrentStepBoundCourseDeg(course) &&
                    session.GetCurrentStepBoundDistanceNm(distance), "Missing student answers");
            Require(course == answers[0].value && distance == answers[1].value,
                    "The leg used reference values instead of the student's answers");
        }
    }
}

void CheckCoursePhaseFeedback(task::TaskDefinition definition,
                              task::CourseLineInteractionMode mode)
{

    definition.steps.resize(3);
    definition.steps.back().courseLineInteractionMode = mode;
    for (const auto policy : {task::StepProgressionPolicy::RequireCorrectResult,
                              task::StepProgressionPolicy::RequireResult}) {
        task::TaskSession session;
        session.SetProgressionPolicy(policy);
        session.LoadTask(definition);
        Require(!session.GetCoursePhaseFeedback(0), "Position step exposed course feedback");
        session.SetObservedPosition(PositionAt(session.GetCurrentStep().resolvedExpectedEnd));
        Require(session.GoToNextStep(), "Cannot start calculation step");
        std::vector<task::CalculationAnswer> answers;
        for (const auto& expected : session.GetCurrentStep().expectedValues) {
            task::CalculationAnswer answer;
            answer.id = expected.id;
            answer.label = expected.label;
            answer.unit = expected.unit;
            answer.value = expected.value;
            answer.isValid = true;
            answers.push_back(answer);
        }
        session.SetCalculationAnswers(answers);
        Require(session.GoToNextStep(), "Cannot start course step");

        double course = 0, distance = 0;
        Require(session.GetCurrentStepBoundCourseDeg(course) &&
                session.GetCurrentStepBoundDistanceNm(distance), "Missing calculation results");
        const double wrongCourse = course + 20.23;
        const auto feedback = session.GetCoursePhaseFeedback(wrongCourse);
        const auto correctFeedback = session.GetCoursePhaseFeedback(course);
        const bool immediateFeedback =
            policy == task::StepProgressionPolicy::RequireCorrectResult &&
            mode == task::CourseLineInteractionMode::CourseThenDistance;
        if (immediateFeedback) {
            Require(feedback && feedback->hasResult && !feedback->isCorrect,
                    "Guided mode must reject the incorrect direction before distance selection");
            Require(correctFeedback && correctFeedback->isCorrect,
                    "Guided mode rejected the correct direction");
        } else {
            Require(!feedback && !correctFeedback,
                    "Unexpected intermediate course feedback");
        }

        const auto* start = session.GetCurrentStepLockedStartPosition();
        Require(start != nullptr, "Missing accepted start");
        const auto correctEnd = task::NavigationEngine::ProjectRhumbPosition(start->point, course, distance);
        session.SetCourseLineLeg({*start, PositionAt(correctEnd), course, distance, "First attempt"});
        Require(session.CanGoToNextStep(), "Correct first attempt cannot be accepted");
        session.ClearCourseLineLeg();
        Require(!session.CanGoToNextStep() && !session.GetLastValidation().hasResult,
                "Restarting the leg retained the previous attempt's result");
        const auto retryFeedback = session.GetCoursePhaseFeedback(course);
        Require(immediateFeedback
                    ? retryFeedback && retryFeedback->isCorrect
                    : !retryFeedback,
                "Restarting the leg changed feedback for the same course");
        const auto end = task::NavigationEngine::ProjectRhumbPosition(start->point, wrongCourse, distance);
        session.SetCourseLineLeg({*start, PositionAt(end), wrongCourse, distance, "Incorrect course"});
        if (policy == task::StepProgressionPolicy::RequireCorrectResult) {
            Require(!session.GoToNextStep(), "Guided mode accepted an incorrect leg");
        } else {
            Require(session.GoToNextStep() && session.IsTaskCompleted(),
                    "Independent mode prevented completing the task with an incorrect course");
            const auto& result = session.GetAcceptedStepResults().back();
            Require(result.validation.hasResult && !result.validation.isCorrect,
                    "Final summary lost the course error");
            Require(result.hasAcceptedLeg && result.acceptedLeg.courseDeg == wrongCourse,
                    "Independent mode changed the student's drawn course");
        }
    }
}

void CompleteDemo(const task::TaskDefinition& definition,
                  task::StepProgressionPolicy policy)
{
    task::TaskSession session;
    session.SetProgressionPolicy(policy);
    session.LoadTask(definition);
    for (std::size_t i = 0; i < definition.steps.size(); ++i) {
        const auto step = session.GetCurrentStep();
        Require(session.GetCurrentStepIndex() == i, "Unexpected step order");
        switch (step.type) {
        case task::TaskStepType::PositionMarker:
            session.SetObservedPosition(PositionAt(step.resolvedExpectedEnd));
            break;
        case task::TaskStepType::CalculationForm: {
            std::vector<task::CalculationAnswer> answers;
            for (const auto& expected : step.expectedValues) {
                task::CalculationAnswer answer;
                answer.id = expected.id;
                answer.label = expected.label;
                answer.unit = expected.unit;
                answer.value = expected.value;
                answer.isValid = true;
                answers.push_back(answer);
            }
            session.SetCalculationAnswers(answers);
            break;
        }
        case task::TaskStepType::DeadReckoningLeg: {
            double course = 0, distance = 0;
            Require(session.GetCurrentStepBoundCourseDeg(course), "Missing calculated course");
            Require(session.GetCurrentStepBoundDistanceNm(distance), "Missing calculated distance");
            const auto* start = session.GetCurrentStepLockedStartPosition();
            Require(start != nullptr, "Missing accepted start");
            const auto end = task::NavigationEngine::ProjectRhumbPosition(start->point, course, distance);
            Require(task::NavigationEngine::DistanceNm(end, step.resolvedExpectedEnd) < 1e-7,
                    "Reference leg does not match the calculated rhumb line");
            session.SetCourseLineLeg({*start, PositionAt(end), course, distance, "Student leg"});
            break;
        }
        case task::TaskStepType::BearingLine: {
            const auto* poi = session.GetCurrentStepExpectedPoi();
            Require(poi != nullptr, "Missing bearing object");
            task::BearingObservation observation;
            observation.id = step.expectedObservationId;
            observation.poiId = poi->id;
            observation.origin = poi->point;
            observation.observedBearingDeg = step.expectedCourseDeg;
            observation.lineCourseDeg = std::fmod(step.expectedCourseDeg + 180, 360);
            observation.isValid = true;
            session.SetBearingObservation(observation);
            break;
        }
        case task::TaskStepType::BearingFix: {
            const auto intersection = session.GetCurrentBearingFixIntersection();
            Require(intersection.isValid, "Demo bearings do not intersect");
            session.SetObservedPosition(PositionAt(step.resolvedExpectedEnd));
            break;
        }
        default:
            throw std::runtime_error("Unexpected demo step type");
        }
        const auto result = session.ValidateCurrentStep();
        Require(result.isCorrect, "Correct answer rejected at " + step.id + ": " +
                std::string(result.message.utf8_str()));
        Require(session.GoToNextStep(), "Cannot accept " + step.id);
    }
    Require(session.IsTaskCompleted(), "Demo did not complete");
    Require(session.GetAcceptedPositions().size() == 4, "Expected four accepted positions");
    Require(session.GetAcceptedLegs().size() == 2, "Expected two accepted legs");
    Require(session.GetAcceptedBearingObservations().size() == 2, "Expected two accepted bearings");
    Require(session.UndoLastAcceptedStep(), "Cannot undo final fix");
    Require(!session.IsTaskCompleted(), "Undo did not reopen the task");
    Require(!session.HasAcceptedPosition("pos-004"), "Undo left the final fix behind");
}
}

int main(int argc, char** argv)
{
    wxInitializer wx;
    try {
        Require(wx.IsOk() && argc == 2, "Usage: demo_task_test <demo.json>");
        const auto embedded = task::DemoTaskFactory::CreateDemoTask();
        Require(embedded.isValid && embedded.steps.size() == 8, "Invalid demo");
        task::TaskDefinition imported;
        wxString error;
        Require(task::JsonTaskLoader::LoadFromFile(wxString::FromUTF8(argv[1]), imported, &error),
                "Cannot import demo JSON: " + std::string(error.utf8_str()));
        Require(task::JsonTaskSerializer::ToJson(imported) == task::JsonTaskSerializer::ToJson(embedded),
                "Embedded and importable demos differ");
        std::istringstream serialized(task::JsonTaskSerializer::ToJson(embedded).dump());
        task::TaskDefinition roundTrip;
        Require(task::JsonTaskLoader::LoadFromStream(serialized, roundTrip, &error), "Round-trip failed");
        Require(task::JsonTaskSerializer::ToJson(roundTrip) == task::JsonTaskSerializer::ToJson(embedded),
                "Round-trip changed the demo");
        const auto validation = taskcreator::TaskDraftValidator::Validate(imported);
        for (const auto& issue : validation.issues) {
            std::cerr << issue.path << ": " << issue.message << '\n';
        }
        Require(!validation.HasErrors(), "Demo cannot be exported from Task Creator");
        CheckStudentAnswerBinding(embedded);
        for (const auto& step : embedded.steps) {
            if (step.type == task::TaskStepType::DeadReckoningLeg) {
                Require(step.courseLineInteractionMode == task::CourseLineInteractionMode::FullLeg,
                        "Demo must evaluate complete legs without intermediate course feedback");
            }
        }
        CheckCoursePhaseFeedback(embedded, task::CourseLineInteractionMode::FullLeg);
        CheckCoursePhaseFeedback(embedded, task::CourseLineInteractionMode::CourseThenDistance);
        CompleteDemo(embedded, task::StepProgressionPolicy::RequireCorrectResult);
        CompleteDemo(imported, task::StepProgressionPolicy::RequireResult);
        std::istringstream invalid("{");
        Require(!task::JsonTaskLoader::LoadFromStream(invalid, roundTrip, &error), "Invalid JSON accepted");
        std::cout << "Aurora demo: import, export, geometry, both modes and undo passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
