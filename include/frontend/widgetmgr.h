// Front-end widget manager: the global at 0x0054FF30 that holds one instance of every
// front-end widget class (interface I11, two virtual slots each; see docs/research/classes.md).
// Built by 0x000603A0 from .CRT$XCU segment 109. Class names are the vtable placeholders from
// config/vtables.csv; sizes come from the member offsets in the constructor (upper bounds).
#ifndef FRONTEND_WIDGETMGR_H
#define FRONTEND_WIDGETMGR_H

#include "frontend/component.h"

// I11: slot 0 pops 4 bytes of arguments, slot 1 none. Roles still unknown.
class CWidget
{
public:
    virtual int  Slot0(int arg) = 0;
    virtual void Slot1() = 0;
};

#define DECLARE_WIDGET_METHODS public:     int  Slot0(int arg);     void Slot1();

class C_vt_003AB478 : public CWidget       // size <= 0x88
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x84];
};

class C_vt_003AB480 : public CWidget       // size <= 0x6c
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x68];
};

class C_vt_003AB488 : public CWidget       // size <= 0xe0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xdc];
};

class C_vt_003AB490 : public CWidget       // size <= 0x2c
{
    DECLARE_WIDGET_METHODS
public:
    void SetText(int style, const unsigned short *text);   // 0xC9240 (this ECX, style EAX)
private:
    char m_data[0x28];
};

class C_vt_003AB498 : public CWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x2c];
};

class C_vt_003AB4A0 : public CWidget       // size <= 0x1c
{
    DECLARE_WIDGET_METHODS
public:
    void Refresh();                                         // 0xD3AF0 (this EDI)
private:
    char m_data[0x18];
};

class C_vt_003AB4A8 : public CWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x3c];
};

class C_vt_003AB4B0 : public CWidget       // size <= 0x1c
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x18];
};

class C_vt_003AB4B8 : public CWidget       // size <= 0x258
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x254];
};

class C_vt_003AB4C0 : public CWidget       // size <= 0x78
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x74];
};

class C_vt_003AB4C8 : public CWidget       // size <= 0xf0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xec];
};

class C_vt_003AB4D0 : public CWidget       // size <= 0x9f0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x9ec];
};

class C_vt_003AB4D8 : public CWidget       // size <= 0xc
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x8];
};

class C_vt_003AB4E0 : public CWidget       // size <= 0x268
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x264];
};

class C_vt_003AB4E8 : public CWidget       // size <= 0x100
{
    DECLARE_WIDGET_METHODS
private:
    char             m_data04[0x1c];
    C_vt_003A9AEC    m_component;          // +0x20
    char             m_data70[0x90];
};

class C_vt_003AB4F0 : public CWidget       // size <= 0x70
{
    DECLARE_WIDGET_METHODS
public:
    bool Open(int mode);                                    // 0xB9620 (this on the stack)
    void Close();                                           // 0xBA990 (this EAX)
    void FadeTo(float target);                              // 0xB9D10 (this ESI)
    void Start(int mode);                                   // 0xB9C30 (this ESI)
    void Update();                                          // 0xBA100 (this ESI)

    // Fields as used by the screens that drive it inline (placeholders).
    char   m_04[4];
    short  m_layer;                     // +0x08
    bool   m_active;                    // +0x0A
    bool   m_0b;                        // +0x0B
    char   m_0c[0x20 - 0x0c];
    int    m_handle;                    // +0x20
    char   m_24[0x5c - 0x24];
    float  m_fade;                      // +0x5C
    float  m_fadeTime;                  // +0x60
    bool   m_64;                        // +0x64
    bool   m_65;                        // +0x65
    bool   m_66;                        // +0x66
    bool   m_67;                        // +0x67
    bool   m_68;                        // +0x68
    char   m_style;                     // +0x69
    char   m_6a[6];
};

class C_vt_003AB4F8 : public CWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x1c];
};

class C_vt_003AB500 : public CWidget       // size <= 0x208
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x204];
};

class C_vt_003AB508 : public CWidget       // size <= 0x50
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x4c];
};

class C_vt_003AB510 : public CWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x2c];
};

class C_vt_003AB518 : public CWidget       // size <= 0xb4
{
    DECLARE_WIDGET_METHODS
public:
    bool IsDone();                                          // 0xC3C70 (this EAX)
private:
    char m_data[0xb0];
};

class C_vt_003AB520 : public CWidget       // size <= 0x1c8
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x1c4];
};

class C_vt_003AB528 : public CWidget       // size <= 0x38
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x34];
};

class C_vt_003AB530 : public CWidget       // size <= 0xc0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xbc];
};

class C_vt_003AB538 : public CWidget       // size <= 0x5e0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x5dc];
};

class C_vt_003AB540 : public CWidget       // size <= 0x870
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x86c];
};

class C_vt_003AB548 : public CWidget       // size <= 0x30
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x2c];
};

class C_vt_003AB550 : public CWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x3c];
};

class C_vt_003AB558 : public CWidget       // size <= 0xd8
{
    DECLARE_WIDGET_METHODS
public:
    // 0xF0EA0 (this ESI, flag CL, the rest on the stack): lays out a vertical menu.
    void Setup(float x, float y, float itemH, float gap, short *cursor, struct CMenuItem *items, bool flag, float width);
private:
    char m_data[0xd4];
};

class C_vt_003AB560 : public CWidget       // size <= 0xe90
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xe8c];
};

class C_vt_003AB568 : public CWidget       // size <= 0x690
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x68c];
};

class C_vt_003AB570 : public CWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x3c];
};

class C_vt_003AB578 : public CWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x3c];
};

class C_vt_003AB580 : public CWidget       // size <= 0x40
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x3c];
};

class C_vt_003AB588 : public CWidget       // size <= 0x5c
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x58];
};

class C_vt_003AB590 : public CWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x1c];
};

class C_vt_003AB598 : public CWidget       // size <= 0x1c
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x18];
};

class C_vt_003AB5A0 : public CWidget       // size <= 0x98
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x94];
};

class C_vt_003AB5A8 : public CWidget       // size <= 0x3220
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x321c];
};

class C_vt_003AB5B0 : public CWidget       // size <= 0x20
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x1c];
};

class C_vt_003AB5B8 : public CWidget       // size <= 0xf0
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xec];
};

class C_vt_003AB5C0 : public CWidget       // size <= 0x38
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x34];
};

class C_vt_003AB5C8 : public CWidget       // size <= 0xd8
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0xd4];
};

class C_vt_003AB5D0 : public CWidget       // size <= 0xb8
{
    DECLARE_WIDGET_METHODS
public:
    void Func_D4700(int a, int b, int c);                   // 0xD4700 (this on the stack, c in EDX)
private:
    char m_data[0xb4];
};

class C_vt_003AB5D8 : public CWidget       // size <= 0x48
{
    DECLARE_WIDGET_METHODS
private:
    char m_data[0x44];
};

#undef DECLARE_WIDGET_METHODS

// Layout checks (VC 7.1 has no static_assert).
typedef char CheckSize_C_vt_003AB4F0[sizeof(C_vt_003AB4F0) == 0x70 ? 1 : -1];

class CWidgetMgr
{
public:
    CWidgetMgr();

    C_vt_003AB4F0  m_w0000;
    C_vt_003AB4D0  m_w0070;
    C_vt_003AB4B0  m_w0A60;
    C_vt_003AB4A0  m_w0A7C;
    C_vt_003AB490  m_w0A98;
    C_vt_003AB558  m_w0AC4;
    C_vt_003AB4C8  m_w0B9C;
    C_vt_003AB588  m_w0C8C;
    C_vt_003AB4F8  m_w0CE8;
    C_vt_003AB4C0  m_w0D08;
    C_vt_003AB5D0  m_w0D80;
    C_vt_003AB528  m_w0E38;
    C_vt_003AB5A0  m_w0E70;
    C_vt_003AB5C0  m_w0F08;
    C_vt_003AB5A8  m_w0F40;
    C_vt_003AB540  m_w4160;
    C_vt_003AB4A8  m_w49D0;
    C_vt_003AB590  m_w4A10;
    C_vt_003AB550  m_w4A30;
    C_vt_003AB498  m_w4A70;
    C_vt_003AB548  m_w4AA0;
    C_vt_003AB510  m_w4AD0;
    C_vt_003AB5B8  m_w4B00;
    C_vt_003AB560  m_w4BF0;
    C_vt_003AB508  m_w5A80;
    C_vt_003AB480  m_w5AD0;
    C_vt_003AB598  m_w5B3C;
    C_vt_003AB520  m_w5B58;
    C_vt_003AB570  m_w5D20;
    C_vt_003AB530  m_w5D60;
    C_vt_003AB4B8  m_w5E20;
    C_vt_003AB5D8  m_w6078;
    C_vt_003AB4E8  m_w60C0;
    C_vt_003AB4E0  m_w61C0;
    C_vt_003AB578  m_w6428;
    C_vt_003AB488  m_w6468;
    C_vt_003AB5C8  m_w6548;
    C_vt_003AB500  m_w6620;
    C_vt_003AB580  m_w6828;
    C_vt_003AB478  m_w6868;
    C_vt_003AB538  m_w68F0;
    C_vt_003AB5B0  m_w6ED0;
    C_vt_003AB568  m_w6EF0;
    C_vt_003AB518  m_w7580;
    C_vt_003AB4D8  m_w7634;
};

extern CWidgetMgr g_widgetMgr;          // 0x0054FF30

#endif
