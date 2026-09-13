#include "taskcreator/pages/TaskNavigationPage.h"
#include "taskcreator/TaskCreatorController.h"
#include "taskcreator/pages/MagneticVariationEditor.h"
#include "taskcreator/pages/CompassDeviationEditor.h"
#include "taskcreator/pages/LeewayEditor.h"

#include <wx/choice.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <utility>

namespace taskcreator {

TaskNavigationPage::TaskNavigationPage(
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

void TaskNavigationPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Navigation")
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
                "Configure navigation data used by "
                "the task and its calculations."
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

    auto* timezoneBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Time zone")
        );

    auto* timezoneDescription =
        new wxStaticText(
            timezoneBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Select the time zone used by the task. "
                "The UTC offset is filled automatically "
                "and may be edited."
            )
        );

    timezoneDescription->Wrap(
        700
    );

    timezoneBox->Add(
        timezoneDescription,
        0,
        wxEXPAND | wxALL,
        10
    );

    auto* timezoneGrid =
        new wxFlexGridSizer(
            2,
            10,
            12
        );

    timezoneGrid->AddGrowableCol(
        0,
        1
    );

    timezoneGrid->Add(
        new wxStaticText(
            timezoneBox->GetStaticBox(),
            wxID_ANY,
            _("Time zone")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    timezoneGrid->Add(
        new wxStaticText(
            timezoneBox->GetStaticBox(),
            wxID_ANY,
            _("UTC offset")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_timezoneChoice =
        new wxChoice(
            timezoneBox->GetStaticBox(),
            wxID_ANY
        );

    m_timezoneChoice->SetMinSize(
        wxSize(430, -1)
    );

    ResetTimezoneOptions();

    timezoneGrid->Add(
        m_timezoneChoice,
        1,
        wxEXPAND
    );

    m_timezoneOffsetCtrl =
        new wxTextCtrl(
            timezoneBox->GetStaticBox(),
            wxID_ANY
        );

    m_timezoneOffsetCtrl->SetMinSize(
        wxSize(130, -1)
    );

    m_timezoneOffsetCtrl->SetMaxLength(
        6
    );

    m_timezoneOffsetCtrl->SetHint(
        _("+01:00")
    );

    timezoneGrid->Add(
        m_timezoneOffsetCtrl,
        0,
        wxEXPAND
    );

    timezoneBox->Add(
        timezoneGrid,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* timezoneHint =
        new wxStaticText(
            timezoneBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Offset format: +HH:MM or -HH:MM. "
                "Select 'No time zone' to omit this "
                "section from the task."
            )
        );

    wxFont timezoneHintFont =
        timezoneHint->GetFont();

    timezoneHintFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    timezoneHint->SetFont(
        timezoneHintFont
    );

    timezoneBox->Add(
        timezoneHint,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    rootSizer->Add(
        timezoneBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    m_magneticVariationEditor =
        new MagneticVariationEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_magneticVariationEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    m_compassDeviationEditor =
        new CompassDeviationEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_compassDeviationEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    m_leewayEditor =
        new LeewayEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_leewayEditor,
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

void TaskNavigationPage::BindEvents()
{
    m_timezoneChoice->Bind(
        wxEVT_CHOICE,
        &TaskNavigationPage::
            OnTimezoneSelected,
        this
    );

    m_timezoneOffsetCtrl->Bind(
        wxEVT_TEXT,
        &TaskNavigationPage::
            OnTimezoneOffsetChanged,
        this
    );
}

void TaskNavigationPage::ResetTimezoneOptions()
{
    m_timezoneOptions = {
        {
            wxString::FromUTF8("— No time zone —"),
            wxString(),
            wxString()
        },
        {
            wxString::FromUTF8("UTC — UTC+00:00"),
            "UTC",
            "+00:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/London — GMT "
                "(winter, UTC+00:00)"
    )
),
            "Europe/London",
            "+00:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/London — BST "
                "(summer, UTC+01:00)"
    )
),
            "Europe/London",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Warsaw — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Warsaw",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Warsaw — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Warsaw",
            "+02:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Berlin — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Berlin",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Berlin — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Berlin",
            "+02:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Amsterdam — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Amsterdam",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Amsterdam — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Amsterdam",
            "+02:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Paris — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Paris",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Paris — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Paris",
            "+02:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Copenhagen — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Copenhagen",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Copenhagen — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Copenhagen",
            "+02:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Oslo — CET "
                "(winter, UTC+01:00)"
    )
),
            "Europe/Oslo",
            "+01:00"
        },
        {
            wxGetTranslation(
    wxString::FromUTF8(
        "Europe/Oslo — CEST "
                "(summer, UTC+02:00)"
    )
),
            "Europe/Oslo",
            "+02:00"
        }
    };

    if (!m_timezoneChoice) {
        return;
    }

    m_timezoneChoice->Clear();

    for (const TimezoneOption& option :
         m_timezoneOptions) {

        m_timezoneChoice->Append(
            option.label
        );
    }
}

int TaskNavigationPage::FindTimezoneOption(
    const wxString& name,
    const wxString& offset
) const
{
    for (std::size_t index = 0;
         index < m_timezoneOptions.size();
         ++index) {

        const TimezoneOption& option =
            m_timezoneOptions[index];

        if (option.name == name &&
            option.offset == offset) {

            return static_cast<int>(
                index
            );
        }
    }

    return wxNOT_FOUND;
}

void TaskNavigationPage::LoadFromDraft()
{
    m_loading = true;

    ResetTimezoneOptions();

    const task::TaskTimezone& timezone =
        m_controller
            .GetDefinition()
            .navigation
            .timezone;

    int selection = 0;

    if (timezone.isValid) {
        selection =
            FindTimezoneOption(
                timezone.name,
                timezone.offset
            );

        if (selection == wxNOT_FOUND) {
            TimezoneOption importedOption;

            importedOption.label =
                wxString::Format(wxString::FromUTF8("%s — imported (%s)"),
                    timezone.name.c_str(),
                    timezone.offset.c_str()
                );

            importedOption.name =
                timezone.name;

            importedOption.offset =
                timezone.offset;

            m_timezoneOptions.push_back(
                importedOption
            );

            m_timezoneChoice->Append(
                importedOption.label
            );

            selection =
                static_cast<int>(
                    m_timezoneOptions.size() - 1
                );
        }
    }

    m_timezoneChoice->SetSelection(
        selection
    );

    if (timezone.isValid) {
        m_timezoneOffsetCtrl->ChangeValue(
            timezone.offset
        );
    } else {
        m_timezoneOffsetCtrl->ChangeValue(
            wxString()
        );
    }

    UpdateTimezoneControlsState();

    if (m_magneticVariationEditor) {
        m_magneticVariationEditor
            ->LoadFromDraft();
    }

    if (m_compassDeviationEditor) {
        m_compassDeviationEditor
            ->LoadFromDraft();
    }

    if (m_leewayEditor) {
        m_leewayEditor
            ->LoadFromDraft();
    }

    m_loading = false;

    Layout();
    FitInside();
}

void TaskNavigationPage::OnTimezoneSelected(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selection =
        m_timezoneChoice->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_timezoneOptions.size()
            )) {

        event.Skip();
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    task::TaskTimezone& timezone =
        definition.navigation.timezone;

    if (selection == 0) {
        timezone =
            task::TaskTimezone{};

        m_timezoneOffsetCtrl->ChangeValue(
            wxString()
        );
    } else {
        const TimezoneOption& option =
            m_timezoneOptions[
                static_cast<std::size_t>(
                    selection
                )
            ];

        timezone.name =
            option.name;

        timezone.offset =
            option.offset;

        timezone.isValid =
            true;

        m_timezoneOffsetCtrl->ChangeValue(
            option.offset
        );
    }

    UpdateTimezoneControlsState();

    if (m_onDraftChanged) {
        m_onDraftChanged();
    }

    event.Skip();
}

void TaskNavigationPage::
OnTimezoneOffsetChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selection =
        m_timezoneChoice->GetSelection();

    if (selection <= 0 ||
        selection >=
            static_cast<int>(
                m_timezoneOptions.size()
            )) {

        event.Skip();
        return;
    }

    const TimezoneOption& option =
        m_timezoneOptions[
            static_cast<std::size_t>(
                selection
            )
        ];

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    task::TaskTimezone& timezone =
        definition.navigation.timezone;

    timezone.name =
        option.name;

    timezone.offset =
        m_timezoneOffsetCtrl->GetValue();

    timezone.isValid =
        true;

    if (m_onDraftChanged) {
        m_onDraftChanged();
    }

    event.Skip();
}

void TaskNavigationPage::
UpdateTimezoneControlsState()
{
    if (!m_timezoneChoice ||
        !m_timezoneOffsetCtrl) {

        return;
    }

    const bool enabled =
        m_timezoneChoice->GetSelection() > 0;

    m_timezoneOffsetCtrl->Enable(
        enabled
    );
}

}
