#pragma once

#include "task/TaskDefinition.h"

#include <wx/string.h>

namespace taskcreator {

class TaskDraftLoader {
public:
    static bool IsDraftFile(
        const wxString& filePath
    );

    static bool LoadFromFile(
        const wxString& filePath,
        task::TaskDefinition& outDefinition,
        wxString* errorMessage = nullptr
    );
};

} // namespace taskcreator
