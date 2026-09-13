#pragma once

#include <wx/colour.h>
#include <wx/gdicmn.h>
#include <wx/string.h>
#include <vector>

namespace task {

enum class LabelHorizontalAlign {
    Left,
    Center,
    Right
};

enum class LabelVerticalAlign {
    Top,
    Center,
    Bottom
};

struct LabelPlacement {
    int offsetX = 0;
    int offsetY = 0;

    LabelHorizontalAlign horizontalAlign =
        LabelHorizontalAlign::Left;

    LabelVerticalAlign verticalAlign =
        LabelVerticalAlign::Center;

    // Rectangle reserved for collision detection.
    wxRect occupiedRect;

    bool valid = false;
};

class GlLabelRenderer {
public:
    static wxRect MeasureLabelRect(
        const wxPoint& anchor,
        const wxString& text,
        double scale,
        int offsetX,
        int offsetY,
        LabelHorizontalAlign horizontalAlign =
            LabelHorizontalAlign::Left,
        LabelVerticalAlign verticalAlign =
            LabelVerticalAlign::Center
    );

    static bool FindNonOverlappingPlacement(
        const wxPoint& anchor,
        const wxString& text,
        double scale,
        const wxRect& viewportRect,
        const std::vector<wxRect>& occupiedRects,
        LabelPlacement& placement,
        bool forcePlacement = false
    );

    static void DrawLabelGL(
        const wxPoint& anchor,
        const wxString& text,
        double scale,
        const wxColour& borderColor,
        int offsetX,
        int offsetY,
        LabelHorizontalAlign horizontalAlign =
            LabelHorizontalAlign::Left,
        LabelVerticalAlign verticalAlign =
            LabelVerticalAlign::Center,
        bool drawBox = true,
        const wxColour& textColor =
            wxColour(20, 20, 20)
    );
};

} // namespace task