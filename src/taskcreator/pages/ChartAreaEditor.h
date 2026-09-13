#pragma once

#include <wx/panel.h>

#include <functional>

class wxCommandEvent;
class wxFocusEvent;
class wxStaticText;
class wxWindow;

namespace taskcreator {

class CoordinateInput;
class TaskCreatorController;

class ChartAreaEditor final
    : public wxPanel {
public:
    ChartAreaEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged,
        std::function<void()> onSelectAreaOnChart = {},
        std::function<void()> onUseCurrentView = {}
    );

    void LoadFromDraft();

    void SetBoundsFromMap(
        double northLatitude,
        double southLatitude,
        double westLongitude,
        double eastLongitude
    );

private:
    void BuildUi();
    void BindEvents();

    void OnBoundsChanged(
        wxCommandEvent& event
    );

    void OnCoordinateFocusLost(
        wxFocusEvent& event
    );

    void UpdateBoundsFromControls();
    void RefreshLayout();
    void NotifyDraftChanged();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    std::function<void()>
        m_onSelectAreaOnChart;

    std::function<void()>
        m_onUseCurrentView;

    bool m_loading = false;

    CoordinateInput* m_northLatitudeCtrl =
        nullptr;

    CoordinateInput* m_southLatitudeCtrl =
        nullptr;

    CoordinateInput* m_westLongitudeCtrl =
        nullptr;

    CoordinateInput* m_eastLongitudeCtrl =
        nullptr;

    wxStaticText* m_coordinateErrorText =
        nullptr;

    // wxSpinCtrlDouble* m_topMarginCtrl =
    //     nullptr;

    // wxSpinCtrlDouble* m_bottomMarginCtrl =
    //     nullptr;

    // wxSpinCtrlDouble* m_leftMarginCtrl =
    //     nullptr;

    // wxSpinCtrlDouble* m_rightMarginCtrl =
    //     nullptr;
};

} // namespace taskcreator
