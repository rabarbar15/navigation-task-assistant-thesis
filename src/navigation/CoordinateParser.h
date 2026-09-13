#pragma once

#include <wx/string.h>

namespace task {

enum class CoordinateAxis {
    Latitude,
    Longitude
};

enum class CoordinateParseError {
    None,
    Empty,
    InvalidFormat,
    InvalidHemisphere,
    ConflictingSignAndHemisphere,
    MinutesOutOfRange,
    SecondsOutOfRange,
    CoordinateOutOfRange
};

struct CoordinateParseResult {
    bool isValid = false;
    double valueDeg = 0.0;

    CoordinateParseError error =
        CoordinateParseError::None;
};

class CoordinateParser {
public:
    /*
     * Supported examples:
     *
     * Decimal degrees:
     *   55.668333
     *   55,668333
     *   -10.106667
     *
     * Degrees + decimal minutes:
     *   55 40.100 N
     *   55°40.100'N
     *   N 55°40.100'
     *
     * Degrees + minutes + seconds:
     *   55 40 06 N
     *   55°40'06"N
     *
     * The returned value is always signed decimal
     * degrees.
     */
    static CoordinateParseResult Parse(
        const wxString& text,
        CoordinateAxis axis
    );

    static CoordinateParseResult ParseLatitude(
        const wxString& text
    );

    static CoordinateParseResult ParseLongitude(
        const wxString& text
    );
};

} // namespace task
