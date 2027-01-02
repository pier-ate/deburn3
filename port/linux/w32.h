/* The Linux build's system layer: what the files of port/linux/ share (README.md there).
 *
 * The game's objects are compiled for Windows' calling convention and types: `long` has 4 bytes, wchar_t 2. They call `X` of the C library
 * or of Windows as `w32_X` (elf.py spelled()), which these files define with the attribute W. Everything that the game can see has to lie
 * below 4 GB, as it keeps addresses in 4 bytes: memory.c gives out the addresses. */
#ifndef B3_LINUX_W32_H
#define B3_LINUX_W32_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define W __attribute__((ms_abi))

typedef uint32_t DWORD;
typedef int32_t BOOL;
typedef uint16_t WCH;       /* Windows' wchar_t */

/* memory.c */
#define HEAP_LO 0x42000000ul
#define HEAP_HI 0x77800000ul
void b3_memory_init(void);                  /* maps the Xbox' data range and the low heap */
void *b3_low_alloc(size_t n);               /* the game's malloc */
void b3_low_free(void *p);
char *b3_low_text(const char *s);           /* a copy that stays */
void *b3_low_stack(size_t *size);           /* lowest address of a free stack, NULL when all are taken */
void b3_low_stack_free(void *stack);
void b3_call_on(void *top, void (*f)(void *), void *arg);       /* runs f(arg) with the stack that ends at `top` */
void b3_default_float_mode(void);           /* of a new thread on Windows; on Linux one inherits its creator's */

/* a futex lock: 0 free, 1 taken, 2 taken and waited for */
void b3_lock(int *l);
void b3_unlock(int *l);

/* files.c */
const char *b3_path(const char *in, char *out, size_t size);    /* a path of the port -> Linux': `\`, and any case of letters */
void b3_errno(void);                        /* errno -> GetLastError() */
W void w32_SetLastError(DWORD e);
W DWORD w32_GetLastError(void);

/* crash.c */
void b3_crash_init(void);
void b3_crash_thread(void);                 /* each thread: a stack for the signal handler */
void b3_crash_here(const char *what) __attribute__((noreturn));

/* start.c */
extern int b3_argc;
extern char **b3_argv;
W void w32_exit(int code) __attribute__((noreturn));
#endif
