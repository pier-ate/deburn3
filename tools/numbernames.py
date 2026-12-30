"""Writes the names of the shared lists of constants in the place of bare numbers, and reads and makes the game's 64-bit ids.

usage: python tools/numbernames.py [path ..]          # what would change, and the numbers at such places that have no name yet; default src include port/src
       python tools/numbernames.py --apply [path ..]
       python tools/numbernames.py --check REV [path ..]   # the proof: the files are those of REV but for names in the place of their own numbers
       python tools/numbernames.py --id 0xB701A7E2A9E00000 KBMOVE ..    # an id's name, a name's id

The lists: TEXT_ core/textids.h, SOUND_ audio/soundids.h, CAMSTATE_ race/playerflow.h, MCSTATE_ gamemodes/savestate.h, STATEID_NONE cg1/statemachine.h,
kMenuState.. frontend/menustates.h, CFeFade::PHASE_ frontend/fefade.h, GAMEMODE_ SINGLE_ MULTI_ EVENTSTATE_ OFFLINETYPE_ ONLINETYPE_ GAMESTATE_ game/gamemodes.h,
DRIVERKIND_ vehicle/driverkind.h, NETMSGTYPE_ net/netmsg.h, CB3BackgroundComponent::STYLE_ frontend/widgetmgr.h. The names and numbers are read from these
headers.

A number is replaced only where its meaning is certain:
  - a text: strings[N] and strings[N / 4] (a byte offset), a large number inside another index of strings; the arguments in TEXT_ARGS; what is put into or
    compared with a variable that is a text number by its name (TEXT_VARS) or is `int text` / `int title`; what a function named ..TextId.. returns; TEXT_TABLES;
  - an id: its 64 bits, anywhere but in a constant of its own (`const CgsID kX = ..`), which is data of the game with a place of its own;
  - what is put into, compared with or a `case` for one of MEMBERS;
  - the style of the menus' background: Open(N) and Start(N), m_style and FeFaderBegin(.., N), of m_background or of a parameter or local that is declared as a
    CB3BackgroundComponent & or *, to the end of its block. Other widgets have an Open and a Start with a number too.
Everything else is for a reader to decide: `phase`, a copy of m_phase, is not touched.

--apply and --check compare old and new token by token, with each name turned back into its number (and N / 4 worked out): a difference stops the run
before a file is written. Tests: tools/test_numbernames.py."""
import collections
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import srctext  # noqa: E402

ALPHABET = " -/0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_"
NUMBER = re.compile(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?![\w.])")
ID = re.compile(r"(?<!\w)0x([0-9A-Fa-f]{8,16})(?:ui64|ULL)\b")

# function -> which of its arguments are text numbers
TEXT_ARGS = {"BarText": [0], "RowText": [0], "GoalBankText": [0], "FormatTextNumber": [1], "FillBoardCell": [2], "InitChoice": [0], "InitAction": [0], "InitYesNo": [0],
             "m_error.Show": [0, 1], "m_playVideo.Show": [0], "ShowCaption": [2], "OpenTextId": [0], "ShowEmailPromptId": [0], "PromptsFlagBox": [1], "FeRowPromptText": [4],
             "SetAllowableCharacters": [0], "FeGoalRow": [3], "AddUnlockRow": [1, 2], "BadEntry": [1], "OnlineAddItem": [1], "AddItemInline": [3], "FeSummaryRow": [2],
             "StoreEntryHere": [1], "SetPromptBar": [0], "AddCountingRow": [4], "FeRowCarItem": [5], "StartStep": [2]}
TEXT_VARS = r"(?:\w*[tT]extId|(?:m_)?titleId|headingId|captionId|nameId|descId|g_flowFilm\.heading|m_acceptText|\w+CaptionId)"
TEXT_TABLES = ("g_onlineRowTexts|g_raceTypeTextIds|g_categoryTextIds|g_fe_modeTextIds|g_fe_limitTextIds|s_captionIds|g_statNameIds|kRowChoices[012]|kUnlockedTitles|kSeriesTitles|kUnlockedHelps|"
               "g_buttonTextIds|kRankText|kRankGainText|kRowString|g_awardNames|s_genderTexts|kRankLimitTextIds|g_joinGameCarClassTexts|g_onlineColCaptions|g_rankingsCaptionIds|"
               "g_onOffTextIds|g_manualAutomaticTextIds|kBoardHeadingTexts|kModeTextIds|kThirdTextIds|kFourthTextIds|g_soundMenuTexts|g_songChoiceTextIds|g_tourCompletedTexts")
# what is compared -> the prefix of its names; the class name goes in front of the names of a class
MEMBERS = [(r"g_frontEndShared\.m_phase", "PHASE_", "CFrontEndShared::"),
           (r"[\w>.()\[\]-]*\bm_driverKind", "DRIVERKIND_", ""),
           (r"[\w>.()-]*\bGetOfflineGameModeType\(\)", "OFFLINETYPE_", ""), (r"[\w>.()-]*\bGetOnlineGameModeType\(\)", "ONLINETYPE_", ""),
           (r"g_game\.(?:mode|state)", "GAMESTATE_", ""),
           (r"g_gameMode|g_eventRequest\.m_mode", "GAMEMODE_", ""), (r"g_gameSubMode|(?:g_eventRequest\.|\w+->)?m_rules\[0\]", "SINGLE_", ""),
           (r"g_twoPlayerMode|(?:g_eventRequest\.|\w+->)?m_rules\[[12]\]", "MULTI_", ""), (r"g_eventState|g_eventRequest\.m_state", "EVENTSTATE_", "")]
HEADERS = ["core/textids.h", "audio/soundids.h", "race/playerflow.h", "gamemodes/savestate.h", "cg1/statemachine.h", "frontend/menustates.h", "frontend/fefade.h", "game/gamemodes.h",
           "vehicle/driverkind.h", "net/netmsg.h", "frontend/widgetmgr.h"]
NAMES = re.compile(r"\b(TEXT_|SOUND_|CAMSTATE_|MCSTATE_|STATEID_|kMenuState|PHASE_|GAMEMODE_|SINGLE_|MULTI_|EVENTSTATE_|OFFLINETYPE_|ONLINETYPE_|GAMESTATE_|DRIVERKIND_|NETMSGTYPE_|"
                   r"STYLE_)\w+")
BACKGROUND = "CB3BackgroundComponent"
ONLY_CLASS = {"frontend/widgetmgr.h": BACKGROUND}       # of this header only the lists inside this class
SCOPES = {"PHASE_": "CFrontEndShared", "STYLE_": BACKGROUND}
SKIP = ("/eaonline/", "/renderware/")


def id_name(value):
    s = ""
    for _ in range(12):
        value, d = divmod(value, 40)
        s = ALPHABET[d] + s
    return s


def name_id(name):
    value = 0
    for c in name.upper().ljust(12):
        value = value * 40 + ALPHABET.index(c)
    return value


def constants(texts):
    """name -> number of the lists in the texts of the headers: enumerators (with a value, or one more than the one before), macros and constants"""
    out = {}
    for t in texts:
        t = srctext.code(t)
        for m in re.finditer(r"^\s*#define\s+(\w+)\s+(0x[0-9A-Fa-f]+|\d+)(?:ui64)?\s*$|^const unsigned __int64 (\w+) = (0x[0-9A-Fa-f]+)ui64;", t, re.M):
            out[m[1] or m[3]] = int(m[2] or m[4], 0)
        for m in re.finditer(r"\benum\b[^;{}]*\{([^{}]*)\}", t):
            value = -1
            for item in m[1].split(","):
                k = re.fullmatch(r"\s*(\w+)\s*(?:=\s*(-?\w+))?\s*", item)
                if not k:
                    continue
                try:
                    value = int(k[2], 0) if k[2] else value + 1
                except ValueError:
                    value = out.get(k[2], -999)
                out[k[1]] = value
    return {k: v for k, v in out.items() if NAMES.fullmatch(k)}


def blank(t):
    """the text with every comment, string and #define of a list replaced by spaces: the places stay"""
    def spaces(s):
        return re.sub(r"[^\n]", " ", s)
    out, p = [], 0
    for c in srctext.comments(t):
        out += [t[p:c.start], spaces(c.text)]
        p = c.end
    t = "".join(out) + t[p:]
    return re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '"' + " " * (len(m[0]) - 2) + '"', t)


def closing(t, i):
    """the place behind the bracket that closes the one at i"""
    depth = 0
    for j in range(i, len(t)):
        if t[j] in "([{":
            depth += 1
        elif t[j] in ")]}":
            depth -= 1
            if not depth:
                return j + 1
    return len(t)


def arguments(t, i):
    """[(start, end)] of the arguments of the call whose bracket is at i"""
    end, out, depth, start = closing(t, i) - 1, [], 0, i + 1
    for j in range(i + 1, end):
        if t[j] in "([{":
            depth += 1
        elif t[j] in ")]}":
            depth -= 1
        elif t[j] == "," and not depth:
            out.append((start, j))
            start = j + 1
    return out + [(start, end)]


def flat(t, a, b):
    """the places in t[a:b] that are in no bracket of an index or a call; a bracket that only groups is looked into"""
    ok, stack = [], []
    for i in range(a, b):
        if t[i] in "([":
            stack.append(t[i] == "[" or bool(re.search(r"\w\s*$", t[max(a, i - 40):i])))
        elif t[i] in ")]":
            stack = stack[:-1]
        ok.append(not any(stack))
    return ok


class Lists:
    def __init__(self, names):
        self.names, self.by = names, collections.defaultdict(dict)
        for k, v in names.items():
            self.by[NAMES.match(k)[1]].setdefault(v, k)
        self.ids = {}
        for prefix in ("STATEID_", "kMenuState", "MCSTATE_", "CAMSTATE_", "SOUND_"):
            for v, k in self.by[prefix].items():
                self.ids[v] = k


def header_of(name):
    return next((h for p, h in (("TEXT_", "core/textids.h"), ("SOUND_", "audio/soundids.h"), ("CAMSTATE_", "race/playerflow.h"), ("MCSTATE_", "gamemodes/savestate.h"),
                                ("STATEID_", "cg1/statemachine.h"), ("kMenuState", "frontend/menustates.h"), ("PHASE_", "frontend/fefade.h"),
                                ("DRIVERKIND_", "vehicle/driverkind.h"), ("NETMSGTYPE_", "net/netmsg.h"),
                                ("STYLE_", "frontend/widgetmgr.h")) if name.startswith(p)), "game/gamemodes.h")


def backgrounds(b):
    """[(name, start, end)]: where in the blanked text a name is a CB3BackgroundComponent"""
    out = [("m_background", 0, len(b))]
    for m in re.finditer(r"\b%s\s*[&*]\s*(\w+)\s*([=,);])" % BACKGROUND, b):
        a = m.end()
        if m[2] in ",)":                        # a parameter: the body of the function, if there is one
            k = re.compile(r"[^;{}]*\{").match(b, a)
            if k:
                out.append((m[1], k.end(), closing(b, k.end() - 1)))
            continue
        depth, e = 0, a
        while e < len(b) and depth >= 0:
            depth += (b[e] == "{") - (b[e] == "}")
            e += 1
        out.append((m[1], a, e))
    return out


def rewrite(t, lists, visible=lambda header: 0):
    """-> (new text, Counter of kinds, Counter of the numbers at certain places without a name). visible(header): from which place on the file has it, or None"""
    b, edits, done, missing = blank(t), {}, collections.Counter(), collections.Counter()

    def put(a, e, name, kind):
        h = header_of(name.split("::")[-1])
        if visible(h) is None or visible(h) > a:
            missing["%s, but %s is not included in front of it" % (name, h)] += 1
        elif a not in edits:
            edits[a] = (e, name)
            done[kind] += 1

    def text(a, e, floor, kind):
        ok = flat(b, a, e)
        for m in NUMBER.finditer(b, a, e):
            v = int(m[1], 0)
            if not ok[m.start() - a] or v < floor or b[m.end():e].lstrip().startswith("?"):
                continue
            if re.search(r"(==|!=|<=?|>=?|&|\*|/|<<|>>)\s*$", b[a:m.start()]) or re.match(r"\s*(==|!=|<|>|&|\*|/)", b[m.end():e]):
                continue
            name = lists.by["TEXT_"].get(v)
            if name:
                put(m.start(1), m.end(1), name, kind)
            elif v < 0x1000:                # the bank has 0xF91 texts
                missing["text 0x%03X" % v] += 1

    for m in re.finditer(r"\bstrings\s*\[", b):
        a, e = m.end(), closing(b, m.end() - 1) - 1
        k = re.fullmatch(r"(\s*)(0x[0-9A-Fa-f]+|\d+)(\s*/\s*4)?(\s*)", b[a:e])
        if k:
            v = int(k[2], 0)
            if k[3] and v % 4:
                continue
            v = v // 4 if k[3] else v
            name = lists.by["TEXT_"].get(v)
            if name:
                put(a + len(k[1]), e - len(k[4]), name, "text in strings[]")
            else:
                missing["text 0x%03X" % v] += 1
        else:
            text(a, e, 0x40, "text in strings[]")
    for f, which in TEXT_ARGS.items():
        for m in re.finditer(r"(?<![\w:])" + re.escape(f) + r"\s*\(", b):
            args = arguments(b, m.end() - 1)
            for i in which:
                if i < len(args) and not re.match(r"\s*(?:const\s+)?\w+\s+\*?\w+\s*$", b[slice(*args[i])]):
                    text(*args[i], 0 if f in ("OnlineAddItem", "AddItemInline", "StoreEntryHere", "InitAction") else 0x40, "text argument")
    own = [v for v in ("text", "title") if re.search(r"\bint\s+%s\b" % v, b) and not re.search(r"\*\s*%s\b\s*[=;,)]" % v, b)]
    for m in re.finditer(r"(?<![\w.>])(?:[\w.\[\]]+(?:->|\.))*(?:" + "|".join([TEXT_VARS] + own) + r")\s*(==|!=|=)", b):
        e = m.end()
        stop, depth = e, 0
        while stop < len(b) and not (b[stop] in ";{" or (b[stop] in "),&|" and not depth)):
            depth += (b[stop] in "([") - (b[stop] in ")]")
            stop += 1
        text(e, stop, 0x40, "text variable")
    for m in re.finditer(r"^[\w][\w:* ]*\b\w*(?:TextId|ErrorText)\w*\s*\([^;{}]*\)\s*(?:const\s*)?\{", b, re.M):
        for r in re.finditer(r"\breturn\b", b[m.end():closing(b, m.end() - 1)]):
            a = m.end() + r.end()
            text(a, b.index(";", a), 0x10, "text returned")
    for m in re.finditer(r"\b(?:" + TEXT_TABLES + r")\s*\[[^;={}]*=\s*\{", b):
        for n in NUMBER.finditer(b, m.end(), closing(b, m.end() - 1)):
            v = int(n[1], 0)
            if v >= 0x40:
                name = lists.by["TEXT_"].get(v)
                if name:
                    put(n.start(1), n.end(1), name, "text table")
                else:
                    missing["text 0x%03X" % v] += 1

    line_of = lambda i: b[b.rfind("\n", 0, i) + 1:i]
    for m in ID.finditer(b):
        v = int(m[1], 16)
        if not v or re.search(r"\bconst\s+(?:CgsID|unsigned\s+__int64)\s+\w+\s*=\s*$|#define\s+\w+\s+$", line_of(m.start())):
            continue
        if v in lists.ids:
            put(m.start(), m.end(), lists.ids[v], "id " + NAMES.match(lists.ids[v])[1])

    for left, prefix, scope in MEMBERS:
        names = lists.by[prefix]
        found = [(m.start(2), m.end(2)) for m in re.finditer(r"(?<![\w.>])(?:" + left + r")\s*(==|!=|=)\s*(0x[0-9A-Fa-f]+|\d+)(?![\w.])", b)]
        for m in re.finditer(r"\bswitch\s*\(\s*(?:" + left + r")\s*\)\s*\{", b):
            a, e, depth = m.end(), closing(b, m.end() - 1), 0
            for x in re.finditer(r"[{}]|\bcase\s+(0x[0-9A-Fa-f]+|\d+)\s*:", b[a:e]):
                if x[0] in "{}":
                    depth += 1 if x[0] == "{" else -1
                elif not depth:
                    found.append((a + x.start(1), a + x.end(1)))
        for a, e in found:
            v = int(b[a:e], 0)
            if v in names:
                put(a, e, scope + names[v], prefix)
            else:
                missing["%s%d" % (prefix, v)] += 1
    for m in re.finditer(r"\b(?:Un)?RegisterMessageType\s*\(", b):
        a, e = (arguments(b, m.end() - 1) + [(0, 0)] * 2)[1]
        k = re.fullmatch(r"\s*(0x[0-9A-Fa-f]+|\d+)\s*", b[a:e])
        if k and int(k[1], 0) in lists.by["NETMSGTYPE_"]:
            put(a + k.start(1), a + k.end(1), lists.by["NETMSGTYPE_"][int(k[1], 0)], "NETMSGTYPE_")
    for name, a, e in backgrounds(b):
        for m in re.compile(r"\b%s\s*(?:(?:\.|->)\s*(?:(?:Open|Start)\s*\(|m_style\s*(?:==|!=|=))|,)\s*(0x[0-9A-Fa-f]+|\d+)(?![\w.])" % name).finditer(b, a, e):
            v = int(m[1], 0)
            if re.match(r"\w+\s*,", m[0]) and not re.search(r"\bFeFaderBegin\s*\([^();]*$", b[max(0, m.start() - 80):m.start()]):
                continue
            if v in lists.by["STYLE_"]:
                put(m.start(1), m.end(1), BACKGROUND + "::" + lists.by["STYLE_"][v], "STYLE_")
            else:
                missing["STYLE_%d" % v] += 1

    out, p = [], 0
    for a in sorted(edits):
        out += [t[p:a], edits[a][1]]
        p = edits[a][0]
    return "".join(out) + t[p:], done, missing


TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?:\d|\.\d)[\w.]*(?:(?<=[eE])[+-]\w*)?|\w+|::|\S')


def tokens(t, names):
    """the tokens of the code, each listed name as its number and `strings[N / 4]` worked out"""
    out = []
    for x in TOKEN.findall(srctext.code(t)):
        if x in names:
            if out[-1:] == ["::"] and out[-2:-1] == [SCOPES.get(NAMES.match(x)[1])]:
                del out[-2:]
            x = str(names[x])
        elif re.fullmatch(r"0[xX][0-9A-Fa-f]+(?:ui64|ULL)?|\d+", x):
            x = str(int(re.sub(r"ui64|ULL", "", x), 0) if not re.fullmatch(r"0\d+", x) else int(x, 8))
        out.append(x)
        if x == "]" and out[-6:-4] == ["strings", "["] and out[-3:] == ["/", "4", "]"] and out[-4].isdigit():
            out[-4:] = [str(int(out[-4]) // 4), "]"]
    return out


def same(old, new, names):
    """None, or the first place where the two texts are not the same code"""
    if [c.text for c in srctext.comments(old)] != [c.text for c in srctext.comments(new)]:
        return "a comment differs"
    a, b = tokens(old, names), tokens(new, names)
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return "%s <> %s" % (" ".join(a[max(0, i - 6):i + 3]), " ".join(b[max(0, i - 6):i + 3]))
    return None if len(a) == len(b) else "one is longer"


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        return f.read()


def read_lists():
    """the texts of HEADERS, the ones of ONLY_CLASS cut down to that class"""
    for h in HEADERS:
        t = read(os.path.join("include", h))
        if h in ONLY_CLASS:
            t = blank(t)
            m = re.search(r"\bclass\s+%s\b[^;{]*\{" % ONLY_CLASS[h], t)
            t = t[m.start():closing(t, m.end() - 1)]
        yield t


def sources(paths):
    for p in paths or ["src", "include", "port/src"]:
        if os.path.isfile(p):
            yield p.replace("\\", "/")
        for d, _, fs in os.walk(p):
            for f in sorted(fs):
                q = os.path.join(d, f).replace("\\", "/")
                if f.endswith((".cpp", ".h", ".inc")) and not any(s in "/" + q for s in SKIP):
                    yield q


def includer(root="include"):
    """visible(path) -> a function that gives the place of the first #include that brings a header into the file, or None"""
    memo = {}

    def headers(path):
        if path not in memo:
            memo[path] = {}
            got = {}
            if os.path.exists(path):
                t = read(path)
                depth = -1 if re.search(r"^\s*#\s*ifndef\s+(\w+)\s*\n\s*#\s*define\s+\1\s*$", t, re.M) else 0
                for m in re.finditer(r'^\s*#\s*(?:(if)|(endif)|include\s+"([^"]+)")', t, re.M):
                    depth += bool(m[1]) - bool(m[2])
                    if m[3] and depth <= 0:             # not one that only some files get (screenmgr.h's screenclasses.h)
                        for h in [m[3], *headers(os.path.join(root, m[3]))]:
                            got.setdefault(h, m.end())
            memo[path] = got
        return memo[path]
    return lambda path: headers(path).get


def early(t, names, visible):
    """the listed names that stand in front of the #include they need"""
    return [m[0] for m in re.finditer(r"\w+", blank(t)) if m[0] in names and (visible(header_of(m[0])) is None or visible(header_of(m[0])) > m.start())]


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    args = sys.argv[1:]
    if not args or args[0] in ("-h", "--help"):
        if args:
            print(__doc__)
            return 0
    if args and args[0] == "--id":
        for x in args[1:]:
            print(f"0x{int(x, 16):016X}  {id_name(int(x, 16)).rstrip()}" if x.lower().startswith("0x") else f"0x{name_id(x):016X}  {x.upper()}")
        return 0
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    names = constants(read_lists())
    lists, visible = Lists(names), includer()
    listfiles = {"include/" + h for h in HEADERS}
    if args and args[0] == "--check":
        rev, bad, n = args[1], 0, 0
        r = subprocess.run(["git", "diff", "--name-only", rev, "--", *(args[2:] or ["src", "include", "port/src"])], capture_output=True, text=True, timeout=120)
        for p in r.stdout.split():
            old = subprocess.run(["git", "show", f"{rev}:{p}"], capture_output=True, encoding="utf-8", timeout=120)
            if old.returncode or not os.path.exists(p):
                print(f"NEW/GONE {p}")
                continue
            n += 1
            if p not in listfiles and early(read(p), names, visible(p)):
                print(f"EARLY    {p}: {' '.join(early(read(p), names, visible(p)))[:150]}")
            why = same(old.stdout.replace("\r\n", "\n"), read(p).replace("\r\n", "\n"), names)
            if why:
                bad += 1
                print(f"OTHER    {p}: {why}")
        print(f"{n} files compared, {bad} differ by more than names")
        return 1 if bad else 0
    write = "--apply" in args
    done, missing, changed = collections.Counter(), collections.Counter(), 0
    for p in sources([a for a in args if not a.startswith("--")]):
        if p in listfiles:
            continue
        old = read(p)
        new, d, m = rewrite(old, lists, visible(p))
        missing += m
        if new == old:
            continue
        why = same(old, new, names)
        if why:
            sys.exit(f"{p}: not the same code: {why}")
        done += d
        changed += 1
        if write:
            with open(p, "w", encoding="utf-8", newline="") as f:
                f.write(new)
        else:
            print(f"{p}: {sum(d.values())}")
    print(f"\n{'replaced' if write else 'would replace'} {sum(done.values())} numbers in {changed} files")
    for k, n in done.most_common():
        print(f"  {n:5} {k}")
    if missing:
        print("without a name:")
        for k, n in sorted(missing.items()):
            print(f"  {n:5} {k}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
