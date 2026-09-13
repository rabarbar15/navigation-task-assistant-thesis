#include "tool/BearingLineTool.h"

#include "navigation/NavigationEngine.h"
#include "tool/render/GlLabelRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi =
    3.14159265358979323846;

double DegreesToRadians(double degrees)
{
    return degrees * kPi / 180.0;
}

double RadiansToDegrees(double radians)
{
    return radians * 180.0 / kPi;
}

}

namespace task {

void BearingLineTool::Activate()
{
    m_isActive = true;
    m_isFinished = false;

    m_state.activeTool =
        ToolType::BearingLine;

    m_state.statusMessage =
        _("Bearing Line active");

    m_state.helpMessage =
        _("Click an object, then select the line direction.");
}

void BearingLineTool::Deactivate()
{
    m_isActive = false;

    if (m_phase != BearingLinePhase::Finished) {
        m_phase =
            BearingLinePhase::Inactive;

        m_hasPreviewEnd = false;
    }

    m_state.activeTool =
        ToolType::None;

    m_state.statusMessage.Clear();
    m_state.helpMessage.Clear();
}

void BearingLineTool::Reset()
{
    ClearLine();
    ClearLockedOrigin();

    m_origin = GeoPoint{};
    m_originLabel.Clear();
    m_hasOrigin = false;

    m_phase =
        BearingLinePhase::Inactive;

    m_state.Reset();
}

bool BearingLineTool::StartInteractivePlotting()
{
    if (!m_isActive) {
        return false;
    }

    ClearLine();

    if (m_hasLockedOrigin) {
        m_origin =
            m_lockedOrigin;

        m_originLabel =
            m_lockedOriginLabel;

        m_hasOrigin = true;

        m_phase =
            BearingLinePhase::SelectingDirection;

        m_state.statusMessage =
            _("Move the cursor and click to confirm the bearing line.");
    } else {
        m_origin =
            GeoPoint{};

        m_originLabel.Clear();
        m_hasOrigin = false;

        m_phase =
            BearingLinePhase::SelectingOrigin;

        m_state.statusMessage =
            _("Click the navigation object.");
    }

    return true;
}

bool BearingLineTool::OnMouseClick(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)pixel;

    if (!m_isActive) {
        return false;
    }

    const GeoPoint clickedPosition(
        lat,
        lon
    );

    if (m_phase ==
        BearingLinePhase::SelectingOrigin) {

        m_origin =
            clickedPosition;

        m_originLabel =
            _("Selected object");

        m_hasOrigin = true;

        m_phase =
            BearingLinePhase::SelectingDirection;

        m_state.statusMessage =
            _("Move the cursor and click to confirm the bearing line.");

        return true;
    }

    if (m_phase ==
        BearingLinePhase::SelectingDirection) {

        if (!UpdateDirectionPreview(
                clickedPosition
            )) {

            return false;
        }

        return FinalizeLine();
    }

    return false;
}

bool BearingLineTool::OnMouseMove(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)pixel;

    if (!m_isActive ||
        m_phase !=
            BearingLinePhase::SelectingDirection) {

        return false;
    }

    return UpdateDirectionPreview(
        GeoPoint(lat, lon)
    );
}

bool BearingLineTool::OnMouseDrag(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    (void)pixel;
    (void)lat;
    (void)lon;

    return false;
}

bool BearingLineTool::OnKeyPress(
    int keyCode
)
{
    if (keyCode != WXK_DELETE &&
        keyCode != WXK_BACK) {

        return false;
    }

    ClearLine();

    if (m_hasLockedOrigin) {
        m_origin =
            m_lockedOrigin;

        m_originLabel =
            m_lockedOriginLabel;

        m_hasOrigin = true;

        m_phase =
            BearingLinePhase::SelectingDirection;

        m_state.statusMessage =
            _("Move the cursor and click to confirm the bearing line.");
    } else {
        m_origin =
            GeoPoint{};

        m_originLabel.Clear();
        m_hasOrigin = false;

        m_phase =
            BearingLinePhase::SelectingOrigin;

        m_state.statusMessage =
            _("Click the navigation object.");
    }

    return true;
}

bool BearingLineTool::UpdateDirectionPreview(
    const GeoPoint& pointerPosition
)
{
    if (!m_hasOrigin) {
        return false;
    }

    const double latitudeDifference =
        std::fabs(
            pointerPosition.lat -
            m_origin.lat
        );

    const double longitudeDifference =
        std::fabs(
            pointerPosition.lon -
            m_origin.lon
        );

    if (latitudeDifference < 0.000000001 &&
        longitudeDifference < 0.000000001) {

        m_hasPreviewEnd = false;
        return false;
    }

    m_previewLineCourseDeg =
        CalculateRhumbBearingDeg(
            m_origin,
            pointerPosition
        );

    if (m_direction ==
        BearingDirection::ToObject) {

        m_previewObservedBearingDeg =
            NormalizeAngleDeg(
                m_previewLineCourseDeg +
                180.0
            );
    } else {
        m_previewObservedBearingDeg =
            m_previewLineCourseDeg;
    }

    m_previewEnd =
        NavigationEngine::ProjectRhumbPosition(
            m_origin,
            m_previewLineCourseDeg,
            m_displayLengthNm
        );

    m_hasPreviewEnd = true;

    if (m_showExactBearing) {
        m_state.statusMessage =
            wxString::Format(
                wxString::FromUTF8("Observed bearing: %.1f°"),
                m_previewObservedBearingDeg
            );
    } else {
        m_state.statusMessage =
            _("Selecting bearing line.");
    }

    return true;
}

bool BearingLineTool::FinalizeLine()
{
    if (!m_hasOrigin ||
        !m_hasPreviewEnd) {

        return false;
    }

    m_result =
        BearingLineResult{};

    m_result.origin =
        m_origin;

    m_result.observedBearingDeg =
        m_previewObservedBearingDeg;

    m_result.lineCourseDeg =
        m_previewLineCourseDeg;

    m_result.direction =
        m_direction;

    m_result.isValid = true;

    m_finalEnd =
        m_previewEnd;

    m_hasLine = true;
    m_isFinished = true;

    m_phase =
        BearingLinePhase::Finished;

    m_state.statusMessage =
        _("Bearing Line completed.");

    return true;
}

void BearingLineTool::Render(
    wxDC& dc,
    const PlugIn_ViewPort& vp
)
{
    (void)dc;
    (void)vp;
}

void BearingLineTool::RenderGL(
    const PlugIn_ViewPort& vp
)
{
    RenderGL(vp, 1.0);
}

void BearingLineTool::RenderGL(
    const PlugIn_ViewPort& vp,
    double scale
)
{
    const bool showPreview =
        m_isActive &&
        m_phase ==
            BearingLinePhase::SelectingDirection &&
        m_hasOrigin &&
        m_hasPreviewEnd;

    const bool showFinal =
        m_hasLine &&
        m_result.isValid;

    if (!showPreview &&
        !showFinal) {

        return;
    }

    const GeoPoint& origin =
        showFinal
            ? m_result.origin
            : m_origin;

    const GeoPoint& end =
        showFinal
            ? m_finalEnd
            : m_previewEnd;

    PlugIn_ViewPort mutableViewport =
        vp;

    wxPoint originPixel;
    wxPoint endPixel;

    GetCanvasPixLL(
        &mutableViewport,
        &originPixel,
        origin.lat,
        origin.lon
    );

    GetCanvasPixLL(
        &mutableViewport,
        &endPixel,
        end.lat,
        end.lon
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
        70,
        20,
        75,
        showFinal ? 235 : 170
    );

    glLineWidth(
        std::max(
            4.0f,
            static_cast<float>(
                2.8 * scale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        originPixel.x,
        originPixel.y
    );

    glVertex2i(
        endPixel.x,
        endPixel.y
    );

    glEnd();

    glColor4ub(
        235,
        40,
        205,
        showFinal ? 245 : 190
    );

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.3 * scale
            )
        )
    );

    glBegin(GL_LINES);

    glVertex2i(
        originPixel.x,
        originPixel.y
    );

    glVertex2i(
        endPixel.x,
        endPixel.y
    );

    glEnd();

    const double crossSize =
        5.0 * scale;

    glColor4ub(
        235,
        40,
        205,
        255
    );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(scale)
        )
    );

    glBegin(GL_LINES);

    glVertex2d(
        originPixel.x - crossSize,
        originPixel.y
    );

    glVertex2d(
        originPixel.x + crossSize,
        originPixel.y
    );

    glVertex2d(
        originPixel.x,
        originPixel.y - crossSize
    );

    glVertex2d(
        originPixel.x,
        originPixel.y + crossSize
    );

glEnd();

glPopAttrib();

if (m_showExactBearing) {
    const double deltaX =
        static_cast<double>(
            endPixel.x -
            originPixel.x
        );

    const double deltaY =
        static_cast<double>(
            endPixel.y -
            originPixel.y
        );

    const double pixelLength =
        std::hypot(
            deltaX,
            deltaY
        );

    wxPoint labelAnchor =
        originPixel;

    if (pixelLength > 1.0) {
        const double labelDistance =
            std::min(
                pixelLength * 0.5,
                90.0 * scale
            );

        labelAnchor.x +=
            static_cast<int>(
                std::lround(
                    deltaX /
                    pixelLength *
                    labelDistance
                )
            );

        labelAnchor.y +=
            static_cast<int>(
                std::lround(
                    deltaY /
                    pixelLength *
                    labelDistance
                )
            );
    }

    const double observedBearingDeg =
        showFinal
            ? m_result.observedBearingDeg
            : m_previewObservedBearingDeg;

    const double lineCourseDeg =
        showFinal
            ? m_result.lineCourseDeg
            : m_previewLineCourseDeg;

    DrawBearingLabelGL(
        labelAnchor,
        observedBearingDeg,
        lineCourseDeg,
        scale
    );
}
}

bool BearingLineTool::IsInteractivePlotting() const
{
    return
        m_phase ==
            BearingLinePhase::SelectingOrigin ||
        m_phase ==
            BearingLinePhase::SelectingDirection;
}

void BearingLineTool::SetLockedOrigin(
    const GeoPoint& origin,
    const wxString& label
)
{
    m_lockedOrigin =
        origin;

    m_lockedOriginLabel =
        label;

    m_hasLockedOrigin = true;
}

void BearingLineTool::ClearLockedOrigin()
{
    m_lockedOrigin =
        GeoPoint{};

    m_lockedOriginLabel.Clear();

    m_hasLockedOrigin = false;
}

bool BearingLineTool::HasLockedOrigin() const
{
    return m_hasLockedOrigin;
}

void BearingLineTool::SetBearingDirection(
    BearingDirection direction
)
{
    m_direction =
        direction;
}

void BearingLineTool::SetShowExactBearing(
    bool visible
)
{
    m_showExactBearing =
        visible;
}

bool BearingLineTool::HasLine() const
{
    return m_hasLine;
}

bool BearingLineTool::HasResult() const
{
    return
        m_hasLine &&
        m_result.isValid;
}

BearingLineResult
BearingLineTool::GetResult() const
{
    return m_result;
}

void BearingLineTool::ClearLine()
{
    m_result =
        BearingLineResult{};

    m_previewEnd =
        GeoPoint{};

    m_finalEnd =
        GeoPoint{};

    m_previewLineCourseDeg = 0.0;
    m_previewObservedBearingDeg = 0.0;

    m_hasPreviewEnd = false;
    m_hasLine = false;

    m_isFinished = false;
}

double BearingLineTool::NormalizeAngleDeg(
    double angleDeg
)
{
    angleDeg =
        std::fmod(
            angleDeg,
            360.0
        );

    if (angleDeg < 0.0) {
        angleDeg += 360.0;
    }

    return angleDeg;
}

double BearingLineTool::CalculateRhumbBearingDeg(
    const GeoPoint& from,
    const GeoPoint& to
)
{
    const double safeFromLatitude =
        std::max(
            -89.999999,
            std::min(
                89.999999,
                from.lat
            )
        );

    const double safeToLatitude =
        std::max(
            -89.999999,
            std::min(
                89.999999,
                to.lat
            )
        );

    const double latitude1 =
        DegreesToRadians(
            safeFromLatitude
        );

    const double latitude2 =
        DegreesToRadians(
            safeToLatitude
        );

    double longitudeDifference =
        DegreesToRadians(
            to.lon -
            from.lon
        );

    if (longitudeDifference > kPi) {
        longitudeDifference -=
            2.0 * kPi;
    } else if (longitudeDifference < -kPi) {
        longitudeDifference +=
            2.0 * kPi;
    }

    const double deltaPsi =
        std::log(
            std::tan(
                kPi / 4.0 +
                latitude2 / 2.0
            ) /
            std::tan(
                kPi / 4.0 +
                latitude1 / 2.0
            )
        );

    return NormalizeAngleDeg(
        RadiansToDegrees(
            std::atan2(
                longitudeDifference,
                deltaPsi
            )
        )
    );
}

wxString BearingLineTool::GetName() const
{
    return _("Bearing Line");
}

wxString BearingLineTool::GetHelpText() const
{
    return m_state.helpMessage;
}

wxString BearingLineTool::GetStatusText() const
{
    return m_state.statusMessage;
}

wxString BearingLineTool::GetShortDescription() const
{
    return _(
        "Plot a line of position from a navigation object."
    );
}

void BearingLineTool::DrawBearingLabelGL(
    const wxPoint& anchor,
    double observedBearingDeg,
    double lineCourseDeg,
    double scale
) const
{
    if (!m_showExactBearing) {
        return;
    }

    const wxString text =
        wxString::Format(
            wxString::FromUTF8("Bearing %05.1f°\nLine %05.1f°"),
            observedBearingDeg,
            lineCourseDeg
        );

    constexpr int offsetX = 16;
    constexpr int offsetY = -12;

    GlLabelRenderer::DrawLabelGL(
        anchor,
        text,
        scale,
        wxColour(70, 20, 75),
        offsetX + 1,
        offsetY + 1,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        false,
        wxColour(70, 20, 75)
    );

    GlLabelRenderer::DrawLabelGL(
        anchor,
        text,
        scale,
        wxColour(70, 20, 75),
        offsetX,
        offsetY,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        false,
        wxColour(255, 235, 252)
    );
}

}
