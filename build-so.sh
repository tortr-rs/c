#!/bin/sh
# builds libc-chamesle.so: c.h as a shared libc that is also its own dynamic linker (ld.c, compat.h). x86_64.
set -e
cd "$(dirname "$0")"
${CC:-clang} -std=gnu11 -O2 -Wall -Wno-deprecated-non-prototype -Wno-empty-body -Wno-unused-function \
    -fPIC -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -nostdlib -shared \
    -fuse-ld=lld -Wl,-Bsymbolic-functions -Wl,-e,_dl_start -Wl,--hash-style=both -Wl,-z,now -Wl,-z,defs \
    -Wl,-soname,libc-chamesle.so -o libc-chamesle.so ld.c
echo "libc-chamesle.so: $(llvm-nm -D --defined-only libc-chamesle.so | wc -l) symbols"
