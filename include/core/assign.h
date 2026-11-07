// Reference-returning assignment helpers: a scheduling lever, not a behaviour change.
//
// `AssignRef(dst, v)` is exactly `dst = v`. It exists because of how VC7.1 (/O2 /GL /LTCG) schedules: a block is
// list-scheduled BEFORE the dead instructions left behind by inlining are deleted, so the discarded reference
// result of an inlined `T &f(T &dst)` still takes a scheduler slot and adds dependence edges, and moves
// neighbouring instructions without leaving any instruction of its own in the output (docs/research/
// ltcg-matching.md "esc631", "esc633"; probes build/agent_esc631/probe5, build/agent_esc633/gen8.py). A plain
// dead store does not do this: it is deleted before scheduling (esc584). Use it only where it is the only form
// that reproduces the original's instruction order, and say so at the use.
#ifndef CORE_ASSIGN_H
#define CORE_ASSIGN_H

template <class T> struct AssignRefArg { typedef T type; };   // v is not deduced: `AssignRef(f, 0)` is a float store

// Scalars only (int, float, char, pointers): a 16-aligned type cannot be passed by value (C2719); for a CVec4
// write `.v =` (removes CVec4::operator='s dead copy) or a TU-local `CVec4 &AssignV(CVec4 &d, const CVec4 &s)`.
template <class T>
static inline T &AssignRef(T &dst, typename AssignRefArg<T>::type v)
{
    dst = v;
    return dst;
}

#endif
