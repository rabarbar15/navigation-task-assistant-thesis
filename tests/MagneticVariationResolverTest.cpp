#include "navigation/magnetic/MagneticVariationResolver.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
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
    if (std::fabs(actual - expected) >
        tolerance) {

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

task::MagneticVariationEntry MakeEntry(
    double lat,
    double lon,
    double rangeNm,
    double baseDeg,
    int baseYear,
    double annualChangeDeg,
    bool valid = true
)
{
    task::MagneticVariationEntry entry;

    entry.lat = lat;
    entry.lon = lon;
    entry.rangeNm = rangeNm;

    entry.baseDeg = baseDeg;
    entry.baseYear = baseYear;
    entry.annualChangeDeg =
        annualChangeDeg;

    entry.isValid = valid;

    return entry;
}

void TestSingleMatchingArea()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            55.0,
            10.0,
            50.0,
            2.0,
            2020,
            0.1
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.found,
        "Single matching area was not found"
    );

    Require(
        result.entryIndex == 0,
        "Wrong single area selected"
    );

    RequireNear(
        result.variationDeg,
        2.5,
        1e-9,
        "Variation-at-year calculation is wrong"
    );
}

void TestNearestOverlappingAreaWins()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            0.0,
            0.0,
            100.0,
            1.0,
            2025,
            0.0
        ),
        MakeEntry(
            0.0,
            1.0,
            100.0,
            5.0,
            2025,
            0.0
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        0.0,
                        0.8
                    },
                    2025.0
                );

    Require(
        result.found,
        "Overlapping area was not resolved"
    );

    Require(
        result.entryIndex == 1,
        "Nearest overlapping area did not win"
    );

    RequireNear(
        result.variationDeg,
        5.0,
        1e-9,
        "Wrong overlapping-area variation"
    );
}

void TestNoAreaMatches()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            0.0,
            0.0,
            10.0,
            1.0,
            2025,
            0.0
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        0.0,
                        5.0
                    },
                    2025.0
                );

    Require(
        !result.found,
        "Position outside every area should not resolve"
    );
}

void TestInvalidNearerEntryIsIgnored()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            0.0,
            0.0,
            100.0,
            99.0,
            2025,
            0.0,
            false
        ),
        MakeEntry(
            0.0,
            0.5,
            100.0,
            4.0,
            2025,
            0.0,
            true
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        0.0,
                        0.0
                    },
                    2025.0
                );

    Require(
        result.found,
        "Valid fallback area was not found"
    );

    Require(
        result.entryIndex == 1,
        "Invalid nearer entry was selected"
    );
}

void TestHistoricalAnnualChange()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            55.6683,
            10.1067,
            50.0,
            1.8333,
            2017,
            0.1333
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        55.6683,
                        10.1067
                    },
                    2021.0
                );

    Require(
        result.found,
        "Historical entry was not resolved"
    );

    RequireNear(
        result.variationDeg,
        2.3665,
        1e-9,
        "Historical annual-change calculation is wrong"
    );
}

void TestZeroRangeMatchesExactAnchor()
{
    const std::vector<
        task::MagneticVariationEntry
    > entries{
        MakeEntry(
            54.5,
            18.5,
            0.0,
            3.0,
            2026,
            -0.1
        )
    };

    const auto result =
        task::magnetic::
            MagneticVariationResolver::
                Resolve(
                    entries,
                    task::GeoPoint{
                        54.5,
                        18.5
                    },
                    2026.0
                );

    Require(
        result.found,
        "Zero-range exact anchor should match"
    );
}

}

int main()
{
    TestSingleMatchingArea();
    TestNearestOverlappingAreaWins();
    TestNoAreaMatches();
    TestInvalidNearerEntryIsIgnored();
    TestHistoricalAnnualChange();
    TestZeroRangeMatchesExactAnchor();

    std::cout
        << "Magnetic variation resolver tests OK\n";

    return 0;
}
