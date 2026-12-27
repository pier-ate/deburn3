// Harness driver for src/physics/vehicletuning.cpp: call sites shaped like the originals.
#include "physics/vehicletuning.h"

CTuningBank g_tuningBank;               // 0x00478A50
int g_x[6];

// 0x1103f4: mov ecx,..; mov eax,0x478a50; mov edx,6; loop { call; mov [ecx-0x18],ebx; mov [ecx],ebx;
//           add eax,0x1d0; add ecx,4; dec edx }
extern "C" __declspec(dllexport) void HarnessEntry(int v)
{
    for (int i = 0; i < 6; i++) {
        g_tuningBank.m_records[i].SetDefaults();
        g_x[i] = v;
    }
}
