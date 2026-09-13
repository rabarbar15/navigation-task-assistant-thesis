#pragma once

#include "task/TaskDefinition.h"

#include <set>
#include <string>

namespace task {

/*
 * Geometry from the hidden reference solution that is
 * actually relevant to the Student Steps contained in
 * this TaskDefinition.
 *
 * TaskSolution may intentionally contain additional
 * positions and legs which are not part of the current
 * exercise.
 */
struct ReferenceSolutionSelection {
    std::set<std::string> positionIds;
    std::set<std::string> legIds;

    bool Empty() const
    {
        return
            positionIds.empty() &&
            legIds.empty();
    }
};


ReferenceSolutionSelection
BuildReferenceSolutionSelection(
    const TaskDefinition& definition
);

} // namespace task
