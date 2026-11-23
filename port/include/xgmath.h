// PC-port shim for the XDK's <xgmath.h>: XG vector / matrix types (Xbox layouts) and the XG maths functions the
// game calls (implemented by port/platform).
#pragma once
#include <xtl.h>

typedef struct _D3DVECTOR { float x, y, z; } D3DVECTOR;

struct XGVECTOR3 : public D3DVECTOR {
    XGVECTOR3() {}
    XGVECTOR3(float fx, float fy, float fz) { x = fx; y = fy; z = fz; }
};

struct XGVECTOR4 {
    float x, y, z, w;
    XGVECTOR4() {}
    XGVECTOR4(float fx, float fy, float fz, float fw) : x(fx), y(fy), z(fz), w(fw) {}
};

struct XGPLANE {
    float a, b, c, d;
    XGPLANE() {}
    XGPLANE(float fa, float fb, float fc, float fd) : a(fa), b(fb), c(fc), d(fd) {}
};

__declspec(align(16)) struct XGMATRIX : public D3DMATRIX {
    XGMATRIX() {}
    float &operator()(UINT row, UINT col) { return m[row][col]; }
    float operator()(UINT row, UINT col) const { return m[row][col]; }
};

#define XG_PI ((FLOAT)3.141592654f)

extern "C" {
XGMATRIX *WINAPI XGMatrixIdentity(XGMATRIX *pOut);
XGMATRIX *WINAPI XGMatrixPerspectiveFovLH(XGMATRIX *pOut, FLOAT fovy, FLOAT Aspect, FLOAT zn, FLOAT zf);
XGMATRIX *WINAPI XGMatrixMultiply(XGMATRIX *pOut, CONST XGMATRIX *pM1, CONST XGMATRIX *pM2);
XGMATRIX *WINAPI XGMatrixTranspose(XGMATRIX *pOut, CONST XGMATRIX *pM);
XGMATRIX *WINAPI XGMatrixRotationAxis(XGMATRIX *pOut, CONST XGVECTOR3 *pV, FLOAT Angle);
XGMATRIX *WINAPI XGMatrixReflect(XGMATRIX *pOut, CONST XGPLANE *pPlane);
}

#define D3DXMATRIX XGMATRIX
#define D3DXVECTOR3 XGVECTOR3
#define D3DXVECTOR4 XGVECTOR4
#define D3DXPLANE XGPLANE
#define D3DXMatrixIdentity XGMatrixIdentity
#define D3DXMatrixMultiply XGMatrixMultiply
#define D3DXMatrixTranspose XGMatrixTranspose
#define D3DXMatrixRotationAxis XGMatrixRotationAxis
#define D3DXMatrixReflect XGMatrixReflect
