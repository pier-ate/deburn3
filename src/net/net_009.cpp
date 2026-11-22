// Dotted-quad IP address helpers and 16-bit sequence arithmetic for the online session.
#include <stdio.h>

// Network player record (0x4DB0 bytes, eight of them inside the session at +0x9A60). Only the
// address fields are used here.
struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];      // +0x14 "a.b.c.d"
    unsigned addr;              // +0x24 host order

    void SetAddress(unsigned int ip);
};

// FUNCTION: 0x000FBDD0
unsigned int IpFromString(const char *text)
{
    int a, b, c, d;
    sscanf(text, "%d.%d.%d.%d", &a, &b, &c, &d);
    return ((a * 256 + b) * 256 + c) * 256 + d;
}

// FUNCTION: 0x000FBE20 (NONMATCHING: the original computes all four bytes into registers before
// the first push - ESI used, `shr ecx,24` followed by a redundant `and ecx,0xff`; ours computes
// them push by push and drops the `and`; tried: locals, unsigned char, unions, HIBYTE/LOWORD
// macros, unrolled loop, inline IpByte(ip,n) helper 35, signed shifts 33, mask-then-shift,
// byte struct overlay 32; suspect: a byte-struct/in_addr value copy whose fields are all read
// before the call; w54c: the game's operands look like `(ip>>24)&0xFF` (shr + a REDUNDANT and), `(ip>>16)`
// as shr + movzx dl, `(ip>>8)` as movzx esi,ah, `ip & 0xFF` as and eax,0xFF, all from register copies of
// the one stack load. hi/lo ushort split with CONV_STACK(ip) 40 (and without CONV_STACK ip moves to EAX,
// 39: the stack convention needs an address-taken ip, which the q overlay gives), plain shifts + CONV_STACK
// 35 (gets the movzx ah / movzx cl forms but no redundant and); best score 32)
// f38y (32, unchanged; 7 more forms, same results for SetAddress 0xFBE80 below): the game loads ip ONCE and
// copies the register twice (`mov edx,eax; mov ecx,eax`), so ip is on the stack by convention but is not re-read
// like an address-taken parameter (every CONV_STACK / reference / pointer-view form here reloads it per octet).
// `(unsigned char)(ip >> N)` casts 34 / 55; WinDef HIBYTE(HIWORD(ip)).. macros (the stack convention needs
// CONV_STACK with them); a by-value `union UIpAddr { unsigned value; struct {d,c,b,a} octet; UIpAddr(unsigned); }`
// parameter gives the game's stack convention with no pin (IpToString SAME; SetAddress stack + ret 4, this in ECX
// where the game has EDX) but the octet reads build shr / movzx pairs (45); inline accessors on it 48; an
// `IpSplit(const int &ip, int &a, ..)` inline with signed shifts is the closest shape (and / movzx ah / shr+movzx
// / shr, 33 and 42) but still drops the redundant `and` and pushes as it computes; a `const unsigned short *`
// view of &ip (38 for SetAddress). Not tried: the octets as arguments of an inline that calls _snprintf.
void IpToString(char *text, unsigned int ip)
{
    struct { unsigned char d, c, b, a; } q;
    *(unsigned int *)&q = ip;
    _snprintf(text, 16, "%d.%d.%d.%d", q.a, q.b, q.c, q.d);
}

// Distance from b forward to a on a 16-bit clock that wraps. Values inside `window` of the wrap
// point are treated as having wrapped.
// FUNCTION: 0x000FBE60
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window)
{
    if (a < window && b > (unsigned short)(0xFFFF - window))
        return a - b + 0xFFFF;
    return a - b;
}

// FUNCTION: 0x000FBE80  (NONMATCHING: original keeps ip on the stack with this=EDX, loads byte 2 from [esp+a], and does shr 24 + redundant and; tried: byte pointer to &ip (45), pointer for b[2] only (46), (int) shift (46), unsigned short hi split (44, ip goes to a register, ret without 4), bitfield octets 46 (esc265); unsigned short lo for the low two bytes (esc265, from ddc, whose `addr = lo` store is not the game's) 42; suspect: ip address-taken partially plus shr/and quirk; esc331: the plain `addr != ip` / `(ip >> n) & 0xFF` form 46 and moves this to ECX (the lo split is what keeps this=EDX), `ip / 0x1000000 % 0x100` division form 46 (same code: the redundant `and` is not a late-lowered modulo); same open puzzle as IpToString 0xFBE20; best score 42)
void CNetPlayerAddr::SetAddress(unsigned int ip)
{
    if (ip != addr) {
        unsigned short lo = (unsigned short)ip;
        addr = ip;
        _snprintf(addrText, 16, "%d.%d.%d.%d", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (lo >> 8) & 0xFF, lo & 0xFF);
    }
}
