#include "navigation/CoordinateParser.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(
    bool condition,
    const std::string& message
)
{
    if (!condition) {
        throw std::runtime_error(
            message
        );
    }
}

void RequireNear(
    double actual,
    double expected,
    double tolerance,
    const std::string& message
)
{
    if (std::fabs(
            actual - expected
        ) > tolerance) {

        throw std::runtime_error(
            message +
            ": expected " +
            std::to_string(expected) +
            ", got " +
            std::to_string(actual)
        );
    }
}

void RequireValid(
    const task::CoordinateParseResult& result,
    double expected,
    const std::string& message
)
{
    Require(
        result.isValid,
        message + " should be valid"
    );

    RequireNear(
        result.valueDeg,
        expected,
        1e-8,
        message
    );
}

void RequireInvalid(
    const task::CoordinateParseResult& result,
    const std::string& message
)
{
    Require(
        !result.isValid,
        message + " should be invalid"
    );

    Require(
        result.error !=
            task::CoordinateParseError::None,
        message +
            " should provide an error"
    );
}

void TestDecimalDegrees()
{
    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                "55.668333"
            ),
        55.668333,
        "Decimal latitude"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                "55,668333"
            ),
        55.668333,
        "Comma decimal latitude"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLongitude(
                "-10.106667"
            ),
        -10.106667,
        "Signed decimal longitude"
    );
}

void TestDegreesDecimalMinutes()
{
    const double latitude =
        55.0 +
        40.100 / 60.0;

    const double longitude =
        10.0 +
        6.400 / 60.0;

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40.100'N"
                )
            ),
        latitude,
        "DMM latitude with symbols"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLongitude(
                wxString::FromUTF8(
                    "010°06.400'E"
                )
            ),
        longitude,
        "DMM longitude with symbols"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                "55 40.100 N"
            ),
        latitude,
        "DMM latitude with spaces"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "N 55°40.100'"
                )
            ),
        latitude,
        "DMM latitude with leading hemisphere"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLongitude(
                "010 06,400 E"
            ),
        longitude,
        "DMM longitude with decimal comma"
    );
}

void TestDegreesMinutesSeconds()
{
    const double expected =
        55.0 +
        40.0 / 60.0 +
        6.0 / 3600.0;

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40'06\"N"
                )
            ),
        expected,
        "DMS latitude"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40′06″N"
                )
            ),
        expected,
        "DMS latitude with Unicode primes"
    );
}

void TestSouthernAndWesternCoordinates()
{
    const double latitude =
        -(55.0 +
          40.100 / 60.0);

    const double longitude =
        -(10.0 +
          6.400 / 60.0);

    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40.100'S"
                )
            ),
        latitude,
        "Southern latitude"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLongitude(
                wxString::FromUTF8(
                    "010°06.400'W"
                )
            ),
        longitude,
        "Western longitude"
    );
}

void TestBoundaryCoordinates()
{
    RequireValid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "90°00.000'N"
                )
            ),
        90.0,
        "North pole"
    );

    RequireValid(
        task::CoordinateParser::
            ParseLongitude(
                wxString::FromUTF8(
                    "180°00.000'W"
                )
            ),
        -180.0,
        "180 degree longitude"
    );
}

void TestInvalidCoordinates()
{
    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(""),
        "Empty coordinate"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "91°00.000'N"
                )
            ),
        "Latitude above 90 degrees"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLongitude(
                wxString::FromUTF8(
                    "181°00.000'E"
                )
            ),
        "Longitude above 180 degrees"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°60.000'N"
                )
            ),
        "Minutes equal to 60"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40'60\"N"
                )
            ),
        "Seconds equal to 60"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "55°40.000'E"
                )
            ),
        "East hemisphere for latitude"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLongitude(
                wxString::FromUTF8(
                    "10°06.000'N"
                )
            ),
        "North hemisphere for longitude"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                "-55.5 N"
            ),
        "Negative sign with hemisphere"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                wxString::FromUTF8(
                    "90°00.001'N"
                )
            ),
        "Latitude beyond pole using minutes"
    );

    RequireInvalid(
        task::CoordinateParser::
            ParseLatitude(
                "not-a-coordinate"
            ),
        "Garbage coordinate"
    );
}

}

int main()
{
    try {
        TestDecimalDegrees();
        TestDegreesDecimalMinutes();
        TestDegreesMinutesSeconds();
        TestSouthernAndWesternCoordinates();
        TestBoundaryCoordinates();
        TestInvalidCoordinates();

        std::cout
            << "CoordinateParserTest: PASS\n";

        return EXIT_SUCCESS;

    } catch (
        const std::exception& exception
    ) {
        std::cerr
            << "CoordinateParserTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
