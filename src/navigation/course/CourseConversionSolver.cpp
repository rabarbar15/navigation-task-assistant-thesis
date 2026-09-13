#include "navigation/course/CourseConversionSolver.h"

#include "navigation/compass/CompassDeviationResolver.h"
#include "navigation/leeway/LeewayResolver.h"
#include "navigation/magnetic/MagneticVariationResolver.h"

#include <array>
#include <cmath>
#include <vector>

namespace task {
namespace course {

namespace {

constexpr double kAngleEpsilonDeg =
    1e-8;

double NormalizeCourseDeg(
    double courseDeg
)
{
    double result =
        std::fmod(
            courseDeg,
            360.0
        );

    if (result < 0.0) {
        result += 360.0;
    }

    if (result >= 360.0) {
        result -= 360.0;
    }

    return result;
}

double SignedAngularDifferenceDeg(
    double firstDeg,
    double secondDeg
)
{
    double difference =
        NormalizeCourseDeg(
            firstDeg -
            secondDeg
        );

    if (difference > 180.0) {
        difference -= 360.0;
    }

    return difference;
}

bool IsValidCourseDeg(
    double courseDeg
)
{
    return
        std::isfinite(courseDeg) &&
        courseDeg >= 0.0 &&
        courseDeg < 360.0;
}

struct ReverseLeewayResult {
    bool found = false;
    bool ambiguous = false;

    double trueCourseDeg = 0.0;

    leeway::LeewayResolution
        resolution;
};

void AddUniqueCorrection(
    std::vector<double>& corrections,
    double correctionDeg
)
{
    if (!std::isfinite(correctionDeg)) {
        return;
    }

    for (double existing :
         corrections) {

        if (
            std::fabs(
                existing -
                correctionDeg
            ) <=
            kAngleEpsilonDeg
        ) {
            return;
        }
    }

    corrections.push_back(
        correctionDeg
    );
}

ReverseLeewayResult
ResolveTrueCourseFromCourseThroughWater(
    const LeewayData& leewayData,
    double courseThroughWaterDeg,
    double windFromDeg
)
{
    ReverseLeewayResult result;

    std::vector<double>
        candidateCorrections;

    AddUniqueCorrection(
        candidateCorrections,
        0.0
    );

    const std::array<
        const LeewayRange*,
        4
    > ranges = {{
        &leewayData.closeHauled,
        &leewayData.beamReach,
        &leewayData.broadReach,
        &leewayData.running
    }};

    for (
        const LeewayRange* range :
        ranges
    ) {
        if (
            !range ||
            !range->isValid ||
            !std::isfinite(
                range->valueDeg
            ) ||
            range->valueDeg < 0.0
        ) {
            continue;
        }

        AddUniqueCorrection(
            candidateCorrections,
            range->valueDeg
        );

        AddUniqueCorrection(
            candidateCorrections,
            -range->valueDeg
        );
    }

    std::vector<
        ReverseLeewayResult
    > validCandidates;

    for (
        double correctionDeg :
        candidateCorrections
    ) {
        const double
            candidateTrueCourseDeg =
                NormalizeCourseDeg(
                    courseThroughWaterDeg -
                    correctionDeg
                );

        const leeway::
            LeewayResolution resolution =
                leeway::
                    LeewayResolver::Resolve(
                        leewayData,
                        candidateTrueCourseDeg,
                        windFromDeg
                    );

        if (!resolution.found) {
            continue;
        }

        if (
            std::fabs(
                SignedAngularDifferenceDeg(
                    resolution
                        .courseThroughWaterDeg,
                    courseThroughWaterDeg
                )
            ) >
            kAngleEpsilonDeg
        ) {
            continue;
        }

        bool duplicate =
            false;

        for (
            const ReverseLeewayResult&
                existing :
            validCandidates
        ) {
            if (
                std::fabs(
                    SignedAngularDifferenceDeg(
                        existing.trueCourseDeg,
                        candidateTrueCourseDeg
                    )
                ) <=
                kAngleEpsilonDeg
            ) {
                duplicate =
                    true;

                break;
            }
        }

        if (duplicate) {
            continue;
        }

        ReverseLeewayResult candidate;

        candidate.found =
            true;

        candidate.trueCourseDeg =
            candidateTrueCourseDeg;

        candidate.resolution =
            resolution;

        validCandidates.push_back(
            candidate
        );
    }

    if (validCandidates.empty()) {
        return result;
    }

    if (validCandidates.size() > 1) {
        result.ambiguous =
            true;

        return result;
    }

    return validCandidates.front();
}

bool EvaluateCompassResidual(
    const std::vector<
        CompassDeviationEntry
    >& table,
    double compassCourseDeg,
    double targetMagneticCourseDeg,
    double& outResidualDeg,
    double& outDeviationDeg
)
{
    const compass::
        CompassDeviationResolution
            deviation =
                compass::
                    CompassDeviationResolver::
                        Resolve(
                            table,
                            NormalizeCourseDeg(
                                compassCourseDeg
                            )
                        );

    if (!deviation.found) {
        return false;
    }

    const double
        calculatedMagneticCourseDeg =
            NormalizeCourseDeg(
                compassCourseDeg +
                deviation.deviationDeg
            );

    outResidualDeg =
        SignedAngularDifferenceDeg(
            calculatedMagneticCourseDeg,
            targetMagneticCourseDeg
        );

    outDeviationDeg =
        deviation.deviationDeg;

    return
        std::isfinite(
            outResidualDeg
        );
}

bool SolveCompassCourseFromMagneticCourse(
    const std::vector<
        CompassDeviationEntry
    >& table,
    double magneticCourseDeg,
    double& outCompassCourseDeg,
    double& outDeviationDeg
)
{

    constexpr int kSampleCount =
        1440;

    constexpr double kSampleStepDeg =
        360.0 /
        static_cast<double>(
            kSampleCount
        );

    bool previousValid =
        false;

    double previousHeadingDeg =
        0.0;

    double previousResidualDeg =
        0.0;

    double bestHeadingDeg =
        0.0;

    double bestDeviationDeg =
        0.0;

    double bestAbsoluteResidualDeg =
        1e100;

    for (
        int index = 0;
        index <= kSampleCount;
        ++index
    ) {
        const double headingDeg =
            index == kSampleCount
                ? 360.0
                : index *
                    kSampleStepDeg;

        double residualDeg =
            0.0;

        double deviationDeg =
            0.0;

        const bool currentValid =
            EvaluateCompassResidual(
                table,
                headingDeg,
                magneticCourseDeg,
                residualDeg,
                deviationDeg
            );

        if (!currentValid) {
            previousValid =
                false;

            continue;
        }

        const double absoluteResidualDeg =
            std::fabs(
                residualDeg
            );

        if (
            absoluteResidualDeg <
            bestAbsoluteResidualDeg
        ) {
            bestAbsoluteResidualDeg =
                absoluteResidualDeg;

            bestHeadingDeg =
                headingDeg;

            bestDeviationDeg =
                deviationDeg;
        }

        if (
            absoluteResidualDeg <=
            kAngleEpsilonDeg
        ) {
            outCompassCourseDeg =
                NormalizeCourseDeg(
                    headingDeg
                );

            outDeviationDeg =
                deviationDeg;

            return true;
        }

        if (previousValid) {

            const bool residualContinuous =
                std::fabs(
                    residualDeg -
                    previousResidualDeg
                ) < 180.0;

            const bool changesSign =
                (
                    previousResidualDeg <
                        0.0 &&
                    residualDeg >
                        0.0
                ) ||
                (
                    previousResidualDeg >
                        0.0 &&
                    residualDeg <
                        0.0
                );

            if (
                residualContinuous &&
                changesSign
            ) {
                double leftHeadingDeg =
                    previousHeadingDeg;

                double rightHeadingDeg =
                    headingDeg;

                double leftResidualDeg =
                    previousResidualDeg;

                double rightResidualDeg =
                    residualDeg;

                for (
                    int iteration = 0;
                    iteration < 80;
                    ++iteration
                ) {
                    const double midHeadingDeg =
                        0.5 *
                        (
                            leftHeadingDeg +
                            rightHeadingDeg
                        );

                    double midResidualDeg =
                        0.0;

                    double midDeviationDeg =
                        0.0;

                    if (
                        !EvaluateCompassResidual(
                            table,
                            midHeadingDeg,
                            magneticCourseDeg,
                            midResidualDeg,
                            midDeviationDeg
                        )
                    ) {
                        break;
                    }

                    if (
                        std::fabs(
                            midResidualDeg
                        ) <=
                        kAngleEpsilonDeg
                    ) {
                        outCompassCourseDeg =
                            NormalizeCourseDeg(
                                midHeadingDeg
                            );

                        outDeviationDeg =
                            midDeviationDeg;

                        return true;
                    }

                    const bool sameSideAsLeft =
                        (
                            leftResidualDeg <
                                0.0 &&
                            midResidualDeg <
                                0.0
                        ) ||
                        (
                            leftResidualDeg >
                                0.0 &&
                            midResidualDeg >
                                0.0
                        );

                    if (sameSideAsLeft) {
                        leftHeadingDeg =
                            midHeadingDeg;

                        leftResidualDeg =
                            midResidualDeg;
                    }
                    else {
                        rightHeadingDeg =
                            midHeadingDeg;

                        rightResidualDeg =
                            midResidualDeg;
                    }

                    (void)rightResidualDeg;
                }

                const double candidateHeadingDeg =
                    0.5 *
                    (
                        leftHeadingDeg +
                        rightHeadingDeg
                    );

                double candidateResidualDeg =
                    0.0;

                double candidateDeviationDeg =
                    0.0;

                if (
                    EvaluateCompassResidual(
                        table,
                        candidateHeadingDeg,
                        magneticCourseDeg,
                        candidateResidualDeg,
                        candidateDeviationDeg
                    ) &&
                    std::fabs(
                        candidateResidualDeg
                    ) <= 1e-6
                ) {
                    outCompassCourseDeg =
                        NormalizeCourseDeg(
                            candidateHeadingDeg
                        );

                    outDeviationDeg =
                        candidateDeviationDeg;

                    return true;
                }
            }
        }

        previousValid =
            true;

        previousHeadingDeg =
            headingDeg;

        previousResidualDeg =
            residualDeg;
    }

    if (
        bestAbsoluteResidualDeg <=
        1e-6
    ) {
        outCompassCourseDeg =
            NormalizeCourseDeg(
                bestHeadingDeg
            );

        outDeviationDeg =
            bestDeviationDeg;

        return true;
    }

    return false;
}

void FillLeewayResult(
    CourseConversionResult& result,
    const leeway::LeewayResolution& leewayResolution
)
{
    result.hasLeeway =
        true;

    result.windFromDeg =
        leewayResolution
            .windFromDeg;

    result.relativeWindAngleDeg =
        leewayResolution
            .relativeWindAngleDeg;

    result.leewayMagnitudeDeg =
        leewayResolution
            .leewayMagnitudeDeg;

    result.leewayCorrectionDeg =
        leewayResolution
            .correctionDeg;

    result.courseThroughWaterDeg =
        leewayResolution
            .courseThroughWaterDeg;
}

}

CourseConversionResult
CourseConversionSolver::FromCompassCourseToMagnetic(
    const TaskNavigationData& navigation,
    double compassCourseDeg
)
{
    CourseConversionResult result;

    if (!IsValidCourseDeg(
            compassCourseDeg
        )) {

        result.error =
            CourseConversionError::
                InvalidCompassCourse;

        return result;
    }

    result.compassCourseDeg =
        compassCourseDeg;

    const compass::
        CompassDeviationResolution
            deviationResolution =
                compass::
                    CompassDeviationResolver::
                        Resolve(
                            navigation
                                .compassDeviationTable,
                            compassCourseDeg
                        );

    if (
        !deviationResolution.found ||
        !std::isfinite(
            deviationResolution.deviationDeg
        )
    ) {
        result.error =
            CourseConversionError::
                CompassDeviationUnavailable;

        return result;
    }

    result.compassDeviationDeg =
        deviationResolution.deviationDeg;

    result.magneticCourseDeg =
        NormalizeCourseDeg(
            result.compassCourseDeg +
            result.compassDeviationDeg
        );

    return result;
}

CourseConversionResult
CourseConversionSolver::FromCompassCourse(
    const TaskNavigationData& navigation,
    double compassCourseDeg,
    const GeoPoint& position,
    double decimalYear
)
{
    CourseConversionResult result;

    if (!IsValidCourseDeg(
            compassCourseDeg
        )) {

        result.error =
            CourseConversionError::
                InvalidCompassCourse;

        return result;
    }

    result.compassCourseDeg =
        compassCourseDeg;

    const compass::
        CompassDeviationResolution
            deviationResolution =
                compass::
                    CompassDeviationResolver::
                        Resolve(
                            navigation
                                .compassDeviationTable,
                            compassCourseDeg
                        );

    if (
        !deviationResolution.found ||
        !std::isfinite(
            deviationResolution
                .deviationDeg
        )
    ) {
        result.error =
            CourseConversionError::
                CompassDeviationUnavailable;

        return result;
    }

    result.compassDeviationDeg =
        deviationResolution.deviationDeg;

    result.magneticCourseDeg =
        NormalizeCourseDeg(
            result.compassCourseDeg +
            result.compassDeviationDeg
        );

    const magnetic::
        MagneticVariationResolution
            variationResolution =
                magnetic::
                    MagneticVariationResolver::
                        Resolve(
                            navigation
                                .magneticVariationList,
                            position,
                            decimalYear
                        );

    if (
        !variationResolution.found ||
        !std::isfinite(
            variationResolution
                .variationDeg
        )
    ) {
        result.error =
            CourseConversionError::
                MagneticVariationUnavailable;

        return result;
    }

    result.magneticVariationDeg =
        variationResolution
            .variationDeg;

    result.trueCourseDeg =
        NormalizeCourseDeg(
            result.magneticCourseDeg +
            result.magneticVariationDeg
        );

    return result;
}

CourseConversionResult
CourseConversionSolver::FromCompassCourseWithWind(
    const TaskNavigationData& navigation,
    double compassCourseDeg,
    const GeoPoint& position,
    double decimalYear,
    double windFromDeg
)
{
    CourseConversionResult result =
        FromCompassCourse(
            navigation,
            compassCourseDeg,
            position,
            decimalYear
        );

    if (!result.IsValid()) {
        return result;
    }

    if (!std::isfinite(
            windFromDeg
        )) {

        result.error =
            CourseConversionError::
                InvalidWindDirection;

        return result;
    }

    const leeway::
        LeewayResolution
            leewayResolution =
                leeway::
                    LeewayResolver::Resolve(
                        navigation.leeway,
                        result.trueCourseDeg,
                        windFromDeg
                    );

    if (!leewayResolution.found) {
        result.error =
            CourseConversionError::
                LeewayUnavailable;

        return result;
    }

    FillLeewayResult(
        result,
        leewayResolution
    );

    return result;
}

CourseConversionResult
CourseConversionSolver::FromCourseThroughWater(
    const TaskNavigationData& navigation,
    double courseThroughWaterDeg,
    const GeoPoint& position,
    double decimalYear,
    double windFromDeg
)
{
    CourseConversionResult result;

    if (!IsValidCourseDeg(
            courseThroughWaterDeg
        )) {

        result.error =
            CourseConversionError::
                InvalidCourseThroughWater;

        return result;
    }

    if (!std::isfinite(
            windFromDeg
        )) {

        result.error =
            CourseConversionError::
                InvalidWindDirection;

        return result;
    }

    const ReverseLeewayResult
        reverseLeeway =
            ResolveTrueCourseFromCourseThroughWater(
                navigation.leeway,
                courseThroughWaterDeg,
                windFromDeg
            );

    if (reverseLeeway.ambiguous) {
        result.error =
            CourseConversionError::
                LeewayReverseAmbiguous;

        return result;
    }

    if (!reverseLeeway.found) {
        result.error =
            CourseConversionError::
                LeewayUnavailable;

        return result;
    }

    result.trueCourseDeg =
        reverseLeeway.trueCourseDeg;

    FillLeewayResult(
        result,
        reverseLeeway.resolution
    );

    result.courseThroughWaterDeg =
        courseThroughWaterDeg;

    const magnetic::
        MagneticVariationResolution
            variationResolution =
                magnetic::
                    MagneticVariationResolver::
                        Resolve(
                            navigation
                                .magneticVariationList,
                            position,
                            decimalYear
                        );

    if (!variationResolution.found) {
        result.error =
            CourseConversionError::
                MagneticVariationUnavailable;

        return result;
    }

    result.magneticVariationDeg =
        variationResolution
            .variationDeg;

    result.magneticCourseDeg =
        NormalizeCourseDeg(
            result.trueCourseDeg -
            result.magneticVariationDeg
        );

    double compassCourseDeg =
        0.0;

    double deviationDeg =
        0.0;

    if (
        !SolveCompassCourseFromMagneticCourse(
            navigation
                .compassDeviationTable,
            result.magneticCourseDeg,
            compassCourseDeg,
            deviationDeg
        )
    ) {
        result.error =
            CourseConversionError::
                CompassCourseUnavailable;

        return result;
    }

    result.compassCourseDeg =
        compassCourseDeg;

    result.compassDeviationDeg =
        deviationDeg;

    return result;
}

}
}
