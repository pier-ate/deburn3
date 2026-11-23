// PC port: the XG maths functions the game calls (port/include/xgmath.h). The XDK's XGMath is D3DX's maths
// library under another prefix; these are the standard D3DX definitions (row vectors, left-handed).
#include <xgmath.h>

#include <math.h>
#include <string.h>

extern "C" XGMATRIX *WINAPI XGMatrixIdentity(XGMATRIX *out)
{
    memset(out->m, 0, sizeof(out->m));
    out->m[0][0] = out->m[1][1] = out->m[2][2] = out->m[3][3] = 1.0f;
    return out;
}

extern "C" XGMATRIX *WINAPI XGMatrixMultiply(XGMATRIX *out, CONST XGMATRIX *a, CONST XGMATRIX *b)
{
    float r[4][4];   // out may alias a or b
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i][j] = a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j] +
                      a->m[i][3] * b->m[3][j];
    memcpy(out->m, r, sizeof(r));
    return out;
}

extern "C" XGMATRIX *WINAPI XGMatrixTranspose(XGMATRIX *out, CONST XGMATRIX *in)
{
    float r[4][4];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i][j] = in->m[j][i];
    memcpy(out->m, r, sizeof(r));
    return out;
}

extern "C" XGMATRIX *WINAPI XGMatrixPerspectiveFovLH(XGMATRIX *out, FLOAT fovy, FLOAT aspect, FLOAT zn, FLOAT zf)
{
    float ys = 1.0f / tanf(fovy * 0.5f), xs = ys / aspect;
    memset(out->m, 0, sizeof(out->m));
    out->m[0][0] = xs;
    out->m[1][1] = ys;
    out->m[2][2] = zf / (zf - zn);
    out->m[2][3] = 1.0f;
    out->m[3][2] = -zn * zf / (zf - zn);
    return out;
}

extern "C" XGMATRIX *WINAPI XGMatrixRotationAxis(XGMATRIX *out, CONST XGVECTOR3 *v, FLOAT angle)
{
    float len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    float x = v->x / len, y = v->y / len, z = v->z / len;
    float c = cosf(angle), s = sinf(angle), t = 1.0f - c;
    XGMatrixIdentity(out);
    out->m[0][0] = t * x * x + c;
    out->m[0][1] = t * x * y + s * z;
    out->m[0][2] = t * x * z - s * y;
    out->m[1][0] = t * x * y - s * z;
    out->m[1][1] = t * y * y + c;
    out->m[1][2] = t * y * z + s * x;
    out->m[2][0] = t * x * z + s * y;
    out->m[2][1] = t * y * z - s * x;
    out->m[2][2] = t * z * z + c;
    return out;
}

extern "C" XGMATRIX *WINAPI XGMatrixReflect(XGMATRIX *out, CONST XGPLANE *plane)
{
    float len = sqrtf(plane->a * plane->a + plane->b * plane->b + plane->c * plane->c);
    float n[4] = {plane->a / len, plane->b / len, plane->c / len, plane->d / len};
    XGMatrixIdentity(out);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            out->m[i][j] -= 2.0f * n[i] * n[j];
    return out;
}
