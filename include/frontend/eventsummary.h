// CB3EventSummaryComponent: the summary of an event, three rows of a caption, a value and a bar (g_widgetMgr+0x5AD0,
// size 0x6C). It takes three sprite layers, not five as the other widgets do.
#ifndef FRONTEND_EVENTSUMMARY_H
#define FRONTEND_EVENTSUMMARY_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// The two text sprites of a row: the target and what stands after it ("st PLACE", "TAKEDOWNS").
struct CEventSummaryTexts { int a, b; void Clear() { a = 0; b = 0; } };

// The sprites of one row: the medal with its name ("GOLD!") and, on a bar, the target for it.
struct CEventSummaryRow                       // 0x14 bytes
{
    void      *sprite;                  // +0x00
    CEventSummaryTexts pair;                    // +0x04 (cleared with its own zero register)
    void      *medal;                    // +0x0C
    void      *bar;                    // +0x10
};

class CB3EventSummaryComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xC5610 (update)
    void Release();                     // 0xC5670
    void Init();                        // 0xC4620 (this=ECX)
    bool Show(int mode);          // 0xC4AC0 (this=EAX, mode on the stack, ret 4; returns true)
    // 0xC4690 (this=EAX, four stack arguments, ret 0x10): builds row `index`: heap blocks, the caption and value texts,
    // a value bar, the arrow icon and the prompt text.
    void BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide);

    CEventSummaryRow    m_items[3];           // +0x0C
    void         *m_texts[6];              // +0x48
    CFeSpriteDef *m_root;                 // +0x60
    int           m_rows;               // +0x64 number of rows BuildRow fills (0 or 3)
    bool          m_singleMedal;                 // +0x68 (Release: whole-block free form)
    char          m_pad69[0x6C - 0x69];
};

// Helpers of Show (0xC4AC0).
// 0xC5A20 (text=ECX, ret 8): copy `text` onto the front-end text heap with title escapes, cut it
// at the space nearest the middle; *start = the copy, *end = just after its terminator.
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **start, unsigned short **end);
// 0xC5AC0 (value=EAX): format *value with "%d" and insert it into `fmt`, written to dst.
void FeFormatByteText(const unsigned char *value, unsigned short *dst, const unsigned short *fmt);

#endif
