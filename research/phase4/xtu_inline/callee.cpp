// Defined in its own .cpp: one plain, one `inline`. Does LTCG inline them into another file's caller under /Ob1?
struct CPad { unsigned short buttons; int Plain(int b); int Marked(int b); };
int CPad::Plain(int b)         { return (buttons >> b) & 1; }
inline int CPad::Marked(int b) { return (buttons >> b) & 1; }
// keep an out-of-line reference so the inline definition is emitted for other modules
int (CPad::*volatile g_keepMarked)(int) = &CPad::Marked;
