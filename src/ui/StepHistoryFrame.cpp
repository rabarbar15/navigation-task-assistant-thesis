#include "ui/StepHistoryFrame.h"

#include "navigation/CoordinateFormatter.h"

#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

namespace task {

StepHistoryFrame::StepHistoryFrame(wxWindow* parent)
    : wxFrame(parent,
              wxID_ANY,
              _("Step History"),
              wxDefaultPosition,
              wxSize(680, 520),
              wxCAPTION |
                  wxCLOSE_BOX |
                  wxRESIZE_BORDER |
                  wxFRAME_FLOAT_ON_PARENT)
{
    wxPanel* panel = new wxPanel(this);
    wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);

    wxStaticText* title = new wxStaticText(
        panel,
        wxID_ANY,
        _("Accepted Step History")
    );

    wxFont titleFont = title->GetFont();
    titleFont.SetWeight(wxFONTWEIGHT_BOLD);
    titleFont.SetPointSize(titleFont.GetPointSize() + 1);
    title->SetFont(titleFont);

    m_historyText = new wxTextCtrl(
        panel,
        wxID_ANY,
        _("No accepted steps yet."),
        wxDefaultPosition,
        wxDefaultSize,
        wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP
    );

    root->Add(title, 0, wxALL, 10);
    root->Add(m_historyText, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    panel->SetSizer(root);

    SetMinSize(wxSize(560, 420));
    Layout();
}

void StepHistoryFrame::SetHistory(
    const std::vector<AcceptedStepResult>& history)
{
    if (!m_historyText) {
        return;
    }

    m_historyText->SetValue(BuildHistoryText(history));
}

wxString StepHistoryFrame::BuildHistoryText(
    const std::vector<AcceptedStepResult>& history) const
{
    if (history.empty()) {
        return _("No accepted steps yet.");
    }

    wxString text;

    for (size_t i = 0; i < history.size(); ++i) {
        const AcceptedStepResult& result = history[i];

        if (!result.stepTitle.IsEmpty()) {
            text += wxString::Format(
                _("Step %lu - %s\n"),
                static_cast<unsigned long>(
                    i + 1
                ),
                result.stepTitle
            );
        } else {
            text += wxString::Format(
                _("Step %lu\n"),
                static_cast<unsigned long>(
                    i + 1
                )
            );
        }

        text += wxString::Format(
            _("  Step id: %s\n"),
            wxString::FromUTF8(
                result.stepId.c_str()
            )
        );

        text += wxString::Format(
            _("  Type: %s\n"),
            FormatStepType(result.stepType)
        );

        if (result.hasAcceptedPositionId) {
            text += wxString::Format(
                _("  Accepted position id: %s\n"),
                wxString::FromUTF8(result.acceptedPositionId.c_str())
            );
        }

        if (result.hasAcceptedPosition &&
            result.acceptedPosition.isValid) {

            const auto& point = result.acceptedPosition.point;

            text += wxString::Format(
                _("  Accepted position: %s\n"),
                CoordinateFormatter::FormatPositionDMM(
                    point.lat,
                    point.lon
                )
            );
        }

        if (result.hasAcceptedCalculationAnswers) {
            text += _("  Calculation answers:\n");

            for (const CalculationAnswer& answer :
                 result.acceptedCalculationAnswers) {

                const wxString label =
                    answer.label.IsEmpty()
                        ? wxString::FromUTF8(
                              answer.id.c_str()
                          )
                        : answer.label;

                if (answer.unit.IsEmpty()) {
                    text += wxString::Format(
                        "    %s: %.2f\n",
                        label,
                        answer.value
                    );
                } else {
                    text += wxString::Format(
                        "    %s: %.2f %s\n",
                        label,
                        answer.value,
                        answer.unit
                    );
                }
            }
        }

        if (result.hasAcceptedBearingObservation &&
            result.acceptedBearingObservation.isValid) {

            const BearingObservation& observation =
                result.acceptedBearingObservation;

            text += wxString::Format(
                _(
                    "  Navigation object: %s\n"
                ),
                wxString::FromUTF8(
                    observation.poiId.c_str()
                )
            );

            text += wxString::Format(
                wxString::FromUTF8(
                    "  Observed bearing: %.2f°\n"
                ),
                observation.observedBearingDeg
            );

            text += wxString::Format(
                wxString::FromUTF8(
                    "  Line course from object: %.2f°\n"
                ),
                observation.lineCourseDeg
            );

            text += wxString::Format(
                _("  Line origin: %s\n"),
                CoordinateFormatter::
                    FormatPositionDMM(
                        observation.origin.lat,
                        observation.origin.lon
                    )
            );

            text += wxString::Format(
                _("  Observation id: %s\n"),
                wxString::FromUTF8(
                    observation.id.c_str()
                )
            );
        }

        if (result.hasAcceptedLegId) {
            text += wxString::Format(
                _("  Accepted leg id: %s\n"),
                wxString::FromUTF8(result.acceptedLegId.c_str())
            );
        }

        if (result.hasAcceptedLeg &&
            result.acceptedLeg.isValid) {

            const Leg& leg = result.acceptedLeg;

            text += wxString::Format(
                wxString::FromUTF8("  Course: %.1f°\n"),
                leg.courseDeg
            );

            text += wxString::Format(
                _("  Distance: %.3f NM\n"),
                leg.distanceNm
            );

            if (leg.start.isValid) {
                text += wxString::Format(
                    _("  Start: %s\n"),
                    CoordinateFormatter::FormatPositionDMM(
                        leg.start.point.lat,
                        leg.start.point.lon
                    )
                );
            }

            if (leg.end.isValid) {
                text += wxString::Format(
                    _("  End: %s\n"),
                    CoordinateFormatter::FormatPositionDMM(
                        leg.end.point.lat,
                        leg.end.point.lon
                    )
                );
            }
        }

        if (result.hasLocalErrorNm) {
            text += wxString::Format(
                _("  Local error: %.3f NM\n"),
                result.localErrorNm
            );
        }

        if (result.hasGlobalErrorNm) {
            text += wxString::Format(
                _("  Global error: %.3f NM\n"),
                result.globalErrorNm
            );
        }

        if (result.acceptedAt.IsValid()) {
            text += wxString::Format(
                _("  Accepted at: %s\n"),
                result.acceptedAt.FormatISOCombined(' ')
            );
        }

        text += "\n";
    }

    return text;
}

wxString StepHistoryFrame::FormatStepType(TaskStepType type) const
{
    switch (type) {
        case TaskStepType::PositionMarker:
            return _("Position marker");

        case TaskStepType::DeadReckoningLeg:
            return _("Dead reckoning leg");

        case TaskStepType::BearingFix:
            return _("Bearing fix");

        case TaskStepType::BearingLine:
            return _("Bearing line");

        case TaskStepType::CalculationForm:
            return _("Calculation form");

        case TaskStepType::Summary:
            return _("Summary");

        case TaskStepType::None:
        default:
            return _("Unknown");
    }
}

}
