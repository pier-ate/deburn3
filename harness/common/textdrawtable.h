// The table of the text callbacks of src/cg1/render2d/celltext.cpp (0x3A7B80) for a harness that does not link that file.
struct CFeSpriteDef;
typedef void (*PFN_FeSpriteDraw)(CFeSpriteDef *spr, void *ctx);
static void TextDrawStub(CFeSpriteDef *, void *) {}
extern PFN_FeSpriteDraw const g_2dTextDrawB[];
PFN_FeSpriteDraw const g_2dTextDrawB[] = { TextDrawStub, TextDrawStub, TextDrawStub };
