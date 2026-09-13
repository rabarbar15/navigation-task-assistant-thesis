#pragma once

#include "task/TaskDefinition.h"

#include <wx/string.h>

namespace taskcreator {

class TaskDraft {
public:
    TaskDraft() = default;

    static TaskDraft CreateNew();

    static TaskDraft FromDefinition(
        const task::TaskDefinition& definition,
        const wxString& sourceFilePath = wxString()
    );

    const task::TaskDefinition& GetDefinition() const;
    task::TaskDefinition& GetMutableDefinition();

    const wxString& GetSourceFilePath() const;

    bool HasSourceFile() const;
    bool IsDirty() const;

    void MarkDirty();

    void MarkSaved(
        const wxString& sourceFilePath
    );

    void ReplaceDefinition(
        const task::TaskDefinition& definition,
        const wxString& sourceFilePath = wxString()
    );

    void Reset();

private:
    task::TaskDefinition m_definition;

    wxString m_sourceFilePath;
    bool m_isDirty = false;
};

} // namespace taskcreator