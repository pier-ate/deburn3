// CB3EventSummaryComponent (g_widgetMgr+0x5AD0, size 0x6C): the briefing before an event: two title lines, up to three rows
// with a medal and what it asks for, and a line under them. It takes three sprite layers.
#ifndef FRONTEND_EVENTSUMMARY_H
#define FRONTEND_EVENTSUMMARY_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// The two text sprites of a row: the target and what stands after it ("st PLACE", "TAKEDOWNS").
struct CEventSummaryTexts { int a, b; void Clear() { a = 0; b = 0; } };

// The sprites of one row: the medal with its name ("GOLD!") and, on a bar, the target for it.
struct CEventSummaryRow                       // 0x14 bytes
{
    void      *medalName;                  // +0x00 the medal's name
    CEventSummaryTexts pair;                    // +0x04
    void      *medal;                    // +0x0C its picture
    void      *bar;                    // +0x10
};

class CB3EventSummaryComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xC5610 (update)
    void Release();                     // 0xC5670
    void Init();                        // 0xC4620 (this=ECX)
    bool Show(int mode);          // 0xC4AC0 (this=EAX, mode on the stack, ret 4; returns true)
    // 0xC4690 (this=EAX, four stack arguments, ret 0x10): builds row `index`: the medal and its name, a bar, and on it the
    // texts `caption` (the target) and `value` ("st PLACE").
    void BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide);

    CEventSummaryRow    m_items[3];           // +0x0C
    void         *m_texts[6];              // +0x48 [0] and [1] the title lines, [2] the line under the rows, the rest see m_singleMedal
    CFeSpriteDef *m_root;                 // +0x60
    int           m_rows;               // +0x64 number of rows BuildRow fills (0 or 3)
    bool          m_singleMedal;                 // +0x68 another layout, which only Release knows; Show never makes it
    char          m_pad69[0x6C - 0x69];
};

// Helpers of Show (0xC4AC0).
// 0xC5A20 (text=ECX, ret 8): copies `text` with font codes into the memory for the screen's texts and cuts it in two lines, at
// the last space among as many characters as the text had without the codes.
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **line1, unsigned short **line2);
// 0xC5AC0 (value=EAX): format *value with "%d" and insert it into `fmt`, written to dst.
void FeFormatByteText(const unsigned char *value, unsigned short *dst, const unsigned short *fmt);

#endif
