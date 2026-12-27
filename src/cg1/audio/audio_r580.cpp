// audio_r580: the game's source file of row 580 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// (q37x) All code reads this file's copy of the header's 10 (0x003A7F34): its name for the other files.
#define krTen g_k3A7F34
extern const float g_k3A7F34;
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"            // g_k3A69B4
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "camera/emitterspec.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order (row 580 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float g_k3A7F38 = 0.375f;                   // 0x003A7F38

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants580(float r) { return r * krPi; }

// The bank loader's owner (the sound-bank list's first dword): RenderWare-side loader state.
struct SBankOwner
{
    void *list;                         // +0x00 the loaded RenderWare sound list
    char  pad04[0x2C - 0x04];
    int   status;                       // +0x2C 1 = failed, 2 = done
};

// The bank object (SBankNode::bank) as 0x1C9C80 / 0x1C9660 sees it.
struct SBankRaw
{
    char          pad000[0x370];
    char          name[0x28];           // +0x370 path, backslash separators
    void         *list;                 // +0x398 (CSoundBank::m_list)
    void         *handle;               // +0x39C (CSoundBank::m_39c) slot handle
    int           size;                 // +0x3A0 the size argument
    int           state;                // +0x3A4 (0x100 = just built / a load is pending)
    unsigned char refs;                 // +0x3A8
    char          pad3a9;
    char          flag;                 // +0x3AA the load flags argument
    bool          loaded;               // +0x3AB
};
bool __stdcall BankRead(const char *name, int slot, SBankOwner *owner, SBankRaw *bank, int size);
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags);

struct SBankNode { SBankNode *next; SBankNode *prev; CSoundBank bank; };
struct SBankFree { char pad[0x10]; SBankNode *head; };
struct SBankListRaw { char pad[0x30]; SBankFree *free; SBankNode *head; };


// FUNCTION: 0x001c9c30
bool CBankSlots::Layout(int base)
{
    CONV_STACK(base);
    int &origin = *(int *)&m_pad00[8];
    if (!origin)
        origin = base;
    int offset = origin;
    for (int i = 0; i < m_count; i++) {
        m_slots[i].m_loaded = false;
        m_slots[i].m_handle = offset;
        offset += m_slots[i].m_id;
    }
    return true;
}

static inline SBankRaw *BankOfNode(SBankNode *node) { return node ? (SBankRaw *)&node->bank : 0; }

// FUNCTION: 0x001c9c80 ?Load@CSoundBankList@@QAEPAXPBDHH@Z
// esc78: BankRead declares name before slot; with (slot, owner, name, ..) the two zero register args
// were set up name (EDI) first, the game sets slot (ECX) first (R9: right to left in declaration order).
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    SBankListRaw *list = (SBankListRaw *)this;
    size_t len = strlen(name);
    for (char *c = (char *)name; len != 0; c++, len--)
        if (*c == '/')
            *c = 0x5C;   // backslash
    SBankRaw *bank = 0;
    for (SBankNode *node = list->head; node; node = node->next) {
        SBankRaw *b = BankOfNode(node);
        if (_stricmp(b->name, name) == 0) {
            bank = b;
            break;
        }
    }
    if (bank) {
        if (bank->loaded) {
            bank->refs++;
            return bank;
        }
        if (bank->state == 0x100)
            bank->loaded = true;
        else
            bank->loaded = BankRead(name, 0, *(SBankOwner **)this, bank, size);
        if (!bank->loaded)
            return 0;
        bank->flag = (char)flags;
        return bank;
    }
    for (SBankNode *node = list->head; node; node = node->next) {
        SBankRaw *b = (SBankRaw *)&node->bank;
        unsigned st = b->state;
        if (!(st & 0x100)) {
            BankRead(0, 0, *(SBankOwner **)this, b, 0);
            return 0;
        }
    }
    SBankNode *fresh = list->free->head;
    if (!fresh)
        return 0;
    list->free->head = fresh->next;
    if (fresh->next)
        fresh->next->prev = 0;
    SBankNode *head = list->head;
    if (!head) {
        fresh->next = 0;
    } else {
        fresh->next = head;
        head->prev = fresh;
    }
    list->head = fresh;
    int slot = ((CBankSlots *)this)->Mark(size);
    BankRead(name, slot, *(SBankOwner **)this, (SBankRaw *)&fresh->bank, size);
    return 0;
}

// FUNCTION: 0x001c9de0 ?Unload@CSoundBankList@@QAEXPAX@Z
// Drops one reference to a loaded bank; on the last one it frees the bank, releases its slot id and moves
// its list node from the loaded list onto the free list.
void CSoundBankList::Unload(void *bank)
{
    // matching (permuter_near1103b): `id` is a two-definition variable (bank, then the bank's slot id), the unlink
    // is open-coded here (BankNodeMove scores 4: EDX/ECX for the game's ECX/ECX at the free-list push) and the
    // head store is chained (a single store also scores 4)
    void *id = bank;
    CSoundBank *b = (CSoundBank *)bank;
    int refs = (unsigned char)b->pad3a8;
    if (refs > 0) {
        b->pad3a8 = refs - 1;
        return;
    }
    id = b->m_39c;
    b->Func_1C98A0();
    ((CBankSlots *)this)->Unmark((int)id);
    SBankListRaw *list = (SBankListRaw *)this;
    SBankNode *node = (SBankNode *)((char *)bank - 8);
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        SBankNode *next = node->next;
        list->head = list->head = next;     // matching: the chained store
    }
    SBankNode *old = list->free->head;
    node->next = old;
    if (old)
        old->prev = node;
    list->free->head = node;
}

// FUNCTION: 0x001c9e50 ?FindSound@CSoundBankList@@QAEPAUCSound@@PB_KH@Z
// esc87: the bank is a typed sub-object pointer taken first and the flag is read THROUGH it (`b->loaded`):
// that gives the game's bank=EAX (lea above the je) and flag=CL. `node->loaded` + `node->bank` (array
// decay) put the flag in AL and the bank lea in ECX after the branch.
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    struct Bank { char pad[0x3AA]; bool loaded; };
    struct Node { Node *next; Node *prev; Bank bank; };
    for (Node *node = *(Node **)&m_pad[0x34]; node; node = node->next) {
        Bank *b = &node->bank;
        if (b->loaded) {
            CSound *sound = FindBankSound(b, id, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9e90
int CBankSlots::Mark(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_id == id && !m_slots[i].m_loaded) {
            m_slots[i].m_loaded = true;
            return m_slots[i].m_handle;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9ed0
void CBankSlots::Unmark(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_handle == id && m_slots[i].m_loaded) {
            m_slots[i].m_loaded = false;
            return;
        }
    }
}
