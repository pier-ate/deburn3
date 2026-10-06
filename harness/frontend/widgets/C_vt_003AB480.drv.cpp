// Harness driver for src/frontend/widgets/C_vt_003AB480.cpp.
#include "frontend/C_vt_003AB480.h"
#define FE_REAL_FREEROOT
#define FE_W3B_SET
#define FE_FONTTEXT
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

float g_fe_557A60;
int   g_feScreenPhase;
void *volatile g_escape480[] = { &g_fe_557A60, &g_feScreenPhase };

C_vt_003AB480 g_w480;
struct CMgrStub { char pad[0x5AD0]; C_vt_003AB480 w; };
extern CMgrStub g_mgr480;
CMgrStub g_mgr480;

CVec4 g_feCaptionColour;
CVec4 g_feColourSelected;
char g_feCameraTarget[16];
float g_hudGridRight, g_hudGridLeft;
struct CTexture *g_feArrowTexture;
CFeUVRect g_feIconUVs[16];
struct CTextBank *g_textBank;
void *volatile g_escape480c[] = { &g_feCaptionColour, &g_feColourSelected, g_feCameraTarget, &g_hudGridRight,
                                  &g_hudGridLeft, &g_feArrowTexture, g_feIconUVs, &g_textBank };

unsigned short *g_feTextHeap;
unsigned short g_txt480[64];
unsigned char g_byte480;
unsigned short *g_o480a, *g_o480b;
void *volatile g_escape480b[] = { &g_feTextHeap, g_txt480, &g_byte480 };

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    FeSplitTitleText(g_txt480, &g_o480a, &g_o480b);
    FeFormatByteText(&g_byte480, g_txt480, g_txt480 + 8);
    g_mgr480.w.Init();                  // 0x60A60: lea ecx,[edi+0x5AD0]; call
    g_mgr480.w.BuildRow(dt, g_txt480, g_txt480 + 8, dt != 0);   // 0xC4C22: this=EAX, 4 stack args
    w->Slot0(dt);
    w->Release();
}
