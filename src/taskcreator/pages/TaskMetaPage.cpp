#include "taskcreator/pages/TaskMetaPage.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>

namespace taskcreator {

TaskMetaPage::TaskMetaPage(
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
    BindEvents();
    LoadFromDraft();
}

void TaskMetaPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Information")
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

    auto* helpText =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Enter the general information displayed "
                "to the student after loading the task."
            )
        );

    helpText->Wrap(
        700
    );

    rootSizer->Add(
        helpText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        16
    );

    rootSizer->Add(
        new wxStaticLine(this),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT,
        16
    );

    rootSizer->Add(
        new wxStaticText(
            this,
            wxID_ANY,
            _("Task title")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_titleCtrl =
        new wxTextCtrl(
            this,
            wxID_ANY
        );

    m_titleCtrl->SetHint(
        wxString::FromUTF8("For example: Tunø dead reckoning exercise")
    );

    rootSizer->Add(
        m_titleCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    rootSizer->Add(
        new wxStaticText(
            this,
            wxID_ANY,
            _("Short description")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_descriptionCtrl =
        new wxTextCtrl(
            this,
            wxID_ANY,
            wxString(),
            wxDefaultPosition,
            wxSize(-1, 80),
            wxTE_MULTILINE |
                wxTE_WORDWRAP
        );

    m_descriptionCtrl->SetHint(
        _(
            "A short summary shown in the task "
            "information section."
        )
    );

    m_descriptionCtrl->SetMinSize(
        wxSize(-1, 80)
    );

    rootSizer->Add(
        m_descriptionCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    rootSizer->Add(
        new wxStaticText(
            this,
            wxID_ANY,
            _("Author")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_authorCtrl =
        new wxTextCtrl(
            this,
            wxID_ANY
        );

    m_authorCtrl->SetHint(
        _("For example: UJ 2026")
    );

    rootSizer->Add(
        m_authorCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    rootSizer->Add(
        new wxStaticText(
            this,
            wxID_ANY,
            _("Full task instruction")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    auto* markdownHint =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Plain text and basic Markdown formatting "
                "may be used."
            )
        );

    wxFont hintFont =
        markdownHint->GetFont();

    hintFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    markdownHint->SetFont(
        hintFont
    );

    rootSizer->Add(
        markdownHint,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_contentCtrl =
        new wxTextCtrl(
            this,
            wxID_ANY,
            wxString(),
            wxDefaultPosition,
            wxSize(-1, 260),
            wxTE_MULTILINE |
                wxTE_WORDWRAP
        );

    m_contentCtrl->SetHint(
        _(
            "Describe the situation, starting position, "
            "available data and the objective."
        )
    );

    m_contentCtrl->SetMinSize(
        wxSize(-1, 220)
    );

    rootSizer->Add(
        m_contentCtrl,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    rootSizer->Add(
        new wxStaticLine(this),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    auto* solutionSectionTitle =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Reference solution")
        );

    wxFont solutionSectionFont =
        solutionSectionTitle->GetFont();

    solutionSectionFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    solutionSectionTitle->SetFont(
        solutionSectionFont
    );

    rootSizer->Add(
        solutionSectionTitle,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_solutionCommentCheckBox =
        new wxCheckBox(
            this,
            wxID_ANY,
            _("Include a reference solution comment")
        );

    rootSizer->Add(
        m_solutionCommentCheckBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    m_solutionCommentCtrl =
        new wxTextCtrl(
            this,
            wxID_ANY,
            wxString(),
            wxDefaultPosition,
            wxSize(-1, 90),
            wxTE_MULTILINE |
                wxTE_WORDWRAP
        );

    m_solutionCommentCtrl->SetHint(
        _(
            "Optional teacher-facing comment about "
            "the reference solution."
        )
    );

    m_solutionCommentCtrl->SetMinSize(
        wxSize(-1, 90)
    );

    rootSizer->Add(
        m_solutionCommentCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    SetSizer(
        rootSizer
    );

    FitInside();
}

void TaskMetaPage::BindEvents()
{
    m_titleCtrl->Bind(
        wxEVT_TEXT,
        &TaskMetaPage::OnAnyTextChanged,
        this
    );

    m_descriptionCtrl->Bind(
        wxEVT_TEXT,
        &TaskMetaPage::OnAnyTextChanged,
        this
    );

    m_authorCtrl->Bind(
        wxEVT_TEXT,
        &TaskMetaPage::OnAnyTextChanged,
        this
    );

    m_contentCtrl->Bind(
        wxEVT_TEXT,
        &TaskMetaPage::OnAnyTextChanged,
        this
    );

    m_solutionCommentCheckBox->Bind(
        wxEVT_CHECKBOX,
        &TaskMetaPage::
            OnSolutionCommentEnabledChanged,
        this
    );

    m_solutionCommentCtrl->Bind(
        wxEVT_TEXT,
        &TaskMetaPage::OnAnyTextChanged,
        this
    );
}

void TaskMetaPage::LoadFromDraft()
{
    m_loading = true;

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    m_titleCtrl->ChangeValue(
        definition.meta.title
    );

    m_descriptionCtrl->ChangeValue(
        definition.meta.description
    );

    m_authorCtrl->ChangeValue(
        definition.meta.author
    );

    m_contentCtrl->ChangeValue(
        definition.meta.contentMd
    );

    m_solutionCommentCheckBox->SetValue(
        definition.solution.hasComment
    );

    m_solutionCommentCtrl->ChangeValue(
        definition.solution.comment
    );

    m_solutionCommentCtrl->Enable(
        definition.solution.hasComment
    );

    m_loading = false;

    Layout();
    FitInside();
}

void TaskMetaPage::OnAnyTextChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    definition.meta.title =
        m_titleCtrl->GetValue();

    definition.meta.description =
        m_descriptionCtrl->GetValue();

    definition.meta.author =
        m_authorCtrl->GetValue();

    definition.meta.contentMd =
        m_contentCtrl->GetValue();

    if (m_solutionCommentCheckBox->IsChecked()) {
        definition.solution.hasComment =
            true;

        definition.solution.comment =
            m_solutionCommentCtrl->GetValue();
    }

    if (m_onDraftChanged) {
        m_onDraftChanged();
    }

    event.Skip();
}

void TaskMetaPage::
OnSolutionCommentEnabledChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const bool enabled =
        m_solutionCommentCheckBox
            ->IsChecked();

    m_solutionCommentCtrl->Enable(
        enabled
    );

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    definition.solution.hasComment =
        enabled;

    if (enabled) {
        definition.solution.comment =
            m_solutionCommentCtrl
                ->GetValue();
    } else {

        definition.solution.comment.clear();

        m_solutionCommentCtrl->ChangeValue(
            wxString()
        );
    }

    if (m_onDraftChanged) {
        m_onDraftChanged();
    }

    Layout();
    FitInside();

    event.Skip();
}

}
