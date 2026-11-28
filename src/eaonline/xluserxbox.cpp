// EA online SDK: XlUser, the Xbox Live user list (.text 0x210710-0x210DE0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include "eaonline/xluserxbox.h"

extern "C" {

// FUNCTION: 0x00210C40 _XlUserFn_210C40
int XlUserFn_210C40(XlUserRefT *pRef, XlUserEntryT *pEntry)
{
    return (int)(pEntry - pRef->pUsers);
}

// FUNCTION: 0x00210C60 _XlUserGetError
int XlUserGetError(XlUserRefT *pRef, int iState)
{
    if (pRef->iState == iState)
    {
        return pRef->iError;
    }
    return 4;
}

// FUNCTION: 0x00210C80 _XlUserSetState
void XlUserSetState(XlUserRefT *pRef, int iState)
{
    if (iState < 6)
    {
        if (iState == 2)
        {
            pRef->iPending = 2;
        }
        pRef->iState = iState;
    }
}

// FUNCTION: 0x00210CB0 _XlUserGetState
int XlUserGetState(XlUserRefT *pRef)
{
    return pRef->iState;
}

}
