/* PC port: hand-written FFmpeg config.h for the WMA v2 decoder DLL (b3wma.dll, port/audio/ffmpeg/b3wma.c).
 * tools/portdeps.py compiles a handful of files of a pinned FFmpeg release with it (no configure, no make):
 * plain C, no assembly, no threads, every architecture-specific path off, so the same file serves any 32- or
 * 64-bit little-endian target and compiler (MSVC here; clang / gcc elsewhere). Only the macros the compiled files
 * test are defined; an `#if` on a missing one reads 0, and a missing one in a C expression fails the build loudly. */
#ifndef B3_FFMPEG_CONFIG_H
#define B3_FFMPEG_CONFIG_H

#define FFMPEG_CONFIGURATION "b3port: wmav2 decoder only"
#define FFMPEG_LICENSE "LGPL version 2.1 or later"
#define CONFIG_THIS_YEAR 2026
#define FFMPEG_DATADIR ""
#define AVCONV_DATADIR ""
#define CC_IDENT "b3port"
#define OS_NAME b3port
#define EXTERN_PREFIX ""
#define EXTERN_ASM
#define BUILDSUF ""
#define SLIBSUF ".dll"
#define SWS_MAX_FILTER_SIZE 256

#if defined(_MSC_VER)
#define av_restrict __restrict
#else
#define av_restrict restrict
#endif

/* architectures: none (portable C only) */
#define ARCH_AARCH64 0
#define ARCH_ALPHA 0
#define ARCH_ARM 0
#define ARCH_AVR32 0
#define ARCH_LOONGARCH 0
#define ARCH_LOONGARCH64 0
#define ARCH_MIPS 0
#define ARCH_MIPS64 0
#define ARCH_PPC 0
#define ARCH_PPC64 0
#define ARCH_RISCV 0
#define ARCH_SPARC 0
#define ARCH_WASM 0
#define ARCH_X86 0
#define ARCH_X86_32 0
#define ARCH_X86_64 0

#define HAVE_BIGENDIAN 0
#define HAVE_FAST_64BIT 0
#define HAVE_FAST_CLZ 0
#define HAVE_FAST_CMOV 0
#define HAVE_FAST_UNALIGNED 0
#define HAVE_INLINE_ASM 0
#define HAVE_X86ASM 0
#define HAVE_MMX 0
#define HAVE_MMXEXT 0
#define HAVE_SSE 0
#define HAVE_SSE2 0
#define HAVE_AVX 0
#define HAVE_AVX512 0
#define HAVE_NEON 0
#define HAVE_SIMD_ALIGN_16 1
#define HAVE_SIMD_ALIGN_32 0
#define HAVE_SIMD_ALIGN_64 0

#define HAVE_THREADS 0
#define HAVE_PTHREADS 0
#define HAVE_OS2THREADS 0
#define HAVE_W32THREADS 0
#define HAVE_ATOMICS_NATIVE 1

#if defined(_WIN32)
#define HAVE_ALIGNED_MALLOC 1
#define HAVE_POSIX_MEMALIGN 0
#define HAVE_MALLOC_H 1
#define HAVE_IO_H 1
#define HAVE_UNISTD_H 0
#else
#define HAVE_ALIGNED_MALLOC 0
#define HAVE_POSIX_MEMALIGN 1
#define HAVE_MALLOC_H 0
#define HAVE_IO_H 0
#define HAVE_UNISTD_H 1
#endif
#define HAVE_MEMALIGN 0
#define HAVE_ISATTY 0
#define HAVE_CBRT 1
#define HAVE_CBRTF 1
#define HAVE_COPYSIGN 1
#define HAVE_ERF 1
#define HAVE_EXP2 1
#define HAVE_EXP2F 1
#define HAVE_EXPF 1
#define HAVE_HYPOT 1
#define HAVE_ISFINITE 1
#define HAVE_ISINF 1
#define HAVE_ISNAN 1
#define HAVE_LDEXPF 1
#define HAVE_LLRINT 1
#define HAVE_LLRINTF 1
#define HAVE_LOG2 1
#define HAVE_LOG2F 1
#define HAVE_LOG10F 1
#define HAVE_LRINT 1
#define HAVE_LRINTF 1
#define HAVE_POWF 1
#define HAVE_RINT 1
#define HAVE_ROUND 1
#define HAVE_ROUNDF 1
#define HAVE_SINF 1
#define HAVE_TRUNC 1
#define HAVE_TRUNCF 1
#define HAVE_COSF 1

#define CONFIG_GPL 0
#define CONFIG_NONFREE 0
#define CONFIG_VERSION3 0
#define CONFIG_SMALL 0
#define CONFIG_HARDCODED_TABLES 0
#define CONFIG_MEMORY_POISONING 0
#define CONFIG_FTRAPV 0
#define CONFIG_RUNTIME_CPUDETECT 0
#define CONFIG_SAFE_BITSTREAM_READER 1

#endif /* B3_FFMPEG_CONFIG_H */
