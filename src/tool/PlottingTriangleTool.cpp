#include "tool/PlottingTriangleTool.h"

extern "C" {

void GetCanvasPixLL(
    PlugIn_ViewPort* vp,
    wxPoint* pixel,
    double lat,
    double lon
);

void GetCanvasLLPix(
    PlugIn_ViewPort* vp,
    wxPoint pixel,
    double* lat,
    double* lon
);

}

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

#include <wx/log.h>

#include "tool/render/GlLabelRenderer.h"

namespace {

constexpr double kPi =
    3.14159265358979323846;

constexpr double kDefaultTriangleSizePx = 180.0;
constexpr double kMinTriangleSizePx = 100.0;
constexpr double kMaxTriangleSizePx = 420.0;

constexpr double kBaseLengthFactor = 1.45;

constexpr double kTriangleHeightFactor =
    kBaseLengthFactor * 0.5;

constexpr double kResizeHandleOffsetPx = 18.0;

double DegreesToRadians(double degrees)
{
    return degrees * kPi / 180.0;
}

double RadiansToDegrees(double radians)
{
    return radians * 180.0 / kPi;
}

double TriangleSign(
    const wxPoint& p1,
    const wxPoint& p2,
    const wxPoint& p3
)
{
    return
        static_cast<double>(p1.x - p3.x) *
            static_cast<double>(p2.y - p3.y) -
        static_cast<double>(p2.x - p3.x) *
            static_cast<double>(p1.y - p3.y);
}

bool PointInsideTriangle(
    const wxPoint& point,
    const wxPoint& a,
    const wxPoint& b,
    const wxPoint& c
)
{
    const double d1 =
        TriangleSign(point, a, b);

    const double d2 =
        TriangleSign(point, b, c);

    const double d3 =
        TriangleSign(point, c, a);

    const bool hasNegative =
        d1 < 0.0 ||
        d2 < 0.0 ||
        d3 < 0.0;

    const bool hasPositive =
        d1 > 0.0 ||
        d2 > 0.0 ||
        d3 > 0.0;

    return !(hasNegative && hasPositive);
}

void DrawFilledCircleGL(
    const wxPoint& center,
    double radius
)
{
    glBegin(GL_TRIANGLE_FAN);

    glVertex2d(
        static_cast<double>(center.x),
        static_cast<double>(center.y)
    );

    constexpr int segmentCount = 28;

    for (int i = 0; i <= segmentCount; ++i) {
        const double angle =
            2.0 * kPi *
            static_cast<double>(i) /
            static_cast<double>(segmentCount);

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

void DrawCircleOutlineGL(
    const wxPoint& center,
    double radius
)
{
    glBegin(GL_LINE_LOOP);

    constexpr int segmentCount = 28;

    for (int i = 0; i < segmentCount; ++i) {
        const double angle =
            2.0 * kPi *
            static_cast<double>(i) /
            static_cast<double>(segmentCount);

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

}

namespace task {

PlottingTriangleTool::PlottingTriangleTool()
{
    wxLogMessage("PlottingTriangleTool created");
}

PlottingTriangleTool::~PlottingTriangleTool()
{
    wxLogMessage("PlottingTriangleTool destroyed");
}

void PlottingTriangleTool::Activate()
{
    m_isActive = true;
    m_isFinished = false;
    m_visible = true;

    m_state.activeTool =
        ToolType::PlottingTriangles;

    m_state.helpMessage =
        _(
            "Drag inside the triangle to move it. "
            "Drag the round handle to rotate it. "
            "Drag the diamond handle to resize it."
        );

    if (m_showExactAngle) {
        m_state.statusMessage =
            wxString::Format(
                wxString::FromUTF8("Working edge: %06.1f°"),
                GetWorkingEdgeBearingDeg()
            );
    } else {
        m_state.statusMessage =
            _("Plotting triangle active");
    }
}

void PlottingTriangleTool::Deactivate()
{
    m_isActive = false;
    m_visible = false;

    EndDrag();

    m_state.activeTool = ToolType::None;
    m_state.helpMessage.Clear();
    m_state.statusMessage.Clear();
}

void PlottingTriangleTool::Reset()
{
    m_angleDeg = m_defaultAngleDeg;

    m_sizePx =
        kDefaultTriangleSizePx;

    if (m_hasCenter) {
        m_centerX = m_defaultCenterX;
        m_centerY = m_defaultCenterY;
        m_centerNeedsGeoUpdate = true;
    }

    EndDrag();

    m_state.statusMessage =
        _("Plotting triangle reset");
}

bool PlottingTriangleTool::OnMouseClick(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)lat;
    (void)lon;

    if (!m_isActive ||
        !m_visible ||
        !m_hasCenter) {

        return false;
    }

    m_state.currentMousePos = pixel;

    const wxPoint rotationHandle =
        GetRotationHandlePixel();

    const double handleHitRadius =
        std::max(
            14.0,
            14.0 * m_lastScale
        );

    if (IsNearPoint(
            pixel,
            rotationHandle,
            handleHitRadius
        )) {

        m_dragMode =
            TriangleDragMode::Rotate;

        const double pointerAngleDeg =
            RadiansToDegrees(
                std::atan2(
                    static_cast<double>(pixel.y) -
                        m_centerY,
                    static_cast<double>(pixel.x) -
                        m_centerX
                )
            );

        m_rotationGrabOffsetDeg =
            m_angleDeg - pointerAngleDeg;

        m_state.statusMessage =
            _("Rotating plotting triangle");

        return true;
    }

    const wxPoint resizeHandle =
    GetResizeHandlePixel();

    const double resizeHitRadius =
        std::max(
            14.0,
            14.0 * m_lastScale
        );

    if (IsNearPoint(
            pixel,
            resizeHandle,
            resizeHitRadius
        )) {

        m_dragMode =
            TriangleDragMode::Resize;

        const double currentHalfBasePx =
            m_sizePx *
            m_lastScale *
            kBaseLengthFactor *
            0.5;

        m_resizeGrabOffsetPx =
            ScreenToLocalX(pixel) -
            currentHalfBasePx;

        m_state.statusMessage =
            _("Resizing plotting triangle");

        return true;
    }

    const wxPoint pivotPoint(
        static_cast<int>(
            std::lround(m_centerX)
        ),
        static_cast<int>(
            std::lround(m_centerY)
        )
    );

    const double pivotHitRadius =
        std::max(
            14.0,
            14.0 * m_lastScale
        );

    if (IsNearPoint(
            pixel,
            pivotPoint,
            pivotHitRadius
        )) {

        m_dragMode =
            TriangleDragMode::Move;

        m_dragOffsetX =
            static_cast<double>(pixel.x) -
            m_centerX;

        m_dragOffsetY =
            static_cast<double>(pixel.y) -
            m_centerY;

        m_state.statusMessage =
            _("Moving plotting triangle");

        return true;
    }

    if (IsPointInsideTriangle(pixel)) {
        m_dragMode =
            TriangleDragMode::Move;

        m_dragOffsetX =
            static_cast<double>(pixel.x) -
            m_centerX;

        m_dragOffsetY =
            static_cast<double>(pixel.y) -
            m_centerY;

        m_state.statusMessage =
            _("Moving plotting triangle");

        return true;
    }

    return false;
}

bool PlottingTriangleTool::OnMouseMove(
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

bool PlottingTriangleTool::OnMouseDrag(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)lat;
    (void)lon;

    if (!m_isActive ||
        !m_visible ||
        m_dragMode == TriangleDragMode::None) {

        return false;
    }

    m_state.currentMousePos = pixel;

    if (m_dragMode == TriangleDragMode::Move) {
        m_centerX =
            static_cast<double>(pixel.x) -
            m_dragOffsetX;

        m_centerY =
            static_cast<double>(pixel.y) -
            m_dragOffsetY;

        m_centerNeedsGeoUpdate = true;

        return true;
    }

    if (m_dragMode ==
        TriangleDragMode::Resize) {

        const double pointerLocalX =
            ScreenToLocalX(pixel);

        const double desiredHalfBasePx =
            pointerLocalX -
            m_resizeGrabOffsetPx;

        const double denominator =
            0.5 *
            kBaseLengthFactor *
            m_lastScale;

        if (denominator <= 0.0) {
            return false;
        }

        const double requestedSizePx =
            desiredHalfBasePx /
            denominator;

        m_sizePx =
            std::max(
                kMinTriangleSizePx,
                std::min(
                    kMaxTriangleSizePx,
                    requestedSizePx
                )
            );

        m_state.statusMessage =
            wxString::Format(
                _("Triangle size: %.0f px"),
                m_sizePx
            );

        return true;
    }

    if (m_dragMode == TriangleDragMode::Rotate) {
        const double pointerAngleDeg =
            RadiansToDegrees(
                std::atan2(
                    static_cast<double>(pixel.y) -
                        m_centerY,
                    static_cast<double>(pixel.x) -
                        m_centerX
                )
            );

        m_angleDeg =
            NormalizeAngleDeg(
                pointerAngleDeg +
                m_rotationGrabOffsetDeg
            );

        if (m_showExactAngle) {
            m_state.statusMessage =
                wxString::Format(
                    wxString::FromUTF8("Working edge: %06.1f°"),
                    GetWorkingEdgeBearingDeg()
                );
        } else {
            m_state.statusMessage =
                _("Rotating plotting triangle");
        }

        return true;
    }

    return false;
}

bool PlottingTriangleTool::OnKeyPress(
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

void PlottingTriangleTool::Render(
    wxDC& dc,
    const PlugIn_ViewPort& vp
)
{
    (void)dc;
    (void)vp;
}

void PlottingTriangleTool::RenderGL(
    const PlugIn_ViewPort& vp
)
{
    RenderGL(vp, 1.0);
}

void PlottingTriangleTool::RenderGL(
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

    if (m_centerNeedsGeoUpdate || !m_hasGeoAnchor) {
        UpdateGeoAnchorFromCenter(vp);
    } else {
        UpdateCenterFromGeoAnchor(vp);
    }

    wxPoint a;
    wxPoint b;
    wxPoint c;

    GetTriangleVertices(a, b, c);

    wxPoint workingStart;
    wxPoint workingEnd;

    GetWorkingEdgePixels(
        workingStart,
        workingEnd
    );

    const double edgeDx =
        static_cast<double>(
            workingEnd.x - workingStart.x
        );

    const double edgeDy =
        static_cast<double>(
            workingEnd.y - workingStart.y
        );

    const double edgeLength =
        std::sqrt(
            edgeDx * edgeDx +
            edgeDy * edgeDy
        );

    double directionX = 1.0;
    double directionY = 0.0;

    if (edgeLength > 0.000001) {
        directionX =
            edgeDx / edgeLength;

        directionY =
            edgeDy / edgeLength;
    }

    const double extensionLength =
        420.0 * m_lastScale;

    const double centerX =
        (
            static_cast<double>(workingStart.x) +
            static_cast<double>(workingEnd.x)
        ) * 0.5;

    const double centerY =
        (
            static_cast<double>(workingStart.y) +
            static_cast<double>(workingEnd.y)
        ) * 0.5;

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

    if (m_showExactAngle) {
        glColor4ub(0, 80, 220, 95);

        glLineWidth(
            std::max(
                1.0f,
                static_cast<float>(
                    0.8 * m_lastScale
                )
            )
        );

        glBegin(GL_LINES);

        glVertex2d(
            centerX -
                directionX * extensionLength,
            centerY -
                directionY * extensionLength
        );

        glVertex2d(
            centerX +
                directionX * extensionLength,
            centerY +
                directionY * extensionLength
        );

        glEnd();
    }

    glColor4ub(255, 225, 90, 22);

    glColor4ub(35, 45, 55, 150);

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
        b.x,
        b.y
    );

    glVertex2d(
        m_centerX,
        m_centerY
    );

    glEnd();

    DrawAngularScaleGL();

    glColor4ub(35, 45, 55, 225);

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.4 * m_lastScale
            )
        )
    );

    glBegin(GL_LINE_LOOP);

    glVertex2i(a.x, a.y);
    glVertex2i(b.x, b.y);
    glVertex2i(c.x, c.y);

    glEnd();

    glColor4ub(0, 80, 220, 245);

    glLineWidth(
        std::max(
            3.0f,
            static_cast<float>(
                2.0 * m_lastScale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        workingStart.x,
        workingStart.y
    );

    glVertex2i(
        workingEnd.x,
        workingEnd.y
    );

    glEnd();

    const wxPoint moveHandle(
        static_cast<int>(
            std::lround(m_centerX)
        ),
        static_cast<int>(
            std::lround(m_centerY)
        )
    );

    const double moveRadius =
        5.0 * m_lastScale;

    glColor4ub(255, 255, 255, 210);
    DrawFilledCircleGL(
        moveHandle,
        moveRadius
    );

    glColor4ub(35, 45, 55, 240);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(m_lastScale)
        )
    );

    DrawCircleOutlineGL(
        moveHandle,
        moveRadius
    );

    const wxPoint rotationHandle =
        GetRotationHandlePixel();

    glColor4ub(35, 45, 55, 190);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(m_lastScale)
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        b.x,
        b.y
    );

    glVertex2i(
        rotationHandle.x,
        rotationHandle.y
    );

    glEnd();

    const double rotationRadius =
        9.0 * m_lastScale;

    glColor4ub(255, 255, 255, 235);
    DrawFilledCircleGL(
        rotationHandle,
        rotationRadius
    );

    glColor4ub(0, 80, 220, 255);

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.3 * m_lastScale
            )
        )
    );

    DrawCircleOutlineGL(
        rotationHandle,
        rotationRadius
    );

    const wxPoint resizeHandle =
    GetResizeHandlePixel();

    glColor4ub(35, 45, 55, 170);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(m_lastScale)
        )
    );

    glBegin(GL_LINES);

    glVertex2i(c.x, c.y);

    glVertex2i(
        resizeHandle.x,
        resizeHandle.y
    );

    glEnd();

    const double resizeRadius =
        8.0 * m_lastScale;

    glColor4ub(255, 255, 255, 235);

    glBegin(GL_QUADS);

    glVertex2d(
        resizeHandle.x,
        resizeHandle.y - resizeRadius
    );

    glVertex2d(
        resizeHandle.x + resizeRadius,
        resizeHandle.y
    );

    glVertex2d(
        resizeHandle.x,
        resizeHandle.y + resizeRadius
    );

    glVertex2d(
        resizeHandle.x - resizeRadius,
        resizeHandle.y
    );

    glEnd();

    glColor4ub(0, 80, 220, 255);

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(1.3 * m_lastScale)
        )
    );

    glBegin(GL_LINE_LOOP);

    glVertex2d(
        resizeHandle.x,
        resizeHandle.y - resizeRadius
    );

    glVertex2d(
        resizeHandle.x + resizeRadius,
        resizeHandle.y
    );

    glVertex2d(
        resizeHandle.x,
        resizeHandle.y + resizeRadius
    );

    glVertex2d(
        resizeHandle.x - resizeRadius,
        resizeHandle.y
    );

    glEnd();

    DrawAngularLabelsGL();

    DrawExactAngleLabelGL();

    glPopAttrib();
}

wxString PlottingTriangleTool::GetName() const
{
    return _("Plotting Triangle");
}

wxString PlottingTriangleTool::GetHelpText() const
{
    return m_state.helpMessage;
}

wxString PlottingTriangleTool::GetStatusText() const
{
    return m_state.statusMessage;
}

wxString PlottingTriangleTool::GetShortDescription() const
{
    return _(
        "Move and rotate a virtual plotting triangle"
    );
}

void PlottingTriangleTool::EndDrag()
{
    m_dragMode =
        TriangleDragMode::None;

    m_dragOffsetX = 0.0;
    m_dragOffsetY = 0.0;

    m_rotationGrabOffsetDeg = 0.0;
    m_resizeGrabOffsetPx = 0.0;

    if (!m_isActive) {
        return;
    }

    if (m_showExactAngle) {
        m_state.statusMessage =
            wxString::Format(
                wxString::FromUTF8("Working edge: %06.1f°"),
                GetWorkingEdgeBearingDeg()
            );
    } else {
        m_state.statusMessage =
            _("Plotting triangle active");
    }
}

bool PlottingTriangleTool::IsDragging() const
{
    return
        m_dragMode != TriangleDragMode::None;
}

bool PlottingTriangleTool::IsMoveDragging() const
{
    return
        m_dragMode ==
        TriangleDragMode::Move;
}

double PlottingTriangleTool::GetCenterX() const
{
    return m_centerX;
}

double PlottingTriangleTool::GetCenterY() const
{
    return m_centerY;
}

double PlottingTriangleTool::GetRenderScale() const
{
    return m_lastScale;
}

void PlottingTriangleTool::SetCenterPixel(
    double x,
    double y
)
{
    m_centerX = x;
    m_centerY = y;
    m_hasCenter = true;
    m_centerNeedsGeoUpdate = true;
}

void PlottingTriangleTool::SetScreenAngleDeg(
    double angleDeg
)
{
    m_angleDeg =
        NormalizeAngleDeg(angleDeg);
}

bool PlottingTriangleTool::IsVisible() const
{
    return m_visible;
}

double PlottingTriangleTool::GetScreenAngleDeg() const
{
    return m_angleDeg;
}

double PlottingTriangleTool::GetWorkingEdgeBearingDeg() const
{
    return NormalizeAngleDeg(
        m_angleDeg + 90.0
    );
}

void PlottingTriangleTool::EnsureInitialized(
    const PlugIn_ViewPort& vp
)
{
    if (m_hasCenter) {
        return;
    }

    m_centerX =
        static_cast<double>(vp.pix_width) * 0.5 +
        m_initialOffsetX * m_lastScale;

    m_centerY =
        static_cast<double>(vp.pix_height) * 0.5 +
        m_initialOffsetY * m_lastScale;

    m_defaultCenterX = m_centerX;
    m_defaultCenterY = m_centerY;

    m_angleDeg = m_defaultAngleDeg;

    m_hasCenter = true;
    UpdateGeoAnchorFromCenter(vp);
}

void PlottingTriangleTool::UpdateGeoAnchorFromCenter(
    const PlugIn_ViewPort& vp
)
{
    if (!m_hasCenter) {
        return;
    }

    PlugIn_ViewPort viewport = vp;

    const wxPoint centerPixel(
        static_cast<int>(std::lround(m_centerX)),
        static_cast<int>(std::lround(m_centerY))
    );

    double lat = 0.0;
    double lon = 0.0;

    GetCanvasLLPix(
        &viewport,
        centerPixel,
        &lat,
        &lon
    );

    if (!std::isfinite(lat) ||
        !std::isfinite(lon)) {

        return;
    }

    m_anchorLat = lat;
    m_anchorLon = lon;
    m_hasGeoAnchor = true;
    m_centerNeedsGeoUpdate = false;
}

void PlottingTriangleTool::UpdateCenterFromGeoAnchor(
    const PlugIn_ViewPort& vp
)
{
    if (!m_hasGeoAnchor) {
        return;
    }

    PlugIn_ViewPort viewport = vp;
    wxPoint centerPixel;

    GetCanvasPixLL(
        &viewport,
        &centerPixel,
        m_anchorLat,
        m_anchorLon
    );

    m_centerX =
        static_cast<double>(centerPixel.x);

    m_centerY =
        static_cast<double>(centerPixel.y);

    m_hasCenter = true;
}

wxPoint PlottingTriangleTool::LocalToScreen(
    double localX,
    double localY
) const
{
    const double angleRad =
        DegreesToRadians(m_angleDeg);

    const double cosine =
        std::cos(angleRad);

    const double sine =
        std::sin(angleRad);

    const double screenX =
        m_centerX +
        localX * cosine -
        localY * sine;

    const double screenY =
        m_centerY +
        localX * sine +
        localY * cosine;

    return wxPoint(
        static_cast<int>(
            std::lround(screenX)
        ),
        static_cast<int>(
            std::lround(screenY)
        )
    );
}

double PlottingTriangleTool::ScreenToLocalX(
    const wxPoint& point
) const
{
    const double angleRad =
        DegreesToRadians(m_angleDeg);

    const double cosine =
        std::cos(angleRad);

    const double sine =
        std::sin(angleRad);

    const double dx =
        static_cast<double>(point.x) -
        m_centerX;

    const double dy =
        static_cast<double>(point.y) -
        m_centerY;

    return
        dx * cosine +
        dy * sine;
}

void PlottingTriangleTool::GetTriangleVertices(
    wxPoint& a,
    wxPoint& b,
    wxPoint& c
) const
{
    const double baseLength =
        m_sizePx *
        m_lastScale *
        kBaseLengthFactor;

    const double halfBase =
        baseLength * 0.5;

    const double height =
        m_sizePx *
        m_lastScale *
        kTriangleHeightFactor;

    a = LocalToScreen(
        -halfBase,
        0.0
    );

    b = LocalToScreen(
        0.0,
        -height
    );

    c = LocalToScreen(
        halfBase,
        0.0
    );
}

void PlottingTriangleTool::GetWorkingEdgePixels(
    wxPoint& start,
    wxPoint& end
) const
{
    wxPoint unusedB;

    GetTriangleVertices(
        start,
        unusedB,
        end
    );
}

void PlottingTriangleTool::GetEdgePixels(
    TriangleEdge edge,
    wxPoint& start,
    wxPoint& end
) const
{
    wxPoint a;
    wxPoint b;
    wxPoint c;

    GetTriangleVertices(a, b, c);

    switch (edge) {
        case TriangleEdge::Hypotenuse:

            start = c;
            end = a;
            break;

        case TriangleEdge::LeftLeg:
            start = a;
            end = b;
            break;

        case TriangleEdge::RightLeg:
            start = b;
            end = c;
            break;
    }
}

wxPoint PlottingTriangleTool::GetRotationHandlePixel() const
{
    const double height =
        m_sizePx *
        m_lastScale *
        kTriangleHeightFactor;

    return LocalToScreen(
        0.0,
        -height - 18.0 * m_lastScale
    );
}

bool PlottingTriangleTool::IsPointInsideTriangle(
    const wxPoint& point
) const
{
    wxPoint a;
    wxPoint b;
    wxPoint c;

    GetTriangleVertices(a, b, c);

    return PointInsideTriangle(
        point,
        a,
        b,
        c
    );
}

wxPoint PlottingTriangleTool::GetResizeHandlePixel() const
{
    const double halfBase =
        m_sizePx *
        m_lastScale *
        kBaseLengthFactor *
        0.5;

    return LocalToScreen(
        halfBase +
            kResizeHandleOffsetPx *
            m_lastScale,
        0.0
    );
}

void PlottingTriangleTool::DrawAngularScaleGL() const
{
    const double halfBase =
        m_sizePx *
        m_lastScale *
        kBaseLengthFactor *
        0.5;

    const double height =
        m_sizePx *
        m_lastScale *
        kTriangleHeightFactor;

    const double radius =
        std::min(
            halfBase * 0.68,
            height * 0.78
        );

    if (radius <= 1.0) {
        return;
    }

    glColor4ub(35, 45, 55, 155);

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.8 * m_lastScale
            )
        )
    );

    glBegin(GL_LINE_STRIP);

    for (int angleDeg = 0;
         angleDeg <= 180;
         angleDeg += 2) {

        const double angleRad =
            DegreesToRadians(
                static_cast<double>(angleDeg)
            );

        const double localX =
            radius * std::cos(angleRad);

        const double localY =
            -radius * std::sin(angleRad);

        const wxPoint point =
            LocalToScreen(
                localX,
                localY
            );

        glVertex2i(
            point.x,
            point.y
        );
    }

    glEnd();

    int minorStepDeg = 5;

    if (m_sizePx >= 320.0) {
        minorStepDeg = 1;
    } else if (m_sizePx >= 220.0) {
        minorStepDeg = 2;
    }

    glBegin(GL_LINES);

    for (int angleDeg = 0;
         angleDeg <= 180;
         angleDeg += minorStepDeg) {

        const bool mainTick =
            angleDeg % 30 == 0;

        const bool majorTick =
            angleDeg % 10 == 0;

        const bool mediumTick =
            angleDeg % 5 == 0;

        double tickLength = 4.0;

        if (mediumTick) {
            tickLength = 6.0;
        }

        if (majorTick) {
            tickLength = 11.0;
        }

        if (mainTick) {
            tickLength = 15.0;
        }

        tickLength *= m_lastScale;

        const double angleRad =
            DegreesToRadians(
                static_cast<double>(angleDeg)
            );

        const double outerX =
            radius * std::cos(angleRad);

        const double outerY =
            -radius * std::sin(angleRad);

        const double innerRadius =
            std::max(
                0.0,
                radius - tickLength
            );

        const double innerX =
            innerRadius *
            std::cos(angleRad);

        const double innerY =
            -innerRadius *
            std::sin(angleRad);

        const wxPoint outerPoint =
            LocalToScreen(
                outerX,
                outerY
            );

        const wxPoint innerPoint =
            LocalToScreen(
                innerX,
                innerY
            );

        glVertex2i(
            innerPoint.x,
            innerPoint.y
        );

        glVertex2i(
            outerPoint.x,
            outerPoint.y
        );
    }

    glEnd();
}

bool PlottingTriangleTool::IsNearPoint(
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

double PlottingTriangleTool::NormalizeAngleDeg(
    double angleDeg
)
{
    angleDeg =
        std::fmod(angleDeg, 360.0);

    if (angleDeg < 0.0) {
        angleDeg += 360.0;
    }

    return angleDeg;
}

void PlottingTriangleTool::SetShowExactAngle(
    bool show
)
{
    m_showExactAngle = show;

    if (!m_isActive) {
        return;
    }

    if (m_showExactAngle) {
        m_state.statusMessage =
            wxString::Format(
                wxString::FromUTF8("Working edge: %06.1f°"),
                GetWorkingEdgeBearingDeg()
            );
    } else {
        m_state.statusMessage =
            _("Plotting triangle active");
    }
}

void PlottingTriangleTool::SetInitialPlacement(
    double offsetX,
    double offsetY,
    double angleDeg
)
{
    m_initialOffsetX = offsetX;
    m_initialOffsetY = offsetY;
    m_defaultAngleDeg = NormalizeAngleDeg(angleDeg);

    if (!m_hasCenter) {
        m_angleDeg = m_defaultAngleDeg;
    }
}

void PlottingTriangleTool::SnapEdgeTo(
    const PlottingTriangleTool& reference,
    TriangleEdge ownEdge,
    TriangleEdge referenceEdge
)
{
    if (!m_hasCenter ||
        !reference.m_hasCenter) {

        return;
    }

    wxPoint referenceStart;
    wxPoint referenceEnd;

    reference.GetEdgePixels(
        referenceEdge,
        referenceStart,
        referenceEnd
    );

    wxPoint ownStart;
    wxPoint ownEnd;

    GetEdgePixels(
        ownEdge,
        ownStart,
        ownEnd
    );

    const double referenceDx =
        static_cast<double>(
            referenceEnd.x - referenceStart.x
        );

    const double referenceDy =
        static_cast<double>(
            referenceEnd.y - referenceStart.y
        );

    const double ownDx =
        static_cast<double>(
            ownEnd.x - ownStart.x
        );

    const double ownDy =
        static_cast<double>(
            ownEnd.y - ownStart.y
        );

    const double referenceLength =
        std::sqrt(
            referenceDx * referenceDx +
            referenceDy * referenceDy
        );

    const double ownLength =
        std::sqrt(
            ownDx * ownDx +
            ownDy * ownDy
        );

    if (referenceLength < 1.0 ||
        ownLength < 1.0) {

        return;
    }

    const double referenceAngle =
        std::atan2(
            referenceDy,
            referenceDx
        );

    const double ownAngle =
        std::atan2(
            ownDy,
            ownDx
        );

    double rotationDelta =
        referenceAngle +
        DegreesToRadians(180.0) -
        ownAngle;

    while (rotationDelta > DegreesToRadians(180.0)) {
        rotationDelta -= DegreesToRadians(360.0);
    }

    while (rotationDelta < DegreesToRadians(-180.0)) {
        rotationDelta += DegreesToRadians(360.0);
    }

    m_angleDeg =
        NormalizeAngleDeg(
            m_angleDeg +
            RadiansToDegrees(rotationDelta)
        );

    GetEdgePixels(
        ownEdge,
        ownStart,
        ownEnd
    );

    const double ux =
        referenceDx / referenceLength;

    const double uy =
        referenceDy / referenceLength;

    const double referenceMidX =
        (
            static_cast<double>(referenceStart.x) +
            static_cast<double>(referenceEnd.x)
        ) * 0.5;

    const double referenceMidY =
        (
            static_cast<double>(referenceStart.y) +
            static_cast<double>(referenceEnd.y)
        ) * 0.5;

    const double ownMidX =
        (
            static_cast<double>(ownStart.x) +
            static_cast<double>(ownEnd.x)
        ) * 0.5;

    const double ownMidY =
        (
            static_cast<double>(ownStart.y) +
            static_cast<double>(ownEnd.y)
        ) * 0.5;

    const double alongEdge =
        (
            ownMidX - referenceMidX
        ) * ux +
        (
            ownMidY - referenceMidY
        ) * uy;

    const double targetMidX =
        referenceMidX +
        alongEdge * ux;

    const double targetMidY =
        referenceMidY +
        alongEdge * uy;

    m_centerX +=
        targetMidX - ownMidX;

    m_centerY +=
        targetMidY - ownMidY;

    m_centerNeedsGeoUpdate = true;

    m_state.statusMessage =
        _("Plotting triangles aligned");
}

void PlottingTriangleTool::SnapWorkingEdgeTo(
    const PlottingTriangleTool& reference
)
{
    if (!m_hasCenter ||
        !reference.m_hasCenter) {

        return;
    }

    const TriangleEdge edges[] = {
        TriangleEdge::Hypotenuse,
        TriangleEdge::LeftLeg,
        TriangleEdge::RightLeg
    };

    TriangleEdge bestOwnEdge =
        TriangleEdge::Hypotenuse;

    TriangleEdge bestReferenceEdge =
        TriangleEdge::Hypotenuse;

    double bestScore = 1.0e30;
    bool found = false;

    const double scale =
        std::max(
            1.0,
            std::max(
                m_lastScale,
                reference.m_lastScale
            )
        );

    const double maxDistance =
        12.0 * scale;

    for (TriangleEdge referenceEdge : edges) {
        wxPoint referenceStart;
        wxPoint referenceEnd;

        reference.GetEdgePixels(
            referenceEdge,
            referenceStart,
            referenceEnd
        );

        const double rdx =
            static_cast<double>(
                referenceEnd.x - referenceStart.x
            );

        const double rdy =
            static_cast<double>(
                referenceEnd.y - referenceStart.y
            );

        const double rlen =
            std::sqrt(
                rdx * rdx +
                rdy * rdy
            );

        if (rlen < 1.0) {
            continue;
        }

        const double rmidX =
            (
                static_cast<double>(referenceStart.x) +
                static_cast<double>(referenceEnd.x)
            ) * 0.5;

        const double rmidY =
            (
                static_cast<double>(referenceStart.y) +
                static_cast<double>(referenceEnd.y)
            ) * 0.5;

        const double ux = rdx / rlen;
        const double uy = rdy / rlen;

        const double nx = -uy;
        const double ny = ux;

        for (TriangleEdge ownEdge : edges) {
            wxPoint ownStart;
            wxPoint ownEnd;

            GetEdgePixels(
                ownEdge,
                ownStart,
                ownEnd
            );

            const double odx =
                static_cast<double>(
                    ownEnd.x - ownStart.x
                );

            const double ody =
                static_cast<double>(
                    ownEnd.y - ownStart.y
                );

            const double olen =
                std::sqrt(
                    odx * odx +
                    ody * ody
                );

            if (olen < 1.0) {
                continue;
            }

            double cosine =
                (
                    rdx * odx +
                    rdy * ody
                ) /
                (
                    rlen * olen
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
                RadiansToDegrees(
                    std::acos(cosine)
                );

            const double angleError =
                std::fabs(
                    180.0 - angleDeg
                );

            if (angleError > 2.0) {
                continue;
            }

            const double ownMidX =
                (
                    static_cast<double>(ownStart.x) +
                    static_cast<double>(ownEnd.x)
                ) * 0.5;

            const double ownMidY =
                (
                    static_cast<double>(ownStart.y) +
                    static_cast<double>(ownEnd.y)
                ) * 0.5;

            const double lineDistance =
                std::fabs(
                    (
                        ownMidX - rmidX
                    ) * nx +
                    (
                        ownMidY - rmidY
                    ) * ny
                );

            if (lineDistance > maxDistance) {
                continue;
            }

            const double score =
                lineDistance +
                angleError * scale * 2.0;

            if (score < bestScore) {
                bestScore = score;
                bestOwnEdge = ownEdge;
                bestReferenceEdge = referenceEdge;
                found = true;
            }
        }
    }

    if (!found) {
        return;
    }

    SnapEdgeTo(
        reference,
        bestOwnEdge,
        bestReferenceEdge
    );
}

void PlottingTriangleTool::DrawAngularLabelsGL() const
{
    const double halfBase =
        m_sizePx *
        m_lastScale *
        kBaseLengthFactor *
        0.5;

    const double height =
        m_sizePx *
        m_lastScale *
        kTriangleHeightFactor;

    const double scaleRadius =
        std::min(
            halfBase * 0.68,
            height * 0.78
        );

    if (scaleRadius <= 1.0) {
        return;
    }

    static const int compactPositions[] = {
        0,
        30,
        60,
        90,
        120,
        150,
        180
    };

    static const int normalPositions[] = {
        0,
        20,
        40,
        60,
        90,
        120,
        140,
        160,
        180
    };

    static const int densePositions[] = {
        0,
        10,
        20,
        30,
        40,
        50,
        60,
        70,
        80,
        90,
        100,
        110,
        120,
        130,
        140,
        150,
        160,
        170,
        180
    };

    const bool compact =
        m_sizePx < 150.0;

    const bool dense =
        m_sizePx >= 260.0;

    const int* positions =
        dense
            ? densePositions
            : (
                compact
                    ? compactPositions
                    : normalPositions
            );

    const std::size_t positionCount =
        dense
            ? sizeof(densePositions) /
                sizeof(densePositions[0])
            : (
                compact
                    ? sizeof(compactPositions) /
                        sizeof(compactPositions[0])
                    : sizeof(normalPositions) /
                        sizeof(normalPositions[0])
            );

    const double sizeFactor =
        std::max(
            0.68,
            std::min(
                1.0,
                m_sizePx /
                    kDefaultTriangleSizePx
            )
        );

    const double labelScale =
        (
            dense
                ? 0.60
                : 0.72
        ) *
        m_lastScale *
        sizeFactor;

    const double inset =
        (
            dense
                ? 30.0
                : (
                    compact
                        ? 18.0
                        : 24.0
                )
        ) * m_lastScale;

    const double labelRadius =
        std::max(
            14.0 * m_lastScale,
            scaleRadius - inset
        );

    for (std::size_t index = 0;
         index < positionCount;
         ++index) {

        const int positionDeg =
            positions[index];

        const int displayedValue =
            positionDeg <= 90
                ? positionDeg
                : 180 - positionDeg;

        const double angleRad =
            DegreesToRadians(
                static_cast<double>(
                    positionDeg
                )
            );

        double localX =
            labelRadius *
            std::cos(angleRad);

        double localY =
            -labelRadius *
            std::sin(angleRad);

        if (positionDeg == 0 ||
            positionDeg == 180) {

            localY -=
                9.0 * m_lastScale;
        }

        const wxPoint anchor =
            LocalToScreen(
                localX,
                localY
            );

        const wxString text =
            wxString::Format(
                "%d",
                displayedValue
            );

        int offsetX = 0;
        int offsetY = 0;

        if (positionDeg == 0) {
            offsetX = 3;
            offsetY = -2;
        } else if (positionDeg == 180) {
            offsetX = -3;
            offsetY = -2;
        } else if (positionDeg == 90) {
            offsetY = 2;
        }

        GlLabelRenderer::DrawLabelGL(
            anchor,
            text,
            labelScale,
            wxColour(0, 20, 30),
            offsetX + 1,
            offsetY + 1,
            LabelHorizontalAlign::Center,
            LabelVerticalAlign::Center,
            false,
            wxColour(0, 20, 30)
        );

        GlLabelRenderer::DrawLabelGL(
            anchor,
            text,
            labelScale,
            wxColour(245, 250, 255),
            offsetX,
            offsetY,
            LabelHorizontalAlign::Center,
            LabelVerticalAlign::Center,
            false,
            wxColour(245, 250, 255)
        );
    }
}

void PlottingTriangleTool::DrawExactAngleLabelGL() const
{
    if (!m_showExactAngle) {
        return;
    }

    const wxString text =
        wxString::Format(
            wxString::FromUTF8("Working edge: %06.1f°"),
            GetWorkingEdgeBearingDeg()
        );

    const wxPoint anchor =
        LocalToScreen(
            0.0,
            20.0 * m_lastScale
        );

    const double labelScale =
        std::max(
            0.85,
            0.75 * m_lastScale
        );

    GlLabelRenderer::DrawLabelGL(
        anchor,
        text,
        labelScale,
        wxColour(245, 250, 255),
        -55,
        -4,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        true,
        wxColour(0, 25, 40)
    );
}

}
