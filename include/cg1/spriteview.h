// A view of the 2D library: a tree of sprites that is drawn as one (src/cg1/render2d/spriteview.cpp).
// hud/hudwidget.h's CHudView is the same object as the HUD sees it.
#ifndef CG1_SPRITEVIEW_H
#define CG1_SPRITEVIEW_H

struct CEATraxSprite;

// Each widget of the HUD and each screen of the menus owns one and says when it is drawn. Reset throws all its sprites away.
struct CSpriteView
{
    char           pad00[0x14];
    CEATraxSprite *root;                // 0x14 root node (its size is the view's scale)
    char           blockPool[0x2C - 0x18];  // 0x18 the CPool of the sprites' blocks
    void          *pools;               // 0x2C the layers (CFeHeapLayer, 16 bytes each)
    int            numPools;            // 0x30

    void Render(int firstPool, int count);      // 0x001C67D0 (first in EAX, ret 4)
    void Reset();                               // 0x001C66F0 (this=EAX): frees the sprites of every layer, clears the root
};

#endif
