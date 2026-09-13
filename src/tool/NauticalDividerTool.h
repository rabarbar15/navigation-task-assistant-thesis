#pragma once

#include "tool/Tool.h"
#include "ocpn_plugin.h"
#include "navigation/GeoPoint.h"

#include <wx/gdicmn.h>

namespace task {

enum class DividerDragMode {
    None,
    MoveFirstPoint,
    MoveSecondPoint,
    MoveWholeDivider,
    RotateWholeDivider
};

class NauticalDividerTool : public Tool {
public:
    NauticalDividerTool();
    ~NauticalDividerTool() override;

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

    bool IsVisible() const;
    bool IsDragging() const;

    void EndDrag();

    void SetMeasurementLabelVisible(bool visible);

    double GetMeasuredDistanceNm(
        const PlugIn_ViewPort& vp
    ) const;

private:
    void EnsureInitialized(
        const PlugIn_ViewPort& vp
    );

    void SyncGeoFromPixels(
        const PlugIn_ViewPort& vp
    );

    void SyncPixelsFromGeo(
        const PlugIn_ViewPort& vp
    );

    wxPoint GetCenterPixel() const;
    wxPoint GetRotationHandlePixel() const;

    bool IsNearPoint(
        const wxPoint& first,
        const wxPoint& second,
        double radius
    ) const;

    void DrawFilledCircleGL(
        const wxPoint& center,
        double radius
    ) const;

    void DrawCircleOutlineGL(
        const wxPoint& center,
        double radius
    ) const;

    void DrawMeasurementLabelGL(
        const wxPoint& anchor,
        double distanceNm,
        double scale
    ) const;

private:
    wxPoint m_firstPoint;
    wxPoint m_secondPoint;

    wxPoint m_defaultFirstPoint;
    wxPoint m_defaultSecondPoint;

    // Geographic positions are the source of truth once
    // the divider has been initialized.
    GeoPoint m_firstGeo;
    GeoPoint m_secondGeo;

    GeoPoint m_defaultFirstGeo;
    GeoPoint m_defaultSecondGeo;

    bool m_hasGeoGeometry = false;

    // True while interaction changed screen pixels and
    // geographic coordinates still need to be synchronized.
    bool m_pixelGeometryDirty = false;

    bool m_hasInitialPosition = false;
    bool m_visible = false;

    DividerDragMode m_dragMode =
        DividerDragMode::None;

    wxPoint m_lastDragPixel;

    double m_lastScale = 1.0;

    bool m_showMeasurementLabel = false;
    double m_rotationCenterX = 0.0;
    double m_rotationCenterY = 0.0;

    double m_rotationHalfLengthPx = 0.0;
    double m_rotationGrabOffsetRad = 0.0;
};

} // namespace task