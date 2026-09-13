#pragma once

#include <wx/panel.h>

#include <functional>
#include <string>
#include <vector>

class wxButton;
class wxChoice;
class wxCommandEvent;
class wxListBox;
class wxPanel;
class wxSpinCtrl;
class wxSpinCtrlDouble;
class wxTextCtrl;
class wxWindow;

namespace task {
struct TaskStep;
}

namespace taskcreator {

class TaskCreatorController;

class CalculationExpectedValueEditor final
    : public wxPanel {
public:
    CalculationExpectedValueEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    /*
     * Ładuje expected_values dla wskazanego kroku.
     * Pusty stepId czyści edytor.
     */
    void LoadForStep(
        const std::string& stepId
    );

private:
    void BuildUi();
    void BindEvents();

    void RebuildList();
    void LoadSelectedValue();
    void ClearForm();
    void UpdateFormState();
    void RefreshLayout();

    void RebuildReferenceLegChoices(
        const std::string& selectedLegId
    );

    void RebuildMagneticPositionChoices(
        const std::string& selectedPositionId
    );

    void RebuildCoursePositionChoices(
        const std::string& selectedPositionId
    );

    void UpdateSourceControlsState();

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddValue(
        wxCommandEvent& event
    );

    void OnRemoveValue(
        wxCommandEvent& event
    );

    void OnValueChanged(
        wxCommandEvent& event
    );

    void UpdateSelectedValue();
    void NotifyDraftChanged();

    const task::TaskStep* FindStep() const;
    task::TaskStep* FindEditableStep();

    std::string NextValueId(
        const task::TaskStep& step
    ) const;

    int GetSelectedIndex() const;

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    std::string m_stepId;
    bool m_loading = false;

    wxListBox* m_valueList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_removeButton = nullptr;

    wxPanel* m_formPanel = nullptr;

    wxChoice* m_sourceChoice = nullptr;
    wxChoice* m_referenceLegChoice = nullptr;
    wxChoice* m_referencePropertyChoice = nullptr;

    wxChoice* m_magneticPositionChoice = nullptr;

    wxSpinCtrl*
        m_magneticYearCtrl = nullptr;

    wxChoice*
        m_courseInputChoice = nullptr;

    wxSpinCtrlDouble*
        m_courseCompassCtrl = nullptr;

    wxChoice*
        m_coursePositionChoice = nullptr;

    wxSpinCtrl*
        m_courseYearCtrl = nullptr;

    wxChoice*
        m_courseOutputChoice = nullptr;

    wxSpinCtrlDouble*
        m_courseWindCtrl = nullptr;

    std::vector<std::string>
        m_referenceLegIds;

    std::vector<std::string>
        m_magneticPositionIds;

    std::vector<std::string>
        m_coursePositionIds;

    wxTextCtrl* m_idCtrl = nullptr;
    wxTextCtrl* m_labelCtrl = nullptr;

    wxChoice* m_valueTypeChoice = nullptr;
    wxTextCtrl* m_unitCtrl = nullptr;

    wxSpinCtrlDouble*
        m_expectedValueCtrl = nullptr;

    wxSpinCtrlDouble*
        m_toleranceCtrl = nullptr;
};

} // namespace taskcreator
