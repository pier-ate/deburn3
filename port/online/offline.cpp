// PC port: the online layers offline (docs/research/pc-port.md "Workstreams" 6): the Xbox voice wrapper, XONLINE /
// XNET and the EA online SDK (Lobby / Buddy / Rank / Tag / XlUser) as stubs that report "not signed in, no
// network". Each stub names the XBE function it stands for.

// The voice wrapper's configuration (three words the game passes at start-up: a codec word, 0x12, 0x1A); the
// voice library itself is not ported.
extern int s_xvoiceCfgA;   // PORT 0x0041D298
extern int s_xvoiceCfgB;   // PORT 0x0041D28C
extern int s_xvoiceCfgC;   // PORT 0x0041D290

// PORT 0x002423E0 XVoiceFunc_2423E0
extern "C" void XVoiceFunc_2423E0(int a, int b, int c)
{
    s_xvoiceCfgA = a;
    s_xvoiceCfgB = b;
    s_xvoiceCfgC = c;
}
