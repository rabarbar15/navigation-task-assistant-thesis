#include "task/DemoTaskFactory.h"

#include "task/JsonTaskLoader.h"
#include "DemoTaskData.h"

#include <sstream>
#include <stdexcept>

namespace task {

TaskDefinition DemoTaskFactory::CreateDemoTask()
{
    std::istringstream input(demo_data::kAuroraJson);
    TaskDefinition definition;
    wxString error;
    if (!JsonTaskLoader::LoadFromStream(input, definition, &error)) {
        throw std::runtime_error(
            "Invalid embedded Aurora demo: " + std::string(error.utf8_str()));
    }
    return definition;
}

}
