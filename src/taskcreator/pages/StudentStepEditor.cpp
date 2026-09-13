#include "taskcreator/pages/StudentStepEditor.h"

#include "taskcreator/TaskCreatorController.h"
#include "task/TaskStep.h"
#include "taskcreator/pages/CalculationExpectedValueEditor.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/font.h>
#include <wx/listbox.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/spinctrl.h>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace taskcreator {

namespace {

struct StepTypeOption {
    wxString label;
    task::TaskStepType type;
    task::ToolHint toolHint;
};

const StepTypeOption kStepTypeOptions[] = {
    {
        _("Position marker"),
        task::TaskStepType::PositionMarker,
        task::ToolHint::PositionMarkerTool
    },
    {
        _("Dead reckoning leg"),
        task::TaskStepType::DeadReckoningLeg,
        task::ToolHint::CourseLineTool
    },
    {
        _("Bearing line"),
        task::TaskStepType::BearingLine,
        task::ToolHint::BearingLineTool
    },
    {
        _("Bearing fix"),
        task::TaskStepType::BearingFix,
        task::ToolHint::BearingFixTool
    },
    {
        _("Calculation form"),
        task::TaskStepType::CalculationForm,
        task::ToolHint::CalculationFormTool
    }
};

constexpr int kStepTypeOptionCount =
    static_cast<int>(
        sizeof(kStepTypeOptions) /
        sizeof(kStepTypeOptions[0])
    );

wxString ToWxString(
    const std::string& value
)
{
    return wxString::FromUTF8(
        value.c_str()
    );
}

wxString BuildPositionLabel(
    const task::SolutionPosition& position
)
{
    wxString label =
        position.label;

    if (label.IsEmpty()) {
        label = _("Unnamed position");
    }

    return wxString::Format(
        "%s [%s]",
        label.c_str(),
        ToWxString(
            position.id
        ).c_str()
    );
}

wxString BuildPoiLabel(
    const task::TaskPoi& poi
)
{
    wxString name =
        ToWxString(
            poi.name
        );

    if (name.IsEmpty()) {
        name = _("Unnamed object");
    }

    const wxString type =
        ToWxString(
            poi.type
        );

    if (type.IsEmpty()) {
        return wxString::Format(
            "%s [%s]",
            name.c_str(),
            ToWxString(
                poi.id
            ).c_str()
        );
    }

    return wxString::Format(wxString::FromUTF8("%s — %s [%s]"),
        name.c_str(),
        type.c_str(),
        ToWxString(
            poi.id
        ).c_str()
    );
}

const task::SolutionPosition*
FindPositionById(
    const task::TaskDefinition& definition,
    const std::string& positionId
)
{
    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        if (position.id == positionId) {
            return &position;
        }
    }

    return nullptr;
}

const task::SolutionLeg*
FindLegById(
    const task::TaskDefinition& definition,
    const std::string& legId
)
{
    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        if (leg.id == legId) {
            return &leg;
        }
    }

    return nullptr;
}

wxString PositionReferenceLabel(
    const task::TaskDefinition& definition,
    const std::string& positionId
)
{
    const task::SolutionPosition* position =
        FindPositionById(
            definition,
            positionId
        );

    if (!position) {
        return wxString::Format(
            _("[Missing position: %s]"),
            ToWxString(
                positionId
            ).c_str()
        );
    }

    return BuildPositionLabel(
        *position
    );
}

wxString BuildLegLabel(
    const task::TaskDefinition& definition,
    const task::SolutionLeg& leg
)
{
    const wxString fromLabel =
        PositionReferenceLabel(
            definition,
            leg.fromPositionId
        );

    const wxString toLabel =
        PositionReferenceLabel(
            definition,
            leg.toPositionId
        );

    return wxString::Format(wxString::FromUTF8("%s → %s [%s]"),
        fromLabel.c_str(),
        toLabel.c_str(),
        ToWxString(
            leg.id
        ).c_str()
    );
}

wxString NormalizeCalculationUnit(
    const wxString& sourceUnit
)
{
    wxString unit = sourceUnit;

    unit.Trim(true);
    unit.Trim(false);
    unit.MakeLower();

    return unit;
}

bool IsCourseBindingCandidate(
    const task::CalculationExpectedValue& value
)
{

    if (
        value.valueType ==
        task::CalculationValueType::
            CourseOverGround
    ) {
        return true;
    }

    if (
        value.source ==
        task::CalculationExpectedValueSource::
            ReferenceLegCourse
    ) {
        return
            value.valueType ==
                task::CalculationValueType::
                    CourseBearing ||
            value.valueType ==
                task::CalculationValueType::
                    Number;
    }

    return false;
}

bool IsDistanceBindingCandidate(
    const task::CalculationExpectedValue& value
)
{
    if (
        value.valueType ==
        task::CalculationValueType::Distance
    ) {
        return true;
    }

    if (
        value.valueType !=
        task::CalculationValueType::Number
    ) {
        return false;
    }

    const wxString unit =
        NormalizeCalculationUnit(
            value.unit
        );

    return
        unit == "nm" ||
        unit == "nmi" ||
        unit == "mm" ||
        unit == "nautical mile" ||
        unit == "nautical miles";
}

wxString BuildCalculationBindingLabel(
    const task::TaskStep& step,
    const task::CalculationExpectedValue& value
)
{
    wxString stepLabel = step.title;

    if (stepLabel.IsEmpty()) {
        stepLabel =
            ToWxString(step.id);
    }

    wxString valueLabel = value.label;

    if (valueLabel.IsEmpty()) {
        valueLabel =
            ToWxString(value.id);
    }

    wxString unitSuffix;

    if (!value.unit.IsEmpty()) {
        unitSuffix = wxString::Format(
            " (%s)",
            value.unit.c_str()
        );
    }

    return wxString::Format(
        "%s -> %s%s [%s / %s]",
        stepLabel.c_str(),
        valueLabel.c_str(),
        unitSuffix.c_str(),
        ToWxString(step.id).c_str(),
        ToWxString(value.id).c_str()
    );
}

int FindStepTypeSelection(
    task::TaskStepType type
)
{
    for (int index = 0;
         index < kStepTypeOptionCount;
         ++index) {

        if (kStepTypeOptions[index].type ==
            type) {

            return index;
        }
    }

    return wxNOT_FOUND;
}

wxString StepTypeLabel(
    task::TaskStepType type
)
{
    const int index =
        FindStepTypeSelection(
            type
        );

    if (index == wxNOT_FOUND) {
        return _("Unsupported type");
    }

    return kStepTypeOptions[index].label;
}

wxString BuildStepLabel(
    const task::TaskStep& step,
    std::size_t index
)
{
    wxString title =
        step.title;

    if (title.IsEmpty()) {
        title = _("Untitled step");
    }

    return wxString::Format(wxString::FromUTF8("%llu. %s — %s [%s]"),
        static_cast<unsigned long long>(
            index + 1
        ),
        title.c_str(),
        StepTypeLabel(
            step.type
        ).c_str(),
        ToWxString(
            step.id
        ).c_str()
    );
}

wxString BuildBearingObservationLabel(
    const task::TaskStep& step
)
{
    wxString title =
        step.title;

    if (title.IsEmpty()) {
        title = _("Bearing line");
    }

    return wxString::Format(
        "%s [%s]",
        title.c_str(),
        ToWxString(
            step.expectedObservationId
        ).c_str()
    );
}

void ClearTypeSpecificData(
    task::TaskStep& step
)
{
    step.expectedPositionId.clear();
    step.hasExpectedPositionId = false;

    step.expectedLegId.clear();
    step.hasExpectedLegId = false;

    step.expectedObservationId.clear();
    step.hasExpectedObservationId = false;

    step.expectedPoiId.clear();
    step.hasExpectedPoiId = false;
    step.sourceObservationIds.clear();

    step.expectedValues.clear();

    step.lockedStartPositionId.clear();
    step.hasLockedStartPositionId = false;

    step.resolvedExpectedStart =
        task::GeoPoint{};

    step.hasResolvedExpectedStart = false;

    step.resolvedExpectedEnd =
        task::GeoPoint{};

    step.hasResolvedExpectedEnd = false;

    step.expectedCourseDeg = 0.0;
    step.hasExpectedCourseDeg = false;

    step.expectedDistanceNm = 0.0;
    step.hasExpectedDistanceNm = false;

    step.courseValueReference =
        task::CalculationValueReference{};

    step.hasCourseValueReference = false;

    step.distanceValueReference =
        task::CalculationValueReference{};

    step.hasDistanceValueReference = false;

    step.toleranceM = 0.0;
    step.hasToleranceM = false;

    step.toleranceDeg = 0.0;
    step.hasToleranceDeg = false;

    step.toleranceNumeric = 0.0;
    step.hasToleranceNumeric = false;
}

}

StudentStepEditor::StudentStepEditor(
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

void StudentStepEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Student steps")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define the ordered steps completed by "
                "the student. Validation settings for "
                "each step type will be added below."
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
            _("Steps")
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

    m_stepList =
        new wxListBox(
            listPanel,
            wxID_ANY
        );

    m_stepList->SetMinSize(
        FromDIP(
            wxSize(290, 340)
        )
    );

    listSizer->Add(
        m_stepList,
        1,
        wxEXPAND | wxBOTTOM,
        8
    );

    auto* editButtonsSizer =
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

    editButtonsSizer->Add(
        m_addButton,
        1,
        wxRIGHT,
        4
    );

    editButtonsSizer->Add(
        m_removeButton,
        1,
        wxLEFT,
        4
    );

    listSizer->Add(
        editButtonsSizer,
        0,
        wxEXPAND | wxBOTTOM,
        8
    );

    auto* orderButtonsSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_moveUpButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Move up")
        );

    m_moveDownButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Move down")
        );

    orderButtonsSizer->Add(
        m_moveUpButton,
        1,
        wxRIGHT,
        4
    );

    orderButtonsSizer->Add(
        m_moveDownButton,
        1,
        wxLEFT,
        4
    );

    listSizer->Add(
        orderButtonsSizer,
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
            _("Selected step")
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

    auto* idSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    idSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("ID:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL |
            wxRIGHT,
        6
    );

    m_idText =
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            wxString::FromUTF8("—")
        );

    wxFont idFont =
        m_idText->GetFont();

    idFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    m_idText->SetFont(
        idFont
    );

    idSizer->Add(
        m_idText,
        0,
        wxALIGN_CENTER_VERTICAL
    );

    formSizer->Add(
        idSizer,
        0,
        wxEXPAND | wxBOTTOM,
        12
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Step type")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_typeChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    for (const StepTypeOption& option :
         kStepTypeOptions) {

        m_typeChoice->Append(
            option.label
        );
    }

    formSizer->Add(
        m_typeChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Title")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_titleCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY
        );

    m_titleCtrl->SetHint(
        _("For example: Mark initial position")
    );

    formSizer->Add(
        m_titleCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Instruction")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_instructionCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY,
            wxString(),
            wxDefaultPosition,
            wxSize(-1, 150),
            wxTE_MULTILINE
        );

    formSizer->Add(
        m_instructionCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    m_showExpectedCheckBox =
        new wxCheckBox(
            m_formPanel,
            wxID_ANY,
            _("Show expected result to student")
        );

    formSizer->Add(
        m_showExpectedCheckBox,
        0,
        wxEXPAND | wxBOTTOM,
        12
    );

    m_resultDisplayPanel =
        new wxPanel(
            m_formPanel,
            wxID_ANY
        );

    auto* resultDisplaySizer =
        new wxStaticBoxSizer(
            wxVERTICAL,
            m_resultDisplayPanel,
            _("Result display")
        );

    m_showResultLabelCheckBox =
        new wxCheckBox(
            resultDisplaySizer->GetStaticBox(),
            wxID_ANY,
            _("Show label on chart")
        );

    resultDisplaySizer->Add(
        m_showResultLabelCheckBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        8
    );

    resultDisplaySizer->Add(
        new wxStaticText(
            resultDisplaySizer->GetStaticBox(),
            wxID_ANY,
            _("Label")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_resultLabelCtrl =
        new wxTextCtrl(
            resultDisplaySizer->GetStaticBox(),
            wxID_ANY
        );

    m_resultLabelCtrl->SetHint(
        _("For example: PZ 0848")
    );

    resultDisplaySizer->Add(
        m_resultLabelCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_resultDisplayPanel->SetSizer(
        resultDisplaySizer
    );

    formSizer->Add(
        m_resultDisplayPanel,
        0,
        wxEXPAND | wxBOTTOM,
        12
    );

    m_positionMarkerPanel =
        new wxPanel(
            m_formPanel,
            wxID_ANY
        );

    auto* positionMarkerSizer =
        new wxStaticBoxSizer(
            wxVERTICAL,
            m_positionMarkerPanel,
            _("Position marker validation")
        );

    positionMarkerSizer->Add(
        new wxStaticText(
            positionMarkerSizer->GetStaticBox(),
            wxID_ANY,
            _("Expected vessel position")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        8
    );

    m_expectedPositionChoice =
        new wxChoice(
            positionMarkerSizer->GetStaticBox(),
            wxID_ANY
        );

    positionMarkerSizer->Add(
        m_expectedPositionChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    auto* toleranceDescription =
        new wxStaticText(
            positionMarkerSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "Maximum accepted distance between the "
                "student's marker and the expected position."
            )
        );

    toleranceDescription->Wrap(
        500
    );

    positionMarkerSizer->Add(
        toleranceDescription,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    positionMarkerSizer->Add(
        new wxStaticText(
            positionMarkerSizer->GetStaticBox(),
            wxID_ANY,
            _("Position tolerance (m)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_positionToleranceCtrl =
        new wxSpinCtrlDouble(
            positionMarkerSizer->GetStaticBox(),
            wxID_ANY
        );

    m_positionToleranceCtrl->SetRange(
        0.0,
        100000.0
    );

    m_positionToleranceCtrl->SetIncrement(
        10.0
    );

    m_positionToleranceCtrl->SetDigits(
        1
    );

    m_positionToleranceCtrl->SetValue(
        500.0
    );

    positionMarkerSizer->Add(
        m_positionToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_positionMarkerPanel->SetSizer(
        positionMarkerSizer
    );

    formSizer->Add(
        m_positionMarkerPanel,
        0,
        wxEXPAND
    );

    m_deadReckoningPanel =
        new wxPanel(
            m_formPanel,
            wxID_ANY
        );

    auto* deadReckoningSizer =
        new wxStaticBoxSizer(
            wxVERTICAL,
            m_deadReckoningPanel,
            _("Dead reckoning validation")
        );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Expected reference leg")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        8
    );

    m_expectedLegChoice =
        new wxChoice(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    deadReckoningSizer->Add(
        m_expectedLegChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    auto* referenceDescription =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "The selected leg defines the expected "
                "start position, end position, course "
                "and distance."
            )
        );

    referenceDescription->Wrap(
        500
    );

    deadReckoningSizer->Add(
        referenceDescription,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Course line interaction")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_courseLineModeChoice =
        new wxChoice(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    m_courseLineModeChoice->Append(
        _("Full leg")
    );

    m_courseLineModeChoice->Append(
        _("Course, then distance")
    );

    m_courseLineModeChoice->SetSelection(
        0
    );

    m_courseLineModeChoice->SetToolTip(
        _(
            "Full leg validates course and distance "
            "after the complete leg is drawn. "
            "Course, then distance validates the "
            "course first and only then allows "
            "distance selection."
        )
    );

    deadReckoningSizer->Add(
        m_courseLineModeChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    auto* summaryGrid =
        new wxFlexGridSizer(
            2,
            8,
            12
        );

    summaryGrid->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Start:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_deadReckoningStartText =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("—")
        );

    summaryGrid->Add(
        m_deadReckoningStartText,
        1,
        wxEXPAND
    );

    summaryGrid->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("End:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_deadReckoningEndText =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("—")
        );

    summaryGrid->Add(
        m_deadReckoningEndText,
        1,
        wxEXPAND
    );

    summaryGrid->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Course:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_deadReckoningCourseText =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("—")
        );

    summaryGrid->Add(
        m_deadReckoningCourseText,
        1,
        wxEXPAND
    );

    summaryGrid->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Distance:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL
    );

    m_deadReckoningDistanceText =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("—")
        );

    summaryGrid->Add(
        m_deadReckoningDistanceText,
        1,
        wxEXPAND
    );

    summaryGrid->AddGrowableCol(
        1,
        1
    );

    deadReckoningSizer->Add(
        summaryGrid,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_lockStartCheckBox =
        new wxCheckBox(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "Lock start to the previously "
                "accepted start position"
            )
        );

    m_lockStartCheckBox->SetValue(
        true
    );

    deadReckoningSizer->Add(
        m_lockStartCheckBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    auto* bindingDescription =
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "Optionally validate the course or "
                "distance against an accepted value "
                "from an earlier Calculation Form. "
                "Only degree and nautical-mile "
                "outputs are listed."
            )
        );

    bindingDescription->Wrap(
        500
    );

    deadReckoningSizer->Add(
        bindingDescription,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Course source")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_courseSourceChoice =
        new wxChoice(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    deadReckoningSizer->Add(
        m_courseSourceChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Distance source")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_distanceSourceChoice =
        new wxChoice(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    deadReckoningSizer->Add(
        m_distanceSourceChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("End position tolerance (m)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_deadReckoningPositionToleranceCtrl =
        new wxSpinCtrlDouble(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    m_deadReckoningPositionToleranceCtrl
        ->SetRange(
            0.0,
            100000.0
        );

    m_deadReckoningPositionToleranceCtrl
        ->SetIncrement(
            10.0
        );

    m_deadReckoningPositionToleranceCtrl
        ->SetDigits(
            1
        );

    m_deadReckoningPositionToleranceCtrl
        ->SetValue(
            500.0
        );

    deadReckoningSizer->Add(
        m_deadReckoningPositionToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("Course tolerance (°)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_deadReckoningCourseToleranceCtrl =
        new wxSpinCtrlDouble(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    m_deadReckoningCourseToleranceCtrl
        ->SetRange(
            0.0,
            180.0
        );

    m_deadReckoningCourseToleranceCtrl
        ->SetIncrement(
            0.1
        );

    m_deadReckoningCourseToleranceCtrl
        ->SetDigits(
            2
        );

    m_deadReckoningCourseToleranceCtrl
        ->SetValue(
            1.0
        );

    deadReckoningSizer->Add(
        m_deadReckoningCourseToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    deadReckoningSizer->Add(
        new wxStaticText(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY,
            _("Distance tolerance (NM)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_deadReckoningDistanceToleranceCtrl =
        new wxSpinCtrlDouble(
            deadReckoningSizer->GetStaticBox(),
            wxID_ANY
        );

    m_deadReckoningDistanceToleranceCtrl
        ->SetRange(
            0.0,
            10000.0
        );

    m_deadReckoningDistanceToleranceCtrl
        ->SetIncrement(
            0.01
        );

    m_deadReckoningDistanceToleranceCtrl
        ->SetDigits(
            3
        );

    m_deadReckoningDistanceToleranceCtrl
        ->SetValue(
            0.1
        );

    deadReckoningSizer->Add(
        m_deadReckoningDistanceToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_deadReckoningPanel->SetSizer(
        deadReckoningSizer
    );

    formSizer->Add(
        m_deadReckoningPanel,
        0,
        wxEXPAND | wxTOP,
        10
    );

    m_bearingLinePanel =
        new wxPanel(
            m_formPanel,
            wxID_ANY
        );

    auto* bearingLineSizer =
        new wxStaticBoxSizer(
            wxVERTICAL,
            m_bearingLinePanel,
            _("Bearing line validation")
        );

    bearingLineSizer->Add(
        new wxStaticText(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY,
            _("Observed navigation object")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        8
    );

    m_expectedPoiChoice =
        new wxChoice(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY
        );

    bearingLineSizer->Add(
        m_expectedPoiChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    auto* bearingDescription =
        new wxStaticText(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "Enter the bearing observed from the "
                "vessel to the navigation object. "
                "The plotted line from the object will "
                "use the reciprocal direction."
            )
        );

    bearingDescription->Wrap(
        500
    );

    bearingLineSizer->Add(
        bearingDescription,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    bearingLineSizer->Add(
        new wxStaticText(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("Expected observed bearing (°)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_expectedBearingCtrl =
        new wxSpinCtrlDouble(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY
        );

    m_expectedBearingCtrl->SetRange(
        0.0,
        359.999
    );

    m_expectedBearingCtrl->SetIncrement(
        0.1
    );

    m_expectedBearingCtrl->SetDigits(
        1
    );

    m_expectedBearingCtrl->SetValue(
        0.0
    );

    bearingLineSizer->Add(
        m_expectedBearingCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    bearingLineSizer->Add(
        new wxStaticText(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY,
            _("Object position tolerance (m)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingOriginToleranceCtrl =
        new wxSpinCtrlDouble(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY
        );

    m_bearingOriginToleranceCtrl->SetRange(
        0.0,
        100000.0
    );

    m_bearingOriginToleranceCtrl->SetIncrement(
        10.0
    );

    m_bearingOriginToleranceCtrl->SetDigits(
        1
    );

    m_bearingOriginToleranceCtrl->SetValue(
        100.0
    );

    bearingLineSizer->Add(
        m_bearingOriginToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    bearingLineSizer->Add(
        new wxStaticText(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8("Bearing tolerance (°)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingAngleToleranceCtrl =
        new wxSpinCtrlDouble(
            bearingLineSizer->GetStaticBox(),
            wxID_ANY
        );

    m_bearingAngleToleranceCtrl->SetRange(
        0.0,
        180.0
    );

    m_bearingAngleToleranceCtrl->SetIncrement(
        0.1
    );

    m_bearingAngleToleranceCtrl->SetDigits(
        1
    );

    m_bearingAngleToleranceCtrl->SetValue(
        2.0
    );

    bearingLineSizer->Add(
        m_bearingAngleToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_bearingLinePanel->SetSizer(
        bearingLineSizer
    );

    formSizer->Add(
        m_bearingLinePanel,
        0,
        wxEXPAND | wxTOP,
        10
    );

    m_bearingFixPanel =
        new wxPanel(
            m_formPanel,
            wxID_ANY
        );

    auto* bearingFixSizer =
        new wxStaticBoxSizer(
            wxVERTICAL,
            m_bearingFixPanel,
            _("Bearing fix validation")
        );

    auto* bearingFixDescription =
        new wxStaticText(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY,
            _(
                "Select two earlier bearing observations. "
                "The student will mark their intersection "
                "as the vessel position."
            )
        );

    bearingFixDescription->Wrap(
        500
    );

    bearingFixSizer->Add(
        bearingFixDescription,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        8
    );

    bearingFixSizer->Add(
        new wxStaticText(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY,
            _("Expected reference position")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingFixExpectedPositionChoice =
        new wxChoice(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY
        );

    bearingFixSizer->Add(
        m_bearingFixExpectedPositionChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    bearingFixSizer->Add(
        new wxStaticText(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY,
            _("First bearing observation")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingFixFirstObservationChoice =
        new wxChoice(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY
        );

    bearingFixSizer->Add(
        m_bearingFixFirstObservationChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    bearingFixSizer->Add(
        new wxStaticText(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY,
            _("Second bearing observation")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingFixSecondObservationChoice =
        new wxChoice(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY
        );

    bearingFixSizer->Add(
        m_bearingFixSecondObservationChoice,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    bearingFixSizer->Add(
        new wxStaticText(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY,
            _("Position tolerance (m)")
        ),
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        4
    );

    m_bearingFixPositionToleranceCtrl =
        new wxSpinCtrlDouble(
            bearingFixSizer->GetStaticBox(),
            wxID_ANY
        );

    m_bearingFixPositionToleranceCtrl
        ->SetRange(
            0.0,
            100000.0
        );

    m_bearingFixPositionToleranceCtrl
        ->SetIncrement(
            10.0
        );

    m_bearingFixPositionToleranceCtrl
        ->SetDigits(
            1
        );

    m_bearingFixPositionToleranceCtrl
        ->SetValue(
            100.0
        );

    bearingFixSizer->Add(
        m_bearingFixPositionToleranceCtrl,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    m_bearingFixPanel->SetSizer(
        bearingFixSizer
    );

    formSizer->Add(
        m_bearingFixPanel,
        0,
        wxEXPAND | wxTOP,
        10
    );

    m_calculationValueEditor =
        new CalculationExpectedValueEditor(
            m_formPanel,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    formSizer->Add(
        m_calculationValueEditor,
        0,
        wxEXPAND | wxTOP,
        10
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

void StudentStepEditor::BindEvents()
{
    m_stepList->Bind(
        wxEVT_LISTBOX,
        &StudentStepEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &StudentStepEditor::
            OnAddStep,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &StudentStepEditor::
            OnRemoveStep,
        this
    );

    m_moveUpButton->Bind(
        wxEVT_BUTTON,
        &StudentStepEditor::
            OnMoveUp,
        this
    );

    m_moveDownButton->Bind(
        wxEVT_BUTTON,
        &StudentStepEditor::
            OnMoveDown,
        this
    );

    m_typeChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnTypeChanged,
        this
    );

    m_titleCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnCommonValueChanged,
        this
    );

    m_instructionCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnCommonValueChanged,
        this
    );

    m_showExpectedCheckBox->Bind(
        wxEVT_CHECKBOX,
        &StudentStepEditor::
            OnCommonValueChanged,
        this
    );

    m_showResultLabelCheckBox->Bind(
        wxEVT_CHECKBOX,
        &StudentStepEditor::
            OnCommonValueChanged,
        this
    );

    m_resultLabelCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnCommonValueChanged,
        this
    );

    m_expectedPositionChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnPositionMarkerValueChanged,
        this
    );

    m_positionToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnPositionMarkerValueChanged,
        this
    );

    m_expectedLegChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_courseLineModeChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_lockStartCheckBox->Bind(
        wxEVT_CHECKBOX,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_courseSourceChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_distanceSourceChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_deadReckoningPositionToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_deadReckoningCourseToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_deadReckoningDistanceToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnDeadReckoningValueChanged,
        this
    );

    m_expectedPoiChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnBearingLineValueChanged,
        this
    );

    m_expectedBearingCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnBearingLineValueChanged,
        this
    );

    m_bearingOriginToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnBearingLineValueChanged,
        this
    );

    m_bearingAngleToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnBearingLineValueChanged,
        this
    );

    m_bearingFixExpectedPositionChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnBearingFixValueChanged,
        this
    );

    m_bearingFixFirstObservationChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnBearingFixValueChanged,
        this
    );

    m_bearingFixSecondObservationChoice->Bind(
        wxEVT_CHOICE,
        &StudentStepEditor::
            OnBearingFixValueChanged,
        this
    );

    m_bearingFixPositionToleranceCtrl->Bind(
        wxEVT_TEXT,
        &StudentStepEditor::
            OnBearingFixValueChanged,
        this
    );
}

void StudentStepEditor::LoadFromDraft()
{
    m_loading = true;

    RebuildPositionChoices();
    RebuildLegChoices();
    RebuildPoiChoices();
    RebuildList();

    if (m_stepList->GetCount() > 0) {
        m_stepList->SetSelection(
            0
        );

        LoadSelectedStep();
    } else {
        ClearForm();
    }

    UpdateFormState();
    UpdateTypeSpecificVisibility();

    m_loading = false;

    RefreshLayout();
}

void StudentStepEditor::
RebuildPositionChoices()
{
    m_positionIds.clear();

    m_expectedPositionChoice->Clear();

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    for (const task::SolutionPosition& position :
         positions) {

        m_positionIds.push_back(
            position.id
        );

        m_expectedPositionChoice->Append(
            BuildPositionLabel(
                position
            )
        );
    }
}

void StudentStepEditor::RebuildLegChoices()
{
    m_legIds.clear();
    m_expectedLegChoice->Clear();

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        m_legIds.push_back(
            leg.id
        );

        m_expectedLegChoice->Append(
            BuildLegLabel(
                definition,
                leg
            )
        );
    }
}

void StudentStepEditor::
RebuildCalculationBindingChoices()
{
    m_courseBindingOptions.clear();
    m_distanceBindingOptions.clear();

    m_courseSourceChoice->Clear();
    m_distanceSourceChoice->Clear();

    m_courseBindingOptions.push_back(
        CalculationBindingOption{}
    );

    m_distanceBindingOptions.push_back(
        CalculationBindingOption{}
    );

    m_courseSourceChoice->Append(
        _("Reference leg course")
    );

    m_distanceSourceChoice->Append(
        _("Reference leg distance")
    );

    m_courseSourceChoice->SetSelection(0);
    m_distanceSourceChoice->SetSelection(0);

    const int selectedIndex =
        GetSelectedIndex();

    if (selectedIndex < 0) {
        return;
    }

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    const std::size_t limit =
        std::min(
            static_cast<std::size_t>(
                selectedIndex
            ),
            steps.size()
        );

    for (
        std::size_t index = 0;
        index < limit;
        ++index
    ) {
        const task::TaskStep& sourceStep =
            steps[index];

        if (
            sourceStep.type !=
                task::TaskStepType::
                    CalculationForm
        ) {
            continue;
        }

        for (
            const task::CalculationExpectedValue&
                value :
            sourceStep.expectedValues
        ) {
            if (
                !value.isValid ||
                value.id.empty()
            ) {
                continue;
            }

            CalculationBindingOption option;
            option.sourceStepId = sourceStep.id;
            option.valueId = value.id;

            const wxString label =
                BuildCalculationBindingLabel(
                    sourceStep,
                    value
                );

            if (
                IsCourseBindingCandidate(value)
            ) {
                m_courseBindingOptions
                    .push_back(option);

                m_courseSourceChoice->Append(
                    label
                );
            }

            if (
                IsDistanceBindingCandidate(value)
            ) {
                m_distanceBindingOptions
                    .push_back(option);

                m_distanceSourceChoice->Append(
                    label
                );
            }
        }
    }
}

void StudentStepEditor::RebuildPoiChoices()
{
    m_poiIds.clear();
    m_expectedPoiChoice->Clear();

    const auto& pois =
        m_controller
            .GetDefinition()
            .pois;

    for (const task::TaskPoi& poi :
         pois) {

        m_poiIds.push_back(
            poi.id
        );

        m_expectedPoiChoice->Append(
            BuildPoiLabel(
                poi
            )
        );
    }
}

void StudentStepEditor::
RebuildBearingFixChoices()
{
    m_bearingFixPositionIds.clear();

    m_bearingFixExpectedPositionChoice
        ->Clear();

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        m_bearingFixPositionIds.push_back(
            position.id
        );

        m_bearingFixExpectedPositionChoice
            ->Append(
                BuildPositionLabel(
                    position
                )
            );
    }

    m_bearingFixObservationIds.clear();

    m_bearingFixFirstObservationChoice
        ->Clear();

    m_bearingFixSecondObservationChoice
        ->Clear();

    const int selectedIndex =
        GetSelectedIndex();

    if (selectedIndex < 0) {
        return;
    }

    const auto& steps =
        definition.steps;

    const std::size_t limit =
        std::min(
            static_cast<std::size_t>(
                selectedIndex
            ),
            steps.size()
        );

    for (std::size_t index = 0;
         index < limit;
         ++index) {

        const task::TaskStep& step =
            steps[index];

        if (step.type !=
                task::TaskStepType::BearingLine ||
            !step.hasExpectedObservationId ||
            step.expectedObservationId.empty()) {

            continue;
        }

        if (std::find(
                m_bearingFixObservationIds.begin(),
                m_bearingFixObservationIds.end(),
                step.expectedObservationId
            ) !=
            m_bearingFixObservationIds.end()) {

            continue;
        }

        m_bearingFixObservationIds.push_back(
            step.expectedObservationId
        );

        const wxString label =
            BuildBearingObservationLabel(
                step
            );

        m_bearingFixFirstObservationChoice
            ->Append(
                label
            );

        m_bearingFixSecondObservationChoice
            ->Append(
                label
            );
    }
}

void StudentStepEditor::RebuildList()
{
    m_stepList->Clear();

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    for (std::size_t index = 0;
         index < steps.size();
         ++index) {

        m_stepList->Append(
            BuildStepLabel(
                steps[index],
                index
            )
        );
    }
}

void StudentStepEditor::LoadSelectedStep()
{
    const int selectedIndex =
        GetSelectedIndex();

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        ClearForm();
        return;
    }

    const task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    m_idText->SetLabel(
        ToWxString(
            step.id
        )
    );

    m_typeChoice->SetSelection(
        FindStepTypeSelection(
            step.type
        )
    );

    m_titleCtrl->ChangeValue(
        step.title
    );

    m_instructionCtrl->ChangeValue(
        step.instruction
    );

    m_showExpectedCheckBox->SetValue(
        step.showExpectedToUser
    );

    m_showResultLabelCheckBox->SetValue(
        step.showResultLabel
    );

    m_resultLabelCtrl->ChangeValue(
        step.resultLabel
    );

    LoadTypeSpecificFields();
    UpdateTypeSpecificVisibility();
}

void StudentStepEditor::ClearForm()
{
    m_idText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_typeChoice->SetSelection(
        wxNOT_FOUND
    );

    m_titleCtrl->ChangeValue(
        wxString()
    );

    m_instructionCtrl->ChangeValue(
        wxString()
    );

    m_showExpectedCheckBox->SetValue(
        false
    );

    m_showResultLabelCheckBox->SetValue(
        false
    );

    m_resultLabelCtrl->ChangeValue(
        wxString()
    );

    ClearTypeSpecificFields();
    UpdateTypeSpecificVisibility();
}

void StudentStepEditor::
LoadTypeSpecificFields()
{
    const int selectedIndex =
        GetSelectedIndex();

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        ClearTypeSpecificFields();
        RebuildBearingFixChoices();
        RebuildCalculationBindingChoices();
        return;
    }

    const task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    ClearTypeSpecificFields();
    RebuildBearingFixChoices();
    RebuildCalculationBindingChoices();

    if (step.type ==
        task::TaskStepType::PositionMarker) {

        if (step.hasExpectedPositionId) {
            EnsurePositionChoice(
                step.expectedPositionId
            );

            SetSelectedPositionId(
                step.expectedPositionId
            );
        }

        m_positionToleranceCtrl->SetValue(
            step.hasToleranceM
                ? step.toleranceM
                : 500.0
        );

        return;
    }

    if (step.type ==
        task::TaskStepType::DeadReckoningLeg) {

        if (step.hasExpectedLegId) {
            EnsureLegChoice(
                step.expectedLegId
            );

            SetSelectedLegId(
                step.expectedLegId
            );
        }

        m_courseLineModeChoice->SetSelection(
            step.courseLineInteractionMode ==
                task::CourseLineInteractionMode::
                    CourseThenDistance
                ? 1
                : 0
        );

        m_lockStartCheckBox->SetValue(
            step.hasLockedStartPositionId
        );

        SetSelectedCalculationBinding(
            m_courseSourceChoice,
            m_courseBindingOptions,
            step.courseValueReference
                .sourceStepId,
            step.courseValueReference
                .valueId
        );

        SetSelectedCalculationBinding(
            m_distanceSourceChoice,
            m_distanceBindingOptions,
            step.distanceValueReference
                .sourceStepId,
            step.distanceValueReference
                .valueId
        );

        m_deadReckoningPositionToleranceCtrl
            ->SetValue(
                step.hasToleranceM
                    ? step.toleranceM
                    : 500.0
            );

        m_deadReckoningCourseToleranceCtrl
            ->SetValue(
                step.hasToleranceDeg
                    ? step.toleranceDeg
                    : 1.0
            );

        m_deadReckoningDistanceToleranceCtrl
            ->SetValue(
                step.hasToleranceNumeric
                    ? step.toleranceNumeric
                    : 0.1
            );

        UpdateDeadReckoningSummary();
    }

    if (step.type ==
        task::TaskStepType::BearingLine) {

        if (step.hasExpectedPoiId) {
            EnsurePoiChoice(
                step.expectedPoiId
            );

            SetSelectedPoiId(
                step.expectedPoiId
            );
        }

        m_expectedBearingCtrl->SetValue(
            step.hasExpectedCourseDeg
                ? step.expectedCourseDeg
                : 0.0
        );

        m_bearingOriginToleranceCtrl
            ->SetValue(
                step.hasToleranceM
                    ? step.toleranceM
                    : 100.0
            );

        m_bearingAngleToleranceCtrl
            ->SetValue(
                step.hasToleranceDeg
                    ? step.toleranceDeg
                    : 2.0
            );

        return;
    }

    if (step.type ==
        task::TaskStepType::BearingFix) {

        if (step.hasExpectedPositionId) {
            EnsureBearingFixPositionChoice(
                step.expectedPositionId
            );

            SetSelectedBearingFixPositionId(
                step.expectedPositionId
            );
        }

        if (!step.sourceObservationIds.empty()) {
            EnsureBearingFixObservationChoice(
                step.sourceObservationIds[0]
            );

            SetSelectedBearingFixObservationId(
                m_bearingFixFirstObservationChoice,
                step.sourceObservationIds[0]
            );
        }

        if (step.sourceObservationIds.size() >= 2) {
            EnsureBearingFixObservationChoice(
                step.sourceObservationIds[1]
            );

            SetSelectedBearingFixObservationId(
                m_bearingFixSecondObservationChoice,
                step.sourceObservationIds[1]
            );
        }

        m_bearingFixPositionToleranceCtrl
            ->SetValue(
                step.hasToleranceM
                    ? step.toleranceM
                    : 100.0
            );

        return;
    }

    if (step.type ==
        task::TaskStepType::CalculationForm) {

        m_calculationValueEditor
            ->LoadForStep(
                step.id
            );

        return;
    }
}

void StudentStepEditor::
ClearTypeSpecificFields()
{
    m_expectedPositionChoice
        ->SetSelection(
            wxNOT_FOUND
        );

    m_positionToleranceCtrl->SetValue(
        500.0
    );

    m_expectedLegChoice->SetSelection(
        wxNOT_FOUND
    );

    m_courseLineModeChoice->SetSelection(
        0
    );

    m_lockStartCheckBox->SetValue(
        true
    );

    if (m_courseSourceChoice->GetCount() > 0) {
        m_courseSourceChoice->SetSelection(0);
    } else {
        m_courseSourceChoice->SetSelection(
            wxNOT_FOUND
        );
    }

    if (m_distanceSourceChoice->GetCount() > 0) {
        m_distanceSourceChoice->SetSelection(0);
    } else {
        m_distanceSourceChoice->SetSelection(
            wxNOT_FOUND
        );
    }

    m_deadReckoningPositionToleranceCtrl
        ->SetValue(
            500.0
        );

    m_deadReckoningCourseToleranceCtrl
        ->SetValue(
            1.0
        );

    m_deadReckoningDistanceToleranceCtrl
        ->SetValue(
            0.1
        );

    m_deadReckoningStartText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_deadReckoningEndText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_deadReckoningCourseText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_deadReckoningDistanceText->SetLabel(
        wxString::FromUTF8("—")
    );

    if (m_calculationValueEditor) {
        m_calculationValueEditor
            ->LoadForStep({});
    }

    m_expectedPoiChoice->SetSelection(
        wxNOT_FOUND
    );

    m_expectedBearingCtrl->SetValue(
        0.0
    );

    m_bearingOriginToleranceCtrl->SetValue(
        100.0
    );

    m_bearingAngleToleranceCtrl->SetValue(
        2.0
    );

    m_bearingFixExpectedPositionChoice
        ->SetSelection(
            wxNOT_FOUND
        );

    m_bearingFixFirstObservationChoice
        ->SetSelection(
            wxNOT_FOUND
        );

    m_bearingFixSecondObservationChoice
        ->SetSelection(
            wxNOT_FOUND
        );

    m_bearingFixPositionToleranceCtrl
        ->SetValue(
            100.0
        );
}

void StudentStepEditor::
UpdateTypeSpecificVisibility()
{
    const int selectedIndex =
        GetSelectedIndex();

    const auto& steps =
        m_controller
            .GetDefinition()
            .steps;

    task::TaskStepType selectedType =
        task::TaskStepType::None;

    if (selectedIndex >= 0 &&
        selectedIndex <
            static_cast<int>(
                steps.size()
            )) {

        selectedType =
            steps[
                static_cast<std::size_t>(
                    selectedIndex
                )
            ].type;
    }

    const bool hasPositionResult =
        selectedType ==
            task::TaskStepType::PositionMarker ||
        selectedType ==
            task::TaskStepType::DeadReckoningLeg ||
        selectedType ==
            task::TaskStepType::BearingFix;

    m_resultDisplayPanel->Show(
        hasPositionResult
    );

    m_resultLabelCtrl->Enable(
        hasPositionResult &&
        m_showResultLabelCheckBox->IsChecked()
    );

    m_positionMarkerPanel->Show(
        selectedType ==
            task::TaskStepType::
                PositionMarker
    );

    m_deadReckoningPanel->Show(
        selectedType ==
            task::TaskStepType::
                DeadReckoningLeg
    );

    m_calculationValueEditor->Show(
        selectedType ==
            task::TaskStepType::CalculationForm
    );

    m_bearingLinePanel->Show(
        selectedType ==
            task::TaskStepType::BearingLine
    );

    m_bearingFixPanel->Show(
        selectedType ==
            task::TaskStepType::BearingFix
    );

    m_formPanel->Layout();
    Layout();
}

void StudentStepEditor::UpdateFormState()
{
    const int selectedIndex =
        GetSelectedIndex();

    const int stepCount =
        static_cast<int>(
            m_controller
                .GetDefinition()
                .steps
                .size()
        );

    const bool hasSelection =
        selectedIndex >= 0 &&
        selectedIndex < stepCount;

    m_removeButton->Enable(
        hasSelection
    );

    m_moveUpButton->Enable(
        hasSelection &&
        selectedIndex > 0
    );

    m_moveDownButton->Enable(
        hasSelection &&
        selectedIndex + 1 < stepCount
    );

    m_formPanel->Enable(
        hasSelection
    );
}

void StudentStepEditor::OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedStep();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();

    event.Skip();
}

void StudentStepEditor::OnAddStep(
    wxCommandEvent& event
)
{
    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    task::TaskStep step;

    step.id =
        m_controller.NextStepId();

    step.type =
        task::TaskStepType::PositionMarker;

    step.toolHint =
        task::ToolHint::PositionMarkerTool;

    const auto& positions =
        definition.solution.positions;

    if (!positions.empty()) {
        step.expectedPositionId =
            positions.front().id;

        step.hasExpectedPositionId = true;
    }

    step.toleranceM = 500.0;
    step.hasToleranceM = true;

    step.title =
        _("New student step");

    step.instruction.clear();

    step.showExpectedToUser = false;

    step.showResultLabel = false;
    step.resultLabel.clear();

    step.isValid = true;

    definition.steps.push_back(
        step
    );

    m_loading = true;

    RebuildList();

    const int newIndex =
        static_cast<int>(
            definition.steps.size() - 1
        );

    m_stepList->SetSelection(
        newIndex
    );

    LoadSelectedStep();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::OnRemoveStep(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& steps =
        definition.steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    steps.erase(
        steps.begin() +
        static_cast<std::ptrdiff_t>(
            selectedIndex
        )
    );

    m_loading = true;

    RebuildList();

    if (!steps.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    steps.size() - 1
                )
            );

        m_stepList->SetSelection(
            nextIndex
        );

        LoadSelectedStep();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::OnMoveUp(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    if (selectedIndex <= 0) {
        event.Skip();
        return;
    }

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    std::swap(
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ],
        steps[
            static_cast<std::size_t>(
                selectedIndex - 1
            )
        ]
    );

    m_loading = true;

    RebuildList();

    m_stepList->SetSelection(
        selectedIndex - 1
    );

    LoadSelectedStep();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::OnMoveDown(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex + 1 >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    std::swap(
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ],
        steps[
            static_cast<std::size_t>(
                selectedIndex + 1
            )
        ]
    );

    m_loading = true;

    RebuildList();

    m_stepList->SetSelection(
        selectedIndex + 1
    );

    LoadSelectedStep();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::OnTypeChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    const int typeSelection =
        m_typeChoice->GetSelection();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& steps =
        definition.steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            ) ||
        typeSelection < 0 ||
        typeSelection >=
            kStepTypeOptionCount) {

        event.Skip();
        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    const StepTypeOption& option =
        kStepTypeOptions[
            typeSelection
        ];

    if (step.type != option.type) {
        ClearTypeSpecificData(
            step
        );
    }

    step.type =
        option.type;

    step.toolHint =
        option.toolHint;

    const bool producesPosition =
        step.type ==
            task::TaskStepType::PositionMarker ||
        step.type ==
            task::TaskStepType::DeadReckoningLeg ||
        step.type ==
            task::TaskStepType::BearingFix;

    if (!producesPosition) {
        step.showResultLabel = false;
        step.resultLabel.clear();
    }

    if (step.type ==
        task::TaskStepType::PositionMarker) {

        const auto& positions =
            definition
                .solution
                .positions;

        if (!positions.empty()) {
            step.expectedPositionId =
                positions.front().id;

            step.hasExpectedPositionId =
                !step.expectedPositionId.empty();
        }

        step.toleranceM = 500.0;
        step.hasToleranceM = true;
    }

    else if (
        step.type ==
        task::TaskStepType::DeadReckoningLeg
    ) {
        const auto& legs =
            definition.solution.legs;

        if (!legs.empty()) {
            const task::SolutionLeg& firstLeg =
                legs.front();

            step.expectedLegId =
                firstLeg.id;

            step.hasExpectedLegId =
                !step.expectedLegId.empty();

            step.expectedPositionId =
                firstLeg.toPositionId;

            step.hasExpectedPositionId =
                !step.expectedPositionId.empty();

            step.lockedStartPositionId =
                firstLeg.fromPositionId;

            step.hasLockedStartPositionId =
                !step.lockedStartPositionId
                    .empty();
        }

        step.toleranceM = 500.0;
        step.hasToleranceM = true;

        step.toleranceDeg = 1.0;
        step.hasToleranceDeg = true;

        step.toleranceNumeric = 0.1;
        step.hasToleranceNumeric = true;
    }

    else if (
        step.type ==
        task::TaskStepType::BearingLine
    ) {
        step.expectedObservationId =
            "obs-" + step.id;

        step.hasExpectedObservationId =
            true;

        const auto& pois =
            definition.pois;

        if (!pois.empty()) {
            step.expectedPoiId =
                pois.front().id;

            step.hasExpectedPoiId =
                !step.expectedPoiId.empty();
        }

        step.expectedCourseDeg = 0.0;
        step.hasExpectedCourseDeg = true;

        step.toleranceM = 100.0;
        step.hasToleranceM = true;

        step.toleranceDeg = 2.0;
        step.hasToleranceDeg = true;
    }

    else if (
        step.type ==
        task::TaskStepType::BearingFix
    ) {
        const auto& positions =
            definition
                .solution
                .positions;

        if (!positions.empty()) {
            step.expectedPositionId =
                positions.front().id;

            step.hasExpectedPositionId =
                !step.expectedPositionId.empty();
        }

        step.sourceObservationIds.clear();

        const std::size_t currentIndex =
            static_cast<std::size_t>(
                selectedIndex
            );

        for (std::size_t previousIndex = 0;
             previousIndex < currentIndex &&
             step.sourceObservationIds.size() < 2;
             ++previousIndex) {

            const task::TaskStep& previousStep =
                steps[previousIndex];

            if (previousStep.type !=
                    task::TaskStepType::BearingLine ||
                !previousStep
                     .hasExpectedObservationId ||
                previousStep
                    .expectedObservationId
                    .empty()) {

                continue;
            }

            step.sourceObservationIds.push_back(
                previousStep
                    .expectedObservationId
            );
        }

        step.toleranceM = 100.0;
        step.hasToleranceM = true;
    }

    else if (
        step.type ==
            task::TaskStepType::CalculationForm &&
        step.expectedValues.empty()
    ) {
        task::CalculationExpectedValue value;

        value.id =
            "value-001";

        value.label =
            _("New expected value");

        value.unit.clear();
        value.value = 0.0;
        value.tolerance = 0.0;
        value.isValid = true;

        step.expectedValues.push_back(
            value
        );
    }

    step.isValid = true;

    m_stepList->SetString(
        static_cast<unsigned int>(
            selectedIndex
        ),
        BuildStepLabel(
            step,
            static_cast<std::size_t>(
                selectedIndex
            )
        )
    );

    m_loading = true;

    LoadTypeSpecificFields();
    UpdateTypeSpecificVisibility();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::
OnCommonValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    UpdateSelectedStep();

    const bool resultDisplayChanged =
        event.GetEventObject() ==
            m_showResultLabelCheckBox;

    if (resultDisplayChanged) {
        UpdateTypeSpecificVisibility();
    }

    if (
        event.GetEventObject() ==
            m_showExpectedCheckBox ||
        resultDisplayChanged
    ) {
        RefreshLayout();
    }

    event.Skip();
}

void StudentStepEditor::
OnPositionMarkerValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    if (step.type !=
        task::TaskStepType::PositionMarker) {

        event.Skip();
        return;
    }

    step.expectedPositionId =
        GetSelectedPositionId();

    step.hasExpectedPositionId =
        !step.expectedPositionId.empty();

    step.toleranceM =
        m_positionToleranceCtrl
            ->GetValue();

    step.hasToleranceM = true;
    step.isValid = true;

    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::
OnDeadReckoningValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& steps =
        definition.steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    if (step.type !=
        task::TaskStepType::
            DeadReckoningLeg) {

        event.Skip();
        return;
    }

    step.courseLineInteractionMode =
        m_courseLineModeChoice->GetSelection() == 1
            ? task::CourseLineInteractionMode::
                CourseThenDistance
            : task::CourseLineInteractionMode::
                FullLeg;

    step.expectedLegId =
        GetSelectedLegId();

    step.hasExpectedLegId =
        !step.expectedLegId.empty();

    const CalculationBindingOption
        courseBinding =
            GetSelectedCalculationBinding(
                m_courseSourceChoice,
                m_courseBindingOptions
            );

    step.courseValueReference.sourceStepId =
        courseBinding.sourceStepId;

    step.courseValueReference.valueId =
        courseBinding.valueId;

    step.hasCourseValueReference =
        step.courseValueReference.IsValid();

    const CalculationBindingOption
        distanceBinding =
            GetSelectedCalculationBinding(
                m_distanceSourceChoice,
                m_distanceBindingOptions
            );

    step.distanceValueReference.sourceStepId =
        distanceBinding.sourceStepId;

    step.distanceValueReference.valueId =
        distanceBinding.valueId;

    step.hasDistanceValueReference =
        step.distanceValueReference.IsValid();

    const task::SolutionLeg* leg =
        FindLegById(
            definition,
            step.expectedLegId
        );

    if (leg) {

        step.expectedPositionId =
            leg->toPositionId;

        step.hasExpectedPositionId =
            !step.expectedPositionId.empty();

        if (m_lockStartCheckBox
                ->IsChecked()) {

            step.lockedStartPositionId =
                leg->fromPositionId;

            step.hasLockedStartPositionId =
                !step.lockedStartPositionId
                     .empty();
        } else {
            step.lockedStartPositionId
                .clear();

            step.hasLockedStartPositionId =
                false;
        }
    } else {
        step.expectedPositionId.clear();
        step.hasExpectedPositionId = false;

        step.lockedStartPositionId.clear();
        step.hasLockedStartPositionId =
            false;
    }

    step.toleranceM =
        m_deadReckoningPositionToleranceCtrl
            ->GetValue();

    step.hasToleranceM = true;

    step.toleranceDeg =
        m_deadReckoningCourseToleranceCtrl
            ->GetValue();

    step.hasToleranceDeg = true;

    step.toleranceNumeric =
        m_deadReckoningDistanceToleranceCtrl
            ->GetValue();

    step.hasToleranceNumeric = true;

    step.isValid = true;

    UpdateDeadReckoningSummary();
    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::UpdateSelectedStep()
{
    const int selectedIndex =
        GetSelectedIndex();

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    step.title =
        m_titleCtrl->GetValue();

    step.instruction =
        m_instructionCtrl->GetValue();

    step.showExpectedToUser =
        m_showExpectedCheckBox
            ->IsChecked();

    step.showResultLabel =
        m_showResultLabelCheckBox
            ->IsChecked();

    step.resultLabel =
        m_resultLabelCtrl
            ->GetValue();

    step.isValid = true;

    m_stepList->SetString(
        static_cast<unsigned int>(
            selectedIndex
        ),
        BuildStepLabel(
            step,
            static_cast<std::size_t>(
                selectedIndex
            )
        )
    );

    NotifyDraftChanged();
}

std::string
StudentStepEditor::GetSelectedPositionId()
    const
{
    const int selection =
        m_expectedPositionChoice
            ->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_positionIds.size()
            )) {

        return {};
    }

    return m_positionIds[
        static_cast<std::size_t>(
            selection
        )
    ];
}

std::string
StudentStepEditor::
GetSelectedBearingFixPositionId() const
{
    const int selection =
        m_bearingFixExpectedPositionChoice
            ->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_bearingFixPositionIds.size()
            )) {

        return {};
    }

    return m_bearingFixPositionIds[
        static_cast<std::size_t>(
            selection
        )
    ];
}

void StudentStepEditor::
SetSelectedBearingFixPositionId(
    const std::string& positionId
)
{
    for (std::size_t index = 0;
         index <
             m_bearingFixPositionIds.size();
         ++index) {

        if (m_bearingFixPositionIds[index] ==
            positionId) {

            m_bearingFixExpectedPositionChoice
                ->SetSelection(
                    static_cast<int>(
                        index
                    )
                );

            return;
        }
    }

    m_bearingFixExpectedPositionChoice
        ->SetSelection(
            wxNOT_FOUND
        );
}

void StudentStepEditor::
EnsureBearingFixPositionChoice(
    const std::string& positionId
)
{
    if (positionId.empty()) {
        return;
    }

    const auto existing =
        std::find(
            m_bearingFixPositionIds.begin(),
            m_bearingFixPositionIds.end(),
            positionId
        );

    if (existing !=
        m_bearingFixPositionIds.end()) {

        return;
    }

    m_bearingFixPositionIds.push_back(
        positionId
    );

    m_bearingFixExpectedPositionChoice
        ->Append(
            wxString::Format(
                _("[Missing position: %s]"),
                ToWxString(
                    positionId
                ).c_str()
            )
        );
}

std::string
StudentStepEditor::
GetSelectedBearingFixObservationId(
    const wxChoice* choice
) const
{
    if (!choice) {
        return {};
    }

    const int selection =
        choice->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_bearingFixObservationIds
                    .size()
            )) {

        return {};
    }

    return m_bearingFixObservationIds[
        static_cast<std::size_t>(
            selection
        )
    ];
}

void StudentStepEditor::
SetSelectedBearingFixObservationId(
    wxChoice* choice,
    const std::string& observationId
)
{
    if (!choice) {
        return;
    }

    for (std::size_t index = 0;
         index <
             m_bearingFixObservationIds
                 .size();
         ++index) {

        if (m_bearingFixObservationIds[index] ==
            observationId) {

            choice->SetSelection(
                static_cast<int>(
                    index
                )
            );

            return;
        }
    }

    choice->SetSelection(
        wxNOT_FOUND
    );
}

void StudentStepEditor::
EnsureBearingFixObservationChoice(
    const std::string& observationId
)
{
    if (observationId.empty()) {
        return;
    }

    const auto existing =
        std::find(
            m_bearingFixObservationIds.begin(),
            m_bearingFixObservationIds.end(),
            observationId
        );

    if (existing !=
        m_bearingFixObservationIds.end()) {

        return;
    }

    m_bearingFixObservationIds.push_back(
        observationId
    );

    const wxString label =
        wxString::Format(
            _("[Missing observation: %s]"),
            ToWxString(
                observationId
            ).c_str()
        );

    m_bearingFixFirstObservationChoice
        ->Append(
            label
        );

    m_bearingFixSecondObservationChoice
        ->Append(
            label
        );
}

void StudentStepEditor::
SetSelectedPositionId(
    const std::string& positionId
)
{
    for (std::size_t index = 0;
         index < m_positionIds.size();
         ++index) {

        if (m_positionIds[index] ==
            positionId) {

            m_expectedPositionChoice
                ->SetSelection(
                    static_cast<int>(
                        index
                    )
                );

            return;
        }
    }

    m_expectedPositionChoice
        ->SetSelection(
            wxNOT_FOUND
        );
}

void StudentStepEditor::
EnsurePositionChoice(
    const std::string& positionId
)
{
    if (positionId.empty()) {
        return;
    }

    const auto existing =
        std::find(
            m_positionIds.begin(),
            m_positionIds.end(),
            positionId
        );

    if (existing !=
        m_positionIds.end()) {

        return;
    }

    m_positionIds.push_back(
        positionId
    );

    m_expectedPositionChoice->Append(
        wxString::Format(
            _("[Missing position: %s]"),
            ToWxString(
                positionId
            ).c_str()
        )
    );
}

StudentStepEditor::CalculationBindingOption
StudentStepEditor::GetSelectedCalculationBinding(
    const wxChoice* choice,
    const std::vector<
        CalculationBindingOption
    >& options
) const
{
    if (!choice) {
        return CalculationBindingOption{};
    }

    const int selection =
        choice->GetSelection();

    if (
        selection < 0 ||
        selection >=
            static_cast<int>(
                options.size()
            )
    ) {
        return CalculationBindingOption{};
    }

    return options[
        static_cast<std::size_t>(
            selection
        )
    ];
}

void StudentStepEditor::
SetSelectedCalculationBinding(
    wxChoice* choice,
    std::vector<
        CalculationBindingOption
    >& options,
    const std::string& sourceStepId,
    const std::string& valueId
)
{
    if (!choice) {
        return;
    }

    if (
        sourceStepId.empty() &&
        valueId.empty()
    ) {
        choice->SetSelection(
            choice->GetCount() > 0
                ? 0
                : wxNOT_FOUND
        );

        return;
    }

    for (
        std::size_t index = 0;
        index < options.size();
        ++index
    ) {
        if (
            options[index].sourceStepId ==
                sourceStepId &&
            options[index].valueId ==
                valueId
        ) {
            choice->SetSelection(
                static_cast<int>(index)
            );

            return;
        }
    }

    CalculationBindingOption missing;
    missing.sourceStepId = sourceStepId;
    missing.valueId = valueId;

    options.push_back(missing);

    choice->Append(
        wxString::Format(
            _(
                "[Missing calculation value: "
                "%s / %s]"
            ),
            ToWxString(sourceStepId).c_str(),
            ToWxString(valueId).c_str()
        )
    );

    choice->SetSelection(
        static_cast<int>(
            options.size() - 1
        )
    );
}

std::string
StudentStepEditor::GetSelectedLegId() const
{
    const int selection =
        m_expectedLegChoice
            ->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_legIds.size()
            )) {

        return {};
    }

    return m_legIds[
        static_cast<std::size_t>(
            selection
        )
    ];
}

void StudentStepEditor::SetSelectedLegId(
    const std::string& legId
)
{
    for (std::size_t index = 0;
         index < m_legIds.size();
         ++index) {

        if (m_legIds[index] == legId) {
            m_expectedLegChoice
                ->SetSelection(
                    static_cast<int>(
                        index
                    )
                );

            return;
        }
    }

    m_expectedLegChoice->SetSelection(
        wxNOT_FOUND
    );
}

void StudentStepEditor::EnsureLegChoice(
    const std::string& legId
)
{
    if (legId.empty()) {
        return;
    }

    const auto existing =
        std::find(
            m_legIds.begin(),
            m_legIds.end(),
            legId
        );

    if (existing != m_legIds.end()) {
        return;
    }

    m_legIds.push_back(
        legId
    );

    m_expectedLegChoice->Append(
        wxString::Format(
            _("[Missing leg: %s]"),
            ToWxString(
                legId
            ).c_str()
        )
    );
}

void StudentStepEditor::
UpdateDeadReckoningSummary()
{
    const std::string legId =
        GetSelectedLegId();

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    const task::SolutionLeg* leg =
        FindLegById(
            definition,
            legId
        );

    if (!leg) {
        m_deadReckoningStartText
            ->SetLabel(
                wxString::FromUTF8("—")
            );

        m_deadReckoningEndText
            ->SetLabel(
                wxString::FromUTF8("—")
            );

        m_deadReckoningCourseText
            ->SetLabel(
                wxString::FromUTF8("—")
            );

        m_deadReckoningDistanceText
            ->SetLabel(
                wxString::FromUTF8("—")
            );

        return;
    }

    m_deadReckoningStartText->SetLabel(
        PositionReferenceLabel(
            definition,
            leg->fromPositionId
        )
    );

    m_deadReckoningEndText->SetLabel(
        PositionReferenceLabel(
            definition,
            leg->toPositionId
        )
    );

    m_deadReckoningCourseText->SetLabel(
        leg->hasCourseOverGroundDeg
            ? wxString::Format(wxString::FromUTF8("%.2f°"),
                  leg->courseOverGroundDeg
              )
            : _("Not configured")
    );

    m_deadReckoningDistanceText->SetLabel(
        leg->hasDistanceNm
            ? wxString::Format(
                  "%.3f NM",
                  leg->distanceNm
              )
            : _("Not configured")
    );

    m_deadReckoningPanel->Layout();
}

int StudentStepEditor::GetSelectedIndex() const
{
    if (!m_stepList) {
        return wxNOT_FOUND;
    }

    return m_stepList->GetSelection();
}

void StudentStepEditor::RefreshLayout()
{
    if (m_formPanel) {
        m_formPanel->Layout();
    }

    Layout();

    auto* scrolledWindow =
        wxDynamicCast(
            GetParent(),
            wxScrolledWindow
        );

    if (!scrolledWindow) {
        return;
    }

    int viewX = 0;
    int viewY = 0;

    scrolledWindow->GetViewStart(
        &viewX,
        &viewY
    );

    scrolledWindow->Layout();
    scrolledWindow->FitInside();

    scrolledWindow->Scroll(
        viewX,
        viewY
    );

    scrolledWindow->Refresh();
}

void StudentStepEditor::NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

std::string
StudentStepEditor::GetSelectedPoiId() const
{
    const int selection =
        m_expectedPoiChoice
            ->GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_poiIds.size()
            )) {

        return {};
    }

    return m_poiIds[
        static_cast<std::size_t>(
            selection
        )
    ];
}

void StudentStepEditor::SetSelectedPoiId(
    const std::string& poiId
)
{
    for (std::size_t index = 0;
         index < m_poiIds.size();
         ++index) {

        if (m_poiIds[index] ==
            poiId) {

            m_expectedPoiChoice
                ->SetSelection(
                    static_cast<int>(
                        index
                    )
                );

            return;
        }
    }

    m_expectedPoiChoice->SetSelection(
        wxNOT_FOUND
    );
}

void StudentStepEditor::EnsurePoiChoice(
    const std::string& poiId
)
{
    if (poiId.empty()) {
        return;
    }

    const auto existing =
        std::find(
            m_poiIds.begin(),
            m_poiIds.end(),
            poiId
        );

    if (existing != m_poiIds.end()) {
        return;
    }

    m_poiIds.push_back(
        poiId
    );

    m_expectedPoiChoice->Append(
        wxString::Format(
            _("[Missing POI: %s]"),
            ToWxString(
                poiId
            ).c_str()
        )
    );
}

void StudentStepEditor::
OnBearingLineValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    if (step.type !=
        task::TaskStepType::BearingLine) {

        event.Skip();
        return;
    }

    if (!step.hasExpectedObservationId ||
        step.expectedObservationId.empty()) {

        step.expectedObservationId =
            "obs-" + step.id;

        step.hasExpectedObservationId =
            true;
    }

    step.expectedPoiId =
        GetSelectedPoiId();

    step.hasExpectedPoiId =
        !step.expectedPoiId.empty();

    step.expectedCourseDeg =
        m_expectedBearingCtrl
            ->GetValue();

    step.hasExpectedCourseDeg =
        true;

    step.toleranceM =
        m_bearingOriginToleranceCtrl
            ->GetValue();

    step.hasToleranceM =
        true;

    step.toleranceDeg =
        m_bearingAngleToleranceCtrl
            ->GetValue();

    step.hasToleranceDeg =
        true;

    step.isValid = true;

    NotifyDraftChanged();

    event.Skip();
}

void StudentStepEditor::
OnBearingFixValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    auto& steps =
        m_controller
            .EditDefinition()
            .steps;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                steps.size()
            )) {

        event.Skip();
        return;
    }

    task::TaskStep& step =
        steps[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    if (step.type !=
        task::TaskStepType::BearingFix) {

        event.Skip();
        return;
    }

    step.expectedPositionId =
        GetSelectedBearingFixPositionId();

    step.hasExpectedPositionId =
        !step.expectedPositionId.empty();

    const std::string firstObservationId =
        GetSelectedBearingFixObservationId(
            m_bearingFixFirstObservationChoice
        );

    const std::string secondObservationId =
        GetSelectedBearingFixObservationId(
            m_bearingFixSecondObservationChoice
        );

    step.sourceObservationIds.clear();

    if (!firstObservationId.empty()) {
        step.sourceObservationIds.push_back(
            firstObservationId
        );
    }

    if (!secondObservationId.empty()) {
        step.sourceObservationIds.push_back(
            secondObservationId
        );
    }

    step.toleranceM =
        m_bearingFixPositionToleranceCtrl
            ->GetValue();

    step.hasToleranceM = true;
    step.isValid = true;

    NotifyDraftChanged();

    event.Skip();
}

}
