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

usage: python tools/onlinetest.py [--exe build/port/deburn3_online.exe] [--out build/onlinetest/<stamp>]
                                  [--race-seconds 30] [--timeout 420] [--keep-server]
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

# The way in, shared by both: XBOX LIVE (main menu cursor 3) > SELECT GAMERTAG (+0x684C) > A signs in > XBOX LIVE
# menu (+0x4BC0: QUICK MATCH, OPTIMATCH, LOBBY SELECT, RECORDS, NEWS) > LOBBY SELECT (+0x7D70) > Room 1 (+0xB100:
# CREATE GAME, JOIN GAME, CHAT, VIEW PLAYERS).
TO_ROOM = """
use newprofile
frames 60
cursor 0x5593A4/2 3 up down
frames 20
press a until screen=+0x684C every 120 tries 4
wait phase=5
frames 60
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

# A: CREATE GAME (+0x4BFC: name, password, rank limit, player limit) > +0xB570 > +0x4CEC > SELECT CAR (+0x2B8) >
# the game lobby (+0x3810, WAITING FOR PLAYERS); then wait for B, start
SCRIPT_A = TO_ROOM + """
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
mark lobby
log lobby-ready
wait mem:{np}>=2 timeout 7200
mark players
peek {np}
shot players
frames 120
{start}
"""

# B: JOIN GAME > the game list > A's game > ...
SCRIPT_B = TO_ROOM + """
press down
frames 20
press a until screenchanged every 120 tries 4
wait phase=5
frames 60
shot list
{join}
"""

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

# the race part, both sides: the race task, then race-seconds of race clock (RT held)
RACE = """
wait task=online racestep>=1 timeout 9000
mark race
log task-at-race
hold rt 0
wait racestep>={steps} timeout {timeout}
mark raced
shot race
release all
"""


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
        self.scene = {"name": name, "script": script, "hdd": "", "env": {}, "pads": 1, "timeout_s": timeout}
        self.cfg, self.exe, self.env = cfg, exe, env
        self.result = None
        self.thread = threading.Thread(target=self.run, daemon=True)

    def run(self):
        try:
            self.result = porttest.run_port(self.cfg, self.scene, self.rundir, self.exe, extra_env=self.env,
                                            real_clock=True)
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


def check(log, name, race_seconds):
    """Milestones of one instance from its err.log."""
    m = {}
    m["signin"] = "deburn3: online: signed in" in log
    m["peer"] = re.search(r"deburn3: online: peer '[^']*' at [\d.]+: its race port \d+ is UDP \d+", log) is not None
    m["udp_rx"] = "deburn3: online: udp received" in log
    pk = re.findall(r"script peek 005729A8/4 = \w+ \((\d+)", log, re.I)
    m["players2"] = any(int(x) >= 2 for x in pk) or "script mark players" in log
    m["race"] = "script mark race" in log
    times = [float(t) for t in RX_STATE_TIME.findall(log.split("script mark race", 1)[1])] \
        if m["race"] else []
    m["race_clock"] = round(max(times) - min(times), 2) if len(times) > 1 else 0.0
    m["raced"] = "script mark raced" in log and m["race_clock"] >= race_seconds * 0.9
    m["no_trap"] = "TRAP" not in log and "CRASH" not in log
    m["done"] = "deburn3: script done" in log
    return m


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    # one fixed name for every online test build (each new exe name asks for a Windows Firewall approval)
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "port", "deburn3_online.exe"))
    ap.add_argument("--out", default=None)
    ap.add_argument("--race-seconds", type=int, default=30)
    ap.add_argument("--timeout", type=int, default=420, help="wall-clock seconds per instance")
    ap.add_argument("--port-offsets", default="40000,40010", help="UDP port offsets of A and B")
    ap.add_argument("--script-a", help="replace A's script (a file)")
    ap.add_argument("--script-b", help="replace B's script (a file)")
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

    steps = a.race_seconds * 60
    race = RACE.format(steps=steps, timeout=steps + 3600)
    # START (the pad's START = the lobby input's +0x7C: UpdateLaunchGame 0xA1560) is taken once every player's car is
    # valid and every link is confirmed: the page goes to state 0x11 (lock), then 0xB (gsta sent, waiting to launch)
    start = (a.start or "frames 240\nshot ready\n" + LOBBY_PEEKS +
             "press start until mem:0x55DF4C/1==11 every 300 tries 10\nmark start\nshot started\n"
             "wait screen!=+0x3810 timeout 3600").replace("\\n", "\n")
    join = (a.join or "press a until screenchanged every 120 tries 4\nwait phase=5\nframes 60\nshot joined1\n"
            "press a until screen=+0x3810 every 120 tries 6\nwait phase=5\nshot joined\n"
            f"wait mem:{NUM_PLAYERS}>=2 timeout 3600\nmark players\npeek {NUM_PLAYERS}\nframes 300\nshot bwait\n"
            + LOBBY_PEEKS).replace("\\n", "\n")
    script_a = open(a.script_a, encoding="utf-8").read() if a.script_a else \
        SCRIPT_A.format(np=NUM_PLAYERS, start=start) + race
    script_b = open(a.script_b, encoding="utf-8").read() if a.script_b else SCRIPT_B.format(join=join) + race

    port = free_port()
    lobby_log = os.path.join(out, "lobby.log")
    srv_out = open(lobby_log, "wb")
    server = subprocess.Popen([SERVER, "--bind", "127.0.0.1", "--port", str(port), "--log-level", "debug"],
                              stdout=srv_out, stderr=subprocess.STDOUT)
    print(f"onlinetest: server on 127.0.0.1:{port} (pid {server.pid}), runs in {out}")
    ofs = [int(x) for x in a.port_offsets.split(",")]
    common = {"B3_LOBBY": f"127.0.0.1:{port}", "B3_AUDIO": "null", "B3_FRAMES": "200000",
              "B3_ONLINE_NETLOG": str(a.netlog)}
    common.update(kv.split("=", 1) for kv in a.env)
    A = Instance(cfg, "a", "Alpha", script_a, os.path.join(out, "a"), exe,
                 dict(common, B3_ONLINE_NAME="Alpha", B3_ONLINE_PORTOFS=str(ofs[0])), a.timeout)
    B = Instance(cfg, "b", "Bravo", script_b, os.path.join(out, "b"), exe,
                 dict(common, B3_ONLINE_NAME="Bravo", B3_ONLINE_PORTOFS=str(ofs[1])), a.timeout)
    try:
        A.thread.start()
        ok = wait_for(lambda: "script log lobby-ready" in A.log(), a.timeout, "A in its game lobby",
                      alive=A.thread.is_alive)
        if ok:
            print("onlinetest: A is waiting in its game; starting B")
        B.thread.start()
        A.thread.join(a.timeout + 30)
        B.thread.join(a.timeout + 30)
    finally:
        server.terminate()
        try:
            server.wait(10)
        except subprocess.TimeoutExpired:
            server.kill()
        srv_out.close()

    with open(lobby_log, encoding="utf-8", errors="replace") as f:
        lobby = f.read()
    srv = {
        "signin_a": "logged in as Alpha" in lobby,
        "signin_b": "logged in as Bravo" in lobby,
        "created": re.search(r"Alpha created game", lobby) is not None,
        "joined": re.search(r"Bravo joined", lobby) is not None or re.search(r"<- gjoi", lobby) is not None,
        "started": re.search(r"<- gsta", lobby) is not None,
    }
    ma = check(A.log(), "a", a.race_seconds)
    mb = check(B.log(), "b", a.race_seconds)
    summary = {"out": out, "server": srv, "a": ma, "b": mb,
               "a_status": (A.result or {}).get("status"), "b_status": (B.result or {}).get("status")}
    milestones = {
        "server": all(srv.values()),
        "signin": ma["signin"] and mb["signin"],
        "peers": ma["peer"] and mb["peer"] and ma["udp_rx"] and mb["udp_rx"],
        "players": ma["players2"] and mb["players2"],
        "race": ma["raced"] and mb["raced"],
        "clean": ma["no_trap"] and mb["no_trap"] and ma["done"] and mb["done"]
                 and summary["a_status"] == "PASS" and summary["b_status"] == "PASS",
    }
    summary["milestones"] = milestones
    with open(os.path.join(out, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, indent=1)
    print(f"server: {srv}")
    print(f"A ({summary['a_status']}): {ma}")
    print(f"B ({summary['b_status']}): {mb}")
    for k, v in milestones.items():
        print(f"  {k:8} {'OK' if v else 'FAIL'}")
    ok = all(milestones.values())
    print(f"onlinetest: {'PASS' if ok else 'FAIL'} ({out})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
