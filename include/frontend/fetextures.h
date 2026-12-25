// The front end's icon textures: one array inside g_carSlots (g_carSlots+0x63C), filled by
// LoadFeSlotTextures and indexed by icon number (kRowIcon in C_vt_003AB480.cpp, the title icons in
// C_vt_003AB490.cpp, the goal marks in widgets_007.cpp). h9w: this was declared as one pointer, with
// further externs for single elements, so indexed reads returned neighbouring globals in a linked image.
#ifndef FRONTEND_FETEXTURES_H
#define FRONTEND_FETEXTURES_H

#include "core/inobject.h"
struct CTexture;
#ifndef OWN_g_feArrowTexture
#define g_feArrowTexture IN_OBJECT(g_carSlots, 0x63c, struct CTexture *(*)[32])  // 0x00464654..0x004646D4
#else
extern struct CTexture *g_feArrowTexture[32];  // 0x00464654 (config/inobject_keep.txt)
#endif

#define g_feTexture464658   (g_feArrowTexture[1])       // 0x00464658 letterbox bars, picker panel image
#define g_fe_46465C         (g_feArrowTexture[2])       // 0x0046465C banner icon
#define g_fe464660          (g_feArrowTexture[3])       // 0x00464660 picker panel image (second)
#define g_feTitleArcTexture (g_feArrowTexture[5])       // 0x00464668 the title's blue arc
#define g_feTexture46467C   (g_feArrowTexture[10])      // 0x0046467C
#define g_feTexture46468C   (g_feArrowTexture + 14)     // 0x0046468C one texture per arrow direction
#define g_feTexture46469C   (g_feArrowTexture[18])      // 0x0046469C second icon of the buddy, table and award rows
#define g_feSelectArrowTexture (g_feArrowTexture[29])   // 0x004646C8 the options menu's left / right arrows

#endif
