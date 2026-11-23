// PC port: RenderWare src/batextur.c -- textures and texture dictionaries: the texture module (free lists, the list
// of dictionaries, the current dictionary, the texture find / read callbacks) and RwTexDictionaryCreate.
#include "rwport.h"

// textureTKList (RW 0x003C0B74), texDictTKList (RW 0x003C0B8C): rwport.h

struct RwTexDictionary {           // 0x18
    RwObject object;               // +0x00 type 6
    RwLinkList texturesInDict;     // +0x08
    RwLLLink lInInstance;          // +0x10 in the module's dictionary list
};

typedef void *(*RwTextureCallBack)(...);

struct RwTextureGlobals {                  // 0x34
    RwLinkList texDictList;                // +0x00
    RwFreeList *textureFreeList;           // +0x08
    RwFreeList *texDictFreeList;           // +0x0C
    RwTexDictionary *currentTexDict;       // +0x10
    RwTextureCallBack textureFindCB;       // +0x14 RwTextureSetFindCallBack
    RwTextureCallBack textureReadCB;       // +0x18 RwTextureSetReadCallBack
    void *unused1C, *unused20;
    RwChar *mipmapNameBuffer;              // +0x24
    RwInt16 mipmapNameSize;                // +0x28
    RwUInt16 pad;
    RwTextureCallBack mipmapNameCB;        // +0x2C
    RwTextureCallBack autoMipmapNameCB;    // +0x30
};
static_assert(sizeof(RwTextureGlobals) == 0x34, "RwTextureGlobals size");

extern RwModuleInfo textureModule;             // RW 0x0041ACF0
extern RwFreeList s_textureFreeListSpace;      // RW 0x0041ACCC
extern RwFreeList s_texDictFreeListSpace;      // RW 0x0041ACF8
extern RwTexDictionary *s_defaultTexDict;      // RW 0x0041AD1C
// RwTextureSetFreeListCreateParams' / RwTexDictionarySetFreeListCreateParams' values (.data)
extern RwInt32 s_textureFreeListBlockSize;     // RW 0x003C0BA4
extern RwInt32 s_textureFreeListPrealloc;      // RW 0x003C0BA8
extern RwInt32 s_texDictFreeListBlockSize;     // RW 0x003C0BAC
extern RwInt32 s_texDictFreeListPrealloc;      // RW 0x003C0BB0

static RwTextureGlobals *Globals() { return RwEngineGlobal<RwTextureGlobals>(textureModule.globalsOffset); }

// The default callbacks, not ported yet.
static void *DefaultFind(...) { _rwPortStdTrap("texture find callback (0x001E3640)"); return 0; }
static void *DefaultRead(...) { _rwPortStdTrap("texture read callback (0x001E3670)"); return 0; }
static void *DefaultMipmapName(...) { _rwPortStdTrap("mipmap name callback (0x001E2930)"); return 0; }
static void *DefaultAutoMipmapName(...) { _rwPortStdTrap("auto mipmap name callback (0x001E2330)"); return 0; }

// RW 0x001E2C70 RwTexDictionaryCreate
extern "C" RwTexDictionary *RwTexDictionaryCreate(void)
{
    RwTextureGlobals *g = Globals();
    RwTexDictionary *d = (RwTexDictionary *)RwFreeListAlloc(g->texDictFreeList, rwMEMHINTDUR_EVENT | 0x16);
    if (!d)
        return 0;
    d->object.type = 6;   // rwTEXDICTIONARY
    d->object.subType = d->object.flags = d->object.privateFlags = 0;
    d->object.parent = 0;
    rwLinkListAddLLLink(&g->texDictList, &d->lInInstance);
    rwLinkListInitialize(&d->texturesInDict);
    _rwPluginRegistryInitObject(&texDictTKList, d);
    return d;
}

// RW 0x001E36F0 RwTexDictionaryDestroy (the textures it holds are not ported yet: it must be empty)
extern "C" RwBool RwTexDictionaryDestroy(RwTexDictionary *d)
{
    RwTextureGlobals *g = Globals();
    if (g->currentTexDict == d)
        g->currentTexDict = 0;
    if (!rwLinkListEmpty(&d->texturesInDict))
        _rwPortStdTrap("RwTexDictionaryDestroy of a non-empty dictionary (0x001E2CE0)");
    _rwPluginRegistryDeInitObject(&texDictTKList, d);
    rwLLLinkRemove(&d->lInInstance);
    RwFreeListFree(g->texDictFreeList, d);
    return 1;
}

// RW 0x001E3830 _rwTextureOpen
void *_rwTextureOpen(void *instance, RwInt32 offset, RwInt32)
{
    textureModule.globalsOffset = offset;
    RwTextureGlobals *g = Globals();
    g->textureFreeList = RwFreeListCreateAndPreallocateSpace(textureTKList.sizeOfStruct, s_textureFreeListBlockSize, 4,
                                                             s_textureFreeListPrealloc,
                                                             &s_textureFreeListSpace, rwMEMHINTDUR_GLOBAL | 6);
    if (!g->textureFreeList)
        return 0;
    g->texDictFreeList = RwFreeListCreateAndPreallocateSpace(texDictTKList.sizeOfStruct, s_texDictFreeListBlockSize, 4,
                                                             s_texDictFreeListPrealloc,
                                                             &s_texDictFreeListSpace, rwMEMHINTDUR_GLOBAL | 0x408);
    if (!g->texDictFreeList) {
        RwFreeListDestroy(g->textureFreeList);
        g->textureFreeList = 0;
        return 0;
    }
    rwLinkListInitialize(&g->texDictList);
    textureModule.numInstances++;
    s_defaultTexDict = RwTexDictionaryCreate();
    g->currentTexDict = s_defaultTexDict;
    if (!s_defaultTexDict) {
        RwFreeListDestroy(g->texDictFreeList);
        g->texDictFreeList = 0;
        RwFreeListDestroy(g->textureFreeList);
        g->textureFreeList = 0;
        return 0;
    }
    g->unused1C = g->unused20 = 0;
    g->textureReadCB = DefaultRead;
    g->textureFindCB = DefaultFind;
    g->mipmapNameCB = DefaultMipmapName;
    g->autoMipmapNameCB = DefaultAutoMipmapName;
    g->mipmapNameBuffer = 0;
    g->mipmapNameSize = 0;
    return instance;
}

// RW 0x001E3760 _rwTextureClose
void *_rwTextureClose(void *instance, RwInt32, RwInt32)
{
    RwTextureGlobals *g = Globals();
    if (g->mipmapNameBuffer) {
        RwFree(g->mipmapNameBuffer);
        g->mipmapNameBuffer = 0;
        g->mipmapNameSize = 0;
    }
    if (g->textureFreeList && g->texDictFreeList && s_defaultTexDict) {
        for (RwLLLink *l = g->texDictList.link.next; l != &g->texDictList.link; l = l->next) {
            if ((RwTexDictionary *)((RwUInt8 *)l - offsetof(RwTexDictionary, lInInstance)) == s_defaultTexDict) {
                RwTexDictionaryDestroy(s_defaultTexDict);
                s_defaultTexDict = 0;
                break;
            }
        }
    }
    if (g->textureFreeList) {
        RwFreeListDestroy(g->textureFreeList);
        g->textureFreeList = 0;
    }
    if (g->texDictFreeList) {
        RwFreeListDestroy(g->texDictFreeList);
        g->texDictFreeList = 0;
    }
    textureModule.numInstances--;
    return instance;
}
