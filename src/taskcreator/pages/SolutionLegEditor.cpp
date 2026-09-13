#include "taskcreator/pages/SolutionLegEditor.h"
#include "taskcreator/TaskCreatorFrame.h"

#include "navigation/NavigationEngine.h"
#include "task/TaskSolution.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/font.h>
#include <wx/listbox.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/utils.h>

#include <algorithm>
#include <cstddef>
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

wxString BuildPositionLabel(
    const task::SolutionPosition& position
)
{
    wxString label =
        position.label;

    if (label.IsEmpty()) {
        label =
            _("Unnamed position");
    }

    label += wxString::Format(
        " [%s]",
        ToWxString(
            position.id
        ).c_str()
    );

    return label;
}

const task::SolutionPosition*
FindPosition(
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

wxString BuildLegLabel(
    const task::TaskDefinition& definition,
    const task::SolutionLeg& leg
)
{
    const task::SolutionPosition* from =
        FindPosition(
            definition,
            leg.fromPositionId
        );

    const task::SolutionPosition* to =
        FindPosition(
            definition,
            leg.toPositionId
        );

    wxString fromLabel =
        from
            ? from->label
            : ToWxString(
                  leg.fromPositionId
              );

    wxString toLabel =
        to
            ? to->label
            : ToWxString(
                  leg.toPositionId
              );

    if (fromLabel.IsEmpty()) {
        fromLabel =
            ToWxString(
                leg.fromPositionId
            );
    }

    if (toLabel.IsEmpty()) {
        toLabel =
            ToWxString(
                leg.toPositionId
            );
    }

    return wxString::Format(wxString::FromUTF8("%s → %s [%s]"),
        fromLabel.c_str(),
        toLabel.c_str(),
        ToWxString(
            leg.id
        ).c_str()
    );
}

bool RecalculateLegGeometry(
    task::TaskSolution& solution,
    task::SolutionLeg& leg
)
{
    const task::SolutionPosition* startPosition =
        solution.FindPositionById(
            leg.fromPositionId
        );

    const task::SolutionPosition* endPosition =
        solution.FindPositionById(
            leg.toPositionId
        );

    if (!startPosition ||
        !endPosition) {

        leg.courseOverGroundDeg = 0.0;
        leg.distanceNm = 0.0;

        leg.hasCourseOverGroundDeg = false;
        leg.hasDistanceNm = false;

        return false;
    }

    leg.courseOverGroundDeg =
        task::NavigationEngine::RhumbBearingDeg(
            startPosition->point,
            endPosition->point
        );

    leg.distanceNm =
        task::NavigationEngine::RhumbDistanceNm(
            startPosition->point,
            endPosition->point
        );

    leg.hasCourseOverGroundDeg = true;
    leg.hasDistanceNm = true;

    return true;
}

}

SolutionLegEditor::SolutionLegEditor(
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

    m_courseEnabledCheckBox->Hide();
    m_distanceEnabledCheckBox->Hide();

    BindEvents();
    LoadFromDraft();
}

void SolutionLegEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Reference legs")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Connect reference positions into route "
                "legs. Course and ground distance are "
                "calculated automatically from the selected "
                "start and end positions."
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
            _("Legs")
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

    m_legList =
        new wxListBox(
            listPanel,
            wxID_ANY
        );

    m_legList->SetMinSize(
        wxSize(300, 240)
    );

    listSizer->Add(
        m_legList,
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
            _("Selected leg")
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
            _("Start position")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_fromPositionChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    formSizer->Add(
        m_fromPositionChoice,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("End position")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_toPositionChoice =
        new wxChoice(
            m_formPanel,
            wxID_ANY
        );

    formSizer->Add(
        m_toPositionChoice,
        0,
        wxEXPAND | wxBOTTOM,
        12
    );

    m_courseEnabledCheckBox =
        new wxCheckBox(
            m_formPanel,
            wxID_ANY,
            _("Include course over ground")
        );

    formSizer->Add(
        m_courseEnabledCheckBox,
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            wxString::FromUTF8(
                "Calculated course over ground (°)"
            )
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_courseCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_courseCtrl->SetRange(
        0.0,
        359.999
    );

    m_courseCtrl->SetIncrement(
        1.0
    );

    m_courseCtrl->SetDigits(
        2
    );

    m_courseCtrl->SetValue(
        0.0
    );

    formSizer->Add(
        m_courseCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        12
    );

    m_distanceEnabledCheckBox =
        new wxCheckBox(
            m_formPanel,
            wxID_ANY,
            _("Include distance")
        );

    formSizer->Add(
        m_distanceEnabledCheckBox,
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    formSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            _("Calculated ground distance (NM)")
        ),
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_distanceCtrl =
        new wxSpinCtrlDouble(
            m_formPanel,
            wxID_ANY
        );

    m_distanceCtrl->SetRange(
        0.0,
        100000.0
    );

    m_distanceCtrl->SetIncrement(
        0.1
    );

    m_distanceCtrl->SetDigits(
        3
    );

    m_distanceCtrl->SetValue(
        0.0
    );

    formSizer->Add(
        m_distanceCtrl,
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

void SolutionLegEditor::BindEvents()
{
    m_legList->Bind(
        wxEVT_LISTBOX,
        &SolutionLegEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &SolutionLegEditor::
            OnAddLeg,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &SolutionLegEditor::
            OnRemoveLeg,
        this
    );

    m_fromPositionChoice->Bind(
        wxEVT_CHOICE,
        &SolutionLegEditor::
            OnLegValueChanged,
        this
    );

    m_toPositionChoice->Bind(
        wxEVT_CHOICE,
        &SolutionLegEditor::
            OnLegValueChanged,
        this
    );

    m_courseEnabledCheckBox->Bind(
        wxEVT_CHECKBOX,
        &SolutionLegEditor::
            OnCourseEnabledChanged,
        this
    );

    m_courseCtrl->Bind(
        wxEVT_TEXT,
        &SolutionLegEditor::
            OnLegValueChanged,
        this
    );

    m_distanceEnabledCheckBox->Bind(
        wxEVT_CHECKBOX,
        &SolutionLegEditor::
            OnDistanceEnabledChanged,
        this
    );

    m_distanceCtrl->Bind(
        wxEVT_TEXT,
        &SolutionLegEditor::
            OnLegValueChanged,
        this
    );
}

void SolutionLegEditor::LoadFromDraft()
{
    m_loading = true;

    task::TaskSolution& solution =
        m_controller
            .EditDefinition()
            .solution;

    for (task::SolutionLeg& leg :
         solution.legs) {

        RecalculateLegGeometry(
            solution,
            leg
        );
    }

    RebuildPositionChoices();
    RebuildLegList();

    if (m_legList->GetCount() > 0) {
        m_legList->SetSelection(
            0
        );

        LoadSelectedLeg();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();
}

void SolutionLegEditor::
RebuildPositionChoices()
{
    m_positionIds.clear();

    m_fromPositionChoice->Clear();
    m_toPositionChoice->Clear();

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

        const wxString label =
            BuildPositionLabel(
                position
            );

        m_fromPositionChoice->Append(
            label
        );

        m_toPositionChoice->Append(
            label
        );
    }
}

void SolutionLegEditor::RebuildLegList()
{
    m_legList->Clear();

    const task::TaskDefinition& definition =
        m_controller.GetDefinition();

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        m_legList->Append(
            BuildLegLabel(
                definition,
                leg
            )
        );
    }
}

void SolutionLegEditor::LoadSelectedLeg()
{
    const int index =
        GetSelectedIndex();

    const auto& legs =
        m_controller
            .GetDefinition()
            .solution
            .legs;

    if (index < 0 ||
        index >= static_cast<int>(
            legs.size()
        )) {

        ClearForm();
        return;
    }

    const task::SolutionLeg& leg =
        legs[
            static_cast<std::size_t>(
                index
            )
        ];

    m_idText->SetLabel(
        ToWxString(
            leg.id
        )
    );

    EnsurePositionChoice(
        leg.fromPositionId
    );

    EnsurePositionChoice(
        leg.toPositionId
    );

    SetPositionChoice(
        m_fromPositionChoice,
        leg.fromPositionId
    );

    SetPositionChoice(
        m_toPositionChoice,
        leg.toPositionId
    );

    m_courseEnabledCheckBox->SetValue(
        leg.hasCourseOverGroundDeg
    );

    m_courseCtrl->SetValue(
        leg.hasCourseOverGroundDeg
            ? leg.courseOverGroundDeg
            : 0.0
    );

    m_distanceEnabledCheckBox->SetValue(
        leg.hasDistanceNm
    );

    m_distanceCtrl->SetValue(
        leg.hasDistanceNm
            ? leg.distanceNm
            : 0.0
    );
}

void SolutionLegEditor::ClearForm()
{
    m_idText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_fromPositionChoice->SetSelection(
        wxNOT_FOUND
    );

    m_toPositionChoice->SetSelection(
        wxNOT_FOUND
    );

    m_courseEnabledCheckBox->SetValue(
        false
    );

    m_courseCtrl->SetValue(
        0.0
    );

    m_distanceEnabledCheckBox->SetValue(
        false
    );

    m_distanceCtrl->SetValue(
        0.0
    );
}

void SolutionLegEditor::UpdateFormState()
{
    const bool hasSelection =
        GetSelectedIndex() >= 0;

    const bool hasEnoughPositions =
        m_controller
            .GetDefinition()
            .solution
            .positions
            .size() >= 2;

    m_addButton->Enable(
        hasEnoughPositions
    );

    m_removeButton->Enable(
        hasSelection
    );

    m_formPanel->Enable(
        hasSelection
    );

    m_courseCtrl->Enable(
        false
    );

    m_distanceCtrl->Enable(
        false
    );
}

void SolutionLegEditor::
OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedLeg();
    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();

    event.Skip();
}

void SolutionLegEditor::OnAddLeg(
    wxCommandEvent& event
)
{
    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    const auto& positions =
        definition.solution.positions;

    if (positions.size() < 2) {
        event.Skip();
        return;
    }

    task::SolutionLeg leg;

    leg.id =
        m_controller.NextLegId();

    leg.fromPositionId =
        positions[0].id;

    leg.toPositionId =
        positions[1].id;

    RecalculateLegGeometry(
        definition.solution,
        leg
    );

    leg.isValid =
        true;

    definition.solution.legs.push_back(
        leg
    );

    m_loading = true;

    RebuildPositionChoices();
    RebuildLegList();

    const int newIndex =
        static_cast<int>(
            definition.solution
                .legs
                .size() - 1
        );

    m_legList->SetSelection(
        newIndex
    );

    LoadSelectedLeg();
    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void SolutionLegEditor::OnRemoveLeg(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& legs =
        definition.solution.legs;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                legs.size()
            )) {

        event.Skip();
        return;
    }

    legs.erase(
        legs.begin() +
        static_cast<std::ptrdiff_t>(
            selectedIndex
        )
    );

    m_loading = true;

    RebuildPositionChoices();
    RebuildLegList();

    if (!legs.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    legs.size() - 1
                )
            );

        m_legList->SetSelection(
            nextIndex
        );

        LoadSelectedLeg();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void SolutionLegEditor::
OnLegValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const bool endpointChanged =
        event.GetEventObject() ==
            m_fromPositionChoice ||
        event.GetEventObject() ==
            m_toPositionChoice;

    if (endpointChanged) {
        const int fromSelection =
            m_fromPositionChoice
                ->GetSelection();

        const int toSelection =
            m_toPositionChoice
                ->GetSelection();

        if (fromSelection != wxNOT_FOUND &&
            fromSelection == toSelection) {

            const int selectedLegIndex =
                GetSelectedIndex();

            const auto& legs =
                m_controller
                    .GetDefinition()
                    .solution
                    .legs;

            if (selectedLegIndex >= 0 &&
                selectedLegIndex <
                    static_cast<int>(
                        legs.size()
                    )) {

                const task::SolutionLeg& leg =
                    legs[
                        static_cast<std::size_t>(
                            selectedLegIndex
                        )
                    ];

                m_loading = true;

                if (event.GetEventObject() ==
                    m_fromPositionChoice) {

                    SetPositionChoice(
                        m_fromPositionChoice,
                        leg.fromPositionId
                    );
                } else {
                    SetPositionChoice(
                        m_toPositionChoice,
                        leg.toPositionId
                    );
                }

                m_loading = false;
            }

            wxBell();

            event.Skip();
            return;
        }
    }

    UpdateSelectedLeg();

    event.Skip();
}

void SolutionLegEditor::
OnCourseEnabledChanged(
    wxCommandEvent& event
)
{
    if (!m_loading) {
        UpdateSelectedLeg();
        UpdateFormState();
    }

    event.Skip();
}

void SolutionLegEditor::
OnDistanceEnabledChanged(
    wxCommandEvent& event
)
{
    if (!m_loading) {
        UpdateSelectedLeg();
        UpdateFormState();
    }

    event.Skip();
}

void SolutionLegEditor::UpdateSelectedLeg()
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& legs =
        definition.solution.legs;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                legs.size()
            )) {

        return;
    }

    task::SolutionLeg& leg =
        legs[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    leg.fromPositionId =
        GetSelectedPositionId(
            m_fromPositionChoice
        );

    leg.toPositionId =
        GetSelectedPositionId(
            m_toPositionChoice
        );

    RecalculateLegGeometry(
        definition.solution,
        leg
    );

    const bool previousLoading =
        m_loading;

    m_loading = true;

    m_courseEnabledCheckBox->SetValue(
        leg.hasCourseOverGroundDeg
    );

    m_courseCtrl->SetValue(
        leg.hasCourseOverGroundDeg
            ? leg.courseOverGroundDeg
            : 0.0
    );

    m_distanceEnabledCheckBox->SetValue(
        leg.hasDistanceNm
    );

    m_distanceCtrl->SetValue(
        leg.hasDistanceNm
            ? leg.distanceNm
            : 0.0
    );

    m_loading = previousLoading;

    leg.isValid = true;

    m_legList->SetString(
        static_cast<unsigned int>(
            selectedIndex
        ),
        BuildLegLabel(
            definition,
            leg
        )
    );

    NotifyDraftChanged();
}

void SolutionLegEditor::NotifySelectionChanged()
{
    auto* frame =
        dynamic_cast<TaskCreatorFrame*>(
            wxGetTopLevelParent(this)
        );

    if (!frame) {
        return;
    }

    const int selectedIndex =
        GetSelectedIndex();

    const auto& legs =
        m_controller
            .GetDefinition()
            .solution
            .legs;

    if (
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                legs.size()
            )
    ) {
        frame->SetSelectedReferenceLegId(
            std::string()
        );

        return;
    }

    frame->SetSelectedReferenceLegId(
        legs[
            static_cast<std::size_t>(
                selectedIndex
            )
        ].id
    );
}

int SolutionLegEditor::GetSelectedIndex() const
{
    if (!m_legList) {
        return wxNOT_FOUND;
    }

    return m_legList->GetSelection();
}

std::string
SolutionLegEditor::GetSelectedPositionId(
    wxChoice* choice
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

void SolutionLegEditor::SetPositionChoice(
    wxChoice* choice,
    const std::string& positionId
)
{
    if (!choice) {
        return;
    }

    for (std::size_t index = 0;
         index < m_positionIds.size();
         ++index) {

        if (m_positionIds[index] ==
            positionId) {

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

void SolutionLegEditor::EnsurePositionChoice(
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

    if (existing != m_positionIds.end()) {
        return;
    }

    m_positionIds.push_back(
        positionId
    );

    const wxString label =
        wxString::Format(
            _("[Missing position: %s]"),
            ToWxString(
                positionId
            ).c_str()
        );

    m_fromPositionChoice->Append(
        label
    );

    m_toPositionChoice->Append(
        label
    );
}

void SolutionLegEditor::RefreshLayout()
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

void SolutionLegEditor::NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
