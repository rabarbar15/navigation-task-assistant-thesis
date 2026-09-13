#ifndef _TOOL_H_
#define _TOOL_H_

#include <wx/string.h>
#include <wx/gdicmn.h>
#include <wx/dc.h>
#include <wx/colour.h>
#include <vector>
#include <memory>
#include <map>

class PlugIn_ViewPort;

namespace task {

enum class ToolType {
    None = 0,
    ObservedPosition = 1,
    GoToPosition = 2,
    CoursePlotter = 3,
    NauticalDivider = 4,
    PlottingTriangles = 5,
    GPXRoutes = 6,
    NauticalSymbols = 7,
    BearingLine = 8
};

struct ToolState {
    ToolType activeTool = ToolType::None;
    bool isDrawing = false;
    bool isPreviewMode = false;
    
    std::vector<wxPoint> points;
    
    std::vector<double> latPoints;
    std::vector<double> lonPoints;
    
    wxPoint currentMousePos;
    
    wxString statusMessage;
    wxString helpMessage;
    
    bool needsCleanup = false;
    
    void Reset() {
        points.clear();
        latPoints.clear();
        lonPoints.clear();
        isDrawing = false;
        isPreviewMode = false;
        statusMessage.Clear();
        helpMessage.Clear();
    }
};

class ToolManager;

class Tool {
public:
    Tool() = default;
    virtual ~Tool() = default;
    
    virtual void Activate() = 0;
    virtual void Deactivate() = 0;
    virtual void Reset() = 0;
    
    virtual bool OnMouseClick(const wxPoint& pixel, double lat, double lon) = 0;
    virtual bool OnMouseMove(const wxPoint& pixel, double lat, double lon) = 0;
    virtual bool OnMouseDrag(const wxPoint& pixel, double lat, double lon) = 0;
    virtual bool OnKeyPress(int keyCode) = 0;
    
    virtual void Render(wxDC& dc, const PlugIn_ViewPort& vp) = 0;
    virtual void RenderGL(const PlugIn_ViewPort& vp) = 0;
    
    virtual wxString GetName() const = 0;
    virtual wxString GetHelpText() const = 0;
    virtual wxString GetStatusText() const = 0;
    virtual wxString GetShortDescription() const = 0;
    
    bool IsActive() const { return m_isActive; }
    bool IsFinished() const { return m_isFinished; }
    ToolState& GetState() { return m_state; }
    
    void SetManager(ToolManager* manager) { m_manager = manager; }
    
protected:
    bool m_isActive = false;
    bool m_isFinished = false;
    ToolState m_state;
    ToolManager* m_manager = nullptr;
};

}

#endif