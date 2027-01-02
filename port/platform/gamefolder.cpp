// PC port: the game folder and where the port keeps its files (port/include/port/gamefolder.h;
// docs/research/pc-port.md "Game folder"). On SDL3; Windows and Linux differ in Join, UserFolder and PortCacheDir.
#include <port/gamefolder.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

namespace {

std::string Join(const std::string &a, const char *b)
{
#ifdef PORT_LINUX
    return a + "/" + b;
#else
    return a + "\\" + b;
#endif
}

// where the port keeps its files when the game folder is not to hold them; "" = nowhere
std::string UserFolder()
{
#ifdef PORT_LINUX
    char *base = SDL_GetPrefPath(NULL, "deburn3");      // $XDG_DATA_HOME, else ~/.local/share; made when it is not there
    std::string d = base ? base : "";
    SDL_free(base);
    while (d.size() > 1 && d.back() == '/')
        d.pop_back();
    return d;
#else
    const char *base = SDL_GetUserFolder(SDL_FOLDER_SAVEDGAMES);    // with a trailing separator
    std::string d = base ? std::string(base) + "deburn3" : std::string();
    return base && SDL_CreateDirectory(d.c_str()) ? d : std::string();      // also true when it is there already
#endif
}

bool Exists(const std::string &p, bool wantDir)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(p.c_str(), &info))
        return false;
    return wantDir ? info.type == SDL_PATHTYPE_DIRECTORY : info.type == SDL_PATHTYPE_FILE;
}

const char *Env(const char *name)
{
    const char *v = getenv(name);
    return v && *v ? v : NULL;
}

// a folder: the environment, else the first existing candidate, else the default
const char *Pick(const char *env, std::initializer_list<std::string> candidates, const std::string &def, std::string &store)
{
    if (const char *e = Env(env))
        return e;
    for (const std::string &c : candidates)
        if (Exists(c, true)) {
            store = c;
            return store.c_str();
        }
    store = def;
    return store.c_str();
}

// does this folder hold saves or settings already?
bool HasData(const std::string &dir)
{
    return Exists(Join(dir, "saves"), true) || Exists(Join(dir, "hdd"), true) || Exists(Join(dir, "deburn3.ini"), false) ||
           Exists(Join(dir, "b3port.ini"), false);
}

} // namespace

const char *PortGameFolder()
{
    static std::string s_dir;
    static bool s_done;
    if (!s_done) {
        s_done = true;
#if defined(__EMSCRIPTEN__)
        // the web build (docs/research/pc-port-web.md): no executable folder; $B3_GAMEFOLDER, else the working
        // directory (Node.js: the host's, through NODERAWFS)
        const char *base = getenv("B3_GAMEFOLDER");
        if (!base || !*base)
            base = ".";
#else
        const char *base = SDL_GetBasePath();   // the executable's folder, with a trailing separator
#endif
        s_dir = base && *base ? base : ".";
        while (s_dir.size() > 1 && (s_dir.back() == '\\' || s_dir.back() == '/'))
            s_dir.pop_back();
        fprintf(stderr, "deburn3: game folder %s\n", s_dir.c_str());
    }
    return s_dir.c_str();
}

const char *PortDataFolder()
{
    static std::string s_dir;
    if (s_dir.empty()) {
        std::string g = PortGameFolder();
        s_dir = g;
#if !defined(__EMSCRIPTEN__)
        if (const char *e = Env("B3_DATA")) {
            SDL_CreateDirectory(e);
            s_dir = e;
        } else if (!Exists(Join(g, "portable.txt"), false) && !HasData(g)) {
            if (HasData(".")) {
                s_dir = ".";
            } else {
                std::string d = UserFolder();
                if (!d.empty())
                    s_dir = d;
            }
        }
#endif
    }
    return s_dir.c_str();
}

namespace {

// a `[game] iso = name` line of deburn3.ini (the one next to the exe, else the working directory's)
std::string IniGameIso()
{
    std::string out;
    const char *ini = PortFindExisting("deburn3.ini");
    FILE *f = *ini ? fopen(ini, "r") : NULL;
    if (!f)
        return out;
    char line[1024];
    bool in = false;
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '[') {
            in = SDL_strncasecmp(p, "[game]", 6) == 0;
        } else if (in && SDL_strncasecmp(p, "iso", 3) == 0) {
            p += 3;
            while (*p == ' ' || *p == '\t')
                p++;
            if (*p != '=')
                continue;
            p++;
            while (*p == ' ' || *p == '\t')
                p++;
            out = p;
            while (!out.empty() && strchr(" \t\r\n\"", out.back()))
                out.pop_back();
            if (!out.empty() && out[0] == '"')
                out.erase(0, 1);
        }
    }
    fclose(f);
    return out;
}

// disc.txt next to the exe: one line, the full path of a disc image that lies somewhere else (written by the installer,
// port/installer/deburn3.iss)
std::string DiscTxt()
{
    std::string out;
    FILE *f = fopen(Join(PortGameFolder(), "disc.txt").c_str(), "r");
    if (!f)
        return out;
    char line[2048];
    if (fgets(line, sizeof line, f)) {
        out = strncmp(line, "\xEF\xBB\xBF", 3) == 0 ? line + 3 : line;   // a byte order mark, if an editor wrote one
        while (!out.empty() && strchr(" \t\r\n\"", out.back()))
            out.pop_back();
        while (!out.empty() && strchr(" \t\"", out[0]))
            out.erase(0, 1);
    }
    fclose(f);
    return out;
}

std::vector<std::string> ListIso(const std::string &dir)
{
    std::vector<std::string> r;
    int n = 0;
    char **g = SDL_GlobDirectory(dir.c_str(), "*.iso", SDL_GLOB_CASEINSENSITIVE, &n);
    for (int i = 0; g && i < n; i++)
        r.push_back(g[i]);
    SDL_free(g);
    return r;
}

struct Source {
    PortDiscKind kind = PORT_DISC_NONE;
    std::string path, error;
};

Source Resolve()
{
    Source s;
    if (const char *e = Env("B3_ISO")) {
        s.kind = PORT_DISC_IMAGE;
        s.path = e;
        return s;
    }
    if (const char *e = Env("B3_DVD")) {
        s.kind = PORT_DISC_FOLDER;
        s.path = e;
        return s;
    }
    std::string g = PortGameFolder(), named = DiscTxt();
    for (const std::string &dir : {g, std::string(".")}) {
        std::string d = dir == "." ? "disc" : Join(dir, "disc");
        if (Exists(d, true)) {
            s.kind = PORT_DISC_FOLDER;
            s.path = d;
            return s;
        }
        if (dir == g && !named.empty() && Exists(named, false)) {
            s.kind = PORT_DISC_IMAGE;
            s.path = named;
            return s;
        }
        std::vector<std::string> isos = ListIso(dir);
        if (isos.size() == 1) {
            s.kind = PORT_DISC_IMAGE;
            s.path = dir == "." ? isos[0] : Join(dir, isos[0].c_str());
            return s;
        }
        if (isos.size() > 1) {
            std::string want = IniGameIso();
            for (const std::string &i : isos)
                if (!want.empty() && SDL_strcasecmp(i.c_str(), want.c_str()) == 0) {
                    s.kind = PORT_DISC_IMAGE;
                    s.path = dir == "." ? i : Join(dir, i.c_str());
                    return s;
                }
            s.error = "Several disc images (.iso) are in " + (dir == "." ? std::string("the working directory") : dir) +
                      ":\n";
            for (const std::string &i : isos)
                s.error += "    " + i + "\n";
            s.error += want.empty() ? "Name the one to use in deburn3.ini:\n    [game]\n    iso = <file name>"
                                    : "deburn3.ini [game] iso = " + want + " is not one of them.";
            return s;
        }
    }
    if (!named.empty())
        s.error = "Your disc image is not where it was:\n    " + named +
                  "\n\nPut it back, or write its new place into disc.txt, or put the .iso itself into\n    " + g;
    return s;
}

const Source &Src()
{
    static Source s_src;
    static bool s_done;
    if (!s_done) {
        s_done = true;
        s_src = Resolve();
        fprintf(stderr, "deburn3: disc %s %s\n", s_src.kind == PORT_DISC_IMAGE ? "image" : s_src.kind == PORT_DISC_FOLDER ? "folder" : "NOT FOUND",
                s_src.path.c_str());
    }
    return s_src;
}

} // namespace

PortDiscKind PortDiscSource(const char **path, const char **error)
{
    const Source &s = Src();
    if (path)
        *path = s.path.c_str();
    if (error)
        *error = s.error.c_str();
    return s.kind;
}

const char *PortDiscDir()
{
    static std::string s_def;
    const Source &s = Src();
    if (s.kind == PORT_DISC_FOLDER)
        return s.path.c_str();
    if (s_def.empty() && s.kind == PORT_DISC_NONE)
        s_def = Join(PortGameFolder(), "disc");
    return s.kind == PORT_DISC_NONE ? s_def.c_str() : "";
}

const char *PortSavesDir()
{
    static std::string s_store;
    static const char *s_dir;
    if (!s_dir) {
        std::string g = PortGameFolder(), d = PortDataFolder();
        s_dir = Pick("B3_HDD", {Join(g, "saves"), Join(g, "hdd"), Join(d, "saves"), "saves", "hdd"}, Join(d, "saves"), s_store);
        if (!Env("B3_HDD") && !Exists(s_store, true))   // only the default (nothing found): say where it will be made
            fprintf(stderr, "deburn3: saves %s (new)\n", s_dir);
        else
            fprintf(stderr, "deburn3: saves %s\n", s_dir);
    }
    return s_dir;
}

const char *PortCacheDir()
{
    static std::string s_store;
    static const char *s_dir;
    if (!s_dir) {
        std::string g = PortGameFolder(), d = PortDataFolder(), def = Join(d, "cache");
#if defined(PORT_LINUX)
        const char *cache = Env("XDG_CACHE_HOME"), *home = Env("HOME");
        if (d != g && d != "." && (cache || home))
            def = (cache ? std::string(cache) : std::string(home) + "/.cache") + "/deburn3";
#elif !defined(__EMSCRIPTEN__)
        // beside Saved Games data, the cache goes where Windows programs keep theirs: it can always be made again
        const char *local = Env("LOCALAPPDATA");
        if (d != g && d != "." && local)
            def = std::string(local) + "\\deburn3\\cache";
#endif
        s_dir = Pick("B3_CACHE", {Join(g, "cache"), "cache"}, def, s_store);
        SDL_CreateDirectory(s_dir);
    }
    return s_dir;
}

const char *PortFindExisting(const char *name)
{
    static std::string s_store[8];
    static int s_n;
    std::string &out = s_store[s_n++ & 7];
    for (const char *dir : {PortGameFolder(), PortDataFolder()}) {
        out = Join(dir, name);
        if (Exists(out, false))
            return out.c_str();
    }
    if (Exists(name, false)) {
        out = name;
        return out.c_str();
    }
    out.clear();
    return out.c_str();
}

const char *PortSettingsPath(const char *name)
{
    static std::string s_store[8];
    static int s_n;
    const char *found = PortFindExisting(name);
    if (*found)
        return found;
    std::string &out = s_store[s_n++ & 7];
    out = Join(PortDataFolder(), name);
    return out.c_str();
}

int PortFindXbe(int (*tryLoad)(const char *path))
{
    if (const char *e = Env("B3_XBE")) {
        fprintf(stderr, "deburn3: default.xbe: %s ($B3_XBE)\n", e);
        if (tryLoad(e))
            return 1;
    }
    std::string g = PortGameFolder();
    // the disc folder's own default.xbe first (an image is read by the caller: port/platform/disc.cpp), then loose copies
    std::vector<std::string> list;
    if (*PortDiscDir())
        list.push_back(Join(PortDiscDir(), "default.xbe"));
    list.push_back(Join(g, "default.xbe"));
    list.push_back(Join(Join(g, "disc"), "default.xbe"));
    list.push_back("default.xbe");
    list.push_back("orig\\default.xbe");
    for (const std::string &p : list) {
        if (!Exists(p, false))
            continue;
        fprintf(stderr, "deburn3: default.xbe: %s\n", p.c_str());
        if (tryLoad(p.c_str()))
            return 1;
    }
    return 0;
}

void PortFatal(const char *title, const char *message)
{
    fprintf(stderr, "%s: %s\n", title, message);
    if (Env("B3_NOMESSAGEBOX") || Env("B3_TESTSCRIPT"))
        return;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message, NULL);
}
