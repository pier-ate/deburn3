// E08: reproduce 0x32D80 (a->EAX, b->ECX, c on stack loaded into EDX first; calls 0x2DDF0 this=ESI)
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
int g_128, g_138, g_164, g_174, g_18c;
CItem *g_184;
bool Setup(int a, int b, int c)
{
    g_128 = a;
    g_138 = b;
    g_164 = c;
    g_174 = 0;
    g_18c = 0;
    g_184 = g_list->Find("name");
    return true;
}
int g_x, g_y;
extern "C" __declspec(dllexport) int HarnessEntry(int k)
{
    return Setup(g_x, k, g_y);
}
