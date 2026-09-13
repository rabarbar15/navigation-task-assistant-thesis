#pragma once

#include "tool/Tool.h"
#include "ocpn_plugin.h"

#include <wx/gdicmn.h>

namespace task {

enum class TriangleDragMode {
    None,
    Move,
    Rotate,
    Resize
};

// Edges used by the mechanical snap system.
// Hypotenuse remains the navigation "working edge", but all
// three edges can participate in snapping.
enum class TriangleEdge {
    Hypotenuse,
    LeftLeg,
    RightLeg
};

class PlottingTriangleTool : public Tool {
public:
    PlottingTriangleTool();
    ~PlottingTriangleTool() override;

    void Activate() override;
    void Deactivate() override;
    void Reset() override;

    bool OnMouseClick(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnMouseMove(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnMouseDrag(
        const wxPoint& pixel,
        double lat,
        double lon
    ) override;

    bool OnKeyPress(int keyCode) override;

    void Render(
        wxDC& dc,
        const PlugIn_ViewPort& vp
    ) override;

    void RenderGL(
        const PlugIn_ViewPort& vp
    ) override;

    void RenderGL(
        const PlugIn_ViewPort& vp,
        double scale
    );

    wxString GetName() const override;
    wxString GetHelpText() const override;
    wxString GetStatusText() const override;
    wxString GetShortDescription() const override;

    void EndDrag();

    bool IsDragging() const;
    bool IsMoveDragging() const;
    bool IsVisible() const;

    double GetCenterX() const;
    double GetCenterY() const;
    double GetRenderScale() const;

    void SetCenterPixel(
        double x,
        double y
    );

    void SetScreenAngleDeg(
        double angleDeg
    );

    double GetScreenAngleDeg() const;

    void GetWorkingEdgePixels(
        wxPoint& start,
        wxPoint& end
    ) const;

    void GetEdgePixels(
        TriangleEdge edge,
        wxPoint& start,
        wxPoint& end
    ) const;

    void SetShowExactAngle(bool show);

    void SetInitialPlacement(
        double offsetX,
        double offsetY,
        double angleDeg
    );

    void SnapEdgeTo(
        const PlottingTriangleTool& reference,
        TriangleEdge ownEdge,
        TriangleEdge referenceEdge
    );

    // Legacy mouse-up entry point. It now selects the closest
    // compatible pair from all three edges.
    void SnapWorkingEdgeTo(
        const PlottingTriangleTool& reference
    );

private:
    void EnsureInitialized(
        const PlugIn_ViewPort& vp
    );

    void UpdateGeoAnchorFromCenter(
        const PlugIn_ViewPort& vp
    );

    void UpdateCenterFromGeoAnchor(
        const PlugIn_ViewPort& vp
    );

    void GetTriangleVertices(
        wxPoint& a,
        wxPoint& b,
        wxPoint& c
    ) const;

    wxPoint LocalToScreen(
        double localX,
        double localY
    ) const;

    wxPoint GetRotationHandlePixel() const;

    bool IsPointInsideTriangle(
        const wxPoint& point
    ) const;

    bool IsNearPoint(
        const wxPoint& first,
        const wxPoint& second,
        double radius
    ) const;

    static double NormalizeAngleDeg(
        double angleDeg
    );

    wxPoint GetResizeHandlePixel() const;

    double ScreenToLocalX(
        const wxPoint& point
    ) const;
    
    void DrawAngularScaleGL() const;

    // void SetShowExactAngle(bool show);
    void DrawAngularLabelsGL() const;

    double GetWorkingEdgeBearingDeg() const;
    void DrawExactAngleLabelGL() const;

private:
    double m_centerX = 0.0;
    double m_centerY = 0.0;

    double m_defaultCenterX = 0.0;
    double m_defaultCenterY = 0.0;

    // Geographic anchor of the triangle center.
    // Pixel coordinates remain the working representation used by
    // the existing interaction and rendering code.
    double m_anchorLat = 0.0;
    double m_anchorLon = 0.0;
    bool m_hasGeoAnchor = false;

    // Set whenever screen-space code moves the triangle.
    // The geographic anchor is refreshed on the next render.
    bool m_centerNeedsGeoUpdate = false;

    double m_initialOffsetX = 0.0;
    double m_initialOffsetY = 0.0;
    double m_defaultAngleDeg = 0.0;

    bool m_hasCenter = false;
    bool m_visible = false;

    // Kąt ekranowy:
    // 0° = prawa strona ekranu,
    // dodatni kierunek = zgodnie z ruchem wskazówek zegara.
    double m_angleDeg = 0.0;

    // Rozmiar w logicznych pikselach, skalowany dla Retina.
    double m_sizePx = 180.0;
    double m_lastScale = 1.0;

    TriangleDragMode m_dragMode =
        TriangleDragMode::None;

    double m_dragOffsetX = 0.0;
    double m_dragOffsetY = 0.0;
    double m_resizeGrabOffsetPx = 0.0;

    double m_rotationGrabOffsetDeg = 0.0;
    bool m_showExactAngle = false;
};

} // namespace task