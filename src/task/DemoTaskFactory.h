#pragma once

#include "task/TaskDefinition.h"

namespace task {

class DemoTaskFactory {
public:
    static TaskDefinition CreateDemoTask();
};

} // namespace task