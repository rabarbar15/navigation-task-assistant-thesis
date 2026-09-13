#include "taskcreator/pages/CalculationExpectedValueEditor.h"

#include "taskcreator/TaskCreatorController.h"
#include "task/TaskSolution.h"
#include "task/TaskStep.h"
#include "navigation/magnetic/MagneticVariationResolver.h"
#include "navigation/course/CourseConversionSolver.h"

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/font.h>
#include <wx/listbox.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <unordered_set>
#include <utility>

namespace taskcreator {

namespace {

wxString ToWxString(
    const std::string& value
)
{
    return wxString::FromUTF8(
        value.c_str()
    );
}

std::string ToUtf8(
    const wxString& value
)
{
    return std::string(
        value.utf8_str()
    );
}

int FindValueTypeSelection(
    task::CalculationValueType type
)
{
    switch (type) {
        case task::CalculationValueType::CourseBearing:
            return 1;

        case task::CalculationValueType::
            CourseOverGround:

            return 2;

        case task::CalculationValueType::
            AngularCorrection:

            return 3;

        case task::CalculationValueType::Distance:
            return 4;

        case task::CalculationValueType::Speed:
            return 5;

        case task::CalculationValueType::TimeHHMM:
            return 6;

        case task::CalculationValueType::Number:
        default:
            return 0;
    }
}

task::CalculationValueType ValueTypeFromSelection(
    int selection
)
{
    switch (selection) {
        case 1:
            return
                task::CalculationValueType::
                    CourseBearing;

        case 2:
            return
                task::CalculationValueType::
                    CourseOverGround;

        case 3:
            return
                task::CalculationValueType::
                    AngularCorrection;

        case 4:
            return
                task::CalculationValueType::
                    Distance;

        case 5:
            return
                task::CalculationValueType::
                    Speed;

        case 6:
            return
                task::CalculationValueType::
                    TimeHHMM;

        case 0:
        default:
            return
                task::CalculationValueType::
                    Number;
    }
}

wxString BuildValueLabel(
    const task::CalculationExpectedValue& value
)
{
    wxString label = value.label;

    if (label.IsEmpty()) {
        label = _("Unnamed value");
    }

    if (value.UsesReferenceLeg()) {
        wxString result = label;

        result += " <- ";

        if (
            value.source ==
            task::CalculationExpectedValueSource::
                ReferenceLegDistance
        ) {
            result += "Dist";
        }
        else {
            result += "COG";
        }

        result += ": ";

        if (value.referenceLegId.empty()) {
            result += _("no leg");
        }
        else {
            result += ToWxString(
                value.referenceLegId
            );
        }

        return result;
    }

    if (value.UsesMagneticVariation()) {
        wxString result = label;

        result += " <- VAR: ";

        if (
            value.magneticVariationPositionId.empty()
        ) {
            result += _("no position");
        }
        else {
            result += ToWxString(
                value.magneticVariationPositionId
            );
        }

        result += wxString::Format(
            " @ %.2f",
            value.magneticVariationYear
        );

        return result;
    }

    if (value.UsesCourseConversion()) {
        wxString result = label;

        const bool reverseCourseInput =
            value.courseConversionInput ==
            task::CourseConversionInput::
                CourseThroughWater;

        if (reverseCourseInput) {
            result += wxString::Format(
                " <- KDw %.2f -> ",
                value
                    .courseConversionCourseThroughWaterDeg
            );
        }
        else {
            result += wxString::Format(
                " <- KK %.2f -> ",
                value.courseConversionCompassCourseDeg
            );
        }

        switch (
            value.courseConversionOutput
        ) {
            case task::CourseConversionOutput::
                CompassCourse:

                result += "KK";
                break;

            case task::CourseConversionOutput::
                MagneticCourse:

                result += "KM";
                break;

            case task::CourseConversionOutput::
                TrueCourse:

                result += "KR";
                break;

            case task::CourseConversionOutput::
                CourseThroughWater:

                result += "KDw";
                break;

            case task::CourseConversionOutput::None:
            default:

                result += "?";
                break;
        }

        if (
            !value.courseConversionPositionId.empty()
        ) {
            result += " @ ";

            result += ToWxString(
                value.courseConversionPositionId
            );
        }

        return result;
    }

    wxString result =
        wxString::Format(
            "%s [%s] = %.6g",
            label.c_str(),
            ToWxString(
                value.id
            ).c_str(),
            value.value
        );

    if (!value.unit.IsEmpty()) {
        result += " ";
        result += value.unit;
    }

    return result;
}

wxString BuildReferenceLegLabel(
    const task::TaskSolution& solution,
    const task::SolutionLeg& leg
)
{
    const task::SolutionPosition* from =
        solution.FindPositionById(
            leg.fromPositionId
        );

    const task::SolutionPosition* to =
        solution.FindPositionById(
            leg.toPositionId
        );

    const wxString fromLabel =
        from && !from->label.IsEmpty()
            ? from->label
            : ToWxString(
                leg.fromPositionId
            );

    const wxString toLabel =
        to && !to->label.IsEmpty()
            ? to->label
            : ToWxString(
                leg.toPositionId
            );

    return wxString::Format(
        "%s -> %s [%s]",
        fromLabel.c_str(),
        toLabel.c_str(),
        ToWxString(
            leg.id
        ).c_str()
    );
}

}

CalculationExpectedValueEditor::
CalculationExpectedValueEditor(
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
    LoadForStep({});
}

void CalculationExpectedValueEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Expected calculation values")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define the numeric values entered by "
                "the student and their accepted tolerances."
            )
        );

    description->Wrap(
        650
    );

    sectionBox->Add(
        description,
        0,
        wxEXPAND | wxALL,
        10
    );

    auto* contentSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    auto* listPanel =
        new wxPanel(
            sectionBox->GetStaticBox(),
            wxID_ANY
        );

    auto* listSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* listTitle =
        new wxStaticText(
            listPanel,
            wxID_ANY,
            _("Values")
        );

    wxFont listTitleFont =
        listTitle->GetFont();

    listTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    listTitle->SetFont(
        listTitleFont
    );

    listSizer->Add(
        listTitle,
        0,
        wxEXPAND | wxBOTTOM,
        6
    );

    m_valueList =
        new wxListBox(
            listPanel,
            wxID_ANY
        );

    m_valueList->SetMinSize(
        wxSize(300, 260)
    );

    listSizer->Add(
        m_valueList,
        1,
        wxEXPAND | wxBOTTOM,
        8
    );

    auto* buttonSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_addButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Add")
        );

    m_removeButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Remove")
        );

    buttonSizer->Add(
        m_addButton,
        1,
        wxRIGHT,
        4
    );

    buttonSizer->Add(
        m_removeButton,
        1,
        wxLEFT,
        4
    );

    listSizer->Add(
        buttonSizer,
        0,
        wxEXPAND
    );

    listPanel->SetSizer(
        listSizer
    );

    contentSizer->Add(
        listPanel,
        0,
        wxEXPAND | wxRIGHT,
        16
    );

    m_formPanel =
        new wxPanel(
            sectionBox->GetStaticBox(),
            wxID_ANY
        );

    auto* formSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* formTitle =
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Selected value")
        );

    wxFont formTitleFont =
        formTitle->GetFont();

    formTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    formTitle->SetFont(
        formTitleFont
    );

    formSizer->Add(
        formTitle,
        0,
        wxEXPAND | wxBOTTOM,
        8
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("ID")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_idCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_idCtrl->SetEditable(
        false
    );

    m_idCtrl->SetToolTip(
        _(
            "Generated automatically and used as a "
            "stable internal reference."
        )
    );

    formSizer->Add(
        m_idCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Label")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_labelCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_labelCtrl->SetHint(
        _("For example: True course")
    );

    formSizer->Add(
        m_labelCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Value type")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_valueTypeChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_valueTypeChoice->Append(
        _("Number / custom unit")
    );

    m_valueTypeChoice->Append(
        _("Course / bearing (0-360 deg)")
    );

    m_valueTypeChoice->Append(
        _("Course over ground / KDd (0-360 deg)")
    );

    m_valueTypeChoice->Append(
        _("Angular correction (+/- deg)")
    );

    m_valueTypeChoice->Append(
        _("Distance (NM)")
    );

    m_valueTypeChoice->Append(
        _("Speed (kn)")
    );

    m_valueTypeChoice->Append(
        _("Time (HHMM)")
    );

    m_valueTypeChoice->SetSelection(0);

    formSizer->Add(
        m_valueTypeChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Expected value source")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_sourceChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_sourceChoice->Append(
        _("Manual value")
    );

    m_sourceChoice->Append(
        _("Reference solution")
    );

    m_sourceChoice->Append(
        _("Magnetic variation")
    );

    m_sourceChoice->Append(
        _("Course conversion")
    );

    m_sourceChoice->SetSelection(
        0
    );

    formSizer->Add(
        m_sourceChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Reference leg")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_referenceLegChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    formSizer->Add(
        m_referenceLegChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Reference property")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_referencePropertyChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_referencePropertyChoice->Append(
        _("Course over ground")
    );

    m_referencePropertyChoice->Append(
        _("Distance")
    );

    m_referencePropertyChoice->SetSelection(
        0
    );

    formSizer->Add(
        m_referencePropertyChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Magnetic variation position")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_magneticPositionChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_magneticPositionChoice->SetToolTip(
        _(
            "Reference position used to determine "
            "the magnetic-variation area. During "
            "task execution an accepted student "
            "position with the same ID takes priority."
        )
    );

    formSizer->Add(
        m_magneticPositionChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Year")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_magneticYearCtrl =
        new wxSpinCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_magneticYearCtrl->SetRange(
        1900,
        2100
    );

    m_magneticYearCtrl->SetValue(
        2026
    );

    m_magneticYearCtrl->SetToolTip(
        _(
            "Year used to evaluate the task's "
            "stored magnetic variation."
        )
    );

    formSizer->Add(
        m_magneticYearCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Course conversion input")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseInputChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_courseInputChoice->Append(
        _("Compass course (KK)")
    );

    m_courseInputChoice->Append(
        _("Course through water (KDw)")
    );

    m_courseInputChoice->SetSelection(
        0
    );

    m_courseInputChoice->SetToolTip(
        _(
            "Select the course value used as the "
            "starting point of the conversion."
        )
    );

    formSizer->Add(
        m_courseInputChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Course input value (degrees)")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseCompassCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_courseCompassCtrl->SetRange(
        0.0,
        359.999999
    );

    m_courseCompassCtrl->SetIncrement(
        1.0
    );

    m_courseCompassCtrl->SetDigits(
        3
    );

    m_courseCompassCtrl->SetValue(
        0.0
    );

    m_courseCompassCtrl->SetToolTip(
        _(
            "Course value used as the conversion input. "
            "Its meaning is selected above: KK or KDw."
        )
    );

    formSizer->Add(
        m_courseCompassCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Course conversion position")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_coursePositionChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_coursePositionChoice->SetToolTip(
        _(
            "Position used to resolve magnetic variation. "
            "During task execution an accepted student "
            "position with the same ID takes priority."
        )
    );

    formSizer->Add(
        m_coursePositionChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Course conversion year")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseYearCtrl =
        new wxSpinCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_courseYearCtrl->SetRange(
        0,
        9999
    );

    m_courseYearCtrl->SetValue(
        2026
    );

    formSizer->Add(
        m_courseYearCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Course conversion output")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseOutputChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    m_courseOutputChoice->Append(
        _("Compass course (KK)")
    );

    m_courseOutputChoice->Append(
        _("Magnetic course (KM)")
    );

    m_courseOutputChoice->Append(
        _("True course (KR)")
    );

    m_courseOutputChoice->Append(
        _("Course through water (KDw)")
    );

    m_courseOutputChoice->SetSelection(
        1
    );

    formSizer->Add(
        m_courseOutputChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Wind from (true degrees)")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseWindCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_courseWindCtrl->SetRange(
        0.0,
        359.999999
    );

    m_courseWindCtrl->SetIncrement(
        1.0
    );

    m_courseWindCtrl->SetDigits(
        3
    );

    m_courseWindCtrl->SetValue(
        0.0
    );

    m_courseWindCtrl->SetToolTip(
        _(
            "True direction FROM which the wind blows. "
            "Examples: S = 180 degrees, SW = 225 degrees."
        )
    );

    formSizer->Add(
        m_courseWindCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Unit")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_unitCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_unitCtrl->SetHint(
        _("For example: deg, NM, kn, HHMM")
    );

    formSizer->Add(
        m_unitCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Expected value")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_expectedValueCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_expectedValueCtrl->SetRange(
        -1000000000.0,
        1000000000.0
    );

    m_expectedValueCtrl->SetIncrement(
        0.1
    );

    m_expectedValueCtrl->SetDigits(
        6
    );

    m_expectedValueCtrl->SetValue(
        0.0
    );

    formSizer->Add(
        m_expectedValueCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Tolerance")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_toleranceCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_toleranceCtrl->SetRange(
        0.0,
        1000000000.0
    );

    m_toleranceCtrl->SetIncrement(
        0.1
    );

    m_toleranceCtrl->SetDigits(
        6
    );

    m_toleranceCtrl->SetValue(
        0.0
    );

    formSizer->Add(
        m_toleranceCtrl,
        0,
        wxEXPAND
    );

    m_formPanel->SetSizer(
        formSizer
    );

    contentSizer->Add(
        m_formPanel,
        1,
        wxEXPAND
    );

    sectionBox->Add(
        contentSizer,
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

void CalculationExpectedValueEditor::BindEvents()
{
    m_valueList->Bind(
        wxEVT_LISTBOX,
        &CalculationExpectedValueEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &CalculationExpectedValueEditor::
            OnAddValue,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &CalculationExpectedValueEditor::
            OnRemoveValue,
        this
    );

    m_labelCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_valueTypeChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_unitCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_sourceChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_referenceLegChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_referencePropertyChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_magneticPositionChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_magneticYearCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_courseInputChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_courseCompassCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_coursePositionChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_courseYearCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_courseOutputChoice->Bind(
        wxEVT_CHOICE,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_courseWindCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_expectedValueCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );

    m_toleranceCtrl->Bind(
        wxEVT_TEXT,
        &CalculationExpectedValueEditor::
            OnValueChanged,
        this
    );
}

void CalculationExpectedValueEditor::LoadForStep(
    const std::string& stepId
)
{
    m_stepId = stepId;
    m_loading = true;

    RebuildList();

    if (m_valueList->GetCount() > 0) {
        m_valueList->SetSelection(
            0
        );

        LoadSelectedValue();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    RefreshLayout();
}

const task::TaskStep*
CalculationExpectedValueEditor::FindStep() const
{
    if (m_stepId.empty()) {
        return nullptr;
    }

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    for (const task::TaskStep& step :
         steps) {

        if (step.id == m_stepId) {
            return &step;
        }
    }

    return nullptr;
}

task::TaskStep*
CalculationExpectedValueEditor::FindEditableStep()
{
    if (m_stepId.empty()) {
        return nullptr;
    }

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    for (task::TaskStep& step :
         steps) {

        if (step.id == m_stepId) {
            return &step;
        }
    }

    return nullptr;
}

void CalculationExpectedValueEditor::RebuildList()
{
    m_valueList->Clear();

    const task::TaskStep* step =
        FindStep();

    if (!step ||
        step->type !=
            task::TaskStepType::
                CalculationForm) {

        return;
    }

    for (const task::CalculationExpectedValue&
             value :
         step->expectedValues) {

        m_valueList->Append(
            BuildValueLabel(
                value
            )
        );
    }
}

void CalculationExpectedValueEditor::
LoadSelectedValue()
{
    const int selectedIndex =
        GetSelectedIndex();

    const task::TaskStep* step =
        FindStep();

    if (
        !step ||
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                step->expectedValues.size()
            )
    ) {
        ClearForm();
        return;
    }

    const task::CalculationExpectedValue& value =
        step->expectedValues[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    m_idCtrl->ChangeValue(
        ToWxString(
            value.id
        )
    );

    m_labelCtrl->ChangeValue(
        value.label
    );

    m_valueTypeChoice->SetSelection(
        FindValueTypeSelection(
            value.valueType
        )
    );

    m_unitCtrl->ChangeValue(
        value.unit
    );

    int sourceSelection = 0;

    if (value.UsesReferenceLeg()) {
        sourceSelection = 1;
    }
    else if (value.UsesMagneticVariation()) {
        sourceSelection = 2;
    }
    else if (value.UsesCourseConversion()) {
        sourceSelection = 3;
    }

    m_sourceChoice->SetSelection(
        sourceSelection
    );

    m_referencePropertyChoice->SetSelection(
        value.source ==
            task::CalculationExpectedValueSource::
                ReferenceLegDistance
            ? 1
            : 0
    );

    RebuildReferenceLegChoices(
        value.referenceLegId
    );

    RebuildMagneticPositionChoices(
        value.magneticVariationPositionId
    );

    m_magneticYearCtrl->SetValue(
        value.magneticVariationYear >= 1900.0 &&
        value.magneticVariationYear <= 2100.0
            ? static_cast<int>(
                value.magneticVariationYear
            )
            : 2026
    );

    RebuildCoursePositionChoices(
        value.courseConversionPositionId
    );

    const bool reverseCourseConversion =
        value.courseConversionInput ==
        task::CourseConversionInput::
            CourseThroughWater;

    m_courseInputChoice->SetSelection(
        reverseCourseConversion
            ? 1
            : 0
    );

    const double courseInputValue =
        reverseCourseConversion
            ? value
                .courseConversionCourseThroughWaterDeg
            : value
                .courseConversionCompassCourseDeg;

    m_courseCompassCtrl->SetValue(
        courseInputValue >= 0.0 &&
        courseInputValue < 360.0
            ? courseInputValue
            : 0.0
    );

    m_courseYearCtrl->SetValue(
        value.courseConversionYear >= 1900.0 &&
        value.courseConversionYear <= 2100.0
            ? static_cast<int>(
                value.courseConversionYear
            )
            : 2026
    );

    int courseOutputSelection =
        1;

    switch (
        value.courseConversionOutput
    ) {
        case task::CourseConversionOutput::
            CompassCourse:

            courseOutputSelection = 0;
            break;

        case task::CourseConversionOutput::
            MagneticCourse:

            courseOutputSelection = 1;
            break;

        case task::CourseConversionOutput::
            TrueCourse:

            courseOutputSelection = 2;
            break;

        case task::CourseConversionOutput::
            CourseThroughWater:

            courseOutputSelection = 3;
            break;

        case task::CourseConversionOutput::None:
        default:

            courseOutputSelection = 1;
            break;
    }

    m_courseOutputChoice->SetSelection(
        courseOutputSelection
    );

    m_courseWindCtrl->SetValue(
        value.courseConversionWindFromDeg >= 0.0 &&
        value.courseConversionWindFromDeg < 360.0
            ? value.courseConversionWindFromDeg
            : 0.0
    );

    double displayedValue =
        value.value;

    if (value.UsesReferenceLeg()) {
        const task::TaskSolution& solution =
            m_controller
                .GetDefinition()
                .solution;

        const task::SolutionLeg* referenceLeg =
            solution.FindLegById(
                value.referenceLegId
            );

        if (referenceLeg) {
            if (
                value.source ==
                    task::
                        CalculationExpectedValueSource::
                            ReferenceLegCourse &&
                referenceLeg->
                    hasCourseOverGroundDeg
            ) {
                displayedValue =
                    referenceLeg->
                        courseOverGroundDeg;
            }
            else if (
                value.source ==
                    task::
                        CalculationExpectedValueSource::
                            ReferenceLegDistance &&
                referenceLeg->hasDistanceNm
            ) {
                displayedValue =
                    referenceLeg->distanceNm;
            }
        }
    }
    else if (value.UsesMagneticVariation()) {
        const task::TaskDefinition& definition =
            m_controller.GetDefinition();

        const task::SolutionPosition*
            referencePosition =
                definition.solution
                    .FindPositionById(
                        value
                            .magneticVariationPositionId
                    );

        if (
            referencePosition &&
            referencePosition->isValid
        ) {
            const task::magnetic::
                MagneticVariationResolution resolution =
                    task::magnetic::
                        MagneticVariationResolver::
                            Resolve(
                                definition
                                    .navigation
                                    .magneticVariationList,
                                referencePosition->point,
                                m_magneticYearCtrl->
                                    GetValue()
                            );

            if (resolution.found) {
                displayedValue =
                    resolution.variationDeg;
            }
        }
    }
    else if (value.UsesCourseConversion()) {
        const task::TaskDefinition& definition =
            m_controller.GetDefinition();

        task::course::
            CourseConversionResult conversion;

        bool hasConversion =
            false;

        bool hasDirectPreview =
            false;

        const bool reverseCourseInput =
            value.courseConversionInput ==
            task::CourseConversionInput::
                CourseThroughWater;

        if (reverseCourseInput) {
            const task::SolutionPosition*
                referencePosition =
                    definition.solution
                        .FindPositionById(
                            value.courseConversionPositionId
                        );

            if (
                referencePosition &&
                referencePosition->isValid
            ) {
                conversion =
                    task::course::
                        CourseConversionSolver::
                            FromCourseThroughWater(
                                definition.navigation,
                                value
                                    .courseConversionCourseThroughWaterDeg,
                                referencePosition->point,
                                value.courseConversionYear,
                                value.courseConversionWindFromDeg
                            );

                hasConversion =
                    true;
            }
        }
        else {
            switch (
                value.courseConversionOutput
            ) {
                case task::CourseConversionOutput::
                    CompassCourse:

                    displayedValue =
                        value
                            .courseConversionCompassCourseDeg;

                    hasDirectPreview =
                        true;

                    break;

                case task::CourseConversionOutput::
                    MagneticCourse:

                    conversion =
                        task::course::
                            CourseConversionSolver::
                                FromCompassCourseToMagnetic(
                                    definition.navigation,
                                    value
                                        .courseConversionCompassCourseDeg
                                );

                    hasConversion =
                        true;

                    break;

                case task::CourseConversionOutput::
                    TrueCourse:

                case task::CourseConversionOutput::
                    CourseThroughWater:
                {
                    const task::SolutionPosition*
                        referencePosition =
                            definition.solution
                                .FindPositionById(
                                    value
                                        .courseConversionPositionId
                                );

                    if (
                        referencePosition &&
                        referencePosition->isValid
                    ) {
                        if (
                            value.courseConversionOutput ==
                            task::CourseConversionOutput::
                                TrueCourse
                        ) {
                            conversion =
                                task::course::
                                    CourseConversionSolver::
                                        FromCompassCourse(
                                            definition.navigation,
                                            value
                                                .courseConversionCompassCourseDeg,
                                            referencePosition->point,
                                            value.courseConversionYear
                                        );
                        }
                        else {
                            conversion =
                                task::course::
                                    CourseConversionSolver::
                                        FromCompassCourseWithWind(
                                            definition.navigation,
                                            value
                                                .courseConversionCompassCourseDeg,
                                            referencePosition->point,
                                            value.courseConversionYear,
                                            value
                                                .courseConversionWindFromDeg
                                        );
                        }

                        hasConversion =
                            true;
                    }

                    break;
                }

                case task::CourseConversionOutput::None:
                default:

                    break;
            }
        }

        if (
            !hasDirectPreview &&
            hasConversion &&
            conversion.IsValid()
        ) {
            switch (
                value.courseConversionOutput
            ) {
                case task::CourseConversionOutput::
                    CompassCourse:

                    displayedValue =
                        conversion.compassCourseDeg;

                    break;

                case task::CourseConversionOutput::
                    MagneticCourse:

                    displayedValue =
                        conversion.magneticCourseDeg;

                    break;

                case task::CourseConversionOutput::
                    TrueCourse:

                    displayedValue =
                        conversion.trueCourseDeg;

                    break;

                case task::CourseConversionOutput::
                    CourseThroughWater:

                    displayedValue =
                        conversion.courseThroughWaterDeg;

                    break;

                case task::CourseConversionOutput::None:
                default:

                    break;
            }
        }
    }

    m_expectedValueCtrl->SetValue(
        displayedValue
    );

    m_toleranceCtrl->SetValue(
        value.tolerance
    );

    UpdateSourceControlsState();
}

void CalculationExpectedValueEditor::ClearForm()
{
    m_idCtrl->ChangeValue(
        wxString()
    );

    m_labelCtrl->ChangeValue(
        wxString()
    );

    m_unitCtrl->ChangeValue(
        wxString()
    );

    m_sourceChoice->SetSelection(
        0
    );

    m_referenceLegIds.clear();
    m_referenceLegChoice->Clear();

    m_referencePropertyChoice->SetSelection(
        0
    );

    m_magneticPositionIds.clear();
    m_magneticPositionChoice->Clear();

    m_magneticYearCtrl->SetValue(
        2026
    );

    m_coursePositionIds.clear();
    m_coursePositionChoice->Clear();

    m_courseInputChoice->SetSelection(
        0
    );

    m_courseCompassCtrl->SetValue(
        0.0
    );

    m_courseYearCtrl->SetValue(
        2026
    );

    m_courseOutputChoice->SetSelection(
        1
    );

    m_courseWindCtrl->SetValue(
        0.0
    );

    m_expectedValueCtrl->SetValue(
        0.0
    );

    m_toleranceCtrl->SetValue(
        0.0
    );

    UpdateSourceControlsState();
}

void CalculationExpectedValueEditor::
RebuildReferenceLegChoices(
    const std::string& selectedLegId
)
{
    m_referenceLegIds.clear();
    m_referenceLegChoice->Clear();

    const task::TaskSolution& solution =
        m_controller
            .GetDefinition()
            .solution;

    int selectedIndex =
        wxNOT_FOUND;

    for (const task::SolutionLeg& leg :
         solution.legs) {

        const int index =
            static_cast<int>(
                m_referenceLegIds.size()
            );

        m_referenceLegChoice->Append(
            BuildReferenceLegLabel(
                solution,
                leg
            )
        );

        m_referenceLegIds.push_back(
            leg.id
        );

        if (
            !selectedLegId.empty() &&
            leg.id == selectedLegId
        ) {
            selectedIndex =
                index;
        }
    }

    if (m_referenceLegIds.empty()) {
        m_referenceLegChoice->Append(
            _("No reference legs available")
        );

        m_referenceLegChoice->SetSelection(
            0
        );

        return;
    }

    if (
        selectedIndex == wxNOT_FOUND &&
        selectedLegId.empty()
    ) {
        selectedIndex = 0;
    }

    m_referenceLegChoice->SetSelection(
        selectedIndex
    );
}

void CalculationExpectedValueEditor::
RebuildMagneticPositionChoices(
    const std::string& selectedPositionId
)
{
    m_magneticPositionIds.clear();
    m_magneticPositionChoice->Clear();

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    int selectedIndex =
        wxNOT_FOUND;

    for (
        const task::SolutionPosition& position :
        positions
    ) {
        const int index =
            static_cast<int>(
                m_magneticPositionIds.size()
            );

        wxString label =
            position.label;

        if (label.IsEmpty()) {
            label =
                ToWxString(
                    position.id
                );
        }

        label += " [";
        label += ToWxString(
            position.id
        );
        label += "]";

        m_magneticPositionChoice->Append(
            label
        );

        m_magneticPositionIds.push_back(
            position.id
        );

        if (
            !selectedPositionId.empty() &&
            position.id == selectedPositionId
        ) {
            selectedIndex =
                index;
        }
    }

    if (m_magneticPositionIds.empty()) {
        m_magneticPositionChoice->Append(
            _("No reference positions available")
        );

        m_magneticPositionChoice->SetSelection(
            0
        );

        return;
    }

    if (
        selectedIndex == wxNOT_FOUND &&
        selectedPositionId.empty()
    ) {
        selectedIndex = 0;
    }

    m_magneticPositionChoice->SetSelection(
        selectedIndex
    );
}

void CalculationExpectedValueEditor::
RebuildCoursePositionChoices(
    const std::string& selectedPositionId
)
{
    m_coursePositionIds.clear();
    m_coursePositionChoice->Clear();

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    int selectedIndex =
        wxNOT_FOUND;

    for (
        const task::SolutionPosition& position :
        positions
    ) {
        const int index =
            static_cast<int>(
                m_coursePositionIds.size()
            );

        wxString label =
            position.label;

        if (label.IsEmpty()) {
            label =
                ToWxString(
                    position.id
                );
        }

        label += " [";
        label += ToWxString(
            position.id
        );
        label += "]";

        m_coursePositionChoice->Append(
            label
        );

        m_coursePositionIds.push_back(
            position.id
        );

        if (
            !selectedPositionId.empty() &&
            position.id == selectedPositionId
        ) {
            selectedIndex =
                index;
        }
    }

    if (m_coursePositionIds.empty()) {
        m_coursePositionChoice->Append(
            _("No reference positions available")
        );

        m_coursePositionChoice->SetSelection(
            0
        );

        return;
    }

    if (
        selectedIndex == wxNOT_FOUND &&
        selectedPositionId.empty()
    ) {
        selectedIndex = 0;
    }

    m_coursePositionChoice->SetSelection(
        selectedIndex
    );
}

void CalculationExpectedValueEditor::
UpdateSourceControlsState()
{
    const int sourceSelection =
        m_sourceChoice
            ? m_sourceChoice->GetSelection()
            : 0;

    const bool usesReference =
        sourceSelection == 1;

    const bool usesMagnetic =
        sourceSelection == 2;

    const bool usesCourse =
        sourceSelection == 3;

    const int courseInputSelection =
        m_courseInputChoice
            ? m_courseInputChoice->GetSelection()
            : 0;

    const int courseOutputSelection =
        m_courseOutputChoice
            ? m_courseOutputChoice->GetSelection()
            : 1;

    const bool reverseCourseInput =
        usesCourse &&
        courseInputSelection == 1;

    const bool courseNeedsPosition =
        usesCourse &&
        (
            reverseCourseInput ||
            courseOutputSelection >= 2
        );

    const bool courseNeedsWind =
        usesCourse &&
        (
            reverseCourseInput ||
            courseOutputSelection == 3
        );

    const bool usesDerivedSource =
        usesReference ||
        usesMagnetic ||
        usesCourse;

    if (m_referenceLegChoice) {
        m_referenceLegChoice->Enable(
            usesReference &&
            !m_referenceLegIds.empty()
        );
    }

    if (m_referencePropertyChoice) {
        m_referencePropertyChoice->Enable(
            usesReference
        );
    }

    if (m_magneticPositionChoice) {
        m_magneticPositionChoice->Enable(
            usesMagnetic &&
            !m_magneticPositionIds.empty()
        );
    }

    if (m_magneticYearCtrl) {
        m_magneticYearCtrl->Enable(
            usesMagnetic
        );
    }

    if (m_courseInputChoice) {
        m_courseInputChoice->Enable(
            usesCourse
        );
    }

    if (m_courseCompassCtrl) {
        m_courseCompassCtrl->Enable(
            usesCourse
        );
    }

    if (m_coursePositionChoice) {
        m_coursePositionChoice->Enable(
            courseNeedsPosition &&
            !m_coursePositionIds.empty()
        );
    }

    if (m_courseYearCtrl) {
        m_courseYearCtrl->Enable(
            courseNeedsPosition
        );
    }

    if (m_courseOutputChoice) {
        m_courseOutputChoice->Enable(
            usesCourse
        );
    }

    if (m_courseWindCtrl) {
        m_courseWindCtrl->Enable(
            courseNeedsWind
        );
    }

    if (m_expectedValueCtrl) {
        m_expectedValueCtrl->Enable(
            !usesDerivedSource
        );
    }

    if (m_valueTypeChoice) {
        m_valueTypeChoice->Enable(
            !usesDerivedSource
        );
    }

    if (m_unitCtrl) {
        const task::CalculationValueType selectedType =
            ValueTypeFromSelection(
                m_valueTypeChoice
                    ? m_valueTypeChoice->GetSelection()
                    : 0
            );

        m_unitCtrl->Enable(
            !usesDerivedSource &&
            selectedType ==
                task::CalculationValueType::Number
        );
    }
}

void CalculationExpectedValueEditor::
UpdateFormState()
{
    const task::TaskStep* step =
        FindStep();

    const bool validCalculationStep =
        step &&
        step->type ==
            task::TaskStepType::
                CalculationForm;

    const int selectedIndex =
        GetSelectedIndex();

    const bool hasSelection =
        validCalculationStep &&
        selectedIndex >= 0 &&
        selectedIndex <
            static_cast<int>(
                step->expectedValues.size()
            );

    m_addButton->Enable(
        validCalculationStep
    );

    m_removeButton->Enable(
        hasSelection
    );

    m_formPanel->Enable(
        hasSelection
    );

    UpdateSourceControlsState();
}

void CalculationExpectedValueEditor::
OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedValue();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();

    event.Skip();
}

void CalculationExpectedValueEditor::OnAddValue(
    wxCommandEvent& event
)
{
    task::TaskStep* step =
        FindEditableStep();

    if (!step ||
        step->type !=
            task::TaskStepType::
                CalculationForm) {

        event.Skip();
        return;
    }

    task::CalculationExpectedValue value;

    value.id =
        NextValueId(
            *step
        );

    value.label =
        _("New expected value");

    value.unit.clear();
    value.valueType =
        task::CalculationValueType::Number;
    value.value = 0.0;
    value.tolerance = 0.0;
    value.isValid = true;

    step->expectedValues.push_back(
        value
    );

    m_loading = true;

    RebuildList();

    const int newIndex =
        static_cast<int>(
            step->expectedValues.size() - 1
        );

    m_valueList->SetSelection(
        newIndex
    );

    LoadSelectedValue();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void CalculationExpectedValueEditor::
OnRemoveValue(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskStep* step =
        FindEditableStep();

    if (!step ||
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                step->expectedValues.size()
            )) {

        event.Skip();
        return;
    }

    auto& values =
        step->expectedValues;

    values.erase(
        values.begin() +
        static_cast<std::ptrdiff_t>(
            selectedIndex
        )
    );

    m_loading = true;

    RebuildList();

    if (!values.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    values.size() - 1
                )
            );

        m_valueList->SetSelection(
            nextIndex
        );

        LoadSelectedValue();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void CalculationExpectedValueEditor::
OnValueChanged(
    wxCommandEvent& event
)
{
    if (!m_loading) {
        const bool sourceChoiceChanged =
            event.GetEventObject() ==
                m_sourceChoice;

        const bool referenceLegChanged =
            event.GetEventObject() ==
                m_referenceLegChoice;

        const bool propertyChanged =
            event.GetEventObject() ==
                m_referencePropertyChoice;

        const bool magneticPositionChanged =
            event.GetEventObject() ==
                m_magneticPositionChoice;

        const bool magneticYearChanged =
            event.GetEventObject() ==
                m_magneticYearCtrl;

        const bool courseInputChanged =
            event.GetEventObject() ==
                m_courseInputChoice;

        const bool courseCompassChanged =
            event.GetEventObject() ==
                m_courseCompassCtrl;

        const bool coursePositionChanged =
            event.GetEventObject() ==
                m_coursePositionChoice;

        const bool courseYearChanged =
            event.GetEventObject() ==
                m_courseYearCtrl;

        const bool courseOutputChanged =
            event.GetEventObject() ==
                m_courseOutputChoice;

        const bool courseWindChanged =
            event.GetEventObject() ==
                m_courseWindCtrl;

        const bool valueTypeChanged =
            event.GetEventObject() ==
                m_valueTypeChoice;

        const bool sourceControlChanged =
            sourceChoiceChanged ||
            referenceLegChanged ||
            propertyChanged ||
            magneticPositionChanged ||
            courseInputChanged ||
            courseCompassChanged ||
            coursePositionChanged ||
            courseYearChanged ||
            courseOutputChanged ||
            courseWindChanged ||
            valueTypeChanged;

        const int sourceSelection =
            m_sourceChoice->GetSelection();

        const bool usesReference =
            sourceSelection == 1;

        const bool usesMagnetic =
            sourceSelection == 2;

        const bool usesCourse =
            sourceSelection == 3;

        if (
            usesReference &&
            (
                sourceChoiceChanged ||
                propertyChanged
            )
        ) {
            const bool distanceProperty =
                m_referencePropertyChoice->
                    GetSelection() == 1;

            m_loading = true;

            m_toleranceCtrl->SetValue(
                distanceProperty
                    ? 0.1
                    : 1.0
            );

            m_loading = false;
        }
        else if (
            usesMagnetic &&
            sourceChoiceChanged
        ) {
            m_loading = true;

            m_toleranceCtrl->SetValue(
                0.1
            );

            m_loading = false;
        }
        else if (
            usesCourse &&
            sourceChoiceChanged
        ) {
            m_loading = true;

            m_toleranceCtrl->SetValue(
                1.0
            );

            m_loading = false;
        }

        UpdateSelectedValue();

        if (
            magneticYearChanged &&
            usesMagnetic
        ) {
            const int positionIndex =
                m_magneticPositionChoice->
                    GetSelection();

            if (
                positionIndex >= 0 &&
                positionIndex <
                    static_cast<int>(
                        m_magneticPositionIds.size()
                    )
            ) {
                const std::string& positionId =
                    m_magneticPositionIds[
                        static_cast<std::size_t>(
                            positionIndex
                        )
                    ];

                const task::TaskDefinition& definition =
                    m_controller.GetDefinition();

                const task::SolutionPosition* position =
                    definition.solution.FindPositionById(
                        positionId
                    );

                if (
                    position &&
                    position->isValid
                ) {
                    const task::magnetic::
                        MagneticVariationResolution resolution =
                            task::magnetic::
                                MagneticVariationResolver::
                                    Resolve(
                                        definition.navigation
                                            .magneticVariationList,
                                        position->point,
                                        static_cast<double>(
                                            m_magneticYearCtrl->
                                                GetValue()
                                        )
                                    );

                    if (resolution.found) {
                        m_loading = true;

                        m_expectedValueCtrl->SetValue(
                            resolution.variationDeg
                        );

                        m_loading = false;
                    }
                }
            }
        }

        if (sourceControlChanged) {
            m_loading = true;

            LoadSelectedValue();
            UpdateFormState();

            m_loading = false;

            RefreshLayout();
        }
    }

    event.Skip();
}

void CalculationExpectedValueEditor::
UpdateSelectedValue()
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskStep* step =
        FindEditableStep();

    if (
        !step ||
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                step->expectedValues.size()
            )
    ) {
        return;
    }

    task::CalculationExpectedValue& value =
        step->expectedValues[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    value.label =
        m_labelCtrl->GetValue();

    const int sourceSelection =
        m_sourceChoice->GetSelection();

    const bool usesReference =
        sourceSelection == 1;

    const bool usesMagnetic =
        sourceSelection == 2;

    const bool usesCourse =
        sourceSelection == 3;

    value.valueType =
        ValueTypeFromSelection(
            m_valueTypeChoice->GetSelection()
        );

    value.hasExplicitValueType =
        true;

    if (usesReference) {
        const bool distanceProperty =
            m_referencePropertyChoice->
                GetSelection() == 1;

        value.source =
            distanceProperty
                ? task::
                    CalculationExpectedValueSource::
                        ReferenceLegDistance
                : task::
                    CalculationExpectedValueSource::
                        ReferenceLegCourse;

        const int legIndex =
            m_referenceLegChoice->
                GetSelection();

        if (
            legIndex >= 0 &&
            legIndex <
                static_cast<int>(
                    m_referenceLegIds.size()
                )
        ) {
            value.referenceLegId =
                m_referenceLegIds[
                    static_cast<std::size_t>(
                        legIndex
                    )
                ];
        }
        else {
            value.referenceLegId.clear();
        }

        value.magneticVariationPositionId.clear();
        value.magneticVariationYear = 0.0;

        value.courseConversionInput =
            task::CourseConversionInput::
                CompassCourse;

        value.courseConversionCompassCourseDeg = 0.0;
        value.courseConversionCourseThroughWaterDeg = 0.0;
        value.courseConversionPositionId.clear();
        value.courseConversionYear = 0.0;
        value.courseConversionWindFromDeg = 0.0;
        value.courseConversionOutput =
            task::CourseConversionOutput::None;

        value.valueType =
            distanceProperty
                ? task::CalculationValueType::Distance
                : task::CalculationValueType::
                    CourseOverGround;

        value.unit =
            task::CalculationValueTypeDefaultUnit(
                value.valueType
            );

        m_valueTypeChoice->SetSelection(
            FindValueTypeSelection(
                value.valueType
            )
        );

        m_unitCtrl->ChangeValue(
            value.unit
        );
    }
    else if (usesMagnetic) {
        value.source =
            task::
                CalculationExpectedValueSource::
                    MagneticVariation;

        value.referenceLegId.clear();

        value.courseConversionInput =
            task::CourseConversionInput::
                CompassCourse;

        value.courseConversionCompassCourseDeg = 0.0;
        value.courseConversionCourseThroughWaterDeg = 0.0;
        value.courseConversionPositionId.clear();
        value.courseConversionYear = 0.0;
        value.courseConversionWindFromDeg = 0.0;
        value.courseConversionOutput =
            task::CourseConversionOutput::None;

        const int positionIndex =
            m_magneticPositionChoice->
                GetSelection();

        if (
            positionIndex >= 0 &&
            positionIndex <
                static_cast<int>(
                    m_magneticPositionIds.size()
                )
        ) {
            value.magneticVariationPositionId =
                m_magneticPositionIds[
                    static_cast<std::size_t>(
                        positionIndex
                    )
                ];
        }
        else {
            value.magneticVariationPositionId.clear();
        }

        value.magneticVariationYear =
            m_magneticYearCtrl->GetValue();

        value.valueType =
            task::CalculationValueType::
                AngularCorrection;

        value.unit =
            "deg";

        value.value =
            0.0;

        m_valueTypeChoice->SetSelection(
            FindValueTypeSelection(
                value.valueType
            )
        );

        m_unitCtrl->ChangeValue(
            value.unit
        );
    }
    else if (usesCourse) {
        value.source =
            task::
                CalculationExpectedValueSource::
                    CourseConversion;

        value.referenceLegId.clear();

        value.magneticVariationPositionId.clear();
        value.magneticVariationYear = 0.0;

        const bool reverseCourseInput =
            m_courseInputChoice->
                GetSelection() == 1;

        value.courseConversionInput =
            reverseCourseInput
                ? task::CourseConversionInput::
                    CourseThroughWater
                : task::CourseConversionInput::
                    CompassCourse;

        const double courseInputValue =
            m_courseCompassCtrl->
                GetValue();

        if (reverseCourseInput) {
            value.courseConversionCompassCourseDeg =
                0.0;

            value.courseConversionCourseThroughWaterDeg =
                courseInputValue;
        }
        else {
            value.courseConversionCompassCourseDeg =
                courseInputValue;

            value.courseConversionCourseThroughWaterDeg =
                0.0;
        }

        const int positionIndex =
            m_coursePositionChoice->
                GetSelection();

        if (
            positionIndex >= 0 &&
            positionIndex <
                static_cast<int>(
                    m_coursePositionIds.size()
                )
        ) {
            value.courseConversionPositionId =
                m_coursePositionIds[
                    static_cast<std::size_t>(
                        positionIndex
                    )
                ];
        }
        else {
            value.courseConversionPositionId.clear();
        }

        value.courseConversionYear =
            m_courseYearCtrl->
                GetValue();

        value.courseConversionWindFromDeg =
            m_courseWindCtrl->
                GetValue();

        switch (
            m_courseOutputChoice->
                GetSelection()
        ) {
            case 0:

                value.courseConversionOutput =
                    task::CourseConversionOutput::
                        CompassCourse;

                break;

            case 2:

                value.courseConversionOutput =
                    task::CourseConversionOutput::
                        TrueCourse;

                break;

            case 3:

                value.courseConversionOutput =
                    task::CourseConversionOutput::
                        CourseThroughWater;

                break;

            case 1:
            default:

                value.courseConversionOutput =
                    task::CourseConversionOutput::
                        MagneticCourse;

                break;
        }

        value.valueType =
            task::CalculationValueType::
                CourseBearing;

        value.unit =
            "deg";

        value.value =
            0.0;

        m_valueTypeChoice->SetSelection(
            FindValueTypeSelection(
                value.valueType
            )
        );

        m_unitCtrl->ChangeValue(
            value.unit
        );
    }
    else {
        value.source =
            task::
                CalculationExpectedValueSource::
                    Manual;

        value.referenceLegId.clear();
        value.magneticVariationPositionId.clear();
        value.magneticVariationYear = 0.0;

        value.courseConversionInput =
            task::CourseConversionInput::
                CompassCourse;

        value.courseConversionCompassCourseDeg = 0.0;
        value.courseConversionCourseThroughWaterDeg = 0.0;
        value.courseConversionPositionId.clear();
        value.courseConversionYear = 0.0;
        value.courseConversionWindFromDeg = 0.0;
        value.courseConversionOutput =
            task::CourseConversionOutput::None;

        if (
            value.valueType ==
            task::CalculationValueType::Number
        ) {
            value.unit =
                m_unitCtrl->GetValue();
        }
        else {
            value.unit =
                task::CalculationValueTypeDefaultUnit(
                    value.valueType
                );

            m_unitCtrl->ChangeValue(
                value.unit
            );
        }

        value.value =
            m_expectedValueCtrl->
                GetValue();
    }

    value.tolerance =
        m_toleranceCtrl->
            GetValue();

    value.isValid =
        true;

    m_valueList->SetString(
        static_cast<unsigned int>(
            selectedIndex
        ),
        BuildValueLabel(
            value
        )
    );

    NotifyDraftChanged();
}

std::string
CalculationExpectedValueEditor::NextValueId(
    const task::TaskStep& step
) const
{
    std::unordered_set<std::string>
        usedIds;

    for (const task::CalculationExpectedValue&
             value :
         step.expectedValues) {

        usedIds.insert(
            value.id
        );
    }

    for (int number = 1;
         number < 1000000;
         ++number) {

        std::ostringstream stream;

        stream
            << "value-"
            << std::setw(3)
            << std::setfill('0')
            << number;

        const std::string candidate =
            stream.str();

        if (usedIds.find(candidate) ==
            usedIds.end()) {

            return candidate;
        }
    }

    return "value";
}

int CalculationExpectedValueEditor::
GetSelectedIndex() const
{
    if (!m_valueList) {
        return wxNOT_FOUND;
    }

    return m_valueList->GetSelection();
}

void CalculationExpectedValueEditor::RefreshLayout()
{
    if (m_formPanel) {
        m_formPanel->Layout();
    }

    Layout();

    wxScrolledWindow* scrolledWindow =
        nullptr;

    wxWindow* ancestor =
        GetParent();

    while (ancestor) {
        ancestor->Layout();

        if (!scrolledWindow) {
            scrolledWindow =
                wxDynamicCast(
                    ancestor,
                    wxScrolledWindow
                );
        }

        ancestor =
            ancestor->GetParent();
    }

    if (!scrolledWindow) {
        return;
    }

    int viewX = 0;
    int viewY = 0;

    scrolledWindow->GetViewStart(
        &viewX,
        &viewY
    );

    scrolledWindow->FitInside();

    scrolledWindow->Scroll(
        viewX,
        viewY
    );

    scrolledWindow->Refresh();
}

void CalculationExpectedValueEditor::
NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
