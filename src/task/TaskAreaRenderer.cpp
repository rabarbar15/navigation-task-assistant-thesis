#include "task/TaskAreaRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

namespace task {

namespace {

void DrawFilledQuad(
    double left,
    double top,
    double right,
    double bottom
)
{
    if (right <= left || bottom <= top) {
        return;
    }

    glBegin(GL_QUADS);
        glVertex2d(left, top);
        glVertex2d(right, top);
        glVertex2d(right, bottom);
        glVertex2d(left, bottom);
    glEnd();
}

wxString FormatCoordinateLabel(
    double value,
    bool isLatitude
)
{
    const double absoluteValue = std::fabs(value);

    int degrees =
        static_cast<int>(std::floor(absoluteValue));

    double minutes =
        (absoluteValue - static_cast<double>(degrees)) * 60.0;

    minutes = std::round(minutes * 10.0) / 10.0;

    if (minutes >= 60.0) {
        ++degrees;
        minutes = 0.0;
    }

    const wxString hemisphere =
        isLatitude
            ? (value >= 0.0 ? "N" : "S")
            : (value >= 0.0 ? "E" : "W");

    const bool wholeMinutes =
        std::fabs(minutes - std::round(minutes)) < 0.05;

    if (wholeMinutes) {
        const int minuteValue =
            static_cast<int>(std::round(minutes));

        if (isLatitude) {
            return wxString::Format(
                wxString::FromUTF8("%02d°%02d′%s"),
                degrees,
                minuteValue,
                hemisphere.c_str()
            );
        }

        return wxString::Format(
            wxString::FromUTF8("%03d°%02d′%s"),
            degrees,
            minuteValue,
            hemisphere.c_str()
        );
    }

    if (isLatitude) {
        return wxString::Format(
            wxString::FromUTF8("%02d°%04.1f′%s"),
            degrees,
            minutes,
            hemisphere.c_str()
        );
    }

    return wxString::Format(
        wxString::FromUTF8("%03d°%04.1f′%s"),
        degrees,
        minutes,
        hemisphere.c_str()
    );
}

double ClampValue(
    double value,
    double minimum,
    double maximum
)
{
    return std::max(
        minimum,
        std::min(value, maximum)
    );
}

double PixelDistance(
    const wxPoint& first,
    const wxPoint& second
)
{
    const double dx =
        static_cast<double>(second.x - first.x);

    const double dy =
        static_cast<double>(second.y - first.y);

    return std::sqrt(dx * dx + dy * dy);
}

void DrawHorizontalTick(
    const wxPoint& point,
    double tickLength,
    bool towardsRight
)
{
    const double direction = towardsRight ? 1.0 : -1.0;

    glBegin(GL_LINES);
        glVertex2d(
            static_cast<double>(point.x),
            static_cast<double>(point.y)
        );

        glVertex2d(
            static_cast<double>(point.x) +
                direction * tickLength,
            static_cast<double>(point.y)
        );
    glEnd();
}

void DrawVerticalTick(
    const wxPoint& point,
    double tickLength,
    bool towardsBottom
)
{
    const double direction = towardsBottom ? 1.0 : -1.0;

    glBegin(GL_LINES);
        glVertex2d(
            static_cast<double>(point.x),
            static_cast<double>(point.y)
        );

        glVertex2d(
            static_cast<double>(point.x),
            static_cast<double>(point.y) +
                direction * tickLength
        );
    glEnd();
}

double ChooseLatitudeTickIntervalDeg(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds
)
{
    static const double intervalsMinutes[] = {
        0.5,
        1.0,
        2.0,
        5.0,
        10.0,
        20.0,
        30.0,
        60.0,
        120.0
    };

    const double targetSpacingPx = 90.0;

    const double middleLatitude =
        (bounds.southLatDeg + bounds.northLatDeg) * 0.5;

    for (double intervalMinutes : intervalsMinutes) {
        const double intervalDeg =
            intervalMinutes / 60.0;

        wxPoint firstPixel;
        wxPoint secondPixel;

        GetCanvasPixLL(
            &vp,
            &firstPixel,
            middleLatitude,
            bounds.westLonDeg
        );

        GetCanvasPixLL(
            &vp,
            &secondPixel,
            middleLatitude + intervalDeg,
            bounds.westLonDeg
        );

        if (PixelDistance(firstPixel, secondPixel) >=
            targetSpacingPx) {
            return intervalDeg;
        }
    }

    return 120.0 / 60.0;
}

double ChooseLongitudeTickIntervalDeg(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds
)
{
    static const double intervalsMinutes[] = {
        0.5,
        1.0,
        2.0,
        5.0,
        10.0,
        20.0,
        30.0,
        60.0,
        120.0
    };

    const double targetSpacingPx = 90.0;

    const double middleLongitude =
        (bounds.westLonDeg + bounds.eastLonDeg) * 0.5;

    for (double intervalMinutes : intervalsMinutes) {
        const double intervalDeg =
            intervalMinutes / 60.0;

        wxPoint firstPixel;
        wxPoint secondPixel;

        GetCanvasPixLL(
            &vp,
            &firstPixel,
            bounds.northLatDeg,
            middleLongitude
        );

        GetCanvasPixLL(
            &vp,
            &secondPixel,
            bounds.northLatDeg,
            middleLongitude + intervalDeg
        );

        if (PixelDistance(firstPixel, secondPixel) >=
            targetSpacingPx) {
            return intervalDeg;
        }
    }

    return 120.0 / 60.0;
}

void DrawLatitudeTicks(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds,

    double intervalDeg,
    double tickLength
)
{
    if (intervalDeg <= 0.0) {
        return;
    }

    const double epsilon = 0.0000001;

    const double firstLatitude =
        std::ceil(bounds.southLatDeg / intervalDeg) *
        intervalDeg;

    for (double latitude = firstLatitude;
         latitude <= bounds.northLatDeg + epsilon;
         latitude += intervalDeg) {

        if (latitude <= bounds.southLatDeg + epsilon ||
            latitude >= bounds.northLatDeg - epsilon) {
            continue;
        }

        wxPoint leftPixel;
        wxPoint rightPixel;

        GetCanvasPixLL(
            &vp,
            &leftPixel,
            latitude,
            bounds.westLonDeg
        );

        GetCanvasPixLL(
            &vp,
            &rightPixel,
            latitude,
            bounds.eastLonDeg
        );

        DrawHorizontalTick(
            leftPixel,
            tickLength,
            true
        );

        DrawHorizontalTick(
            rightPixel,
            tickLength,
            false
        );
    }
}

void DrawLatitudeLabels(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds,
    double intervalDeg,
    double scale
)
{
    if (intervalDeg <= 0.0) {
        return;
    }

    const double epsilon = 0.0000001;

    const double firstLatitude =
        std::ceil(bounds.southLatDeg / intervalDeg) *
        intervalDeg;

    const wxColour borderColor(
        25,
        25,
        25
    );

    const wxColour textColor(
        220,
        220,
        212
    );

    const double labelScale =
        ClampValue(
            scale * 0.50,
            0.76,
            0.96
        );

    const int labelOffset =
        static_cast<int>(
            std::lround(
                9.0 *
                ClampValue(scale, 1.0, 1.5)
            )
        );

    const int safeMarginPx =
        static_cast<int>(
            std::lround(
                52.0 *
                ClampValue(scale, 1.0, 1.35)
            )
        );

    for (double latitude = firstLatitude;
         latitude <= bounds.northLatDeg + epsilon;
         latitude += intervalDeg) {

        if (latitude <= bounds.southLatDeg + epsilon ||
            latitude >= bounds.northLatDeg - epsilon) {

            continue;
        }

        wxPoint leftPixel;
        wxPoint rightPixel;

        GetCanvasPixLL(
            &vp,
            &leftPixel,
            latitude,
            bounds.westLonDeg
        );

        GetCanvasPixLL(
            &vp,
            &rightPixel,
            latitude,
            bounds.eastLonDeg
        );

        const wxString label =
            FormatCoordinateLabel(
                latitude,
                true
            );

        if (leftPixel.x >= safeMarginPx) {
            GlLabelRenderer::DrawLabelGL(
                leftPixel,
                label,
                labelScale,
                borderColor,
                -labelOffset,
                0,
                LabelHorizontalAlign::Right,
                LabelVerticalAlign::Center,
                false,
                textColor
            );
        } else if (leftPixel.x >= 0) {
            GlLabelRenderer::DrawLabelGL(
                leftPixel,
                label,
                labelScale,
                borderColor,
                labelOffset,
                0,
                LabelHorizontalAlign::Left,
                LabelVerticalAlign::Center,
                false,
                textColor
            );
        }

        if (rightPixel.x <=
            vp.pix_width - safeMarginPx) {

            GlLabelRenderer::DrawLabelGL(
                rightPixel,
                label,
                labelScale,
                borderColor,
                labelOffset,
                0,
                LabelHorizontalAlign::Left,
                LabelVerticalAlign::Center,
                false,
                textColor
            );
        } else if (rightPixel.x <= vp.pix_width) {
            GlLabelRenderer::DrawLabelGL(
                rightPixel,
                label,
                labelScale,
                borderColor,
                -labelOffset,
                0,
                LabelHorizontalAlign::Right,
                LabelVerticalAlign::Center,
                false,
                textColor
            );
        }
    }
}

void DrawLongitudeTicks(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds,

    double intervalDeg,
    double tickLength
)
{
    if (intervalDeg <= 0.0) {
        return;
    }

    const double epsilon = 0.0000001;

    const double firstLongitude =
        std::ceil(bounds.westLonDeg / intervalDeg) *
        intervalDeg;

    for (double longitude = firstLongitude;
         longitude <= bounds.eastLonDeg + epsilon;
         longitude += intervalDeg) {

        if (longitude <= bounds.westLonDeg + epsilon ||
            longitude >= bounds.eastLonDeg - epsilon) {
            continue;
        }

        wxPoint topPixel;
        wxPoint bottomPixel;

        GetCanvasPixLL(
            &vp,
            &topPixel,
            bounds.northLatDeg,
            longitude
        );

        GetCanvasPixLL(
            &vp,
            &bottomPixel,
            bounds.southLatDeg,
            longitude
        );

        DrawVerticalTick(
            topPixel,
            tickLength,
            true
        );

        DrawVerticalTick(
            bottomPixel,
            tickLength,
            false
        );
    }
}

void DrawLongitudeLabels(
    PlugIn_ViewPort& vp,
    const GeoBounds& bounds,
    double intervalDeg,
    double scale
)
{
    if (intervalDeg <= 0.0) {
        return;
    }

    const double epsilon = 0.0000001;

    const double firstLongitude =
        std::ceil(bounds.westLonDeg / intervalDeg) *
        intervalDeg;

    const wxColour borderColor(
        25,
        25,
        25
    );

    const wxColour textColor(
        220,
        220,
        212
    );

    const double labelScale =
        ClampValue(
            scale * 0.50,
            0.76,
            0.96
        );

    const int labelOffset =
        static_cast<int>(
            std::lround(
                9.0 *
                ClampValue(scale, 1.0, 1.5)
            )
        );

    const int safeMarginPx =
        static_cast<int>(
            std::lround(
                24.0 *
                ClampValue(scale, 1.0, 1.35)
            )
        );

    for (double longitude = firstLongitude;
         longitude <= bounds.eastLonDeg + epsilon;
         longitude += intervalDeg) {

        if (longitude <= bounds.westLonDeg + epsilon ||
            longitude >= bounds.eastLonDeg - epsilon) {

            continue;
        }

        wxPoint topPixel;
        wxPoint bottomPixel;

        GetCanvasPixLL(
            &vp,
            &topPixel,
            bounds.northLatDeg,
            longitude
        );

        GetCanvasPixLL(
            &vp,
            &bottomPixel,
            bounds.southLatDeg,
            longitude
        );

        const wxString label =
            FormatCoordinateLabel(
                longitude,
                false
            );

        if (topPixel.y >= safeMarginPx) {
            GlLabelRenderer::DrawLabelGL(
                topPixel,
                label,
                labelScale,
                borderColor,
                0,
                -labelOffset,
                LabelHorizontalAlign::Center,
                LabelVerticalAlign::Bottom,
                false,
                textColor
            );
        } else if (topPixel.y >= 0) {
            GlLabelRenderer::DrawLabelGL(
                topPixel,
                label,
                labelScale,
                borderColor,
                0,
                labelOffset,
                LabelHorizontalAlign::Center,
                LabelVerticalAlign::Top,
                false,
                textColor
            );
        }

        if (bottomPixel.y <=
            vp.pix_height - safeMarginPx) {

            GlLabelRenderer::DrawLabelGL(
                bottomPixel,
                label,
                labelScale,
                borderColor,
                0,
                labelOffset,
                LabelHorizontalAlign::Center,
                LabelVerticalAlign::Top,
                false,
                textColor
            );
        } else if (bottomPixel.y <= vp.pix_height) {
            GlLabelRenderer::DrawLabelGL(
                bottomPixel,
                label,
                labelScale,
                borderColor,
                0,
                -labelOffset,
                LabelHorizontalAlign::Center,
                LabelVerticalAlign::Bottom,
                false,
                textColor
            );
        }
    }
}

}

void TaskAreaRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const GeoBounds& bounds,
    double scale
)
{
    PlugIn_ViewPort mutableVp = vp;

    wxPoint northWest;
    wxPoint northEast;
    wxPoint southEast;
    wxPoint southWest;

    GetCanvasPixLL(
        &mutableVp,
        &northWest,
        bounds.northLatDeg,
        bounds.westLonDeg
    );

    GetCanvasPixLL(
        &mutableVp,
        &northEast,
        bounds.northLatDeg,
        bounds.eastLonDeg
    );

    GetCanvasPixLL(
        &mutableVp,
        &southEast,
        bounds.southLatDeg,
        bounds.eastLonDeg
    );

    GetCanvasPixLL(
        &mutableVp,
        &southWest,
        bounds.southLatDeg,
        bounds.westLonDeg
    );

    const double frameLeft = static_cast<double>(
        std::min({
            northWest.x,
            northEast.x,
            southEast.x,
            southWest.x
        })
    );

    const double frameRight = static_cast<double>(
        std::max({
            northWest.x,
            northEast.x,
            southEast.x,
            southWest.x
        })
    );

    const double frameTop = static_cast<double>(
        std::min({
            northWest.y,
            northEast.y,
            southEast.y,
            southWest.y
        })
    );

    const double frameBottom = static_cast<double>(
        std::max({
            northWest.y,
            northEast.y,
            southEast.y,
            southWest.y
        })
    );

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_LINE_BIT |
        GL_CURRENT_BIT |
        GL_TEXTURE_BIT
    );

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const double uiScale =
        ClampValue(
            scale,
            1.0,
            1.5
        );

    const double viewportWidth =
    static_cast<double>(vp.pix_width);

    const double viewportHeight =
        static_cast<double>(vp.pix_height);

    const double visibleLeft =
        ClampValue(frameLeft, 0.0, viewportWidth);

    const double visibleRight =
        ClampValue(frameRight, 0.0, viewportWidth);

    const double visibleTop =
        ClampValue(frameTop, 0.0, viewportHeight);

    const double visibleBottom =
        ClampValue(frameBottom, 0.0, viewportHeight);

    glDisable(GL_TEXTURE_2D);
    glColor4ub(0, 0, 0, 55);

    DrawFilledQuad(
        0.0,
        0.0,
        viewportWidth,
        visibleTop
    );

    DrawFilledQuad(
        0.0,
        visibleBottom,
        viewportWidth,
        viewportHeight
    );

    DrawFilledQuad(
        0.0,
        visibleTop,
        visibleLeft,
        visibleBottom
    );

    DrawFilledQuad(
        visibleRight,
        visibleTop,
        viewportWidth,
        visibleBottom
    );

    glColor4ub(
        235,
        235,
        225,
        190
    );

    glLineWidth(
        std::max(
            2.0f,
            static_cast<float>(
                1.6 * uiScale
            )
        )
    );

    glBegin(GL_LINE_LOOP);
        glVertex2i(northWest.x, northWest.y);
        glVertex2i(northEast.x, northEast.y);
        glVertex2i(southEast.x, southEast.y);
        glVertex2i(southWest.x, southWest.y);
    glEnd();

    glColor4ub(
        24,
        28,
        30,
        245
    );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.75 * uiScale
            )
        )
    );

    glBegin(GL_LINE_LOOP);
        glVertex2i(northWest.x, northWest.y);
        glVertex2i(northEast.x, northEast.y);
        glVertex2i(southEast.x, southEast.y);
        glVertex2i(southWest.x, southWest.y);
    glEnd();

    const double latitudeIntervalDeg =
    ChooseLatitudeTickIntervalDeg(
        mutableVp,
        bounds
    );

    const double longitudeIntervalDeg =
        ChooseLongitudeTickIntervalDeg(
            mutableVp,
            bounds
        );

    const double latitudeMinorIntervalDeg =
        latitudeIntervalDeg / 10.0;

    const double longitudeMinorIntervalDeg =
        longitudeIntervalDeg / 10.0;

    const double latitudeMediumIntervalDeg =
        latitudeIntervalDeg / 2.0;

    const double longitudeMediumIntervalDeg =
        longitudeIntervalDeg / 2.0;

    const double minorTickLength =
        2.2 * uiScale;

    const double mediumTickLength =
        5.0 * uiScale;

    const double majorTickLength =
        9.5 * uiScale;

    glDisable(GL_TEXTURE_2D);

    glColor4ub(
        20,
        24,
        26,
        105
    );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.55 * uiScale
            )
        )
    );

    DrawLatitudeTicks(
        mutableVp,
        bounds,
        latitudeMinorIntervalDeg,
        minorTickLength
    );

    DrawLongitudeTicks(
        mutableVp,
        bounds,
        longitudeMinorIntervalDeg,
        minorTickLength
    );

    glColor4ub(
        16,
        20,
        22,
        180
    );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.70 * uiScale
            )
        )
    );

    DrawLatitudeTicks(
        mutableVp,
        bounds,
        latitudeMediumIntervalDeg,
        mediumTickLength
    );

    DrawLongitudeTicks(
        mutableVp,
        bounds,
        longitudeMediumIntervalDeg,
        mediumTickLength
    );

    glColor4ub(
        8,
        12,
        14,
        235
    );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(
                0.90 * uiScale
            )
        )
    );

    DrawLatitudeTicks(
        mutableVp,
        bounds,
        latitudeIntervalDeg,
        majorTickLength
    );

    DrawLongitudeTicks(
        mutableVp,
        bounds,
        longitudeIntervalDeg,
        majorTickLength
    );

    const double taskAreaWidthPx =
        std::max(
            0.0,
            frameRight - frameLeft
        );

    const double taskAreaHeightPx =
        std::max(
            0.0,
            frameBottom - frameTop
        );

    const double viewportWidthPx =
        static_cast<double>(
            vp.pix_width
        );

    const double viewportHeightPx =
        static_cast<double>(
            vp.pix_height
        );

    const bool showLongitudeLabels =
        taskAreaWidthPx >=
            viewportWidthPx * 0.38;

    const bool showLatitudeLabels =
        taskAreaHeightPx >=
            viewportHeightPx * 0.32;

    if (showLatitudeLabels) {
        DrawLatitudeLabels(
            mutableVp,
            bounds,
            latitudeIntervalDeg,
            scale
        );
    }

    if (showLongitudeLabels) {
        DrawLongitudeLabels(
            mutableVp,
            bounds,
            longitudeIntervalDeg,
            scale
        );
    }

    glPopAttrib();
}

}
