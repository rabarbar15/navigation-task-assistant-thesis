#pragma once

#include "ocpn_plugin.h"

#include <wx/image.h>
#include <wx/string.h>

#include <vector>

namespace task {

enum class TileChartExportState {
    Idle,
    MoveToTilePending,
    WaitingForTileViewport,
    ReadyToCapture,
    ReadyToCompose,
    RestorePending
};

struct ChartExportTile {
    int row = 0;
    int column = 0;

    double southLatDeg = 0.0;
    double northLatDeg = 0.0;
    double westLonDeg = 0.0;
    double eastLonDeg = 0.0;

    double centerLatDeg = 0.0;
    double centerLonDeg = 0.0;
};

class TileChartExportController {
public:
    bool Start(
        double southLatDeg,
        double northLatDeg,
        double westLonDeg,
        double eastLonDeg,
        const PlugIn_ViewPort& currentViewport,
        const wxString& outputPath,
        int columns,
        int rows,
        double detailMultiplier,
        wxString* errorMessage
    );

    void MarkMoveStarted();

    void NotifyViewportRendered(
        const PlugIn_ViewPort& viewport
    );

    bool StoreCapturedTile(
        const wxImage& fullFramebuffer,
        const PlugIn_ViewPort& viewport,
        wxString* errorMessage
    );

    bool ComposeAndSave(
        wxString* errorMessage
    );

    void Abort(
        const wxString& errorMessage
    );

    void Finish();

    bool IsBusy() const;
    bool HasMoveRequest() const;
    bool IsWaitingForTileViewport() const;
    bool IsReadyToCapture() const;
    bool IsReadyToCompose() const;
    bool HasRestoreRequest() const;

    double GetCurrentTileLatitude() const;
    double GetCurrentTileLongitude() const;
    double GetTargetViewScalePpm() const;

    double GetRestoreLatitude() const;
    double GetRestoreLongitude() const;
    double GetRestoreViewScalePpm() const;

    int GetCurrentTileNumber() const;
    int GetTotalTileCount() const;

    const wxString& GetOutputPath() const;
    const wxString& GetLastError() const;

    const wxImage& GetMosaic() const;

    double GetSouthLatDeg() const;
    double GetNorthLatDeg() const;
    double GetWestLonDeg() const;
    double GetEastLonDeg() const;

    void MarkCompositionCompleted();

private:
    const ChartExportTile* GetCurrentTile() const;

    static double LongitudeDifferenceDeg(
        double first,
        double second
    );

private:
    TileChartExportState m_state =
        TileChartExportState::Idle;

    std::vector<ChartExportTile> m_tiles;

    int m_currentTileIndex = 0;
    int m_columns = 0;
    int m_rows = 0;

    double m_targetViewScalePpm = 0.0;

    double m_restoreLatitude = 0.0;
    double m_restoreLongitude = 0.0;
    double m_restoreViewScalePpm = 0.0;

    int m_stableRenderCount = 0;
    int m_requiredStableRenderCount = 4;

    int m_tilePixelWidth = 0;
    int m_tilePixelHeight = 0;

    wxImage m_mosaic;

    wxString m_outputPath;
    wxString m_lastError;

    double m_southLatDeg = 0.0;
    double m_northLatDeg = 0.0;
    double m_westLonDeg = 0.0;
    double m_eastLonDeg = 0.0;
};

} // namespace task