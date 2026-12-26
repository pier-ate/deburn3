// Menu page layout (block H6, 218 files): the 640x480 page in 16-pixel tiles, a tiled background one tile larger
// than the screen (it scrolls) and drawn from a 64x32-tile texture, a 64-pixel title bar and a 32-pixel help bar.
#ifndef CORE_CONSTS_LAYOUT_H
#define CORE_CONSTS_LAYOUT_H

const int   knMenuWidth  = 640;
const int   knMenuHeight = 480;

const float krMenuCentreX      = 320.0f;
const float krMenuCentreY      = 240.0f;
const float krMenuRightMargin  = 30.0f;
const float krMenuBottomMargin = 22.0f;
const float krFontScaleX       = 0.4f;
const float krMenuIndent       = 84.0f;     // optional, like every line marked so below
const float krFontScaleY       = 0.4f;
const float krMenuGapX         = 30.0f;     // optional
const float krMenuGapY         = 40.0f;     // optional
const float krListTop          = 85.0f;     // optional
const float krListBottom       = 410.0f;    // optional
const float krListWidth        = 384.0f;    // optional
const float krTilePixels       = 16.0f;
const float krTileScale        = 1.0f;
const float krTitleBarPixels   = 64.0f;     // also the width of the tile texture in tiles
const float krHelpBarPixels    = 32.0f;     // also its height
const float krTitleBarRows     = 4.0f;
const float krHelpBarRows      = 2.0f;
const float krMenuOriginX      = 0.0f;
const float krMenuOriginY      = 0.0f;
const float krPopupTop         = 80.0f;     // optional
const float krPopupHeight      = 400.0f;    // optional
const float krPopupWidth       = 600.0f;    // optional

const float krMenuTotalWidth     = (float)knMenuWidth;                                  // 640
const float krLayoutSizeY        = (float)knMenuHeight;                                 // 480
const float krMenuPageCentreX    = krMenuCentreX;                                       // 320
const float krLayoutCentreY      = krMenuCentreY;                                       // 240
const float krMenuPageRightEdge  = krMenuTotalWidth - krMenuRightMargin;                // 610
const float krLayoutBottomEdge   = krLayoutSizeY - krMenuBottomMargin;                  // 458
const float krMenuInnerMaxX      = krMenuPageRightEdge - krMenuRightMargin;             // 580
const float krInvFontScaleX      = 1.0f / krFontScaleX;                                 // 2.5
const float krInvFontScaleY      = 1.0f / krFontScaleY;                                 // 2.5
const float krScrollPixelsX      = krMenuTotalWidth + krTilePixels;                     // 656
const float krTileGridSizeY      = krLayoutSizeY + krTilePixels;                        // 496 (q15x: krScrollSpanY until then; bucket 126..145)
const float krBackdropColumns    = krScrollPixelsX / krTilePixels;                      // 41
const float krTileMapCellsY      = krTileGridSizeY / krTilePixels;                      // 31
const float krOneOverTilePixels  = krTileScale / krTilePixels;                          // 1/16
// The brackets keep the two divisions apart (two mulss); without them the compiler folds them into one.
const float krTiledWidthU        = (krMenuTotalWidth / krTilePixels) / krTitleBarPixels;    // 0.625
const float krGridHeightV        = (krLayoutSizeY / krTilePixels) / krHelpBarPixels;        // 0.9375
const float krLayoutColumns      = krMenuTotalWidth / krTilePixels;                     // 40
const float krLayoutRows         = krLayoutSizeY / krTilePixels;                        // 30
const float krTitleBarHeight     = krTitleBarPixels;                                    // 64
const float krHelpBarRowHeight   = krHelpBarPixels;                                     // 32
const float krBodyPosY           = krTitleBarHeight;                                    // 64 (q15x: krBodyTop until then; bucket 86..91)
const float krContentOuterHeight = krLayoutSizeY - krTitleBarHeight;                    // 416
const float krContentHeight      = krContentOuterHeight - krHelpBarRowHeight;           // 384
const float krBodyRows           = krLayoutRows - krTitleBarRows;                       // 26
const float krBodyTopRow         = krTitleBarRows;                                      // 4
const float krContentTextRows    = krBodyRows - krHelpBarRows;                          // 24

inline float FromMenuOriginX(float rX) { return rX - krMenuOriginX; }
inline float FromMenuOriginY(float rY) { return rY - krMenuOriginY; }

#endif
