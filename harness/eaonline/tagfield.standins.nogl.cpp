// Stand-ins for the callees of src/eaonline/tagfield.cpp that are not decompiled yet (non-/GL, plain cdecl).
#include "eaonline/tagfield.h"

extern "C" {

int TagFieldSetRaw(char *pRecord, int iLength, const char *pField)    // 0x213280
{
    return iLength + (int)pField + (int)pRecord;
}

}
