c.h
===

The libc of Chamesle in one header. Programs include c.h instead of a libc and build static, with no libc
under them: mag, rifle and reach are built this way. x86_64 and i386 Linux; an i386 build runs on 32 and 64-bit
x86 alike.

    cc -static -nostdlib -ffreestanding -fno-builtin -fuse-ld=lld -o prog prog.c      prog.c includes "c.h"
    cc ... -m32 -msse2 ...                                                             the i386 build

c.h is made from c.core.h and ext/*.h by ./build.sh, which also builds c.o for programs of several files
(include c.h with C_DECLS_ONLY defined and link c.o). include/ has the usual header names, all pointing at c.h.

libc-chamesle.so (an experiment, not used by the system)
---------------------------------------------------------

    ./build-so.sh

builds c.h as a shared libc that is also its own dynamic linker (ld.c), with glibc's and musl's internal names
(compat.h), real threads on clone and futexes (threads.h) and GNU's regex interface on c.h's matcher (regex.h). It
runs a program built for either libc: as the interpreter in a root where ld-linux-x86-64.so.2, ld-musl-x86_64.so.1,
libc.so.6 and the rest are links to it, or by hand as `./libc-chamesle.so PROGRAM ARGS`. A glibc program looks for its
libraries in /usr/lib-glibc first, a musl one in /usr/lib-musl. x86_64 only.

c.h itself stays the libc of Chamesle's own tools. What the shared build needs is behind macros that are empty
otherwise (C_GLIBC_FILE, C_TLS_ERRNO, C_LOCK, C_FSYNC, C_NO_START): mag, rifle and reach build as before.
Chamesle's glibc and musl editions keep their real libc for other people's packages.

Tested 2026-12-19: Debian's hello and Alpine's busybox in a root holding only libc-chamesle.so; GNU coreutils, sort
with --parallel=8, sed, grep (not -o yet), gawk, jq, git, tar, xz, zstd -T4, openssl and curl over https from Arch.
Not working yet: grep -o (grep calls it a program error), python3 (stops in importlib), pthread_cancel, dlopen of a
library with TLS, locale, iconv past UTF-8, obstack, ucontext.
