#include "taskcreator/pages/ChartAreaEditor.h"

#include "taskcreator/controls/CoordinateInput.h"
#include "taskcreator/TaskCreatorController.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

#include <utility>

namespace taskcreator {

namespace {

void AddLabeledField(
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

}

ChartAreaEditor::ChartAreaEditor(
    wxWindow* parent,
    TaskCreatorController& controller,
    std::function<void()> onDraftChanged,
    std::function<void()> onSelectAreaOnChart,
    std::function<void()> onUseCurrentView
)
    : wxPanel(
          parent,
          wxID_ANY
      ),
      m_controller(controller),
      m_onDraftChanged(
          std::move(onDraftChanged)
      ),
      m_onSelectAreaOnChart(
          std::move(onSelectAreaOnChart)
      ),
      m_onUseCurrentView(
          std::move(onUseCurrentView)
      )
{
    BuildUi();
    BindEvents();
    LoadFromDraft();
}

void ChartAreaEditor::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* sectionBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            this,
            _("Task area")
        );

    auto* description =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "Define the geographic area in which "
                "the navigation task is performed. "
                "OpenCPN remains responsible for loading "
                "and displaying nautical charts."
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

    auto* boundsTitle =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _("Geographic bounds")
        );

    wxFont boundsTitleFont =
        boundsTitle->GetFont();

    boundsTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    boundsTitle->SetFont(
        boundsTitleFont
    );

    sectionBox->Add(
        boundsTitle,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* boundsGrid =
        new wxFlexGridSizer(
            2,
            8,
            12
        );

    boundsGrid->AddGrowableCol(
        0,
        1
    );

    boundsGrid->AddGrowableCol(
        1,
        1
    );

    m_northLatitudeCtrl =
        new CoordinateInput(
            sectionBox->GetStaticBox(),
            task::CoordinateAxis::Latitude
        );

    m_southLatitudeCtrl =
        new CoordinateInput(
            sectionBox->GetStaticBox(),
            task::CoordinateAxis::Latitude
        );

    m_westLongitudeCtrl =
        new CoordinateInput(
            sectionBox->GetStaticBox(),
            task::CoordinateAxis::Longitude
        );

    m_eastLongitudeCtrl =
        new CoordinateInput(
            sectionBox->GetStaticBox(),
            task::CoordinateAxis::Longitude
        );

    AddLabeledField(
        boundsGrid,
        sectionBox->GetStaticBox(),
        _("North latitude"),
        m_northLatitudeCtrl
    );

    AddLabeledField(
        boundsGrid,
        sectionBox->GetStaticBox(),
        _("South latitude"),
        m_southLatitudeCtrl
    );

    AddLabeledField(
        boundsGrid,
        sectionBox->GetStaticBox(),
        _("West longitude"),
        m_westLongitudeCtrl
    );

    AddLabeledField(
        boundsGrid,
        sectionBox->GetStaticBox(),
        _("East longitude"),
        m_eastLongitudeCtrl
    );

    sectionBox->Add(
        boundsGrid,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* mapActions =
        new wxBoxSizer(wxHORIZONTAL);

    auto* selectAreaButton =
        new wxButton(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _("Select area on chart")
        );

    auto* useCurrentViewButton =
        new wxButton(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _("Use current view")
        );

    selectAreaButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_onSelectAreaOnChart) {
                m_onSelectAreaOnChart();
            }
        }
    );

    useCurrentViewButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_onUseCurrentView) {
                m_onUseCurrentView();
            }
        }
    );

    mapActions->Add(
        selectAreaButton,
        1,
        wxRIGHT,
        6
    );

    mapActions->Add(
        useCurrentViewButton,
        1,
        wxLEFT,
        6
    );

    sectionBox->Add(
        mapActions,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* coordinateFormatHint =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            wxString::FromUTF8(
                "Accepted formats: decimal degrees, "
                "DDM (55°40.100'N) or "
                "DMS (55°40'06\"N)."
            )
        );

    sectionBox->Add(
        coordinateFormatHint,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    const wxString coordinateErrorReserve =
        _(
            "One or more geographic bounds are "
            "not valid coordinates."
        );

    m_coordinateErrorText =
        new wxStaticText(
            sectionBox->GetStaticBox(),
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

    sectionBox->Add(
        m_coordinateErrorText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        10
    );

    auto* boundsHint =
        new wxStaticText(
            sectionBox->GetStaticBox(),
            wxID_ANY,
            _(
                "North latitude must be greater than "
                "south latitude. East longitude must be "
                "greater than west longitude."
            )
        );

    wxFont boundsHintFont =
        boundsHint->GetFont();

    boundsHintFont.SetStyle(
        wxFONTSTYLE_ITALIC
    );

    boundsHint->SetFont(
        boundsHintFont
    );

    sectionBox->Add(
        boundsHint,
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

void ChartAreaEditor::BindEvents()
{
    const auto bindControl =
        [this](
            CoordinateInput* control
        ) {
            control->Bind(
                wxEVT_TEXT,
                &ChartAreaEditor::
                    OnBoundsChanged,
                this
            );

            control->Bind(
                wxEVT_KILL_FOCUS,
                &ChartAreaEditor::
                    OnCoordinateFocusLost,
                this
            );
        };

    bindControl(
        m_northLatitudeCtrl
    );

    bindControl(
        m_southLatitudeCtrl
    );

    bindControl(
        m_westLongitudeCtrl
    );

    bindControl(
        m_eastLongitudeCtrl
    );
}

void ChartAreaEditor::SetBoundsFromMap(
    double northLatitude,
    double southLatitude,
    double westLongitude,
    double eastLongitude
)
{

    m_loading = true;

    m_northLatitudeCtrl->SetCoordinate(
        northLatitude
    );

    m_southLatitudeCtrl->SetCoordinate(
        southLatitude
    );

    m_westLongitudeCtrl->SetCoordinate(
        westLongitude
    );

    m_eastLongitudeCtrl->SetCoordinate(
        eastLongitude
    );

    m_loading = false;

    UpdateBoundsFromControls();
    RefreshLayout();
}

void ChartAreaEditor::LoadFromDraft()
{
    m_loading = true;

    const task::GeoBounds& bounds =
        m_controller
            .GetDefinition()
            .chartBounds;

    m_northLatitudeCtrl->SetCoordinate(
        bounds.northLatDeg
    );

    m_southLatitudeCtrl->SetCoordinate(
        bounds.southLatDeg
    );

    m_westLongitudeCtrl->SetCoordinate(
        bounds.westLonDeg
    );

    m_eastLongitudeCtrl->SetCoordinate(
        bounds.eastLonDeg
    );

    m_loading = false;

    RefreshLayout();
}

void ChartAreaEditor::OnBoundsChanged(
    wxCommandEvent& event
)
{
    if (!m_loading) {
        UpdateBoundsFromControls();
        NotifyDraftChanged();
    }

    event.Skip();
}

void ChartAreaEditor::UpdateBoundsFromControls()
{
    const task::CoordinateParseResult northResult =
        m_northLatitudeCtrl->ParseValue();

    const task::CoordinateParseResult southResult =
        m_southLatitudeCtrl->ParseValue();

    const task::CoordinateParseResult westResult =
        m_westLongitudeCtrl->ParseValue();

    const task::CoordinateParseResult eastResult =
        m_eastLongitudeCtrl->ParseValue();

    task::GeoBounds& bounds =
        m_controller
            .EditDefinition()
            .chartBounds;

    if (northResult.isValid) {
        bounds.northLatDeg =
            northResult.valueDeg;
    }

    if (southResult.isValid) {
        bounds.southLatDeg =
            southResult.valueDeg;
    }

    if (westResult.isValid) {
        bounds.westLonDeg =
            westResult.valueDeg;
    }

    if (eastResult.isValid) {
        bounds.eastLonDeg =
            eastResult.valueDeg;
    }

    const bool coordinatesValid =
        northResult.isValid &&
        southResult.isValid &&
        westResult.isValid &&
        eastResult.isValid;

    bounds.isValid =
        coordinatesValid;

    const wxString errorMessage =
        coordinatesValid
            ? wxString(" ")
            : _(
                "One or more geographic bounds are "
                "not valid coordinates."
            );

    if (m_coordinateErrorText &&
        m_coordinateErrorText->GetLabel() !=
            errorMessage) {

        m_coordinateErrorText->SetLabel(
            errorMessage
        );

        RefreshLayout();
    }
}

void ChartAreaEditor::OnCoordinateFocusLost(
    wxFocusEvent& event
)
{
    if (!m_loading) {

        CallAfter(
            [this]() {
                if (m_loading) {
                    return;
                }

                UpdateBoundsFromControls();
                RefreshLayout();
                NotifyDraftChanged();
            }
        );
    }

    event.Skip();
}

void ChartAreaEditor::RefreshLayout()
{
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

void ChartAreaEditor::NotifyDraftChanged()
{
    if (m_onDraftChanged) {
        m_onDraftChanged();
    }
}

}
