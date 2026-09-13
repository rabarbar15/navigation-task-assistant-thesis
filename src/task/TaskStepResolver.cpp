#include "task/TaskStepResolver.h"

namespace task {

bool TaskStepResolver::ResolveStepExpectations(TaskStep& step,
                                               const TaskSolution& solution)
{
    bool resolvedAnything = false;

    if (step.hasExpectedPositionId) {
        const SolutionPosition* expectedPosition =
            solution.FindPositionById(step.expectedPositionId);

        if (expectedPosition) {
            step.resolvedExpectedEnd = expectedPosition->point;
            step.hasResolvedExpectedEnd = true;
            resolvedAnything = true;
        }
    }

    if (step.hasExpectedLegId) {
        const SolutionLeg* expectedLeg =
            solution.FindLegById(step.expectedLegId);

        if (expectedLeg) {
            step.lockedStartPositionId = expectedLeg->fromPositionId;
            step.hasLockedStartPositionId = true;

            if (expectedLeg->hasCourseOverGroundDeg) {
                step.expectedCourseDeg = expectedLeg->courseOverGroundDeg;
                step.hasExpectedCourseDeg = true;
                resolvedAnything = true;
            }

            if (expectedLeg->hasDistanceNm) {
                step.expectedDistanceNm = expectedLeg->distanceNm;
                step.hasExpectedDistanceNm = true;
                resolvedAnything = true;
            }

            const SolutionPosition* startPosition =
                solution.FindPositionById(expectedLeg->fromPositionId);

            if (startPosition) {
                step.resolvedExpectedStart = startPosition->point;
                step.hasResolvedExpectedStart = true;
                resolvedAnything = true;
            }

            const SolutionPosition* endPosition =
                solution.FindPositionById(expectedLeg->toPositionId);

            if (endPosition && !step.hasResolvedExpectedEnd) {
                step.resolvedExpectedEnd = endPosition->point;
                step.hasResolvedExpectedEnd = true;
                resolvedAnything = true;
            }
        }
    }

    for (CalculationExpectedValue& expectedValue :
         step.expectedValues) {

        if (!expectedValue.UsesReferenceLeg()) {
            continue;
        }

        const SolutionLeg* referenceLeg =
            solution.FindLegById(
                expectedValue.referenceLegId
            );

        if (!referenceLeg) {
            continue;
        }

        switch (expectedValue.source) {
            case CalculationExpectedValueSource::
                ReferenceLegCourse:

                if (referenceLeg->
                        hasCourseOverGroundDeg) {

                    expectedValue.value =
                        referenceLeg->
                            courseOverGroundDeg;

                    resolvedAnything =
                        true;
                }

                break;

            case CalculationExpectedValueSource::
                ReferenceLegDistance:

                if (referenceLeg->
                        hasDistanceNm) {

                    expectedValue.value =
                        referenceLeg->
                            distanceNm;

                    resolvedAnything =
                        true;
                }

                break;

            case CalculationExpectedValueSource::
                MagneticVariation:

            case CalculationExpectedValueSource::
                CourseConversion:

                break;

            case CalculationExpectedValueSource::
                Manual:

                break;
        }
    }

    return resolvedAnything;
}

}
