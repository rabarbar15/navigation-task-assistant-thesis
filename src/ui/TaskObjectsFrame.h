#pragma once

#include "task/TaskPoi.h"

#include <functional>
#include <string>
#include <vector>

#include <wx/frame.h>

class wxButton;
class wxListCtrl;
class wxStaticText;
class wxTextCtrl;

namespace task {

class TaskObjectsFrame : public wxFrame {
public:
    struct Callbacks {
        std::function<void(const TaskPoi&)>
            onCenterSelected;

        std::function<void(const TaskPoi&)>
            onHighlightSelected;
    };

    TaskObjectsFrame(
        wxWindow* parent,
        const Callbacks& callbacks
    );

    void SetPois(
        const std::vector<TaskPoi>& pois
    );

    void SetHighlightedPoiId(
        const std::string& poiId
    );

private:
    void PopulateList();
    void UpdateColumnWidths();
    void UpdateSelectionState();

    const TaskPoi*
    GetSelectedPoi() const;

private:
    wxStaticText* m_statusText = nullptr;
    wxListCtrl* m_listCtrl = nullptr;

    wxButton* m_centerButton = nullptr;
    wxButton* m_highlightButton = nullptr;
    wxButton* m_closeButton = nullptr;

    wxTextCtrl* m_descriptionText = nullptr;

    std::vector<TaskPoi> m_displayedPois;
    std::string m_highlightedPoiId;

    Callbacks m_callbacks;
};

} // namespace task
