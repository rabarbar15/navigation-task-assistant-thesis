#include "ObservedPositionTool.h"
#include "navigation/CoordinateFormatter.h"
#include "tool/render/GlLabelRenderer.h"

#include <wx/log.h>
#include <wx/dc.h>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cmath>

namespace task {

ObservedPositionTool::ObservedPositionTool()
{
    wxLogMessage("ObservedPositionTool created");
}

ObservedPositionTool::~ObservedPositionTool()
{
    wxLogMessage("ObservedPositionTool destroyed");
}

void ObservedPositionTool::Activate()
{

    m_isActive = true;
    m_isFinished = false;

    m_state.helpMessage = _("Click on the map to mark an observed position");
    m_state.statusMessage = _("Click on map to mark position");
}

void ObservedPositionTool::Deactivate()
{

    m_isActive = false;

    m_state.helpMessage.Clear();
    m_state.statusMessage.Clear();
}

void ObservedPositionTool::Reset()
{

    m_observations.clear();
    m_hasMarkedPosition = false;
    m_position = Position{};

    m_state.Reset();

    if (m_isActive) {
        m_state.helpMessage = _("Click on the map to mark an observed position");
        m_state.statusMessage = _("Click on map to mark position");
    }
}

bool ObservedPositionTool::OnMouseClick(const wxPoint& pixel, double lat, double lon)
{
    m_observations.clear();

    Observation observation;
    observation.lat = lat;
    observation.lon = lon;
    observation.pixel = pixel;
    observation.time = wxDateTime::Now();

    observation.label = _("Marked position");
    observation.isValid = true;

    m_observations.push_back(observation);
    m_hasMarkedPosition = true;

    m_position = Position(
        PositionType::ObservedPosition,
        GeoPoint(lat, lon),
        "PO"
    );

    m_state.points.clear();
    m_state.latPoints.clear();
    m_state.lonPoints.clear();

    m_state.points.push_back(pixel);
    m_state.latPoints.push_back(lat);
    m_state.lonPoints.push_back(lon);

    m_state.isDrawing = false;
    m_state.isPreviewMode = false;

    m_state.statusMessage = wxString::Format(
        _("Position marked: %.6f, %.6f at %s"),
        lat,
        lon,
        observation.time.FormatTime()
    );

    return true;
}

bool ObservedPositionTool::OnMouseMove(const wxPoint& pixel, double lat, double lon)
{
    m_state.currentMousePos = pixel;

    if (!m_hasMarkedPosition) {
        m_state.statusMessage = wxString::Format(
            _("Move mouse to position: %.6f, %.6f - click to mark"),
            lat,
            lon
        );
    }

    return false;
}

bool ObservedPositionTool::OnMouseDrag(const wxPoint& pixel, double lat, double lon)
{
    return false;
}

bool ObservedPositionTool::OnKeyPress(int keyCode)
{
    if (keyCode == WXK_DELETE || keyCode == WXK_BACK) {
        ClearMarkers();
        return true;
    }

    return false;
}

void ObservedPositionTool::Render(wxDC& dc, const PlugIn_ViewPort& vp)
{

}

void ObservedPositionTool::RenderGL(const PlugIn_ViewPort& vp)
{
    RenderGL(vp, 1.0);
}

void ObservedPositionTool::RenderGL(const PlugIn_ViewPort& vp, double scale)
{
    if (m_observations.empty()) {
        return;
    }

    PlugIn_ViewPort mutableVp = vp;

    for (const auto& observation : m_observations) {
        if (!observation.isValid) {
            continue;
        }

        wxPoint p;
        GetCanvasPixLL(&mutableVp, &p, observation.lat, observation.lon);

        DrawObservedMarkerGL(p, scale);
        DrawObservationLabelGL(p, observation, scale);
    }
}

void ObservedPositionTool::DrawObservedMarkerGL(const wxPoint& p, double scale) const
{
    const float x = static_cast<float>(p.x);
    const float y = static_cast<float>(p.y);

    const float radius = static_cast<float>(10.0 * scale);
    const float cross = static_cast<float>(16.0 * scale);

    glLineWidth(static_cast<float>(2.0 * scale));
    glColor4ub(220, 0, 0, 255);

    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 48; ++i) {
        const float a = static_cast<float>(i) * 2.0f * 3.14159265f / 48.0f;

        glVertex2f(
            x + std::cos(a) * radius,
            y + std::sin(a) * radius
        );
    }
    glEnd();

    glLineWidth(static_cast<float>(1.5 * scale));
    glColor4ub(0, 0, 0, 255);

    glBegin(GL_LINES);

    glVertex2f(x - cross, y);
    glVertex2f(x + cross, y);

    glVertex2f(x, y - cross);
    glVertex2f(x, y + cross);

    glEnd();
}

wxString ObservedPositionTool::GetName() const
{
    return _("Observed Position");
}

wxString ObservedPositionTool::GetHelpText() const
{
    return _("Click on the map to mark an observed position.\n"
             "Press ESC to exit observed position mode.\n"
             "Press Delete/Backspace to clear marker.");
}

wxString ObservedPositionTool::GetStatusText() const
{
    if (m_hasMarkedPosition && !m_observations.empty()) {
        const auto& last = m_observations.back();

        return wxString::Format(
            _("Observed position: %.6f, %.6f"),
            last.lat,
            last.lon
        );
    }

    return _("Click on map to mark observed position");
}

wxString ObservedPositionTool::GetShortDescription() const
{
    return _("Mark observed positions on the chart");
}

void ObservedPositionTool::ClearMarkers()
{
    m_observations.clear();
    m_hasMarkedPosition = false;
    m_position = Position{};

    m_state.points.clear();
    m_state.latPoints.clear();
    m_state.lonPoints.clear();
    m_state.isDrawing = false;
    m_state.isPreviewMode = false;

    if (m_isActive) {
        m_state.statusMessage = _("Click on map to mark position");
    }

}

wxString ObservedPositionTool::FormatObservationLabel(const Observation& observation) const
{
    return wxString::Format(
        "%s\n%s",
        observation.label,
        CoordinateFormatter::FormatPositionDMM(observation.lat, observation.lon)
    );
}

void ObservedPositionTool::DrawObservationLabelGL(const wxPoint& p,
                                                  const Observation& observation,
                                                  double scale) const
{
    GlLabelRenderer::DrawLabelGL(
        p,
        FormatObservationLabel(observation),
        scale,
        wxColour(40, 40, 40),
        22,
        0
    );
}

bool ObservedPositionTool::HasObservation() const
{
    return HasPosition();
}

double ObservedPositionTool::GetObservedLat() const
{
    if (!HasPosition()) {
        return 0.0;
    }

    return m_position.point.lat;
}

double ObservedPositionTool::GetObservedLon() const
{
    if (!HasPosition()) {
        return 0.0;
    }

    return m_position.point.lon;
}

wxString ObservedPositionTool::GetObservedPositionText() const
{
    if (!HasPosition()) {
        return _("No observed position selected");
    }

    return CoordinateFormatter::FormatPositionDMM(
        m_position.point.lat,
        m_position.point.lon
    );
}

bool ObservedPositionTool::HasPosition() const
{
    return m_position.isValid;
}

Position ObservedPositionTool::GetPosition() const
{
    return m_position;
}

}
