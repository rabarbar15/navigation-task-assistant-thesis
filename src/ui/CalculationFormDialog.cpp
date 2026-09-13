#include "ui/CalculationFormDialog.h"

#include <cmath>

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/statline.h>

namespace task {

CalculationFormDialog::CalculationFormDialog(
    wxWindow* parent,
    const TaskStep& step
)
    : wxDialog(
          parent,
          wxID_ANY,
          wxString::FromUTF8("Calculation form"),
          wxDefaultPosition,
          wxDefaultSize,
          wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER
      )
{
    wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);

    wxStaticText* title = new wxStaticText(
        this,
        wxID_ANY,
        step.title
    );

    wxFont titleFont = title->GetFont();
    titleFont.SetWeight(wxFONTWEIGHT_BOLD);
    titleFont.SetPointSize(titleFont.GetPointSize() + 1);
    title->SetFont(titleFont);

    root->Add(
        title,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    if (!step.instruction.IsEmpty()) {
        wxStaticText* instruction = new wxStaticText(
            this,
            wxID_ANY,
            step.instruction
        );

        instruction->Wrap(420);

        root->Add(
            instruction,
            0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
            12
        );
    }

    wxStaticText* info = new wxStaticText(
        this,
        wxID_ANY,
        wxString::FromUTF8(
            "Enter the calculated values:"
        )
    );

    root->Add(
        info,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    wxFlexGridSizer* formGrid = new wxFlexGridSizer(
        3,
        8,
        8
    );

    formGrid->AddGrowableCol(1, 1);

    for (const CalculationExpectedValue& expected : step.expectedValues) {
        wxStaticText* label = new wxStaticText(
            this,
            wxID_ANY,
            expected.label
        );

        wxTextCtrl* input = new wxTextCtrl(
            this,
            wxID_ANY,
            wxEmptyString,
            wxDefaultPosition,
            wxSize(120, -1)
        );

        wxStaticText* unit = new wxStaticText(
            this,
            wxID_ANY,
            expected.unit
        );

        formGrid->Add(
            label,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        formGrid->Add(
            input,
            1,
            wxEXPAND
        );

        formGrid->Add(
            unit,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        FieldControl field;
        field.id = expected.id;
        field.label = expected.label;
        field.unit = expected.unit;
        field.textCtrl = input;

        m_fields.push_back(field);
    }

    root->Add(
        formGrid,
        0,
        wxEXPAND | wxALL,
        12
    );

    wxStaticLine* separator = new wxStaticLine(
        this,
        wxID_ANY
    );

    root->Add(
        separator,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    wxStdDialogButtonSizer* buttonSizer = new wxStdDialogButtonSizer();

    m_errorText = new wxStaticText(
        this,
        wxID_ANY,
        wxEmptyString
    );

    wxButton* okButton = new wxButton(
        this,
        wxID_OK,
        wxString::FromUTF8("Check Answers")
    );

    wxButton* cancelButton = new wxButton(
        this,
        wxID_CANCEL,
        _("Cancel")
    );

    m_errorText->SetForegroundColour(wxColour(255, 150, 120));
    m_errorText->Wrap(420);

    root->Add(
        m_errorText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        12
    );

    buttonSizer->AddButton(okButton);
    buttonSizer->AddButton(cancelButton);
    buttonSizer->Realize();

    root->Add(
        buttonSizer,
        0,
        wxEXPAND | wxALL,
        12
    );

    SetSizerAndFit(root);

    const wxSize fittedSize =
        GetSize();

    const int initialWidth =
        FromDIP(560);

    SetMinSize(
        wxSize(
            initialWidth,
            fittedSize.GetHeight()
        )
    );

    SetSize(
        wxSize(
            initialWidth,
            fittedSize.GetHeight()
        )
    );

    CentreOnParent();
}

std::vector<CalculationAnswer> CalculationFormDialog::GetAnswers() const
{
    std::vector<CalculationAnswer> answers;

    for (const FieldControl& field : m_fields) {
        CalculationAnswer answer;
        answer.id = field.id;
        answer.label = field.label;
        answer.unit = field.unit;
        answer.value = 0.0;
        answer.isValid = false;

        if (field.textCtrl) {
            wxString text =
                field.textCtrl->GetValue();

            text.Trim(true);
            text.Trim(false);

            double parsedValue = 0.0;

            bool parsed =
                text.ToDouble(&parsedValue);

            if (!parsed) {
                wxString normalized = text;
                normalized.Replace(",", ".");

                parsed =
                    normalized.ToDouble(
                        &parsedValue
                    );
            }

            if (
                parsed &&
                std::isfinite(parsedValue)
            ) {
                answer.value = parsedValue;
                answer.isValid = true;
            }
        }

        answers.push_back(answer);
    }

    return answers;
}

void CalculationFormDialog::SetAnswers(
    const std::vector<CalculationAnswer>& answers
)
{
    for (FieldControl& field : m_fields) {
        if (!field.textCtrl) {
            continue;
        }

        field.textCtrl->Clear();

        for (const CalculationAnswer& answer :
             answers) {

            if (
                answer.id != field.id ||
                !answer.isValid
            ) {
                continue;
            }

            field.textCtrl->SetValue(
                wxString::Format(
                    "%.10g",
                    answer.value
                )
            );

            break;
        }
    }
}

void CalculationFormDialog::SetErrorMessage(const wxString& message)
{
    if (!m_errorText) {
        return;
    }

    m_errorText->SetLabel(message);
    m_errorText->Wrap(420);
    m_errorText->InvalidateBestSize();

    Layout();
    Fit();
}

}