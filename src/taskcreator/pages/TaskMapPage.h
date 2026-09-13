#pragma once

#include <wx/scrolwin.h>

#include <functional>

class wxWindow;

namespace taskcreator {

class ChartAreaEditor;
class PoiEditor;
class TaskCreatorController;

class TaskMapPage final
    : public wxScrolledWindow {
public:
    TaskMapPage(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged,
        std::function<void()> onSelectAreaOnChart = {},
        std::function<void()> onUseCurrentView = {}
    );

    void LoadFromDraft();

    void SetTaskAreaBoundsFromMap(
        double northLatitude,
        double southLatitude,
        double westLongitude,
        double eastLongitude
    );

    void SetSelectedPoiFromMap(
        double latitude,
        double longitude
    );

private:
    void BuildUi();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    std::function<void()>
        m_onSelectAreaOnChart;

    std::function<void()>
        m_onUseCurrentView;

    ChartAreaEditor*
        m_chartAreaEditor = nullptr;

    PoiEditor*
        m_poiEditor = nullptr;
};

} // namespace taskcreator
