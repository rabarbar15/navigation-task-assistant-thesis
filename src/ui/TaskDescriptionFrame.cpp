#include "ui/TaskDescriptionFrame.h"

#include <wx/button.h>
#include <wx/intl.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

namespace task {

namespace {

void MakeBold(
    wxStaticText* text
)
{
    if (!text) {
        return;
    }

    wxFont font =
        text->GetFont();

    font.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    text->SetFont(
        font
    );
}

}

TaskDescriptionFrame::
TaskDescriptionFrame(
    wxWindow* parent
)
    : wxFrame(
          parent,
          wxID_ANY,
          _("Full task"),
          wxDefaultPosition,
          wxSize(780, 600),
          wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT
      )
{
    SetMinSize(
        wxSize(
            620,
            460
        )
    );

    auto* panel =
        new wxPanel(
            this,
            wxID_ANY
        );

    auto* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    m_titleText =
        new wxStaticText(
            panel,
            wxID_ANY,
            _("No task loaded")
        );

    {
        wxFont titleFont =
            m_titleText->GetFont();

        titleFont.SetWeight(
            wxFONTWEIGHT_BOLD
        );

        titleFont.SetPointSize(
            titleFont.GetPointSize() + 2
        );

        m_titleText->SetFont(
            titleFont
        );
    }

    root->Add(
        m_titleText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    m_authorText =
        new wxStaticText(
            panel,
            wxID_ANY,
            _("Author: -")
        );

    root->Add(
        m_authorText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    auto* descriptionLabel =
        new wxStaticText(
            panel,
            wxID_ANY,
            _("Description")
        );

    MakeBold(
        descriptionLabel
    );

    root->Add(
        descriptionLabel,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    m_descriptionText =
        new wxTextCtrl(
            panel,
            wxID_ANY,
            wxEmptyString,
            wxDefaultPosition,
            wxSize(-1, 110),
            wxTE_MULTILINE |
                wxTE_READONLY |
                wxTE_WORDWRAP
        );

    root->Add(
        m_descriptionText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    auto* contentLabel =
        new wxStaticText(
            panel,
            wxID_ANY,
            _("Full task")
        );

    MakeBold(
        contentLabel
    );

    root->Add(
        contentLabel,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    m_contentText =
        new wxTextCtrl(
            panel,
            wxID_ANY,
            wxEmptyString,
            wxDefaultPosition,
            wxDefaultSize,
            wxTE_MULTILINE |
                wxTE_READONLY |
                wxTE_WORDWRAP
        );

    root->Add(
        m_contentText,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        14
    );

    auto* closeButton =
        new wxButton(
            panel,
            wxID_CLOSE,
            _("Close")
        );

    root->Add(
        closeButton,
        0,
        wxALIGN_RIGHT |
            wxALL,
        14
    );

    closeButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            Hide();
        }
    );

    panel->SetSizer(
        root
    );

    CentreOnParent();
}

void TaskDescriptionFrame::SetTaskMeta(
    const TaskMeta& taskMeta
)
{

    if (
        m_hasTask &&
        m_taskMeta.title ==
            taskMeta.title &&
        m_taskMeta.author ==
            taskMeta.author &&
        m_taskMeta.description ==
            taskMeta.description &&
        m_taskMeta.contentMd ==
            taskMeta.contentMd
    ) {
        return;
    }

    m_taskMeta =
        taskMeta;

    m_hasTask = true;

    ApplyTaskMeta();
}

void TaskDescriptionFrame::ClearTask()
{
    if (!m_hasTask) {
        return;
    }

    m_taskMeta =
        TaskMeta{};

    m_hasTask = false;

    ApplyTaskMeta();
}

void TaskDescriptionFrame::ApplyTaskMeta()
{
    if (!m_hasTask) {
        m_titleText->SetLabel(
            _("No task loaded")
        );

        m_authorText->SetLabel(
            _("Author: -")
        );

        m_descriptionText->ChangeValue(
            wxEmptyString
        );

        m_contentText->ChangeValue(
            wxEmptyString
        );

        Layout();
        return;
    }

    const wxString title =
        m_taskMeta.title.IsEmpty()
            ? _("Untitled task")
            : m_taskMeta.title;

    m_titleText->SetLabel(
        title
    );

    if (m_taskMeta.author.IsEmpty()) {
        m_authorText->SetLabel(
            _("Author: -")
        );

    } else {
        m_authorText->SetLabel(
            wxString::Format(
                _("Author: %s"),
                m_taskMeta.author.c_str()
            )
        );
    }

    m_descriptionText->ChangeValue(
        m_taskMeta.description.IsEmpty()
            ? _("No description provided.")
            : m_taskMeta.description
    );

    m_contentText->ChangeValue(
        m_taskMeta.contentMd.IsEmpty()
            ? _("No full task content provided.")
            : m_taskMeta.contentMd
    );

    m_descriptionText->SetInsertionPoint(
        0
    );

    m_contentText->SetInsertionPoint(
        0
    );

    Layout();
    Refresh();
}

}
