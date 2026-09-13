#include "tool/render/GlLabelRenderer.h"

#include <wx/wx.h>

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

int NextPowerOfTwo(int value)
{
    int result = 1;

    while (result < value) {
        result <<= 1;
    }

    return result;
}

}

wxRect GlLabelRenderer::MeasureLabelRect(
    const wxPoint& anchor,
    const wxString& text,
    double scale,
    int offsetX,
    int offsetY,
    LabelHorizontalAlign horizontalAlign,
    LabelVerticalAlign verticalAlign
)
{
    if (text.IsEmpty()) {
        return wxRect(
            anchor.x,
            anchor.y,
            0,
            0
        );
    }

    if (scale <= 0.0) {
        scale = 1.0;
    }

    const int fontSize =
        std::max(
            12,
            static_cast<int>(
                std::lround(
                    11.0 * scale
                )
            )
        );

    const int paddingX =
        static_cast<int>(
            std::lround(
                6.0 * scale
            )
        );

    const int paddingY =
        static_cast<int>(
            std::lround(
                4.0 * scale
            )
        );

    const wxFont labelFont =
        wxFontInfo(fontSize)
            .Family(wxFONTFAMILY_SWISS)
            .Weight(wxFONTWEIGHT_BOLD);

    wxBitmap measureBitmap(1, 1);
    wxMemoryDC measureDc(measureBitmap);

    measureDc.SetFont(labelFont);

    int textW = 0;
    int textH = 0;
    int lineH = 0;

    measureDc.GetMultiLineTextExtent(
        text,
        &textW,
        &textH,
        &lineH
    );

    measureDc.SelectObject(wxNullBitmap);

    const int labelW =
        textW +
        paddingX * 2;

    const int labelH =
        textH +
        paddingY * 2;

    int x =
        anchor.x +
        static_cast<int>(
            std::lround(
                offsetX * scale
            )
        );

    int y =
        anchor.y +
        static_cast<int>(
            std::lround(
                offsetY * scale
            )
        );

    switch (horizontalAlign) {
        case LabelHorizontalAlign::Center:
            x -= labelW / 2;
            break;

        case LabelHorizontalAlign::Right:
            x -= labelW;
            break;

        case LabelHorizontalAlign::Left:
        default:
            break;
    }

    switch (verticalAlign) {
        case LabelVerticalAlign::Center:
            y -= labelH / 2;
            break;

        case LabelVerticalAlign::Bottom:
            y -= labelH;
            break;

        case LabelVerticalAlign::Top:
        default:
            break;
    }

    return wxRect(
        x,
        y,
        labelW,
        labelH
    );
}

bool GlLabelRenderer::FindNonOverlappingPlacement(
    const wxPoint& anchor,
    const wxString& text,
    double scale,
    const wxRect& viewportRect,
    const std::vector<wxRect>& occupiedRects,
    LabelPlacement& placement,
    bool forcePlacement
)
{
    placement = LabelPlacement{};

    if (text.IsEmpty()) {
        return false;
    }

    if (scale <= 0.0) {
        scale = 1.0;
    }

    struct Candidate {
        int offsetX;
        int offsetY;

        LabelHorizontalAlign horizontalAlign;
        LabelVerticalAlign verticalAlign;
    };

    const Candidate candidates[] = {
        {
            14,
            -4,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Center
        },
        {
            -14,
            -4,
            LabelHorizontalAlign::Right,
            LabelVerticalAlign::Center
        },
        {
            0,
            -14,
            LabelHorizontalAlign::Center,
            LabelVerticalAlign::Bottom
        },
        {
            0,
            14,
            LabelHorizontalAlign::Center,
            LabelVerticalAlign::Top
        },
        {
            12,
            -12,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Bottom
        },
        {
            -12,
            -12,
            LabelHorizontalAlign::Right,
            LabelVerticalAlign::Bottom
        },
        {
            12,
            12,
            LabelHorizontalAlign::Left,
            LabelVerticalAlign::Top
        },
        {
            -12,
            12,
            LabelHorizontalAlign::Right,
            LabelVerticalAlign::Top
        }
    };

    const int collisionPadding =
        std::max(
            3,
            static_cast<int>(
                std::lround(
                    3.5 * scale
                )
            )
        );

    const int viewportPadding =
        std::max(
            2,
            static_cast<int>(
                std::lround(
                    3.0 * scale
                )
            )
        );

    wxRect safeViewport =
        viewportRect;

    safeViewport.Deflate(
        viewportPadding,
        viewportPadding
    );

    bool hasForceFallback = false;
    LabelPlacement forceFallback;

    for (const Candidate& candidate :
         candidates) {

        const wxRect labelRect =
            MeasureLabelRect(
                anchor,
                text,
                scale,
                candidate.offsetX,
                candidate.offsetY,
                candidate.horizontalAlign,
                candidate.verticalAlign
            );

        const bool insideViewport =
            labelRect.GetLeft() >=
                safeViewport.GetLeft() &&
            labelRect.GetTop() >=
                safeViewport.GetTop() &&
            labelRect.GetRight() <=
                safeViewport.GetRight() &&
            labelRect.GetBottom() <=
                safeViewport.GetBottom();

        if (!insideViewport) {
            continue;
        }

        wxRect occupiedRect =
            labelRect;

        occupiedRect.Inflate(
            collisionPadding,
            collisionPadding
        );

        bool collision = false;

        for (const wxRect& existing :
             occupiedRects) {

            if (occupiedRect.Intersects(
                    existing
                )) {

                collision = true;
                break;
            }
        }

        if (!collision) {
            placement.offsetX =
                candidate.offsetX;

            placement.offsetY =
                candidate.offsetY;

            placement.horizontalAlign =
                candidate.horizontalAlign;

            placement.verticalAlign =
                candidate.verticalAlign;

            placement.occupiedRect =
                occupiedRect;

            placement.valid = true;

            return true;
        }

        if (forcePlacement &&
            !hasForceFallback) {

            forceFallback.offsetX =
                candidate.offsetX;

            forceFallback.offsetY =
                candidate.offsetY;

            forceFallback.horizontalAlign =
                candidate.horizontalAlign;

            forceFallback.verticalAlign =
                candidate.verticalAlign;

            forceFallback.occupiedRect =
                occupiedRect;

            forceFallback.valid = true;

            hasForceFallback = true;
        }
    }

    if (forcePlacement &&
        hasForceFallback) {

        placement =
            forceFallback;

        return true;
    }

    if (forcePlacement) {
        const Candidate& candidate =
            candidates[0];

        wxRect occupiedRect =
            MeasureLabelRect(
                anchor,
                text,
                scale,
                candidate.offsetX,
                candidate.offsetY,
                candidate.horizontalAlign,
                candidate.verticalAlign
            );

        occupiedRect.Inflate(
            collisionPadding,
            collisionPadding
        );

        placement.offsetX =
            candidate.offsetX;

        placement.offsetY =
            candidate.offsetY;

        placement.horizontalAlign =
            candidate.horizontalAlign;

        placement.verticalAlign =
            candidate.verticalAlign;

        placement.occupiedRect =
            occupiedRect;

        placement.valid = true;

        return true;
    }

    return false;
}

void GlLabelRenderer::DrawLabelGL(
    const wxPoint& anchor,
    const wxString& text,
    double scale,
    const wxColour& borderColor,
    int offsetX,
    int offsetY,
    LabelHorizontalAlign horizontalAlign,
    LabelVerticalAlign verticalAlign,
    bool drawBox,
    const wxColour& textColor
)
{
    if (text.IsEmpty()) {
        return;
    }

    if (scale <= 0.0) {
        scale = 1.0;
    }

    const int fontSize =
        std::max(
            12,
            static_cast<int>(
                std::lround(11.0 * scale)
            )
        );
    const int paddingX = static_cast<int>(std::lround(6.0 * scale));
    const int paddingY = static_cast<int>(std::lround(4.0 * scale));

    const wxFont labelFont =
        wxFontInfo(fontSize)
            .Family(wxFONTFAMILY_SWISS)
            .Weight(wxFONTWEIGHT_BOLD);

    wxBitmap measureBitmap(1, 1);
    wxMemoryDC measureDc(measureBitmap);
    measureDc.SetFont(labelFont);

    int textW = 0;
    int textH = 0;
    int lineH = 0;

    measureDc.GetMultiLineTextExtent(text, &textW, &textH, &lineH);
    measureDc.SelectObject(wxNullBitmap);

    const int labelW = textW + paddingX * 2;
    const int labelH = textH + paddingY * 2;

    const int texW = NextPowerOfTwo(labelW);
    const int texH = NextPowerOfTwo(labelH);

    wxBitmap bitmap(texW, texH, 24);
    wxMemoryDC dc(bitmap);

    dc.SetBackground(wxBrush(wxColour(255, 255, 255)));
    dc.Clear();

    if (drawBox) {
        dc.SetPen(wxPen(
            borderColor,
            std::max(
                1,
                static_cast<int>(std::lround(scale))
            )
        ));

        dc.SetBrush(wxBrush(wxColour(255, 255, 255)));
        dc.DrawRectangle(0, 0, labelW, labelH);

        dc.SetTextForeground(textColor);
    } else {

        dc.SetTextForeground(wxColour(0, 0, 0));
    }
    dc.SetFont(labelFont);

    dc.DrawLabel(
        text,
        wxRect(paddingX, paddingY, textW, textH),
        wxALIGN_LEFT | wxALIGN_TOP
    );

    dc.SelectObject(wxNullBitmap);

    wxImage image = bitmap.ConvertToImage();

    if (!image.IsOk() || !image.GetData()) {
        return;
    }

    std::vector<unsigned char> rgba;

    if (!drawBox) {
        const unsigned char* rgb = image.GetData();

        rgba.resize(
            static_cast<size_t>(texW) *
            static_cast<size_t>(texH) *
            4
        );

        for (int i = 0; i < texW * texH; ++i) {
            const unsigned char red =
                rgb[static_cast<size_t>(i) * 3 + 0];

            const unsigned char green =
                rgb[static_cast<size_t>(i) * 3 + 1];

            const unsigned char blue =
                rgb[static_cast<size_t>(i) * 3 + 2];

            const int brightness =
                (static_cast<int>(red) +
                static_cast<int>(green) +
                static_cast<int>(blue)) / 3;

            const unsigned char alpha =
                static_cast<unsigned char>(255 - brightness);

            rgba[static_cast<size_t>(i) * 4 + 0] =
                textColor.Red();

            rgba[static_cast<size_t>(i) * 4 + 1] =
                textColor.Green();

            rgba[static_cast<size_t>(i) * 4 + 2] =
                textColor.Blue();

            rgba[static_cast<size_t>(i) * 4 + 3] =
                alpha;
        }
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);

    if (textureId == 0) {
        return;
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    if (drawBox) {
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGB,
            texW,
            texH,
            0,
            GL_RGB,
            GL_UNSIGNED_BYTE,
            image.GetData()
        );
    } else {
        glEnable(GL_BLEND);
        glBlendFunc(
            GL_SRC_ALPHA,
            GL_ONE_MINUS_SRC_ALPHA
        );

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA,
            texW,
            texH,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            rgba.data()
        );
    }

    float x = static_cast<float>(
        anchor.x + std::lround(offsetX * scale)
    );

    float y = static_cast<float>(
        anchor.y + std::lround(offsetY * scale)
    );

    switch (horizontalAlign) {
        case LabelHorizontalAlign::Center:
            x -= static_cast<float>(labelW) / 2.0f;
            break;

        case LabelHorizontalAlign::Right:
            x -= static_cast<float>(labelW);
            break;

        case LabelHorizontalAlign::Left:
        default:
            break;
    }

    switch (verticalAlign) {
        case LabelVerticalAlign::Center:
            y -= static_cast<float>(labelH) / 2.0f;
            break;

        case LabelVerticalAlign::Bottom:
            y -= static_cast<float>(labelH);
            break;

        case LabelVerticalAlign::Top:
        default:
            break;
    }

    x = static_cast<float>(std::round(x));
    y = static_cast<float>(std::round(y));

    const float w = static_cast<float>(labelW);
    const float h = static_cast<float>(labelH);

    const float u = static_cast<float>(labelW) / static_cast<float>(texW);
    const float v = static_cast<float>(labelH) / static_cast<float>(texH);

    glColor4ub(255, 255, 255, 255);

    glBegin(GL_QUADS);

    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(x, y);

    glTexCoord2f(u, 0.0f);
    glVertex2f(x + w, y);

    glTexCoord2f(u, v);
    glVertex2f(x + w, y + h);

    glTexCoord2f(0.0f, v);
    glVertex2f(x, y + h);

    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    glDeleteTextures(1, &textureId);
}

}
