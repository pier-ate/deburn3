// PC port: RenderWare's Xbox OS file layer (os/xbox): the game's file callbacks. src/app/discerror.cpp installs the
// update (wait for an asynchronous read) and cancel callbacks of its "rw:" device here; RenderWare's Xbox file
// reads call them. The readers are not ported yet; the setters keep the values where the original does.
#include "../../rwport.h"

struct IFile;
typedef int (*RwXbFileUpdateFn)(IFile *, int);
typedef int (*RwXbFileCancelFn)(IFile *);

extern RwXbFileUpdateFn s_rwXbFileUpdate;   // RW 0x0041B404
extern RwXbFileCancelFn s_rwXbFileCancel;   // RW 0x0041B408

// RW 0x001F56A0 RwFileFunc_1F56A0
extern "C" void RwFileFunc_1F56A0(RwXbFileUpdateFn update) { s_rwXbFileUpdate = update; }

// RW 0x001F56B0 RwFileFunc_1F56B0
extern "C" void RwFileFunc_1F56B0(RwXbFileCancelFn cancel) { s_rwXbFileCancel = cancel; }
