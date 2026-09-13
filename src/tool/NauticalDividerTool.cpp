#include "tool/NauticalDividerTool.h"

#include "navigation/NavigationEngine.h"
#include "navigation/GeoPoint.h"
#include "tool/render/GlLabelRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

#include <wx/log.h>

namespace {

constexpr double kPi =
    3.14159265358979323846;

}

namespace task {

NauticalDividerTool::NauticalDividerTool()
{
    wxLogMessage("NauticalDividerTool created");
}

NauticalDividerTool::~NauticalDividerTool()
{
    wxLogMessage("NauticalDividerTool destroyed");
}

void NauticalDividerTool::Activate()
{
    m_isActive = true;
    m_isFinished = false;
    m_visible = true;

    m_state.activeTool =
        ToolType::NauticalDivider;

    m_state.helpMessage =
        _(
            "Drag either endpoint to change the opening. "
            "Drag the center to move the divider."
        );

    m_state.statusMessage =
        _("Nautical divider active");
}

void NauticalDividerTool::Deactivate()
{
    m_isActive = false;
    m_visible = false;

    EndDrag();

    m_state.activeTool =
        ToolType::None;

    m_state.helpMessage.Clear();
    m_state.statusMessage.Clear();
}

void NauticalDividerTool::Reset()
{

    m_hasInitialPosition = false;
    m_hasGeoGeometry = false;
    m_pixelGeometryDirty = false;

    EndDrag();

    m_state.statusMessage =
        _("Nautical divider reset");
}

bool NauticalDividerTool::OnMouseClick(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)lat;
    (void)lon;

    if (!m_isActive ||
        !m_visible ||
        !m_hasInitialPosition) {

        return false;
    }

    m_state.currentMousePos = pixel;

    const wxPoint rotationHandle =
        GetRotationHandlePixel();

        const double rotationHitRadius =
            std::max(
                14.0,
                14.0 * m_lastScale
            );

        if (IsNearPoint(
                pixel,
                rotationHandle,
                rotationHitRadius
            )) {

        const wxPoint center =
            GetCenterPixel();

        m_rotationCenterX =
            static_cast<double>(center.x);

        m_rotationCenterY =
            static_cast<double>(center.y);

        const double dividerDx =
            static_cast<double>(
                m_secondPoint.x - m_firstPoint.x
            );

        const double dividerDy =
            static_cast<double>(
                m_secondPoint.y - m_firstPoint.y
            );

        m_rotationHalfLengthPx =
            0.5 * std::hypot(
                dividerDx,
                dividerDy
            );

        const double currentDividerAngleRad =
            std::atan2(
                dividerDy,
                dividerDx
            );

        const double pointerAngleRad =
            std::atan2(
                static_cast<double>(pixel.y) -
                    m_rotationCenterY,
                static_cast<double>(pixel.x) -
                    m_rotationCenterX
            );

        m_rotationGrabOffsetRad =
            currentDividerAngleRad -
            pointerAngleRad;

        m_dragMode =
            DividerDragMode::RotateWholeDivider;

        m_state.statusMessage =
            _("Rotating nautical divider");

        return true;
    }

    const double endpointHitRadius =
        std::max(
            14.0,
            14.0 * m_lastScale
        );

    const double centerHitRadius =
        std::max(
            12.0,
            12.0 * m_lastScale
        );

    if (IsNearPoint(
            pixel,
            m_firstPoint,
            endpointHitRadius
        )) {

        m_dragMode =
            DividerDragMode::MoveFirstPoint;

        m_state.statusMessage =
            _("Moving first divider point");

        return true;
    }

    if (IsNearPoint(
            pixel,
            m_secondPoint,
            endpointHitRadius
        )) {

        m_dragMode =
            DividerDragMode::MoveSecondPoint;

        m_state.statusMessage =
            _("Moving second divider point");

        return true;
    }

    const wxPoint center =
        GetCenterPixel();

    if (IsNearPoint(
            pixel,
            center,
            centerHitRadius
        )) {

        m_dragMode =
            DividerDragMode::MoveWholeDivider;

        m_lastDragPixel = pixel;

        m_state.statusMessage =
            _("Moving nautical divider");

        return true;
    }

    return false;
}

bool NauticalDividerTool::OnMouseMove(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)lat;
    (void)lon;

    if (!m_isActive || !m_visible) {
        return false;
    }

    m_state.currentMousePos = pixel;
    return false;
}

bool NauticalDividerTool::OnMouseDrag(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)lat;
    (void)lon;

    if (!m_isActive ||
        !m_visible ||
        m_dragMode == DividerDragMode::None) {

        return false;
    }

    m_state.currentMousePos = pixel;

    switch (m_dragMode) {
        case DividerDragMode::MoveFirstPoint:
            m_firstPoint = pixel;
            m_pixelGeometryDirty = true;
            return true;

        case DividerDragMode::MoveSecondPoint:
            m_secondPoint = pixel;
            m_pixelGeometryDirty = true;
            return true;

        case DividerDragMode::MoveWholeDivider: {
            const wxPoint delta =
                pixel - m_lastDragPixel;

            m_firstPoint += delta;
            m_secondPoint += delta;

            m_pixelGeometryDirty = true;

            m_lastDragPixel = pixel;
            return true;
        }

        case DividerDragMode::RotateWholeDivider: {
            if (m_rotationHalfLengthPx <= 0.000001) {
                return false;
            }

            const double pointerAngleRad =
                std::atan2(
                    static_cast<double>(pixel.y) -
                        m_rotationCenterY,
                    static_cast<double>(pixel.x) -
                        m_rotationCenterX
                );

            const double dividerAngleRad =
                pointerAngleRad +
                m_rotationGrabOffsetRad;

            const double dx =
                std::cos(dividerAngleRad) *
                m_rotationHalfLengthPx;

            const double dy =
                std::sin(dividerAngleRad) *
                m_rotationHalfLengthPx;

            m_firstPoint = wxPoint(
                static_cast<int>(
                    std::lround(
                        m_rotationCenterX - dx
                    )
                ),
                static_cast<int>(
                    std::lround(
                        m_rotationCenterY - dy
                    )
                )
            );

            m_secondPoint = wxPoint(
                static_cast<int>(
                    std::lround(
                        m_rotationCenterX + dx
                    )
                ),
                static_cast<int>(
                    std::lround(
                        m_rotationCenterY + dy
                    )
                )
            );

            m_pixelGeometryDirty = true;

            m_state.statusMessage =
                _("Rotating nautical divider");

            return true;
        }

        case DividerDragMode::None:
        default:
            return false;
    }
}

bool NauticalDividerTool::OnKeyPress(
    int keyCode
)
{
    if (keyCode != WXK_DELETE &&
        keyCode != WXK_BACK) {

        return false;
    }

    Reset();
    return true;
}

void NauticalDividerTool::Render(
    wxDC& dc,
    const PlugIn_ViewPort& vp
)
{
    (void)dc;
    (void)vp;
}

void NauticalDividerTool::RenderGL(
    const PlugIn_ViewPort& vp
)
{
    RenderGL(vp, 1.0);
}

void NauticalDividerTool::RenderGL(
    const PlugIn_ViewPort& vp,
    double scale
)
{
    if (!m_isActive || !m_visible) {
        return;
    }

    m_lastScale =
        std::max(1.0, scale);

    EnsureInitialized(vp);

    if (m_pixelGeometryDirty) {
        SyncGeoFromPixels(vp);
    } else {
        SyncPixelsFromGeo(vp);
    }

    const wxPoint center =
        GetCenterPixel();

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_LINE_BIT |
        GL_CURRENT_BIT |
        GL_POINT_BIT
    );

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    const wxPoint hinge =
        GetRotationHandlePixel();

    glColor4ub(45, 55, 65, 235);

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.6 * m_lastScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        hinge.x,
        hinge.y
    );

    glVertex2i(
        m_firstPoint.x,
        m_firstPoint.y
    );

    glVertex2i(
        hinge.x,
        hinge.y
    );

    glVertex2i(
        m_secondPoint.x,
        m_secondPoint.y
    );

    glEnd();

    glColor4ub(0, 80, 220, 105);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.8 * m_lastScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        m_firstPoint.x,
        m_firstPoint.y
    );

    glVertex2i(
        m_secondPoint.x,
        m_secondPoint.y
    );

    glEnd();

    const double crossHalfSize =
        4.5 * m_lastScale;

    const double pointRadius =
        1.8 * m_lastScale;

    glColor4ub(0, 80, 220, 255);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                1.0 * m_lastScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2d(
        m_firstPoint.x - crossHalfSize,
        m_firstPoint.y
    );
    glVertex2d(
        m_firstPoint.x + crossHalfSize,
        m_firstPoint.y
    );

    glVertex2d(
        m_firstPoint.x,
        m_firstPoint.y - crossHalfSize
    );
    glVertex2d(
        m_firstPoint.x,
        m_firstPoint.y + crossHalfSize
    );

    glVertex2d(
        m_secondPoint.x - crossHalfSize,
        m_secondPoint.y
    );
    glVertex2d(
        m_secondPoint.x + crossHalfSize,
        m_secondPoint.y
    );

    glVertex2d(
        m_secondPoint.x,
        m_secondPoint.y - crossHalfSize
    );
    glVertex2d(
        m_secondPoint.x,
        m_secondPoint.y + crossHalfSize
    );

    glEnd();

    glColor4ub(0, 45, 130, 255);

    DrawFilledCircleGL(
        m_firstPoint,
        pointRadius
    );

    DrawFilledCircleGL(
        m_secondPoint,
        pointRadius
    );

    const double centerRadius =
        7.0 * m_lastScale;

    glColor4ub(255, 215, 70, 235);

    DrawFilledCircleGL(
        center,
        centerRadius
    );

    glColor4ub(45, 55, 65, 255);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                1.0 * m_lastScale
            )
        )
    );

    DrawCircleOutlineGL(
        center,
        centerRadius
    );

    const wxPoint rotationHandle =
        GetRotationHandlePixel();

    const double handleDx =
        static_cast<double>(
            rotationHandle.x - center.x
        );

    const double handleDy =
        static_cast<double>(
            rotationHandle.y - center.y
        );

    glColor4ub(0, 80, 220, 145);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.8 * m_lastScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        center.x,
        center.y
    );

    glVertex2i(
        rotationHandle.x,
        rotationHandle.y
    );

    glEnd();

    const double rotationHandleRadius =
        7.0 * m_lastScale;

    glColor4ub(255, 255, 255, 235);

    DrawFilledCircleGL(
        rotationHandle,
        rotationHandleRadius
    );

    glColor4ub(0, 80, 220, 255);

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.2 * m_lastScale
            )
        )
    );

    DrawCircleOutlineGL(
        rotationHandle,
        rotationHandleRadius
    );

    glPopAttrib();

    if (m_showMeasurementLabel) {
        const double distanceNm =
            GetMeasuredDistanceNm(vp);

        DrawMeasurementLabelGL(
            center,
            distanceNm,
            scale
        );
    }
}

wxString NauticalDividerTool::GetName() const
{
    return _("Nautical Divider");
}

wxString NauticalDividerTool::GetHelpText() const
{
    return m_state.helpMessage;
}

wxString NauticalDividerTool::GetStatusText() const
{
    return m_state.statusMessage;
}

wxString NauticalDividerTool::GetShortDescription() const
{
    return _(
        "Measure and transfer distances on the chart"
    );
}

bool NauticalDividerTool::IsVisible() const
{
    return m_visible;
}

bool NauticalDividerTool::IsDragging() const
{
    return
        m_dragMode != DividerDragMode::None;
}

void NauticalDividerTool::EndDrag()
{
    m_dragMode =
        DividerDragMode::None;

    m_lastDragPixel =
        wxPoint();

    m_rotationCenterX = 0.0;
    m_rotationCenterY = 0.0;

    m_rotationHalfLengthPx = 0.0;
    m_rotationGrabOffsetRad = 0.0;

    if (m_isActive) {
        m_state.statusMessage =
            _("Nautical divider active");
    }
}

void NauticalDividerTool::SetMeasurementLabelVisible(
    bool visible
)
{
    m_showMeasurementLabel = visible;
}

double NauticalDividerTool::GetMeasuredDistanceNm(
    const PlugIn_ViewPort& vp
) const
{
    if (!m_hasInitialPosition) {
        return 0.0;
    }

    if (
        m_hasGeoGeometry &&
        !m_pixelGeometryDirty
    ) {
        return NavigationEngine::DistanceNm(
            m_firstGeo,
            m_secondGeo
        );
    }

    PlugIn_ViewPort mutableVp = vp;

    double firstLat = 0.0;
    double firstLon = 0.0;

    double secondLat = 0.0;
    double secondLon = 0.0;

    GetCanvasLLPix(
        &mutableVp,
        m_firstPoint,
        &firstLat,
        &firstLon
    );

    GetCanvasLLPix(
        &mutableVp,
        m_secondPoint,
        &secondLat,
        &secondLon
    );

    return NavigationEngine::DistanceNm(
        GeoPoint(firstLat, firstLon),
        GeoPoint(secondLat, secondLon)
    );
}

void NauticalDividerTool::SyncGeoFromPixels(
    const PlugIn_ViewPort& vp
)
{
    PlugIn_ViewPort mutableVp =
        vp;

    double firstLat = 0.0;
    double firstLon = 0.0;

    double secondLat = 0.0;
    double secondLon = 0.0;

    GetCanvasLLPix(
        &mutableVp,
        m_firstPoint,
        &firstLat,
        &firstLon
    );

    GetCanvasLLPix(
        &mutableVp,
        m_secondPoint,
        &secondLat,
        &secondLon
    );

    m_firstGeo =
        GeoPoint(
            firstLat,
            firstLon
        );

    m_secondGeo =
        GeoPoint(
            secondLat,
            secondLon
        );

    m_hasGeoGeometry =
        true;

    m_pixelGeometryDirty =
        false;
}

void NauticalDividerTool::SyncPixelsFromGeo(
    const PlugIn_ViewPort& vp
)
{
    if (!m_hasGeoGeometry) {
        return;
    }

    PlugIn_ViewPort mutableVp =
        vp;

    GetCanvasPixLL(
        &mutableVp,
        &m_firstPoint,
        m_firstGeo.lat,
        m_firstGeo.lon
    );

    GetCanvasPixLL(
        &mutableVp,
        &m_secondPoint,
        m_secondGeo.lat,
        m_secondGeo.lon
    );
}

void NauticalDividerTool::EnsureInitialized(
    const PlugIn_ViewPort& vp
)
{
    if (m_hasInitialPosition) {
        return;
    }

    const int centerX =
        vp.pix_width / 2;

    const int centerY =
        vp.pix_height / 2;

    const int halfOpening =
        static_cast<int>(
            std::lround(
                70.0 * m_lastScale
            )
        );

    m_firstPoint =
        wxPoint(
            centerX - halfOpening,
            centerY
        );

    m_secondPoint =
        wxPoint(
            centerX + halfOpening,
            centerY
        );

    m_defaultFirstPoint =
        m_firstPoint;

    m_defaultSecondPoint =
        m_secondPoint;

    SyncGeoFromPixels(vp);

    m_defaultFirstGeo =
        m_firstGeo;

    m_defaultSecondGeo =
        m_secondGeo;

    m_hasInitialPosition = true;
}

wxPoint NauticalDividerTool::GetCenterPixel() const
{
    return wxPoint(
        static_cast<int>(
            std::lround(
                (
                    static_cast<double>(
                        m_firstPoint.x
                    ) +
                    static_cast<double>(
                        m_secondPoint.x
                    )
                ) * 0.5
            )
        ),
        static_cast<int>(
            std::lround(
                (
                    static_cast<double>(
                        m_firstPoint.y
                    ) +
                    static_cast<double>(
                        m_secondPoint.y
                    )
                ) * 0.5
            )
        )
    );
}

wxPoint NauticalDividerTool::GetRotationHandlePixel() const
{
    const wxPoint center =
        GetCenterPixel();

    const double dx =
        static_cast<double>(
            m_secondPoint.x - m_firstPoint.x
        );

    const double dy =
        static_cast<double>(
            m_secondPoint.y - m_firstPoint.y
        );

    const double length =
        std::hypot(dx, dy);

    double normalX = 0.0;
    double normalY = -1.0;

    if (length > 0.000001) {

        normalX = -dy / length;
        normalY = dx / length;
    }

    const double handleOffset =
        std::clamp(
            0.40 * length,
            28.0 * m_lastScale,
            80.0 * m_lastScale
        );

    return wxPoint(
        static_cast<int>(
            std::lround(
                static_cast<double>(center.x) +
                normalX * handleOffset
            )
        ),
        static_cast<int>(
            std::lround(
                static_cast<double>(center.y) +
                normalY * handleOffset
            )
        )
    );
}

bool NauticalDividerTool::IsNearPoint(
    const wxPoint& first,
    const wxPoint& second,
    double radius
) const
{
    const double dx =
        static_cast<double>(
            first.x - second.x
        );

    const double dy =
        static_cast<double>(
            first.y - second.y
        );

    return
        dx * dx + dy * dy <=
        radius * radius;
}

void NauticalDividerTool::DrawFilledCircleGL(
    const wxPoint& center,
    double radius
) const
{
    glBegin(GL_TRIANGLE_FAN);

    glVertex2i(
        center.x,
        center.y
    );

    constexpr int segmentCount = 28;

    for (int i = 0;
         i <= segmentCount;
         ++i) {

        const double angle =
            2.0 *
            kPi *
            static_cast<double>(i) /
            static_cast<double>(
                segmentCount
            );

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

void NauticalDividerTool::DrawCircleOutlineGL(
    const wxPoint& center,
    double radius
) const
{
    glBegin(GL_LINE_LOOP);

    constexpr int segmentCount = 28;

    for (int i = 0;
         i < segmentCount;
         ++i) {

        const double angle =
            2.0 *
            kPi *
            static_cast<double>(i) /
            static_cast<double>(
                segmentCount
            );

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

void NauticalDividerTool::DrawMeasurementLabelGL(
    const wxPoint& anchor,
    double distanceNm,
    double scale
) const
{
    if (!std::isfinite(distanceNm)) {
        return;
    }

    const wxString text =
        wxString::Format(
            "%.2f NM",
            distanceNm
        );

    constexpr int offsetX = 12;
    constexpr int offsetY = -12;

    GlLabelRenderer::DrawLabelGL(
        anchor,
        text,
        scale,
        wxColour(0, 30, 45),
        offsetX + 1,
        offsetY + 1,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        false,
        wxColour(0, 30, 45)
    );

    GlLabelRenderer::DrawLabelGL(
        anchor,
        text,
        scale,
        wxColour(0, 80, 220),
        offsetX,
        offsetY,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        false,
        wxColour(245, 250, 255)
    );
}

}
