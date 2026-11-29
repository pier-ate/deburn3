"""Tests of tools/lobbytest.py's codec and framing, plus the lobby scenario against the built server (on2).

    python tools/test_lobbytest.py

The scenario test starts build/lobbyserver/deburn3-lobby on 127.0.0.1 (any free port) and is skipped when the
server is not built (python port/lobbyserver/build.py). Loopback only.
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lobbytest as lt  # noqa: E402


class Codec(unittest.TestCase):
    def test_find(self):
        rec = "VERS=FLM/A1\nSKU=FLAME\nlang=en\nNAME= spaced"
        self.assertEqual(lt.tf_get(rec, "VERS"), "FLM/A1")
        self.assertEqual(lt.tf_get(rec, "sku"), "FLAME")
        self.assertEqual(lt.tf_get(rec, "NAME"), "spaced")
        self.assertFalse(lt.tf_has(rec, "ERS"))
        self.assertEqual(lt.tf_get(rec, "MISSING", "d"), "d")
        sele = "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0"
        self.assertEqual(lt.tf_num(sele, "ROOMS", -1), 1)
        self.assertEqual(lt.tf_num(sele, "RANKS", -1), 0)
        self.assertEqual(lt.tf_get(sele, "STATS"), "1 RANKS=0")
        self.assertEqual(lt.tf_num("A=-12", "A"), -12)

    def test_values(self):
        self.assertEqual(lt.tf_encode("two words"), '"two words"')
        self.assertEqual(lt.tf_encode("a=b:c%d\"e^f\n"), "a%3db%3ac%25d%22e%5ef%0a")
        rec = lt.record(("T", "hello there = 100%"), ("N", 5))
        self.assertEqual(rec, 'T="hello there %3d 100%25"\nN=5')
        self.assertEqual(lt.tf_get(rec, "T"), "hello there = 100%")
        self.assertEqual(lt.tf_decode("^\xc1\x80", 0), "A")
        self.assertEqual(lt.tf_decode("%%x", 0), "%x")

    def test_flags_addr(self):
        self.assertEqual(lt.flags_text(0x40000088), "CG3")
        self.assertEqual(lt.flags_text(0x8004080), "GN0")
        self.assertEqual(lt.tf_flags("F=cg3", "F"), 0x40000088)
        self.assertEqual(lt.tf_addr("A=192.168.1.20", "A"), 0xC0A80114)
        self.assertEqual(lt.addr_text(0x7F000001), "127.0.0.1")

    def test_framing(self):
        wire = lt.pack(lt.fourcc("@dir"), 0, "ADDR=1.2.3.4")
        self.assertEqual(len(wire), 25)
        self.assertEqual(wire[:4], b"@dir")
        pkts, rest = lt.unpack(wire[:7])
        self.assertEqual((pkts, rest), ([], wire[:7]))
        pkts, rest = lt.unpack(wire + lt.pack(lt.fourcc("news"), lt.fourcc("new7"), ""))
        self.assertEqual(pkts, [(lt.fourcc("@dir"), 0, "ADDR=1.2.3.4"), (lt.fourcc("news"), lt.fourcc("new7"), "")])
        self.assertEqual(rest, b"")
        with self.assertRaises(ValueError):
            lt.unpack(b"abcdefgh\0\0\0\x05")


@unittest.skipUnless(os.path.exists(lt.EXE), "server not built (python port/lobbyserver/build.py)")
class Scenario(unittest.TestCase):
    def run_with(self, tag):
        log = os.path.join(lt.ROOT, "build", "lobbyserver", "test_server_%s.log" % (tag.split("=")[0] or "notag"))
        proc, port, _ = lt.start_server(tag=tag, log_path=log)
        try:
            steps = lt.run_scenario("127.0.0.1", port, tag)
            self.assertGreater(len(steps), 10)
        finally:
            lt.stop_server(proc)

    def test_with_tag(self):
        self.run_with(lt.DEFAULT_TAG)

    def test_without_tag(self):
        self.run_with("")

    def test_host_leaves(self):
        # the host dropping out hands HOST to the next member (the game migrates the race host itself)
        log = os.path.join(lt.ROOT, "build", "lobbyserver", "test_server_host.log")
        proc, port, _ = lt.start_server(log_path=log)
        a = lt.Player("Alpha", "127.0.0.1", port)
        b = lt.Player("Bravo", "127.0.0.1", port)
        try:
            for p in (a, b):
                self.assertIsNone(p.login())
                p.request("move", lt.record(("IDENT", 1)))
            gid = lt.tf_num(a.request("gcre", lt.record(("NAME", "g"), ("PASS", ""), ("MAXSIZE", 4), ("ROOM", 1))),
                            "IDENT")
            b.request("gjoi", lt.record(("NAME", "g"), ("PASS", ""), ("USERPARAMS", "0,0,0,")))
            b.until("joined", lambda: gid in b.games and lt.players_of(b.games[gid]) == ["Alpha", "Bravo"])
            a.close()
            b.until("Bravo hosts", lambda: gid in b.games and lt.tf_get(b.games[gid], "HOST") == "Bravo"
                    and lt.players_of(b.games[gid]) == ["Bravo"])
            self.assertEqual(b.gid(), gid)
            b.request("gdel", lt.record(("NAME", "g"), ("FORCE", "1")))
            b.until("deleted", lambda: gid not in b.games and b.gid() == 0)
        finally:
            a.close()
            b.close()
            lt.stop_server(proc)

    def test_ping_and_idle_timeout(self):
        log = os.path.join(lt.ROOT, "build", "lobbyserver", "test_server_ping.log")
        proc, port, _ = lt.start_server(log_path=log, extra=["--ping-interval", "1", "--idle-timeout", "3"])
        try:
            a = lt.Player("Alpha", "127.0.0.1", port)
            self.assertIsNone(a.login())
            a.pump(1.5)                 # pinged and echoed
            pings = [t for k, _, t in a.inbox if k == "~png"]
            self.assertTrue(pings and lt.tf_num(pings[0], "REF", 0) > 1600000000)
            import time
            time.sleep(4.5)             # silent: no echo, so the server drops the session
            with self.assertRaises(lt.ProtocolError):
                a.pump(1.0)
                a.pump(0.2)
            a.close()
        finally:
            lt.stop_server(proc)

    def test_nat_channel(self):
        # on6 (pc-port-online.md "NAT traversal (on6)"): the 'auth' reply's DBNAT token opens a signalling connection
        # ('dbnh'), 'dbsg' records go between players by virtual address, and the server answers STUN on UDP
        import socket
        import struct
        import time
        log = os.path.join(lt.ROOT, "build", "lobbyserver", "test_server_nat.log")
        proc, port, _ = lt.start_server(log_path=log, extra=["--turn", "1"])
        a = lt.Player("Alpha", "127.0.0.1", port)
        b = lt.Player("Bravo", "127.0.0.1", port)
        socks = []

        def channel(token):
            s = socket.create_connection(("127.0.0.1", port), timeout=5)
            socks.append(s)
            s.sendall(lt.pack(lt.fourcc("dbnh"), 0, "TOKEN=%s\n" % token))
            return s

        def read(s, timeout=5.0):
            buf, end = b"", time.time() + timeout
            s.settimeout(0.2)
            while time.time() < end:
                try:
                    data = s.recv(65536)
                except socket.timeout:
                    continue
                if not data:
                    break
                buf += data
                pkts, rest = lt.unpack(buf)
                if pkts:
                    return pkts[0]
            raise AssertionError("no packet")

        try:
            for p in (a, b):
                self.assertIsNone(p.login())
                self.assertTrue(lt.tf_has(p.auth_rec, "DBNAT"))
            sa, sb = channel(lt.tf_get(a.auth_rec, "DBNAT")), channel(lt.tf_get(b.auth_rec, "DBNAT"))
            ka, ta, ra = read(sa)
            kb, tb, rb = read(sb)
            self.assertEqual((lt.fourcc_text(ka), ta, lt.fourcc_text(kb), tb), ("dbnh", 0, "dbnh", 0))
            va, vb = lt.tf_get(ra, "ADDR"), lt.tf_get(rb, "ADDR")
            self.assertEqual(va, lt.addr_text(lt.tf_addr(a.self_rec, "A")))     # the virtual address of '+who'
            self.assertNotEqual(va, vb)
            stun = lt.tf_num(ra, "STUN", 0)
            # an offer from A reaches B with FROM = A's virtual address, D as it was
            sa.sendall(lt.pack(lt.fourcc("dbsg"), 0, "TO=%s\nT=offer\nSID=7\nD=6869\n" % vb))
            k, t, r = read(sb)
            self.assertEqual((lt.fourcc_text(k), t), ("dbsg", 0))
            self.assertEqual((lt.tf_get(r, "FROM"), lt.tf_get(r, "T"), lt.tf_get(r, "SID"), lt.tf_get(r, "D")),
                             (va, "offer", "7", "6869"))
            # nobody at that address: 'nopr'
            sa.sendall(lt.pack(lt.fourcc("dbsg"), 0, "TO=127.219.9.9\nT=offer\nSID=8\nD=\n"))
            k, t, r = read(sa)
            self.assertEqual((lt.fourcc_text(k), lt.fourcc_text(t)), ("dbsg", "nopr"))
            # an unknown token: 'auth'
            k, t, r = read(channel("bogus"))
            self.assertEqual((lt.fourcc_text(k), lt.fourcc_text(t)), ("dbnh", "auth"))
            if stun:
                # TURN credentials with --turn 1, and a STUN binding request answered with a success response
                self.assertEqual(lt.tf_num(ra, "TURN", 0), 1)
                self.assertTrue(lt.tf_get(ra, "TURNUSER") and lt.tf_get(ra, "TURNPASS"))
                u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                socks.append(u)
                u.settimeout(3)
                tid = os.urandom(12)
                u.sendto(struct.pack(">HHI", 0x0001, 0, 0x2112A442) + tid, ("127.0.0.1", stun))
                data, _ = u.recvfrom(2048)
                self.assertEqual(struct.unpack(">H", data[:2])[0], 0x0101)
                self.assertEqual(data[8:20], tid)
        finally:
            for s in socks:
                s.close()
            a.close()
            b.close()
            lt.stop_server(proc)


if __name__ == "__main__":
    unittest.main()
