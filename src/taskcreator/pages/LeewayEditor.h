#pragma once

#include <wx/panel.h>

#include <array>
#include <cstddef>
#include <functional>

class wxCommandEvent;
class wxSpinCtrlDouble;
class wxWindow;

namespace taskcreator {

class TaskCreatorController;

class LeewayEditor final : public wxPanel {
public:
    LeewayEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    static constexpr std::size_t
        kRangeCount = 4;

    struct RowControls {
        wxSpinCtrlDouble* minDeg = nullptr;
        wxSpinCtrlDouble* maxDeg = nullptr;
        wxSpinCtrlDouble* valueDeg = nullptr;
    };

    void BuildUi();
    void BindEvents();

    void OnRowValueChanged(
        std::size_t index,
        wxCommandEvent& event
    );

    void UpdateRangeFromControls(
        std::size_t index
    );

    TaskCreatorController& m_controllerState(
        std::size_t index
    );

    void NotifyDraftChanged();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    std::array<RowControls, kRangeCount>
        m_rows{};
};

} // namespace taskcreator
