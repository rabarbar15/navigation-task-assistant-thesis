#pragma once

#include <wx/scrolwin.h>

#include <functional>

class wxCommandEvent;
class wxTextCtrl;
class wxWindow;
class wxCheckBox;

namespace taskcreator {

class TaskCreatorController;

class TaskMetaPage final : public wxScrolledWindow {
public:
    TaskMetaPage(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    /*
     * Wczytuje dane z kontrolera do formularza.
     *
     * Wywołujemy po utworzeniu strony
     * oraz po imporcie innego JSON-a.
     */
    void LoadFromDraft();

    void OnSolutionCommentEnabledChanged(
        wxCommandEvent& event
);

private:
    void BuildUi();
    void BindEvents();

    void OnAnyTextChanged(
        wxCommandEvent& event
    );

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    wxTextCtrl* m_titleCtrl = nullptr;
    wxTextCtrl* m_descriptionCtrl = nullptr;
    wxTextCtrl* m_authorCtrl = nullptr;
    wxTextCtrl* m_contentCtrl = nullptr;
    wxCheckBox* m_solutionCommentCheckBox = nullptr;
    wxTextCtrl* m_solutionCommentCtrl = nullptr;
};

} // namespace taskcreator