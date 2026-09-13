#include "navigation/course/CourseConversionSolver.h"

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

task::CompassDeviationEntry MakeDeviation(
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

task::MagneticVariationEntry MakeVariation(
    double lat,
    double lon,
    double rangeNm,
    double baseDeg,
    int baseYear,
    double annualChangeDeg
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

    entry.isValid = true;

    return entry;
}

task::LeewayRange MakeLeewayRange(
    double minDeg,
    double maxDeg,
    double valueDeg
)
{
    task::LeewayRange range;

    range.minDeg = minDeg;
    range.maxDeg = maxDeg;
    range.valueDeg = valueDeg;
    range.isValid = true;

    return range;
}

void AddTunoLeeway(
    task::TaskNavigationData& navigation
)
{
    navigation.leeway.closeHauled =
        MakeLeewayRange(
            30.0,
            60.0,
            10.0
        );

    navigation.leeway.beamReach =
        MakeLeewayRange(
            60.0,
            120.0,
            5.0
        );

    navigation.leeway.broadReach =
        MakeLeewayRange(
            120.0,
            160.0,
            3.0
        );

    navigation.leeway.running =
        MakeLeewayRange(
            160.0,
            180.0,
            0.0
        );
}

task::GeoPoint TunoPosition()
{
    return task::GeoPoint{
        55.668333,
        10.106667
    };
}

void TestMagneticCourseDoesNotRequireVariation()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(
            60.0,
            2.0
        ),
        MakeDeviation(
            90.0,
            -3.0
        )
    };

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourseToMagnetic(
                    navigation,
                    66.0
                );

    Require(
        result.IsValid(),
        "KK -> KM should not require magnetic variation"
    );

    RequireNear(
        result.compassCourseDeg,
        66.0,
        1e-9,
        "KK is wrong"
    );

    RequireNear(
        result.compassDeviationDeg,
        1.0,
        1e-9,
        "Deviation is wrong"
    );

    RequireNear(
        result.magneticCourseDeg,
        67.0,
        1e-9,
        "KM is wrong"
    );
}

void TestTunoFirstLeg()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(60.0, 2.0),
        MakeDeviation(90.0, -3.0)
    };

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.668333,
            10.106667,
            80.0,
            1.8333,
            2017,
            0.1333
        )
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    66.0,
                    TunoPosition(),
                    2021.0
                );

    Require(
        result.IsValid(),
        "Tuno basic conversion failed"
    );

    RequireNear(
        result.compassDeviationDeg,
        1.0,
        1e-9,
        "Tuno deviation is wrong"
    );

    RequireNear(
        result.magneticCourseDeg,
        67.0,
        1e-9,
        "Tuno KM is wrong"
    );

    RequireNear(
        result.trueCourseDeg,
        69.3665,
        1e-9,
        "Tuno KR is wrong"
    );

    Require(
        !result.hasLeeway,
        "Basic conversion unexpectedly contains leeway"
    );
}

void TestTunoFirstLegWithWind()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(60.0, 2.0),
        MakeDeviation(90.0, -3.0)
    };

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.668333,
            10.106667,
            80.0,
            1.8333,
            2017,
            0.1333
        )
    );

    AddTunoLeeway(
        navigation
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourseWithWind(
                    navigation,
                    66.0,
                    TunoPosition(),
                    2021.0,
                    225.0
                );

    Require(
        result.IsValid(),
        "Tuno forward full-chain conversion failed"
    );

    Require(
        result.hasLeeway,
        "Full conversion did not expose leeway"
    );

    RequireNear(
        result.trueCourseDeg,
        69.3665,
        1e-9,
        "Forward KR is wrong"
    );

    RequireNear(
        result.leewayCorrectionDeg,
        -3.0,
        1e-9,
        "Forward leeway correction is wrong"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        66.3665,
        1e-9,
        "Forward KDw is wrong"
    );
}

void TestTunoThirdLegReverse()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(300.0, 9.0),
        MakeDeviation(330.0, 9.0)
    };

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.668333,
            10.106667,
            80.0,
            2.0,
            2021,
            0.0
        )
    );

    AddTunoLeeway(
        navigation
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCourseThroughWater(
                    navigation,
                    320.0,
                    TunoPosition(),
                    2021.0,
                    225.0
                );

    Require(
        result.IsValid(),
        "Tuno reverse full-chain conversion failed"
    );

    RequireNear(
        result.courseThroughWaterDeg,
        320.0,
        1e-9,
        "Reverse KDw changed"
    );

    RequireNear(
        result.leewayCorrectionDeg,
        5.0,
        1e-9,
        "Reverse leeway correction is wrong"
    );

    RequireNear(
        result.trueCourseDeg,
        315.0,
        1e-9,
        "Reverse KR is wrong"
    );

    RequireNear(
        result.magneticCourseDeg,
        313.0,
        1e-9,
        "Reverse KM is wrong"
    );

    RequireNear(
        result.compassDeviationDeg,
        9.0,
        1e-8,
        "Reverse deviation is wrong"
    );

    RequireNear(
        result.compassCourseDeg,
        304.0,
        1e-6,
        "Reverse KK is wrong"
    );
}

void TestCourseWrapAround()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(350.0, 3.0),
        MakeDeviation(0.0, 3.0)
    };

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.0,
            10.0,
            100.0,
            2.0,
            2025,
            0.0
        )
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    358.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.IsValid(),
        "Wrap-around conversion failed"
    );

    RequireNear(
        result.magneticCourseDeg,
        1.0,
        1e-9,
        "KM wrap-around is wrong"
    );

    RequireNear(
        result.trueCourseDeg,
        3.0,
        1e-9,
        "KR wrap-around is wrong"
    );
}

void TestWestCorrections()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(0.0, -5.0),
        MakeDeviation(10.0, -5.0)
    };

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.0,
            10.0,
            100.0,
            -4.0,
            2025,
            0.0
        )
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    2.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.IsValid(),
        "West-correction conversion failed"
    );

    RequireNear(
        result.magneticCourseDeg,
        357.0,
        1e-9,
        "West deviation conversion is wrong"
    );

    RequireNear(
        result.trueCourseDeg,
        353.0,
        1e-9,
        "West variation conversion is wrong"
    );
}

void TestMissingDeviation()
{
    task::TaskNavigationData navigation;

    navigation.magneticVariationList.push_back(
        MakeVariation(
            55.0,
            10.0,
            100.0,
            2.0,
            2025,
            0.0
        )
    );

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    90.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.error ==
            task::course::
                CourseConversionError::
                    CompassDeviationUnavailable,
        "Missing deviation should fail explicitly"
    );
}

void TestMissingVariation()
{
    task::TaskNavigationData navigation;

    navigation.compassDeviationTable = {
        MakeDeviation(
            90.0,
            0.0
        )
    };

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    90.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.error ==
            task::course::
                CourseConversionError::
                    MagneticVariationUnavailable,
        "Missing variation should fail explicitly"
    );
}

void TestInvalidCompassCourse()
{
    task::TaskNavigationData navigation;

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCompassCourse(
                    navigation,
                    360.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0
                );

    Require(
        result.error ==
            task::course::
                CourseConversionError::
                    InvalidCompassCourse,
        "360-degree KK should be rejected"
    );
}

void TestInvalidCourseThroughWater()
{
    task::TaskNavigationData navigation;

    const auto result =
        task::course::
            CourseConversionSolver::
                FromCourseThroughWater(
                    navigation,
                    -1.0,
                    task::GeoPoint{
                        55.0,
                        10.0
                    },
                    2025.0,
                    180.0
                );

    Require(
        result.error ==
            task::course::
                CourseConversionError::
                    InvalidCourseThroughWater,
        "Negative KDw should be rejected"
    );
}

}

int main()
{
    TestMagneticCourseDoesNotRequireVariation();
    TestTunoFirstLeg();
    TestTunoFirstLegWithWind();
    TestTunoThirdLegReverse();

    TestCourseWrapAround();
    TestWestCorrections();

    TestMissingDeviation();
    TestMissingVariation();

    TestInvalidCompassCourse();
    TestInvalidCourseThroughWater();

    std::cout
        << "Course conversion solver tests OK\n";

    return 0;
}
