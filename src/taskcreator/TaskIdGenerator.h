#pragma once

#include "task/TaskDefinition.h"

#include <string>

namespace taskcreator {

class TaskIdGenerator {
public:
    static std::string NextPoiId(
        const task::TaskDefinition& definition
    );

    static std::string NextPositionId(
        const task::TaskDefinition& definition
    );

    static std::string NextLegId(
        const task::TaskDefinition& definition
    );

    static std::string NextStepId(
        const task::TaskDefinition& definition
    );
};

} // namespace taskcreator