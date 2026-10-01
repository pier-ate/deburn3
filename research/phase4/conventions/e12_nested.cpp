// E11: 0x32D80 body variants. Game: a=EAX, b=ECX, c on stack (mov edx,[esp+4] first).
extern "C" int __cdecl my_strcmp(const char *a, const char *b);
int (__cdecl *volatile g_cmp)(const char *, const char *);
extern "C" int __cdecl my_strcmp(const char *a, const char *b) { return g_cmp(a, b); }
void *volatile pin_strcmp = (void *)&my_strcmp;
struct CItem { char pad[0x48]; char name[16]; };
struct CEntry { int a, b; CItem *item; int d; };
struct CList { int pad[2]; int count; CEntry *items; CItem *Find(const char *name); };
CItem *CList::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CItem *it = items[i].item;
        if (my_strcmp(it->name, name) == 0)
            return it;
    }
    return 0;
}
CList *g_list;
struct S { int a, pad[3], b, pad2[10], c, pad3[3], d, pad4[3], f, pad5[5], e; };
S g_s;
int g_128, g_138, g_164, g_174, g_18c;
CItem *g_184;
#ifndef T
#define T int
#endif
bool Setup(int a, int b, T c)
{
#if V == 0
    g_128 = a; g_138 = b; g_164 = c; g_174 = 0; g_18c = 0;
    g_184 = g_list->Find("name");
#elif V == 1 // c first
    g_164 = c; g_128 = a; g_138 = b; g_174 = 0; g_18c = 0;
    g_184 = g_list->Find("name");
#elif V == 2 // through a struct
    g_s.a = a; g_s.b = b; g_s.c = c; g_s.d = 0; g_s.f = 0;
    g_s.e = (int)g_list->Find("name");
#elif V == 3 // local copy
    int t = c;
    g_128 = a; g_138 = b; g_164 = t; g_174 = 0; g_18c = 0;
    g_184 = g_list->Find("name");
#elif V == 4 // pointer to struct, member fn style
    S *s = &g_s;
    s->a = a; s->b = b; s->c = c; s->d = 0; s->f = 0;
    s->e = (int)g_list->Find("name");
#elif V == 5 // c stored after the find
    g_128 = a; g_138 = b; g_174 = 0; g_18c = 0;
    g_184 = g_list->Find("name");
    g_164 = c;
#elif V == 6 // c address taken
    g_128 = a; g_138 = b; g_164 = *&c; g_174 = 0; g_18c = 0;
    g_184 = g_list->Find("name");
#endif
    return true;
}
int g_x, g_y;
extern "C" __declspec(dllexport) int HarnessEntry(int k)
{
    #if W == 1
    return Setup((int)g_list->Find("x"), k, g_y);
#elif W == 2
    return Setup((int)g_list->Find("x"), k, g_y * k);
#elif W == 3
    int c = g_y * k;
    g_x = 5;
    return Setup((int)g_list->Find("x"), k, c);
#elif W == 5
    // caller keeps 4 values live across both calls: all callee-saved registers busy
    int p = g_x * 3, q = g_y * 5, r = k * 7, t = k ^ g_x;
    int res = Setup((int)g_list->Find("x"), p, q * r);
    g_128 = p; g_138 = q; g_164 = r; g_174 = t;
    return res + p + q + r + t;
#elif W == 4
    return Setup(g_x, k, g_y * k) + Setup((int)g_list->Find("x"), k, g_y * k);
#else
    return Setup(g_x, k, g_y);
#endif
}
