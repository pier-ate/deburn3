"""Online race test for the PC port: our lobby server and two deburn3 instances on this PC, on loopback.

(on3, 2026-11-29; docs/research/port-testing.md "Online race test", docs/research/pc-port-online.md.)

The scenario: build/lobbyserver/deburn3-lobby (debug log) on 127.0.0.1 and a free port; instance A ("Alpha") signs in,
goes to LOBBY SELECT > Room 1 > CREATE GAME and waits in its game lobby; then instance B ("Bravo") signs in, goes to
Room 1 > JOIN GAME and joins A's game; A starts the race, and both race for --race-seconds. Both instances are muted
scripted runs (port/platform/testscript.cpp) on the real clock (the two must keep the same pace: the game's session
times its peers in frames), each in its own run folder with its own HDD and its own UDP port offset.

Milestones checked (exit 0 when all hold, 1 otherwise):
  server     the server started and logged both sign-ins, the game's creation, B's join and the start ('gsta')
  signin     both instances signed in ("deburn3: online: signed in")
  peers      both registered the other's race port (on3's DBUDP map) and received race datagrams
  players    both game sessions counted two players (the script's `wait mem:` on g_netSession.m_numPlayers)
  race       both reached the race task and logged race state lines over at least --race-seconds of race clock
  clean      no TRAP / CRASH lines, both scripts ran to their end and exited 0

on5: --players N (2-8 instances: A hosts, the others join one after another), --races N (N races in a row: after
each but the last the finishes are forced, A on RESULTS leads everyone back to the room (Room 1), the
host creates the game again and the others join it), --profile-names (no B3_ONLINE_NAME: the profile's name BURNOUT,
the server names them BURNOUT, BURNOUT2, ...; milestone `names`), --server-arg (extra deburn3-lobby arguments).

on6: --nat auto|off|relay ($B3_ONLINE_NAT, default auto; milestone `nat` for auto / relay: every peer connected over
ICE and >= 100 race datagrams received over it; relay starts the server with --turn 1, binds each instance's agents
to its own loopback address 127.0.0.11, .12, ... and wants relay candidates in every selected pair).

cp1: --crash-party (with --players 2 or 3): a Crash Party instead of the race. Everyone crashes, all go on to the
winner's replay, A orders round 2; milestone `race`: every instance began round 2. It also prints which players A noted
as having the order: only the first one, a bug of the original (0x2BE90) without effect in play (batches/cp1.md).

cp2: --double-impact, --team-crush: these modes with two players, to the results of round 2. --kill-b round1 | before-order |
after-order ends the second copy without a "leave" message, and the milestones then look at A alone (batches/cp2.md).

usage: python tools/onlinetest.py [--exe build/port/deburn3_online.exe] [--out build/onlinetest/<stamp>]
                                  [--race-seconds 30] [--timeout S] [--players 2] [--races 1] [--profile-names]
                                  [--crash-party | --double-impact | --team-crush] [--kill-b WHEN]
Outputs: <out>/lobby.log (the server's debug log), <out>/a/ and <out>/b/ (err.log with the state / event / online
lines, shots, script.txt, result.json), <out>/summary.json.
"""
import argparse
import datetime
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import porttest  # noqa: E402

SERVER = os.path.join(ROOT, "build", "lobbyserver", "deburn3-lobby.exe" if os.name == "nt" else "deburn3-lobby")

# g_netSession 0x572980 (include/net/netsession_min.h): m_numPlayers +0x28
NUM_PLAYERS = "0x5729A8/4"

# The way in, shared by both: MULTIPLAYER (main menu cursor 2; mm1: the port's merged menu) > ONLINE (the LOCAL /
# ONLINE choice, cursor 1; A dismisses the NTSC / PAL notice too) > SELECT GAMERTAG (+0x684C) > A signs in > XBOX LIVE
# menu (+0x4BC0: QUICK MATCH, OPTIMATCH, LOBBY SELECT, RECORDS, NEWS) > LOBBY SELECT (+0x7D70) > Room 1 (+0xB100:
# CREATE GAME, JOIN GAME, CHAT, VIEW PLAYERS).
BOOT = """
use newprofile
frames 60
cursor 0x5593A4/2 2 up down
frames 20
press a until screen=mpchoice every 120 tries 4
wait phase=5
frames 30
cursor mpchoice 1 up down
frames 20
press a until screen=+0x684C every 120 tries 4
wait phase=5
frames 60
"""
# from SELECT GAMERTAG (+0x684C) to the room
SIGNIN_ROOM = """
mark signin
press a until screen=+0x4BC0 every 600 tries 3
wait phase=5
frames 30
press down
frames 20
press down
frames 20
press a until screen=+0x7D70 every 120 tries 4
wait phase=5
frames 30
press a until screen=+0xB100 every 120 tries 4
wait phase=5
frames 30
mark room
"""
TO_ROOM = BOOT + SIGNIN_ROOM

# A: CREATE GAME (+0x4BFC: name, password, rank limit, player limit) > +0xB570 > +0x4CEC > SELECT CAR (+0x2B8) >
# the game lobby (+0x3810, WAITING FOR PLAYERS); then wait for B, start
CREATE = """
press a until screen=+0x4BFC every 120 tries 4
wait phase=5
frames 30
press a until screen=+0xB570 every 120 tries 4
wait phase=5
frames 30
press a until screen=+0x4CEC every 120 tries 4
wait phase=5
frames 30
press a until screen=+0x2B8 every 120 tries 4
wait phase=5
frames 30
press a until screen=+0x3810 every 120 tries 4
wait phase=5
"""
SCRIPT_A = TO_ROOM + CREATE + """
mark lobby
log lobby-ready
wait mem:{np}>={n} timeout 7200
mark players
peek {np}
shot players
frames 120
{start}
"""

# B: JOIN GAME > the game list > A's game > ...
JOIN = """
press down
frames 20
press a until screenchanged every 120 tries 4
wait phase=5
frames 60
shot list
{join}
"""
SCRIPT_B = TO_ROOM + JOIN

# what the host's START needs (CB3OnlineLobbyPage at g_screenMgr+0x3810 = 0x55CBA0, UpdateLaunchGame 0xA1560):
# +0x13A5 every player has a valid car, +0x13A4 every link confirmed (UpdateNATData 0xA05B0), +0x13A6, the page
# state +0x13AC; g_netSession +0x78 local / +0x80 host player id
LOBBY_PEEKS = """peek 0x55DF44/1
peek 0x55DF45/1
peek 0x55DF46/1
peek 0x55DF4C/1
peek 0x5729F8/4
peek 0x572A00/4
"""

# the race part, every instance: the race task, then race-seconds of race clock (RT held). Race k's marks are
# race<k> / raced<k> (race / raced for the first, as before)
RACE = """
wait task=online racestep>=1 timeout 9000
mark race{k}
log task-at-race
hold rt 0
wait racestep>={steps} timeout {timeout}
mark raced{k}
shot race{k}
release all
"""

# the sign-in flow state (C_vt_003AC170 = g_menuFlow.m_state630 at 0x5677A0: m_80..m_82 +0x80, m_84, m_88 the
# sub-state), g_xnetLink.m_18 (0x57BC40, the link event kind), g_fe_57BD1C (in a game), the lobby's m_game
FLOWPEEKS = """peek 0x567820/4
peek 0x567824/4
peek 0x567828/4
peek 0x57BC40/4
peek 0x57BD1C/1
"""

# on5: the end of race k when another race follows: the player's finish forced (scenes.toml's force_finish: a finish
# gate everywhere, port-testing.md "Forced results"), the finish card, then A through the results screens. The game
# signs in again by itself, sends the results and enters the last room again through LOBBY SELECT (+0x7D70; "Online
# races in a row (on5)" in pc-port-online.md). The race's BURNOUT POINTS come before the room (g_screenMgr+0x37E0, the
# deferred reward screens of flow/awards.cpp): A goes through them
AFTER = """
use force_finish
hold rt 0
wait screen=+0xD10 timeout 3600
mark finished{k}
unpin all
release all
shot finish{k}
frames 600
shot results{k}
press a until screen=+0x7D70 every 300 tries 10
wait phase=5
frames 60
mark back{n}
shot back{n}
""" + FLOWPEEKS + """press a until screen=+0xB100 every 180 tries 15
wait phase=5
frames 30
mark room{n}
"""

# cp1: --crash-party. The mode is chosen on the page GAME MODE of CREATE GAME (g_screenMgr+0xB570 = 0x564900,
# CB3OnlineGameOptionsPage): m_mode +0x6E4 (4 = Crash Party; left of the first one), m_list.pos +4, m_trackChoice +0x6EC
# (0 a random junction, 1 the first one).
PARTY_OPTIONS = """
cursor 0x564FE4/4 4 right left
press down
frames 20
cursor 0x564904/2 1 up down
cursor 0x564FEC/4 1 left right
peek 0x564FE4/4
peek 0x564FF0/4
shot options
"""
# g_onlineTurnCrash 0x4D50E4 (CB3OnlineTurnBasedCrashLogic): m_state +0x68 (6 a run or a replay, 7 and up after it, 12
# STATE_WAIT_ORDER_SENT), m_numRoundsPlayed +0x6C (counts at the round's start), m_deliveredIds +0xF4 (8 player ids, -1
# free), +0x49 / +0x4A the first / second Continue, +0x11E all results are in, +0x11F the order has arrived, +0x120 the first
# Continue was acted upon
PARTY_PEEKS = "peek 0x4D514C/4\n" + "".join(f"peek 0x{0x4D51D8 + 4 * i:X}/4\n" for i in range(8))


def party_player(i):
    """Address of the i-th joiner's CNetPlayer on A's console (0-based; id +8 is i + 2, checked by check_party)."""
    return 0x59E3B0 - 0x4DB0 * i



# Round 1: straight ahead until the crash is over (30 s at most), the first Continue once all results are in, the winner's
# replay. Every player goes through it; then the owner's second Continue orders round 2.
PARTY_ROUND1 = """
wait task=online mem:0x4D514C/4==6 mem:0x4D5150/4==1 timeout 9000
mark round1
hold rt 0
frames 200
shot round1
wait mem:0x4D514C/4>=7 timeout 5400
release all
mark crashed
wait mem:0x4D5202/1==1 timeout 7200
press a until mem:0x4D512D/1==1 every 180 tries 40
mark continue1
"""
PARTY_ORDER = """
wait mem:0x4D5204/1==1 mem:0x4D514C/4==6 timeout 7200
frames 120
shot winner
{players}press a until mem:0x4D512E/1==1 every 180 tries 20
mark order
{pins}""" + ("frames 1\n" + PARTY_PEEKS) * 8 + """mark ordered
{extra}wait mem:0x4D514C/4!=12 timeout 3600
unpin all
"""
PARTY_ROUND2 = """
wait task=online mem:0x4D514C/4==6 mem:0x4D5150/4==2 timeout 9000
mark round2
hold rt 0
frames 200
shot round2
release all
"""

# cp2: --double-impact / --team-crush (two players only). The player limit is set to 2 in CREATE GAME
# (CB3OnlineGameCreateOptionsPage, g_screenMgr+0x4BFC = 0x55DF8C: m_row +0x40, m_numPlayers +0xE8), without which the mode is grey;
# then the mode, a junction, as for the Crash Party. The logic objects: CB3OnlineCompCrashLogic 0x4D5070, CB3OnlineCoOpCrashLogic
# 0x4D4FFC; both have m_state +0x60, m_numRoundsPlayed +0x64 (Team Crush does not count), the first / second Continue +0x49 / +0x4A and
# m_crashBegan, m_clearUpRequested, m_clearUpRequested2, m_guestsReady at +0x6C (ClearUpCrash 0x287F0 sets the 2nd and 3rd byte).
JOINT = {"double-impact": {"base": 0x4D5070, "mode": 3, "results": 12},      # STATE_RESULTS_OWNER (the guest's is 14)
         "team-crush": {"base": 0x4D4FFC, "mode": 2, "results": 10}}         # STATE_RESULTS
LIMIT_TWO = """
cursor 0x55DFCC/2 3 up down
cursor 0x55E074/4 2 left right
peek 0x55E074/4
"""
# g_localCountA / B, g_localSlotA / B's m_id, m_players[0], [1] and m_numPlayers of the session, then the joiner's m_dropped
JOINT_PEEKS = """peek 0x731F90/4
peek 0x731F98/4
peek 0x6680A8/1
peek 0x6781C8/1
peek 0x572988/4
peek 0x57298C/4
peek 0x5729A8/4
peek 0x5A313C/1
"""
JOINT_ROUND = """
wait task=online mem:{state}/4==6{rounds} timeout 12000
mark round{k}
""" + JOINT_PEEKS + """hold rt 0
frames 200
shot round{k}
wait mem:{state}/4>=7 timeout 5400
release all
mark crashed{k}
peek {flags}/4
wait mem:{state}/4>={results} timeout 12000
mark results{k}
""" + JOINT_PEEKS
JOINT_CONTINUE = """
press a until mem:{first}/1==1 every 180 tries 40
mark continue1
"""
# the owner: {delay} frames for the kill to work, {force} for a forced run, then the order
JOINT_ORDER = """
frames 120
mark before-order
frames {delay}
shot before_order
{force}""" + JOINT_PEEKS + """press a until mem:{second}/1==1 every 180 tries 20
mark order
wait mem:{state}/4<=5 timeout 6000
mark ordered
"""
JOINT_END = "frames 600\nshot end\n"
# --kill-b: the mark in A's log at which the second copy's process is ended
KILL_AT = {"round1": "round1", "before-order": "before-order", "after-order": "order"}


def joint_scripts(kind, delay, force):
    """The part after the start for (A, B) of --double-impact / --team-crush."""
    d = JOINT[kind]
    b = d["base"]
    v = {"state": f"0x{b + 0x60:X}", "flags": f"0x{b + 0x6C:X}", "first": f"0x{b + 0x49:X}", "second": f"0x{b + 0x4A:X}",
         "results": d["results"], "delay": delay, "force": force}
    rounds = [f" mem:0x{b + 0x64:X}/4=={k}" if kind == "double-impact" else "" for k in (1, 2)]
    one = JOINT_ROUND.format(k=1, rounds=rounds[0], **v)
    if kind == "double-impact":         # Team Crush has one page of results: its Continue is the order
        one += JOINT_CONTINUE.format(**v)
    two = JOINT_ROUND.format(k=2, rounds=rounds[1], **v) + JOINT_END
    # B: its round 2 begins after the state has gone back
    return one + JOINT_ORDER.format(**v) + two, one + f"wait mem:{v['state']}/4<=5 timeout 12000\n" + two


# on5: names of the instances (B3_ONLINE_NAME) and, with --profile-names, the names the server signs them in as
NAMES = ["Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel"]
PROFILE_NAMES = ["BURNOUT"] + [f"BURNOUT{i}" for i in range(2, 9)]


def free_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


class Instance:
    """One deburn3 run in its own folder (porttest's environment on the real clock), in a thread."""

    def __init__(self, cfg, name, gamertag, script, rundir, exe, env, timeout):
        self.name, self.rundir = name, rundir
        # (mm1) the port's merged main menu: MULTIPLAYER > ONLINE (porttest's scenes default to the original's rows)
        self.scene = {"name": name, "script": script, "hdd": "", "env": {}, "pads": 1, "timeout_s": timeout,
                      "classic_menu": 0}
        self.cfg, self.exe, self.env = cfg, exe, env
        self.result = None
        self.proc = None            # the Popen, once started (cp2: --kill-b ends it)
        self.thread = threading.Thread(target=self.run, daemon=True)

    def run(self):
        try:
            self.result = porttest.run_port(self.cfg, self.scene, self.rundir, self.exe, extra_env=self.env,
                                            real_clock=True, on_start=lambda p: setattr(self, "proc", p))
        except Exception as e:  # noqa: BLE001
            self.result = {"status": f"ERROR {e}"}

    def log(self):
        p = os.path.join(self.rundir, "err.log")
        if not os.path.exists(p):
            return ""
        with open(p, encoding="utf-8", errors="replace") as f:
            return f.read()


def wait_for(pred, timeout, what, alive=None):
    """Poll pred() every 0.5 s up to timeout seconds; alive() False ends the wait early."""
    t0 = time.time()
    while time.time() - t0 < timeout:
        if pred():
            return True
        if alive is not None and not alive():
            print(f"  {what}: stopped waiting (the process ended)")
            return False
        time.sleep(0.5)
    print(f"  {what}: timed out after {timeout} s")
    return False


RX_STATE_TIME = re.compile(r"deburn3: state frame \d+ steps -?\d+ time ([\d.]+)")


def mark(log, name):
    """The text after `script mark <name>` (None when the mark is not there)."""
    parts = log.split(f"deburn3: script mark {name} frame", 1)
    return parts[1] if len(parts) > 1 else None


def check(log, name, race_seconds, races=1, players=2, party=False):
    """Milestones of one instance from its err.log."""
    m = {}
    m["signin"] = "deburn3: online: signed in" in log
    m["peer"] = re.search(r"deburn3: online: peer '[^']*' at [\d.]+: its race port \d+ is UDP \d+", log) is not None
    m["udp_rx"] = "deburn3: online: udp received" in log or "deburn3: online: nat: received" in log
    # on6: ICE per peer (port/online/nat.cpp): the peers whose ICE connection came up, with the selected candidates'
    # types, and how many race datagrams came in over ICE
    ice = {}
    for name_, local, remote in re.findall(r"deburn3: online: nat: peer '[^']*' \(([\d.]+)\) (?:connected|completed) "
                                            r"over ICE: local (.*?) / remote (.*)", log):
        lt = re.search(r" typ (\w+)", local)
        rt = re.search(r" typ (\w+)", remote)
        ice[name_] = f"{lt.group(1) if lt else '?'}/{rt.group(1) if rt else '?'}"
    m["ice_peers"] = ice
    rx = re.findall(r"deburn3: online: nat: received (\d+) datagrams over ICE", log)
    m["ice_rx"] = max(int(x) for x in rx) if rx else 0
    pk = re.findall(r"script peek 005729A8/4 = \w+ \((\d+)", log, re.I)
    m["players"] = any(int(x) >= players for x in pk) or mark(log, "players") is not None
    clocks = []
    for k in range(1, races + 1):
        after = mark(log, f"race{k}")
        upto = after.split(f"deburn3: script mark raced{k} frame", 1)[0] if after is not None else ""
        times = [float(t) for t in RX_STATE_TIME.findall(upto)]
        clocks.append(round(max(times) - min(times), 2) if len(times) > 1 else 0.0)
        m[f"race{k}"] = after is not None
        m[f"raced{k}"] = mark(log, f"raced{k}") is not None and clocks[-1] >= race_seconds * 0.9
        if k < races:
            m[f"lobby{k + 1}"] = mark(log, f"lobby{k + 1}") is not None
    m["race_clock"] = clocks
    m["raced"] = all(m[f"raced{k}"] for k in range(1, races + 1)) and \
        all(m[f"lobby{k}"] for k in range(2, races + 1))
    m["no_trap"] = "TRAP" not in log and "CRASH" not in log
    m["done"] = "deburn3: script done" in log
    if party:
        for name_ in ("round1", "crashed", "continue1", "round2"):
            m[name_] = mark(log, name_) is not None
        m["raced"] = m["round1"] and m["crashed"] and m["round2"]
    sn = re.findall(r"deburn3: online: the server signed us in as '([^']*)'", log)
    m["lobby_name"] = sn[-1] if sn else ""
    return m


def check_party(log, players):
    """(ids noted on A's console as having the order, the wait's m_state values frame by frame)."""
    after = mark(log, "order")
    text = after.split("deburn3: script mark ordered frame", 1)[0] if after is not None else ""
    peeks = [(int(va, 16), int(v)) for va, v in re.findall(r"script peek (\w+)/4 = \w+ \((\d+)", text)]
    noted = sorted({v for va, v in peeks if 0x4D51D8 <= va < 0x4D51F8 and v != 0xFFFFFFFF})
    for i in range(players - 1):        # the addresses of the joiners' records must still be right
        if f"script peek {party_player(i) + 8:08X}/4 = {i + 2:X} " not in log:
            print(f"onlinetest: no player {i + 2} at {party_player(i):#x}: party_player is wrong for this build")
    return noted, [v for va, v in peeks if va == 0x4D514C]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    # one fixed name for every online test build (each new exe name asks for a Windows Firewall approval)
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "port", "deburn3_online.exe"))
    ap.add_argument("--out", default=None)
    ap.add_argument("--race-seconds", type=int, default=30)
    ap.add_argument("--timeout", type=int, default=None,
                    help="wall-clock seconds per instance (default 420, +300 per extra race, +60 per extra player)")
    ap.add_argument("--port-offsets", default=None,
                    help="UDP port offsets of the instances (default 40000, 40010, 40020, ...)")
    ap.add_argument("--players", type=int, default=2, help="instances, 2 to 8 (on5): A hosts, the others join")
    ap.add_argument("--races", type=int, default=1,
                    help="races in a row (on5): after each but the last every player's finish is forced, the "
                         "results are skipped with A and the host starts again from the game lobby")
    ap.add_argument("--profile-names", action="store_true",
                    help="(on5) no B3_ONLINE_NAME: every instance signs in with its profile's name (BURNOUT) and "
                         "the server must name them BURNOUT, BURNOUT2, ...")
    ap.add_argument("--server-arg", action="append", default=[], metavar="ARG",
                    help="an extra deburn3-lobby argument (repeat: --server-arg=--resume-games --server-arg=0)")
    ap.add_argument("--nat", choices=("auto", "off", "relay"), default="auto",
                    help="(on6) $B3_ONLINE_NAT of every instance: auto = ICE per peer (milestone `nat`: every peer "
                         "connected over ICE, race datagrams received over it), off = on5's plain sockets, relay = "
                         "relay candidates only through the server's TURN (started with --turn 1; milestone `nat` "
                         "also wants relay candidates selected)")
    ap.add_argument("--crash-party", action="store_true",
                    help="(cp1) a Crash Party instead of a race, from round 1 to round 2 (milestone `race`: every "
                         "instance began round 2); not with --races")
    ap.add_argument("--owner-waits", action="store_true",
                    help="(cp1) with --crash-party: from the order on, A's console takes the others for connected "
                         "(m_dropped pinned to 0; in this mode the game never clears it), so A waits until all are noted")
    ap.add_argument("--after-order", default="", metavar="LINES",
                    help="(cp1) A's extra lines (\\n-separated) after it has ordered round 2")
    ap.add_argument("--double-impact", action="store_true",
                    help="(cp2) an online Double Impact instead of a race, two players, to the results of round 2")
    ap.add_argument("--team-crush", action="store_true", help="(cp2) the same with Team Crush")
    ap.add_argument("--kill-b", choices=sorted(KILL_AT), default=None,
                    help="(cp2) with those two: end B's process without a word: in round 1, at the results before A orders "
                         "the next round, or just after the order; the milestones then look at A alone")
    ap.add_argument("--kill-delay", type=float, default=0.0, metavar="S", help="(cp2) seconds from that moment to the kill")
    ap.add_argument("--order-delay", type=int, default=300, metavar="FRAMES",
                    help="(cp2) how long A stays at the results before it orders the next round")
    ap.add_argument("--force", default="", metavar="LINES",
                    help="(cp2) A's extra lines (\\n-separated) just before the order; a poke there is a FORCED run")
    ap.add_argument("--script-a", help="replace A's script (a file)")
    ap.add_argument("--script-b", help="replace the joiners' script (a file)")
    ap.add_argument("--start", default=None, help="A's start lines (\\n-separated) after B joined")
    ap.add_argument("--join", default=None, help="B's lines on the game list")
    ap.add_argument("--netlog", type=int, default=1,
                    help="$B3_ONLINE_NETLOG of both (0 off, 1 message histograms + session dumps, 2 every datagram)")
    ap.add_argument("--env", action="append", default=[], metavar="K=V",
                    help="extra environment for both instances (porttest drops the caller's B3_* variables)")
    a = ap.parse_args()

    exe = os.path.abspath(a.exe)
    if os.path.basename(exe).lower() == "deburn3.exe":
        raise SystemExit("onlinetest: never run the user's build/port/deburn3.exe; link your own (B3_PORT_EXE)")
    if not os.path.exists(exe):
        raise SystemExit(f"onlinetest: no {exe}")
    if not os.path.exists(SERVER):
        raise SystemExit(f"onlinetest: no {SERVER}: python port/lobbyserver/build.py")
    out = os.path.abspath(a.out or os.path.join(ROOT, "build", "onlinetest",
                                                datetime.datetime.now().strftime("%Y%m%d_%H%M%S")))
    if os.path.exists(out):
        shutil.rmtree(out)
    os.makedirs(out)
    porttest.SEED["on"] = False
    cfg = porttest.load_config()

    n = a.players
    if not 2 <= n <= 8:
        raise SystemExit("onlinetest: --players must be 2 to 8")
    joint = "double-impact" if a.double_impact else "team-crush" if a.team_crush else None
    if (a.double_impact and a.team_crush) or (joint and (a.crash_party or n != 2 or a.races != 1 or a.script_a or a.script_b)):
        raise SystemExit("onlinetest: --double-impact and --team-crush go alone, with two players")
    if (a.kill_b or a.force) and not joint:
        raise SystemExit("onlinetest: --kill-b and --force need --double-impact or --team-crush")
    if a.timeout is None:
        a.timeout = 420 + 300 * (a.races - 1) + 60 * (n - 2) + (300 if a.crash_party else 0) + (480 if joint else 0)
    steps = a.race_seconds * 60

    def races(host):
        """Every race: the race, then (all but the last) the forced finish, the way back to the game lobby and, on
        the host, the next start."""
        text = ""
        for k in range(1, a.races + 1):
            if k > 1:
                # the world clock (g_worldTime 0x60EA20, racestep's source) goes back when the next race starts; the
                # host's keeps running from the last race until then (5.0f = 0x40A00000)
                text += "wait mem:0x60EA20/4<0x40A00000 timeout 9000\n"
            text += RACE.format(k=k, steps=steps, timeout=steps + 3600)
            if k < a.races:
                # the results and back to the room; the host creates the game again, the others join it (after 30 s
                # in the room: the host's game must be listed when JOIN GAME opens)
                text += AFTER.format(k=k, n=k + 1)
                if host:
                    text += (CREATE + f"mark lobby{k + 1}\nwait mem:{NUM_PLAYERS}>={n} timeout 7200\nframes 120\n"
                             + start)
                else:
                    text += "frames 1800\n" + JOIN.format(join=join) + f"mark lobby{k + 1}\n"
        return text

    # START (the pad's START = the lobby input's +0x7C: UpdateLaunchGame 0xA1560) is taken once every player's car is
    # valid and every link is confirmed: the page goes to state 0x11 (lock), then 0xB (gsta sent, waiting to launch)
    start = (a.start or "frames 240\nshot ready\n" + LOBBY_PEEKS +
             "press start until mem:0x55DF4C/1==11 every 300 tries 30\nmark start\nshot started\n"
             "wait screen!=+0x3810 timeout 3600\n").replace("\\n", "\n")
    join = (a.join or "press a until screenchanged every 120 tries 4\nwait phase=5\nframes 60\nshot joined1\n"
            "press a until screen=+0x3810 every 120 tries 6\nwait phase=5\nshot joined\nmark joined\n"
            f"wait mem:{NUM_PLAYERS}>={n} timeout 3600\nmark players\npeek {NUM_PLAYERS}\nframes 300\nshot bwait\n"
            + LOBBY_PEEKS).replace("\\n", "\n")
    script_a = open(a.script_a, encoding="utf-8").read() if a.script_a else \
        SCRIPT_A.format(np=NUM_PLAYERS, n=n, start=start) + races(True)
    script_b = open(a.script_b, encoding="utf-8").read() if a.script_b else SCRIPT_B.format(join=join) + races(False)

    if a.crash_party:
        if a.races != 1 or a.script_a or a.script_b:
            raise SystemExit("onlinetest: --crash-party goes without --races and --script-a / -b")
        create = CREATE.replace("press a until screen=+0x4CEC", PARTY_OPTIONS + "press a until screen=+0x4CEC")
        script_a = (TO_ROOM + create + SCRIPT_A[len(TO_ROOM + CREATE):]).format(np=NUM_PLAYERS, n=n, start=start)
        joiners = [party_player(i) for i in range(n - 1)]
        # id, m_dropped, m_inGame, m_race, m_car of each joiner
        fields = "".join(f"peek 0x{p + 8:X}/4\npeek 0x{p + 0x4D8C:X}/1\npeek 0x{p + 0x5D4:X}/1\n"
                         f"peek 0x{p + 0x6F0:X}/4\npeek 0x{p + 0x6F4:X}/4\n" for p in joiners)
        pins = "".join(f"pin 0x{p + 0x4D8C:X}/1 0\n" for p in joiners) if a.owner_waits else ""
        script_a += PARTY_ROUND1 + PARTY_ORDER.format(
            players=fields, pins=pins, extra=a.after_order.replace("\\n", "\n")) + PARTY_ROUND2
        script_b = SCRIPT_B.format(join=join) + PARTY_ROUND1 + PARTY_ROUND2

    if joint:
        options = PARTY_OPTIONS.replace("cursor 0x564FE4/4 4 right left", f"cursor 0x564FE4/4 {JOINT[joint]['mode']} left right")
        create = CREATE.replace("press a until screen=+0xB570", LIMIT_TWO + "press a until screen=+0xB570") \
            .replace("press a until screen=+0x4CEC", options + "press a until screen=+0x4CEC")
        force = a.force.replace("\\n", "\n")
        part_a, part_b = joint_scripts(joint, a.order_delay, force + "\n" if force else "")
        script_a = (TO_ROOM + create + SCRIPT_A[len(TO_ROOM + CREATE):]).format(np=NUM_PLAYERS, n=n, start=start) + part_a
        script_b = SCRIPT_B.format(join=join) + part_b

    port = free_port()
    lobby_log = os.path.join(out, "lobby.log")
    srv_out = open(lobby_log, "wb")
    server = subprocess.Popen([SERVER, "--bind", "127.0.0.1", "--port", str(port), "--log-level", "debug"]
                              + (["--turn", "1"] if a.nat == "relay" else []) + a.server_arg,
                              stdout=srv_out, stderr=subprocess.STDOUT)
    print(f"onlinetest: server on 127.0.0.1:{port} (pid {server.pid}), runs in {out}")
    ofs = [int(x) for x in a.port_offsets.split(",")] if a.port_offsets else [40000 + 10 * i for i in range(n)]
    if len(ofs) < n:
        raise SystemExit(f"onlinetest: --port-offsets needs {n} values")
    common = {"B3_LOBBY": f"127.0.0.1:{port}", "B3_AUDIO": "null", "B3_FRAMES": str(200000 * a.races),
              "B3_ONLINE_NETLOG": str(a.netlog), "B3_ONLINE_NAT": a.nat}
    common.update(kv.split("=", 1) for kv in a.env)
    insts = []
    for i in range(n):
        env = dict(common, B3_ONLINE_PORTOFS=str(ofs[i]))
        if a.nat == "relay":
            # on6: each instance's ICE agents on a loopback address of their own: the TURN server's permissions
            # are per IP address, so on one PC only distinct addresses keep the direct path closed
            env["B3_ONLINE_NAT_BIND"] = f"127.0.0.{11 + i}"
        if not a.profile_names:
            env["B3_ONLINE_NAME"] = NAMES[i]
        tag = chr(ord("a") + i)
        insts.append(Instance(cfg, tag, NAMES[i], script_a if i == 0 else script_b, os.path.join(out, tag), exe,
                              env, a.timeout))
    A = insts[0]
    try:
        A.thread.start()
        ok = wait_for(lambda: "script log lobby-ready" in A.log(), a.timeout, "A in its game lobby",
                      alive=A.thread.is_alive)
        if ok:
            print("onlinetest: A is waiting in its game; starting B")
        for i in range(1, n):
            if i > 1:
                # the next joiner once the previous one is in the game lobby
                prev = insts[i - 1]
                wait_for(lambda: mark(prev.log(), "joined") is not None, a.timeout,
                         f"{prev.name.upper()} in the game lobby", alive=prev.thread.is_alive)
                print(f"onlinetest: starting {insts[i].name.upper()}")
            insts[i].thread.start()
        killed = False
        if a.kill_b:
            if wait_for(lambda: mark(A.log(), KILL_AT[a.kill_b]) is not None, a.timeout, f"A's mark {KILL_AT[a.kill_b]}",
                        alive=lambda: A.thread.is_alive() and insts[1].thread.is_alive()):
                time.sleep(a.kill_delay)
                killed = insts[1].proc.poll() is None
                insts[1].proc.kill()
                lines = [x for x in A.log().splitlines() if " frame " in x]
                print(f"onlinetest: B killed (alive until then: {killed}); A's log: {lines[-1] if lines else ''}")
        for inst in insts:
            inst.thread.join(a.timeout + 30)
    finally:
        server.terminate()
        try:
            server.wait(10)
        except subprocess.TimeoutExpired:
            server.kill()
        srv_out.close()

    with open(lobby_log, encoding="utf-8", errors="replace") as f:
        lobby = f.read()
    # the names the server must sign the instances in as: their own, or (--profile-names) BURNOUT, BURNOUT2, ...
    want = PROFILE_NAMES[:n] if a.profile_names else NAMES[:n]
    signed = re.findall(r"#\d+ logged in as (\S+) \(user", lobby)
    srv = {f"signin_{chr(ord('a') + i)}": want[i] in signed for i in range(n)}
    srv["created"] = re.search(r"\S+ created game", lobby) is not None
    srv["joined"] = len(re.findall(r"\S+ joined game", lobby)) >= n - 1
    srv["started"] = len(re.findall(r"<- gsta", lobby)) >= a.races
    ms = [check(inst.log(), inst.name, a.race_seconds, a.races, n, a.crash_party) for inst in insts]
    status = [(inst.result or {}).get("status") for inst in insts]
    summary = {"out": out, "server": srv, "signed_in_as": signed, "players": n, "races": a.races}
    for inst, m, st in zip(insts, ms, status):
        summary[inst.name] = m
        summary[inst.name + "_status"] = st
    milestones = {
        "server": all(srv.values()),
        "signin": all(m["signin"] for m in ms),
        "peers": all(m["peer"] and m["udp_rx"] for m in ms),
        "players": all(m["players"] for m in ms),
        "race": all(m["raced"] for m in ms),
        "clean": all(m["no_trap"] and m["done"] for m in ms) and all(st == "PASS" for st in status),
    }
    if joint:
        logs = [inst.log() for inst in insts]
        names_ = ["round1", "crashed1", "results1", "order", "ordered", "round2", "crashed2", "results2"]
        summary["marks"] = {inst.name: [x for x in names_ if mark(log, x) is not None] for inst, log in zip(insts, logs)}
        looked_at = [0] if a.kill_b else [0, 1]
        milestones["race"] = all(mark(logs[i], "results2") is not None for i in looked_at)
        milestones["clean"] = all(ms[i]["no_trap"] and ms[i]["done"] and status[i] == "PASS" for i in looked_at)
        if a.kill_b:
            summary["killed"], milestones["killed"] = a.kill_b, killed
        after = mark(logs[0], "round2") or ""
        cars = re.search(r"script peek 00731F98/4 = \w+ \((\d+)", after, re.I)
        summary["round2_network_cars"] = int(cars.group(1)) if cars else None
        print(f"marks {summary['marks']}\nA's network cars at the start of round 2: {summary['round2_network_cars']}")
        for line in logs[0].splitlines():
            if "script FAIL" in line or "CRASH" in line:
                print(f"A: {line.strip()}")
    if a.crash_party:
        noted, states = check_party(A.log(), n)
        summary["noted"], summary["order_states"] = noted, states
        print(f"A after the order: noted players {noted}, m_state per frame {states}")
    if a.nat != "off":
        # on6: every instance's ICE came up with each other player and carried race datagrams (>= 100 received);
        # nat = relay: through the TURN relay on at least one side of every pair
        def ice_ok(m):
            if len(m["ice_peers"]) < n - 1 or m["ice_rx"] < 100:
                return False
            return a.nat != "relay" or all("relay" in t for t in m["ice_peers"].values())
        milestones["nat"] = all(ice_ok(m) for m in ms)
    if a.profile_names:
        # each instance's CLobbyClient took the server's name (port/src/eaonline/lobbyapi.cpp PortLobbySignedIn)
        milestones["names"] = sorted(m["lobby_name"] for m in ms) == sorted(want)
    summary["milestones"] = milestones
    with open(os.path.join(out, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, indent=1)
    print(f"server: {srv} (signed in as {signed})")
    for inst, m, st in zip(insts, ms, status):
        print(f"{inst.name.upper()} ({st}): {m}")
    for k, v in milestones.items():
        print(f"  {k:8} {'OK' if v else 'FAIL'}")
    ok = all(milestones.values())
    print(f"onlinetest: {'PASS' if ok else 'FAIL'} ({out})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
