/* PC port: b3xmv.dll's FFmpeg config.h: the shared portable configuration (port/audio/ffmpeg/config.h) plus the
 * system facilities the libavcodec / libavutil core tests (time, randomness, environment, paths). */
#ifndef B3_FFMPEG_VIDEO_CONFIG_H
#define B3_FFMPEG_VIDEO_CONFIG_H
#include "../config.h"

#undef FFMPEG_CONFIGURATION
#define FFMPEG_CONFIGURATION "b3port: wmv2 decoder only"

#define HAVE_6REGS 0
#define HAVE_7REGS 0
#define HAVE_EBX_AVAILABLE 0
#define HAVE_FAST_FLOAT16 0
#define HAVE_INTRINSICS_NEON 0
#define HAVE_MMX_EXTERNAL 0
#define HAVE_MMX_INLINE 0
#define HAVE_MM_EMPTY 0
#define HAVE_MIPSFPU 0
#define HAVE_ATAN2F 1
#define HAVE_ATANF 1
#define HAVE_GETENV 1
#define HAVE_PRAGMA_DEPRECATED 0
#define HAVE_VALGRIND_VALGRIND_H 0
#define HAVE_LIBC_MSVCRT 0
#define HAVE_STRERROR_R 0
#define HAVE_GMTIME_R 0
#define HAVE_LOCALTIME_R 0
#define HAVE_ARC4RANDOM_BUF 0
#define HAVE_GETAUXVAL 0
#define HAVE_ELF_AUX_INFO 0
#define HAVE_PRCTL 0
#define HAVE_PTHREAD_NP_H 0
#define HAVE_PTHREAD_SETNAME_NP 0
#define HAVE_PTHREAD_SET_NAME_NP 0
#define HAVE_SCHED_GETAFFINITY 0
#define HAVE_GETPROCESSAFFINITYMASK 0
#define HAVE_SYSCONF 0
#define HAVE_SYSCTL 0
#define HAVE_SYS_PARAM_H 0
#define HAVE_MACH_ABSOLUTE_TIME 0
#define HAVE_GETHRTIME 0
#define HAVE_CLOCK_GETTIME 0
#define HAVE_GETTIMEOFDAY 0
#define HAVE_NANOSLEEP 0
#define HAVE_USLEEP 0
#define HAVE_DXVA_H 0
#define HAVE_WINRT 0
#define HAVE_GETSTDHANDLE 0
#define HAVE_SETCONSOLETEXTATTRIBUTE 0
#if defined(_WIN32)
#define HAVE_WINDOWS_H 1
#define HAVE_BCRYPT 1
#define HAVE_GETSYSTEMTIMEASFILETIME 1
#define HAVE_SLEEP 1
#define HAVE_DOS_PATHS 1
#else
#define HAVE_WINDOWS_H 0
#define HAVE_BCRYPT 0
#define HAVE_GETSYSTEMTIMEASFILETIME 0
#define HAVE_SLEEP 0
#define HAVE_DOS_PATHS 0
#endif

/* configure puts the subsystems and CONFIG_GRAY / CONFIG_SHARED in config.h too: the same list */
#include "config_components.h"

#endif /* B3_FFMPEG_VIDEO_CONFIG_H */
