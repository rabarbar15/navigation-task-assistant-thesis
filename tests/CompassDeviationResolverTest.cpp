#include "navigation/compass/CompassDeviationResolver.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {

void Require(
    bool condition,
    const char* message
)
{
    if (!condition) {
        std::cerr
            << "FAILED: "
            << message
            << '\n';

        std::exit(1);
    }
}

void RequireNear(
    double actual,
    double expected,
    double tolerance,
    const char* message
)
{
    if (
        std::fabs(
            actual -
            expected
        ) > tolerance
    ) {
        std::cerr
            << "FAILED: "
            << message
            << " expected="
            << expected
            << " actual="
            << actual
            << '\n';

        std::exit(1);
    }
}

task::CompassDeviationEntry MakeEntry(
    double headingDeg,
    double deviationDeg
)
{
    task::CompassDeviationEntry entry;

    entry.headingDeg =
        headingDeg;

    entry.deviationDeg =
        deviationDeg;

    return entry;
}

void TestExactHeading()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(90.0, -3.0),
        MakeEntry(100.0, -4.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    90.0
                );

    Require(
        result.found,
        "Exact heading was not resolved"
    );

    Require(
        !result.interpolated,
        "Exact heading must not be marked interpolated"
    );

    RequireNear(
        result.deviationDeg,
        -3.0,
        1e-9,
        "Exact deviation is wrong"
    );
}

void TestNormalInterpolation()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(90.0, -2.0),
        MakeEntry(100.0, -4.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    95.0
                );

    Require(
        result.found,
        "Normal interpolation failed"
    );

    Require(
        result.interpolated,
        "Interpolated result not marked interpolated"
    );

    RequireNear(
        result.deviationDeg,
        -3.0,
        1e-9,
        "Normal interpolation is wrong"
    );

    RequireNear(
        result.interpolationFraction,
        0.5,
        1e-9,
        "Normal interpolation fraction is wrong"
    );
}

void TestWrapAroundAfter350()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(0.0, 0.0),
        MakeEntry(350.0, 1.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    355.0
                );

    Require(
        result.found,
        "350 -> 0 wrap-around failed"
    );

    RequireNear(
        result.deviationDeg,
        0.5,
        1e-9,
        "350 -> 0 interpolation is wrong"
    );

    RequireNear(
        result.lowerHeadingDeg,
        350.0,
        1e-9,
        "Wrong lower wrap heading"
    );

    RequireNear(
        result.upperHeadingDeg,
        0.0,
        1e-9,
        "Wrong upper wrap heading"
    );
}

void TestWrapAroundAcrossNorth()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(10.0, -1.0),
        MakeEntry(350.0, 1.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    0.0
                );

    Require(
        result.found,
        "Interpolation across north failed"
    );

    RequireNear(
        result.deviationDeg,
        0.0,
        1e-9,
        "Interpolation across north is wrong"
    );
}

void TestPositiveHeadingNormalization()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(0.0, 0.0),
        MakeEntry(10.0, -1.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    365.0
                );

    Require(
        result.found,
        "365 degree normalization failed"
    );

    RequireNear(
        result.normalizedHeadingDeg,
        5.0,
        1e-9,
        "365 did not normalize to 5"
    );

    RequireNear(
        result.deviationDeg,
        -0.5,
        1e-9,
        "Normalized positive heading result is wrong"
    );
}

void TestNegativeHeadingNormalization()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(0.0, 0.0),
        MakeEntry(350.0, 1.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    -5.0
                );

    Require(
        result.found,
        "Negative heading normalization failed"
    );

    RequireNear(
        result.normalizedHeadingDeg,
        355.0,
        1e-9,
        "-5 did not normalize to 355"
    );

    RequireNear(
        result.deviationDeg,
        0.5,
        1e-9,
        "Normalized negative heading result is wrong"
    );
}

void TestEmptyTable()
{
    const std::vector<
        task::CompassDeviationEntry
    > table;

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    90.0
                );

    Require(
        !result.found,
        "Empty table should not resolve"
    );
}

void TestSingleEntryOnlyResolvesExactHeading()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(90.0, 2.0)
    };

    const auto exact =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    90.0
                );

    Require(
        exact.found,
        "Single exact entry should resolve"
    );

    const auto other =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    100.0
                );

    Require(
        !other.found,
        "Single entry must not define interpolation"
    );
}

void TestInvalidEntriesAreIgnored()
{
    const double nan =
        std::numeric_limits<double>::
            quiet_NaN();

    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(nan, 99.0),
        MakeEntry(90.0, -2.0),
        MakeEntry(100.0, -4.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    95.0
                );

    Require(
        result.found,
        "Valid entries after invalid entry were not used"
    );

    RequireNear(
        result.deviationDeg,
        -3.0,
        1e-9,
        "Invalid entry affected interpolation"
    );
}

void TestTunoCompassCourse066()
{
    const std::vector<
        task::CompassDeviationEntry
    > table{
        MakeEntry(60.0, 2.0),
        MakeEntry(90.0, -3.0)
    };

    const auto result =
        task::compass::
            CompassDeviationResolver::
                Resolve(
                    table,
                    66.0
                );

    Require(
        result.found,
        "Tuno KK 066 deviation was not resolved"
    );

    RequireNear(
        result.deviationDeg,
        1.0,
        1e-9,
        "Tuno KK 066 deviation is wrong"
    );
}

}

int main()
{
    TestExactHeading();
    TestNormalInterpolation();

    TestWrapAroundAfter350();
    TestWrapAroundAcrossNorth();

    TestPositiveHeadingNormalization();
    TestNegativeHeadingNormalization();

    TestEmptyTable();
    TestSingleEntryOnlyResolvesExactHeading();
    TestInvalidEntriesAreIgnored();

    TestTunoCompassCourse066();

    std::cout
        << "Compass deviation resolver tests OK\n";

    return 0;
}
