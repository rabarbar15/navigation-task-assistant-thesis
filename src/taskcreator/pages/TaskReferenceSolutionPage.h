#pragma once

#include <wx/scrolwin.h>

#include <functional>

class wxWindow;

namespace taskcreator {

class SolutionLegEditor;
class SolutionPositionEditor;
class TaskCreatorController;

class TaskReferenceSolutionPage final
    : public wxScrolledWindow {
public:
    TaskReferenceSolutionPage(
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

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    SolutionPositionEditor*
        m_positionEditor = nullptr;

    SolutionLegEditor*
        m_legEditor = nullptr;
};

} // namespace taskcreator
