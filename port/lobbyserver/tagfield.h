// deburn3 lobby server: the Aries tagged-text record codec (on2, 2026-11-29).
//
// Written from the decompiled client (src/eaonline/tagfield.cpp), so the server reads a record exactly as the
// game's TagFieldFind / TagFieldGetString / GetNumber / GetFlags / GetAddress do, and writes values the way
// TagFieldSetString / SetNumber / StartSlide / SetAddress do. Port code, portable C++17, no dependencies.
//
// A record is text: fields "NAME=value" (or "NAME:value") separated by any character <= ' ' (the client writes '\n',
// the game's 'sele' request uses spaces). Names compare case-insensitively. A value with a space is quoted ("..."),
// and the characters < 0x20, 0x7F, = " : % ^ are written as %xx. A value starting with '^' is 7-bit packed binary,
// '$' starts hex (SetHex / SetCrypt). Flags are letters, bit n = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123"[n].
#ifndef LOBBYSERVER_TAGFIELD_H
#define LOBBYSERVER_TAGFIELD_H

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace tagfield {

inline unsigned char upper(unsigned char c) { return (c >= 'a' && c <= 'z') ? (unsigned char)(c - 32) : c; }

inline int hexval(unsigned char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

// TagFieldFind: the value of field pName in pRecord (after one optional space), or nullptr.
inline const char *find(const char *pRecord, const char *pName)
{
    if (!pRecord || !*pRecord || !pName || !*pName) return nullptr;
    const char *pLast = pName + std::strlen(pName) - 1;
    for (const char *pData = pRecord; *pData; ++pData) {
        if (*pData != '=' && *pData != ':') continue;
        if ((unsigned char)pData[1] < ' ' && (pData == pRecord || (unsigned char)pData[-1] <= ' ')) break;
        const char *pTag = pLast;
        const char *pRec = pData - 1;
        for (; pRec >= pRecord && pTag >= pName; --pTag, --pRec) {
            if (upper((unsigned char)*pRec) != upper((unsigned char)*pTag)) break;
            if (pTag == pName && (pRec == pRecord || (unsigned char)pRec[-1] <= ' '))
                return (pData[1] == ' ') ? pData + 2 : pData + 1;
        }
    }
    return nullptr;
}

// TagFieldGetString on a value pointer: quotes, %xx and '^' (7-bit packed) decoded.
inline std::string decode(const char *p)
{
    std::string out;
    if (!p) return out;
    if (*p == '^') {
        unsigned acc = 0;
        int bits = 0;
        for (const unsigned char *q = (const unsigned char *)p + 1; *q >= 0x80; ++q) {
            acc |= (unsigned)(*q & 0x7F) << bits;
            bits += 7;
            if (bits >= 8) {
                out.push_back((char)(acc & 0xFF));
                acc >>= 8;
                bits -= 8;
            }
        }
        return out;
    }
    char quote = 0;
    if (*p == '"') quote = *p++;
    while (*p) {
        char c = *p;
        if (c == quote || (unsigned char)c < 0x20) break;
        if (c == '%') {
            char c1 = p[1];
            if (c1 == c) { out.push_back(c); p += 2; continue; }
            if ((unsigned char)c1 >= 0x20 && (unsigned char)p[2] >= 0x20) {
                out.push_back((char)((hexval((unsigned char)c1) << 4) | hexval((unsigned char)p[2])));
                p += 3;
                continue;
            }
        }
        out.push_back(c);
        ++p;
    }
    return out;
}

inline bool has(const char *rec, const char *name) { return find(rec, name) != nullptr; }

inline std::string get_string(const char *rec, const char *name, const std::string &def = std::string())
{
    const char *p = find(rec, name);
    return p ? decode(p) : def;
}

// TagFieldGetNumber: optional sign, decimal digits.
inline int get_number(const char *rec, const char *name, int def)
{
    const char *p = find(rec, name);
    if (!p) return def;
    int sign = 1;
    if (*p == '+') ++p;
    else if (*p == '-') { ++p; sign = -1; }
    int v = 0;
    for (; *p >= '0' && *p <= '9'; ++p) v = v * 10 + (*p - '0');
    return v * sign;
}

inline int flag_bit(unsigned char c)
{
    c = upper(c);
    if (c >= '@' && c <= 'Z') return c - '@';
    if (c >= '0' && c <= '3') return 27 + (c - '0');
    return -1;
}

// TagFieldGetFlags: letters until a non-flag character.
inline unsigned get_flags(const char *rec, const char *name, unsigned def)
{
    const char *p = find(rec, name);
    if (!p) return def;
    unsigned f = 0;
    for (int b; (b = flag_bit((unsigned char)*p)) >= 0; ++p) f |= 1u << b;
    return f;
}

// TagFieldGetAddress: dotted decimal, most significant byte first (host order result).
inline uint32_t get_address(const char *rec, const char *name, uint32_t def)
{
    const char *p = find(rec, name);
    if (!p) return def;
    uint32_t a = 0;
    for (;; ++p) {
        if (*p >= '0' && *p <= '9') a = (a & 0xFFFFFF00u) | ((a & 0xFF) * 10 + (uint32_t)(*p - '0'));
        else if (*p == '.') a <<= 8;
        else break;
    }
    return a;
}

// TagFieldSetString's value encoding.
inline std::string encode(const std::string &v)
{
    static const char hex[] = "0123456789abcdef";
    bool space = v.find(' ') != std::string::npos;
    std::string out;
    if (space) out.push_back('"');
    for (unsigned char c : v) {
        if (c < 0x20 || c == 0x7F || c == '=' || c == '"' || c == ':' || c == '%' || c == '^') {
            out.push_back('%');
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 15]);
        } else {
            out.push_back((char)c);
        }
    }
    if (space) out.push_back('"');
    return out;
}

inline std::string flags_text(unsigned f)
{
    static const char letters[] = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123";
    std::string out;
    for (int i = 0; f && letters[i]; ++i, f >>= 1)
        if (f & 1) out.push_back(letters[i]);
    return out;
}

inline std::string addr_text(uint32_t a)
{
    return std::to_string((a >> 24) & 255) + "." + std::to_string((a >> 16) & 255) + "." +
           std::to_string((a >> 8) & 255) + "." + std::to_string(a & 255);
}

inline std::string hex_text(const void *data, size_t n)
{
    static const char hex[] = "0123456789abcdef";
    std::string out = "$";
    const unsigned char *p = (const unsigned char *)data;
    for (size_t i = 0; i < n; ++i) {
        out.push_back(hex[p[i] >> 4]);
        out.push_back(hex[p[i] & 15]);
    }
    return out;
}

// A record under construction: fields in insertion order, a name set twice keeps its first position (as
// TagFieldSetRaw replaces in place). text() joins them with '\n', the client's delimiter.
class Record
{
public:
    Record &raw(const std::string &name, const std::string &value)
    {
        for (auto &f : m_fields)
            if (same(f.first, name)) { f.second = value; return *this; }
        m_fields.emplace_back(name, value);
        return *this;
    }
    Record &str(const std::string &name, const std::string &value) { return raw(name, encode(value)); }
    Record &num(const std::string &name, long long value) { return raw(name, std::to_string(value)); }
    Record &flags(const std::string &name, unsigned value) { return raw(name, flags_text(value)); }
    Record &addr(const std::string &name, uint32_t value) { return raw(name, addr_text(value)); }
    bool empty() const { return m_fields.empty(); }
    std::string text() const
    {
        std::string out;
        for (const auto &f : m_fields) {
            if (!out.empty()) out.push_back('\n');
            out += f.first;
            out.push_back('=');
            out += f.second;
        }
        return out;
    }

private:
    static bool same(const std::string &a, const std::string &b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i)
            if (upper((unsigned char)a[i]) != upper((unsigned char)b[i])) return false;
        return true;
    }
    std::vector<std::pair<std::string, std::string>> m_fields;
};

} // namespace tagfield

#endif
