#include "tool/CourseLineTool.h"
#include "navigation/NavigationEngine.h"
#include "navigation/CoordinateFormatter.h"
#include "tool/render/GlLabelRenderer.h"

#include <wx/log.h>

#include <algorithm>
#include <cmath>
#include <wx/textdlg.h>
#include <wx/msgdlg.h>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

namespace {

constexpr double kPi = 3.14159265358979323846;

double DegreesToRadians(double degrees)
{
    return degrees * kPi / 180.0;
}

double RadiansToDegrees(double radians)
{
    return radians * 180.0 / kPi;
}

double NormalizeCourseDeg(double courseDeg)
{
    courseDeg = std::fmod(courseDeg, 360.0);

    if (courseDeg < 0.0) {
        courseDeg += 360.0;
    }

    return courseDeg;
}

double CalculateRhumbBearingDeg(
    const task::GeoPoint& from,
    const task::GeoPoint& to
)
{
    const double lat1 =
        DegreesToRadians(
            std::max(
                -89.999999,
                std::min(89.999999, from.lat)
            )
        );

    const double lat2 =
        DegreesToRadians(
            std::max(
                -89.999999,
                std::min(89.999999, to.lat)
            )
        );

    double deltaLon =
        DegreesToRadians(to.lon - from.lon);

    if (deltaLon > kPi) {
        deltaLon -= 2.0 * kPi;
    } else if (deltaLon < -kPi) {
        deltaLon += 2.0 * kPi;
    }

    const double deltaPsi =
        std::log(
            std::tan(kPi / 4.0 + lat2 / 2.0) /
            std::tan(kPi / 4.0 + lat1 / 2.0)
        );

    return NormalizeCourseDeg(
        RadiansToDegrees(
            std::atan2(deltaLon, deltaPsi)
        )
    );
}

}

namespace task {

CourseLineTool::CourseLineTool()
{
    wxLogMessage("CourseLineTool created");
}

CourseLineTool::~CourseLineTool()
{
    wxLogMessage("CourseLineTool destroyed");
}

void CourseLineTool::Activate()
{
    m_isActive = true;
    m_isFinished = false;

    m_state.helpMessage = _("Click start point for course line");
    m_state.statusMessage = _("Click start point");
}

void CourseLineTool::Deactivate()
{
    m_isActive = false;

    if (!m_isFinished) {
        ResetInteractiveState();
    }

    m_state.helpMessage.Clear();
    m_state.statusMessage.Clear();
}

void CourseLineTool::Reset()
{
    ClearLine();
    m_state.Reset();

    if (m_isActive) {
        m_state.helpMessage = _("Click start point for course line");
        m_state.statusMessage = _("Click start point");
    }
}

bool CourseLineTool::OnMouseClick(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    if (!m_isActive ||
        !IsInteractivePlotting()) {
        return false;
    }

    m_state.currentMousePos = pixel;

    UpdatePointerPosition(
        GeoPoint(lat, lon)
    );

    return ConfirmCurrentPhase();
}

bool CourseLineTool::OnMouseMove(
    const wxPoint& pixel,
    double lat,
    double lon
)
{
    if (!m_isActive ||
        !IsInteractivePlotting()) {
        return false;
    }

    m_state.currentMousePos = pixel;

    return UpdatePointerPosition(
        GeoPoint(lat, lon)
    );
}

bool CourseLineTool::OnMouseDrag(const wxPoint& pixel, double lat, double lon)
{
    return false;
}

bool CourseLineTool::OnKeyPress(int keyCode)
{
    if (keyCode == WXK_DELETE || keyCode == WXK_BACK) {
        ClearLine();
        return true;
    }

    return false;
}

void CourseLineTool::Render(wxDC& dc, const PlugIn_ViewPort& vp)
{
}

void CourseLineTool::RenderGL(const PlugIn_ViewPort& vp)
{
    RenderGL(vp, 1.0);
}

void CourseLineTool::RenderGL(const PlugIn_ViewPort& vp, double scale)
{
    const bool showInteractiveLine =
        m_phase == CourseLinePhase::SelectingDirection ||
        m_phase == CourseLinePhase::SelectingDistance;

    if (showInteractiveLine &&
        m_hasLockedStart &&
        m_hasPreviewEnd) {

        PlugIn_ViewPort mutableVp = vp;

        wxPoint startPixel;
        wxPoint endPixel;

        GetCanvasPixLL(
            &mutableVp,
            &startPixel,
            m_lockedStart.lat,
            m_lockedStart.lon
        );

        GetCanvasPixLL(
            &mutableVp,
            &endPixel,
            m_previewEnd.lat,
            m_previewEnd.lon
        );

        DrawCourseLineGL(
            startPixel,
            endPixel,
            scale
        );

        DrawInteractiveEndHandleGL(
            endPixel,
            scale
        );

        if (m_showMeasurementLabels) {
            DrawInteractiveLabelGL(
                endPixel,
                scale
            );
        }
    }

    if (!m_hasLine) {
        return;
    }

    PlugIn_ViewPort mutableVp = vp;

    wxPoint startPixel;
    wxPoint endPixel;

    GetCanvasPixLL(&mutableVp, &startPixel, m_start.lat, m_start.lon);
    GetCanvasPixLL(&mutableVp, &endPixel, m_end.lat, m_end.lon);

    DrawCourseLineGL(startPixel, endPixel, scale);
    DrawEndMarkerGL(endPixel, scale);
    DrawEndLabelGL(endPixel, scale);
}

void CourseLineTool::DrawInteractiveLabelGL(
    const wxPoint& anchor,
    double scale
) const
{
    wxString text;

    switch (m_phase) {
        case CourseLinePhase::SelectingDirection:
            text = wxString::Format(
                wxString::FromUTF8("KDd %05.1f°"),
                m_previewCourseDeg
            );
            break;

        case CourseLinePhase::SelectingDistance:
            text = wxString::Format(
                wxString::FromUTF8("KDd %05.1f°\n%.2f NM"),
                m_courseDeg,
                m_previewDistanceNm
            );
            break;

        case CourseLinePhase::Inactive:
        case CourseLinePhase::Finished:
        default:
            return;
    }

    const int offsetX = 16;
    const int offsetY = -12;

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
        wxColour(0, 30, 45),
        offsetX,
        offsetY,
        LabelHorizontalAlign::Left,
        LabelVerticalAlign::Bottom,
        false,
        wxColour(245, 250, 255)
    );
}

void CourseLineTool::DrawCourseLineGL(
    const wxPoint& start,
    const wxPoint& end,
    double scale
) const
{
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    const float outlineWidth =
        std::max(
            4.0f,
            static_cast<float>(2.8 * scale)
        );

    const float lineWidth =
        std::max(
            2.0f,
            static_cast<float>(1.4 * scale)
        );

    glColor4ub(0, 35, 55, 220);
    glLineWidth(outlineWidth);

    glBegin(GL_LINES);

    glVertex2f(
        static_cast<float>(start.x),
        static_cast<float>(start.y)
    );

    glVertex2f(
        static_cast<float>(end.x),
        static_cast<float>(end.y)
    );

    glEnd();

    glColor4ub(0, 80, 220, 255);
    glLineWidth(lineWidth);

    glBegin(GL_LINES);

    glVertex2f(
        static_cast<float>(start.x),
        static_cast<float>(start.y)
    );

    glVertex2f(
        static_cast<float>(end.x),
        static_cast<float>(end.y)
    );

    glEnd();
}

void CourseLineTool::DrawEndMarkerGL(const wxPoint& p,
                                     double scale) const
{
    const float x = static_cast<float>(p.x);
    const float y = static_cast<float>(p.y);
    const float r = static_cast<float>(6.0 * scale);

    glLineWidth(static_cast<float>(2.0 * scale));
    glColor4ub(0, 80, 220, 255);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 32; ++i) {
        const float a = static_cast<float>(i) * 2.0f * 3.14159265f / 32.0f;
        glVertex2f(x + std::cos(a) * r, y + std::sin(a) * r);
    }
    glEnd();
}

void CourseLineTool::DrawInteractiveEndHandleGL(
    const wxPoint& point,
    double scale
) const
{
    const float x =
        static_cast<float>(point.x);

    const float y =
        static_cast<float>(point.y);

    const float radius =
        std::max(
            3.0f,
            static_cast<float>(2.5 * scale)
        );

    glDisable(GL_TEXTURE_2D);

    glColor4ub(0, 80, 220, 255);

    glBegin(GL_TRIANGLE_FAN);

    glVertex2f(x, y);

    constexpr int segmentCount = 24;

    for (int i = 0; i <= segmentCount; ++i) {
        const float angle =
            static_cast<float>(i) *
            2.0f *
            3.14159265f /
            static_cast<float>(segmentCount);

        glVertex2f(
            x + std::cos(angle) * radius,
            y + std::sin(angle) * radius
        );
    }

    glEnd();
}

bool CourseLineTool::HasLine() const
{
    return m_hasLine;
}

void CourseLineTool::ClearLine()
{
    m_hasLine = false;
    m_isFinished = false;

    m_courseDeg = 0.0;
    m_distanceNm = 0.0;

    m_start = GeoPoint{};
    m_end = GeoPoint{};

    m_leg = Leg{};

    ResetInteractiveState();

    m_state.statusMessage.Clear();
    m_state.helpMessage.Clear();
}

wxString CourseLineTool::GetName() const
{
    return _("Course Line");
}

wxString CourseLineTool::GetHelpText() const
{
    switch (m_phase) {
        case CourseLinePhase::SelectingDirection:
            return _(
                "Move the cursor to select course. "
                "Click to lock direction."
            );

        case CourseLinePhase::SelectingDistance:
            return _(
                "Move the cursor to select distance. "
                "Click to finish."
            );

        case CourseLinePhase::Finished:
            return _("Course line completed.");

        case CourseLinePhase::Inactive:
        default:
            return _("Activate Course Plotter to begin.");
    }
}

wxString CourseLineTool::GetStatusText() const
{
    return m_state.statusMessage.IsEmpty()
        ? _("Click start point")
        : m_state.statusMessage;
}

wxString CourseLineTool::GetShortDescription() const
{
    return _(
        "Interactively plot course and distance "
        "from the accepted start position"
    );
}

wxString CourseLineTool::FormatEndLabel(
    bool detailed
) const
{
    if (!detailed) {
        return "PZ";
    }

    return wxString::Format(
        wxString::FromUTF8("PZ\nKDd %03.1f° / %.2f NM\n%s"),
        m_courseDeg,
        m_distanceNm,
        CoordinateFormatter::FormatPositionDMM(
            m_end.lat,
            m_end.lon
        )
    );
}

void CourseLineTool::DrawEndLabelGL(
    const wxPoint& p,
    double scale
) const
{
    if (!m_hasLine) {
        return;
    }

    if (!m_showMeasurementLabels) {
        const wxString label = "PZ";

        const double labelScale =
            std::min(scale, 1.15);

        constexpr int offsetX = 12;
        constexpr int offsetY = -6;

        GlLabelRenderer::DrawLabelGL(
            p,
            label,
            labelScale,
            wxColour(0, 30, 45),
            offsetX + 1,
            offsetY + 1,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Center,
            false,
            wxColour(0, 30, 45)
        );

        GlLabelRenderer::DrawLabelGL(
            p,
            label,
            labelScale,
            wxColour(0, 80, 220),
            offsetX,
            offsetY,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Center,
            false,
            wxColour(0, 80, 220)
        );

        return;
    }

    GlLabelRenderer::DrawLabelGL(
        p,
        FormatEndLabel(true),
        scale,
        wxColour(30, 70, 160),
        16,
        0
    );
}

bool CourseLineTool::HasResult() const
{
    return m_hasLine;
}

GeoPoint CourseLineTool::GetStartPoint() const
{
    return m_start;
}

GeoPoint CourseLineTool::GetEndPoint() const
{
    return m_end;
}

double CourseLineTool::GetCourseDeg() const
{
    return m_courseDeg;
}

double CourseLineTool::GetDistanceNm() const
{
    return m_distanceNm;
}

wxString CourseLineTool::GetEndPositionText() const
{
    if (!m_hasLine) {
        return _("No course line result");
    }

    return CoordinateFormatter::FormatPositionDMM(m_end.lat, m_end.lon);
}

bool CourseLineTool::HasLeg() const
{
    return m_leg.isValid;
}

Leg CourseLineTool::GetLeg() const
{
    return m_leg;
}

Position CourseLineTool::GetEndPosition() const
{
    return m_leg.end;
}

void CourseLineTool::SetLockedStartPosition(const GeoPoint& point,
                                            const wxString& label)
{
    m_lockedStart = point;
    m_lockedStartLabel = label;
    m_hasLockedStart = true;
}

void CourseLineTool::ClearLockedStartPosition()
{
    m_lockedStart = GeoPoint{};
    m_lockedStartLabel.clear();
    m_hasLockedStart = false;
}

bool CourseLineTool::HasLockedStartPosition() const
{
    return m_hasLockedStart;
}

void CourseLineTool::ResetInteractiveState()
{
    m_phase = CourseLinePhase::Inactive;

    m_previewCourseDeg = 0.0;
    m_previewDistanceNm = 0.0;

    m_pointerPosition = GeoPoint{};
    m_hasPointerPosition = false;

    m_previewEnd = GeoPoint{};
    m_hasPreviewEnd = false;
}

CourseLinePhase CourseLineTool::GetPhase() const
{
    return m_phase;
}

bool CourseLineTool::IsInteractivePlotting() const
{
    return m_phase == CourseLinePhase::SelectingDirection ||
           m_phase == CourseLinePhase::SelectingDistance;
}

bool CourseLineTool::StartInteractivePlotting()
{
    if (!m_hasLockedStart) {
        wxLogWarning(
            "CourseLineTool::StartInteractivePlotting: "
            "no locked start"
        );

        return false;
    }

    ClearLine();

    m_phase = CourseLinePhase::SelectingDirection;

    m_state.helpMessage =
        _("Move the cursor to set course. Click to lock direction.");

    m_state.statusMessage =
        _("Selecting course");

    return true;
}

bool CourseLineTool::GoBackOnePhase()
{
    if (m_phase == CourseLinePhase::SelectingDistance) {
        m_phase =
            CourseLinePhase::SelectingDirection;

        m_previewDistanceNm = 0.0;
        m_previewEnd = GeoPoint{};
        m_hasPreviewEnd = false;

        m_state.helpMessage =
            _(
                "Move the cursor to set course. "
                "Click to lock direction."
            );

        m_state.statusMessage =
            _("Selecting course");

        return true;
    }

    if (m_phase == CourseLinePhase::SelectingDirection) {
        ResetInteractiveState();
        return true;
    }

    return false;
}

bool CourseLineTool::UpdateDirectionPreview(
    const GeoPoint& pointerPosition
)
{
    if (!m_hasLockedStart) {
        return false;
    }

    const double latitudeDifference =
        std::fabs(pointerPosition.lat - m_lockedStart.lat);

    const double longitudeDifference =
        std::fabs(pointerPosition.lon - m_lockedStart.lon);

    if (latitudeDifference < 0.000000001 &&
        longitudeDifference < 0.000000001) {

        m_hasPreviewEnd = false;
        return false;
    }

    m_previewCourseDeg =
        CalculateRhumbBearingDeg(
            m_lockedStart,
            pointerPosition
        );

    m_previewEnd = pointerPosition;
    m_hasPreviewEnd = true;

    return true;
}

bool CourseLineTool::UpdatePointerPosition(
    const GeoPoint& pointerPosition
)
{
    if (!IsInteractivePlotting()) {
        return false;
    }

    m_pointerPosition = pointerPosition;
    m_hasPointerPosition = true;

    switch (m_phase) {
        case CourseLinePhase::SelectingDirection:
            return UpdateDirectionPreview(pointerPosition);

        case CourseLinePhase::SelectingDistance:
            return UpdateDistancePreview(pointerPosition);

        case CourseLinePhase::Inactive:
        case CourseLinePhase::Finished:
        default:
            return false;
    }
}

bool CourseLineTool::UpdateDistancePreview(
    const GeoPoint& pointerPosition
)
{
    if (!m_hasLockedStart) {
        return false;
    }

    const double meanLatitudeRad =
        DegreesToRadians(
            (
                m_lockedStart.lat +
                pointerPosition.lat
            ) * 0.5
        );

    const double northNm =
        (
            pointerPosition.lat -
            m_lockedStart.lat
        ) * 60.0;

    double longitudeDifferenceDeg =
        pointerPosition.lon -
        m_lockedStart.lon;

    if (longitudeDifferenceDeg > 180.0) {
        longitudeDifferenceDeg -= 360.0;
    } else if (longitudeDifferenceDeg < -180.0) {
        longitudeDifferenceDeg += 360.0;
    }

    const double eastNm =
        longitudeDifferenceDeg *
        60.0 *
        std::cos(meanLatitudeRad);

    const double courseRad =
        DegreesToRadians(m_courseDeg);

    const double alongCourseNm =
        northNm * std::cos(courseRad) +
        eastNm * std::sin(courseRad);

    if (!std::isfinite(alongCourseNm)) {
        return false;
    }

    m_previewDistanceNm =
        std::max(0.0, alongCourseNm);

    m_previewEnd =
        NavigationEngine::ProjectRhumbPosition(
            m_lockedStart,
            m_courseDeg,
            m_previewDistanceNm
        );

    m_hasPreviewEnd =
        m_previewDistanceNm > 0.0;

    return true;
}

bool CourseLineTool::FinalizeInteractiveLeg()
{
    if (!m_hasLockedStart) {
        wxLogWarning(
            "CourseLineTool::FinalizeInteractiveLeg: "
            "no locked start"
        );

        return false;
    }

    if (!m_hasPreviewEnd) {
        wxLogWarning(
            "CourseLineTool::FinalizeInteractiveLeg: "
            "no preview end"
        );

        return false;
    }

    if (!std::isfinite(m_courseDeg) ||
        !std::isfinite(m_previewDistanceNm) ||
        m_previewDistanceNm <= 0.0) {

        wxLogWarning(
            "CourseLineTool::FinalizeInteractiveLeg: "
            "invalid course or distance"
        );

        return false;
    }

    m_start = m_lockedStart;
    m_distanceNm = m_previewDistanceNm;

    m_end = NavigationEngine::ProjectRhumbPosition(
        m_start,
        m_courseDeg,
        m_distanceNm
    );

    m_previewEnd = m_end;
    m_hasPreviewEnd = true;

    Position startPosition(
        PositionType::StartPosition,
        m_start,
        "Start"
    );

    Position endPosition(
        PositionType::DeadReckoningPosition,
        m_end,
        "PZ"
    );

    m_leg = Leg(
        startPosition,
        endPosition,
        m_courseDeg,
        m_distanceNm,
        "Course line"
    );

    if (!m_leg.isValid) {
        wxLogWarning(
            "CourseLineTool::FinalizeInteractiveLeg: "
            "created leg is invalid"
        );

        m_hasLine = false;
        return false;
    }

    m_hasLine = true;
    m_isFinished = true;

    m_state.helpMessage =
        _("Course line finished.");

    m_state.statusMessage = wxString::Format(
        _("Course %.1f degrees, distance %.2f NM"),
        m_courseDeg,
        m_distanceNm
    );

    return true;
}

bool CourseLineTool::ConfirmCurrentPhase()
{
    if (m_phase == CourseLinePhase::SelectingDirection) {
        if (!m_hasPreviewEnd) {
            return false;
        }

        m_courseDeg = m_previewCourseDeg;
        m_previewDistanceNm = 0.0;

        m_phase = CourseLinePhase::SelectingDistance;

        m_state.helpMessage =
            _("Move the cursor to set distance. Click to finish.");

        m_state.statusMessage = wxString::Format(
            _("Course locked: %.1f degrees"),
            m_courseDeg
        );

        return true;
    }

    if (m_phase == CourseLinePhase::SelectingDistance) {
        if (!m_hasPreviewEnd ||
            !std::isfinite(m_previewDistanceNm) ||
            m_previewDistanceNm <= 0.0) {

            return false;
        }

        if (!FinalizeInteractiveLeg()) {
            return false;
        }

        m_phase = CourseLinePhase::Finished;

        return true;
    }

    return false;
}

void CourseLineTool::SetMeasurementLabelsVisible(bool visible)
{
    m_showMeasurementLabels = visible;
}

bool CourseLineTool::AreMeasurementLabelsVisible() const
{
    return m_showMeasurementLabels;
}

}
