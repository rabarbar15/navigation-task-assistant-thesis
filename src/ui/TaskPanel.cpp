#include "ui/TaskPanel.h"

#include <wx/wx.h>
#include <wx/scrolwin.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/dialog.h>
#include <wx/log.h>
#include <wx/tglbtn.h>

namespace task {

TaskPanel::TaskPanel(wxWindow* parent, const Callbacks& callbacks)
    : wxFrame(parent,
              wxID_ANY,
              _("Navigation Task Assistant"),
              wxDefaultPosition,
              wxDefaultSize,
              wxCAPTION |
                  wxCLOSE_BOX |
                  wxRESIZE_BORDER |
                  wxFRAME_FLOAT_ON_PARENT),
      m_callbacks(callbacks)
{

    wxScrolledWindow* panel =
        new wxScrolledWindow(
            this,
            wxID_ANY
        );
    panel->SetScrollRate(0, 10);
    wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);
    m_rootSizer = root;

    wxPanel* emptyStatePanel =
        new wxPanel(panel);

    m_emptyStatePanel =
        emptyStatePanel;

    wxBoxSizer* emptyStateSizer =
        new wxBoxSizer(wxVERTICAL);

    wxStaticText* emptyTitle =
        new wxStaticText(
            emptyStatePanel,
            wxID_ANY,
            _("Welcome")
        );

    wxFont emptyTitleFont =
        emptyTitle->GetFont();

    emptyTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    emptyTitleFont.SetPointSize(
        emptyTitleFont.GetPointSize() + 2
    );

    emptyTitle->SetFont(
        emptyTitleFont
    );

    wxStaticText* emptyDescription =
        new wxStaticText(
            emptyStatePanel,
            wxID_ANY,
            _(
                "Practice navigation step by step\n"
                "with an interactive task."
            ),
            wxDefaultPosition,
            wxDefaultSize,
            wxALIGN_CENTER_HORIZONTAL
        );

    emptyDescription->Wrap(
        FromDIP(420)
    );

    wxButton* emptyLoadButton =
        new wxButton(
            emptyStatePanel,
            wxID_ANY,
            _("Open task (.json)...")
        );

    wxButton* emptyDemoButton =
        new wxButton(
            emptyStatePanel,
            wxID_ANY,
            _("Load demo: Aurora watch")
        );

    wxButton* emptyCreateButton =
        new wxButton(
            emptyStatePanel,
            wxID_ANY,
            _("Create new task")
        );

    wxStaticText* instructorLabel =
        new wxStaticText(
            emptyStatePanel,
            wxID_ANY,
            _("For instructors")
        );

    instructorLabel->SetForegroundColour(
        wxSystemSettings::GetColour(
            wxSYS_COLOUR_GRAYTEXT
        )
    );

    emptyLoadButton->SetMinSize(
        FromDIP(
            wxSize(220, 40)
        )
    );

    emptyDemoButton->SetMinSize(
        FromDIP(
            wxSize(220, 40)
        )
    );

    emptyCreateButton->SetMinSize(
        FromDIP(
            wxSize(180, 34)
        )
    );

    wxFont loadButtonFont =
        emptyLoadButton->GetFont();

    loadButtonFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    emptyLoadButton->SetFont(
        loadButtonFont
    );

    emptyLoadButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onLoadJsonTask) {
                m_callbacks.onLoadJsonTask();
            }
        }
    );

    emptyDemoButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onLoadDemoTask) {
                m_callbacks.onLoadDemoTask();
            }
        }
    );

    emptyCreateButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onCreateNewTask) {
                m_callbacks.onCreateNewTask();
            }
        }
    );

    emptyStateSizer->AddSpacer(
        FromDIP(22)
    );

    emptyStateSizer->Add(
        emptyTitle,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxLEFT |
            wxRIGHT,
        20
    );

    emptyStateSizer->Add(
        emptyDescription,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        8
    );

    emptyStateSizer->Add(
        emptyLoadButton,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxTOP,
        18
    );

    emptyStateSizer->Add(
        emptyDemoButton,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxTOP,
        8
    );

    emptyStateSizer->Add(
        instructorLabel,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxTOP,
        20
    );

    emptyStateSizer->Add(
        emptyCreateButton,
        0,
        wxALIGN_CENTER_HORIZONTAL |
            wxTOP,
        6
    );

    emptyStateSizer->AddSpacer(
        FromDIP(20)
    );

    emptyStatePanel->SetSizer(
        emptyStateSizer
    );

    wxPanel* loadedStatePanel =
        new wxPanel(panel);

    m_loadedStatePanel =
        loadedStatePanel;

    wxBoxSizer* loadedRoot =
        new wxBoxSizer(wxVERTICAL);

    loadedStatePanel->SetSizer(
        loadedRoot
    );

    wxStaticBoxSizer* stepBox = new wxStaticBoxSizer(
        wxVERTICAL,
        loadedStatePanel,
        _("Current Step")
    );

    m_stepSectionSizer = stepBox;

    m_stepProgressText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Step - of -")
    );

    wxFont progressFont = m_stepProgressText->GetFont();
    progressFont.SetWeight(wxFONTWEIGHT_BOLD);
    progressFont.SetPointSize(progressFont.GetPointSize() + 1);
    m_stepProgressText->SetFont(progressFont);

    m_stepTitleText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("No active task step")
    );

    wxFont stepTitleFont = m_stepTitleText->GetFont();
    stepTitleFont.SetWeight(wxFONTWEIGHT_BOLD);
    m_stepTitleText->SetFont(stepTitleFont);

    m_stepInstructionText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("")
    );

    m_primaryStepActionButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("Start step")
        );

    m_primaryStepActionButton->SetMinSize(
        FromDIP(
            wxSize(-1, 42)
        )
    );

    wxFont primaryActionFont =
        m_primaryStepActionButton->GetFont();

    primaryActionFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    m_primaryStepActionButton->SetFont(
        primaryActionFont
    );

    m_primaryStepActionButton->Hide();

    m_primaryStepActionButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_primaryStepActionActive) {
                if (m_callbacks.onStopPrimaryTool) {
                    m_callbacks.onStopPrimaryTool();
                }

                return;
            }

            switch (m_primaryStepAction) {

                case StepPrimaryAction::PositionMarker:
                case StepPrimaryAction::BearingFix:
                    if (m_callbacks.onObservedPosition) {
                        m_callbacks.onObservedPosition();
                    }
                    break;

                case StepPrimaryAction::CourseLine:
                    if (m_callbacks.onCourseLine) {
                        m_callbacks.onCourseLine();
                    }
                    break;

                case StepPrimaryAction::BearingLine:
                    if (m_callbacks.onBearingLine) {
                        m_callbacks.onBearingLine();
                    }
                    break;

                case StepPrimaryAction::CalculationForm:
                    if (m_callbacks.onCalculationForm) {
                        m_callbacks.onCalculationForm();
                    }
                    break;

                case StepPrimaryAction::None:
                default:
                    break;
            }
        }
    );

    m_expectedResultText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        wxString::FromUTF8(
            "Teacher diagnostic — reference end: -"
        )
    );

    m_lockedStartText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Start: accepted position -")
    );

    stepBox->Add(
        m_stepProgressText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        6
    );

    stepBox->Add(
        m_stepTitleText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        5
    );

    stepBox->Add(
        m_stepInstructionText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        6
    );

    stepBox->Add(
        m_primaryStepActionButton,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    stepBox->Add(
        m_expectedResultText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM,
        5
    );

    stepBox->Add(
        m_lockedStartText,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        6
    );

    wxStaticBoxSizer* taskBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            loadedStatePanel,
            _("Task")
        );

    m_taskSectionSizer = taskBox;

    m_taskTitleText =
        new wxStaticText(
            loadedStatePanel,
            wxID_ANY,
            _("No task loaded")
        );

    {
        wxFont taskTitleFont =
            m_taskTitleText->GetFont();

        taskTitleFont.SetWeight(
            wxFONTWEIGHT_BOLD
        );

        m_taskTitleText->SetFont(
            taskTitleFont
        );
    }

    m_modeText =
        new wxStaticText(
            loadedStatePanel,
            wxID_ANY,
            _("Mode: Student")
        );

    m_fullTaskButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("View full task")
        );

    m_navigationDataButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("Navigation data")
        );

    m_objectsButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("Navigation objects")
        );

    m_taskSettingsButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("Task settings")
        );

    m_fullTaskButton->Enable(
        false
    );

    m_navigationDataButton->Enable(
        false
    );

    m_objectsButton->Enable(
        false
    );

    taskBox->Add(
        m_taskTitleText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        8
    );

    taskBox->Add(
        m_modeText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        8
    );

    auto* taskButtonsGrid = new wxFlexGridSizer(
        2,
        2,
        6,
        6
    );

    taskButtonsGrid->AddGrowableCol(0, 1);
    taskButtonsGrid->AddGrowableCol(1, 1);

    taskButtonsGrid->Add(
        m_fullTaskButton,
        1,
        wxEXPAND
    );

    taskButtonsGrid->Add(
        m_navigationDataButton,
        1,
        wxEXPAND
    );

    taskButtonsGrid->Add(
        m_objectsButton,
        1,
        wxEXPAND
    );

    taskButtonsGrid->Add(
        m_taskSettingsButton,
        1,
        wxEXPAND
    );

    taskBox->Add(
        taskButtonsGrid,
        0,
        wxEXPAND | wxALL,
        8
    );

    m_fullTaskButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (
                m_callbacks
                    .onShowFullTask
            ) {
                m_callbacks
                    .onShowFullTask();
            }
        }
    );

    m_navigationDataButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (
                m_callbacks
                    .onShowNavigationData
            ) {
                m_callbacks
                    .onShowNavigationData();
            }
        }
    );

    m_objectsButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (
                m_callbacks
                    .onShowTaskObjects
            ) {
                m_callbacks
                    .onShowTaskObjects();
            }
        }
    );

    m_taskSettingsButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            ShowTaskSettingsDialog();
        }
    );

    wxStaticBoxSizer* toolsBox =
        new wxStaticBoxSizer(
            wxVERTICAL,
            loadedStatePanel,
            _("Tools")
        );

    m_toolsSectionSizer =
        toolsBox;

    wxBoxSizer* optionalToolsRow =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_plottingTriangleButton =
        new wxToggleButton(
            loadedStatePanel,
            wxID_ANY,
            _("Plotting Triangle")
        );

    m_nauticalDividerButton =
        new wxToggleButton(
            loadedStatePanel,
            wxID_ANY,
            _("Nautical Divider")
        );

    m_plottingTriangleButton->Bind(
        wxEVT_TOGGLEBUTTON,
        [this](wxCommandEvent&) {
            if (
                m_callbacks
                    .onTogglePlottingTriangle
            ) {
                m_callbacks
                    .onTogglePlottingTriangle();
            }
        }
    );

    m_nauticalDividerButton->Bind(
        wxEVT_TOGGLEBUTTON,
        [this](wxCommandEvent&) {
            if (
                m_callbacks
                    .onToggleNauticalDivider
            ) {
                m_callbacks
                    .onToggleNauticalDivider();
            }
        }
    );

    optionalToolsRow->Add(
        m_plottingTriangleButton,
        1,
        wxRIGHT,
        4
    );

    optionalToolsRow->Add(
        m_nauticalDividerButton,
        1,
        wxLEFT,
        4
    );

    toolsBox->Add(
        optionalToolsRow,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        8
    );

    wxButton* resetToolPositionsButton =
        new wxButton(
            loadedStatePanel,
            wxID_ANY,
            _("Reset tool positions")
        );

    resetToolPositionsButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onResetToolPositions) {
                m_callbacks.onResetToolPositions();
            }
        }
    );

    toolsBox->Add(
        resetToolPositionsButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM,
        8
    );

    wxStaticBoxSizer* navigationBox = new wxStaticBoxSizer(
        wxVERTICAL,
        loadedStatePanel,
        _("Task controls")
    );

    m_taskControlsSectionSizer = navigationBox;

    wxGridSizer* taskControlsGrid =
        new wxGridSizer(
            2,
            2,
            8,
            8
        );

    m_undoLastStepButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        wxString::FromUTF8("↶ Undo")
    );

    m_centerTaskAreaButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        _("Fit area")
    );

    m_stepHistoryButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        wxString::FromUTF8("☰ History")
    );

    wxButton* notesButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        _("Notes")
    );

    taskControlsGrid->Add(
        m_undoLastStepButton,
        0,
        wxEXPAND
    );

    taskControlsGrid->Add(
        m_centerTaskAreaButton,
        0,
        wxEXPAND
    );

    taskControlsGrid->Add(
        m_stepHistoryButton,
        0,
        wxEXPAND
    );

    taskControlsGrid->Add(
        notesButton,
        0,
        wxEXPAND
    );

    navigationBox->Add(
        taskControlsGrid,
        0,
        wxEXPAND | wxALL,
        8
    );

    m_nextStepButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        wxString::FromUTF8("Next Step →")
    );

    m_nextStepButton->SetWindowVariant(
        wxWINDOW_VARIANT_LARGE
    );

    m_nextStepButton->SetMinSize(
        FromDIP(
            wxSize(-1, 54)
        )
    );

    wxFont nextStepFont =
        m_nextStepButton->GetFont();

    nextStepFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    nextStepFont.SetPointSize(
        nextStepFont.GetPointSize() + 1
    );

    m_nextStepButton->SetFont(
        nextStepFont
    );

    m_nextStepButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onNextStep) {
            m_callbacks.onNextStep();
        }
    });

    m_centerTaskAreaButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onCenterTaskArea) {
            m_callbacks.onCenterTaskArea();
        }
    });

    m_stepHistoryButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onShowStepHistory) {
            m_callbacks.onShowStepHistory();
        }
    });

    notesButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onShowNotes) {
                m_callbacks.onShowNotes();
            }
        }
    );

    m_nauticalDividerButton->Bind(
        wxEVT_TOGGLEBUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onToggleNauticalDivider) {
                m_callbacks.onToggleNauticalDivider();
            }
        }
    );

    wxStaticBoxSizer* resultsBox = new wxStaticBoxSizer(
        wxVERTICAL,
        loadedStatePanel,
        _("Step result")
    );

    m_stepResultSectionSizer = resultsBox;

    m_observedPositionText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Marked Position: -")
    );

    m_courseLineResultText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Course Line End: -")
    );

    m_validationStatusText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Waiting for result")
    );

    wxFont validationStatusFont =
        m_validationStatusText->GetFont();

    validationStatusFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    validationStatusFont.SetPointSize(
        validationStatusFont.GetPointSize() + 1
    );

    m_validationStatusText->SetFont(
        validationStatusFont
    );

    m_validationDetailsText = new wxStaticText(
        loadedStatePanel,
        wxID_ANY,
        _("Draw the required result to begin validation.")
    );

    m_validationDetailsText->Wrap(FromDIP(600));

    m_clearObservedButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        _("Clear Marker")
    );

    m_clearCourseButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        _("Clear Course Line")
    );

    m_clearObservedButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onClearObserved) {
            m_callbacks.onClearObserved();
        }
    });

    m_clearCourseButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onClearCourseLine) {
            m_callbacks.onClearCourseLine();
        }
    });

    m_undoLastStepButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_callbacks.onUndoLastStep) {
            m_callbacks.onUndoLastStep();
        }
    });

    resultsBox->Add(
        m_observedPositionText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_courseLineResultText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_validationStatusText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_validationDetailsText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_clearObservedButton,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_clearCourseButton,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        6
    );

    resultsBox->Add(
        m_nextStepButton,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        6
    );

    wxStaticBoxSizer* exportSizer = new wxStaticBoxSizer(
        wxVERTICAL,
        loadedStatePanel,
        _("Export")
    );

    m_exportSectionSizer = exportSizer;

    m_exportTaskChartPdfButton = new wxButton(
        loadedStatePanel,
        wxID_ANY,
        _("Export task chart to PDF")
    );

    m_exportTaskChartPdfButton->SetToolTip(
        _(
            "Create a detailed PDF chart "
            "for the current task area."
        )
    );

    m_exportTaskChartPdfButton->Bind(
        wxEVT_BUTTON,
        [this](wxCommandEvent&) {
            if (m_callbacks.onExportTaskChartPdf) {
                m_callbacks.onExportTaskChartPdf();
            }
        }
    );

    exportSizer->Add(
        m_exportTaskChartPdfButton,
        0,
        wxEXPAND | wxALL,
        6
    );

    root->Add(
        m_emptyStatePanel,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        10
    );

    root->Add(
        m_loadedStatePanel,
        1,
        wxEXPAND,
        0
    );

    loadedRoot->AddSpacer(
        FromDIP(8)
    );

    loadedRoot->Add(
        stepBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        10
    );

    loadedRoot->Add(
        taskBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        10
    );

    loadedRoot->Add(
        toolsBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        10
    );

    loadedRoot->Add(
        navigationBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        10
    );

    loadedRoot->Add(
        resultsBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        10
    );

    loadedRoot->Add(
        exportSizer,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        8
    );

    panel->SetSizer(root);
    panel->FitInside();

    SetMinSize(
        FromDIP(
            wxSize(660, 600)
        )
    );

    SetSize(
        FromDIP(
            wxSize(700, 820)
        )
    );

    Layout();
}

void TaskPanel::SetTaskLoaded(bool loaded)
{
    if (!m_emptyStatePanel ||
        !m_loadedStatePanel) {

        return;
    }

    if (
        m_taskLoadedStateInitialized &&
        m_taskLoaded == loaded
    ) {
        return;
    }

    m_taskLoaded =
        loaded;

    m_taskLoadedStateInitialized =
        true;

    m_emptyStatePanel->Show(
        !loaded
    );

    m_loadedStatePanel->Show(
        loaded
    );

    if (loaded) {
        SetMinSize(
            FromDIP(
                wxSize(660, 600)
            )
        );

        SetSize(
            FromDIP(
                wxSize(700, 820)
            )
        );
    } else {
        SetMinSize(
            FromDIP(
                wxSize(500, 300)
            )
        );

        SetSize(
            FromDIP(
                wxSize(560, 350)
            )
        );
    }

    RefreshDynamicLayout();
}

void TaskPanel::RefreshDynamicLayout()
{
    wxWindow* contentWindow =
        GetChildren().empty()
            ? nullptr
            : GetChildren()[0];

    if (contentWindow) {
        contentWindow->Layout();

        wxScrolledWindow* scrolledWindow =
            wxDynamicCast(
                contentWindow,
                wxScrolledWindow
            );

        if (scrolledWindow) {
            scrolledWindow->FitInside();
        }
    }

    Layout();
    Refresh();
}

void TaskPanel::SetActiveToolText(const wxString& text)
{
    if (m_activeToolText) {
        m_activeToolText->SetLabel(
            wxString::Format(_("Active tool: %s"), text)
        );
    }
}

void TaskPanel::SetPlottingTriangleChecked(
    bool checked
)
{
    if (!m_plottingTriangleButton) {
        return;
    }

    m_plottingTriangleButton->SetValue(
        checked
    );

    m_plottingTriangleButton->SetLabel(
        checked
            ? _("Plotting Triangle: ON")
            : _("Plotting Triangle")
    );
}

void TaskPanel::SetObservedPositionText(const wxString& text)
{
    if (m_observedPositionText) {
        m_observedPositionText->SetLabel(
            wxString::Format(_("Marked Position: %s"), text)
        );
    }
}

void TaskPanel::SetCourseLineResultText(const wxString& text)
{
    if (m_courseLineResultText) {
        m_courseLineResultText->SetLabel(
            wxString::Format(_("Course Line End: %s"), text)
        );
    }
}

void TaskPanel::SetValidationText(
    const wxString& text,
    bool hasResult,
    bool isCorrect,
    bool revealCorrectness
)
{
    if (!m_validationStatusText ||
        !m_validationDetailsText) {
        return;
    }

    wxString statusText;
    wxColour statusColour;

    if (!hasResult) {
        statusText = _("Waiting for result");
        statusColour = wxColour(
            180,
            180,
            180
        );
    } else if (!revealCorrectness) {
        statusText = _("Result recorded");

        statusColour = wxColour(
            180,
            180,
            180
        );
    } else if (isCorrect) {
        statusText = wxString::FromUTF8(
            "✓ Correct"
        );

        statusColour = wxColour(
            120,
            210,
            120
        );
    } else {
        statusText = wxString::FromUTF8(
            "✗ Result outside tolerance"
        );

        statusColour = wxColour(
            255,
            150,
            120
        );
    }

    m_validationStatusText->SetLabel(
        statusText
    );

    m_validationStatusText
        ->SetForegroundColour(
            statusColour
        );

    wxString details = text;
    details.Trim(true);
    details.Trim(false);

    m_validationDetailsText->SetLabel(
        details
    );

    m_validationDetailsText->Show(
        !details.IsEmpty()
    );

    m_validationStatusText->Wrap(FromDIP(600));
    m_validationDetailsText->Wrap(FromDIP(600));

    m_validationStatusText
        ->InvalidateBestSize();

    m_validationDetailsText
        ->InvalidateBestSize();

    RefreshDynamicLayout();
}

void TaskPanel::SetCurrentStepText(
    const wxString& title,
    const wxString& instruction
)
{
    if (m_stepTitleText) {
        m_stepTitleText->SetLabel(title);
        m_stepTitleText->Wrap(FromDIP(600));
        m_stepTitleText->InvalidateBestSize();
    }

    if (m_stepInstructionText) {
        m_stepInstructionText->SetLabel(
            instruction
        );

        m_stepInstructionText->Show(
            !instruction.IsEmpty()
        );

        m_stepInstructionText->Wrap(FromDIP(600));
        m_stepInstructionText->SetMinSize(
            wxDefaultSize
        );

        m_stepInstructionText
            ->InvalidateBestSize();
    }

    RefreshDynamicLayout();
}

void TaskPanel::SetPrimaryStepAction(
    StepPrimaryAction action,
    bool enabled,
    bool active
)
{
    if (!m_primaryStepActionButton) {
        return;
    }

    m_primaryStepAction =
        action;

    m_primaryStepActionActive =
        active;

    wxString label;

    switch (action) {
        case StepPrimaryAction::PositionMarker:
            label = active
                ? _("Stop marking / pan map")
                : _("Mark position");
            break;

        case StepPrimaryAction::CourseLine:
            label = active
                ? _("Stop course line / pan map")
                : _("Draw course line");
            break;

        case StepPrimaryAction::BearingLine:
            label = active
                ? _("Stop bearing line / pan map")
                : _("Draw bearing line");
            break;

        case StepPrimaryAction::BearingFix:
            label = active
                ? _("Stop marking / pan map")
                : _("Mark bearing fix");
            break;

        case StepPrimaryAction::CalculationForm:
            label = _("Open calculation form");
            break;

        case StepPrimaryAction::None:
        default:
            m_primaryStepActionButton->Hide();
            RefreshDynamicLayout();
            return;
    }

    m_primaryStepActionButton->SetLabel(
        label
    );

    m_primaryStepActionButton->Enable(
        enabled || active
    );

    m_primaryStepActionButton->SetToolTip(
        active
            ? _("Stop the tool to pan or zoom the chart.")
            : _("Start the tool required for this step.")
    );

    m_primaryStepActionButton->Show();

    RefreshDynamicLayout();
}

void TaskPanel::SetExpectedResultText(
    const wxString& text
)
{
    if (!m_expectedResultText) {
        return;
    }

    const bool visible =
        !text.IsEmpty() &&
        text != "-";

    m_expectedResultText->SetLabel(text);

    m_expectedResultText->Show(
        visible
    );

    if (visible) {
        m_expectedResultText->Wrap(FromDIP(600));
    }

    m_expectedResultText
        ->InvalidateBestSize();

    RefreshDynamicLayout();
}

void TaskPanel::SetToolButtonsEnabled(
    bool observedEnabled,
    bool courseEnabled,
    bool bearingEnabled,
    bool calculationEnabled
)
{
    if (m_observedButton) {
        m_observedButton->Enable(
            observedEnabled
        );
    }

    if (m_courseButton) {
        m_courseButton->Enable(
            courseEnabled
        );
    }

    if (m_bearingLineButton) {
        m_bearingLineButton->Enable(
            bearingEnabled
        );
    }

    if (m_calculationFormButton) {
        m_calculationFormButton->Enable(
            calculationEnabled
        );
    }
}

void TaskPanel::SetToolButtonsVisible(
    bool observedVisible,
    bool courseVisible,
    bool bearingVisible,
    bool calculationVisible
)
{
    if (m_observedButton) {
        m_observedButton->Show(
            observedVisible
        );
    }

    if (m_courseButton) {
        m_courseButton->Show(
            courseVisible
        );
    }

    if (m_bearingLineButton) {
        m_bearingLineButton->Show(
            bearingVisible
        );
    }

    if (m_calculationFormButton) {
        m_calculationFormButton->Show(
            calculationVisible
        );
    }

    RefreshDynamicLayout();
}

void TaskPanel::SetNextStepEnabled(bool enabled)
{
    if (m_nextStepButton) {
        m_nextStepButton->Enable(enabled);
    }
}

void TaskPanel::SetClearButtonsEnabled(bool clearObservedEnabled,
                                       bool clearCourseEnabled)
{
    if (m_clearObservedButton) {
        m_clearObservedButton->Enable(clearObservedEnabled);
    }

    if (m_clearCourseButton) {
        m_clearCourseButton->Enable(clearCourseEnabled);
    }
}

void TaskPanel::SetResultControlsVisible(
    bool observedVisible,
    bool courseVisible
)
{
    if (m_observedPositionText) {
        m_observedPositionText->Show(
            observedVisible
        );
    }

    if (m_clearObservedButton) {
        m_clearObservedButton->Show(
            observedVisible
        );
    }

    if (m_courseLineResultText) {
        m_courseLineResultText->Show(
            courseVisible
        );
    }

    if (m_clearCourseButton) {
        m_clearCourseButton->Show(
            courseVisible
        );
    }

    RefreshDynamicLayout();
}

void TaskPanel::SetCenterTaskAreaEnabled(bool enabled)
{
    if (m_centerTaskAreaButton) {
        m_centerTaskAreaButton->Enable(enabled);
    }
}

void TaskPanel::SetNextStepButtonText(const wxString& text)
{
    if (m_nextStepButton) {
        m_nextStepButton->SetLabel(text);
    }
}

void TaskPanel::SetLockedStartText(
    const wxString& text
)
{
    if (!m_lockedStartText) {
        return;
    }

    const bool visible =
        !text.IsEmpty() &&
        text != "-";

    m_lockedStartText->SetLabel(
        wxString::Format(
            _("Start: accepted position %s"),
            text
        )
    );

    m_lockedStartText->Show(
        visible
    );

    if (visible) {
        m_lockedStartText->Wrap(FromDIP(600));
    }

    m_lockedStartText
        ->InvalidateBestSize();

    RefreshDynamicLayout();
}

void TaskPanel::SetUndoLastStepEnabled(bool enabled)
{
    if (m_undoLastStepButton) {
        m_undoLastStepButton->Enable(enabled);
    }
}

void TaskPanel::SetStepHistoryEnabled(bool enabled)
{
    if (!m_stepHistoryButton) {
        return;
    }

    m_stepHistoryButton->Enable(enabled);
}

void TaskPanel::SetTeacherModeChecked(bool checked)
{
    m_teacherModeChecked = checked;
    UpdateModeText();
}

void TaskPanel::SetIndependentPractice(
    bool independent
)
{
    m_independentPractice = independent;
    UpdateModeText();
}

void TaskPanel::SetTaskTitleText(
    const wxString& text
)
{
    if (!m_taskTitleText) {
        return;
    }

    const wxString displayText =
        text.IsEmpty()
            ? _("No task loaded")
            : text;

    if (
        m_taskTitleText->GetLabel() ==
        displayText
    ) {
        return;
    }

    m_taskTitleText->SetLabel(
        displayText
    );

    m_taskTitleText
        ->InvalidateBestSize();

    Layout();
}

void TaskPanel::UpdateModeText()
{
    if (!m_modeText) {
        return;
    }

    const wxString role =
        m_teacherModeChecked
            ? _("Teacher")
            : _("Student");

    const wxString solvingMode =
        m_independentPractice
            ? _("Independent practice")
            : _("Guided practice");

    m_modeText->SetLabel(
        role + " | " + solvingMode
    );

    m_modeText->InvalidateBestSize();
    Layout();
}

void TaskPanel::ShowTaskSettingsDialog()
{
    enum class DialogAction {
        None,
        LoadJson,
        LoadDemo,
        CreateNewTask
    };

    DialogAction action = DialogAction::None;

    wxDialog dialog(
        this,
        wxID_ANY,
        wxString::FromUTF8("Task settings"),
        wxDefaultPosition,
        wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER
    );

    wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);

    wxButton* loadJsonButton = new wxButton(
        &dialog,
        wxID_ANY,
        _("Load JSON Task")
    );

    wxButton* loadDemoButton = new wxButton(
        &dialog,
        wxID_ANY,
        _("Load demo: Aurora watch")
    );

    wxButton* createNewTaskButton =
    new wxButton(
        &dialog,
        wxID_ANY,
        _("Task Creator")
    );

    wxCheckBox* teacherModeCheckBox = new wxCheckBox(
        &dialog,
        wxID_ANY,
        _("Teacher / debug mode")
    );

    teacherModeCheckBox->SetValue(m_teacherModeChecked);

    createNewTaskButton->Enable(
        m_teacherModeChecked
    );

    wxButton* closeButton = new wxButton(
        &dialog,
        wxID_CANCEL,
        _("Close")
    );

    root->Add(
        loadJsonButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    root->Add(
        loadDemoButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        8
    );

    root->Add(
        createNewTaskButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        8
    );

    root->Add(
        teacherModeCheckBox,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    root->AddStretchSpacer(1);

    root->Add(
        closeButton,
        0,
        wxALIGN_RIGHT | wxALL,
        12
    );

    loadJsonButton->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
        action = DialogAction::LoadJson;
        dialog.EndModal(wxID_OK);
    });

    loadDemoButton->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
        action = DialogAction::LoadDemo;
        dialog.EndModal(wxID_OK);
    });

    createNewTaskButton->Bind(
        wxEVT_BUTTON,
        [&](wxCommandEvent&) {
            action =
                DialogAction::CreateNewTask;

            dialog.EndModal(
                wxID_OK
            );
        }
    );

    teacherModeCheckBox->Bind(
        wxEVT_CHECKBOX,
        [this,
         teacherModeCheckBox,
         createNewTaskButton](
            wxCommandEvent& event
        ) {
            m_teacherModeChecked =
                teacherModeCheckBox->IsChecked();

            createNewTaskButton->Enable(
                m_teacherModeChecked
            );

            if (m_callbacks.onTeacherModeChanged) {
                m_callbacks.onTeacherModeChanged(
                    m_teacherModeChecked
                );
            }

            UpdateModeText();

            createNewTaskButton->Refresh();
            createNewTaskButton->Update();

            event.Skip();
        }
    );

    dialog.SetSizerAndFit(root);
    dialog.SetMinSize(wxSize(360, -1));
    dialog.CentreOnParent();

    const int result = dialog.ShowModal();

    if (result != wxID_OK) {
        return;
    }

    if (action == DialogAction::LoadJson) {
        if (m_callbacks.onLoadJsonTask) {
            m_callbacks.onLoadJsonTask();
        }
    } else if (
        action ==
        DialogAction::LoadDemo
    ) {
        if (m_callbacks.onLoadDemoTask) {
            m_callbacks.onLoadDemoTask();
        }
    } else if (
        action ==
        DialogAction::CreateNewTask
    ) {
        if (m_callbacks.onCreateNewTask) {
            m_callbacks.onCreateNewTask();
        }
    }
}

void TaskPanel::SetCurrentStepProgressText(const wxString& text)
{
    if (!m_stepProgressText) {
        return;
    }

    m_stepProgressText->SetLabel(text);
    m_stepProgressText->InvalidateBestSize();

    Layout();
}

void TaskPanel::SetFullTaskButtonEnabled(
    bool enabled
)
{
    if (m_fullTaskButton) {
        m_fullTaskButton->Enable(
            enabled
        );
    }
}

void TaskPanel::SetNavigationDataButtonEnabled(
    bool enabled
)
{
    if (m_navigationDataButton) {
        m_navigationDataButton->Enable(
            enabled
        );
    }
}

void TaskPanel::SetObjectsButtonEnabled(bool enabled)
{
    if (m_objectsButton) {
        m_objectsButton->Enable(enabled);
    }
}

void TaskPanel::SetNauticalDividerChecked(
    bool checked
)
{
    if (!m_nauticalDividerButton) {
        return;
    }

    m_nauticalDividerButton->SetValue(
        checked
    );

    m_nauticalDividerButton->SetLabel(
        checked
            ? _("Nautical Divider: ON")
            : _("Nautical Divider")
    );
}

void TaskPanel::SetPdfExportState(
    bool enabled,
    bool exporting,
    int currentTile,
    int totalTiles
)
{
    if (!m_exportTaskChartPdfButton) {
        return;
    }

    m_exportTaskChartPdfButton->Enable(
        exporting || enabled
    );

    if (exporting) {
        if (
            totalTiles > 0 &&
            currentTile > 0
        ) {
            m_exportTaskChartPdfButton->SetLabel(
                wxString::Format(
                    _("Cancel export (%d/%d)"),
                    currentTile,
                    totalTiles
                )
            );
        } else {
            m_exportTaskChartPdfButton->SetLabel(
                _("Cancel export")
            );
        }

        m_exportTaskChartPdfButton->SetToolTip(
            _(
                "Stop the current PDF export and "
                "return to the previous chart view."
            )
        );
    } else {
        m_exportTaskChartPdfButton->SetLabel(
            _("Export task chart to PDF")
        );

        m_exportTaskChartPdfButton->SetToolTip(
            _(
                "Create a detailed PDF chart "
                "for the current task area."
            )
        );
    }

    m_exportTaskChartPdfButton
        ->InvalidateBestSize();

    Layout();
}

}
