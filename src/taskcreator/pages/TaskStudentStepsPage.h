#pragma once

#include <wx/scrolwin.h>

#include <functional>

class wxWindow;

namespace taskcreator {

class StudentStepEditor;
class TaskCreatorController;

class TaskStudentStepsPage final
    : public wxScrolledWindow {
public:
    TaskStudentStepsPage(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    void BuildUi();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    StudentStepEditor*
        m_stepEditor = nullptr;
};

} // namespace taskcreator
