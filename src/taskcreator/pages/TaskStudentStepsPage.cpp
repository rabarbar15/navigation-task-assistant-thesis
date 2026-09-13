#include "taskcreator/pages/TaskStudentStepsPage.h"

#include "taskcreator/pages/StudentStepEditor.h"
#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <utility>

namespace taskcreator {

TaskStudentStepsPage::TaskStudentStepsPage(
    wxWindow* parent,
    TaskCreatorController& controller,
    std::function<void()> onDraftChanged
)
    : wxScrolledWindow(
          parent,
          wxID_ANY,
          wxDefaultPosition,
          wxDefaultSize,
          wxVSCROLL
      ),
      m_controller(controller),
      m_onDraftChanged(
          std::move(onDraftChanged)
      )
{
    SetScrollRate(
        10,
        10
    );

    BuildUi();
    LoadFromDraft();
}

void TaskStudentStepsPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Student steps")
        );

    wxFont titleFont =
        titleText->GetFont();

    titleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    titleFont.SetPointSize(
        titleFont.GetPointSize() + 2
    );

    titleText->SetFont(
        titleFont
    );

    rootSizer->Add(
        titleText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    auto* description =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Define the ordered actions completed "
                "by the student and the expected result "
                "for each step."
            )
        );

    description->Wrap(
        700
    );

    rootSizer->Add(
        description,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        16
    );

    m_stepEditor =
        new StudentStepEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_stepEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    rootSizer->AddStretchSpacer();

    SetSizer(
        rootSizer
    );

    FitInside();
}

void TaskStudentStepsPage::LoadFromDraft()
{
    if (m_stepEditor) {
        m_stepEditor->LoadFromDraft();
    }

    Layout();
    FitInside();
}

}
