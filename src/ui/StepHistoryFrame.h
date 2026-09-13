#pragma once

#include "task/AcceptedStepResult.h"

#include <vector>
#include <wx/frame.h>
#include <wx/string.h>

class wxTextCtrl;

namespace task {

class StepHistoryFrame : public wxFrame {
public:
    explicit StepHistoryFrame(wxWindow* parent);

    void SetHistory(const std::vector<AcceptedStepResult>& history);

private:
    wxString BuildHistoryText(
        const std::vector<AcceptedStepResult>& history
    ) const;

    wxString FormatStepType(TaskStepType type) const;

private:
    wxTextCtrl* m_historyText = nullptr;
};

} // namespace task