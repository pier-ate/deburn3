"""Single-TU probes of the LTCG dynamic-const order. order(names, ...) -> names in .bss order."""
import os, sys
import ltcg_dyn as L
from predict import bucket, key16

def order(names, tag, kind="const", locals_=(), barrier=True, extra=""):
    d = os.path.join(L.OUT, tag); os.makedirs(d, exist_ok=True)
    hdr = []
    prev = "640.0f"
    for n in names:
        if kind == "const":
            hdr.append(f"const float {n} = {prev} * 0.5f + 1.0f;")
        elif kind == "static":
            hdr.append(f"static float {n} = {prev} * 0.5f + 1.0f;")
        elif kind == "global":
            hdr.append(f"float {n} = {prev} * 0.5f + 1.0f;")
        elif kind == "zero":
            hdr.append(f"float {n};")
        prev = n
    s = ['extern "C" int opaque_(void);']
    if barrier:
        s.append("int barrier_m = opaque_();")
    s += hdr
    s += [f"float {n} = barrier_m * 2.0f;" for n in locals_]
    s.append(extra)
    allp = list(names) + list(locals_)
    s += [f'extern "C" __declspec(dllexport) const float *p_m_{n}() {{ return &{n}; }}' for n in allp]
    got = L.build([("m", "\n".join(s) + "\n")], L.SUPPORT, tag)
    return [n for _, n in sorted((got["m_" + n], n) for n in allp)], {n: got["m_" + n] for n in allp}
