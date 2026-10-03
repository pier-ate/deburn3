// physics_002 (config/tu_split.csv tu 384, 0x127340-0x1319C0): per-part car pose and effects
// (placeholder names). See include/physics/partfx.h. Not yet attempted: most of the range.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/conv.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"

// Index of the part with the given type id, or -1.
static inline int FindPartId(const SPartModel *m, int id)
{
    for (int i = 0; i < m->count; i++) {
        if (id == m->ids[i])
            return i;
    }
    return -1;
}

// FUNCTION: 0x00128830
// Marks the part of the given type id as present.
void CPartFx::MarkPart(int id)
{
    int idx = FindPartId(m_model, id);
    if (idx >= 0)
        m_pose->flags[idx] = 1;
}

// FUNCTION: 0x001289b0
// The anchor point of a part type: types 2 and 3 have their own, the rest come from the model's slots.
CVec4 CPartFx::PartPos(int part)
{
    CONV_STACK_THIS();
    switch (part) {
    case 2:
        return m_50;
    case 3:
        return m_60;
    default:
        return m_model->slot[g_partSlotTable[part]].pos;
    }
}

// FUNCTION: 0x00128fe0
void PosePart(CPartFx *fx, int part)
{
    CMatrix m = fx->m_model->mats[part] * fx->m_pose->mats[part + 0x1C];
    fx->m_pose->mats[part + 0x14] = m;
}

// FUNCTION: 0x0012ac00
void CPartFx::Func_12AC00(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(5, part, 4, 5, a);
    if (t > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (t > g_trackAudio.At<float>(0x598))
                g_trackAudio.Func_14D5F0(pos, t, 0);
            g_trackAudio.Func_14EB00(pos, t);
        }
    }
}

// FUNCTION: 0x0012ac70 Func_12AC70 (NONMATCHING only the 0x14ECB0 call: the stand-in cannot be given pos in EBX so the call pushes it; tried: member/free stand-in, loop/local/use-count shapes, int vs float first use)
void CPartFx::Func_12AC70(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(6, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        TrackAudioPlayAt(&g_trackAudio, &m_matrix->row[3], t);
}

// FUNCTION: 0x0012acc0 Func_12ACC0 (NONMATCHING only the 0x14ECB0 call: the stand-in cannot be given pos in EBX so the call pushes it; tried: member/free stand-in, loop/local/use-count shapes, int vs float first use)
void CPartFx::Func_12ACC0(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(3, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        TrackAudioPlayAt(&g_trackAudio, &m_matrix->row[3], t);
}

// FUNCTION: 0x0012ad10 Func_12AD10 (NONMATCHING only the 0x14ECB0 call: the stand-in cannot be given pos in EBX so the call pushes it; tried: member/free stand-in, loop/local/use-count shapes, int vs float first use)
void CPartFx::Func_12AD10(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(2, part, 0, 1, a);
    if (t > 0.0f && g_ambientBank)
        TrackAudioPlayAt(&g_trackAudio, &m_matrix->row[3], t);
}
