#pragma once

#include "task/GeoBounds.h"
#include "task/TaskSolution.h"
#include "task/TaskStep.h"
#include "task/TaskNavigationData.h"
#include "task/TaskPoi.h"

#include <string>
#include <vector>
#include <wx/string.h>

namespace task {

struct TaskMeta {
    wxString title;
    wxString description;
    wxString author;
    wxString contentMd;
};

struct TaskDefinition {
    std::string schemaVersion = "2.0.0";

    TaskMeta meta;

    wxString chartFileName;
    bool hasChartFileName = false;
    GeoBounds chartBounds;

    TaskSolution solution;
    std::vector<TaskStep> steps;
    TaskNavigationData navigation;
    std::vector<TaskPoi> pois;

    bool isValid = false;
};

} // namespace task