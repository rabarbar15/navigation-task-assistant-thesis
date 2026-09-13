#include "taskcreator/pages/PoiEditor.h"
#include "taskcreator/controls/CoordinateInput.h"
#include "taskcreator/TaskCreatorFrame.h"

#include "taskcreator/TaskCreatorController.h"

#include <wx/button.h>
#include <wx/combobox.h>
#include <wx/font.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/scrolwin.h>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace taskcreator {

namespace {

wxString FromUtf8(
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
    const wxCharBuffer buffer =
        value.ToUTF8();

    if (!buffer.data()) {
        return {};
    }

    return std::string(
        buffer.data()
    );
}

wxString BuildPoiLabel(
    const task::TaskPoi& poi
)
{
    wxString label =
        FromUtf8(
            poi.name
        );

    if (label.IsEmpty()) {
        label =
            FromUtf8(
                poi.id
            );
    }

    const wxString type =
        FromUtf8(
            poi.type
        );

    if (!type.IsEmpty()) {
        label += wxString::Format(
            " (%s)",
            type.c_str()
        );
    }

    return label;
}

void AddLabeledControl(
    wxBoxSizer* sizer,
    wxWindow* parent,
    const wxString& label,
    wxWindow* control
)
{
    sizer->Add(
        new wxStaticText(
            parent,
            wxID_ANY,
            label
        ),
        0,
        wxEXPAND |
            wxTOP |
            wxBOTTOM,
        4
    );

    sizer->Add(
        control,
        0,
        wxEXPAND |
            wxBOTTOM,
        8
    );
}

}

PoiEditor::PoiEditor(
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

void PoiEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Points of interest")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Add navigation objects which are "
                "relevant to the exercise, such as "
                "lighthouses, buoys or landmarks."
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

    auto* contentPanel =
        new wxPanel(
            sectionBox->GetStaticBox(),
            wxID_ANY
        );

    auto* contentSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    auto* listPanel =
        new wxPanel(
            contentPanel,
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
            _("Objects")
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
        wxEXPAND |
            wxBOTTOM,
        6
    );

    m_poiList =
        new wxListBox(
            listPanel,
            wxID_ANY
        );

    m_poiList->SetMinSize(
        wxSize(240, 300)
    );

    listSizer->Add(
        m_poiList,
        1,
        wxEXPAND |
            wxBOTTOM,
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

    buttonSizer->Add(
        m_addButton,
        1,
        wxRIGHT,
        4
    );

    buttonSizer->Add(
        m_pickOnMapButton,
        1,
        wxLEFT | wxRIGHT,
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
        wxEXPAND |
            wxRIGHT,
        16
    );

    m_formPanel =
        new wxPanel(
            contentPanel,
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
            _("Selected object")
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
        wxEXPAND |
            wxBOTTOM,
        6
    );

    m_nameCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY
        );

    AddLabeledControl(
        formSizer,
        m_formPanel,
        _("Name"),
        m_nameCtrl
    );

    m_typeCtrl =
        new wxComboBox(
            m_formPanel,
            wxID_ANY
        );

    m_typeCtrl->Append(
        _("lighthouse")
    );

    m_typeCtrl->Append(
        _("buoy")
    );

    m_typeCtrl->Append(
        _("beacon")
    );

    m_typeCtrl->Append(
        _("harbour")
    );

    m_typeCtrl->Append(
        _("landmark")
    );

    m_typeCtrl->Append(
        _("other")
    );

    m_descriptionCtrl =
        new wxTextCtrl(
            m_formPanel,
            wxID_ANY,
            wxString(),
            wxDefaultPosition,
            wxSize(-1, 90),
            wxTE_MULTILINE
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
        wxEXPAND |
            wxTOP |
            wxBOTTOM,
        4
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

    const wxString coordinateErrorReserve =
        _(
            "Latitude and longitude are "
            "not valid coordinates."
        );

    m_coordinateErrorText =
        new wxStaticText(
            m_formPanel,
            wxID_ANY,
            coordinateErrorReserve,
            wxDefaultPosition,
            wxDefaultSize,
            wxST_NO_AUTORESIZE
        );

    wxFont coordinateErrorFont =
        m_coordinateErrorText->GetFont();

    coordinateErrorFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    m_coordinateErrorText->SetFont(
        coordinateErrorFont
    );

    m_coordinateErrorText->SetMinSize(
        m_coordinateErrorText->GetBestSize()
    );

    m_coordinateErrorText->SetLabel(
        " "
    );

    formSizer->Add(
        m_coordinateErrorText,
        0,
        wxEXPAND | wxBOTTOM,
        4
    );

    AddLabeledControl(
        formSizer,
        m_formPanel,
        _("Type"),
        m_typeCtrl
    );

    AddLabeledControl(
        formSizer,
        m_formPanel,
        _("Description"),
        m_descriptionCtrl
    );

    m_formPanel->SetSizer(
        formSizer
    );

    contentSizer->Add(
        m_formPanel,
        1,
        wxEXPAND
    );

    contentPanel->SetSizer(
        contentSizer
    );

    sectionBox->Add(
        contentPanel,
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

void PoiEditor::BindEvents()
{
    m_poiList->Bind(
        wxEVT_LISTBOX,
        &PoiEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &PoiEditor::
            OnAddPoi,
        this
    );

    m_pickOnMapButton->Bind(
        wxEVT_BUTTON,
        &PoiEditor::
            OnPickPoiFromMap,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &PoiEditor::
            OnRemovePoi,
        this
    );

    m_nameCtrl->Bind(
        wxEVT_TEXT,
        &PoiEditor::
            OnPoiValueChanged,
        this
    );

    m_typeCtrl->Bind(
        wxEVT_TEXT,
        &PoiEditor::
            OnPoiValueChanged,
        this
    );

    m_descriptionCtrl->Bind(
        wxEVT_TEXT,
        &PoiEditor::
            OnPoiValueChanged,
        this
    );

    m_latitudeCtrl->Bind(
        wxEVT_TEXT,
        &PoiEditor::
            OnPoiValueChanged,
        this
    );

    m_longitudeCtrl->Bind(
        wxEVT_TEXT,
        &PoiEditor::
            OnPoiValueChanged,
        this
    );

    m_latitudeCtrl->Bind(
        wxEVT_KILL_FOCUS,
        &PoiEditor::
            OnCoordinateFocusLost,
        this
    );

    m_longitudeCtrl->Bind(
        wxEVT_KILL_FOCUS,
        &PoiEditor::
            OnCoordinateFocusLost,
        this
    );

}

void PoiEditor::LoadFromDraft()
{
    m_loading = true;

    RebuildList();

    if (m_poiList->GetCount() > 0) {
        m_poiList->SetSelection(
            0
        );

        LoadSelectedPoi();
    } else {
        ClearForm();
    }

    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();
}

void PoiEditor::RebuildList()
{
    m_poiList->Clear();

    const auto& pois =
        m_controller
            .GetDefinition()
            .pois;

    for (const task::TaskPoi& poi : pois) {
        m_poiList->Append(
            BuildPoiLabel(
                poi
            )
        );
    }
}

void PoiEditor::LoadSelectedPoi()
{
    const int index =
        GetSelectedIndex();

    const auto& pois =
        m_controller
            .GetDefinition()
            .pois;

    if (index < 0 ||
        index >= static_cast<int>(
            pois.size()
        )) {

        ClearForm();
        return;
    }

    const task::TaskPoi& poi =
        pois[
            static_cast<std::size_t>(
                index
            )
        ];

    m_nameCtrl->ChangeValue(
        FromUtf8(
            poi.name
        )
    );

    m_typeCtrl->ChangeValue(
        FromUtf8(
            poi.type
        )
    );

    m_descriptionCtrl->ChangeValue(
        FromUtf8(
            poi.description
        )
    );

    m_latitudeCtrl->SetCoordinate(
        poi.point.lat
    );

    m_longitudeCtrl->SetCoordinate(
        poi.point.lon
    );

    if (m_coordinateErrorText) {
        m_coordinateErrorText->SetLabel(
            " "
        );
    }
}

void PoiEditor::ClearForm()
{
    m_nameCtrl->ChangeValue(
        wxString()
    );

    m_typeCtrl->ChangeValue(
        wxString()
    );

    m_descriptionCtrl->ChangeValue(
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

void PoiEditor::UpdateFormState()
{
    const bool hasSelection =
        GetSelectedIndex() >= 0;

    m_removeButton->Enable(
        hasSelection
    );

    m_pickOnMapButton->Enable(
        hasSelection
    );

    m_formPanel->Enable(
        hasSelection
    );
}

void PoiEditor::OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedPoi();
    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();

    event.Skip();
}

void PoiEditor::OnPickPoiFromMap(
    wxCommandEvent& event
)
{
    if (GetSelectedIndex() < 0) {
        event.Skip();
        return;
    }

    auto* frame =
        dynamic_cast<TaskCreatorFrame*>(
            wxGetTopLevelParent(this)
        );

    if (frame) {
        frame->RequestPoiPick();
    }

    event.Skip();
}

void PoiEditor::OnAddPoi(
    wxCommandEvent& event
)
{
    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    task::TaskPoi poi;

    poi.id =
        m_controller.NextPoiId();

    poi.name =
        "New point of interest";

    poi.type =
        "other";

    poi.description.clear();

    poi.point =
        task::GeoPoint(
            0.0,
            0.0
        );

    poi.isValid = true;

    definition.pois.push_back(
        poi
    );

    m_loading = true;

    RebuildList();

    const int newIndex =
        static_cast<int>(
            definition.pois.size() - 1
        );

    m_poiList->SetSelection(
        newIndex
    );

    LoadSelectedPoi();
    UpdateFormState();

    m_loading = false;

    NotifySelectionChanged();
    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void PoiEditor::OnRemovePoi(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& pois =
        definition.pois;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                pois.size()
            )) {

        event.Skip();
        return;
    }

    pois.erase(
        pois.begin() +
        static_cast<std::ptrdiff_t>(
            selectedIndex
        )
    );

    m_loading = true;

    RebuildList();

    if (!pois.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    pois.size() - 1
                )
            );

        m_poiList->SetSelection(
            nextIndex
        );

        LoadSelectedPoi();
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

void PoiEditor::SetSelectedPoiFromMap(
    double latitude,
    double longitude
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& pois =
        definition.pois;

    if (
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                pois.size()
            )
    ) {
        return;
    }

    task::TaskPoi& poi =
        pois[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    poi.point =
        task::GeoPoint(
            latitude,
            longitude
        );

    poi.isValid = true;

    m_loading = true;

    LoadSelectedPoi();
    UpdateFormState();

    m_loading = false;

    NotifyDraftChanged();
}

void PoiEditor::OnPoiValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    const bool coordinateEdit =
        event.GetEventObject() ==
            m_latitudeCtrl ||
        event.GetEventObject() ==
            m_longitudeCtrl;

    UpdateSelectedPoi(
        !coordinateEdit
    );

    event.Skip();
}

void PoiEditor::OnCoordinateFocusLost(
    wxFocusEvent& event
)
{
    if (!m_loading) {

        CallAfter(
            [this]() {
                if (m_loading) {
                    return;
                }

                RefreshLayout();
                NotifyDraftChanged();
            }
        );
    }

    event.Skip();
}

void PoiEditor::UpdateSelectedPoi(
    bool notifyDraft
)
{
    const int selectedIndex =
        GetSelectedIndex();

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& pois =
        definition.pois;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                pois.size()
            )) {

        return;
    }

    task::TaskPoi& poi =
        pois[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    poi.name =
        ToUtf8(
            m_nameCtrl->GetValue()
        );

    poi.type =
        ToUtf8(
            m_typeCtrl->GetValue()
        );

    poi.description =
        ToUtf8(
            m_descriptionCtrl->GetValue()
        );

    const task::CoordinateParseResult
        latitudeResult =
            m_latitudeCtrl->ParseValue();

    const task::CoordinateParseResult
        longitudeResult =
            m_longitudeCtrl->ParseValue();

    const bool coordinatesValid =
        latitudeResult.isValid &&
        longitudeResult.isValid;

    wxString coordinateErrorMessage =
        " ";

    if (coordinatesValid) {
        poi.point =
            task::GeoPoint(
                latitudeResult.valueDeg,
                longitudeResult.valueDeg
            );

        poi.isValid = true;

    } else {

        poi.isValid = false;

        if (!latitudeResult.isValid &&
            !longitudeResult.isValid) {

            coordinateErrorMessage =
                _(
                    "Latitude and longitude are "
                    "not valid coordinates."
                );

        } else if (!latitudeResult.isValid) {
            coordinateErrorMessage =
                _(
                    "Latitude is not a valid "
                    "coordinate."
                );

        } else {
            coordinateErrorMessage =
                _(
                    "Longitude is not a valid "
                    "coordinate."
                );
        }
    }

    bool validationLayoutChanged = false;

    if (m_coordinateErrorText &&
        m_coordinateErrorText->GetLabel() !=
            coordinateErrorMessage) {

        m_coordinateErrorText->SetLabel(
            coordinateErrorMessage
        );

        validationLayoutChanged = true;
    }

    const wxString newListLabel =
        BuildPoiLabel(
            poi
        );

    const unsigned int listIndex =
        static_cast<unsigned int>(
            selectedIndex
        );

    if (m_poiList->GetString(
            listIndex
        ) != newListLabel) {

        m_poiList->SetString(
            listIndex,
            newListLabel
        );
    }

    if (validationLayoutChanged) {
        RefreshLayout();
    }

    if (notifyDraft) {
        NotifyDraftChanged();
    }
}

void PoiEditor::NotifySelectionChanged()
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

    const auto& pois =
        m_controller
            .GetDefinition()
            .pois;

    if (
        selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                pois.size()
            )
    ) {
        frame->SetSelectedPoiId(
            std::string()
        );

        return;
    }

    frame->SetSelectedPoiId(
        pois[
            static_cast<std::size_t>(
                selectedIndex
            )
        ].id
    );
}

int PoiEditor::GetSelectedIndex() const
{
    if (!m_poiList) {
        return wxNOT_FOUND;
    }

    return m_poiList->GetSelection();
}

void PoiEditor::RefreshLayout()
{

    if (m_formPanel) {
        m_formPanel->Layout();
    }

    if (m_poiList &&
        m_poiList->GetParent()) {

        m_poiList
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

void PoiEditor::NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
