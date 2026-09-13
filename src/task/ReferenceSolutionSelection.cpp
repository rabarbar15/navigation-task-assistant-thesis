#include "task/ReferenceSolutionSelection.h"

namespace task {

ReferenceSolutionSelection
BuildReferenceSolutionSelection(
    const TaskDefinition& definition
)
{
    ReferenceSolutionSelection selection;

    const TaskSolution& solution =
        definition.solution;

    for (const TaskStep& step : definition.steps) {

        if (
            step.hasExpectedPositionId &&
            !step.expectedPositionId.empty()
        ) {
            selection.positionIds.insert(
                step.expectedPositionId
            );
        }

        if (
            step.hasLockedStartPositionId &&
            !step.lockedStartPositionId.empty()
        ) {
            selection.positionIds.insert(
                step.lockedStartPositionId
            );
        }

        if (
            !step.hasExpectedLegId ||
            step.expectedLegId.empty()
        ) {
            continue;
        }

        selection.legIds.insert(
            step.expectedLegId
        );

        const SolutionLeg* leg =
            solution.FindLegById(
                step.expectedLegId
            );

        if (!leg) {
            continue;
        }

        if (!leg->fromPositionId.empty()) {
            selection.positionIds.insert(
                leg->fromPositionId
            );
        }

        if (!leg->toPositionId.empty()) {
            selection.positionIds.insert(
                leg->toPositionId
            );
        }
    }

    return selection;
}

}
