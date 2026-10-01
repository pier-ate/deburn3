// strings/a. Literal text order: A_data_ptr, A_char_array (array, not a literal pool entry),
// A_f1_first, SHARED_ABC, SHARED_AB, A_f1_last, then f2's literals, then dead function's.
#include "common.h"
const char *a_ptr = "A_data_ptr";             // literal referenced from .data
const char a_arr[] = "A_char_array";           // const char array -> plain .rdata data
const char *const a_cptr = "A_const_ptr";      // const pointer (.rdata) to a literal
__declspec(noinline) int a_f1(int i)
{
    return "A_f1_first"[i] + "SHARED_ABC"[i] + "SHARED_AB"[i] + "A_f1_last"[i] + hdr_inl(i) + hdr_noinl(i);
}
__declspec(noinline) int a_f2(int i) { return "A_f2_only"[i] + a_ptr[i] + a_arr[i] + a_cptr[i]; }
int a_dead(int i) { return "A_dead_only"[i] + "SHARED_ABC"[i]; }   // never called: dropped by /OPT:REF
inline int a_inl(int i) { return "A_inlined_into_main"[i]; }
int a_tobeinlined(int i);
