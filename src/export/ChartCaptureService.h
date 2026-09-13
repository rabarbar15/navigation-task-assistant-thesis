#pragma once

#include <wx/string.h>
#include <wx/image.h>

namespace task {

class ChartCaptureService {
public:
    bool RequestCapture(
        const wxString& outputPath
    );

    bool HasPendingCapture() const;

    wxString GetOutputPath() const;

    bool CaptureCurrentFramebuffer(
        int widthPx,
        int heightPx,
        wxString* errorMessage
    );

    bool CaptureCurrentFramebufferToImage(
        int widthPx,
        int heightPx,
        wxImage* outputImage,
        wxString* errorMessage
    ) const;

private:
    bool m_pending = false;
    wxString m_outputPath;
};

} // namespace task