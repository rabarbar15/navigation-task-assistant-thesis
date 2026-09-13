#pragma once

#include <wx/scrolwin.h>
#include <wx/string.h>

#include <functional>
#include <vector>

class wxChoice;
class wxCommandEvent;
class wxTextCtrl;
class wxWindow;

namespace taskcreator {

class CompassDeviationEditor;
class LeewayEditor;
class MagneticVariationEditor;
class TaskCreatorController;

class TaskNavigationPage final
    : public wxScrolledWindow {
public:
    TaskNavigationPage(
        wxWindow* parent,
        TaskCreatorController& controller,
        std::function<void()> onDraftChanged
    );

    void LoadFromDraft();

private:
    struct TimezoneOption {
        wxString label;
        wxString name;
        wxString offset;
    };

    void BuildUi();
    void BindEvents();

    void ResetTimezoneOptions();

    int FindTimezoneOption(
        const wxString& name,
        const wxString& offset
    ) const;

    void OnTimezoneSelected(
        wxCommandEvent& event
    );

    void OnTimezoneOffsetChanged(
        wxCommandEvent& event
    );

    void UpdateTimezoneControlsState();

    TaskCreatorController& m_controller;

    std::function<void()>
        m_onDraftChanged;

    bool m_loading = false;

    std::vector<TimezoneOption>
        m_timezoneOptions;

    wxChoice* m_timezoneChoice = nullptr;

    wxTextCtrl* m_timezoneOffsetCtrl = nullptr;

    MagneticVariationEditor*
        m_magneticVariationEditor = nullptr;

    CompassDeviationEditor*
        m_compassDeviationEditor = nullptr;

    LeewayEditor*
        m_leewayEditor = nullptr;
};

} // namespace taskcreator
