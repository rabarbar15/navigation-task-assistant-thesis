#pragma once

#include <wx/panel.h>

#include <functional>

class wxButton;
class wxCheckBox;
class wxCommandEvent;
class wxFocusEvent;
class wxListBox;
class wxPanel;
class wxSpinCtrl;
class wxSpinCtrlDouble;
class wxStaticText;
class wxWindow;

namespace taskcreator {

class CoordinateInput;
class TaskCreatorController;

class MagneticVariationEditor final
    : public wxPanel {
public:
    MagneticVariationEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    void BuildUi();
    void BindEvents();

    void RebuildList();
    void LoadSelectedEntry();
    void ClearForm();
    void UpdateControlsState();

    void OnEnabledChanged(
        wxCommandEvent& event
    );

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddEntry(
        wxCommandEvent& event
    );

    void OnRemoveEntry(
        wxCommandEvent& event
    );

    void OnValueChanged(
        wxCommandEvent& event
    );

    void OnCoordinateFocusLost(
        wxFocusEvent& event
    );

    void OnCalculateFromWmm(
        wxCommandEvent& event
    );

    void UpdateSelectedEntry(
        bool notifyDraft = true
    );

    void RefreshLayout();
    void NotifyDraftChanged();

    int GetSelectedIndex() const;

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    wxCheckBox* m_enabledCheckBox = nullptr;

    wxPanel* m_contentPanel = nullptr;
    wxPanel* m_listPanel = nullptr;
    wxPanel* m_fieldsPanel = nullptr;

    wxListBox* m_entryList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_removeButton = nullptr;

    wxSpinCtrlDouble* m_baseDegCtrl = nullptr;
    wxSpinCtrl* m_baseYearCtrl = nullptr;
    wxSpinCtrlDouble* m_annualChangeCtrl = nullptr;

    CoordinateInput* m_latitudeCtrl = nullptr;
    CoordinateInput* m_longitudeCtrl = nullptr;

    wxSpinCtrlDouble* m_rangeNmCtrl = nullptr;

    wxButton* m_calculateWmmButton = nullptr;

    wxStaticText* m_coordinateErrorText =
        nullptr;
};

} // namespace taskcreator
