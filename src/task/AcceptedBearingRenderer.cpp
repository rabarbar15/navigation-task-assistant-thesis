#include "task/AcceptedBearingRenderer.h"

#include "navigation/NavigationEngine.h"
#include "tool/render/GlLabelRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>
#include <vector>

namespace task {
namespace {

constexpr double kDisplayLengthNm = 60.0;

struct BearingLabel {
    wxPoint anchor;
    wxString text;
};

bool IsFiniteObservation(
    const BearingObservation& observation
)
{
    return
        observation.isValid &&
        std::isfinite(observation.origin.lat) &&
        std::isfinite(observation.origin.lon) &&
        std::isfinite(
            observation.observedBearingDeg
        ) &&
        std::isfinite(
            observation.lineCourseDeg
        );
}

void DrawOriginCrossGL(
    const wxPoint& origin,
    double scale
)
{
    const double crossSize =
        std::max(
            5.0,
            5.0 * scale
        );

    glLineWidth(
        std::max(
            1.0f,
            static_cast<float>(scale)
        )
    );

    glBegin(GL_LINES);

    glVertex2d(
        origin.x - crossSize,
        origin.y
    );

    glVertex2d(
        origin.x + crossSize,
        origin.y
    );

    glVertex2d(
        origin.x,
        origin.y - crossSize
    );

    glVertex2d(
        origin.x,
        origin.y + crossSize
    );

    glEnd();
}

wxPoint CalculateLabelAnchor(
    const wxPoint& origin,
    const wxPoint& end,
    double scale
)
{
    const double deltaX =
        static_cast<double>(
            end.x - origin.x
        );

    const double deltaY =
        static_cast<double>(
            end.y - origin.y
        );

    const double pixelLength =
        std::hypot(
            deltaX,
            deltaY
        );

    wxPoint anchor =
        origin;

    if (pixelLength <= 1.0) {
        return anchor;
    }

    const double labelDistance =
        std::min(
            pixelLength * 0.45,
            90.0 * scale
        );

    anchor.x +=
        static_cast<int>(
            std::lround(
                deltaX /
                pixelLength *
                labelDistance
            )
        );

    anchor.y +=
        static_cast<int>(
            std::lround(
                deltaY /
                pixelLength *
                labelDistance
            )
        );

    return anchor;
}

wxString BuildBearingLabel(
    const BearingObservation& observation
)
{
    return wxString::Format(
        wxString::FromUTF8("Bearing: %03.0f°\nLine: %03.0f°"),
        observation.observedBearingDeg,
        observation.lineCourseDeg
    );
}

}

void AcceptedBearingRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const std::map<
        std::string,
        BearingObservation
    >& observations,
    double scale,
    bool showLabels
)
{
    if (observations.empty()) {
        return;
    }

    if (!std::isfinite(scale) ||
        scale <= 0.0) {

        scale = 1.0;
    }

    PlugIn_ViewPort mutableViewport =
        vp;

    std::vector<BearingLabel> labels;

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

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    for (const auto& entry : observations) {
        const BearingObservation& observation =
            entry.second;

        if (!IsFiniteObservation(
                observation
            )) {

            continue;
        }

        const GeoPoint end =
            NavigationEngine::
                ProjectRhumbPosition(
                    observation.origin,
                    observation.lineCourseDeg,
                    kDisplayLengthNm
                );

        wxPoint originPixel;
        wxPoint endPixel;

        GetCanvasPixLL(
            &mutableViewport,
            &originPixel,
            observation.origin.lat,
            observation.origin.lon
        );

        GetCanvasPixLL(
            &mutableViewport,
            &endPixel,
            end.lat,
            end.lon
        );

        glColor4ub(
            65,
            20,
            70,
            205
        );

        glLineWidth(
            std::max(
                3.0f,
                static_cast<float>(
                    2.4 * scale
                )
            )
        );

        glBegin(GL_LINES);

        glVertex2i(
            originPixel.x,
            originPixel.y
        );

        glVertex2i(
            endPixel.x,
            endPixel.y
        );

        glEnd();

        glColor4ub(
            220,
            65,
            195,
            220
        );

        glLineWidth(
            std::max(
                1.5f,
                static_cast<float>(
                    1.15 * scale
                )
            )
        );

        glBegin(GL_LINES);

        glVertex2i(
            originPixel.x,
            originPixel.y
        );

        glVertex2i(
            endPixel.x,
            endPixel.y
        );

        glEnd();

        glColor4ub(
            235,
            70,
            205,
            245
        );

        DrawOriginCrossGL(
            originPixel,
            scale
        );

        if (showLabels) {
            BearingLabel label;

            label.anchor =
                CalculateLabelAnchor(
                    originPixel,
                    endPixel,
                    scale
                );

            label.text =
                BuildBearingLabel(
                    observation
                );

            labels.push_back(label);
        }
    }

    glPopAttrib();

    for (const BearingLabel& label :
         labels) {

        GlLabelRenderer::DrawLabelGL(
            label.anchor,
            label.text,
            scale,
            wxColour(90, 25, 95),
            7,
            -7,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Bottom,
            true,
            wxColour(20, 20, 20)
        );
    }
}

}
