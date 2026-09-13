#include "taskcreator/dialogs/NavigationCalculationDialog.h"

#include "taskcreator/navigation/NavigationValueSolver.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/font.h>
#include <wx/intl.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <cmath>
#include <optional>

namespace taskcreator {

NavigationCalculationDialog::
NavigationCalculationDialog(
    wxWindow* parent,
    const wxString& startLabel,
    const std::string& startPositionId,
    const task::GeoPoint& startPoint
)
    : wxDialog(
          parent,
          wxID_ANY,
          _("Calculate navigation values"),
          wxDefaultPosition,
          wxDefaultSize,
          wxDEFAULT_DIALOG_STYLE |
              wxRESIZE_BORDER
      ),
      m_startPoint(startPoint)
{
    BuildUi(
        startLabel,
        startPositionId
    );

    BindEvents();

    CentreOnParent();
}

void NavigationCalculationDialog::
SetKnownEndPositions(
    const std::vector<
        NavigationKnownPositionOption
    >& positions
)
{
    m_knownEndPositions =
        positions;

    m_knownEndChoice->Clear();

    m_knownEndChoice->Append(
        _("Not specified")
    );

    for (const auto& option :
         m_knownEndPositions) {

        wxString text =
            option.label;

        if (text.IsEmpty()) {
            text =
                wxString::FromUTF8(
                    option.id.c_str()
                );
        }
        else {
            text +=
                wxString::Format(
                    " [%s]",
                    wxString::FromUTF8(
                        option.id.c_str()
                    ).c_str()
                );
        }

        m_knownEndChoice->Append(
            text
        );
    }

    m_knownEndChoice->SetSelection(
        0
    );

    InvalidateCalculation(
        _(
            "Values changed. Press Calculate again."
        )
    );
}

void NavigationCalculationDialog::BuildUi(
    const wxString& startLabel,
    const std::string& startPositionId
)
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* startText =
        new wxStaticText(
            this,
            wxID_ANY,
            wxString::Format(
                _(
                    "Start: %s [%s]\n"
                    "Latitude: %.6f   Longitude: %.6f"
                ),
                startLabel.c_str(),
                wxString::FromUTF8(
                    startPositionId.c_str()
                ).c_str(),
                m_startPoint.lat,
                m_startPoint.lon
            )
        );

    rootSizer->Add(
        startText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        12
    );

    auto* hintText =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Enter only the values known from the "
                "task. Missing distance, SOG or duration "
                "will be calculated when enough data "
                "is available."
            )
        );

    hintText->Wrap(500);

    rootSizer->Add(
        hintText,
        0,
        wxEXPAND | wxALL,
        12
    );

    auto* grid =
        new wxFlexGridSizer(
            2,
            8,
            12
        );

    grid->AddGrowableCol(
        1,
        1
    );

    auto addField =
        [this, grid](
            const wxString& label,
            const wxString& hint
        ) -> wxTextCtrl* {

            grid->Add(
                new wxStaticText(
                    this,
                    wxID_ANY,
                    label
                ),
                0,
                wxALIGN_CENTER_VERTICAL
            );

            auto* control =
                new wxTextCtrl(
                    this,
                    wxID_ANY
                );

            control->SetHint(
                hint
            );

            grid->Add(
                control,
                1,
                wxEXPAND
            );

            return control;
        };

    grid->Add(
        new wxStaticText(
            this,
            wxID_ANY,
            _("Known end position")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_knownEndChoice =
        new wxChoice(
            this,
            wxID_ANY
        );

    m_knownEndChoice->Append(
        _("Not specified")
    );

    m_knownEndChoice->SetSelection(
        0
    );

    grid->Add(
        m_knownEndChoice,
        1,
        wxEXPAND
    );

    m_courseCtrl =
        addField(
            _("Course over ground (deg)"),
            _("e.g. 320")
        );

    m_distanceCtrl =
        addField(
            _("Distance (NM)"),
            _("optional")
        );

    m_sogCtrl =
        addField(
            _("Speed over ground (kn)"),
            _("optional")
        );

    m_durationCtrl =
        addField(
            _("Duration"),
            _("hh:mm or decimal hours")
        );

    m_labelCtrl =
        addField(
            _("New position label"),
            _("e.g. PZ 1536")
        );

    m_labelCtrl->ChangeValue(
        _("Calculated reference position")
    );

    rootSizer->Add(
        grid,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    m_createLegCheckBox =
        new wxCheckBox(
            this,
            wxID_ANY,
            _("Also create reference leg")
        );

    m_createLegCheckBox->SetValue(
        true
    );

    rootSizer->Add(
        m_createLegCheckBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    auto* resultTitle =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Calculated values")
        );

    wxFont resultTitleFont =
        resultTitle->GetFont();

    resultTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    resultTitle->SetFont(
        resultTitleFont
    );

    rootSizer->Add(
        resultTitle,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        12
    );

    m_resultText =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Enter known values and press Calculate."
            )
        );

    m_resultText->SetMinSize(
        wxSize(460, 90)
    );

    rootSizer->Add(
        m_resultText,
        0,
        wxEXPAND | wxALL,
        12
    );

    auto* actionsSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    auto* calculateButton =
        new wxButton(
            this,
            wxID_ANY,
            _("Calculate")
        );

    auto* cancelButton =
        new wxButton(
            this,
            wxID_CANCEL,
            _("Cancel")
        );

    m_createButton =
        new wxButton(
            this,
            wxID_OK,
            _("Create position")
        );

    m_createButton->Enable(
        false
    );

    calculateButton->SetDefault();

    actionsSizer->Add(
        calculateButton,
        0,
        wxRIGHT,
        8
    );

    actionsSizer->AddStretchSpacer(
        1
    );

    actionsSizer->Add(
        cancelButton,
        0,
        wxRIGHT,
        8
    );

    actionsSizer->Add(
        m_createButton,
        0
    );

    rootSizer->Add(
        actionsSizer,
        0,
        wxEXPAND | wxALL,
        12
    );

    SetSizerAndFit(
        rootSizer
    );

    SetMinSize(
        GetSize()
    );

    calculateButton->Bind(
        wxEVT_BUTTON,
        &NavigationCalculationDialog::
            OnCalculate,
        this
    );
}

void NavigationCalculationDialog::BindEvents()
{
    m_knownEndChoice->Bind(
        wxEVT_CHOICE,
        &NavigationCalculationDialog::
            OnInputChanged,
        this
    );

    m_courseCtrl->Bind(
        wxEVT_TEXT,
        &NavigationCalculationDialog::
            OnInputChanged,
        this
    );

    m_distanceCtrl->Bind(
        wxEVT_TEXT,
        &NavigationCalculationDialog::
            OnInputChanged,
        this
    );

    m_sogCtrl->Bind(
        wxEVT_TEXT,
        &NavigationCalculationDialog::
            OnInputChanged,
        this
    );

    m_durationCtrl->Bind(
        wxEVT_TEXT,
        &NavigationCalculationDialog::
            OnInputChanged,
        this
    );
}

void NavigationCalculationDialog::OnInputChanged(
    wxCommandEvent& event
)
{
    InvalidateCalculation(
        _(
            "Values changed. Press Calculate again."
        )
    );

    event.Skip();
}

void NavigationCalculationDialog::OnCalculate(
    wxCommandEvent&
)
{
    m_hasCalculatedPosition =
        false;

    m_existingEndPositionId.clear();

    m_createButton->Enable(
        false
    );

    bool hasCourse = false;
    bool hasDistance = false;
    bool hasSog = false;
    bool hasDuration = false;

    double course = 0.0;
    double distance = 0.0;
    double sog = 0.0;
    double durationHours = 0.0;

    if (!ReadOptionalDouble(
            m_courseCtrl,
            hasCourse,
            course
        ) ||
        !ReadOptionalDouble(
            m_distanceCtrl,
            hasDistance,
            distance
        ) ||
        !ReadOptionalDouble(
            m_sogCtrl,
            hasSog,
            sog
        ) ||
        !ReadDuration(
            m_durationCtrl,
            hasDuration,
            durationHours
        )) {

        m_resultText->SetLabel(
            _(
                "One or more values have an "
                "invalid format."
            )
        );

        Layout();
        return;
    }

    NavigationValueInput input;

    input.startPoint =
        m_startPoint;

    std::string selectedKnownEndPositionId;

    const int knownEndSelection =
        m_knownEndChoice->GetSelection();

    if (knownEndSelection > 0) {
        const std::size_t optionIndex =
            static_cast<std::size_t>(
                knownEndSelection - 1
            );

        if (optionIndex >=
            m_knownEndPositions.size()) {

            m_resultText->SetLabel(
                _(
                    "Invalid known end position."
                )
            );

            Layout();
            return;
        }

        const auto& option =
            m_knownEndPositions[
                optionIndex
            ];

        input.endPoint =
            option.point;

        selectedKnownEndPositionId =
            option.id;
    }

    if (hasCourse) {
        input.courseDeg =
            course;
    }

    if (hasDistance) {
        input.distanceNm =
            distance;
    }

    if (hasSog) {
        input.speedOverGroundKn =
            sog;
    }

    if (hasDuration) {
        input.durationHours =
            durationHours;
    }

    const NavigationValueResult result =
        NavigationValueSolver::Solve(
            input
        );

    switch (result.error) {
    case NavigationValueError::InvalidCourse:
        m_resultText->SetLabel(
            _(
                "Course over ground must be "
                "between 0 and less than "
                "360 degrees."
            )
        );
        Layout();
        return;

    case NavigationValueError::InvalidDistance:
        m_resultText->SetLabel(
            _(
                "Distance must be greater "
                "than zero."
            )
        );
        Layout();
        return;

    case NavigationValueError::
        InvalidSpeedOverGround:

        m_resultText->SetLabel(
            _(
                "Speed over ground must be "
                "greater than zero."
            )
        );
        Layout();
        return;

    case NavigationValueError::InvalidDuration:
        m_resultText->SetLabel(
            _(
                "Duration must be greater "
                "than zero."
            )
        );
        Layout();
        return;

    case NavigationValueError::
        InvalidEndPosition:

        m_resultText->SetLabel(
            _(
                "The selected end position "
                "is invalid."
            )
        );

        Layout();
        return;

    case NavigationValueError::
        InconsistentGeometryValues:

        m_resultText->SetLabel(
            wxString::Format(
                _(
                    "Inconsistent geometry.\n\n"
                    "Selected positions imply:\n"
                    "COG: %.2f deg\n"
                    "Distance: %.3f NM\n\n"
                    "Check the entered COG or "
                    "distance."
                ),
                result.geometryExpectedCourseDeg,
                result.geometryExpectedDistanceNm
            )
        );

        Layout();
        Fit();
        return;

    case NavigationValueError::
        InconsistentMotionValues:

        m_resultText->SetLabel(
            wxString::Format(
                _(
                    "Inconsistent values.\n\n"
                    "Entered distance: %.3f NM\n"
                    "Distance from SOG and "
                    "duration: %.3f NM\n"
                    "Difference: %.3f NM\n\n"
                    "Check distance, SOG or "
                    "duration."
                ),
                distance,
                result
                    .consistencyExpectedDistanceNm,
                result
                    .consistencyDifferenceNm
            )
        );

        Layout();
        Fit();
        return;

    case NavigationValueError::
        InvalidCalculatedPosition:

        m_resultText->SetLabel(
            _(
                "The calculated position "
                "is invalid."
            )
        );

        Layout();
        return;

    case NavigationValueError::None:
        break;
    }

    if (!hasCourse &&
        result.courseDeg.has_value()) {

        m_courseCtrl->ChangeValue(
            wxString::Format(
                "%.2f",
                *result.courseDeg
            )
        );
    }

    if (!hasDistance &&
        result.distanceNm.has_value()) {

        m_distanceCtrl->ChangeValue(
            wxString::Format(
                "%.3f",
                *result.distanceNm
            )
        );
    }

    if (!hasSog &&
        result.speedOverGroundKn.has_value()) {

        m_sogCtrl->ChangeValue(
            wxString::Format(
                "%.3f",
                *result.speedOverGroundKn
            )
        );
    }

    if (!hasDuration &&
        result.durationHours.has_value()) {

        m_durationCtrl->ChangeValue(
            FormatDuration(
                *result.durationHours
            )
        );
    }

    const wxString courseText =
        result.courseDeg.has_value()
            ? wxString::Format(
                  "%.2f deg",
                  *result.courseDeg
              )
            : wxString::FromUTF8("—");

    const wxString distanceText =
        result.distanceNm.has_value()
            ? wxString::Format(
                  "%.3f NM",
                  *result.distanceNm
              )
            : wxString::FromUTF8("—");

    const wxString sogText =
        result.speedOverGroundKn.has_value()
            ? wxString::Format(
                  "%.3f kn",
                  *result.speedOverGroundKn
              )
            : wxString::FromUTF8("—");

    const wxString durationText =
        result.durationHours.has_value()
            ? FormatDuration(
                  *result.durationHours
              )
            : wxString::FromUTF8("—");

    wxString endText =
        _(
            "not enough data "
            "(COG and distance required)"
        );

    if (result.endPoint.has_value()) {
        m_calculatedCourseDeg =
            *result.courseDeg;

        m_calculatedDistanceNm =
            *result.distanceNm;

        m_calculatedPoint =
            *result.endPoint;

        m_hasCalculatedPosition =
            true;

        m_existingEndPositionId =
            selectedKnownEndPositionId;

        m_createButton->Enable(
            true
        );

        endText =
            wxString::Format(
                "%.6f, %.6f",
                m_calculatedPoint.lat,
                m_calculatedPoint.lon
            );
    }

    m_resultText->SetLabel(
        wxString::Format(
            _(
                "COG: %s\n"
                "Distance: %s\n"
                "SOG: %s\n"
                "Duration: %s\n"
                "End position: %s"
            ),
            courseText.c_str(),
            distanceText.c_str(),
            sogText.c_str(),
            durationText.c_str(),
            endText.c_str()
        )
    );

    Layout();
    Fit();
}

bool NavigationCalculationDialog::
ReadOptionalDouble(
    wxTextCtrl* control,
    bool& provided,
    double& value
) const
{
    wxString text =
        control->GetValue();

    text.Trim(true);
    text.Trim(false);

    provided =
        !text.IsEmpty();

    if (!provided) {
        value = 0.0;
        return true;
    }

    text.Replace(
        ",",
        "."
    );

    if (!text.ToDouble(&value)) {
        return false;
    }

    return std::isfinite(value);
}

bool NavigationCalculationDialog::ReadDuration(
    wxTextCtrl* control,
    bool& provided,
    double& hours
) const
{
    wxString text =
        control->GetValue();

    text.Trim(true);
    text.Trim(false);

    provided =
        !text.IsEmpty();

    if (!provided) {
        hours = 0.0;
        return true;
    }

    const int colon =
        text.Find(':');

    if (colon != wxNOT_FOUND) {
        const wxString hoursText =
            text.Left(colon);

        const wxString minutesText =
            text.Mid(colon + 1);

        long wholeHours = 0;
        long minutes = 0;

        if (hoursText.IsEmpty() ||
            minutesText.IsEmpty() ||
            !hoursText.ToLong(
                &wholeHours
            ) ||
            !minutesText.ToLong(
                &minutes
            ) ||
            wholeHours < 0 ||
            minutes < 0 ||
            minutes >= 60) {

            return false;
        }

        hours =
            static_cast<double>(
                wholeHours
            ) +
            static_cast<double>(
                minutes
            ) / 60.0;

        return
            std::isfinite(hours) &&
            hours > 0.0;
    }

    text.Replace(
        ",",
        "."
    );

    if (!text.ToDouble(&hours)) {
        return false;
    }

    return
        std::isfinite(hours) &&
        hours > 0.0;
}

wxString NavigationCalculationDialog::
FormatDuration(
    double hours
) const
{
    const long totalMinutes =
        static_cast<long>(
            std::lround(
                hours * 60.0
            )
        );

    const long wholeHours =
        totalMinutes / 60;

    const long minutes =
        totalMinutes % 60;

    return wxString::Format(
        "%ld:%02ld",
        wholeHours,
        minutes
    );
}

void NavigationCalculationDialog::
InvalidateCalculation(
    const wxString& message
)
{
    m_hasCalculatedPosition =
        false;

    m_createButton->Enable(
        false
    );

    m_resultText->SetLabel(
        message
    );
}

bool NavigationCalculationDialog::
HasCalculatedPosition() const
{
    return m_hasCalculatedPosition;
}

NavigationCalculationResult
NavigationCalculationDialog::
GetCalculationResult() const
{
    NavigationCalculationResult result;

    result.endPoint =
        m_calculatedPoint;

    result.courseOverGroundDeg =
        m_calculatedCourseDeg;

    result.distanceNm =
        m_calculatedDistanceNm;

    result.label =
        m_labelCtrl->GetValue();

    result.existingEndPositionId =
        m_existingEndPositionId;

    result.createReferenceLeg =
        m_createLegCheckBox->IsChecked();

    return result;
}

}
