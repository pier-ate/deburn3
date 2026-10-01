// Flags case: switch statements compiled to jump tables.
// 0x173D0 UpdateNumberSeparators(): switch on a global language id, cases 4..10, through a
//         byte index table plus a 3-entry jump table; the default arm is reused for 7..9.
// 0x10FBC0 CEntity::Category() const: this in ECX; switch on a plain `char` field
//         (movsx: so `char` is signed and /J is off), with a global loaded before the switch.
// TARGET 0x000173d0 ?UpdateNumberSeparators@@
// TARGET 0x0010fbc0 ?Category@CEntity@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

int     g_language;             // 0x45B9BC
unsigned short g_thousandsSep[2];   // 0x3F7B00
unsigned short g_decimalSep[2];     // 0x3F7B04

NOINL void UpdateNumberSeparators()
{
    int thousands, decimal;
    switch (g_language) {
    case 4:
        thousands = ' ';
        decimal = '.';
        break;
    case 5:
    case 6:
    case 10:
        thousands = '.';
        decimal = ',';
        break;
    default:
        thousands = ',';
        decimal = '.';
        break;
    }
    g_thousandsSep[0] = (unsigned short)thousands;
    g_decimalSep[0] = (unsigned short)decimal;
}

struct COwner { char pad[0x242b]; char team; };
struct CEntity
{
    char    kind;               // +0x00
    char    pad[0xb];
    COwner *owner;              // +0x0C
    int Category() const;
};

char g_localTeam;               // 0x73BB8C
const bool g_interacts[7][7] = { { true } };   // 0x39AE50

// Two details matter here:
//  * the global is read into an int before the switch (that's why it is loaded first, and why
//    the compare is an int subtract + neg/sbb instead of a byte cmp + setne);
//  * cases 5..7 are listed and there is no default label, so the jump table covers 0..7.
//    With `default:` (or no 5..7 cases), the table shrinks to 0..4.
NOINL int CEntity::Category() const
{
    int localTeam = g_localTeam;
    switch (kind) {
    case 0:
    case 2:
        return 0;
    case 1:
        return 1;
    case 3:
        return 2;
    case 4:
        return owner->team == localTeam ? 3 : 5;
    case 5:
    case 6:
    case 7:
        return 6;
    }
    return 6;
}

NOINL bool Interacts(const CEntity *a, const CEntity *b)
{
    return g_interacts[a->Category()][b->Category()];
}

CEntity g_ents[4];
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int i, int lang)
{
    g_language = lang;
    UpdateNumberSeparators();
    g_language = 1;
    UpdateNumberSeparators();
    if (Interacts(&g_ents[i], &g_ents[0])) g_sink = 1;
    int a = g_ents[i].Category(), b = g_ents[1].Category();
    if (a == 1 && b == 5) g_sink = 2;
}
