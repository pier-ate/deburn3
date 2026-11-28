// Unit tests of the lobby server's record codec and packet framing (on2). Built and run by
// python port/lobbyserver/build.py --test. Expected values follow the decompiled client (src/eaonline/tagfield.cpp,
// protoaries.cpp): what TagFieldSet* writes and what TagFieldFind / TagFieldGet* read.
#include <cstdio>
#include <string>

#include "aries.h"
#include "tagfield.h"

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(cond)) {                                                                 \
            ++g_failed;                                                                \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                \
        }                                                                              \
    } while (0)

static void test_find()
{
    using namespace tagfield;
    const char *rec = "VERS=FLM/A1\nSKU=FLAME\nlang=en\nNAME= spaced";
    CHECK(get_string(rec, "VERS") == "FLM/A1");
    CHECK(get_string(rec, "sku") == "FLAME");          // names fold case
    CHECK(get_string(rec, "LANG") == "en");
    CHECK(get_string(rec, "NAME") == "spaced");        // one space after '=' is skipped
    CHECK(!has(rec, "ERS"));                           // the name must start the field
    CHECK(!has(rec, "MISSING"));
    CHECK(get_string(rec, "MISSING", "def") == "def");
    // the game's own space-separated 'sele' record (LobbySessionCallback)
    const char *sele = "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0";
    CHECK(get_number(sele, "ROOMS", -1) == 1);
    CHECK(get_number(sele, "RANKS", -1) == 0);
    CHECK(get_number(sele, "MYGAME", -1) == 1);
    CHECK(get_string(sele, "STATS") == "1 RANKS=0");   // an unquoted value runs to the end of the line
    CHECK(get_number("A=-12", "A", 0) == -12);
    CHECK(get_number("A=+7x", "A", 0) == 7);
    CHECK(get_number("", "A", 5) == 5);
    CHECK(get_string("K:v", "K") == "v");              // ':' separates too
}

static void test_values()
{
    using namespace tagfield;
    CHECK(encode("plain") == "plain");
    CHECK(encode("two words") == "\"two words\"");
    CHECK(encode("a=b:c%d\"e^f\n") == "a%3db%3ac%25d%22e%5ef%0a");
    std::string rec = Record().str("T", "hello there = 100%").str("N", "x").text();
    CHECK(rec == "T=\"hello there %3d 100%25\"\nN=x");
    CHECK(get_string(rec.c_str(), "T") == "hello there = 100%");
    CHECK(get_string(rec.c_str(), "N") == "x");
    CHECK(decode("%%x") == "%x");                       // "%%" is a literal percent
    // '^' 7-bit packed bytes (TagFieldDecode7): 'A' = 0x41 = 1000001b -> 0xC1 0x80
    static const unsigned char packed[] = {'^', 0xC1, 0x80, 0};
    CHECK(decode((const char *)packed) == "A");
}

static void test_flags_addr()
{
    using namespace tagfield;
    CHECK(flags_text(0) == "");
    CHECK(flags_text(1) == "@");
    CHECK(flags_text(0x8) == "C");
    CHECK(flags_text(0x200000) == "U");
    CHECK(flags_text(0x40000088) == "CG3");            // CLobbyClient::SendChat in a game
    CHECK(get_flags("F=CG3", "F", 0) == 0x40000088u);
    CHECK(get_flags("F=cg3", "F", 0) == 0x40000088u);  // lower case reads as upper
    CHECK(flags_text(0x8004080) == "GN0");             // SendBytesChat
    CHECK(get_flags("X=1", "F", 77) == 77u);
    CHECK(get_flags(("F=" + flags_text(0x8004080)).c_str(), "F", 0) == 0x8004080u);
    CHECK(addr_text(0x7F000001) == "127.0.0.1");
    CHECK(get_address("A=192.168.1.20", "A", 0) == 0xC0A80114u);
    CHECK(get_address("A=10.0.0.1\nB=2", "A", 0) == 0x0A000001u);
    CHECK(Record().addr("A", 0xC0A80114).text() == "A=192.168.1.20");
    CHECK(hex_text("Public Key", 10) == "$5075626c6963204b6579");   // the client's 'skey' SKEY
}

static void test_record()
{
    using namespace tagfield;
    Record r;
    r.num("A", 1).str("B", "x").num("a", 2);           // same name (any case) replaces in place
    CHECK(r.text() == "A=2\nB=x");
    CHECK(Record().raw("XBOX_REMAP", "").str("S", "v").text() == "XBOX_REMAP=\nS=v");
    // an empty value is found, and reads as empty (LobbyRemapInit then installs no remap list)
    CHECK(has("XBOX_REMAP=\nS=v", "XBOX_REMAP"));
    CHECK(get_string("XBOX_REMAP=\nS=v", "XBOX_REMAP", "default").empty());
}

static void test_framing()
{
    using aries::fourcc;
    CHECK(fourcc("auth") == 0x61757468u);
    CHECK(fourcc("new0") + 7 == fourcc("new7"));
    std::string wire = aries::encode(fourcc("@dir"), 0, "ADDR=1.2.3.4");
    CHECK(wire.size() == 12 + 12 + 1);
    CHECK((unsigned char)wire[11] == 25);
    CHECK(wire.compare(0, 4, "@dir") == 0);
    std::string buf = wire.substr(0, 5);
    aries::Packet p;
    CHECK(aries::decode(buf, p) == 0);                  // a partial header waits
    buf = wire + aries::encode(fourcc("skey"), fourcc("auth"), "");
    CHECK(aries::decode(buf, p) == 1);
    CHECK(p.kind == fourcc("@dir") && p.type == 0 && p.payload == "ADDR=1.2.3.4");
    CHECK(aries::decode(buf, p) == 1);
    CHECK(p.kind == fourcc("skey") && p.type == fourcc("auth") && p.payload.empty());
    CHECK(buf.empty());
    std::string bad = std::string("abcdefgh") + std::string("\0\0\0\x05", 4);
    CHECK(aries::decode(bad, p) == -1);                 // size < 12
    std::string big = std::string("abcdefgh") + std::string("\0\x01\0\0", 4);
    CHECK(aries::decode(big, p) == -1);                 // size > 0x8000
    CHECK(aries::fourcc_text(0xFFFFFFFFu) == "\\xff\\xff\\xff\\xff");
}

int main()
{
    test_find();
    test_values();
    test_flags_addr();
    test_record();
    test_framing();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
