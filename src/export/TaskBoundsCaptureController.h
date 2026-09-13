#pragma once

#include "ocpn_plugin.h"

#include <wx/string.h>

namespace task {

enum class TaskBoundsCaptureState {
    Idle,
    WaitingForViewport,
    ReadyToCapture,
    RestorePending
};

class TaskBoundsCaptureController {
public:
    bool Start(
        double minLat,
        double maxLat,
        double minLon,
        double maxLon,
        const PlugIn_ViewPort& currentViewport,
        const wxString& outputPath,
        double detailMultiplier,
        wxString* errorMessage
    );

    void NotifyViewportRendered(
        const PlugIn_ViewPort& viewport
    );

    bool IsBusy() const;
    bool IsReadyToCapture() const;
    bool HasRestoreRequest() const;

    const wxString& GetOutputPath() const;

    double GetTargetLatitude() const;
    double GetTargetLongitude() const;
    double GetTargetViewScalePpm() const;

    double GetRestoreLatitude() const;
    double GetRestoreLongitude() const;
    double GetRestoreViewScalePpm() const;

    void MarkCaptureCompleted();
    void Finish();

private:
    static double LongitudeDifferenceDeg(
        double first,
        double second
    );

private:
    TaskBoundsCaptureState m_state =
        TaskBoundsCaptureState::Idle;

    wxString m_outputPath;

    double m_targetLatitude = 0.0;
    double m_targetLongitude = 0.0;
    double m_targetViewScalePpm = 0.0;

    double m_restoreLatitude = 0.0;
    double m_restoreLongitude = 0.0;
    double m_restoreViewScalePpm = 0.0;

    double m_centerLatitudeTolerance = 0.00001;
    double m_centerLongitudeTolerance = 0.00001;

    int m_stableRenderCount = 0;
    int m_requiredStableRenderCount = 4;
};

} // namespace task