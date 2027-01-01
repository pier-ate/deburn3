// PC port: where the game's files live (docs/research/pc-port.md "Game folder").
//
// The "game folder" is the directory of the running executable (the platform supplies it: port/platform/gamefolder.cpp
// uses SDL_GetBasePath, which is GetModuleFileName on Windows). Next to the exe:
//   disc/          the extracted game (tools/xdvdfs.py extract-all), D:
//   disc.txt       the full path of a disc image that lies somewhere else (the installer writes it)
//   portable.txt   its presence keeps the player's data next to the exe too (it is in the zip)
// The player's data, in the "data folder" (PortDataFolder):
//   saves/         the emulated hard disk: T: U: X: Y: Z: (save games)
//   deburn3.ini    the settings
//   deburn3.log    the log of the last run (port/platform/crash.cpp)
// and cache/, the compiled shaders and pipelines (PortCacheDir).
// Each name is looked for in the game folder first, then in the data folder, then in the working directory (a run folder
// that holds them); an environment variable ($B3_DVD, $B3_HDD, $B3_CACHE, $B3_INI, $B3_XBE) overrides all of it.
#pragma once

// The game folder, without a trailing separator ("." if the platform cannot tell).
const char *PortGameFolder();

// Where new saves, settings and the log go: $B3_DATA, else the game folder if it holds portable.txt, saves or settings; else the working
// directory if that holds saves or settings; else the user's Saved Games\deburn3 (made here). The web build: the game folder.
const char *PortDataFolder();

// Without a console and with stderr not redirected: from here on stderr is <data folder>/deburn3.log (the run before it is
// kept as deburn3.previous.log). Windows only, port/platform/crash.cpp; the first thing that start-up does.
void PortOpenLog();
// Starts the game again and ends this run; returns (false) only when that failed. Windows only, port/platform/crash.cpp.
bool PortRestartGame();

// Where the game's disc is: $B3_ISO (an image), $B3_DVD (an extracted folder), else next to the exe: a disc/ folder,
// the image that disc.txt names, or one *.iso (several: the one named by deburn3.ini [game] iso, else `error` lists them), then the same in the working
// directory. *path is the folder or image file; *error (never NULL) is a message when the choice was ambiguous.
enum PortDiscKind { PORT_DISC_NONE, PORT_DISC_FOLDER, PORT_DISC_IMAGE };
PortDiscKind PortDiscSource(const char **path, const char **error);

// The folder of an extracted disc ("" when the disc is an image; <game>/disc, which does not exist, when none was found).
const char *PortDiscDir();

// The emulated hard disk: $B3_HDD, else <game>/saves, <game>/hdd, <data>/saves, ./saves, ./hdd (the first that exists);
// <data>/saves (created on first use) if none exists. An existing hdd/ is never renamed or moved.
const char *PortSavesDir();

// The shader / pipeline cache: $B3_CACHE, else <game>/cache, else ./cache; if neither exists %LOCALAPPDATA%\deburn3\cache
// when the data folder is in Saved Games, else <data>/cache. It is made here.
const char *PortCacheDir();

// The settings file: $B3_INI is handled by the settings code; this is the first that exists of <game>/<name>, <data>/<name>
// and ./<name>, else <data>/<name> (where a save writes it). PortFindExisting returns "" instead of that last fallback.
const char *PortSettingsPath(const char *name);
const char *PortFindExisting(const char *name);

// default.xbe: $B3_XBE, <game>/default.xbe, <game>/disc/default.xbe, ./default.xbe, ./orig/default.xbe, <disc dir>/default.xbe.
// Calls tryLoad(path) for each candidate that exists, in that order, until it returns non-zero; the tried paths are
// logged. Returns 1 if one was accepted. (A $B3_XBE that does not load falls through to the others.)
int PortFindXbe(int (*tryLoad)(const char *path));

// A fatal start-up problem: printed to stderr, and shown in a message box (players who double-click the exe have no
// console) unless $B3_NOMESSAGEBOX is set (scripted runs).
void PortFatal(const char *title, const char *message);
