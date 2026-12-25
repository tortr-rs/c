/* ld.c: libc-chamesle.so, c.h as a shared libc that is its own dynamic linker.
 * the kernel maps it as the interpreter of a program (PT_INTERP) and jumps to _dl_start; it relocates itself, maps
 * what the program needs (DT_NEEDED), relocates everything, sets up TLS and the stack guard, runs the constructors
 * and jumps to the program. it answers for glibc's names (ld-linux-x86-64.so.2, libc.so.6, libm, libpthread, libdl,
 * librt, libresolv) and musl's (ld-musl-x86_64.so.1, libc.musl-x86_64.so.1), and runs a program of either kind.
 * run by itself it is like ld.so: ./libc-chamesle.so PROGRAM [ARG]...
 *   x86_64 only for now: the ELF types are the 64-bit ones. */

#define C_NO_START
#ifdef __FreeBSD__
#define C_FBSD_FILE
#else
#define C_GLIBC_FILE
#endif
/* errno is each thread's own: c.h reaches it through __errno_location */
#define C_TLS_ERRNO
#define C_POSITIONAL
int *__errno_location(void);
#define errno (*__errno_location())
/* malloc and stdio take a lock once a second thread exists */
void c_rlock(volatile int *l);
void c_runlock(volatile int *l);
static volatile int c_heap_lock[3], c_stdio_lock[3], c_tz_lock[3], c_dl_lock[3], c_thr_lock[3];
#define C_LOCK(l) c_rlock(l)
#ifdef __FreeBSD__
/* inline feof_unlocked and co read _flags and _file */
#define C_FSYNC(f) ((f)->b_flags = (short)(0x10 | ((f)->eof ? 0x20 : 0) | ((f)->err ? 0x40 : 0)), (f)->b_file = (short)(f)->fd)
#else
/* glibc's inline feof and ferror read _flags: _IO_EOF_SEEN 0x10, _IO_ERR_SEEN 0x20, under the magic 0xfbad0000 */
#define C_FSYNC(f) ((f)->g_flags = (int)(0xfbad0000u | ((f)->eof ? 0x10 : 0) | ((f)->err ? 0x20 : 0)))
#endif
#define C_UNLOCK(l) c_runlock(l)
/* c.h's stand-ins for threads and its regex API make way for the real ones in threads.h and regex.h */
#define pthread_atfork c_stub_pthread_atfork
#define pthread_attr_destroy c_stub_pthread_attr_destroy
#define pthread_attr_init c_stub_pthread_attr_init
#define pthread_attr_setdetachstate c_stub_pthread_attr_setdetachstate
#define pthread_attr_setstacksize c_stub_pthread_attr_setstacksize
#define pthread_cond_broadcast c_stub_pthread_cond_broadcast
#define pthread_cond_destroy c_stub_pthread_cond_destroy
#define pthread_cond_init c_stub_pthread_cond_init
#define pthread_cond_signal c_stub_pthread_cond_signal
#define pthread_cond_timedwait c_stub_pthread_cond_timedwait
#define pthread_cond_wait c_stub_pthread_cond_wait
#define pthread_create c_stub_pthread_create
#define pthread_detach c_stub_pthread_detach
#define pthread_equal c_stub_pthread_equal
#define pthread_join c_stub_pthread_join
#define pthread_key_create c_stub_pthread_key_create
#define pthread_key_delete c_stub_pthread_key_delete
#define pthread_kill c_stub_pthread_kill
#define pthread_mutex_destroy c_stub_pthread_mutex_destroy
#define pthread_mutex_init c_stub_pthread_mutex_init
#define pthread_mutex_lock c_stub_pthread_mutex_lock
#define pthread_mutex_trylock c_stub_pthread_mutex_trylock
#define pthread_mutex_unlock c_stub_pthread_mutex_unlock
#define pthread_mutexattr_destroy c_stub_pthread_mutexattr_destroy
#define pthread_mutexattr_init c_stub_pthread_mutexattr_init
#define pthread_mutexattr_settype c_stub_pthread_mutexattr_settype
#define pthread_once c_stub_pthread_once
#define pthread_rwlock_destroy c_stub_pthread_rwlock_destroy
#define pthread_rwlock_init c_stub_pthread_rwlock_init
#define pthread_rwlock_rdlock c_stub_pthread_rwlock_rdlock
#define pthread_rwlock_unlock c_stub_pthread_rwlock_unlock
#define pthread_rwlock_wrlock c_stub_pthread_rwlock_wrlock
#define pthread_self c_stub_pthread_self
#define pthread_setcancelstate c_stub_pthread_setcancelstate
#define pthread_setspecific c_stub_pthread_setspecific
#define pthread_getspecific c_stub_pthread_getspecific
#define pthread_sigmask c_stub_pthread_sigmask
#define regcomp c_stub_regcomp
#define regexec c_stub_regexec
#define regfree c_stub_regfree
#define regerror c_stub_regerror
#define dlopen c_stub_dlopen
#define dlsym c_stub_dlsym
#define dlclose c_stub_dlclose
#define dlerror c_stub_dlerror
#ifdef __FreeBSD__
/* freebsd's _SC_/_PC_ numbers are in fbsd.h */
#define sysconf c_stub_sysconf
#define pathconf c_stub_pathconf
#define fpathconf c_stub_fpathconf
#endif
#ifdef __FreeBSD__
struct FILE;
static void memst_sync(struct FILE *), memst_close(struct FILE *);
#define C_FFLUSHED(f) memst_sync(f)
#define C_FCLOSED(f) memst_close(f)
#endif
#ifdef __FreeBSD__
#define glob c_glob
#define globfree c_globfree
#define fnmatch c_fnmatch
#define ftw c_ftw
#define nftw c_nftw
#define clock c_clock
#define times c_times
#define sigaction ci_sigaction
#define nl_langinfo c_nl_langinfo
#define localeconv c_localeconv
#define setlocale c_setlocale
#define ilogb c_ilogb
#define tcflush c_tcflush
#define tcflow c_tcflow
#define getnameinfo c_getnameinfo
#define getservbyname c_getservbyname      /* c.h knows no /etc/services */
#define mount c_mount                      /* and has linux's arguments for these two */
#define sendfile c_sendfile
#define uname c_uname        /* the exported one is FreeBSD's first, of 32-byte names */
#endif
#define in6addr_any c_in6_any      /* c.h's are static, fbsd2.h exports the names */
#define in6addr_loopback c_in6_loopback
#include "c.h"
#undef in6addr_any
#ifdef __FreeBSD__
#undef uname
#undef getservbyname
#undef getnameinfo
#undef glob
#undef globfree
#undef fnmatch
#undef ftw
#undef nftw
#undef clock
#undef times
#undef sigaction
#undef nl_langinfo
#undef localeconv
#undef setlocale
#undef ilogb
#undef tcflush
#undef tcflow
#define FBSD4_PROTO
#include "fbsd4.h"
#undef FBSD4_PROTO
#undef mount
#undef sendfile
#endif
#undef in6addr_loopback
#undef dlopen
#undef dlsym
#undef dlclose
#undef dlerror
#undef sysconf
#undef pathconf
#undef fpathconf
#ifdef __FreeBSD__
long sysconf(int name);
long pathconf(const char *p, int name);
long fpathconf(int fd, int name);
#endif
#undef sigsetjmp
#undef siglongjmp
#undef pthread_atfork
#undef pthread_attr_destroy
#undef pthread_attr_init
#undef pthread_attr_setdetachstate
#undef pthread_attr_setstacksize
#undef pthread_cond_broadcast
#undef pthread_cond_destroy
#undef pthread_cond_init
#undef pthread_cond_signal
#undef pthread_cond_timedwait
#undef pthread_cond_wait
#undef pthread_create
#undef pthread_detach
#undef pthread_equal
#undef pthread_join
#undef pthread_key_create
#undef pthread_key_delete
#undef pthread_kill
#undef pthread_mutex_destroy
#undef pthread_mutex_init
#undef pthread_mutex_lock
#undef pthread_mutex_trylock
#undef pthread_mutex_unlock
#undef pthread_mutexattr_destroy
#undef pthread_mutexattr_init
#undef pthread_mutexattr_settype
#undef pthread_once
#undef pthread_rwlock_destroy
#undef pthread_rwlock_init
#undef pthread_rwlock_rdlock
#undef pthread_rwlock_unlock
#undef pthread_rwlock_wrlock
#undef pthread_self
#undef pthread_setcancelstate
#undef pthread_setspecific
#undef pthread_getspecific
#undef pthread_sigmask
#undef regcomp
#undef regexec
#undef regfree
#undef regerror

/* ---- ELF ---- */

typedef struct { unsigned char e_ident[16]; uint16_t e_type, e_machine; uint32_t e_version; uint64_t e_entry, e_phoff, e_shoff; uint32_t e_flags; uint16_t e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx; } Ehdr;
typedef struct { uint32_t p_type, p_flags; uint64_t p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align; } Phdr;
typedef struct { int64_t d_tag; uint64_t d_val; } Dyn;
typedef struct { uint32_t st_name; unsigned char st_info, st_other; uint16_t st_shndx; uint64_t st_value, st_size; } Sym;
typedef struct { uint64_t r_offset, r_info; int64_t r_addend; } Rela;

enum { PT_LOAD = 1, PT_DYNAMIC = 2, PT_INTERP = 3, PT_PHDR = 6, PT_TLS = 7, PT_GNU_RELRO = 0x6474e552 };
enum { DT_NULL = 0, DT_NEEDED = 1, DT_PLTRELSZ = 2, DT_HASH = 4, DT_STRTAB = 5, DT_SYMTAB = 6, DT_RELA = 7, DT_RELASZ = 8,
       DT_INIT = 12, DT_FINI = 13, DT_SONAME = 14, DT_RPATH = 15, DT_JMPREL = 23, DT_INIT_ARRAY = 25, DT_FINI_ARRAY = 26,
       DT_INIT_ARRAYSZ = 27, DT_FINI_ARRAYSZ = 28, DT_RUNPATH = 29, DT_PREINIT_ARRAY = 32, DT_PREINIT_ARRAYSZ = 33 };
#define DT_GNU_HASH 0x6ffffef5
#define DT_RELRSZ 35
#define DT_RELR 36
#define DT_VERSYM 0x6ffffff0
#define DT_VERNEED 0x6ffffffe
#define DT_VERNEEDNUM 0x6fffffff
enum { R_NONE = 0, R_64 = 1, R_COPY = 5, R_GLOB_DAT = 6, R_JUMP_SLOT = 7, R_RELATIVE = 8, R_DTPMOD64 = 16, R_DTPOFF64 = 17,
       R_TPOFF64 = 18, R_IRELATIVE = 37 };
enum { AT_NULL = 0, AT_PHDR = 3, AT_PHNUM = 5, AT_PAGESZ = 6, AT_BASE = 7, AT_ENTRY = 9 };
#ifdef __FreeBSD__
enum { AT_EXECPATH = 15, AT_CANARY = 16, AT_CANARYLEN = 17, AT_OSRELDATE = 18, AT_NCPUS = 19, AT_PAGESIZES = 20, AT_PAGESIZESLEN = 21, AT_HWCAP = 25, AT_HWCAP2 = 26 };
#else
enum { AT_RANDOM = 25, AT_EXECFN = 31 };
#endif
#define STB_WEAK 2
#define STT_TLS 6
#define ELF_ST_BIND(i) ((i) >> 4)
#define ELF_ST_TYPE(i) ((i) & 15)

/* ---- the objects: the program, the libraries, and this one ---- */

struct obj {
    char *name;
    uintptr_t base;
    Dyn *dyn;
    Sym *syms;
    char *str;
    uint32_t *hash, *gnuhash;
    Rela *rela, *jmprel;
    size_t relasz, pltrelsz, relrsz;
    uint64_t *relr;
    uintptr_t init, fini, initarr, finiarr, preinit;
    size_t ninit, nfini, npreinit;
    Phdr *phdr;
    int phnum, self, main, inited, tlsid, refs;
    uintptr_t relro, relrosz;
    void *tlsimg;
    size_t tlsfsz, tlssz, tlsalign, tlsoff;
    unsigned long dev, ino;
    char *runpath;
    uint16_t *versym;
    char *verneed;
    size_t nverneed;
    struct obj *next;
};

static struct obj self_obj, main_obj, *objs, *objs_last;
static int musl_abi;
static long *auxv_p;
static uintptr_t tp_addr;
static size_t tls_total, tls_maxalign = 64, tls_cap;   /* tls_cap: what every thread has, with room for what dlopen brings */
#define TLS_ROOM (128 << 10)
static int tls_count;
static struct obj *tls_mods[256];
static char dl_err[256];
#ifdef __FreeBSD__
static const char *const libc_names[] = { "libc.so.7", "libsys.so.7", "libthr.so.3", "libm.so.5", "ld-elf.so.1", "libpthread.so", "libthr.so", "libm.so", "libsys.so",
    "libc-chamesle.so", 0 };
#else
static const char *const libc_names[] = { "libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2", "librt.so.1", "libresolv.so.2",
    "libutil.so.1", "libcrypt.so.1", "ld-linux-x86-64.so.2", "libc.musl-x86_64.so.1", "ld-musl-x86_64.so.1", "libc-chamesle.so", 0 };
#endif

static void say_(const char *a, const char *b, const char *c)
{
    const char *p[4] = { "libc-chamesle: ", a, b, c };
    int i;
    for (i = 0; i < 4; i++) if (p[i]) write(2, p[i], strlen(p[i]));
    write(2, "\n", 1);
}
static __attribute__((noreturn)) void die_(const char *a, const char *b) { say_(a, b, 0); _exit(127); }

static void obj_dyn(struct obj *o)
{
    Dyn *d;
    for (d = o->dyn; d->d_tag != DT_NULL; d++) {
        uintptr_t v = d->d_val, a = o->base + v;
        switch (d->d_tag) {
        case DT_STRTAB: o->str = (char *)a; break;
        case DT_SYMTAB: o->syms = (Sym *)a; break;
        case DT_HASH: o->hash = (uint32_t *)a; break;
        case DT_GNU_HASH: o->gnuhash = (uint32_t *)a; break;
        case DT_RELA: o->rela = (Rela *)a; break;
        case DT_RELASZ: o->relasz = v; break;
        case DT_JMPREL: o->jmprel = (Rela *)a; break;
        case DT_PLTRELSZ: o->pltrelsz = v; break;
        case DT_RELR: o->relr = (uint64_t *)a; break;
        case DT_RELRSZ: o->relrsz = v; break;
        case DT_INIT: o->init = a; break;
        case DT_FINI: o->fini = a; break;
        case DT_INIT_ARRAY: o->initarr = a; break;
        case DT_INIT_ARRAYSZ: o->ninit = v / 8; break;
        case DT_FINI_ARRAY: o->finiarr = a; break;
        case DT_FINI_ARRAYSZ: o->nfini = v / 8; break;
        case DT_PREINIT_ARRAY: o->preinit = a; break;
        case DT_PREINIT_ARRAYSZ: o->npreinit = v / 8; break;
        case DT_VERSYM: o->versym = (uint16_t *)a; break;
        case DT_VERNEED: o->verneed = (char *)a; break;
        case DT_VERNEEDNUM: o->nverneed = v; break;
        }
    }
    for (d = o->dyn; d->d_tag != DT_NULL; d++)
        if ((d->d_tag == DT_RUNPATH || d->d_tag == DT_RPATH) && o->str) o->runpath = o->str + d->d_val;
}

static void obj_phdrs(struct obj *o)
{
    int i;
    for (i = 0; i < o->phnum; i++) {
        Phdr *p = &o->phdr[i];
        if (p->p_type == PT_DYNAMIC) o->dyn = (Dyn *)(o->base + p->p_vaddr);
        else if (p->p_type == PT_GNU_RELRO) { o->relro = o->base + p->p_vaddr; o->relrosz = p->p_memsz; }
        else if (p->p_type == PT_TLS) {
            o->tlsimg = (void *)(o->base + p->p_vaddr); o->tlsfsz = p->p_filesz; o->tlssz = p->p_memsz;
            o->tlsalign = p->p_align ? p->p_align : 1;
        }
    }
}

/* ---- finding a symbol ---- */

static uint32_t gnu_hash(const char *s) { uint32_t h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h; }
static uint32_t sysv_hash(const char *s)
{
    uint32_t h = 0, g;
    while (*s) { h = (h << 4) + (unsigned char)*s++; g = h & 0xf0000000; if (g) h ^= g >> 24; h &= ~g; }
    return h;
}

static int sym_ok(const Sym *s) { return s->st_shndx != 0 && (s->st_value || ELF_ST_TYPE(s->st_info) == STT_TLS) && ELF_ST_BIND(s->st_info) != 0; }

static Sym *obj_sym(struct obj *o, const char *name, uint32_t gh, uint32_t sh)
{
    if (o->gnuhash) {
        uint32_t *g = o->gnuhash, nb = g[0], off = g[1], bs = g[2], sft = g[3], *buckets, *chain, i;
        uint64_t *bloom = (uint64_t *)(g + 4), w, m;
        if (!nb) return 0;
        w = bloom[(gh / 64) % bs];
        m = (1ull << (gh % 64)) | (1ull << ((gh >> sft) % 64));
        if ((w & m) != m) return 0;
        buckets = (uint32_t *)(bloom + bs);
        chain = buckets + nb;
        if ((i = buckets[gh % nb]) < off) return 0;
        for (;; i++) {
            uint32_t c = chain[i - off];
            if ((gh | 1) == (c | 1) && !strcmp(name, o->str + o->syms[i].st_name) && sym_ok(&o->syms[i])) return &o->syms[i];
            if (c & 1) return 0;
        }
    }
    if (o->hash) {
        uint32_t nb = o->hash[0], *b = o->hash + 2, *c = b + nb, i;
        for (i = b[sh % nb]; i; i = c[i]) if (!strcmp(name, o->str + o->syms[i].st_name) && sym_ok(&o->syms[i])) return &o->syms[i];
    }
    return 0;
}

/* the global scope: the program, then the libraries in the order they came, this libc where libc.so.6 was */
static Sym *lookup(const char *name, struct obj *skip, struct obj **def)
{
    uint32_t gh = gnu_hash(name), sh = sysv_hash(name);
    struct obj *o;
    Sym *weak = 0;
    struct obj *wo = 0;
    for (o = objs; o; o = o->next) {
        Sym *s;
        if (o == skip) continue;
        if ((s = obj_sym(o, name, gh, sh))) {
            if (ELF_ST_BIND(s->st_info) != STB_WEAK) { *def = o; return s; }
            if (!weak) { weak = s; wo = o; }
        }
    }
    *def = wo;
    return weak;
}

/* a function no library had when it was asked for: looked up again when it is called, since a module may come after
 * who uses it (the X server's do), and named if it is still nowhere */
static int dl_debug;
#define MISSING 1024
static const char *missing_name[MISSING];
static uintptr_t missing_got[MISSING];
static int nmissing;
static unsigned char *missing_stubs;
static uintptr_t obj_fn(struct obj *def, Sym *s);
__attribute__((used)) static uintptr_t missing_find(int i)
{
    struct obj *def;
    Sym *s;
    if (missing_got[i]) return missing_got[i];
    if (!(s = lookup(missing_name[i], 0, &def))) die_("called a function this libc does not have: ", missing_name[i]);
    return missing_got[i] = obj_fn(def, s);
}
/* its number is on the stack, over the caller's address; every register an argument can be in is kept */
void missing_go(void);
__asm__(".text\n.hidden missing_go\nmissing_go:\n"
    " push %rax\n push %rdi\n push %rsi\n push %rdx\n push %rcx\n push %r8\n push %r9\n push %r10\n sub $128,%rsp\n"
    " movups %xmm0,(%rsp)\n movups %xmm1,16(%rsp)\n movups %xmm2,32(%rsp)\n movups %xmm3,48(%rsp)\n"
    " movups %xmm4,64(%rsp)\n movups %xmm5,80(%rsp)\n movups %xmm6,96(%rsp)\n movups %xmm7,112(%rsp)\n"
    " mov 192(%rsp),%edi\n call missing_find\n mov %rax,%r11\n"
    " movups (%rsp),%xmm0\n movups 16(%rsp),%xmm1\n movups 32(%rsp),%xmm2\n movups 48(%rsp),%xmm3\n"
    " movups 64(%rsp),%xmm4\n movups 80(%rsp),%xmm5\n movups 96(%rsp),%xmm6\n movups 112(%rsp),%xmm7\n add $128,%rsp\n"
    " pop %r10\n pop %r9\n pop %r8\n pop %rcx\n pop %rdx\n pop %rsi\n pop %rdi\n pop %rax\n add $8,%rsp\n jmp *%r11\n");
static uintptr_t missing_stub(const char *name)
{
    unsigned char *s;
    uintptr_t f = (uintptr_t)missing_go;
    int i;
    for (i = 0; i < nmissing; i++) if (!strcmp(missing_name[i], name)) return (uintptr_t)(missing_stubs + i * 32);
    if (nmissing >= MISSING) die_("too many functions are missing: ", name);
    if (!missing_stubs && (missing_stubs = mmap(0, MISSING * 32, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)) == MAP_FAILED) die_("no memory", 0);
    s = missing_stubs + nmissing * 32;
    s[0] = 0x68; memcpy(s + 1, &nmissing, 4);                       /* push $n */
    s[5] = 0x49; s[6] = 0xbb; memcpy(s + 7, &f, 8);                 /* mov $missing_go,%r11 */
    s[15] = 0x41; s[16] = 0xff; s[17] = 0xe3;                       /* jmp *%r11 */
    missing_name[nmissing++] = name;
    return (uintptr_t)s;
}

/* ---- relocating ---- */

/* stat@FBSD_1.5 */
static const char *sym_version(struct obj *o, uint32_t si)
{
    char *vn = o->verneed;
    size_t i;
    unsigned want;
    if (!o->versym || !vn || (want = o->versym[si] & 0x7fff) < 2) return 0;
    for (i = 0; i < o->nverneed; i++) {
        uint16_t cnt = *(uint16_t *)(vn + 2);
        uint32_t aux = *(uint32_t *)(vn + 8), next = *(uint32_t *)(vn + 12);
        char *a = vn + aux;
        while (cnt--) {
            if (*(uint16_t *)(a + 6) == want) return o->str + *(uint32_t *)(a + 8);
            if (!*(uint32_t *)(a + 12)) break;
            a += *(uint32_t *)(a + 12);
        }
        if (!next) break;
        vn += next;
    }
    return 0;
}
#ifdef __FreeBSD__
/* newest abi only: refs to old versions stay missing */
static const char *const abi_new[] = { "alphasort", "FBSD_1.5", "basename", "FBSD_1.5", "dirname", "FBSD_1.5", "fhstat", "FBSD_1.5",
    "fhstatfs", "FBSD_1.5", "fstat", "FBSD_1.5", "fstatat", "FBSD_1.5", "fstatfs", "FBSD_1.5", "fts_children", "FBSD_1.5",
    "fts_close", "FBSD_1.5", "fts_get_clientptr", "FBSD_1.5", "fts_get_stream", "FBSD_1.5", "fts_open", "FBSD_1.5", "fts_read", "FBSD_1.5",
    "fts_set", "FBSD_1.5", "fts_set_clientptr", "FBSD_1.5", "ftw", "FBSD_1.5", "getdents", "FBSD_1.5", "getdirentries", "FBSD_1.5",
    "getfsstat", "FBSD_1.5", "getmntinfo", "FBSD_1.5", "glob", "FBSD_1.5", "globfree", "FBSD_1.5", "kevent", "FBSD_1.5", "lstat", "FBSD_1.5",
    "mknod", "FBSD_1.5", "mknodat", "FBSD_1.5", "nftw", "FBSD_1.5", "qsort_r", "FBSD_1.7", "readdir", "FBSD_1.5", "readdir_r", "FBSD_1.5",
    "scandir", "FBSD_1.5", "stat", "FBSD_1.5", "statfs", "FBSD_1.5", "sem_destroy", "FBSD_1.2", "sem_getvalue", "FBSD_1.2", "sem_init", "FBSD_1.2",
    "sem_post", "FBSD_1.2", "sem_timedwait", "FBSD_1.2", "sem_trywait", "FBSD_1.2", "sem_wait", "FBSD_1.2", 0 };
static int abi_old(const char *name, const char *ver)
{
    int i;
    if (!ver) return 0;
    for (i = 0; abi_new[i]; i += 2) if (!strcmp(name, abi_new[i])) return strcmp(ver, abi_new[i + 1]) != 0;
    return 0;
}
#else
#define abi_old(n, v) 0
#endif

#ifdef __FreeBSD__
/* resolvers get cpu_feature{,2}, cpu_stdext_feature{,2} */
static uintptr_t ifunc(uintptr_t f)
{
    unsigned a, b, c, d, b7 = 0, c7 = 0, max;
    __asm__ volatile("cpuid" : "=a"(max), "=b"(b), "=c"(c), "=d"(d) : "a"(0), "c"(0));
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(1), "c"(0));
    if (max >= 7) { unsigned a7, d7; __asm__ volatile("cpuid" : "=a"(a7), "=b"(b7), "=c"(c7), "=d"(d7) : "a"(7), "c"(0)); }
    return ((uintptr_t (*)(unsigned, unsigned, unsigned, unsigned))f)(d, c, b7, c7);
}
#else
static uintptr_t ifunc(uintptr_t f) { return ((uintptr_t (*)(void))f)(); }
#endif

static void reloc_list(struct obj *o, Rela *r, size_t sz, int pass)
{
    size_t i, n = sz / sizeof *r;
    for (i = 0; i < n; i++) {
        uint32_t type = r[i].r_info & 0xffffffff, si = r[i].r_info >> 32;
        uint64_t *at = (uint64_t *)(o->base + r[i].r_offset);
        Sym *s = si ? &o->syms[si] : 0, *d = 0;
        struct obj *def = o;
        const char *name = s ? o->str + s->st_name : "";
        uintptr_t v = 0;
        if (type == R_NONE) continue;
        if (type == R_RELATIVE) { if (pass == 0) *at = o->base + r[i].r_addend; continue; }
        if (type == R_IRELATIVE) { if (pass == 3) *at = ifunc(o->base + r[i].r_addend); continue; }   /* last, resolvers read the got */
        if (pass != (type == R_COPY ? 2 : 1)) continue;     /* after what they copy */
        if (s) {
            if (type == R_COPY) d = lookup(name, o, &def);
            else if (ELF_ST_BIND(s->st_info) == 0 && s->st_shndx) d = s;        /* a local symbol: this object's own */
            else d = lookup(name, 0, &def);
            if (d && def->self && abi_old(name, sym_version(o, si))) {
                char *nv = malloc(strlen(name) + strlen(sym_version(o, si)) + 2);
                if (nv) { sprintf(nv, "%s@%s", name, sym_version(o, si)); name = nv; }
                d = 0;
            }
            if (!d) {
                if (ELF_ST_BIND(s->st_info) == STB_WEAK) { if (type != R_COPY && type != R_TPOFF64) *at = 0; continue; }
                if (dl_debug) say_("missing: ", name, o->self ? " (in libc-chamesle.so)" : o->main ? "" : strrchr(o->name, '/') ? strrchr(o->name, '/') : o->name);
                *at = missing_stub(name);
                continue;
            }
            v = ELF_ST_TYPE(d->st_info) == STT_TLS ? d->st_value : def->base + d->st_value;
        }
        switch (type) {
        case R_GLOB_DAT: case R_JUMP_SLOT: *at = v; break;
        case R_64: *at = v + r[i].r_addend; break;
        case R_COPY: memcpy(at, (void *)v, s->st_size); break;
        case R_DTPMOD64: *at = def->tlsid; break;
        case R_DTPOFF64: *at = (s ? d->st_value : 0) + r[i].r_addend; break;
        case R_TPOFF64: *at = (s ? d->st_value : 0) + r[i].r_addend - def->tlsoff; break;
        default: say_("a relocation this linker does not know, in ", o->name, 0); break;
        }
    }
}

/* DT_RELR: relative relocations packed as an address, then bitmaps of the 63 words after it */
static void relr_apply(uintptr_t base, uint64_t *r, size_t sz)
{
    uint64_t *where = 0;
    size_t i;
    for (i = 0; i < sz / 8; i++) {
        uint64_t w = r[i];
        if (!(w & 1)) { where = (uint64_t *)(base + w); *where++ += base; }
        else {
            int k;
            for (k = 0, w >>= 1; w; w >>= 1, k++) if (w & 1) where[k] += base;
            where += 63;
        }
    }
}

static void relocate(struct obj *o, int pass)
{
    if (pass == 0 && o->relr) relr_apply(o->base, o->relr, o->relrsz);
    if (o->rela) reloc_list(o, o->rela, o->relasz, pass);
    if (o->jmprel) reloc_list(o, o->jmprel, o->pltrelsz, pass);
}

/* the first thing that runs: no global variable is usable until this is done */
static void self_relocate(uintptr_t base, Dyn *dyn)
{
    Rela *rela = 0, *jmp = 0;
    Sym *syms = 0;
    uint64_t *relr = 0;
    size_t rsz = 0, jsz = 0, rrsz = 0, i;
    for (; dyn->d_tag; dyn++) {
        if (dyn->d_tag == DT_RELA) rela = (Rela *)(base + dyn->d_val);
        else if (dyn->d_tag == DT_RELASZ) rsz = dyn->d_val;
        else if (dyn->d_tag == DT_JMPREL) jmp = (Rela *)(base + dyn->d_val);
        else if (dyn->d_tag == DT_PLTRELSZ) jsz = dyn->d_val;
        else if (dyn->d_tag == DT_SYMTAB) syms = (Sym *)(base + dyn->d_val);
        else if (dyn->d_tag == DT_RELR) relr = (uint64_t *)(base + dyn->d_val);
        else if (dyn->d_tag == DT_RELRSZ) rrsz = dyn->d_val;
    }
    if (relr) relr_apply(base, relr, rrsz);
    for (i = 0; i < rsz / sizeof(Rela) + jsz / sizeof(Rela); i++) {
        Rela *r = i < rsz / sizeof(Rela) ? &rela[i] : &jmp[i - rsz / sizeof(Rela)];
        uint32_t type = r->r_info & 0xffffffff, si = r->r_info >> 32;
        uint64_t *at = (uint64_t *)(base + r->r_offset);
        if (type == R_RELATIVE) *at = base + r->r_addend;
        else if ((type == R_GLOB_DAT || type == R_JUMP_SLOT || type == R_64) && si && syms[si].st_shndx)
            *at = base + syms[si].st_value + (type == R_64 ? r->r_addend : 0);
    }
}

/* ---- mapping a library ---- */

static int is_libc(const char *n)
{
    const char *b = strrchr(n, '/');
    int i;
    b = b ? b + 1 : n;
    for (i = 0; libc_names[i]; i++) if (!strcmp(b, libc_names[i])) return 1;
    return 0;
}

static int dl_fd = -1;          /* fdlopen's file, for the next map_file */
static struct obj *map_file(const char *path)
{
    struct stat fst;
    unsigned char buf[4096];
    Ehdr *eh = (Ehdr *)buf;
    Phdr *ph;
    uintptr_t lo = ~(uintptr_t)0, hi = 0, base;
    struct obj *o;
    int fd = dl_fd >= 0 ? dup(dl_fd) : open(path, O_RDONLY), i;
    dl_fd = -1;                 /* its dependencies are files again */
    if (fd < 0) return 0;
    if (pread(fd, buf, sizeof buf, 0) < (ssize_t)sizeof(Ehdr) || memcmp(buf, "\177ELF", 4) || buf[4] != 2 || eh->e_machine != 62
        || eh->e_phoff + (size_t)eh->e_phnum * sizeof(Phdr) > sizeof buf) { close(fd); return 0; }
    ph = (Phdr *)(buf + eh->e_phoff);
    for (i = 0; i < eh->e_phnum; i++) if (ph[i].p_type == PT_LOAD) {
        if (ph[i].p_vaddr < lo) lo = ph[i].p_vaddr;
        if (ph[i].p_vaddr + ph[i].p_memsz > hi) hi = ph[i].p_vaddr + ph[i].p_memsz;
    }
    lo &= ~4095UL;
    hi = (hi + 4095) & ~4095UL;
    if (eh->e_type == 2) {            /* ET_EXEC */
        if (mmap((void *)lo, hi - lo, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { close(fd); return 0; }
        base = 0;
    } else {
        base = (uintptr_t)mmap(0, hi - lo, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (base == (uintptr_t)MAP_FAILED) { close(fd); return 0; }
        base -= lo;
    }
    for (i = 0; i < eh->e_phnum; i++) {
        Phdr *p = &ph[i];
        uintptr_t start, fend, mend;
        int prot;
        if (p->p_type != PT_LOAD) continue;
        prot = (p->p_flags & 4 ? PROT_READ : 0) | (p->p_flags & 2 ? PROT_WRITE : 0) | (p->p_flags & 1 ? PROT_EXEC : 0);
        start = (base + p->p_vaddr) & ~4095UL;
        fend = base + p->p_vaddr + p->p_filesz;
        mend = base + p->p_vaddr + p->p_memsz;
        if (mmap((void *)start, fend - start, prot | PROT_WRITE, MAP_PRIVATE | MAP_FIXED, fd, p->p_offset & ~4095UL) == MAP_FAILED) { close(fd); return 0; }
        if (p->p_memsz > p->p_filesz) {               /* .bss: the rest of the last file page, then fresh pages */
            uintptr_t pe = (fend + 4095) & ~4095UL;
            memset((void *)fend, 0, pe - fend < mend - fend ? pe - fend : mend - fend);
            if (mend > pe) mmap((void *)pe, ((mend + 4095) & ~4095UL) - pe, prot, MAP_PRIVATE | MAP_FIXED | MAP_ANONYMOUS, -1, 0);
        }
        mprotect((void *)start, ((fend + 4095) & ~4095UL) - start, prot);
    }
    if (fstat(fd, &fst) < 0) fst.st_ino = 0;
    close(fd);
    o = calloc(1, sizeof *o);
    o->dev = fst.st_dev; o->ino = fst.st_ino;
    o->base = base;
    o->name = strdup(path);
    o->phnum = eh->e_phnum;
    o->phdr = malloc(eh->e_phnum * sizeof(Phdr));
    memcpy(o->phdr, ph, eh->e_phnum * sizeof(Phdr));
    obj_phdrs(o);
    if (!o->dyn) { say_(path, " has no dynamic section", 0); return 0; }
    obj_dyn(o);
    return o;
}

static int try_dir(const char *dir, const char *name, char *out, size_t n)
{
    snprintf(out, n, "%s/%s", dir, name);
    return access(out, R_OK) == 0;
}

static struct obj *find_lib(const char *name, struct obj *by)
{
#ifdef __FreeBSD__
    static const char *const dirs[] = { "/lib", "/usr/lib", "/usr/local/lib", 0 };     /* no hints file */
#else
    static const char *const dirs[] = { "/lib", "/usr/lib", "/lib64", "/usr/lib64", "/usr/local/lib", "/lib/x86_64-linux-gnu", "/usr/lib/x86_64-linux-gnu", 0 };
#endif
    char path[4096];
    const char *e = getenv("LD_LIBRARY_PATH");
    struct obj *o;
    int i;
    for (o = objs; o; o = o->next) { const char *b = strrchr(o->name, '/'); if (!strcmp(b ? b + 1 : o->name, name)) return o; }
    if (strchr(name, '/')) return map_file(name);
    if (by && by->runpath) {                          /* RUNPATH, with $ORIGIN */
        char rp[4096], *s, *t;
        snprintf(rp, sizeof rp, "%s", by->runpath);
        for (s = rp; s && *s; s = t) {
            char d[4096];
            if ((t = strchr(s, ':'))) *t++ = 0;
            if (!strncmp(s, "$ORIGIN", 7)) { const char *sl = strrchr(by->name, '/'); snprintf(d, sizeof d, "%.*s%s", sl ? (int)(sl - by->name) : 1, sl ? by->name : ".", s + 7); }
            else snprintf(d, sizeof d, "%s", s);
            if (try_dir(d, name, path, sizeof path)) return map_file(path);
        }
    }
    if (e) {
        char lp[4096], *s, *t;
        snprintf(lp, sizeof lp, "%s", e);
        for (s = lp; s && *s; s = t) { if ((t = strchr(s, ':'))) *t++ = 0; if (try_dir(s, name, path, sizeof path)) return map_file(path); }
    }
#ifndef __FreeBSD__
    /* a glibc program looks in /usr/lib-glibc first, a musl one in /usr/lib-musl: the two kinds side by side */
    if (try_dir(musl_abi ? "/usr/lib-musl" : "/usr/lib-glibc", name, path, sizeof path)) return map_file(path);
    if (try_dir(musl_abi ? "/lib-musl" : "/lib-glibc", name, path, sizeof path)) return map_file(path);
#endif
    for (i = 0; dirs[i]; i++) if (try_dir(dirs[i], name, path, sizeof path)) return map_file(path);
    return 0;
}

static void append(struct obj *o) { if (objs_last) objs_last->next = o; else objs = o; objs_last = o; o->next = 0; }
/* a dlopen that failed takes what it had added off the list again */
static void drop_after(struct obj *last) { last->next = 0; objs_last = last; }
static void thr_tls_new(struct obj *o);
static int listed(struct obj *x) { struct obj *o; for (o = objs; o; o = o->next) if (o == x) return 1; return 0; }

/* every DT_NEEDED, breadth first from o; returns 0 or the name that could not be found */
static const char *load_deps(struct obj *from)
{
    struct obj *o;
    for (o = from; o; o = o->next) {
        Dyn *d;
        for (d = o->dyn; d->d_tag; d++) {
            const char *n;
            struct obj *l;
            if (d->d_tag != DT_NEEDED) continue;
            n = o->str + d->d_val;
            if (is_libc(n)) { if (!listed(&self_obj)) append(&self_obj); continue; }
            for (l = objs; l; l = l->next) { const char *b = strrchr(l->name, '/'); if (!strcmp(b ? b + 1 : l->name, n)) break; }
            if (l) continue;
            if (!(l = find_lib(n, o))) return n;
            append(l);
        }
    }
    return 0;
}

/* ---- TLS: static blocks below the thread pointer, a glibc and musl shaped TCB above it ---- */

static void tls_place(struct obj *o)
{
    if (!o->tlssz) return;
    if (tls_count >= 255) die_("too many objects with TLS", 0);
    o->tlsid = ++tls_count;
    tls_mods[o->tlsid] = o;
    if (o->tlsalign > tls_maxalign) tls_maxalign = o->tlsalign;
    tls_total = (tls_total + o->tlssz + o->tlsalign - 1) & ~(o->tlsalign - 1);
    o->tlsoff = tls_total;
}

#define TCB_SIZE 8192
static void thr_main_init(uintptr_t tp);
#ifdef __FreeBSD__
static void set_fs(uintptr_t tp) { sys2(165, 129, &tp); }       /* sysarch(AMD64_SET_FSBASE) */
static void stack_guard(const unsigned char *c, size_t n);
static void rune_fill(void);
#else
static void set_fs(uintptr_t tp) { sys2(158, 0x1002, tp); }     /* arch_prctl(ARCH_SET_FS) */
#endif
static void tls_setup(const unsigned char *rnd)
{
    size_t tcb = TCB_SIZE, size = (tls_cap = tls_total + TLS_ROOM) + tls_maxalign + tcb;
    char *m = mmap(0, (size + 4095) & ~4095UL, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    struct obj *o;
    uintptr_t tp = ((uintptr_t)m + tls_cap + tls_maxalign - 1) & ~(tls_maxalign - 1);
    uintptr_t *t = (uintptr_t *)tp;
    t[0] = tp;                       /* glibc and musl: the thread pointer points at itself */
    t[2] = tp;                       /* glibc's self */
    if (rnd) { memcpy(&t[5], rnd, 8); t[5] &= ~(uintptr_t)0xff; memcpy(&t[6], rnd + 8, 8); }   /* stack guard at fs:0x28 */
    for (o = objs; o; o = o->next) if (o->tlssz) memcpy((char *)tp - o->tlsoff, o->tlsimg, o->tlsfsz);
    set_fs(tp);
    tp_addr = tp;
    thr_main_init(tp);
}

typedef struct { unsigned long mod, off; } tls_index;
void *__tls_get_addr(tls_index *ti)
{
    struct obj *o = ti->mod < 256 ? tls_mods[ti->mod] : 0;
    uintptr_t tp;
    __asm__("mov %%fs:0,%0" : "=r"(tp));
    return o ? (char *)tp - o->tlsoff + ti->off : 0;
}

/* ---- constructors and destructors ---- */

static int run_argc;
extern char *__progname;
static char **run_argv;

static struct obj *ran[1024];     /* in the order they started */
static int nran;
static void obj_init(struct obj *o)
{
    size_t i;
    Dyn *d;
    if (o->inited || o->self) return;
    o->inited = 1;
    for (d = o->dyn; d && d->d_tag; d++) if (d->d_tag == DT_NEEDED) {       /* what it needs starts first */
        const char *n = o->str + d->d_val;
        struct obj *l;
        for (l = objs; l; l = l->next) { const char *b = strrchr(l->name, '/'); if (!strcmp(b ? b + 1 : l->name, n)) { if (!l->main) obj_init(l); break; } }
    }
    if (nran < 1024) ran[nran++] = o;
    if (o->init) ((void (*)(int, char **, char **))o->init)(run_argc, run_argv, environ);
    for (i = 0; i < o->ninit; i++) {
        uintptr_t f = ((uintptr_t *)o->initarr)[i];
        if (f && f != (uintptr_t)-1) ((void (*)(int, char **, char **))f)(run_argc, run_argv, environ);
    }
}

static void fini_all(void)
{
    size_t k;
    while (nran > 0) {              /* the reverse of how they started */
        struct obj *o = ran[--nran];
        for (k = o->nfini; k > 0; k--) { uintptr_t f = ((uintptr_t *)o->finiarr)[k - 1]; if (f && f != (uintptr_t)-1) ((void (*)(void))f)(); }
        if (o->fini) ((void (*)(void))o->fini)();
    }
}

/* ---- start ---- */

#ifdef __FreeBSD__
/* rdi = &argc for _start, rsi = rtld cleanup */
__asm__(".text\n.global _dl_start\n.type _dl_start,@function\n_dl_start:\n"
        " xor %rbp,%rbp\n mov %rsp,%r12\n and $-16,%rsp\n call _dl_start_c\n"
        " mov %r12,%rsp\n mov %rax,%rdi\n lea fini_all(%rip),%rsi\n jmp *%rdx\n");
#else
__asm__(".text\n.global _dl_start\n.type _dl_start,@function\n_dl_start:\n"
        " xor %rbp,%rbp\n mov %rsp,%rdi\n and $-16,%rsp\n call _dl_start_c\n"
        /* rax: the stack to give the program (argv may have moved), rdx: the entry */
        " mov %rax,%rsp\n mov %rdx,%r11\n lea fini_all(%rip),%rdx\n xor %eax,%eax\n jmp *%r11\n");
#endif

struct start { long *sp; uintptr_t entry; };
extern const char __ehdr_start[] __attribute__((visibility("hidden")));
extern Dyn _DYNAMIC[] __attribute__((visibility("hidden")));
static char self_name[] = "libc-chamesle.so";

static unsigned long aux(long *a, long k) { for (; a[0]; a += 2) if (a[0] == k) return a[1]; return 0; }

__attribute__((used)) struct start _dl_start_c(long *sp)
{
    uintptr_t base = (uintptr_t)__ehdr_start;
    struct start ret;
    long argc, *av, *a;
    char **argv, **envp;
    const char *bad, *interp = 0;
    struct obj *o;
    int i;
    self_relocate(base, _DYNAMIC);

    argc = sp[0];
    argv = (char **)(sp + 1);
    envp = argv + argc + 1;
    for (av = (long *)envp; *av; av++) {}
    auxv_p = av + 1;
    environ = envp;
    dl_debug = getenv("LD_CHAMESLE_DEBUG") != 0;

    self_obj.base = base;
    self_obj.dyn = _DYNAMIC;
    self_obj.self = 1;
    self_obj.name = self_name;
    obj_dyn(&self_obj);
    self_obj.phdr = (Phdr *)(base + ((Ehdr *)base)->e_phoff);
    self_obj.phnum = ((Ehdr *)base)->e_phnum;
    obj_phdrs(&self_obj);

    main_obj.main = 1;
    if (aux(auxv_p, AT_ENTRY) == base + ((Ehdr *)base)->e_entry) {
        /* run as a program: ./libc-chamesle.so PROG ARGS, map PROG and hand it argv from 1 on */
        struct obj *m;
        if (argc < 2) { write(2, "usage: libc-chamesle.so PROGRAM [ARG]...\n", 41); _exit(1); }
        if (!(m = map_file(argv[1]))) die_("cannot load ", argv[1]);
        main_obj = *m;
        main_obj.main = 1;
        {   /* the program's own header: its entry and phdrs */
            unsigned char h[64];
            int fd = open(argv[1], O_RDONLY);
            pread(fd, h, 64, 0);
            close(fd);
            for (a = auxv_p; a[0]; a += 2) {
                if (a[0] == AT_ENTRY) a[1] = (long)(m->base + ((Ehdr *)h)->e_entry);
                if (a[0] == AT_PHDR) a[1] = (long)(m->base + ((Ehdr *)h)->e_phoff);
                if (a[0] == AT_PHNUM) a[1] = ((Ehdr *)h)->e_phnum;
#ifdef __FreeBSD__
                if (a[0] == AT_EXECPATH) { static char ep[1024]; if (realpath(argv[1], ep)) a[1] = (long)ep; }
#endif
            }
        }
        sp[1] = argc - 1;
        sp++;
        argc--;
        argv++;
    } else {
        Phdr *ph = (Phdr *)aux(auxv_p, AT_PHDR);
        main_obj.phdr = ph;
        main_obj.phnum = aux(auxv_p, AT_PHNUM);
        int found = 0;
        for (i = 0; i < main_obj.phnum; i++) if (ph[i].p_type == PT_PHDR) { main_obj.base = (uintptr_t)ph - ph[i].p_vaddr; found = 1; }
        if (!found) for (i = 0; i < main_obj.phnum; i++) if (ph[i].p_type == PT_LOAD) { main_obj.base = (uintptr_t)ph - ph[i].p_offset - ph[i].p_vaddr + ph[i].p_offset; break; }
        obj_phdrs(&main_obj);
        if (!main_obj.dyn) die_("the program has no dynamic section", 0);
        obj_dyn(&main_obj);
        main_obj.name = argv[0];
    }
    for (i = 0; i < main_obj.phnum; i++)
        if (main_obj.phdr[i].p_type == PT_INTERP) interp = (const char *)(main_obj.base + main_obj.phdr[i].p_vaddr);
    musl_abi = interp && strstr(interp, "musl") != 0;
    if (!main_obj.name) main_obj.name = argv[0];

    append(&main_obj);
    if ((bad = load_deps(&main_obj))) die_("cannot find ", bad);
    if (!listed(&self_obj)) append(&self_obj);   /* this libc is in the scope even when the program names no libc */
    if (getenv("LD_TRACE_LOADED_OBJECTS") || dl_debug) {     /* ldd */
        FILE *f = dl_debug ? stderr : stdout;
        for (o = objs; o; o = o->next) fprintf(f, "\t%s => %s (%#lx)\n", o->main ? "" : o->self ? "libc" : strrchr(o->name, '/') ? strrchr(o->name, '/') + 1 : o->name, o->self ? "libc-chamesle.so" : o->name, (unsigned long)o->base);
        fflush(f);
        if (!dl_debug) _exit(0);
    }
    for (o = objs; o; o = o->next) tls_place(o);
#ifdef __FreeBSD__
    stack_guard((const unsigned char *)aux(auxv_p, AT_CANARY), aux(auxv_p, AT_CANARYLEN));
    rune_fill();
    tls_setup(0);
#else
    tls_setup((const unsigned char *)aux(auxv_p, AT_RANDOM));
#endif
    for (o = objs; o; o = o->next) if (!o->self) relocate(o, 0);
    for (o = objs; o; o = o->next) if (!o->self) relocate(o, 1);
    relocate(&self_obj, 1);           /* again, now that the program's copies of stdout, optind and the rest exist */
    for (o = objs; o; o = o->next) if (!o->self) relocate(o, 2);
    for (o = objs; o; o = o->next) if (!o->self) relocate(o, 3);
    for (o = objs; o; o = o->next) if (o->tlssz) memcpy((char *)tp_addr - o->tlsoff, o->tlsimg, o->tlsfsz);    /* the pointers in it are right now */
    environ = envp;
    for (o = objs; o; o = o->next) if (o->relro && !o->main) mprotect((void *)(o->relro & ~4095UL), ((o->relro + o->relrosz + 4095) & ~4095UL) - (o->relro & ~4095UL), PROT_READ);

    run_argc = argc;
    run_argv = argv;
    {   /* the libraries' constructors, the ones furthest from the program first */
        struct obj *list[1024];
        int n = 0;
        for (o = objs; o && n < 1024; o = o->next) if (!o->main) list[n++] = o;
        while (n--) obj_init(list[n]);
    }
#ifdef __FreeBSD__
    {   /* rtld runs ctors before _start too */
        char *sl = argv[0] ? strrchr(argv[0], '/') : 0;
        size_t k;
        __progname = sl ? sl + 1 : argv[0];
        for (k = 0; k < main_obj.npreinit; k++) ((void (*)(int, char **, char **))((uintptr_t *)main_obj.preinit)[k])(argc, argv, environ);
        obj_init(&main_obj);
    }
#endif
    ret.sp = sp;
    ret.entry = aux(auxv_p, AT_ENTRY);
    return ret;
}

/* ---- the program's start: glibc's and musl's __libc_start_main both land here ---- */

char *program_invocation_name, *program_invocation_short_name, *__progname, *__progname_full;
char **__environ;

int __libc_start_main(int (*main)(int, char **, char **), int argc, char **argv, void (*init)(int, char **, char **),
                      void (*fini)(void), void (*rtld_fini)(void), void *stack_end)
{
    char *sl;
    (void)rtld_fini; (void)stack_end;
    environ = __environ = argv + argc + 1;
    program_invocation_name = __progname_full = argv[0];
    sl = argv[0] ? strrchr(argv[0], '/') : 0;
    program_invocation_short_name = __progname = sl ? sl + 1 : argv[0];
    atexit(fini_all);
    if (!musl_abi && init) {          /* glibc before 2.34: __libc_csu_init runs the program's constructors itself */
        init(argc, argv, environ);
        main_obj.inited = 1;
        if (fini) atexit(fini);
    } else {
        size_t i;
        for (i = 0; i < main_obj.npreinit; i++) ((void (*)(int, char **, char **))((uintptr_t *)main_obj.preinit)[i])(argc, argv, environ);
        obj_init(&main_obj);
    }
    exit(main(argc, argv, environ));
}

/* ---- dlopen and friends, on the same loader ---- */

#undef RTLD_DEFAULT
#undef RTLD_NEXT
#define RTLD_NEXT ((void *)-1)
#ifdef __FreeBSD__
#define RTLD_DEFAULT ((void *)-2)
#define RTLD_SELF ((void *)-3)
#define RTLD_NOLOAD_ 0x2000
#else
#define RTLD_DEFAULT ((void *)0)
#define RTLD_SELF ((void *)-3)
#define RTLD_NOLOAD_ 4
#endif

static void *dl_open_(const char *name, int flags)
{
    struct obj *o, *first, *last;
    size_t need;
    const char *bad;
    (void)flags;
    if (!name) return &main_obj;
    if (is_libc(name)) return &self_obj;
    for (o = objs; o; o = o->next) { const char *b = strrchr(o->name, '/'), *nb = strrchr(name, '/'); if (!strcmp(b ? b + 1 : o->name, nb ? nb + 1 : name)) { o->refs++; return o; } }
    if (flags & RTLD_NOLOAD_) { snprintf(dl_err, sizeof dl_err, "%s: not loaded", name); return 0; }
    if (!(o = find_lib(name, &main_obj))) { snprintf(dl_err, sizeof dl_err, "%s: cannot open it", name); return 0; }
    for (first = objs; first; first = first->next) if (first->ino && first->ino == o->ino && first->dev == o->dev) { first->refs++; return first; }     /* by another name */
    first = o;
    for (last = objs; last->next; last = last->next) ;
    append(o);
    if ((bad = load_deps(first))) { snprintf(dl_err, sizeof dl_err, "%s: needs %s, which is not there", name, bad); drop_after(last); return 0; }
    for (need = tls_total, o = first; o; o = o->next) need += o->tlssz + o->tlsalign;
    if (need > tls_cap) { snprintf(dl_err, sizeof dl_err, "%s: no room left for its TLS", name); drop_after(last); return 0; }
    for (o = first; o; o = o->next) tls_place(o);
    if (dl_debug) for (o = first; o; o = o->next) fprintf(stderr, "\t%s => %s (%#lx)\n", strrchr(o->name, '/') ? strrchr(o->name, '/') + 1 : o->name, o->name, (unsigned long)o->base);
    for (o = first; o; o = o->next) relocate(o, 0);
    for (o = first; o; o = o->next) relocate(o, 1);
    for (o = first; o; o = o->next) relocate(o, 2);
    for (o = first; o; o = o->next) relocate(o, 3);
    for (o = first; o; o = o->next) if (o->tlssz) thr_tls_new(o);     /* relocated: it can hold pointers */
    {
        struct obj *list[1024];
        int n = 0;
        for (o = first; o && n < 1024; o = o->next) list[n++] = o;
        while (n--) obj_init(list[n]);
    }
    first->refs++;
    return first;
}

void *dlopen(const char *name, int flags) { void *r; C_LOCK(c_dl_lock); r = dl_open_(name, flags); C_UNLOCK(c_dl_lock); return r; }
#ifdef __FreeBSD__
/* the file is already open: PAM checks its modules' owners first. the name is only for the messages */
void *fdlopen(int fd, int flags)
{
    char n[32];
    void *r;
    if (fd < 0) return dlopen(0, flags);
    C_LOCK(c_dl_lock);
    snprintf(n, sizeof n, "/dev/fd/%d", dl_fd = fd);
    r = dl_open_(n, flags);
    dl_fd = -1;
    if (r) { struct obj *o = r; char *so = 0; Dyn *d; for (d = o->dyn; d && d->d_tag; d++) if (d->d_tag == 14) so = o->str + d->d_val; o->name = strdup(so ? so : ""); }
    C_UNLOCK(c_dl_lock);
    return r;
}
#endif

static uintptr_t obj_fn(struct obj *def, Sym *s)
{
#ifdef __FreeBSD__
    if (ELF_ST_TYPE(s->st_info) == 10) return ifunc(def->base + s->st_value);
#endif
    return def->base + s->st_value;
}
/* the object an address is in: the one with the highest base under it */
static struct obj *obj_at(uintptr_t a)
{
    struct obj *o, *r = 0;
    for (o = objs; o; o = o->next) if (o->base <= a && (!r || o->base > r->base)) r = o;
    return r;
}
/* in o, then in what it needs, breadth first */
static Sym *sym_tree(struct obj *o, const char *name, struct obj **def)
{
    struct obj *q[512], *l;
    uint32_t gh = gnu_hash(name), sh = sysv_hash(name);
    int n = 0, i, k;
    for (q[n++] = o, i = 0; i < n; i++) {
        Dyn *d;
        Sym *s = obj_sym(q[i], name, gh, sh);
        if (s) { *def = q[i]; return s; }
        for (d = q[i]->dyn; d && d->d_tag && !q[i]->self; d++) if (d->d_tag == DT_NEEDED) {
            const char *nm = q[i]->str + d->d_val;
            if (is_libc(nm)) l = &self_obj;
            else for (l = objs; l; l = l->next) { const char *b = strrchr(l->name, '/'); if (!strcmp(b ? b + 1 : l->name, nm)) break; }
            for (k = 0; l && k < n; k++) if (q[k] == l) break;
            if (l && k == n && n < 512) q[n++] = l;
        }
    }
    return 0;
}
void *dlsym(void *h, const char *name)
{
    struct obj *def = 0, *o;
    Sym *s = 0;
    if (h == RTLD_NEXT || h == RTLD_SELF) {
        if (!(o = obj_at((uintptr_t)__builtin_return_address(0)))) o = objs;
        for (o = h == RTLD_NEXT && o ? o->next : o; o && !s; o = o->next) if ((s = obj_sym(o, name, gnu_hash(name), sysv_hash(name)))) def = o;
    } else if (!h || h == RTLD_DEFAULT || h == &main_obj) s = lookup(name, 0, &def);
    else s = sym_tree(h, name, &def);
    if (!s) { snprintf(dl_err, sizeof dl_err, "%s: no such symbol", name); return 0; }
    if (ELF_ST_TYPE(s->st_info) == STT_TLS) { tls_index ti = { def->tlsid, s->st_value }; return __tls_get_addr(&ti); }
#ifdef __FreeBSD__
    if (ELF_ST_TYPE(s->st_info) == 10) return (void *)ifunc(def->base + s->st_value);
#endif
    return (void *)(def->base + s->st_value);
}

int dlclose(void *h) { if (h && h != &main_obj && h != &self_obj) ((struct obj *)h)->refs--; return 0; }   /* nothing is unmapped */

char *dlerror(void)
{
    static char out[256];
    if (!dl_err[0]) return 0;
    memcpy(out, dl_err, sizeof out);
    dl_err[0] = 0;
    return out;
}

typedef struct { const char *dli_fname; void *dli_fbase; const char *dli_sname; void *dli_saddr; } Dl_info;
int dladdr(const void *addr, Dl_info *info)
{
    struct obj *o, *best = 0;
    for (o = objs; o; o = o->next) if (o->base <= (uintptr_t)addr && (!best || o->base > best->base)) best = o;
    if (!best) return 0;
    info->dli_fname = best->name; info->dli_fbase = (void *)best->base; info->dli_sname = 0; info->dli_saddr = 0;
    return 1;
}

struct dl_phdr_info { uintptr_t dlpi_addr; const char *dlpi_name; const Phdr *dlpi_phdr; uint16_t dlpi_phnum; };
int dl_iterate_phdr(int (*cb)(struct dl_phdr_info *, size_t, void *), void *data)
{
    struct obj *o;
    int r = 0;
    for (o = objs; o && !r; o = o->next) {
        struct dl_phdr_info i;
        if (o->self) {
            Ehdr *e = (Ehdr *)o->base;
            i.dlpi_phdr = (Phdr *)(o->base + e->e_phoff); i.dlpi_phnum = e->e_phnum;
        } else { i.dlpi_phdr = o->phdr; i.dlpi_phnum = o->phnum; }
        i.dlpi_addr = o->base; i.dlpi_name = o->main ? "" : o->name;
        r = cb(&i, sizeof i, data);
    }
    return r;
}

unsigned long getauxval(unsigned long k) { return auxv_p ? aux(auxv_p, k) : 0; }

#include "compat.h"
#include "threads.h"
#include "regex.h"
#ifdef __FreeBSD__
#include "fbsd.h"
#include "fbsd2.h"
#include "fbsd3.h"
#include "fbsd4.h"
#endif
