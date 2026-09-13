#pragma once

#include "task/TaskStep.h"
#include "task/TaskSolution.h"

namespace task {

class TaskStepResolver {
public:
    static bool ResolveStepExpectations(TaskStep& step,
                                        const TaskSolution& solution);
};

} // namespace task