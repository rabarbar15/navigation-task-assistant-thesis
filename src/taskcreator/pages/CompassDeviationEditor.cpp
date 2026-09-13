#include "taskcreator/pages/CompassDeviationEditor.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <cmath>
#include <utility>

namespace taskcreator {

namespace {

wxString FormatDeviation(
    double value
)
{
    wxString result =
        wxString::Format(
            "%.3f",
            value
        );

    while (
        result.Contains(".") &&
        result.EndsWith("0")
    ) {
        result.RemoveLast();
    }

    if (result.EndsWith(".")) {
        result.RemoveLast();
    }

    return result;
}

int HeadingForIndex(
    std::size_t index
)
{
    return static_cast<int>(
        index * 10
    );
}

}

CompassDeviationEditor::
CompassDeviationEditor(
    wxWindow* parent,
    TaskCreatorController& controller,
    std::function<void()> onDraftChanged
)
    : wxPanel(
          parent,
          wxID_ANY
      ),
      m_controller(controller),
      m_onDraftChanged(
          std::move(onDraftChanged)
      )
{
    BuildUi();
    BindEvents();
    LoadFromDraft();
}

void CompassDeviationEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Compass deviation table")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            wxGetTranslation(
    wxString::FromUTF8(
        "Enter compass deviation values for "
                "headings from 0° to 350°. "
                "Leave a field empty to omit that heading."
    )
)
        );

    description->Wrap(
        700
    );

    sectionBox->Add(
        description,
        0,
        wxEXPAND | wxALL,
        10
    );

    auto* tableSizer =
        new wxFlexGridSizer(
            4,
            6,
            14
        );

    tableSizer->AddGrowableCol(
        1,
        1
    );

    tableSizer->AddGrowableCol(
        3,
        1
    );

    const wxString headings[] = {
        _("Heading"),
        wxString::FromUTF8("Deviation (°)"),
        _("Heading"),
        wxString::FromUTF8("Deviation (°)")
    };

    for (const wxString& heading :
         headings) {

        auto* header =
            new wxStaticText(
                sectionBox->GetStaticBox(),
                wxID_ANY,
                heading
            );

        wxFont headerFont =
            header->GetFont();

        headerFont.SetWeight(
            wxFONTWEIGHT_BOLD
        );

        header->SetFont(
            headerFont
        );

        tableSizer->Add(
            header,
            0,
            wxALIGN_CENTER_VERTICAL
        );
    }

    for (std::size_t row = 0;
         row < 18;
         ++row) {

        const std::size_t leftIndex =
            row;

        const std::size_t rightIndex =
            row + 18;

        const auto addHeadingField =
            [this,
             sectionBox,
             tableSizer](
                std::size_t index
            ) {
                const int heading =
                    HeadingForIndex(index);

                tableSizer->Add(
                    new wxStaticText(
                        sectionBox->GetStaticBox(),
                        wxID_ANY,
                        wxString::Format(wxString::FromUTF8("%d°"),
                            heading
                        )
                    ),
                    0,
                    wxALIGN_CENTER_VERTICAL
                );

                auto* control =
                    new wxTextCtrl(
                        sectionBox->GetStaticBox(),
                        wxID_ANY
                    );

                control->SetHint(
                    _("e.g. -2.5")
                );

                control->SetMinSize(
                    wxSize(110, -1)
                );

                m_deviationCtrls[index] =
                    control;

                tableSizer->Add(
                    control,
                    1,
                    wxEXPAND
                );
            };

        addHeadingField(
            leftIndex
        );

        addHeadingField(
            rightIndex
        );
    }

    sectionBox->Add(
        tableSizer,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* hintText =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Use negative values for west deviation "
                "and positive values for east deviation."
            )
        );

    wxFont hintFont =
        hintText->GetFont();

    hintFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    hintText->SetFont(
        hintFont
    );

    sectionBox->Add(
        hintText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    rootSizer->Add(
        sectionBox,
        0,
        wxEXPAND
    );

    SetSizer(
        rootSizer
    );
}

void CompassDeviationEditor::BindEvents()
{
    for (wxTextCtrl* control :
         m_deviationCtrls) {

        if (!control) {
            continue;
        }

        control->Bind(
            wxEVT_TEXT,
            &CompassDeviationEditor::
                OnValueChanged,
            this
        );
    }
}

void CompassDeviationEditor::LoadFromDraft()
{
    m_loading = true;

    for (wxTextCtrl* control :
         m_deviationCtrls) {

        if (control) {
            control->ChangeValue(
                wxString()
            );
        }
    }

    const auto& table =
        m_controller
            .GetDefinition()
            .navigation
            .compassDeviationTable;

    for (const task::CompassDeviationEntry&
         entry : table) {

        const double roundedHeading =
            std::round(
                entry.headingDeg / 10.0
            ) * 10.0;

        if (std::fabs(
                entry.headingDeg -
                roundedHeading
            ) > 1e-6) {

            continue;
        }

        const int heading =
            static_cast<int>(
                std::lround(
                    roundedHeading
                )
            );

        if (heading < 0 ||
            heading >= 360 ||
            heading % 10 != 0) {

            continue;
        }

        const std::size_t index =
            static_cast<std::size_t>(
                heading / 10
            );

        m_deviationCtrls[index]
            ->ChangeValue(
                FormatDeviation(
                    entry.deviationDeg
                )
            );
    }

    m_loading = false;

    Layout();
}

void CompassDeviationEditor::
OnValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    UpdateDefinitionFromControls();
    NotifyDraftChanged();

    event.Skip();
}

void CompassDeviationEditor::
UpdateDefinitionFromControls()
{
    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& table =
        definition.navigation
            .compassDeviationTable;

    table.clear();
    table.reserve(
        kHeadingCount
    );

    for (std::size_t index = 0;
         index < kHeadingCount;
         ++index) {

        wxTextCtrl* control =
            m_deviationCtrls[index];

        if (!control) {
            continue;
        }

        wxString valueText =
            control->GetValue();

        valueText.Trim(true);
        valueText.Trim(false);

        if (valueText.IsEmpty()) {
            continue;
        }

        valueText.Replace(
            ",",
            "."
        );

        double deviation = 0.0;

        if (!valueText.ToDouble(
                &deviation
            )) {

            continue;
        }

        task::CompassDeviationEntry entry;

        entry.headingDeg =
            static_cast<double>(
                HeadingForIndex(index)
            );

        entry.deviationDeg =
            deviation;

        table.push_back(
            entry
        );
    }
}

void CompassDeviationEditor::
NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
