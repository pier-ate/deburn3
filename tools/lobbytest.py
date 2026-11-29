"""Test client for deburn3-lobby, the port's lobby server (on2, 2026-11-29).

Speaks the EA Aries lobby protocol the way the game's decompiled client does (src/eaonline/lobbyapi.cpp
LobbyApiUpdate / LobbyApiRequest, lobbysession.cpp, the game's CLobbyClient in src/cg1/online/C_vt_003AC6F8.cpp;
docs/research/pc-port-online.md "Lobby protocol (on2)") and runs two (three) simulated players through login,
rooms, game create / search / join / lock / start / leave / delete and chat. It also checks the rule the client
lives by: every request is answered, by a reply of the same kind, in the order sent (LobbyApiReqPop pairs a reply
with the OLDEST pending request; a request left unanswered for 30 s logs the client out).

    python port/lobbyserver/build.py && python tools/lobbytest.py            # starts the built server on 127.0.0.1
    python tools/lobbytest.py --connect 127.0.0.1:21810 --tag DEBURN=1      # against a running server
    python tools/test_lobbytest.py                                          # codec unit tests + this scenario

Localhost only: --connect refuses anything but a loopback address.
"""
import argparse
import os
import socket
import struct
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "build", "lobbyserver", "deburn3-lobby" + (".exe" if os.name == "nt" else ""))
DEFAULT_TAG = "DEBURN=1"           # on1's PORT_LOBBY_PROTOCOL (port/include/port/online.h)


# ---- fourcc / codec (src/eaonline/tagfield.cpp semantics) ---------------------------------------------------------

def fourcc(s):
    return struct.unpack(">I", s.encode("latin-1"))[0]


def fourcc_text(v):
    b = struct.pack(">I", v & 0xFFFFFFFF)
    return "".join(chr(c) if 0x20 <= c < 0x7F else "\\x%02x" % c for c in b)


def _upper(c):
    return chr(ord(c) - 32) if "a" <= c <= "z" else c


def tf_find(rec, name):
    """TagFieldFind: index of the value of field `name`, or -1."""
    if not rec or not name:
        return -1
    n = len(rec)
    for i, ch in enumerate(rec):
        if ch not in "=:":
            continue
        nxt = rec[i + 1] if i + 1 < n else "\0"
        if ord(nxt) < 0x20 and (i == 0 or ord(rec[i - 1]) <= 0x20):
            break
        j, k = i - 1, len(name) - 1
        while j >= 0 and k >= 0:
            if _upper(rec[j]) != _upper(name[k]):
                break
            if k == 0 and (j == 0 or ord(rec[j - 1]) <= 0x20):
                return i + 2 if nxt == " " else i + 1
            j -= 1
            k -= 1
    return -1


def tf_decode(rec, pos):
    """TagFieldGetString on the value at rec[pos:]: quotes, %xx, '^' 7-bit packed bytes."""
    s = rec[pos:] + "\0"
    out = []
    if s[0] == "^":
        acc = bits = 0
        for ch in s[1:]:
            if ord(ch) < 0x80:
                break
            acc |= (ord(ch) & 0x7F) << bits
            bits += 7
            if bits >= 8:
                out.append(chr(acc & 0xFF))
                acc >>= 8
                bits -= 8
        return "".join(out)
    quote = None
    i = 0
    if s[0] == '"':
        quote = '"'
        i = 1
    while True:
        c = s[i]
        if c == quote or ord(c) < 0x20:
            break
        if c == "%":
            c1, c2 = s[i + 1], (s[i + 2] if i + 2 < len(s) else "\0")
            if c1 == "%":
                out.append("%")
                i += 2
                continue
            if ord(c1) >= 0x20 and ord(c2) >= 0x20:
                out.append(chr((int(c1, 16) if c1 in "0123456789abcdefABCDEF" else 0) << 4 |
                               (int(c2, 16) if c2 in "0123456789abcdefABCDEF" else 0)))
                i += 3
                continue
        out.append(c)
        i += 1
    return "".join(out)


def tf_has(rec, name):
    return tf_find(rec, name) >= 0


def tf_get(rec, name, default=None):
    p = tf_find(rec, name)
    return default if p < 0 else tf_decode(rec, p)


def tf_num(rec, name, default=0):
    p = tf_find(rec, name)
    if p < 0:
        return default
    s = rec[p:]
    sign, i = 1, 0
    if s[:1] == "+":
        i = 1
    elif s[:1] == "-":
        sign, i = -1, 1
    v = 0
    while i < len(s) and s[i].isdigit():
        v = v * 10 + int(s[i])
        i += 1
    return v * sign


FLAG_LETTERS = "@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123"


def tf_flags(rec, name, default=0):
    p = tf_find(rec, name)
    if p < 0:
        return default
    f = 0
    for ch in rec[p:]:
        b = FLAG_LETTERS.find(_upper(ch))
        if b < 0:
            break
        f |= 1 << b
    return f


def flags_text(f):
    return "".join(FLAG_LETTERS[i] for i in range(31) if f >> i & 1)


def tf_addr(rec, name, default=0):
    p = tf_find(rec, name)
    if p < 0:
        return default
    a = 0
    for ch in rec[p:]:
        if ch.isdigit():
            a = (a & 0xFFFFFF00) | ((a & 0xFF) * 10 + int(ch))
        elif ch == ".":
            a = (a << 8) & 0xFFFFFFFF
        else:
            break
    return a


def addr_text(a):
    return "%d.%d.%d.%d" % (a >> 24 & 255, a >> 16 & 255, a >> 8 & 255, a & 255)


def tf_encode(value):
    """TagFieldSetString's value encoding."""
    out = []
    for ch in value:
        c = ord(ch)
        if c < 0x20 or c == 0x7F or ch in '=":%^':
            out.append("%%%02x" % c)
        else:
            out.append(ch)
    text = "".join(out)
    return '"%s"' % text if " " in value else text


def record(*pairs):
    """A record as the client builds it: ('NAME', value) pairs; ints as numbers, strings escaped, raw via bytes."""
    fields = []
    for name, value in pairs:
        if isinstance(value, int):
            fields.append("%s=%d" % (name, value))
        elif isinstance(value, bytes):
            fields.append("%s=%s" % (name, value.decode("latin-1")))
        else:
            fields.append("%s=%s" % (name, tf_encode(value)))
    return "\n".join(fields)


def hex_value(data):
    return b"$" + data.hex().encode()


# ---- framing (src/eaonline/protoaries.cpp) ------------------------------------------------------------------------

def pack(kind, typ, text):
    payload = text.encode("latin-1") + b"\0"
    return struct.pack(">III", kind, typ & 0xFFFFFFFF, 12 + len(payload)) + payload


def unpack(buf):
    """(packets, rest): every whole packet at the front of buf as (kind, type, text)."""
    out = []
    while len(buf) >= 12:
        kind, typ, size = struct.unpack(">III", buf[:12])
        if size < 12 or size > 0x8000:
            raise ValueError("bad packet size %d" % size)
        if len(buf) < size:
            break
        text = buf[12:size].split(b"\0", 1)[0].decode("latin-1")
        out.append((kind, typ, text))
        buf = buf[size:]
    return out, buf


# ---- the simulated game client ------------------------------------------------------------------------------------

class ProtocolError(Exception):
    pass


# kinds the client sends without a pending-request record (their replies, if any, are not paired)
UNREGISTERED = {"@tic", "@dir", "addr", "skey", "~png"}


class Player:
    """One game client: the LobbyApi pump's bookkeeping that matters to the server."""

    def __init__(self, name, host, port, tag=DEFAULT_TAG, verbose=False):
        self.name = name
        self.host, self.port = host, port
        self.tag = tag
        self.verbose = verbose
        self.sock = None
        self.buf = b""
        self.eof = False
        self.pending = []           # registered requests in send order (LobbyApiReqNew)
        self.replies = []           # (kind, type, record) of replies paired with a request
        self.inbox = []             # everything received, in order
        self.self_rec = None        # 'self' ('+who')
        self.room = 0               # LobbyApiT::iRoomId
        self.rooms = {}             # slot 0 ('+rom')
        self.users = {}             # slot 1 ('+usr')
        self.search = {}            # slot 4 ('+gam')
        self.games = {}             # slot 5 ('+agm')
        self.msgs = []              # '+msg'
        self.play = []              # '+ses'

    # -- transport --

    def log(self, *a):
        if self.verbose:
            print("[%s]" % self.name, *a)

    def _connect(self, addr, port):
        if self.sock:
            self.sock.close()
        self.sock = socket.create_connection((addr, port), timeout=5)
        self.sock.settimeout(0.2)
        self.buf = b""
        self.eof = False

    def close(self):
        if self.sock:
            self.sock.close()
            self.sock = None

    def send(self, kind, text, register=None):
        if register is None:
            register = kind not in UNREGISTERED
        self.log("->", kind, text.replace("\n", " | "))
        self.sock.sendall(pack(fourcc(kind), 0, text))
        if register:
            self.pending.append(kind)

    def pump(self, seconds=0.2):
        """Reads for up to `seconds`; returns the packets handled."""
        end = time.time() + seconds
        got = []
        while True:
            if self.eof:
                raise ProtocolError("%s: server closed the connection" % self.name)
            try:
                data = self.sock.recv(65536)
                if not data:
                    self.eof = True     # reported on the next pump: until() checks what arrived first
                    return got
                self.buf += data
                pkts, self.buf = unpack(self.buf)
                for p in pkts:
                    self._handle(*p)
                    got.append(p)
            except socket.timeout:
                pass
            except ConnectionError:     # Windows reports a dropped connection as reset / aborted
                self.eof = True
                return got
            if time.time() >= end:
                return got

    def _handle(self, kind, typ, text):
        k = fourcc_text(kind)
        self.log("<-", k, fourcc_text(typ) if typ else 0, text.replace("\n", " | "))
        self.inbox.append((k, typ, text))
        if k == "~png":
            # echoed with TIME = our last ping result (LobbyApiUpdate)
            self.sock.sendall(pack(kind, 0, text + "\nTIME=0"))
            return
        if k.startswith("+"):
            if typ != 0:
                raise ProtocolError("%s: push %s typed %s" % (self.name, k, fourcc_text(typ)))
            self._push(k, text)
            return
        if k in ("skey", "@dir", "addr"):
            return
        # a reply: LobbyApiReqPop pairs it with the OLDEST pending request, of the same kind
        if not self.pending:
            raise ProtocolError("%s: reply %s with no request pending" % (self.name, k))
        if self.pending[0] != k:
            raise ProtocolError("%s: reply %s while the oldest pending request is %s" % (self.name, k, self.pending[0]))
        self.pending.pop(0)
        self.replies.append((k, typ, text))
        if k in ("move", "room") and typ == 0:
            ident = tf_num(text, "IDENT", 0)
            if ident != self.room:
                self._moved(ident)

    def _moved(self, room):
        # LobbyApiMoved: the room's user list (slot 1) and its games (slot 5) are dropped
        self.room = room
        self.users.clear()
        self.games.clear()

    def _push(self, k, text):
        if k == "+who":
            self.self_rec = text
            ri = tf_num(text, "RI", 0)
            if ri != self.room:
                self._moved(ri)
        elif k == "+rom":
            i = tf_num(text, "I", -1)
            if i >= 0:
                if tf_has(text, "N"):
                    self.rooms[i] = text
                else:
                    self.rooms.pop(i, None)
        elif k == "+usr":
            i = tf_num(text, "I", -1)
            if i >= 0:
                if tf_has(text, "N"):
                    self.users[i] = text
                else:
                    self.users.pop(i, None)
        elif k in ("+agm", "+gam"):
            slot = self.games if k == "+agm" else self.search
            i = tf_num(text, "IDENT", -1)
            if i >= 0:
                if tf_has(text, "NAME"):
                    slot[i] = text
                else:
                    slot.pop(i, None)
        elif k == "+msg":
            self.msgs.append(text)
        elif k == "+ses":
            self.play.append(text)

    def reply(self, kind, timeout=5.0):
        """Waits for the reply to the oldest request of `kind`; returns (type, record)."""
        end = time.time() + timeout
        while time.time() < end:
            for i, (k, typ, text) in enumerate(self.replies):
                if k == kind:
                    del self.replies[i]
                    return typ, text
            self.pump(0.1)
        raise ProtocolError("%s: no %s reply in %.0f s" % (self.name, kind, timeout))

    def until(self, what, cond, timeout=5.0):
        end = time.time() + timeout
        while time.time() < end:
            v = cond()
            if v:
                return v
            self.pump(0.1)
        raise ProtocolError("%s: timed out waiting for %s" % (self.name, what))

    def request(self, kind, text, expect=0):
        self.send(kind, text)
        typ, rec = self.reply(kind)
        if expect is not None and typ != (fourcc(expect) if isinstance(expect, str) else expect):
            raise ProtocolError("%s: %s answered %s, expected %s: %s" % (
                self.name, kind, fourcc_text(typ) if typ else 0, expect, rec))
        return rec

    # -- the client's connection sequence --

    def vers_record(self):
        # CLobbyClient::Func_1B9480's LobbyApiCreate record, plus the version tag
        pairs = [("VERS", "FLM/A1"), ("SKU", "FLAME"), ("SLUS", "SLUS-FLAME"), ("LANG", "en"), ("FROM", ""),
                 ("MID", "0123456789ab")]
        if self.tag:
            n, v = self.tag.split("=", 1)
            pairs.append((n, v))
        return record(*pairs)

    def redirect(self):
        """'init' -> 'rdir': '@tic' then '@dir' with the VERS record; returns the '@dir' reply's record."""
        self._connect(self.host, self.port)
        self.send("@tic", "RC4+MD5-V2")
        self.send("@dir", self.vers_record())
        rec = self.until("@dir", lambda: next((t for k, _, t in self.inbox if k == "@dir"), None))
        if any(k == "@tic" for k, _, _ in self.inbox):
            raise ProtocolError("server sent a '@tic' ticket: the stream would be enciphered")
        self.close()
        return rec

    def login(self, gtag=None):
        """The whole login: redirector, lobby connection, 'sele', 'auth', 'pers', the '+who' record, 'sviw'."""
        rec = self.redirect()
        if not tf_has(rec, "ADDR"):
            raise ProtocolError("%s: redirector gave no lobby address: %s" % (self.name, rec))
        self._connect(addr_text(tf_addr(rec, "ADDR")), tf_num(rec, "PORT", 0))
        self.inbox = []
        self.send("addr", record(("ADDR", b"127.0.0.1"), ("PORT", 54321)))
        self.send("skey", record(("SKEY", hex_value(b"Public Key"))))
        self.send("news", "NAME=7")
        self.until("skey reply", lambda: any(k == "skey" for k, _, _ in self.inbox))
        typ, conf = self.reply("news")
        if typ != fourcc("new7"):
            raise ProtocolError("news reply typed %s, LobbyApiOnConnect wants 'new7'" % fourcc_text(typ))
        self.conf = conf
        self.request("sele", "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0")
        gtag = gtag or self.name
        auth = [("GTAG", gtag), ("XUID", hex_value(bytes(8))), ("MID", hex_value(bytes(8))), ("PURCHBAN", 0),
                ("XFLAGS", 0), ("MAC", "0123456789ab")]
        # LobbyApiRequest merges the VERS record in front and a ciphered PASS + MASK after
        text = self.vers_record() + "\n" + record(*auth) + "\n" + record(("PASS", b"$"), ("MASK", 0))
        self.send("auth", text)
        typ, rec = self.reply("auth")
        if typ != 0:
            return fourcc_text(typ)
        self.auth_rec = rec         # on6: DBNAT, the NAT signalling token
        self.request("pers", record(("GTAG", tf_get(rec, "NAME", "")), ("MID", hex_value(bytes(8)))))
        self.until("+who", lambda: self.self_rec and tf_num(self.self_rec, "I", 0) != 0)
        self.request("sviw", "VIEW=PS2")
        return None

    def ident(self):
        return tf_num(self.self_rec, "I", 0)

    def gid(self):
        return tf_num(self.self_rec, "G", 0)


def players_of(game_rec):
    n = tf_num(game_rec, "COUNT", 0)
    return [tf_get(game_rec, "OPPO%d" % i, "") for i in range(n)]


def check(cond, what):
    if not cond:
        raise ProtocolError("check failed: " + what)


# ---- the scenario -------------------------------------------------------------------------------------------------

def run_scenario(host, port, tag=DEFAULT_TAG, verbose=False):
    """Two players (and a third for the refusals) through the whole lobby; raises ProtocolError on a problem."""
    steps = []

    def step(text):
        steps.append(text)
        if verbose:
            print("== " + text)

    a = Player("Alpha", host, port, tag, verbose)
    b = Player("Bravo", host, port, tag, verbose)
    c = Player("Charlie", host, port, tag, verbose)
    try:
        if tag:
            step("a client without the version tag is turned away at the redirector")
            t = Player("Takedown", host, port, "", verbose)
            rec = t.redirect()
            check(not tf_has(rec, "ADDR") and tf_get(rec, "DOWN"), "untagged '@dir' reply has DOWN and no ADDR")

        step("login: redirector, lobby connection, sele, auth, pers, +who")
        check(a.login() is None, "Alpha logs in")
        check(tf_has(a.conf, "XBOX_REMAP") and tf_get(a.conf, "XBOX_REMAP") == "", "empty XBOX_REMAP in the conf")
        check(a.ident() != 0 and a.gid() == 0, "Alpha's +who: I set, G = 0")
        check(a.rooms and all(tf_flags(r, "F") & 8 for r in a.rooms.values()), "rooms listed with F bit 3")
        check(any(k == "+sst" for k, _, _ in a.inbox), "server stats pushed")
        check(b.login() is None, "Bravo logs in")
        # on5: every profile starts as "BURNOUT": a name in use gets a number appended (pc-port-online.md "The
        # online name (on5)")
        step("a taken name gets a number ('alpha' -> 'alpha2')")
        check(c.login("alpha") is None, "a second 'alpha' (case-insensitive) signs in")
        check(tf_get(c.self_rec, "N") == "alpha2", "and is named alpha2 (its +who N: %s)" % tf_get(c.self_rec, "N"))
        c.close()
        c = Player("Charlie", host, port, tag, verbose)
        check(c.login() is None, "Charlie logs in")

        room = min(a.rooms)
        step("everyone moves into room %d" % room)
        for p in (a, b, c):
            rec = p.request("move", record(("IDENT", room)))
            check(tf_num(rec, "IDENT", -1) == room and p.room == room, "%s is in the room" % p.name)
        a.until("Bravo and Charlie in Alpha's user list", lambda: len(a.users) == 3)
        me = [u for u in a.users.values() if tf_flags(u, "F") & 0x200000]
        check(len(me) == 1 and tf_get(me[0], "N") == "Alpha", "own +usr row flagged U")

        step("Alpha creates a game (gcre)")
        rec = a.request("gcre", record(("NAME", "Alpha's race"), ("PASS", ""),
                                       ("PARAMS", "1,2,3,4,5,6,7,8,0,"), ("MINSIZE", 2), ("MAXSIZE", 4),
                                       ("SYSFLAGS", 0x40140), ("ROOM", room)))
        gid = tf_num(rec, "IDENT", -1)
        check(gid > 0 and tf_get(rec, "NAME") == "Alpha's race", "gcre reply: IDENT, NAME")
        a.until("Alpha's +who G", lambda: a.gid() == gid)
        a.until("Alpha's game in list slot 5", lambda: gid in a.games and players_of(a.games[gid]) == ["Alpha"])
        check(tf_get(a.games[gid], "HOST") == "Alpha", "HOST is the creator")

        step("Bravo searches (gsea) and joins (gjoi)")
        rec = b.request("gsea", record(("START", 0), ("COUNT", 500)))
        check(tf_num(rec, "COUNT", -1) == 1, "one game found")
        b.until("+gam row", lambda: gid in b.search)
        check(gid in b.games, "Bravo sees the game of his room in slot 5 too")
        rec = b.request("gjoi", record(("NAME", "Alpha's race"), ("PASS", ""), ("USERPARAMS", "1,2,3,")))
        check(tf_get(rec, "NAME") == "Alpha's race", "gjoi reply: NAME")
        b.until("Bravo's +who G", lambda: b.gid() == gid)
        g = b.until("Bravo in the game's players",
                    lambda: gid in b.games and players_of(b.games[gid]) == ["Alpha", "Bravo"] and b.games[gid])
        # on5: ADDRn is the player's virtual address (127.219.x.y from its ident), the real one is DBADDRn
        check(tf_get(g, "ADDR0") == "127.219.%d.%d" % (a.ident() >> 8, a.ident() & 255),
              "the host's virtual address is handed to the joiner (ADDR0: %s)" % tf_get(g, "ADDR0"))
        check(tf_get(g, "DBADDR0") == "127.0.0.1", "and its real address (DBADDR0)")
        check(tf_get(g, "OPPARAM1") == "1,2,3,", "the joiner's USERPARAMS")
        a.until("Alpha sees Bravo join", lambda: players_of(a.games[gid]) == ["Alpha", "Bravo"])

        step("chat in the game and in the room ('mesg' -> '+msg')")
        a.request("mesg", record(("TEXT", "hello there"), ("ATTR", flags_text(0x40000088).encode())))
        b.until("Bravo gets Alpha's line", lambda: any(tf_get(m, "T") == "hello there" for m in b.msgs))
        own = a.until("Alpha's own copy", lambda: [m for m in a.msgs if tf_get(m, "T") == "hello there"])
        check(tf_flags(own[0], "F") & 0x200000 and not any(tf_flags(m, "F") & 0x200000 for m in b.msgs),
              "only the sender's copy carries F bit 21")

        step("Alpha locks the game; Charlie is refused ('lock')")
        a.request("gset", record(("NAME", "Alpha's race"), ("SYSFLAGS", 0x40140 | 0x1000)))
        a.until("locked flag", lambda: tf_num(a.games[gid], "SYSFLAGS", 0) & 0x1000)
        c.request("gjoi", record(("NAME", "Alpha's race"), ("PASS", ""), ("USERPARAMS", "0,0,0,")), expect="lock")
        c.request("gjoi", record(("NAME", "nobody's race"), ("PASS", "")), expect="ugam")

        step("Alpha starts the game (gsta -> '+ses' to both)")
        a.request("gsta", record(("NAME", "Alpha's race")))
        for p in (a, b):
            p.until("+ses", lambda p=p: p.play and tf_num(p.play[-1], "IDENT", -1) == gid)
        check(not c.play, "Charlie, not a member, gets no '+ses'")
        # on4: the started game is STARTED (0x80000, what launches a joiner: UpdateLaunchGame 0xA1560) and no
        # longer LOCKED (on3)
        for p in (a, b):
            sf = tf_num(p.play[-1], "SYSFLAGS", 0)
            check(sf & 0x80000 and not sf & 0x1000, f"{p.name}'s '+ses' SYSFLAGS {sf:#x}: started, not locked")

        step("Bravo leaves (glea)")
        b.request("glea", record(("NAME", "Alpha's race"), ("FORCE", "1")))
        b.until("Bravo's +who G = 0", lambda: b.gid() == 0)
        a.until("Alpha sees Bravo gone", lambda: players_of(a.games[gid]) == ["Alpha"])
        b.request("glea", record(("NAME", "Alpha's race"), ("FORCE", "1")), expect="ugam")

        step("a non-owner cannot delete; Alpha deletes the game (gdel)")
        c.request("gdel", record(("NAME", "Alpha's race"), ("FORCE", "1")), expect="ugam")
        a.request("gdel", record(("NAME", "Alpha's race"), ("FORCE", "1")))
        a.until("Alpha's +who G = 0", lambda: a.gid() == 0)
        a.until("the game removed from Alpha's slot 5", lambda: gid not in a.games)
        c.until("the game removed from Charlie's slot 5", lambda: gid not in c.games)

        step("rank / stats / lookups answered")
        rec = a.request("snap", record(("CHAN", 6), ("SEQN", 3)))
        check(tf_num(rec, "CHAN") == 6 and tf_num(rec, "SEQN") == 3 and tf_num(rec, "CC", -1) == 0, "empty snap")
        a.request("cate", "VIEW=x", expect="uviw")
        rec = a.request("onln", record(("PERS", "bravo")))
        check(tf_num(rec, "G", -1) == 0 and tf_num(rec, "RI", -1) == room, "onln: Bravo in the room, no game")
        a.request("rept", record(("PERS", "Bravo"), ("TYPE", "goodsession")))
        a.request("zzzz", "", expect="bogu")

        step("Bravo disconnects: the others see him leave the room")
        bid = b.ident()
        b.close()
        a.until("Bravo's +usr removal", lambda: bid not in a.users)
        for p in (a, c):
            p.pump(0.3)
            check(not p.pending, "%s: every request answered (%s left)" % (p.name, p.pending))
        return steps
    finally:
        for p in (a, b, c):
            p.close()


# ---- running the server -------------------------------------------------------------------------------------------

def start_server(exe=EXE, tag=DEFAULT_TAG, log_path=None, extra=()):
    """Starts the server on 127.0.0.1, any free port; returns (process, port, log path)."""
    if not os.path.exists(exe):
        raise FileNotFoundError(exe + " (build it: python port/lobbyserver/build.py)")
    log_path = log_path or os.path.join(ROOT, "build", "lobbyserver", "lobbytest_server.log")
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    log = open(log_path, "w")
    proc = subprocess.Popen([exe, "--bind", "127.0.0.1", "--port", "0", "--tag", tag, "--log-level", "debug",
                             *extra], stdout=log, stderr=subprocess.STDOUT)
    log.close()
    for _ in range(100):            # at most 10 s
        if proc.poll() is not None:
            break
        with open(log_path) as f:
            for line in f:
                if " listening on " in line:
                    port = int(line.split(" listening on ", 1)[1].split()[0].rsplit(":", 1)[1])
                    return proc, port, log_path
        time.sleep(0.1)
    proc.kill()
    raise RuntimeError("server did not start; see " + log_path)


def stop_server(proc):
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", default=EXE)
    ap.add_argument("--connect", help="HOST:PORT of a running server (loopback only)")
    ap.add_argument("--tag", default=DEFAULT_TAG, help="version tag NAME=VALUE ('' = none)")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    proc = None
    if args.connect:
        host, port = args.connect.rsplit(":", 1)
        if not host.startswith("127.") and host != "localhost":
            sys.exit("lobbytest talks to loopback servers only")
        port = int(port)
    else:
        proc, port, log_path = start_server(args.exe, args.tag)
        host = "127.0.0.1"
        print("server on %s:%d, log %s" % (host, port, os.path.relpath(log_path, ROOT)))
    try:
        steps = run_scenario(host, port, args.tag, args.verbose)
        for s in steps:
            print("ok  " + s)
        print("PASS (%d steps)" % len(steps))
        return 0
    except ProtocolError as e:
        print("FAIL: %s" % e)
        return 1
    finally:
        if proc:
            stop_server(proc)


if __name__ == "__main__":
    sys.exit(main())
