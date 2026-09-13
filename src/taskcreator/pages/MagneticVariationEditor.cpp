#include "taskcreator/pages/MagneticVariationEditor.h"

#include "taskcreator/controls/CoordinateInput.h"
#include "taskcreator/TaskCreatorController.h"
#include "navigation/magnetic/WmmMagneticModel.h"

#include <wx/listbox.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/datetime.h>
#include <wx/msgdlg.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

#include <algorithm>
#include <utility>

namespace taskcreator {

namespace {

wxSpinCtrlDouble* CreateDoubleControl(
    wxWindow* parent,
    double minimum,
    double maximum,
    double value,
    double increment,
    unsigned int digits
)
{
    auto* control =
        new wxSpinCtrlDouble(
            parent,
            wxID_ANY
        );

    control->SetRange(
        minimum,
        maximum
    );

    control->SetIncrement(
        increment
    );

    control->SetDigits(
        digits
    );

    control->SetValue(
        value
    );

    control->SetMinSize(
        wxSize(120, -1)
    );

    return control;
}

void AddField(
    wxFlexGridSizer* grid,
    wxWindow* parent,
    const wxString& label,
    wxWindow* control
)
{
    auto* fieldSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    fieldSizer->Add(
        new wxStaticText(
            parent,
            wxID_ANY,
            label
        ),
        0,
        wxBOTTOM,
        4
    );

    fieldSizer->Add(
        control,
        0,
        wxEXPAND
    );

    grid->Add(
        fieldSizer,
        1,
        wxEXPAND
    );
}

task::MagneticVariationEntry
CreateDefaultMagneticVariationEntry(
    const task::TaskDefinition& definition
)
{
    task::MagneticVariationEntry entry;

    entry.baseYear =
        wxDateTime::Now().GetYear();

    entry.rangeNm = 50.0;
    entry.isValid = true;

    if (definition.chartBounds.isValid) {
        const task::GeoPoint center =
            definition.chartBounds.Center();

        entry.lat = center.lat;
        entry.lon = center.lon;
    }

    return entry;
}

wxString BuildEntryLabel(
    const task::MagneticVariationEntry& entry,
    std::size_t index
)
{
    return wxString::Format(
        wxString::FromUTF8(
            "Entry %lu — %.2f° / %d"
        ),
        static_cast<unsigned long>(
            index + 1
        ),
        entry.baseDeg,
        entry.baseYear
    );
}

}

MagneticVariationEditor::
MagneticVariationEditor(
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

void MagneticVariationEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Magnetic variation")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define one or more magnetic variation "
                "areas used throughout this navigation task."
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

    m_enabledCheckBox =
        new wxCheckBox(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _("Include magnetic variation")
        );

    sectionBox->Add(
        m_enabledCheckBox,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    m_contentPanel =
        new wxPanel(
            sectionBox->GetStaticBox(),
            wxID_ANY
        );

    auto* contentSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_listPanel =
        new wxPanel(
            m_contentPanel,
            wxID_ANY
        );

    auto* listSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    listSizer->Add(
        new wxStaticText(
            m_listPanel,
            wxID_ANY,
            _("Variation entries")
        ),
        0,
        wxBOTTOM,
        4
    );

    m_entryList =
        new wxListBox(
            m_listPanel,
            wxID_ANY
        );

    m_entryList->SetMinSize(
        wxSize(260, 130)
    );

    listSizer->Add(
        m_entryList,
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
            m_listPanel,
            wxID_ADD,
            _("Add")
        );

    m_removeButton =
        new wxButton(
            m_listPanel,
            wxID_REMOVE,
            _("Remove")
        );

    buttonSizer->Add(
        m_addButton,
        0,
        wxRIGHT,
        6
    );

    buttonSizer->Add(
        m_removeButton,
        0
    );

    listSizer->Add(
        buttonSizer,
        0,
        wxEXPAND
    );

    m_listPanel->SetSizer(
        listSizer
    );

    m_fieldsPanel =
        new wxPanel(
            m_contentPanel,
            wxID_ANY
        );

    auto* fieldsSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* fieldsGrid =
        new wxFlexGridSizer(
            3,
            8,
            12
        );

    fieldsGrid->AddGrowableCol(
        0,
        1
    );

    fieldsGrid->AddGrowableCol(
        1,
        1
    );

    fieldsGrid->AddGrowableCol(
        2,
        1
    );

    m_baseDegCtrl =
        CreateDoubleControl(
            m_fieldsPanel,
            -180.0,
            180.0,
            0.0,
            0.1,
            2
        );

    m_baseYearCtrl =
        new wxSpinCtrl(
            m_fieldsPanel,
            wxID_ANY
        );

    m_baseYearCtrl->SetRange(
        0,
        9999
    );

    m_baseYearCtrl->SetValue(
        wxDateTime::Now().GetYear()
    );

    m_baseYearCtrl->SetMinSize(
        wxSize(120, -1)
    );

    m_annualChangeCtrl =
        CreateDoubleControl(
            m_fieldsPanel,
            -10.0,
            10.0,
            0.0,
            0.01,
            3
        );

    m_latitudeCtrl =
        new CoordinateInput(
            m_fieldsPanel,
            task::CoordinateAxis::Latitude
        );

    m_longitudeCtrl =
        new CoordinateInput(
            m_fieldsPanel,
            task::CoordinateAxis::Longitude
        );

    m_rangeNmCtrl =
        CreateDoubleControl(
            m_fieldsPanel,
            0.0,
            10000.0,
            50.0,
            1.0,
            1
        );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        wxString::FromUTF8(
            "Base variation (°)"
        ),
        m_baseDegCtrl
    );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        _("Base year"),
        m_baseYearCtrl
    );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        wxString::FromUTF8(
            "Annual change (°/year)"
        ),
        m_annualChangeCtrl
    );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        _("Latitude"),
        m_latitudeCtrl
    );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        _("Longitude"),
        m_longitudeCtrl
    );

    AddField(
        fieldsGrid,
        m_fieldsPanel,
        _("Range (NM)"),
        m_rangeNmCtrl
    );

    fieldsSizer->Add(
        fieldsGrid,
        0,
        wxEXPAND |
            wxBOTTOM,
        8
    );

    m_calculateWmmButton =
        new wxButton(
            m_fieldsPanel,
            wxID_ANY,
            _("Calculate from WMM2025")
        );

    fieldsSizer->Add(
        m_calculateWmmButton,
        0,
        wxTOP |
            wxBOTTOM,
        4
    );

    auto* wmmHint =
        new wxStaticText(
            m_fieldsPanel,
            wxID_ANY,
            _(
                "Uses the selected coordinates and base year. "
                "WMM2025 supports years 2025-2030."
            )
        );

    wmmHint->Wrap(
        600
    );

    fieldsSizer->Add(
        wmmHint,
        0,
        wxEXPAND |
            wxBOTTOM,
        8
    );

    auto* coordinateFormatHint =
        new wxStaticText(
            m_fieldsPanel,
            wxID_ANY,
            wxString::FromUTF8(
                "Coordinates accept decimal degrees, "
                "DDM (55°40.100'N) or "
                "DMS (55°40'06\"N)."
            )
        );

    fieldsSizer->Add(
        coordinateFormatHint,
        0,
        wxEXPAND |
            wxBOTTOM,
        6
    );

    const wxString coordinateErrorReserve =
        _(
            "Latitude or longitude is not "
            "a valid coordinate."
        );

    m_coordinateErrorText =
        new wxStaticText(
            m_fieldsPanel,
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

    fieldsSizer->Add(
        m_coordinateErrorText,
        0,
        wxEXPAND
    );

    m_fieldsPanel->SetSizer(
        fieldsSizer
    );

    contentSizer->Add(
        m_listPanel,
        1,
        wxEXPAND |
            wxRIGHT,
        12
    );

    contentSizer->Add(
        m_fieldsPanel,
        2,
        wxEXPAND
    );

    m_contentPanel->SetSizer(
        contentSizer
    );

    sectionBox->Add(
        m_contentPanel,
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
                "Each entry defines magnetic variation "
                "for its location and range. The value is "
                "defined for the base year and adjusted "
                "using the annual change."
            )
        );

    hintText->Wrap(
        700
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

void MagneticVariationEditor::BindEvents()
{
    m_enabledCheckBox->Bind(
        wxEVT_CHECKBOX,
        &MagneticVariationEditor::
            OnEnabledChanged,
        this
    );

    m_entryList->Bind(
        wxEVT_LISTBOX,
        &MagneticVariationEditor::
            OnSelectionChanged,
        this
    );

    m_addButton->Bind(
        wxEVT_BUTTON,
        &MagneticVariationEditor::
            OnAddEntry,
        this
    );

    m_removeButton->Bind(
        wxEVT_BUTTON,
        &MagneticVariationEditor::
            OnRemoveEntry,
        this
    );

    m_baseDegCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_baseYearCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_annualChangeCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_latitudeCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_longitudeCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_latitudeCtrl->Bind(
        wxEVT_KILL_FOCUS,
        &MagneticVariationEditor::
            OnCoordinateFocusLost,
        this
    );

    m_longitudeCtrl->Bind(
        wxEVT_KILL_FOCUS,
        &MagneticVariationEditor::
            OnCoordinateFocusLost,
        this
    );

    m_rangeNmCtrl->Bind(
        wxEVT_TEXT,
        &MagneticVariationEditor::
            OnValueChanged,
        this
    );

    m_calculateWmmButton->Bind(
        wxEVT_BUTTON,
        &MagneticVariationEditor::
            OnCalculateFromWmm,
        this
    );

}

void MagneticVariationEditor::LoadFromDraft()
{
    m_loading = true;

    const auto& entries =
        m_controller
            .GetDefinition()
            .navigation
            .magneticVariationList;

    m_enabledCheckBox->SetValue(
        !entries.empty()
    );

    RebuildList();

    if (!entries.empty()) {
        m_entryList->SetSelection(
            0
        );

        LoadSelectedEntry();

    } else {
        ClearForm();
    }

    UpdateControlsState();

    m_loading = false;

    RefreshLayout();
}

void MagneticVariationEditor::
OnEnabledChanged(
    wxCommandEvent& event
)
{
    if (m_loading) {
        event.Skip();
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& entries =
        definition.navigation
            .magneticVariationList;

    if (m_enabledCheckBox->IsChecked()) {
        if (entries.empty()) {
            entries.push_back(
                CreateDefaultMagneticVariationEntry(
                    definition
                )
            );
        }

    } else {
        entries.clear();
    }

    m_loading = true;

    RebuildList();

    if (!entries.empty()) {
        m_entryList->SetSelection(
            0
        );

        LoadSelectedEntry();

    } else {
        ClearForm();
    }

    UpdateControlsState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void MagneticVariationEditor::
OnValueChanged(
    wxCommandEvent& event
)
{
    if (m_loading ||
        !m_enabledCheckBox->IsChecked()) {

        event.Skip();
        return;
    }

    const bool coordinateEdit =
        event.GetEventObject() ==
            m_latitudeCtrl ||
        event.GetEventObject() ==
            m_longitudeCtrl;

    UpdateSelectedEntry(
        !coordinateEdit
    );

    event.Skip();
}

void MagneticVariationEditor::
UpdateControlsState()
{
    const bool enabled =
        m_enabledCheckBox &&
        m_enabledCheckBox->IsChecked();

    const bool hasSelection =
        enabled &&
        GetSelectedIndex() >= 0;

    if (m_entryList) {
        m_entryList->Enable(
            enabled
        );
    }

    if (m_addButton) {
        m_addButton->Enable(
            enabled
        );
    }

    if (m_removeButton) {
        m_removeButton->Enable(
            hasSelection
        );
    }

    if (m_fieldsPanel) {
        m_fieldsPanel->Enable(
            hasSelection
        );
    }
}

void MagneticVariationEditor::RebuildList()
{
    if (!m_entryList) {
        return;
    }

    m_entryList->Clear();

    const auto& entries =
        m_controller
            .GetDefinition()
            .navigation
            .magneticVariationList;

    for (std::size_t index = 0;
         index < entries.size();
         ++index) {

        m_entryList->Append(
            BuildEntryLabel(
                entries[index],
                index
            )
        );
    }
}

void MagneticVariationEditor::LoadSelectedEntry()
{
    const int selectedIndex =
        GetSelectedIndex();

    const auto& entries =
        m_controller
            .GetDefinition()
            .navigation
            .magneticVariationList;

    if (selectedIndex < 0 ||
        selectedIndex >=
            static_cast<int>(
                entries.size()
            )) {

        ClearForm();
        return;
    }

    const task::MagneticVariationEntry& entry =
        entries[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    m_baseDegCtrl->SetValue(
        entry.baseDeg
    );

    m_baseYearCtrl->SetValue(
        entry.baseYear > 0
            ? entry.baseYear
            : wxDateTime::Now().GetYear()
    );

    m_annualChangeCtrl->SetValue(
        entry.annualChangeDeg
    );

    m_latitudeCtrl->SetCoordinate(
        entry.lat
    );

    m_longitudeCtrl->SetCoordinate(
        entry.lon
    );

    m_rangeNmCtrl->SetValue(
        entry.rangeNm
    );

    if (m_coordinateErrorText) {
        m_coordinateErrorText->SetLabel(
            entry.isValid
                ? wxString(" ")
                : _(
                    "Latitude or longitude is not "
                    "a valid coordinate."
                )
        );
    }
}

void MagneticVariationEditor::ClearForm()
{
    m_baseDegCtrl->SetValue(
        0.0
    );

    m_baseYearCtrl->SetValue(
        wxDateTime::Now().GetYear()
    );

    m_annualChangeCtrl->SetValue(
        0.0
    );

    m_latitudeCtrl->ClearCoordinate();
    m_longitudeCtrl->ClearCoordinate();

    m_rangeNmCtrl->SetValue(
        50.0
    );

    if (m_coordinateErrorText) {
        m_coordinateErrorText->SetLabel(
            " "
        );
    }
}

void MagneticVariationEditor::
OnSelectionChanged(
    wxCommandEvent& event
)
{
    m_loading = true;

    LoadSelectedEntry();
    UpdateControlsState();

    m_loading = false;

    RefreshLayout();

    event.Skip();
}

void MagneticVariationEditor::
OnAddEntry(
    wxCommandEvent& event
)
{
    if (m_loading ||
        !m_enabledCheckBox->IsChecked()) {

        event.Skip();
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& entries =
        definition.navigation
            .magneticVariationList;

    entries.push_back(
        CreateDefaultMagneticVariationEntry(
            definition
        )
    );

    const int newIndex =
        static_cast<int>(
            entries.size() - 1
        );

    m_loading = true;

    RebuildList();

    m_entryList->SetSelection(
        newIndex
    );

    LoadSelectedEntry();
    UpdateControlsState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void MagneticVariationEditor::
OnRemoveEntry(
    wxCommandEvent& event
)
{
    const int selectedIndex =
        GetSelectedIndex();

    if (m_loading ||
        selectedIndex < 0) {

        event.Skip();
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& entries =
        definition.navigation
            .magneticVariationList;

    if (selectedIndex >=
        static_cast<int>(
            entries.size()
        )) {

        event.Skip();
        return;
    }

    entries.erase(
        entries.begin() +
            selectedIndex
    );

    m_loading = true;

    RebuildList();

    if (!entries.empty()) {
        const int nextIndex =
            std::min(
                selectedIndex,
                static_cast<int>(
                    entries.size() - 1
                )
            );

        m_entryList->SetSelection(
            nextIndex
        );

        LoadSelectedEntry();

    } else {

        m_enabledCheckBox->SetValue(
            false
        );

        ClearForm();
    }

    UpdateControlsState();

    m_loading = false;

    RefreshLayout();
    NotifyDraftChanged();

    event.Skip();
}

void MagneticVariationEditor::
OnCoordinateFocusLost(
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

void MagneticVariationEditor::
OnCalculateFromWmm(
    wxCommandEvent& event
)
{
    if (m_loading ||
        !m_enabledCheckBox->IsChecked() ||
        GetSelectedIndex() < 0) {

        event.Skip();
        return;
    }

    const task::CoordinateParseResult
        latitudeResult =
            m_latitudeCtrl->ParseValue();

    const task::CoordinateParseResult
        longitudeResult =
            m_longitudeCtrl->ParseValue();

    if (!latitudeResult.isValid ||
        !longitudeResult.isValid) {

        wxMessageBox(
            _(
                "Enter valid latitude and longitude "
                "before calculating magnetic variation."
            ),
            _("WMM2025"),
            wxOK | wxICON_WARNING,
            this
        );

        event.Skip();
        return;
    }

    const int baseYear =
        m_baseYearCtrl->GetValue();

    const auto result =
        task::magnetic::
            WmmMagneticModel::Calculate(
                latitudeResult.valueDeg,
                longitudeResult.valueDeg,
                static_cast<double>(
                    baseYear
                )
            );

    if (!result.valid) {
        wxMessageBox(
            _(
                "WMM2025 could not calculate magnetic "
                "variation for these values. "
                "The base year must be between "
                "2025 and 2030."
            ),
            _("WMM2025"),
            wxOK | wxICON_WARNING,
            this
        );

        event.Skip();
        return;
    }

    m_loading = true;

    m_baseDegCtrl->SetValue(
        result.declinationDeg
    );

    m_annualChangeCtrl->SetValue(
        result.annualChangeDegPerYear
    );

    m_loading = false;

    UpdateSelectedEntry(
        true
    );

    RefreshLayout();

    event.Skip();
}

void MagneticVariationEditor::
UpdateSelectedEntry(
    bool notifyDraft
)
{
    const int selectedIndex =
        GetSelectedIndex();

    if (selectedIndex < 0) {
        return;
    }

    task::TaskDefinition& definition =
        m_controller.EditDefinition();

    auto& entries =
        definition.navigation
            .magneticVariationList;

    if (selectedIndex >=
        static_cast<int>(
            entries.size()
        )) {

        return;
    }

    task::MagneticVariationEntry& entry =
        entries[
            static_cast<std::size_t>(
                selectedIndex
            )
        ];

    const task::CoordinateParseResult
        latitudeResult =
            m_latitudeCtrl->ParseValue();

    const task::CoordinateParseResult
        longitudeResult =
            m_longitudeCtrl->ParseValue();

    entry.baseDeg =
        m_baseDegCtrl->GetValue();

    entry.baseYear =
        m_baseYearCtrl->GetValue();

    entry.annualChangeDeg =
        m_annualChangeCtrl->GetValue();

    if (latitudeResult.isValid) {
        entry.lat =
            latitudeResult.valueDeg;
    }

    if (longitudeResult.isValid) {
        entry.lon =
            longitudeResult.valueDeg;
    }

    entry.rangeNm =
        m_rangeNmCtrl->GetValue();

    const bool coordinatesValid =
        latitudeResult.isValid &&
        longitudeResult.isValid;

    entry.isValid =
        coordinatesValid;

    const wxString errorMessage =
        coordinatesValid
            ? wxString(" ")
            : _(
                "Latitude or longitude is not "
                "a valid coordinate."
            );

    bool validationLayoutChanged = false;

    if (m_coordinateErrorText &&
        m_coordinateErrorText->GetLabel() !=
            errorMessage) {

        m_coordinateErrorText->SetLabel(
            errorMessage
        );

        validationLayoutChanged = true;
    }

    const wxString newListLabel =
        BuildEntryLabel(
            entry,
            static_cast<std::size_t>(
                selectedIndex
            )
        );

    const unsigned int listIndex =
        static_cast<unsigned int>(
            selectedIndex
        );

    if (m_entryList->GetString(
            listIndex
        ) != newListLabel) {

        m_entryList->SetString(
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

int MagneticVariationEditor::
GetSelectedIndex() const
{
    if (!m_entryList) {
        return wxNOT_FOUND;
    }

    return m_entryList->GetSelection();
}

void MagneticVariationEditor::RefreshLayout()
{

    if (m_fieldsPanel) {
        m_fieldsPanel->Layout();
    }

    if (m_entryList &&
        m_entryList->GetParent()) {

        m_entryList
            ->GetParent()
            ->Layout();
    }

    if (m_contentPanel) {
        m_contentPanel->Layout();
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

void MagneticVariationEditor::
NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
