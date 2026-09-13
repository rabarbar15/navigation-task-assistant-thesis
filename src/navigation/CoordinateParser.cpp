#include "navigation/CoordinateParser.h"

#include <wx/tokenzr.h>

#include <cmath>
#include <vector>

namespace task {

namespace {

wxUniChar NormalizeHemisphere(
    wxUniChar character
)
{
    if (character == 'n') {
        return 'N';
    }

    if (character == 's') {
        return 'S';
    }

    if (character == 'e') {
        return 'E';
    }

    if (character == 'w') {
        return 'W';
    }

    return character;
}

bool IsHemisphere(
    wxUniChar character
)
{
    const wxUniChar upper =
        NormalizeHemisphere(character);

    return upper == 'N' ||
           upper == 'S' ||
           upper == 'E' ||
           upper == 'W';
}

bool HemisphereMatchesAxis(
    wxUniChar hemisphere,
    CoordinateAxis axis
)
{
    const wxUniChar upper =
        NormalizeHemisphere(hemisphere);

    if (axis ==
        CoordinateAxis::Latitude) {

        return upper == 'N' ||
               upper == 'S';
    }

    return upper == 'E' ||
           upper == 'W';
}

bool HemisphereIsNegative(
    wxUniChar hemisphere
)
{
    const wxUniChar upper =
        NormalizeHemisphere(hemisphere);

    return upper == 'S' ||
           upper == 'W';
}

double AxisMaximum(
    CoordinateAxis axis
)
{
    return axis ==
               CoordinateAxis::Latitude
        ? 90.0
        : 180.0;
}

CoordinateParseResult Failure(
    CoordinateParseError error
)
{
    CoordinateParseResult result;
    result.error = error;

    return result;
}

CoordinateParseResult Success(
    double valueDeg
)
{
    CoordinateParseResult result;

    result.isValid = true;
    result.valueDeg = valueDeg;
    result.error =
        CoordinateParseError::None;

    return result;
}

bool ParseNumber(
    const wxString& text,
    double& value
)
{
    wxString normalized = text;

    normalized.Replace(
        ",",
        "."
    );

    if (!normalized.ToDouble(
            &value
        )) {

        return false;
    }

    return std::isfinite(value);
}

}

CoordinateParseResult
CoordinateParser::Parse(
    const wxString& text,
    CoordinateAxis axis
)
{
    wxString normalized = text;

    normalized.Trim(true);
    normalized.Trim(false);

    if (normalized.IsEmpty()) {
        return Failure(
            CoordinateParseError::Empty
        );
    }

    bool hasHemisphere = false;
    wxUniChar hemisphere = '\0';

    if (!normalized.IsEmpty() &&
        IsHemisphere(normalized[0])) {

        hemisphere =
            NormalizeHemisphere(normalized[0]);

        hasHemisphere = true;

        normalized.Remove(
            0,
            1
        );

        normalized.Trim(false);
    }

    if (!normalized.IsEmpty()) {
        const std::size_t lastIndex =
            normalized.length() - 1;

        if (IsHemisphere(
                normalized[lastIndex]
            )) {

            if (hasHemisphere) {
                return Failure(
                    CoordinateParseError::
                        InvalidFormat
                );
            }

            hemisphere =
                NormalizeHemisphere(
                    normalized[lastIndex]
                );

            hasHemisphere = true;

            normalized.RemoveLast();
            normalized.Trim(true);
        }
    }

    if (hasHemisphere &&
        !HemisphereMatchesAxis(
            hemisphere,
            axis
        )) {

        return Failure(
            CoordinateParseError::
                InvalidHemisphere
        );
    }

    normalized.Replace(
        wxString::FromUTF8("°"),
        " "
    );

    normalized.Replace(
        wxString::FromUTF8("º"),
        " "
    );

    normalized.Replace(
        wxString::FromUTF8("′"),
        " "
    );

    normalized.Replace(
        wxString::FromUTF8("″"),
        " "
    );

    normalized.Replace(
        "'",
        " "
    );

    normalized.Replace(
        "\"",
        " "
    );

    normalized.Replace(
        ":",
        " "
    );

    normalized.Trim(true);
    normalized.Trim(false);

    if (normalized.IsEmpty()) {
        return Failure(
            CoordinateParseError::
                InvalidFormat
        );
    }

    wxStringTokenizer tokenizer(
        normalized,
        " \t\r\n",
        wxTOKEN_STRTOK
    );

    std::vector<double> parts;

    while (tokenizer.HasMoreTokens()) {
        const wxString token =
            tokenizer.GetNextToken();

        double value = 0.0;

        if (!ParseNumber(
                token,
                value
            )) {

            return Failure(
                CoordinateParseError::
                    InvalidFormat
            );
        }

        parts.push_back(value);
    }

    if (parts.empty() ||
        parts.size() > 3) {

        return Failure(
            CoordinateParseError::
                InvalidFormat
        );
    }

    const double degrees =
        parts[0];

    if (hasHemisphere &&
        degrees < 0.0) {

        return Failure(
            CoordinateParseError::
                ConflictingSignAndHemisphere
        );
    }

    double minutes = 0.0;
    double seconds = 0.0;

    if (parts.size() >= 2) {
        minutes = parts[1];

        if (!std::isfinite(minutes) ||
            minutes < 0.0 ||
            minutes >= 60.0) {

            return Failure(
                CoordinateParseError::
                    MinutesOutOfRange
            );
        }
    }

    if (parts.size() == 3) {
        seconds = parts[2];

        if (!std::isfinite(seconds) ||
            seconds < 0.0 ||
            seconds >= 60.0) {

            return Failure(
                CoordinateParseError::
                    SecondsOutOfRange
            );
        }
    }

    const double absoluteDegrees =
        std::fabs(degrees);

    double absoluteValue =
        absoluteDegrees;

    if (parts.size() >= 2) {
        absoluteValue +=
            minutes / 60.0;
    }

    if (parts.size() == 3) {
        absoluteValue +=
            seconds / 3600.0;
    }

    const double maximum =
        AxisMaximum(axis);

    if (!std::isfinite(absoluteValue) ||
        absoluteValue > maximum) {

        return Failure(
            CoordinateParseError::
                CoordinateOutOfRange
        );
    }

    bool negative = false;

    if (hasHemisphere) {
        negative =
            HemisphereIsNegative(
                hemisphere
            );
    } else {
        negative =
            degrees < 0.0;
    }

    const double valueDeg =
        negative
            ? -absoluteValue
            : absoluteValue;

    return Success(
        valueDeg
    );
}

CoordinateParseResult
CoordinateParser::ParseLatitude(
    const wxString& text
)
{
    return Parse(
        text,
        CoordinateAxis::Latitude
    );
}

CoordinateParseResult
CoordinateParser::ParseLongitude(
    const wxString& text
)
{
    return Parse(
        text,
        CoordinateAxis::Longitude
    );
}

}
