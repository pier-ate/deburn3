# loc1: game folder and direct disc-image reading (PC port)

Summary: see docs/research/pc-port.md "Game folder: files next to the exe, the disc read from the image (loc1)".

Files: port/platform/gamefolder.cpp, disc.cpp (new); port/include/port/gamefolder.h, disc.h (new); xapi.cpp, xbedata.cpp,
settings.cpp, gfx/shadercache.cpp, include/xbox/xkernel.h, rw/plcore/bafsys.cpp, rw/audio/{rwadevice,rwastream,rwawave}.cpp;
README.md, port/README.md, PROGRESS.md.

Verified: user flow (cwd build/port/run, no variables): disc folder, XBE SHA-1 verified, boots. Image: boot + race scenes 19
EXACT; full suite 13/13. Error paths: no disc, several images, `[game] iso`, not an Xbox image.
Exe: build/port/deburn3_loc1.exe (never build/port/deburn3.exe). Scratch: build/loc1/. Not committed.
Open: non-ASCII folder names (the port uses ANSI file APIs); FindFirstFile on D: is not served from the image (no caller);
XGD2/XGD3 partition offsets are untested; the shell wrapper `PortGameFolder` is the one platform hook.
