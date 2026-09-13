#include "navigation/CoordinateFormatter.h"

#include <cmath>

namespace task {

wxString CoordinateFormatter::FormatDMM(double value, bool isLatitude)
{
    const double absValue = std::fabs(value);

    const int degrees = static_cast<int>(std::floor(absValue));
    const double minutes = (absValue - degrees) * 60.0;

    const wxString hemi = isLatitude
        ? (value >= 0.0 ? "N" : "S")
        : (value >= 0.0 ? "E" : "W");

    if (isLatitude) {
        return wxString::Format(wxString::FromUTF8("%02d°%06.3f'%s"),
            degrees,
            minutes,
            hemi
        );
    }

    return wxString::Format(wxString::FromUTF8("%03d°%06.3f'%s"),
        degrees,
        minutes,
        hemi
    );
}

wxString CoordinateFormatter::FormatPositionDMM(double lat, double lon)
{
    return wxString::Format(
        "%s %s",
        FormatDMM(lat, true),
        FormatDMM(lon, false)
    );
}

}
