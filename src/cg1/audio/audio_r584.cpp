// audio_r584: the game's source file of row 584 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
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

// The file's own constants, in the game's order (row 584 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStreamStart  = 0.0f;                                      // six numbers of the stream's defaults: no reader found
const float krStreamVolume = 1.0f;
const float krStreamPitch  = 1.0f;
const float krStreamLeft   = 1.0f;
const float krStreamRight  = 1.0f;
const float krStreamRate   = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants584(float r) { return r * krStreamStart + r * krStreamVolume + r * krStreamPitch + r * krStreamLeft + r * krStreamRight + r * krStreamRate; }

// A pooled voice as the pool's Release sees it: the list node starts 8 bytes before it.
struct SVoiceNode { SVoiceNode *next; SVoiceNode *prev; };
struct SVoiceRaw { char pad00[0x134]; int slotId; int m_138; };      // +0x134 slot in the pool's table
struct SVoiceFree { char pad[0x10]; SVoiceNode *head; };
struct SPoolSlot { int id; bool used; char pad05[3]; };
struct SPoolRaw
{
    char        pad00[0x14];
    SVoiceFree *free;                   // +0x14
    SVoiceNode *head;                   // +0x18
    int         count;                  // +0x1C
    int         m_20;                   // +0x20 per-slot size (Acquire)
    SPoolSlot  *slots;                  // +0x24
    int         m_28;                   // +0x28
    char        pad2c[4];
    int         m_30;                   // +0x30 nonzero: every slot is released together
};

static __forceinline SVoiceNode *PopFreeNode(SPoolRaw *p)
{
    SVoiceNode *node = p->free->head;
    if (!node)
        return 0;
    p->free->head = node->next;
    if (node->next)
        node->next->prev = 0;
    SVoiceNode *head = p->head;
    if (!head) {
        node->next = 0;
    } else {
        node->next = head;
        head->prev = node;
    }
    p->head = node;
    return node;
}
// FUNCTION: 0x001cbf30 ?Acquire@CFeVoicePool@@QAEPAUCStreamVoice@@_N@Z
CStreamVoice *CFeVoicePool::Acquire(bool all)
{
    SPoolRaw *p = (SPoolRaw *)this;
    SVoiceNode *node = PopFreeNode(p);
    SVoiceRaw *v = (SVoiceRaw *)((char *)node + 8);
    int size, id;
    if (all) {
        for (int k = 0; k < p->count; k++) {
            for (int j = 0; j < p->count; j++) {
                if (!p->slots[j].used) {
                    p->slots[j].used = true;
                    break;
                }
            }
        }
        size = p->m_20 * p->count;
        id = p->m_28;
        p->m_30 = (int)v;
    } else {
        size = p->m_20;
        for (int j = 0; j < p->count; j++) {
            if (!p->slots[j].used) {
                p->slots[j].used = true;
                id = p->slots[j].id;
                goto done;
            }
        }
        id = 0;
      done:;
    }
    v->m_138 = size;
    v->slotId = id;
    return (CStreamVoice *)v;
}
