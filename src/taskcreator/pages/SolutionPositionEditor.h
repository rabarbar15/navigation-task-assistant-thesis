#pragma once

#include <wx/panel.h>

#include <functional>

class wxButton;
class wxCommandEvent;
class wxListBox;
class wxPanel;
class wxStaticText;
class wxTextCtrl;
class wxWindow;

namespace taskcreator {

class CoordinateInput;
class TaskCreatorController;

class SolutionPositionEditor final
    : public wxPanel {
public:
    SolutionPositionEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

    void SetSelectedPositionFromMap(
        double latitude,
        double longitude
    );

private:
    void BuildUi();
    void BindEvents();

    void RebuildList();
    void LoadSelectedPosition();
    void ClearForm();
    void UpdateFormState();

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddPosition(
        wxCommandEvent& event
    );

    void OnPickPositionFromMap(
        wxCommandEvent& event
    );

    void OnCalculateNavigationValues(
        wxCommandEvent& event
    );

    void OnRemovePosition(
        wxCommandEvent& event
    );

    void OnPositionValueChanged(
        wxCommandEvent& event
    );

    void UpdateSelectedPosition();

    void NotifyDraftChanged();
    void NotifySelectionChanged();

    void RefreshLayout();

    int GetSelectedIndex() const;

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    wxListBox* m_positionList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_pickOnMapButton = nullptr;
    wxButton* m_calculateButton = nullptr;
    wxButton* m_removeButton = nullptr;

    wxPanel* m_formPanel = nullptr;

    wxStaticText* m_idText = nullptr;
    wxTextCtrl* m_labelCtrl = nullptr;

    CoordinateInput* m_latitudeCtrl = nullptr;
    CoordinateInput* m_longitudeCtrl = nullptr;

    wxStaticText* m_coordinateErrorText = nullptr;

};

} // namespace taskcreator
