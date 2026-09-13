#include "taskcreator/pages/LeewayEditor.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

#include <array>
#include <utility>

namespace taskcreator {

namespace {

struct LeewayRowDefinition {
    wxString label;
    double defaultMinDeg;
    double defaultMaxDeg;
    double defaultValueDeg;
};

const std::array<LeewayRowDefinition, 4>
    kRowDefinitions = {{
        {
            _("Close-hauled"),
            0.0,
            45.0,
            8.0
        },
        {
            _("Beam reach"),
            45.0,
            90.0,
            5.0
        },
        {
            _("Broad reach"),
            90.0,
            135.0,
            3.0
        },
        {
            _("Running"),
            135.0,
            180.0,
            0.0
        }
    }};

wxSpinCtrlDouble* CreateAngleControl(
    wxWindow* parent,
    double value
)
{
    auto* control =
        new wxSpinCtrlDouble(
            parent,
            wxID_ANY
        );

    control->SetRange(
        0.0,
        180.0
    );

    control->SetIncrement(
        1.0
    );

    control->SetDigits(
        1
    );

    control->SetValue(
        value
    );

    control->SetMinSize(
        wxSize(100, -1)
    );

    return control;
}

wxSpinCtrlDouble* CreateLeewayControl(
    wxWindow* parent,
    double value
)
{
    auto* control =
        new wxSpinCtrlDouble(
            parent,
            wxID_ANY
        );

    control->SetRange(
        0.0,
        90.0
    );

    control->SetIncrement(
        0.1
    );

    control->SetDigits(
        1
    );

    control->SetValue(
        value
    );

    control->SetMinSize(
        wxSize(100, -1)
    );

    return control;
}

}

LeewayEditor::LeewayEditor(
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

void LeewayEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Leeway")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define the leeway magnitude used for each "
                "point of sail. The wind side determines the "
                "correction direction. All four ranges are required."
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

    auto* grid =
        new wxFlexGridSizer(
            4,
            6,
            12
        );

    grid->AddGrowableCol(
        0,
        1
    );

    const std::array<wxString, 4> headers = {{
        _("Point of sail"),
        wxString::FromUTF8("Min angle (°)"),
        wxString::FromUTF8("Max angle (°)"),
        wxString::FromUTF8("Leeway (°)")
    }};

    for (const wxString& text : headers) {
        auto* header =
            new wxStaticText(
                sectionBox->GetStaticBox(),
                wxID_ANY,
                text
            );

        wxFont font =
            header->GetFont();

        font.SetWeight(
            wxFONTWEIGHT_BOLD
        );

        header->SetFont(
            font
        );

        grid->Add(
            header,
            0,
            wxALIGN_CENTER_VERTICAL
        );
    }

    for (std::size_t index = 0;
         index < kRangeCount;
         ++index) {

        const LeewayRowDefinition&
            definition =
                kRowDefinitions[index];

        RowControls& row =
            m_rows[index];

        grid->Add(
            new wxStaticText(
                sectionBox->GetStaticBox(),
                wxID_ANY,
                definition.label
            ),
            0,
            wxALIGN_CENTER_VERTICAL
        );

        row.minDeg =
            CreateAngleControl(
                sectionBox->GetStaticBox(),
                definition.defaultMinDeg
            );

        grid->Add(
            row.minDeg,
            0,
            wxEXPAND
        );

        row.maxDeg =
            CreateAngleControl(
                sectionBox->GetStaticBox(),
                definition.defaultMaxDeg
            );

        grid->Add(
            row.maxDeg,
            0,
            wxEXPAND
        );

        row.valueDeg =
            CreateLeewayControl(
                sectionBox->GetStaticBox(),
                definition.defaultValueDeg
            );

        grid->Add(
            row.valueDeg,
            0,
            wxEXPAND
        );
    }

    sectionBox->Add(
        grid,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* hint =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            wxGetTranslation(
    wxString::FromUTF8(
        "Angle ranges must remain between "
                "0° and 180° and must not overlap."
    )
)
        );

    wxFont hintFont =
        hint->GetFont();

    hintFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    hint->SetFont(
        hintFont
    );

    sectionBox->Add(
        hint,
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

void LeewayEditor::BindEvents()
{
    for (std::size_t index = 0;
         index < kRangeCount;
         ++index) {

        RowControls& row =
            m_rows[index];

        const auto bindValueControl =
            [this, index](
                wxSpinCtrlDouble* control
            ) {
                control->Bind(
                    wxEVT_TEXT,
                    [this, index](
                        wxCommandEvent& event
                    ) {
                        OnRowValueChanged(
                            index,
                            event
                        );
                    }
                );
            };

        bindValueControl(
            row.minDeg
        );

        bindValueControl(
            row.maxDeg
        );

        bindValueControl(
            row.valueDeg
        );
    }
}

void LeewayEditor::LoadFromDraft()
{
    m_loading = true;

    const task::LeewayData& leeway =
        m_controller
            .GetDefinition()
            .navigation
            .leeway;

    const std::array<
        const task::LeewayRange*,
        kRangeCount
    > ranges = {{
        &leeway.closeHauled,
        &leeway.beamReach,
        &leeway.broadReach,
        &leeway.running
    }};

    for (std::size_t index = 0;
         index < kRangeCount;
         ++index) {

        const task::LeewayRange& range =
            *ranges[index];

        const LeewayRowDefinition&
            defaults =
                kRowDefinitions[index];

        RowControls& row =
            m_rows[index];

        row.minDeg->SetValue(
            range.isValid
                ? range.minDeg
                : defaults.defaultMinDeg
        );

        row.maxDeg->SetValue(
            range.isValid
                ? range.maxDeg
                : defaults.defaultMaxDeg
        );

        row.valueDeg->SetValue(
            range.isValid
                ? range.valueDeg
                : defaults.defaultValueDeg
        );

        UpdateRangeFromControls(
            index
        );
    }

    m_loading = false;

    Layout();
}

void LeewayEditor::OnRowValueChanged(
    std::size_t index,
    wxCommandEvent& event
)
{
    if (m_loading ||
        index >= kRangeCount) {

        event.Skip();
        return;
    }

    UpdateRangeFromControls(
        index
    );

    NotifyDraftChanged();

    event.Skip();
}

void LeewayEditor::UpdateRangeFromControls(
    std::size_t index
)
{
    if (index >= kRangeCount) {
        return;
    }

    task::LeewayData& leeway =
        m_controller
            .EditDefinition()
            .navigation
            .leeway;

    std::array<
        task::LeewayRange*,
        kRangeCount
    > ranges = {{
        &leeway.closeHauled,
        &leeway.beamReach,
        &leeway.broadReach,
        &leeway.running
    }};

    task::LeewayRange& range =
        *ranges[index];

    const RowControls& row =
        m_rows[index];

    range.minDeg =
        row.minDeg->GetValue();

    range.maxDeg =
        row.maxDeg->GetValue();

    range.valueDeg =
        row.valueDeg->GetValue();

    range.isValid = true;
}

void LeewayEditor::NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
