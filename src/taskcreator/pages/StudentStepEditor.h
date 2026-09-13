#pragma once

#include <functional>
#include <string>
#include <vector>

#include <wx/panel.h>

class wxButton;
class wxCheckBox;
class wxChoice;
class wxCommandEvent;
class wxListBox;
class wxPanel;
class wxStaticText;
class wxTextCtrl;
class wxWindow;
class wxSpinCtrlDouble;

namespace taskcreator {

class TaskCreatorController;
class CalculationExpectedValueEditor;
class StudentStepEditor final
    : public wxPanel {
public:
    StudentStepEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    struct CalculationBindingOption {
        std::string sourceStepId;
        std::string valueId;
    };

    void BuildUi();
    void BindEvents();

    void RebuildList();

    void RebuildPositionChoices();
    void RebuildLegChoices();
    void RebuildCalculationBindingChoices();

    CalculationBindingOption
    GetSelectedCalculationBinding(
        const wxChoice* choice,
        const std::vector<
            CalculationBindingOption
        >& options
    ) const;

    void SetSelectedCalculationBinding(
        wxChoice* choice,
        std::vector<
            CalculationBindingOption
        >& options,
        const std::string& sourceStepId,
        const std::string& valueId
    );

    void LoadTypeSpecificFields();
    void ClearTypeSpecificFields();
    void UpdateTypeSpecificVisibility();

    std::string GetSelectedPositionId() const;

    void SetSelectedPositionId(
        const std::string& positionId
    );

    void EnsurePositionChoice(
        const std::string& positionId
    );

    std::string GetSelectedLegId() const;

    void SetSelectedLegId(
        const std::string& legId
    );

    void EnsureLegChoice(
        const std::string& legId
    );

    void UpdateDeadReckoningSummary();

    void LoadSelectedStep();
    void ClearForm();
    void UpdateFormState();
    void RefreshLayout();

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddStep(
        wxCommandEvent& event
    );

    void OnRemoveStep(
        wxCommandEvent& event
    );

    void OnMoveUp(
        wxCommandEvent& event
    );

    void OnMoveDown(
        wxCommandEvent& event
    );

    void OnTypeChanged(
        wxCommandEvent& event
    );

    void OnCommonValueChanged(
        wxCommandEvent& event
    );

    void UpdateSelectedStep();
    void NotifyDraftChanged();

    int GetSelectedIndex() const;

    void OnPositionMarkerValueChanged(
        wxCommandEvent& event
    );

    void OnDeadReckoningValueChanged(
        wxCommandEvent& event
    );

    void RebuildPoiChoices();

    std::string GetSelectedPoiId() const;

    void SetSelectedPoiId(
        const std::string& poiId
    );

    void EnsurePoiChoice(
        const std::string& poiId
    );

    void OnBearingLineValueChanged(
        wxCommandEvent& event
    );

    void RebuildBearingFixChoices();

    std::string
    GetSelectedBearingFixPositionId() const;

    void SetSelectedBearingFixPositionId(
        const std::string& positionId
    );

    void EnsureBearingFixPositionChoice(
        const std::string& positionId
    );

    std::string
    GetSelectedBearingFixObservationId(
        const wxChoice* choice
    ) const;

    void SetSelectedBearingFixObservationId(
        wxChoice* choice,
        const std::string& observationId
    );

    void EnsureBearingFixObservationChoice(
        const std::string& observationId
    );

    void OnBearingFixValueChanged(
        wxCommandEvent& event
    );

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    std::vector<std::string>
        m_positionIds;

    std::vector<std::string>
        m_legIds;

    std::vector<CalculationBindingOption>
        m_courseBindingOptions;

    std::vector<CalculationBindingOption>
        m_distanceBindingOptions;

    wxListBox* m_stepList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_removeButton = nullptr;
    wxButton* m_moveUpButton = nullptr;
    wxButton* m_moveDownButton = nullptr;

    wxPanel* m_formPanel = nullptr;

    wxStaticText* m_idText = nullptr;
    wxChoice* m_typeChoice = nullptr;

    wxTextCtrl* m_titleCtrl = nullptr;
    wxTextCtrl* m_instructionCtrl = nullptr;

    wxCheckBox* m_showExpectedCheckBox =
        nullptr;

    wxPanel* m_resultDisplayPanel =
        nullptr;

    wxCheckBox* m_showResultLabelCheckBox =
        nullptr;

    wxTextCtrl* m_resultLabelCtrl =
        nullptr;

    wxPanel* m_positionMarkerPanel =
        nullptr;

    wxChoice* m_expectedPositionChoice =
        nullptr;

    wxSpinCtrlDouble* m_positionToleranceCtrl =
        nullptr;

    wxPanel* m_deadReckoningPanel =
    nullptr;

    wxChoice* m_expectedLegChoice =
        nullptr;
    wxChoice* m_courseLineModeChoice =
        nullptr;

    wxChoice* m_courseSourceChoice =
        nullptr;

    wxChoice* m_distanceSourceChoice =
        nullptr;

    wxStaticText* m_deadReckoningStartText =
        nullptr;

    wxStaticText* m_deadReckoningEndText =
        nullptr;

    wxStaticText* m_deadReckoningCourseText =
        nullptr;

    wxStaticText* m_deadReckoningDistanceText =
        nullptr;

    wxCheckBox* m_lockStartCheckBox =
        nullptr;

    wxSpinCtrlDouble*
        m_deadReckoningPositionToleranceCtrl =
            nullptr;

    wxSpinCtrlDouble*
        m_deadReckoningCourseToleranceCtrl =
            nullptr;

    wxSpinCtrlDouble*
        m_deadReckoningDistanceToleranceCtrl =
            nullptr;

    wxPanel* m_bearingLinePanel =
        nullptr;

    wxChoice* m_expectedPoiChoice =
        nullptr;

    wxSpinCtrlDouble* m_expectedBearingCtrl =
        nullptr;

    wxSpinCtrlDouble*
        m_bearingOriginToleranceCtrl =
            nullptr;

    wxSpinCtrlDouble*
        m_bearingAngleToleranceCtrl =
            nullptr;

    wxPanel* m_bearingFixPanel =
        nullptr;

    wxChoice*
        m_bearingFixExpectedPositionChoice =
            nullptr;

    wxChoice*
        m_bearingFixFirstObservationChoice =
            nullptr;

    wxChoice*
        m_bearingFixSecondObservationChoice =
            nullptr;

    wxSpinCtrlDouble*
        m_bearingFixPositionToleranceCtrl =
            nullptr;

    std::vector<std::string>
        m_bearingFixPositionIds;

    std::vector<std::string>
        m_bearingFixObservationIds;

    CalculationExpectedValueEditor*
        m_calculationValueEditor = nullptr;

    std::vector<std::string>
        m_poiIds;

    
};

} // namespace taskcreator
