#include "ui/TaskDataFrame.h"

#include "navigation/CoordinateFormatter.h"

#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace task {

namespace {

wxString FormatVariationDeg(double valueDeg)
{
    if (std::abs(valueDeg) < 0.000001) {
        return wxString::FromUTF8("0.0°");
    }

    const wxString direction =
        valueDeg < 0.0
            ? wxString::FromUTF8("W")
            : wxString::FromUTF8("E");

    return wxString::Format(
        "%.1f° %s",
        std::abs(valueDeg),
        direction.c_str()
    );
}

wxScrolledWindow* CreateScrollablePage(
    wxNotebook* notebook
)
{
    wxScrolledWindow* page =
        new wxScrolledWindow(
            notebook,
            wxID_ANY
        );

    page->SetScrollRate(
        0,
        page->FromDIP(10)
    );

    return page;
}

void AddTableCell(
    wxWindow* parent,
    wxFlexGridSizer* table,
    const wxString& value,
    bool header,
    bool centered = false
)
{
    wxPanel* cell =
        new wxPanel(
            parent,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxBORDER_SIMPLE
        );

    const wxColour background =
        wxSystemSettings::GetColour(
            header
                ? wxSYS_COLOUR_BTNFACE
                : wxSYS_COLOUR_WINDOW
        );

    const wxColour foreground =
        wxSystemSettings::GetColour(
            header
                ? wxSYS_COLOUR_BTNTEXT
                : wxSYS_COLOUR_WINDOWTEXT
        );

    cell->SetBackgroundColour(
        background
    );

    wxBoxSizer* cellSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    long textStyle =
        centered
            ? wxALIGN_CENTER_HORIZONTAL
            : wxALIGN_LEFT;

    wxStaticText* label =
        new wxStaticText(
            cell,
            wxID_ANY,
            value,
            wxDefaultPosition,
            wxDefaultSize,
            textStyle
        );

    label->SetForegroundColour(
        foreground
    );

    if (header) {
        wxFont font =
            label->GetFont();

        font.SetWeight(
            wxFONTWEIGHT_BOLD
        );

        label->SetFont(
            font
        );
    }

    cellSizer->AddStretchSpacer(1);

    cellSizer->Add(
        label,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT,
        cell->FromDIP(6)
    );

    cellSizer->AddStretchSpacer(1);

    cell->SetSizer(
        cellSizer
    );

    cell->SetMinSize(
        wxSize(
            -1,
            cell->FromDIP(
                header ? 38 : 32
            )
        )
    );

    table->Add(
        cell,
        1,
        wxEXPAND
    );
}

wxFlexGridSizer* CreateTable(
    int columnCount,
    const std::vector<int>& columnWeights
)
{
    wxFlexGridSizer* table =
        new wxFlexGridSizer(
            columnCount,
            0,
            0
        );

    table->SetFlexibleDirection(
        wxHORIZONTAL
    );

    table->SetNonFlexibleGrowMode(
        wxFLEX_GROWMODE_SPECIFIED
    );

    for (
        int column = 0;
        column < columnCount;
        ++column
    ) {
        const int weight =
            column <
                static_cast<int>(
                    columnWeights.size()
                )
                ? std::max(
                      1,
                      columnWeights[
                          static_cast<std::size_t>(
                              column
                          )
                      ]
                  )
                : 1;

        table->AddGrowableCol(
            column,
            weight
        );
    }

    return table;
}

void FinishPage(
    wxScrolledWindow* page,
    wxBoxSizer* root
)
{
    root->AddStretchSpacer(1);

    page->SetSizer(
        root
    );

    page->Layout();
    page->FitInside();

    page->Bind(
        wxEVT_SIZE,
        [page](wxSizeEvent& event) {
            event.Skip();

            page->CallAfter(
                [page]() {
                    if (!page) {
                        return;
                    }

                    page->Layout();
                    page->FitInside();
                }
            );
        }
    );
}

wxPanel* CreateMagneticVariationPage(
    wxNotebook* notebook,
    const TaskNavigationData& navigationData
)
{
    wxScrolledWindow* page =
        CreateScrollablePage(
            notebook
        );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    std::vector<
        const MagneticVariationEntry*
    > validEntries;

    for (
        const MagneticVariationEntry& entry :
        navigationData.magneticVariationList
    ) {
        if (entry.isValid) {
            validEntries.push_back(
                &entry
            );
        }
    }

    if (validEntries.empty()) {
        wxStaticText* text =
            new wxStaticText(
                page,
                wxID_ANY,
                wxString::FromUTF8(
                    "No magnetic variation "
                    "data available."
                )
            );

        root->Add(
            text,
            0,
            wxALL,
            page->FromDIP(12)
        );

        FinishPage(
            page,
            root
        );

        return page;
    }

    wxStaticText* description =
        new wxStaticText(
            page,
            wxID_ANY,
            wxString::FromUTF8(
                "Magnetic variation areas "
                "defined in the task data."
            )
        );

    root->Add(
        description,
        0,
        wxEXPAND | wxALL,
        page->FromDIP(10)
    );

    wxFlexGridSizer* table =
        CreateTable(
            5,
            {
                5,
                2,
                2,
                3,
                2
            }
        );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Position / area"
        ),
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Base year"
        ),
        true,
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Variation"
        ),
        true,
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Annual change"
        ),
        true,
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Range"
        ),
        true,
        true
    );

    for (
        const MagneticVariationEntry* entry :
        validEntries
    ) {
        AddTableCell(
            page,
            table,
            CoordinateFormatter::
                FormatPositionDMM(
                    entry->lat,
                    entry->lon
                ),
            false
        );

        AddTableCell(
            page,
            table,
            wxString::Format(
                "%d",
                entry->baseYear
            ),
            false,
            true
        );

        AddTableCell(
            page,
            table,
            FormatVariationDeg(
                entry->baseDeg
            ),
            false,
            true
        );

        AddTableCell(
            page,
            table,
            wxString::Format(
                wxString::FromUTF8("%+.2f°/year"),
                entry->annualChangeDeg
            ),
            false,
            true
        );

        AddTableCell(
            page,
            table,
            wxString::Format(
                "%.1f NM",
                entry->rangeNm
            ),
            false,
            true
        );
    }

    root->Add(
        table,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        page->FromDIP(10)
    );

    FinishPage(
        page,
        root
    );

    return page;
}

}

TaskDataFrame::TaskDataFrame(
    wxWindow* parent
)
    : wxFrame(
          parent,
          wxID_ANY,
          wxString::FromUTF8(
              "Navigation Data"
          ),
          wxDefaultPosition,
          wxSize(760, 460),
          wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT
      )
{
    SetMinSize(
        wxSize(
            620,
            360
        )
    );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    m_notebook =
        new wxNotebook(
            this,
            wxID_ANY
        );

    root->Add(
        m_notebook,
        1,
        wxEXPAND | wxALL,
        10
    );

    SetSizer(
        root
    );

    Bind(
        wxEVT_SIZE,
        [this](wxSizeEvent& event) {
            event.Skip();

            CallAfter(
                [this]() {
                    if (m_notebook) {
                        m_notebook->Layout();
                    }

                    Layout();
                }
            );
        }
    );

    RebuildPages();
}

void TaskDataFrame::SetNavigationData(
    const TaskNavigationData& navigationData
)
{
    m_navigationData =
        navigationData;

    RebuildPages();
}

void TaskDataFrame::RebuildPages()
{
    if (!m_notebook) {
        return;
    }

    const int previousSelection =
        m_notebook->GetSelection();

    while (
        m_notebook->GetPageCount() > 0
    ) {
        m_notebook->DeletePage(0);
    }

    m_notebook->AddPage(
        CreateMagneticVariationPage(
            m_notebook,
            m_navigationData
        ),
        wxString::FromUTF8(
            "Magnetic Variation"
        )
    );

    m_notebook->AddPage(
        CreateDeviationPage(
            m_notebook
        ),
        wxString::FromUTF8(
            "Compass Deviation"
        )
    );

    m_notebook->AddPage(
        CreateLeewayPage(
            m_notebook
        ),
        wxString::FromUTF8(
            "Leeway"
        )
    );

    if (
        previousSelection >= 0 &&
        previousSelection <
            static_cast<int>(
                m_notebook->GetPageCount()
            )
    ) {
        m_notebook->SetSelection(
            previousSelection
        );
    }

    Layout();

    CallAfter(
        [this]() {
            if (!m_notebook) {
                return;
            }

            m_notebook->Layout();
            Layout();
            Refresh();
        }
    );
}

wxPanel* TaskDataFrame::CreateNoDataPage(
    wxNotebook* notebook
)
{
    wxScrolledWindow* page =
        CreateScrollablePage(
            notebook
        );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    wxStaticText* text =
        new wxStaticText(
            page,
            wxID_ANY,
            wxString::FromUTF8(
                "No data available"
            )
        );

    root->Add(
        text,
        0,
        wxALL,
        page->FromDIP(12)
    );

    FinishPage(
        page,
        root
    );

    return page;
}

wxPanel* TaskDataFrame::CreateLeewayPage(
    wxNotebook* notebook
)
{
    wxScrolledWindow* page =
        CreateScrollablePage(
            notebook
        );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    if (
        !m_navigationData
            .leeway
            .HasData()
    ) {
        wxStaticText* text =
            new wxStaticText(
                page,
                wxID_ANY,
                wxString::FromUTF8(
                    "No leeway data available."
                )
            );

        root->Add(
            text,
            0,
            wxALL,
            page->FromDIP(12)
        );

        FinishPage(
            page,
            root
        );

        return page;
    }

    wxStaticText* description =
        new wxStaticText(
            page,
            wxID_ANY,
            wxString::FromUTF8(
                "Leeway values defined "
                "in the task data."
            )
        );

    root->Add(
        description,
        0,
        wxEXPAND | wxALL,
        page->FromDIP(10)
    );

    wxFlexGridSizer* table =
        CreateTable(
            3,
            {
                4,
                4,
                2
            }
        );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Point of sail"
        ),
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Relative wind angle"
        ),
        true,
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Leeway"
        ),
        true,
        true
    );

    const struct {
        const char* label;
        LeewayRange range;
    } rows[] = {
        {
            "Close hauled",
            m_navigationData
                .leeway
                .closeHauled
        },
        {
            "Beam reach",
            m_navigationData
                .leeway
                .beamReach
        },
        {
            "Broad reach",
            m_navigationData
                .leeway
                .broadReach
        },
        {
            "Running",
            m_navigationData
                .leeway
                .running
        }
    };

    for (
        const auto& row :
        rows
    ) {
        AddTableCell(
            page,
            table,
            wxString::FromUTF8(
                row.label
            ),
            false
        );

        if (row.range.isValid) {
            AddTableCell(
                page,
                table,
                wxString::Format(
                    wxString::FromUTF8("%.1f° – %.1f°"),
                    row.range.minDeg,
                    row.range.maxDeg
                ),
                false,
                true
            );

            AddTableCell(
                page,
                table,
                wxString::Format(
                    wxString::FromUTF8("%.1f°"),
                    row.range.valueDeg
                ),
                false,
                true
            );
        } else {
            AddTableCell(
                page,
                table,
                "-",
                false,
                true
            );

            AddTableCell(
                page,
                table,
                "-",
                false,
                true
            );
        }
    }

    root->Add(
        table,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        page->FromDIP(10)
    );

    FinishPage(
        page,
        root
    );

    return page;
}

wxPanel* TaskDataFrame::CreateDeviationPage(
    wxNotebook* notebook
)
{
    wxScrolledWindow* page =
        CreateScrollablePage(
            notebook
        );

    wxBoxSizer* root =
        new wxBoxSizer(
            wxVERTICAL
        );

    if (
        !m_navigationData
            .HasCompassDeviationTable()
    ) {
        wxStaticText* text =
            new wxStaticText(
                page,
                wxID_ANY,
                wxString::FromUTF8(
                    "No compass deviation "
                    "data available."
                )
            );

        root->Add(
            text,
            0,
            wxALL,
            page->FromDIP(12)
        );

        FinishPage(
            page,
            root
        );

        return page;
    }

    wxStaticText* description =
        new wxStaticText(
            page,
            wxID_ANY,
            wxString::FromUTF8(
                "Compass deviation table "
                "defined in the task data."
            )
        );

    root->Add(
        description,
        0,
        wxEXPAND | wxALL,
        page->FromDIP(10)
    );

    wxFlexGridSizer* table =
        CreateTable(
            2,
            {
                2,
                1
            }
        );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Compass course"
        ),
        true,
        true
    );

    AddTableCell(
        page,
        table,
        wxString::FromUTF8(
            "Deviation"
        ),
        true,
        true
    );

    for (
        const CompassDeviationEntry& entry :
        m_navigationData
            .compassDeviationTable
    ) {
        AddTableCell(
            page,
            table,
            wxString::Format(
                wxString::FromUTF8("%03.0f°"),
                entry.headingDeg
            ),
            false,
            true
        );

        AddTableCell(
            page,
            table,
            wxString::Format(
                wxString::FromUTF8("%+.1f°"),
                entry.deviationDeg
            ),
            false,
            true
        );
    }

    root->Add(
        table,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        page->FromDIP(10)
    );

    FinishPage(
        page,
        root
    );

    return page;
}

}
