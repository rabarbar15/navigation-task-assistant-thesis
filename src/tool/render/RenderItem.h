#ifndef _RENDER_ITEM_H_
#define _RENDER_ITEM_H_

#include <wx/gdicmn.h>
#include <wx/colour.h>
#include <wx/string.h>
#include <wx/font.h>
#include <vector>

class PlugIn_ViewPort;

namespace task {
namespace render {

enum class RenderItemType {
    Point,
    Line,
    Circle,
    Rectangle,
    Text,
    Arrow,
    Path,
    Marker,
    Crosshair
};

struct RenderItem {

    // =========================
    // TYPE
    // =========================
    RenderItemType type = RenderItemType::Point;

    // =========================
    // GEOGRAPHIC SOURCE OF TRUTH
    // =========================
    double lat = 0.0;
    double lon = 0.0;

    bool hasGeoPosition = false;

    // =========================
    // VISUAL PROPERTIES
    // =========================
    int size = 10;

    wxColour color = wxColour(255, 0, 0);
    wxColour fillColor = wxColour(255, 200, 200);
    int lineWidth = 2;

    wxString text;
    wxFont font;

    wxString label;
    bool showLabel = true;

    // =========================
    // GEOMETRY (ONLY for non-geo shapes)
    // =========================
    std::vector<wxPoint> points;

    // optional: only for shapes that are not geo-based
    bool hasPixelGeometry = false;

    // =========================
    // LAYERING / STATE
    // =========================
    bool isTemporary = false;
    int zOrder = 0;

    void* userData = nullptr;

    // =========================
    // DEPRECATED (DO NOT USE FOR LOGIC)
    // =========================
    wxPoint pixel;   // tylko runtime cache
    bool pixelValid = false;
    bool hasPixelPosition = false; // tylko legacy, NIE używać w logice
};

} // namespace render
} // namespace task

#endif // _RENDER_ITEM_H_