/*
 * RenderWare Audio: classes, interfaces, attributes and objects.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does. W / R behind a member:
 * who writes and who reads it.
 *
 * How it fits together. A class (RwaClass) describes objects: size of their private data, constructor, per-frame functions. Everything
 * that can be set or read from outside is an attribute, a row {id, type, function} of the class's two tables. An interface is a list of
 * attribute ids without functions. An implementation joins the two: for one class and one interface it holds the functions in the order
 * of the interface, so that code can call "attribute 3 of the wave source interface" of an object whose class it does not know.
 */
#ifndef RENDERWARE_AUDIO_RWAOBJECT_H
#define RENDERWARE_AUDIO_RWAOBJECT_H

#include "renderware/audio/rwabase.h"

typedef struct RwaClass          RwaClass;
typedef struct RwaObject         RwaObject;
typedef struct RwaInterface      RwaInterface;
typedef struct RwaImplementation RwaImplementation;
typedef struct RwaTypeInfo       RwaTypeInfo;

/* ---- types of attribute values (core/rwatype.c) ---------------------------------------------------------------------------------- */

struct RwaTypeInfo {
    RwaUniqueID        id;              /* +0x00 */
    void              *minValue;        /* +0x0C */
    void              *maxValue;        /* +0x10 */
    RwUInt32           kind;            /* +0x14, basic type and size; R _rwaTypeValueGetSize */
    const RwaTypeInfo *base;            /* +0x18; R _rwaTypeListFindBase */
    RwUInt32           flags;           /* +0x1C, 1 = the owner's memory, 2 = own min / max values */
    RwLLLink           link;            /* +0x20 */
};                                      /* 0x28 */

typedef struct RwaTypeList {
    RwInt32    count;                   /* +0x00 */
    RwLinkList list;                    /* +0x04 */
} RwaTypeList;                          /* 0x0C */

/* a type is given by its UUID in the tables; RwaTypeResolve replaces that by the pointer when a class or interface takes the table */
typedef struct RwaTypeRef {
    const void *type;                   /* +0x00, const RwUUID * or RwaTypeInfo * */
    RwBool      isUUID;                 /* +0x04 */
} RwaTypeRef;                           /* 0x08 */

// GLOBAL: 0x00764110
extern RwaTypeList _rwaTypeList;

/* RwaTypeInfo.kind */
#define rwaTYPEKINDUINT8   0x0001
#define rwaTYPEKINDINT8    0x0002
#define rwaTYPEKINDUINT16  0x0004
#define rwaTYPEKINDINT16   0x0008
#define rwaTYPEKINDUINT32  0x0010
#define rwaTYPEKINDINT32   0x0020
#define rwaTYPEKINDUINT64  0x0040
#define rwaTYPEKINDINT64   0x0080
#define rwaTYPEKINDUINT128 0x0100       /* 16 bytes; this one, the next and 0x800 are used by no type of the library */
#define rwaTYPEKINDINT128  0x0200
#define rwaTYPEKINDREAL    0x0400
#define rwaTYPEKIND800     0x0800       /* 4 bytes */
#define rwaTYPEKINDPOINTER 0x1000
#define rwaTYPEKINDSTRUCT  0x2000       /* minValue is 0 and maxValue the size of the structure */
#define rwaTYPEKINDDERIVED 0x4000       /* with the kind of the base */

#define rwaTYPEINFOFLAGSTATIC       1
#define rwaTYPEINFOFLAGSTATICVALUES 2

/* bytes of one value of a kind, 0 = not a kind */
// EXTERN: 0x001F58C0
RwUInt32     _rwaTypeValueGetSize(RwUInt32 kind);
/* ref, or NULL if there is no such type */
// EXTERN: 0x001FDB80
RwaTypeRef  *RwaTypeResolve(RwaTypeRef *ref);
// EXTERN: 0x001FDFA0
RwBool       _rwaTypeOpen(void);
// EXTERN: 0x001FDAF0
void         _rwaTypeClose(void);
// EXTERN: 0x001FFFE0
void         _rwaTypeInfoFree(RwaTypeInfo *type);
// EXTERN: 0x00200010
void         _rwaTypeListInitialize(RwaTypeList *list);
// EXTERN: 0x00200030
RwaTypeList *_rwaTypeListAdd(RwaTypeList *list, RwaTypeInfo *type);
// EXTERN: 0x00200070
RwaTypeList *_rwaTypeListRemove(RwaTypeList *list, RwaTypeInfo *type);
// EXTERN: 0x002000B0
RwaTypeInfo *_rwaTypeListFindUUID(RwaTypeList *list, const RwUUID *uuid);
// EXTERN: 0x00200100
RwaTypeInfo *_rwaTypeListFindBase(RwaTypeList *list, const RwaTypeInfo *base);
// EXTERN: 0x00200130
RwaTypeInfo *_rwaTypeListGet(RwaTypeList *list, RwInt32 index);

/* ---- attributes ---------------------------------------------------------------------------------------------------------------- */

/* sets or gets an attribute: value points to it. index is the row in the class's table. */
typedef void *(*RwaAttributeFn)(RwaObject *object, RwInt32 index, void *value);

typedef struct RwaAttribute {
    RwaUniqueID    id;                  /* +0x00 */
    RwaTypeRef     type;                /* +0x0C */
    RwaAttributeFn function;            /* +0x14, RwaNop if the table has none */
} RwaAttribute;                         /* 0x18 */

typedef struct RwaAttributeSet {
    const RwaInterface *interfaceDef;   /* +0x00, W RwaClassSetInterface */
    RwLinkList          implementations;/* +0x04, RwaImplementation.link */
    RwUInt16            numSet;         /* +0x0C */
    RwUInt16            numGet;         /* +0x0E */
    RwaAttribute       *setTable;       /* +0x10 */
    RwaAttribute       *getTable;       /* +0x14 */
} RwaAttributeSet;                      /* 0x18 */

/* which of the two tables, where a function takes that as a number; the pins of an object (RwaPins) are divided in the same way */
#define rwaATTRIBUTESET 1
#define rwaATTRIBUTEGET 2

/* ---- interfaces (core/rwainterface.c) -------------------------------------------------------------------------------------------- */

typedef struct RwaInterfaceAttribute {
    RwaUniqueID id;                     /* +0x00 */
    RwaTypeRef  type;                   /* +0x0C */
} RwaInterfaceAttribute;                /* 0x14 */

struct RwaInterface {
    RwaUniqueID            id;          /* +0x00 */
    RwaInterfaceAttribute *getTable;    /* +0x0C */
    RwaInterfaceAttribute *setTable;    /* +0x10 */
    RwUInt16               numSet;      /* +0x14 */
    RwUInt16               numGet;      /* +0x16 */
    RwUInt32               flags;       /* +0x18, rwaINTERFACEFLAG* */
    RwBool (*destroy)(RwaInterface *);  /* +0x1C */
    RwLLLink               link;        /* +0x20, in the list of all interfaces */
};                                      /* 0x28 */

#define rwaINTERFACEFLAGSTATICTABLES 1  /* the tables are the owner's */
#define rwaINTERFACEFLAGSTATIC       2  /* the structure is the owner's */

typedef struct RwaSlot {
    RwaAttributeFn function;            /* +0x00 */
    RwUInt16       index;               /* +0x04, row in the class's table */
} RwaSlot;                              /* 0x08 */

struct RwaImplementation {
    const RwaInterface *interfaceDef;   /* +0x00 */
    RwaSlot            *setSlots;       /* +0x04 */
    RwaSlot            *getSlots;       /* +0x08 */
    RwUInt32            refCount;       /* +0x0C, users besides the first */
    RwUInt32            flags;          /* +0x10, 1 = the owner's memory */
    RwLLLink            link;           /* +0x14, in RwaAttributeSet.implementations */
};                                      /* 0x1C, the slots follow */

typedef void *(*RwaMallocFn)(size_t size, RwUInt32 hint);

/* TRUE when the last user has gone */
// EXTERN: 0x001FD330
RwBool             RwaImplementationRelease(RwaImplementation *implementation);
/* the interface if the class has all its attributes */
// EXTERN: 0x001FD370
RwaInterface      *RwaInterfaceIsSupported(RwaInterface *interfaceDef, const RwaClass *cls, RwBool unused);
// EXTERN: 0x001FD480
RwaInterface      *RwaInterfaceSetAttributes(RwaInterface *interfaceDef, RwaInterfaceAttribute *setTable, RwUInt32 numSet,
                                             RwaInterfaceAttribute *getTable, RwUInt32 numGet);
// EXTERN: 0x001FD5A0
RwaInterface      *RwaInterfaceCreate(RwaInterface *inPlace);
// EXTERN: 0x001FD620
RwBool             RwaInterfaceDestroy(RwaInterface *interfaceDef);
// EXTERN: 0x001FD6C0
RwaInterface      *RwaInterfaceFind(const RwUUID *uuid);
/* the implementation of interfaceDef by cls; an existing one gets one more user */
// EXTERN: 0x001FD770
RwaImplementation *RwaImplementationCreate(RwaInterface *interfaceDef, RwaClass *cls, RwaMallocFn mallocFn, RwUInt32 hint);

/* ---- classes (core/rwaclass.c) --------------------------------------------------------------------------------------------------- */

typedef RwaObject *(*RwaConstructFn)(RwaObject *object, RwaObject *parent, void *params,
                                     RwaObject *(*alloc)(RwaClass *cls, void *data, void *params, RwUInt32 size), void *data);
typedef void       (*RwaDestructFn)(RwaObject *object, void *callBack, void *data);
typedef RwaObject *(*RwaFrameFn)(RwaObject *object);
typedef void      *(*RwaDefaultParamsFn)(void *unused, void *params);

struct RwaClass {
    RwaUniqueID        id;              /* +0x00 */
    RwUInt32           flags;           /* +0x0C, rwaCLASSFLAG* */
    RwLinkList         children;        /* +0x10, classes whose objects may have an object of this one as parent */
    RwLLLink           link;            /* +0x18, in children of the parent */
    RwLinkList         list;            /* +0x20, the wave classes that belong to this class (RwaWaveClass.link), as the Xbox waves do to the device */
    RwaConstructFn     construct;       /* +0x28, R RwaObjectCreate */
    RwaFrameFn         beginFrame;      /* +0x2C, R _rwaObjectForAllBeginFrame */
    RwaFrameFn         endFrame;        /* +0x30, R _rwaObjectForAllEndFrame */
    RwaDestructFn      destruct;        /* +0x34, R RwaObjectDestroy */
    RwBool (*destroy)(RwaClass *cls);   /* +0x38, R RwaClassDestroy */
    RwaDefaultParamsFn defaultParams;   /* +0x3C, R RwaObjectCreate, RwaClassInitParams */
    RwUInt32           size;            /* +0x40, private data: 28 bits, log2 of its alignment in the upper 4 */
    RwUInt16           paramsSize;      /* +0x44 */
    RwUInt16           objectsPerBlock; /* +0x46, R _rwaClassCreateHeap */
    void              *heap;            /* +0x48, RwaFreeList or RwaHeap (flags) */
    RwaAttributeSet   *attributes;      /* +0x4C */
    RwLinkList        *pins;            /* +0x50, types of the pins, RwaTypeInfo.link */
    void              *pinTable;        /* +0x54, only for the classes of a stream's nodes: the formats they take (RwaNodePins, rwanode.h) */
    RwUInt32           memoryHint;      /* +0x58 */
};                                      /* 0x5C */

#define rwaCLASSFLAGSTATICTABLES     0x01   /* the attribute tables are the owner's */
#define rwaCLASSFLAGFREELIST         0x02   /* the class itself comes from the module's free list */
#define rwaCLASSFLAGHASATTRIBUTES    0x04
#define rwaCLASSFLAGHASPINS          0x08
#define rwaCLASSFLAGSTATICATTRIBUTES 0x10   /* attributes is the owner's */
#define rwaCLASSFLAGSTATICPINS       0x20   /* pins is the owner's */
#define rwaCLASSFLAGFREELISTHEAP     0x40
#define rwaCLASSFLAGHEAP             0x80

#define rwaCLASSSIZEMASK             0x0FFFFFFF
#define rwaCLASSALIGNSHIFT           28

#define RwaClassGetDataSize(cls)     ((cls)->size & rwaCLASSSIZEMASK)
#define RwaClassGetAlignment(cls)    ((RwUInt32)1 << ((cls)->size >> rwaCLASSALIGNSHIFT))
/* every class set-up asks for the alignment that sizeof(RwaObject) has */
#define RwaClassSetAlignment(cls)    ((cls)->size |= rwaLOG2(rwaALIGNOF(sizeof(RwaObject))) << rwaCLASSALIGNSHIFT)

/* the root of all classes */
// GLOBAL: 0x00764134
extern RwaClass *_rwaRootClass;
// GLOBAL: 0x003C113C
extern RwUUID _rwaRootClassUUID;

// EXTERN: 0x001F8520
RwaClass *RwaClassSetInterface(RwaClass *cls, RwaInterface *interfaceDef);
// EXTERN: 0x001F8550
RwaClass *RwaClassSetID(RwaClass *cls, const RwUUID *uuid, RwChar *name);
/* the class's defaults in params; NULL if the class has none */
// EXTERN: 0x001F8580
RwaClass *RwaClassInitParams(RwaClass *cls, void *params);
/* the free list (or heap) that a class's objects come from; a class with one object at a time gets none (heap = 1). NULL = no memory */
// EXTERN: 0x001F85A0
RwaClass *_rwaClassCreateHeap(RwaClass *cls, RwUInt32 size, RwBool useFreeList);
// EXTERN: 0x001F8640
RwaObject *_rwaClassAllocObject(RwaClass *cls, RwUInt32 size);
// EXTERN: 0x001F8690
void      _rwaClassFreeObject(RwaObject *object, void *callBack, void *data);
/* parent if objects of child may have an object of parent as parent, else NULL */
// EXTERN: 0x001F8720
RwaClass *_rwaClassIsParent(RwaClass *parent, RwaClass *child);
/* TRUE ends the search at cls */
typedef RwBool (*RwaClassCallBack)(RwaClass *parent, RwaClass *cls, void *data);
/* depth first below root (NULL = all classes), with root itself only if includeRoot is TRUE; *parent gets the parent of the class found */
// EXTERN: 0x001F8750
RwaClass *_rwaClassFind(RwaClass *root, RwaClass **parent, RwaClassCallBack callBack, void *data, RwBool includeRoot);
/* puts every class below root that has all attributes of the interface into list */
// EXTERN: 0x001F8A40
RwBool    RwaClassFindByInterface(RwaClass *root, RwaInterface *interfaceDef, RwaList *list);
/* FALSE if a class below it could not be destroyed */
// EXTERN: 0x001F8970
RwBool    RwaClassDestroy(RwaClass *cls);
/* root and parent may be NULL */
// EXTERN: 0x001F8B10
RwaClass *RwaClassFindByUUID(RwaClass *root, const RwUUID *uuid, RwaClass **parent);
// EXTERN: 0x001F8F40
RwBool    _rwaClassOpen(void);
// EXTERN: 0x001F8D30
void      _rwaClassClose(void);
// EXTERN: 0x001F8B70
RwaClass *RwaClassSetAttributes(RwaClass *cls, RwaAttribute *setTable, RwUInt16 numSet, RwaAttribute *getTable, RwUInt16 numGet);
/* inPlace, attributes and pins may be NULL: memory comes from the module then */
// EXTERN: 0x001F8E20
RwaClass *RwaClassCreate(RwaClass *parent, RwUInt32 flags, RwaClass *inPlace, RwaAttributeSet *attributes, RwLinkList *pins,
                         RwUInt32 memoryHint);

/* ---- objects (core/rwaobject.c) -------------------------------------------------------------------------------------------------- */

struct RwaObject {
    RwaClass  *cls;                     /* +0x00 */
    RwLLLink   link;                    /* +0x04, in the list of all objects */
    RwLinkList children;                /* +0x0C */
    RwLLLink   sibling;                 /* +0x14, in children of the parent */
    RwUInt32   flags;                   /* +0x1C, rwaOBJECTFLAG* */
    void      *data;                    /* +0x20, private data: behind this structure at the class's alignment, so (object + 1) for all
                                           classes seen; NULL if the class has none */
    RwaObject *parent;                  /* +0x24 */
};                                      /* 0x28; the private data of the class follows */

#define rwaOBJECTFLAGPINS      0x01     /* lists of pin connections behind the private data */
#define rwaOBJECTFLAGREFCOUNT  0x02     /* a word for the user behind the private data */
#define rwaOBJECTFLAG4         0x04     /* the stream engine gives it to its nodes; if the class has no heap yet, it gets a free list */
#define rwaOBJECTFLAGMEMORYBEFORE 0x08  /* the address of the memory to free stands in front of the object; both R _rwaClassFreeObject */
#define rwaOBJECTFLAGMEMORYBEHIND 0x10  /* it stands behind everything */
#define rwaOBJECTFLAGUSERALLOC 0x20     /* memory from RwaObjectCreate's alloc */
/* RwaObjectDestroy's callBack: gives back what alloc gave */
typedef void (*RwaObjectFreeFn)(void *memory, void *data);

#define RwaObjectGetData(object, type) ((type *)(object)->data)

/* Pins: one list of connections for every attribute, only for objects created with rwaOBJECTFLAGPINS. The game creates none, so most
   of the meaning is a guess. */
typedef struct RwaConnection {
    RwUInt32 pad00[3];                  /* +0x00, not seen */
    RwLLLink source;                    /* +0x0C, in RwaGetPin.connections */
    RwLLLink sink;                      /* +0x14, in RwaSetPin.connections */
} RwaConnection;                        /* 0x1C */

typedef struct RwaSetPin {
    RwLinkList connections;             /* +0x00 */
    void      *pad08;                   /* +0x08, W the address of the pin itself */
} RwaSetPin;                            /* 0x0C */

typedef struct RwaGetPin {
    RwLinkList connections;             /* +0x00 */
} RwaGetPin;                            /* 0x08 */

typedef struct RwaPins {
    RwaSetPin *setPins;                 /* +0x00 */
    RwaGetPin *getPins;                 /* +0x04 */
} RwaPins;                              /* 0x08; the two arrays follow */

/* what stands behind an object's private data: a word for the user (rwaOBJECTFLAGREFCOUNT), then the pins (rwaOBJECTFLAGPINS) */
#define RwaObjectGetEnd(object)                                                                                          \
    ((object)->data ? (RwUInt8 *)(object)->data + RwaClassGetDataSize((object)->cls) : (RwUInt8 *)((object) + 1))
#define RwaObjectGetPins(object)                                                                                         \
    ((object)->data                                                                                                      \
         ? (((object)->flags & rwaOBJECTFLAGREFCOUNT)                                                                    \
                ? (RwaPins *)((RwUInt8 *)(object)->data + RwaClassGetDataSize((object)->cls) + sizeof(RwUInt32))         \
                : (RwaPins *)((RwUInt8 *)(object)->data + RwaClassGetDataSize((object)->cls)))                           \
         : (((object)->flags & rwaOBJECTFLAGREFCOUNT) ? (RwaPins *)((RwUInt32 *)((object) + 1) + 1)                      \
                                                      : (RwaPins *)((object) + 1)))

/* gives the memory for an object, or NULL: the class's heap is used then */
typedef RwaObject *(*RwaObjectAllocFn)(RwaClass *cls, void *data, void *params, RwUInt32 size);

typedef RwBool (*RwaObjectCallBack)(RwaObject *object, void *data);

/* stops at the first object for which the callback says FALSE */
// EXTERN: 0x001F5C00
void       RwaObjectForAll(RwaObjectCallBack callBack, void *data);
/* The object and its children, but not the children's children: a class whose objects have some calls the function again for them, as the
   device does at the end of a frame. Both return NULL if one of the functions did; skipSelf: only the children. */
// EXTERN: 0x001F5C40
RwaObject *_rwaObjectForAllBeginFrame(RwaObject *object, RwBool skipSelf);
// EXTERN: 0x001F5CB0
RwaObject *_rwaObjectForAllEndFrame(RwaObject *object, RwBool skipSelf);
// EXTERN: 0x001F5BE0
RwBool     _rwaObjectFindByClassCallBack(RwaObject *object, void *data);
// EXTERN: 0x001F5D40
RwaObject *_rwaObjectDisconnect(RwaObject *object, RwUInt32 index, RwInt32 kind);
/* bytes of an object with everything behind it; *offset = where the private data begins */
// EXTERN: 0x001F5E40
RwUInt32   _rwaObjectGetSize(RwaClass *cls, RwUInt32 flags, RwUInt32 *offset);
/* the flags of the first object of cls that has rwaOBJECTFLAG4, else 0 */
// EXTERN: 0x001F5F00
RwUInt32   _rwaClassGetObjectFlags(RwaClass *cls);
// EXTERN: 0x001F6010
void       _rwaObjectClose(void);
// EXTERN: 0x001F62B0
RwBool     _rwaObjectOpen(void);
// EXTERN: 0x001F5E30
RwaObject *_rwaObjectGetRoot(void);
// EXTERN: 0x001F5F30
void       RwaObjectDestroy(RwaObject *object, void *callBack, void *data);
/* alloc and data: memory of the caller's; parent NULL = the root object */
// EXTERN: 0x001F6050
RwaObject *RwaObjectCreate(RwaClass *cls, RwaObject *parent, RwUInt32 flags, void *params, RwaObjectAllocFn alloc, void *data);

/* does nothing: the function of an attribute that a class accepts but does not have. The linker folded RenderWare Graphics'
   PluginDefaultConstructor into it. */
// EXTERN: 0x002087B0
void      *RwaNop(RwaObject *object, RwInt32 index, void *value);

/* ---- the set-up of one interface, the same in twelve files ------------------------------------------------------------------------ */

/* the body of a function `RwaInterface *Open(void)` */
#define RWAINTERFACEOPEN(interfaceDef, theUUID, setTable, getTable)                                                      \
    if (!RwaInterfaceCreate(&interfaceDef)) {                                                                            \
        return NULL;                                                                                                     \
    }                                                                                                                    \
    RwaInterfaceSetID(&interfaceDef.id, &theUUID, NULL);                                                                 \
    RwaInterfaceSetAttributes(&interfaceDef, setTable, sizeof(setTable) / sizeof(setTable[0]),                           \
                              getTable, sizeof(getTable) / sizeof(getTable[0]));                                         \
    return &interfaceDef
/* a row of an interface's table */
#define RWAINTERFACEROW(theUUID, typeUUID) {{&theUUID, NULL, 0}, {&typeUUID, TRUE}}
/* a row of a class's table */
#define RWAATTRIBUTEROW(theUUID, typeUUID, function) {{&theUUID, NULL, 0}, {&typeUUID, TRUE}, function}

#endif /* RENDERWARE_AUDIO_RWAOBJECT_H */
