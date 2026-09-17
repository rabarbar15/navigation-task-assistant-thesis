#include "wx/wxprec.h"

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include "task_assistant_pi.h"
#include "task_assistant_version.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cmath>
#include <vector>
#include <wx/dialog.h>
#include <wx/grid.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/msgdlg.h>
#include <wx/filedlg.h>
#include <wx/choicdlg.h>
#include <wx/radiobox.h>
#include <wx/filename.h>
#include <utility>

#include "navigation/NavigationEngine.h"
#include "tool/CourseLineTool.h"
#include "ui/TaskPanel.h"
#include "navigation/CoordinateFormatter.h"
#include "task/SolutionValidator.h"
#include "task/TaskSolution.h"
#include "task/TaskStepResolver.h"
#include "task/TaskAreaRenderer.h"
#include "task/MagneticVariationRoseRenderer.h"
#include "task/JsonTaskLoader.h"
#include "task/DemoTaskFactory.h"
#include "task/AcceptedRouteRenderer.h"
#include "task/ReferenceSolutionRenderer.h"
#include "task/AcceptedBearingRenderer.h"
#include "task/PoiRenderer.h"
#include "ui/StepHistoryFrame.h"
#include "ui/TaskDescriptionFrame.h"
#include "ui/TaskDataFrame.h"
#include "ui/TaskObjectsFrame.h"
#include "ui/CalculationFormDialog.h"
#include "export/ChartLayoutRenderer.h"
#include "export/PdfExportService.h"
#include "taskcreator/TaskCreatorFrame.h"
#include "taskcreator/TaskCreatorPreviewRenderer.h"
#include "taskcreator/TaskDraftValidator.h"

extern "C" DECL_EXP opencpn_plugin* create_pi(void* ppimgr)
{
    return new TaskAssistantPlugin(ppimgr);
}

extern "C" DECL_EXP void destroy_pi(opencpn_plugin* p)
{
    delete p;
}

TaskAssistantPlugin::TaskAssistantPlugin(void* ppimgr)
    : opencpn_plugin_118(ppimgr)
{
}

TaskAssistantPlugin::~TaskAssistantPlugin()
{
}

int TaskAssistantPlugin::Init()
{
    wxLogMessage("task_assistant: Init begin");

    wxLogMessage("task_assistant: before wxInitAllImageHandlers");
    wxInitAllImageHandlers();
    wxLogMessage("task_assistant: after wxInitAllImageHandlers");

    wxLogMessage("task_assistant: before InitializeDemoTaskStep");
    InitializeDemoTaskStep();
    wxLogMessage("task_assistant: after InitializeDemoTaskStep");

    wxLogMessage("task_assistant: before CreateTaskBitmap");
    CreateTaskBitmap();
    wxLogMessage("task_assistant: after CreateTaskBitmap");

    m_taskToolbarId = InsertPlugInTool(
        "",
        &m_taskBitmap,
        &m_taskBitmap,
        wxITEM_NORMAL,
        _("Navigation Task Assistant"),
        _("Navigation Task Assistant"),
        nullptr,
        -1,
        0,
        this
    );

    wxLogMessage("task_assistant: before CreateTaskPanel");
    CreateTaskPanel();
    wxLogMessage("task_assistant: after CreateTaskPanel");
    BindKeyboardHook();

    m_plottingTriangleTool.SetInitialPlacement(
        -160.0,
        0.0,
        0.0
    );

    m_plottingTriangleToolSecondary.SetInitialPlacement(
        160.0,
        0.0,
        180.0
    );

    m_courseLineTool.SetMeasurementLabelsVisible(
        m_teacherMode
    );

    m_nauticalDividerTool.SetMeasurementLabelVisible(
        m_teacherMode
    );

    m_plottingTriangleTool.SetShowExactAngle(
        m_teacherMode
    );

    m_plottingTriangleToolSecondary.SetShowExactAngle(
        m_teacherMode
    );

    m_bearingLineTool.SetShowExactBearing(
        m_teacherMode
    );

    wxLogMessage("task_assistant: Init complete");

    return WANTS_TOOLBAR_CALLBACK
        | INSTALLS_TOOLBAR_TOOL
        | WANTS_MOUSE_EVENTS

        | WANTS_OPENGL_OVERLAY_CALLBACK
        | WANTS_ONPAINT_VIEWPORT;

  }

bool TaskAssistantPlugin::DeInit()
{
    UnbindKeyboardHook();

    if (m_taskToolbarId != -1) {
        RemovePlugInTool(m_taskToolbarId);
        m_taskToolbarId = -1;
    }

    DestroyTaskPanel();
    DestroyStepHistoryFrame();
    DestroyTaskNotesFrame();
    DestroyTaskDescriptionFrame();
    DestroyTaskDataFrame();
    DestroyTaskObjectsFrame();
    DestroyTaskCreatorFrame();

    return true;
}

int TaskAssistantPlugin::GetAPIVersionMajor()
{
    return 1;
}

int TaskAssistantPlugin::GetAPIVersionMinor()
{
    return 18;
}

int TaskAssistantPlugin::GetPlugInVersionMajor()
{
    return PLUGIN_VERSION_MAJOR;
}

int TaskAssistantPlugin::GetPlugInVersionMinor()
{
    return PLUGIN_VERSION_MINOR;
}

int TaskAssistantPlugin::GetPlugInVersionPatch()
{
    return PLUGIN_VERSION_PATCH;
}

wxBitmap* TaskAssistantPlugin::GetPlugInBitmap()
{
    return &m_taskBitmap;
}

wxString TaskAssistantPlugin::GetCommonName()
{
    return _("Navigation Task Assistant");
}

wxString TaskAssistantPlugin::GetShortDescription()
{
    return _("Create and solve navigation tasks in OpenCPN.");
}

wxString TaskAssistantPlugin::GetLongDescription()
{
    return _("Create, solve and review navigation tasks using chart plotting tools, "
             "course calculations and reference solutions. Export task charts to PDF.");
}

void TaskAssistantPlugin::CreateTaskBitmap()
{
    m_taskBitmap = wxBitmap(32, 32);

    wxMemoryDC dc(m_taskBitmap);
    dc.SetBackground(wxBrush(wxColour(235, 235, 235)));
    dc.Clear();

    dc.SetPen(wxPen(wxColour(0, 80, 180), 2));
    dc.SetBrush(wxBrush(wxColour(200, 220, 255)));

    dc.DrawRoundedRectangle(4, 4, 24, 24, 4);

    dc.SetTextForeground(*wxBLACK);
    dc.DrawText("T", 11, 8);

    dc.SelectObject(wxNullBitmap);
}

bool TaskAssistantPlugin::KeyboardEventHook(wxKeyEvent& event)
{
    return HandleKeyboardKey(event.GetKeyCode());
}

void TaskAssistantPlugin::OnToolbarToolCallback(int id)
{
    if (id != m_taskToolbarId) {
        return;
    }

    if (!m_taskPanel) {
        CreateTaskPanel();
        return;
    }

    if (m_taskPanel->IsShown()) {
        SetActiveTool(ActiveTool::None);
        m_taskPanel->Show(false);
        RequestRefresh(GetOCPNCanvasWindow());
        return;
    }

    m_taskPanel->Show(true);
    UpdateTaskPanel();
    m_taskPanel->Raise();
}

void TaskAssistantPlugin::SetActiveTool(ActiveTool tool)
{
    if (m_activeTool == tool) {
        return;
    }

    DeactivateActiveTool();

    m_activeTool = tool;

    switch (m_activeTool) {
        case ActiveTool::ObservedPosition:
            m_observedTool.Activate();
            break;

        case ActiveTool::CourseLine:
            m_courseLineTool.Activate();
            break;

        case ActiveTool::BearingLine:
            m_bearingLineTool.Activate();
            break;

        case ActiveTool::None:
        default:
            break;
    }

    wxWindow* canvas = GetOCPNCanvasWindow();
    if (canvas) {
        canvas->SetFocus();
    }

    if (m_taskPanel && !m_taskPanel->IsShown()) {
        m_taskPanel->Show(true);
    }

    UpdateTaskPanel();
}

void TaskAssistantPlugin::DeactivateActiveTool()
{
    switch (m_activeTool) {
        case ActiveTool::ObservedPosition:
            m_observedTool.Deactivate();
            break;

        case ActiveTool::CourseLine:
            m_courseLineTool.Deactivate();
            break;

        case ActiveTool::BearingLine:
            m_bearingLineTool.Deactivate();
            break;

        case ActiveTool::None:
        default:
            break;
    }

    m_activeTool = ActiveTool::None;
    m_toolMouseSequenceActive = false;
}

bool TaskAssistantPlugin::IsObservedToolActive() const
{
    return m_activeTool == ActiveTool::ObservedPosition;
}

bool TaskAssistantPlugin::IsCourseLineToolActive() const
{
    return m_activeTool == ActiveTool::CourseLine;
}

void TaskAssistantPlugin::SetCurrentViewPort(PlugIn_ViewPort& vp)
{
    m_lastViewPort = vp;
    m_hasViewPort = true;
}

bool TaskAssistantPlugin::MouseEventHook(wxMouseEvent& event)
{
    if (m_taskCreatorMapPickMode !=
        TaskCreatorMapPickMode::None) {

        const bool taskAreaPreviewMotion =
            m_taskCreatorMapPickMode ==
                TaskCreatorMapPickMode::
                    TaskAreaSecondCorner &&
            (
                event.Moving() ||
                event.Dragging()
            );

        if (!event.LeftDown() &&
            !taskAreaPreviewMotion) {

            return false;
        }

        if (!m_hasViewPort) {
            return true;
        }

        if (!m_taskCreatorFrame) {
            m_taskCreatorMapPickMode =
                TaskCreatorMapPickMode::None;

            return true;
        }

        PlugIn_ViewPort vp =
            m_lastViewPort;

        wxPoint viewportPosition =
            event.GetPosition();

        wxWindow* canvas =
            GetOCPNCanvasWindow();

        if (canvas) {
            const wxSize logicalSize =
                canvas->GetClientSize();

            if (logicalSize.x > 0 &&
                logicalSize.y > 0) {

                const double scaleX =
                    static_cast<double>(
                        vp.pix_width
                    ) /
                    static_cast<double>(
                        logicalSize.x
                    );

                const double scaleY =
                    static_cast<double>(
                        vp.pix_height
                    ) /
                    static_cast<double>(
                        logicalSize.y
                    );

                viewportPosition.x =
                    static_cast<int>(
                        std::lround(
                            viewportPosition.x *
                            scaleX
                        )
                    );

                viewportPosition.y =
                    static_cast<int>(
                        std::lround(
                            viewportPosition.y *
                            scaleY
                        )
                    );
            }
        }

        double latitude = 0.0;
        double longitude = 0.0;

        GetCanvasLLPix(
            &vp,
            viewportPosition,
            &latitude,
            &longitude
        );

        if (taskAreaPreviewMotion) {
            m_taskCreatorAreaCursorLatitude =
                latitude;

            m_taskCreatorAreaCursorLongitude =
                longitude;

            m_taskCreatorAreaHasCursor = true;

            RequestRefresh(
                GetOCPNCanvasWindow()
            );

            return false;
        }

        if (m_taskCreatorMapPickMode ==
            TaskCreatorMapPickMode::
                ReferencePosition) {

            m_taskCreatorFrame
                ->SetSelectedReferencePositionFromMap(
                    latitude,
                    longitude
                );
        } else if (
            m_taskCreatorMapPickMode ==
                TaskCreatorMapPickMode::Poi
        ) {
            m_taskCreatorFrame
                ->SetSelectedPoiFromMap(
                    latitude,
                    longitude
                );
        } else if (
            m_taskCreatorMapPickMode ==
                TaskCreatorMapPickMode::
                    TaskAreaFirstCorner
        ) {
            m_taskCreatorAreaFirstLatitude =
                latitude;

            m_taskCreatorAreaFirstLongitude =
                longitude;

            m_taskCreatorAreaCursorLatitude =
                latitude;

            m_taskCreatorAreaCursorLongitude =
                longitude;

            m_taskCreatorAreaHasCursor = true;

            m_taskCreatorMapPickMode =
                TaskCreatorMapPickMode::
                    TaskAreaSecondCorner;

            m_taskCreatorFrame
                ->NotifyTaskAreaFirstCornerSelected(
                    latitude,
                    longitude
                );

            if (canvas) {
                canvas->SetFocus();
            }

            return true;
        } else if (
            m_taskCreatorMapPickMode ==
                TaskCreatorMapPickMode::
                    TaskAreaSecondCorner
        ) {
            const double northLatitude =
                latitude >
                    m_taskCreatorAreaFirstLatitude
                    ? latitude
                    : m_taskCreatorAreaFirstLatitude;

            const double southLatitude =
                latitude <
                    m_taskCreatorAreaFirstLatitude
                    ? latitude
                    : m_taskCreatorAreaFirstLatitude;

            const double eastLongitude =
                longitude >
                    m_taskCreatorAreaFirstLongitude
                    ? longitude
                    : m_taskCreatorAreaFirstLongitude;

            const double westLongitude =
                longitude <
                    m_taskCreatorAreaFirstLongitude
                    ? longitude
                    : m_taskCreatorAreaFirstLongitude;

            m_taskCreatorFrame
                ->SetTaskAreaBoundsFromMap(
                    northLatitude,
                    southLatitude,
                    westLongitude,
                    eastLongitude
                );
        }

        m_taskCreatorMapPickMode =
            TaskCreatorMapPickMode::None;

        m_taskCreatorAreaHasCursor = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        if (!m_taskCreatorFrame->IsShown()) {
            m_taskCreatorFrame->Show(true);
        }

        m_taskCreatorFrame->Raise();

        return true;
    }

    if (m_activeTool == ActiveTool::None &&
        !m_plottingTriangleTool.IsVisible() &&
        !m_plottingTriangleToolSecondary.IsVisible() &&
        !m_nauticalDividerTool.IsVisible()) {

        return false;
    }

    if (!m_hasViewPort) {
        return event.LeftDown();
    }

    PlugIn_ViewPort vp = m_lastViewPort;

      auto ConvertMouseToGeo =
          [&vp](
            const wxPoint& logicalPosition,
            wxPoint& viewportPosition,
            double& latitude,
            double& longitude
        ) -> bool {

        viewportPosition = logicalPosition;

        wxWindow* canvas = GetOCPNCanvasWindow();

        if (canvas) {
            const wxSize logicalSize =
                canvas->GetClientSize();

            if (logicalSize.x > 0 &&
                logicalSize.y > 0) {

                const double scaleX =
                    static_cast<double>(vp.pix_width) /
                    static_cast<double>(logicalSize.x);

                const double scaleY =
                    static_cast<double>(vp.pix_height) /
                    static_cast<double>(logicalSize.y);

                viewportPosition.x =
                    static_cast<int>(
                        std::lround(
                            logicalPosition.x * scaleX
                        )
                    );

                viewportPosition.y =
                    static_cast<int>(
                        std::lround(
                            logicalPosition.y * scaleY
                        )
                    );
            }
        }

        GetCanvasLLPix(
            &vp,
            viewportPosition,
            &latitude,
            &longitude
        );

        return true;
    };

  if (m_nauticalDividerTool.IsVisible()) {

      if (event.LeftDown()) {
          wxPoint pointerVp;
          double latitude = 0.0;
          double longitude = 0.0;

          ConvertMouseToGeo(
              event.GetPosition(),
              pointerVp,
              latitude,
              longitude
          );

          const bool handled =
              m_nauticalDividerTool.OnMouseClick(
                  pointerVp,
                  latitude,
                  longitude
              );

          if (handled) {
              m_toolMouseSequenceActive = true;

              RequestRefresh(
                  GetOCPNCanvasWindow()
              );

              return true;
          }
      }

      if (event.Dragging() &&
          event.LeftIsDown() &&
          m_nauticalDividerTool.IsDragging()) {

          wxPoint pointerVp;
          double latitude = 0.0;
          double longitude = 0.0;

          ConvertMouseToGeo(
              event.GetPosition(),
              pointerVp,
              latitude,
              longitude
          );

          const bool handled =
              m_nauticalDividerTool.OnMouseDrag(
                  pointerVp,
                  latitude,
                  longitude
              );

          if (handled) {
              RequestRefresh(
                  GetOCPNCanvasWindow()
              );

              return true;
          }
      }

      if (event.LeftUp() &&
          m_nauticalDividerTool.IsDragging()) {

          m_nauticalDividerTool.EndDrag();
          m_toolMouseSequenceActive = false;

          RequestRefresh(
              GetOCPNCanvasWindow()
          );

          return true;
      }

      if (event.Moving()) {
          wxPoint pointerVp;
          double latitude = 0.0;
          double longitude = 0.0;

          ConvertMouseToGeo(
              event.GetPosition(),
              pointerVp,
              latitude,
              longitude
          );

          m_nauticalDividerTool.OnMouseMove(
              pointerVp,
              latitude,
              longitude
          );
      }
  }

if (m_plottingTriangleToolSecondary.IsVisible()) {

    if (event.LeftDown()) {
        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        const bool handled =
            m_plottingTriangleToolSecondary.OnMouseClick(
                pointerVp,
                latitude,
                longitude
            );

        if (handled) {
            if (m_plottingTrianglesAttached &&
                !m_plottingTriangleToolSecondary.IsMoveDragging()) {

                m_plottingTrianglesAttached =
                    false;
            }

            m_toolMouseSequenceActive = true;

            RequestRefresh(
                GetOCPNCanvasWindow()
            );

            return true;
        }
    }

    if (event.Dragging() &&
        event.LeftIsDown() &&
        m_plottingTriangleToolSecondary.IsDragging()) {

        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        m_plottingTriangleToolSecondary.OnMouseDrag(
            pointerVp,
            latitude,
            longitude
        );

        UpdatePlottingTriangleAttachmentDuringDrag(
            m_plottingTriangleToolSecondary,
            m_plottingTriangleTool
        );

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (event.LeftUp() &&
        m_plottingTriangleToolSecondary.IsDragging()) {

        if (IsPlottingTriangleSnapCandidate(
                1.0
            )) {

            m_plottingTriangleToolSecondary
                .SnapWorkingEdgeTo(
                    m_plottingTriangleTool
                );
        }

        m_plottingTriangleToolSecondary.EndDrag();
        m_toolMouseSequenceActive = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (event.Moving()) {
        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        m_plottingTriangleToolSecondary.OnMouseMove(
            pointerVp,
            latitude,
            longitude
        );
    }
}

if (m_plottingTriangleTool.IsVisible()) {

    if (event.LeftDown()) {
        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        const bool handled =
            m_plottingTriangleTool.OnMouseClick(
                pointerVp,
                latitude,
                longitude
            );

        if (handled) {
            if (m_plottingTrianglesAttached &&
                !m_plottingTriangleTool.IsMoveDragging()) {

                m_plottingTrianglesAttached =
                    false;
            }

            m_toolMouseSequenceActive = true;

            RequestRefresh(
                GetOCPNCanvasWindow()
            );

            return true;
        }
    }

    if (event.Dragging() &&
        event.LeftIsDown() &&
        m_plottingTriangleTool.IsDragging()) {

        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        m_plottingTriangleTool.OnMouseDrag(
            pointerVp,
            latitude,
            longitude
        );

        UpdatePlottingTriangleAttachmentDuringDrag(
            m_plottingTriangleTool,
            m_plottingTriangleToolSecondary
        );

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (event.LeftUp() &&
        m_plottingTriangleTool.IsDragging()) {

        if (IsPlottingTriangleSnapCandidate(
                1.0
            )) {

            m_plottingTriangleTool
                .SnapWorkingEdgeTo(
                    m_plottingTriangleToolSecondary
                );
        }

        m_plottingTriangleTool.EndDrag();
        m_toolMouseSequenceActive = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (event.Moving()) {
        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        m_plottingTriangleTool.OnMouseMove(
            pointerVp,
            latitude,
            longitude
        );
    }
}

    if (m_activeTool == ActiveTool::None) {
        return false;
    }

    if (m_activeTool ==
            ActiveTool::BearingLine &&
        m_bearingLineTool.IsInteractivePlotting() &&
        event.Moving()) {

        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        const bool updated =
            m_bearingLineTool.OnMouseMove(
                pointerVp,
                latitude,
                longitude
            );

        if (updated) {
            RequestRefresh(
                GetOCPNCanvasWindow()
            );
        }

        return false;
    }

    if (m_activeTool == ActiveTool::CourseLine &&
        m_courseLineTool.IsInteractivePlotting() &&
        event.Moving()) {

        wxPoint pointerVp;
        double latitude = 0.0;
        double longitude = 0.0;

        ConvertMouseToGeo(
            event.GetPosition(),
            pointerVp,
            latitude,
            longitude
        );

        const bool updated =
            m_courseLineTool.OnMouseMove(
                pointerVp,
                latitude,
                longitude
            );

        if (updated) {
            RequestRefresh(GetOCPNCanvasWindow());
        }

        return false;
    }

    if (m_toolMouseSequenceActive) {
        if (event.LeftUp()) {
            m_toolMouseSequenceActive = false;
            return true;
        }

        if (event.Dragging() || event.LeftIsDown()) {
            return true;
        }
    }

    if (!event.LeftDown()) {
        return false;
    }

    m_toolMouseSequenceActive = true;

    wxPoint clickVp;
    double latitude = 0.0;
    double longitude = 0.0;

    ConvertMouseToGeo(
        event.GetPosition(),
        clickVp,
        latitude,
        longitude
    );

    const task::GeoPoint clickedPoint(
        latitude,
        longitude
    );

    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    if (bounds.isValid) {
        if (!bounds.Contains(clickedPoint)) {
            m_taskAreaWarning = wxString::Format(
                _(
                    "Warning: click outside task area: "
                    "%.5f, %.5f"
                ),
                latitude,
                longitude
            );
        } else {
            m_taskAreaWarning.clear();
        }
    }

    bool handled = false;

    switch (m_activeTool) {
        case ActiveTool::ObservedPosition:
            handled = m_observedTool.OnMouseClick(
                clickVp,
                latitude,
                longitude
            );
            break;

        case ActiveTool::CourseLine:

                handled = m_courseLineTool.OnMouseClick(
                    clickVp,
                    latitude,
                    longitude
                );
            break;

        case ActiveTool::BearingLine:
            handled =
                m_bearingLineTool.OnMouseClick(
                    clickVp,
                    latitude,
                    longitude
                );
            break;

        case ActiveTool::None:
        default:
            handled = false;
            break;
    }

    if (handled) {
        if (m_activeTool == ActiveTool::ObservedPosition) {
            SyncUserSolutionFromActiveTool();
        }

        if (
            m_activeTool ==
                ActiveTool::CourseLine &&
            !m_courseLineTool.HasLeg() &&
            m_courseLineTool.GetPhase() ==
                task::CourseLinePhase::
                    SelectingDistance
        ) {
            const auto courseValidation =
                m_taskSession.GetCoursePhaseFeedback(
                    m_courseLineTool.GetCourseDeg()
                );

            if (courseValidation) {
                const auto* lockedStart =
                    m_taskSession.GetCurrentStepLockedStartPosition();
                wxLogMessage(
                    "Course Line direction: step=%s course=%.6f "
                    "error=%.6f tolerance=%.6f accepted=%d "
                    "click=(%.8f,%.8f) start=(%.8f,%.8f)",
                    m_taskSession.GetCurrentStep().id.c_str(),
                    m_courseLineTool.GetCourseDeg(),
                    courseValidation->errorDeg,
                    courseValidation->toleranceDeg,
                    courseValidation->hasResult && courseValidation->isCorrect,
                    latitude, longitude,
                    lockedStart ? lockedStart->point.lat : 0.0,
                    lockedStart ? lockedStart->point.lon : 0.0
                );
            }

            if (
                courseValidation &&
                (!courseValidation->hasResult ||
                 !courseValidation->isCorrect)
            ) {

                m_courseLineTool.GoBackOnePhase();

                wxMessageBox(
                    courseValidation->message,
                    _("Course not accepted"),
                    wxOK | wxICON_WARNING,
                    m_taskPanel
                );
            }
        }

        if (m_activeTool == ActiveTool::CourseLine &&
            m_courseLineTool.HasLeg()) {

            SyncUserSolutionFromActiveTool();

            SetActiveTool(ActiveTool::None);
        }

        if (m_activeTool ==
                ActiveTool::BearingLine &&
            m_bearingLineTool.HasResult()) {

            SyncUserSolutionFromActiveTool();

            SetActiveTool(
                ActiveTool::None
            );
        }

        UpdateTaskPanel();
        RequestRefresh(GetOCPNCanvasWindow());
    }

    return true;
}

namespace {

struct PlottingTriangleEdgePair {
    bool valid = false;

    task::TriangleEdge firstEdge =
        task::TriangleEdge::Hypotenuse;

    task::TriangleEdge secondEdge =
        task::TriangleEdge::Hypotenuse;

    double score = 1.0e30;
};

PlottingTriangleEdgePair FindPlottingTriangleEdgePair(
    const task::PlottingTriangleTool& first,
    const task::PlottingTriangleTool& second,
    double scale,
    double maxDistancePx,
    bool requireFiniteOverlap
)
{
    PlottingTriangleEdgePair best;

    const task::TriangleEdge edges[] = {
        task::TriangleEdge::Hypotenuse,
        task::TriangleEdge::LeftLeg,
        task::TriangleEdge::RightLeg
    };

    const double effectiveScale =
        std::max(
            1.0,
            scale
        );

    const double maxDistance =
        maxDistancePx *
        effectiveScale;

    constexpr double kAngleToleranceDeg =
        2.0;

    for (task::TriangleEdge firstEdge : edges) {
        wxPoint firstStart;
        wxPoint firstEnd;

        first.GetEdgePixels(
            firstEdge,
            firstStart,
            firstEnd
        );

        const double firstDx =
            static_cast<double>(
                firstEnd.x - firstStart.x
            );

        const double firstDy =
            static_cast<double>(
                firstEnd.y - firstStart.y
            );

        const double firstLength =
            std::sqrt(
                firstDx * firstDx +
                firstDy * firstDy
            );

        if (firstLength < 1.0) {
            continue;
        }

        const double ux =
            firstDx / firstLength;

        const double uy =
            firstDy / firstLength;

        const double nx = -uy;
        const double ny = ux;

        const double firstMidX =
            (
                static_cast<double>(firstStart.x) +
                static_cast<double>(firstEnd.x)
            ) * 0.5;

        const double firstMidY =
            (
                static_cast<double>(firstStart.y) +
                static_cast<double>(firstEnd.y)
            ) * 0.5;

        for (task::TriangleEdge secondEdge : edges) {
            wxPoint secondStart;
            wxPoint secondEnd;

            second.GetEdgePixels(
                secondEdge,
                secondStart,
                secondEnd
            );

            const double secondDx =
                static_cast<double>(
                    secondEnd.x - secondStart.x
                );

            const double secondDy =
                static_cast<double>(
                    secondEnd.y - secondStart.y
                );

            const double secondLength =
                std::sqrt(
                    secondDx * secondDx +
                    secondDy * secondDy
                );

            if (secondLength < 1.0) {
                continue;
            }

            double cosine =
                (
                    firstDx * secondDx +
                    firstDy * secondDy
                ) /
                (
                    firstLength *
                    secondLength
                );

            cosine =
                std::max(
                    -1.0,
                    std::min(
                        1.0,
                        cosine
                    )
                );

            const double angleDeg =
                std::acos(cosine) *
                180.0 /
                3.14159265358979323846;

            const double angleError =
                std::fabs(
                    180.0 -
                    angleDeg
                );

            if (angleError >
                kAngleToleranceDeg) {

                continue;
            }

            const double secondMidX =
                (
                    static_cast<double>(secondStart.x) +
                    static_cast<double>(secondEnd.x)
                ) * 0.5;

            const double secondMidY =
                (
                    static_cast<double>(secondStart.y) +
                    static_cast<double>(secondEnd.y)
                ) * 0.5;

            const double lineDistance =
                std::fabs(
                    (
                        secondMidX -
                        firstMidX
                    ) * nx +
                    (
                        secondMidY -
                        firstMidY
                    ) * ny
                );

            if (lineDistance >
                maxDistance) {

                continue;
            }

            if (requireFiniteOverlap) {
                const auto ProjectOntoFirst =
                    [&](const wxPoint& point) {

                        return
                            (
                                static_cast<double>(point.x) -
                                firstMidX
                            ) * ux +
                            (
                                static_cast<double>(point.y) -
                                firstMidY
                            ) * uy;
                    };

                const double secondProjectionA =
                    ProjectOntoFirst(
                        secondStart
                    );

                const double secondProjectionB =
                    ProjectOntoFirst(
                        secondEnd
                    );

                const double firstMin =
                    -firstLength * 0.5;

                const double firstMax =
                    firstLength * 0.5;

                const double secondMin =
                    std::min(
                        secondProjectionA,
                        secondProjectionB
                    );

                const double secondMax =
                    std::max(
                        secondProjectionA,
                        secondProjectionB
                    );

                const double overlap =
                    std::max(
                        0.0,
                        std::min(
                            firstMax,
                            secondMax
                        ) -
                        std::max(
                            firstMin,
                            secondMin
                        )
                    );

                const double minimumOverlap =
                    std::max(
                        24.0 *
                            effectiveScale,
                        0.15 *
                            std::min(
                                firstLength,
                                secondLength
                            )
                    );

                if (overlap <
                    minimumOverlap) {

                    continue;
                }
            }

            const double score =
                lineDistance +
                angleError *
                    effectiveScale *
                    2.0;

            if (!best.valid ||
                score < best.score) {

                best.valid = true;
                best.firstEdge = firstEdge;
                best.secondEdge = secondEdge;
                best.score = score;
            }
        }
    }

    return best;
}

}

void TaskAssistantPlugin::UpdatePlottingTriangleAttachmentDuringDrag(
    task::PlottingTriangleTool& moving,
    task::PlottingTriangleTool& reference
)
{
    const double scale =
        std::max(
            1.0,
            std::max(
                moving.GetRenderScale(),
                reference.GetRenderScale()
            )
        );

    if (!moving.IsMoveDragging()) {
        m_plottingTrianglesAttached = false;
        return;
    }

    if (m_plottingTrianglesAttached) {
        const auto pair =
            FindPlottingTriangleEdgePair(
                reference,
                moving,
                scale,
                26.0,
                false
            );

        if (!pair.valid) {
            m_plottingTrianglesAttached = false;
            return;
        }

        moving.SnapEdgeTo(
            reference,
            pair.secondEdge,
            pair.firstEdge
        );

        return;
    }

    const auto pair =
        FindPlottingTriangleEdgePair(
            reference,
            moving,
            scale,
            7.0,
            true
        );

    if (!pair.valid) {
        return;
    }

    moving.SnapEdgeTo(
        reference,
        pair.secondEdge,
        pair.firstEdge
    );

    m_plottingTrianglesAttached = true;

    wxLogMessage(
        "task_assistant: plotting triangles attached"
    );
}

bool TaskAssistantPlugin::IsPlottingTriangleSnapCandidate(
    double scale
) const
{
    if (!m_plottingTriangleTool.IsVisible() ||
        !m_plottingTriangleToolSecondary.IsVisible()) {

        return false;
    }

    return
        FindPlottingTriangleEdgePair(
            m_plottingTriangleTool,
            m_plottingTriangleToolSecondary,
            scale,
            7.0,
            true
        ).valid;
}

void TaskAssistantPlugin::RenderPlottingTriangleSnapCandidateGL(
    double scale
) const
{
    if (!m_plottingTriangleTool.IsVisible() ||
        !m_plottingTriangleToolSecondary.IsVisible()) {

        return;
    }

    const auto edgePair =
        FindPlottingTriangleEdgePair(
            m_plottingTriangleTool,
            m_plottingTriangleToolSecondary,
            scale,
            m_plottingTrianglesAttached
                ? 26.0
                : 7.0,
            !m_plottingTrianglesAttached
        );

    if (!edgePair.valid) {
        return;
    }

    wxPoint primaryStart;
    wxPoint primaryEnd;
    wxPoint secondaryStart;
    wxPoint secondaryEnd;

    m_plottingTriangleTool.GetEdgePixels(
        edgePair.firstEdge,
        primaryStart,
        primaryEnd
    );

    m_plottingTriangleToolSecondary.GetEdgePixels(
        edgePair.secondEdge,
        secondaryStart,
        secondaryEnd
    );

    const double effectiveScale =
        std::max(
            1.0,
            scale
        );

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_LINE_BIT |
        GL_CURRENT_BIT
    );

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glColor4ub(
        20,
        210,
        150,
        90
    );

    glLineWidth(
        std::max(
            2.5f,
            static_cast<float>(
                1.5 * effectiveScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        primaryStart.x,
        primaryStart.y
    );

    glVertex2i(
        primaryEnd.x,
        primaryEnd.y
    );

    glVertex2i(
        secondaryStart.x,
        secondaryStart.y
    );

    glVertex2i(
        secondaryEnd.x,
        secondaryEnd.y
    );

    glEnd();

    glColor4ub(
        20,
        220,
        155,
        255
    );

    glLineWidth(
        std::max(
            1.5f,
            static_cast<float>(
                0.8 * effectiveScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        primaryStart.x,
        primaryStart.y
    );

    glVertex2i(
        primaryEnd.x,
        primaryEnd.y
    );

    glVertex2i(
        secondaryStart.x,
        secondaryStart.y
    );

    glVertex2i(
        secondaryEnd.x,
        secondaryEnd.y
    );

    glEnd();

    glPopAttrib();
}

void TaskAssistantPlugin::RenderTaskCreatorAreaSelectionGL(
    const PlugIn_ViewPort& vp,
    double scale
) const
{
    if (
        m_taskCreatorMapPickMode !=
            TaskCreatorMapPickMode::
                TaskAreaSecondCorner ||
        !m_taskCreatorAreaHasCursor
    ) {
        return;
    }

    const double northLatitude =
        std::max(
            m_taskCreatorAreaFirstLatitude,
            m_taskCreatorAreaCursorLatitude
        );

    const double southLatitude =
        std::min(
            m_taskCreatorAreaFirstLatitude,
            m_taskCreatorAreaCursorLatitude
        );

    const double westLongitude =
        std::min(
            m_taskCreatorAreaFirstLongitude,
            m_taskCreatorAreaCursorLongitude
        );

    const double eastLongitude =
        std::max(
            m_taskCreatorAreaFirstLongitude,
            m_taskCreatorAreaCursorLongitude
        );

    PlugIn_ViewPort mutableVp = vp;

    wxPoint northWest;
    wxPoint northEast;
    wxPoint southEast;
    wxPoint southWest;

    wxPoint firstCorner;
    wxPoint cursorCorner;

    GetCanvasPixLL(
        &mutableVp,
        &northWest,
        northLatitude,
        westLongitude
    );

    GetCanvasPixLL(
        &mutableVp,
        &northEast,
        northLatitude,
        eastLongitude
    );

    GetCanvasPixLL(
        &mutableVp,
        &southEast,
        southLatitude,
        eastLongitude
    );

    GetCanvasPixLL(
        &mutableVp,
        &southWest,
        southLatitude,
        westLongitude
    );

    GetCanvasPixLL(
        &mutableVp,
        &firstCorner,
        m_taskCreatorAreaFirstLatitude,
        m_taskCreatorAreaFirstLongitude
    );

    GetCanvasPixLL(
        &mutableVp,
        &cursorCorner,
        m_taskCreatorAreaCursorLatitude,
        m_taskCreatorAreaCursorLongitude
    );

    const double effectiveScale =
        std::max(
            1.0,
            scale
        );

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_LINE_BIT |
        GL_CURRENT_BIT
    );

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glColor4ub(
        255,
        170,
        0,
        45
    );

    glBegin(GL_QUADS);

    glVertex2i(
        northWest.x,
        northWest.y
    );

    glVertex2i(
        northEast.x,
        northEast.y
    );

    glVertex2i(
        southEast.x,
        southEast.y
    );

    glVertex2i(
        southWest.x,
        southWest.y
    );

    glEnd();

    glColor4ub(
        255,
        170,
        0,
        235
    );

    glLineWidth(
        static_cast<float>(
            std::max(
                2.0,
                2.0 * effectiveScale
            )
        )
    );

    glBegin(GL_LINE_LOOP);

    glVertex2i(
        northWest.x,
        northWest.y
    );

    glVertex2i(
        northEast.x,
        northEast.y
    );

    glVertex2i(
        southEast.x,
        southEast.y
    );

    glVertex2i(
        southWest.x,
        southWest.y
    );

    glEnd();

    const int markerRadius =
        static_cast<int>(
            std::lround(
                6.0 * effectiveScale
            )
        );

    const auto drawCross =
        [markerRadius](
            const wxPoint& point
        ) {
            glBegin(GL_LINES);

            glVertex2i(
                point.x - markerRadius,
                point.y
            );

            glVertex2i(
                point.x + markerRadius,
                point.y
            );

            glVertex2i(
                point.x,
                point.y - markerRadius
            );

            glVertex2i(
                point.x,
                point.y + markerRadius
            );

            glEnd();
        };

    glLineWidth(
        static_cast<float>(
            std::max(
                2.0,
                2.5 * effectiveScale
            )
        )
    );

    drawCross(firstCorner);
    drawCross(cursorCorner);

    glPopAttrib();
}

bool TaskAssistantPlugin::RenderGLOverlayMultiCanvas(wxGLContext* pcontext,
                                        PlugIn_ViewPort* vp,
                                        int canvasIndex,
                                        int priority)
{
        static unsigned int glOverlayCallCount = 0;
    ++glOverlayCallCount;

    if (glOverlayCallCount <= 10) {
        wxLogMessage(
            "task_assistant: RenderGLOverlayMultiCanvas called "
            "#%u canvas=%d priority=%d vp=%p context=%p",
            glOverlayCallCount,
            canvasIndex,
            priority,
            static_cast<void*>(vp),
            static_cast<void*>(pcontext)
        );
    }

    if (!vp) {
        return false;
    }

    if (glOverlayCallCount <= 10) {
        wxLogMessage(
            "task_assistant: GL viewport pix=%dx%d "
            "center=(%.6f, %.6f) scale_ppm=%.9f",
            vp->pix_width,
            vp->pix_height,
            vp->clat,
            vp->clon,
            vp->view_scale_ppm
        );
    }

    m_lastViewPort = *vp;
    m_hasViewPort = true;

    bool roseRenderedForTileCapture = false;

    const bool hasTaskCreatorPreview =
        m_taskCreatorFrame &&
        m_taskCreatorFrame->IsShown() &&
        (
            !m_taskCreatorFrame
                ->GetDefinition()
                .solution
                .positions
                .empty() ||
            !m_taskCreatorFrame
                ->GetDefinition()
                .pois
                .empty()
        );

    const bool hasTaskCreatorAreaSelection =
        m_taskCreatorMapPickMode ==
            TaskCreatorMapPickMode::
                TaskAreaSecondCorner &&
        m_taskCreatorAreaHasCursor;

    if (priority == 0 &&
    m_tileChartExportController.IsBusy()) {

    m_tileChartExportController
        .NotifyViewportRendered(
            *vp
        );

    if (m_tileChartExportController
            .IsWaitingForTileViewport()) {

        if (wxTheApp) {
            wxTheApp->CallAfter(
                []() {
                    RequestRefresh(
                        GetOCPNCanvasWindow()
                    );
                }
            );
        }
    }

    if (m_tileChartExportController
            .IsReadyToCapture()) {

        const bool taskCreatorOwnsDraftForExport =
            m_taskCreatorFrame &&
            (
                m_taskCreatorFrame->IsShown() ||
                m_taskCreatorMapPickMode !=
                    TaskCreatorMapPickMode::None
            );

        const auto& exportNavigation =
            taskCreatorOwnsDraftForExport
                ? m_taskCreatorFrame
                      ->GetDefinition()
                      .navigation
                : m_taskSession
                      .GetTaskDefinition()
                      .navigation;

        wxWindow* exportCanvas =
            GetOCPNCanvasWindow();

        double exportSx = 1.0;
        double exportSy = 1.0;

        if (exportCanvas) {
            const wxSize logicalSize =
                exportCanvas->GetClientSize();

            if (logicalSize.x > 0 &&
                logicalSize.y > 0) {

                exportSx =
                    static_cast<double>(
                        vp->pix_width
                    ) /
                    logicalSize.x;

                exportSy =
                    static_cast<double>(
                        vp->pix_height
                    ) /
                    logicalSize.y;
            }
        }

        const double exportMarkerScale =
            (exportSx + exportSy) / 2.0;

        glPushAttrib(
            GL_ENABLE_BIT |
            GL_COLOR_BUFFER_BIT |
            GL_LINE_BIT |
            GL_POINT_BIT |
            GL_CURRENT_BIT |
            GL_TEXTURE_BIT
        );

        glDisable(GL_TEXTURE_2D);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);

        glEnable(GL_BLEND);
        glBlendFunc(
            GL_SRC_ALPHA,
            GL_ONE_MINUS_SRC_ALPHA
        );

        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();

        glOrtho(
            0.0,
            static_cast<double>(vp->pix_width),
            static_cast<double>(vp->pix_height),
            0.0,
            -1.0,
            1.0
        );

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();

        task::MagneticVariationRoseRenderer::RenderGL(
            *vp,
            exportNavigation,
            exportMarkerScale
        );

        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
        glPopMatrix();

        glMatrixMode(GL_MODELVIEW);
        glPopAttrib();

        roseRenderedForTileCapture = true;

        wxImage framebuffer;
        wxString tileError;

        bool tileCaptured =
            m_chartCaptureService
                .CaptureCurrentFramebufferToImage(
                    vp->pix_width,
                    vp->pix_height,
                    &framebuffer,
                    &tileError
                );

        if (tileCaptured) {
            tileCaptured =
                m_tileChartExportController
                    .StoreCapturedTile(
                        framebuffer,
                        *vp,
                        &tileError
                    );
        }

        if (!tileCaptured) {
            const double restoreLatitude =
                m_tileChartExportController
                    .GetRestoreLatitude();

            const double restoreLongitude =
                m_tileChartExportController
                    .GetRestoreLongitude();

            const double restoreViewScalePpm =
                m_tileChartExportController
                    .GetRestoreViewScalePpm();

            m_tileChartExportController
                .Abort(tileError);

            if (wxTheApp) {
                wxTheApp->CallAfter(
                    [this,
                     restoreLatitude,
                     restoreLongitude,
                     restoreViewScalePpm,
                     tileError]() {

                        JumpToPosition(
                            restoreLatitude,
                            restoreLongitude,
                            restoreViewScalePpm
                        );

                        m_tileChartExportController
                            .Finish();

                        UpdateTaskPanel();

                        RequestRefresh(
                            GetOCPNCanvasWindow()
                        );

                        wxMessageBox(
                            wxString::Format(
                                _(
                                    "Detailed chart export "
                                    "failed:\n%s"
                                ),
                                tileError
                            ),
                            _("Detailed chart export"),
                            wxOK | wxICON_ERROR,
                            m_taskPanel
                        );
                    }
                );
            }
        } else if (
            m_tileChartExportController
                .HasMoveRequest()) {

            if (wxTheApp) {
                wxTheApp->CallAfter(
                    [this]() {
                        MoveToCurrentExportTile();
                    }
                );
            }
        } else if (
            m_tileChartExportController
                .IsReadyToCompose()) {

            const wxString outputPath =
                m_tileChartExportController
                    .GetOutputPath();

            const double restoreLatitude =
                m_tileChartExportController
                    .GetRestoreLatitude();

            const double restoreLongitude =
                m_tileChartExportController
                    .GetRestoreLongitude();

            const double restoreViewScalePpm =
                m_tileChartExportController
                    .GetRestoreViewScalePpm();

            if (wxTheApp) {
                wxTheApp->CallAfter(
                    [this,
                     outputPath,
                     restoreLatitude,
                     restoreLongitude,
                     restoreViewScalePpm]() {

                wxString composeError;
                wxImage pageImage;

                task::ChartPageOptions pageOptions;

                pageOptions.pageWidthMm = 420.0;
                pageOptions.pageHeightMm = 297.0;
                const wxImage& exportMosaic =
                    m_tileChartExportController.GetMosaic();

                const double availableWidthMm =
                    pageOptions.pageWidthMm -
                    pageOptions.leftMarginMm -
                    pageOptions.rightMarginMm;

                const double availableHeightMm =
                    pageOptions.pageHeightMm -
                    pageOptions.topMarginMm -
                    pageOptions.bottomMarginMm;

                const double widthDpi =
                    static_cast<double>(
                        exportMosaic.GetWidth()
                    ) *
                    25.4 /
                    availableWidthMm;

                const double heightDpi =
                    static_cast<double>(
                        exportMosaic.GetHeight()
                    ) *
                    25.4 /
                    availableHeightMm;

                const double requiredDpi =
                    widthDpi > heightDpi
                        ? widthDpi
                        : heightDpi;

                const int calculatedDpi =
                    static_cast<int>(
                        std::ceil(
                            requiredDpi
                        )
                    );

                pageOptions.dpi =
                    calculatedDpi > 0
                        ? calculatedDpi
                        : 1;

                const double latitudeSpanMinutes =
                    (
                        m_tileChartExportController.GetNorthLatDeg() -
                        m_tileChartExportController.GetSouthLatDeg()
                    ) * 60.0;

                const double longitudeSpanMinutes =
                    (
                        m_tileChartExportController.GetEastLonDeg() -
                        m_tileChartExportController.GetWestLonDeg()
                    ) * 60.0;

                const double largestSpanMinutes =
                    latitudeSpanMinutes > longitudeSpanMinutes
                        ? latitudeSpanMinutes
                        : longitudeSpanMinutes;

                if (largestSpanMinutes <= 30.0) {
                    pageOptions.majorGridMinutes = 2;
                } else if (largestSpanMinutes <= 120.0) {
                    pageOptions.majorGridMinutes = 5;
                } else {
                    pageOptions.majorGridMinutes = 10;
                }

                pageOptions.minorTickMinutes = 1;
                pageOptions.drawMajorGridLines =
                    m_drawExportGrid;
                pageOptions.drawMinorTicks = true;
                pageOptions.drawScaleBar = true;
                const wxString taskTitle =
                    m_taskSession
                        .GetTaskDefinition()
                        .meta
                        .title;

                pageOptions.title =
                    taskTitle.IsEmpty()
                        ? _("Navigation task")
                        : taskTitle;

                bool saved =
                    task::ChartLayoutRenderer::RenderPage(
                        m_tileChartExportController.GetMosaic(),
                        m_tileChartExportController.GetSouthLatDeg(),
                        m_tileChartExportController.GetNorthLatDeg(),
                        m_tileChartExportController.GetWestLonDeg(),
                        m_tileChartExportController.GetEastLonDeg(),
                        pageOptions,
                        &pageImage,
                        &composeError
                    );

                if (saved) {
                    saved =
                        task::PdfExportService
                            ::WriteSinglePageImagePdf(
                                pageImage,
                                outputPath,
                                pageOptions.pageWidthMm,
                                pageOptions.pageHeightMm,
                                &composeError
                            );
                }

                m_tileChartExportController
                    .MarkCompositionCompleted();

                        JumpToPosition(
                            restoreLatitude,
                            restoreLongitude,
                            restoreViewScalePpm
                        );

                        m_tileChartExportController
                            .Finish();

                        UpdateTaskPanel();

                        RequestRefresh(
                            GetOCPNCanvasWindow()
                        );

                      if (saved) {
                          wxMessageBox(
                              wxString::Format(
                                  _(
                                      "Task chart PDF saved:\n%s"
                                  ),
                                  outputPath
                              ),
                              _("PDF chart export"),
                              wxOK | wxICON_INFORMATION,
                              m_taskPanel
                          );
                      } else {
                          wxMessageBox(
                              wxString::Format(
                                  _(
                                      "Could not save the task chart PDF:\n%s"
                                  ),
                                  composeError
                              ),
                              _("PDF chart export"),
                              wxOK | wxICON_ERROR,
                              m_taskPanel
                          );
                      }
                    }
                );
            }
        }
    }
}

    if (priority == 0 &&
        !m_tileChartExportController.IsBusy() &&
        m_taskBoundsCaptureController.IsBusy()) {

        m_taskBoundsCaptureController
            .NotifyViewportRendered(
                *vp
            );

        if (!m_taskBoundsCaptureController
                .IsReadyToCapture() &&
            !m_taskBoundsCaptureController
                .HasRestoreRequest()) {

            if (wxTheApp) {
                wxTheApp->CallAfter(
                    []() {
                        RequestRefresh(
                            GetOCPNCanvasWindow()
                        );
                    }
                );
            }
        }

        if (m_taskBoundsCaptureController
                .IsReadyToCapture() &&
            !m_chartCaptureService
                .HasPendingCapture()) {

            m_chartCaptureService.RequestCapture(
                m_taskBoundsCaptureController
                    .GetOutputPath()
            );
        }
    }

if (priority == 0 &&
    !m_tileChartExportController.IsBusy() &&
    m_chartCaptureService.HasPendingCapture()) {

    const bool isTaskBoundsCapture =
        m_taskBoundsCaptureController
            .IsReadyToCapture();

    const wxString outputPath =
        m_chartCaptureService.GetOutputPath();

    wxString captureError;

    const bool captureSucceeded =
        m_chartCaptureService
            .CaptureCurrentFramebuffer(
                vp->pix_width,
                vp->pix_height,
                &captureError
            );

    double restoreLatitude = 0.0;
    double restoreLongitude = 0.0;
    double restoreViewScalePpm = 0.0;

    if (isTaskBoundsCapture) {
        restoreLatitude =
            m_taskBoundsCaptureController
                .GetRestoreLatitude();

        restoreLongitude =
            m_taskBoundsCaptureController
                .GetRestoreLongitude();

        restoreViewScalePpm =
            m_taskBoundsCaptureController
                .GetRestoreViewScalePpm();

        m_taskBoundsCaptureController
            .MarkCaptureCompleted();
    }

    if (wxTheApp) {
        wxTheApp->CallAfter(
            [this,
             captureSucceeded,
             captureError,
             outputPath,
             isTaskBoundsCapture,
             restoreLatitude,
             restoreLongitude,
             restoreViewScalePpm]() {

                if (isTaskBoundsCapture) {
                  JumpToPosition(
                      restoreLatitude,
                      restoreLongitude,
                      restoreViewScalePpm
                  );

                    m_taskBoundsCaptureController
                        .Finish();

                    RequestRefresh(
                        GetOCPNCanvasWindow()
                    );
                }

                if (captureSucceeded) {
                    wxMessageBox(
                        wxString::Format(
                            _(
                                "Chart image saved:\n%s"
                            ),
                            outputPath
                        ),
                        _("Chart export"),
                        wxOK |
                            wxICON_INFORMATION,
                        m_taskPanel
                    );
                } else {
                    wxMessageBox(
                        wxString::Format(
                            _(
                                "Chart capture failed:\n%s"
                            ),
                            captureError
                        ),
                        _("Chart export"),
                        wxOK |
                            wxICON_ERROR,
                        m_taskPanel
                    );
                }
            }
        );
    }
}

    const bool taskCreatorOwnsDraft =
        m_taskCreatorFrame &&
        (
            m_taskCreatorFrame->IsShown() ||
            m_taskCreatorMapPickMode !=
                TaskCreatorMapPickMode::None
        );

    const task::GeoBounds& taskBounds =
        taskCreatorOwnsDraft
            ? m_taskCreatorFrame
                  ->GetDefinition()
                  .chartBounds
            : m_taskSession.GetChartBounds();

    const bool hasTaskArea =
        taskBounds.isValid;

    const bool hasAcceptedRoute =
        !m_taskSession.GetAcceptedLegs().empty();

    const bool hasAcceptedBearings =
        !m_taskSession
            .GetAcceptedBearingObservations()
            .empty();

    const bool hasPois =
        !m_taskSession
            .GetTaskDefinition()
            .pois
            .empty();

    const bool showReferenceSolution =
        m_showReferenceSolution &&
        m_taskSession.IsTaskCompleted() &&
        m_taskSession.GetProgressionPolicy() ==
            task::StepProgressionPolicy::RequireResult &&
        (
            !m_taskSession
                .GetTaskDefinition()
                .solution
                .positions
                .empty() ||
            !m_taskSession
                .GetTaskDefinition()
                .solution
                .legs
                .empty()
        );

    const bool hasToolRenderings =
        showReferenceSolution ||
        hasAcceptedRoute ||
        hasAcceptedBearings ||
        hasPois ||
        m_observedTool.HasMarkers() ||
        m_courseLineTool.HasLine() ||
        m_courseLineTool.IsInteractivePlotting() ||
        m_bearingLineTool.HasLine() ||
        m_bearingLineTool.IsInteractivePlotting() ||
        m_plottingTriangleTool.IsVisible() ||
        m_plottingTriangleToolSecondary.IsVisible() ||
        m_nauticalDividerTool.IsVisible();

    if (
        !hasTaskArea &&
        !hasToolRenderings &&
        !hasTaskCreatorPreview &&
        !hasTaskCreatorAreaSelection
    ) {

        static bool loggedNoRenderableContent = false;

        if (!loggedNoRenderableContent) {
            wxLogMessage(
                "task_assistant: GL overlay callback works, "
                "but there is currently no renderable content"
            );

            loggedNoRenderableContent = true;
        }

        return false;
    }

    static bool loggedFirstActualRender = false;

    if (!loggedFirstActualRender) {
        wxLogMessage(
            "task_assistant: GL overlay is drawing content: "
            "taskArea=%d acceptedRoute=%d acceptedBearings=%d "
            "pois=%d creatorPreview=%d toolRenderings=%d",
            static_cast<int>(hasTaskArea),
            static_cast<int>(hasAcceptedRoute),
            static_cast<int>(hasAcceptedBearings),
            static_cast<int>(hasPois),
            static_cast<int>(hasTaskCreatorPreview),
            static_cast<int>(hasToolRenderings)
        );

        loggedFirstActualRender = true;
    }

    wxWindow* canvas = GetOCPNCanvasWindow();

    double sx = 1.0;
    double sy = 1.0;

    if (canvas) {
        wxSize logicalSize = canvas->GetClientSize();

        if (logicalSize.x > 0 && logicalSize.y > 0) {
            sx = static_cast<double>(vp->pix_width) / logicalSize.x;
            sy = static_cast<double>(vp->pix_height) / logicalSize.y;
        }
    }

    const double markerScale = (sx + sy) / 2.0;

    glPushAttrib(GL_ENABLE_BIT |
              GL_COLOR_BUFFER_BIT |
              GL_LINE_BIT |
              GL_POINT_BIT |
              GL_CURRENT_BIT |
              GL_TEXTURE_BIT);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    glOrtho(0.0,
            static_cast<double>(vp->pix_width),
            static_cast<double>(vp->pix_height),
            0.0,
            -1.0,
            1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    if (hasTaskArea) {
        task::TaskAreaRenderer::RenderGL(
            *vp,
            taskBounds,
            markerScale
        );
    }

    const auto& navigation =
        taskCreatorOwnsDraft
            ? m_taskCreatorFrame
                  ->GetDefinition()
                  .navigation
            : m_taskSession
                  .GetTaskDefinition()
                  .navigation;

    if (!roseRenderedForTileCapture) {
        task::MagneticVariationRoseRenderer::RenderGL(
            *vp,
            navigation,
            markerScale
        );
    }

    task::AcceptedRouteRenderer::RenderGL(
        *vp,
        m_taskSession.GetAcceptedPositions(),
        m_taskSession.GetAcceptedLegs(),
        markerScale
    );

    if (showReferenceSolution) {
        task::ReferenceSolutionRenderer::RenderGL(
            *vp,
            m_taskSession.GetTaskDefinition(),
            markerScale
        );
    }

    task::AcceptedBearingRenderer::RenderGL(
        *vp,
        m_taskSession
            .GetAcceptedBearingObservations(),
        markerScale,
        m_teacherMode
    );

    task::PoiRenderer::RenderGL(
        *vp,
        m_taskSession
            .GetTaskDefinition()
            .pois,
        m_highlightedPoiId,
        markerScale,
        m_teacherMode
    );

    if (hasTaskCreatorPreview) {
        taskcreator::TaskCreatorPreviewRenderer::
            RenderGL(
                *vp,
                m_taskCreatorFrame->GetDefinition(),
                m_taskCreatorFrame
                    ->GetSelectedReferencePositionId(),
                m_taskCreatorFrame
                    ->GetSelectedReferenceLegId(),
                m_taskCreatorFrame
                    ->GetSelectedPoiId(),
                markerScale
            );
    }
    RenderTaskCreatorAreaSelectionGL(
        *vp,
        markerScale
    );

    m_observedTool.RenderGL(*vp, markerScale);
    m_courseLineTool.RenderGL(*vp, markerScale);

    m_bearingLineTool.RenderGL(
        *vp,
        markerScale
    );

    m_plottingTriangleTool.RenderGL(
        *vp,
        markerScale
    );

    m_plottingTriangleToolSecondary.RenderGL(
        *vp,
        markerScale
    );

    RenderPlottingTriangleSnapCandidateGL(
        markerScale
    );

    m_nauticalDividerTool.RenderGL(
        *vp,
        markerScale
    );

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glPopAttrib();

    return true;
}

void TaskAssistantPlugin::BindKeyboardHook()
{
    if (m_keyboardHookBound) {
        return;
    }

    wxWindow* target = nullptr;

    if (wxTheApp) {
        target = wxTheApp->GetTopWindow();
    }

    if (!target) {
        target = GetOCPNCanvasWindow();
    }

    if (!target) {
        wxLogWarning(
            "BindKeyboardHook: no target window"
        );
        return;
    }

    target->Bind(
        wxEVT_CHAR_HOOK,
        &TaskAssistantPlugin::OnCanvasCharHook,
        this
    );

    m_keyboardHookWindow = target;
    m_keyboardHookBound = true;

    wxLogMessage(
        "Keyboard hook bound to top-level window"
    );
}

void TaskAssistantPlugin::UnbindKeyboardHook()
{
    if (!m_keyboardHookBound || !m_keyboardHookWindow) {
        return;
    }

    m_keyboardHookWindow->Unbind(wxEVT_CHAR_HOOK, &TaskAssistantPlugin::OnCanvasCharHook, this);

    m_keyboardHookWindow = nullptr;
    m_keyboardHookBound = false;
}

void TaskAssistantPlugin::OnCanvasCharHook(wxKeyEvent& event)
{
    if (HandleKeyboardKey(event.GetKeyCode())) {
        return;
    }

    event.Skip();
}

bool TaskAssistantPlugin::HandleEscapeKey()
{
    if (m_nauticalDividerTool.IsDragging()) {
        m_nauticalDividerTool.EndDrag();
        m_toolMouseSequenceActive = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (m_plottingTriangleToolSecondary.IsDragging()) {
        m_plottingTriangleToolSecondary.EndDrag();
        m_toolMouseSequenceActive = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (m_plottingTriangleTool.IsDragging()) {
        m_plottingTriangleTool.EndDrag();
        m_toolMouseSequenceActive = false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (m_activeTool != ActiveTool::None) {
        SetActiveTool(
            ActiveTool::None
        );

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    return false;
}

bool TaskAssistantPlugin::HandleKeyboardKey(int keyCode)
{
    if (keyCode == WXK_ESCAPE ||
        keyCode == 27) {

        return HandleEscapeKey();
    }

    if ((keyCode == WXK_DELETE ||
         keyCode == WXK_BACK) &&
        m_activeTool == ActiveTool::None &&
        m_nauticalDividerTool.IsActive()) {

        const bool handled =
            m_nauticalDividerTool.OnKeyPress(
                keyCode
            );

        if (handled) {
            RequestRefresh(
                GetOCPNCanvasWindow()
            );

            return true;
        }
    }

    if (keyCode == WXK_F8) {
        if (m_activeTool ==
            ActiveTool::BearingLine) {

            SetActiveTool(
                ActiveTool::None
            );
        } else {
            SetActiveTool(
                ActiveTool::BearingLine
            );

        const task::TaskPoi* expectedPoi =
            m_taskSession
                .GetCurrentStepExpectedPoi();

        if (!expectedPoi) {
            wxLogWarning(
                "Bearing Line step has no valid expected POI"
            );

            SetActiveTool(
                ActiveTool::None
            );

            UpdateTaskPanel();
            return true;
        }

        m_bearingLineTool.SetLockedOrigin(
            expectedPoi->point,
            wxString::FromUTF8(
                expectedPoi->name.c_str()
            )
        );

        m_bearingLineTool.SetBearingDirection(
            task::BearingDirection::ToObject
        );

        if (!m_bearingLineTool
                .StartInteractivePlotting()) {

            wxLogWarning(
                "Could not start Bearing Line plotting"
            );

            SetActiveTool(
                ActiveTool::None
            );
        }
        }

        UpdateTaskPanel();

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return true;
    }

    if (keyCode == WXK_F9) {
        RequestCurrentChartCapture();
        return true;
    }

    if (m_activeTool == ActiveTool::None) {
        return false;
    }

    if (keyCode == WXK_DELETE || keyCode == WXK_BACK) {
        bool handled = false;

        switch (m_activeTool) {
            case ActiveTool::ObservedPosition:
                handled = m_observedTool.OnKeyPress(keyCode);
                break;

            case ActiveTool::CourseLine:
                handled = m_courseLineTool.OnKeyPress(keyCode);
                break;

            case ActiveTool::BearingLine:
                handled =
                    m_bearingLineTool.OnKeyPress(
                        keyCode
                    );
                break;

            case ActiveTool::None:
            default:
                break;
        }

        if (handled) {
            SyncUserSolutionFromActiveTool();
            UpdateTaskPanel();
            RequestRefresh(GetOCPNCanvasWindow());
            return true;
        }
    }

    return false;
}

void TaskAssistantPlugin::CreateTaskPanel()
{
    if (m_taskPanel) {
        return;
    }

    wxWindow* parent = nullptr;

    if (wxTheApp) {
        parent = wxTheApp->GetTopWindow();
    }

    task::TaskPanel::Callbacks callbacks;

    callbacks.onObservedPosition = [this]() {
        if (!m_taskSession.HasCurrentStep()) {
            UpdateTaskPanel();
            return;
        }

        const bool positionToolAllowed =
            m_taskSession.IsToolAllowed(
                task::ToolHint::PositionMarkerTool
            ) ||
            m_taskSession.IsToolAllowed(
                task::ToolHint::BearingFixTool
            );

        if (!positionToolAllowed) {
            return;
        }

        const task::TaskStep& currentStep =
            m_taskSession.GetCurrentStep();

        if (currentStep.type ==
            task::TaskStepType::BearingFix) {

            const task::BearingIntersectionResult
                intersection =
                    m_taskSession
                        .GetCurrentBearingFixIntersection();

            if (!intersection.isValid) {
                const task::ValidationResult
                    validation =
                        m_taskSession
                            .ValidateCurrentStep();

                wxMessageBox(
                    validation.message,
                    _("Bearing fix unavailable"),
                    wxOK | wxICON_WARNING,
                    m_taskPanel
                );

                UpdateTaskPanel();
                return;
            }
        }

        SetActiveTool(
            ActiveTool::ObservedPosition
        );

        UpdateTaskPanel();
    };

  callbacks.onCourseLine = [this]() {
      if (!m_taskSession.HasCurrentStep()) {

          UpdateTaskPanel();
          return;
      }

      if (!m_taskSession.IsToolAllowed(
              task::ToolHint::CourseLineTool
          )) {
          return;
      }

      const task::Position* lockedStart =
          m_taskSession.GetCurrentStepLockedStartPosition();

      if (!lockedStart || !lockedStart->isValid) {
          wxLogWarning(
              "Course Line requires accepted start position"
          );

          UpdateTaskPanel();
          return;
      }

      const task::TaskStep& currentStep =
          m_taskSession.GetCurrentStep();

      double boundValue = 0.0;

      if (
          currentStep.hasCourseValueReference &&
          !m_taskSession
               .GetCurrentStepBoundCourseDeg(
                   boundValue
               )
      ) {
          wxMessageBox(
              _(
                  "The required accepted course "
                  "result is not available.\n"
                  "Complete the referenced "
                  "calculation step first."
              ),
              _("Course Line unavailable"),
              wxOK | wxICON_WARNING,
              m_taskPanel
          );

          UpdateTaskPanel();
          return;
      }

      if (
          currentStep
              .hasDistanceValueReference &&
          !m_taskSession
               .GetCurrentStepBoundDistanceNm(
                   boundValue
               )
      ) {
          wxMessageBox(
              _(
                  "The required accepted distance "
                  "result is not available.\n"
                  "Complete the referenced "
                  "calculation step first."
              ),
              _("Course Line unavailable"),
              wxOK | wxICON_WARNING,
              m_taskPanel
          );

          UpdateTaskPanel();
          return;
      }

      SetActiveTool(ActiveTool::CourseLine);

      m_courseLineTool.SetLockedStartPosition(
          lockedStart->point,
          lockedStart->label
      );

      if (!m_courseLineTool.StartInteractivePlotting()) {
          wxLogWarning(
              "Could not start interactive course plotting"
          );

          SetActiveTool(ActiveTool::None);
          UpdateTaskPanel();
          RequestRefresh(GetOCPNCanvasWindow());
          return;
      }

      m_taskSession.ClearCourseLineLeg();
      m_toolMouseSequenceActive = false;

      UpdateTaskPanel();
      RequestRefresh(GetOCPNCanvasWindow());
  };

  callbacks.onBearingLine = [this]() {
        if (!m_taskSession.HasCurrentStep()) {
            UpdateTaskPanel();
            return;
        }

        if (!m_taskSession.IsToolAllowed(
                task::ToolHint::BearingLineTool
            )) {

            return;
        }

        const task::TaskPoi* expectedPoi =
            m_taskSession
                .GetCurrentStepExpectedPoi();

        if (!expectedPoi) {
            wxLogWarning(
                "Bearing Line step has no valid expected POI"
            );

            UpdateTaskPanel();
            return;
        }

        m_bearingLineTool.ClearLine();
        m_bearingLineTool.ClearLockedOrigin();

        m_taskSession
            .ClearBearingObservation();

        SetActiveTool(
            ActiveTool::BearingLine
        );

        m_bearingLineTool.SetLockedOrigin(
            expectedPoi->point,
            wxString::FromUTF8(
                expectedPoi->name.c_str()
            )
        );

        m_bearingLineTool.SetBearingDirection(
            task::BearingDirection::ToObject
        );

        if (!m_bearingLineTool
                .StartInteractivePlotting()) {

            wxLogWarning(
                "Could not start Bearing Line plotting"
            );

            SetActiveTool(
                ActiveTool::None
            );

            UpdateTaskPanel();
            return;
        }

        UpdateTaskPanel();

        RequestRefresh(
            GetOCPNCanvasWindow()
        );
    };

    callbacks.onClearObserved = [this]() {
        m_observedTool.ClearMarkers();
        m_taskSession.ClearObservedPosition();

        UpdateTaskPanel();
        RequestRefresh(GetOCPNCanvasWindow());
    };

    callbacks.onClearCourseLine = [this]() {
        m_courseLineTool.ClearLine();
        m_courseLineTool.ClearLockedStartPosition();

        m_taskSession.ClearCourseLineLeg();

        UpdateTaskPanel();
        RequestRefresh(GetOCPNCanvasWindow());
    };

    callbacks.onStopPrimaryTool = [this]() {
        if (m_activeTool == ActiveTool::None) {
            return;
        }

        SetActiveTool(
            ActiveTool::None
        );

        RequestRefresh(
            GetOCPNCanvasWindow()
        );
    };

    callbacks.onNextStep = [this]() {
        GoToNextStep();
    };

    callbacks.onCenterTaskArea = [this]() {
        CenterOnTaskArea();
    };

    callbacks.onLoadJsonTask = [this]() {
        LoadJsonTaskFromFile();
    };

    callbacks.onCreateNewTask =
      [this]() {
          ShowNewTaskCreator();
      };

    callbacks.onLoadDemoTask = [this]() {
        try {
            const auto definition = task::DemoTaskFactory::CreateDemoTask();
            task::StepProgressionPolicy policy;
            if (!ChooseSolvingModeForTask(definition, policy)) {
                return;
            }
            m_taskSession.SetProgressionPolicy(policy);
            LoadTaskDefinition(definition);
        } catch (const std::exception& error) {
            wxMessageBox(wxString::FromUTF8(error.what()),
                         _("Could not load demo task"),
                         wxOK | wxICON_ERROR, m_taskPanel);
        }
    };

    callbacks.onShowStepHistory = [this]() {
        if (!m_teacherMode) {
            return;
        }

        ShowStepHistoryFrame();
    };

    callbacks.onShowNotes =
      [this]() {
          ShowTaskNotesFrame();
      };

    callbacks.onUndoLastStep = [this]() {
        UndoLastAcceptedStep();
    };

    callbacks.onTeacherModeChanged = [this](bool enabled) {
        m_teacherMode = enabled;

        m_courseLineTool.SetMeasurementLabelsVisible(
            m_teacherMode
        );

        m_nauticalDividerTool.SetMeasurementLabelVisible(
            m_teacherMode
        );

        m_plottingTriangleTool.SetShowExactAngle(
            m_teacherMode
        );

        m_bearingLineTool.SetShowExactBearing(
            m_teacherMode
        );

        wxLogMessage(
            "Teacher/debug mode: %d",
            m_teacherMode ? 1 : 0
        );

        if (!m_teacherMode &&
            m_stepHistoryFrame) {

            m_stepHistoryFrame->Hide();
        }

        UpdateTaskPanel();
        RequestRefresh(
            GetOCPNCanvasWindow()
        );
    };

    callbacks.onShowFullTask = [this]() {
        ShowTaskDescriptionFrame();
    };

    callbacks.onShowNavigationData = [this]() {
        ShowTaskDataFrame();
    };

    callbacks.onShowTaskObjects = [this]() {
        ShowTaskObjectsFrame();
    };

    callbacks.onCalculationForm = [this]() {
        const task::TaskStep& step =
            m_taskSession.GetCurrentStep();

        const bool independentPractice =
            m_taskSession.GetProgressionPolicy() ==
                task::StepProgressionPolicy::RequireResult;

        task::CalculationFormDialog dialog(
            m_taskPanel,
            step
        );

        const task::UserSolution&
            currentSolution =
                m_taskSession
                    .GetUserSolution();

        if (
            currentSolution
                .hasCalculationAnswers
        ) {
            dialog.SetAnswers(
                currentSolution
                    .calculationAnswers
            );
        }

        while (true) {
            const int result =
                dialog.ShowModal();

            const std::vector<
                task::CalculationAnswer
            > answers =
                dialog.GetAnswers();

            m_taskSession
                .SetCalculationAnswers(
                    answers
                );

            if (result != wxID_OK) {
                UpdateTaskPanel();
                return;
            }

            const task::ValidationResult
                validation =
                    m_taskSession
                        .ValidateCurrentStep();

            if (
                validation.hasResult &&
                (
                    validation.isCorrect ||
                    independentPractice
                )
            ) {
                UpdateTaskPanel();
                return;
            }

            if (!validation.hasResult) {
                dialog.SetErrorMessage(
                    _(
                        "Complete all required values "
                        "before saving the result."
                    )
                );
            } else if (m_teacherMode) {
                dialog.SetErrorMessage(
                    validation.message
                );
            } else {
                dialog.SetErrorMessage(
                    _(
                        "Some answers are incorrect. "
                        "Check the values and try again."
                    )
                );
            }

            UpdateTaskPanel();
        }
    };

    callbacks.onTogglePlottingTriangle =
      [this]() {
          TogglePlottingTriangle();
      };

    callbacks.onToggleNauticalDivider =
      [this]() {
          ToggleNauticalDivider();
      };

    callbacks.onResetToolPositions =
      [this]() {
          m_plottingTriangleTool.Reset();
          m_plottingTriangleToolSecondary.Reset();
          m_nauticalDividerTool.Reset();

          m_plottingTrianglesAttached = false;

          m_toolMouseSequenceActive = false;

          UpdateTaskPanel();

          RequestRefresh(
              GetOCPNCanvasWindow()
          );
      };

    callbacks.onExportTaskChartPdf =
      [this]() {
          if (m_tileChartExportController.IsBusy()) {
              CancelTiledTaskChartCapture();
          } else {
              RequestTiledTaskChartCapture();
          }
      };

    m_taskPanel = new task::TaskPanel(parent, callbacks);

    m_taskPanel->Bind(
        wxEVT_CLOSE_WINDOW,
        &TaskAssistantPlugin::OnTaskPanelClose,
        this
    );

    m_taskPanel->Show(true);

    UpdateTaskPanel();
}

void TaskAssistantPlugin::DestroyTaskPanel()
{
    if (!m_taskPanel) {
        return;
    }

    m_taskPanel->Unbind(
        wxEVT_CLOSE_WINDOW,
        &TaskAssistantPlugin::OnTaskPanelClose,
        this
    );

    m_taskPanel->Destroy();
    m_taskPanel = nullptr;
}

void TaskAssistantPlugin::UpdateTaskPanel()
{
    if (!m_taskPanel) {
        return;
    }

    m_taskPanel->SetActiveToolText(GetActiveToolName());
    m_taskPanel->SetPlottingTriangleChecked(
        m_plottingTriangleTool.IsVisible() ||
        m_plottingTriangleToolSecondary.IsVisible()
    );
    m_taskPanel->SetNauticalDividerChecked(
        m_nauticalDividerTool.IsVisible()
    );
    const bool independentPractice =
        m_taskSession.GetProgressionPolicy() ==
            task::StepProgressionPolicy::RequireResult;

    m_taskPanel->SetIndependentPractice(
        independentPractice
    );

    m_taskPanel->SetTeacherModeChecked(m_teacherMode);
    m_taskPanel->SetStepHistoryEnabled(m_teacherMode);

    const task::TaskStep& currentStep =
        m_taskSession.GetCurrentStep();

    const bool hasTask =
        m_taskSession.HasCurrentStep();

    const unsigned long totalStepCount =
        static_cast<unsigned long>(m_taskSession.GetStepCount());

    const bool calculationAllowed =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::CalculationFormTool
        );

    const bool positionMarkerEnabled =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::PositionMarkerTool
        );

    const bool bearingFixEnabled =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::BearingFixTool
        ) &&
        m_taskSession
            .GetCurrentBearingFixIntersection()
            .isValid;

    const bool observedEnabled =
        positionMarkerEnabled ||
        bearingFixEnabled;

    const bool courseEnabled =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(task::ToolHint::CourseLineTool);

    const bool bearingEnabled =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::BearingLineTool
        ) &&
        m_taskSession
            .GetCurrentStepExpectedPoi() !=
                nullptr;

    m_taskPanel->SetToolButtonsEnabled(
        observedEnabled,
        courseEnabled,
        bearingEnabled,
        calculationAllowed
    );

    task::StepPrimaryAction primaryStepAction =
        task::StepPrimaryAction::None;

    bool primaryStepActionEnabled =
        false;

    bool primaryStepActionActive =
        false;

    if (
        hasTask &&
        !m_taskSession.IsTaskCompleted()
    ) {
        switch (currentStep.toolHint) {

            case task::ToolHint::PositionMarkerTool:
                primaryStepAction =
                    task::StepPrimaryAction::
                        PositionMarker;

                primaryStepActionEnabled =
                    positionMarkerEnabled;

                primaryStepActionActive =
                    m_activeTool ==
                    ActiveTool::ObservedPosition;

                break;

            case task::ToolHint::CourseLineTool:
                primaryStepAction =
                    task::StepPrimaryAction::
                        CourseLine;

                primaryStepActionEnabled =
                    courseEnabled;

                primaryStepActionActive =
                    m_activeTool ==
                    ActiveTool::CourseLine;

                break;

            case task::ToolHint::BearingLineTool:
                primaryStepAction =
                    task::StepPrimaryAction::
                        BearingLine;

                primaryStepActionEnabled =
                    bearingEnabled;

                primaryStepActionActive =
                    m_activeTool ==
                    ActiveTool::BearingLine;

                break;

            case task::ToolHint::BearingFixTool:
                primaryStepAction =
                    task::StepPrimaryAction::
                        BearingFix;

                primaryStepActionEnabled =
                    bearingFixEnabled;

                primaryStepActionActive =
                    m_activeTool ==
                    ActiveTool::ObservedPosition;

                break;

            case task::ToolHint::CalculationFormTool:
                primaryStepAction =
                    task::StepPrimaryAction::
                        CalculationForm;

                primaryStepActionEnabled =
                    calculationAllowed;

                break;

            default:
                break;
        }
    }

    m_taskPanel->SetPrimaryStepAction(
        primaryStepAction,
        primaryStepActionEnabled,
        primaryStepActionActive
    );

    const bool observedVisible =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        (
            m_taskSession.IsToolAllowed(
                task::ToolHint::PositionMarkerTool
            ) ||
            m_taskSession.IsToolAllowed(
                task::ToolHint::BearingFixTool
            )
        );

    const bool courseVisible =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::CourseLineTool
        );

    const bool bearingVisible =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::BearingLineTool
        );

    const bool calculationVisible =
        hasTask &&
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.IsToolAllowed(
            task::ToolHint::CalculationFormTool
        );

    m_taskPanel->SetToolButtonsVisible(
        observedVisible,
        courseVisible,
        bearingVisible,
        calculationVisible
    );

    const bool observedResultVisible =
        hasTask &&
        (
            currentStep.toolHint ==
                task::ToolHint::PositionMarkerTool ||
            currentStep.toolHint ==
                task::ToolHint::BearingFixTool
        );

    const bool courseResultVisible =
        hasTask &&
        currentStep.toolHint ==
            task::ToolHint::CourseLineTool;

    m_taskPanel->SetResultControlsVisible(
        observedResultVisible,
        courseResultVisible
    );

    if (m_taskSession.IsTaskCompleted()) {
        m_taskPanel->SetResultControlsVisible(
            false,
            false
        );
    }

    if (hasTask && totalStepCount > 0) {
        const unsigned long currentStepNumber =
            static_cast<unsigned long>(
                m_taskSession.GetCurrentStepIndex() + 1
            );

        m_taskPanel->SetCurrentStepProgressText(
            wxString::Format(
                wxString::FromUTF8("Step %lu of %lu"),
                currentStepNumber,
                totalStepCount
            )
        );
    } else {
        m_taskPanel->SetCurrentStepProgressText(
            wxString::FromUTF8("Step - of -")
        );
    }

    const task::Position* lockedStart =
        m_taskSession.GetCurrentStepLockedStartPosition();

    const task::UserSolution& userSolution =
        m_taskSession.GetUserSolution();

    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    const bool hasTaskArea =
        bounds.isValid;

    const bool hasValidExportBounds =
        bounds.isValid &&
        bounds.southLatDeg <
            bounds.northLatDeg &&
        bounds.westLonDeg <
            bounds.eastLonDeg;

    const bool exportBusy =
        m_tileChartExportController.IsBusy();

    const int currentTile =
        exportBusy
            ? m_tileChartExportController
                  .GetCurrentTileNumber()
            : 0;

    const int totalTiles =
        exportBusy
            ? m_tileChartExportController
                  .GetTotalTileCount()
            : 0;

    const task::TaskDefinition&
        loadedDefinition =
            m_taskSession
                .GetTaskDefinition();

    const bool hasLoadedTask =
        loadedDefinition.isValid;

    m_taskPanel->SetTaskLoaded(
        hasLoadedTask
    );

    const bool hasNavigationData =
        hasLoadedTask &&
        (
            !loadedDefinition
                 .navigation
                 .magneticVariationList
                 .empty() ||
            loadedDefinition
                .navigation
                .HasCompassDeviationTable() ||
            loadedDefinition
                .navigation
                .leeway
                .HasData()
        );

    const bool hasNavigationObjects =
        hasLoadedTask &&
        !loadedDefinition
             .pois
             .empty();

    m_taskPanel->SetTaskTitleText(
        hasLoadedTask &&
        !loadedDefinition
             .meta
             .title
             .IsEmpty()
            ? loadedDefinition
                  .meta
                  .title
            : _("No task loaded")
    );

    m_taskPanel
        ->SetFullTaskButtonEnabled(
            hasLoadedTask
        );

    m_taskPanel
        ->SetNavigationDataButtonEnabled(
            hasNavigationData
        );

    m_taskPanel
        ->SetObjectsButtonEnabled(
            hasNavigationObjects
        );

    UpdateTaskDescriptionFrame();
    UpdateTaskDataFrame();

    m_taskPanel->SetCenterTaskAreaEnabled(hasTaskArea);
    m_taskPanel->SetPdfExportState(
        hasValidExportBounds,
        exportBusy,
        currentTile,
        totalTiles
    );

    if (lockedStart && lockedStart->isValid) {
        wxString startLabel =
            wxString::FromUTF8(
                lockedStart->label.c_str()
            );

        const int lineBreakIndex =
            startLabel.Find('\n');

        if (lineBreakIndex != wxNOT_FOUND) {
            startLabel =
                startLabel.Left(
                    lineBreakIndex
                );
        }

        startLabel.Trim(true);
        startLabel.Trim(false);

        if (startLabel.IsEmpty()) {
            startLabel =
                wxString::FromUTF8(
                    currentStep
                        .lockedStartPositionId
                        .c_str()
                );
        }

        m_taskPanel->SetLockedStartText(
            wxString::Format(
                "%s | %s",
                startLabel.c_str(),
                task::CoordinateFormatter::
                    FormatPositionDMM(
                        lockedStart->point.lat,
                        lockedStart->point.lon
                    ).c_str()
            )
        );
    } else {
        m_taskPanel->SetLockedStartText("-");
    }

    if (currentStep.isValid) {
        m_taskPanel->SetCurrentStepText(
            currentStep.title,
            currentStep.instruction
        );

    if (
        currentStep.hasResolvedExpectedEnd &&
        (
            m_teacherMode ||
            (
                !independentPractice &&
                currentStep.showExpectedToUser
            )
        )
    ) {
        wxString referenceLabel;

        if (
            currentStep.hasExpectedPositionId &&
            !currentStep.expectedPositionId.empty()
        ) {
            const task::SolutionPosition*
                expectedPosition =
                    m_taskSession
                        .GetTaskDefinition()
                        .solution
                        .FindPositionById(
                            currentStep
                                .expectedPositionId
                        );

            if (expectedPosition) {
                referenceLabel =
                    expectedPosition->label;
            }
        }

        const int lineBreakIndex =
            referenceLabel.Find('\n');

        if (lineBreakIndex != wxNOT_FOUND) {
            referenceLabel =
                referenceLabel.Left(
                    lineBreakIndex
                );
        }

        referenceLabel.Trim(true);
        referenceLabel.Trim(false);

        if (
            referenceLabel.IsEmpty() &&
            currentStep.hasExpectedPositionId
        ) {
            referenceLabel =
                wxString::FromUTF8(
                    currentStep
                        .expectedPositionId
                        .c_str()
                );
        }

        if (referenceLabel.IsEmpty()) {
            referenceLabel =
                _("Reference position");
        }

        const wxString heading =
            m_teacherMode
                ? wxString::FromUTF8(
                      "Teacher diagnostic — "
                      "reference end"
                  )
                : _("Reference end position");

        const wxString coordinates =
            task::CoordinateFormatter::
                FormatPositionDMM(
                    currentStep
                        .resolvedExpectedEnd
                        .lat,
                    currentStep
                        .resolvedExpectedEnd
                        .lon
                );

        m_taskPanel->SetExpectedResultText(
            wxString::Format(
                "%s:\n"
                "%s | %s\n"
                "Tolerance: %.3f NM",
                heading.c_str(),
                referenceLabel.c_str(),
                coordinates.c_str(),
                currentStep
                    .PositionToleranceNm()
            )
        );
    } else {
        m_taskPanel->SetExpectedResultText("-");
    }
    } else {
        m_taskPanel->SetCurrentStepText(
            _("No active task step"),
            _("Load a JSON task or demo task to begin.")
        );

        m_taskPanel->SetExpectedResultText("-");
    }

    if (userSolution.hasObservedPosition &&
        userSolution.observedPosition.isValid) {

        const auto& point = userSolution.observedPosition.point;

        m_taskPanel->SetObservedPositionText(
            task::CoordinateFormatter::FormatPositionDMM(
                point.lat,
                point.lon
            )
        );
    } else {
        m_taskPanel->SetObservedPositionText("-");
    }

    const task::Leg* lastLeg = userSolution.GetLastLeg();

    if (lastLeg && lastLeg->end.isValid) {
        const auto& point = lastLeg->end.point;

        m_taskPanel->SetCourseLineResultText(
            task::CoordinateFormatter::FormatPositionDMM(
                point.lat,
                point.lon
            )
        );
    } else {
        m_taskPanel->SetCourseLineResultText("-");
    }

    task::ValidationResult validation =
    m_taskSession.ValidateCurrentStep();

    wxString validationText;

    const bool revealCorrectness =
        m_teacherMode ||
        !independentPractice;

    if (m_teacherMode) {
        validationText = validation.message;
    } else if (independentPractice) {
        if (!validation.hasResult) {
            validationText =
                validation.message;
        } else {
            validationText =
                _(
                    "Result recorded. "
                    "You can continue when you are "
                    "satisfied with it."
                );
        }
    } else {
        if (!validation.hasResult) {
            validationText =
                validation.message;
        } else if (validation.isCorrect) {
            validationText =
                _(
                    "Correct. You can continue "
                    "to the next step."
                );
        } else {
            validationText =
                _(
                    "Result is outside tolerance. "
                    "Check your answer and try again."
                );
        }
    }

    if (!m_taskAreaWarning.IsEmpty()) {
        validationText = wxString::Format(
            "%s\n%s",
            m_taskAreaWarning,
            validationText
        );
    }

    if (m_taskSession.IsTaskCompleted()) {
        validationText = wxString::Format(
            "%s\n%s",
            _("Task completed."),
            validationText
        );
    }

    if (
        m_taskSession.IsTaskCompleted() &&
        independentPractice
    ) {
        validationText = _(
            "Task completed. Review your results to see "
            "how your solution compares with the "
            "reference criteria."
        );
    }

m_taskPanel->SetValidationText(
        validationText,
        validation.hasResult,
        validation.isCorrect,
        revealCorrectness
    );

    if (m_taskSession.IsTaskCompleted()) {
        if (independentPractice) {
            m_taskPanel->SetNextStepButtonText(
                _("Review Results")
            );

            m_taskPanel->SetNextStepEnabled(
                true
            );
        } else {
            m_taskPanel->SetNextStepButtonText(
                _("Completed")
            );

            m_taskPanel->SetNextStepEnabled(
                false
            );
        }
    } else if (m_taskSession.IsLastStep()) {
        m_taskPanel->SetNextStepButtonText(_("Finish Step"));
        m_taskPanel->SetNextStepEnabled(
            m_taskSession.CanGoToNextStep()
        );
    } else {
        m_taskPanel->SetNextStepButtonText(_("Next Step"));
        m_taskPanel->SetNextStepEnabled(
            m_taskSession.CanGoToNextStep()
        );
    }

    m_taskPanel->SetClearButtonsEnabled(
        userSolution.hasObservedPosition &&
            userSolution.observedPosition.isValid,
        userSolution.HasCourseLineResult()
    );

    m_taskPanel->SetUndoLastStepEnabled(
        !m_taskSession.IsTaskCompleted() &&
        m_taskSession.CanUndoLastAcceptedStep()
    );

    m_taskPanel->Layout();
    m_taskPanel->Refresh();

    UpdateStepHistoryFrame();
    UpdateTaskNotesFrame();
    UpdateTaskObjectsFrame();
}

wxString TaskAssistantPlugin::GetActiveToolName() const
{
    switch (m_activeTool) {
        case ActiveTool::ObservedPosition:
            return _("Observed Position");

        case ActiveTool::CourseLine:
            return _("Course Line");

        case ActiveTool::BearingLine:
            return _("Bearing Line");

        case ActiveTool::None:
        default:
            return _("none");
    }
}

void TaskAssistantPlugin::OnTaskPanelClose(wxCloseEvent& event)
{
    SetActiveTool(ActiveTool::None);

    if (m_taskPanel) {
        m_taskPanel->Show(false);
    }

    RequestRefresh(GetOCPNCanvasWindow());

    if (event.CanVeto()) {
        event.Veto();
    }
}

void TaskAssistantPlugin::SyncUserSolutionFromActiveTool()
{
    switch (m_activeTool) {
        case ActiveTool::ObservedPosition:
            if (m_observedTool.HasPosition()) {
                m_taskSession.SetObservedPosition(
                    m_observedTool.GetPosition()
                );
            } else {
                m_taskSession.ClearObservedPosition();
            }
            break;

        case ActiveTool::CourseLine:
            if (m_courseLineTool.HasLeg()) {
                m_taskSession.SetCourseLineLeg(
                    m_courseLineTool.GetLeg()
                );
            } else {
                m_taskSession.ClearCourseLineLeg();
            }
            break;

        case ActiveTool::BearingLine:
            if (m_bearingLineTool.HasResult()) {
                const task::BearingLineResult
                    toolResult =
                        m_bearingLineTool
                            .GetResult();

                task::BearingObservation
                    observation;

                const task::TaskStep& currentStep =
                    m_taskSession.GetCurrentStep();

                if (currentStep.hasExpectedObservationId) {
                    observation.id =
                        currentStep.expectedObservationId;
                }

                if (currentStep.hasExpectedPoiId) {
                    observation.poiId =
                        currentStep.expectedPoiId;
                }

                observation.origin =
                    toolResult.origin;

                observation.observedBearingDeg =
                    toolResult.observedBearingDeg;

                observation.lineCourseDeg =
                    toolResult.lineCourseDeg;

                observation.direction =
                    toolResult.direction ==
                            task::BearingDirection::
                                ToObject
                        ? task::
                            BearingObservationDirection::
                                ToObject
                        : task::
                            BearingObservationDirection::
                                FromObject;

                observation.isValid =
                    toolResult.isValid &&
                    !observation.id.empty() &&
                    !observation.poiId.empty();

                m_taskSession.SetBearingObservation(
                    observation
                );
            } else {
                m_taskSession
                    .ClearBearingObservation();
            }

            break;

        case ActiveTool::None:
        default:
            break;
    }
}

void TaskAssistantPlugin::InitializeDemoTaskStep()
{
    m_taskSession.ClearTask();
}

void TaskAssistantPlugin::GoToNextStep()
{

    if (m_taskSession.IsTaskCompleted()) {
        if (
            m_taskSession.GetProgressionPolicy() ==
            task::StepProgressionPolicy::RequireResult
        ) {
            ShowIndependentCompletionSummary();
        }

        return;
    }

    m_taskSession.ValidateCurrentStep();

    const bool advanced =
        m_taskSession.GoToNextStep();

    if (
        !advanced &&
        !m_taskSession.IsTaskCompleted()
    ) {
        UpdateTaskPanel();
        return;
    }

    DeactivateActiveTool();

    m_observedTool.ClearMarkers();

    m_courseLineTool.ClearLine();
    m_courseLineTool.ClearLockedStartPosition();

    m_taskAreaWarning.clear();

    UpdateTaskPanel();
    RequestRefresh(GetOCPNCanvasWindow());
    m_bearingLineTool.ClearLine();
    m_bearingLineTool.ClearLockedOrigin();

    if (
        m_taskSession.IsTaskCompleted() &&
        m_taskSession.GetProgressionPolicy() ==
            task::StepProgressionPolicy::RequireResult
    ) {
        ShowIndependentCompletionSummary();
    }
}

void TaskAssistantPlugin::RequestCurrentChartCapture()
{
    if (!m_hasViewPort) {
        wxMessageBox(
            _(
                "The chart viewport is not ready yet. "
                "Move or refresh the chart and try again."
            ),
            _("Chart export"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    wxFileDialog dialog(
        m_taskPanel,
        _("Save chart capture"),
        "",
        "task-chart.png",
        _("PNG files (*.png)|*.png"),
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT
    );

    if (dialog.ShowModal() != wxID_OK) {
        return;
    }

    wxFileName outputFile(
        dialog.GetPath()
    );

    outputFile.SetExt("pdf");

    const wxString outputPath =
        outputFile.GetFullPath();

    if (!m_chartCaptureService.RequestCapture(
            outputPath
        )) {

        wxMessageBox(
            _("Could not start chart capture."),
            _("Chart export"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::CenterOnTaskArea()
{
    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    if (!bounds.isValid) {
        wxLogWarning(
            "CenterOnTaskArea: task bounds are not valid"
        );

        return;
    }

    const task::GeoPoint center =
        bounds.Center();

    if (!m_hasViewPort ||
        m_lastViewPort.pix_width <= 0 ||
        m_lastViewPort.pix_height <= 0 ||
        m_lastViewPort.view_scale_ppm <= 0.0) {

        JumpToPosition(
            center.lat,
            center.lon,
            0.0001
        );

        RequestRefresh(
            GetOCPNCanvasWindow()
        );

        return;
    }

    PlugIn_ViewPort fitVp =
        m_lastViewPort;

    fitVp.clat =
        center.lat;

    fitVp.clon =
        center.lon;

    const double baseScale =
        fitVp.view_scale_ppm;

    wxPoint northWest;
    wxPoint northEast;
    wxPoint southEast;
    wxPoint southWest;

    GetCanvasPixLL(
        &fitVp,
        &northWest,
        bounds.northLatDeg,
        bounds.westLonDeg
    );

    GetCanvasPixLL(
        &fitVp,
        &northEast,
        bounds.northLatDeg,
        bounds.eastLonDeg
    );

    GetCanvasPixLL(
        &fitVp,
        &southEast,
        bounds.southLatDeg,
        bounds.eastLonDeg
    );

    GetCanvasPixLL(
        &fitVp,
        &southWest,
        bounds.southLatDeg,
        bounds.westLonDeg
    );

    const double viewportCenterX =
        static_cast<double>(
            fitVp.pix_width
        ) * 0.5;

    const double viewportCenterY =
        static_cast<double>(
            fitVp.pix_height
        ) * 0.5;

    double requiredHalfWidth =
        1.0;

    double requiredHalfHeight =
        1.0;

    const auto IncludePoint =
        [&](const wxPoint& point) {

            requiredHalfWidth =
                std::max(
                    requiredHalfWidth,
                    std::fabs(
                        static_cast<double>(
                            point.x
                        ) -
                        viewportCenterX
                    )
                );

            requiredHalfHeight =
                std::max(
                    requiredHalfHeight,
                    std::fabs(
                        static_cast<double>(
                            point.y
                        ) -
                        viewportCenterY
                    )
                );
        };

    IncludePoint(northWest);
    IncludePoint(northEast);
    IncludePoint(southEast);
    IncludePoint(southWest);

    const double availableHalfWidth =
        static_cast<double>(
            fitVp.pix_width
        ) * 0.46;

    const double availableHalfHeight =
        static_cast<double>(
            fitVp.pix_height
        ) * 0.44;

    const double horizontalFitFactor =
        availableHalfWidth /
        requiredHalfWidth;

    const double verticalFitFactor =
        availableHalfHeight /
        requiredHalfHeight;

    const double fitFactor =
        std::min(
            horizontalFitFactor,
            verticalFitFactor
        );

    double targetScale =
        baseScale *
        fitFactor;

    targetScale *= 0.985;

    if (!(targetScale > 0.0)) {
        targetScale =
            baseScale;
    }

    wxLogMessage(
        "Fit task area: "
        "base_scale=%.9f "
        "fit_factor=%.4f "
        "target_scale=%.9f "
        "required_half=(%.1f, %.1f) "
        "available_half=(%.1f, %.1f)",
        baseScale,
        fitFactor,
        targetScale,
        requiredHalfWidth,
        requiredHalfHeight,
        availableHalfWidth,
        availableHalfHeight
    );

    JumpToPosition(
        center.lat,
        center.lon,
        targetScale
    );

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::LoadTaskDefinition(
    const task::TaskDefinition& definition
)
{

    m_showReferenceSolution = false;

    if (!m_taskPanel) {
        CreateTaskPanel();
    }

    SetActiveTool(
        ActiveTool::None
    );

    m_observedTool.ClearMarkers();

    m_courseLineTool.ClearLine();

    m_courseLineTool
        .ClearLockedStartPosition();

    m_taskSession.LoadTask(
        definition
    );

    m_taskAreaWarning.clear();

    m_highlightedPoiId.clear();

    UpdateStepHistoryFrame();
    UpdateTaskObjectsFrame();
    UpdateTaskPanel();

    if (m_taskPanel) {
        if (!m_taskPanel->IsShown()) {
            m_taskPanel->Show(true);
        }

        m_taskPanel->Raise();
        m_taskPanel
            ->RequestUserAttention();
    }

    if (wxTheApp) {
        wxTheApp->CallAfter(
            [this]() {
                CenterOnTaskArea();
            }
        );
    } else {
        CenterOnTaskArea();
    }

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::StartTaskPreview(
    task::TaskDefinition definition
)
{
    definition.isValid = true;

    wxLogMessage(
        "TaskAssistantPlugin::StartTaskPreview: steps=%lu",
        static_cast<unsigned long>(
            definition.steps.size()
        )
    );

    task::StepProgressionPolicy selectedPolicy =
        task::StepProgressionPolicy::
            RequireCorrectResult;

    if (!ChooseSolvingModeForTask(
            definition,
            selectedPolicy
        )) {

        wxLogMessage(
            "TaskAssistantPlugin::StartTaskPreview: "
            "mode selection cancelled"
        );

        return;
    }

    m_taskSession.SetProgressionPolicy(
        selectedPolicy
    );

    m_taskCreatorMapPickMode =
        TaskCreatorMapPickMode::None;

    if (m_taskCreatorFrame) {
        m_taskCreatorFrame->Hide();
    }

    LoadTaskDefinition(
        definition
    );
}

bool TaskAssistantPlugin::ChooseSolvingModeForTask(
    const task::TaskDefinition& definition,
    task::StepProgressionPolicy& selectedPolicy
)
{
    wxDialog dialog(
        m_taskPanel,
        wxID_ANY,
        _("Choose solving mode"),
        wxDefaultPosition,
        wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE
    );

    wxBoxSizer* root =
        new wxBoxSizer(wxVERTICAL);

    wxStaticText* taskTitle =
        new wxStaticText(
            &dialog,
            wxID_ANY,
            definition.meta.title.IsEmpty()
                ? _("Navigation task")
                : definition.meta.title
        );

    wxFont taskTitleFont =
        taskTitle->GetFont();

    taskTitleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    taskTitleFont.SetPointSize(
        taskTitleFont.GetPointSize() + 1
    );

    taskTitle->SetFont(
        taskTitleFont
    );

    root->Add(
        taskTitle,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        14
    );

    wxStaticText* stepCount =
        new wxStaticText(
            &dialog,
            wxID_ANY,
            wxString::Format(
                _("%lu steps"),
                static_cast<unsigned long>(
                    definition.steps.size()
                )
            )
        );

    root->Add(
        stepCount,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        8
    );

    wxStaticText* prompt =
        new wxStaticText(
            &dialog,
            wxID_ANY,
            _("How would you like to solve this task?")
        );

    wxFont promptFont =
        prompt->GetFont();

    promptFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    prompt->SetFont(
        promptFont
    );

    root->Add(
        prompt,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    wxRadioButton* guidedButton =
        new wxRadioButton(
            &dialog,
            wxID_ANY,
            _("Guided practice"),
            wxDefaultPosition,
            wxDefaultSize,
            wxRB_GROUP
        );

    guidedButton->SetValue(true);

    root->Add(
        guidedButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        10
    );

    wxStaticText* guidedDescription =
        new wxStaticText(
            &dialog,
            wxID_ANY,
            _(
                "Get feedback after every step. "
                "Incorrect results must be corrected "
                "before continuing."
            )
        );

    guidedDescription->Wrap(dialog.FromDIP(420));

    root->AddSpacer(
        dialog.FromDIP(5)
    );

    root->Add(
        guidedDescription,
        0,
        wxEXPAND | wxLEFT | wxRIGHT,
        36
    );

    wxRadioButton* independentButton =
        new wxRadioButton(
            &dialog,
            wxID_ANY,
            _("Independent practice")
        );

    root->Add(
        independentButton,
        0,
        wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
        12
    );

    wxStaticText* independentDescription =
        new wxStaticText(
            &dialog,
            wxID_ANY,
            _(
                "Complete the task without correctness "
                "feedback. Your results will be reviewed "
                "after the task."
            )
        );

    independentDescription->Wrap(
        dialog.FromDIP(420)
    );

    root->AddSpacer(
        dialog.FromDIP(5)
    );

    root->Add(
        independentDescription,
        0,
        wxEXPAND | wxLEFT | wxRIGHT,
        36
    );

    wxBoxSizer* buttonRow =
        new wxBoxSizer(wxHORIZONTAL);

    buttonRow->AddStretchSpacer();

    wxButton* cancelButton =
        new wxButton(
            &dialog,
            wxID_CANCEL,
            _("Cancel")
        );

    wxButton* startButton =
        new wxButton(
            &dialog,
            wxID_OK,
            _("Start task")
        );

    startButton->SetDefault();

    buttonRow->Add(
        cancelButton,
        0,
        wxRIGHT,
        8
    );

    buttonRow->Add(
        startButton,
        0
    );

    root->Add(
        buttonRow,
        0,
        wxEXPAND | wxALL,
        12
    );

    dialog.SetSizerAndFit(root);
    dialog.SetMinSize(
        dialog.FromDIP(
            wxSize(480, -1)
        )
    );

    dialog.CentreOnParent();

    if (dialog.ShowModal() != wxID_OK) {
        return false;
    }

    selectedPolicy =
        independentButton->GetValue()
            ? task::StepProgressionPolicy::
                  RequireResult
            : task::StepProgressionPolicy::
                  RequireCorrectResult;

    return true;
}

void TaskAssistantPlugin::LoadJsonTaskFromFile()
{
    wxFileDialog dialog(
        m_taskPanel,
        _("Open navigation task JSON"),
        "",
        "",
        _("JSON files (*.json)|*.json|All files (*.*)|*.*"),
        wxFD_OPEN | wxFD_FILE_MUST_EXIST
    );

    if (dialog.ShowModal() != wxID_OK) {
        return;
    }

    task::TaskDefinition definition;
    wxString errorMessage;

    if (!task::JsonTaskLoader::LoadFromFile(
            dialog.GetPath(),
            definition,
            &errorMessage
        )) {

        wxMessageBox(
            errorMessage,
            _("Failed to load task"),
            wxOK | wxICON_ERROR
        );

        return;
    }

    const taskcreator::DraftValidationResult
        validation =
            taskcreator::TaskDraftValidator::
                Validate(definition);

    if (validation.HasErrors()) {
        wxString validationMessage =
            _(
                "The task JSON was parsed, but "
                "contains validation errors."
            );

        for (const taskcreator::DraftIssue& issue :
             validation.issues) {

            if (issue.severity !=
                taskcreator::
                DraftIssueSeverity::Error) {

                continue;
            }

            validationMessage +=
                "\n\n";

            if (!issue.path.IsEmpty()) {
                validationMessage +=
                    issue.path +
                    ": ";
            }

            validationMessage +=
                issue.message;

            break;
        }

        wxMessageBox(
            validationMessage,
            _("Invalid navigation task"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    task::StepProgressionPolicy selectedPolicy =
        task::StepProgressionPolicy::
            RequireCorrectResult;

    if (
        !ChooseSolvingModeForTask(
            definition,
            selectedPolicy
        )
    ) {
        return;
    }

    m_taskSession.SetProgressionPolicy(
        selectedPolicy
    );

    LoadTaskDefinition(
        definition
    );
}

void TaskAssistantPlugin::ShowIndependentCompletionSummary()
{
    if (
        m_taskSession.GetProgressionPolicy() !=
            task::StepProgressionPolicy::RequireResult ||
        !m_taskSession.IsTaskCompleted()
    ) {
        return;
    }

    const auto& history =
        m_taskSession.GetAcceptedStepResults();

    if (history.empty()) {
        return;
    }

    std::size_t correctCount = 0;

    for (
        const task::AcceptedStepResult& result :
        history
    ) {
        if (
            result.validation.hasResult &&
            result.validation.isCorrect
        ) {
            ++correctCount;
        }
    }

    wxWindow* parent = m_taskPanel;

    if (!parent && wxTheApp) {
        parent = wxTheApp->GetTopWindow();
    }

    wxDialog dialog(
        parent,
        wxID_ANY,
        _("Independent Practice Results"),
        wxDefaultPosition,
        wxSize(640, 520),
        wxDEFAULT_DIALOG_STYLE |
            wxRESIZE_BORDER
    );

    wxPanel* panel =
        new wxPanel(&dialog);

    wxBoxSizer* root =
        new wxBoxSizer(wxVERTICAL);

    wxStaticText* title =
        new wxStaticText(
            panel,
            wxID_ANY,
            _("Task completed")
        );

    wxFont titleFont =
        title->GetFont();

    titleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    titleFont.SetPointSize(
        titleFont.GetPointSize() + 2
    );

    title->SetFont(
        titleFont
    );

    root->Add(
        title,
        0,
        wxLEFT | wxRIGHT | wxTOP,
        16
    );

    wxString summaryText =
        wxString::Format(
            _(
                "%lu of %lu steps matched "
                "the reference criteria."
            ),
            static_cast<unsigned long>(
                correctCount
            ),
            static_cast<unsigned long>(
                history.size()
            )
        );

    wxStaticText* summary =
        new wxStaticText(
            panel,
            wxID_ANY,
            summaryText
        );

    root->Add(
        summary,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        16
    );

    wxString details;

    const task::TaskDefinition& definition =
        m_taskSession.GetTaskDefinition();

    const auto findStep =
        [&definition](
            const std::string& stepId
        ) -> const task::TaskStep*
        {
            for (
                const task::TaskStep& step :
                definition.steps
            ) {
                if (step.id == stepId) {
                    return &step;
                }
            }

            return nullptr;
        };

    const auto formatNumericValue =
        [](
            double value,
            const wxString& unit
        ) -> wxString
        {
            wxString normalizedUnit = unit;

            normalizedUnit.Trim(true);
            normalizedUnit.Trim(false);
            normalizedUnit.MakeUpper();

            if (normalizedUnit == "HHMM") {
                return wxString::Format(
                    "%04d",
                    static_cast<int>(
                        std::lround(value)
                    )
                );
            }

            if (unit.IsEmpty()) {
                return wxString::Format(
                    "%.2f",
                    value
                );
            }

            return wxString::Format(
                "%.2f %s",
                value,
                unit
            );
        };

    const auto angularErrorDeg =
        [](double first, double second)
        {
            double difference =
                std::fmod(
                    std::fabs(first - second),
                    360.0
                );

            if (difference > 180.0) {
                difference =
                    360.0 - difference;
            }

            return difference;
        };

    for (
        std::size_t i = 0;
        i < history.size();
        ++i
    ) {
        const task::AcceptedStepResult& result =
            history[i];

        const task::TaskStep* step =
            findStep(
                result.stepId
            );

        if (!result.stepTitle.IsEmpty()) {
            details += wxString::Format(
                _("Step %lu - %s\n"),
                static_cast<unsigned long>(
                    i + 1
                ),
                result.stepTitle
            );
        } else {
            details += wxString::Format(
                _("Step %lu\n"),
                static_cast<unsigned long>(
                    i + 1
                )
            );
        }

        if (!result.validation.hasResult) {
            details +=
                _("  No usable result\n\n");

            continue;
        }

        details +=
            result.validation.isCorrect
                ? _("  Within tolerance\n")
                : _("  Outside tolerance\n");

        if (
            result.hasAcceptedPosition &&
            result.acceptedPosition.isValid &&
            (
                result.stepType ==
                    task::TaskStepType::PositionMarker ||
                result.stepType ==
                    task::TaskStepType::BearingFix
            )
        ) {
            details += wxString::Format(
                _("  Your position: %s\n"),
                task::CoordinateFormatter::
                    FormatPositionDMM(
                        result
                            .acceptedPosition
                            .point
                            .lat,
                        result
                            .acceptedPosition
                            .point
                            .lon
                    )
            );

            if (
                step &&
                step->hasExpectedPositionId
            ) {
                const task::SolutionPosition*
                    expectedPosition =
                        definition
                            .solution
                            .FindPositionById(
                                step->
                                    expectedPositionId
                            );

                if (expectedPosition) {
                    details += wxString::Format(
                        _("  Reference:     %s\n"),
                        task::CoordinateFormatter::
                            FormatPositionDMM(
                                expectedPosition->
                                    point.lat,
                                expectedPosition->
                                    point.lon
                            )
                    );
                }
            }

            details += wxString::Format(
                _("  Position error: %.3f NM\n"),
                result.validation.errorNm
            );

            details += wxString::Format(
                _("  Tolerance:      %.3f NM\n"),
                result.validation.toleranceNm
            );
        }

        if (
            result.stepType ==
                task::TaskStepType::CalculationForm &&
            step &&
            result.hasAcceptedCalculationAnswers
        ) {
            details += _("  Calculations:\n");

            for (
                const task::CalculationExpectedValue&
                    expected :
                step->expectedValues
            ) {
                const task::CalculationAnswer*
                    studentAnswer = nullptr;

                for (
                    const task::CalculationAnswer& answer :
                    result.acceptedCalculationAnswers
                ) {
                    if (
                        answer.id == expected.id &&
                        answer.isValid
                    ) {
                        studentAnswer = &answer;
                        break;
                    }
                }

                const wxString label =
                    expected.label.IsEmpty()
                        ? wxString::FromUTF8(
                            expected.id.c_str()
                        )
                        : expected.label;

                if (!studentAnswer) {
                    details += wxString::Format(
                        _("    %s\n"),
                        label
                    );

                    details +=
                        _("      Your answer: missing\n");

                    details += wxString::Format(
                        _("      Reference:   %s\n"),
                        formatNumericValue(
                            expected.value,
                            expected.unit
                        )
                    );

                    continue;
                }

                const double error =
                    std::fabs(
                        studentAnswer->value -
                        expected.value
                    );

                const bool withinTolerance =
                    error <= expected.tolerance;

                details += wxString::Format(
                    _("    %s\n"),
                    label
                );

                details += wxString::Format(
                    _("      Your answer: %s\n"),
                    formatNumericValue(
                        studentAnswer->value,
                        expected.unit
                    )
                );

                details += wxString::Format(
                    _("      Reference:   %s\n"),
                    formatNumericValue(
                        expected.value,
                        expected.unit
                    )
                );

                details += wxString::Format(
                    _("      Error:       %s\n"),
                    formatNumericValue(
                        error,
                        expected.unit
                    )
                );

                details += wxString::Format(
                    _("      Tolerance:   %s\n"),
                    formatNumericValue(
                        expected.tolerance,
                        expected.unit
                    )
                );

                details +=
                    withinTolerance
                        ? _("      Within tolerance\n")
                        : _("      Outside tolerance\n");
            }
        }

        if (
            result.stepType ==
                task::TaskStepType::DeadReckoningLeg &&
            result.hasAcceptedLeg &&
            result.acceptedLeg.isValid
        ) {
            const task::Leg& studentLeg =
                result.acceptedLeg;

            double requiredCourseDeg = 0.0;
            bool hasRequiredCourse = false;
            bool courseCameFromPreviousStep = false;

            if (
                step &&
                step->hasCourseValueReference &&
                step->courseValueReference.IsValid()
            ) {
                const task::CalculationAnswer*
                    boundCourse =
                        m_taskSession
                            .GetAcceptedCalculationAnswer(
                                step->
                                    courseValueReference
                                    .sourceStepId,
                                step->
                                    courseValueReference
                                    .valueId
                            );

                if (boundCourse) {
                    requiredCourseDeg =
                        boundCourse->value;

                    hasRequiredCourse = true;
                    courseCameFromPreviousStep = true;
                }
            }

            if (
                !hasRequiredCourse &&
                step &&
                step->hasExpectedCourseDeg
            ) {
                requiredCourseDeg =
                    step->expectedCourseDeg;

                hasRequiredCourse = true;
            }

            double requiredDistanceNm = 0.0;
            bool hasRequiredDistance = false;
            bool distanceCameFromPreviousStep = false;

            if (
                step &&
                step->hasDistanceValueReference &&
                step->distanceValueReference.IsValid()
            ) {
                const task::CalculationAnswer*
                    boundDistance =
                        m_taskSession
                            .GetAcceptedCalculationAnswer(
                                step->
                                    distanceValueReference
                                    .sourceStepId,
                                step->
                                    distanceValueReference
                                    .valueId
                            );

                if (boundDistance) {
                    requiredDistanceNm =
                        boundDistance->value;

                    hasRequiredDistance = true;
                    distanceCameFromPreviousStep = true;
                }
            }

            if (
                !hasRequiredDistance &&
                step &&
                step->hasExpectedDistanceNm
            ) {
                requiredDistanceNm =
                    step->expectedDistanceNm;

                hasRequiredDistance = true;
            }

            const task::SolutionLeg* referenceLeg =
                nullptr;

            if (
                step &&
                step->hasExpectedLegId
            ) {
                referenceLeg =
                    definition
                        .solution
                        .FindLegById(
                            step->expectedLegId
                        );
            }

            details += _("  Course:\n");

            details += wxString::Format(
                _("    Your plotted course: %.2f deg\n"),
                studentLeg.courseDeg
            );

            if (hasRequiredCourse) {
                if (courseCameFromPreviousStep) {
                    details += wxString::Format(
                        _(
                            "    From your previous step: "
                            "%.2f deg\n"
                        ),
                        requiredCourseDeg
                    );
                } else {
                    details += wxString::Format(
                        _("    Required:            %.2f deg\n"),
                        requiredCourseDeg
                    );
                }

                details += wxString::Format(
                    _("    Execution error:     %.2f deg\n"),
                    angularErrorDeg(
                        studentLeg.courseDeg,
                        requiredCourseDeg
                    )
                );
            }

            if (
                referenceLeg &&
                referenceLeg->hasCourseOverGroundDeg
            ) {
                details += wxString::Format(
                    _("    Reference solution:  %.2f deg\n"),
                    referenceLeg->
                        courseOverGroundDeg
                );
            }

            details += _("  Distance:\n");

            details += wxString::Format(
                _("    Your plotted distance: %.3f NM\n"),
                studentLeg.distanceNm
            );

            if (hasRequiredDistance) {
                if (distanceCameFromPreviousStep) {
                    details += wxString::Format(
                        _(
                            "    From your previous step: "
                            "%.3f NM\n"
                        ),
                        requiredDistanceNm
                    );
                } else {
                    details += wxString::Format(
                        _("    Required:              %.3f NM\n"),
                        requiredDistanceNm
                    );
                }

                details += wxString::Format(
                    _("    Execution error:       %.3f NM\n"),
                    std::fabs(
                        studentLeg.distanceNm -
                        requiredDistanceNm
                    )
                );
            }

            if (
                referenceLeg &&
                referenceLeg->hasDistanceNm &&
                distanceCameFromPreviousStep
            ) {
                details += wxString::Format(
                    _("    Reference solution:    %.3f NM\n"),
                    referenceLeg->distanceNm
                );
            }

            details += _("  Endpoint:\n");

            details += wxString::Format(
                _("    Your end:      %s\n"),
                task::CoordinateFormatter::
                    FormatPositionDMM(
                        studentLeg.end.point.lat,
                        studentLeg.end.point.lon
                    )
            );

            if (
                step &&
                step->hasExpectedPositionId
            ) {
                const task::SolutionPosition*
                    expectedEnd =
                        definition
                            .solution
                            .FindPositionById(
                                step->
                                    expectedPositionId
                            );

                if (expectedEnd) {
                    details += wxString::Format(
                        _("    Reference end: %s\n"),
                        task::CoordinateFormatter::
                            FormatPositionDMM(
                                expectedEnd->point.lat,
                                expectedEnd->point.lon
                            )
                    );
                }
            }

            if (result.hasLocalErrorNm) {
                details += wxString::Format(
                    _(
                        "    Step execution endpoint error: "
                        "%.3f NM\n"
                    ),
                    result.localErrorNm
                );
            }

            if (result.hasGlobalErrorNm) {
                details += wxString::Format(
                    _(
                        "    Offset from reference:         "
                        "%.3f NM\n"
                    ),
                    result.globalErrorNm
                );
            }
        }

        if (
            result.stepType ==
                task::TaskStepType::BearingFix
        ) {
            if (result.hasLocalErrorNm) {
                details += wxString::Format(
                    _(
                        "  Fix marking error:    "
                        "%.3f NM\n"
                    ),
                    result.localErrorNm
                );
            }

            if (result.hasGlobalErrorNm) {
                details += wxString::Format(
                    _(
                        "  Offset from reference: "
                        "%.3f NM\n"
                    ),
                    result.globalErrorNm
                );
            }
        }

        if (
            result.stepType ==
                task::TaskStepType::BearingLine &&
            !result.validation.message.IsEmpty()
        ) {
            details += _("  Details:\n");
            details += "    ";
            details += result.validation.message;
            details += "\n";
        }

        details += "\n";
    }

    wxTextCtrl* detailsText =
        new wxTextCtrl(
            panel,
            wxID_ANY,
            details,
            wxDefaultPosition,
            wxDefaultSize,
            wxTE_MULTILINE |
                wxTE_READONLY
        );

    root->Add(
        detailsText,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT,
        16
    );

    wxButton* compareButton =
        new wxButton(
            panel,
            wxID_ANY,
            m_showReferenceSolution
                ? _("Hide Reference")
                : _("Compare with Reference")
        );

    compareButton->Bind(
        wxEVT_BUTTON,
        [this, &dialog](wxCommandEvent&) {

            m_showReferenceSolution =
                !m_showReferenceSolution;

            dialog.EndModal(
                wxID_OK
            );

            RequestRefresh(
                GetOCPNCanvasWindow()
            );
        }
    );

    wxButton* closeButton =
        new wxButton(
            panel,
            wxID_OK,
            _("Close")
        );

    closeButton->Bind(
        wxEVT_BUTTON,
        [&dialog](wxCommandEvent&) {
            dialog.EndModal(
                wxID_OK
            );
        }
    );

    wxBoxSizer* actionRow =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    actionRow->Add(
        compareButton,
        0,
        wxRIGHT,
        8
    );

    actionRow->Add(
        closeButton,
        0
    );

    root->Add(
        actionRow,
        0,
        wxALIGN_RIGHT |
            wxALL,
        16
    );

    panel->SetSizer(
        root
    );

    wxBoxSizer* dialogSizer =
        new wxBoxSizer(wxVERTICAL);

    dialogSizer->Add(
        panel,
        1,
        wxEXPAND
    );

    dialog.SetSizer(
        dialogSizer
    );

    dialog.SetMinSize(
        wxSize(520, 380)
    );

    dialog.CentreOnParent();
    dialog.ShowModal();
}

void TaskAssistantPlugin::ShowTaskNotesFrame()
{
    if (!m_taskNotesFrame) {
        wxWindow* parent = nullptr;

        if (wxTheApp) {
            parent = wxTheApp->GetTopWindow();
        }

        m_taskNotesFrame = new wxFrame(
            parent,
            wxID_ANY,
            _("Notes"),
            wxDefaultPosition,
            wxSize(560, 400),
            wxCAPTION |
                wxCLOSE_BOX |
                wxRESIZE_BORDER |
                wxFRAME_FLOAT_ON_PARENT
        );

        wxPanel* panel =
            new wxPanel(m_taskNotesFrame);

        wxBoxSizer* root =
            new wxBoxSizer(wxVERTICAL);

        wxStaticText* hint =
            new wxStaticText(
                panel,
                wxID_ANY,
                _(
                    "Working notes for the current task. "
                    "Notes are not used for validation."
                )
            );

        hint->Wrap(500);

        m_taskNotesText =
            new wxTextCtrl(
                panel,
                wxID_ANY,
                m_taskSession.GetNotes(),
                wxDefaultPosition,
                wxDefaultSize,
                wxTE_MULTILINE
            );

        root->Add(
            hint,
            0,
            wxEXPAND | wxALL,
            12
        );

        root->Add(
            m_taskNotesText,
            1,
            wxEXPAND |
                wxLEFT |
                wxRIGHT |
                wxBOTTOM,
            12
        );

        panel->SetSizer(root);

        m_taskNotesFrame->SetMinSize(
            wxSize(420, 280)
        );

        m_taskNotesText->Bind(
            wxEVT_TEXT,
            [this](wxCommandEvent& event) {
                m_taskSession.SetNotes(
                    event.GetString()
                );
            }
        );

        m_taskNotesFrame->Bind(
            wxEVT_CLOSE_WINDOW,
            [this](wxCloseEvent& event) {
                if (m_taskNotesFrame) {
                    m_taskNotesFrame->Show(false);
                }

                if (event.CanVeto()) {
                    event.Veto();
                } else {
                    event.Skip();
                }
            }
        );

        m_taskNotesFrame->CentreOnParent();
    }

    UpdateTaskNotesFrame();

    m_taskNotesFrame->Show(true);
    m_taskNotesFrame->Raise();

    if (m_taskNotesText) {
        m_taskNotesText->SetFocus();
        m_taskNotesText->SetInsertionPointEnd();
    }
}

void TaskAssistantPlugin::UpdateTaskNotesFrame()
{
    if (!m_taskNotesText) {
        return;
    }

    const wxString& notes =
        m_taskSession.GetNotes();

    if (m_taskNotesText->GetValue() != notes) {

        m_taskNotesText->ChangeValue(notes);
    }
}

void TaskAssistantPlugin::DestroyTaskNotesFrame()
{
    if (!m_taskNotesFrame) {
        return;
    }

    wxFrame* frame = m_taskNotesFrame;

    m_taskNotesFrame = nullptr;
    m_taskNotesText = nullptr;

    frame->Destroy();
}

void TaskAssistantPlugin::ShowStepHistoryFrame()
{
    if (!m_stepHistoryFrame) {
        wxWindow* parent = nullptr;

        if (wxTheApp) {
            parent = wxTheApp->GetTopWindow();
        }

        m_stepHistoryFrame = new task::StepHistoryFrame(parent);

        m_stepHistoryFrame->Bind(
            wxEVT_CLOSE_WINDOW,
            [this](wxCloseEvent& event) {
                if (m_stepHistoryFrame) {
                    m_stepHistoryFrame->Show(false);
                }

                if (event.CanVeto()) {
                    event.Veto();
                }
            }
        );
    }

    UpdateStepHistoryFrame();

    m_stepHistoryFrame->Show(true);
    m_stepHistoryFrame->Raise();
}

void TaskAssistantPlugin::UpdateStepHistoryFrame()
{
    if (!m_stepHistoryFrame) {
        return;
    }

    m_stepHistoryFrame->SetHistory(
        m_taskSession.GetAcceptedStepResults()
    );
}

void TaskAssistantPlugin::DestroyStepHistoryFrame()
{
    if (!m_stepHistoryFrame) {
        return;
    }

    m_stepHistoryFrame->Destroy();
    m_stepHistoryFrame = nullptr;
}

void TaskAssistantPlugin::UndoLastAcceptedStep()
{
    if (!m_taskSession.CanUndoLastAcceptedStep()) {
        UpdateTaskPanel();
        return;
    }

    task::TaskStepType undoneStepType = task::TaskStepType::None;

    const auto& history = m_taskSession.GetAcceptedStepResults();

    if (!history.empty()) {
        undoneStepType = history.back().stepType;
    }

    const bool undoneWasPositionMarker =
        undoneStepType == task::TaskStepType::PositionMarker;

    if (!m_taskSession.UndoLastAcceptedStep()) {
        wxLogWarning("TaskAssistantPlugin::UndoLastAcceptedStep: undo failed");
        UpdateTaskPanel();
        return;
    }

    if (undoneWasPositionMarker) {
        m_observedTool.ClearMarkers();
    }

    m_courseLineTool.ClearLine();
    m_courseLineTool.ClearLockedStartPosition();

    SetActiveTool(ActiveTool::None);

    m_taskAreaWarning.clear();

    UpdateTaskPanel();
    RequestRefresh(GetOCPNCanvasWindow());
}

void TaskAssistantPlugin::ShowTaskDescriptionFrame()
{
    if (!m_taskDescriptionFrame) {
        m_taskDescriptionFrame =
            new task::TaskDescriptionFrame(
                m_taskPanel
            );

        m_taskDescriptionFrame->Bind(
            wxEVT_CLOSE_WINDOW,
            [this](wxCloseEvent& event) {
                if (m_taskDescriptionFrame) {
                    m_taskDescriptionFrame
                        ->Hide();
                }

                if (event.CanVeto()) {
                    event.Veto();
                }
            }
        );
    }

    UpdateTaskDescriptionFrame();

    m_taskDescriptionFrame->Show(
        true
    );

    m_taskDescriptionFrame->Raise();

    m_taskDescriptionFrame
        ->RequestUserAttention();
}

void TaskAssistantPlugin::UpdateTaskDescriptionFrame()
{
    if (!m_taskDescriptionFrame) {
        return;
    }

    const task::TaskDefinition&
        taskDefinition =
            m_taskSession
                .GetTaskDefinition();

    if (taskDefinition.isValid) {
        m_taskDescriptionFrame
            ->SetTaskMeta(
                taskDefinition.meta
            );

    } else {
        m_taskDescriptionFrame
            ->ClearTask();
    }
}

void TaskAssistantPlugin::DestroyTaskDescriptionFrame()
{
    if (!m_taskDescriptionFrame) {
        return;
    }

    m_taskDescriptionFrame->Destroy();
    m_taskDescriptionFrame = nullptr;
}

void TaskAssistantPlugin::ShowTaskDataFrame()
{
    if (!m_taskDataFrame) {

        m_taskDataFrame = new task::TaskDataFrame(m_taskPanel);

        m_taskDataFrame->Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent& event) {

            if (m_taskDataFrame) {
                m_taskDataFrame->Hide();
            }

            event.Veto();
        });
    }

    UpdateTaskDataFrame();

    m_taskDataFrame->Show(true);
    m_taskDataFrame->Raise();
    m_taskDataFrame->RequestUserAttention();
}

void TaskAssistantPlugin::UpdateTaskDataFrame()
{
    if (!m_taskDataFrame) {
        return;
    }

    const task::TaskDefinition& taskDefinition =
        m_taskSession.GetTaskDefinition();

    m_taskDataFrame->SetNavigationData(taskDefinition.navigation);
}

void TaskAssistantPlugin::DestroyTaskDataFrame()
{
    if (!m_taskDataFrame) {
        return;
    }

    m_taskDataFrame->Destroy();
    m_taskDataFrame = nullptr;
}

void TaskAssistantPlugin::CenterOnPoi(
    const task::TaskPoi& poi
)
{
    if (!poi.isValid) {
        return;
    }

    m_highlightedPoiId = poi.id;

    double scale = 0.0001;

    if (m_hasViewPort &&
        m_lastViewPort.view_scale_ppm > 0.0) {

        scale =
            m_lastViewPort
                .view_scale_ppm;
    }

    JumpToPosition(
        poi.point.lat,
        poi.point.lon,
        scale
    );

    if (m_taskObjectsFrame) {
        m_taskObjectsFrame
            ->SetHighlightedPoiId(
                m_highlightedPoiId
            );
    }

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::HighlightPoi(
    const task::TaskPoi& poi
)
{
    if (!poi.isValid) {
        return;
    }

    m_highlightedPoiId = poi.id;

    if (m_taskObjectsFrame) {
        m_taskObjectsFrame
            ->SetHighlightedPoiId(
                m_highlightedPoiId
            );
    }

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::ShowTaskObjectsFrame()
{
    if (!m_taskObjectsFrame) {
        task::TaskObjectsFrame::Callbacks
            callbacks;

        callbacks.onCenterSelected =
            [this](const task::TaskPoi& poi) {
                CenterOnPoi(poi);
            };

        callbacks.onHighlightSelected =
            [this](const task::TaskPoi& poi) {
                HighlightPoi(poi);
            };

        m_taskObjectsFrame =
            new task::TaskObjectsFrame(
                m_taskPanel,
                callbacks
            );

        m_taskObjectsFrame->Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent& event) {
            if (m_taskObjectsFrame) {
                m_taskObjectsFrame->Hide();
            }

            event.Veto();
        });
    }

    UpdateTaskObjectsFrame();

    m_taskObjectsFrame->Show();
    m_taskObjectsFrame->Raise();
}

void TaskAssistantPlugin::UpdateTaskObjectsFrame()
{
    if (!m_taskObjectsFrame) {
        return;
    }

    const task::TaskDefinition& taskDefinition =
        m_taskSession.GetTaskDefinition();

    m_taskObjectsFrame->SetPois(
        taskDefinition.pois
    );

    m_taskObjectsFrame
        ->SetHighlightedPoiId(
            m_highlightedPoiId
        );
}

void TaskAssistantPlugin::DestroyTaskObjectsFrame()
{
    if (!m_taskObjectsFrame) {
        return;
    }

    m_taskObjectsFrame->Destroy();
    m_taskObjectsFrame = nullptr;
}

void TaskAssistantPlugin::TogglePlottingTriangle()
{
    if (m_plottingTriangleTool.IsVisible() ||
        m_plottingTriangleToolSecondary.IsVisible()) {

        m_plottingTriangleTool.Deactivate();
        m_plottingTriangleToolSecondary.Deactivate();

        m_plottingTrianglesAttached = false;
    } else {
        m_plottingTriangleTool.Activate();
        m_plottingTriangleToolSecondary.Activate();
    }

    UpdateTaskPanel();

    RequestRefresh(
        GetOCPNCanvasWindow()
    );

    if (wxTheApp) {
        wxTheApp->CallAfter(
            []() {
                wxWindow* canvas =
                    GetOCPNCanvasWindow();

                if (canvas) {
                    canvas->SetFocus();
                }
            }
        );
    }
}

void TaskAssistantPlugin::ToggleNauticalDivider()
{
    if (m_nauticalDividerTool.IsVisible()) {
        m_nauticalDividerTool.Deactivate();
    } else {
        m_nauticalDividerTool.Activate();
    }

    UpdateTaskPanel();

    RequestRefresh(
        GetOCPNCanvasWindow()
    );

    if (wxTheApp) {
        wxTheApp->CallAfter(
            []() {
                wxWindow* canvas =
                    GetOCPNCanvasWindow();

                if (canvas) {
                    canvas->SetFocus();
                }
            }
        );
    }
}

void TaskAssistantPlugin::RequestTaskBoundsChartCapture()
{
    if (!m_hasViewPort) {
        wxMessageBox(
            _(
                "The chart viewport is not ready."
            ),
            _("Task chart capture"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    if (m_taskBoundsCaptureController.IsBusy()) {
        wxMessageBox(
            _(
                "A task chart capture is "
                "already running."
            ),
            _("Task chart capture"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    if (!bounds.isValid ||
        bounds.southLatDeg >= bounds.northLatDeg ||
        bounds.westLonDeg >= bounds.eastLonDeg) {

        wxMessageBox(
            _("The task has invalid chart bounds."),
            _("Task chart capture"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    wxFileDialog dialog(
        m_taskPanel,
        _("Save task chart capture"),
        "",
        "task-bounds-chart.png",
        _("PNG files (*.png)|*.png"),
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT
    );

    if (dialog.ShowModal() != wxID_OK) {
        return;
    }

    wxFileName outputFile(
        dialog.GetPath()
    );

    outputFile.SetExt("pdf");

    wxString startError;

    const bool started =
      m_taskBoundsCaptureController.Start(
          bounds.southLatDeg,
          bounds.northLatDeg,
          bounds.westLonDeg,
          bounds.eastLonDeg,
          m_lastViewPort,
          outputFile.GetFullPath(),
          1.0,
          &startError
      );

    if (!started) {
        wxMessageBox(
            startError,
            _("Task chart capture"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    wxLogMessage(
        "Task bounds capture started: "
        "centre=(%.6f, %.6f), "
        "view_scale_ppm=%.9f, "
        "detailMultiplier=1.0",
        m_taskBoundsCaptureController
            .GetTargetLatitude(),
        m_taskBoundsCaptureController
            .GetTargetLongitude(),
        m_taskBoundsCaptureController
            .GetTargetViewScalePpm()
    );

    JumpToPosition(
        m_taskBoundsCaptureController
            .GetTargetLatitude(),
        m_taskBoundsCaptureController
            .GetTargetLongitude(),
        m_taskBoundsCaptureController
            .GetTargetViewScalePpm()
    );

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::RequestDetailedTaskCenterCapture()
{
    if (!m_hasViewPort) {
        wxMessageBox(
            _("The chart viewport is not ready."),
            _("Detailed chart capture"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    if (m_taskBoundsCaptureController.IsBusy()) {
        wxMessageBox(
            _("A chart capture is already running."),
            _("Detailed chart capture"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    if (m_chartCaptureService.HasPendingCapture()) {
        wxMessageBox(
            _("A framebuffer capture is already pending."),
            _("Detailed chart capture"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    if (!bounds.isValid ||
        bounds.southLatDeg >= bounds.northLatDeg ||
        bounds.westLonDeg >= bounds.eastLonDeg) {

        wxMessageBox(
            _("The task has invalid chart bounds."),
            _("Detailed chart capture"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    wxFileDialog dialog(
        m_taskPanel,
        _("Save detailed centre capture"),
        "",
        "task-centre-detailed.pdf",
        _("PDF files (*.pdf)|*.pdf"),
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT
    );

    if (dialog.ShowModal() != wxID_OK) {
        return;
    }

    wxFileName outputFile(
        dialog.GetPath()
    );

    outputFile.SetExt("pdf");

    constexpr double detailMultiplier =
        3.0;

    wxString startError;

    const bool started =
        m_taskBoundsCaptureController.Start(
            bounds.southLatDeg,
            bounds.northLatDeg,
            bounds.westLonDeg,
            bounds.eastLonDeg,
            m_lastViewPort,
            outputFile.GetFullPath(),
            detailMultiplier,
            &startError
        );

    if (!started) {
        wxMessageBox(
            startError,
            _("Detailed chart capture"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    wxLogMessage(
        "Detailed task chart capture started: "
        "centre=(%.6f, %.6f), "
        "view_scale_ppm=%.9f, "
        "detailMultiplier=%.2f",
        m_taskBoundsCaptureController
            .GetTargetLatitude(),
        m_taskBoundsCaptureController
            .GetTargetLongitude(),
        m_taskBoundsCaptureController
            .GetTargetViewScalePpm(),
        detailMultiplier
    );

    JumpToPosition(
        m_taskBoundsCaptureController
            .GetTargetLatitude(),
        m_taskBoundsCaptureController
            .GetTargetLongitude(),
        m_taskBoundsCaptureController
            .GetTargetViewScalePpm()
    );

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::MoveToCurrentExportTile()
{
    if (!m_tileChartExportController
             .HasMoveRequest()) {

        return;
    }

    UpdateTaskPanel();

    const double latitude =
        m_tileChartExportController
            .GetCurrentTileLatitude();

    const double longitude =
        m_tileChartExportController
            .GetCurrentTileLongitude();

    const double viewScalePpm =
        m_tileChartExportController
            .GetTargetViewScalePpm();

    wxLogMessage(
        "Moving to export tile %d/%d: "
        "centre=(%.6f, %.6f), "
        "scale_ppm=%.9f",
        m_tileChartExportController
            .GetCurrentTileNumber(),
        m_tileChartExportController
            .GetTotalTileCount(),
        latitude,
        longitude,
        viewScalePpm
    );

    m_tileChartExportController
        .MarkMoveStarted();

    JumpToPosition(
        latitude,
        longitude,
        viewScalePpm
    );

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::CancelTiledTaskChartCapture()
{
    if (!m_tileChartExportController.IsBusy()) {
        return;
    }

    const double restoreLatitude =
        m_tileChartExportController
            .GetRestoreLatitude();

    const double restoreLongitude =
        m_tileChartExportController
            .GetRestoreLongitude();

    const double restoreViewScalePpm =
        m_tileChartExportController
            .GetRestoreViewScalePpm();

    const int currentTile =
        m_tileChartExportController
            .GetCurrentTileNumber();

    const int totalTiles =
        m_tileChartExportController
            .GetTotalTileCount();

    wxLogMessage(
        "Task chart export cancelled by user "
        "at tile %d/%d",
        currentTile,
        totalTiles
    );

    m_tileChartExportController.Abort(
        _("Export cancelled by user.")
    );

    JumpToPosition(
        restoreLatitude,
        restoreLongitude,
        restoreViewScalePpm
    );

    m_tileChartExportController.Finish();

    UpdateTaskPanel();

    RequestRefresh(
        GetOCPNCanvasWindow()
    );
}

void TaskAssistantPlugin::RequestTiledTaskChartCapture()
{
    if (!m_hasViewPort) {
        wxMessageBox(
            _("The chart viewport is not ready."),
            _("Detailed task chart export"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    if (m_tileChartExportController.IsBusy() ||
        m_taskBoundsCaptureController.IsBusy() ||
        m_chartCaptureService.HasPendingCapture()) {

        wxMessageBox(
            _("Another chart export is already running."),
            _("Detailed task chart export"),
            wxOK | wxICON_INFORMATION,
            m_taskPanel
        );

        return;
    }

    const task::GeoBounds& bounds =
        m_taskSession.GetChartBounds();

    if (!bounds.isValid ||
        bounds.southLatDeg >= bounds.northLatDeg ||
        bounds.westLonDeg >= bounds.eastLonDeg) {

        wxMessageBox(
            _("The task has invalid chart bounds."),
            _("Detailed task chart export"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

  wxFileDialog dialog(
      m_taskPanel,
      _("Save task chart as PDF"),
      "",
      "task-chart.pdf",
      _("PDF files (*.pdf)|*.pdf"),
      wxFD_SAVE | wxFD_OVERWRITE_PROMPT
  );

    if (dialog.ShowModal() != wxID_OK) {
        return;
    }

    wxFileName outputFile(
        dialog.GetPath()
    );

    outputFile.SetExt("pdf");

    const int columns = 3;
    const int rows = 3;

    const double detailMultiplier =
        3.0;

    wxDialog exportOptionsDialog(
        m_taskPanel,
        wxID_ANY,
        _("Task chart export"),
        wxDefaultPosition,
        wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE |
            wxRESIZE_BORDER
    );

    auto* exportOptionsRoot =
        new wxBoxSizer(wxVERTICAL);

    auto* explanation =
        new wxStaticText(
            &exportOptionsDialog,
            wxID_ANY,
            _(
                "Choose export quality and how the "
                "geographic grid should be handled."
            )
        );

    exportOptionsRoot->Add(
        explanation,
        0,
        wxEXPAND | wxALL,
        12
    );

    wxArrayString qualityChoices;

    qualityChoices.Add(
        _(
            "Standard - 3 x 3 tiles "
            "(9 chart captures)"
        )
    );

    qualityChoices.Add(
        _(
            "High - 5 x 5 tiles "
            "(25 chart captures)"
        )
    );

    qualityChoices.Add(
        _(
            "Very high - 7 x 7 tiles "
            "(49 chart captures, slower)"
        )
    );

    auto* qualityRadio =
        new wxRadioBox(
            &exportOptionsDialog,
            wxID_ANY,
            _("Quality"),
            wxDefaultPosition,
            wxDefaultSize,
            qualityChoices,
            1,
            wxRA_SPECIFY_COLS
        );

    qualityRadio->SetSelection(0);

    exportOptionsRoot->Add(
        qualityRadio,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        12
    );

    wxArrayString gridChoices;

    gridChoices.Add(
        _(
            "Export grid - draw a clean grid "
            "on the final PDF"
        )
    );

    gridChoices.Add(
        _(
            "Use chart grid - do not add "
            "another grid over the map"
        )
    );

    auto* gridRadio =
        new wxRadioBox(
            &exportOptionsDialog,
            wxID_ANY,
            _("Grid"),
            wxDefaultPosition,
            wxDefaultSize,
            gridChoices,
            1,
            wxRA_SPECIFY_COLS
        );

    gridRadio->SetSelection(
        m_drawExportGrid ? 0 : 1
    );

    exportOptionsRoot->Add(
        gridRadio,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT,
        12
    );

    auto* gridHint =
        new wxStaticText(
            &exportOptionsDialog,
            wxID_ANY,
            _(
                "If the geographic grid is already visible "
                "in OpenCPN, choose \"Use chart grid\" to "
                "avoid overlapping grid lines."
            )
        );

    gridHint->Wrap(440);

    exportOptionsRoot->Add(
        gridHint,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP |
            wxBOTTOM,
        12
    );

    wxSizer* buttonSizer =
        exportOptionsDialog.CreateButtonSizer(
            wxOK | wxCANCEL
        );

    if (buttonSizer) {
        exportOptionsRoot->Add(
            buttonSizer,
            0,
            wxEXPAND |
                wxLEFT |
                wxRIGHT |
                wxBOTTOM,
            12
        );
    }

    exportOptionsDialog.SetSizerAndFit(
        exportOptionsRoot
    );

    exportOptionsDialog.SetMinSize(
        wxSize(
            520,
            -1
        )
    );

    exportOptionsDialog.CentreOnParent();

    if (
        exportOptionsDialog.ShowModal() !=
        wxID_OK
    ) {
        return;
    }

    int selectedColumns = columns;
    int selectedRows = rows;

    double selectedDetailMultiplier =
        detailMultiplier;

    switch (qualityRadio->GetSelection()) {
        case 1:
            selectedColumns = 5;
            selectedRows = 5;
            selectedDetailMultiplier = 5.0;
            break;

        case 2:
            selectedColumns = 7;
            selectedRows = 7;
            selectedDetailMultiplier = 7.0;
            break;

        case 0:
        default:
            selectedColumns = 3;
            selectedRows = 3;
            selectedDetailMultiplier = 3.0;
            break;
    }

    m_drawExportGrid =
        gridRadio->GetSelection() == 0;

    wxLogMessage(
        "Task chart export options: "
        "%d x %d tiles (%d captures), "
        "detailMultiplier=%.1f, "
        "exportGrid=%d",
        selectedColumns,
        selectedRows,
        selectedColumns * selectedRows,
        selectedDetailMultiplier,
        m_drawExportGrid ? 1 : 0
    );

    wxString startError;

    const bool started =
        m_tileChartExportController.Start(
            bounds.southLatDeg,
            bounds.northLatDeg,
            bounds.westLonDeg,
            bounds.eastLonDeg,
            m_lastViewPort,
            outputFile.GetFullPath(),
            selectedColumns,
            selectedRows,
            selectedDetailMultiplier,
            &startError
        );

    if (!started) {
        wxMessageBox(
            startError,
            _("Detailed task chart export"),
            wxOK | wxICON_ERROR,
            m_taskPanel
        );

        return;
    }

    UpdateTaskPanel();

    MoveToCurrentExportTile();
}

void TaskAssistantPlugin::ShowNewTaskCreator()
{
    if (m_taskCreatorFrame) {
        if (!m_taskCreatorFrame->IsShown()) {
            m_taskPanelWasVisibleBeforeCreator =
                m_taskPanel &&
                m_taskPanel->IsShown();

            SetActiveTool(
                ActiveTool::None
            );

            if (m_taskPanel) {
                m_taskPanel->Show(false);
            }

            m_taskCreatorFrame->Show(true);
        }

        m_taskCreatorFrame->Raise();
        m_taskCreatorFrame
            ->RequestUserAttention();

        return;
    }

    wxWindow* parent = nullptr;

    if (wxTheApp) {
        parent =
            wxTheApp->GetTopWindow();
    }

    m_taskCreatorFrame =
        new taskcreator::TaskCreatorFrame(
            parent,
            [this](
                task::TaskDefinition definition
            ) {
                StartTaskPreview(
                    std::move(
                        definition
                    )
                );
            },
            [this]() {
                m_taskCreatorMapPickMode =
                    TaskCreatorMapPickMode::
                        ReferencePosition;

                wxWindow* canvas =
                    GetOCPNCanvasWindow();

                if (canvas) {
                    canvas->SetFocus();
                }
            },
            [this]() {
                m_taskCreatorMapPickMode =
                    TaskCreatorMapPickMode::Poi;

                wxWindow* canvas =
                    GetOCPNCanvasWindow();

                if (canvas) {
                    canvas->SetFocus();
                }
            },
            [this]() {
                m_taskCreatorMapPickMode =
                    TaskCreatorMapPickMode::
                        TaskAreaFirstCorner;

                m_taskCreatorAreaHasCursor = false;

                if (m_taskCreatorFrame) {
                    m_taskCreatorFrame->Hide();
                }

                wxWindow* canvas =
                    GetOCPNCanvasWindow();

                if (canvas) {
                    canvas->SetFocus();
                }
            },
            [this]() {
                if (!m_hasViewPort ||
                    !m_taskCreatorFrame) {

                    wxMessageBox(
                        _(
                            "The current OpenCPN chart view "
                            "is not available yet."
                        ),
                        _("Task Creator"),
                        wxOK | wxICON_INFORMATION,
                        m_taskCreatorFrame
                    );

                    return;
                }

                const PlugIn_ViewPort& vp =
                    m_lastViewPort;

                m_taskCreatorFrame
                    ->SetTaskAreaBoundsFromMap(
                        vp.lat_max,
                        vp.lat_min,
                        vp.lon_min,
                        vp.lon_max
                    );

                RequestRefresh(
                    GetOCPNCanvasWindow()
                );
            }
        );

    m_taskCreatorFrame
        ->SetDraftChangedCallback(
            [this]() {
                RequestRefresh(
                    GetOCPNCanvasWindow()
                );
            }
        );

    RequestRefresh(
        GetOCPNCanvasWindow()
    );

    m_taskCreatorFrame->Bind(
        wxEVT_DESTROY,
        &TaskAssistantPlugin::OnTaskCreatorDestroyed,
        this
    );

    m_taskPanelWasVisibleBeforeCreator =
        m_taskPanel &&
        m_taskPanel->IsShown();

    SetActiveTool(
        ActiveTool::None
    );

    if (m_taskPanel) {
        m_taskPanel->Show(false);
    }

    m_taskCreatorFrame->Show(true);
    m_taskCreatorFrame->Raise();
}

void TaskAssistantPlugin::OnTaskCreatorDestroyed(
    wxWindowDestroyEvent& event
)
{
    if (event.GetEventObject() ==
        m_taskCreatorFrame) {

        m_taskCreatorMapPickMode =
            TaskCreatorMapPickMode::None;

        m_taskCreatorFrame = nullptr;

        if (
            m_taskPanelWasVisibleBeforeCreator &&
            m_taskPanel
        ) {
            m_taskPanel->Show(true);

            UpdateTaskPanel();

            m_taskPanel->Raise();
        }

        m_taskPanelWasVisibleBeforeCreator =
            false;

        RequestRefresh(
            GetOCPNCanvasWindow()
        );
    }

    event.Skip();
}

void TaskAssistantPlugin::DestroyTaskCreatorFrame()
{
    m_taskCreatorMapPickMode =
        TaskCreatorMapPickMode::None;

    if (!m_taskCreatorFrame) {
        return;
    }

    m_taskCreatorFrame->Unbind(
        wxEVT_DESTROY,
        &TaskAssistantPlugin::OnTaskCreatorDestroyed,
        this
    );

    taskcreator::TaskCreatorFrame* frame =
        m_taskCreatorFrame;

    m_taskCreatorFrame = nullptr;

    frame->Destroy();
}
