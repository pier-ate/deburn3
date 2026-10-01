// strings: header inline function with its own literal; used by a and b.
inline int hdr_inl(int i) { return "HDR_INLINE_STR"[i]; }
inline __declspec(noinline) int hdr_noinl(int i) { return "HDR_NOINLINE_STR"[i]; }
