#include "task/MagneticVariationRoseRenderer.h"

#include "tool/render/GlLabelRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <wx/colour.h>
#include <wx/gdicmn.h>
#include <wx/string.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace task {

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Vector2 {
    double x = 0.0;
    double y = 0.0;
};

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

double Length(
    const Vector2& vector
)
{
    return std::sqrt(
        vector.x * vector.x +
        vector.y * vector.y
    );
}

bool Normalize(
    Vector2& vector
)
{
    const double length = Length(vector);

    if (length < 0.000001) {
        return false;
    }

    vector.x /= length;
    vector.y /= length;

    return true;
}

Vector2 RotateClockwiseScreen(
    const Vector2& vector,
    double angleDeg
)
{
    const double angleRad =
        angleDeg * kPi / 180.0;

    const double cosine =
        std::cos(angleRad);

    const double sine =
        std::sin(angleRad);

    return {
        cosine * vector.x -
            sine * vector.y,

        sine * vector.x +
            cosine * vector.y
    };
}

wxPoint PointAlong(
    const wxPoint& origin,
    const Vector2& direction,
    double distance
)
{
    return wxPoint(
        static_cast<int>(
            std::lround(
                static_cast<double>(origin.x) +
                direction.x * distance
            )
        ),
        static_cast<int>(
            std::lround(
                static_cast<double>(origin.y) +
                direction.y * distance
            )
        )
    );
}

wxPoint OffsetPoint(
    const wxPoint& origin,
    const Vector2& direction,
    double distance
)
{
    return PointAlong(
        origin,
        direction,
        distance
    );
}

bool BuildTrueNorthDirection(
    PlugIn_ViewPort& vp,
    const MagneticVariationEntry& entry,
    const wxPoint& centerPixel,
    Vector2& direction
)
{

    const std::array<double, 4> sampleDeltas = {
        0.02,
        0.10,
        0.50,
        1.00
    };

    for (double delta : sampleDeltas) {
        bool sampleIsNorth = true;

        double sampleLatitude =
            entry.lat + delta;

        if (sampleLatitude > 89.999) {
            sampleLatitude =
                entry.lat - delta;

            sampleIsNorth = false;
        }

        if (sampleLatitude < -89.999 ||
            sampleLatitude > 89.999) {

            continue;
        }

        wxPoint samplePixel;

        GetCanvasPixLL(
            &vp,
            &samplePixel,
            sampleLatitude,
            entry.lon
        );

        Vector2 candidate{
            static_cast<double>(
                samplePixel.x - centerPixel.x
            ),
            static_cast<double>(
                samplePixel.y - centerPixel.y
            )
        };

        if (!sampleIsNorth) {
            candidate.x = -candidate.x;
            candidate.y = -candidate.y;
        }

        if (Length(candidate) < 1.0) {
            continue;
        }

        if (!Normalize(candidate)) {
            continue;
        }

        direction = candidate;
        return true;
    }

    return false;
}

wxString FormatVariationAngle(
    double angleDeg
)
{
    const double absoluteAngle =
        std::fabs(angleDeg);

    int degrees =
        static_cast<int>(
            std::floor(absoluteAngle)
        );

    int minutes =
        static_cast<int>(
            std::lround(
                (absoluteAngle -
                 static_cast<double>(degrees)) *
                60.0
            )
        );

    if (minutes >= 60) {
        ++degrees;
        minutes = 0;
    }

    if (absoluteAngle < 0.000001) {
        return wxString::Format(
            wxString::FromUTF8(
                "%d°%02d′"
            ),
            degrees,
            minutes
        );
    }

    const wxString direction =
        angleDeg >= 0.0
            ? wxString::FromUTF8("E")
            : wxString::FromUTF8("W");

    return wxString::Format(
        wxString::FromUTF8(
            "%d°%02d′ %s"
        ),
        degrees,
        minutes,
        direction.c_str()
    );
}

wxString FormatAnnualChange(
    double annualChangeDeg
)
{
    const int minutes =
        static_cast<int>(
            std::lround(
                std::fabs(
                    annualChangeDeg
                ) * 60.0
            )
        );

    if (minutes == 0) {
        return wxString::FromUTF8(
            "0′/year"
        );
    }

    const wxString direction =
        annualChangeDeg >= 0.0
            ? wxString::FromUTF8("E")
            : wxString::FromUTF8("W");

    return wxString::Format(
        wxString::FromUTF8(
            "%d′ %s/year"
        ),
        minutes,
        direction.c_str()
    );
}

wxString BuildInfoText(
    const MagneticVariationEntry& entry
)
{
    const wxString variation =
        FormatVariationAngle(
            entry.baseDeg
        );

    const wxString annualChange =
        FormatAnnualChange(
            entry.annualChangeDeg
        );

    return wxString::Format(
        wxString::FromUTF8(
            "VAR %s (%d)\n"
            "%s"
        ),
        variation.c_str(),
        entry.baseYear,
        annualChange.c_str()
    );
}

void DrawFilledCircle(
    const wxPoint& center,
    double radius,
    int segments
)
{
    glBegin(GL_TRIANGLE_FAN);

    glVertex2d(
        static_cast<double>(center.x),
        static_cast<double>(center.y)
    );

    for (int index = 0;
         index <= segments;
         ++index) {

        const double angle =
            2.0 * kPi *
            static_cast<double>(index) /
            static_cast<double>(segments);

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

void DrawCircleOutline(
    const wxPoint& center,
    double radius,
    int segments
)
{
    glBegin(GL_LINE_LOOP);

    for (int index = 0;
         index < segments;
         ++index) {

        const double angle =
            2.0 * kPi *
            static_cast<double>(index) /
            static_cast<double>(segments);

        glVertex2d(
            static_cast<double>(center.x) +
                std::cos(angle) * radius,
            static_cast<double>(center.y) +
                std::sin(angle) * radius
        );
    }

    glEnd();
}

void DrawCompassTicks(
    const wxPoint& center,
    const Vector2& trueNorth,
    double radius,
    double scale
)
{
    glBegin(GL_LINES);

    for (int index = 0;
         index < 12;
         ++index) {

        const double angle =
            static_cast<double>(index) *
            30.0;

        const Vector2 direction =
            RotateClockwiseScreen(
                trueNorth,
                angle
            );

        const bool cardinal =
            index % 3 == 0;

        const double tickLength =
            (cardinal ? 8.0 : 4.0) *
            scale;

        const wxPoint outer =
            PointAlong(
                center,
                direction,
                radius
            );

        const wxPoint inner =
            PointAlong(
                center,
                direction,
                radius - tickLength
            );

        glVertex2d(
            static_cast<double>(inner.x),
            static_cast<double>(inner.y)
        );

        glVertex2d(
            static_cast<double>(outer.x),
            static_cast<double>(outer.y)
        );
    }

    glEnd();
}

void DrawArrow(
    const wxPoint& center,
    const Vector2& direction,
    double length,
    double arrowSize
)
{
    const wxPoint tip =
        PointAlong(
            center,
            direction,
            length
        );

    const wxPoint arrowBase =
        PointAlong(
            tip,
            direction,
            -arrowSize
        );

    const Vector2 perpendicular{
        -direction.y,
        direction.x
    };

    const wxPoint left =
        OffsetPoint(
            arrowBase,
            perpendicular,
            arrowSize * 0.45
        );

    const wxPoint right =
        OffsetPoint(
            arrowBase,
            perpendicular,
            -arrowSize * 0.45
        );

    glBegin(GL_LINES);

    glVertex2d(
        static_cast<double>(center.x),
        static_cast<double>(center.y)
    );

    glVertex2d(
        static_cast<double>(tip.x),
        static_cast<double>(tip.y)
    );

    glEnd();

    glBegin(GL_TRIANGLES);

    glVertex2d(
        static_cast<double>(tip.x),
        static_cast<double>(tip.y)
    );

    glVertex2d(
        static_cast<double>(left.x),
        static_cast<double>(left.y)
    );

    glVertex2d(
        static_cast<double>(right.x),
        static_cast<double>(right.y)
    );

    glEnd();
}

void DrawVariationArc(
    const wxPoint& center,
    const Vector2& trueNorth,
    double variationDeg,
    double radius
)
{
    if (std::fabs(variationDeg) <
        0.05) {

        return;
    }

    const int segments =
        std::max(
            3,
            static_cast<int>(
                std::ceil(
                    std::fabs(
                        variationDeg
                    ) / 2.0
                )
            )
        );

    glBegin(GL_LINE_STRIP);

    for (int index = 0;
         index <= segments;
         ++index) {

        const double ratio =
            static_cast<double>(index) /
            static_cast<double>(segments);

        const Vector2 direction =
            RotateClockwiseScreen(
                trueNorth,
                variationDeg * ratio
            );

        const wxPoint point =
            PointAlong(
                center,
                direction,
                radius
            );

        glVertex2d(
            static_cast<double>(point.x),
            static_cast<double>(point.y)
        );
    }

    glEnd();
}

void RenderEntry(
    const PlugIn_ViewPort& vp,
    const MagneticVariationEntry& entry,
    double scale
)
{
    if (!entry.isValid ||
        !std::isfinite(entry.baseDeg) ||
        !std::isfinite(entry.annualChangeDeg) ||
        !std::isfinite(entry.lat) ||
        !std::isfinite(entry.lon)) {

        return;
    }

    PlugIn_ViewPort mutableVp =
        vp;

    wxPoint centerPixel;

    GetCanvasPixLL(
        &mutableVp,
        &centerPixel,
        entry.lat,
        entry.lon
    );

    if (centerPixel.x < 0 ||
        centerPixel.y < 0 ||
        centerPixel.x > vp.pix_width ||
        centerPixel.y > vp.pix_height) {

        return;
    }

    Vector2 trueNorth;

    if (!BuildTrueNorthDirection(
            mutableVp,
            entry,
            centerPixel,
            trueNorth
        )) {

        return;
    }

    const Vector2 magneticNorth =
        RotateClockwiseScreen(
            trueNorth,
            entry.baseDeg
        );

    const double effectiveScale =
        ClampValue(
            scale,
            1.0,
            1.5
        );

    const double radius =
        35.0 * effectiveScale;

    const double trueArrowLength =
        radius - 11.0 * effectiveScale;

    const double magneticArrowLength =
        radius - 17.0 * effectiveScale;

    const double arrowSize =
        8.0 * effectiveScale;

    const wxColour outlineColor(
        235,
        235,
        225
    );

    const wxColour magneticColor(
        238,
        170,
        72
    );

    const wxColour darkColor(
        20,
        24,
        30
    );

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_LINE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_CURRENT_BIT
    );

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDisable(GL_TEXTURE_2D);

    glColor4ub(
        18,
        22,
        28,
        6
    );

    DrawFilledCircle(
        centerPixel,
        radius,
        72
    );

    glLineWidth(
        static_cast<GLfloat>(
            0.8 * effectiveScale
        )
    );

    glColor4ub(
        outlineColor.Red(),
        outlineColor.Green(),
        outlineColor.Blue(),
        220
    );

    DrawCircleOutline(
        centerPixel,
        radius,
        72
    );

    DrawCompassTicks(
        centerPixel,
        trueNorth,
        radius,
        effectiveScale
    );

    glLineWidth(
        static_cast<GLfloat>(
            1.15 * effectiveScale
        )
    );

    glColor4ub(
        outlineColor.Red(),
        outlineColor.Green(),
        outlineColor.Blue(),
        245
    );

    DrawArrow(
        centerPixel,
        trueNorth,
        trueArrowLength,
        arrowSize
    );

    glLineWidth(
        static_cast<GLfloat>(
            1.5 * effectiveScale
        )
    );

    glColor4ub(
        magneticColor.Red(),
        magneticColor.Green(),
        magneticColor.Blue(),
        245
    );

    DrawArrow(
        centerPixel,
        magneticNorth,
        magneticArrowLength,
        arrowSize * 0.90
    );

    glLineWidth(
        static_cast<GLfloat>(
            1.5 * effectiveScale
        )
    );

    DrawVariationArc(
        centerPixel,
        trueNorth,
        entry.baseDeg,
        radius * 0.42
    );

    glColor4ub(
        outlineColor.Red(),
        outlineColor.Green(),
        outlineColor.Blue(),
        245
    );

    DrawFilledCircle(
        centerPixel,
        2.8 * effectiveScale,
        20
    );

    glPopAttrib();

    const double labelScale =
        ClampValue(
            scale * 0.70,
            0.82,
            1.05
        );

    const wxPoint northLabelAnchor =
        PointAlong(
            centerPixel,
            trueNorth,
            radius +
                9.0 * effectiveScale
        );

    GlLabelRenderer::DrawLabelGL(
        northLabelAnchor,
        wxString::FromUTF8("N"),
        labelScale,
        darkColor,
        0,
        0,
        LabelHorizontalAlign::Center,
        LabelVerticalAlign::Center,
        false,
        outlineColor
    );

    wxPoint magneticLabelAnchor =
        PointAlong(
            centerPixel,
            magneticNorth,
            magneticArrowLength
        );

    Vector2 magneticPerpendicular{
        -magneticNorth.y,
        magneticNorth.x
    };

    const double labelSide =
        entry.baseDeg >= 0.0
            ? 1.0
            : -1.0;

    magneticLabelAnchor =
        OffsetPoint(
            magneticLabelAnchor,
            magneticPerpendicular,
            labelSide *
                9.0 *
                effectiveScale
        );

    GlLabelRenderer::DrawLabelGL(
        magneticLabelAnchor,
        wxString::FromUTF8("M"),
        labelScale,
        darkColor,
        0,
        0,
        LabelHorizontalAlign::Center,
        LabelVerticalAlign::Center,
        false,
        magneticColor
    );

    const wxPoint infoAnchor(
        centerPixel.x,
        static_cast<int>(
            std::lround(
                static_cast<double>(
                    centerPixel.y
                ) +
                radius +
                8.0 * effectiveScale
            )
        )
    );

    const wxString infoText =
        BuildInfoText(entry);

    wxRect infoRect =
        GlLabelRenderer::MeasureLabelRect(
            infoAnchor,
            infoText,
            labelScale,
            0,
            0,
            LabelHorizontalAlign::Center,
            LabelVerticalAlign::Top
        );

    infoRect.Inflate(
        static_cast<int>(
            std::lround(
                2.0 * effectiveScale
            )
        )
    );

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_CURRENT_BIT
    );

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDisable(GL_TEXTURE_2D);

    glColor4ub(
        242,
        240,
        222,
        155
    );

    glBegin(GL_QUADS);

        glVertex2d(
            infoRect.GetLeft(),
            infoRect.GetTop()
        );

        glVertex2d(
            infoRect.GetRight(),
            infoRect.GetTop()
        );

        glVertex2d(
            infoRect.GetRight(),
            infoRect.GetBottom()
        );

        glVertex2d(
            infoRect.GetLeft(),
            infoRect.GetBottom()
        );

    glEnd();

    glPopAttrib();

    GlLabelRenderer::DrawLabelGL(
        infoAnchor,
        infoText,
        labelScale,
        darkColor,
        0,
        0,
        LabelHorizontalAlign::Center,
        LabelVerticalAlign::Top,
        false,
        darkColor
    );
}

}

void MagneticVariationRoseRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const TaskNavigationData& navigationData,
    double scale
)
{

    for (const MagneticVariationEntry& entry :
         navigationData.magneticVariationList) {

        if (!entry.isValid) {
            continue;
        }

        RenderEntry(
            vp,
            entry,
            scale
        );

    }
}

}
