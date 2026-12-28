// The list of loaded sound banks (CSoundBankList) and the slots in audio memory they are loaded into (CBankSlots).
// All code reads this file's copy of the header's 10 (0x003A7F34): its name for the other files.
#define krTen g_k3A7F34
extern const float g_k3A7F34;
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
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

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
extern const float g_k3A7F38 = 0.375f;                   // 0x003A7F38

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants580(float r) { return r * krPi; }

// The bank loader's owner (the sound-bank list's first dword): RenderWare-side loader state.
struct SBankOwner
{
    void *list;                         // +0x00 the loaded RenderWare sound list
    char  pad04[0x2C - 0x04];
    int   status;                       // +0x2C 1 = idle, 2 = waiting for the file, higher = reading
};

// The bank object (SBankNode::bank) as 0x1C9C80 / 0x1C9660 sees it.
struct SBankRaw
{
    char          pad000[0x370];
    char          name[0x28];           // +0x370 path, backslash separators
    void         *list;                 // +0x398 (CSoundBank::m_list)
    void         *slotAddress;               // +0x39C (CSoundBank::m_slotAddress) no handle: the address of its slot in audio memory
    int           size;                 // +0x3A0 the size argument
    int           state;                // +0x3A4 1 = empty, 2 = waiting for the file, 0x10 = being read, 0x100 = loaded
    unsigned char refs;                 // +0x3A8
    char          pad3a9;
    char          searched;                 // +0x3AA the load flags argument: not 0 = FindSound looks into this bank
    bool          loaded;               // +0x3AB
};
bool __stdcall BankRead(const char *name, int slot, SBankOwner *owner, SBankRaw *bank, int size);
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags);

// A bank in the list of the loaded ones (CBankSlots::m_used).
struct SBankNode { SBankNode *next; SBankNode *prev; CSoundBank bank; };
// The pool the nodes come from (CPool, cg1/spheretree.h), of which only the first free node is read.
struct SBankFree { char pad[0x10]; SBankNode *head; };

// FUNCTION: 0x001c9c30
bool CBankSlots::Layout(int base)
{
    CONV_STACK(base);
    int &origin = m_base;
    if (!origin)
        origin = base;
    int offset = origin;
    for (int i = 0; i < m_count; i++) {
        m_slots[i].m_used = false;
        m_slots[i].m_address = offset;
        offset += m_slots[i].m_size;
    }
    return true;
}

static inline SBankRaw *BankOfNode(SBankNode *node) { return node ? (SBankRaw *)&node->bank : 0; }

// One step of loading the bank `name` into a free slot of `size` bytes: gives the bank once it is loaded, until then 0
// (call it again). Only one bank is read at a time; a bank that is there already gets one more user.
// FUNCTION: 0x001c9c80 ?Load@CSoundBankList@@QAEPAXPBDHH@Z
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CBankSlots *list = (CBankSlots *)this;
    size_t len = strlen(name);
    for (char *c = (char *)name; len != 0; c++, len--)
        if (*c == '/')
            *c = 0x5C;   // backslash
    SBankRaw *bank = 0;
    for (SBankNode *node = list->m_used; node; node = node->next) {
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
        if (bank->state == BANKSTATE_LOADED)
            bank->loaded = true;
        else
            bank->loaded = BankRead(name, 0, (SBankOwner *)list->m_loader, bank, size);
        if (!bank->loaded)
            return 0;
        bank->searched = (char)flags;
        return bank;
    }
    for (SBankNode *node = list->m_used; node; node = node->next) {
        SBankRaw *b = (SBankRaw *)&node->bank;
        unsigned st = b->state;
        if (!(st & BANKSTATE_LOADED)) {
            BankRead(0, 0, (SBankOwner *)list->m_loader, b, 0);
            return 0;
        }
    }
    SBankNode *fresh = list->m_free->head;
    if (!fresh)
        return 0;
    list->m_free->head = fresh->next;
    if (fresh->next)
        fresh->next->prev = 0;
    SBankNode *head = list->m_used;
    if (!head) {
        fresh->next = 0;
    } else {
        fresh->next = head;
        head->prev = fresh;
    }
    list->m_used = fresh;
    int slot = ((CBankSlots *)this)->Mark(size);
    BankRead(name, slot, (SBankOwner *)list->m_loader, (SBankRaw *)&fresh->bank, size);
    return 0;
}

// FUNCTION: 0x001c9de0 ?Unload@CSoundBankList@@QAEXPAX@Z
// Drops one user of a loaded bank. When there is none left it frees the bank and its slot of audio memory and moves its list
// node from the loaded list onto the free list. (m_refs is the number of users after the first one.)
void CSoundBankList::Unload(void *bank)
{
    // matching (permuter_near1103b): `address` is a two-definition variable (bank, then the bank's slot), the unlink
    // is open-coded here (BankNodeMove scores 4: EDX/ECX for the game's ECX/ECX at the free-list push) and the
    // head store is chained (a single store also scores 4)
    void *address = bank;
    CSoundBank *b = (CSoundBank *)bank;
    int refs = (unsigned char)b->m_refs;
    if (refs > 0) {
        b->m_refs = refs - 1;
        return;
    }
    address = b->m_slotAddress;
    b->Unload();
    ((CBankSlots *)this)->Unmark((int)address);
    CBankSlots *list = (CBankSlots *)this;
    SBankNode *node = (SBankNode *)((char *)bank - 8);      // the node that `bank` is a member of
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev) {
        node->prev->next = node->next;
        node->prev = 0;
    } else {
        SBankNode *next = node->next;
        list->m_used = list->m_used = next;     // matching: the chained store
    }
    SBankNode *old = list->m_free->head;
    node->next = old;
    if (old)
        old->prev = node;
    list->m_free->head = node;
}

// FUNCTION: 0x001c9e50 ?FindSound@CSoundBankList@@QAEPAUCSound@@PB_KH@Z
// Looks a sound up in the banks that were loaded with a flag, the last one loaded first. The pointer to the bank must be taken
// first and `searched` read through it.
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    for (SBankNode *node = ((CBankSlots *)this)->m_used; node; node = node->next) {
        SBankRaw *b = (SBankRaw *)&node->bank;
        if (*(bool *)&b->searched) {
            CSound *sound = FindBankSound(b, id, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9e90
// Takes a free slot of exactly that size and gives its address, 0 if there is none.
int CBankSlots::Mark(int size)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_size == size && !m_slots[i].m_used) {
            m_slots[i].m_used = true;
            return m_slots[i].m_address;
        }
    }
    return 0;
}

// FUNCTION: 0x001c9ed0
void CBankSlots::Unmark(int address)
{
    for (int i = 0; i < m_count; i++) {
        if (m_slots[i].m_address == address && m_slots[i].m_used) {
            m_slots[i].m_used = false;
            return;
        }
    }
}
