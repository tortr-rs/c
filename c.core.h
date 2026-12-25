/* c.h: the whole libc of Chamesle Source Linux, in one file. x86-64 and i386 Linux.
 * this copy lives in rifle and has grown: directories, links, users and groups, the errno messages, a real
 * malloc, strftime, setenv. what rifle added is marked [rifle]. nothing the original had was taken out.
 * include it once (in one .c file) and you get everything: the start-up code, system calls, strings, memory,
 * files and printf. it builds with tcc (your programs) and gcc (vi and tcc themselves). */
#ifndef C_H
#define C_H

/* lock hooks: empty for a program built on c.h, a real lock in libc-chamesle.so where threads exist */
#ifndef C_LOCK
#define C_LOCK(l)
#define C_UNLOCK(l)
#endif
#ifndef C_FFLUSHED      /* open_memstream, in the shared build */
#define C_FFLUSHED(f)
#define C_FCLOSED(f)
#endif
#ifndef C_FSYNC
#define C_FSYNC(f)
#endif

/* ---- types ---- */
typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ssize_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
typedef long intptr_t;
typedef unsigned long uintptr_t;
#ifdef __i386__
typedef long long off_t;      /* files past 2G on i386 too */
#else
typedef long off_t;
#endif
typedef long time_t;
typedef int pid_t;
typedef int mode_t;
typedef unsigned int uid_t;    /* [rifle] */
typedef unsigned int gid_t;
#if defined(__i386__) || defined(__FreeBSD__)
typedef unsigned long long dev_t;
typedef unsigned long long ino_t;
#else
typedef unsigned long dev_t;
typedef unsigned long ino_t;
#endif
typedef unsigned long nlink_t;
typedef long clock_t;
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;
typedef long long intmax_t;
typedef unsigned long long uintmax_t;
typedef int wchar_t_c; /* not wchar_t: tcc and gcc both predefine their own */
#define NULL ((void *)0)
#define offsetof(t, m) ((size_t)&((t *)0)->m)
#define CHAR_BIT 8
#define INT_MAX 2147483647
#define INT_MIN (-INT_MAX - 1)
#define UINT_MAX 4294967295U
#ifdef __i386__
#define LONG_MAX 2147483647L
#define ULONG_MAX 4294967295UL
#else
#define LONG_MAX 9223372036854775807L
#define ULONG_MAX 18446744073709551615UL
#endif
#define LONG_MIN (-LONG_MAX - 1)
#define LLONG_MAX 9223372036854775807LL
#define LLONG_MIN (-LLONG_MAX - 1)
#define ULLONG_MAX 18446744073709551615ULL
#define PATH_MAX 4096
#define NAME_MAX 255
#define SIZE_MAX ULONG_MAX
#define SSIZE_MAX LONG_MAX
#define SHRT_MAX 32767
#define UINT32_MAX 4294967295U
#define INT64_MAX LONG_MAX
#define INT64_MIN LONG_MIN
#define UINT64_MAX ULONG_MAX
#ifndef __cplusplus
typedef _Bool bool;
#define true 1
#define false 0
#endif
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, t) __builtin_va_arg(ap, t)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(d, s) __builtin_va_copy(d, s)

/* ---- system calls ----
 * sys6(n, a..f): the number goes in rax, the arguments in rdi rsi rdx r10 r8 r9. written in plain asm so it
 * builds the same under gcc and tcc. returns -errno on failure, like the kernel */
long sys6(long n, long a, long b, long c, long d, long e, long f);
#if defined(__FreeBSD__) && defined(__i386__)
/* i386: args on the stack past a fake return address, carry: eax is errno.
 * sys8: 64-bit args take two words */
long sys8(long n, long a, long b, long c, long d, long e, long f, long g, long h);
long long sys8ll(long n, long a, long b, long c, long d, long e, long f, long g, long h);
__asm__(".text\n.global sys6\n.global sys8\n.global sys8ll\nsys6:\nsys8:\nsys8ll:\n"
        " push %ebp\n mov %esp,%ebp\n push 40(%ebp)\n push 36(%ebp)\n push 32(%ebp)\n push 28(%ebp)\n"
        " push 24(%ebp)\n push 20(%ebp)\n push 16(%ebp)\n push 12(%ebp)\n push $0\n mov 8(%ebp),%eax\n"
        " int $0x80\n jnc 1f\n neg %eax\n mov $-1,%edx\n1: leave\n ret\n");
#elif defined(__FreeBSD__)
/* carry set: rax is errno */
__asm__(".text\n.global sys6\nsys6:\n"
        " mov %rdi,%rax\n mov %rsi,%rdi\n mov %rdx,%rsi\n mov %rcx,%rdx\n mov %r8,%r10\n mov %r9,%r8\n"
        " mov 8(%rsp),%r9\n syscall\n jnc 1f\n neg %rax\n1: ret\n");
#elif defined(__i386__)
/* i386: int 0x80, the number in eax, the arguments in ebx ecx edx esi edi ebp */
__asm__(".text\n.global sys6\nsys6:\n push %ebx\n push %esi\n push %edi\n push %ebp\n"
        " mov 20(%esp),%eax\n mov 24(%esp),%ebx\n mov 28(%esp),%ecx\n mov 32(%esp),%edx\n"
        " mov 36(%esp),%esi\n mov 40(%esp),%edi\n mov 44(%esp),%ebp\n int $0x80\n"
        " pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n ret\n");
#else
__asm__(".text\n.global sys6\nsys6:\n"
        " mov %rdi,%rax\n mov %rsi,%rdi\n mov %rdx,%rsi\n mov %rcx,%rdx\n mov %r8,%r10\n mov %r9,%r8\n"
        " mov 8(%rsp),%r9\n syscall\n ret\n");
#endif
#define sys0(n) sys6(n, 0, 0, 0, 0, 0, 0)
#define sys1(n, a) sys6(n, (long)(a), 0, 0, 0, 0, 0)
#define sys2(n, a, b) sys6(n, (long)(a), (long)(b), 0, 0, 0, 0)
#define sys3(n, a, b, c) sys6(n, (long)(a), (long)(b), (long)(c), 0, 0, 0)

#if defined(__FreeBSD__)
/* same numbers on amd64 and i386; the rest by hand under __FreeBSD__ */
#define SYS_accept 30
#define SYS_accept4 541
#define SYS_access 33
#define SYS_bind 104
#define SYS_chdir 12
#define SYS_chmod 15
#define SYS_chown 16
#define SYS_chroot 61
#define SYS_clock_getres 234
#define SYS_clock_gettime 232
#define SYS_clock_nanosleep 244
#define SYS_close 6
#define SYS_connect 98
#define SYS_copy_file_range 569
#define SYS_dup 41
#define SYS_dup2 90
#define SYS_execve 59
#define SYS_faccessat 489
#define SYS_fchdir 13
#define SYS_fchmod 124
#define SYS_fchmodat 490
#define SYS_fchown 123
#define SYS_fchownat 491
#define SYS_fcntl 92
#define SYS_fdatasync 550
#define SYS_flock 131
#define SYS_fork 2
#define SYS_fstat 551
#define SYS_fstatfs 556
#define SYS_fsync 95
#define SYS_ftruncate 480
#define SYS_getegid 43
#define SYS_geteuid 25
#define SYS_getgid 47
#define SYS_getgroups 595
#define SYS_getitimer 86
#define SYS_getpeername 31
#define SYS_getpgid 207
#define SYS_getpgrp 81
#define SYS_getpid 20
#define SYS_getppid 39
#define SYS_getpriority 100
#define SYS_getrandom 563
#define SYS_getrlimit 194
#define SYS_getrusage 117
#define SYS_getsid 310
#define SYS_getsockname 32
#define SYS_getsockopt 118
#define SYS_gettimeofday 116
#define SYS_getuid 24
#define SYS_ioctl 54
#define SYS_kill 37
#define SYS_lchown 254
#define SYS_link 9
#define SYS_linkat 495
#define SYS_listen 106
#define SYS_lseek 478
#define SYS_madvise 75
#define SYS_mkdir 136
#define SYS_mkdirat 496
#define SYS_mknodat 559
#define SYS_mmap 477
#define SYS_mprotect 74
#define SYS_msync 65
#define SYS_munmap 73
#define SYS_nanosleep 240
#define SYS_open 5
#define SYS_openat 499
#define SYS_pipe2 542
#define SYS_poll 209
#define SYS_ppoll 545
#define SYS_read 3
#define SYS_readlink 58
#define SYS_readlinkat 500
#define SYS_readv 120
#define SYS_recvfrom 29
#define SYS_recvmsg 27
#define SYS_rename 128
#define SYS_renameat 501
#define SYS_rmdir 137
#define SYS_sched_yield 331
#define SYS_select 93
#define SYS_sendmsg 28
#define SYS_sendto 133
#define SYS_setgid 181
#define SYS_setgroups 596
#define SYS_setitimer 83
#define SYS_setpgid 82
#define SYS_setpriority 96
#define SYS_setregid 127
#define SYS_setresgid 312
#define SYS_setresuid 311
#define SYS_setreuid 126
#define SYS_setrlimit 195
#define SYS_setsid 147
#define SYS_setsockopt 105
#define SYS_setuid 23
#define SYS_shutdown 134
#define SYS_sigaltstack 53
#define SYS_socket 97
#define SYS_socketpair 135
#define SYS_statfs 555
#define SYS_symlink 57
#define SYS_symlinkat 502
#define SYS_sync 36
#define SYS_truncate 479
#define SYS_umask 60
#define SYS_unlink 10
#define SYS_unlinkat 503
#define SYS_utimensat 547
#define SYS_utimes 138
#define SYS_vfork 66
#define SYS_wait4 7
#define SYS_write 4
#define SYS_writev 121
#define SYS_exit 1
#define SYS_pread 475
#define SYS_pwrite 476
#define SYS_fstatat 552
#define SYS___getcwd 326
#define SYS_getdirentries 554
#define SYS_thr_self 432
#define SYS_thr_kill 433
#define SYS_thr_kill2 481
#define SYS_sigaction 416
#define SYS_sigprocmask 340
#define SYS_sigpending 343
#define SYS_sigsuspend 341
#define SYS_sigtimedwait 345
#define SYS_sigreturn 417
#define SYS_cpuset_getaffinity 487
#define SYS_unmount 22
#define SYS_nmount 378
#define SYS___sysctl 202
#define SYS___sysctlbyname 570
#define SYS_procctl 544
#define SYS_rfork 251
#define SYS_pdfork 518
#define SYS_pdkill 519
#define SYS_pdwait 601
#define SYS_kqueue 362
#define SYS_kevent 560
#define SYS_reboot 55
#define SYS_kldload 304
#define SYS_kldfind 306
#define SYS_issetugid 253
#define SYS_cap_enter 516
#define SYS_cap_rights_limit 533
#define SYS__umtx_op 454
#define SYS_thr_new 455
#define SYS_extattr_get_fd 372
#define SYS_posix_fallocate 530
#define SYS_getfsstat 557
#define SYS_posix_openpt 504
#define SYS_clock_settime 233
#define SYS_settimeofday 122
#define SYS_chamesle_faraday 700
#define SYS_chamesle_foobar 701
#define SYS_chamesle_origin 702
#define O_LARGEFILE 0
#elif defined(__i386__)
/* where i386 has an old call and a new one, the new one: stat64, mmap2, _llseek, the 32-bit uids */
#define SYS_accept 364
#define SYS_accept4 364
#define SYS_access 33
#define SYS_alarm 27
#define SYS_arch_prctl 384
#define SYS_bind 361
#define SYS_brk 45
#define SYS_chdir 12
#define SYS_chmod 15
#define SYS_chown 212
#define SYS_chroot 61
#define SYS_clock_getres 266
#define SYS_clock_gettime 265
#define SYS_clock_nanosleep 267
#define SYS_clone 120
#define SYS_close 6
#define SYS_connect 362
#define SYS_copy_file_range 377
#define SYS_creat 8
#define SYS_dup 41
#define SYS_dup2 63
#define SYS_dup3 330
#define SYS_execve 11
#define SYS_exit 1
#define SYS_exit_group 252
#define SYS_faccessat 307
#define SYS_fchdir 133
#define SYS_fchmod 94
#define SYS_fchmodat 306
#define SYS_fchmodat2 452
#define SYS_fchown 207
#define SYS_fchownat 298
#define SYS_fcntl 221
#define SYS_fdatasync 148
#define SYS_flock 143
#define SYS_fork 2
#define SYS_fstat 197
#define SYS_fstatfs 100
#define SYS_fsync 118
#define SYS_ftruncate 194
#define SYS_futex 240
#define SYS_getcwd 183
#define SYS_getdents 141
#define SYS_getdents64 220
#define SYS_getegid 202
#define SYS_geteuid 201
#define SYS_getgid 200
#define SYS_getgroups 205
#define SYS_getitimer 105
#define SYS_getpeername 368
#define SYS_getpgid 132
#define SYS_getpgrp 65
#define SYS_getpid 20
#define SYS_getppid 64
#define SYS_getpriority 96
#define SYS_getrandom 355
#define SYS_getrlimit 191
#define SYS_getrusage 77
#define SYS_getsid 147
#define SYS_getsockname 367
#define SYS_getsockopt 365
#define SYS_gettid 224
#define SYS_gettimeofday 78
#define SYS_getuid 199
#define SYS_ioctl 54
#define SYS_kill 37
#define SYS_lchown 198
#define SYS_link 9
#define SYS_linkat 303
#define SYS_listen 363
#define SYS_lseek 140
#define SYS_lstat 196
#define SYS_madvise 219
#define SYS_mkdir 39
#define SYS_mkdirat 296
#define SYS_mknod 14
#define SYS_mknodat 297
#define SYS_mmap 192
#define SYS_mount 21
#define SYS_mprotect 125
#define SYS_mremap 163
#define SYS_msync 144
#define SYS_munmap 91
#define SYS_nanosleep 162
#define SYS_newfstatat 300
#define SYS_open 5
#define SYS_openat 295
#define SYS_pause 29
#define SYS_pipe 42
#define SYS_pipe2 331
#define SYS_poll 168
#define SYS_ppoll 309
#define SYS_prctl 172
#define SYS_pread64 180
#define SYS_pwrite64 181
#define SYS_read 3
#define SYS_readlink 85
#define SYS_readlinkat 305
#define SYS_readv 145
#define SYS_recvfrom 371
#define SYS_recvmsg 372
#define SYS_rename 38
#define SYS_renameat 302
#define SYS_rmdir 40
#define SYS_rt_sigaction 174
#define SYS_rt_sigpending 176
#define SYS_rt_sigprocmask 175
#define SYS_rt_sigreturn 173
#define SYS_rt_sigsuspend 179
#define SYS_rt_sigtimedwait 177
#define SYS_sched_getaffinity 242
#define SYS_sched_yield 158
#define SYS_select 142
#define SYS_sendfile 239
#define SYS_sendmsg 370
#define SYS_sendto 369
#define SYS_set_tid_address 258
#define SYS_setgid 214
#define SYS_setgroups 206
#define SYS_sethostname 74
#define SYS_setitimer 104
#define SYS_setpgid 57
#define SYS_setpriority 97
#define SYS_setregid 204
#define SYS_setresgid 210
#define SYS_setresuid 208
#define SYS_setreuid 203
#define SYS_setrlimit 75
#define SYS_setsid 66
#define SYS_setsockopt 366
#define SYS_setuid 213
#define SYS_shutdown 373
#define SYS_sigaltstack 186
#define SYS_socket 359
#define SYS_socketpair 360
#define SYS_stat 195
#define SYS_statfs 99
#define SYS_symlink 83
#define SYS_symlinkat 304
#define SYS_sync 36
#define SYS_syncfs 344
#define SYS_sysinfo 116
#define SYS_tgkill 270
#define SYS_time 13
#define SYS_times 43
#define SYS_truncate 193
#define SYS_umask 60
#define SYS_umount2 52
#define SYS_uname 122
#define SYS_unlink 10
#define SYS_unlinkat 301
#define SYS_utime 30
#define SYS_utimensat 320
#define SYS_utimes 271
#define SYS_vfork 190
#define SYS_wait4 114
#define SYS_write 4
#define SYS_writev 146
#define O_LARGEFILE 0100000
#else
#define O_LARGEFILE 0
#endif

#if !defined(__i386__) && !defined(__FreeBSD__)
#define SYS_read 0
#define SYS_write 1
#define SYS_open 2
#define SYS_close 3
#define SYS_lseek 8
#define SYS_mmap 9
#define SYS_mprotect 10
#define SYS_munmap 11
#define SYS_ioctl 16
#define SYS_fork 57
#define SYS_execve 59
#define SYS_exit 60
#define SYS_exit_group 231
#define SYS_wait4 61
#define SYS_getcwd 79
#define SYS_mkdir 83
#define SYS_unlink 87
#define SYS_mount 165
#define SYS_time 201
#define SYS_gettimeofday 96
#define SYS_stat 4
#define SYS_fstat 5
#define SYS_brk 12
#define SYS_rt_sigaction 13
#define SYS_rt_sigreturn 15
#define SYS_getpid 39
#define SYS_chdir 80
#define SYS_creat 85
#define SYS_chmod 90
#define SYS_pipe 22
#define SYS_dup 32
#define SYS_getuid 102
#endif

/* errno: the libc keeps the last error here. one program, one thread: a plain variable does it */
#ifndef C_TLS_ERRNO
int errno;
#endif
#ifdef __FreeBSD__
#define EPERM 1
#define ENOENT 2
#define ESRCH 3
#define EINTR 4
#define EIO 5
#define ENXIO 6
#define E2BIG 7
#define ENOEXEC 8
#define EBADF 9
#define ECHILD 10
#define EAGAIN 35
#define ENOMEM 12
#define EACCES 13
#define EFAULT 14
#define EBUSY 16
#define EEXIST 17
#define EXDEV 18
#define ENODEV 19
#define ENOTDIR 20
#define EISDIR 21
#define EINVAL 22
#define ENFILE 23
#define EMFILE 24
#define ENOTTY 25
#define ETXTBSY 26
#define EFBIG 27
#define ENOSPC 28
#define ESPIPE 29
#define EROFS 30
#define EMLINK 31
#define EPIPE 32
#define EDOM 33
#define ERANGE 34
#define EDEADLK 11
#define ENAMETOOLONG 63
#define ENOSYS 78
#define ENOTEMPTY 66
#define ELOOP 62
#define ENODATA 87
#define EOVERFLOW 84
#define EILSEQ 86
#define EOPNOTSUPP 45
#define ETIMEDOUT 60
#define ESTALE 70
#define EDQUOT 69
#else
#define EPERM 1
#define ENOENT 2
#define ESRCH 3
#define EINTR 4
#define EIO 5
#define ENXIO 6
#define E2BIG 7
#define ENOEXEC 8
#define EBADF 9
#define ECHILD 10
#define EAGAIN 11
#define ENOMEM 12
#define EACCES 13
#define EFAULT 14
#define EBUSY 16
#define EEXIST 17
#define EXDEV 18
#define ENODEV 19
#define ENOTDIR 20
#define EISDIR 21
#define EINVAL 22
#define ENFILE 23
#define EMFILE 24
#define ENOTTY 25
#define ETXTBSY 26
#define EFBIG 27
#define ENOSPC 28
#define ESPIPE 29
#define EROFS 30
#define EMLINK 31
#define EPIPE 32
#define EDOM 33
#define ERANGE 34
#define EDEADLK 35
#define ENAMETOOLONG 36
#define ENOSYS 38
#define ENOTEMPTY 39
#define ELOOP 40
#define ENODATA 61
#define EOVERFLOW 75
#define EILSEQ 84
#define EOPNOTSUPP 95
#define ETIMEDOUT 110
#define ESTALE 116
#define EDQUOT 122
#endif
static long fail(long r) { if (r < 0 && r > -4096) { errno = -r; return -1; } return r; }

#ifdef __FreeBSD__
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 01000
#define O_TRUNC 02000
#define O_APPEND 010
#define O_EXCL 04000          /* [rifle] */
#define O_NOCTTY 0100000
#define O_NONBLOCK 04
#define O_SYNC 0200
#define O_DIRECTORY 0400000
#define O_NOFOLLOW 0400
#define O_CLOEXEC 04000000
#define AT_FDCWD (-100)
#define AT_SYMLINK_NOFOLLOW 0x200
#define AT_REMOVEDIR 0x800
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define _SC_PAGESIZE 30
#else
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0100
#define O_TRUNC 01000
#define O_APPEND 02000
#define O_EXCL 0200          /* [rifle] */
#define O_NOCTTY 0400
#define O_NONBLOCK 04000
#define O_SYNC 04010000
#define O_DIRECTORY 0200000
#define O_NOFOLLOW 0400000
#define O_CLOEXEC 02000000
#define AT_FDCWD (-100)
#define AT_SYMLINK_NOFOLLOW 0x100
#define AT_REMOVEDIR 0x200
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define _SC_PAGESIZE 30
#endif

ssize_t read(int fd, void *buf, size_t n) { return fail(sys3(SYS_read, fd, buf, n)); }
ssize_t write(int fd, const void *buf, size_t n) { return fail(sys3(SYS_write, fd, buf, n)); }
int open(const char *path, int flags, ...)
{
    va_list ap; int mode;
    va_start(ap, flags); mode = va_arg(ap, int); va_end(ap);
    return fail(sys3(SYS_open, path, flags | O_LARGEFILE, flags & O_CREAT ? mode : 0));
}
int close(int fd) { return fail(sys1(SYS_close, fd)); }
#if defined(__FreeBSD__) && defined(__i386__)
/* 64-bit: two words, low first; results in edx:eax */
off_t lseek(int fd, off_t off, int whence) { long long r = sys8ll(SYS_lseek, fd, (long)off, (long)(off >> 32), whence, 0, 0, 0, 0); return r < 0 ? fail(r) : r; }
#elif defined(__i386__)
/* i386 hands 64-bit offsets over in two halves, high first for _llseek */
off_t lseek(int fd, off_t off, int whence)
{
    off_t r;
    if (fail(sys6(SYS_lseek, fd, (long)(off >> 32), (long)off, (long)&r, whence, 0)) < 0) return -1;
    return r;
}
#else
off_t lseek(int fd, off_t off, int whence) { return fail(sys3(SYS_lseek, fd, off, whence)); }
#endif
int ioctl(int fd, unsigned long req, ...) { va_list ap; long arg; va_start(ap, req); arg = va_arg(ap, long); va_end(ap); return fail(sys3(SYS_ioctl, fd, req, arg)); }
int mprotect(void *p, size_t n, int prot) { return fail(sys3(SYS_mprotect, p, n, prot)); }
int unlink(const char *path) { return fail(sys1(SYS_unlink, path)); }
int mkdir(const char *path, mode_t mode) { return fail(sys2(SYS_mkdir, path, mode)); }
pid_t fork(void) { return fail(sys0(SYS_fork)); }
int execve(const char *path, char *const argv[], char *const envp[]) { return fail(sys3(SYS_execve, path, argv, envp)); }
pid_t waitpid(pid_t pid, int *status, int options) { return fail(sys6(SYS_wait4, pid, (long)status, options, 0, 0, 0)); }
#ifdef __FreeBSD__
/* nmount: "a=b,c" -> a=b, c= */
int mount(const char *src, const char *dst, const char *type, unsigned long flags, const void *data)
{
    struct { const char *base; size_t len; } iov[64];
    char opts[512], *o;
    int n = 0, fl = 0, i;

    if (flags & 1) fl |= 0x1;               /* MS_RDONLY: MNT_RDONLY */
    if (flags & 2) fl |= 0x8;               /* MS_NOSUID: MNT_NOSUID */
    if (flags & 8) fl |= 0x4;               /* MS_NOEXEC: MNT_NOEXEC */
    if (flags & 32) fl |= 0x10000;          /* MS_REMOUNT: MNT_UPDATE */
    char sfs[2344];      /* f_fstypename at 280 */
    if ((!type || !*type) && (flags & 32) && sys2(SYS_statfs, dst, sfs) == 0) type = sfs + 280;
    iov[n++].base = "fstype"; iov[n++].base = type;
    iov[n++].base = "fspath"; iov[n++].base = dst;
    if (src && *src) { iov[n++].base = "from"; iov[n++].base = src; }
    /* MNT_UPDATE keeps old opts unless told ro or rw */
    if (flags & 32) { iov[n++].base = flags & 1 ? "ro" : "rw"; iov[n++].base = ""; }
    for (i = 0; data && i < 511 && ((const char *)data)[i]; i++)
        opts[i] = ((const char *)data)[i];
    opts[data ? i : 0] = 0;
    for (o = opts; *o && n < 62; ) {
        iov[n++].base = o;
        while (*o && *o != '=' && *o != ',') o++;
        if (*o == '=') { *o++ = 0; iov[n++].base = o; while (*o && *o != ',') o++; }
        else iov[n++].base = "";
        if (*o) *o++ = 0;
    }
    for (i = 0; i < n; i++) {
        const char *c = iov[i].base;
        while (*c) c++;
        iov[i].len = c - iov[i].base + 1;
    }
    return fail(sys3(SYS_nmount, iov, n, fl));
}
#else
int mount(const char *src, const char *dst, const char *type, unsigned long flags, const void *data)
{
    return fail(sys6(SYS_mount, (long)src, (long)dst, (long)type, flags, (long)data, 0));
}
#endif
#ifdef __FreeBSD__
char *getcwd(char *buf, size_t n) { return fail(sys2(SYS___getcwd, buf, n)) < 0 ? NULL : buf; }
#else
char *getcwd(char *buf, size_t n) { return fail(sys2(SYS_getcwd, buf, n)) < 0 ? NULL : buf; }
#endif
#ifdef __FreeBSD__
time_t time(time_t *t) { long ts[2] = { 0, 0 }; sys2(SYS_clock_gettime, 0, ts); if (t) *t = ts[0]; return ts[0]; }
#else
time_t time(time_t *t) { time_t now = sys1(SYS_time, 0); if (t) *t = now; return now; }
#endif
long sysconf(int name) { return name == _SC_PAGESIZE ? 4096 : -1; }
#ifdef __FreeBSD__
int creat(const char *path, mode_t mode) { return fail(sys3(SYS_open, path, 0x601 /* O_WRONLY|O_CREAT|O_TRUNC */, mode)); }
#else
int creat(const char *path, mode_t mode) { return fail(sys2(SYS_creat, path, mode)); }
#endif
int chdir(const char *path) { return fail(sys1(SYS_chdir, path)); }
int chmod(const char *path, mode_t mode) { return fail(sys2(SYS_chmod, path, mode)); }
int dup(int fd) { return fail(sys1(SYS_dup, fd)); }
#ifdef __FreeBSD__
int pipe(int fd[2]) { return fail(sys2(SYS_pipe2, fd, 0)); }
#else
int pipe(int fd[2]) { return fail(sys1(SYS_pipe, fd)); }
#endif
pid_t getpid(void) { return sys0(SYS_getpid); }
int getuid(void) { return sys0(SYS_getuid); }
pid_t wait(int *status) { return waitpid(-1, status, 0); }

/* the end of the data segment, the "break". brk(p) moves it to p, sbrk(n) moves it n bytes and returns where it was */
static char *cur_brk;
#ifdef __FreeBSD__
/* no brk: one heap reserved up front */
#ifdef __i386__
#define C_HEAP (256L << 20)
#else
#define C_HEAP (16L << 30)
#endif
static char *heap_lo;
static long c_brk(char *p)
{
    if (!heap_lo) {
#ifdef __i386__
        long r = sys8(SYS_mmap, 0, C_HEAP, 3, 0x1002 /* MAP_ANON|MAP_PRIVATE */, -1, 0, 0, 0);
#else
        long r = sys6(SYS_mmap, 0, C_HEAP, 3, 0x1002 /* MAP_ANON|MAP_PRIVATE */, -1, 0);
#endif
        if (r < 0 && r > -4096) return 0;
        heap_lo = (char *)r;
    }
    if (p == 0) return (long)heap_lo;
    if (p < heap_lo || p > heap_lo + C_HEAP) return (long)cur_brk;
    return (long)p;
}
#define sys1_brk(p) c_brk((char *)(p))
#else
#define sys1_brk(p) sys1(SYS_brk, p)
#endif
int brk(void *p)
{
    char *r = (char *)sys1_brk(p);
    cur_brk = r;
    if (r != p) { errno = ENOMEM; return -1; }
    return 0;
}
void *sbrk(long n)
{
    char *old;
    if (!cur_brk) cur_brk = (char *)sys1_brk(0);
    old = cur_brk;
    if (n && brk(old + n) < 0) return (void *)-1;
    return old;
}

/* ---- files' details ---- */
#if defined(__FreeBSD__) && defined(__i386__)
/* i386: 32-bit times, each with a pad word */
struct stat {
    unsigned long long st_dev, st_ino, st_nlink;
    unsigned short st_mode;
    short st_bsdflags;
    unsigned int st_uid, st_gid;
    int pad0;
    unsigned long long st_rdev;
    int pad_a; long st_atime, st_atime_nsec;
    int pad_m; long st_mtime, st_mtime_nsec;
    int pad_c; long st_ctime, st_ctime_nsec;
    int pad_b; long st_birthtime, st_birthtime_nsec;
    long long st_size, st_blocks;
    int st_blksize;
    unsigned int st_flags;
    unsigned long long st_gen, st_filerev, spare[9];
};
#elif defined(__FreeBSD__)
struct stat {
    unsigned long st_dev, st_ino, st_nlink;
    unsigned short st_mode;
    short st_bsdflags;
    unsigned int st_uid, st_gid;
    int pad0;
    unsigned long st_rdev;
    long st_atime, st_atime_nsec, st_mtime, st_mtime_nsec, st_ctime, st_ctime_nsec;
    long st_birthtime, st_birthtime_nsec;
    long st_size, st_blocks;
    int st_blksize;
    unsigned int st_flags;
    unsigned long st_gen, st_filerev, spare[9];
};
#elif defined(__i386__)
/* the kernel's stat64 */
struct stat {
    unsigned long long st_dev;
    unsigned int pad0, st_ino32, st_mode, st_nlink, st_uid, st_gid;
    unsigned long long st_rdev;
    unsigned int pad1;
    long long st_size;
    unsigned long st_blksize;
    unsigned long long st_blocks;
    unsigned long st_atime, st_atime_nsec, st_mtime, st_mtime_nsec, st_ctime, st_ctime_nsec;
    unsigned long long st_ino;
};
#else
struct stat {
    unsigned long st_dev, st_ino, st_nlink;
    unsigned int st_mode, st_uid, st_gid, pad0;
    unsigned long st_rdev;
    long st_size, st_blksize, st_blocks;
    unsigned long st_atime, st_atime_nsec, st_mtime, st_mtime_nsec, st_ctime, st_ctime_nsec;
    long unused[3];
};
#endif
#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_IFCHR 0020000
#define S_IFREG 0100000
#define S_IFBLK 0060000     /* [rifle] */
#define S_IFIFO 0010000
#define S_IFLNK 0120000
#define S_IFSOCK 0140000
#define S_ISUID 04000
#define S_ISGID 02000
#define S_ISVTX 01000
#define S_IRWXU 0700
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRWXG 070
#define S_IRGRP 040
#define S_IWGRP 020
#define S_IXGRP 010
#define S_IRWXO 07
#define S_IROTH 04
#define S_IWOTH 02
#define S_IXOTH 01
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#define S_ISCHR(m) (((m) & S_IFMT) == S_IFCHR)
#define S_ISBLK(m) (((m) & S_IFMT) == S_IFBLK)
#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#ifdef __FreeBSD__
int stat(const char *path, struct stat *st) { return fail(sys6(SYS_fstatat, -100, (long)path, (long)st, 0, 0, 0)); }
#else
int stat(const char *path, struct stat *st) { return fail(sys2(SYS_stat, path, st)); }
#endif
int fstat(int fd, struct stat *st) { return fail(sys2(SYS_fstat, fd, st)); }

/* ---- the terminal ---- */
#ifdef __FreeBSD__
struct termios { unsigned int c_iflag, c_oflag, c_cflag, c_lflag; unsigned char c_cc[20]; unsigned int c_ispeed, c_ospeed; };
#define IUTF8 0x4000
#else
struct termios { unsigned int c_iflag, c_oflag, c_cflag, c_lflag; unsigned char c_line, c_cc[19]; };
#endif
#ifdef __FreeBSD__
#define TCGETS 0x402c7413
#define TCSETSW 0x802c7415
#define VINTR 8
#define VQUIT 9
#define VERASE 3
#define VKILL 5
#define VEOF 0
#define VTIME 17
#define VMIN 16
#define ICRNL 0400
#define IXON 01000
#define OPOST 01
#define ONLCR 02
#define TAB3 04
#define ISIG 0200
#define ICANON 0400
#define ECHO 010
#define IEXTEN 02000
#else
#define TCGETS 0x5401
#define TCSETSW 0x5403
#define VINTR 0
#define VQUIT 1
#define VERASE 2
#define VKILL 3
#define VEOF 4
#define VTIME 5
#define VMIN 6
#define ICRNL 0400
#define IXON 02000
#define OPOST 01
#define ONLCR 04
#define TAB3 014000
#define ISIG 01
#define ICANON 02
#define ECHO 010
#define IEXTEN 0100000
#endif
int tcgetattr(int fd, struct termios *t) { return ioctl(fd, TCGETS, t); }
int tcsetattr(int fd, int when, struct termios *t) { (void)when; return ioctl(fd, TCSETSW, t); }
int isatty(int fd) { struct termios t; return tcgetattr(fd, &t) == 0; }

/* ---- signals ----
 * signal(n, f): f runs when signal n comes. SIG_DFL (0) puts back what the kernel does, SIG_IGN (1) ignores it.
 * the kernel needs a way back from f: restore_rt, which asks it to carry on where the signal hit */
typedef void (*sighandler_t)(int);
#define SIG_DFL ((sighandler_t)0)
#define SIG_IGN ((sighandler_t)1)
#define SIG_ERR ((sighandler_t)-1)
#define SIGHUP 1
#define SIGINT 2
#define SIGQUIT 3
#define SIGKILL 9
#define SIGTERM 15
#ifdef __FreeBSD__
#define SIGCHLD 20
/* no restorer, the kernel has its own trampoline */
struct c_sigaction { sighandler_t handler; int flags; unsigned int mask[4]; };
sighandler_t signal(int n, sighandler_t f)
{
    struct c_sigaction new = { f, 0x2 /* SA_RESTART */, { 0 } }, old;
    if (fail(sys3(SYS_sigaction, n, &new, &old)) < 0) return SIG_ERR;
    return old.handler;
}
#else
#define SIGCHLD 17
void c_restore_rt(void);
#ifdef __i386__
__asm__(".text\n.global c_restore_rt\nc_restore_rt:\n mov $173,%eax\n int $0x80\n");
#else
__asm__(".text\n.global c_restore_rt\nc_restore_rt:\n mov $15,%rax\n syscall\n");
#endif
/* SA_RESTORER, and on i386 SA_SIGINFO too: only then does it build the rt frame c_restore_rt returns from */
#ifdef __i386__
#define C_SA_RT (0x04000000 | 4)
#else
#define C_SA_RT 0x04000000
#endif
struct c_sigaction { sighandler_t handler; unsigned long flags; void (*restorer)(void); unsigned long long mask; };
sighandler_t signal(int n, sighandler_t f)
{
    struct c_sigaction new = { f, C_SA_RT | 0x10000000 /* restorer, restart */, c_restore_rt, 0 }, old;
    if (fail(sys6(SYS_rt_sigaction, n, (long)&new, (long)&old, 8, 0, 0)) < 0) return SIG_ERR;
    return old.handler;
}
#endif /* __FreeBSD__ */
#ifdef __FreeBSD__
__attribute__((noreturn)) void _exit(int code) { for (;;) sys1(SYS_exit, code); }
#else
__attribute__((noreturn)) void _exit(int code) { for (;;) sys1(SYS_exit_group, code); }   /* every thread, not just this one */
#endif

/* ---- more system calls [rifle] ---- */
#if !defined(__i386__) && !defined(__FreeBSD__)
#define SYS_lstat 6
#define SYS_access 21
#define SYS_mremap 25
#define SYS_dup2 33
#define SYS_nanosleep 35
#define SYS_kill 62
#define SYS_uname 63
#define SYS_fcntl 72
#define SYS_fsync 74
#define SYS_fdatasync 75
#define SYS_truncate 76
#define SYS_ftruncate 77
#define SYS_rename 82
#define SYS_rmdir 84
#define SYS_link 86
#define SYS_symlink 88
#define SYS_readlink 89
#define SYS_fchmod 91
#define SYS_chown 92
#define SYS_fchown 93
#define SYS_lchown 94
#define SYS_umask 95
#define SYS_getgid 104
#define SYS_geteuid 107
#define SYS_getegid 108
#define SYS_getppid 110
#define SYS_getgroups 115
#define SYS_mknod 133
#define SYS_sync 162
#define SYS_sethostname 170
#define SYS_sched_getaffinity 204
#define SYS_getdents64 217
#define SYS_clock_gettime 228
#define SYS_utimensat 280
#define SYS_openat 257
#define SYS_mkdirat 258
#define SYS_newfstatat 262
#define SYS_unlinkat 263
#define SYS_syncfs 306
#define SYS_statfs 137
#define SYS_fstatfs 138
#define SYS_getrandom 318
#define SYS_fchdir 81
#define SYS_pread64 17
#define SYS_pwrite64 18
#define SYS_sysinfo 99
#define SYS_chroot 161
#define SYS_setuid 105
#define SYS_setgid 106
#define SYS_times 100
#define SYS_getpgid 121
#define SYS_setsid 112
#define SYS_sendfile 40
#define SYS_copy_file_range 326
#endif
#define F_GETFL 3
#define F_SETFL 4
#define F_GETFD 1
#define F_SETFD 2
#define FD_CLOEXEC 1
#define R_OK 4
#define W_OK 2
#define X_OK 1
#define F_OK 0
#ifdef __FreeBSD__
#define UTIME_NOW (-1L)
#define UTIME_OMIT (-2L)
#else
#define UTIME_NOW ((1L << 30) - 1L)
#define UTIME_OMIT ((1L << 30) - 2L)
#endif
struct timespec { long tv_sec, tv_nsec; };
#ifdef __FreeBSD__
struct utsname { char sysname[256], nodename[256], release[256], version[256], machine[256], domainname[256]; };
#else
struct utsname { char sysname[65], nodename[65], release[65], version[65], machine[65], domainname[65]; };
#endif
#ifdef __FreeBSD__
struct statfs {
    unsigned int f_version, f_type;
    unsigned long long f_flags, f_bsize, f_iosize, f_blocks, f_bfree;
    long long f_bavail;
    unsigned long long f_files;
    long long f_ffree;
    unsigned long long f_syncwrites, f_asyncwrites, f_syncreads, f_asyncreads;
    unsigned int f_nvnodelistsize, f_spare0;
    unsigned long long f_spare[9];
    unsigned int f_namelen, f_owner;     /* f_namemax */
    int f_fsid[2];
    char f_charspare[80], f_fstypename[16], f_mntfromname[1024], f_mntonname[1024];
};
#else
struct statfs {
    long f_type, f_bsize;
    unsigned long f_blocks, f_bfree, f_bavail, f_files, f_ffree;
    int f_fsid[2];
    long f_namelen, f_frsize, f_flags, f_spare[4];
};
#endif
#ifdef __FreeBSD__
int lstat(const char *path, struct stat *st) { return fail(sys6(SYS_fstatat, -100, (long)path, (long)st, 0x200 /* AT_SYMLINK_NOFOLLOW */, 0, 0)); }
#else
int lstat(const char *path, struct stat *st) { return fail(sys2(SYS_lstat, path, st)); }
#endif
#ifdef __FreeBSD__
int fstatat(int dirfd, const char *path, struct stat *st, int flags) { return fail(sys6(SYS_fstatat, dirfd, (long)path, (long)st, flags, 0, 0)); }
#else
int fstatat(int dirfd, const char *path, struct stat *st, int flags) { return fail(sys6(SYS_newfstatat, dirfd, (long)path, (long)st, flags, 0, 0)); }
#endif
int openat(int dirfd, const char *path, int flags, ...)
{
    va_list ap; int mode;
    va_start(ap, flags); mode = va_arg(ap, int); va_end(ap);
    return fail(sys6(SYS_openat, dirfd, (long)path, flags | O_LARGEFILE, flags & O_CREAT ? mode : 0, 0, 0));
}
int unlinkat(int dirfd, const char *path, int flags) { return fail(sys3(SYS_unlinkat, dirfd, path, flags)); }
int mkdirat(int dirfd, const char *path, mode_t mode) { return fail(sys3(SYS_mkdirat, dirfd, path, mode)); }
int rmdir(const char *path) { return fail(sys1(SYS_rmdir, path)); }
int rename(const char *a, const char *b) { return fail(sys2(SYS_rename, a, b)); }
int link(const char *a, const char *b) { return fail(sys2(SYS_link, a, b)); }
int symlink(const char *a, const char *b) { return fail(sys2(SYS_symlink, a, b)); }
ssize_t readlink(const char *path, char *buf, size_t n) { return fail(sys3(SYS_readlink, path, buf, n)); }
int fchmod(int fd, mode_t mode) { return fail(sys2(SYS_fchmod, fd, mode)); }
int chown(const char *path, uid_t u, gid_t g) { return fail(sys3(SYS_chown, path, u, g)); }
int lchown(const char *path, uid_t u, gid_t g) { return fail(sys3(SYS_lchown, path, u, g)); }
int fchown(int fd, uid_t u, gid_t g) { return fail(sys3(SYS_fchown, fd, u, g)); }
mode_t umask(mode_t m) { return sys1(SYS_umask, m); }
int access(const char *path, int mode) { return fail(sys2(SYS_access, path, mode)); }
#if defined(__i386__) && defined(__FreeBSD__)
int truncate(const char *path, off_t n) { return fail(sys3(SYS_truncate, path, (long)n, (long)(n >> 32))); }
int ftruncate(int fd, off_t n) { return fail(sys3(SYS_ftruncate, fd, (long)n, (long)(n >> 32))); }
#elif defined(__i386__)
int truncate(const char *path, off_t n) { return fail(sys3(SYS_truncate, path, (long)n, (long)(n >> 32))); }
int ftruncate(int fd, off_t n) { return fail(sys3(SYS_ftruncate, fd, (long)n, (long)(n >> 32))); }
#else
int truncate(const char *path, off_t n) { return fail(sys2(SYS_truncate, path, n)); }
int ftruncate(int fd, off_t n) { return fail(sys2(SYS_ftruncate, fd, n)); }
#endif
int fsync(int fd) { return fail(sys1(SYS_fsync, fd)); }
int fdatasync(int fd) { return fail(sys1(SYS_fdatasync, fd)); }
void sync(void) { sys0(SYS_sync); }
#ifdef __FreeBSD__
int syncfs(int fd) { sys0(SYS_sync); return 0; }
#else
int syncfs(int fd) { return fail(sys1(SYS_syncfs, fd)); }
#endif
#if defined(__FreeBSD__) && defined(__i386__)
int mknod(const char *path, mode_t mode, dev_t dev) { return fail(sys6(SYS_mknodat, -100, (long)path, mode, (long)dev, (long)(dev >> 32), 0)); }
#elif defined(__FreeBSD__)
int mknod(const char *path, mode_t mode, dev_t dev) { return fail(sys6(SYS_mknodat, -100, (long)path, mode, (long)dev, 0, 0)); }
#else
int mknod(const char *path, mode_t mode, dev_t dev) { return fail(sys3(SYS_mknod, path, mode, dev)); }
#endif
int mkfifo(const char *path, mode_t mode) { return mknod(path, (mode & 07777) | S_IFIFO, 0); }
int dup2(int a, int b) { return fail(sys2(SYS_dup2, a, b)); }
int fcntl(int fd, int cmd, long arg) { return fail(sys3(SYS_fcntl, fd, cmd, arg)); }
int fchdir(int fd) { return fail(sys1(SYS_fchdir, fd)); }
int kill(pid_t pid, int sig) { return fail(sys2(SYS_kill, pid, sig)); }
#ifdef __FreeBSD__
/* from sysctl; kern.version is one line */
int uname(struct utsname *u)
{
    static const int mib[5][2] = { { 1, 1 }, { 1, 10 }, { 1, 2 }, { 1, 4 }, { 6, 1 } };
    char *f[5] = { u->sysname, u->nodename, u->release, u->version, u->machine };
    size_t n;
    int i;
    char *c;

    for (c = (char *)u; c < (char *)(u + 1); c++) *c = 0;
    for (i = 0; i < 5; i++) {
        n = sizeof u->sysname - 1;
        if (fail(sys6(SYS___sysctl, (long)mib[i], 2, (long)f[i], (long)&n, 0, 0)) < 0 && i != 3)
            return -1;
        f[i][sizeof u->sysname - 1] = 0;
    }
    for (c = u->version; *c; c++) if (*c == '\n') *c = 0;
    return 0;
}
#else
int uname(struct utsname *u) { return fail(sys1(SYS_uname, u)); }
#endif
#ifdef __FreeBSD__
int sethostname(const char *name, size_t n) { static const int mib[2] = { 1, 10 }; return fail(sys6(SYS___sysctl, (long)mib, 2, 0, 0, (long)name, n)); }
#else
int sethostname(const char *name, size_t n) { return fail(sys2(SYS_sethostname, name, n)); }
#endif
int nanosleep(const struct timespec *req, struct timespec *rem) { return fail(sys2(SYS_nanosleep, req, rem)); }
int clock_gettime(int clk, struct timespec *t) { return fail(sys2(SYS_clock_gettime, clk, t)); }
int utimensat(int dirfd, const char *path, const struct timespec t[2], int flags) { return fail(sys6(SYS_utimensat, dirfd, (long)path, (long)t, flags, 0, 0)); }
int statfs(const char *path, struct statfs *s) { return fail(sys2(SYS_statfs, path, s)); }
pid_t getppid(void) { return sys0(SYS_getppid); }
uid_t geteuid(void) { return sys0(SYS_geteuid); }
gid_t getgid(void) { return sys0(SYS_getgid); }
gid_t getegid(void) { return sys0(SYS_getegid); }
int getgroups(int n, gid_t *list) { return fail(sys2(SYS_getgroups, n, list)); }
#ifdef __FreeBSD__
/* CPU_LEVEL_WHICH, CPU_WHICH_PID; id_t is 64-bit, two words on i386 */
#ifdef __i386__
int sched_getaffinity(pid_t pid, size_t n, void *mask) { return fail(sys6(SYS_cpuset_getaffinity, 3, 2, pid ? pid : -1, pid ? 0 : -1, n, (long)mask)); }
#else
int sched_getaffinity(pid_t pid, size_t n, void *mask) { return fail(sys6(SYS_cpuset_getaffinity, 3, 2, pid ? pid : -1, n, (long)mask, 0)); }
#endif
#else
int sched_getaffinity(pid_t pid, size_t n, void *mask) { return fail(sys3(SYS_sched_getaffinity, pid, n, mask)); }
#endif
ssize_t getrandom(void *buf, size_t n, unsigned flags) { return fail(sys3(SYS_getrandom, buf, n, flags)); }
#ifdef __FreeBSD__
#ifdef __i386__
ssize_t pread(int fd, void *buf, size_t n, off_t off) { return fail(sys6(SYS_pread, fd, (long)buf, n, (long)off, (long)(off >> 32), 0)); }
#else
ssize_t pread(int fd, void *buf, size_t n, off_t off) { return fail(sys6(SYS_pread, fd, (long)buf, n, off, 0, 0)); }
#endif
#ifdef __i386__
ssize_t pwrite(int fd, const void *buf, size_t n, off_t off) { return fail(sys6(SYS_pwrite, fd, (long)buf, n, (long)off, (long)(off >> 32), 0)); }
#else
ssize_t pwrite(int fd, const void *buf, size_t n, off_t off) { return fail(sys6(SYS_pwrite, fd, (long)buf, n, off, 0, 0)); }
#endif
#elif defined(__i386__)
ssize_t pread(int fd, void *buf, size_t n, off_t off) { return fail(sys6(SYS_pread64, fd, (long)buf, n, (long)off, (long)(off >> 32), 0)); }
ssize_t pwrite(int fd, const void *buf, size_t n, off_t off) { return fail(sys6(SYS_pwrite64, fd, (long)buf, n, (long)off, (long)(off >> 32), 0)); }
#else
ssize_t pread(int fd, void *buf, size_t n, off_t off) { return fail(sys6(SYS_pread64, fd, (long)buf, n, off, 0, 0)); }
ssize_t pwrite(int fd, const void *buf, size_t n, off_t off) { return fail(sys6(SYS_pwrite64, fd, (long)buf, n, off, 0, 0)); }
#endif
int setuid(uid_t u) { return fail(sys1(SYS_setuid, u)); }
int setgid(gid_t g) { return fail(sys1(SYS_setgid, g)); }
int chroot(const char *path) { return fail(sys1(SYS_chroot, path)); }
#define major(d) ((unsigned)((((d) >> 32) & 0xfffff000) | (((d) >> 8) & 0xfff)))
#define minor(d) ((unsigned)((((d) >> 12) & 0xffffff00) | ((d) & 0xff)))
#define makedev(ma, mi) ((dev_t)((((unsigned long long)(ma) & 0xfffff000ULL) << 32) | (((unsigned long long)(ma) & 0xfffULL) << 8) | \
                                 (((unsigned long long)(mi) & 0xffffff00ULL) << 12) | ((unsigned long long)(mi) & 0xffULL)))

/* ---- characters ---- */
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c | 32) >= 'a' && (c | 32) <= 'z'; }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isspace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isxdigit(int c) { return isdigit(c) || ((c | 32) >= 'a' && (c | 32) <= 'f'); }
int isprint(int c) { return c >= 32 && c < 127; }
int ispunct(int c) { return isprint(c) && c != ' ' && !isalnum(c); }   /* [rifle] */
int toupper(int c) { return islower(c) ? c - 32 : c; }
int tolower(int c) { return isupper(c) ? c + 32 : c; }

/* ---- strings ---- */
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && *a == *b; n--) a++, b++;
    return n ? (unsigned char)*a - (unsigned char)*b : 0;
}
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)); return r; }
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return NULL; } }
char *strrchr(const char *s, int c) { const char *r = NULL; for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; } }
char *strstr(const char *h, const char *n)
{
    size_t l = strlen(n);
    for (; *h; h++) if (!strncmp(h, n, l)) return (char *)h;
    return l ? NULL : (char *)h;
}
char *strpbrk(const char *s, const char *set) { for (; *s; s++) if (strchr(set, *s)) return (char *)s; return NULL; }
void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n)
{
    char *a = d; const char *b = s;
    if (a < b) while (n--) *a++ = *b++;
    else while (n--) a[n] = b[n];
    return d;
}
void *memset(void *d, int c, size_t n) { char *a = d; while (n--) *a++ = c; return d; }
int memcmp(const void *x, const void *y, size_t n)
{
    const unsigned char *a = x, *b = y;
    for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
    return 0;
}
void *memchr(const void *s, int c, size_t n) { const unsigned char *p = s; for (; n; n--, p++) if (*p == (unsigned char)c) return (void *)p; return NULL; }
/* the messages are glibc's, so what rifle says matches what everyone's scripts expect [rifle] */
static const struct { int e; const char *m; } c_errlist[] = {
    { EPERM, "Operation not permitted" }, { ENOENT, "No such file or directory" }, { ESRCH, "No such process" },
    { EINTR, "Interrupted system call" }, { EIO, "Input/output error" }, { ENXIO, "No such device or address" },
    { E2BIG, "Argument list too long" }, { ENOEXEC, "Exec format error" }, { EBADF, "Bad file descriptor" },
    { ECHILD, "No child processes" }, { EAGAIN, "Resource temporarily unavailable" }, { ENOMEM, "Cannot allocate memory" },
    { EACCES, "Permission denied" }, { EFAULT, "Bad address" }, { EBUSY, "Device or resource busy" },
    { EEXIST, "File exists" }, { EXDEV, "Invalid cross-device link" }, { ENODEV, "No such device" },
    { ENOTDIR, "Not a directory" }, { EISDIR, "Is a directory" }, { EINVAL, "Invalid argument" },
    { ENFILE, "Too many open files in system" }, { EMFILE, "Too many open files" },
    { ENOTTY, "Inappropriate ioctl for device" }, { ETXTBSY, "Text file busy" }, { EFBIG, "File too large" },
    { ENOSPC, "No space left on device" }, { ESPIPE, "Illegal seek" }, { EROFS, "Read-only file system" },
    { EMLINK, "Too many links" }, { EPIPE, "Broken pipe" }, { EDOM, "Numerical argument out of domain" },
    { ERANGE, "Numerical result out of range" }, { EDEADLK, "Resource deadlock avoided" },
    { ENAMETOOLONG, "File name too long" }, { ENOSYS, "Function not implemented" },
    { ENOTEMPTY, "Directory not empty" }, { ELOOP, "Too many levels of symbolic links" },
    { ENODATA, "No data available" }, { EOVERFLOW, "Value too large for defined data type" },
    { EILSEQ, "Invalid or incomplete multibyte or wide character" }, { EOPNOTSUPP, "Operation not supported" },
    { ETIMEDOUT, "Connection timed out" }, { ESTALE, "Stale file handle" }, { EDQUOT, "Disk quota exceeded" },
};
int snprintf(char *buf, size_t cap, const char *fmt, ...);
char *strerror(int e)
{
    static char unknown[32];
    unsigned i;
    for (i = 0; i < sizeof c_errlist / sizeof c_errlist[0]; i++) if (c_errlist[i].e == e) return (char *)c_errlist[i].m;
    snprintf(unknown, sizeof unknown, "Unknown error %d", e);
    return unknown;
}

/* ---- memory ----
 * [rifle] small blocks (up to 2032 bytes) come from 256K chunks and go on a list for their size when freed, big
 * blocks are their own mmap and grow with mremap. every block has 16 bytes in front of it holding its size. */
#define MALLOC_BIG 2048
static void *malloc_lists[12];
static char *malloc_cur, *malloc_end;
static void *c_mmap(size_t len)
{
#if defined(__FreeBSD__) && defined(__i386__)
    long p = sys8(SYS_mmap, 0, len, PROT_READ | PROT_WRITE, 0x1002 /* private, anonymous */, -1, 0, 0, 0);
#elif defined(__FreeBSD__)
    long p = sys6(SYS_mmap, 0, len, PROT_READ | PROT_WRITE, 0x1002 /* private, anonymous */, -1, 0);
#else
    long p = sys6(SYS_mmap, 0, len, PROT_READ | PROT_WRITE, 0x22 /* private, anonymous */, -1, 0);
#endif
    return (p < 0 && p > -4096) ? NULL : (void *)p;
}
static void *malloc_raw_(size_t n)
{
    size_t need = n + 16;
    if (need < n) { errno = ENOMEM; return NULL; }
    if (need <= MALLOC_BIG) {
        size_t sz = 32; int cl = 5;
        while (sz < need) { sz <<= 1; cl++; }
        char *b = malloc_lists[cl];
        if (b) { malloc_lists[cl] = *(void **)(b + 16); return b + 16; }
        if (malloc_cur + sz > malloc_end) {
            malloc_cur = c_mmap(256 * 1024);
            if (!malloc_cur) { malloc_end = NULL; errno = ENOMEM; return NULL; }
            malloc_end = malloc_cur + 256 * 1024;
        }
        b = malloc_cur; malloc_cur += sz;
        *(size_t *)b = sz;
        return b + 16;
    }
    size_t len = (need + 4095) & ~4095UL;
    if (len < need) { errno = ENOMEM; return NULL; }
    char *p = c_mmap(len);
    if (!p) { errno = ENOMEM; return NULL; }
    *(size_t *)p = len;
    return p + 16; /* 16: what a long double or an SSE value wants */
}
void *malloc(size_t n) { void *p; C_LOCK(c_heap_lock); p = malloc_raw_(n); C_UNLOCK(c_heap_lock); return p; }
static void free_raw_(void *p)
{
    if (!p) return;
    char *h = (char *)p - 16;
    size_t sz = *(size_t *)h;
    if (sz == 1) { free_raw_(*(char **)(h + 8)); return; }     /* posix_memalign's */
    if (sz <= MALLOC_BIG) {
        int cl = 5; size_t c = 32;
        while (c < sz) { c <<= 1; cl++; }
        *(void **)p = malloc_lists[cl]; malloc_lists[cl] = h;
    } else sys2(SYS_munmap, h, sz);
}
void free(void *p) { C_LOCK(c_heap_lock); free_raw_(p); C_UNLOCK(c_heap_lock); }
void *calloc(size_t n, size_t m)
{
    size_t total = n * m;
    if (m && total / m != n) { errno = ENOMEM; return NULL; }
    void *p = malloc(total);
    if (p && total + 16 <= MALLOC_BIG) memset(p, 0, total); /* big blocks come from mmap, already zero */
    return p;
}
void *realloc(void *p, size_t n)
{
    if (!p) return malloc(n);
    char *h = (char *)p - 16;
    size_t sz = *(size_t *)h, old = sz - 16;
    if (sz == 1) { char *o = *(char **)(h + 8); old = *(size_t *)(o - 16) - 16 - ((char *)p - o); sz = 0; }
    if (n <= old) return p;
#ifndef __FreeBSD__    /* no mremap */
    if (sz > MALLOC_BIG && n + 16 > n) {
        size_t len = (n + 16 + 4095) & ~4095UL;
        long q = sys6(SYS_mremap, (long)h, sz, len, 1 /* may move */, 0, 0);
        if (q < 0 && q > -4096) { errno = ENOMEM; return NULL; }
        *(size_t *)q = len;
        return (char *)q + 16;
    }
#endif
    void *q = malloc(n);
    if (q) { memcpy(q, p, old); free(p); }
    return q;
}
size_t strspn(const char *s, const char *set) { size_t n = 0; while (s[n] && strchr(set, s[n])) n++; return n; }  /* [rifle] */
size_t strcspn(const char *s, const char *set) { size_t n = 0; while (s[n] && !strchr(set, s[n])) n++; return n; }
int strcasecmp(const char *a, const char *b) { while (*a && tolower(*a) == tolower(*b)) a++, b++; return tolower((unsigned char)*a) - tolower((unsigned char)*b); }
int strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && tolower(*a) == tolower(*b); n--) a++, b++;
    return n ? tolower((unsigned char)*a) - tolower((unsigned char)*b) : 0;
}
void *memrchr(const void *s, int c, size_t n) { const unsigned char *p = (const unsigned char *)s + n; while (n--) if (*--p == (unsigned char)c) return (void *)p; return NULL; }
char *strndup(const char *s, size_t n) { size_t l = 0; char *d; while (l < n && s[l]) l++; d = malloc(l + 1); if (!d) return NULL; memcpy(d, s, l); d[l] = 0; return d; }
char *stpcpy(char *d, const char *s) { while ((*d = *s++)) d++; return d; }
int abs(int x) { return x < 0 ? -x : x; }
long labs(long x) { return x < 0 ? -x : x; }
char *strdup(const char *s) { char *d = malloc(strlen(s) + 1); return d ? strcpy(d, s) : NULL; }

/* ---- numbers from text ---- */
static int digit_of(int c) { return isdigit(c) ? c - '0' : isalpha(c) ? (c | 32) - 'a' + 10 : 99; }
unsigned long long strtoull(const char *s, char **end, int base)
{
    const char *p = s; unsigned long long v = 0; int neg = 0, any = 0;
    while (isspace(*p)) p++;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] | 32) == 'x' && isxdigit(p[2])) { p += 2; base = 16; }
    else if (base == 0) base = *p == '0' ? 8 : 10;
    for (; digit_of(*p) < base; p++, any = 1) v = v * base + digit_of(*p);
    if (end) *end = (char *)(any ? p : s);
    return neg ? -v : v;
}
long long strtoll(const char *s, char **end, int base) { return (long long)strtoull(s, end, base); }
unsigned long strtoul(const char *s, char **end, int base) { return strtoull(s, end, base); }
long strtol(const char *s, char **end, int base) { return strtoull(s, end, base); }
int atoi(const char *s) { return strtol(s, NULL, 10); }
long atol(const char *s) { return strtol(s, NULL, 10); }
long long atoll(const char *s) { return strtoll(s, NULL, 10); }

long double ldexpl(long double x, int e)
{
    while (e > 0) { x *= 2; e--; }
    while (e < 0) { x /= 2; e++; }
    return x;
}
double ldexp(double x, int e) { return ldexpl(x, e); }
/* decimal and hex floating point. good to the last digit or so, not correctly rounded in every case */
long double strtold(const char *s, char **end)
{
    const char *p = s; long double v = 0; int neg = 0, any = 0, ex = 0;
    while (isspace(*p)) p++;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    if (p[0] == '0' && (p[1] | 32) == 'x') {
        p += 2;
        for (; isxdigit(*p); p++, any = 1) v = v * 16 + digit_of(*p);
        if (*p == '.') for (p++; isxdigit(*p); p++, any = 1) { v = v * 16 + digit_of(*p); ex -= 4; }
        if (any && (*p | 32) == 'p') { char *e2; long x = strtol(p + 1, &e2, 10); if (e2 != p + 1) { ex += x; p = e2; } }
        v = ldexpl(v, ex);
    } else {
        for (; isdigit(*p); p++, any = 1) v = v * 10 + (*p - '0');
        if (*p == '.') for (p++; isdigit(*p); p++, any = 1) { v = v * 10 + (*p - '0'); ex--; }
        if (any && (*p | 32) == 'e') { char *e2; long x = strtol(p + 1, &e2, 10); if (e2 != p + 1) { ex += x; p = e2; } }
        for (; ex > 0; ex--) v *= 10;
        for (; ex < 0; ex++) v /= 10;
    }
    if (end) *end = (char *)(any ? p : s);
    return neg ? -v : v;
}
double strtod(const char *s, char **end) { return strtold(s, end); }
float strtof(const char *s, char **end) { return strtold(s, end); }
double atof(const char *s) { return strtod(s, NULL); }

/* ---- sorting ---- */
static void swap_bytes(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *))
{
    /* shell sort: short, no recursion, fine for the sizes a compiler sorts */
    char *b = base; size_t gap, i, j;
    for (gap = n / 2; gap; gap /= 2)
        for (i = gap; i < n; i++)
            for (j = i; j >= gap && cmp(b + (j - gap) * size, b + j * size) > 0; j -= gap)
                swap_bytes(b + (j - gap) * size, b + j * size, size);
}

/* ---- jumps ---- */
typedef long jmp_buf[8];
int setjmp(jmp_buf b);
__attribute__((noreturn)) void longjmp(jmp_buf b, int v);
#ifdef __i386__
__asm__(".text\n.global setjmp\n.global _setjmp\nsetjmp:\n_setjmp:\n"
        " mov 4(%esp),%eax\n mov %ebx,(%eax)\n mov %esi,4(%eax)\n mov %edi,8(%eax)\n mov %ebp,12(%eax)\n"
        " lea 4(%esp),%ecx\n mov %ecx,16(%eax)\n mov (%esp),%ecx\n mov %ecx,20(%eax)\n xor %eax,%eax\n ret\n"
        ".global longjmp\nlongjmp:\n"
        " mov 4(%esp),%edx\n mov 8(%esp),%eax\n test %eax,%eax\n jnz 1f\n inc %eax\n1:\n"
        " mov (%edx),%ebx\n mov 4(%edx),%esi\n mov 8(%edx),%edi\n mov 12(%edx),%ebp\n mov 16(%edx),%esp\n jmp *20(%edx)\n");
#else
__asm__(".text\n.global setjmp\n.global _setjmp\nsetjmp:\n_setjmp:\n"
        " mov %rbx,(%rdi)\n mov %rbp,8(%rdi)\n mov %r12,16(%rdi)\n mov %r13,24(%rdi)\n mov %r14,32(%rdi)\n"
        " mov %r15,40(%rdi)\n lea 8(%rsp),%rdx\n mov %rdx,48(%rdi)\n mov (%rsp),%rdx\n mov %rdx,56(%rdi)\n"
        " xor %eax,%eax\n ret\n"
        ".global longjmp\nlongjmp:\n"
        " mov %esi,%eax\n test %eax,%eax\n jnz 1f\n inc %eax\n1:\n"
        " mov (%rdi),%rbx\n mov 8(%rdi),%rbp\n mov 16(%rdi),%r12\n mov 24(%rdi),%r13\n mov 32(%rdi),%r14\n"
        " mov 40(%rdi),%r15\n mov 48(%rdi),%rsp\n jmp *56(%rdi)\n");
#endif

/* ---- time ---- */
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; long tm_gmtoff; const char *tm_zone; };
/* s + off as a date. -1: the year does not fit */
static int c_tmof(long long s, long off, int dst, const char *zone, struct tm *r)
{
    long long days, era, y;
    int rem, doe, yoe, doy, mp;
    if (s > (1LL << 62) || s < -(1LL << 62)) { errno = EOVERFLOW; return -1; }
    s += off; days = s / 86400; rem = s % 86400;
    if (rem < 0) { rem += 86400; days--; }
    r->tm_hour = rem / 3600; r->tm_min = rem / 60 % 60; r->tm_sec = rem % 60;
    r->tm_wday = ((int)(days % 7) + 11) % 7;
    days += 719468;     /* years from March, eras of 400 */
    era = (days >= 0 ? days : days - 146096) / 146097;
    doe = days - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    r->tm_mday = doy - (153 * mp + 2) / 5 + 1;
    r->tm_mon = mp < 10 ? mp + 2 : mp - 10;
    y = yoe + era * 400 + (r->tm_mon < 2);
    if (y - 1900 != (int)(y - 1900)) { errno = EOVERFLOW; return -1; }
    r->tm_year = y - 1900;
    r->tm_yday = r->tm_mon < 2 ? doy - 306 : doy + 59 + (y % 4 == 0 && (y % 100 || y % 400 == 0));
    r->tm_isdst = dst; r->tm_gmtoff = off; r->tm_zone = zone;
    return 0;
}
struct tm *gmtime_r(const time_t *t, struct tm *out) { return c_tmof(*t, 0, 0, "UTC", out) ? NULL : out; }
struct tm *gmtime(const time_t *t) { static struct tm r; return gmtime_r(t, &r); }
struct timeval { long tv_sec, tv_usec; };
int gettimeofday(struct timeval *tv, void *tz) { (void)tz; return fail(sys2(SYS_gettimeofday, tv, 0)); }

/* ---- files with buffers ----
 * a FILE reads or writes through one buffer. write: n bytes wait to go out. read: [pos, n) is what is left.
 * ug is a pushed back character plus one, mode is 0 full, 1 line, 2 none buffered, 3 not asked yet */
/* libc-chamesle.so: starts like glibc's FILE (or FreeBSD's __sFILE with C_FBSD_FILE),
 * buffer pointers kept 0 so the inline getc/putc always call in */
typedef struct FILE {
#ifdef C_GLIBC_FILE
    int g_flags; char *g_io[8];
#endif
#ifdef C_FBSD_FILE
    unsigned char *b_p; int b_r, b_w; short b_flags, b_file; unsigned char *b_base; int b_size, b_lbfsize;
#endif
    int fd, write, err, eof, n, pos, line, ug, mode, rd, wr, pid, append; struct FILE *next; char buf[4096];
} FILE;
typedef long fpos_t;
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2
#ifdef C_FBSD_FILE
static FILE files_std[3] = { { .b_flags = 0x10, .b_file = 0, .fd = 0, .write = 0, .mode = 3, .rd = 1 }, { .b_flags = 0x10, .b_file = 1, .fd = 1, .write = 1, .mode = 3, .wr = 1 },
    { .b_flags = 0x10, .b_file = 2, .fd = 2, .write = 1, .mode = 2, .wr = 1 } };
#else
static FILE files_std[3] = { { .fd = 0, .write = 0, .mode = 3, .rd = 1 }, { .fd = 1, .write = 1, .mode = 3, .wr = 1 }, { .fd = 2, .write = 1, .mode = 2, .wr = 1 } };
#endif
static FILE *c_files;
/*nosplit*/
#ifdef C_DECLS_ONLY
extern FILE *stdin, *stdout, *stderr;
#else
FILE *stdin = &files_std[0], *stdout = &files_std[1], *stderr = &files_std[2];
#endif
#define EOF (-1)
#define BUFSIZ 4096
#define FILENAME_MAX 4096
#define FOPEN_MAX 16
#define L_tmpnam 20
#define TMP_MAX 238328

static int flush_one(FILE *f)
{
    if (f->write && f->n) {
        int off = 0;
        while (off < f->n) { ssize_t w = write(f->fd, f->buf + off, f->n - off); if (w <= 0) { if (w < 0 && errno == EINTR) continue; f->err = 1; break; } off += w; }
        f->n = 0;
    }
    return f->err ? EOF : 0;
}
static int fflush_raw_(FILE *f)
{
    if (!f) {
        FILE *p;
        int r = 0;
        for (p = c_files; p; p = p->next) if (flush_one(p)) r = EOF;
        for (p = files_std; p < files_std + 3; p++) if (flush_one(p)) r = EOF;
        return r;
    }
    if (!f->write && f->n > f->pos && f->rd && !f->wr) return 0;
    return flush_one(f);
}
int fflush(FILE *f) { int r; C_LOCK(c_stdio_lock); r = fflush_raw_(f); if (f) C_FSYNC(f); C_FFLUSHED(f); C_UNLOCK(c_stdio_lock); return r; }
/* going from writing to reading, or back: whatever is buffered goes first, or the file position is put right */
static int switch_to(FILE *f, int writing)
{
    if (writing && !f->write) {
        if (f->n > f->pos || f->ug) lseek(f->fd, -(long)(f->n - f->pos) - (f->ug ? 1 : 0), SEEK_CUR);
        f->n = f->pos = 0; f->ug = 0; f->write = 1;
    } else if (!writing && f->write) {
        if (flush_one(f)) return -1;
        f->n = f->pos = 0; f->write = 0;
    }
    return 0;
}
static int open_flags(const char *mode)
{
    int f = mode[0] == 'r' ? O_RDONLY : mode[0] == 'w' ? O_WRONLY | O_CREAT | O_TRUNC : O_WRONLY | O_CREAT | O_APPEND;
    const char *m;
    if (strchr(mode, '+')) f = (f & ~(O_RDONLY | O_WRONLY)) | O_RDWR;
    for (m = mode; *m; m++) { if (*m == 'x') f |= O_EXCL; else if (*m == 'e') f |= O_CLOEXEC; }
    return f;
}
FILE *fdopen(int fd, const char *mode)
{
    FILE *f = calloc(1, sizeof *f);
    if (!f) return NULL;
    f->fd = fd; f->mode = 3;
    f->rd = mode[0] == 'r' || strchr(mode, '+') != NULL;
    f->wr = mode[0] != 'r' || strchr(mode, '+') != NULL;
    f->write = !f->rd;
    f->append = mode[0] == 'a';
    f->next = c_files; c_files = f;
    C_FSYNC(f);
    return f;
}
FILE *fopen(const char *path, const char *mode)
{
    int fd;
    if (mode[0] != 'r' && mode[0] != 'w' && mode[0] != 'a') { errno = EINVAL; return NULL; }
    fd = open(path, open_flags(mode), 0666);
    return fd < 0 ? NULL : fdopen(fd, mode);
}
FILE *freopen(const char *path, const char *mode, FILE *f)
{
    int fd;
    fflush(f);
    if (!path) return f;
    if ((fd = open(path, open_flags(mode), 0666)) < 0) return NULL;
    dup2(fd, f->fd); close(fd);
    f->rd = mode[0] == 'r' || strchr(mode, '+') != NULL;
    f->wr = mode[0] != 'r' || strchr(mode, '+') != NULL;
    f->write = !f->rd; f->n = f->pos = f->err = f->eof = f->ug = 0;
    C_FSYNC(f);
    return f;
}
int fclose(FILE *f)
{
    int r = flush_one(f);
    FILE **pp;
    C_FCLOSED(f);
    close(f->fd);
    for (pp = &c_files; *pp; pp = &(*pp)->next) if (*pp == f) { *pp = f->next; break; }
    if (f < files_std || f > files_std + 2) free(f);
    return r;
}
int setvbuf(FILE *f, char *buf, int mode, size_t size) { (void)buf; (void)size; flush_one(f); f->mode = mode; return 0; }
void setbuf(FILE *f, char *buf) { setvbuf(f, buf, buf ? _IOFBF : _IONBF, BUFSIZ); }
void setbuffer(FILE *f, char *buf, size_t size) { setvbuf(f, buf, buf ? _IOFBF : _IONBF, size); }
void setlinebuf(FILE *f) { setvbuf(f, NULL, _IOLBF, 0); }
/* stdout is flushed at every newline when it's a terminal, and when it's a pipe or a file only when full, like
 * everything else does. stderr always goes out at once [rifle] */
static size_t fwrite_raw_(const void *p, size_t size, size_t n, FILE *f)
{
    const char *s = p; size_t len = size * n, left = len;
    if (size && len / size != n) return 0;
    if (!f->wr && f->rd) { f->err = 1; errno = EBADF; return 0; }
    if (switch_to(f, 1)) return 0;
    if (f->append) lseek(f->fd, 0, SEEK_END);
    while (left) {
        size_t room = BUFSIZ - f->n, c = left < room ? left : room;
        memcpy(f->buf + f->n, s, c);
        f->n += c; s += c; left -= c;
        if (f->n == BUFSIZ) flush_one(f);
    }
    if (f->mode == 3) { int e = errno; f->mode = f == stdout ? (isatty(1) ? _IOLBF : _IOFBF) : _IOFBF; errno = e; }   /* isatty says ENOTTY: not the caller's error */
    if (f->mode == _IONBF) flush_one(f);
    else if (f->mode == _IOLBF && len && memchr(p, '\n', len)) flush_one(f);
    return f->err ? 0 : n;
}
size_t fwrite(const void *p, size_t size, size_t n, FILE *f) { size_t r; C_LOCK(c_stdio_lock); r = fwrite_raw_(p, size, n, f); if (f) C_FSYNC(f); C_UNLOCK(c_stdio_lock); return r; }
int fputc(int c, FILE *f) { unsigned char ch = c; return fwrite(&ch, 1, 1, f) ? ch : EOF; }
int putc(int c, FILE *f) { return fputc(c, f); }
int putchar(int c) { return fputc(c, stdout); }
int fputs(const char *s, FILE *f) { size_t l = strlen(s); return l && !fwrite(s, 1, l, f) ? EOF : 0; }
int puts(const char *s) { if (fputs(s, stdout) == EOF) return EOF; return putchar('\n') == EOF ? EOF : 0; }
static int fill(FILE *f)
{
    ssize_t r;
    if (!f->rd && f->wr) { f->err = 1; errno = EBADF; return EOF; }
    if (switch_to(f, 0)) return EOF;
    if (f == stdin) fflush(stdout);
    do r = read(f->fd, f->buf, BUFSIZ); while (r < 0 && errno == EINTR);
    if (r <= 0) { if (r < 0) f->err = 1; else f->eof = 1; f->n = f->pos = 0; return EOF; }
    f->n = r; f->pos = 0;
    return 0;
}
static int fgetc_raw_(FILE *f)
{
    if (f->ug) { int c = f->ug - 1; f->ug = 0; return c; }
    if (f->write || f->pos == f->n) { if (fill(f) == EOF) return EOF; }
    return (unsigned char)f->buf[f->pos++];
}
int fgetc(FILE *f) { int r; C_LOCK(c_stdio_lock); r = fgetc_raw_(f); if (f) C_FSYNC(f); C_UNLOCK(c_stdio_lock); return r; }
static int ungetc_raw_(int c, FILE *f)
{
    if (c == EOF || f->ug) return EOF;
    if (f->write && switch_to(f, 0)) return EOF;
    f->ug = (unsigned char)c + 1; f->eof = 0;
    return (unsigned char)c;
}
int ungetc(int c, FILE *f) { int r; C_LOCK(c_stdio_lock); r = ungetc_raw_(c, f); if (f) C_FSYNC(f); C_UNLOCK(c_stdio_lock); return r; }
int getc(FILE *f) { return fgetc(f); }
int getchar(void) { return fgetc(stdin); }
static size_t fread_raw_(void *p, size_t size, size_t n, FILE *f)
{
    char *d = p; size_t len = size * n, i = 0; int c;
    if (size && len / size != n) return 0;
    while (i < len) {
        if (!f->ug && !f->write && f->pos < f->n) {
            size_t c2 = f->n - f->pos; if (c2 > len - i) c2 = len - i;
            memcpy(d + i, f->buf + f->pos, c2); f->pos += c2; i += c2;
        } else if ((c = fgetc(f)) == EOF) break;
        else d[i++] = c;
    }
    return size ? i / size : 0;
}
size_t fread(void *p, size_t size, size_t n, FILE *f) { size_t r; C_LOCK(c_stdio_lock); r = fread_raw_(p, size, n, f); if (f) C_FSYNC(f); C_UNLOCK(c_stdio_lock); return r; }
char *fgets(char *s, int n, FILE *f)
{
    int i = 0, c;
    if (n < 1) return NULL;
    while (i < n - 1 && (c = fgetc(f)) != EOF) { s[i++] = c; if (c == '\n') break; }
    s[i] = 0;
    return i ? s : NULL;
}
int feof(FILE *f) { return f->eof; }
int ferror(FILE *f) { return f->err; }
void clearerr(FILE *f) { f->err = f->eof = 0; C_FSYNC(f); }
int fileno(FILE *f) { return f->fd; }
int fseek(FILE *f, long off, int whence)
{
    if (f->write) { if (flush_one(f)) return -1; }
    else if (whence == SEEK_CUR) off -= (f->n - f->pos) + (f->ug ? 1 : 0);
    f->n = f->pos = 0; f->eof = 0; f->ug = 0; C_FSYNC(f);
    return lseek(f->fd, off, whence) < 0 ? -1 : 0;
}
long ftell(FILE *f)
{
    long p = lseek(f->fd, 0, SEEK_CUR);
    return p < 0 ? -1 : f->write ? p + f->n : p - (f->n - f->pos) - (f->ug ? 1 : 0);
}
int fseeko(FILE *f, off_t off, int whence) { return fseek(f, off, whence); }
off_t ftello(FILE *f) { return ftell(f); }
void rewind(FILE *f) { fseek(f, 0, SEEK_SET); f->err = 0; C_FSYNC(f); }
int fgetpos(FILE *f, fpos_t *p) { long v = ftell(f); if (v < 0) return -1; *p = v; return 0; }
int fsetpos(FILE *f, const fpos_t *p) { return fseek(f, *p, SEEK_SET); }
int remove(const char *path) { if (unlink(path) == 0) return 0; if (errno == EISDIR || errno == EPERM) return rmdir(path); return -1; }
void flockfile(FILE *f) { (void)f; }
void funlockfile(FILE *f) { (void)f; }
int ftrylockfile(FILE *f) { (void)f; return 0; }
int getc_unlocked(FILE *f) { return fgetc(f); }
int getchar_unlocked(void) { return fgetc(stdin); }
int putc_unlocked(int c, FILE *f) { return fputc(c, f); }
int putchar_unlocked(int c) { return fputc(c, stdout); }
size_t fread_unlocked(void *p, size_t s, size_t n, FILE *f) { return fread(p, s, n, f); }
size_t fwrite_unlocked(const void *p, size_t s, size_t n, FILE *f) { return fwrite(p, s, n, f); }
int fflush_unlocked(FILE *f) { return fflush(f); }
int feof_unlocked(FILE *f) { return f->eof; }
int ferror_unlocked(FILE *f) { return f->err; }
void perror(const char *s) { fflush(stdout); if (s && *s) { fputs(s, stderr); fputs(": ", stderr); } fputs(strerror(errno), stderr); fputc('\n', stderr); }

/* ---- printf ----
 * flags - + space # 0, width and precision (numbers or *), sizes hh h l ll z j t L,
 * conversions d i u o x X c s p f F e E g G and %% */
struct out { char *buf; size_t cap, len; FILE *f; };
static void out_c(struct out *o, char c)
{
    if (o->f) fputc(c, o->f);
    else if (o->len + 1 < o->cap) o->buf[o->len] = c;
    o->len++;
}
static void out_pad(struct out *o, char c, int n) { while (n-- > 0) out_c(o, c); }
static void out_field(struct out *o, const char *pre, const char *s, int len, int width, int left, int zero)
{
    int plen = strlen(pre), pad = width - plen - len;
    if (!left && !zero) out_pad(o, ' ', pad);
    while (*pre) out_c(o, *pre++);
    if (!left && zero) out_pad(o, '0', pad);
    while (len-- > 0) out_c(o, *s++);
    if (left) out_pad(o, ' ', pad);
}
/* a long double as digits: fixed (f), exponent (e) or the shorter of both (g) */
static int fmt_float(char *b, long double v, int prec, char conv, int alt)
{
    int n = 0, e = 0, i, upper = conv == 'E' || conv == 'G' || conv == 'F';
    char c = conv | 32;
    if (v != v) { strcpy(b, upper ? "NAN" : "nan"); return 3; }
    if (v > 1e4900L || v < -1e4900L) { strcpy(b, upper ? "INF" : "inf"); return 3; }
    if (prec < 0) prec = 6;
    if (v != 0) { long double a = v < 0 ? -v : v; while (a >= 10) { a /= 10; e++; } while (a < 1) { a *= 10; e--; } }
    if (c == 'g') {
        if (prec == 0) prec = 1;
        c = (e < -4 || e >= prec) ? 'e' : 'f';
        prec = c == 'e' ? prec - 1 : prec - 1 - e;
        if (prec < 0) prec = 0;
        if (!alt) alt = -1; /* -1: drop the trailing zeros */
    }
    long double a = v < 0 ? -v : v, r = 0.5L;
    if (c == 'e') { if (v != 0) { for (i = 0; i < e; i++) a /= 10; for (i = 0; i > e; i--) a *= 10; } }
    for (i = 0; i < prec; i++) r /= 10;
    a += r;
    if (c == 'e' && a >= 10) { a /= 10; e++; }
    long double ip = 1; int idig = 1;
    while (ip * 10 <= a) { ip *= 10; idig++; }
    for (i = 0; i < idig; i++) { int d = (int)(a / ip); if (d > 9) d = 9; b[n++] = '0' + d; a -= d * ip; ip /= 10; }
    if (prec > 0 || alt > 0) b[n++] = '.';
    for (i = 0; i < prec; i++) { a *= 10; int d = (int)a; if (d > 9) d = 9; b[n++] = '0' + d; a -= d; }
    if (alt < 0 && prec > 0) { while (b[n - 1] == '0') n--; if (b[n - 1] == '.') n--; }
    if (c == 'e') {
        b[n++] = upper ? 'E' : 'e'; b[n++] = e < 0 ? '-' : '+';
        if (e < 0) e = -e;
        if (e >= 100) b[n++] = '0' + e / 100;
        b[n++] = '0' + e / 10 % 10; b[n++] = '0' + e % 10;
    }
    b[n] = 0;
    return n;
}
#ifdef C_POSITIONAL
/* %2$s: the arguments are read in their order, then laid out in the format's, all of them on a made-up stack */
static int format_pos(struct out *o, const char *fmt, va_list ap);
static int c_is_pos(const char *f)
{
    for (; (f = strchr(f, '%')); f++) {
        const char *d = f + 1;
        while (*d >= '0' && *d <= '9') d++;
        if (d > f + 1 && *d == '$') return 1;
        if (*++f == 0) break;
    }
    return 0;
}
#endif
static int format(struct out *o, const char *fmt, va_list ap)
{
#ifdef C_POSITIONAL
    if (c_is_pos(fmt)) return format_pos(o, fmt, ap);
#endif
    for (; *fmt; fmt++) {
        if (*fmt != '%') { out_c(o, *fmt); continue; }
        int left = 0, plus = 0, space = 0, alt = 0, zero = 0, width = 0, prec = -1, size = 0;
        for (;; fmt++) {
            if (fmt[1] == '-') left = 1; else if (fmt[1] == '+') plus = 1; else if (fmt[1] == ' ') space = 1;
            else if (fmt[1] == '#') alt = 1; else if (fmt[1] == '0') zero = 1; else if (fmt[1] != '\'') break;     /* no grouping in C and UTF-8 */
        }
        fmt++;
        if (*fmt == '*') { width = va_arg(ap, int); if (width < 0) { left = 1; width = -width; } fmt++; }
        else while (isdigit(*fmt)) width = width * 10 + *fmt++ - '0';
        if (*fmt == '.') {
            fmt++; prec = 0;
            if (*fmt == '*') { prec = va_arg(ap, int); fmt++; }
            else while (isdigit(*fmt)) prec = prec * 10 + *fmt++ - '0';
        }
        for (;; fmt++) {
            if (*fmt == 'h') size = size == -1 ? -2 : -1;
            else if (*fmt == 'l') size++;
            else if (*fmt == 'j' || *fmt == 'q') size = 2;
            else if (*fmt == 'z' || *fmt == 't') size = sizeof(size_t) == 8 ? 2 : 0;
            else if (*fmt == 'L') size = 3;
            else break;
        }
        char b[128], *s = b; int len = 0; const char *pre = "";
        switch (*fmt) {
        case 'd': case 'i': {
            long long v = size >= 2 ? va_arg(ap, long long) : size == 1 ? va_arg(ap, long) : va_arg(ap, int);
            if (size == -1) v = (short)v; else if (size == -2) v = (signed char)v;
            unsigned long long u = v < 0 ? -(unsigned long long)v : v;
            pre = v < 0 ? "-" : plus ? "+" : space ? " " : "";
            char *p = b + sizeof b; *--p = 0;
            do *--p = '0' + u % 10; while (u /= 10);
            if (prec == 0 && v == 0) p++;
            while (prec > (int)(b + sizeof b - 1 - p)) *--p = '0';
            if (prec >= 0) zero = 0;
            out_field(o, pre, p, strlen(p), width, left, zero);
            continue;
        }
        case 'u': case 'o': case 'x': case 'X': case 'p': {
            unsigned long long u;
            int base = *fmt == 'o' ? 8 : *fmt == 'u' ? 10 : 16;
            const char *dig = *fmt == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            if (*fmt == 'p') { u = (uintptr_t)va_arg(ap, void *); alt = 1; }
            else u = size >= 2 ? va_arg(ap, unsigned long long) : size == 1 ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            if (size == -1) u = (unsigned short)u; else if (size == -2) u = (unsigned char)u;
            if (alt && base == 16 && u) pre = *fmt == 'X' ? "0X" : "0x";
            char *p = b + sizeof b; *--p = 0;
            do *--p = dig[u % base]; while (u /= base);
            if (prec == 0 && p[0] == '0' && !p[1] && *fmt != 'p') p++;
            while (prec > (int)(b + sizeof b - 1 - p)) *--p = '0';
            if (alt && base == 8 && *p != '0') *--p = '0';
            if (prec >= 0) zero = 0;
            out_field(o, pre, p, strlen(p), width, left, zero);
            continue;
        }
        case 'C': size = 1;     /* fallthrough */
        case 'c':
            if (size == 1) {        /* %lc: UTF-8 */
                unsigned c = va_arg(ap, int);
                int j;
                len = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
                for (j = len - 1; j > 0; j--, c >>= 6) b[j] = 0x80 | (c & 63);
                b[0] = len == 1 ? c : (0xf00 >> len) | c;
                break;
            }
            b[0] = va_arg(ap, int); len = 1; break;
        case 'S': size = 1;     /* fallthrough */
        case 's':
            if (size == 1) {        /* %ls: UTF-8 a character at a time, the precision counts bytes */
                const int *w = va_arg(ap, const int *);
                size_t n = 0, k, m = 0;
                char *t;
                if (!w) w = (const int[]){ '(', 'n', 'u', 'l', 'l', ')', 0 };
                while (w[m]) m++;
                if (!(t = malloc(m * 4 + 1))) continue;
                for (k = 0; k < m; k++) {
                    unsigned c = w[k];
                    int l = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4, j;
                    if (prec >= 0 && n + l > (size_t)prec) break;
                    for (j = l - 1; j > 0; j--, c >>= 6) t[n + j] = 0x80 | (c & 63);
                    t[n] = l == 1 ? c : (0xf00 >> l) | c;
                    n += l;
                }
                out_field(o, "", t, n, width, left, 0);
                free(t);
                continue;
            }
            s = va_arg(ap, char *); if (!s) s = "(null)"; len = strlen(s); if (prec >= 0 && prec < len) len = prec; break;
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': {
            long double v = size == 3 ? va_arg(ap, long double) : va_arg(ap, double);
            pre = v < 0 ? "-" : plus ? "+" : space ? " " : "";
            len = fmt_float(b, v, prec, *fmt, alt);
            out_field(o, pre, b, len, width, left, zero);
            continue;
        }
        case '%': b[0] = '%'; len = 1; break;
        case 'n': {             /* how much so far */
            void *w = va_arg(ap, void *);
            if (size == -2) *(signed char *)w = o->len; else if (size == -1) *(short *)w = o->len;
            else if (size == 0) *(int *)w = o->len; else *(long long *)w = o->len;
            continue;
        }
        default: out_c(o, '%'); out_c(o, *fmt); continue;
        }
        out_field(o, "", s, len, width, left, 0);
    }
    return o->len;
}
#ifdef C_POSITIONAL
static int format_pos(struct out *o, const char *fmt, va_list ap)
{
    enum { MAXA = 64 };
    char ty[MAXA + 1] = { 0 }, *nf = malloc(strlen(fmt) + 1), *w = nf;
    union { long long i; double d; long double l; } val[MAXA + 1];
    int use[MAXA * 3], nu = 0, top = 0, i, r;
    _Alignas(16) char stack[MAXA * 3 * 16];
    size_t off = 0;
    va_list v, made;
    const char *f = fmt;
    if (!nf) return -1;
    while (*f) {
        int n = 0, sz = 0, a;
        char t;
        if (*f != '%') { *w++ = *f++; continue; }
        if (f[1] == '%') { *w++ = *f++; *w++ = *f++; continue; }
        *w++ = *f++;
        for (a = 0; *f >= '0' && *f <= '9'; f++) a = a * 10 + *f - '0';
        if (*f != '$' || a < 1 || a > MAXA) { free(nf); errno = EINVAL; return -1; }
        f++;
        n = a;
        while (*f && strchr("-+ #0'123456789.*", *f)) {
            if (*f != '*') { *w++ = *f++; continue; }
            *w++ = *f++;            /* *N$: a width or a precision among the arguments */
            for (a = 0; *f >= '0' && *f <= '9'; f++) a = a * 10 + *f - '0';
            if (*f != '$' || a < 1 || a > MAXA || nu >= MAXA * 3 - 1) { free(nf); errno = EINVAL; return -1; }
            f++;
            ty[a] = 'i'; use[nu++] = a; if (a > top) top = a;
        }
        while (*f && strchr("hlqjztL", *f)) { if (*f == 'l') sz++; else if (*f == 'L') sz = 9; else if (*f != 'h') sz = 2; *w++ = *f++; }
        t = *f;
        if (!t) break;
        *w++ = *f++;
        ty[n] = strchr("aAeEfFgG", t) ? sz == 9 ? 'L' : 'd' : strchr("spnS", t) || sz ? 'l' : 'i';
        if (nu < MAXA * 3 - 1) use[nu++] = n;
        if (n > top) top = n;
    }
    *w = 0;
    va_copy(v, ap);
    for (i = 1; i <= top; i++) switch (ty[i]) {
        case 'd': val[i].d = va_arg(v, double); break;
        case 'L': val[i].l = va_arg(v, long double); break;
        case 'i': case 0: val[i].i = va_arg(v, int); break;
        default: val[i].i = va_arg(v, long long);
    }
    va_end(v);
    for (i = 0; i < nu; i++) {
        if (ty[use[i]] == 'L') { off = (off + 15) & ~15UL; memcpy(stack + off, &val[use[i]].l, 16); off += 16; }
        else { memcpy(stack + off, &val[use[i]], 8); off += 8; }
    }
    /* the ABI's va_list with its registers used up: everything comes from the stack */
    { struct { unsigned gp, fp; void *ov, *reg; } m = { 48, 176, stack, NULL }; memcpy(&made, &m, sizeof m); }
    r = format(o, nf, made);
    free(nf);
    return r;
}
#endif
int vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap)
{
    struct out o = { buf, cap, 0, NULL };
    int n = format(&o, fmt, ap);
    if (cap) buf[o.len < cap ? o.len : cap - 1] = 0;
    return n;
}
int vsprintf(char *buf, const char *fmt, va_list ap) { return vsnprintf(buf, (size_t)-1 / 2, fmt, ap); }
int vfprintf(FILE *f, const char *fmt, va_list ap) { struct out o = { NULL, 0, 0, f }; int r; C_LOCK(c_stdio_lock); r = format(&o, fmt, ap); C_FSYNC(f); C_UNLOCK(c_stdio_lock); return r; }
int vprintf(const char *fmt, va_list ap) { return vfprintf(stdout, fmt, ap); }
int snprintf(char *buf, size_t cap, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vsnprintf(buf, cap, fmt, ap); va_end(ap); return n; }
int sprintf(char *buf, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vsprintf(buf, fmt, ap); va_end(ap); return n; }
int fprintf(FILE *f, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vfprintf(f, fmt, ap); va_end(ap); return n; }
int printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); int n = vfprintf(stdout, fmt, ap); va_end(ap); return n; }

/* ---- the end of a program ---- */
void c_run_exit(void);
__attribute__((noreturn)) void exit(int code) { c_run_exit(); _exit(code); }
__attribute__((noreturn)) void abort(void) { fputs("abort\n", stderr); _exit(134); }
#define assert(x) ((x) ? (void)0 : (fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #x), abort()))

/* ---- paths ---- */
/* the absolute path, with . and .. taken out (links aren't followed, there are none to follow here) */
/* every link on the way is followed; what is not there is an error, ENOENT */
char *realpath(const char *path, char *out)
{
    char *r, *left, *seg, *p;
    size_t n = 0, cap = strlen(path) + PATH_MAX + 2;
    int links = 0;
    struct stat st;
    if (!*path) { errno = ENOENT; return NULL; }
    r = malloc(PATH_MAX); left = malloc(cap);
    if (!r || !left) goto fail;
    r[0] = 0;
    if (*path != '/') { if (!getcwd(r, PATH_MAX)) goto fail; n = strcmp(r, "/") ? strlen(r) : 0; }
    strcpy(left, path);
    for (p = left; *p; ) {
        size_t l;
        while (*p == '/') p++;
        for (seg = p; *p && *p != '/'; p++) ;
        l = p - seg;
        if (!l || (l == 1 && seg[0] == '.')) { if (*p && n && (r[n] = 0, stat(r, &st)) == 0 && !S_ISDIR(st.st_mode)) { errno = ENOTDIR; goto fail; } continue; }
        if (l == 2 && seg[0] == '.' && seg[1] == '.') { while (n && r[--n] != '/') ; r[n] = 0; continue; }
        if (n + l + 2 > PATH_MAX) { errno = ENAMETOOLONG; goto fail; }
        r[n] = '/'; memcpy(r + n + 1, seg, l); r[n + 1 + l] = 0;
        if (lstat(r, &st) < 0) goto fail;
        if (S_ISLNK(st.st_mode)) {
            char *nl;
            ssize_t k;
            if (++links > 32) { errno = ELOOP; goto fail; }
            if (!(nl = malloc(PATH_MAX + strlen(p) + 2))) goto fail;
            if ((k = readlink(r, nl, PATH_MAX - 1)) < 0) { free(nl); goto fail; }
            strcpy(nl + k, p);
            free(left); left = p = nl;
            if (*nl == '/') n = 0;
            r[n] = 0;
            continue;
        }
        if (*p && !S_ISDIR(st.st_mode)) { errno = ENOTDIR; goto fail; }
        n += l + 1;
    }
    r[n] = 0;
    if (!n) strcpy(r, "/");
    free(left);
    if (out) { strcpy(out, r); free(r); return out; }
    return r;
fail:
    { int e = errno; free(r); free(left); errno = e; }
    return NULL;
}

/* ---- tcc's helper for va_arg ----
 * under tcc every va_arg calls __va_arg(ap, kind, size, align): kind 0 = a general register, 1 = an SSE register,
 * 2 = the stack. the layout is the x86-64 ABI's: 6 general registers (48 bytes), then 8 SSE ones of 16 */
#ifdef __TINYC__
void *__va_arg(__builtin_va_list ap, int kind, int size, int align)
{
    size = (size + 7) & ~7; align = (align + 7) & ~7;
    if (kind == 0 && ap->gp_offset + size <= 48) { ap->gp_offset += size; return ap->reg_save_area + ap->gp_offset - size; }
    if (kind == 1 && size <= 8 && ap->fp_offset < 176) { ap->fp_offset += 16; return ap->reg_save_area + ap->fp_offset - 16; }
    ap->overflow_arg_area = (char *)(((uintptr_t)ap->overflow_arg_area + align - 1) & -(uintptr_t)align);
    ap->overflow_arg_area += size;
    return ap->overflow_arg_area - size;
}
#endif

/* ---- the environment and running programs ---- */
char **environ;
char *getenv(const char *name)
{
    size_t l = strlen(name); char **e;
    for (e = environ; e && *e; e++) if (!strncmp(*e, name, l) && (*e)[l] == '=') return *e + l + 1;
    return NULL;
}
/* execl(path, arg0, arg1, ..., 0): execve with the arguments written out */
int execl(const char *path, const char *arg, ...)
{
    char *argv[64]; int n = 0; va_list ap;
    argv[n++] = (char *)arg;
    va_start(ap, arg);
    while (n < 63 && (argv[n] = va_arg(ap, char *))) n++;
    va_end(ap);
    argv[n] = NULL;
    return execve(path, argv, environ);
}
/* execve, looking through $PATH when the name has no / in it */
int execvp(const char *file, char *const argv[])
{
    char path[PATH_MAX]; const char *p = getenv("PATH"), *q;
    if (strchr(file, '/')) return execve(file, argv, environ);
    if (!p) p = "/bin";
    for (; *p; p = *q ? q + 1 : q) {
        q = strchr(p, ':'); if (!q) q = p + strlen(p);
        snprintf(path, sizeof path, "%.*s/%s", (int)(q - p), p, file);
        execve(path, argv, environ);
    }
    return -1;
}

/* ---- directories [rifle] ----
 * opendir/readdir over getdents64. readdir hands back a pointer into the buffer, good until the next call */
#ifdef __FreeBSD__
struct dirent { ino_t d_ino; long long d_off; unsigned short d_reclen; unsigned char d_type, d_pad0; unsigned short d_namlen, d_pad1; char d_name[256]; };
#else
struct dirent { ino_t d_ino; long long d_off; unsigned short d_reclen; unsigned char d_type; char d_name[256]; };
#endif
#define DT_UNKNOWN 0
#define DT_FIFO 1
#define DT_CHR 2
#define DT_DIR 4
#define DT_BLK 6
#define DT_REG 8
#define DT_LNK 10
#define DT_SOCK 12
typedef struct DIR { int fd, pos, len; char buf[8192]; } DIR;
DIR *fdopendir(int fd)
{
    DIR *d = malloc(sizeof *d);
    if (!d) return NULL;
    d->fd = fd; d->pos = d->len = 0;
    return d;
}
DIR *opendir(const char *path)
{
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    DIR *d;
    if (fd < 0) return NULL;
    if (!(d = fdopendir(fd))) { close(fd); return NULL; }
    return d;
}
struct dirent *readdir(DIR *d)
{
    if (d->pos >= d->len) {
#ifdef __FreeBSD__
        long r = sys6(SYS_getdirentries, d->fd, (long)d->buf, sizeof d->buf, 0, 0, 0);
#else
        long r = sys3(SYS_getdents64, d->fd, d->buf, sizeof d->buf);
#endif
        if (r <= 0) { if (r < 0) errno = -r; return NULL; }   /* errno stays alone at the end of the list */
        d->len = r; d->pos = 0;
    }
    struct dirent *e = (struct dirent *)(d->buf + d->pos);
    d->pos += e->d_reclen;
    return e;
}
int closedir(DIR *d) { int r = close(d->fd); free(d); return r; }
int dirfd(DIR *d) { return d->fd; }

/* ---- users and groups [rifle] ----
 * read straight from /etc/passwd and /etc/group each time. no NSS, no caches: what's in the files is the answer */
#ifdef __FreeBSD__
struct passwd { char *pw_name, *pw_passwd; uid_t pw_uid; gid_t pw_gid; time_t pw_change; char *pw_class, *pw_gecos, *pw_dir, *pw_shell; time_t pw_expire; int pw_fields; };
#define C_PW_CLASS(pw) ((pw)->pw_class = "")
#else
struct passwd { char *pw_name, *pw_passwd; uid_t pw_uid; gid_t pw_gid; char *pw_gecos, *pw_dir, *pw_shell; };
#define C_PW_CLASS(pw)
#endif
struct group { char *gr_name, *gr_passwd; gid_t gr_gid; char **gr_mem; };
static char *c_field(char **p)
{
    char *r = *p, *q = strchr(*p, ':');
    if (q) { *q = 0; *p = q + 1; } else *p += strlen(*p);
    return r;
}
static struct passwd *c_getpw(const char *name, long id)
{
    static struct passwd pw; static char line[2048];
    char want[256];
    if (name) name = strncpy(want, name, sizeof want - 1), want[sizeof want - 1] = 0;    /* it may be the last answer's */
    FILE *f = NULL;
    int full = 0;
#ifdef __FreeBSD__
    /* root sees the hashes: name:hash:uid:gid:class:change:expire:gecos:dir:shell */
    if (!geteuid() && (f = fopen("/etc/master.passwd", "r"))) full = 1;
#endif
    if (!f && !(f = fopen("/etc/passwd", "r"))) return NULL;
    while (fgets(line, sizeof line, f)) {
        char *p = line, *nl = strchr(line, '\n'), *uid, *gid;
        if (nl) *nl = 0;
        if (!line[0] || line[0] == '#') continue;
        pw.pw_name = c_field(&p); pw.pw_passwd = c_field(&p); uid = c_field(&p); gid = c_field(&p);
        C_PW_CLASS(&pw);
#ifdef __FreeBSD__
        pw.pw_change = pw.pw_expire = 0;
        pw.pw_fields = 0x13ff;      /* every field, from files: _PWF_FILES */
        if (full) { pw.pw_class = c_field(&p); pw.pw_change = strtoul(c_field(&p), NULL, 10); pw.pw_expire = strtoul(c_field(&p), NULL, 10); }
#else
        (void)full;
#endif
        pw.pw_gecos = c_field(&p); pw.pw_dir = c_field(&p); pw.pw_shell = c_field(&p);
        pw.pw_uid = strtoul(uid, NULL, 10); pw.pw_gid = strtoul(gid, NULL, 10);
        if (name ? !strcmp(pw.pw_name, name) : (long)pw.pw_uid == id) { fclose(f); return &pw; }
    }
    fclose(f);
    return NULL;
}
struct passwd *getpwnam(const char *name) { return c_getpw(name, 0); }
struct passwd *getpwuid(uid_t uid) { return c_getpw(NULL, uid); }
static struct group *c_getgr(const char *name, long id)
{
    static struct group gr; static char line[8192]; static char *mem[512];
    char want[256];
    if (name) name = strncpy(want, name, sizeof want - 1), want[sizeof want - 1] = 0;    /* it may be the last answer's */
    FILE *f = fopen("/etc/group", "r");
    if (!f) return NULL;
    while (fgets(line, sizeof line, f)) {
        char *p = line, *nl = strchr(line, '\n'), *gid, *list;
        int n = 0;
        if (nl) *nl = 0;
        if (!line[0] || line[0] == '#') continue;
        gr.gr_name = c_field(&p); gr.gr_passwd = c_field(&p); gid = c_field(&p); list = p;
        gr.gr_gid = strtoul(gid, NULL, 10);
        while (*list && n < 511) { mem[n++] = list; while (*list && *list != ',') list++; if (*list) *list++ = 0; }
        mem[n] = NULL; gr.gr_mem = mem;
        if (name ? !strcmp(gr.gr_name, name) : (long)gr.gr_gid == id) { fclose(f); return &gr; }
    }
    fclose(f);
    return NULL;
}
struct group *getgrnam(const char *name) { return c_getgr(name, 0); }
struct group *getgrgid(gid_t gid) { return c_getgr(NULL, gid); }

/* ---- time zones and time, written out [rifle] ---- */
static long c_days(long y, int m, int d)   /* days since 1970, m 1..12 */
{
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
static long long c_secs(const struct tm *t)     /* the fields as UTC, out of range or not */
{
    long y = 1900L + t->tm_year + t->tm_mon / 12; int m = t->tm_mon % 12;
    if (m < 0) { m += 12; y--; }
    return (c_days(y, m + 1, 1) + (long long)t->tm_mday - 1) * 86400 + t->tm_hour * 3600LL + t->tm_min * 60LL + t->tm_sec;
}
time_t timegm(struct tm *t)
{
    struct tm r;
    long long s = c_secs(t);
    if ((time_t)s != s) { errno = EOVERFLOW; return -1; }
    if (c_tmof(s, 0, 0, "UTC", &r)) return -1;
    *t = r;
    return s;
}

long timezone;
int daylight;
char *tzname[2] = { "UTC", "UTC" };
/* TZ: a TZif file (RFC 9636), or a POSIX rule, which is also the footer of the file for the years past its table */
struct c_tzrule { int kind, m, w, d; long at; };
static struct {
    int set;
    char name[256];
    unsigned char *buf;
    const unsigned char *times, *idx, *types;
    int ntime, ntype, w, rule;
    const char *abbr[256];
    const char *std, *dst;
    long stdoff, dstoff;
    struct c_tzrule from, to;
} c_tz;

/* tm_zone outlives the zone: names are kept */
static const char *c_tzkeep(const char *s, size_t n)
{
    static struct c_tzab { struct c_tzab *next; char s[]; } *all;
    struct c_tzab *a;
    for (a = all; a; a = a->next) if (!strncmp(a->s, s, n) && !a->s[n]) return a->s;
    if (!(a = malloc(sizeof *a + n + 1))) return "";
    memcpy(a->s, s, n); a->s[n] = 0;
    a->next = all; all = a;
    return a->s;
}
static const char *c_tzabbr(const char **s)
{
    const char *b = *s, *e;
    if (*b == '<') { for (e = ++b; *e && *e != '>'; e++) ; if (!*e) return NULL; *s = e + 1; }
    else { for (e = b; (*e | 32) >= 'a' && (*e | 32) <= 'z'; e++) ; *s = e; }
    return e - b < 3 ? NULL : c_tzkeep(b, e - b);
}
static int c_tznum(const char **s, int lo, int hi)      /* -1: not there, or out of lo..hi */
{
    int v = 0;
    if (**s < '0' || **s > '9') return -1;
    while (**s >= '0' && **s <= '9') if ((v = v * 10 + *(*s)++ - '0') > hi) return -1;
    return v < lo ? -1 : v;
}
static int c_tzhms(const char **s, long *out)
{
    int neg = **s == '-', h, m = 0, sec = 0;
    if (**s == '-' || **s == '+') ++*s;
    if ((h = c_tznum(s, 0, 167)) < 0) return -1;
    if (**s == ':') { ++*s; if ((m = c_tznum(s, 0, 59)) < 0) return -1; }
    if (**s == ':') { ++*s; if ((sec = c_tznum(s, 0, 59)) < 0) return -1; }
    *out = h * 3600L + m * 60 + sec;
    if (neg) *out = -*out;
    return 0;
}
static int c_tzwhen(const char **s, struct c_tzrule *r)
{
    if (*(*s)++ != ',') return -1;
    r->kind = 0; r->at = 7200;
    if (**s == 'M') {
        r->kind = *(*s)++;
        if ((r->m = c_tznum(s, 1, 12)) < 0 || *(*s)++ != '.') return -1;
        if ((r->w = c_tznum(s, 1, 5)) < 0 || *(*s)++ != '.') return -1;
        if ((r->d = c_tznum(s, 0, 6)) < 0) return -1;
    } else {
        if (**s == 'J') r->kind = *(*s)++;
        if ((r->d = c_tznum(s, r->kind == 'J', 365)) < 0) return -1;
    }
    if (**s == '/') { ++*s; return c_tzhms(s, &r->at); }
    return 0;
}
static int c_tzposix(const char *s)
{
    long v;
    c_tz.rule = 0; c_tz.dst = NULL;
    if (!(c_tz.std = c_tzabbr(&s)) || c_tzhms(&s, &v)) return -1;
    c_tz.stdoff = -v;
    if (*s) {
        if (!(c_tz.dst = c_tzabbr(&s))) return -1;
        c_tz.dstoff = c_tz.stdoff + 3600;
        if (*s && *s != ',') { if (c_tzhms(&s, &v)) return -1; c_tz.dstoff = -v; }
        if (!*s) s = ",M3.2.0,M11.1.0";
        if (c_tzwhen(&s, &c_tz.from) || c_tzwhen(&s, &c_tz.to) || *s) return -1;
    }
    c_tz.rule = 1;
    return 0;
}
static long long c_tzbe(const unsigned char *p, int n)
{
    long long v = (signed char)*p;
    while (--n) v = v * 256 + *++p;
    return v;
}
static int c_tzfile(const char *name)
{
    char path[PATH_MAX], foot[128];
    const unsigned char *p, *end, *q;
    long long n[6], body;
    int fd, i, len = 0, k, w = 4;
    if (strstr(name, "..") || strlen(name) + 32 > sizeof path) return -1;
    strcpy(path, *name == '/' ? "" : "/usr/share/zoneinfo/"); strcat(path, name);
    if ((fd = open(path, O_RDONLY | O_CLOEXEC)) < 0) return -1;
    if (!(c_tz.buf = malloc(65536))) { close(fd); return -1; }
    while (len < 65536 && (k = read(fd, c_tz.buf + len, 65536 - len)) > 0) len += k;
    close(fd);
    p = c_tz.buf; end = p + len;
    for (;;) {
        if (end - p < 44 || memcmp(p, "TZif", 4)) goto bad;
        for (i = 0; i < 6; i++) if ((n[i] = c_tzbe(p + 20 + 4 * i, 4)) < 0) goto bad;     /* isut isstd leap time type char */
        body = n[3] * (w + 1) + n[4] * 6 + n[5] + n[2] * (w + 4) + n[1] + n[0];
        if (body > end - p - 44) goto bad;
        if (w == 8 || p[4] < '2') break;
        p += 44 + body; w = 8;
    }
    if (n[4] < 1 || n[4] > 256 || n[5] < 1) goto bad;
    c_tz.w = w; c_tz.ntime = n[3]; c_tz.ntype = n[4];
    c_tz.times = p + 44; c_tz.idx = c_tz.times + n[3] * w; c_tz.types = c_tz.idx + n[3];
    q = c_tz.types + n[4] * 6;
    if (q[n[5] - 1]) goto bad;
    for (i = 0; i < c_tz.ntime; i++) if (c_tz.idx[i] >= n[4]) goto bad;
    for (i = 0; i < c_tz.ntype; i++) {
        const char *a = (const char *)q + c_tz.types[i * 6 + 5];
        if (c_tz.types[i * 6 + 5] >= n[5]) goto bad;
        c_tz.abbr[i] = c_tzkeep(a, strlen(a));
    }
    c_tz.rule = 0;
    if (w == 8 && (p += 44 + body) < end && *p++ == '\n') {
        for (i = 0; p + i < end && p[i] != '\n' && i < (int)sizeof foot - 1; i++) foot[i] = p[i];
        foot[i] = 0;
        if (p + i < end && p[i] == '\n' && i) c_tzposix(foot);
    }
    return 0;
bad:
    free(c_tz.buf); c_tz.buf = NULL; c_tz.ntime = c_tz.ntype = 0;
    return -1;
}
static long c_tztype(int i, int *dst, const char **zone)
{
    *dst = !!c_tz.types[i * 6 + 4]; *zone = c_tz.abbr[i];
    return c_tzbe(c_tz.types + i * 6, 4);
}
static long long c_tzstart(long y, const struct c_tzrule *r)
{
    long d = c_days(y, 1, 1), n;
    if (r->kind == 'M') {
        d = c_days(y, r->m, 1); n = c_days(y + r->m / 12, r->m % 12 + 1, 1);
        d += (r->d - (d % 7 + 11) % 7 + 7) % 7 + (r->w - 1) * 7;
        while (d >= n) d -= 7;
    } else d += r->d - (r->kind == 'J' && (r->d < 60 || c_days(y, 3, 1) - d == 59));
    return d * 86400LL + r->at;
}
static long c_tzfind(long long t, int *dst, const char **zone)     /* the offset at t */
{
    int lo = 0, hi = c_tz.ntime;
    struct tm r;
    if (c_tz.ntype && hi && t < c_tzbe(c_tz.times, c_tz.w)) return c_tztype(0, dst, zone);
    if (hi && (t < c_tzbe(c_tz.times + (hi - 1) * c_tz.w, c_tz.w) || !c_tz.rule)) {
        while (hi - lo > 1) {
            int mid = (lo + hi) / 2;
            if (t < c_tzbe(c_tz.times + mid * c_tz.w, c_tz.w)) hi = mid; else lo = mid;
        }
        return c_tztype(c_tz.idx[lo], dst, zone);
    }
    if (!c_tz.rule) return c_tztype(0, dst, zone);
    *dst = 0; *zone = c_tz.std;
    if (c_tz.dst && !c_tmof(t, c_tz.stdoff, 0, NULL, &r)) {
        long long a = c_tzstart(r.tm_year + 1900L, &c_tz.from) - c_tz.stdoff, b = c_tzstart(r.tm_year + 1900L, &c_tz.to) - c_tz.dstoff;
        if (a < b ? t >= a && t < b : t >= a || t < b) { *dst = 1; *zone = c_tz.dst; return c_tz.dstoff; }
    }
    return c_tz.stdoff;
}
static void c_tzload(void)      /* C_LOCK(c_tz_lock) held */
{
    const char *e = getenv("TZ"), *z;
    int i, d;
    if (c_tz.set == 1 + !!e && (!e || !strncmp(e, c_tz.name, sizeof c_tz.name - 1))) return;
    c_tz.set = 1 + !!e;
    c_tz.name[0] = 0;
    if (e) { strncpy(c_tz.name, e, sizeof c_tz.name - 1); c_tz.name[sizeof c_tz.name - 1] = 0; }
    free(c_tz.buf); c_tz.buf = NULL; c_tz.ntime = c_tz.ntype = c_tz.rule = 0;
    if (e && (getuid() != geteuid() || getgid() != getegid())) e = NULL;
    if (e && *e == ':') e++;
    if (e ? !*e || (c_tzfile(e) && c_tzposix(e)) : c_tzfile("/etc/localtime")) c_tzposix("UTC0");
    timezone = daylight = 0; tzname[0] = tzname[1] = NULL;
    for (i = 0; i < (c_tz.ntime ? c_tz.ntime : c_tz.ntype); i++) {
        long off = c_tztype(c_tz.ntime ? c_tz.idx[i] : i, &d, &z);
        tzname[d] = (char *)z;
        if (d) daylight = 1; else timezone = -off;
    }
    if (c_tz.rule) {
        tzname[0] = (char *)c_tz.std; timezone = -c_tz.stdoff;
        if (c_tz.dst) { tzname[1] = (char *)c_tz.dst; daylight = 1; }
    }
    if (!tzname[0]) tzname[0] = tzname[1] ? tzname[1] : "UTC";
    if (!tzname[1]) tzname[1] = tzname[0];
}
void tzset(void) { C_LOCK(c_tz_lock); c_tzload(); C_UNLOCK(c_tz_lock); }
struct tm *localtime_r(const time_t *t, struct tm *out)
{
    const char *z;
    int dst;
    long off;
    C_LOCK(c_tz_lock);
    if (!c_tz.set) c_tzload();
    off = c_tzfind(*t, &dst, &z);
    C_UNLOCK(c_tz_lock);
    return c_tmof(*t, off, dst, z, out) ? NULL : out;
}
struct tm *localtime(const time_t *t) { static struct tm r; tzset(); return localtime_r(t, &r); }
time_t mktime(struct tm *t)
{
    long long u = c_secs(t), a, b, v;
    long oa, ob, o;
    int da, db, d, i, want = t->tm_isdst;
    const char *z;
    struct tm r;
    C_LOCK(c_tz_lock);
    c_tzload();
    /* the offsets on either side; in a gap the one before it, as the others do */
    oa = c_tzfind(u - 86400, &d, &z); ob = c_tzfind(u + 86400, &d, &z);
    a = u - oa; b = u - ob;
    da = c_tzfind(a, &d, &z) == oa; db = c_tzfind(b, &i, &z) == ob;
    v = db && (!da || (want >= 0 && d != !!want)) ? b : a;
    o = c_tzfind(v, &d, &z);
    /* summer time asked for in winter, or the other way: that clock's offset */
    if (want >= 0 && d != !!want)
        for (i = 2; i < 28; i++) {
            o = c_tzfind(v + (i & 1 ? -1 : 1) * (i / 2) * 28 * 86400LL, &d, &z);
            if (d == !!want) { v = u - o; break; }
        }
    o = c_tzfind(v, &d, &z);
    C_UNLOCK(c_tz_lock);
    if ((time_t)v != v) { errno = EOVERFLOW; return -1; }
    if (c_tmof(v, o, d, z, &r)) return -1;
    *t = r;
    return v;
}
static int c_isoweek(const struct tm *t, int *year)
{
    int y = t->tm_year + 1900, w = (t->tm_yday - (t->tm_wday + 6) % 7 + 10) / 7;
#define C_P(y) (((y) + (y) / 4 - (y) / 100 + (y) / 400) % 7)
#define C_WEEKS(y) (52 + (C_P(y) == 4 || C_P((y) - 1) == 3))
    if (w < 1) { y--; w = C_WEEKS(y); }
    else if (w > C_WEEKS(y)) { y++; w = 1; }
    *year = y;
    return w;
}
static const char *c_wday[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *c_month[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September",
                                 "October", "November", "December" };
size_t strftime(char *buf, size_t cap, const char *fmt, const struct tm *t)
{
    size_t n = 0;
    char tmp[64];
    for (; *fmt; fmt++) {
        const char *r = tmp; int pad = 0;
        if (*fmt != '%') { if (n + 1 >= cap) return 0; buf[n++] = *fmt; continue; }
        fmt++;
        if (*fmt == '-' || *fmt == '_' || *fmt == '0') { pad = *fmt++; }   /* %-d no padding, %_d spaces */
        if ((*fmt == 'E' || *fmt == 'O') && fmt[1]) fmt++;
        tmp[0] = 0;
        switch (*fmt) {
        case 'a': r = c_wday[t->tm_wday % 7]; snprintf(tmp, 4, "%s", r); r = tmp; break;
        case 'A': r = c_wday[t->tm_wday % 7]; break;
        case 'b': case 'h': snprintf(tmp, 4, "%s", c_month[t->tm_mon % 12]); break;
        case 'B': r = c_month[t->tm_mon % 12]; break;
        case 'c': snprintf(tmp, sizeof tmp, "%.3s %.3s %2d %02d:%02d:%02d %d", c_wday[t->tm_wday % 7], c_month[t->tm_mon % 12],
                           t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year + 1900); break;
        case 'C': snprintf(tmp, sizeof tmp, "%02d", (t->tm_year + 1900) / 100); break;
        case 'd': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_mday); break;
        case 'D': snprintf(tmp, sizeof tmp, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
        case 'e': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '0' ? "%02d" : "%2d", t->tm_mday); break;
        case 'F': snprintf(tmp, sizeof tmp, "%d-%02d-%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday); break;
        case 'H': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_hour); break;
        case 'I': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_hour % 12 ? t->tm_hour % 12 : 12); break;
        case 'j': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : "%03d", t->tm_yday + 1); break;
        case 'k': snprintf(tmp, sizeof tmp, "%2d", t->tm_hour); break;
        case 'l': snprintf(tmp, sizeof tmp, "%2d", t->tm_hour % 12 ? t->tm_hour % 12 : 12); break;
        case 'm': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_mon + 1); break;
        case 'M': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_min); break;
        case 'n': r = "\n"; break;
        case 'p': r = t->tm_hour < 12 ? "AM" : "PM"; break;
        case 'P': r = t->tm_hour < 12 ? "am" : "pm"; break;
        case 'r': snprintf(tmp, sizeof tmp, "%02d:%02d:%02d %s", t->tm_hour % 12 ? t->tm_hour % 12 : 12, t->tm_min, t->tm_sec, t->tm_hour < 12 ? "AM" : "PM"); break;
        case 'R': snprintf(tmp, sizeof tmp, "%02d:%02d", t->tm_hour, t->tm_min); break;
        case 's': { struct tm c = *t; snprintf(tmp, sizeof tmp, "%ld", (long)mktime(&c)); break; }
        case 'S': snprintf(tmp, sizeof tmp, pad == '-' ? "%d" : pad == '_' ? "%2d" : "%02d", t->tm_sec); break;
        case 't': r = "\t"; break;
        case 'T': case 'X': snprintf(tmp, sizeof tmp, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec); break;
        case 'u': snprintf(tmp, sizeof tmp, "%d", t->tm_wday ? t->tm_wday : 7); break;
        case 'w': snprintf(tmp, sizeof tmp, "%d", t->tm_wday); break;
        case 'x': snprintf(tmp, sizeof tmp, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
        case 'y': snprintf(tmp, sizeof tmp, "%02d", t->tm_year % 100); break;
        case 'Y': snprintf(tmp, sizeof tmp, "%d", t->tm_year + 1900); break;
        case 'U': snprintf(tmp, sizeof tmp, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7); break;
        case 'W': snprintf(tmp, sizeof tmp, "%02d", (t->tm_yday + 7 - (t->tm_wday + 6) % 7) / 7); break;
        case 'V': { int y; snprintf(tmp, sizeof tmp, "%02d", c_isoweek(t, &y)); break; }
        case 'G': case 'g': { int y; c_isoweek(t, &y); snprintf(tmp, sizeof tmp, *fmt == 'G' ? "%d" : "%02d", *fmt == 'G' ? y : abs(y % 100)); break; }
        case 'v': snprintf(tmp, sizeof tmp, "%2d-%.3s-%d", t->tm_mday, c_month[t->tm_mon % 12], t->tm_year + 1900); break;
        case 'z': { long o = t->tm_gmtoff / 60; snprintf(tmp, sizeof tmp, "%c%02ld%02ld", t->tm_gmtoff < 0 ? '-' : '+', labs(o) / 60, labs(o) % 60); break; }
        case 'Z': r = t->tm_zone ? t->tm_zone : ""; break;
        case '+': { size_t k = strftime(buf + n, cap - n, "%a %b %e %H:%M:%S %Z %Y", t); if (!k) return 0; n += k; continue; }
        case '%': r = "%"; break;
        default: snprintf(tmp, sizeof tmp, "%%%c", *fmt); break;
        }
        size_t l = strlen(r);
        if (n + l >= cap) return 0;
        memcpy(buf + n, r, l); n += l;
    }
    if (n >= cap) return 0;
    buf[n] = 0;
    return n;
}
unsigned sleep(unsigned s) { struct timespec t = { s, 0 }; return nanosleep(&t, &t) < 0 ? t.tv_sec : 0; }

/* ---- the environment, changed [rifle] ----
 * the first change copies the list the kernel gave us onto the heap; after that it grows as needed */
static int c_env_own;
static int c_env_len(void) { int n = 0; while (environ && environ[n]) n++; return n; }
static int c_env_copy(void)
{
    if (!c_env_own) {
        int n = c_env_len(), i;
        char **e = malloc((n + 2) * sizeof *e);
        if (!e) return -1;
        for (i = 0; i < n; i++) e[i] = environ[i];
        e[n] = NULL; environ = e; c_env_own = 1;
    }
    return 0;
}
int unsetenv(const char *name)
{
    size_t l = strlen(name); int i, j;
    if (!l || strchr(name, '=')) { errno = EINVAL; return -1; }
    if (c_env_copy()) return -1;
    for (i = j = 0; environ[i]; i++)
        if (!(!strncmp(environ[i], name, l) && environ[i][l] == '=')) environ[j++] = environ[i];
    environ[j] = NULL;
    return 0;
}
int putenv(char *entry)
{
    char *eq = strchr(entry, '='); size_t l; int i, n;
    if (!eq || eq == entry) { errno = EINVAL; return -1; }
    l = eq - entry;
    if (c_env_copy()) return -1;
    for (i = 0; environ[i]; i++)
        if (!strncmp(environ[i], entry, l) && environ[i][l] == '=') { environ[i] = entry; return 0; }
    n = i;
    {
        char **e = realloc(environ, (n + 2) * sizeof *e);
        if (!e) return -1;
#ifdef __FreeBSD__
        environ = e; memmove(e + 1, e, (n + 1) * sizeof *e); e[0] = entry;     /* newest first */
#else
        environ = e; e[n] = entry; e[n + 1] = NULL;
#endif
    }
    return 0;
}
int setenv(const char *name, const char *value, int overwrite)
{
    size_t l = strlen(name), v = strlen(value); char *e;
    if (!l || strchr(name, '=')) { errno = EINVAL; return -1; }
    if (!overwrite && getenv(name)) return 0;
    if (!(e = malloc(l + v + 2))) return -1;
    memcpy(e, name, l); e[l] = '='; memcpy(e + l + 1, value, v + 1);
    return putenv(e);
}
int clearenv(void) { if (c_env_copy()) return -1; environ[0] = NULL; return 0; }

#ifdef __i386__
/* i386 has no 64-bit divide: the compiler calls these, as it would call libgcc's */
unsigned long long __udivmoddi4(unsigned long long a, unsigned long long b, unsigned long long *rem)
{
    unsigned long long q = 0, r = 0;
    int i;
    if (!(a >> 32) && !(b >> 32)) {
        q = (unsigned)a / (unsigned)b;
        if (rem) *rem = (unsigned)a % (unsigned)b;
        return q;
    }
    for (i = 63; i >= 0; i--) {
        r = r << 1 | (a >> i & 1);
        if (r >= b) { r -= b; q |= 1ULL << i; }
    }
    if (rem) *rem = r;
    return q;
}
unsigned long long __udivdi3(unsigned long long a, unsigned long long b) { return __udivmoddi4(a, b, 0); }
unsigned long long __umoddi3(unsigned long long a, unsigned long long b) { unsigned long long r; __udivmoddi4(a, b, &r); return r; }
long long __divdi3(long long a, long long b)
{
    unsigned long long q = __udivmoddi4(a < 0 ? -(unsigned long long)a : a, b < 0 ? -(unsigned long long)b : b, 0);
    return (a < 0) != (b < 0) ? -(long long)q : (long long)q;
}
long long __moddi3(long long a, long long b)
{
    unsigned long long r;
    __udivmoddi4(a < 0 ? -(unsigned long long)a : a, b < 0 ? -(unsigned long long)b : b, &r);
    return a < 0 ? -(long long)r : (long long)r;
}
#endif

/* ---- start-up ----
 * the kernel leaves argc, argv and the environment on the stack, then jumps to _start */
#ifndef C_NO_START
int main(); /* no prototype: int main(void), main(argc, argv) and main(argc, argv, envp) all work */
void c_start(long *sp)
{
    int argc = (int)sp[0];
    char **argv = (char **)(sp + 1);
    environ = argv + argc + 1;
    exit(main(argc, argv, environ));
}
#ifdef __i386__
__asm__(".text\n.global _start\n_start:\n xor %ebp,%ebp\n mov %esp,%eax\n and $-16,%esp\n sub $12,%esp\n push %eax\n call c_start\n hlt\n");
#else
#ifdef __FreeBSD__
/* rdi = &argc; rsp is 16+8 aligned near it */
__asm__(".text\n.global _start\n_start:\n xor %rbp,%rbp\n and $-16,%rsp\n call c_start\n hlt\n");
#else
__asm__(".text\n.global _start\n_start:\n xor %rbp,%rbp\n mov %rsp,%rdi\n and $-16,%rsp\n call c_start\n hlt\n");
#endif
#endif
#endif

/* [rifle] priorities and getline */
int strcoll(const char *a, const char *b) { return strcmp(a, b); }
#if !defined(__i386__) && !defined(__FreeBSD__)
#define SYS_getpriority 140
#define SYS_setpriority 141
#endif
int getpriority(int which, int who) { return fail(sys2(SYS_getpriority, which, who)); }
int setpriority(int which, int who, int prio) { return fail(sys3(SYS_setpriority, which, who, prio)); }
ssize_t getline(char **lp, size_t *cap, FILE *f)
{
    size_t n = 0;
    int c;
    if (!*lp || !*cap) { *cap = 128; *lp = malloc(*cap); }
    while ((c = getc(f)) != EOF) {
        if (n + 2 > *cap) { *cap *= 2; *lp = realloc(*lp, *cap); }
        (*lp)[n++] = c;
        if (c == '\n') break;
    }
    if (!n) return -1;
    (*lp)[n] = 0;
    return n;
}
