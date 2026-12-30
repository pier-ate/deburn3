/*
 * RenderWare Audio, streams: what all nodes of a stream's graph have in common.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwanode.h"
#include "renderware/audio/rwauuid.h"

/* returns 0. The linker folded it with a function of the game (CB3StageLogic::RetZero). */
// EXTERN: 0x00024B90
void *_rwaNodeOutputNone(RwaObject *object, void *data);

// FUNCTION: 0x00201FB0
void *_rwaNodeMalloc(size_t size, RwUInt32 hint)
{
    return RwaMalloc(size, rwMEMHINTDUR_EVENT | rwaID_NODE);
}

/* It has at least one parameter more than it uses (with one alone the compiler makes a jump of the call); what it is for is a guess */
// FUNCTION: 0x00201FC0
void _rwaNodeFree(void *mem, void *data)
{
    RwaFree(mem);
}

// GLOBAL: 0x003C29B8
RwaNodeAllocator _rwaNodeAllocator = {_rwaNodeMalloc, _rwaNodeFree, NULL, 0};

// FUNCTION: 0x00201FD0
RwaObject *_rwaNodeConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaNodeData         *node = RwaObjectGetData(object, RwaNodeData);
    const RwaNodeParams *nodeParams = (const RwaNodeParams *)params;

    node->numOutputs = nodeParams->numOutputs < 0 ? 1 : nodeParams->numOutputs;
    node->numInputs = nodeParams->numInputs < 0 ? 1 : nodeParams->numInputs;
    node->output.object = NULL;
    node->output.function = NULL;
    node->output.data = NULL;
    node->frame = 0;
    node->callBack = nodeParams->callBack;
    node->request = rwaNODEREQUESTSTOP;
    node->state = rwaNODESTATEIDLE;
    node->implementation = RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDNodeInterface), object->cls, nodeParams->mallocFn,
                                                   nodeParams->hint);
    node->link.next = NULL;
    node->link.prev = NULL;
    return object;
}

// FUNCTION: 0x00202050
void _rwaNodeUpdate(RwaObject *object)
{
    RwaNodeData *node = RwaObjectGetData(object, RwaNodeData);

    if (node->state != rwaNODESTATEDEAD) {
        switch (node->request) {
        case rwaNODEREQUESTSTOP:
            node->state = rwaNODESTATESTOPPED;
            break;
        case rwaNODEREQUESTPLAY:
            node->state = rwaNODESTATEPLAYING;
            break;
        case rwaNODEREQUESTPAUSE:
            node->state = rwaNODESTATEFILLING;
            break;
        }
        node->frame++;
    }
    if (node->callBack) {
        node->callBack->function(object, node->callBack->data);
    }
}

// FUNCTION: 0x002020A0
void _rwaNodeReset(RwaObject *object)
{
    RwaNode *node = (RwaNode *)object;

    switch (node->node.request) {
    case rwaNODEREQUESTSTOP:
        if (rwLLLinkAttached(&object->sibling)) {
            rwLinkListRemoveLLLink(&object->sibling);
            rwLLLinkInitialize(&object->sibling);
        }
        node->node.state = rwaNODESTATESTOPPED;
        break;
    case rwaNODEREQUESTPLAY:
        node->node.state = rwaNODESTATEPLAYING;
        break;
    case rwaNODEREQUESTPAUSE:
        node->node.state = rwaNODESTATEPAUSED;
        break;
    }
}

// FUNCTION: 0x002020F0
void *_rwaNodeDefaultParams(void *unused, RwaNodeParams *params)
{
    params->numInputs = -1;
    params->numOutputs = -1;
    params->callBack = NULL;
    params->header = NULL;
    params->numBuffers = 1;
    params->mallocFn = NULL;
    params->hint = 0;
    return unused;
}

// FUNCTION: 0x00202120
void _rwaNodeDeinitialize(RwaObject *object, void *callBack, void *data)
{
    RwaImplementationRelease(((RwaNode *)object)->node.implementation);
}

// FUNCTION: 0x00202130
void *_rwaNodeGetState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = RwaObjectGetData(object, RwaNodeData)->state;
    return object;
}

// FUNCTION: 0x00202150
void *_rwaNodeSetState(RwaObject *object, RwInt32 index, void *value)
{
    RwUInt32     request = *(const RwUInt32 *)value;
    RwaNodeData *node = RwaObjectGetData(object, RwaNodeData);

    switch (request) {
    case rwaNODEREQUESTSTOP:
        if (node->state != rwaNODESTATESTOPPED) {
            node->state = rwaNODESTATESTOPPING;
        }
        break;
    case rwaNODEREQUESTPAUSE:
        if (node->state != rwaNODESTATEPAUSED) {
            node->state = rwaNODESTATEFILLING;
        }
        break;
    }
    node->request = request;
    /* To the front of the parent's list: a stopped node has left it (_rwaNodeReset, the wave source's end of a frame) and gets no more
       calls each frame until it is told something new. */
    if (rwLLLinkAttached(&object->sibling)) {
        rwLinkListRemoveLLLink(&object->sibling);
    }
    rwLinkListAddLLLink(&object->parent->children, &object->sibling);
    return object;
}

// FUNCTION: 0x002021C0
void *_rwaNodeSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    const RwaNodeConnection *connection = (const RwaNodeConnection *)value;

    connection->output->object = object;
    connection->output->function = _rwaNodeOutputNone;
    connection->output->data = connection->data;
    return object;
}

// FUNCTION: 0x002021E0
void *_rwaNodeGetOutput(RwaObject *object, RwInt32 index, void *value)
{
    ((RwaNodeConnection *)value)->output = &((RwaNode *)object)->node.output;
    return object;
}

// FUNCTION: 0x002021F0
void *_rwaNodeOutputCall(const RwaNodeOutput *output)
{
    return output->function(output->object, output->data);
}

// FUNCTION: 0x00202210
void *_rwaImplementationSet(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, void *value)
{
    const RwaSlot *s = &implementation->setSlots[slot];
    RwInt32        index = s->index;

    return s->function(object, index, value);
}

// FUNCTION: 0x00202240
void *_rwaImplementationGet(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, void *value)
{
    const RwaSlot *s = &implementation->getSlots[slot];
    RwInt32        index = s->index;

    return s->function(object, index, value);
}

// FUNCTION: 0x00202270
RwUInt32 _rwaImplementationGetWord(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot)
{
    const RwaSlot *s = &implementation->getSlots[slot];
    RwUInt32       value;

    s->function(object, s->index, &value);
    return value;
}

// FUNCTION: 0x002022A0
void *_rwaImplementationSetWord(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot, RwUInt32 value)
{
    return _rwaImplementationSet(object, implementation, slot, &value);
}

// FUNCTION: 0x002022C0
RwUInt32 _rwaImplementationGetWordCall(RwaObject *object, const RwaImplementation *implementation, RwInt32 slot)
{
    RwInt32 number = slot;

    /* the parameter is used again for the result */
    _rwaImplementationGet(object, implementation, number, &slot);
    return slot;
}

// FUNCTION: 0x002022F0
RwaBufferRing *_rwaBufferRingInitialize(RwaBufferRing *ring, RwaBufferDesc *entries, RwUInt8 size)
{
    ring->first = ring->pad02 = ring->count = 0;
    ring->size = size;
    ring->entries = entries;
    return ring;
}

// FUNCTION: 0x00202310
RwaBufferDesc *_rwaBufferRingAdd(RwaBufferRing *ring)
{
    RwaBufferDesc *entry = NULL;
    RwUInt32       i;

    if (ring->count != ring->size) {
        i = ring->first + ring->count;
        if (i >= ring->size) {
            i -= ring->size;
        }
        ring->count++;
        entry = &ring->entries[i];
    }
    entry->flags &= ~8;         /* also with a full ring: a write to address 0 */
    return entry;
}

// FUNCTION: 0x00202350
void _rwaBufferRingRemove(RwaBufferRing *ring, RwaBufferDesc *buffer)
{
    RwUInt32 i = ring->first + 1;

    if (i >= ring->size) {
        i -= ring->size;
    }
    ring->count--;
    ring->first = (RwUInt8)i;
}

// FUNCTION: 0x00202370
RwUInt32 _rwaNodeGetStateWord(const RwaObject *object)
{
    return RwaObjectGetData(object, RwaNodeData)->state;
}

// FUNCTION: 0x00202380
void *_rwaNodeConnect(RwaNode *node, void *data, RwaNode *target, void *targetData)
{
    RwaNodeConnection connection;
    const RwaSlot    *s;

    connection.data = targetData;
    s = &target->node.implementation->getSlots[rwaNODEGETOUTPUT];
    s->function(&target->object, s->index, &connection);
    connection.data = data;
    s = &node->node.implementation->setSlots[rwaNODESETOUTPUT];
    return s->function(&node->object, s->index, &connection);
}
