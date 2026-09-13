#include "taskcreator/TaskCreatorPreviewRenderer.h"
#include <vector>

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

namespace taskcreator {
namespace {

void DrawPositionMarkerGL(
    const wxPoint& point,
    double scale,
    bool isSelected
)
{
    const double radius =
        isSelected
            ? std::max(
                  7.0,
                  9.0 * scale
              )
            : std::max(
                  5.0,
                  6.0 * scale
              );

    constexpr int segmentCount = 24;

    if (isSelected) {
        glColor4ub(
            255,
            190,
            40,
            255
        );
    } else {
        glColor4ub(
            40,
            190,
            255,
            240
        );
    }

    glLineWidth(
        static_cast<GLfloat>(
            isSelected
                ? std::max(
                      2.0,
                      3.0 * scale
                  )
                : std::max(
                      1.5,
                      2.0 * scale
                  )
        )
    );

    glBegin(GL_LINE_LOOP);

    for (int index = 0;
         index < segmentCount;
         ++index) {

        const double angle =
            2.0 *
            3.14159265358979323846 *
            static_cast<double>(index) /
            static_cast<double>(segmentCount);

        glVertex2d(
            static_cast<double>(point.x) +
                radius * std::cos(angle),
            static_cast<double>(point.y) +
                radius * std::sin(angle)
        );
    }

    glEnd();

    glBegin(GL_LINES);

    glVertex2d(
        static_cast<double>(point.x) - radius,
        static_cast<double>(point.y)
    );

    glVertex2d(
        static_cast<double>(point.x) + radius,
        static_cast<double>(point.y)
    );

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) - radius
    );

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) + radius
    );

    glEnd();
}

void DrawPoiMarkerGL(
    const wxPoint& point,
    double scale,
    bool isSelected
)
{
    const double radius =
        isSelected
            ? std::max(
                  8.0,
                  10.0 * scale
              )
            : std::max(
                  6.0,
                  7.0 * scale
              );

    if (isSelected) {
        glColor4ub(
            255,
            190,
            40,
            255
        );
    } else {
        glColor4ub(
            220,
            90,
            220,
            240
        );
    }

    glLineWidth(
        static_cast<GLfloat>(
            isSelected
                ? std::max(
                      2.0,
                      3.0 * scale
                  )
                : std::max(
                      1.5,
                      2.0 * scale
                  )
        )
    );

    glBegin(GL_LINE_LOOP);

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) - radius
    );

    glVertex2d(
        static_cast<double>(point.x) + radius,
        static_cast<double>(point.y)
    );

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) + radius
    );

    glVertex2d(
        static_cast<double>(point.x) - radius,
        static_cast<double>(point.y)
    );

    glEnd();

    const double crossRadius =
        radius * 0.45;

    glBegin(GL_LINES);

    glVertex2d(
        static_cast<double>(point.x) -
            crossRadius,
        static_cast<double>(point.y)
    );

    glVertex2d(
        static_cast<double>(point.x) +
            crossRadius,
        static_cast<double>(point.y)
    );

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) -
            crossRadius
    );

    glVertex2d(
        static_cast<double>(point.x),
        static_cast<double>(point.y) +
            crossRadius
    );

    glEnd();
}

void DrawLegDirectionArrowGL(
    const wxPoint& fromPoint,
    const wxPoint& toPoint,
    double scale,
    bool isSelected
)
{
    const double dx =
        static_cast<double>(
            toPoint.x - fromPoint.x
        );

    const double dy =
        static_cast<double>(
            toPoint.y - fromPoint.y
        );

    const double length =
        std::sqrt(
            dx * dx +
            dy * dy
        );

    const double arrowLength =
        std::max(
            8.0,
            10.0 * scale
        );

    const double arrowHalfWidth =
        std::max(
            4.0,
            5.0 * scale
        );

    if (length < arrowLength * 2.5) {
        return;
    }

    const double ux =
        dx / length;

    const double uy =
        dy / length;

    const double px =
        -uy;

    const double py =
        ux;

    const double positionAlongLeg =
        0.58;

    const double tipX =
        static_cast<double>(
            fromPoint.x
        ) +
        dx * positionAlongLeg;

    const double tipY =
        static_cast<double>(
            fromPoint.y
        ) +
        dy * positionAlongLeg;

    const double baseX =
        tipX -
        ux * arrowLength;

    const double baseY =
        tipY -
        uy * arrowLength;

    const double leftX =
        baseX +
        px * arrowHalfWidth;

    const double leftY =
        baseY +
        py * arrowHalfWidth;

    const double rightX =
        baseX -
        px * arrowHalfWidth;

    const double rightY =
        baseY -
        py * arrowHalfWidth;

    if (isSelected) {
        glColor4ub(
            255,
            190,
            40,
            255
        );
    } else {
        glColor4ub(
            40,
            170,
            235,
            230
        );
    }

    glLineWidth(
        static_cast<GLfloat>(
            isSelected
                ? std::max(
                      2.0,
                      3.0 * scale
                  )
                : std::max(
                      1.5,
                      2.0 * scale
                  )
        )
    );

    glBegin(GL_LINES);

    glVertex2d(
        leftX,
        leftY
    );

    glVertex2d(
        tipX,
        tipY
    );

    glVertex2d(
        rightX,
        rightY
    );

    glVertex2d(
        tipX,
        tipY
    );

    glEnd();
}

}

void TaskCreatorPreviewRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const task::TaskDefinition& definition,
    const std::string& selectedPositionId,
    const std::string& selectedLegId,
    const std::string& selectedPoiId,
    double scale
)
{
    PlugIn_ViewPort mutableViewport = vp;

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        if (!leg.isValid) {
            continue;
        }

        const task::SolutionPosition* fromPosition =
            definition.solution.FindPositionById(
                leg.fromPositionId
            );

        const task::SolutionPosition* toPosition =
            definition.solution.FindPositionById(
                leg.toPositionId
            );

        if (!fromPosition || !toPosition) {
            continue;
        }

        if (
            !std::isfinite(
                fromPosition->point.lat
            ) ||
            !std::isfinite(
                fromPosition->point.lon
            ) ||
            !std::isfinite(
                toPosition->point.lat
            ) ||
            !std::isfinite(
                toPosition->point.lon
            )
        ) {
            continue;
        }

        wxPoint fromPixel;
        wxPoint toPixel;

        GetCanvasPixLL(
            &mutableViewport,
            &fromPixel,
            fromPosition->point.lat,
            fromPosition->point.lon
        );

        GetCanvasPixLL(
            &mutableViewport,
            &toPixel,
            toPosition->point.lat,
            toPosition->point.lon
        );

        const bool isSelected =
            !selectedLegId.empty() &&
            leg.id == selectedLegId;

        if (isSelected) {
            glColor4ub(
                255,
                190,
                40,
                255
            );
        } else {
            glColor4ub(
                40,
                170,
                235,
                210
            );
        }

        glLineWidth(
            static_cast<GLfloat>(
                isSelected
                    ? std::max(
                          2.5,
                          4.0 * scale
                      )
                    : std::max(
                          1.5,
                          2.0 * scale
                      )
            )
        );

        glBegin(GL_LINES);

        glVertex2d(
            static_cast<double>(
                fromPixel.x
            ),
            static_cast<double>(
                fromPixel.y
            )
        );

        glVertex2d(
            static_cast<double>(
                toPixel.x
            ),
            static_cast<double>(
                toPixel.y
            )
        );

        glEnd();

        DrawLegDirectionArrowGL(
            fromPixel,
            toPixel,
            scale,
            isSelected
        );
    }

    enum class PreviewLabelKind {
        Poi,
        Position
    };

    struct PreviewLabelItem {
        PreviewLabelKind kind =
            PreviewLabelKind::Poi;

        wxPoint pixel;
        wxString label;

        bool selected = false;
    };

    std::vector<PreviewLabelItem>
        previewLabels;

    for (const task::TaskPoi& poi :
         definition.pois) {

        if (!poi.isValid ||
            !std::isfinite(poi.point.lat) ||
            !std::isfinite(poi.point.lon)) {

            continue;
        }

        wxPoint pixel;

        GetCanvasPixLL(
            &mutableViewport,
            &pixel,
            poi.point.lat,
            poi.point.lon
        );

        const bool isSelected =
            !selectedPoiId.empty() &&
            poi.id ==
                selectedPoiId;

        DrawPoiMarkerGL(
            pixel,
            scale,
            isSelected
        );

        wxString label =
            wxString::FromUTF8(
                poi.name.c_str()
            );

        if (label.IsEmpty()) {
            label =
                wxString::FromUTF8(
                    poi.id.c_str()
                );
        }

        PreviewLabelItem item;

        item.kind =
            PreviewLabelKind::Poi;

        item.pixel =
            pixel;

        item.label =
            label;

        item.selected =
            isSelected;

        previewLabels.push_back(
            item
        );
    }

    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        if (!position.isValid ||
            !std::isfinite(position.point.lat) ||
            !std::isfinite(position.point.lon)) {

            continue;
        }

        wxPoint pixel;

        GetCanvasPixLL(
            &mutableViewport,
            &pixel,
            position.point.lat,
            position.point.lon
        );

        const bool isSelected =
            !selectedPositionId.empty() &&
            position.id ==
                selectedPositionId;

        DrawPositionMarkerGL(
            pixel,
            scale,
            isSelected
        );

        wxString label =
            position.label;

        if (label.IsEmpty()) {
            label =
                wxString::FromUTF8(
                    position.id.c_str()
                );
        }

        PreviewLabelItem item;

        item.kind =
            PreviewLabelKind::Position;

        item.pixel =
            pixel;

        item.label =
            label;

        item.selected =
            isSelected;

        previewLabels.push_back(
            item
        );
    }

    std::vector<wxRect>
        occupiedLabelRects;

    const int markerClearance =
        std::max(
            6,
            static_cast<int>(
                std::lround(
                    8.0 * scale
                )
            )
        );

    for (const PreviewLabelItem& item :
         previewLabels) {

        occupiedLabelRects.emplace_back(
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
        mutableViewport.pix_width,
        mutableViewport.pix_height
    );

    for (int pass = 0;
         pass < 2;
         ++pass) {

        const bool selectedPass =
            pass == 0;

        for (const PreviewLabelItem& item :
             previewLabels) {

            if (item.selected !=
                selectedPass) {

                continue;
            }

            task::LabelPlacement placement;

            const bool placed =
                task::GlLabelRenderer::
                    FindNonOverlappingPlacement(
                        item.pixel,
                        item.label,
                        scale,
                        viewportRect,
                        occupiedLabelRects,
                        placement,
                        item.selected
                    );

            if (!placed) {

                continue;
            }

            wxColour borderColor;

            if (item.selected) {
                borderColor =
                    wxColour(
                        255,
                        190,
                        40
                    );
            } else if (
                item.kind ==
                PreviewLabelKind::Poi
            ) {
                borderColor =
                    wxColour(
                        220,
                        90,
                        220
                    );
            } else {
                borderColor =
                    wxColour(
                        40,
                        190,
                        255
                    );
            }

            task::GlLabelRenderer::DrawLabelGL(
                item.pixel,
                item.label,
                scale,
                borderColor,
                placement.offsetX,
                placement.offsetY,
                placement.horizontalAlign,
                placement.verticalAlign,
                true
            );

            occupiedLabelRects.push_back(
                placement.occupiedRect
            );
        }
    }

}

}
