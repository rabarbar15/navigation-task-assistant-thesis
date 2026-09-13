#pragma once

#include "task/TaskDefinition.h"
#include "taskcreator/TaskDraft.h"
#include "taskcreator/TaskDraftValidator.h"

#include <string>
#include <wx/string.h>

namespace taskcreator {

class TaskCreatorController {
public:
    TaskCreatorController();

    void CreateNewTask();

    bool ImportTaskFromFile(
        const wxString& filePath,
        wxString* errorMessage = nullptr
    );

    bool SaveDraftToFile(
        const wxString& filePath,
        wxString* errorMessage = nullptr
    );

    bool ExportTaskToFile(
        const wxString& filePath,
        wxString* errorMessage = nullptr
    );

    DraftValidationResult Validate() const;

    const TaskDraft& GetDraft() const;

    const task::TaskDefinition&
    GetDefinition() const;

    /*
     * Pobranie modelu do edycji automatycznie
     * oznacza draft jako zmieniony.
     */
    task::TaskDefinition&
    EditDefinition();

    std::string NextPoiId() const;
    std::string NextPositionId() const;
    std::string NextLegId() const;
    std::string NextStepId() const;

private:
    TaskDraft m_draft;
};

} // namespace taskcreator