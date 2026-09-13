#include "taskcreator/pages/TaskMapPage.h"

#include "taskcreator/pages/ChartAreaEditor.h"
#include "taskcreator/pages/PoiEditor.h"
#include "taskcreator/TaskCreatorController.h"

#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <utility>

namespace taskcreator {
class PoiEditor;

TaskMapPage::TaskMapPage(
    wxWindow* parent,
    TaskCreatorController& controller,
    std::function<void()> onDraftChanged,
    std::function<void()> onSelectAreaOnChart,
    std::function<void()> onUseCurrentView
)
    : wxScrolledWindow(
          parent,
          wxID_ANY,
          wxDefaultPosition,
          wxDefaultSize,
          wxVSCROLL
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
    SetScrollRate(
        10,
        10
    );

    BuildUi();
    LoadFromDraft();
}

void TaskMapPage::BuildUi()
{
    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* titleText =
        new wxStaticText(
            this,
            wxID_ANY,
            _("Map and points of interest")
        );

    wxFont titleFont =
        titleText->GetFont();

    titleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    titleFont.SetPointSize(
        titleFont.GetPointSize() + 2
    );

    titleText->SetFont(
        titleFont
    );

    rootSizer->Add(
        titleText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        16
    );

    auto* description =
        new wxStaticText(
            this,
            wxID_ANY,
            _(
                "Define the geographic task area and "
                "navigation objects used by the exercise."
            )
        );

    description->Wrap(
        700
    );

    rootSizer->Add(
        description,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        16
    );

    m_chartAreaEditor =
        new ChartAreaEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            },
            m_onSelectAreaOnChart,
            m_onUseCurrentView
        );

    rootSizer->Add(
        m_chartAreaEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    m_poiEditor =
        new PoiEditor(
            this,
            m_controller,
            [this]() {
                if (m_onDraftChanged) {
                    m_onDraftChanged();
                }
            }
        );

    rootSizer->Add(
        m_poiEditor,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        16
    );

    rootSizer->AddStretchSpacer();

    SetSizer(
        rootSizer
    );

    FitInside();
}

void TaskMapPage::SetTaskAreaBoundsFromMap(
    double northLatitude,
    double southLatitude,
    double westLongitude,
    double eastLongitude
)
{
    if (!m_chartAreaEditor) {
        return;
    }

    m_chartAreaEditor->SetBoundsFromMap(
        northLatitude,
        southLatitude,
        westLongitude,
        eastLongitude
    );
}

void TaskMapPage::SetSelectedPoiFromMap(
    double latitude,
    double longitude
)
{
    if (!m_poiEditor) {
        return;
    }

    m_poiEditor->SetSelectedPoiFromMap(
        latitude,
        longitude
    );
}

void TaskMapPage::LoadFromDraft()
{
    if (m_chartAreaEditor) {
        m_chartAreaEditor->LoadFromDraft();
    }

    if (m_poiEditor) {
        m_poiEditor->LoadFromDraft();
    }

    Layout();
    FitInside();
}

}
