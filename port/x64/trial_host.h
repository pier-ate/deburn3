// What port/x64/trial.cc gets from the system (trial_host.cc). Files called *_host.h are left alone by convert.py: their pointers
// have the CPU's own width, as the headers of the system and of the port's own layers would.
#ifndef PORT_X64_TRIAL_HOST_H
#define PORT_X64_TRIAL_HOST_H

extern "C" {
char *HostArena();                                  // 64 MB of zeroed memory at the same 32-bit address in every build
int   HostLoad(const char *path, char *to);         // a whole file; its size
void  HostLog(const char *format, ...);             // numbers only: a pointer among them would have the wrong width
void  HostText(const char *text);
int   HostNumArgs();
const char *HostArg(int i);
void  Trial();                                      // trial.cc
}

#endif
