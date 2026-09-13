#pragma once

#include <wx/panel.h>

#include <array>
#include <cstddef>
#include <functional>

class wxCommandEvent;
class wxTextCtrl;
class wxWindow;

namespace taskcreator {

class TaskCreatorController;

class CompassDeviationEditor final
    : public wxPanel {
public:
    CompassDeviationEditor(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    static constexpr std::size_t
        kHeadingCount = 36;

    void BuildUi();
    void BindEvents();

    void OnValueChanged(
        wxCommandEvent& event
    );

    void UpdateDefinitionFromControls();
    void NotifyDraftChanged();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    std::array<
        wxTextCtrl*,
        kHeadingCount
    > m_deviationCtrls{};
};

} // namespace taskcreator
