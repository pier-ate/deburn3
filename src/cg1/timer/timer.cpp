// Frame timer, config/tu_split.csv tu 529. 0x1B57A0 and 0x1B57E0 at the start of the CSV range
// are input code (pad manager) and live in src/cg1/input/pad.cpp.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/oldnames.h"
#include "core/maths.h"
#include "cg1/frametimer.h"

// The file's own constants, in the game's order (row 540 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTickRange = 4294967300.0f;                                // 2^32: the high half of a 64-bit number as a float

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants540(float r) { return r * krTickRange; }

// FUNCTION: 0x001b5880
void CFrameTimer::Init(float stepMs, float maxBehindMs)
{
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    m_stepTicks = (__int64)(freq.QuadPart * stepMs * 0.001f);
    QueryPerformanceFrequency(&freq);
    m_maxBehind = (__int64)(freq.QuadPart * maxBehindMs * 0.001f);
    m_pending     = -1;
    m_bonusFrames = 0;
}

static __forceinline __int64 ReadTicks()
{
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    return ticks.QuadPart;
}

static __forceinline void AddTo(int &value, int amount) { value += amount; }
static __forceinline void AddTo(__int64 &value, __int64 amount) { value += amount; }
static __forceinline void SubFrom(__int64 &value, __int64 amount) { value -= amount; }

// FUNCTION: 0x001b58e0  (MATCH m9h 14 -> 0, 42 forms: the old count in a local (35, only EBX / EDI exchanged), then `frames += extra`
// in equal arms. History: 14, m8h unchanged, 48 forms: a `last` local with equal arms on the whole divided sum 18 (only m_maxBehind's
// halves in EDX / ECX for ECX / EDX), 21 ways to turn that pair 18-134, memset / memcpy zeros 35-94; m7c unchanged, 40 forms: no ternary but a BLOCK_BORDER after `__int64 d = now - m_lastCount.QuadPart;`
// gives 10 (the same two rows left), not kept. m4c 47 -> 14: m3c's best form (~280 forms) kept by decision of the coordinator, though it has
// equal arms without a match; all 162 instructions, no volatile. Left: m_lastCount's high half in EBP (game EDX, m_accum's high half loaded after the sbb). With m_lastCount read into a local first
// that is right too and the only thing left is EBX <-> EDI over the whole function (35); equal arms on `behind - m_maxBehind + m_stepTicks - 1`
// put those two right and turn only the scratch registers of that expression (18). i1c 47 (the scores below were measured with /GL stand-ins for the XAPI counter and __allmul, whose
// register use LTCG could see; with native stand-ins the old body was 188): the counter read in an inline of its own gives the 8-byte frame,
// the clamp as SubFrom + AddTo on a ready product the game's code (70 -> 60), m_pending bumped through a reference EBX / EBP (47). Left: the
// game loads m_pending again for the multiply and adds the high half in EDX; ours keeps m_pending in EAX and uses `adc [esi+0x14],ecx`; about
// 900 forms of these three statements and the climbs around them do not change that. h8a 177 unchanged, ~2400 generated forms (the game's 8-byte frame only at 190-226; minFrames
// goes to EBX where the game re-reads it from the stack); w50e 177 (no change):the game's accum low half stays in EBX across __allmul and the high half is re-read from m_accum (`mov ebx,[esi+0x14]`), frame 8; `m_accum += d` or `m_accum = m_accum + d; behind = m_accum - ..` give the memory `adc [esi+0x14],edi` and 210; esc427 254 -> 177: `if (m_pending > 0) {..} else { return }` puts the early return after the main path as in the game (210), the accum sum through an __int64 local stored once (177, but the frame grows 8 -> 0x10 as accum lives across __allmul; the `+=` form keeps 8 and scores 210); left: minFrames is kept in EBX (the game re-reads it from the stack) which shifts every register home; first draft. Logic and field use follow the game; f13c: what the game's code shows and two forms that did not help: (a) the game keeps now.hi in EDI from the top, adds in registers, stores accum hi then lo, RE-READS m_pending for the multiply and after __allmul re-reads accum.hi (`mov ebp,ebx; mov ebx,[esi+0x14]`), frame 8; `m_accum += now - m_lastCount; behind = m_accum - ..` gives frame 8 but `adc [esi+0x14],edi` straight to memory and no re-read: 229; (b) the clamp arm is `sub ecx,behind.lo; store lo; sbb; add ecx,eax; store hi; adc [esi+0x14],edx; store lo` with the multiply called first: `skipped = (__int64)(max - min) * step; m_accum -= behind; m_accum += skipped;` 226; (c) the game loads m_pending before m_lastFrames and tests m_mode == 0 with a branch (ours cmove); not tried: a `volatile`-free way to keep minFrames on the stack)
// Returns how many fixed steps to simulate this frame.
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    __int64 now = ReadTicks();
    __int64 behind;
    if (!m_paused) {
        m_pending += m_lastFrames;
        if (m_pending > 0) {
            // equal arms: matching only, no code comes out of the condition
            __int64 last = m_lastCount.QuadPart;
            __int64 d = this ? now - last : now - last;
            AddTo(m_accum, d);
            behind = m_accum - m_stepTicks * m_pending;
        } else {
            m_lastCount.QuadPart = now;
            m_lastFrames = minFrames;
            return minFrames;
        }
    } else {
        behind = -1;
    }
    m_lastCount.QuadPart = now;

    int frames = minFrames;
    if (behind > m_maxBehind)
        frames = (int)((behind - m_maxBehind + m_stepTicks - 1) / m_stepTicks) + minFrames;
    if (frames > maxFrames) {
        frames = maxFrames;
        if (m_mode != 2) {
            if (m_paused)
                goto done;
            __int64 kept = m_stepTicks * (maxFrames - minFrames);
            SubFrom(m_accum, behind);
            AddTo(m_accum, kept);
        }
    }
    if (!m_paused)
        m_lastFrames = frames;
done:
    if (m_mode == 0)
        frames = minFrames;
    if (m_bonusFrames > 0 && frames == minFrames) {
        int extra = Min(m_bonusFrames, maxFrames - minFrames);
        m_bonusFrames = extra;
        // matching (m9h): equal arms, no code comes out; two more uses of `frames` give it EDI and `behind` EBX
        if (frames > (int)this)
            frames += extra;
        else
            frames += extra;
        m_accum += m_stepTicks * extra;
    }
    m_bonusFrames = 0;
    return frames;
}
