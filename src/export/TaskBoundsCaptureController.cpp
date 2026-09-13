#include "export/TaskBoundsCaptureController.h"

#include <algorithm>
#include <cmath>

namespace task {

bool TaskBoundsCaptureController::Start(
    double minLat,
    double maxLat,
    double minLon,
    double maxLon,
    const PlugIn_ViewPort& currentViewport,
    const wxString& outputPath,
    double detailMultiplier,
    wxString* errorMessage
)
{
    if (IsBusy()) {
        if (errorMessage) {
            *errorMessage =
                "Another task chart capture is already running.";
        }

        return false;
    }

    if (outputPath.IsEmpty()) {
        if (errorMessage) {
            *errorMessage =
                "The output path is empty.";
        }

        return false;
    }

    if (detailMultiplier < 1.0 ||
        !std::isfinite(detailMultiplier)) {

        if (errorMessage) {
            *errorMessage =
                "The detail multiplier must be at least 1.0.";
        }

        return false;
    }

    if (minLat >= maxLat ||
        minLon >= maxLon) {

        if (errorMessage) {
            *errorMessage =
                "The task chart bounds are invalid.";
        }

        return false;
    }

    const double currentLatitudeSpan =
        std::fabs(
            currentViewport.lat_max -
            currentViewport.lat_min
        );

    const double currentLongitudeSpan =
        std::fabs(
            currentViewport.lon_max -
            currentViewport.lon_min
        );

    if (currentLatitudeSpan <= 0.0000001 ||
        currentLongitudeSpan <= 0.0000001 ||
        currentViewport.view_scale_ppm <= 0.0) {

        if (errorMessage) {
            *errorMessage =
                "The current OpenCPN viewport is invalid.";
        }

        return false;
    }

    const double taskLatitudeSpan =
        maxLat - minLat;

    const double taskLongitudeSpan =
        maxLon - minLon;

    m_targetLatitude =
        (minLat + maxLat) * 0.5;

    m_targetLongitude =
        (minLon + maxLon) * 0.5;

    constexpr double marginFactor = 1.12;

    const double requiredLatitudeSpan =
        taskLatitudeSpan * marginFactor;

    const double requiredLongitudeSpan =
        taskLongitudeSpan * marginFactor;

    const double latitudeScaleRatio =
        requiredLatitudeSpan /
        currentLatitudeSpan;

    const double longitudeScaleRatio =
        requiredLongitudeSpan /
        currentLongitudeSpan;

    const double requiredScaleRatio =
        std::max(
            latitudeScaleRatio,
            longitudeScaleRatio
        );

    const double fitViewScalePpm =
        currentViewport.view_scale_ppm /
        requiredScaleRatio;

    m_targetViewScalePpm =
        fitViewScalePpm *
        detailMultiplier;

    m_targetViewScalePpm =
        std::max(
            0.000000001,
            std::min(
                m_targetViewScalePpm,
                1000.0
            )
        );

    m_restoreLatitude =
        currentViewport.clat;

    m_restoreLongitude =
        currentViewport.clon;

    m_restoreViewScalePpm =
        currentViewport.view_scale_ppm;

    m_centerLatitudeTolerance =
        std::max(
            0.00001,
            taskLatitudeSpan * 0.02
        );

    m_centerLongitudeTolerance =
        std::max(
            0.00001,
            taskLongitudeSpan * 0.02
        );

    m_outputPath =
        outputPath;

    m_stableRenderCount = 0;

    m_state =
        TaskBoundsCaptureState::WaitingForViewport;

    return true;
}

void TaskBoundsCaptureController::NotifyViewportRendered(
    const PlugIn_ViewPort& viewport
)
{
    if (m_state !=
        TaskBoundsCaptureState::WaitingForViewport) {

        return;
    }

    const double latitudeError =
        std::fabs(
            viewport.clat -
            m_targetLatitude
        );

    const double longitudeError =
        std::fabs(
            LongitudeDifferenceDeg(
                viewport.clon,
                m_targetLongitude
            )
        );

    const double scaleErrorRatio =
        m_targetViewScalePpm > 0.0
            ? std::fabs(
                viewport.view_scale_ppm -
                m_targetViewScalePpm
            ) /
                m_targetViewScalePpm
            : 1.0;

    const bool centerMatches =
        latitudeError <=
            m_centerLatitudeTolerance &&
        longitudeError <=
            m_centerLongitudeTolerance;

    const bool scaleMatches =
        scaleErrorRatio <= 0.15;

    if (!centerMatches ||
        !scaleMatches) {

        m_stableRenderCount = 0;
        return;
    }

    ++m_stableRenderCount;

    if (m_stableRenderCount >=
        m_requiredStableRenderCount) {

        m_state =
            TaskBoundsCaptureState::ReadyToCapture;
    }
}

bool TaskBoundsCaptureController::IsBusy() const
{
    return
        m_state !=
        TaskBoundsCaptureState::Idle;
}

bool
TaskBoundsCaptureController::IsReadyToCapture() const
{
    return
        m_state ==
        TaskBoundsCaptureState::ReadyToCapture;
}

bool
TaskBoundsCaptureController::HasRestoreRequest() const
{
    return
        m_state ==
        TaskBoundsCaptureState::RestorePending;
}

const wxString&
TaskBoundsCaptureController::GetOutputPath() const
{
    return m_outputPath;
}

double
TaskBoundsCaptureController::GetTargetLatitude() const
{
    return m_targetLatitude;
}

double
TaskBoundsCaptureController::GetTargetLongitude() const
{
    return m_targetLongitude;
}

double
TaskBoundsCaptureController::GetTargetViewScalePpm() const
{
    return m_targetViewScalePpm;
}

double
TaskBoundsCaptureController::GetRestoreLatitude() const
{
    return m_restoreLatitude;
}

double
TaskBoundsCaptureController::GetRestoreLongitude() const
{
    return m_restoreLongitude;
}

double
TaskBoundsCaptureController::GetRestoreViewScalePpm() const
{
    return m_restoreViewScalePpm;
}

void
TaskBoundsCaptureController::MarkCaptureCompleted()
{
    if (m_state ==
        TaskBoundsCaptureState::ReadyToCapture) {

        m_state =
            TaskBoundsCaptureState::RestorePending;
    }
}

void TaskBoundsCaptureController::Finish()
{
    m_state =
        TaskBoundsCaptureState::Idle;

    m_outputPath.Clear();

    m_targetLatitude = 0.0;
    m_targetLongitude = 0.0;
    m_targetViewScalePpm = 0.0;

    m_restoreLatitude = 0.0;
    m_restoreLongitude = 0.0;
    m_restoreViewScalePpm = 0.0;

    m_stableRenderCount = 0;
}

double
TaskBoundsCaptureController::LongitudeDifferenceDeg(
    double first,
    double second
)
{
    double difference =
        first - second;

    while (difference > 180.0) {
        difference -= 360.0;
    }

    while (difference < -180.0) {
        difference += 360.0;
    }

    return difference;
}

}
