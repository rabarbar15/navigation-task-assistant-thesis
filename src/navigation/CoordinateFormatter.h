#pragma once

#include <wx/string.h>

namespace task {

class CoordinateFormatter {
public:
    static wxString FormatDMM(double value, bool isLatitude);
    static wxString FormatPositionDMM(double lat, double lon);
};

} // namespace task