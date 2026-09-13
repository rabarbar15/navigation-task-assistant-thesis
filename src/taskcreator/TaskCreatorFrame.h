#pragma once

#include "taskcreator/TaskCreatorController.h"

#include <wx/frame.h>
#include <functional>
#include <string>

class wxButton;
class wxCommandEvent;
class wxListBox;
class wxSimplebook;
class wxStaticText;
class wxWindow;

namespace taskcreator {
class TaskMetaPage;
class TaskNavigationPage;
class TaskNavigationPage;
class TaskMapPage;
class TaskReferenceSolutionPage;
class TaskStudentStepsPage;
class TaskReviewPage;
class TaskCreatorFrame final : public wxFrame {
public:
    using PreviewCallback =
        std::function<void(
            task::TaskDefinition
        )>;

    using MapPickRequestCallback =
        std::function<void()>;

    using DraftChangedCallback =
        std::function<void()>;

    TaskCreatorFrame(
        wxWindow* parent,
        PreviewCallback onPreviewRequested = {},
        MapPickRequestCallback
            onReferencePositionPickRequested = {},
        MapPickRequestCallback
            onPoiPickRequested = {},
        MapPickRequestCallback
            onTaskAreaPickRequested = {},
        MapPickRequestCallback
            onUseCurrentViewRequested = {}
    );

    void RequestReferencePositionPick();
    void RequestPoiPick();
    void RequestTaskAreaPick();
    void RequestUseCurrentView();

    void NotifyTaskAreaFirstCornerSelected(
        double latitude,
        double longitude
    );

    void SetTaskAreaBoundsFromMap(
        double northLatitude,
        double southLatitude,
        double westLongitude,
        double eastLongitude
    );

    void SetSelectedReferencePositionFromMap(
        double latitude,
        double longitude
    );

    void SetSelectedPoiFromMap(
        double latitude,
        double longitude
    );

    const task::TaskDefinition&
    GetDefinition() const;

    void SetDraftChangedCallback(
        DraftChangedCallback callback
    );

    const std::string&
    GetSelectedReferencePositionId() const;

    void SetSelectedReferencePositionId(
        const std::string& positionId
    );

    const std::string&
    GetSelectedReferenceLegId() const;

    void SetSelectedReferenceLegId(
        const std::string& legId
    );

    const std::string&
    GetSelectedPoiId() const;

    void SetSelectedPoiId(
        const std::string& poiId
    );

private:
    enum class PageIndex {
        Meta = 0,
        Navigation,
        Map,
        ReferenceSolution,
        StudentSteps,
        Review
    };

    void BuildUi();

    // wxWindow* CreatePlaceholderPage(
    //     wxWindow* parent,
    //     const wxString& title,
    //     const wxString& description
    // );

    void RefreshDraftPresentation();

    void OnPageSelected(
        wxCommandEvent& event
    );

    void OnToggleNavigationPanel(
        wxCommandEvent& event
    );

    void OnImportJson(
        wxCommandEvent& event
    );

    void OnSaveDraft(
        wxCommandEvent& event
    );

    void OnPreview(
        wxCommandEvent& event
    );

    void OnExportJson(
        wxCommandEvent& event
    );

    void OnClose(
        wxCloseEvent& event
    );

    void OnDraftChanged();

    void ReloadAllPages();

    void OnNewTask(
        wxCommandEvent& event
    );

    TaskCreatorController m_controller;

    wxListBox* m_navigationList = nullptr;
    wxSimplebook* m_pageBook = nullptr;

    wxStaticText* m_navigationTitle = nullptr;
    wxButton* m_navigationToggleButton = nullptr;

    bool m_navigationCollapsed = false;
    int m_navigationExpandedWidth = 0;

    wxStaticText* m_draftNameText = nullptr;
    wxStaticText* m_statusText = nullptr;

    wxButton* m_newTaskButton = nullptr;

    wxButton* m_importButton = nullptr;
    wxButton* m_saveDraftButton = nullptr;
    wxButton* m_previewButton = nullptr;
    wxButton* m_exportButton = nullptr;
    TaskMetaPage* m_metaPage = nullptr;

    TaskNavigationPage*
        m_navigationPage = nullptr;

    TaskMapPage*
        m_mapPage = nullptr;

    TaskReferenceSolutionPage*
        m_referenceSolutionPage = nullptr;

    TaskStudentStepsPage*
        m_studentStepsPage = nullptr;

    TaskReviewPage*
        m_reviewPage = nullptr;

    PreviewCallback m_onPreviewRequested;

    MapPickRequestCallback
        m_onReferencePositionPickRequested;

    MapPickRequestCallback
        m_onPoiPickRequested;

    MapPickRequestCallback
        m_onTaskAreaPickRequested;

    MapPickRequestCallback
        m_onUseCurrentViewRequested;

    DraftChangedCallback
        m_onDraftChangedForMap;

    std::string
        m_selectedReferencePositionId;

    std::string
        m_selectedReferenceLegId;

    std::string
        m_selectedPoiId;
};

} // namespace taskcreator