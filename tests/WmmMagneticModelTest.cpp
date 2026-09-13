#include "navigation/magnetic/WmmMagneticModel.h"

#include <cmath>
#include <iostream>

namespace {

struct TestCase {
    double year;
    double latitude;
    double longitude;

    double expectedDeclination;
    double expectedDeclinationRate;
};

bool Near(
    double actual,
    double expected,
    double tolerance
)
{
    return
        std::fabs(
            actual - expected
        ) <= tolerance;
}

}

int main()
{

    const TestCase cases[] = {
        {
            2025.0,
            80.0,
            0.0,
            1.28,
            0.52
        },
        {
            2025.0,
            0.0,
            120.0,
            -0.16,
            -0.03
        },
        {
            2025.0,
            -80.0,
            240.0,
            68.78,
            -0.12
        },
        {
            2027.5,
            80.0,
            0.0,
            2.59,
            0.53
        },
        {
            2027.5,
            0.0,
            120.0,
            -0.24,
            -0.03
        },
        {
            2027.5,
            -80.0,
            240.0,
            68.49,
            -0.12
        }
    };

    constexpr double tolerance =
        0.02;

    for (const TestCase& testCase :
         cases) {

        const auto result =
            task::magnetic::
                WmmMagneticModel::Calculate(
                    testCase.latitude,
                    testCase.longitude,
                    testCase.year
                );

        if (!result.valid) {
            std::cerr
                << "WMM calculation failed for "
                << testCase.year
                << ", lat="
                << testCase.latitude
                << ", lon="
                << testCase.longitude
                << '\n';

            return 1;
        }

        if (!Near(
                result.declinationDeg,
                testCase.expectedDeclination,
                tolerance
            )) {

            std::cerr
                << "Declination mismatch: expected "
                << testCase.expectedDeclination
                << ", got "
                << result.declinationDeg
                << '\n';

            return 1;
        }

        if (!Near(
                result.annualChangeDegPerYear,
                testCase.expectedDeclinationRate,
                tolerance
            )) {

            std::cerr
                << "Declination-rate mismatch: expected "
                << testCase.expectedDeclinationRate
                << ", got "
                << result.annualChangeDegPerYear
                << '\n';

            return 1;
        }
    }

    const auto beforeModel =
        task::magnetic::
            WmmMagneticModel::Calculate(
                55.0,
                10.0,
                2024.9
            );

    if (beforeModel.valid) {
        std::cerr
            << "Expected pre-2025 date to be rejected\n";

        return 1;
    }

    const auto invalidLatitude =
        task::magnetic::
            WmmMagneticModel::Calculate(
                91.0,
                10.0,
                2026.0
            );

    if (invalidLatitude.valid) {
        std::cerr
            << "Expected invalid latitude to be rejected\n";

        return 1;
    }

    std::cout
        << "WMM2025 reference values OK\n";

    return 0;
}
