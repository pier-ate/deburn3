// 64-bit trial of the PC port: virtual functions with a 4-byte table pointer (port/x64/convert.py writes the code that uses this).
// A compiler for a 64-bit CPU puts an 8-byte table pointer in front of a class, which would move every member of the game's.
#ifndef PORT_X64_VT32_H
#define PORT_X64_VT32_H

// The system's pointer types in our structures and declarations. A handle is widened with its sign, as Windows itself does for
// 32-bit programs: INVALID_HANDLE_VALUE stays -1.
typedef void *__ptr32 __sptr HANDLE_32;
typedef void *__ptr32 __uptr LPVOID_32;
typedef void *__ptr32 __uptr PVOID_32;
typedef const void *__ptr32 __uptr LPCVOID_32;
typedef char *__ptr32 __uptr LPSTR_32;
typedef char *__ptr32 __uptr PSTR_32;
typedef const char *__ptr32 __uptr LPCSTR_32;
typedef const char *__ptr32 __uptr PCSTR_32;
typedef unsigned short *__ptr32 __uptr LPWSTR_32;
typedef const unsigned short *__ptr32 __uptr LPCWSTR_32;
typedef unsigned long *__ptr32 __uptr LPDWORD_32;
typedef unsigned char *__ptr32 __uptr LPBYTE_32;
typedef unsigned int SOCKET_32;
typedef void *__ptr32 __sptr HWND_32;
typedef struct tWAVEFORMATEX *__ptr32 __uptr LPWAVEFORMATEX_32;
typedef const struct tWAVEFORMATEX *__ptr32 __uptr LPCWAVEFORMATEX_32;

// AssignRef (core/assign.h) orders instructions for the original compiler; its template cannot take a place behind a 4-byte pointer.
#define B3_ASSIGN(dst, v) ((dst) = (v))

// The C library's qsort with a comparison function of ours, whose parameters are 4-byte pointers (port/x64/runtime.cc).
#ifdef __cplusplus
extern "C"
#endif
void qsort_32(void *base, unsigned long long count, unsigned long long size,
              int (*compare)(const void *__ptr32 __uptr, const void *__ptr32 __uptr));

#ifdef __cplusplus

template <class T> using P32 = T *__ptr32 __uptr;       // for the types that clang's parser takes only by a name

// port/ code (fixes.py PORT): `delete` takes full pointers only.
template <class P> inline P Wide64(P p) { return p; }
template <class T> inline T *Wide64(T *__ptr32 __uptr p) { return p; }

// A table's entry has 4 bytes too: some objects of the game use the tables in its own data, whose entries start-up redirects.
typedef void (*__ptr32 __uptr Vt32Entry)();

struct VPtr32
{
    Vt32Entry *__ptr32 __uptr table;

    void Set(Vt32Entry *t) { table = (Vt32Entry * __ptr32 __uptr)t; }
    // as the compiler's own: assigning one object to another does not change what class it is
    VPtr32() {}
    VPtr32(const VPtr32 &o) : table(o.table) {}
    VPtr32 &operator=(const VPtr32 &) { return *this; }
};

struct Vt32Head { VPtr32 __vt32; };

// The function that stands in a table for a member function: `this` first, then the arguments.
template <auto M> struct Vt32Thunk;
template <class T, class R, class... A, R (T::*M)(A...)> struct Vt32Thunk<M>
{
    static R Call(T *self, A... a) { return (self->*M)(static_cast<A &&>(a)...); }
};
template <class T, class R, class... A, R (T::*M)(A...) const> struct Vt32Thunk<M>
{
    static R Call(T *self, A... a) { return (self->*M)(static_cast<A &&>(a)...); }
};

// The same for a function `f(T *self, int edx, args)`, which takes the object in ECX and ignores EDX: called as `self->f(args)`.
template <auto F> struct Vt32Free;
template <class T, class R, R (*F)(T *__ptr32 __uptr)> struct Vt32Free<F>
{
    static R Call(T *self) { return F(self); }
};
template <class T, class R, class... A, R (*F)(T *__ptr32 __uptr, int, A...)> struct Vt32Free<F>
{
    static R Call(T *self, A... a) { return F(self, 0, static_cast<A &&>(a)...); }
};

// Windows functions that take a pointer to a function or to a handle of ours (port/x64/runtime.cc).
extern "C" void *CreateThread32(void *security, unsigned long long stack, void *proc, void *param, unsigned long flags, void *id);
extern "C" int DuplicateHandle32(void *fromProcess, void *handle, void *toProcess, void *to, unsigned long access, int inherit, unsigned long options);
template <class F> inline void *CreateThread_32(void *s, unsigned long long stack, F proc, void *param, unsigned long flags, void *id)
{
    return CreateThread32(s, stack, (void *)proc, param, flags, id);
}
#define DuplicateHandle_32(fp, h, tp, to, a, i, o) DuplicateHandle32((void *)(long long)(fp), h, (void *)(long long)(tp), to, a, i, o)

// A table's entry as a function of the member's type.
template <class F> struct Vt32Fn;
template <class T, class R, class... A> struct Vt32Fn<R (T::*)(A...)>
{
    typedef R (*Type)(T *, A...);
    static Type At(const VPtr32 &vt, int slot) { return (Type)vt.table[slot]; }
};
template <class T, class R, class... A> struct Vt32Fn<R (T::*)(A...) const>
{
    typedef R (*Type)(T *, A...);
    static Type At(const VPtr32 &vt, int slot) { return (Type)vt.table[slot]; }
};

#else
void *CreateThread32(void *security, unsigned long long stack, void *proc, void *param, unsigned long flags, void *id);
#define CreateThread_32(s, stack, proc, param, flags, id) CreateThread32(s, stack, (void *)(proc), param, flags, id)
#endif  // __cplusplus
typedef unsigned long (*__ptr32 __uptr LPTHREAD_START_ROUTINE_32)(void *__ptr32 __uptr);
#endif
