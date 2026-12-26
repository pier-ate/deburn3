// Bridge for the switch-over (p7x): the placeholder names of core/hconst/h1.h .. h7.h, which 318 source files use,
// as aliases of the header constants of core/consts/. Included behind the profile's headers; it also shuts the old
// headers, so a file must not define both. Goes away once src/ uses the new names.
#ifndef CORE_CONSTS_OLDNAMES_H
#define CORE_CONSTS_OLDNAMES_H

#define CORE_HCONST_H1_H
#define CORE_HCONST_H2_H
#define CORE_HCONST_H3_H
#define CORE_HCONST_H4_H
#define CORE_HCONST_H5_H
#define CORE_HCONST_H6_H
#define CORE_HCONST_H7_H

#define kRandScale          krRandomIntToUnit
#define kH2_A               krShortMovieSeconds
#define kH2_B               krLongMovieLength
#define k50MphInMs          kr50MilesPerHour
#define kH4_Five            krInvMoveTime
#define kH4_Epsilon         krOneOverFarDistance

#define kScreenWidth        krScreenWidth
#define kScreenHeight       krGameScreenHeightInLines
#define kScreenRight        krScreenRight
#define kScreenBottom       krScreenBottomY
#define kSafeMarginX        krSafeBorderX
#define kSafeMarginY        krOverscanMarginY
#define kHudTextHeight      krSubtitleRowHeight
#define kHudTop             krHudTextTop
#define kLetterboxTop       krLetterboxTopBarHeight
#define kLetterboxBottom    krLetterboxBottomBarTop
#define kLetterboxHeight    krLetterboxBottomBarHeight

#define kLayoutWidth        krMenuTotalWidth
#define kLayoutHeight       krLayoutSizeY
#define kLayoutCentreX      krMenuPageCentreX
#define kLayoutCentreY      krLayoutCentreY
#define kLayoutRight        krMenuPageRightEdge
#define kLayoutBottom       krLayoutBottomEdge
#define kLayoutRightInner   krMenuInnerMaxX
#define kLayoutH6_2_5a      krInvFontScaleX
#define kLayoutH6_2_5b      krInvFontScaleY
#define kGridSpanX          krScrollPixelsX
#define kGridSpanY          krTileGridSizeY
#define kGridCellsSpanX     krBackdropColumns
#define kGridCellsSpanY     krTileMapCellsY
#define kGridInvCell        krOneOverTilePixels
#define kGridElemsX         krTiledWidthU
#define kGridElemsY         krGridHeightV
#define kGridCellsX         krLayoutColumns
#define kGridCellsY         krLayoutRows
#define kElemWidth          krTitleBarHeight
#define kElemHeight         krHelpBarRowHeight
#define kElemWidthCopy      krBodyPosY
#define kElemTop            krContentOuterHeight
#define kElemTop2           krContentHeight
#define kGridRowLast        krBodyRows
#define kGridFour           krBodyTopRow
#define kGridRowLast2       krContentTextRows

#define kH7_A               krHighlightFadeTime
#define kH7_B               krTransitionShortTime

#endif
