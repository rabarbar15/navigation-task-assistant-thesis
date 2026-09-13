#pragma once

#include <wx/panel.h>

#include <functional>

class wxButton;
class wxComboBox;
class wxCommandEvent;
class wxFocusEvent;
class wxListBox;
class wxStaticText;
class wxTextCtrl;
class wxWindow;

namespace taskcreator {

class CoordinateInput;
class TaskCreatorController;

class PoiEditor final : public wxPanel {
public:
    PoiEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

    void SetSelectedPoiFromMap(
        double latitude,
        double longitude
    );

private:
    void BuildUi();
    void BindEvents();

    void RebuildList();
    void LoadSelectedPoi();
    void ClearForm();
    void UpdateFormState();

    void OnSelectionChanged(
        wxCommandEvent& event
    );

    void OnAddPoi(
        wxCommandEvent& event
    );

    void OnPickPoiFromMap(
        wxCommandEvent& event
    );

    void OnRemovePoi(
        wxCommandEvent& event
    );

    void OnPoiValueChanged(
        wxCommandEvent& event
    );

    void OnCoordinateFocusLost(
        wxFocusEvent& event
    );

    void UpdateSelectedPoi(
        bool notifyDraft = true
    );
    void NotifyDraftChanged();
    void NotifySelectionChanged();

    int GetSelectedIndex() const;

    void RefreshLayout();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    wxListBox* m_poiList = nullptr;

    wxButton* m_addButton = nullptr;
    wxButton* m_pickOnMapButton = nullptr;
    wxButton* m_removeButton = nullptr;

    wxPanel* m_formPanel = nullptr;

    wxTextCtrl* m_nameCtrl = nullptr;
    wxComboBox* m_typeCtrl = nullptr;
    wxTextCtrl* m_descriptionCtrl = nullptr;

    CoordinateInput* m_latitudeCtrl = nullptr;
    CoordinateInput* m_longitudeCtrl = nullptr;

    wxStaticText* m_coordinateErrorText = nullptr;
};

} // namespace taskcreator
