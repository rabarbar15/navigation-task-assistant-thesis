#pragma once

#include <wx/image.h>
#include <wx/string.h>

namespace task {

struct ChartPageOptions {
    double pageWidthMm = 420.0;
    double pageHeightMm = 297.0;

    int dpi = 300;

    double leftMarginMm = 18.0;
    double rightMarginMm = 18.0;
    double topMarginMm = 22.0;
    double bottomMarginMm = 32.0;

    int majorGridMinutes = 5;
    int minorTickMinutes = 1;

    bool drawMajorGridLines = true;
    bool drawMinorTicks = true;
    bool drawScaleBar = true;

    wxString title =
        "Navigation task chart";
};

class ChartLayoutRenderer {
public:
    static bool RenderPage(
        const wxImage& chartMosaic,
        double southLatDeg,
        double northLatDeg,
        double westLonDeg,
        double eastLonDeg,
        const ChartPageOptions& options,
        wxImage* outputPage,
        wxString* errorMessage
    );
};

} // namespace task