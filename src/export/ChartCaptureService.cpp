#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <GL/gl.h>
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include "export/ChartCaptureService.h"

#include <wx/image.h>
#include <wx/log.h>
#include <wx/intl.h>
#include <cstring>
#include <vector>

#include "export/ChartLayoutRenderer.h"

namespace task {

bool ChartCaptureService::RequestCapture(
    const wxString& outputPath
)
{
    if (outputPath.IsEmpty()) {
        return false;
    }

    m_outputPath = outputPath;
    m_pending = true;

    return true;
}

bool ChartCaptureService::HasPendingCapture() const
{
    return m_pending;
}

wxString ChartCaptureService::GetOutputPath() const
{
    return m_outputPath;
}

bool ChartCaptureService::CaptureCurrentFramebuffer(
    int widthPx,
    int heightPx,
    wxString* errorMessage
)
{
    if (!m_pending) {
        if (errorMessage) {
            *errorMessage =
                _("No chart capture was requested.");
        }

        return false;
    }

    const wxString outputPath =
        m_outputPath;

    m_pending = false;

    wxImage image;

    if (!CaptureCurrentFramebufferToImage(
            widthPx,
            heightPx,
            &image,
            errorMessage
        )) {

        return false;
    }

    if (!image.SaveFile(
            outputPath,
            wxBITMAP_TYPE_PNG
        )) {

        if (errorMessage) {
            *errorMessage = wxString::Format(
                _("Could not save PNG file:\n%s"),
                outputPath
            );
        }

        return false;
    }

    wxLogMessage(
        "Chart framebuffer saved: %s, %d x %d",
        outputPath,
        widthPx,
        heightPx
    );

    return true;
}

bool ChartCaptureService::CaptureCurrentFramebufferToImage(
    int widthPx,
    int heightPx,
    wxImage* outputImage,
    wxString* errorMessage
) const
{
    if (!outputImage) {
        if (errorMessage) {
            *errorMessage =
                _("The output image pointer is null.");
        }

        return false;
    }

    if (widthPx <= 0 || heightPx <= 0) {
        if (errorMessage) {
            *errorMessage = wxString::Format(
                _("Invalid framebuffer size: %d x %d."),
                widthPx,
                heightPx
            );
        }

        return false;
    }

    const std::size_t rowByteCount =
        static_cast<std::size_t>(widthPx) * 3u;

    const std::size_t bufferByteCount =
        rowByteCount *
        static_cast<std::size_t>(heightPx);

    std::vector<unsigned char> sourcePixels(
        bufferByteCount
    );

    GLint previousPackAlignment = 4;

    glGetIntegerv(
        GL_PACK_ALIGNMENT,
        &previousPackAlignment
    );

    glPixelStorei(
        GL_PACK_ALIGNMENT,
        1
    );

    while (glGetError() != GL_NO_ERROR) {
    }

    glReadPixels(
        0,
        0,
        widthPx,
        heightPx,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        sourcePixels.data()
    );

    const GLenum readError =
        glGetError();

    glPixelStorei(
        GL_PACK_ALIGNMENT,
        previousPackAlignment
    );

    if (readError != GL_NO_ERROR) {
        if (errorMessage) {
            *errorMessage = wxString::Format(
                _(
                    "glReadPixels failed. "
                    "OpenGL error: 0x%04X."
                ),
                static_cast<unsigned int>(
                    readError
                )
            );
        }

        return false;
    }

    wxImage image(
        widthPx,
        heightPx,
        false
    );

    if (!image.IsOk() ||
        image.GetData() == nullptr) {

        if (errorMessage) {
            *errorMessage =
                _("Could not allocate framebuffer image.");
        }

        return false;
    }

    unsigned char* destinationPixels =
        image.GetData();

    for (int destinationY = 0;
         destinationY < heightPx;
         ++destinationY) {

        const int sourceY =
            heightPx - 1 - destinationY;

        const unsigned char* sourceRow =
            sourcePixels.data() +
            static_cast<std::size_t>(sourceY) *
                rowByteCount;

        unsigned char* destinationRow =
            destinationPixels +
            static_cast<std::size_t>(
                destinationY
            ) *
                rowByteCount;

        std::memcpy(
            destinationRow,
            sourceRow,
            rowByteCount
        );
    }

    *outputImage = image;

    return true;
}

}
