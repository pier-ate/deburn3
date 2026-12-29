// AssignRef(dst, v) is exactly `dst = v`. It is there for the order of the instructions only.
//
// The reference it returns is never used, but the compiler still counts it when it orders the instructions around it
// (docs/research/ltcg-matching-4.md, "push/pop placement follows dead inlining tuples" and the two later sections on the
// "dead-tuple lever"). Use it only where nothing else gives the game's order, and say so at the use.
#ifndef CORE_ASSIGN_H
#define CORE_ASSIGN_H

template <class T> struct AssignRefArg { typedef T type; };   // v is not deduced: `AssignRef(f, 0)` is a float store

// Scalars only (int, float, char, pointers): a 16-byte aligned type cannot be passed by value (error C2719). For a CVec4
// write `.v =` or give the file its own `CVec4 &AssignV(CVec4 &d, const CVec4 &s)`.
template <class T>
static inline T &AssignRef(T &dst, typename AssignRefArg<T>::type v)
{
    dst = v;
    return dst;
}

#endif
