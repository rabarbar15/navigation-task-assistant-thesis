#include "task/PoiRenderer.h"

#include "tool/render/GlLabelRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <cmath>

#include <wx/colour.h>
#include <wx/gdicmn.h>
#include <wx/string.h>

namespace task {
namespace {

constexpr double kPi =
    3.14159265358979323846;

void DrawCircleGL(
    const wxPoint& point,
    double radius,
    bool filled
)
{
    constexpr int segments = 40;

    if (filled) {
        glBegin(GL_TRIANGLE_FAN);

        glVertex2d(
            point.x,
            point.y
        );

        for (
            int index = 0;
            index <= segments;
            ++index
        ) {
            const double angle =
                2.0 *
                kPi *
                static_cast<double>(index) /
                static_cast<double>(segments);

            glVertex2d(
                point.x +
                    std::cos(angle) *
                    radius,
                point.y +
                    std::sin(angle) *
                    radius
            );
        }

        glEnd();
        return;
    }

    glBegin(GL_LINE_LOOP);

    for (
        int index = 0;
        index < segments;
        ++index
    ) {
        const double angle =
            2.0 *
            kPi *
            static_cast<double>(index) /
            static_cast<double>(segments);

        glVertex2d(
            point.x +
                std::cos(angle) *
                radius,
            point.y +
                std::sin(angle) *
                radius
        );
    }

    glEnd();
}

void DrawPoiMarkerGL(
    const wxPoint& point,
    double scale,
    bool highlighted
)
{
    const double markerRadius =
        std::max(
            5.0,
            5.5 * scale
        );

    if (highlighted) {
        glLineWidth(
            static_cast<float>(
                std::max(
                    2.0,
                    2.0 * scale
                )
            )
        );

        glColor4ub(
            255,
            120,
            20,
            230
        );

        DrawCircleGL(
            point,
            markerRadius * 2.4,
            false
        );

        glColor4ub(
            255,
            190,
            40,
            160
        );

        DrawCircleGL(
            point,
            markerRadius * 1.8,
            false
        );
    }

    glColor4ub(
        20,
        25,
        30,
        235
    );

    DrawCircleGL(
        point,
        markerRadius + 2.0 * scale,
        true
    );

    glColor4ub(
        highlighted ? 255 : 245,
        highlighted ? 145 : 205,
        highlighted ? 25 : 45,
        255
    );

    DrawCircleGL(
        point,
        markerRadius,
        true
    );

    glLineWidth(
        static_cast<float>(
            std::max(
                1.0,
                1.3 * scale
            )
        )
    );

    glColor4ub(
        30,
        30,
        30,
        255
    );

    glBegin(GL_LINES);

    glVertex2d(
        point.x - markerRadius * 0.65,
        point.y
    );

    glVertex2d(
        point.x + markerRadius * 0.65,
        point.y
    );

    glVertex2d(
        point.x,
        point.y - markerRadius * 0.65
    );

    glVertex2d(
        point.x,
        point.y + markerRadius * 0.65
    );

    glEnd();
}

wxString BuildPoiLabel(
    const TaskPoi& poi,
    bool teacherMode
)
{
    const wxString name =
        wxString::FromUTF8(
            poi.name.c_str()
        );

    if (!teacherMode) {
        return name;
    }

    const wxString id =
        wxString::FromUTF8(
            poi.id.c_str()
        );

    const wxString type =
        wxString::FromUTF8(
            poi.type.c_str()
        );

    return wxString::Format(
        "%s\n%s | %s",
        name.c_str(),
        id.c_str(),
        type.c_str()
    );
}

bool IsNearViewport(
    const PlugIn_ViewPort& vp,
    const wxPoint& point,
    double margin
)
{
    return
        point.x >= -margin &&
        point.y >= -margin &&
        point.x <=
            static_cast<double>(
                vp.pix_width
            ) + margin &&
        point.y <=
            static_cast<double>(
                vp.pix_height
            ) + margin;
}

}

void PoiRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const std::vector<TaskPoi>& pois,
    const std::string& highlightedPoiId,
    double scale,
    bool teacherMode
)
{
    if (pois.empty()) {
        return;
    }

    if (scale <= 0.0) {
        scale = 1.0;
    }

    PlugIn_ViewPort mutableVp =
        vp;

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

    struct VisiblePoi {
        const TaskPoi* poi = nullptr;
        wxPoint pixel;
        wxString label;
        double labelScale = 1.0;
        bool highlighted = false;
    };

    std::vector<VisiblePoi> visiblePois;

    visiblePois.reserve(
        pois.size()
    );

    for (const TaskPoi& poi :
         pois) {

        if (!poi.isValid) {
            continue;
        }

        wxPoint pixel;

        GetCanvasPixLL(
            &mutableVp,
            &pixel,
            poi.point.lat,
            poi.point.lon
        );

        if (!IsNearViewport(
                vp,
                pixel,
                100.0 * scale
            )) {

            continue;
        }

        const bool highlighted =
            !highlightedPoiId.empty() &&
            poi.id ==
                highlightedPoiId;

        DrawPoiMarkerGL(
            pixel,
            scale,
            highlighted
        );

        VisiblePoi item;

        item.poi =
            &poi;

        item.pixel =
            pixel;

        item.label =
            BuildPoiLabel(
                poi,
                teacherMode
            );

        item.labelScale =
            std::min(
                1.25,
                std::max(
                    0.80,
                    scale * 0.75
                )
            );

        item.highlighted =
            highlighted;

        visiblePois.push_back(
            item
        );
    }

    std::vector<wxRect>
        occupiedRects;

    const int markerClearance =
        std::max(
            6,
            static_cast<int>(
                std::lround(
                    8.0 * scale
                )
            )
        );

    for (const VisiblePoi& item :
         visiblePois) {

        occupiedRects.emplace_back(
            item.pixel.x -
                markerClearance,
            item.pixel.y -
                markerClearance,
            markerClearance * 2,
            markerClearance * 2
        );
    }

    const wxRect viewportRect(
        0,
        0,
        vp.pix_width,
        vp.pix_height
    );

    for (int pass = 0;
         pass < 2;
         ++pass) {

        const bool highlightedPass =
            pass == 0;

        for (const VisiblePoi& item :
             visiblePois) {

            if (item.highlighted !=
                highlightedPass) {

                continue;
            }

            LabelPlacement placement;

            const bool placed =
                GlLabelRenderer::
                    FindNonOverlappingPlacement(
                        item.pixel,
                        item.label,
                        item.labelScale,
                        viewportRect,
                        occupiedRects,
                        placement,
                        item.highlighted
                    );

            if (!placed) {

                continue;
            }

            if (item.highlighted) {
                GlLabelRenderer::DrawLabelGL(
                    item.pixel,
                    item.label,
                    item.labelScale,
                    wxColour(
                        255,
                        125,
                        20
                    ),
                    placement.offsetX,
                    placement.offsetY,
                    placement.horizontalAlign,
                    placement.verticalAlign,
                    true,
                    wxColour(
                        25,
                        25,
                        25
                    )
                );
            } else {

                GlLabelRenderer::DrawLabelGL(
                    item.pixel,
                    item.label,
                    item.labelScale,
                    wxColour(
                        20,
                        20,
                        20
                    ),
                    placement.offsetX + 1,
                    placement.offsetY + 1,
                    placement.horizontalAlign,
                    placement.verticalAlign,
                    false,
                    wxColour(
                        20,
                        20,
                        20
                    )
                );

                GlLabelRenderer::DrawLabelGL(
                    item.pixel,
                    item.label,
                    item.labelScale,
                    wxColour(
                        255,
                        220,
                        80
                    ),
                    placement.offsetX,
                    placement.offsetY,
                    placement.horizontalAlign,
                    placement.verticalAlign,
                    false,
                    wxColour(
                        255,
                        245,
                        205
                    )
                );
            }

            occupiedRects.push_back(
                placement.occupiedRect
            );
        }
    }

    glPopAttrib();
}

}
