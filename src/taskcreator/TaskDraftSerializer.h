#pragma once

#include "task/TaskDefinition.h"

#include <nlohmann/json.hpp>
#include <wx/string.h>

namespace taskcreator {

class TaskDraftSerializer {
public:
    static nlohmann::json ToJson(
        const task::TaskDefinition& definition
    );

    static bool SaveToFile(
        const task::TaskDefinition& definition,
        const wxString& filePath,
        wxString* errorMessage = nullptr
    );
};

} // namespace taskcreator
