#include "taskcreator/TaskCreatorController.h"

#include "task/JsonTaskLoader.h"
#include "task/JsonTaskSerializer.h"
#include "taskcreator/TaskIdGenerator.h"
#include "taskcreator/TaskDraftLoader.h"
#include "taskcreator/TaskDraftSerializer.h"

#include <cstddef>

namespace taskcreator {

TaskCreatorController::TaskCreatorController()
    : m_draft(
          TaskDraft::CreateNew()
      )
{
}

void TaskCreatorController::CreateNewTask()
{
    m_draft.Reset();
}

bool TaskCreatorController::ImportTaskFromFile(
    const wxString& filePath,
    wxString* errorMessage
)
{
    if (filePath.IsEmpty()) {
        if (errorMessage) {
            *errorMessage =
                "Task input path is empty.";
        }

        return false;
    }

    task::TaskDefinition definition;

    if (TaskDraftLoader::IsDraftFile(
            filePath
        )) {

        if (!TaskDraftLoader::LoadFromFile(
                filePath,
                definition,
                errorMessage
            )) {

            return false;
        }
    } else {
        if (!task::JsonTaskLoader::LoadFromFile(
                filePath,
                definition,
                errorMessage
            )) {

            return false;
        }
    }

    m_draft.ReplaceDefinition(
        definition,
        filePath
    );

    return true;
}

bool TaskCreatorController::SaveDraftToFile(
    const wxString& filePath,
    wxString* errorMessage
)
{
    if (!TaskDraftSerializer::SaveToFile(
            m_draft.GetDefinition(),
            filePath,
            errorMessage
        )) {

        return false;
    }

    m_draft.MarkSaved(
        filePath
    );

    return true;
}

bool TaskCreatorController::ExportTaskToFile(
    const wxString& filePath,
    wxString* errorMessage
)
{
    const DraftValidationResult validation =
        Validate();

    const std::size_t errorCount =
        validation.Count(
            DraftIssueSeverity::Error
        );

    if (errorCount > 0) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    "Task cannot be exported because "
                    "it contains %llu validation error(s).",
                    static_cast<unsigned long long>(
                        errorCount
                    )
                );

            for (const DraftIssue& issue :
                 validation.issues) {

                if (issue.severity !=
                    DraftIssueSeverity::Error) {

                    continue;
                }

                *errorMessage +=
                    "\n\nFirst error:\n";

                if (!issue.path.IsEmpty()) {
                    *errorMessage +=
                        issue.path +
                        ": ";
                }

                *errorMessage +=
                    issue.message;

                break;
            }
        }

        return false;
    }

    if (!task::JsonTaskSerializer::SaveToFile(
            m_draft.GetDefinition(),
            filePath,
            errorMessage
        )) {

        return false;
    }

    m_draft.MarkSaved(
        filePath
    );

    return true;
}

DraftValidationResult
TaskCreatorController::Validate() const
{
    return TaskDraftValidator::Validate(
        m_draft.GetDefinition()
    );
}

const TaskDraft&
TaskCreatorController::GetDraft() const
{
    return m_draft;
}

const task::TaskDefinition&
TaskCreatorController::GetDefinition() const
{
    return m_draft.GetDefinition();
}

task::TaskDefinition&
TaskCreatorController::EditDefinition()
{
    m_draft.MarkDirty();

    return m_draft.GetMutableDefinition();
}

std::string
TaskCreatorController::NextPoiId() const
{
    return TaskIdGenerator::NextPoiId(
        m_draft.GetDefinition()
    );
}

std::string
TaskCreatorController::NextPositionId() const
{
    return TaskIdGenerator::NextPositionId(
        m_draft.GetDefinition()
    );
}

std::string
TaskCreatorController::NextLegId() const
{
    return TaskIdGenerator::NextLegId(
        m_draft.GetDefinition()
    );
}

std::string
TaskCreatorController::NextStepId() const
{
    return TaskIdGenerator::NextStepId(
        m_draft.GetDefinition()
    );
}

}
