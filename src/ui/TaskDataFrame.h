#pragma once

#include "task/TaskNavigationData.h"

#include <wx/frame.h>

class wxNotebook;
class wxPanel;

namespace task {

class TaskDataFrame : public wxFrame {
public:
    explicit TaskDataFrame(wxWindow* parent);

    void SetNavigationData(const TaskNavigationData& navigationData);

private:
    wxPanel* CreateLeewayPage(wxNotebook* notebook);
    wxPanel* CreateDeviationPage(wxNotebook* notebook);
    wxPanel* CreateNoDataPage(wxNotebook* notebook);

    void RebuildPages();

private:
    wxNotebook* m_notebook = nullptr;
    TaskNavigationData m_navigationData;
};

}