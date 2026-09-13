#pragma once

#include <wx/panel.h>

class wxListCtrl;
class wxStaticText;
class wxWindow;

namespace taskcreator {

class TaskCreatorController;

class TaskReviewPage final
    : public wxPanel {
public:
    TaskReviewPage(
        wxWindow* parent,
        TaskCreatorController& controller
    );

    void RefreshFromDraft();

private:
    void BuildUi();

    TaskCreatorController& m_controller;

    wxStaticText* m_statusText = nullptr;
    wxStaticText* m_issueCountsText = nullptr;
    wxStaticText* m_summaryText = nullptr;

    wxListCtrl* m_issueList = nullptr;
};

} // namespace taskcreator
