#ifndef _TRP_SYSCALL_H
#define _TRP_SYSCALL_H

/* Mirrors Toriginal OS's kernel/include/syscall.h — these numbers must
 * stay in lockstep with the kernel side or a program built with trpc
 * will trap into the wrong handler. */
#define SYS_EXIT         0
#define SYS_FORK         1
#define SYS_EXEC         2
#define SYS_WAIT         3
#define SYS_OPEN         4
#define SYS_CLOSE        5
#define SYS_READ         6
#define SYS_WRITE        7
#define SYS_SEEK         8
#define SYS_STAT         9
#define SYS_MKDIR        10
#define SYS_RMDIR        11
#define SYS_UNLINK       12
#define SYS_KILL         13
#define SYS_GETPID       14
#define SYS_GETPPID      15
#define SYS_GETUID       16
#define SYS_GETGID       17
#define SYS_GETTIMEOFDAY 18
#define SYS_BRK          19
#define SYS_MMAP         20
#define SYS_MUNMAP       21
#define SYS_YIELD        22
#define SYS_GETCWD       23
#define SYS_CHDIR        24
#define SYS_DUP          25
#define SYS_DUP2         26

/* Raw trap - see syscall.s for the register-shuffling this does. */
long trp_syscall(long num, long a1, long a2, long a3, long a4, long a5, long a6);

#endif /* _TRP_SYSCALL_H */
