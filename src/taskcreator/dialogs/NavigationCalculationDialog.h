#pragma once

#include "navigation/GeoPoint.h"

#include <wx/dialog.h>
#include <wx/string.h>

#include <string>
#include <vector>

class wxButton;
class wxCheckBox;
class wxChoice;
class wxCommandEvent;
class wxStaticText;
class wxTextCtrl;
class wxWindow;

namespace taskcreator {

struct NavigationKnownPositionOption {
    std::string id;
    wxString label;
    task::GeoPoint point;
};

struct NavigationCalculationResult {
    task::GeoPoint endPoint;

    double courseOverGroundDeg =
        0.0;

    double distanceNm =
        0.0;

    wxString label;

    std::string existingEndPositionId;

    bool createReferenceLeg =
        true;

    bool UsesExistingEndPosition() const
    {
        return !existingEndPositionId.empty();
    }
};

class NavigationCalculationDialog final
    : public wxDialog {
public:
    NavigationCalculationDialog(
        wxWindow* parent,
        const wxString& startLabel,
        const std::string& startPositionId,
        const task::GeoPoint& startPoint
    );

    void SetKnownEndPositions(
        const std::vector<
            NavigationKnownPositionOption
        >& positions
    );

    bool HasCalculatedPosition() const;

    NavigationCalculationResult
    GetCalculationResult() const;

private:
    void BuildUi(
        const wxString& startLabel,
        const std::string& startPositionId
    );

    void BindEvents();

    void OnCalculate(
        wxCommandEvent& event
    );

    void OnInputChanged(
        wxCommandEvent& event
    );

    bool ReadOptionalDouble(
        wxTextCtrl* control,
        bool& provided,
        double& value
    ) const;

    bool ReadDuration(
        wxTextCtrl* control,
        bool& provided,
        double& hours
    ) const;

    wxString FormatDuration(
        double hours
    ) const;

    void InvalidateCalculation(
        const wxString& message
    );

    task::GeoPoint m_startPoint;

    std::vector<
        NavigationKnownPositionOption
    > m_knownEndPositions;

    std::string m_existingEndPositionId;

    bool m_hasCalculatedPosition =
        false;

    double m_calculatedCourseDeg =
        0.0;

    double m_calculatedDistanceNm =
        0.0;

    task::GeoPoint m_calculatedPoint;

    wxChoice* m_knownEndChoice =
        nullptr;

    wxTextCtrl* m_courseCtrl =
        nullptr;

    wxTextCtrl* m_distanceCtrl =
        nullptr;

    wxTextCtrl* m_sogCtrl =
        nullptr;

    wxTextCtrl* m_durationCtrl =
        nullptr;

    wxTextCtrl* m_labelCtrl =
        nullptr;

    wxCheckBox* m_createLegCheckBox =
        nullptr;

    wxStaticText* m_resultText =
        nullptr;

    wxButton* m_createButton =
        nullptr;
};

} // namespace taskcreator
