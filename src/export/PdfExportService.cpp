#include "export/PdfExportService.h"

#include <wx/defs.h>
#include <wx/file.h>
#include <wx/intl.h>
#include <wx/mstream.h>

#if wxUSE_ZLIB && wxUSE_STREAMS
#include <wx/zstream.h>
#endif

#include <cstdio>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {

void AppendBytes(
    std::vector<unsigned char>& destination,
    const void* data,
    std::size_t size
)
{
    if (!data || size == 0) {
        return;
    }

    const unsigned char* bytes =
        static_cast<const unsigned char*>(
            data
        );

    destination.insert(
        destination.end(),
        bytes,
        bytes + size
    );
}

void AppendText(
    std::vector<unsigned char>& destination,
    const std::string& text
)
{
    AppendBytes(
        destination,
        text.data(),
        text.size()
    );
}

std::string FormatPdfNumber(
    double value
)
{
    std::ostringstream stream;

    stream.imbue(
        std::locale::classic()
    );

    stream
        << std::fixed
        << std::setprecision(3)
        << value;

    std::string result =
        stream.str();

    while (!result.empty() &&
           result[result.size() - 1] == '0') {

        result.erase(
            result.size() - 1
        );
    }

    if (!result.empty() &&
        result[result.size() - 1] == '.') {

        result.erase(
            result.size() - 1
        );
    }

    if (result.empty()) {
        return "0";
    }

    return result;
}

double MillimetresToPdfPoints(
    double millimetres
)
{

    return millimetres / 25.4 * 72.0;
}

bool PrepareImageStream(
    const unsigned char* rgbData,
    std::size_t rgbDataSize,
    std::vector<unsigned char>* outputData,
    bool* usedFlateCompression,
    wxString* errorMessage
)
{
    if (!rgbData ||
        rgbDataSize == 0 ||
        !outputData ||
        !usedFlateCompression) {

        if (errorMessage) {
            *errorMessage =
                _("Invalid image data for PDF export.");
        }

        return false;
    }

#if wxUSE_ZLIB && wxUSE_STREAMS

    wxMemoryOutputStream memoryStream;

    {
        wxZlibOutputStream zlibStream(
            memoryStream,
            wxZ_BEST_COMPRESSION,
            wxZLIB_ZLIB
        );

        zlibStream.Write(
            rgbData,
            rgbDataSize
        );

        if (!zlibStream.IsOk()) {
            if (errorMessage) {
                *errorMessage =
                    _("Could not compress the PDF image data.");
            }

            return false;
        }

        if (!zlibStream.Close()) {
            if (errorMessage) {
                *errorMessage =
                    _("Could not finish PDF image compression.");
            }

            return false;
        }
    }

    const wxFileOffset compressedLength =
        memoryStream.GetLength();

    if (compressedLength <= 0) {
        if (errorMessage) {
            *errorMessage =
                _("The compressed PDF image is empty.");
        }

        return false;
    }

    const std::size_t compressedSize =
        static_cast<std::size_t>(
            compressedLength
        );

    outputData->resize(
        compressedSize
    );

    const std::size_t copiedSize =
        memoryStream.CopyTo(
            outputData->data(),
            compressedSize
        );

    if (copiedSize != compressedSize) {
        if (errorMessage) {
            *errorMessage =
                _("Could not copy compressed PDF image data.");
        }

        return false;
    }

    *usedFlateCompression = true;

#else

    outputData->assign(
        rgbData,
        rgbData + rgbDataSize
    );

    *usedFlateCompression = false;

#endif

    return true;
}

}

namespace task {

bool PdfExportService::WriteSinglePageImagePdf(
    const wxImage& pageImage,
    const wxString& outputPath,
    double pageWidthMm,
    double pageHeightMm,
    wxString* errorMessage
)
{
    if (!pageImage.IsOk() ||
        pageImage.GetData() == nullptr) {

        if (errorMessage) {
            *errorMessage =
                _("The page image is invalid.");
        }

        return false;
    }

    if (outputPath.IsEmpty()) {
        if (errorMessage) {
            *errorMessage =
                _("The PDF output path is empty.");
        }

        return false;
    }

    if (pageWidthMm <= 0.0 ||
        pageHeightMm <= 0.0) {

        if (errorMessage) {
            *errorMessage =
                _("The PDF page dimensions are invalid.");
        }

        return false;
    }

    const int imageWidth =
        pageImage.GetWidth();

    const int imageHeight =
        pageImage.GetHeight();

    if (imageWidth <= 0 ||
        imageHeight <= 0) {

        if (errorMessage) {
            *errorMessage =
                _("The PDF image dimensions are invalid.");
        }

        return false;
    }

    const std::size_t rgbDataSize =
        static_cast<std::size_t>(
            imageWidth
        ) *
        static_cast<std::size_t>(
            imageHeight
        ) *
        3u;

    std::vector<unsigned char>
        imageStreamData;

    bool usedFlateCompression = false;

    if (!PrepareImageStream(
            pageImage.GetData(),
            rgbDataSize,
            &imageStreamData,
            &usedFlateCompression,
            errorMessage
        )) {

        return false;
    }

    const double pageWidthPoints =
        MillimetresToPdfPoints(
            pageWidthMm
        );

    const double pageHeightPoints =
        MillimetresToPdfPoints(
            pageHeightMm
        );

    const std::string pageWidthText =
        FormatPdfNumber(
            pageWidthPoints
        );

    const std::string pageHeightText =
        FormatPdfNumber(
            pageHeightPoints
        );

    std::vector<unsigned char> pdf;

    const int objectCount = 5;

    std::vector<std::size_t>
        objectOffsets(
            objectCount + 1,
            0
        );

    const unsigned char pdfHeader[] = {
        '%', 'P', 'D', 'F', '-', '1', '.', '4', '\n',
        '%', 0xE2, 0xE3, 0xCF, 0xD3, '\n'
    };

    AppendBytes(
        pdf,
        pdfHeader,
        sizeof(pdfHeader)
    );

    const auto beginObject =
        [&pdf, &objectOffsets](
            int objectNumber
        ) {

            objectOffsets[
                static_cast<std::size_t>(
                    objectNumber
                )
            ] = pdf.size();

            AppendText(
                pdf,
                std::to_string(
                    objectNumber
                ) +
                " 0 obj\n"
            );
        };

    beginObject(1);

    AppendText(
        pdf,
        "<< /Type /Catalog "
        "/Pages 2 0 R >>\n"
        "endobj\n"
    );

    beginObject(2);

    AppendText(
        pdf,
        "<< /Type /Pages "
        "/Kids [3 0 R] "
        "/Count 1 >>\n"
        "endobj\n"
    );

    beginObject(3);

    AppendText(
        pdf,
        "<< /Type /Page "
        "/Parent 2 0 R "
        "/MediaBox [0 0 " +
        pageWidthText +
        " " +
        pageHeightText +
        "] "
        "/Resources << "
        "/ProcSet [/PDF /ImageC] "
        "/XObject << /Im0 4 0 R >> "
        ">> "
        "/Contents 5 0 R "
        ">>\n"
        "endobj\n"
    );

    beginObject(4);

    std::string imageDictionary =
        "<< /Type /XObject "
        "/Subtype /Image "
        "/Width " +
        std::to_string(imageWidth) +
        " "
        "/Height " +
        std::to_string(imageHeight) +
        " "
        "/ColorSpace /DeviceRGB "
        "/BitsPerComponent 8 "
        "/Interpolate false ";

    if (usedFlateCompression) {
        imageDictionary +=
            "/Filter /FlateDecode ";
    }

    imageDictionary +=
        "/Length " +
        std::to_string(
            imageStreamData.size()
        ) +
        " >>\n"
        "stream\n";

    AppendText(
        pdf,
        imageDictionary
    );

    AppendBytes(
        pdf,
        imageStreamData.data(),
        imageStreamData.size()
    );

    AppendText(
        pdf,
        "\nendstream\n"
        "endobj\n"
    );

    const std::string contentStream =
        "q\n" +
        pageWidthText +
        " 0 0 " +
        pageHeightText +
        " 0 0 cm\n"
        "/Im0 Do\n"
        "Q\n";

    beginObject(5);

    AppendText(
        pdf,
        "<< /Length " +
        std::to_string(
            contentStream.size()
        ) +
        " >>\n"
        "stream\n"
    );

    AppendText(
        pdf,
        contentStream
    );

    AppendText(
        pdf,
        "endstream\n"
        "endobj\n"
    );

    const std::size_t xrefOffset =
        pdf.size();

    AppendText(
        pdf,
        "xref\n"
        "0 " +
        std::to_string(
            objectCount + 1
        ) +
        "\n"
        "0000000000 65535 f \n"
    );

    for (int objectNumber = 1;
         objectNumber <= objectCount;
         ++objectNumber) {

        char xrefEntry[32];

        std::snprintf(
            xrefEntry,
            sizeof(xrefEntry),
            "%010llu 00000 n \n",
            static_cast<unsigned long long>(
                objectOffsets[
                    static_cast<std::size_t>(
                        objectNumber
                    )
                ]
            )
        );

        AppendText(
            pdf,
            xrefEntry
        );
    }

    AppendText(
        pdf,
        "trailer\n"
        "<< /Size " +
        std::to_string(
            objectCount + 1
        ) +
        " "
        "/Root 1 0 R "
        ">>\n"
        "startxref\n" +
        std::to_string(
            xrefOffset
        ) +
        "\n"
        "%%EOF\n"
    );

    wxFile outputFile;

    if (!outputFile.Create(
            outputPath,
            true
        )) {

        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    _(
                        "Could not create PDF file:\n%s"
                    ),
                    outputPath
                );
        }

        return false;
    }

    const std::size_t writtenBytes =
        outputFile.Write(
            pdf.data(),
            pdf.size()
        );

    if (writtenBytes != pdf.size()) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    _(
                        "Could not write the complete "
                        "PDF file:\n%s"
                    ),
                    outputPath
                );
        }

        outputFile.Close();

        return false;
    }

    if (!outputFile.Flush()) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    _(
                        "Could not flush PDF file:\n%s"
                    ),
                    outputPath
                );
        }

        outputFile.Close();

        return false;
    }

    if (!outputFile.Close()) {
        if (errorMessage) {
            *errorMessage =
                wxString::Format(
                    _(
                        "Could not close PDF file:\n%s"
                    ),
                    outputPath
                );
        }

        return false;
    }

    return true;
}

}
