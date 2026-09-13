#pragma once

#include "task/TaskDefinition.h"

#include <cstddef>
#include <vector>
#include <wx/string.h>

namespace taskcreator {

enum class DraftIssueSeverity {
    Info,
    Warning,
    Error
};

struct DraftIssue {
    DraftIssueSeverity severity =
        DraftIssueSeverity::Info;

    wxString path;
    wxString message;
};

struct DraftValidationResult {
    std::vector<DraftIssue> issues;

    bool HasErrors() const;

    std::size_t Count(
        DraftIssueSeverity severity
    ) const;
};

class TaskDraftValidator {
public:
    static DraftValidationResult Validate(
        const task::TaskDefinition& definition
    );
};

} // namespace taskcreator