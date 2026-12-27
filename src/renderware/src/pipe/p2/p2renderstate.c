/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/pipe/p2/p2renderstate.c: the render state of a packet.
 */
#include "renderware/rxpipe.h"

// GLOBAL: 0x0036D2A0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/pipe/p2/p2renderstate.c#1 $";

/* Once the engine has started this copies the default vector. Before that it may only be called to fill the default vector itself. */
// FUNCTION: 0x001EA910
RxRenderStateVector *RxRenderStateVectorSetDefaultRenderStateVector(RxRenderStateVector *rsvp)
{
    if (rsvp != NULL) {
        if (RWSRCGLOBAL(engineStatus) == rwENGINESTATUSSTARTED) {
            *rsvp = RXPIPELINEGLOBAL(defaultRenderState);
        } else {
            RwRGBA opaqueWhite;

            if (rsvp != &RXPIPELINEGLOBAL(defaultRenderState)) {
                RWERROR((E_RW_ENGINESTATUS));
                return NULL;
            }
            opaqueWhite.red = 0xFF;
            opaqueWhite.green = 0xFF;
            opaqueWhite.blue = 0xFF;
            opaqueWhite.alpha = 0xFF;

            rsvp->Flags = rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE | rxRENDERSTATEFLAG_ZTESTENABLE | rxRENDERSTATEFLAG_ZWRITEENABLE;
            rsvp->ShadeMode = rwSHADEMODEGOURAUD;
            rsvp->SrcBlend = rwBLENDSRCALPHA;
            rsvp->DestBlend = rwBLENDINVSRCALPHA;
            rsvp->TextureRaster = NULL;
            rsvp->AddressModeU = rwTEXTUREADDRESSWRAP;
            rsvp->AddressModeV = rwTEXTUREADDRESSWRAP;
            rsvp->FilterMode = rwFILTERLINEAR;
            rsvp->BorderColor = opaqueWhite;
            rsvp->FogType = rwFOGTYPENAFOGTYPE;
            rsvp->FogColor = opaqueWhite;
        }
        return rsvp;
    }
    RWERROR((E_RW_NULLP));
    return NULL;
}
