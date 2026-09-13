#pragma once

#include "task/TaskDefinition.h"

#include <nlohmann/json.hpp>
#include <wx/string.h>

namespace task {

class JsonTaskSerializer {
public:
    static nlohmann::json ToJson(
        const TaskDefinition& definition
    );

    static bool SaveToFile(
        const TaskDefinition& definition,
        const wxString& filePath,
        wxString* errorMessage = nullptr
    );
};

} // namespace task