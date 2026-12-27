# Matching notes: include/eaonline/protossl.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: ProtoSSL, the SSL-like secure socket layer of the DirtySock family (ea7b).
.text 0x222EB0-0x224CA0 (config/tu_split_eaonline.csv). Non-/GL C (tools/srcsets.py).
All of it is written and matches in the harness: random byte source, hash wrappers, record build / read, the socket
object, SslUpdate (ea19e), and the server certificate 0x2233D0 / 0x223440 / 0x223500 (l4t).

server certificate, filled by 0x223500 from the SERVER-HELLO certificate (ea19e; l4t: the fields in front of the key)

`int  SslOidFind(const unsigned char *pData, int iLen);`
0x2234B0 (ea14a: id of the OID table entry the data starts with)

`int  SslConnect(SslT *pSsl, int iSecure, const char *pHost, unsigned int iAddr, int iPort);`
0x224240 (ea14a)

`int  SslDisconnect(SslT *pSsl);`
0x2243E0 (ea14a)

`void SslUpdate(SslT *pSsl);`
0x224400 (ea19e: connect / handshake / record pump)

`int  SslCertVerify(SslT *pSsl, SslCertT *pCert, const unsigned char *pData, int iLen);`
0x223500 (l4t; < 0 = rejected)

`int  SslSend(SslT *pSsl, const char *pData, int iLen);`
0x224AC0 (ea14a)

`int  SslRecv(SslT *pSsl, char *pBuf, int iLen);`
0x224B40 (ea14a)

`int  SslControl(SslT *pSsl, int iSelect, void *pBuf, int iLen);`
0x224C50 (ea14a; buffer before length: ea23e)
