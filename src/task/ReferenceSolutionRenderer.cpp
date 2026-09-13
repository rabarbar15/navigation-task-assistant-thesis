#include "task/ReferenceSolutionRenderer.h"
#include "task/ReferenceSolutionSelection.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

namespace task {
namespace {

constexpr double kPi =
    3.14159265358979323846;

void DrawCircleGL(
    const wxPoint& point,
    double scale
)
{
    const double radius =
        std::max(
            4.0,
            5.0 * scale
        );

    constexpr int segments = 24;

    glBegin(GL_LINE_LOOP);

    for (int i = 0; i < segments; ++i) {
        const double angle =
            2.0 *
            kPi *
            static_cast<double>(i) /
            static_cast<double>(segments);

        glVertex2d(
            static_cast<double>(point.x) +
                radius * std::cos(angle),
            static_cast<double>(point.y) +
                radius * std::sin(angle)
        );
    }

    glEnd();
}

void DrawDashedLineGL(
    const wxPoint& start,
    const wxPoint& end,
    double scale
)
{
    const double dx =
        static_cast<double>(
            end.x - start.x
        );

    const double dy =
        static_cast<double>(
            end.y - start.y
        );

    const double length =
        std::hypot(dx, dy);

    if (length <= 0.0) {
        return;
    }

    const double dashLength =
        std::max(
            8.0,
            10.0 * scale
        );

    const double gapLength =
        std::max(
            5.0,
            7.0 * scale
        );

    const double segmentLength =
        dashLength + gapLength;

    glBegin(GL_LINES);

    for (
        double distance = 0.0;
        distance < length;
        distance += segmentLength
    ) {
        const double dashEnd =
            std::min(
                distance + dashLength,
                length
            );

        const double t0 =
            distance / length;

        const double t1 =
            dashEnd / length;

        glVertex2d(
            static_cast<double>(start.x) +
                dx * t0,
            static_cast<double>(start.y) +
                dy * t0
        );

        glVertex2d(
            static_cast<double>(start.x) +
                dx * t1,
            static_cast<double>(start.y) +
                dy * t1
        );
    }

    glEnd();
}

}

void ReferenceSolutionRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const TaskDefinition& definition,
    double scale
)
{
    const TaskSolution& solution =
        definition.solution;
    const ReferenceSolutionSelection selection =
        BuildReferenceSolutionSelection(
            definition
        );

    if (selection.Empty()) {
        return;
    }

    PlugIn_ViewPort mutableVp = vp;

    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_LINE_BIT |
        GL_CURRENT_BIT
    );

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    const float lineWidth =
        std::max(
            1.5f,
            static_cast<float>(
                2.5 * scale
            )
        );

    glLineWidth(lineWidth);

    glColor4ub(
        255,
        165,
        40,
        235
    );

    for (
        const std::string& legId :
        selection.legIds
    ) {
        const SolutionLeg* leg =
            solution.FindLegById(
                legId
            );

        if (!leg || !leg->isValid) {
            continue;
        }

        const SolutionPosition* start =
            solution.FindPositionById(
                leg->fromPositionId
            );

        const SolutionPosition* end =
            solution.FindPositionById(
                leg->toPositionId
            );

        if (
            !start ||
            !end ||
            !start->isValid ||
            !end->isValid
        ) {
            continue;
        }

        wxPoint startPixel;
        wxPoint endPixel;

        GetCanvasPixLL(
            &mutableVp,
            &startPixel,
            start->point.lat,
            start->point.lon
        );

        GetCanvasPixLL(
            &mutableVp,
            &endPixel,
            end->point.lat,
            end->point.lon
        );

        DrawDashedLineGL(
            startPixel,
            endPixel,
            scale
        );
    }

    for (
        const std::string& positionId :
        selection.positionIds
    ) {
        const SolutionPosition* position =
            solution.FindPositionById(
                positionId
            );

        if (!position || !position->isValid) {
            continue;
        }

        wxPoint pixel;

        GetCanvasPixLL(
            &mutableVp,
            &pixel,
            position->point.lat,
            position->point.lon
        );

        DrawCircleGL(
            pixel,
            scale
        );
    }

    glPopAttrib();
}

}
