// CMatrix: 4x4 row-major affine matrix of four CVec4 rows (right, up, at, pos), 64 bytes,
// 16-byte aligned. Rows 0-2 hold the rotation; row 3 the translation. Vectors are row vectors
// (v' = v * M), so `a * b` applies a first, then b.
//
// All methods are header inlines; out-of-line copies sit at 0x116E0-0x11E4F
// (see src/core/vec4.cpp). The returned-by-value matrix is built in a local and block-copied to
// the return slot (rep movsd): VC 7.1 has no NRVO.
//
// operator* and operator*= are hand-written SSE inline asm. Because the asm names `this` and `b`,
// they keep the standard __thiscall convention (this in ECX, spilled to a stack slot for the asm;
// hidden return pointer and b on the stack, ret 8), unlike the compiler-written methods, which get
// LTCG register conventions. operator*= repeats the asm instead of calling operator*.
#ifndef CORE_MATRIX_H
#define CORE_MATRIX_H

#include "core/vec4.h"

struct __declspec(align(16)) CMatrix
{
    CVec4 row[4];

    // Sets x, y and z and leaves w alone: all three values are computed before the first store.
    static __forceinline void SetXYZ(CVec4 &d, float x, float y, float z)
    {
        d.x = x;
        d.y = y;
        d.z = z;
    }

    CMatrix() {}

    // 0x000116E0: affine product; the translation row of `this` picks up b's translation.
    CMatrix operator*(const CMatrix &b) const
    {
#if defined(_M_IX86)
        CMatrix r;
        __asm {
            mov     esi, this
            mov     edi, b

            movss   xmm0, [esi]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+4]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+8]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[0], xmm0

            movss   xmm0, [esi+16]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+20]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+24]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[16], xmm0

            movss   xmm0, [esi+32]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+36]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+40]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[32], xmm0

            movss   xmm0, [esi+48]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+52]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+56]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            addps   xmm0, [edi+48]
            movaps  r.row[48], xmm0
        }
        return r;
#else
        CMatrix r;
        for (int i = 0; i < 4; i++)
            r.row[i].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[i].x), b.row[0].v),
                                               _mm_mul_ps(_mm_set1_ps(row[i].y), b.row[1].v)),
                                    _mm_mul_ps(_mm_set1_ps(row[i].z), b.row[2].v));
        r.row[3].v = _mm_add_ps(r.row[3].v, b.row[3].v);
        return r;
#endif
    }

    // 0x000117E0: same asm as operator*, then *this = r; returns a copy.
    CMatrix operator*=(const CMatrix &b)
    {
#if defined(_M_IX86)
        CMatrix r;
        __asm {
            mov     esi, this
            mov     edi, b

            movss   xmm0, [esi]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+4]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+8]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[0], xmm0

            movss   xmm0, [esi+16]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+20]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+24]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[16], xmm0

            movss   xmm0, [esi+32]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+36]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+40]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            movaps  r.row[32], xmm0

            movss   xmm0, [esi+48]
            shufps  xmm0, xmm0, 0
            mulps   xmm0, [edi]
            movss   xmm1, [esi+52]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+16]
            addps   xmm0, xmm1
            movss   xmm1, [esi+56]
            shufps  xmm1, xmm1, 0
            mulps   xmm1, [edi+32]
            addps   xmm0, xmm1
            addps   xmm0, [edi+48]
            movaps  r.row[48], xmm0
        }
        *this = r;
        return *this;
#else
        CMatrix r;
        for (int i = 0; i < 4; i++)
            r.row[i].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[i].x), b.row[0].v),
                                               _mm_mul_ps(_mm_set1_ps(row[i].y), b.row[1].v)),
                                    _mm_mul_ps(_mm_set1_ps(row[i].z), b.row[2].v));
        r.row[3].v = _mm_add_ps(r.row[3].v, b.row[3].v);
        *this = r;
        return r;
#endif
    }

    // 0x00011900: rotation by `degrees` about `axis` (normalised here), translation zero.
    // Rows 0-2 leave w unset.
    static CMatrix Rotation(const CVec4 &axis, float degrees)
    {
        float rad = degrees * DEG_TO_RAD;
        CVec4 n;
        n = axis;
        n.Normalise();
        float s = Sin(rad);
        float c = Cos(rad);
        float t = 1.0f - c;

        // w7a: frame = the game's. diag is the n*n local reused (its slot, not the negation's) and `ns`
        // is its own local (`n *= s` in place made n the highest-count slot: the 96 layout).
        CVec4 diag = n * n;
        diag = -diag + 1.0f;
        diag *= t;     // t * (1 - n^2) = 1 - (c + t n^2)
        CVec4 cross;
        // h15c: all three products are computed before the first store (37 -> 0)
        SetXYZ(cross, n.z * n.y, n.z * n.x, n.x * n.y);
        cross *= t;
        CVec4 ns = n * s;

        CMatrix r;
        r.row[0].x = 1.0f - diag.x;
        r.row[0].y = cross.z + ns.z;
        r.row[0].z = cross.y - ns.y;
        r.row[1].x = cross.z - ns.z;
        r.row[1].y = 1.0f - diag.y;
        r.row[1].z = cross.x + ns.x;
        r.row[2].x = cross.y + ns.y;
        r.row[2].y = cross.x - ns.x;
        r.row[2].z = 1.0f - diag.z;
        r.row[3].v = _mm_setzero_ps();
        return r;
    }

    // 0x00011AF0
    CMatrix &operator=(const CMatrix &o)
    {
        row[0].v = o.row[0].v;
        row[1].v = o.row[1].v;
        row[2].v = o.row[2].v;
        row[3].v = o.row[3].v;
        return *this;
    }

    // 0x00011B10: rotation part to a unit quaternion (x, y, z, w), Shoemake's method.
    // (i1p) The elements are read through the by-value accessors: VC then keeps the written order of the sums, which
    // it canonicalises for plain member or array reads (6 -> MATCH).
    void GetQuat(CVec4 &q) const
    {
        float trace = row[0].GetX() + row[1].GetY() + row[2].GetZ();
        if (trace > 0.0f) {
            float s = Sqrt(trace + 1.0f);
            q.x = row[1].GetZ() - row[2].GetY();
            q.y = row[2].GetX() - row[0].GetZ();
            q.z = row[0].GetY() - row[1].GetX();
            q *= 0.5f / s;
            q.w = s * 0.5f;
            return;
        }

        int i;
        if (row[1].GetY() > row[0].GetX()) {
            if (row[2].GetZ() > row[1].GetY())
                i = 2;
            else
                i = 1;
        } else {
            if (row[2].GetZ() > row[0].GetX())
                i = 2;
            else
                i = 0;
        }

        float s, t;
        switch (i) {
        case 0:
            s = Sqrt(row[0].GetX() - (row[1].GetY() + row[2].GetZ()) + 1.0f);
            q.x = s * 0.5f;
            t = 0.5f / s;
            q.w = (row[1].GetZ() - row[2].GetY()) * t;
            q.y = (row[1].GetX() + row[0].GetY()) * t;
            q.z = (row[2].GetX() + row[0].GetZ()) * t;
            break;
        case 1:
            s = Sqrt(row[1].GetY() - (row[0].GetX() + row[2].GetZ()) + 1.0f);
            q.y = s * 0.5f;
            t = 0.5f / s;
            q.w = (row[2].GetX() - row[0].GetZ()) * t;
            q.z = (row[2].GetY() + row[1].GetZ()) * t;
            q.x = (row[1].GetX() + row[0].GetY()) * t;
            break;
        case 2:
            s = Sqrt(row[2].GetZ() - (row[0].GetX() + row[1].GetY()) + 1.0f);
            q.z = s * 0.5f;
            t = 0.5f / s;
            q.w = (row[0].GetY() - row[1].GetX()) * t;
            q.x = (row[2].GetX() + row[0].GetZ()) * t;
            q.y = (row[2].GetY() + row[1].GetZ()) * t;
            break;
        }
    }

    // 0x000FF270 (this=ESI; src/net/C_vt_003AC6E8.cpp): re-orthonormalises the rotation rows. A member, not a
    // free Orthonormalise(CMatrix *): after a member call VC re-leas a local matrix's address for the next use, as
    // the game's callers 0x16003A / 0x15CDC2 / 0x160666 do (esc562, esc564).
    void Orthonormalise();
};

// 0x00011B10 with the game's call set-up order: the matrix (EAX) is computed BEFORE the quaternion
// out pointer (ECX), i.e. the matrix is declared after q (a member's `this` is always set up last).
// Same body as CMatrix::GetQuat (match_m35: CChildGroup::Activate 0x1C8770).
inline void GetQuatOf(CVec4 &q, const CMatrix &mat)
{
    // q4x: the elements through the accessors, as in GetQuat. The two bodies are then the same code and the linker folds
    // them; with array elements (12 rows off) the final link had both. q17x: and mat.row written out at each place: a local
    // pointer to it still left a second copy.
    float trace = mat.row[0].GetX() + mat.row[1].GetY() + mat.row[2].GetZ();
    if (trace > 0.0f) {
        float s = Sqrt(trace + 1.0f);
        q.x = mat.row[1].GetZ() - mat.row[2].GetY();
        q.y = mat.row[2].GetX() - mat.row[0].GetZ();
        q.z = mat.row[0].GetY() - mat.row[1].GetX();
        q *= 0.5f / s;
        q.w = s * 0.5f;
        return;
    }

    int i;
    if (mat.row[1].GetY() > mat.row[0].GetX()) {
        if (mat.row[2].GetZ() > mat.row[1].GetY())
            i = 2;
        else
            i = 1;
    } else {
        if (mat.row[2].GetZ() > mat.row[0].GetX())
            i = 2;
        else
            i = 0;
    }

    float s, t;
    switch (i) {
    case 0:
        s = Sqrt(mat.row[0].GetX() - (mat.row[1].GetY() + mat.row[2].GetZ()) + 1.0f);
        q.x = s * 0.5f;
        t = 0.5f / s;
        q.w = (mat.row[1].GetZ() - mat.row[2].GetY()) * t;
        q.y = (mat.row[1].GetX() + mat.row[0].GetY()) * t;
        q.z = (mat.row[2].GetX() + mat.row[0].GetZ()) * t;
        break;
    case 1:
        s = Sqrt(mat.row[1].GetY() - (mat.row[0].GetX() + mat.row[2].GetZ()) + 1.0f);
        q.y = s * 0.5f;
        t = 0.5f / s;
        q.w = (mat.row[2].GetX() - mat.row[0].GetZ()) * t;
        q.z = (mat.row[2].GetY() + mat.row[1].GetZ()) * t;
        q.x = (mat.row[1].GetX() + mat.row[0].GetY()) * t;
        break;
    case 2:
        s = Sqrt(mat.row[2].GetZ() - (mat.row[0].GetX() + mat.row[1].GetY()) + 1.0f);
        q.z = s * 0.5f;
        t = 0.5f / s;
        q.w = (mat.row[0].GetY() - mat.row[1].GetX()) * t;
        q.x = (mat.row[2].GetX() + mat.row[0].GetZ()) * t;
        q.y = (mat.row[2].GetY() + mat.row[1].GetZ()) * t;
        break;
    }
}

// Rows of the rotation matrix of a unit quaternion q = (x, y, z, w). Scaling q by sqrt(2) first
// turns every 2*a*b term into a plain product.

// 0x00011D90: right vector (row 0); w is left unset.
inline CVec4 QuatRight(const CVec4 &q)
{
    CVec4 s = q * SQRT2;
    CVec4 r;
    r.x = 1.0f - s.GetY() * s.GetY() - s.GetZ() * s.GetZ();
    r.y = s.GetX() * s.GetY() + s.GetW() * s.GetZ();
    r.z = s.GetX() * s.GetZ() - s.GetY() * s.GetW();
    return r;
}

// 0x00011E50: up vector (row 1); w is left unset.
inline CVec4 QuatUp(const CVec4 &q)
{
    CVec4 s = q * SQRT2;
    CVec4 r;
    r.x = s.x * s.y - s.z * s.w;
    r.y = 1.0f - s.x * s.x - s.z * s.z;
    r.z = s.z * s.y + s.w * s.x;
    return r;
}

// 0x00013CA0 (app_001): p * m for a point (w ignored): x*right + pos + y*up + z*at. SSE inline
// asm that names m and p, so both stay on the stack (cdecl) and the result goes through a local
// copied out with integer moves; return slot in EAX.
inline CVec4 TransformPoint(const CMatrix &m, const CVec4 &p)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm {
        mov     esi, m
        mov     edi, p
        movss   xmm0, [edi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, [esi]
        addps   xmm0, [esi + 0x30]
        movss   xmm1, [edi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x10]
        addps   xmm0, xmm1
        movss   xmm1, [edi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x20]
        addps   xmm0, xmm1
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m.row[0].v), m.row[3].v),
                                _mm_mul_ps(_mm_set1_ps(p.y), m.row[1].v)),
                     _mm_mul_ps(_mm_set1_ps(p.z), m.row[2].v));
    return r;
#endif
}

// dst[i] = src[i].xyz * m (with translation) for i < count, in SSE asm: the body of render_008's
// TransformPointsSSE 0x38C00, which the game also inlines (matrix rows in XMM4-XMM7, `dec ecx; jnz`
// loop over ESI/EDI, the pointers read from EBP-frame locals): 0x1170B0 (MATCH), 0x156F20, 0x3AAD0,
// 0x107950, 0x11AC30 and twice in 0x1239C0 (esc120). dst may be src (in place).
// HAND-ASM: Criterion's inline asm (the loop shape and XMM4-XMM7 pinning are not VC 7.1 output).
inline void TransformPointsInline(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    for (int i = 0; i < count; i++)
        dst[i] = TransformPoint(*m, src[i]);
#endif
}

// 0x00031330 (radialblur): p * m for a direction (no translation): x*right + y*up + z*at. Same shape
// as TransformPoint without the translation add (cdecl, matrix and vector on the stack, slot in EAX).
inline CVec4 TransformDirection(const CMatrix &m, const CVec4 &p)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm {
        mov     esi, m
        mov     edi, p
        movss   xmm0, [edi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, [esi]
        movss   xmm1, [edi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x10]
        addps   xmm0, xmm1
        movss   xmm1, [edi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x20]
        addps   xmm0, xmm1
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m.row[0].v),
                                _mm_mul_ps(_mm_set1_ps(p.y), m.row[1].v)),
                     _mm_mul_ps(_mm_set1_ps(p.z), m.row[2].v));
    return r;
#endif
}

// A unit quaternion (x, y, z, w). Was include/race/quat.h.
struct CQuat : CVec4
{
    CQuat() {}
    CQuat(__m128 m) : CVec4(m) {}

    // 0x00013D10 (app_001): the rotation matrix (rows as QuatRight, QuatUp and the at row; w and
    // the translation row are left unset). this (q) in EDX, return slot in EAX. As a member, callers
    // set up the slot pointer first (`lea eax,[slot]; lea edx,[q]`, 0x13E64 and 0x166F03); the
    // former free function QuatToMatrix(q) set up EDX first.
    CMatrix ToMatrix() const
    {
        // matching (k2v): the nine products by name through the by-value accessors, then the rows in order
        CVec4 s = *this * SQRT2;
        float xx = s.GetX() * s.GetX();
        float xy = s.GetX() * s.GetY();
        float xz = s.GetX() * s.GetZ();
        float yy = s.GetY() * s.GetY();
        float yz = s.GetY() * s.GetZ();
        float zz = s.GetZ() * s.GetZ();
        float wx = s.GetW() * s.GetX();
        float wy = s.GetW() * s.GetY();
        float wz = s.GetW() * s.GetZ();
        CMatrix m;
        m.row[0].x = 1.0f - yy - zz;
        m.row[0].y = wz + xy;
        m.row[0].z = xz - wy;
        m.row[1].x = xy - wz;
        m.row[1].y = 1.0f - xx - zz;
        m.row[1].z = wx + yz;
        m.row[2].x = wy + xz;
        m.row[2].y = yz - wx;
        m.row[2].z = 1.0f - xx - yy;
        return m;
    }
};

// A rotation (unit quaternion) and a position. Placeholder name.
struct CQuatPos
{
    CQuat rot;                          // +0x00
    CVec4 pos;                          // +0x10

    // 0x00013E50 (app_001): this in EAX, return slot pushed (ret 4). NOT inline: defined in
    // src/app/app_001.cpp. All 17 game call sites call it (0x162A41, 0x1C8A79, 0x156DC8, ...);
    // as a header inline, LTCG inlines it into small callers. Harnesses whose targets call it
    // link the definition (harness/<tu>.app001.cpp includes src/app/app_001.cpp).
    CMatrix ToMatrix() const;

    // The inverse: rotation part to the quaternion, translation copied (inlined into
    // CChildGroup::Activate 0x1C8770; was cg1/childgroup.h's QuatPosFromMatrix).
    void FromMatrix(const CMatrix &m)
    {
        GetQuatOf(rot, m);
        pos.v = m.row[3].v;
    }
};

#endif
