#include "trplibc.h"
#include "trp_syscall.h"

void trp_exit(int code) {
    trp_syscall(SYS_EXIT, code, 0, 0, 0, 0, 0);
    for (;;) { } 
}

long trp_getpid(void)  { return trp_syscall(SYS_GETPID,  0,0,0,0,0,0); }
long trp_getppid(void) { return trp_syscall(SYS_GETPPID, 0,0,0,0,0,0); }
long trp_yield(void)   { return trp_syscall(SYS_YIELD,   0,0,0,0,0,0); }

long trp_write(int fd, const void *buf, size_t len) {
    return trp_syscall(SYS_WRITE, fd, (long)buf, (long)len, 0, 0, 0);
}

long trp_read(int fd, void *buf, size_t len) {
    return trp_syscall(SYS_READ, fd, (long)buf, (long)len, 0, 0, 0);
}

size_t trp_strlen(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

void trp_puts(const char *s) {
    trp_write(1, s, trp_strlen(s));
}

void trp_putc(char c) {
    trp_write(1, &c, 1);
}

void *trp_memset(void *dst, int c, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    for (size_t i = 0; i < n; i++) d[i] = (unsigned char)c;
    return dst;
}

void *trp_memcpy(void *dst, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

int trp_strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

void trp_utoa(uint64_t v, char *buf) {
    char tmp[21];
    int n = 0;
    if (v == 0) { buf[0] = '0'; buf[1] = '\0'; return; }
    while (v) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    int i = 0;
    while (n) buf[i++] = tmp[--n];
    buf[i] = '\0';
}

void trp_itoa(long v, char *buf) {
    if (v < 0) {
        buf[0] = '-';
        trp_utoa((uint64_t)(-v), buf + 1);
    } else {
        trp_utoa((uint64_t)v, buf);
    }
}
