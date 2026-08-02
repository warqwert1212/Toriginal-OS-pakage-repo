#ifndef _TRPLIBC_H
#define _TRPLIBC_H

/* trplibc — the *only* library a trpc-built TRP program can link
 * against. There is no real libc here: this is freestanding code that
 * runs with full kernel privileges at a fixed physical address with no
 * loader-provided relocations, no argv, and no libc underneath it. What
 * you get is: a few syscall wrappers, and a handful of string/memory
 * helpers so you don't have to hand-roll strlen every time.
 *
 * See trp_syscall.h if you need a syscall this header doesn't wrap yet
 * — trp_syscall(num, a1..a6) is the raw escape hatch.
 */

typedef unsigned long       size_t;
typedef long                ssize_t;
typedef unsigned char       uint8_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

/* ── process control ─────────────────────────────────────────────────── */
void  trp_exit(int code) __attribute__((noreturn));
long  trp_getpid(void);
long  trp_getppid(void);
long  trp_yield(void);

/* ── I/O ──────────────────────────────────────────────────────────────── */
/* fd 0/1/2 = stdin/stdout/stderr, same convention as everywhere else. */
long trp_write(int fd, const void *buf, size_t len);
long trp_read(int fd, void *buf, size_t len);

/* Convenience wrappers around trp_write(1, ...). */
void trp_puts(const char *s);       /* no trailing newline added */
void trp_putc(char c);

/* ── string/memory (freestanding — no libc, so these are ours) ─────────── */
size_t trp_strlen(const char *s);
void  *trp_memset(void *dst, int c, size_t n);
void  *trp_memcpy(void *dst, const void *src, size_t n);
int    trp_strcmp(const char *a, const char *b);

/* Minimal unsigned/signed integer -> decimal string. buf must be at
 * least 21 bytes (enough for a 64-bit value plus sign and NUL). */
void trp_utoa(uint64_t v, char *buf);
void trp_itoa(long v, char *buf);

#endif /* _TRPLIBC_H */
