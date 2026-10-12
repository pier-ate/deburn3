// The cg1 2D library's sprite view (0x1C66F0-0x1C68C0; src/cg1/render2d/render2d_006.cpp). Split out
// of render/eatrax.h (esc54) so hud/hudwidget.h's CHudView (the same object as the HUD sees it, pools
// at +0x2C) can forward to it without eatrax.h's CFont. MERGE ITEM: one class in include/cg1.
#ifndef CG1_SPRITEVIEW_H
#define CG1_SPRITEVIEW_H

struct CEATraxSprite;

struct CSpriteView
{
    char           pad00[0x14];
    CEATraxSprite *root;                // 0x14 root node (its size is the view's scale)
    char           pad18[0x2C - 0x18];
    void          *pools;               // 0x2C 16-byte pool records
    int            numPools;            // 0x30

    void Render(int firstPool, int count);      // 0x001C67D0 (first in EAX, ret 4)
    void Reset();                               // 0x001C66F0 (this=EAX): frees every pool record's blocks, clears the root
};

#endif
