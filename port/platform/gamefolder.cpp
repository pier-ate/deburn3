// PC port: the game folder and where the port keeps its files (port/include/port/gamefolder.h;
// docs/research/pc-port.md "Game folder"). Platform-neutral on SDL3: another platform supplies its own folder in
// PortGameFolder.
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
    return a + "\\" + b;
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

// a folder: the environment, else the first existing candidate, else the default (the first candidate)
const char *Pick(const char *env, std::initializer_list<std::string> candidates, std::string &store)
{
    if (const char *e = Env(env))
        return e;
    for (const std::string &c : candidates)
        if (Exists(c, true)) {
            store = c;
            return store.c_str();
        }
    store = *candidates.begin();
    return store.c_str();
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
    std::string g = PortGameFolder();
    for (const std::string &dir : {g, std::string(".")}) {
        std::string d = dir == "." ? "disc" : Join(dir, "disc");
        if (Exists(d, true)) {
            s.kind = PORT_DISC_FOLDER;
            s.path = d;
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
        std::string g = PortGameFolder();
        s_dir = Pick("B3_HDD", {Join(g, "saves"), Join(g, "hdd"), "saves", "hdd"}, s_store);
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
        std::string g = PortGameFolder();
        s_dir = Pick("B3_CACHE", {Join(g, "cache"), "cache"}, s_store);
    }
    return s_dir;
}

const char *PortFindExisting(const char *name)
{
    static std::string s_store[8];
    static int s_n;
    std::string &out = s_store[s_n++ & 7];
    std::string a = Join(PortGameFolder(), name);
    if (Exists(a, false)) {
        out = a;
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
    out = Join(PortGameFolder(), name);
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
