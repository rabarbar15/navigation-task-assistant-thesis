#pragma once

#include <wx/image.h>
#include <wx/string.h>

namespace task {

class PdfExportService {
public:
    /*
     * Zapisuje wxImage jako jedną stronę PDF.
     *
     * pageWidthMm i pageHeightMm określają
     * fizyczny rozmiar strony, np.:
     *
     * A3 poziomo:
     * 420 x 297 mm
     */
    static bool WriteSinglePageImagePdf(
        const wxImage& pageImage,
        const wxString& outputPath,
        double pageWidthMm,
        double pageHeightMm,
        wxString* errorMessage
    );
};

} // namespace task