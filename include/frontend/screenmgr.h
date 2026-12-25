// Front-end screen manager: the global at 0x00559390 that holds one instance of every
// front-end screen class (mostly interface I13, two virtual slots; slot 1 is the screen's main
// method per docs/research/subsystems.md) and the items some screens embed (I14/I15).
// Built by 0x00063B80 from .CRT$XCU segment 113. Class names are the vtable placeholders from
// config/vtables.csv; sizes come from the member offsets in the constructor (upper bounds).
#ifndef FRONTEND_SCREENMGR_H
#define FRONTEND_SCREENMGR_H

#include "frontend/felist.h"

// I13: two slots, no stack arguments.
class CScreen
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;

    // 0x6FC90: makes this screen current (SetCurrentScreen below, out of line); `instant` skips
    // the fade-in phase. this arrives on the stack (ret 8).
    bool MakeCurrent(bool instant);
};

// I12: two slots; slot 0's argument bytes are unknown (tail jumps).
class CScreenI12
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
};

// I14 (family F07, shares slot functions): four slots, 0/0/4/4 argument bytes.
class CScreenItemI14
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2(int arg) = 0;
    virtual void Slot3(int arg) = 0;
};

// I15: four slots, 0/0/0/4 argument bytes.
class CScreenItemI15
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3(int arg) = 0;
};

// size <= 0x10
// The debug-menu items (screens_010) implement I15 as: Slot0 = decrease, Slot1 = increase,
// Slot2 = activate, Slot3 = format the line into a UTF16 buffer (passed as an int).

// An action entry: calls m_func(m_arg) when activated (slots 0/1 are the shared empty 0x20CD0).
class C_vt_003ABF24 : public CScreenItemI15
{
public:
    void Slot0();
    void Slot1();
    void Slot2();                       // 0x773F0
    void Slot3(int arg);                // 0x77400

    const char *m_name;                 // +0x04
    void      (*m_func)(int arg);       // +0x08
    int         m_arg;                  // +0x0C
};

// size <= 0x18
// A time entry (seconds, FLT_MAX = none), shown as mm:ss:hh.
class C_vt_003ABF64 : public CScreenItemI15
{
public:
    void Slot0();                       // 0x77300
    void Slot1();                       // 0x77320
    void Slot2();
    void Slot3(int arg);                // 0x77340

    const char *m_name;                 // +0x04
    float       m_value;                // +0x08
    float       m_min;                  // +0x0C
    float       m_max;                  // +0x10
    float       m_step;                 // +0x14
};

// size <= 0xc
// A YES/NO entry.
class C_vt_003AC01C : public CScreenItemI15
{
public:
    void Slot0();                       // 0x772A0
    void Slot1();                       // 0x772B0
    void Slot2();
    void Slot3(int arg);                // 0x772C0

    const char *m_name;                 // +0x04
    bool        m_value;                // +0x08
};

// size <= 0x18
// An integer entry.
class C_vt_003AC074 : public CScreenItemI15
{
public:
    void Slot0();                       // 0x77220
    void Slot1();                       // 0x77240
    void Slot2();
    void Slot3(int arg);                // 0x77260

    const char *m_name;                 // +0x04
    int         m_value;                // +0x08
    int         m_min;                  // +0x0C
    int         m_max;                  // +0x10
    int         m_step;                 // +0x14
};

// One entry of a vertical menu (built for CB3VSelectComponent::Setup).
struct CMenuItem
{
    const unsigned short *text;         // +0x0
    bool                  enabled;      // +0x4
    bool                  highlight;    // +0x5
};

// size <= 0x154; its items are nested members (stores 0x63B97-0x63BDF)
class C_vt_003ABF74 : public CScreen
{
public:
    void Slot0();                       // 0x76C90 (this in EBX)
    void Slot1();

    bool Activate();                    // 0x769F0 (this in EAX)
    void AddItem(CScreenItemI15 *item); // 0x76E10 (this EAX, item EDX)
    void RefreshTexts();                // 0x76E30 (this EBX)
    void BuildList();                   // 0x76E80 (this EAX)
    void Apply();                       // 0x771D0 (this EAX)

    C_vt_003ABF24   m_item04;   // +0x4
    C_vt_003AC074   m_item14;   // +0x14
    C_vt_003AC074   m_item2C;   // +0x2c
    C_vt_003AC074   m_item44;   // +0x44
    C_vt_003AC074   m_item5C;   // +0x5c
    C_vt_003ABF64   m_item74;   // +0x74
    C_vt_003AC01C   m_item8C;   // +0x8c
    C_vt_003AC01C   m_item98;   // +0x98
    C_vt_003AC01C   m_itemA4;   // +0xa4
    C_vt_003AC01C   m_itemB0;   // +0xb0
    CFeListPos      m_list;     // +0xbc
    CMenuItem       m_menu[9];  // +0xc0
    CScreenItemI15 *m_shown[9]; // +0x108
    int             m_numShown; // +0x12c
    unsigned short *m_texts[9]; // +0x130
};

// size <= 0x8
class C_vt_003ABDE4 : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    // 0x75DB0 (screens_008): becomes the current screen showing a titled message with a button
    // prompt. this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8).
    bool Show(int titleId, int messageId, int prompt);
private:
    char m_data[0x4];
};

// size <= 0x38
class C_vt_003ABDEC : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x34];
};

// size <= 0x470
class C_vt_003ABDF4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x46c];
};

// size <= 0x3c
class C_vt_003ABDFC : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x38];
};

// size <= 0x5c
class C_vt_003ABE04 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x58];
};

// size <= 0xc
class C_vt_003ABE0C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Func_89DC0(bool flag);         // 0x89DC0 (p23_fe: added; this on the stack, flag=AL, ret 4)
private:
    char m_data[0x8];
};

// size <= 0x2c
class C_vt_003ABE14 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x28];
};

// size <= 0xa4

// The layout shared by the menu screens C_vt_003ABE1C (g_screenMgr+0x214) and C_vt_003ABE2C
// (+0x30D0): up to ten items; the flow states fill in the ids and counts, then call the screen's
// Activate. Reset (0x79FF0, this=EDX) is the shared out-of-line copy.
class CMenuScreen : public CScreen
{
public:
    void Reset();                       // 0x79FF0 (C_vt_003AC0F8.cpp)

    int        m_count;                 // +0x04
    int        m_cursor;                // +0x08
    int        m_titleId;               // +0x0C
    int        m_textIds[10];           // +0x10
    bool       m_alwaysEnabled[10];     // +0x38
    bool       m_multiOnly[10];         // +0x42: enabled only with fewer than two pads
    bool       m_singlePad;             // +0x4C
    union {
        CFeListPos m_list;              // +0x4E (the menu widget's cursor and count)
        struct { short m_cursorShort, m_countShort; };
    };
    CMenuItem  m_items[10];             // +0x54
};

// size <= 0xa4
// The flow states set m_cursor and call Activate (0x765E0, this in EAX).
class C_vt_003ABE1C : public CMenuScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();
};

// size <= 0x8
class C_vt_003ABE24 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7B730 (this on the stack, ret 4)
private:
    char m_data[0x4];
};

// size <= 0xa4
class C_vt_003ABE2C : public CMenuScreen
{
public:
    void Slot0();                       // 0x7A1C0 (this=ECX; spans to 0x7A4A1)
    void Slot1();                       // 0x20CD0 (empty)
    bool Activate();                    // 0x7A030 (screens_012; this=EAX)
};

// size <= 0x394
class C_vt_003ABE34 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x390];
};

// size <= 0x50
class C_vt_003ABE3C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x4c];
};

// size <= 0xc
class C_vt_003ABE44 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x10
class C_vt_003ABE4C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x6FCF0 (this=ESI; p19_fe)
    void Func_709E0();                  // 0x709E0 (this=EAX; p19_fe, placeholder name)
    void Func_70400(int key);           // 0x70400 (this=ESI, key=ECX; not decompiled; p399: key 0x2E..0x3C of the save-confirm flow)
private:
    char m_data[0xc];
};

// size <= 0xf0
class C_vt_003ABE54 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xec];
};

// size <= 0x8
class C_vt_003ABE5C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7E960 (this on the stack, ret 4)

    int  m_selection;                   // +0x04 the selected item
};

// size <= 0xd0
class C_vt_003ABE64 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_B4B10();                  // 0xB4B10 (this=EAX; p61_new: added, statkeys.cpp)
    int &State() { return *(int *)(m_data + 0xc8); }    // +0xCC (p61_new: added)
private:
    char m_data[0xcc];
};

// size <= 0xc
class C_vt_003ABE6C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x76010 (this=ESI; p32_fe added)
    void Func_76110();                  // 0x76110 (this=EAX; p32_fe added): arms the timer and opens the widgets
private:
    char m_data[0x8];
};

// size <= 0x1950
class C_vt_003ABE74 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x194c];
};

// size <= 0x1b20
class C_vt_003ABE7C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x1b1c];
};

// size <= 0x660
class C_vt_003ABE84 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x65c];
};

// size <= 0x34
class C_vt_003ABE8C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x30];
};

// size <= 0x4
class C_vt_003ABE94 : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
private:
};

// size <= 0x38
class C_vt_003ABE9C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x34];
};

// size <= 0x40
class C_vt_003ABEA4 : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x3c];
};

// size <= 0x730
class C_vt_003ABEB4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x818F0 (this in EAX): becomes the current screen
    bool Func_82010();                  // 0x82010 (this ESI)
private:
    char m_data[0x72c];
};
// 0x82290: refreshes the five visible goal names and texts of a C_vt_003ABEB4 (screen on the
// stack, ret 4).
void __stdcall RefreshGoalTexts(C_vt_003ABEB4 *screen);

// size <= 0x4cc
class C_vt_003ABEBC : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Start(bool flag, int a, int b, int c);   // 0x73CE0 (this ECX, flag AL, ret 0xC)
    int        m_04;                    // +0x04 the picked entry
    char       m_08[2];
    CFeListPos m_list;                  // +0x0A cursor and count
    char       m_0E[2];
    struct Item                         // 8 bytes (p300_fron; p498_fe: starts at the text, as CMenuItem)
    {
        const unsigned short *text;     // +0x0
        bool locked;                    // +0x4 can't be picked
        char pad5[3];
    } m_items[101];                     // +0x10 (entry 0 is the optional "any" row)
    const unsigned short *m_texts[101]; // +0x338 the same texts
};
typedef char CheckSize_C_vt_003ABEBC[sizeof(C_vt_003ABEBC) == 0x4cc ? 1 : -1];

// size <= 0x58
class C_vt_003ABEC4 : public CScreen
{
public:
    void Slot0();
    void Slot1();

    struct Item                         // 8 bytes
    {
        int  textId;                    // +0x0 (placeholder)
        bool locked;                    // +0x4 can't be picked
        char pad5[3];
    };

    int        m_04;
    int        m_result;                // +0x08 the picked entry
    CFeListPos m_list;                  // +0x0C
    Item       m_items[9];              // +0x10
};

// size <= 0x708
class C_vt_003ABECC : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x704];
};

// size <= 0x9d0
class C_vt_003ABED4 : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x83500 (this=EBX, no stack arguments; returns true)

    char m_04[0x938 - 0x04];
    int  m_938;                         // +0x938 (cleared on entry; the song previewed)
    int  m_93C;                         // +0x93C option values, cleared by state C_vt_003AC184
    int  m_940;                         // +0x940
    char m_944[0x95C - 0x944];
    int  m_95C;                         // +0x95C the flags of the selected song (0x84A00)
    char m_960[0x9B8 - 0x960];
    int  m_9B8;                         // +0x9B8
    int  m_9BC;                         // +0x9BC
    int  m_9C0;                         // +0x9C0 (set to 1)
    char m_9C4[0x9D0 - 0x9C4];

    // The soundtrack helpers (0x849D0..0x84DD0). The song's flags choose one of four settings.
    bool SetSongChoice(int song, int choice);   // 0x84A00 (this=EBX, song=EDX, choice on the stack, ret 4)
};
typedef char CheckSize_C_vt_003ABED4[sizeof(C_vt_003ABED4) == 0x9D0 ? 1 : -1];

// size <= 0x10
class C_vt_003ABEDC : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc];
};

// size <= 0x850
class C_vt_003ABEE4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7BE00 (this on the stack, ret 4)
    void Func_7CB90(int sel);           // 0x7CB90 (this on the stack, sel ESI, ret 4; p174_fe: added, placeholder name): rebuilds the icon for entry `sel`
    void Func_7C210(int sel);           // 0x7C210 (this ECX, sel EAX; p174_fe: added, placeholder name; not decompiled)

    int  m_selection;                   // +0x04
    char m_pad08[0x808 - 0x08];
    int  m_808;                         // +0x808 (-1 after Activate)
    CFeListPos m_list;                  // +0x80C the entry list
    CMenuItem  m_items[7];              // +0x810 seven entries (8 bytes each)
    char m_pad848[8];                   // size kept at the old 0x850
};
typedef char CheckSize_C_vt_003ABEE4[sizeof(C_vt_003ABEE4) == 0x850 ? 1 : -1];

// size <= 0x6c
struct COnlinePlayerInput;
class C_vt_003ABEEC;
void Func_863F0(C_vt_003ABEEC *screen, COnlinePlayerInput *player);   // 0x863F0 (player=EAX, screen=ECX; placeholder name; declared screen first so the registers come out as the game's)
void Func_86D90(C_vt_003ABEEC *screen);   // 0x86D90 (screen=EAX; p172_fe, placeholder name): rebuilds the voice-mode menu
void Func_86E70(C_vt_003ABEEC *screen);   // 0x86E70 (screen=EAX; p172_fe, placeholder name): toggles the buddy presence menu

class C_vt_003ABEEC : public CScreen
{
public:
    void Slot0();                       // 0x86C60
    void Slot1();                       // 0x86D80
    bool Activate(bool a, bool instant); // 0x85F70 (this=EBX, two stack args, ret 8; returns true)
    void Func_86B50(int player);                // 0x86B50 (this on the stack, ret 4): polls the prompt (Slot0's result handler)
    void Func_86800(int player);                          // 0x86800 (this on the stack, ret 4; placeholder name)
    void Func_86910(int player);                          // 0x86910 (this on the stack, ret 4; placeholder name)
    void Func_86A20(int player);                          // 0x86A20 (this ESI; placeholder name)
    char m_04[0x62 - 0x04];             // +0x04
    bool m_62;                          // +0x62
    char m_63[0x6c - 0x63];
};

// size <= 0x24
class C_vt_003ABEF4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x20];
};

// size <= 0x10
// Attract/intro movie screen (g_screenMgr+0x37E4): slot 0 is its per-frame update.
typedef char CheckSize_C_vt_003ABE1C[sizeof(C_vt_003ABE1C) == 0xA4 ? 1 : -1];

class C_vt_003ABEFC : public CScreen
{
public:
    void Slot0();                       // 0x787C0
    void Slot1();                       // 0x20CD0 (empty)

    int   m_phase;                      // +0x04
    float m_fadeTime;                   // +0x08
    bool  m_streamReady;                // +0x0C
    bool  m_movieReady;                 // +0x0D
    bool  m_skippable;                  // +0x0E
    bool  m_keepMusic;                  // +0x0F
};
typedef char CheckSize_C_vt_003ABEFC[sizeof(C_vt_003ABEFC) == 0x10 ? 1 : -1];

// size <= 0x40
class C_vt_003ABF04 : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x3c];
};

// size <= 0x1c
class C_vt_003ABF14 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x18];
};

// size <= 0x6c8
class C_vt_003ABF1C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Start(int mode);               // 0x8C920 (this ESI, mode EAX; returns true: `mov al,1` at 0x8CDA2)
    void Func_8CDF0();                  // 0x8CDF0 (this=EDI; p13_fe, not decompiled)
    void Func_8D020();                  // 0x8D020 (this on the stack, ret 4; p13_fe, not decompiled)
    void ShowMenu(unsigned short count);    // 0x8D590 (this=EDI, count on the stack, ret 4; p13_fe)
    void ShowMenuTwo(unsigned short count); // 0x8D490 (this=EDI, count on the stack, ret 4): two bodies, columns 2
    void ShowMenuMode2(unsigned short count);   // the same body for mode 2, folded onto 0x8D490 by the linker (/OPT:ICF)
    void ShowMenuThree(unsigned short count);   // 0x8D330 (this=EDI, count on the stack, ret 4): three bodies, columns 3; p213_fe
private:
    char m_data[0x6c4];
};

// size <= 0x13b0
class C_vt_003ABF34 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x13ac];
};

// size <= 0xe8
class C_vt_003ABF3C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xe4];
};

// size <= 0x2c
class C_vt_003ABF44 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x80290 (this on the stack, ret 4)
    void Func_806D0();                  // 0x806D0 (this on the stack, ret 4; p16_fe, placeholder name): re-opens the +0xD80 prompt for the cursor item at +8
public:
    int  m_selection;                   // +0x04, cleared by state C_vt_003AC1D0's init
private:
    char m_data[0x24];
};

// size <= 0x4
class C_vt_003ABF4C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
};

// size <= 0x28
class C_vt_003ABF54 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x24];
};

// size <= 0x18
class C_vt_003ABF5C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_80FF0();                  // 0x80FF0 (this=ESI; p19_fe, placeholder name): shows the selected car's name once the lobby is idle
private:
    char m_data[0x14];
};

// size <= 0x70
class C_vt_003ABF7C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x6c];
};

// size <= 0x50
class C_vt_003ABF84 : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x4c];
};

// size <= 0x160
class C_vt_003ABF94 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x15c];
};

// size <= 0xf30
class C_vt_003ABF9C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xf2c];
};

// size <= 0x38
class C_vt_003ABFA4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0xA66A0 (this on the stack, ret 4). Heads the TU after online/C_vt_003ABDFC.cpp.
    // esc694: declared __stdcall (a member's `this` is then pushed): the call is an unresolved external in the
    // whole-program link (the body is COnlineScreen3ABFA4::Activate), which took this in ECX (0x6EBF0).
    void __stdcall Activate();
private:
    char m_data[0x34];
};

// size <= 0x58
class C_vt_003ABFAC : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x54];
};

// size <= 0xc
class C_vt_003ABFB4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x84
class C_vt_003ABFBC : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7ADF0 (this in EAX; W4A flow_006)
    void BuildItems();                  // 0x7B320 (this ESI; p211_fe: not decompiled)
    int             m_04;               // +0x04 the choice (see CUnlockMenuView): the list's cursor
    int             m_08;               // +0x08
    int             m_0C;               // +0x0C
    int             m_10;               // +0x10 (-1 on activation)
    CFeListPos      m_list;             // +0x14
    CMenuItem       m_menu[9];          // +0x18
    unsigned short *m_texts[9];         // +0x60 (64 UTF-16 units each, from g_feTextHeap)
};
typedef char CheckSize_C_vt_003ABFBC[sizeof(C_vt_003ABFBC) == 0x84 ? 1 : -1];

// size <= 0x48
class C_vt_003ABFC4 : public CScreenItemI14
{
public:
    void Slot0();
    void Slot1();
    void Slot2(int arg);
    void Slot3(int arg);
private:
    char m_data[0x44];
};

// size <= 0x58
class C_vt_003ABFD4 : public CScreen
{
public:
    void Slot0();                       // 0x82BB0 (850 bytes)
    void Slot1();                       // 0x82F10
    bool Func_828F0(bool x);            // 0x828F0 (this EBX, x on the stack, ret 4; p36_fe; returns true: mov al,1)
    void Func_82F30(int i);             // 0x82F30 (this=EAX, i=ECX; p122_fe)
    char m_04[0x54 - 0x04];             // +0x04
    bool m_54;                          // +0x54 (set while the screen is being left)
    char m_55[3];
};

// size <= 0x50
class C_vt_003ABFDC : public CScreen
{
public:
    void Slot0();                       // 0x7A6C0 (1220 bytes)
    void Slot1();
    void StoreName();                   // 0x7AB90 (this=ESI): copies the typed name out and hides the keyboard
    void HideKeyboard();                // 0x7AC20 (this=EAX)

    char            m_04[0x40 - 0x04];
    unsigned short *m_name0;            // +0x40 destination of the first text
    unsigned short *m_name1;            // +0x44 destination of the second text
    unsigned short  m_field;            // +0x48 which text is being edited (0, 1; 2 = done)
    char            m_4a[2];
    char            m_keyboard;         // +0x4C 1 while the on-screen keyboard is up
    char            m_4d[3];
};

// size <= 0x1c
class C_vt_003ABFE4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x85440 (this in EAX): becomes the current screen

    int  m_selection;                   // +0x04
private:
    char m_data[0x14];
};

// size <= 0x54
class C_vt_003ABFEC : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool PollPrompt();                  // 0x780D0 (tail-called by Slot0 phase 0; ignores this)
    bool Func_78160();                  // 0x78160 (this EAX; Slot0 phase 1; returns true)
private:
    char m_data[0x50];
};

// size <= 0x10
class C_vt_003ABFF4 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc];
};

// size <= 0x4
class C_vt_003ABFFC : public CScreen
{
public:
    void Slot0();                       // 0x20CD0 (empty)
    void Slot1();                       // 0x20CD0 (empty)
};

// A second screen class with both slots empty. Its vtable is identical to 0x3ABFFC, so the
// linker's ICF folded the two (the constructor stores 0x3ABFFC twice, as immediates: the
// compiler still saw two different vtables).
class C_vt_003ABFFC_2 : public CScreen
{
public:
    void Slot0();
    void Slot1();
};

// size <= 0x10
class C_vt_003AC004 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool AllGoalsMet();                 // 0x828C0 (this EAX): all five goals of group m_data[0] done
private:
    char m_data[0xc];
};

// size <= 0x4
class C_vt_003AC00C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x73AE0 (screens_006; this on the stack, ret 4)
};

// size <= 0x10
class C_vt_003AC014 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x778D0 (this on the stack, ret 4; W4A flow_005)
private:
    char m_data[0xc];
};

// size <= 0xcc
class C_vt_003AC02C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc8];
};

// size <= 0x94
// The language select screen (g_screenMgr+0x3200, headdu.cpp): picks English, German (Du) or
// Spanish and loads Data/Global??.bin and Data/Head??.bin into the two text-bank buffers.
class C_vt_003AC034 : public CScreen
{
public:
    void Slot0();                       // 0x776D0
    void Slot1();                       // 0x778C0: restart the loads (state 0x18)
    bool Activate();                    // 0x774B0 (this in EBX)

    unsigned short m_title[0x40];       // +0x04 the prompt text
    void          *m_globalBuf;         // +0x84 destination of Data/Global??.bin
    void          *m_headBuf;           // +0x88 destination of Data/Head??.bin
    bool           m_chosen;            // +0x8C a language has been picked
    bool           m_globalLoaded;      // +0x8D
    bool           m_headLoaded;        // +0x8E
    char           m_8F;
    int            m_state;             // +0x90 1/0x18 = start the loads, 2 = loading, 0x17 = done
};
typedef char CheckSize_C_vt_003AC034[sizeof(C_vt_003AC034) == 0x94 ? 1 : -1];

// size <= 0x10
class C_vt_003AC03C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show(int mode);                // 0x81090 (this and mode on the stack, ret 8; was CExtrasMode::Show)
    void Func_812A0(int mode);          // 0x812A0 (this=ECX, mode=EAX): stores the mode, sets the title text
    void Func_81320(int index);         // 0x81320 (this=EAX, index=ESI): shows the list entry's text
private:
    char m_data[0xc];
};

// size <= 0x38
class C_vt_003AC044 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_720B0();                  // 0x720B0 (this=EAX): refreshes the lobby prompt overlay's flags
    char  m_04[0x10 - 0x04];
    unsigned __int64 m_id;                        // +0x10 (0 = none)
    char  m_18[0x35 - 0x18];
    bool  m_35;                         // +0x35 the help text is stale
    char  m_36[2];
};
typedef char CheckSize_C_vt_003AC044[sizeof(C_vt_003AC044) == 0x38 ? 1 : -1];

// size <= 0x3c
class C_vt_003AC04C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Func_84E20();                  // 0x84E20 (this EAX; p36_fe, p38_fe: returns true)
private:
    char m_data[0x38];
};

// size <= 0x8
class C_vt_003AC054 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x722C0 (screens_002; this=ECX, b on the stack, canRestart=AL, ret 4): opens the pause menu
    // (called by the flow state C_vt_003AC124).
    bool Open(bool canRestart, bool b);

    bool m_04;                          // +0x4 (b)
    bool m_05;                          // +0x5 (canRestart)
    char m_06[2];
};

// size <= 0x4
class C_vt_003AC05C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x7AC40 (this on the stack, ret 4; W4A flow_006)
private:
};

// size <= 0x8
class C_vt_003AC064 : public CScreenI12
{
public:
    void Slot0();
    void Slot1();
    // 0x70B40 (screens_001; this=EAX, index=ESI): becomes the current screen showing the text
    // g_feStepTextIds[index] under the 0x555A88 widget (flow state 0x64BD0).
    bool Show(int index);

    bool m_flag;                        // +0x04 (cleared on activation)
};
extern const int g_feStepTextIds[];     // 0x0038E9BC

// size <= 0x18
class C_vt_003AC06C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x86F70 (this in ECX, textId in EAX, the rest on the stack, ret 0xC): becomes the
    // current screen showing a message. Returns true (`mov al,1` on both exits; no caller tests it).
    bool Show(int textId, int style, bool arg, float value);
private:
    char m_data[0x14];
};

// size <= 0x18
class C_vt_003AC084 : public CScreen
{
public:
    void Slot0();                       // 0x968F0
    void Slot1();                       // 0x20CD0 (empty)
private:
    char m_data[0x14];
};

// Derived without overrides, so its vtable equals 0x3AC084 and ICF folded the two (stored as
// two separate immediates in the constructor, unlike the CSE'd runs of one class).
class C_vt_003AC084_2 : public C_vt_003AC084
{
};

// size <= 0x1790
class C_vt_003AC08C : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x178c];
};

// size <= 0xc20
class C_vt_003AC094 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xc1c];
};

// size <= 0x4
class C_vt_003AC09C : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Show();                        // 0x7EB60 (this on the stack, ret 4; returns true)
    void Func_7EE90();                  // 0x7EE90 (this unused; result 0x1B)
    void Func_7EF80();                  // 0x7EF80 (this unused; result 0x1A; plays a sound)
private:
};

// size <= 0x17c
class C_vt_003AC0A4
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    bool Func_72FE0();                  // 0x72FE0 (this=ESI): steps the tally rows; true when finished
    void Func_73950();                  // 0x73950 (this=EAX): queues the result row for the race state
    void Func_732E0();                  // 0x732E0 (this=ESI): queues the crash-breaker award rows
    void Func_739F0(bool flag);         // 0x739F0 (this=EAX, flag=DL): queues the result rows
    void Func_73060();                  // 0x73060 (this=EAX): queues all the result rows (p368_fron)
    void Func_73490(bool flag);         // 0x73490 (this=ESI, flag on the stack, ret 4): not decompiled (p368_fron)
private:
    char m_data[0x178];
};

// size <= 0xc
class C_vt_003AC0B0 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x8];
};

// size <= 0x54
class C_vt_003AC0B8 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // p23_fe (added): 0xAB320 (this on the stack, filter on the stack, ret 8; returns true) and
    // 0xAB750 (this=EBX): the options-style game filter screen.
    bool Func_AB320(const struct SLobbyFilter *filter);
    void Func_AB750();
private:
    char m_data[0x50];
};

// size <= 0x20
class C_vt_003AC0C0 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0x1c];
};

// size <= 0x28
class C_vt_003AC0C8 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    // 0x85170 (this=EAX): resets the cursor and sets the item count to 4; returns true.
    bool Activate();

    unsigned short m_cursor;            // +0x04
    short          m_count;             // +0x06
private:
    char m_data[0x24 - 4];
};

// size <= 0x60
// The controller (vibration) options screen (g_screenMgr+0x22C0).
class C_vt_003AC0D0 : public CScreen
{
public:
    void Slot0();                       // 0x83270
    void Slot1();                       // 0x834F0
    bool Func_82FC0(bool x);            // 0x82FC0 (this EAX, x on the stack, ret 4; p36_fe; returns true: mov al,1 at 0x83258, esc531)

    unsigned short m_cursor;            // +0x04
    unsigned short m_count;             // +0x06
    char           m_08[0x58 - 0x08];
    int            m_mode;              // +0x58 (1: in game, one player's pad only)
    bool           m_accepted;          // +0x5C
    char           m_5D[3];
};

// size <= 0x30
class C_vt_003AC0D8 : public CScreen
{
public:
    void Slot0();                       // 0x74C60 (2412 bytes)
    void Slot1();                       // 0x755D0
    void Func_74750(bool state, bool title);   // 0x74750 (this=EAX, state=CL, title on the stack, ret 4)
    bool Func_74940(int a, int mode, int b);   // 0x74940 (this and 3 arguments on the stack, ret 0x10)
    int  m_04;                          // +0x04 the page (0-4)
    int  m_08;                          // +0x08
    int  m_0C;                          // +0x0C (the picker's state, set by 0x74940)
    bool m_10;                          // +0x10 (cleared by Slot1)
    char m_11;                          // +0x11
    bool m_12;                          // +0x12
    char m_13;                          // +0x13
    short m_14;                         // +0x14 the page's selection (m_08 as a short)
    short m_16;                         // +0x16 number of items (3)
    struct SItem {
        const unsigned short *text;     // +0x00 region name
        bool locked;                    // +0x04 region not available
        bool hasContent;                // +0x05 vehicles or events in it
        short pad06;
    } m_items[3];                       // +0x18..0x30
};
typedef char CheckSize_C_vt_003AC0D8[sizeof(C_vt_003AC0D8) == 0x30 ? 1 : -1];
typedef char CheckSize_C_vt_003AC0D8[sizeof(C_vt_003AC0D8) == 0x30 ? 1 : -1];

// size <= 0xbc
class C_vt_003AC0E0 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Activate();                    // 0x85700 (this in EBX)
    void Func_85880(int a);             // 0x85880 (this EAX, a on the stack, ret 4)
    void Func_85AC0();                  // 0x85AC0 (this EDI; not decompiled)
    void Func_85DB0();                  // 0x85DB0 (this ESI; not decompiled)
private:
    char m_data[0xb8];
};

// size <= 0x10
class C_vt_003AC0E8 : public CScreen
{
public:
    void Slot0();                       // 0x70CB0
    void Slot1();                       // 0x7F9C0 (screens_019: tail jump to ResetSaveFlows)
private:
    char m_data[0xc];
};

// size <= 0xd50
class C_vt_003AC0F0 : public CScreen
{
public:
    void Slot0();
    void Slot1();
private:
    char m_data[0xd4c];
};

// size <= 0x6c8
class C_vt_003AC0F8 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void Func_79360();                  // 0x79360 (this=EDI)
    void Func_79590();                  // 0x79590 (this on the stack, ret 4)
    void ShowMenuTwoCols(unsigned short count);   // 0x79A00 (this=EDI, count on the stack, ret 4): two columns, 2 items
    void ShowMenuThreeCols(unsigned short count); // 0x79880 (this=EDI, count on the stack, ret 4): three columns, 3 items
    void ShowMenuOneCol(unsigned short count);    // 0x79B20 (this=EDI, count on the stack, ret 4): one column, 1 item (modes 2 and 3)
    int  Mode() const { return m_mode; }   // +0x6C4 (0 or 1 while the screen is idle)
private:
    char m_data[0x6c0];
    int  m_mode;
};

// Front-end screen state at 0x557880..0x557A70 (owned elsewhere; names are placeholders).
// 0x557880 is really a larger front-end object: +0x1D8 = g_feWidgets (0x557A58), +0x1E4 =
// g_feScreenPhase, +0x1F0 = g_feCurrentScreen, +0x1F8 = g_feStrings; 0x63670 resets it.
// MERGE ITEM: one CFrontEnd class for 0x557880..0x559080.
#include "core/vec4.h"
#include "frontend/fefade.h"            // CFeFade (0x557880, Reset = 0x63670)
extern CFeFade g_feFade;                // 0x00557880 (+0x00: the normal item colour)
extern CVec4   g_feColourHighlight;     // 0x005578A0 (g_feFade+0x20)
extern void   *g_feCurrentScreen;       // 0x00557A70
extern float   g_feScreenTimer;         // 0x00557A5C
extern int     g_feScreenPhase;         // 0x00557A64
extern bool    g_feFlag_55927D;         // 0x0055927D
extern bool    g_feFlag_55927C;         // 0x0055927C (p19_fe: set while the car slots wait to be applied)
extern bool    g_feFlag_55927E;         // 0x0055927E
extern bool    g_feFlag_55927F;         // 0x0055927F

class CScreenMgr
{
public:
    CScreenMgr();

    C_vt_003ABFEC  m_s0000;
    C_vt_003ABEEC  m_s0054;
    C_vt_003ABF74  m_s00C0;
    C_vt_003ABE1C  m_s0214;
    C_vt_003AC044  m_s02B8;
    C_vt_003ABEE4  m_s02F0;
    C_vt_003AC0E0  m_s0B40;
    C_vt_003AC014  m_s0BFC;
    C_vt_003AC054  m_s0C0C;
    C_vt_003AC00C  m_s0C14;
    C_vt_003ABEA4  m_s0C18;
    C_vt_003ABFC4  m_s0C58;
    C_vt_003ABF04  m_s0CA0;
    C_vt_003AC0D8  m_s0CE0;
    C_vt_003ABE6C  m_s0D10;
    C_vt_003ABE0C  m_s0D1C;
    C_vt_003ABE3C  m_s0D28;
    C_vt_003ABEDC  m_s0D78;
    C_vt_003AC064  m_s0D88;
    C_vt_003AC0A4  m_s0D90;
    C_vt_003ABDE4  m_s0F0C;
    C_vt_003ABFBC  m_s0F14;
    C_vt_003ABEC4  m_s0F98;
    C_vt_003ABE24  m_s0FF0;
    C_vt_003ABFB4  m_s0FF8;
    C_vt_003ABF44  m_s1004;
    C_vt_003ABE9C  m_s1030;
    C_vt_003AC004  m_s1068;
    C_vt_003ABF5C  m_s1078;
    C_vt_003AC03C  m_s1090;
    C_vt_003ABEB4  m_s10A0;
    C_vt_003ABE5C  m_s17D0;
    C_vt_003AC0B0  m_s17D8;
    C_vt_003ABF54  m_s17E4;
    C_vt_003AC09C  m_s180C;
    C_vt_003ABEF4  m_s1810;
    C_vt_003AC0C8  m_s1834;
    C_vt_003ABFD4  m_s185C;
    C_vt_003AC04C  m_s18B4;
    C_vt_003ABED4  m_s18F0;
    C_vt_003AC0D0  m_s22C0;
    C_vt_003AC05C  m_s2320;
    C_vt_003ABFE4  m_s2324;
    C_vt_003ABF1C  m_s2340;
    C_vt_003AC0F8  m_s2A08;
    C_vt_003ABE2C  m_s30D0;
    C_vt_003ABE4C  m_s3174;
    C_vt_003AC0E8  m_s3184;
    C_vt_003ABFDC  m_s3194;
    C_vt_003ABF14  m_s31E4;
    C_vt_003AC034  m_s3200;
    C_vt_003ABF7C  m_s3294;
    C_vt_003ABEBC  m_s3304;
    C_vt_003ABFF4  m_s37D0;
    C_vt_003ABF4C  m_s37E0;
    C_vt_003ABEFC  m_s37E4;
    C_vt_003ABE94  m_s37F4;
    C_vt_003AC06C  m_s37F8;
    C_vt_003ABF34  m_s3810;
    C_vt_003ABDFC  m_s4BC0;
    C_vt_003ABE54  m_s4BFC;
    C_vt_003ABE8C  m_s4CEC;
    C_vt_003ABE7C  m_s4D20;
    C_vt_003ABE44  m_s6840;
    C_vt_003ABE34  m_s684C;
    C_vt_003ABE04  m_s6BE0;
    C_vt_003AC0C0  m_s6C3C;
    C_vt_003ABF94  m_s6C5C;
    C_vt_003ABDEC  m_s6DBC;
    C_vt_003ABE14  m_s6DF4;
    C_vt_003AC084  m_s6E20;
    char           m_pad6E38[0x8];
    C_vt_003ABF9C  m_s6E40;
    C_vt_003AC08C  m_s7D70;
    C_vt_003AC084_2  m_s9500;
    C_vt_003ABFA4  m_s9518;
    C_vt_003ABE74  m_s9550;
    C_vt_003AC0B8  m_sAEA0;
    C_vt_003AC02C  m_sAEF4;
    C_vt_003ABF3C  m_sAFC0;
    C_vt_003ABFAC  m_sB0A8;
    C_vt_003ABDF4  m_sB100;
    C_vt_003ABECC  m_sB570;
    C_vt_003ABFFC  m_sBC78;
    C_vt_003ABFFC_2  m_sBC7C;
    C_vt_003ABF84  m_sBC80;
    C_vt_003ABE64  m_sBCD0;
    C_vt_003AC094  m_sBDA0;
    C_vt_003ABE84  m_sC9C0;
    C_vt_003AC0F0  m_sD020;
};

extern CScreenMgr g_screenMgr;         // 0x00559390

// 0x722C0 (the pause/results menu) is C_vt_003AC054::Open above; the OpenPauseMenu free-function
// view was removed in esc54 (its only caller, C_vt_003AC124, calls the member).

// Inlined at the top of every screen's activation (0x85440, 0x86F70, 0x765E0, ...).
inline void SetCurrentScreen(void *screen)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
}

#endif
