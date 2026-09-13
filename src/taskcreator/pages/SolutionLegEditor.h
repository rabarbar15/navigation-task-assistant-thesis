#pragma once

#include <wx/panel.h>

#include <functional>
#include <string>
#include <vector>

class wxButton;
class wxCheckBox;
class wxChoice;
class wxCommandEvent;
class wxListBox;
class wxPanel;
class wxSpinCtrlDouble;
class wxStaticText;
class wxWindow;

namespace taskcreator {

class TaskCreatorController;

class SolutionLegEditor final
    : public wxPanel {
public:
    SolutionLegEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    void BuildUi();
    void BindEvents();

    void RebuildPositionChoices();
    void RebuildLegList();

    void LoadSelectedLeg();
    void ClearForm();
    void UpdateFormState();
    void RefreshLayout();

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddLeg(
        wxCommandEvent& event
    );

    void OnRemoveLeg(
        wxCommandEvent& event
    );

    void OnLegValueChanged(
        wxCommandEvent& event
    );

    void OnCourseEnabledChanged(
        wxCommandEvent& event
    );

    void OnDistanceEnabledChanged(
        wxCommandEvent& event
    );

    void UpdateSelectedLeg();
    void NotifyDraftChanged();
    void NotifySelectionChanged();

    int GetSelectedIndex() const;

    std::string GetSelectedPositionId(
        wxChoice* choice
    ) const;

    void SetPositionChoice(
        wxChoice* choice,
        const std::string& positionId
    );

    void EnsurePositionChoice(
        const std::string& positionId
    );

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    std::vector<std::string>
        m_positionIds;

    wxListBox* m_legList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_removeButton = nullptr;

    wxPanel* m_formPanel = nullptr;

    wxStaticText* m_idText = nullptr;

    wxChoice* m_fromPositionChoice = nullptr;
    wxChoice* m_toPositionChoice = nullptr;

    wxCheckBox* m_courseEnabledCheckBox =
        nullptr;

    wxSpinCtrlDouble* m_courseCtrl =
        nullptr;

    wxCheckBox* m_distanceEnabledCheckBox =
        nullptr;

    wxSpinCtrlDouble* m_distanceCtrl =
        nullptr;
};

} // namespace taskcreator
