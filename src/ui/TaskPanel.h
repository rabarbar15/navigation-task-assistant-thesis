#pragma once

#include <wx/wx.h>
#include <functional>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/tglbtn.h>

class wxSizer;

namespace task {

enum class StepPrimaryAction {
    None,
    PositionMarker,
    CourseLine,
    BearingLine,
    BearingFix,
    CalculationForm
};

class TaskPanel : public wxFrame {
public:
    struct Callbacks {
        std::function<void()> onObservedPosition;
        std::function<void()> onCourseLine;
        std::function<void()> onClearObserved;
        std::function<void()> onClearCourseLine;
        std::function<void()> onNextStep;
        std::function<void()> onCenterTaskArea;
        std::function<void()> onLoadJsonTask;
        std::function<void()> onLoadDemoTask;
        std::function<void()> onShowStepHistory;
        std::function<void()> onShowNotes;
        std::function<void()> onUndoLastStep;
        std::function<void(bool)> onTeacherModeChanged;
        std::function<void()> onShowDeviationTable;
        std::function<void()> onShowFullTask;
        std::function<void()> onShowNavigationData;
        std::function<void()> onShowTaskObjects;
        std::function<void()> onCalculationForm;
        std::function<void()> onTogglePlottingTriangle;
        std::function<void()> onToggleNauticalDivider;
        std::function<void()> onResetToolPositions;
        std::function<void()> onExportTaskChartPdf;
        std::function<void()> onCreateNewTask;
        std::function<void()> onBearingLine;
        std::function<void()> onStopPrimaryTool;
    };

    TaskPanel(wxWindow* parent, const Callbacks& callbacks);

    void SetActiveToolText(const wxString& text);
    void SetObservedPositionText(const wxString& text);
    void SetCourseLineResultText(const wxString& text);
    void SetValidationText(const wxString& text);
    void SetCurrentStepText(const wxString& title, const wxString& instruction);

    void SetPrimaryStepAction(
        StepPrimaryAction action,
        bool enabled,
        bool active
    );
    void SetExpectedResultText(const wxString& text);
    void SetToolButtonsEnabled(
        bool observedEnabled,
        bool courseEnabled,
        bool bearingEnabled,
        bool calculationEnabled
    );

    void SetToolButtonsVisible(
        bool observedVisible,
        bool courseVisible,
        bool bearingVisible,
        bool calculationVisible
    );
    void SetNextStepEnabled(bool enabled);
    void SetClearButtonsEnabled(
        bool clearObservedEnabled,
        bool clearCourseEnabled
    );

    void SetResultControlsVisible(
        bool observedVisible,
        bool courseVisible
    );
    void SetValidationText(
        const wxString& text,
        bool hasResult,
        bool isCorrect,
        bool revealCorrectness
    );
    void SetCenterTaskAreaEnabled(bool enabled);
    void SetNextStepButtonText(const wxString& text);
    void SetLockedStartText(const wxString& text);
    void SetUndoLastStepEnabled(bool enabled);
    void SetTeacherModeChecked(bool checked);
    void SetIndependentPractice(bool independent);
    void SetStepHistoryEnabled(bool enabled);
    void SetCurrentStepProgressText(const wxString& text);
    void SetTaskLoaded(bool loaded);
    void SetTaskTitleText(const wxString& text);
    void SetFullTaskButtonEnabled(bool enabled);
    void SetNavigationDataButtonEnabled(bool enabled);
    void SetObjectsButtonEnabled(bool enabled);
    void SetPlottingTriangleChecked(bool checked);
    void SetNauticalDividerChecked(bool checked);
    void SetPdfExportState(
        bool enabled,
        bool exporting,
        int currentTile,
        int totalTiles
    );

private:
    wxStaticText* m_activeToolText = nullptr;

    // Progressive-disclosure layout:
    // when there is no loaded task, show only the start screen.
    wxWindow* m_emptyStatePanel = nullptr;
    wxWindow* m_loadedStatePanel = nullptr;

    wxSizer* m_rootSizer = nullptr;
    wxSizer* m_stepSectionSizer = nullptr;
    wxSizer* m_taskSectionSizer = nullptr;
    wxSizer* m_toolsSectionSizer = nullptr;
    wxSizer* m_taskControlsSectionSizer = nullptr;
    wxSizer* m_stepResultSectionSizer = nullptr;
    wxSizer* m_exportSectionSizer = nullptr;

    bool m_taskLoaded = false;
    bool m_taskLoadedStateInitialized = false;

    wxStaticText* m_stepTitleText = nullptr;
    wxStaticText* m_stepInstructionText = nullptr;

    wxButton* m_primaryStepActionButton = nullptr;

    StepPrimaryAction m_primaryStepAction =
        StepPrimaryAction::None;

    bool m_primaryStepActionActive = false;
    wxStaticText* m_expectedResultText = nullptr;

    wxStaticText* m_observedPositionText = nullptr;
    wxStaticText* m_courseLineResultText = nullptr;
    wxStaticText* m_validationStatusText = nullptr;
    wxStaticText* m_validationDetailsText = nullptr;
    
    // wxButton* m_loadJsonButton = nullptr;
    // wxButton* m_loadDemoButton = nullptr;
    // wxCheckBox* m_teacherModeCheckBox = nullptr;

    wxButton* m_observedButton = nullptr;
    wxButton* m_courseButton = nullptr;
    wxButton* m_nextStepButton = nullptr;
    wxButton* m_centerTaskAreaButton = nullptr;

    wxButton* m_clearObservedButton = nullptr;
    wxButton* m_clearCourseButton = nullptr;

    wxStaticText* m_lockedStartText = nullptr;

    wxButton* m_stepHistoryButton = nullptr;

    wxButton* m_undoLastStepButton = nullptr;

    wxStaticText* m_stepProgressText = nullptr;

    wxStaticText* m_taskTitleText = nullptr;
    wxStaticText* m_modeText = nullptr;
    wxButton* m_taskSettingsButton = nullptr;
    bool m_teacherModeChecked = false;
    bool m_independentPractice = false;

    void ShowTaskSettingsDialog();
    void UpdateModeText();
    void RefreshDynamicLayout();

    wxButton* m_fullTaskButton = nullptr;
    wxButton* m_navigationDataButton = nullptr;
    wxButton* m_objectsButton = nullptr;

    wxButton* m_calculationFormButton = nullptr;
    wxToggleButton* m_plottingTriangleButton = nullptr;
    wxToggleButton* m_nauticalDividerButton = nullptr;
    wxButton* m_exportTaskChartPdfButton = nullptr;
    wxButton* m_bearingLineButton = nullptr;

    Callbacks m_callbacks;
};

} // namespace task