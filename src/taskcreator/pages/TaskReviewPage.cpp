#include "taskcreator/pages/TaskReviewPage.h"

#include "taskcreator/TaskCreatorController.h"
#include "taskcreator/TaskDraftValidator.h"

#include <wx/font.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

#include <cstddef>

namespace taskcreator {

namespace {

wxString SeverityLabel(
    DraftIssueSeverity severity
)
{
    switch (severity) {
        case DraftIssueSeverity::Error:
            return _("Error");

        case DraftIssueSeverity::Warning:
            return _("Warning");

        case DraftIssueSeverity::Info:
            return _("Info");
    }

    return _("Unknown");
}

}

TaskReviewPage::TaskReviewPage(
    wxWindow* parent,
    TaskCreatorController& controller
)
    : wxPanel(
          parent,
          wxID_ANY
      ),
      m_controller(controller)
{
    BuildUi();
    RefreshFromDraft();
}

void TaskReviewPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Review and export")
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
                "Review the task structure and validation "
                "results before exporting the final JSON file."
            )
        );

    description->Wrap(
        800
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

    auto* statusBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Task status")
        );

    m_statusText =
        new wxStaticText(
            statusBox->GetStaticBox(),
            wxID_ANY,
            _("Checking...")
        );

    wxFont statusFont =
        m_statusText->GetFont();

    statusFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    statusFont.SetPointSize(
        statusFont.GetPointSize() + 1
    );

    m_statusText->SetFont(
        statusFont
    );

    statusBox->Add(
        m_statusText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        10
    );

    m_issueCountsText =
        new wxStaticText(
            statusBox->GetStaticBox(),
            wxID_ANY,
            wxString()
        );

    statusBox->Add(
        m_issueCountsText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    rootSizer->Add(
        statusBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    auto* summaryBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Task summary")
        );

    m_summaryText =
        new wxStaticText(
            summaryBox->GetStaticBox(),
            wxID_ANY,
            wxString()
        );

    summaryBox->Add(
        m_summaryText,
        0,
        wxEXPAND | wxALL,
        10
    );

    rootSizer->Add(
        summaryBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    auto* issuesBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Validation issues")
        );

    m_issueList =
        new wxListCtrl(
            issuesBox->GetStaticBox(),
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT |
                wxLC_SINGLE_SEL |
                wxLC_HRULES |
                wxLC_VRULES
        );

    m_issueList->SetMinSize(
        wxSize(-1, 320)
    );

    m_issueList->InsertColumn(
        0,
        _("Severity"),
        wxLIST_FORMAT_LEFT,
        100
    );

    m_issueList->InsertColumn(
        1,
        _("Path"),
        wxLIST_FORMAT_LEFT,
        280
    );

    m_issueList->InsertColumn(
        2,
        _("Message"),
        wxLIST_FORMAT_LEFT,
        520
    );

    issuesBox->Add(
        m_issueList,
        1,
        wxEXPAND | wxALL,
        10
    );

    rootSizer->Add(
        issuesBox,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    SetSizer(
        rootSizer
    );
}

void TaskReviewPage::RefreshFromDraft()
{
    const DraftValidationResult validation =
        m_controller.Validate();

    const std::size_t errorCount =
        validation.Count(
            DraftIssueSeverity::Error
        );

    const std::size_t warningCount =
        validation.Count(
            DraftIssueSeverity::Warning
        );

    const std::size_t infoCount =
        validation.Count(
            DraftIssueSeverity::Info
        );

    if (errorCount > 0) {
        m_statusText->SetLabel(
            _("Requires changes")
        );
    } else if (warningCount > 0) {
        m_statusText->SetLabel(
            _("Ready to export with warnings")
        );
    } else {
        m_statusText->SetLabel(
            _("Ready to export")
        );
    }

    m_issueCountsText->SetLabel(
        wxString::Format(
            _(
                "Errors: %llu    "
                "Warnings: %llu    "
                "Info: %llu"
            ),
            static_cast<unsigned long long>(
                errorCount
            ),
            static_cast<unsigned long long>(
                warningCount
            ),
            static_cast<unsigned long long>(
                infoCount
            )
        )
    );

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    m_summaryText->SetLabel(
        wxString::Format(
            _(
                "Positions: %llu\n"
                "Reference legs: %llu\n"
                "Student steps: %llu\n"
                "POI: %llu"
            ),
            static_cast<unsigned long long>(
                definition.solution
                    .positions
                    .size()
            ),
            static_cast<unsigned long long>(
                definition.solution
                    .legs
                    .size()
            ),
            static_cast<unsigned long long>(
                definition.steps.size()
            ),
            static_cast<unsigned long long>(
                definition.pois.size()
            )
        )
    );

    m_issueList->DeleteAllItems();

    if (validation.issues.empty()) {
        const long row =
            m_issueList->InsertItem(
                0,
                _("Info")
            );

        m_issueList->SetItem(
            row,
            1,
            wxString()
        );

        m_issueList->SetItem(
            row,
            2,
            _("No validation issues were found.")
        );
    } else {
        long row = 0;

        for (const DraftIssue& issue :
             validation.issues) {

            const long insertedRow =
                m_issueList->InsertItem(
                    row,
                    SeverityLabel(
                        issue.severity
                    )
                );

            m_issueList->SetItem(
                insertedRow,
                1,
                issue.path
            );

            m_issueList->SetItem(
                insertedRow,
                2,
                issue.message
            );

            ++row;
        }
    }

    Layout();
    Refresh();
}

}
