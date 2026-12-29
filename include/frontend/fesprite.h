// Further 2D-library functions the widgets use (the allocator is CFeSpritePool::Alloc in frontend/fefade.h).
#ifndef FRONTEND_FESPRITE_H
#define FRONTEND_FESPRITE_H

#include "core/inobject.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// 0x1C1610: frees a root/clip node (node=EAX) back to its own layer's pool.
void FeFreeRootSprite(CFeSpriteDef *node);

// The front end's texture dictionary (Data/Frontend.txd), at g_frontEnd+0x1C8.
struct CTexDict;
#define g_feTextures IN_OBJECT(g_game, 0x2d030, CTexDict **)  // 0x004D41D0

// Text colours of g_frontEndShared (0x557880): +0x40 the text, +0x50 its shadow/outline.


// What the draw callbacks get, and the functions they call, of the 2D text/image sprite draws (0x1C1A60-0x1C51A0).
struct CTexture;
struct CFeTextCtx       // = &sprite->invSize: what SetupFontText stored (+0x20 font, +0x24 text, +0x28 1/width)
{
    CFont                 *font;
    const unsigned short  *text;
    float                  invWidth;
};
struct CFeImageCtx      // = &sprite->m_20 as CFeSprite::SetImage fills it
{
    CVec2     uv0, uv1;
    CTexture *texture;
    int       palette;                  // index into the texture's palette array
};
int  FeTextRectsA(CFeSpriteDef *spr, CFeTextCtx *ctx);   // 0x1C1CB0 (spr=EAX, ctx on the stack): fills g_2dCorners/g_2dUVs with a strip, returns the vertex count
int  FeTextRectsB(CFeSpriteDef *spr, CFeTextCtx *ctx);   // 0x1C4FA0 (both on the stack): the same as rectangles, returns their count
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx);    // 0x1C2080
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx);    // 0x1C51A0
void Draw2DTextShadowB(CFeSpriteDef *spr, CFeTextCtx *ctx);   // 0x1C5230
void Draw2DTextShadowA(CFeSpriteDef *spr, CFeTextCtx *ctx);   // 0x1C2110
void Draw2DTextOutlineA(CFeSpriteDef *spr, CFeTextCtx *ctx);   // 0x1C2210
void Draw2DImage(struct CFeSprite *spr, CFeImageCtx *ctx);   // 0x1C1A60

#endif
