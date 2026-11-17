/*
 * wmotion-render: what a Lottie document declares, read from its JSON without Skottie. The report
 * uses it for facts Skottie's resource provider is never told (declared image size, the font
 * list, which text layer names which font).
 */

#ifndef WMOTION_RENDER_DOCUMENT_SCAN_H
#define WMOTION_RENDER_DOCUMENT_SCAN_H

#include <cstddef>
#include <string>
#include <vector>

namespace wmr {

struct DeclaredFont {
    std::string fName;        // fName
    bool        fEmbedded = false;   // fPath is a data: URI
};

struct DeclaredImage {
    std::string fAssetId;
    double      fWidth = 0;
    double      fHeight = 0;
    bool        fEmbedded = false;   // p is a data: URI
};

struct TextLayerUse {
    std::string fLayerName;
    std::string fFontName;
};

struct DocumentScan {
    bool                       fIsObject = false;   // the file parsed to a JSON object
    std::vector<DeclaredFont>  fFonts;       // fonts.list order
    std::vector<DeclaredImage> fImages;      // assets order
    std::vector<TextLayerUse>  fTextLayers;  // root layers first, then precomposition assets
    std::vector<std::string>   fLayerNames;  // same order, unnamed layers skipped
};

DocumentScan ScanDocument(const char json[], size_t size);

}  // namespace wmr

#endif  // WMOTION_RENDER_DOCUMENT_SCAN_H
