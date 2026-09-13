#include "navigation/leeway/LeewayResolver.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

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

task::LeewayRange MakeRange(
    double minDeg,
    double maxDeg,
    double valueDeg
)
{
    task::LeewayRange range;

    range.minDeg =
        minDeg;

    range.maxDeg =
        maxDeg;

    range.valueDeg =
        valueDeg;

    range.isValid =
        true;

    return range;
}

task::LeewayData MakeTunoLeeway()
{
    task::LeewayData data;

    data.closeHauled =
        MakeRange(
            30.0,
            60.0,
            10.0
        );

    data.beamReach =
        MakeRange(
            60.0,
            120.0,
            5.0
        );

    data.broadReach =
        MakeRange(
            120.0,
            160.0,
            3.0
        );

    data.running =
        MakeRange(
            160.0,
            180.0,
            0.0
        );

    return data;
}

void TestTunoFirstLeg()
{
    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                MakeTunoLeeway(),
                69.3665,
                225.0
            );

    Require(
        result.found,
        "Tuno first leg did not resolve"
    );

    Require(
        result.pointOfSail ==
            task::leeway::
                PointOfSail::
                    BroadReach,
        "Tuno first leg point of sail is wrong"
    );

    Require(
        result.windSide ==
            task::leeway::
                WindSide::
                    Starboard,
        "Tuno first leg wind side is wrong"
    );

    RequireNear(
        result.relativeWindAngleDeg,
        155.6335,
        1e-6,
        "Tuno first leg relative wind is wrong"
    );

    RequireNear(
        result.leewayMagnitudeDeg,
        3.0,
        1e-9,
        "Tuno first leg leeway is wrong"
    );

    RequireNear(
        result.correctionDeg,
        -3.0,
        1e-9,
        "Tuno first leg correction is wrong"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        66.3665,
        1e-6,
        "Tuno first leg KDw is wrong"
    );
}

void TestTunoThirdLeg()
{
    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                MakeTunoLeeway(),
                315.0,
                225.0
            );

    Require(
        result.found,
        "Tuno third leg did not resolve"
    );

    Require(
        result.pointOfSail ==
            task::leeway::
                PointOfSail::
                    BeamReach,
        "Tuno third leg point of sail is wrong"
    );

    Require(
        result.windSide ==
            task::leeway::
                WindSide::
                    Port,
        "Tuno third leg wind side is wrong"
    );

    RequireNear(
        result.correctionDeg,
        5.0,
        1e-9,
        "Tuno third leg correction is wrong"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        320.0,
        1e-9,
        "Tuno third leg KDw is wrong"
    );
}

void TestTunoFinalLeg()
{
    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                MakeTunoLeeway(),
                24.0,
                180.0
            );

    Require(
        result.found,
        "Tuno final leg did not resolve"
    );

    Require(
        result.windSide ==
            task::leeway::
                WindSide::
                    Starboard,
        "Tuno final leg wind side is wrong"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        21.0,
        1e-9,
        "Tuno final leg KDw is wrong"
    );
}

void TestTouchingRangeBoundary()
{
    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                MakeTunoLeeway(),
                0.0,
                60.0
            );

    Require(
        result.found,
        "Boundary angle did not resolve"
    );

    Require(
        result.pointOfSail ==
            task::leeway::
                PointOfSail::
                    BeamReach,
        "60-degree boundary should select beam reach"
    );

    RequireNear(
        result.leewayMagnitudeDeg,
        5.0,
        1e-9,
        "Boundary selected wrong leeway"
    );
}

void TestGapDoesNotResolve()
{
    task::LeewayData data;

    data.closeHauled =
        MakeRange(
            30.0,
            60.0,
            10.0
        );

    data.beamReach =
        MakeRange(
            80.0,
            120.0,
            5.0
        );

    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                data,
                0.0,
                70.0
            );

    Require(
        !result.found,
        "Leeway gap should not resolve"
    );
}

void TestCenterlineWindHasNoSignedCorrection()
{
    task::LeewayData data;

    data.running =
        MakeRange(
            160.0,
            180.0,
            4.0
        );

    const auto result =
        task::leeway::
            LeewayResolver::Resolve(
                data,
                0.0,
                180.0
            );

    Require(
        result.found,
        "Dead-astern wind did not resolve"
    );

    Require(
        result.windSide ==
            task::leeway::
                WindSide::
                    Centerline,
        "Dead-astern wind should have no side"
    );

    RequireNear(
        result.correctionDeg,
        0.0,
        1e-9,
        "Centerline wind should not create lateral correction"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        0.0,
        1e-9,
        "Centerline wind changed KDw"
    );
}

}

int main()
{
    TestTunoFirstLeg();
    TestTunoThirdLeg();
    TestTunoFinalLeg();

    TestTouchingRangeBoundary();
    TestGapDoesNotResolve();
    TestCenterlineWindHasNoSignedCorrection();

    std::cout
        << "Leeway resolver tests OK\n";

    return 0;
}
