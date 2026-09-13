#include "taskcreator/TaskCreatorFrame.h"

#include <wx/button.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/listbox.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/splitter.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <utility>
#include "taskcreator/pages/TaskMetaPage.h"
#include "taskcreator/pages/TaskNavigationPage.h"
#include "taskcreator/pages/TaskMapPage.h"
#include "taskcreator/pages/TaskReferenceSolutionPage.h"
#include "taskcreator/pages/TaskStudentStepsPage.h"
#include "taskcreator/pages/TaskReviewPage.h"
#include "taskcreator/NumericInputFilter.h"

namespace taskcreator {

namespace {

wxString DraftDisplayName(
    const TaskDraft& draft
)
{
    if (!draft.HasSourceFile()) {
        return _("New draft");
    }

    const wxFileName fileName(
        draft.GetSourceFilePath()
    );

    if (fileName.GetFullName().IsEmpty()) {
        return draft.GetSourceFilePath();
    }

    return fileName.GetFullName();
}

}

TaskCreatorFrame::TaskCreatorFrame(
    wxWindow* parent,
    PreviewCallback onPreviewRequested,
    MapPickRequestCallback
        onReferencePositionPickRequested,
    MapPickRequestCallback
        onPoiPickRequested,
    MapPickRequestCallback
        onTaskAreaPickRequested,
    MapPickRequestCallback
        onUseCurrentViewRequested
)
    : wxFrame(
          parent,
          wxID_ANY,
          _("Task Creator"),
          wxDefaultPosition,
          wxSize(1000, 760),
          wxDEFAULT_FRAME_STYLE |
              wxRESIZE_BORDER |
              wxFRAME_FLOAT_ON_PARENT
      ),
      m_onPreviewRequested(
          std::move(
              onPreviewRequested
          )
      ),
      m_onReferencePositionPickRequested(
          std::move(
              onReferencePositionPickRequested
          )
      ),
      m_onPoiPickRequested(
          std::move(
              onPoiPickRequested
          )
      ),
      m_onTaskAreaPickRequested(
          std::move(
              onTaskAreaPickRequested
          )
      ),
      m_onUseCurrentViewRequested(
          std::move(
              onUseCurrentViewRequested
          )
      )
{
    SetMinSize(
        FromDIP(
            wxSize(1080, 700)
        )
    );

    SetSize(
        FromDIP(
            wxSize(1240, 820)
        )
    );

    BuildUi();
    RefreshDraftPresentation();

    Bind(
        wxEVT_CLOSE_WINDOW,
        &TaskCreatorFrame::OnClose,
        this
    );

    CentreOnParent();
}

const task::TaskDefinition&
TaskCreatorFrame::GetDefinition() const
{
    return m_controller.GetDefinition();
}

void TaskCreatorFrame::SetDraftChangedCallback(
    DraftChangedCallback callback
)
{
    m_onDraftChangedForMap =
        std::move(callback);
}

const std::string&
TaskCreatorFrame::GetSelectedReferencePositionId() const
{
    return m_selectedReferencePositionId;
}

void TaskCreatorFrame::SetSelectedReferencePositionId(
    const std::string& positionId
)
{
    if (m_selectedReferencePositionId ==
        positionId) {

        return;
    }

    m_selectedReferencePositionId =
        positionId;

    if (m_onDraftChangedForMap) {
        m_onDraftChangedForMap();
    }
}

const std::string&
TaskCreatorFrame::GetSelectedReferenceLegId() const
{
    return m_selectedReferenceLegId;
}

void TaskCreatorFrame::SetSelectedReferenceLegId(
    const std::string& legId
)
{
    if (m_selectedReferenceLegId == legId) {
        return;
    }

    m_selectedReferenceLegId =
        legId;

    if (m_onDraftChangedForMap) {
        m_onDraftChangedForMap();
    }
}

const std::string&
TaskCreatorFrame::GetSelectedPoiId() const
{
    return m_selectedPoiId;
}

void TaskCreatorFrame::SetSelectedPoiId(
    const std::string& poiId
)
{
    if (m_selectedPoiId == poiId) {
        return;
    }

    m_selectedPoiId =
        poiId;

    if (m_onDraftChangedForMap) {
        m_onDraftChangedForMap();
    }
}

void TaskCreatorFrame::RequestReferencePositionPick()
{
    if (!m_onReferencePositionPickRequested) {
        m_statusText->SetLabel(
            _("Map picking is unavailable.")
        );

        return;
    }

    m_statusText->SetLabel(
        _(
            "Click a reference position "
            "on the OpenCPN chart."
        )
    );

    m_onReferencePositionPickRequested();
}

void TaskCreatorFrame::RequestPoiPick()
{
    if (!m_onPoiPickRequested) {
        m_statusText->SetLabel(
            _("Map picking is unavailable.")
        );

        return;
    }

    m_statusText->SetLabel(
        _(
            "Click the selected POI "
            "position on the OpenCPN chart."
        )
    );

    m_onPoiPickRequested();
}

void TaskCreatorFrame::RequestTaskAreaPick()
{
    if (!m_onTaskAreaPickRequested) {
        m_statusText->SetLabel(
            _("Map picking is unavailable.")
        );

        return;
    }

    m_statusText->SetLabel(
        _(
            "Click the first corner of the task area "
            "on the OpenCPN chart."
        )
    );

    m_onTaskAreaPickRequested();
}

void TaskCreatorFrame::RequestUseCurrentView()
{
    if (!m_onUseCurrentViewRequested) {
        m_statusText->SetLabel(
            _("Current chart view is unavailable.")
        );

        return;
    }

    m_onUseCurrentViewRequested();
}

void TaskCreatorFrame::NotifyTaskAreaFirstCornerSelected(
    double latitude,
    double longitude
)
{
    m_statusText->SetLabel(
        wxString::Format(
            _(
                "First corner selected at %.6f, %.6f. "
                "Click the opposite corner."
            ),
            latitude,
            longitude
        )
    );
}

void TaskCreatorFrame::SetTaskAreaBoundsFromMap(
    double northLatitude,
    double southLatitude,
    double westLongitude,
    double eastLongitude
)
{
    if (!m_mapPage) {
        return;
    }

    m_mapPage->SetTaskAreaBoundsFromMap(
        northLatitude,
        southLatitude,
        westLongitude,
        eastLongitude
    );

    m_statusText->SetLabel(
        _("Task area updated from the OpenCPN chart.")
    );
}

void TaskCreatorFrame::SetSelectedReferencePositionFromMap(
    double latitude,
    double longitude
)
{
    if (!m_referenceSolutionPage) {
        return;
    }

    m_referenceSolutionPage
        ->SetSelectedPositionFromMap(
            latitude,
            longitude
        );

    m_statusText->SetLabel(
        wxString::Format(
            _(
                "Reference position updated "
                "to %.6f, %.6f."
            ),
            latitude,
            longitude
        )
    );
}

void TaskCreatorFrame::SetSelectedPoiFromMap(
    double latitude,
    double longitude
)
{
    if (!m_mapPage) {
        return;
    }

    m_mapPage->SetSelectedPoiFromMap(
        latitude,
        longitude
    );

    m_statusText->SetLabel(
        wxString::Format(
            _(
                "POI position updated "
                "to %.6f, %.6f."
            ),
            latitude,
            longitude
        )
    );
}

void TaskCreatorFrame::BuildUi()
{
    auto* rootPanel =
        new wxPanel(this);

    auto* rootSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* headerSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    auto* titleText =
        new wxStaticText(
            rootPanel,
            wxID_ANY,
            _("Task Creator")
        );

    wxFont titleFont =
        titleText->GetFont();

    titleFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    titleFont.SetPointSize(
        titleFont.GetPointSize() + 2
    );

    titleText->SetFont(
        titleFont
    );

    m_draftNameText =
        new wxStaticText(
            rootPanel,
            wxID_ANY,
            _("New draft")
        );

    headerSizer->Add(
        titleText,
        0,
        wxALIGN_CENTER_VERTICAL
    );

    headerSizer->AddStretchSpacer();

    headerSizer->Add(
        new wxStaticText(
            rootPanel,
            wxID_ANY,
            _("Draft:")
        ),
        0,
        wxALIGN_CENTER_VERTICAL |
            wxRIGHT,
        6
    );

    headerSizer->Add(
        m_draftNameText,
        0,
        wxALIGN_CENTER_VERTICAL
    );

    rootSizer->Add(
        headerSizer,
        0,
        wxEXPAND | wxALL,
        12
    );

    rootSizer->Add(
        new wxStaticLine(
            rootPanel
        ),
        0,
        wxEXPAND
    );

    auto* splitter =
        new wxSplitterWindow(
            rootPanel,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxSP_LIVE_UPDATE |
                wxSP_3D
        );

    splitter->SetMinimumPaneSize(
        splitter->FromDIP(44)
    );

    splitter->SetSashGravity(
        0.0
    );

    auto* navigationPanel =
        new wxPanel(splitter);

    navigationPanel->SetMinSize(
        navigationPanel->FromDIP(
            wxSize(260, -1)
        )
    );

    auto* navigationSizer =
        new wxBoxSizer(
            wxVERTICAL
        );

    auto* navigationHeaderSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_navigationTitle =
        new wxStaticText(
            navigationPanel,
            wxID_ANY,
            _("Sections")
        );

    wxFont navigationFont =
        m_navigationTitle->GetFont();

    navigationFont.SetWeight(
        wxFONTWEIGHT_BOLD
    );

    m_navigationTitle->SetFont(
        navigationFont
    );

    m_navigationToggleButton =
        new wxButton(
            navigationPanel,
            wxID_ANY,
            "<",
            wxDefaultPosition,
            wxDefaultSize,
            wxBU_EXACTFIT
        );

    m_navigationToggleButton->SetMinSize(
        navigationPanel->FromDIP(
            wxSize(28, 28)
        )
    );

    m_navigationToggleButton->SetToolTip(
        _("Collapse sections")
    );

    navigationHeaderSizer->Add(
        m_navigationTitle,
        1,
        wxALIGN_CENTER_VERTICAL
    );

    navigationHeaderSizer->Add(
        m_navigationToggleButton,
        0,
        wxALIGN_CENTER_VERTICAL |
            wxLEFT,
        6
    );

    navigationSizer->Add(
        navigationHeaderSizer,
        0,
        wxEXPAND | wxALL,
        8
    );

    const wxString pageNames[] = {
        _("1. Information"),
        _("2. Navigation"),
        _("3. Chart and POI"),
        _("4. Reference solution"),
        _("5. Student steps"),
        _("6. Review")
    };

    m_navigationList =
        new wxListBox(
            navigationPanel,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            WXSIZEOF(pageNames),
            pageNames,
            wxLB_SINGLE
        );

    navigationSizer->Add(
        m_navigationList,
        1,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxBOTTOM,
        8
    );

    navigationPanel->SetSizer(
        navigationSizer
    );

    m_pageBook =
        new wxSimplebook(
            splitter,
            wxID_ANY
        );

    m_metaPage =
        new TaskMetaPage(
            m_pageBook,
            m_controller,
            [this]() {
                OnDraftChanged();
            }
        );

    m_pageBook->AddPage(
        m_metaPage,
        _("Information")
    );

    m_navigationPage =
        new TaskNavigationPage(
            m_pageBook,
            m_controller,
            [this]() {
                OnDraftChanged();
            }
        );

    m_pageBook->AddPage(
        m_navigationPage,
        _("Navigation")
    );

    m_mapPage =
        new TaskMapPage(
            m_pageBook,
            m_controller,
            [this]() {
                OnDraftChanged();
            },
            [this]() {
                RequestTaskAreaPick();
            },
            [this]() {
                RequestUseCurrentView();
            }
        );

    m_pageBook->AddPage(
        m_mapPage,
        _("Map & POI")
    );

    m_referenceSolutionPage =
        new TaskReferenceSolutionPage(
            m_pageBook,
            m_controller,
            [this]() {
                OnDraftChanged();

                if (m_studentStepsPage) {
                    m_studentStepsPage
                        ->LoadFromDraft();
                }
            }
        );

    m_pageBook->AddPage(
        m_referenceSolutionPage,
        _("Reference solution")
    );

    m_studentStepsPage =
        new TaskStudentStepsPage(
            m_pageBook,
            m_controller,
            [this]() {
                OnDraftChanged();
            }
        );

    m_pageBook->AddPage(
        m_studentStepsPage,
        _("Student steps")
    );

    m_reviewPage =
        new TaskReviewPage(
            m_pageBook,
            m_controller
        );

    m_pageBook->AddPage(
        m_reviewPage,
        _("Review and export")
    );

    const int navigationWidth =
        splitter->FromDIP(260);

    splitter->SplitVertically(
        navigationPanel,
        m_pageBook,
        navigationWidth
    );

    splitter->SetSashPosition(
        navigationWidth,
        true
    );

    m_navigationExpandedWidth =
        navigationWidth;

    rootSizer->Add(
        splitter,
        1,
        wxEXPAND
    );

    m_statusText =
        new wxStaticText(
            rootPanel,
            wxID_ANY,
            _("Ready.")
        );

    rootSizer->Add(
        new wxStaticLine(
            rootPanel
        ),
        0,
        wxEXPAND
    );

    rootSizer->Add(
        m_statusText,
        0,
        wxEXPAND |
            wxLEFT |
            wxRIGHT |
            wxTOP,
        10
    );

    auto* actionSizer =
        new wxBoxSizer(
            wxHORIZONTAL
        );

    m_newTaskButton =
        new wxButton(
            rootPanel,
            wxID_ANY,
            _("New task")
        );

    m_importButton =
        new wxButton(
            rootPanel,
            wxID_ANY,
            _("Import JSON")
        );

    m_saveDraftButton =
        new wxButton(
            rootPanel,
            wxID_ANY,
            _("Save draft")
        );

    m_previewButton =
        new wxButton(
            rootPanel,
            wxID_ANY,
            _("Preview")
        );

    m_exportButton =
        new wxButton(
            rootPanel,
            wxID_ANY,
            _("Export JSON")
        );

    m_saveDraftButton->Enable(true);
    m_previewButton->Enable(true);

    m_saveDraftButton->SetToolTip(
        _(
            "Save the current editor state, "
            "including incomplete data."
        )
    );

    m_previewButton->SetToolTip(
        _(
            "Run the current task draft "
            "in Navigation Task Assistant."
        )
    );

    actionSizer->Add(
        m_newTaskButton,
        0,
        wxRIGHT,
        8
    );

    actionSizer->Add(
        m_importButton,
        0,
        wxRIGHT,
        8
    );

    actionSizer->Add(
        m_saveDraftButton,
        0,
        wxRIGHT,
        8
    );

    actionSizer->AddStretchSpacer();

    actionSizer->Add(
        m_previewButton,
        0,
        wxRIGHT,
        8
    );

    actionSizer->Add(
        m_exportButton,
        0
    );

    rootSizer->Add(
        actionSizer,
        0,
        wxEXPAND | wxALL,
        10
    );

    rootPanel->SetSizer(
        rootSizer
    );

    m_navigationList->Bind(
        wxEVT_LISTBOX,
        &TaskCreatorFrame::OnPageSelected,
        this
    );

    m_navigationToggleButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::
            OnToggleNavigationPanel,
        this
    );

    m_newTaskButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::OnNewTask,
        this
    );

    m_importButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::OnImportJson,
        this
    );

    m_saveDraftButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::OnSaveDraft,
        this
    );

    m_previewButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::OnPreview,
        this
    );

    m_exportButton->Bind(
        wxEVT_BUTTON,
        &TaskCreatorFrame::OnExportJson,
        this
    );

    m_navigationList->SetSelection(
        static_cast<int>(
            PageIndex::Meta
        )
    );

    ApplyNumericInputFilters(
        rootPanel
    );

    m_pageBook->SetSelection(
        static_cast<int>(
            PageIndex::Meta
        )
    );
}

void TaskCreatorFrame::ReloadAllPages()
{
    if (m_metaPage) {
        m_metaPage->LoadFromDraft();
    }

    if (m_navigationPage) {
        m_navigationPage->LoadFromDraft();
    }

    if (m_mapPage) {
        m_mapPage->LoadFromDraft();
    }

    if (m_referenceSolutionPage) {
        m_referenceSolutionPage
            ->LoadFromDraft();
    }

    if (m_studentStepsPage) {
        m_studentStepsPage
            ->LoadFromDraft();
    }

    if (m_reviewPage) {
        m_reviewPage
            ->RefreshFromDraft();
    }

    Layout();
    Refresh();
}

void TaskCreatorFrame::RefreshDraftPresentation()
{
    if (m_onDraftChangedForMap) {
        m_onDraftChangedForMap();
    }

    const TaskDraft& draft =
        m_controller.GetDraft();

    wxString displayName =
        DraftDisplayName(draft);

    if (draft.IsDirty()) {
        displayName += " *";
    }

    m_draftNameText->SetLabel(
        displayName
    );

    SetTitle(
        wxString::Format(
            wxString::FromUTF8("Task Creator — %s"),
            displayName.c_str()
        )
    );

    if (m_draftNameText &&
        m_draftNameText->GetParent()) {

        m_draftNameText
            ->GetParent()
            ->Layout();
    }

    Layout();
}

void TaskCreatorFrame::OnNewTask(
    wxCommandEvent&
)
{
    if (m_controller
            .GetDraft()
            .IsDirty()) {

        const int answer =
            wxMessageBox(
                _(
                    "The current task contains "
                    "unsaved changes.\n\n"
                    "Create a new task and discard "
                    "the current draft?"
                ),
                _("Create new task"),
                wxYES_NO |
                    wxNO_DEFAULT |
                    wxICON_WARNING,
                this
            );

        if (answer != wxYES) {
            return;
        }
    }

    m_controller.CreateNewTask();

    ReloadAllPages();

    const int metaPage =
        static_cast<int>(
            PageIndex::Meta
        );

    m_navigationList->SetSelection(
        metaPage
    );

    m_pageBook->SetSelection(
        metaPage
    );

    m_statusText->SetLabel(
        _("New task created.")
    );

    RefreshDraftPresentation();
}

void TaskCreatorFrame::OnToggleNavigationPanel(
    wxCommandEvent&
)
{
    if (
        !m_navigationList ||
        !m_navigationTitle ||
        !m_navigationToggleButton ||
        !m_pageBook
    ) {
        return;
    }

    auto* splitter =
        wxDynamicCast(
            m_pageBook->GetParent(),
            wxSplitterWindow
        );

    wxWindow* navigationPanel =
        m_navigationList->GetParent();

    if (!splitter || !navigationPanel) {
        return;
    }

    const int collapsedWidth =
        splitter->FromDIP(44);

    const int defaultExpandedWidth =
        splitter->FromDIP(260);

    if (!m_navigationCollapsed) {

        const int currentWidth =
            splitter->GetSashPosition();

        if (currentWidth > collapsedWidth) {
            m_navigationExpandedWidth =
                currentWidth;
        }

        m_navigationCollapsed = true;

        m_navigationTitle->Show(false);
        m_navigationList->Show(false);

        m_navigationToggleButton->SetLabel(
            ">"
        );

        m_navigationToggleButton->SetToolTip(
            _("Show sections")
        );

        navigationPanel->SetMinSize(
            wxSize(
                collapsedWidth,
                -1
            )
        );

        splitter->SetSashPosition(
            collapsedWidth,
            true
        );
    } else {
        m_navigationCollapsed = false;

        m_navigationTitle->Show(true);
        m_navigationList->Show(true);

        m_navigationToggleButton->SetLabel(
            "<"
        );

        m_navigationToggleButton->SetToolTip(
            _("Collapse sections")
        );

        const int expandedWidth =
            m_navigationExpandedWidth >
                    collapsedWidth
                ? m_navigationExpandedWidth
                : defaultExpandedWidth;

        navigationPanel->SetMinSize(
            wxSize(
                defaultExpandedWidth,
                -1
            )
        );

        splitter->SetSashPosition(
            expandedWidth,
            true
        );
    }

    navigationPanel->Layout();
    splitter->Layout();
    Layout();
}

void TaskCreatorFrame::OnPageSelected(
    wxCommandEvent& event
)
{
    const int selection =
        event.GetSelection();

    if (selection < 0 ||
        selection >=
            static_cast<int>(
                m_pageBook->GetPageCount()
            )) {

        return;
    }

    const PageIndex page =
        static_cast<PageIndex>(
            selection
        );

    switch (page) {
        case PageIndex::Meta:
            if (m_metaPage) {
                m_metaPage->LoadFromDraft();
            }
            break;

        case PageIndex::Navigation:
            if (m_navigationPage) {
                m_navigationPage
                    ->LoadFromDraft();
            }
            break;

        case PageIndex::Map:
            if (m_mapPage) {
                m_mapPage->LoadFromDraft();
            }
            break;

        case PageIndex::ReferenceSolution:
            if (m_referenceSolutionPage) {
                m_referenceSolutionPage
                    ->LoadFromDraft();
            }
            break;

        case PageIndex::StudentSteps:
            if (m_studentStepsPage) {
                m_studentStepsPage
                    ->LoadFromDraft();
            }
            break;

        case PageIndex::Review:
            if (m_reviewPage) {
                m_reviewPage
                    ->RefreshFromDraft();
            }
            break;
    }

    m_pageBook->SetSelection(
        selection
    );
}

void TaskCreatorFrame::OnImportJson(
    wxCommandEvent&
)
{
    wxFileDialog dialog(
        this,
        _("Open task or Task Creator draft"),
        wxString(),
        wxString(),
        _(
            "Task files (*.json)|*.json|"
            "All files (*.*)|*.*"
        ),
        wxFD_OPEN |
            wxFD_FILE_MUST_EXIST
    );

    if (dialog.ShowModal() !=
        wxID_OK) {

        return;
    }

    wxString errorMessage;

    if (!m_controller.ImportTaskFromFile(
            dialog.GetPath(),
            &errorMessage
        )) {

        wxMessageBox(
            errorMessage,
            _("Import failed"),
            wxOK |
                wxICON_ERROR,
            this
        );

        return;
    }

    ReloadAllPages();

    m_navigationList->SetSelection(
        static_cast<int>(
            PageIndex::Meta
        )
    );

    m_pageBook->SetSelection(
        static_cast<int>(
            PageIndex::Meta
        )
    );

    m_statusText->SetLabel(
        _("Task imported successfully.")
    );

    RefreshDraftPresentation();
}

void TaskCreatorFrame::OnSaveDraft(
    wxCommandEvent&
)
{
    wxFileDialog dialog(
        this,
        _("Save Task Creator draft"),
        wxString(),
        "navigation-task.taskdraft.json",
        _(
            "Task Creator drafts "
            "(*.taskdraft.json)|"
            "*.taskdraft.json|"
            "JSON files (*.json)|*.json"
        ),
        wxFD_SAVE |
            wxFD_OVERWRITE_PROMPT
    );

    if (dialog.ShowModal() !=
        wxID_OK) {

        return;
    }

    wxString errorMessage;

    if (!m_controller.SaveDraftToFile(
            dialog.GetPath(),
            &errorMessage
        )) {

        wxMessageBox(
            errorMessage,
            _("Save draft failed"),
            wxOK | wxICON_ERROR,
            this
        );

        return;
    }

    m_statusText->SetLabel(
        _("Draft saved successfully.")
    );

    RefreshDraftPresentation();
}

void TaskCreatorFrame::OnPreview(
    wxCommandEvent&
)
{
    const DraftValidationResult validation =
        m_controller.Validate();

    if (validation.HasErrors()) {
        wxString message =
            _(
                "Preview cannot start because "
                "the task contains validation errors."
            );

        for (const DraftIssue& issue :
             validation.issues) {

            if (issue.severity !=
                DraftIssueSeverity::Error) {

                continue;
            }

            message += "\n\n";

            if (!issue.path.IsEmpty()) {
                message += issue.path;
                message += ": ";
            }

            message += issue.message;
            break;
        }

        wxMessageBox(
            message,
            _("Preview unavailable"),
            wxOK | wxICON_ERROR,
            this
        );

        const int reviewPage =
            static_cast<int>(
                PageIndex::Review
            );

        m_navigationList->SetSelection(
            reviewPage
        );

        m_pageBook->SetSelection(
            reviewPage
        );

        if (m_reviewPage) {
            m_reviewPage
                ->RefreshFromDraft();
        }

        return;
    }

    const std::size_t warningCount =
        validation.Count(
            DraftIssueSeverity::Warning
        );

    if (warningCount > 0) {
        const int answer =
            wxMessageBox(
                wxString::Format(
                    _(
                        "The task contains %llu "
                        "validation warning(s).\n\n"
                        "Start preview anyway?"
                    ),
                    static_cast<
                        unsigned long long
                    >(
                        warningCount
                    )
                ),
                _("Preview warnings"),
                wxYES_NO |
                    wxNO_DEFAULT |
                    wxICON_WARNING,
                this
            );

        if (answer != wxYES) {
            return;
        }
    }

    if (!m_onPreviewRequested) {
        wxMessageBox(
            _(
                "The Task Creator is not connected "
                "to Navigation Task Assistant."
            ),
            _("Preview unavailable"),
            wxOK | wxICON_ERROR,
            this
        );

        return;
    }

    task::TaskDefinition previewDefinition =
        m_controller.GetDefinition();

    previewDefinition.isValid = true;

    m_statusText->SetLabel(
        _("Starting preview...")
    );

    m_onPreviewRequested(
        std::move(
            previewDefinition
        )
    );
}

void TaskCreatorFrame::OnExportJson(
    wxCommandEvent&
)
{
    wxFileDialog dialog(
        this,
        _("Export navigation task"),
        wxString(),
        "navigation-task.json",
        _("JSON files (*.json)|*.json"),
        wxFD_SAVE |
            wxFD_OVERWRITE_PROMPT
    );

    if (dialog.ShowModal() !=
        wxID_OK) {

        return;
    }

    wxFileName outputFile(
        dialog.GetPath()
    );

    if (outputFile.GetExt().IsEmpty()) {
        outputFile.SetExt(
            "json"
        );
    }

    wxString errorMessage;

    if (!m_controller.ExportTaskToFile(
            outputFile.GetFullPath(),
            &errorMessage
        )) {

        wxMessageBox(
            errorMessage,
            _("Export failed"),
            wxOK |
                wxICON_ERROR,
            this
        );

        m_statusText->SetLabel(
            _("The task contains validation errors.")
        );

        return;
    }

    m_statusText->SetLabel(
        _("Task exported successfully.")
    );

    RefreshDraftPresentation();

    wxMessageBox(
        wxString::Format(
            _(
                "Task exported successfully:\n%s"
            ),
            outputFile.GetFullPath().c_str()
        ),
        _("Export complete"),
        wxOK |
            wxICON_INFORMATION,
        this
    );
}

void TaskCreatorFrame::OnClose(
    wxCloseEvent& event
)
{
    if (m_controller
            .GetDraft()
            .IsDirty() &&
        event.CanVeto()) {

        const int answer =
            wxMessageBox(
                _(
                    "The task draft contains unsaved "
                    "changes.\n\nClose the creator "
                    "and discard them?"
                ),
                _("Unsaved changes"),
                wxYES_NO |
                    wxNO_DEFAULT |
                    wxICON_WARNING,
                this
            );

        if (answer != wxYES) {
            event.Veto();
            return;
        }
    }

    Destroy();
}

void TaskCreatorFrame::OnDraftChanged()
{
    if (m_statusText) {
        m_statusText->SetLabel(
            _("Draft modified.")
        );
    }

    RefreshDraftPresentation();

    if (m_reviewPage) {
        m_reviewPage->RefreshFromDraft();
    }
}

}
