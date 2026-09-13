#pragma once

#include "ui/TaskDescriptionFrame.h"

#include "task/TaskPoi.h"
#include <string>

#include "ocpn_plugin.h"

#include <wx/wx.h>

#include "tool/ObservedPositionTool.h"
#include "tool/CourseLineTool.h"
#include "tool/PlottingTriangleTool.h"
#include "task/UserSolution.h"
#include "task/TaskStep.h"
#include "task/TaskSolution.h"
#include "task/SolutionValidator.h"
#include "task/TaskSession.h"
#include "tool/NauticalDividerTool.h"
#include "tool/BearingLineTool.h"
#include "export/ChartCaptureService.h"
#include "export/TaskBoundsCaptureController.h"
#include "export/TileChartExportController.h"

namespace taskcreator {
    class TaskCreatorFrame;
}

namespace task {
    class TaskPanel;
    class StepHistoryFrame;
    class TaskDataFrame;
    class TaskObjectsFrame;
}

enum class ActiveTool {
    None,
    ObservedPosition,
    CourseLine,
    BearingLine
};

class TaskAssistantPlugin : public opencpn_plugin_118 {
public:
    TaskAssistantPlugin(void* ppimgr);
    ~TaskAssistantPlugin() override;

    int Init() override;
    bool DeInit() override;

    int GetAPIVersionMajor() override;
    int GetAPIVersionMinor() override;

    int GetPlugInVersionMajor() override;
    int GetPlugInVersionMinor() override;
    int GetPlugInVersionPatch() override;

    wxBitmap* GetPlugInBitmap() override;

    wxString GetCommonName() override;
    wxString GetShortDescription() override;
    wxString GetLongDescription() override;

    void OnToolbarToolCallback(int id) override;

    bool MouseEventHook(wxMouseEvent& event) override;

    void SetCurrentViewPort(PlugIn_ViewPort& vp) override;

    bool KeyboardEventHook(wxKeyEvent& event) override;

    bool RenderGLOverlayMultiCanvas(wxGLContext* pcontext,
                                    PlugIn_ViewPort* vp,
                                    int canvasIndex,
                                    int priority) override;
    
    void RequestTaskBoundsChartCapture();
    void RequestTiledTaskChartCapture();
    void CancelTiledTaskChartCapture();
    void MoveToCurrentExportTile();

private:
    // void CreateObservedBitmap();
    // void CreateCourseLineBitmap();
    void CreateTaskBitmap();

    void SetActiveTool(ActiveTool tool);
    void DeactivateActiveTool();

    // void SetObservedMode(bool enabled);

    void BindKeyboardHook();
    void UnbindKeyboardHook();
    void OnCanvasCharHook(wxKeyEvent& event);

    bool HandleEscapeKey();
    bool HandleKeyboardKey(int keyCode);

    task::TaskPanel* m_taskPanel = nullptr;

    bool m_taskPanelWasVisibleBeforeCreator = false;

    void CreateTaskPanel();
    void DestroyTaskPanel();
    void UpdateTaskPanel();
    void OnTaskPanelClose(wxCloseEvent& event);
    wxString GetActiveToolName() const;
    void SyncUserSolutionFromActiveTool();
    void InitializeDemoTaskStep();
    // bool LoadCurrentStepFromIndex();
    void GoToNextStep();
    void CenterOnTaskArea();

    void CenterOnPoi(
        const task::TaskPoi& poi
    );

    void HighlightPoi(
        const task::TaskPoi& poi
    );
    void LoadJsonTaskFromFile();

    bool ChooseSolvingModeForTask(
        const task::TaskDefinition& definition,
        task::StepProgressionPolicy& selectedPolicy
    );

    void LoadTaskDefinition(
        const task::TaskDefinition& definition
    );

    void StartTaskPreview(
        task::TaskDefinition definition
    );
    void ShowIndependentCompletionSummary();
    void ShowStepHistoryFrame();
    void UpdateStepHistoryFrame();
    void DestroyStepHistoryFrame();

    void ShowTaskNotesFrame();
    void UpdateTaskNotesFrame();
    void DestroyTaskNotesFrame();
    void UndoLastAcceptedStep();
    void ShowTaskDescriptionFrame();
    void UpdateTaskDescriptionFrame();
    void DestroyTaskDescriptionFrame();

    void ShowTaskDataFrame();
    void UpdateTaskDataFrame();
    void DestroyTaskDataFrame();

    void ShowTaskObjectsFrame();
    void UpdateTaskObjectsFrame();
    void DestroyTaskObjectsFrame();
    void ToggleNauticalDivider();
    bool IsPlottingTriangleSnapCandidate(
        double scale
    ) const;

    void UpdatePlottingTriangleAttachmentDuringDrag(
        task::PlottingTriangleTool& moving,
        task::PlottingTriangleTool& reference
    );


    void RenderTaskCreatorAreaSelectionGL(
        const PlugIn_ViewPort& vp,
        double scale
    ) const;

    void RenderPlottingTriangleSnapCandidateGL(
        double scale
    ) const;

    void TogglePlottingTriangle();
    void RequestCurrentChartCapture();
    void RequestDetailedTaskCenterCapture();

    void ShowNewTaskCreator();
    void DestroyTaskCreatorFrame();

    void OnTaskCreatorDestroyed(
        wxWindowDestroyEvent& event
    );

private:
    // int m_observedToolId = -1;
    // int m_courseLineToolId = -1;
    int m_taskToolbarId = -1;

    enum class TaskCreatorMapPickMode {
        None,
        ReferencePosition,
        Poi,
        TaskAreaFirstCorner,
        TaskAreaSecondCorner
    };

    ActiveTool m_activeTool = ActiveTool::None;

    TaskCreatorMapPickMode m_taskCreatorMapPickMode =
        TaskCreatorMapPickMode::None;

    double m_taskCreatorAreaFirstLatitude = 0.0;
    double m_taskCreatorAreaFirstLongitude = 0.0;

    double m_taskCreatorAreaCursorLatitude = 0.0;
    double m_taskCreatorAreaCursorLongitude = 0.0;
    bool m_taskCreatorAreaHasCursor = false;

    // bool m_observedMode = false;
    bool m_toolMouseSequenceActive = false;

    bool IsObservedToolActive() const;
    bool IsCourseLineToolActive() const;

    // wxBitmap m_observedBitmap;
    // wxBitmap m_courseLineBitmap;
    wxBitmap m_taskBitmap;

    task::ObservedPositionTool m_observedTool;
    task::CourseLineTool m_courseLineTool;
    task::PlottingTriangleTool m_plottingTriangleTool;
    task::PlottingTriangleTool m_plottingTriangleToolSecondary;

    bool m_plottingTrianglesAttached = false;

    // task::UserSolution m_userSolution;
    // task::TaskStep m_currentStep;
    // task::TaskSolution m_taskSolution;
    // task::ValidationResult m_lastValidation;
    // std::vector<task::TaskStep> m_steps;
    // size_t m_currentStepIndex = 0;
    task::TaskSession m_taskSession;
    task::TaskDescriptionFrame*
        m_taskDescriptionFrame = nullptr;
    task::TaskDataFrame* m_taskDataFrame = nullptr;
    task::TaskObjectsFrame* m_taskObjectsFrame = nullptr;
    task::StepHistoryFrame* m_stepHistoryFrame = nullptr;
    wxFrame* m_taskNotesFrame = nullptr;
    wxTextCtrl* m_taskNotesText = nullptr;
    task::NauticalDividerTool m_nauticalDividerTool;
    task::BearingLineTool m_bearingLineTool;
    task::ChartCaptureService m_chartCaptureService;
    task::TaskBoundsCaptureController m_taskBoundsCaptureController;
    task::TileChartExportController m_tileChartExportController;

    bool m_drawExportGrid = true;

    taskcreator::TaskCreatorFrame*
        m_taskCreatorFrame = nullptr;

    PlugIn_ViewPort m_lastViewPort;
    bool m_hasViewPort = false;

    wxWindow* m_keyboardHookWindow = nullptr;
    bool m_keyboardHookBound = false;
    wxString m_taskAreaWarning;

    std::string m_highlightedPoiId;
    
    bool m_showReferenceSolution = false;
    bool m_teacherMode = false;
};
