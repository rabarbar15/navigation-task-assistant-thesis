#include "task/AcceptedRouteRenderer.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>

#include <cmath>
#include <vector>

#include <wx/bitmap.h>
#include <wx/colour.h>
#include <wx/dcmemory.h>
#include <wx/font.h>
#include <wx/image.h>
#include <wx/tokenzr.h>

namespace task {
namespace {

void DrawSmallCircleGL(const wxPoint& p, double scale)
{
    const double radius = std::max(3.0, 4.0 * scale);
    const int segments = 24;

    glBegin(GL_LINE_LOOP);

    for (int i = 0; i < segments; ++i) {
        const double angle =
            2.0 * 3.14159265358979323846 *
            static_cast<double>(i) /
            static_cast<double>(segments);

        glVertex2d(
            static_cast<double>(p.x) + radius * std::cos(angle),
            static_cast<double>(p.y) + radius * std::sin(angle)
        );
    }

    glEnd();
}

std::vector<wxString> SplitLabelLines(const wxString& text)
{
    std::vector<wxString> lines;

    wxStringTokenizer tokenizer(
        text,
        "\n",
        wxTOKEN_RET_EMPTY_ALL
    );

    while (tokenizer.HasMoreTokens()) {
        lines.push_back(tokenizer.GetNextToken());
    }

    if (lines.empty()) {
        lines.push_back(text);
    }

    return lines;
}

void DrawLabelTextureGL(
    const wxPoint& anchor,
    const wxString& text,
    double scale
)
{
    if (text.IsEmpty()) {
        return;
    }

    const std::vector<wxString> lines =
        SplitLabelLines(text);

    const int fontSize =
        static_cast<int>(std::min(16.0, std::max(12.0, 12.0 * scale)));

    const int padding =
        static_cast<int>(std::min(4.0, std::max(2.0, 2.5 * scale)));

    const int lineGap = 0;

    wxFont font(
        fontSize,
        wxFONTFAMILY_DEFAULT,
        wxFONTSTYLE_NORMAL,
        wxFONTWEIGHT_NORMAL
    );

    wxBitmap measureBitmap(1, 1);
    wxMemoryDC measureDc(measureBitmap);
    measureDc.SetFont(font);

    int maxWidth = 1;
    int lineHeight = 1;

    for (const wxString& line : lines) {
        int w = 0;
        int h = 0;
        measureDc.GetTextExtent(line, &w, &h);

        maxWidth = std::max(maxWidth, w);
        lineHeight = std::max(lineHeight, h);
    }

    measureDc.SelectObject(wxNullBitmap);

    const int width =
        maxWidth + padding * 2;

    const int height =
        static_cast<int>(lines.size()) * lineHeight +
        static_cast<int>(std::max<size_t>(0, lines.size() - 1)) * lineGap +
        padding * 2;

    wxBitmap bitmap(width, height, 32);
    wxMemoryDC dc(bitmap);

    dc.SetBackground(wxBrush(wxColour(255, 255, 255)));
    dc.Clear();

    dc.SetPen(wxPen(wxColour(0, 0, 0), 1));
    dc.SetBrush(wxBrush(wxColour(255, 255, 255)));
    dc.DrawRectangle(0, 0, width, height);

    dc.SetFont(font);
    dc.SetTextForeground(wxColour(0, 0, 0));

    int textY = padding;

    for (const wxString& line : lines) {
        dc.DrawText(line, padding, textY);
        textY += lineHeight + lineGap;
    }

    dc.SelectObject(wxNullBitmap);

    wxImage image = bitmap.ConvertToImage();

    if (!image.IsOk() || !image.GetData()) {
        return;
    }

    const unsigned char* rgb = image.GetData();
    const unsigned char* alpha =
        image.HasAlpha() ? image.GetAlpha() : nullptr;

    std::vector<unsigned char> rgba(
        static_cast<size_t>(width) *
        static_cast<size_t>(height) *
        4
    );

    for (int i = 0; i < width * height; ++i) {
        rgba[static_cast<size_t>(i) * 4 + 0] =
            rgb[static_cast<size_t>(i) * 3 + 0];

        rgba[static_cast<size_t>(i) * 4 + 1] =
            rgb[static_cast<size_t>(i) * 3 + 1];

        rgba[static_cast<size_t>(i) * 4 + 2] =
            rgb[static_cast<size_t>(i) * 3 + 2];

        rgba[static_cast<size_t>(i) * 4 + 3] =
            alpha ? alpha[i] : 255;
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);

    if (textureId == 0) {
        return;
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        rgba.data()
    );

    const double offsetX =
        std::max(8.0, 8.0 * scale);

    const double offsetY =
        std::max(8.0, 8.0 * scale);

    const double x =
        static_cast<double>(anchor.x) + offsetX;

    const double yTop =
        static_cast<double>(anchor.y) - static_cast<double>(height) - offsetY;

    const double labelY =
        yTop < 0.0
            ? static_cast<double>(anchor.y) + offsetY
            : yTop;

    glColor4ub(255, 255, 255, 255);

    glBegin(GL_QUADS);

        glTexCoord2f(0.0f, 0.0f);
        glVertex2d(x, labelY);

        glTexCoord2f(0.0f, 1.0f);
        glVertex2d(x, labelY + height);

        glTexCoord2f(1.0f, 1.0f);
        glVertex2d(x + width, labelY + height);

        glTexCoord2f(1.0f, 0.0f);
        glVertex2d(x + width, labelY);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &textureId);

    glDisable(GL_TEXTURE_2D);
}

}

void AcceptedRouteRenderer::RenderGL(
    const PlugIn_ViewPort& vp,
    const std::map<std::string, Position>& acceptedPositions,
    const std::map<std::string, Leg>& acceptedLegs,
    double scale)
{
    if (acceptedPositions.empty() &&
        acceptedLegs.empty()) {
        return;
    }

    PlugIn_ViewPort mutableVp = vp;

    glPushAttrib(GL_ENABLE_BIT |
                 GL_COLOR_BUFFER_BIT |
                 GL_LINE_BIT |
                 GL_CURRENT_BIT);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const float lineWidth =
        std::max(1.0f, static_cast<float>(2.0 * scale));

    glLineWidth(lineWidth);

    glColor4ub(80, 180, 255, 210);

    for (const auto& entry : acceptedLegs) {
        const Leg& leg = entry.second;

        if (!leg.isValid ||
            !leg.start.isValid ||
            !leg.end.isValid) {
            continue;
        }

        wxPoint startPixel;
        wxPoint endPixel;

        GetCanvasPixLL(
            &mutableVp,
            &startPixel,
            leg.start.point.lat,
            leg.start.point.lon
        );

        GetCanvasPixLL(
            &mutableVp,
            &endPixel,
            leg.end.point.lat,
            leg.end.point.lon
        );

        glDisable(GL_TEXTURE_2D);
        glColor4ub(80, 180, 255, 210);
        glLineWidth(lineWidth);

        glBegin(GL_LINES);
            glVertex2i(startPixel.x, startPixel.y);
            glVertex2i(endPixel.x, endPixel.y);
        glEnd();

    }

    for (const auto& entry : acceptedPositions) {
        const Position& position = entry.second;

        if (!position.isValid) {
            continue;
        }

        wxPoint positionPixel;

        GetCanvasPixLL(
            &mutableVp,
            &positionPixel,
            position.point.lat,
            position.point.lon
        );

        glDisable(GL_TEXTURE_2D);
        glColor4ub(80, 180, 255, 230);
        glLineWidth(lineWidth);

        DrawSmallCircleGL(positionPixel, scale);

        if (!position.label.empty()) {
            DrawLabelTextureGL(
                positionPixel,
                wxString::FromUTF8(position.label.c_str()),
                scale
            );
        }
    }

    glPopAttrib();
}

}
