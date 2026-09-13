#pragma once

#include "task/TaskDefinition.h"

#include <wx/frame.h>

class wxStaticText;
class wxTextCtrl;

namespace task {

class TaskDescriptionFrame final
    : public wxFrame {
public:
    explicit TaskDescriptionFrame(
        wxWindow* parent
    );

    void SetTaskMeta(
        const TaskMeta& taskMeta
    );

    void ClearTask();

private:
    void ApplyTaskMeta();

    wxStaticText* m_titleText =
        nullptr;

    wxStaticText* m_authorText =
        nullptr;

    wxTextCtrl* m_descriptionText =
        nullptr;

    wxTextCtrl* m_contentText =
        nullptr;

    TaskMeta m_taskMeta;
    bool m_hasTask = false;
};

} // namespace task
