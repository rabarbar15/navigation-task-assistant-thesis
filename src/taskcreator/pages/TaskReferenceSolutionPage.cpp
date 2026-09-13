#include "taskcreator/pages/TaskReferenceSolutionPage.h"

#include "taskcreator/pages/SolutionLegEditor.h"
#include "taskcreator/pages/SolutionPositionEditor.h"
#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <utility>

namespace taskcreator {

TaskReferenceSolutionPage::
TaskReferenceSolutionPage(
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

void TaskReferenceSolutionPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Reference solution")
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
                "Define the expected positions and route "
                "legs used to validate the student's work."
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

    m_positionEditor =
        new SolutionPositionEditor(
            this,
            m_controller,
            [this]() {

                if (m_legEditor) {
                    m_legEditor->LoadFromDraft();
                }

                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_positionEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    m_legEditor =
        new SolutionLegEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_legEditor,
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

void TaskReferenceSolutionPage::SetSelectedPositionFromMap(
    double latitude,
    double longitude
)
{
    if (!m_positionEditor) {
        return;
    }

    m_positionEditor->SetSelectedPositionFromMap(
        latitude,
        longitude
    );
}

void TaskReferenceSolutionPage::LoadFromDraft()
{
    if (m_positionEditor) {
        m_positionEditor->LoadFromDraft();
    }

    if (m_legEditor) {
        m_legEditor->LoadFromDraft();
    }

    Layout();
    FitInside();
}

}
