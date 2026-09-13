#pragma once

#include "task/TaskDefinition.h"

#include <wx/string.h>
#include <iosfwd>

namespace task {

class JsonTaskLoader {
public:
    // Shared parser for file imports and the embedded demo.
    static bool LoadFromStream(std::istream& input,
                               TaskDefinition& outDefinition,
                               wxString* errorMessage = nullptr);

    static bool LoadFromFile(const wxString& filePath,
                             TaskDefinition& outDefinition,
                             wxString* errorMessage = nullptr);
};

} // namespace task