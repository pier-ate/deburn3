// deburn3 lobby server: Aries packet framing (on2, 2026-11-29).
//
// From the decompiled transport (src/eaonline/protoaries.cpp, include/eaonline/protoaries.h): a 12-byte big-endian
// header {kind, type, size} then the payload; size counts the header. Text payloads are sent with their NUL. The
// client drops a connection whose packet size is < 12 or > 0x8000. Without a '@tic' ticket (our server never sends
// one) the EaSec layer is off: no cipher, no trailing MD5, so the stream is plain TCP.
#ifndef LOBBYSERVER_ARIES_H
#define LOBBYSERVER_ARIES_H

#include <cstdint>
#include <string>

namespace aries {

constexpr uint32_t fourcc(const char (&s)[5])
{
    return ((uint32_t)(unsigned char)s[0] << 24) | ((uint32_t)(unsigned char)s[1] << 16) |
           ((uint32_t)(unsigned char)s[2] << 8) | (uint32_t)(unsigned char)s[3];
}

inline std::string fourcc_text(uint32_t v)
{
    std::string s;
    for (int sh = 24; sh >= 0; sh -= 8) {
        unsigned char c = (unsigned char)(v >> sh);
        if (c >= 0x20 && c < 0x7F) s.push_back((char)c);
        else {
            static const char hex[] = "0123456789abcdef";
            s += "\\x";
            s.push_back(hex[c >> 4]);
            s.push_back(hex[c & 15]);
        }
    }
    return s;
}

constexpr int kHeader = 12;
constexpr int kMaxPacket = 0x8000;      // the client's limit (ProtoAriesUpdate)

struct Packet
{
    uint32_t kind = 0;
    uint32_t type = 0;
    std::string payload;                // without the trailing NUL(s)
};

inline void put32(std::string &out, uint32_t v)
{
    out.push_back((char)(v >> 24));
    out.push_back((char)(v >> 16));
    out.push_back((char)(v >> 8));
    out.push_back((char)v);
}

inline uint32_t get32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

// One packet as ProtoAriesSend writes it (text + NUL).
inline std::string encode(uint32_t kind, uint32_t type, const std::string &text)
{
    std::string out;
    uint32_t size = (uint32_t)(kHeader + text.size() + 1);
    put32(out, kind);
    put32(out, type);
    put32(out, size);
    out += text;
    out.push_back('\0');
    return out;
}

// Takes one packet off the front of buf. 1 = got one, 0 = need more bytes, -1 = bad size (drop the connection).
inline int decode(std::string &buf, Packet &pkt)
{
    if (buf.size() < (size_t)kHeader) return 0;
    const unsigned char *p = (const unsigned char *)buf.data();
    uint32_t size = get32(p + 8);
    if (size < (uint32_t)kHeader || size > (uint32_t)kMaxPacket) return -1;
    if (buf.size() < size) return 0;
    pkt.kind = get32(p);
    pkt.type = get32(p + 4);
    pkt.payload.assign(buf.data() + kHeader, size - kHeader);
    size_t nul = pkt.payload.find('\0');
    if (nul != std::string::npos) pkt.payload.resize(nul);
    buf.erase(0, size);
    return 1;
}

} // namespace aries

#endif
