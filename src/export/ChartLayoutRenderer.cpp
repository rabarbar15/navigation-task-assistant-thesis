#include "export/ChartLayoutRenderer.h"

#include "navigation/NavigationEngine.h"
#include "task/UserSolution.h"

#include <wx/bitmap.h>
#include <wx/brush.h>
#include <wx/dcmemory.h>
#include <wx/font.h>
#include <wx/intl.h>
#include <wx/pen.h>

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi =
    3.14159265358979323846;

int MmToPx(
    double millimetres,
    int dpi
)
{
    return static_cast<int>(
        std::lround(
            millimetres / 25.4 *
            static_cast<double>(dpi)
        )
    );
}

double DegreesToRadians(
    double degrees
)
{
    return degrees * kPi / 180.0;
}

double MercatorY(
    double latitudeDeg
)
{
    const double safeLatitude =
        std::max(
            -85.0,
            std::min(
                latitudeDeg,
                85.0
            )
        );

    const double latitudeRad =
        DegreesToRadians(
            safeLatitude
        );

    return std::log(
        std::tan(
            kPi / 4.0 +
            latitudeRad / 2.0
        )
    );
}

int LongitudeToPixel(
    double longitudeDeg,
    double westLonDeg,
    double eastLonDeg,
    int mapX,
    int mapWidth
)
{
    const double ratio =
        (longitudeDeg - westLonDeg) /
        (eastLonDeg - westLonDeg);

    return mapX +
        static_cast<int>(
            std::lround(
                ratio *
                static_cast<double>(mapWidth)
            )
        );
}

int LatitudeToPixel(
    double latitudeDeg,
    double southLatDeg,
    double northLatDeg,
    int mapY,
    int mapHeight
)
{
    const double northMercator =
        MercatorY(northLatDeg);

    const double southMercator =
        MercatorY(southLatDeg);

    const double latitudeMercator =
        MercatorY(latitudeDeg);

    const double denominator =
        northMercator -
        southMercator;

    if (std::fabs(denominator) <
        0.0000000001) {

        return mapY;
    }

    const double ratio =
        (northMercator -
         latitudeMercator) /
        denominator;

    return mapY +
        static_cast<int>(
            std::lround(
                ratio *
                static_cast<double>(mapHeight)
            )
        );
}

wxString FormatLatitude(
    double latitudeDeg
)
{
    const double absoluteValue =
        std::fabs(latitudeDeg);

    int degrees =
        static_cast<int>(
            std::floor(absoluteValue)
        );

    int minutes =
        static_cast<int>(
            std::lround(
                (absoluteValue -
                 static_cast<double>(degrees)) *
                60.0
            )
        );

    if (minutes >= 60) {
        ++degrees;
        minutes = 0;
    }

    const wxString hemisphere =
        latitudeDeg >= 0.0
            ? "N"
            : "S";

    return wxString::Format(
        wxString::FromUTF8("%02d°%02d′%s"),
        degrees,
        minutes,
        hemisphere
    );
}

wxString FormatLongitude(
    double longitudeDeg
)
{
    const double absoluteValue =
        std::fabs(longitudeDeg);

    int degrees =
        static_cast<int>(
            std::floor(absoluteValue)
        );

    int minutes =
        static_cast<int>(
            std::lround(
                (absoluteValue -
                 static_cast<double>(degrees)) *
                60.0
            )
        );

    if (minutes >= 60) {
        ++degrees;
        minutes = 0;
    }

    const wxString hemisphere =
        longitudeDeg >= 0.0
            ? "E"
            : "W";

    return wxString::Format(
        wxString::FromUTF8("%03d°%02d′%s"),
        degrees,
        minutes,
        hemisphere
    );
}

wxString FormatPreciseLatitude(
    double latitudeDeg
)
{
    const double absoluteValue =
        std::fabs(latitudeDeg);

    int degrees =
        static_cast<int>(
            std::floor(absoluteValue)
        );

    double minutes =
        (
            absoluteValue -
            static_cast<double>(degrees)
        ) * 60.0;

    minutes =
        std::round(minutes * 1000.0) /
        1000.0;

    if (minutes >= 60.0) {
        ++degrees;
        minutes = 0.0;
    }

    const wxString hemisphere =
        latitudeDeg >= 0.0
            ? "N"
            : "S";

    return wxString::Format(
        wxString::FromUTF8("%02d°%06.3f′%s"),
        degrees,
        minutes,
        hemisphere
    );
}

wxString FormatPreciseLongitude(
    double longitudeDeg
)
{
    const double absoluteValue =
        std::fabs(longitudeDeg);

    int degrees =
        static_cast<int>(
            std::floor(absoluteValue)
        );

    double minutes =
        (
            absoluteValue -
            static_cast<double>(degrees)
        ) * 60.0;

    minutes =
        std::round(minutes * 1000.0) /
        1000.0;

    if (minutes >= 60.0) {
        ++degrees;
        minutes = 0.0;
    }

    const wxString hemisphere =
        longitudeDeg >= 0.0
            ? "E"
            : "W";

    return wxString::Format(
        wxString::FromUTF8("%03d°%06.3f′%s"),
        degrees,
        minutes,
        hemisphere
    );
}

wxFont CreatePixelFont(
    int pixelHeight,
    bool bold
)
{
    wxFont font =
        *wxNORMAL_FONT;

    font.SetFamily(
        wxFONTFAMILY_SWISS
    );

    font.SetWeight(
        bold
            ? wxFONTWEIGHT_BOLD
            : wxFONTWEIGHT_NORMAL
    );

    font.SetPixelSize(
        wxSize(
            0,
            std::max(
                8,
                pixelHeight
            )
        )
    );

    return font;
}

void DrawCenteredText(
    wxDC& dc,
    const wxString& text,
    int centerX,
    int topY
)
{
    int textWidth = 0;
    int textHeight = 0;

    dc.GetTextExtent(
        text,
        &textWidth,
        &textHeight
    );

    dc.DrawText(
        text,
        centerX -
            textWidth / 2,
        topY
    );
}

void DrawRightAlignedText(
    wxDC& dc,
    const wxString& text,
    int rightX,
    int centerY
)
{
    int textWidth = 0;
    int textHeight = 0;

    dc.GetTextExtent(
        text,
        &textWidth,
        &textHeight
    );

    dc.DrawText(
        text,
        rightX -
            textWidth,
        centerY -
            textHeight / 2
    );
}

double ChooseScaleBarLengthNm(
    double maximumLengthNm
)
{
    const double candidates[] = {
        0.1,
        0.2,
        0.5,
        1.0,
        2.0,
        5.0,
        10.0,
        20.0,
        50.0,
        100.0,
        200.0
    };

    double selected =
        candidates[0];

    const std::size_t candidateCount =
        sizeof(candidates) /
        sizeof(candidates[0]);

    for (std::size_t index = 0;
         index < candidateCount;
         ++index) {

        if (candidates[index] <=
            maximumLengthNm) {

            selected =
                candidates[index];
        }
    }

    return selected;
}

wxString FormatScaleValue(double valueNm)
{
    const double roundedInteger =
        std::round(valueNm);

    if (std::fabs(
            valueNm - roundedInteger
        ) < 0.001) {

        return wxString::Format(
            "%.0f",
            valueNm
        );
    }

    return wxString::Format(
        "%.1f",
        valueNm
    );
}

wxString FormatScaleDenominator(
    long value
)
{
    wxString raw =
        wxString::Format(
            "%ld",
            value
        );

    wxString result;

    int groupCounter = 0;

    for (int index =
             static_cast<int>(
                 raw.length()
             ) - 1;
         index >= 0;
         --index) {

        if (groupCounter == 3) {
            result.Prepend(" ");
            groupCounter = 0;
        }

        result.Prepend(
            raw.Mid(index, 1)
        );

        ++groupCounter;
    }

    return result;
}

}

namespace task {

bool ChartLayoutRenderer::RenderPage(
    const wxImage& chartMosaic,

    double southLatDeg,
    double northLatDeg,
    double westLonDeg,
    double eastLonDeg,

    const ChartPageOptions& options,

    wxImage* outputPage,
    wxString* errorMessage
)
{
    if (!outputPage) {
        if (errorMessage) {
            *errorMessage =
                _("Output page pointer is null.");
        }

        return false;
    }

    if (!chartMosaic.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("The chart mosaic is invalid.");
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

    if (options.dpi <= 0 ||
        options.pageWidthMm <= 0.0 ||
        options.pageHeightMm <= 0.0) {

        if (errorMessage) {
            *errorMessage =
                _("The page options are invalid.");
        }

        return false;
    }

    const int pageWidthPx =
        MmToPx(
            options.pageWidthMm,
            options.dpi
        );

    const int pageHeightPx =
        MmToPx(
            options.pageHeightMm,
            options.dpi
        );

    const int leftMarginPx =
        MmToPx(
            options.leftMarginMm,
            options.dpi
        );

    const int rightMarginPx =
        MmToPx(
            options.rightMarginMm,
            options.dpi
        );

    const int topMarginPx =
        MmToPx(
            options.topMarginMm,
            options.dpi
        );

    const int bottomMarginPx =
        MmToPx(
            options.bottomMarginMm,
            options.dpi
        );

    const int availableWidth =
        pageWidthPx -
        leftMarginPx -
        rightMarginPx;

    const int availableHeight =
        pageHeightPx -
        topMarginPx -
        bottomMarginPx;

    if (availableWidth <= 100 ||
        availableHeight <= 100) {

        if (errorMessage) {
            *errorMessage =
                _("The page margins are too large.");
        }

        return false;
    }

    const double horizontalFit =
        static_cast<double>(
            availableWidth
        ) /
        static_cast<double>(
            chartMosaic.GetWidth()
        );

    const double verticalFit =
        static_cast<double>(
            availableHeight
        ) /
        static_cast<double>(
            chartMosaic.GetHeight()
        );

    const double fitScale =
        std::min(
            1.0,
            std::min(
                horizontalFit,
                verticalFit
            )
        );

    const int mapWidth =
        static_cast<int>(
            std::lround(
                static_cast<double>(
                    chartMosaic.GetWidth()
                ) *
                fitScale
            )
        );

    const int mapHeight =
        static_cast<int>(
            std::lround(
                static_cast<double>(
                    chartMosaic.GetHeight()
                ) *
                fitScale
            )
        );

    const int mapX =
        leftMarginPx +
        (availableWidth -
         mapWidth) /
        2;

    const int mapY =
        topMarginPx +
        (availableHeight -
         mapHeight) /
        2;

    wxImage pageImage(
        pageWidthPx,
        pageHeightPx,
        false
    );

    if (!pageImage.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("Could not allocate the chart page.");
        }

        return false;
    }

    pageImage.SetRGB(
        wxRect(
            0,
            0,
            pageWidthPx,
            pageHeightPx
        ),
        255,
        255,
        255
    );

    wxImage scaledChart =
        chartMosaic.Copy();

    if (
        scaledChart.GetWidth() != mapWidth ||
        scaledChart.GetHeight() != mapHeight
    ) {
        scaledChart.Rescale(
            mapWidth,
            mapHeight,
            wxIMAGE_QUALITY_HIGH
        );
    }

    pageImage.Paste(
        scaledChart,
        mapX,
        mapY
    );

    wxBitmap pageBitmap(
        pageImage
    );

    if (!pageBitmap.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("Could not create the chart page bitmap.");
        }

        return false;
    }

    wxMemoryDC dc;

    dc.SelectObject(
        pageBitmap
    );

    dc.SetBackgroundMode(
        wxTRANSPARENT
    );

    dc.SetTextForeground(
        *wxBLACK
    );

    const int titleFontHeight =
        MmToPx(
            4.0,
            options.dpi
        );

    const int labelFontHeight =
        MmToPx(
            2.7,
            options.dpi
        );

    const int footerFontHeight =
        MmToPx(
            2.8,
            options.dpi
        );

    const wxFont titleFont =
        CreatePixelFont(
            titleFontHeight,
            true
        );

    const wxFont labelFont =
        CreatePixelFont(
            labelFontHeight,
            false
        );

    const wxFont footerFont =
        CreatePixelFont(
            footerFontHeight,
            false
        );

    if (!options.title.IsEmpty()) {
        dc.SetFont(
            titleFont
        );

        int titleWidth = 0;
        int titleHeight = 0;

        dc.GetTextExtent(
            options.title,
            &titleWidth,
            &titleHeight
        );

        dc.DrawText(
            options.title,
            (pageWidthPx -
             titleWidth) /
                2,
            MmToPx(
                4.0,
                options.dpi
            )
        );
    }

    const int majorLineWidth =
        std::max(
            1,
            MmToPx(
                0.12,
                options.dpi
            )
        );

    const int frameLineWidth =
        std::max(
            2,
            MmToPx(
                0.45,
                options.dpi
            )
        );

    const int majorTickLength =
        MmToPx(
            2.8,
            options.dpi
        );

    const int minorTickLength =
        MmToPx(
            1.6,
            options.dpi
        );

    const int labelOffset =
        MmToPx(
            1.3,
            options.dpi
        );

    const int cornerLabelExclusionPx =
        MmToPx(
            18.0,
            options.dpi
        );

    dc.SetFont(
        labelFont
    );

    if (options.majorGridMinutes > 0) {
        const int firstLongitudeMinute =
            static_cast<int>(
                std::ceil(
                    westLonDeg *
                    60.0 /
                    static_cast<double>(
                        options.majorGridMinutes
                    )
                )
            ) *
            options.majorGridMinutes;

        const int lastLongitudeMinute =
            static_cast<int>(
                std::floor(
                    eastLonDeg *
                    60.0 /
                    static_cast<double>(
                        options.majorGridMinutes
                    )
                )
            ) *
            options.majorGridMinutes;

        bool hasPreviousLongitudeLabel = false;
        int previousLongitudeLabelRight = 0;

        const int minimumLongitudeLabelGap =
            std::max(
                4,
                MmToPx(
                    1.5,
                    options.dpi
                )
            );

        for (int longitudeMinute =
                 firstLongitudeMinute;
             longitudeMinute <=
                 lastLongitudeMinute;
             longitudeMinute +=
                 options.majorGridMinutes) {

            const double longitudeDeg =
                static_cast<double>(
                    longitudeMinute
                ) /
                60.0;

            const int x =
                LongitudeToPixel(
                    longitudeDeg,
                    westLonDeg,
                    eastLonDeg,
                    mapX,
                    mapWidth
                );

            if (options.drawMajorGridLines) {
                dc.SetPen(
                    wxPen(
                        wxColour(
                            125,
                            125,
                            125
                        ),
                        majorLineWidth,
                        wxPENSTYLE_SHORT_DASH
                    )
                );

                dc.DrawLine(
                    x,
                    mapY,
                    x,
                    mapY + mapHeight
                );
            }

            dc.SetPen(
                wxPen(
                    *wxBLACK,
                    majorLineWidth
                )
            );

            dc.DrawLine(
                x,
                mapY,
                x,
                mapY +
                    majorTickLength
            );

            dc.DrawLine(
                x,
                mapY + mapHeight -
                    majorTickLength,
                x,
                mapY + mapHeight
            );

            const wxString label =
                FormatLongitude(
                    longitudeDeg
                );

            int textWidth = 0;
            int textHeight = 0;

            dc.GetTextExtent(
                label,
                &textWidth,
                &textHeight
            );

            const int labelLeft =
                x -
                textWidth / 2;

            const int labelRight =
                labelLeft +
                textWidth;

            const bool isAwayFromCorners =
                x >=
                    mapX +
                    cornerLabelExclusionPx &&
                x <=
                    mapX +
                    mapWidth -
                    cornerLabelExclusionPx;

            const bool hasEnoughRoom =
                !hasPreviousLongitudeLabel ||
                labelLeft >=
                    previousLongitudeLabelRight +
                    minimumLongitudeLabelGap;

            if (isAwayFromCorners &&
                hasEnoughRoom) {
                dc.DrawText(
                    label,
                    labelLeft,
                    mapY -
                        textHeight -
                        labelOffset
                );

                dc.DrawText(
                    label,
                    labelLeft,
                    mapY +
                        mapHeight +
                        labelOffset
                );

                previousLongitudeLabelRight =
                    labelRight;

                hasPreviousLongitudeLabel = true;
            }
        }
    }

    if (options.majorGridMinutes > 0) {
        const int firstLatitudeMinute =
            static_cast<int>(
                std::ceil(
                    southLatDeg *
                    60.0 /
                    static_cast<double>(
                        options.majorGridMinutes
                    )
                )
            ) *
            options.majorGridMinutes;

        const int lastLatitudeMinute =
            static_cast<int>(
                std::floor(
                    northLatDeg *
                    60.0 /
                    static_cast<double>(
                        options.majorGridMinutes
                    )
                )
            ) *
            options.majorGridMinutes;

        for (int latitudeMinute =
                 firstLatitudeMinute;
             latitudeMinute <=
                 lastLatitudeMinute;
             latitudeMinute +=
                 options.majorGridMinutes) {

            const double latitudeDeg =
                static_cast<double>(
                    latitudeMinute
                ) /
                60.0;

            const int y =
                LatitudeToPixel(
                    latitudeDeg,
                    southLatDeg,
                    northLatDeg,
                    mapY,
                    mapHeight
                );

            if (options.drawMajorGridLines) {
                dc.SetPen(
                    wxPen(
                        wxColour(
                            125,
                            125,
                            125
                        ),
                        majorLineWidth,
                        wxPENSTYLE_SHORT_DASH
                    )
                );

                dc.DrawLine(
                    mapX,
                    y,
                    mapX + mapWidth,
                    y
                );
            }

            dc.SetPen(
                wxPen(
                    *wxBLACK,
                    majorLineWidth
                )
            );

            dc.DrawLine(
                mapX,
                y,
                mapX +
                    majorTickLength,
                y
            );

            dc.DrawLine(
                mapX + mapWidth -
                    majorTickLength,
                y,
                mapX + mapWidth,
                y
            );

            const bool isAwayFromCorners =
                y >=
                    mapY +
                    cornerLabelExclusionPx &&
                y <=
                    mapY +
                    mapHeight -
                    cornerLabelExclusionPx;

            if (isAwayFromCorners) {
                const wxString label =
                    FormatLatitude(
                        latitudeDeg
                    );

                DrawRightAlignedText(
                    dc,
                    label,
                    mapX -
                        labelOffset,
                    y
                );

                int textWidth = 0;
                int textHeight = 0;

                dc.GetTextExtent(
                    label,
                    &textWidth,
                    &textHeight
                );

                dc.DrawText(
                    label,
                    mapX +
                        mapWidth +
                        labelOffset,
                    y -
                        textHeight / 2
                );
            }
        }
    }

    if (options.drawMinorTicks &&
        options.minorTickMinutes > 0) {

        dc.SetPen(
            wxPen(
                *wxBLACK,
                majorLineWidth
            )
        );

        const int firstLongitudeMinute =
            static_cast<int>(
                std::ceil(
                    westLonDeg *
                    60.0 /
                    static_cast<double>(
                        options.minorTickMinutes
                    )
                )
            ) *
            options.minorTickMinutes;

        const int lastLongitudeMinute =
            static_cast<int>(
                std::floor(
                    eastLonDeg *
                    60.0 /
                    static_cast<double>(
                        options.minorTickMinutes
                    )
                )
            ) *
            options.minorTickMinutes;

        for (int longitudeMinute =
                 firstLongitudeMinute;
             longitudeMinute <=
                 lastLongitudeMinute;
             longitudeMinute +=
                 options.minorTickMinutes) {

            if (options.majorGridMinutes > 0 &&
                longitudeMinute %
                    options.majorGridMinutes ==
                    0) {

                continue;
            }

            const double longitudeDeg =
                static_cast<double>(
                    longitudeMinute
                ) /
                60.0;

            const int x =
                LongitudeToPixel(
                    longitudeDeg,
                    westLonDeg,
                    eastLonDeg,
                    mapX,
                    mapWidth
                );

            dc.DrawLine(
                x,
                mapY,
                x,
                mapY +
                    minorTickLength
            );

            dc.DrawLine(
                x,
                mapY + mapHeight -
                    minorTickLength,
                x,
                mapY + mapHeight
            );
        }

        const int firstLatitudeMinute =
            static_cast<int>(
                std::ceil(
                    southLatDeg *
                    60.0 /
                    static_cast<double>(
                        options.minorTickMinutes
                    )
                )
            ) *
            options.minorTickMinutes;

        const int lastLatitudeMinute =
            static_cast<int>(
                std::floor(
                    northLatDeg *
                    60.0 /
                    static_cast<double>(
                        options.minorTickMinutes
                    )
                )
            ) *
            options.minorTickMinutes;

        for (int latitudeMinute =
                 firstLatitudeMinute;
             latitudeMinute <=
                 lastLatitudeMinute;
             latitudeMinute +=
                 options.minorTickMinutes) {

            if (options.majorGridMinutes > 0 &&
                latitudeMinute %
                    options.majorGridMinutes ==
                    0) {

                continue;
            }

            const double latitudeDeg =
                static_cast<double>(
                    latitudeMinute
                ) /
                60.0;

            const int y =
                LatitudeToPixel(
                    latitudeDeg,
                    southLatDeg,
                    northLatDeg,
                    mapY,
                    mapHeight
                );

            dc.DrawLine(
                mapX,
                y,
                mapX +
                    minorTickLength,
                y
            );

            dc.DrawLine(
                mapX + mapWidth -
                    minorTickLength,
                y,
                mapX + mapWidth,
                y
            );
        }
    }

    dc.SetBrush(
        *wxTRANSPARENT_BRUSH
    );

    dc.SetPen(
        wxPen(
            *wxBLACK,
            frameLineWidth
        )
    );

    dc.DrawRectangle(
        mapX,
        mapY,
        mapWidth,
        mapHeight
    );

    dc.SetFont(
        labelFont
    );

    const wxString northLatitudeLabel =
        FormatPreciseLatitude(
            northLatDeg
        );

    const wxString southLatitudeLabel =
        FormatPreciseLatitude(
            southLatDeg
        );

    const wxString westLongitudeLabel =
        FormatPreciseLongitude(
            westLonDeg
        );

    const wxString eastLongitudeLabel =
        FormatPreciseLongitude(
            eastLonDeg
        );

    DrawRightAlignedText(
        dc,
        northLatitudeLabel,
        mapX - labelOffset,
        mapY
    );

    DrawRightAlignedText(
        dc,
        southLatitudeLabel,
        mapX - labelOffset,
        mapY + mapHeight
    );

    dc.DrawText(
        northLatitudeLabel,
        mapX + mapWidth + labelOffset,
        mapY - labelFontHeight / 2
    );

    dc.DrawText(
        southLatitudeLabel,
        mapX + mapWidth + labelOffset,
        mapY + mapHeight - labelFontHeight / 2
    );

    int westLongitudeWidth = 0;
    int westLongitudeHeight = 0;

    dc.GetTextExtent(
        westLongitudeLabel,
        &westLongitudeWidth,
        &westLongitudeHeight
    );

    int eastLongitudeWidth = 0;
    int eastLongitudeHeight = 0;

    dc.GetTextExtent(
        eastLongitudeLabel,
        &eastLongitudeWidth,
        &eastLongitudeHeight
    );

    dc.DrawText(
        westLongitudeLabel,
        mapX - westLongitudeWidth / 2,
        mapY - westLongitudeHeight - labelOffset
    );

    dc.DrawText(
        eastLongitudeLabel,
        mapX + mapWidth - eastLongitudeWidth / 2,
        mapY - eastLongitudeHeight - labelOffset
    );

    dc.DrawText(
        westLongitudeLabel,
        mapX - westLongitudeWidth / 2,
        mapY + mapHeight + labelOffset
    );

    dc.DrawText(
        eastLongitudeLabel,
        mapX + mapWidth - eastLongitudeWidth / 2,
        mapY + mapHeight + labelOffset
    );

    if (options.drawScaleBar) {
        const double centerLatitude =
            (southLatDeg +
             northLatDeg) *
            0.5;

        const GeoPoint westPoint(
            centerLatitude,
            westLonDeg
        );

        const GeoPoint eastPoint(
            centerLatitude,
            eastLonDeg
        );

        const double mapWidthNm =
            NavigationEngine::DistanceNm(
                westPoint,
                eastPoint
            );

        if (mapWidthNm > 0.0001) {
            const double maximumBarNm =
                mapWidthNm *
                0.25;

            const double scaleBarNm =
                ChooseScaleBarLengthNm(
                    maximumBarNm
                );

            const double pixelsPerNm =
                static_cast<double>(
                    mapWidth
                ) /
                mapWidthNm;

            const int scaleBarWidth =
                static_cast<int>(
                    std::lround(
                        scaleBarNm *
                        pixelsPerNm
                    )
                );

            const int scaleBarHeight =
                MmToPx(
                    3.2,
                    options.dpi
                );

            const int scaleBarX =
                mapX;

            const int scaleBarY =
                mapY +
                mapHeight +
                MmToPx(
                    8.0,
                    options.dpi
                );

            const int segmentCount = 4;

            dc.SetPen(
                wxPen(
                    *wxBLACK,
                    std::max(
                        1,
                        MmToPx(
                            0.25,
                            options.dpi
                        )
                    )
                )
            );

            for (int segment = 0;
                 segment < segmentCount;
                 ++segment) {

                const int segmentLeft =
                    scaleBarX +
                    static_cast<int>(
                        std::lround(
                            static_cast<double>(
                                scaleBarWidth
                            ) *
                            static_cast<double>(
                                segment
                            ) /
                            static_cast<double>(
                                segmentCount
                            )
                        )
                    );

                const int segmentRight =
                    scaleBarX +
                    static_cast<int>(
                        std::lround(
                            static_cast<double>(
                                scaleBarWidth
                            ) *
                            static_cast<double>(
                                segment + 1
                            ) /
                            static_cast<double>(
                                segmentCount
                            )
                        )
                    );

                dc.SetBrush(
                    segment % 2 == 0
                        ? *wxBLACK_BRUSH
                        : *wxWHITE_BRUSH
                );

                dc.DrawRectangle(
                    segmentLeft,
                    scaleBarY,
                    segmentRight -
                        segmentLeft,
                    scaleBarHeight
                );
            }

            dc.SetFont(
                footerFont
            );

            for (int marker = 0;
                 marker <= segmentCount;
                 ++marker) {

                const int markerX =
                    scaleBarX +
                    static_cast<int>(
                        std::lround(
                            static_cast<double>(
                                scaleBarWidth
                            ) *
                            static_cast<double>(
                                marker
                            ) /
                            static_cast<double>(
                                segmentCount
                            )
                        )
                    );

                const double markerNm =
                    scaleBarNm *
                    static_cast<double>(
                        marker
                    ) /
                    static_cast<double>(
                        segmentCount
                    );

                DrawCenteredText(
                    dc,
                    FormatScaleValue(
                        markerNm
                    ),
                    markerX,
                    scaleBarY +
                        scaleBarHeight +
                        MmToPx(
                            1.0,
                            options.dpi
                        )
                );
            }

            dc.DrawText(
                "NM",
                scaleBarX +
                    scaleBarWidth +
                    MmToPx(
                        2.0,
                        options.dpi
                    ),
                scaleBarY
            );

            const double mapWidthOnPaperMm =
                static_cast<double>(
                    mapWidth
                ) /
                static_cast<double>(
                    options.dpi
                ) *
                25.4;

            const double denominator =
                mapWidthNm *
                1852.0 /
                (mapWidthOnPaperMm /
                 1000.0);

            const double roundedDenominator =
                std::round(
                    denominator /
                    1000.0
                ) *
                1000.0;

            const long scaleDenominator =
                static_cast<long>(
                    std::lround(
                        roundedDenominator
                    )
                );

            const wxString scaleText =
                wxString::Format(
                    _(
                        "Approximate scale 1:%s "
                        "at chart centre"
                    ),
                    FormatScaleDenominator(
                        scaleDenominator
                    )
                );

            int scaleTextWidth = 0;
            int scaleTextHeight = 0;

            dc.GetTextExtent(
                scaleText,
                &scaleTextWidth,
                &scaleTextHeight
            );

            dc.DrawText(
                scaleText,
                mapX +
                    mapWidth -
                    scaleTextWidth,
                scaleBarY
            );
        }
    }

    dc.SelectObject(
        wxNullBitmap
    );

    wxImage finishedPage =
        pageBitmap.ConvertToImage();

    if (!finishedPage.IsOk()) {
        if (errorMessage) {
            *errorMessage =
                _("Could not create the finished chart page.");
        }

        return false;
    }

    *outputPage =
        finishedPage;

    return true;
}

}
