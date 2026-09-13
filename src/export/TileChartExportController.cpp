#include "export/TileChartExportController.h"

#include <wx/log.h>

#include <algorithm>
#include <cmath>

namespace task {

bool TileChartExportController::Start(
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
)
{
    if (IsBusy()) {
        if (errorMessage) {
            *errorMessage =
                _("A tiled chart export is already running.");
        }

        return false;
    }

    if (outputPath.IsEmpty()) {
        if (errorMessage) {
            *errorMessage =
                _("The output path is empty.");
        }

        return false;
    }

    if (southLatDeg >= northLatDeg ||
        westLonDeg >= eastLonDeg) {

        if (errorMessage) {
            *errorMessage =
                _("The chart bounds are invalid.");
        }

        return false;
    }

    m_southLatDeg =
    southLatDeg;

    m_northLatDeg =
        northLatDeg;

    m_westLonDeg =
        westLonDeg;

    m_eastLonDeg =
        eastLonDeg;

    if (columns <= 0 || rows <= 0) {
        if (errorMessage) {
            *errorMessage =
                _("The tile grid dimensions are invalid.");
        }

        return false;
    }

    if (detailMultiplier < 1.0 ||
        !std::isfinite(detailMultiplier)) {

        if (errorMessage) {
            *errorMessage =
                _("The detail multiplier is invalid.");
        }

        return false;
    }

    if (currentViewport.view_scale_ppm <= 0.0) {
        if (errorMessage) {
            *errorMessage =
                _("The current viewport scale is invalid.");
        }

        return false;
    }

    if (std::fabs(currentViewport.rotation) > 0.0001 ||
        std::fabs(currentViewport.skew) > 0.0001) {

        if (errorMessage) {
            *errorMessage =
                _(
                    "Set the chart to north-up before export."
                );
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
        currentLongitudeSpan <= 0.0000001) {

        if (errorMessage) {
            *errorMessage =
                _("The viewport geographic span is invalid.");
        }

        return false;
    }

    const double taskLatitudeSpan =
        northLatDeg - southLatDeg;

    const double taskLongitudeSpan =
        eastLonDeg - westLonDeg;

    const double marginFactor = 1.12;

    const double latitudeScaleRatio =
        taskLatitudeSpan *
        marginFactor /
        currentLatitudeSpan;

    const double longitudeScaleRatio =
        taskLongitudeSpan *
        marginFactor /
        currentLongitudeSpan;

    const double requiredScaleRatio =
        std::max(
            latitudeScaleRatio,
            longitudeScaleRatio
        );

    if (requiredScaleRatio <= 0.0) {
        if (errorMessage) {
            *errorMessage =
                _("Could not calculate the export scale.");
        }

        return false;
    }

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

    m_columns = columns;
    m_rows = rows;

    m_tiles.clear();

    const double tileLatitudeSpan =
        taskLatitudeSpan /
        static_cast<double>(rows);

    const double tileLongitudeSpan =
        taskLongitudeSpan /
        static_cast<double>(columns);

    for (int row = 0;
         row < rows;
         ++row) {

        const double tileNorth =
            northLatDeg -
            static_cast<double>(row) *
                tileLatitudeSpan;

        const double tileSouth =
            tileNorth -
            tileLatitudeSpan;

        for (int column = 0;
             column < columns;
             ++column) {

            const double tileWest =
                westLonDeg +
                static_cast<double>(column) *
                    tileLongitudeSpan;

            const double tileEast =
                tileWest +
                tileLongitudeSpan;

            ChartExportTile tile;

            tile.row = row;
            tile.column = column;

            tile.southLatDeg = tileSouth;
            tile.northLatDeg = tileNorth;
            tile.westLonDeg = tileWest;
            tile.eastLonDeg = tileEast;

            tile.centerLatDeg =
                (tileSouth + tileNorth) * 0.5;

            tile.centerLonDeg =
                (tileWest + tileEast) * 0.5;

            m_tiles.push_back(tile);
        }
    }

    m_currentTileIndex = 0;
    m_stableRenderCount = 0;

    m_tilePixelWidth = 0;
    m_tilePixelHeight = 0;

    m_mosaic = wxImage();

    m_outputPath = outputPath;
    m_lastError.Clear();

    m_state =
        TileChartExportState::MoveToTilePending;

    wxLogMessage(
        "Tiled chart export prepared: "
        "%d x %d tiles, scale_ppm=%.9f",
        columns,
        rows,
        m_targetViewScalePpm
    );

    return true;
}

void TileChartExportController::MarkMoveStarted()
{
    if (m_state !=
        TileChartExportState::MoveToTilePending) {

        return;
    }

    m_stableRenderCount = 0;

    m_state =
        TileChartExportState::WaitingForTileViewport;
}

void TileChartExportController::NotifyViewportRendered(
    const PlugIn_ViewPort& viewport
)
{
    if (m_state !=
        TileChartExportState::WaitingForTileViewport) {

        return;
    }

    const ChartExportTile* tile =
        GetCurrentTile();

    if (!tile) {
        Abort(
            _("The current export tile does not exist.")
        );

        return;
    }

    const double latitudeError =
        std::fabs(
            viewport.clat -
            tile->centerLatDeg
        );

    const double longitudeError =
        std::fabs(
            LongitudeDifferenceDeg(
                viewport.clon,
                tile->centerLonDeg
            )
        );

    const double tileLatitudeSpan =
        tile->northLatDeg -
        tile->southLatDeg;

    const double tileLongitudeSpan =
        tile->eastLonDeg -
        tile->westLonDeg;

    const double latitudeTolerance =
        std::max(
            0.00001,
            tileLatitudeSpan * 0.02
        );

    const double longitudeTolerance =
        std::max(
            0.00001,
            tileLongitudeSpan * 0.02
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
        latitudeError <= latitudeTolerance &&
        longitudeError <= longitudeTolerance;

    const bool scaleMatches =
        scaleErrorRatio <= 0.15;

    if (!centerMatches || !scaleMatches) {
        m_stableRenderCount = 0;
        return;
    }

    ++m_stableRenderCount;

    if (m_stableRenderCount >=
        m_requiredStableRenderCount) {

        m_state =
            TileChartExportState::ReadyToCapture;
    }
}

bool TileChartExportController::StoreCapturedTile(
    const wxImage& fullFramebuffer,
    const PlugIn_ViewPort& viewport,
    wxString* errorMessage
)
{
    if (m_state !=
        TileChartExportState::ReadyToCapture) {

        if (errorMessage) {
            *errorMessage =
                _("The tile is not ready to capture.");
        }

        return false;
    }

    if (!fullFramebuffer.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("The captured framebuffer is invalid.");
        }

        return false;
    }

    const ChartExportTile* tile =
        GetCurrentTile();

    if (!tile) {
        if (errorMessage) {
            *errorMessage =
                _("The current tile is missing.");
        }

        return false;
    }

    PlugIn_ViewPort mutableViewport =
        viewport;

    wxPoint northWest;
    wxPoint northEast;
    wxPoint southWest;
    wxPoint southEast;

    GetCanvasPixLL(
        &mutableViewport,
        &northWest,
        tile->northLatDeg,
        tile->westLonDeg
    );

    GetCanvasPixLL(
        &mutableViewport,
        &northEast,
        tile->northLatDeg,
        tile->eastLonDeg
    );

    GetCanvasPixLL(
        &mutableViewport,
        &southWest,
        tile->southLatDeg,
        tile->westLonDeg
    );

    GetCanvasPixLL(
        &mutableViewport,
        &southEast,
        tile->southLatDeg,
        tile->eastLonDeg
    );

    int left =
        std::min(
            std::min(
                northWest.x,
                northEast.x
            ),
            std::min(
                southWest.x,
                southEast.x
            )
        );

    int right =
        std::max(
            std::max(
                northWest.x,
                northEast.x
            ),
            std::max(
                southWest.x,
                southEast.x
            )
        );

    int top =
        std::min(
            std::min(
                northWest.y,
                northEast.y
            ),
            std::min(
                southWest.y,
                southEast.y
            )
        );

    int bottom =
        std::max(
            std::max(
                northWest.y,
                northEast.y
            ),
            std::max(
                southWest.y,
                southEast.y
            )
        );

    left =
        std::max(
            0,
            std::min(
                left,
                fullFramebuffer.GetWidth()
            )
        );

    right =
        std::max(
            0,
            std::min(
                right,
                fullFramebuffer.GetWidth()
            )
        );

    top =
        std::max(
            0,
            std::min(
                top,
                fullFramebuffer.GetHeight()
            )
        );

    bottom =
        std::max(
            0,
            std::min(
                bottom,
                fullFramebuffer.GetHeight()
            )
        );

    const int cropWidth =
        right - left;

    const int cropHeight =
        bottom - top;

    if (cropWidth < 50 ||
        cropHeight < 50) {

        if (errorMessage) {
            *errorMessage = wxString::Format(
                _(
                    "Calculated tile crop is too small: "
                    "%d x %d."
                ),
                cropWidth,
                cropHeight
            );
        }

        return false;
    }

    wxImage croppedTile =
        fullFramebuffer.GetSubImage(
            wxRect(
                left,
                top,
                cropWidth,
                cropHeight
            )
        );

    if (!croppedTile.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("Could not crop the captured tile.");
        }

        return false;
    }

    if (m_tilePixelWidth == 0 ||
        m_tilePixelHeight == 0) {

        m_tilePixelWidth =
            croppedTile.GetWidth();

        m_tilePixelHeight =
            croppedTile.GetHeight();

        m_mosaic = wxImage(
            m_tilePixelWidth * m_columns,
            m_tilePixelHeight * m_rows,
            false
        );

        if (!m_mosaic.IsOk()) {
            if (errorMessage) {
                *errorMessage =
                    _("Could not allocate the chart mosaic.");
            }

            return false;
        }
    }

    if (croppedTile.GetWidth() !=
            m_tilePixelWidth ||
        croppedTile.GetHeight() !=
            m_tilePixelHeight) {

        croppedTile.Rescale(
            m_tilePixelWidth,
            m_tilePixelHeight,
            wxIMAGE_QUALITY_HIGH
        );
    }

    const int destinationX =
        tile->column *
        m_tilePixelWidth;

    const int destinationY =
        tile->row *
        m_tilePixelHeight;

    m_mosaic.Paste(
        croppedTile,
        destinationX,
        destinationY
    );

    wxLogMessage(
        "Captured tile %d/%d, "
        "row=%d col=%d, crop=%d x %d",
        m_currentTileIndex + 1,
        static_cast<int>(m_tiles.size()),
        tile->row,
        tile->column,
        cropWidth,
        cropHeight
    );

    ++m_currentTileIndex;

    m_stableRenderCount = 0;

    if (m_currentTileIndex <
        static_cast<int>(m_tiles.size())) {

        m_state =
            TileChartExportState::MoveToTilePending;
    } else {
        m_state =
            TileChartExportState::ReadyToCompose;
    }

    return true;
}

bool TileChartExportController::ComposeAndSave(
    wxString* errorMessage
)
{
    if (m_state !=
        TileChartExportState::ReadyToCompose) {

        if (errorMessage) {
            *errorMessage =
                _("The mosaic is not ready to save.");
        }

        return false;
    }

    if (!m_mosaic.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("The chart mosaic is invalid.");
        }

        m_state =
            TileChartExportState::RestorePending;

        return false;
    }

    const bool saved =
        m_mosaic.SaveFile(
            m_outputPath,
            wxBITMAP_TYPE_PNG
        );

    if (!saved) {
        if (errorMessage) {
            *errorMessage = wxString::Format(
                _("Could not save chart mosaic:\n%s"),
                m_outputPath
            );
        }

        m_state =
            TileChartExportState::RestorePending;

        return false;
    }

    wxLogMessage(
        "Tiled chart mosaic saved: %s, %d x %d",
        m_outputPath,
        m_mosaic.GetWidth(),
        m_mosaic.GetHeight()
    );

    m_state =
        TileChartExportState::RestorePending;

    return true;
}

void TileChartExportController::Abort(
    const wxString& errorMessage
)
{
    m_lastError = errorMessage;

    m_state =
        TileChartExportState::RestorePending;
}

void TileChartExportController::Finish()
{
    m_state =
        TileChartExportState::Idle;

    m_tiles.clear();

    m_currentTileIndex = 0;
    m_columns = 0;
    m_rows = 0;

    m_targetViewScalePpm = 0.0;

    m_restoreLatitude = 0.0;
    m_restoreLongitude = 0.0;
    m_restoreViewScalePpm = 0.0;

    m_stableRenderCount = 0;

    m_tilePixelWidth = 0;
    m_tilePixelHeight = 0;

    m_southLatDeg = 0.0;
    m_northLatDeg = 0.0;
    m_westLonDeg = 0.0;
    m_eastLonDeg = 0.0;

    m_mosaic = wxImage();

    m_outputPath.Clear();
    m_lastError.Clear();
}

bool TileChartExportController::IsBusy() const
{
    return
        m_state !=
        TileChartExportState::Idle;
}

bool TileChartExportController::HasMoveRequest() const
{
    return
        m_state ==
        TileChartExportState::MoveToTilePending;
}

bool
TileChartExportController::IsWaitingForTileViewport() const
{
    return
        m_state ==
        TileChartExportState::WaitingForTileViewport;
}

bool
TileChartExportController::IsReadyToCapture() const
{
    return
        m_state ==
        TileChartExportState::ReadyToCapture;
}

bool
TileChartExportController::IsReadyToCompose() const
{
    return
        m_state ==
        TileChartExportState::ReadyToCompose;
}

bool
TileChartExportController::HasRestoreRequest() const
{
    return
        m_state ==
        TileChartExportState::RestorePending;
}

double
TileChartExportController::GetCurrentTileLatitude() const
{
    const ChartExportTile* tile =
        GetCurrentTile();

    return tile
        ? tile->centerLatDeg
        : 0.0;
}

double
TileChartExportController::GetCurrentTileLongitude() const
{
    const ChartExportTile* tile =
        GetCurrentTile();

    return tile
        ? tile->centerLonDeg
        : 0.0;
}

double
TileChartExportController::GetTargetViewScalePpm() const
{
    return m_targetViewScalePpm;
}

double
TileChartExportController::GetRestoreLatitude() const
{
    return m_restoreLatitude;
}

double
TileChartExportController::GetRestoreLongitude() const
{
    return m_restoreLongitude;
}

double
TileChartExportController::GetRestoreViewScalePpm() const
{
    return m_restoreViewScalePpm;
}

int
TileChartExportController::GetCurrentTileNumber() const
{
    return m_currentTileIndex + 1;
}

int
TileChartExportController::GetTotalTileCount() const
{
    return static_cast<int>(
        m_tiles.size()
    );
}

const wxString&
TileChartExportController::GetOutputPath() const
{
    return m_outputPath;
}

const wxString&
TileChartExportController::GetLastError() const
{
    return m_lastError;
}

const ChartExportTile*
TileChartExportController::GetCurrentTile() const
{
    if (m_currentTileIndex < 0 ||
        m_currentTileIndex >=
            static_cast<int>(m_tiles.size())) {

        return nullptr;
    }

    return &m_tiles[
        static_cast<std::size_t>(
            m_currentTileIndex
        )
    ];
}

double
TileChartExportController::LongitudeDifferenceDeg(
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

const wxImage&
TileChartExportController::GetMosaic() const
{
    return m_mosaic;
}

double
TileChartExportController::GetSouthLatDeg() const
{
    return m_southLatDeg;
}

double
TileChartExportController::GetNorthLatDeg() const
{
    return m_northLatDeg;
}

double
TileChartExportController::GetWestLonDeg() const
{
    return m_westLonDeg;
}

double
TileChartExportController::GetEastLonDeg() const
{
    return m_eastLonDeg;
}

void
TileChartExportController::MarkCompositionCompleted()
{
    if (m_state ==
        TileChartExportState::ReadyToCompose) {

        m_state =
            TileChartExportState::RestorePending;
    }
}

}
