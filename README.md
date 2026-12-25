c.h
===

The libc of Chamesle in one header. Programs include c.h instead of a libc and build static, with no libc
under them: mag, rifle and reach are built this way. x86_64 and i386, on Linux and on Noel (the FreeBSD ABI:
FreeBSD 15's system calls, structures and constants, built with --target=x86_64-unknown-freebsd15.0 or
i386-unknown-freebsd15.0, or natively on FreeBSD); an i386 build runs on 32 and 64-bit x86 alike.

    cc -static -nostdlib -ffreestanding -fno-builtin -fuse-ld=lld -o prog prog.c      prog.c includes "c.h"
    cc ... -m32 -msse2 ...                                                             the i386 build

c.h is made from c.core.h and ext/*.h by ./build.sh (with python3, or python3.12 on FreeBSD), which also builds c.o for programs of several files
(include c.h with C_DECLS_ONLY defined and link c.o). include/ has the usual header names, all pointing at c.h.

libc-chamesle.so, the libc of Chamesle's system
----------------------------------------------

    ./build-so.sh

builds c.h as a shared libc that is also its own dynamic linker (ld.c), with glibc's and musl's internal names
(compat.h), real threads on clone and futexes (threads.h) and GNU's regex interface on c.h's matcher (regex.h). It
runs a program built for either libc: as the interpreter in a root where ld-linux-x86-64.so.2, ld-musl-x86_64.so.1,
libc.so.6 and the rest are links to it, or by hand as `./libc-chamesle.so PROGRAM ARGS`. A glibc program looks for its
libraries in /usr/lib-glibc first, a musl one in /usr/lib-musl. x86_64 only.

Built on FreeBSD (or for Noel) it answers for FreeBSD's names instead: ld-elf.so.1, libc.so.7, libsys.so.7, libthr.so.3
and libm.so.5 (and libpthread.so). fbsd.h has what FreeBSD's programs ask of libc beyond c.h: crt1's __libc_start1,
__error, the __sFILE fields stdio.h's macros read, a C locale _RuneLocale for the ctype inlines, the stack guard from
AT_CANARY, err(3), fts, capsicum as a no-op, and libc++'s _l functions. A versioned reference binds to the plain name,
except where FreeBSD keeps an older ABI under an older version (stat@FBSD_1.0 and the other pre-ino64 ones): that
one is missing. The other libraries are FreeBSD's own (libutil, libmd, libc++, librt and the rest), looked for in
the RUNPATH, LD_LIBRARY_PATH, then /lib, /usr/lib and /usr/local/lib; ld-elf.so.hints is not read. Threads are
thr_new and _umtx_op; pthread_mutex_t and the rest are FreeBSD's pointers, the object made on first use.
LD_TRACE_LOADED_OBJECTS=1 lists what a program loads, as ldd does; LD_CHAMESLE_DEBUG=1 says the same on stderr and
names each function this libc does not have (calling one stops the program, naming it). amd64 only.

Tested 2026-12-22 on FreeBSD 15.2 amd64, by hand (./libc-chamesle.so PROGRAM) and as PT_INTERP of test programs:
ls, sh, grep, sed, awk, sort, find, tar (and libarchive with gzip, xz, zstd, bzip2), md5, ps, df, du, file, vi,
less, make, cc (clang compiles), openssl and s_client, ssh -V, jq, curl over https, perl, lua, git
--version, btop --version (libc++), fzf (Go with cgo), and C and C++ tests of threads, TLS, exceptions and stdio.
Local time follows TZ or /etc/localtime: zone files and POSIX rules, with tm_gmtoff and tm_zone (python3.12's time
module runs).
fbsd2.h to fbsd4.h have the rest of what FreeBSD's programs ask for: kqueue, inotify, timerfd, contexts, spawn, wide
strings, libm's odd ones, fstab, login.conf, interfaces, the resolver, wordexp, open_memstream; and FreeBSD's structs
and numbers wherever c.h has Linux's (glob, sigaction, clock, langinfo). iconv.h converts the Unicode forms and 35
single-byte sets. dlopen gives a library its TLS, and a function that is missing is looked up again when it is called.
Chamesle 1.0's desktop runs on it: X, Xfce, Firefox, lightdm with PAM. 606 of 608 programs of a FreeBSD desktop start
the same on it as on FreeBSD's libc.
Not there yet: translations of dates and sorting by language, CJK character sets, Capsicum (cap_enter succeeds but does not sandbox), ACLs and MAC labels (none, as a file system without them), aio and mq
beyond what librt does itself, dbm, NIS, i386.

c.h itself stays the libc of Chamesle's own tools. What the shared build needs is behind macros that are empty
otherwise (C_GLIBC_FILE, C_FBSD_FILE, C_TLS_ERRNO, C_LOCK, C_FSYNC, C_NO_START): mag, rifle and reach build as before.

Tested 2026-12-19: Debian's hello and Alpine's busybox in a root holding only libc-chamesle.so; GNU coreutils, sort
with --parallel=8, sed, grep (not -o yet), gawk, jq, git, tar, xz, zstd -T4, openssl and curl over https from Arch.
Not working yet: grep -o (grep calls it a program error), python3 (stops in importlib), pthread_cancel, dlopen of a
library with TLS, locale, iconv past UTF-8, obstack, ucontext.
