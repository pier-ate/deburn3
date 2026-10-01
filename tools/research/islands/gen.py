from common import *
import pickle, csv, collections
best, cov = pickle.load(open('best.pkl', 'rb'))
OI = pickle.load(open('objinfo.pkl', 'rb'))
SEC = {}
for (lib, m), ss in OI.items():
    for s in ss:
        SEC.setdefault((lib, m, s['sym']), s)


def short(m):
    return m.replace(chr(92), '/').split('/')[-1]


TOP = [
    (0x011000, 0x1CF05E, 'game', '', '', 'high',
     'LTCG: 16-byte aligned functions with int3 padding; 4,193 Ghidra functions (4,166 aligned); register calling conventions. Every packed Ghidra function here is a fragment of an aligned parent (jump target or fall-through split); see text-regions.md'),
    ('LIB', 0x1CF05E, 0x1CF537, 'xgraphicsltcg.lib (XGRAPHCL)'),
    ('LIB', 0x1CF537, 0x1D6AE1, 'xapilib.lib'),
    ('LIB', 0x1D6AE1, 0x1D7012, 'dsound.lib'),
    (0x1D7012, 0x1D7036, 'lib', 'xboxkrnl.lib', 'import thunks', 'high',
     '6 linker import stubs "jmp dword ptr [thunk]" into the kernel thunk table at 0x36B7C0: XcSHAUpdate, XcSHAInit, XcSHAFinal, ExQueryNonVolatileSetting, XcHMAC, DbgPrint'),
    (0x1D7036, 0x1D7040, 'rw', '', 'padding', 'high', 'int3 padding before the first RenderWare function'),
    (0x1D7040, 0x20F9AE, 'rw', 'RenderWare 3.6 (RW36Active)', '', 'high',
     'LTCG: 1,152 aligned functions and no packed ones; @(#)$Id //RenderWare/RW36Active/rwsdk strings. Sub-block ~0x209FF0-0x20D0AB calls the DSOUND section (91 sites) and loads d:/data/dsstdfx.bin: an audio layer of unknown origin, also /GL'),
    ('LIB', 0x20F9AE, 0x210710, 'xonlines.lib'),
    (0x210710, 0x2276E9, 'lib', 'EA online SDK (DirtySock family); /GL, not an XDK lib', '', 'medium',
     'LTCG: 433 aligned int3-padded functions and 0 libmatch hits; 681 calls from game; calls XONLINE/XNET sections and CRT; strings "BuddyApi: Doing %s Action", EA CA certificates ("Electronic Arts, Inc.", "Redwood City", "OTG3 Certificate Authority"), lobby tags (GAMERTAG, PERS, SESS, ROOM), "EA::CrossGame". Extract it like RenderWare; do not link it from the XDK'),
    ('LIB', 0x2276E9, 0x241FE0, 'xvoice.lib'),
    (0x241FE0, 0x243215, 'unknown', 'LTCG XHV voice wrapper (game or EA voice module)', '', 'medium',
     'LTCG: 40 aligned int3-padded functions and no hits; called from game (33 sites); calls XHVEngineCreate, RegisterLocalTalker etc. in xvoice; vtable 0x373FF8 implements the 6-slot ITitleXHVEngine callback interface. Its .data (0x3C60C0, 0x41D28C) sits between the xvoice and CRT data. 0x243210 is a 5-byte "jmp GetTickCount" called by the EA block'),
    ('LIB', 0x243215, 0x24D2D7, 'libcmt.lib'),
    ('LIB', 0x24D2D7, 0x24D564, 'xapilib.lib'),
    (0x24D564, 0x24D594, 'lib', 'xboxkrnl.lib', 'import thunks', 'high',
     '8 linker import stubs: XcBlockCryptCBC, XcKeyTable, XcDESKeyParity, XcRC4Crypt, XcRC4Key, XcModExp, XcVerifyPKCS1Signature, RtlUnwind (thunk slots 0x36B988-0x36B9E0)'),
    (0x24D594, 0x24D5A0, 'rw', '', 'padding', 'high', 'int3 padding'),
    (0x24D5A0, 0x24DAD2, 'rw', 'RenderWare 3.6 (placed after the CRT)', '', 'medium',
     'LTCG: 10 aligned int3-padded functions and 0 hits; called only from RenderWare (11 sites, e.g. 0x1ED1E9, 0x20E0E5); 0x24D5A0 walks a plugin registry (id at +8, next at +0x30, sets 3 callbacks at +0xC..+0x14) like _rwPluginRegistryAddPluginStream; shares .data 0x3C0848 with RenderWare'),
    ('LIB', 0x24DAD2, 0x257470, 'xvoice.lib'),
    ('LIB', 0x257470, 0x25757B, 'libcmt.lib'),
    (0x25757B, 0x257580, 'init', '', 'padding', 'high', 'int3 padding'),
    (0x257580, 0x2CC1FD, 'init', '', '', 'high',
     '.CRT$XCU dynamic initialisers (13,959 entries at 0x3B2390-0x3BFDAC), each 16-byte aligned; compiler-generated'),
    (0x2CC1FD, 0x2CC200, 'init', '', 'padding', 'high', 'zero fill to the end of .text'),
]

F = [f for f in load_funcs() if not (f['name'].startswith('__break') or 'caseD' in f['name'])]


def funcs_in(a, b):
    return [f for f in F if a <= f['va'] < b]


ALLOW = None
def key_at(v):
    h = cov.get(v)
    if not h:
        return None
    if ALLOW and h['lib'] not in ALLOW and h['size'] < 16:
        return None  # tiny generic body from an unrelated library: coincidental
    return (h['lib'], h['member'])


def libsegments(a, b):
    raw = []
    for v in range(a, b):
        k = key_at(v)
        if raw and raw[-1][2] == k:
            raw[-1][1] = v + 1
        else:
            raw.append([v, v + 1, k])
    # unmatched run between two runs of the same object -> same object (inferred)
    i = 1
    while i < len(raw) - 1:
        if raw[i][2] is None and raw[i - 1][2] == raw[i + 1][2]:
            raw[i - 1][1] = raw[i + 1][1]
            del raw[i:i + 2]
        else:
            i += 1
    # unmatched runs that are only int3 -> attach to previous
    out = []
    for s in raw:
        if s[2] is None and out and all(byte(v) == 0xCC for v in range(s[0], s[1])):
            out[-1][1] = s[1]
            continue
        if out and out[-1][2] == s[2]:
            out[-1][1] = s[1]
            continue
        out.append(s)
    return out


rows = []
for t in TOP:
    if t[0] != 'LIB':
        rows.append(t)
        continue
    _, a, b, libname = t
    ALLOW = {'xgraphicsltcg.lib (XGRAPHCL)': {'xgraphics.lib'}, 'xapilib.lib': {'xapilib.lib', 'dsound.lib'},
             'dsound.lib': {'dsound.lib'}, 'xonlines.lib': {'xonlines.lib'}, 'xvoice.lib': {'xvoice.lib'},
             'libcmt.lib': {'libcmt.lib', 'libc.lib', 'libcpmt.lib', 'libcp.lib'}}[libname]
    for st, en, key in libsegments(a, b):
        nb = sum(1 for v in range(st, en) if byte(v) != 0xCC)
        if key:
            lib, m = key
            mb = sum(1 for v in range(st, en) if key_at(v) == key)
            syms = []
            for v in range(st, en):
                h = cov.get(v)
                if h and (not syms or syms[-1] != h['sym']):
                    syms.append(h['sym'])
            sec = SEC.get((lib, m, cov[st]['sym'] if st in cov else syms[0]))
            kind = 'lib'
            if sec and not sec['comdat'] and lib in ('libcmt.lib', 'xapilib.lib', 'libc.lib'):
                kind = 'asm'
            libout = lib
            if 'xgraphics' in lib:
                libout = 'xgraphicsltcg.lib (XGRAPHCL)'
            pct = min(100.0, 100 * mb / max(nb, 1))
            conf = 'high' if pct >= 90 else 'medium'
            ev = f'libmatch {pct:.0f}% of {nb} bytes; ' + ', '.join(syms[:4]) + (' ...' if len(syms) > 4 else '')
            if 'IPPnightly' in m:
                ev = 'Intel IPP 2001-08-07 nightly object (Intel compiler) inside xvoice.lib; ' + ev
            if kind == 'asm':
                ev = 'non-COMDAT .text (MASM source); ' + ev
            if 'xgraphics' in lib:
                ev = 'LTCG but size-optimised (packed); exported functions byte-equal to xgraphics.lib, helpers use register args; ' + ev
            rows.append((st, en, kind, libout, short(m), conf, ev))
        else:
            fs = funcs_in(st, en)
            names = ', '.join(f['name'] for f in fs[:3])
            if fs and all(rd(f['va'], 2) == b'\xff\x25' for f in fs):
                rows.append((st, en, 'lib', 'xboxkrnl.lib', 'import thunk', 'high', f'jmp [kernel thunk] stub(s): {names}'))
                continue
            rows.append((st, en, 'lib', libname, '?', 'medium',
                         f'{nb} unmatched bytes ({names}); position implies {libname}; below the libmatch size threshold, a tail-jump stub, or a body changed by a QFE'))

OVR = {
    0x1CF05E: ('xgmath.obj', 'medium', 'xgmath helper (vector-by-scalar divide, this in ECX, result in EAX): LTCG-generated register convention, so no byte match with xgraphics.lib; closest XGVECTOR3 operator/ (0.83 similarity)'),
    0x1CF251: ('xgmath.obj', 'medium', 'xgmath bodies regenerated by LTCG with register arguments (0x1CF251 ~ XGMatrixRotationAxis 0.92, 0x1CF351 ~ XGMatrixPerspectiveFovLH 0.79, 0x1CF3E4/0x1CF49C plane/reflect helpers); called from game 0x3C57F, 0x40BB1, 0x4054D'),
    0x1CFF7A: ('physical.obj / xgetavpack', 'medium', 'jmp [kernel thunk] for XPhysicalFree (6 B) + 8-byte XGetAVPack (mov eax,[thunk]; mov eax,[eax]; ret): below libmatch anchor size'),
    0x1D68B7: ('bitmapa.obj', 'high', 'int3 pad + 4-byte bsf eax,ecx; ret = @RtlFindFirstSetRightMember@4 (xapilib bitmapa.obj, MASM, align-16 section); below libmatch minimum size'),
    0x24FA0E: ('localtalker.obj', 'medium', 'CLocalTalker::InitializeInactiveMode changed by xvoice QFE4: allocates 0x94 bytes instead of 0x58 (5849 QFE1 lib) and calls a changed constructor at 0x24F678'),
    0x244DA4: ('fpinit.obj', 'medium', '__cfltcvt_init: every instruction is a relocated store, no fixed anchor for libmatch'),
    0x244E65: ('87ctrig.obj/87ctriga.obj', 'medium', 'mov edx,table; jmp dispatcher stubs of the x87 intrinsic entry points (fully relocated, no anchor)'),
    0x246DA9: ('crt0dat.obj', 'medium', '__lockexit/__unlockexit: push 8; call _lock; pop ecx; ret (fully relocated)'),
    0x24D2A2: ('unhandld.obj', 'medium', '__CxxSetUnhandledExceptionFilter/__CxxRestoreUnhandledExceptionFilter (18 + 12 B, mostly relocations)'),
}
rows = [((r[0], r[1], 'asm' if r[0] == 0x1D68B7 else r[2], r[3]) + OVR[r[0]]) if r[0] in OVR else r for r in rows]
rows.sort(key=lambda r: r[0])
for i in range(1, len(rows)):
    if rows[i][0] != rows[i - 1][1]:
        print('GAP/OVERLAP', hex(rows[i - 1][0]), hex(rows[i - 1][1]), hex(rows[i][0]))
with open(ROOT + '/build/map/text_regions.csv', 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['start_va', 'end_va', 'kind', 'library', 'object', 'confidence', 'evidence'])
    for r in rows:
        w.writerow([f'0x{r[0]:06X}', f'0x{r[1]:06X}'] + list(r[2:]))
print(len(rows), collections.Counter(r[2] for r in rows))
