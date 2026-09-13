#include "taskcreator/pages/SolutionPositionEditor.h"
#include "taskcreator/controls/CoordinateInput.h"
#include "taskcreator/TaskCreatorFrame.h"
#include "taskcreator/dialogs/NavigationCalculationDialog.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/font.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/scrolwin.h>
#include <wx/msgdlg.h>

#include <algorithm>
#include <cstddef>
#include <utility>
#include "navigation/NavigationEngine.h"
#include <wx/dialog.h>
#include <cmath>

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

    if (!position.id.empty()) {
        label += wxString::Format(
            " [%s]",
            ToWxString(
                position.id
            ).c_str()
        );
    }

    return label;
}

}

SolutionPositionEditor::
SolutionPositionEditor(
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

void SolutionPositionEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Reference positions")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define the expected positions used "
                "by the reference solution and student "
                "step validation."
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
            _("Positions")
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

    m_positionList =
        new wxListBox(
            listPanel,
            wxID_ANY
        );

    m_positionList->SetMinSize(
        wxSize(260, 260)
    );

    listSizer->Add(
        m_positionList,
        1,
        wxEXPAND | wxBOTTOM,
        8
    );

    auto* buttonsSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_addButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Add")
        );

    m_pickOnMapButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Pick on map")
        );

    m_removeButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Remove")
        );

    m_calculateButton =
        new wxButton(
            listPanel,
            wxID_ANY,
            _("Calculate...")
        );

    buttonsSizer->Add(
        m_addButton,
        1,
        wxRIGHT,
        4
    );

    buttonsSizer->Add(
        m_pickOnMapButton,
        1,
        wxLEFT | wxRIGHT,
        4
    );

    buttonsSizer->Add(
        m_removeButton,
        1,
        wxLEFT,
        4
    );

    listSizer->Add(
        buttonsSizer,
        0,
        wxEXPAND | wxBOTTOM,
        6
    );

    listSizer->Add(
        m_calculateButton,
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
            _("Selected position")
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

    auto* idRow =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    idRow->Add(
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

    idRow->Add(
        m_idText,
        0,
        wxALIGN_CENTER_VERTICAL
    );

    formSizer->Add(
        idRow,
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
        _("For example: PZ 0848")
    );

    formSizer->Add(
        m_labelCtrl,
        0,
        wxEXPAND | wxBOTTOM,
        10
    );

    auto* coordinatesGrid =
        new wxFlexGridSizer(
            2,
            8,
            12
        );

    coordinatesGrid->AddGrowableCol(
        0,
        1
    );

    coordinatesGrid->AddGrowableCol(
        1,
        1
    );

    auto* latitudeSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    latitudeSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            wxString::FromUTF8("Latitude")
        ),
        0,
        wxBOTTOM,
        4
    );

    m_latitudeCtrl =
        new CoordinateInput(
            m_formPanel,
            task::CoordinateAxis::Latitude
        );

    latitudeSizer->Add(
        m_latitudeCtrl,
        0,
        wxEXPAND
    );

    coordinatesGrid->Add(
        latitudeSizer,
        1,
        wxEXPAND
    );

    auto* longitudeSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    longitudeSizer->Add(
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            wxString::FromUTF8("Longitude")
        ),
        0,
        wxBOTTOM,
        4
    );

    m_longitudeCtrl =
        new CoordinateInput(
            m_formPanel,
            task::CoordinateAxis::Longitude
        );

    longitudeSizer->Add(
        m_longitudeCtrl,
        0,
        wxEXPAND
    );

    coordinatesGrid->Add(
        longitudeSizer,
        1,
        wxEXPAND
    );

    formSizer->Add(
        coordinatesGrid,
        0,
        wxEXPAND | wxBOTTOM,
        6
    );

    auto* coordinateHintText =
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            wxString::FromUTF8(
                "Accepted formats: decimal degrees, "
                "DDM (55°40.100'N) or "
                "DMS (55°40'06\"N)."
            )
        );

    formSizer->Add(
        coordinateHintText,
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    m_coordinateErrorText =
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            " "
        );

    wxFont coordinateErrorFont =
        m_coordinateErrorText->GetFont();

    coordinateErrorFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    m_coordinateErrorText->SetFont(
        coordinateErrorFont
    );

    formSizer->Add(
        m_coordinateErrorText,
        0,
        wxEXPAND | wxBOTTOM,
        6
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

void SolutionPositionEditor::BindEvents()
{
    m_positionList->Bind(
        wxEVT_LISTBOX,
        &SolutionPositionEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &SolutionPositionEditor::
            OnAddPosition,
        this
    );

    m_pickOnMapButton->Bind(
        wxEVT_BUTTON,
        &SolutionPositionEditor::
            OnPickPositionFromMap,
        this
    );

    m_calculateButton->Bind(
        wxEVT_BUTTON,
        &SolutionPositionEditor::
            OnCalculateNavigationValues,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &SolutionPositionEditor::
            OnRemovePosition,
        this
    );

    m_labelCtrl->Bind(
        wxEVT_TEXT,
        &SolutionPositionEditor::
            OnPositionValueChanged,
        this
    );

    m_latitudeCtrl->Bind(
        wxEVT_TEXT,
        &SolutionPositionEditor::
            OnPositionValueChanged,
        this
    );

    m_longitudeCtrl->Bind(
        wxEVT_TEXT,
        &SolutionPositionEditor::
            OnPositionValueChanged,
        this
    );

}

void SolutionPositionEditor::LoadFromDraft()
{
    m_loading = true;

    RebuildList();

    if (m_positionList->GetCount() > 0) {
        m_positionList->SetSelection(
            0
        );

        LoadSelectedPosition();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifySelectionChanged();
}

void SolutionPositionEditor::RebuildList()
{
    m_positionList->Clear();

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    for (const task::SolutionPosition& position :
         positions) {

        m_positionList->Append(
            BuildPositionLabel(
                position
            )
        );
    }
}

void SolutionPositionEditor::
LoadSelectedPosition()
{
    const int index =
        GetSelectedIndex();

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    if (index < 0 ||
        index >= static_cast<int>(
            positions.size()
        )) {

        ClearForm();
        return;
    }

    const task::SolutionPosition& position =
        positions[
            static_cast<std::size_t>(
                index
            )
        ];

    m_idText->SetLabel(
        ToWxString(
            position.id
        )
    );

    m_labelCtrl->ChangeValue(
        position.label
    );

    m_latitudeCtrl->SetCoordinate(
        position.point.lat
    );

    m_longitudeCtrl->SetCoordinate(
        position.point.lon
    );

    if (m_coordinateErrorText) {
        m_coordinateErrorText->SetLabel(
            " "
        );
    }

}

void SolutionPositionEditor::ClearForm()
{
    m_idText->SetLabel(
        wxString::FromUTF8("—")
    );

    m_labelCtrl->ChangeValue(
        wxString()
    );

    m_latitudeCtrl->ClearCoordinate();
    m_longitudeCtrl->ClearCoordinate();

    if (m_coordinateErrorText) {
        m_coordinateErrorText->SetLabel(
            " "
        );
    }

}

void SolutionPositionEditor::UpdateFormState()
{
    const bool hasSelection =
        GetSelectedIndex() >= 0;

    m_removeButton->Enable(
        hasSelection
    );

    m_pickOnMapButton->Enable(
        hasSelection
    );

    m_calculateButton->Enable(
        hasSelection
    );

    m_formPanel->Enable(
        hasSelection
    );

}

void SolutionPositionEditor::
OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedPosition();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifySelectionChanged();

    event.Skip();
}

void SolutionPositionEditor::OnPickPositionFromMap(
    wxCommandEvent& event
)
{
    auto* frame =
        dynamic_cast<TaskCreatorFrame*>(
            wxGetTopLevelParent(this)
        );

    if (frame) {
        frame->RequestReferencePositionPick();
    }

    event.Skip();
}

void SolutionPositionEditor::
OnCalculateNavigationValues(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    const task::TaskDefinition& currentDefinition =
        m_controller.GetDefinition();

    const auto& positions =
        currentDefinition.solution.positions;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                positions.size()
            )) {

        event.Skip();
        return;
    }

    const task::SolutionPosition& startPosition =
        positions[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    const std::string startPositionId =
        startPosition.id;

    const task::GeoPoint startPoint =
        startPosition.point;

    if (!std::isfinite(startPoint.lat) ||
        !std::isfinite(startPoint.lon) ||
        startPoint.lat < -90.0 ||
        startPoint.lat > 90.0 ||
        startPoint.lon < -180.0 ||
        startPoint.lon > 180.0) {

        wxMessageBox(
            _(
                "The selected start position has "
                "invalid coordinates."
            ),
            _("Calculate navigation values"),
            wxOK | wxICON_ERROR,
            this
        );

        return;
    }

    const wxString startName =
        startPosition.label.IsEmpty()
            ? ToWxString(
                  startPositionId
              )
            : startPosition.label;

    std::vector<
        NavigationKnownPositionOption
    > knownEndPositions;

    for (std::size_t i = 0;
         i < positions.size();
         ++i) {

        if (static_cast<int>(i) ==
            selectedIndex) {

            continue;
        }

        const task::SolutionPosition& position =
            positions[i];

        if (!position.isValid) {
            continue;
        }

        if (!std::isfinite(position.point.lat) ||
            !std::isfinite(position.point.lon) ||
            position.point.lat < -90.0 ||
            position.point.lat > 90.0 ||
            position.point.lon < -180.0 ||
            position.point.lon > 180.0) {

            continue;
        }

        NavigationKnownPositionOption option;

        option.id =
            position.id;

        option.label =
            position.label;

        option.point =
            position.point;

        knownEndPositions.push_back(
            option
        );
    }

    NavigationCalculationDialog dialog(
        this,
        startName,
        startPositionId,
        startPoint
    );

    dialog.SetKnownEndPositions(
        knownEndPositions
    );

    if (dialog.ShowModal() != wxID_OK ||
        !dialog.HasCalculatedPosition()) {

        event.Skip();
        return;
    }

    const NavigationCalculationResult calculation =
        dialog.GetCalculationResult();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    std::string targetPositionId;

    int targetPositionIndex =
        wxNOT_FOUND;

    if (calculation.UsesExistingEndPosition()) {
        targetPositionId =
            calculation.existingEndPositionId;

        for (std::size_t i = 0;
             i < definition.solution
                       .positions.size();
             ++i) {

            if (definition.solution
                    .positions[i].id ==
                targetPositionId) {

                targetPositionIndex =
                    static_cast<int>(i);

                break;
            }
        }

        if (targetPositionIndex ==
            wxNOT_FOUND) {

            wxMessageBox(
                _(
                    "The selected end position "
                    "no longer exists."
                ),
                _("Calculate navigation values"),
                wxOK | wxICON_ERROR,
                this
            );

            event.Skip();
            return;
        }
    }
    else {

        task::SolutionPosition newPosition;

        newPosition.id =
            m_controller.NextPositionId();

        newPosition.label =
            calculation.label;

        if (newPosition.label.IsEmpty()) {
            newPosition.label =
                _("Calculated reference position");
        }

        newPosition.point =
            calculation.endPoint;

        newPosition.hasLogNm =
            false;

        newPosition.logNm =
            0.0;

        newPosition.isValid =
            true;

        targetPositionId =
            newPosition.id;

        definition.solution
            .positions
            .push_back(
                newPosition
            );

        targetPositionIndex =
            static_cast<int>(
                definition.solution
                    .positions.size() - 1
            );
    }

    if (calculation.createReferenceLeg) {
        task::SolutionLeg* targetLeg =
            nullptr;

        for (auto& leg :
             definition.solution.legs) {

            if (leg.fromPositionId ==
                    startPositionId &&
                leg.toPositionId ==
                    targetPositionId) {

                targetLeg =
                    &leg;

                break;
            }
        }

        if (targetLeg != nullptr) {
            targetLeg->courseOverGroundDeg =
                calculation.courseOverGroundDeg;

            targetLeg->distanceNm =
                calculation.distanceNm;

            targetLeg->hasCourseOverGroundDeg =
                true;

            targetLeg->hasDistanceNm =
                true;

            targetLeg->isValid =
                true;
        }
        else {
            task::SolutionLeg leg;

            leg.id =
                m_controller.NextLegId();

            leg.fromPositionId =
                startPositionId;

            leg.toPositionId =
                targetPositionId;

            leg.courseOverGroundDeg =
                calculation.courseOverGroundDeg;

            leg.distanceNm =
                calculation.distanceNm;

            leg.hasCourseOverGroundDeg =
                true;

            leg.hasDistanceNm =
                true;

            leg.isValid =
                true;

            definition.solution
                .legs
                .push_back(
                    leg
                );
        }
    }

    m_loading =
        true;

    RebuildList();

    m_positionList->SetSelection(
        targetPositionIndex
    );

    LoadSelectedPosition();
    UpdateFormState();

    m_loading =
        false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void SolutionPositionEditor::OnAddPosition(
    wxCommandEvent& event
)
{
    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    task::SolutionPosition position;

    position.id =
        m_controller.NextPositionId();

    position.label =
        _("New reference position");

    if (definition.chartBounds.isValid) {
        position.point =
            definition.chartBounds.Center();
    } else {
        position.point =
            task::GeoPoint(
                0.0,
                0.0
            );
    }

    position.hasLogNm = false;
    position.logNm = 0.0;
    position.isValid = true;

    definition.solution
        .positions
        .push_back(position);

    m_loading = true;

    RebuildList();

    const int newIndex =
        static_cast<int>(
            definition.solution
                .positions
                .size() - 1
        );

    m_positionList->SetSelection(
        newIndex
    );

    LoadSelectedPosition();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void SolutionPositionEditor::SetSelectedPositionFromMap(
    double latitude,
    double longitude
)
{
    const int selectedIndex =
        GetSelectedIndex();

    if (selectedIndex < 0) {
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& positions =
        definition.solution.positions;

    if (selectedIndex >=
        static_cast<int>(
            positions.size()
        )) {

        return;
    }

    task::SolutionPosition& position =
        positions[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    position.point =
        task::GeoPoint(
            latitude,
            longitude
        );

    position.isValid = true;

    m_loading = true;

    LoadSelectedPosition();
    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();
}

void SolutionPositionEditor::
OnRemovePosition(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    const task::TaskDefinition&
        currentDefinition =
            m_controller.GetDefinition();

    const auto& currentPositions =
        currentDefinition
            .solution
            .positions;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                currentPositions.size()
            )) {

        event.Skip();
        return;
    }

    const task::SolutionPosition&
        selectedPosition =
            currentPositions[
                static_cast<std::size_t>(
                    selectedIndex
                )
            ];

    const std::string positionId =
        selectedPosition.id;

    const std::size_t connectedLegCount =
        static_cast<std::size_t>(
            std::count_if(
                currentDefinition
                    .solution
                    .legs
                    .begin(),
                currentDefinition
                    .solution
                    .legs
                    .end(),
                [&positionId](
                    const task::SolutionLeg& leg
                ) {
                    return
                        leg.fromPositionId ==
                            positionId ||
                        leg.toPositionId ==
                            positionId;
                }
            )
        );

    if (connectedLegCount > 0) {
        const wxString positionLabel =
            selectedPosition.label.IsEmpty()
                ? wxString::FromUTF8(
                      positionId.c_str()
                  )
                : selectedPosition.label;

        const int answer =
            wxMessageBox(
                wxString::Format(
                    _(
                        "Position \"%s\" is used by "
                        "%llu reference leg(s).\n\n"
                        "Remove the position and all "
                        "connected legs?"
                    ),
                    positionLabel.c_str(),
                    static_cast<
                        unsigned long long
                    >(
                        connectedLegCount
                    )
                ),
                _("Remove reference position"),
                wxYES_NO |
                    wxNO_DEFAULT |
                    wxICON_WARNING,
                this
            );

        if (answer != wxYES) {
            return;
        }
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& legs =
        definition.solution.legs;

    legs.erase(
        std::remove_if(
            legs.begin(),
            legs.end(),
            [&positionId](
                const task::SolutionLeg& leg
            ) {
                return
                    leg.fromPositionId ==
                        positionId ||
                    leg.toPositionId ==
                        positionId;
            }
        ),
        legs.end()
    );

    auto& positions =
        definition.solution.positions;

    positions.erase(
        positions.begin() +
        static_cast<std::ptrdiff_t>(
            selectedIndex
        )
    );

    m_loading = true;

    RebuildList();

    if (!positions.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    positions.size() - 1
                )
            );

        m_positionList->SetSelection(
            nextIndex
        );

        LoadSelectedPosition();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void SolutionPositionEditor::
OnPositionValueChanged(
    wxCommandEvent& event
)
{
    if (!m_loading) {
        UpdateSelectedPosition();
    }

    event.Skip();
}

void SolutionPositionEditor::
UpdateSelectedPosition()
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& positions =
        definition.solution.positions;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                positions.size()
            )) {

        return;
    }

    task::SolutionPosition& position =
        positions[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    position.label =
        m_labelCtrl->GetValue();

    const task::CoordinateParseResult
        latitudeResult =
            m_latitudeCtrl->ParseValue();

    const task::CoordinateParseResult
        longitudeResult =
            m_longitudeCtrl->ParseValue();

    const bool coordinatesValid =
        latitudeResult.isValid &&
        longitudeResult.isValid;

    if (coordinatesValid) {
        position.point =
            task::GeoPoint(
                latitudeResult.valueDeg,
                longitudeResult.valueDeg
            );

        position.isValid = true;

        if (m_coordinateErrorText) {
            m_coordinateErrorText->SetLabel(
                " "
            );
        }
    } else {

        position.isValid = false;

        if (m_coordinateErrorText) {
            if (!latitudeResult.isValid &&
                !longitudeResult.isValid) {

                m_coordinateErrorText->SetLabel(
                    _(
                        "Latitude and longitude are "
                        "not valid coordinates."
                    )
                );

            } else if (!latitudeResult.isValid) {
                m_coordinateErrorText->SetLabel(
                    _(
                        "Latitude is not a valid "
                        "coordinate."
                    )
                );

            } else {
                m_coordinateErrorText->SetLabel(
                    _(
                        "Longitude is not a valid "
                        "coordinate."
                    )
                );
            }
        }
    }

    m_positionList->SetString(
        static_cast<unsigned int>(
            selectedIndex
        ),
        BuildPositionLabel(
            position
        )
    );

    NotifyDraftChanged();
}

int SolutionPositionEditor::
GetSelectedIndex() const
{
    if (!m_positionList) {
        return wxNOT_FOUND;
    }

    return m_positionList->GetSelection();
}

void SolutionPositionEditor::RefreshLayout()
{

    if (m_formPanel) {
        m_formPanel->Layout();
    }

    if (m_positionList &&
        m_positionList->GetParent()) {

        m_positionList
            ->GetParent()
            ->Layout();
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

void SolutionPositionEditor::
NotifySelectionChanged()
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

    const auto& positions =
        m_controller
            .GetDefinition()
            .solution
            .positions;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                positions.size()
            )) {

        frame->SetSelectedReferencePositionId(
            std::string()
        );

        return;
    }

    frame->SetSelectedReferencePositionId(
        positions[
            static_cast<std::size_t>(
                selectedIndex
            )
        ].id
    );
}

void SolutionPositionEditor::
NotifyDraftChanged()
{
    NotifySelectionChanged();
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
