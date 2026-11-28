// Stand-ins for the callees of src/eaonline/eaonline_21c3e0.cpp (non-/GL, opaque calls).
int g_eaSinkTime;

extern "C" {

long CrtTime(long *pTime) { g_eaSinkTime += (int)(long)pTime + 1; return g_eaSinkTime; }

}
