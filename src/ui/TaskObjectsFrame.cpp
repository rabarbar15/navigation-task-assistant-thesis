#include "ui/TaskObjectsFrame.h"

#include "navigation/CoordinateFormatter.h"

#include <wx/button.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

namespace task {

TaskObjectsFrame::TaskObjectsFrame(
    wxWindow* parent,
    const Callbacks& callbacks
)
    : wxFrame(
          parent,
          wxID_ANY,
          wxString::FromUTF8(
              "Navigation Objects"
          ),
          wxDefaultPosition,
          wxSize(850, 420),
          wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT
      ),
      m_callbacks(callbacks)
{
    SetMinSize(
        wxSize(
            FromDIP(620),
            FromDIP(340)
        )
    );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    m_statusText =
        new wxStaticText(
            this,
            wxID_ANY,
            wxString()
        );

    root->Add(
        m_statusText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        FromDIP(10)
    );

    m_listCtrl =
        new wxListCtrl(
            this,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT |
                wxLC_SINGLE_SEL |
                wxBORDER_SUNKEN
        );

    m_listCtrl->AppendColumn(
        "ID",
        wxLIST_FORMAT_LEFT
    );

    m_listCtrl->AppendColumn(
        "Name",
        wxLIST_FORMAT_LEFT
    );

    m_listCtrl->AppendColumn(
        "Type",
        wxLIST_FORMAT_LEFT
    );

    m_listCtrl->AppendColumn(
        "Position",
        wxLIST_FORMAT_LEFT
    );

    m_listCtrl->AppendColumn(
        "Description",
        wxLIST_FORMAT_LEFT
    );

    root->Add(
        m_listCtrl,
        1,
        wxEXPAND | wxALL,
        FromDIP(10)
    );

    wxStaticText* descriptionLabel =
        new wxStaticText(
            this,
            wxID_ANY,
            "Description"
        );

    root->Add(
        descriptionLabel,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT,
        FromDIP(10)
    );

    m_descriptionText =
        new wxTextCtrl(
            this,
            wxID_ANY,
            "Select an object from the list.",
            wxDefaultPosition,
            wxDefaultSize,
            wxTE_MULTILINE |
                wxTE_READONLY |
                wxTE_WORDWRAP
        );

    m_descriptionText->SetMinSize(
        wxSize(
            -1,
            FromDIP(72)
        )
    );

    root->Add(
        m_descriptionText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        FromDIP(10)
    );

    wxBoxSizer* buttonRow =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_centerButton =
        new wxButton(
            this,
            wxID_ANY,
            wxString::FromUTF8(
                "◎ Centre on selected"
            )
        );

    m_highlightButton =
        new wxButton(
            this,
            wxID_ANY,
            wxString::FromUTF8(
                "◉ Highlight on chart"
            )
        );

    m_closeButton =
        new wxButton(
            this,
            wxID_CLOSE,
            "Close"
        );

    m_centerButton->Enable(false);
    m_highlightButton->Enable(false);

    buttonRow->Add(
        m_centerButton,
        0,
        wxRIGHT,
        FromDIP(8)
    );

    buttonRow->Add(
        m_highlightButton,
        0,
        wxRIGHT,
        FromDIP(8)
    );

    buttonRow->AddStretchSpacer(1);

    buttonRow->Add(
        m_closeButton,
        0
    );

    root->Add(
        buttonRow,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        FromDIP(10)
    );

    m_listCtrl->Bind(
        wxEVT_LIST_ITEM_SELECTED,
        [this](wxListEvent&) {
            const TaskPoi* poi =
                GetSelectedPoi();

            if (m_descriptionText) {
                if (poi &&
                    !poi->description.empty()) {

                    m_descriptionText->SetValue(
                        wxString::FromUTF8(
                            poi->description.c_str()
                        )
                    );
                } else {
                    m_descriptionText->SetValue(
                        "No description."
                    );
                }
            }

            UpdateSelectionState();
        }
    );

    m_listCtrl->Bind(
        wxEVT_LIST_ITEM_DESELECTED,
        [this](wxListEvent&) {
            UpdateSelectionState();
        }
    );

    m_listCtrl->Bind(
        wxEVT_LIST_ITEM_ACTIVATED,
        [this](wxListEvent&) {
            const TaskPoi* poi =
                GetSelectedPoi();

            if (poi &&
                m_callbacks.onCenterSelected) {

                m_callbacks
                    .onCenterSelected(
                        *poi
                    );
            }
        }
    );

    m_centerButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            const TaskPoi* poi =
                GetSelectedPoi();

            if (poi &&
                m_callbacks.onCenterSelected) {

                m_callbacks
                    .onCenterSelected(
                        *poi
                    );
            }
        }
    );

    m_highlightButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            const TaskPoi* poi =
                GetSelectedPoi();

            if (poi &&
                m_callbacks.onHighlightSelected) {

                m_callbacks
                    .onHighlightSelected(
                        *poi
                    );
            }
        }
    );

    m_closeButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            Hide();
        }
    );

    Bind(
        wxEVT_SIZE,
        [this](wxSizeEvent& event) {
            event.Skip();

            CallAfter(
                [this]() {
                    UpdateColumnWidths();
                }
            );
        }
    );

    SetSizer(root);
    CentreOnParent();

    CallAfter(
        [this]() {
            UpdateColumnWidths();
        }
    );
}

void TaskObjectsFrame::SetPois(
    const std::vector<TaskPoi>& pois
)
{
    m_displayedPois.clear();

    for (const TaskPoi& poi : pois) {
        if (poi.isValid) {
            m_displayedPois.push_back(
                poi
            );
        }
    }

    PopulateList();
}

void TaskObjectsFrame::SetHighlightedPoiId(
    const std::string& poiId
)
{
    m_highlightedPoiId = poiId;
    UpdateSelectionState();
}

void TaskObjectsFrame::PopulateList()
{
    if (!m_listCtrl ||
        !m_statusText) {
        return;
    }

    m_listCtrl->DeleteAllItems();

    if (m_descriptionText) {
        m_descriptionText->SetValue(
            "Select an object from the list."
        );
    }

    if (m_displayedPois.empty()) {
        m_statusText->SetLabel(
            "No data available"
        );

        m_listCtrl->Enable(false);

        if (m_descriptionText) {
            m_descriptionText->SetValue(
                "No data available"
            );
        }

        UpdateSelectionState();
        Layout();
        return;
    }

    m_statusText->SetLabel(
        wxString::Format(
            "Number of objects: %lu",
            static_cast<unsigned long>(
                m_displayedPois.size()
            )
        )
    );

    m_listCtrl->Enable(true);

    for (
        std::size_t index = 0;
        index < m_displayedPois.size();
        ++index
    ) {
        const TaskPoi& poi =
            m_displayedPois[index];

        const wxString positionText =
            CoordinateFormatter::
                FormatPositionDMM(
                    poi.point.lat,
                    poi.point.lon
                );

        const long itemIndex =
            m_listCtrl->InsertItem(
                static_cast<long>(index),
                wxString::FromUTF8(
                    poi.id.c_str()
                )
            );

        m_listCtrl->SetItemData(
            itemIndex,
            static_cast<long>(index)
        );

        m_listCtrl->SetItem(
            itemIndex,
            1,
            wxString::FromUTF8(
                poi.name.c_str()
            )
        );

        m_listCtrl->SetItem(
            itemIndex,
            2,
            wxString::FromUTF8(
                poi.type.c_str()
            )
        );

        m_listCtrl->SetItem(
            itemIndex,
            3,
            positionText
        );

        m_listCtrl->SetItem(
            itemIndex,
            4,
            wxString::FromUTF8(
                poi.description.c_str()
            )
        );
    }

    UpdateSelectionState();
    UpdateColumnWidths();
    Layout();
}

const TaskPoi*
TaskObjectsFrame::GetSelectedPoi() const
{
    if (!m_listCtrl) {
        return nullptr;
    }

    const long selectedItem =
        m_listCtrl->GetNextItem(
            -1,
            wxLIST_NEXT_ALL,
            wxLIST_STATE_SELECTED
        );

    if (selectedItem < 0) {
        return nullptr;
    }

    const long dataIndex =
        static_cast<long>(
            m_listCtrl->GetItemData(
                selectedItem
            )
        );

    if (dataIndex < 0 ||
        dataIndex >=
            static_cast<long>(
                m_displayedPois.size()
            )) {

        return nullptr;
    }

    return &m_displayedPois[
        static_cast<std::size_t>(
            dataIndex
        )
    ];
}

void TaskObjectsFrame::UpdateSelectionState()
{
    const TaskPoi* selectedPoi =
        GetSelectedPoi();

    const bool hasSelection =
        selectedPoi &&
        selectedPoi->isValid;

    if (m_centerButton) {
        m_centerButton->Enable(
            hasSelection
        );
    }

    if (m_highlightButton) {
        m_highlightButton->Enable(
            hasSelection
        );

        const bool highlighted =
            hasSelection &&
            selectedPoi->id ==
                m_highlightedPoiId;

        m_highlightButton->SetLabel(
            highlighted
                ? wxString::FromUTF8(
                      "◉ Highlighted on chart"
                  )
                : wxString::FromUTF8(
                      "◉ Highlight on chart"
                  )
        );
    }
}

void TaskObjectsFrame::UpdateColumnWidths()
{
    if (!m_listCtrl) {
        return;
    }

    const int totalWidth =
        m_listCtrl
            ->GetClientSize()
            .GetWidth() -
        FromDIP(8);

    if (totalWidth <= FromDIP(200)) {
        return;
    }

    const int idWidth =
        totalWidth * 12 / 100;

    const int nameWidth =
        totalWidth * 18 / 100;

    const int typeWidth =
        totalWidth * 14 / 100;

    const int positionWidth =
        totalWidth * 30 / 100;

    const int descriptionWidth =
        totalWidth -
        idWidth -
        nameWidth -
        typeWidth -
        positionWidth;

    m_listCtrl->SetColumnWidth(
        0,
        idWidth
    );

    m_listCtrl->SetColumnWidth(
        1,
        nameWidth
    );

    m_listCtrl->SetColumnWidth(
        2,
        typeWidth
    );

    m_listCtrl->SetColumnWidth(
        3,
        positionWidth
    );

    m_listCtrl->SetColumnWidth(
        4,
        descriptionWidth
    );
}

}
