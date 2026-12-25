/* fbsd.h: what freebsd programs want beyond c.h, so libc-chamesle.so can be libc.so.7,
 * libthr.so.3, libm.so.5 and ld-elf.so.1. versioned refs (stat@FBSD_1.5) bind to the plain name. */

int *__error(void) { return __errno_location(); }

/* ---- start ---- */

long __stack_chk_guard[8];
static void stack_guard(const unsigned char *c, size_t n)
{
    if (!c) return;
    if (n > sizeof __stack_chk_guard) n = sizeof __stack_chk_guard;
    memcpy(__stack_chk_guard, c, n);
}

int __libc_start1(int argc, char **argv, char **env, void (*cleanup)(void), int (*main)(int, char **, char **))
{
    char *sl;
    environ = env;
    sl = argv[0] ? strrchr(argv[0], '/') : 0;
    __progname = sl ? sl + 1 : argv[0];
    if (cleanup) atexit(cleanup);
    exit(main(argc, argv, env));
}
int __libc_start1_gcc(int argc, char **argv, char **env, void (*cleanup)(void), int (*main)(int, char **, char **)) { return __libc_start1(argc, argv, env, cleanup, main); }
void _init_tls(void) {}
const char *getprogname(void) { return __progname; }
void setprogname(const char *p) { const char *s = strrchr(p, '/'); __progname = (char *)(s ? s + 1 : p); }

void __assert(const char *fn, const char *file, int line, const char *e)
{
    if (fn) fprintf(stderr, "Assertion failed: (%s), function %s, file %s, line %d.\n", e, fn, file, line);
    else fprintf(stderr, "Assertion failed: (%s), file %s, line %d.\n", e, file, line);
    abort();
}

int elf_aux_info(int k, void *b, int n)
{
    long *a;
    if (!auxv_p || n < 0) return EINVAL;
    for (a = auxv_p; a[0]; a += 2) if (a[0] == k) {
        if (k == AT_EXECPATH) { if (!a[1]) return ENOENT; snprintf(b, n, "%s", (char *)a[1]); return 0; }
        if (n == 4) *(int *)b = a[1];
        else if (n == 8) *(long *)b = a[1];
        else return EINVAL;
        return 0;
    }
    return ENOENT;
}
int _elf_aux_info(int k, void *b, int n) { return elf_aux_info(k, b, n); }

/* ---- stdio ---- */

int __isthreaded = 1;       /* no stdio.h inlines */
FILE *__stdinp = &files_std[0], *__stdoutp = &files_std[1], *__stderrp = &files_std[2];
int __srget(FILE *f) { f->b_r = 0; return fgetc(f); }
int __swbuf(int c, FILE *f) { f->b_w = 0; return fputc(c, f); }
int __sfeof_(FILE *f) { return feof(f); }

/* ---- ctype: C locale _RuneLocale ---- */

typedef struct { int min, max, map; unsigned long *types; } rune_entry;
typedef struct { int n; rune_entry *r; } rune_range;
typedef struct {
    char magic[8], encoding[32];
    int (*sgetrune)(const char *, size_t, char const **);
    int (*sputrune)(int, char *, size_t, char **);
    int invalid;
    unsigned long type[256];
    int lower[256], upper[256];
    rune_range type_ext, lower_ext, upper_ext;
    void *var;
    int varlen;
} rune_locale;
#define RT_A 0x100L
#define RT_C 0x200L
#define RT_D 0x400L
#define RT_G 0x800L
#define RT_L 0x1000L
#define RT_P 0x2000L
#define RT_S 0x4000L
#define RT_U 0x8000L
#define RT_X 0x10000L
#define RT_B 0x20000L
#define RT_R 0x40000L
#define RT_SW1 0x40000000L

rune_locale _DefaultRuneLocale = { "RuneMagi", "NONE", 0, 0, 0xfffd };
const rune_locale *_CurrentRuneLocale = &_DefaultRuneLocale;
__thread const rune_locale *_ThreadRuneLocale;
int __mb_sb_limit = 128;
int __mb_cur_max = 1;
static void rune_fill(void)
{
    int c;
    for (c = 0; c < 256; c++) {
        unsigned long m = 0;
        if (c < 128) {
            if (isupper(c)) m |= RT_U | RT_A; if (islower(c)) m |= RT_L | RT_A; if (isdigit(c)) m |= RT_D;
            if (isxdigit(c)) m |= RT_X; if (isspace(c)) m |= RT_S; if (isprint(c)) m |= RT_R | RT_SW1; if (isgraph(c)) m |= RT_G;
            if (c == ' ' || c == '\t') m |= RT_B; if (iscntrl(c)) m |= RT_C; if (ispunct(c)) m |= RT_P;
        }
        _DefaultRuneLocale.type[c] = m;
        _DefaultRuneLocale.lower[c] = c >= 'A' && c <= 'Z' ? c + 32 : c;
        _DefaultRuneLocale.upper[c] = c >= 'a' && c <= 'z' ? c - 32 : c;
    }
}
unsigned long ___runetype(int c) { return c >= 0 && c < 256 ? _DefaultRuneLocale.type[c] : 0; }
int ___tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int ___toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
size_t ___mb_cur_max(void) { return 1; }
const rune_locale *__getCurrentRuneLocale(void) { return _ThreadRuneLocale ? _ThreadRuneLocale : _CurrentRuneLocale; }
int __maskrune(int c, unsigned long f) { return ___runetype(c) & f; }
int __sbmaskrune(int c, unsigned long f) { return c >= 0 && c < __mb_sb_limit ? _DefaultRuneLocale.type[c] & f : 0; }
int __istype(int c, unsigned long f) { return !!__maskrune(c, f); }
int __sbistype(int c, unsigned long f) { return !!__sbmaskrune(c, f); }
int __isctype(int c, unsigned long f) { return c >= 0 && c < 128 && (_DefaultRuneLocale.type[c] & f); }
int __toupper(int c) { return ___toupper(c); }
int __tolower(int c) { return ___tolower(c); }
int __sbtoupper(int c) { return ___toupper(c); }
int __sbtolower(int c) { return ___tolower(c); }
int __wcwidth(int c) { return c < 32 ? -1 : c < 127 ? 1 : wcwidth(c); }

/* ---- err.h ---- */

static void verr_(int code, int e, const char *fmt, va_list ap)
{
    fprintf(stderr, "%s: ", __progname ? __progname : "");
    if (fmt) { vfprintf(stderr, fmt, ap); if (code != -1) fputs(": ", stderr); }
    if (code != -1) fputs(strerror(code), stderr);
    fputc('\n', stderr);
    (void)e;
}
void vwarn(const char *fmt, va_list ap) { verr_(errno, 0, fmt, ap); }
void vwarnc(int c, const char *fmt, va_list ap) { verr_(c, 0, fmt, ap); }
void vwarnx(const char *fmt, va_list ap) { verr_(-1, 0, fmt, ap); }
void warn(const char *fmt, ...) { va_list ap; int e = errno; va_start(ap, fmt); verr_(e, 0, fmt, ap); va_end(ap); }
void warnc(int c, const char *fmt, ...) { va_list ap; va_start(ap, fmt); verr_(c, 0, fmt, ap); va_end(ap); }
void warnx(const char *fmt, ...) { va_list ap; va_start(ap, fmt); verr_(-1, 0, fmt, ap); va_end(ap); }
__attribute__((noreturn)) void verr(int x, const char *fmt, va_list ap) { verr_(errno, 0, fmt, ap); exit(x); }
__attribute__((noreturn)) void verrc(int x, int c, const char *fmt, va_list ap) { verr_(c, 0, fmt, ap); exit(x); }
__attribute__((noreturn)) void verrx(int x, const char *fmt, va_list ap) { verr_(-1, 0, fmt, ap); exit(x); }
__attribute__((noreturn)) void err(int x, const char *fmt, ...) { va_list ap; int e = errno; va_start(ap, fmt); verr_(e, 0, fmt, ap); va_end(ap); exit(x); }
__attribute__((noreturn)) void errc(int x, int c, const char *fmt, ...) { va_list ap; va_start(ap, fmt); verr_(c, 0, fmt, ap); va_end(ap); exit(x); }
__attribute__((noreturn)) void errx(int x, const char *fmt, ...) { va_list ap; va_start(ap, fmt); verr_(-1, 0, fmt, ap); va_end(ap); exit(x); }
void err_set_exit(void (*f)(int)) { (void)f; }

/* ---- capsicum: always yes ---- */

int cap_enter(void) { return 0; }
int cap_getmode(unsigned *m) { *m = 0; return 0; }
int cap_sandboxed(void) { return 0; }
void *__cap_rights_init(int v, void *r, ...) { (void)v; memset(r, 0, 16); return r; }
void *__cap_rights_set(void *r, ...) { return r; }
void *__cap_rights_clear(void *r, ...) { return r; }
int __cap_rights_is_set(const void *r, ...) { (void)r; return 1; }
int cap_rights_limit(int fd, const void *r) { (void)fd; (void)r; return 0; }
int cap_ioctls_limit(int fd, const unsigned long *c, size_t n) { (void)fd; (void)c; (void)n; return 0; }
int cap_fcntls_limit(int fd, unsigned r) { (void)fd; (void)r; return 0; }

/* ---- bsd odds and ends ---- */

int issetugid(void) { return sys0(253); }
void *reallocf(void *p, size_t n) { void *q = realloc(p, n); if (!q && n) free(p); return q; }
int memset_s(void *p, size_t pl, int c, size_t n) { volatile unsigned char *v = p; if (n > pl) n = pl; while (n--) *v++ = c; return 0; }
long long strtoq(const char *s, char **e, int b) { return strtoll(s, e, b); }
unsigned long long strtouq(const char *s, char **e, int b) { return strtoull(s, e, b); }
long long strtonum(const char *s, long long lo, long long hi, const char **es)
{
    char *e;
    long long v;
    int se = errno;
    if (es) *es = 0;
    if (lo > hi) { errno = EINVAL; if (es) *es = "invalid"; return 0; }
    errno = 0;
    v = strtoll(s, &e, 10);
    if (e == s || *e) { errno = EINVAL; if (es) *es = "invalid"; return 0; }
    if (v < lo || errno == ERANGE) { errno = ERANGE; if (es) *es = "too small"; return 0; }
    if (v > hi) { errno = ERANGE; if (es) *es = "too large"; return 0; }
    errno = se;
    return v;
}
char *fgetln(FILE *f, size_t *len)
{
    static char *b;
    static size_t cap;
    ssize_t n = getline(&b, &cap, f);
    if (n <= 0) return 0;
    *len = n;
    return b;
}
void strmode(mode_t m, char *p)
{
    static const char t[] = "?pc?d?b?-?l?s?w?";
    *p++ = t[(m >> 12) & 15];
    *p++ = m & 0400 ? 'r' : '-'; *p++ = m & 0200 ? 'w' : '-';
    *p++ = m & 04000 ? (m & 0100 ? 's' : 'S') : (m & 0100 ? 'x' : '-');
    *p++ = m & 040 ? 'r' : '-'; *p++ = m & 020 ? 'w' : '-';
    *p++ = m & 02000 ? (m & 010 ? 's' : 'S') : (m & 010 ? 'x' : '-');
    *p++ = m & 04 ? 'r' : '-'; *p++ = m & 02 ? 'w' : '-';
    *p++ = m & 01000 ? (m & 01 ? 't' : 'T') : (m & 01 ? 'x' : '-');
    *p++ = ' '; *p = 0;
}
const char *user_from_uid(uid_t u, int nouser)
{
    static char b[16];
    struct passwd *pw = getpwuid(u);
    if (pw) return pw->pw_name;
    if (nouser) return 0;
    snprintf(b, sizeof b, "%u", u);
    return b;
}
const char *group_from_gid(gid_t g, int nogroup)
{
    static char b[16];
    struct group *gr = getgrgid(g);
    if (gr) return gr->gr_name;
    if (nogroup) return 0;
    snprintf(b, sizeof b, "%u", g);
    return b;
}
int uid_from_user(const char *n, uid_t *u) { struct passwd *pw = getpwnam(n); if (!pw) return -1; *u = pw->pw_uid; return 0; }
int gid_from_group(const char *n, gid_t *g) { struct group *gr = getgrnam(n); if (!gr) return -1; *g = gr->gr_gid; return 0; }
char *getbsize(int *hl, long *bs)
{
    static char h[32];
    const char *e = getenv("BLOCKSIZE");
    long n = 512, mul = 1;
    char *end;
    if (e && *e) {
        n = strtol(e, &end, 10);
        if (end == e) n = 1;
        if (*end == 'k' || *end == 'K') mul = 1024; else if (*end == 'm' || *end == 'M') mul = 1048576; else if (*end == 'g' || *end == 'G') mul = 1073741824;
        if (n < 1) n = 1;
        n *= mul;
        if (n < 512) n = 512;
    }
    if (n % 1073741824 == 0) *hl = snprintf(h, sizeof h, "%ldG-blocks", n / 1073741824);
    else if (n % 1048576 == 0) *hl = snprintf(h, sizeof h, "%ldM-blocks", n / 1048576);
    else if (n % 1024 == 0) *hl = snprintf(h, sizeof h, "%ldK-blocks", n / 1024);
    else *hl = snprintf(h, sizeof h, "%ld-blocks", n);
    *bs = n;
    return h;
}
static const struct { unsigned long f; const char *n; } fflag_names[] = {
    { 0x00010000, "arch" }, { 0x00020000, "schg" }, { 0x00040000, "sappnd" }, { 0x00080000, "sunlnk" }, { 0x00100000, "snapshot" },
    { 0x00000001, "nodump" }, { 0x00000002, "uchg" }, { 0x00000004, "uappnd" }, { 0x00000008, "opaque" }, { 0x00000010, "uunlnk" },
    { 0x00000020, "system" }, { 0x00000040, "sparse" }, { 0x00000080, "offline" }, { 0x00000100, "reparse" }, { 0x00000200, "uarch" },
    { 0x00000400, "readonly" }, { 0x00008000, "hidden" } };
char *fflagstostr(unsigned long f)
{
    char *s = malloc(256);
    size_t i;
    if (!s) return 0;
    *s = 0;
    for (i = 0; i < sizeof fflag_names / sizeof *fflag_names; i++)
        if (f & fflag_names[i].f) { if (*s) strcat(s, ","); strcat(s, fflag_names[i].n); }
    return s;
}
long lpathconf(const char *p, int n) { if (n == 59 || n == 64) return 0; return fail(sys2(513, p, n)); }   /* no ACLs */
int fchflags(int fd, unsigned long f) { return fail(sys2(35, fd, f)); }
int chflags(const char *p, unsigned long f) { return fail(sys2(34, p, f)); }
int lchflags(const char *p, unsigned long f) { return fail(sys2(391, p, f)); }
int chflagsat(int d, const char *p, unsigned long f, int fl) { return fail(sys4(540, d, p, f, fl)); }
int lchmod(const char *p, mode_t m) { return fail(sys4(SYS_fchmodat, -100, p, m, 0x200)); }
int lutimes(const char *p, const struct timeval *t) { return fail(sys2(276, p, t)); }
int futimes(int fd, const struct timeval *t) { return fail(sys2(206, fd, t)); }
int futimesat(int d, const char *p, const struct timeval *t) { return fail(sys3(494, d, p, t)); }
int __xuname(int n, void *b)
{
    struct utsname u;
    const char *const f[] = { u.sysname, u.nodename, u.release, u.version, u.machine };
    int i;
    if (c_uname(&u) < 0) return -1;
    for (i = 0; i < 5; i++) strlcpy((char *)b + i * n, f[i], n);
    return 0;
}
int uname(void *b) { return __xuname(32, b); }
int getfsstat(struct statfs *b, long sz, int mode) { return fail(sys3(557, b, sz, mode)); }
int getmntinfo(struct statfs **out, int mode)
{
    static struct statfs *b;
    static long cap;
    int n = getfsstat(0, 0, 2);
    if (n < 0) return 0;
    if ((n + 1) * (long)sizeof *b > cap) { free(b); cap = (n + 8) * sizeof *b; if (!(b = malloc(cap))) { cap = 0; return 0; } }
    if ((n = getfsstat(b, cap, mode)) < 0) return 0;
    *out = b;
    return n;
}
char *readpassphrase(const char *prompt, char *b, size_t n, int fl)
{
    int fd = open("/dev/tty", O_RDWR), i = 0;
    char c;
    (void)fl;
    if (fd < 0) fd = 0;
    write(fd, prompt, strlen(prompt));
    while (read(fd, &c, 1) == 1 && c != '\n' && c != '\r') if ((size_t)i + 1 < n) b[i++] = c;
    b[i] = 0;
    write(fd, "\n", 1);
    if (fd) close(fd);
    return b;
}
int getgrgid_r(gid_t g, struct group *gr, char *b, size_t s, struct group **r)
{
    struct group *src = getgrgid(g);
    *r = 0;
    if (!src) return 0;
    return getgrnam_r(src->gr_name, gr, b, s, r);
}
int *wmemmove(int *d, const int *s, size_t n) { return memmove(d, s, n * sizeof *d); }
int __isinf(double x) { return __builtin_isinf(x); }
int __isinff(float x) { return __builtin_isinf(x); }
int __isinfl(long double x) { return __builtin_isinf(x); }
int __isnan(double x) { return __builtin_isnan(x); }
int __isnormal(double x) { return __builtin_isnormal(x); }
int __isnormalf(float x) { return __builtin_isnormal(x); }
int __isfinite(double x) { return __builtin_isfinite(x); }
int __fpclassifyd(double x) { return __builtin_fpclassify(0x02, 0x01, 0x04, 0x08, 0x10, x); }
int __flt_rounds(void) { return 1; }
int __signbit(double x) { return __builtin_signbit(x); }
int _umtx_op(void *o, int op, unsigned long v, void *a, void *b) { return fail(sys6(SYS__umtx_op, (long)o, op, v, (long)a, (long)b, 0)); }
int sysctl(const int *name, unsigned n, void *o, size_t *ol, const void *in, size_t il) { return fail(sys6(SYS___sysctl, (long)name, n, (long)o, (long)ol, (long)in, il)); }
int sysctlbyname(const char *nm, void *o, size_t *ol, const void *in, size_t il) { return fail(sys6(SYS___sysctlbyname, (long)nm, strlen(nm), (long)o, (long)ol, (long)in, il)); }
int sysctlnametomib(const char *nm, int *mib, size_t *n)
{
    int q[2] = { 0, 3 };
    *n *= sizeof(int);
    if (sysctl(q, 2, mib, n, nm, strlen(nm)) < 0) return -1;
    *n /= sizeof(int);
    return 0;
}
int eventfd(unsigned v, int f)
{
    struct { unsigned v; int f; } r = { v, f };
    return fail(sys3(577, 1, &r, sizeof r));   /* __specialfd(SPECIALFD_EVENTFD) */
}
int eventfd_read(int fd, uint64_t *v) { return read(fd, v, 8) == 8 ? 0 : -1; }
int eventfd_write(int fd, uint64_t v) { return write(fd, &v, 8) == 8 ? 0 : -1; }
ssize_t extattr_get_fd(int fd, int ns, const char *n, void *d, size_t s) { return fail(sys5(372, fd, ns, n, d, s)); }
ssize_t extattr_set_fd(int fd, int ns, const char *n, const void *d, size_t s) { return fail(sys5(371, fd, ns, n, d, s)); }
ssize_t extattr_get_file(const char *p, int ns, const char *n, void *d, size_t s) { return fail(sys5(357, p, ns, n, d, s)); }
ssize_t extattr_set_file(const char *p, int ns, const char *n, const void *d, size_t s) { return fail(sys5(356, p, ns, n, d, s)); }
ssize_t extattr_get_link(const char *p, int ns, const char *n, void *d, size_t s) { return fail(sys5(413, p, ns, n, d, s)); }
ssize_t extattr_set_link(const char *p, int ns, const char *n, const void *d, size_t s) { return fail(sys5(412, p, ns, n, d, s)); }
ssize_t extattr_list_fd(int fd, int ns, void *d, size_t s) { return fail(sys4(437, fd, ns, d, s)); }
ssize_t extattr_list_file(const char *p, int ns, void *d, size_t s) { return fail(sys4(438, p, ns, d, s)); }
ssize_t extattr_list_link(const char *p, int ns, void *d, size_t s) { return fail(sys4(439, p, ns, d, s)); }

/* no ACLs, no MAC */
void *acl_get_link_np(const char *p, int t) { (void)p; (void)t; errno = EOPNOTSUPP; return 0; }
void *acl_get_file(const char *p, int t) { (void)p; (void)t; errno = EOPNOTSUPP; return 0; }
void *acl_get_fd_np(int fd, int t) { (void)fd; (void)t; errno = EOPNOTSUPP; return 0; }
int acl_free(void *a) { (void)a; return 0; }
int acl_is_trivial_np(const void *a, int *t) { (void)a; *t = 1; return 0; }
void *acl_init(int n) { (void)n; errno = EOPNOTSUPP; return 0; }
int mac_prepare_file_label(void **l) { (void)l; errno = ENOSYS; return -1; }
int mac_get_file(const char *p, void *l) { (void)p; (void)l; errno = ENOSYS; return -1; }
int mac_get_link(const char *p, void *l) { (void)p; (void)l; errno = ENOSYS; return -1; }
int mac_to_text(void *l, char **t) { (void)l; (void)t; errno = ENOSYS; return -1; }
int mac_free(void *l) { (void)l; return 0; }
int mac_is_present(const char *p) { (void)p; return 0; }

/* iconv under libiconv-in-base's names */
void *__bsd_iconv_open(const char *t, const char *f) { return iconv_open(t, f); }
size_t __bsd_iconv(void *cd, char **in, size_t *inl, char **out, size_t *outl) { return iconv(cd, in, inl, out, outl); }
int __bsd_iconv_close(void *cd) { return iconv_close(cd); }

/* ---- fts: no chdir, fts_accpath is the full path ---- */

typedef struct ftsent_ {
    struct ftsent_ *cycle, *parent, *link;
    long long number;
    void *pointer;
    char *accpath, *path;
    int err, symfd;
    size_t pathlen, namelen;
    ino_t ino;
    dev_t dev;
    nlink_t nlink;
    long level;
    int info;
    unsigned flags;
    int instr;
    struct stat *statp;
    char *name;
    void *fts;
    struct stat st;
    struct ftsent_ *kids;
    int done;
} ftsent_;
typedef struct {
    ftsent_ *cur, *child, **array;
    dev_t dev;
    char *path;
    int rfd;
    size_t pathlen, nitems;
    int (*compar)(const ftsent_ *const *, const ftsent_ *const *);
    int options;
    void *clientptr;
    ftsent_ *roots, root_parent;
} fts_;

static ftsent_ *fts_ent(fts_ *t, ftsent_ *par, const char *path, const char *name, long level)
{
    size_t pl = strlen(path), nl = strlen(name);
    ftsent_ *p = calloc(1, sizeof *p + pl + 1 + nl + 1);
    if (!p) return 0;
    p->path = p->accpath = (char *)(p + 1);
    memcpy(p->path, path, pl + 1);
    p->name = p->path + pl + 1;
    memcpy(p->name, name, nl + 1);
    p->pathlen = pl; p->namelen = nl;
    p->parent = par; p->level = level; p->fts = t; p->statp = &p->st; p->instr = 3; p->symfd = -1;
    return p;
}
static void fts_info_(fts_ *t, ftsent_ *p, int follow)
{
    int r;
    if (t->options & 0x8 && p->level > 0) { p->info = 11; return; }
    r = follow ? stat(p->accpath, &p->st) : lstat(p->accpath, &p->st);
    if (r < 0 && follow && lstat(p->accpath, &p->st) == 0) { p->info = 13; errno = 0; goto ids; }
    if (r < 0) { p->info = 10; p->err = errno; memset(&p->st, 0, sizeof p->st); return; }
    if (S_ISDIR(p->st.st_mode)) p->info = p->level > 0 && (!strcmp(p->name, ".") || !strcmp(p->name, "..")) ? 5 : 1;
    else if (S_ISLNK(p->st.st_mode)) p->info = 12;
    else if (S_ISREG(p->st.st_mode)) p->info = 8;
    else p->info = 3;
ids:
    p->ino = p->st.st_ino; p->dev = p->st.st_dev; p->nlink = p->st.st_nlink;
}
static ftsent_ *fts_sort_(fts_ *t, ftsent_ *head)
{
    size_t n = 0, i;
    ftsent_ *p, **a;
    if (!t->compar || !head) return head;
    for (p = head; p; p = p->link) n++;
    if (!(a = malloc(n * sizeof *a))) return head;
    for (i = 0, p = head; p; p = p->link) a[i++] = p;
    qsort(a, n, sizeof *a, (int (*)(const void *, const void *))t->compar);
    for (i = 0; i + 1 < n; i++) a[i]->link = a[i + 1];
    a[n - 1]->link = 0;
    head = a[0];
    free(a);
    return head;
}
static void fts_free_(ftsent_ *p) { while (p) { ftsent_ *n = p->link; fts_free_(p->kids); free(p); p = n; } }
static ftsent_ *fts_build_(fts_ *t, ftsent_ *dir)
{
    DIR *d;
    struct dirent *e;
    ftsent_ *head = 0, **tail = &head;
    char buf[4096];
    if (!(d = opendir(dir->accpath))) { dir->info = 4; dir->err = errno; return 0; }
    while ((e = readdir(d))) {
        ftsent_ *p;
        if (!(t->options & 0x20) && (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))) continue;
        snprintf(buf, sizeof buf, "%s%s%s", dir->path, dir->pathlen && dir->path[dir->pathlen - 1] == '/' ? "" : "/", e->d_name);
        if (!(p = fts_ent(t, dir, buf, e->d_name, dir->level + 1))) break;
        fts_info_(t, p, t->options & 0x2);
        *tail = p; tail = &p->link;
    }
    closedir(d);
    return fts_sort_(t, head);
}
fts_ *fts_open(char *const *argv, int opts, int (*compar)(const ftsent_ *const *, const ftsent_ *const *))
{
    fts_ *t = calloc(1, sizeof *t);
    ftsent_ **tail;
    int i;
    if (!t) return 0;
    t->options = opts; t->compar = compar;
    t->root_parent.level = -1; t->root_parent.path = t->root_parent.accpath = t->root_parent.name = "";
    tail = &t->roots;
    for (i = 0; argv[i]; i++) {
        ftsent_ *p = fts_ent(t, &t->root_parent, argv[i], argv[i], 0);
        if (!p) break;
        fts_info_(t, p, opts & 0x403 ? 1 : 0);
        if (opts & 0x400 && p->info != 1 && p->info != 13) fts_info_(t, p, 0);
        *tail = p; tail = &p->link;
    }
    t->roots = fts_sort_(t, t->roots);
    t->root_parent.kids = t->roots;
    return t;
}
fts_ *fts_open_b(char *const *argv, int opts, void *b) { (void)b; return fts_open(argv, opts, 0); }
ftsent_ *fts_children(fts_ *t, int opts)
{
    ftsent_ *p = t->cur;
    (void)opts;
    errno = 0;
    if (!p) return t->roots;
    if (p->info != 1) return 0;
    if (!p->kids && !p->done) { p->kids = fts_build_(t, p); p->done = 1; }
    return p->kids;
}
static int fts_down_(fts_ *t, ftsent_ *p)
{
    if (p->info != 1 || p->instr == 4) return 0;
    if (t->options & 0x40 && p->level > 0 && p->dev != t->roots->dev) return 0;
    return 1;
}
static ftsent_ *fts_next_(fts_ *t)
{
    ftsent_ *p = t->cur;
    if (!p) { if (!(p = t->roots)) return 0; t->cur = p; goto pre; }
    if (p->instr == 2 && (p->info == 12 || p->info == 13)) { p->instr = 3; fts_info_(t, p, 1); goto pre; }
    if (p->info != 6 && fts_down_(t, p)) {
        if (!p->kids && !p->done) { p->kids = fts_build_(t, p); p->done = 1; }
        if (p->info == 4) return p;
        if (p->kids) { t->cur = p = p->kids; goto pre; }
        p->info = 6;
        return p;
    }
    for (;;) {
        if (p->link) { t->cur = p = p->link; goto pre; }
        p = p->parent;
        if (!p || p->level < 0) { t->cur = p ? p : t->cur; return 0; }
        t->cur = p;
        fts_free_(p->kids);
        p->kids = 0;
        p->info = 6;
        return p;
    }
pre:
    p->instr = 3;
    return p;
}
/* no more is not an error, whatever a call on the way left in errno */
ftsent_ *fts_read(fts_ *t) { ftsent_ *p = fts_next_(t); if (!p) errno = 0; return p; }
int fts_set(fts_ *t, ftsent_ *p, int instr) { (void)t; if (instr < 0 || instr > 4) { errno = EINVAL; return -1; } p->instr = instr; return 0; }
void fts_set_clientptr(fts_ *t, void *c) { t->clientptr = c; }
void *fts_get_clientptr(fts_ *t) { return t->clientptr; }
fts_ *fts_get_stream(ftsent_ *p) { return p->fts; }
int fts_close(fts_ *t) { fts_free_(t->roots); free(t); return 0; }

/* ---- for libutil, libkvm ---- */

int cpuset(int *id) { return fail(sys1(484, id)); }
int cpuset_getaffinity(int l, int w, long long id, size_t n, void *m) { return fail(sys5(487, l, w, id, n, m)); }
int cpuset_setaffinity(int l, int w, long long id, size_t n, const void *m) { return fail(sys5(488, l, w, id, n, m)); }
int cpuset_getdomain(int l, int w, long long id, size_t n, void *m, int *p) { return fail(sys6(561, l, w, id, n, (long)m, (long)p)); }
int cpuset_setdomain(int l, int w, long long id, size_t n, const void *m, int p) { return fail(sys6(562, l, w, id, n, (long)m, p)); }
int kldload(const char *f) { return fail(sys1(304, f)); }
int kldunload(int id) { return fail(sys1(305, id)); }
int kldfind(const char *f) { return fail(sys1(306, f)); }
int kldnext(int id) { return fail(sys1(307, id)); }
int kldstat(int id, void *s) { return fail(sys2(308, id, s)); }
int kldfirstmod(int id) { return fail(sys1(309, id)); }
int kldsym(int id, int cmd, void *d) { return fail(sys3(337, id, cmd, d)); }
int modnext(int id) { return fail(sys1(300, id)); }
int modfnext(int id) { return fail(sys1(302, id)); }
int modstat(int id, void *s) { return fail(sys2(301, id, s)); }
int modfind(const char *n) { return fail(sys1(303, n)); }
int setlogin(const char *n) { return fail(sys1(50, n)); }
int setloginclass(const char *n) { return fail(sys1(524, n)); }
int rtprio(int f, pid_t p, void *r) { return fail(sys3(166, f, p, r)); }
int nmount(void *iov, unsigned n, int fl) { return fail(sys3(378, iov, n, fl)); }
int funlinkat(int d, const char *p, int fd, int fl) { return fail(sys4(568, d, p, fd, fl)); }
int quotactl(const char *p, int c, int id, void *a) { return fail(sys4(148, p, c, id, a)); }
int tcsetsid(int fd, pid_t p) { if (p != getsid(0)) { errno = EINVAL; return -1; } return ioctl(fd, 0x20007461, 0); }   /* TIOCSCTTY */
int mac_from_text(void **l, const char *t) { (void)l; (void)t; errno = ENOSYS; return -1; }
int mac_set_proc(const void *l) { (void)l; errno = ENOSYS; return -1; }
void *getttynam(const char *n) { (void)n; return 0; }
void *getttyent(void) { return 0; }
int setttyent(void) { return 0; }
int endttyent(void) { return 1; }
char *__inet_ntoa(struct in_addr a) { return inet_ntoa(a); }
const char *__inet_ntop(int af, const void *s, char *d, socklen_t n) { return inet_ntop(af, s, d, n); }
int __inet_pton(int af, const char *s, void *d) { return inet_pton(af, s, d); }

/* ---- capability files, login.conf and gettytab: name|name:cap:cap=str:cap#num:tc=other: ---- */

static char *cget_set;
int cgetset(const char *e) { free(cget_set); cget_set = e ? strdup(e) : 0; return 0; }
int cgetclose(void) { return 0; }
int cgetmatch(const char *b, const char *n)
{
    size_t l = strlen(n);
    if (!l) return -1;
    for (;;) {
        if (!strncmp(b, n, l) && (b[l] == '|' || b[l] == ':' || !b[l])) return 0;
        b += strcspn(b, "|:");
        if (*b++ != '|') return -1;
    }
}
/* the entry of n in the text files of db, its lines joined, or 0 */
static char *cget_find(char **db, const char *n)
{
    int i;
    if (cget_set && !cgetmatch(cget_set, n)) return strdup(cget_set);
    for (i = 0; db[i]; i++) {
        FILE *f = fopen(db[i], "r");
        char *l = 0, *e = 0;
        size_t cap = 0, el = 0;
        ssize_t k;
        while (f && (k = getline(&l, &cap, f)) > 0) {
            char *q = l;
            int more;
            if (l[k - 1] == '\n') l[--k] = 0;
            if (!el && (*l == '#' || !l[strspn(l, " \t")])) continue;
            if ((more = k && l[k - 1] == '\\')) l[--k] = 0;
            if (el) q += strspn(q, " \t");
            k = strlen(q);
            e = realloc(e, el + k + 1);
            memcpy(e + el, q, k + 1); el += k;
            if (more) continue;
            if (!cgetmatch(e, n)) { free(l); fclose(f); return e; }
            el = 0;
        }
        free(l); free(e);
        if (f) fclose(f);
    }
    return 0;
}
static int cget_ent(char **out, char **db, const char *n, int depth)
{
    char *e, *t;
    int bad = 0;
    if (depth > 32) return -3;
    if (!(e = cget_find(db, n))) return -1;
    while ((t = strstr(e, ":tc="))) {       /* its text goes where the tc was */
        size_t nl = strcspn(t + 4, ":"), at = t - e, xl;
        char *nm = strndup(t + 4, nl), *x = 0, *xb, *r;
        int k = cget_ent(&x, db, nm, depth + 1);
        free(nm);
        if (k < -1) { free(e); return k; }
        if (k) bad = 1;
        xb = x ? strchr(x, ':') : 0;
        if (!xb) xb = ":";
        xl = strlen(xb);
        r = malloc(at + xl + strlen(t + 4 + nl) + 1);
        memcpy(r, e, at); memcpy(r + at, xb, xl);
        strcpy(r + at + xl, t + 4 + nl);
        free(x); free(e); e = r;
    }
    *out = e;
    return bad;
}
int cgetent(char **b, char **db, const char *n) { return cget_ent(b, db, n, 0); }
char *cgetcap(char *b, const char *c, int t)
{
    size_t l = strlen(c);
    for (;;) {
        b += strcspn(b, ":");
        if (!*b) return 0;
        b++;
        if (strncmp(b, c, l)) continue;
        if (b[l] == '@') return 0;
        if (t == ':' ? b[l] == ':' || !b[l] : b[l] == t) return b + l + (t != ':');
    }
}
int cgetnum(char *b, const char *c, long *n)
{
    char *p = cgetcap(b, c, '#');
    if (!p || !isdigit((unsigned char)*p)) return -1;
    *n = strtol(p, 0, 0);
    return 0;
}
static int cget_str(char *b, const char *c, char **s, int raw)
{
    char *p = cgetcap(b, c, '='), *r, *w;
    if (!p) return -1;
    if (!(w = r = malloc(strcspn(p, ":") + 1))) return -2;
    for (; *p && *p != ':'; p++) {
        if (raw) *w++ = *p;
        else if (*p == '^' && p[1]) { p++; *w++ = *p == '?' ? 0177 : *p & 037; }
        else if (*p == '\\' && p[1]) {
            static const char from[] = "bBtTnNfFrReEcC", to[] = "\b\b\t\t\n\n\f\f\r\r\033\033::";
            const char *q;
            p++;
            if (*p >= '0' && *p <= '7') { int v = 0, k; for (k = 0; k < 3 && *p >= '0' && *p <= '7'; k++) v = v * 8 + *p++ - '0'; p--; *w++ = v; }
            else *w++ = (q = strchr(from, *p)) ? to[q - from] : *p;
        } else *w++ = *p;
    }
    *w = 0; *s = r;
    return w - r;
}
int cgetstr(char *b, const char *c, char **s) { return cget_str(b, c, s, 0); }
int cgetustr(char *b, const char *c, char **s) { return cget_str(b, c, s, 1); }

/* ---- the interfaces, from the routing table's sysctl ---- */

struct ifaddrs_ { struct ifaddrs_ *next; char *name; unsigned flags; void *addr, *mask, *dst, *data; };
void freeifaddrs(struct ifaddrs_ *a) { while (a) { struct ifaddrs_ *n = a->next; free(a); a = n; } }
int getifaddrs(struct ifaddrs_ **out)
{
    int mib[6] = { 4, 17, 0, 0, 5, 0 };     /* CTL_NET, PF_ROUTE, NET_RT_IFLISTL */
    size_t n = 0;
    char *b = 0, *p, name[32] = "";
    unsigned fl = 0;
    struct ifaddrs_ **tail = out;
    *out = 0;
    for (;;) {
        if (sysctl(mib, 6, 0, &n, 0, 0) < 0) return -1;
        n += 4096;
        if (!(b = malloc(n))) return -1;
        if (!sysctl(mib, 6, b, &n, 0, 0)) break;
        free(b);
        if (errno != ENOMEM) return -1;
    }
    for (p = b; p < b + n; p += *(unsigned short *)p) {
        int type = (unsigned char)p[3], addrs = *(int *)(p + 4), i;
        unsigned short hl = *(unsigned short *)(p + 16), doff = *(unsigned short *)(p + 18);
        char *sa = p + hl, *at[8] = { 0 }, *w;
        struct ifaddrs_ *a;
        size_t need;
        if (type != 0xe && type != 0xc) continue;       /* RTM_IFINFO, RTM_NEWADDR */
        for (i = 0; i < 8; i++) if (addrs & 1 << i) { unsigned l = (unsigned char)*sa; at[i] = sa; sa += l ? (l + 7) & ~7u : 8; }
        if (type == 0xe) {
            if (!at[4]) continue;       /* a sockaddr_dl: the name's length at 5, the name at 8 */
            fl = *(unsigned *)(p + 8);
            i = (unsigned char)at[4][5];
            if (i > 31) i = 31;
            memcpy(name, at[4] + 8, i); name[i] = 0;
            at[5] = at[4]; at[2] = at[7] = 0;
        } else if (!at[5]) continue;
        need = sizeof *a + 32 + 152 + 256 * 3;
        if (!(a = calloc(1, need))) { free(b); freeifaddrs(*out); *out = 0; return -1; }
        w = (char *)(a + 1);
        a->name = strcpy(w, name); w += 32;
        a->flags = fl;
        memcpy(a->data = w, p + doff, 152);
        w += 152;
        memcpy(a->addr = w, at[5], (unsigned char)*at[5]); w += 256;
        if (at[2]) { memcpy(a->mask = w, at[2], (unsigned char)*at[2]); w[1] = at[5][1]; if (!*w) *w = *at[5]; w += 256; }
        if (at[7]) memcpy(a->dst = w, at[7], (unsigned char)*at[7]);
        *tail = a; tail = &a->next;
    }
    free(b);
    return 0;
}
struct ifname_ { unsigned i; char *n; };
struct ifname_ *if_nameindex(void)
{
    struct ifaddrs_ *l, *a;
    struct ifname_ *r;
    int n = 0;
    if (getifaddrs(&l) < 0) return 0;
    for (a = l; a; a = a->next) n += ((unsigned char *)a->addr)[1] == 18;
    if ((r = calloc(n + 1, sizeof *r)))
        for (n = 0, a = l; a; a = a->next) if (((unsigned char *)a->addr)[1] == 18) { r[n].i = *(unsigned short *)((char *)a->addr + 2); r[n++].n = strdup(a->name); }
    freeifaddrs(l);
    return r;
}
void if_freenameindex(struct ifname_ *r) { struct ifname_ *p; for (p = r; p && p->n; p++) free(p->n); free(r); }

/* ---- who is logged in: /var/run/utx.active, 197-byte records, big-endian ---- */

struct utmpx_ { short type; struct timeval tv; char id[8]; int pid; char user[32], line[16], host[128], spare[64]; };
static int utx_fd = -1;
static void utx_pack(const struct utmpx_ *u, unsigned char *r)
{
    unsigned long long t = u->tv.tv_sec * 1000000ULL + u->tv.tv_usec;
    int i;
    memset(r, 0, 197);
    r[0] = u->type;
    for (i = 0; i < 8; i++) r[1 + i] = t >> (56 - 8 * i);
    memcpy(r + 9, u->id, 8);
    for (i = 0; i < 4; i++) r[17 + i] = (unsigned)u->pid >> (24 - 8 * i);
    memcpy(r + 21, u->user, 32); memcpy(r + 53, u->line, 16); memcpy(r + 69, u->host, 128);
}
void endutxent(void) { if (utx_fd >= 0) close(utx_fd); utx_fd = -1; }
void setutxent(void) { endutxent(); }
struct utmpx_ *getutxent(void)
{
    static struct utmpx_ u;
    unsigned char r[197];
    unsigned long long t = 0;
    int i;
    if (utx_fd < 0 && (utx_fd = open("/var/run/utx.active", O_RDONLY | O_CLOEXEC)) < 0) return 0;
    if (read(utx_fd, r, 197) != 197) return 0;
    memset(&u, 0, sizeof u);
    u.type = r[0];
    for (i = 0; i < 8; i++) t = t << 8 | r[1 + i];
    u.tv.tv_sec = t / 1000000; u.tv.tv_usec = t % 1000000;
    memcpy(u.id, r + 9, 8);
    u.pid = (int)((unsigned)r[17] << 24 | r[18] << 16 | r[19] << 8 | r[20]);
    memcpy(u.user, r + 21, 32); memcpy(u.line, r + 53, 16); memcpy(u.host, r + 69, 128);
    return &u;
}
struct utmpx_ *getutxline(const struct utmpx_ *l) { struct utmpx_ *u; while ((u = getutxent())) if ((u->type == 4 || u->type == 6) && !strncmp(u->line, l->line, 16)) return u; return 0; }
struct utmpx_ *getutxid(const struct utmpx_ *l) { struct utmpx_ *u; while ((u = getutxent())) if (l->type < 4 ? u->type == l->type : u->type >= 4 && !memcmp(u->id, l->id, 8)) return u; return 0; }
struct utmpx_ *getutxuser(const char *n) { struct utmpx_ *u; while ((u = getutxent())) if (u->type == 4 && !strncmp(u->user, n, 32)) return u; return 0; }
int setutxdb(int t, const char *f) { (void)t; (void)f; errno = EOPNOTSUPP; return -1; }
/* over the record with the same id, or one that is free, or at the end; a dead one keeps only its id and time */
struct utmpx_ *pututxline(const struct utmpx_ *in)
{
    static struct utmpx_ u;
    unsigned char r[197], o[197];
    long at, free_ = -1;
    int fd = open("/var/run/utx.active", O_RDWR | O_CREAT | O_CLOEXEC, 0644), hit = 0;
    if (fd < 0) return 0;
    u = *in;
    if (!u.tv.tv_sec) gettimeofday(&u.tv, 0);
    if (u.type == 7) memset(u.user, 0, 32), memset(u.line, 0, 16), memset(u.host, 0, 128);
    utx_pack(&u, r);
    flock(fd, 2);
    for (at = 0; pread(fd, o, 197, at) == 197; at += 197) {
        if (u.type < 4 ? o[0] == r[0] : o[0] >= 4 && !memcmp(o + 9, r + 9, 8)) { hit = 1; break; }
        if (free_ < 0 && (!o[0] || o[0] == 7)) free_ = at;
    }
    if (u.type == 7 && !hit) { close(fd); errno = ESRCH; return 0; }
    if (!hit && free_ >= 0) at = free_;
    pwrite(fd, r, 197, at);
    close(fd);
    return &u;
}
int acl_get_brand_np(void *a, int *b) { (void)a; *b = 0; return 0; }
int acl_get_entry(void *a, int id, void **e) { (void)a; (void)id; (void)e; return 0; }
#define ACL_NONE_(n) int n() { errno = EOPNOTSUPP; return -1; }
ACL_NONE_(acl_get_tag_type) ACL_NONE_(acl_get_entry_type_np) ACL_NONE_(acl_get_flagset_np) ACL_NONE_(acl_get_flag_np)
ACL_NONE_(acl_get_permset) ACL_NONE_(acl_get_perm_np) ACL_NONE_(acl_set_fd_np) ACL_NONE_(acl_create_entry) ACL_NONE_(acl_set_tag_type)
ACL_NONE_(acl_set_qualifier) ACL_NONE_(acl_set_entry_type_np) ACL_NONE_(acl_clear_perms) ACL_NONE_(acl_add_perm) ACL_NONE_(acl_clear_flags_np)
ACL_NONE_(acl_add_flag_np) ACL_NONE_(acl_set_link_np) ACL_NONE_(acl_set_file) ACL_NONE_(acl_delete_def_file)
void *acl_get_qualifier(void *e) { (void)e; errno = EOPNOTSUPP; return 0; }
void *funopen(const void *c, void *r, void *w, void *s, void *cl) { (void)c; (void)r; (void)w; (void)s; (void)cl; errno = ENOSYS; return 0; }
__asm__(".text\n.global _longjmp\n_longjmp:\n jmp longjmp\n");
struct mmsghdr_ { struct msghdr h; ssize_t len; };
ssize_t sendmmsg(int fd, struct mmsghdr_ *v, size_t n, int f)
{
    size_t i;
    for (i = 0; i < n; i++) { ssize_t r = sendmsg(fd, &v[i].h, f); if (r < 0) return i ? (ssize_t)i : -1; v[i].len = r; }
    return i;
}
ssize_t recvmmsg(int fd, struct mmsghdr_ *v, size_t n, int f, const struct timespec *t)
{
    size_t i;
    (void)t;
    for (i = 0; i < n; i++) { ssize_t r = recvmsg(fd, &v[i].h, i ? f | MSG_DONTWAIT : f); if (r < 0) return i ? (ssize_t)i : -1; v[i].len = r; }
    return i;
}

/* ---- sysconf, pathconf ---- */

static long sysctl_long_(int a, int b)
{
    int mib[2] = { a, b };
    long v = 0;
    size_t n = sizeof v;
    if (sys6(SYS___sysctl, (long)mib, 2, (long)&v, (long)&n, 0, 0) < 0) return -1;
    return n == 4 ? (long)*(int *)&v : v;
}
long sysconf(int name)
{
    struct rlimit r;
    switch (name) {
    case 1: return sysctl_long_(1, 8);                     /* kern.argmax */
    case 2: return getrlimit(7, &r) || (long)r.rlim_cur == 0x7fffffffffffffff ? -1 : (long)r.rlim_cur;   /* RLIMIT_NPROC */
    case 3: return 128;
    case 4: return sysctl_long_(1, 18);                    /* kern.ngroups */
    case 5: return getrlimit(8, &r) || (long)r.rlim_cur == 0x7fffffffffffffff ? -1 : (long)r.rlim_cur;   /* RLIMIT_NOFILE */
    case 6: case 7: return 1;
    case 8: case 17: return 200809;
    case 9: case 11: return 99;
    case 10: return 2048;
    case 12: return 1000;
    case 13: return 10;
    case 14: return 32;
    case 15: return 2048;
    case 16: return 255;
    case 26: return 20;
    case 27: return 255;
    case 47: return 4096;
    case 56: return 1024;
    case 57: case 58: return get_nprocs();
    case 70: case 71: return 1024;
    case 72: return 255;
    case 73: return 33;
    case 74: case 76: case 77: case 78: case 79: case 80: case 66: case 67: case 69: case 91: case 96: return 200809;
    case 86: return 128;
    case 85: return 4;
    case 93: return 16384;
    case 101: return 255;
    case 107: return 32;
    case 120: return 32;
    case 121: { long m = sysctl_long_(6, 5); return m < 0 ? -1 : m / 4096; }   /* hw.physmem */
    case 122: return 32;
    case 124: return 128;
    }
    errno = EINVAL;
    return -1;
}
long pathconf(const char *p, int name) { if (name == 59 || name == 64) return 0; return fail(sys2(191, p, name)); }
long fpathconf(int fd, int name) { if (name == 59 || name == 64) return 0; return fail(sys2(192, fd, name)); }

/* ---- for libc++: _l forms, wide stdio ---- */

const rune_locale *__runes_for_locale(void *l, int *lim) { (void)l; if (lim) *lim = __mb_sb_limit; return &_DefaultRuneLocale; }
size_t ___mb_cur_max_l(void *l) { (void)l; return 1; }
unsigned long ___runetype_l(int c, void *l) { (void)l; return ___runetype(c); }
int ___tolower_l(int c, void *l) { (void)l; return ___tolower(c); }
int ___toupper_l(int c, void *l) { (void)l; return ___toupper(c); }
int iswctype_l(int c, unsigned long t, void *l) { (void)l; return iswctype(c, t); }
struct lconv *localeconv_l(void *l) { (void)l; return localeconv(); }
int btowc_l(int c, void *l) { (void)l; return btowc(c); }
int wctob_l(int c, void *l) { (void)l; return wctob(c); }
size_t mbrlen_l(const char *s, size_t n, void *st, void *l) { (void)l; return mbrlen(s, n, st); }
size_t mbrtowc_l(int *w, const char *s, size_t n, void *st, void *l) { (void)l; return mbrtowc((void *)w, s, n, st); }
int mbtowc_l(int *w, const char *s, size_t n, void *l) { (void)l; return mbtowc((void *)w, s, n); }
size_t wcrtomb_l(char *s, int w, void *st, void *l) { (void)l; return wcrtomb(s, w, st); }
size_t mbsrtowcs_l(int *d, const char **s, size_t n, void *st, void *l) { (void)l; return mbsrtowcs(d, s, n, st); }
size_t mbsnrtowcs(int *d, const char **src, size_t nms, size_t n, void *st)
{
    const char *s = *src, *e = s + nms;
    size_t k = 0;
    (void)st;
    while (s < e && (!d || k < n)) {
        int w;
        size_t r = mbrtowc((void *)&w, s, e - s, 0);
        if (r == (size_t)-1) { *src = s; errno = EILSEQ; return r; }
        if (r == (size_t)-2) break;
        if (d) d[k] = w;
        if (!w) { if (d) *src = 0; return k; }
        s += r; k++;
    }
    if (d) *src = s;
    return k;
}
size_t mbsnrtowcs_l(int *d, const char **s, size_t nms, size_t n, void *st, void *l) { (void)l; return mbsnrtowcs(d, s, nms, n, st); }
size_t wcsnrtombs(char *d, const int **src, size_t nwc, size_t n, void *st)
{
    const int *s = *src;
    size_t k = 0;
    char b[8];
    (void)st;
    for (; nwc; nwc--, s++) {
        size_t l = wcrtomb(b, *s, 0);
        if (l == (size_t)-1) { if (d) *src = s; errno = EILSEQ; return l; }
        if (d && k + l > n) break;
        if (d) memcpy(d + k, b, l);
        if (!*s) { if (d) *src = 0; return k; }
        k += l;
    }
    if (d) *src = s;
    return k;
}
size_t wcsnrtombs_l(char *d, const int **s, size_t nwc, size_t n, void *st, void *l) { (void)l; return wcsnrtombs(d, s, nwc, n, st); }
int wcscoll_l(const int *a, const int *b, void *l) { (void)l; return wcscoll(a, b); }
size_t wcsxfrm_l(int *d, const int *s, size_t n, void *l) { (void)l; return wcsxfrm(d, s, n); }
size_t strxfrm_l(char *d, const char *s, size_t n, void *l) { (void)l; return strxfrm(d, s, n); }
size_t strftime_l(char *s, size_t n, const char *f, const struct tm *t, void *l) { (void)l; return strftime(s, n, f, t); }
float strtof_l(const char *s, char **e, void *l) { (void)l; return strtof(s, e); }
long double strtold_l(const char *s, char **e, void *l) { (void)l; return strtold(s, e); }
long long strtoll_l(const char *s, char **e, int b, void *l) { (void)l; return strtoll(s, e, b); }
unsigned long long strtoull_l(const char *s, char **e, int b, void *l) { (void)l; return strtoull(s, e, b); }
int snprintf_l(char *s, size_t n, void *l, const char *f, ...) { va_list ap; int r; (void)l; va_start(ap, f); r = vsnprintf(s, n, f, ap); va_end(ap); return r; }
int asprintf_l(char **s, void *l, const char *f, ...) { va_list ap; int r; (void)l; va_start(ap, f); r = vasprintf(s, f, ap); va_end(ap); return r; }
int sscanf_l(const char *s, void *l, const char *f, ...) { va_list ap; int r; (void)l; va_start(ap, f); r = vsscanf(s, f, ap); va_end(ap); return r; }
static int wnarrow_(const int *s, char *b, size_t n) { size_t i; for (i = 0; i + 1 < n && s[i] && s[i] < 128; i++) b[i] = s[i]; b[i] = 0; return i; }
#define WSTRTO_(name, type, call) type name(const int *s, int **e, int base) { char b[128], *ne; type v; wnarrow_(s, b, sizeof b); v = call; if (e) *e = (int *)s + (ne - b); return v; }
WSTRTO_(wcstol, long, strtol(b, &ne, base))
WSTRTO_(wcstoul, unsigned long, strtoul(b, &ne, base))
WSTRTO_(wcstoll, long long, strtoll(b, &ne, base))
WSTRTO_(wcstoull, unsigned long long, strtoull(b, &ne, base))
double wcstod(const int *s, int **e) { char b[128], *ne; double v; wnarrow_(s, b, sizeof b); v = strtod(b, &ne); if (e) *e = (int *)s + (ne - b); return v; }
float wcstof(const int *s, int **e) { return wcstod(s, e); }
long double wcstold(const int *s, int **e) { return wcstod(s, e); }
int vswprintf(int *s, size_t n, const int *f, va_list ap)
{
    char nf[512], *out;
    size_t i;
    int r, k = 0;
    const char *p;
    for (i = 0; f[i] && i < sizeof nf - 1; i++) nf[i] = f[i] < 128 ? f[i] : '?';
    nf[i] = 0;
    if ((r = vasprintf(&out, nf, ap)) < 0) return -1;
    for (p = out; *p && (size_t)k + 1 < n; k++) { int w; size_t l = mbrtowc((void *)&w, p, strlen(p), 0); if (l == (size_t)-1 || l == (size_t)-2) { w = (unsigned char)*p; l = 1; } s[k] = w; p += l; }
    if (n) s[k] = 0;
    i = *p;
    free(out);
    return i ? -1 : k;
}
int swprintf(int *s, size_t n, const int *f, ...) { va_list ap; int r; va_start(ap, f); r = vswprintf(s, n, f, ap); va_end(ap); return r; }
int fgetwc(FILE *f)
{
    char b[4];
    int i, w;
    for (i = 0; i < 4; i++) {
        int c = fgetc(f);
        size_t r;
        if (c == EOF) return -1;
        b[i] = c;
        r = mbrtowc((void *)&w, b, i + 1, 0);
        if (r == (size_t)-2) continue;
        if (r == (size_t)-1) { errno = EILSEQ; return -1; }
        return w;
    }
    errno = EILSEQ;
    return -1;
}
int fputwc(int w, FILE *f) { char b[8]; size_t l = wcrtomb(b, w, 0); if (l == (size_t)-1) return -1; return fwrite(b, 1, l, f) == l ? w : -1; }
int ungetwc(int w, FILE *f) { char b[8]; size_t l = wcrtomb(b, w, 0); if (l != 1) return -1; return ungetc((unsigned char)b[0], f) == EOF ? -1 : w; }
void *catopen(const char *n, int fl) { (void)n; (void)fl; return (void *)-1; }
char *catgets(void *c, int s, int m, const char *d) { (void)c; (void)s; (void)m; return (char *)d; }
int catclose(void *c) { (void)c; return 0; }

/* ---- bsd sorts ---- */

static void msort_(char *a, char *t, size_t n, size_t sz, int (*cmp)(const void *, const void *))
{
    size_t h = n / 2, i = 0, j = h, k = 0;
    if (n < 2) return;
    msort_(a, t, h, sz, cmp);
    msort_(a + h * sz, t, n - h, sz, cmp);
    while (i < h && j < n) {
        if (cmp(a + j * sz, a + i * sz) < 0) memcpy(t + k++ * sz, a + j++ * sz, sz);
        else memcpy(t + k++ * sz, a + i++ * sz, sz);
    }
    while (i < h) memcpy(t + k++ * sz, a + i++ * sz, sz);
    while (j < n) memcpy(t + k++ * sz, a + j++ * sz, sz);
    memcpy(a, t, n * sz);
}
int mergesort(void *a, size_t n, size_t sz, int (*cmp)(const void *, const void *))
{
    char *t;
    if (!sz) { errno = EINVAL; return -1; }
    if (n < 2) return 0;
    if (!(t = malloc(n * sz))) return -1;
    msort_(a, t, n, sz, cmp);
    free(t);
    return 0;
}
int heapsort(void *a, size_t n, size_t sz, int (*cmp)(const void *, const void *)) { if (!sz) { errno = EINVAL; return -1; } qsort(a, n, sz, cmp); return 0; }
int radixsort(const unsigned char **a, int n, const unsigned char *tab, unsigned end)
{
    int i, j;
    (void)tab; (void)end;
    for (i = 1; i < n; i++) for (j = i; j > 0 && strcmp((const char *)a[j - 1], (const char *)a[j]) > 0; j--) { const unsigned char *x = a[j]; a[j] = a[j - 1]; a[j - 1] = x; }
    return 0;
}
int sradixsort(const unsigned char **a, int n, const unsigned char *tab, unsigned end) { return radixsort(a, n, tab, end); }
void *recallocarray(void *p, size_t on, size_t nn, size_t sz)
{
    void *q;
    if (nn && sz > (size_t)-1 / nn) { errno = ENOMEM; return 0; }
    if (!(q = calloc(nn ? nn : 1, sz))) return 0;
    if (p) { memcpy(q, p, (on < nn ? on : nn) * sz); explicit_bzero(p, on * sz); free(p); }
    return q;
}

/* ---- processes ---- */

pid_t pdfork(int *fd, int fl) { return fail(sys2(518, fd, fl)); }
int pdkill(int fd, int sig) { return fail(sys2(519, fd, sig)); }
int pdgetpid(int fd, pid_t *p) { return fail(sys2(520, fd, p)); }
int pdwait(int fd, int *st, int o, void *ru, void *si) { return fail(sys5(600, fd, st, o, ru, si)); }
int procctl(int idt, long long id, int cmd, void *d) { return fail(sys4(544, idt, id, cmd, d)); }
void setproctitle(const char *fmt, ...) { (void)fmt; }
void setproctitle_fast(const char *fmt, ...) { (void)fmt; }
const char *getbootfile(void)
{
    static char b[1024];
    size_t n = sizeof b;
    if (sysctlbyname("kern.bootfile", b, &n, 0, 0) < 0) return "/boot/kernel/kernel";
    return b;
}
struct xvfsconf_ { void *ops; char name[16]; int typenum, refcount, flags; void *next; };
int getvfsbyname(const char *nm, struct xvfsconf_ *v)
{
    struct xvfsconf_ *l;
    size_t n = 0, i;
    if (sysctlbyname("vfs.conflist", 0, &n, 0, 0) < 0 || !(l = malloc(n))) return -1;
    if (sysctlbyname("vfs.conflist", l, &n, 0, 0) < 0) { free(l); return -1; }
    for (i = 0; i < n / sizeof *l; i++) if (!strcmp(l[i].name, nm)) { *v = l[i]; free(l); return 0; }
    free(l);
    errno = ENOENT;
    return -1;
}
const char *querylocale(int mask, void *l) { (void)mask; (void)l; return "C"; }

/* ---- vis(3) ---- */

static char *vis_(char *d, int c, int fl, int next)
{
    (void)next;
    c = (unsigned char)c;
    if ((isgraph(c) || (c == ' ' && !(fl & 0x4)) || (c == '\t' && !(fl & 0x8)) || (c == '\n' && !(fl & 0x10))) && c != '\\') { *d++ = c; *d = 0; return d; }   /* VIS_SP VIS_TAB VIS_NL */
    if (c == '\\' && !(fl & 0x40)) { *d++ = '\\'; *d++ = '\\'; *d = 0; return d; }   /* VIS_NOSLASH */
    if (fl & 0x20 && (c == '\b' || c == '\a' || c == '\r' || isgraph(c) || c == ' ' || c == '\t' || c == '\n')) { *d++ = c; *d = 0; return d; }   /* VIS_SAFE */
    *d++ = '\\'; *d++ = '0' + (c >> 6 & 7); *d++ = '0' + (c >> 3 & 7); *d++ = '0' + (c & 7);
    *d = 0;
    return d;
}
char *vis(char *d, int c, int fl, int next) { return vis_(d, c, fl, next); }
int strvisx(char *d, const char *s, size_t n, int fl) { char *p = d; while (n--) { p = vis_(p, *s, fl, n ? s[1] : 0); s++; } *p = 0; return p - d; }
int strvis(char *d, const char *s, int fl) { return strvisx(d, s, strlen(s), fl); }
int strnvis(char *d, size_t dl, const char *s, int fl)
{
    char b[8], *p = d;
    for (; *s; s++) {
        size_t l = vis_(b, *s, fl, s[1]) - b;
        if ((size_t)(p - d) + l >= dl) { *p = 0; errno = ENOSPC; return -1; }
        memcpy(p, b, l); p += l;
    }
    *p = 0;
    return p - d;
}
int stravis(char **out, const char *s, int fl) { if (!(*out = malloc(strlen(s) * 4 + 1))) return -1; return strvis(*out, s, fl); }
int pthread_getthreadid_np(void) { long id = 0; sys1(SYS_thr_self, &id); return id; }
int pthread_main_np(void) { return cur_tp() == tp_addr; }

/* ---- for librt.so.1 ---- */

#define SYS6_(n, nr) long n(long a, long b, long c, long d, long e, long f) { return fail(sys6(nr, a, b, c, d, e, f)); }
SYS6_(__sys_aio_error, 317) SYS6_(__sys_aio_fsync, 465) SYS6_(__sys_aio_read, 255) SYS6_(__sys_aio_readv, 579)
SYS6_(__sys_aio_return, 314) SYS6_(__sys_aio_waitcomplete, 359) SYS6_(__sys_aio_write, 256) SYS6_(__sys_aio_writev, 578)
SYS6_(__sys_close, 6) SYS6_(__sys_kmq_notify, 461) SYS6_(__sys_kmq_open, 457) SYS6_(__sys_kmq_setattr, 458)
SYS6_(__sys_kmq_timedreceive, 459) SYS6_(__sys_kmq_timedsend, 460) SYS6_(__sys_kmq_unlink, 462) SYS6_(__sys_ktimer_create, 235)
SYS6_(__sys_ktimer_delete, 236) SYS6_(__sys_ktimer_getoverrun, 239) SYS6_(__sys_ktimer_gettime, 238) SYS6_(__sys_ktimer_settime, 237)
SYS6_(__sys_lio_listio, 257)
SYS6_(thr_exit, 431) SYS6_(thr_kill, 433) SYS6_(thr_kill2, 481) SYS6_(thr_wake, 443) SYS6_(thr_set_name, 464) SYS6_(thr_new, 455)
int thr_self(long *id) { return fail(sys1(SYS_thr_self, id)); }
ALIAS(_pthread_atfork, pthread_atfork); ALIAS(_pthread_attr_destroy, pthread_attr_destroy); ALIAS(_pthread_attr_getguardsize, pthread_attr_getguardsize);
ALIAS(_pthread_attr_getstacksize, pthread_attr_getstacksize); ALIAS(_pthread_attr_init, pthread_attr_init);
ALIAS(_pthread_attr_setdetachstate, pthread_attr_setdetachstate); ALIAS(_pthread_attr_setguardsize, pthread_attr_setguardsize);
ALIAS(_pthread_attr_setstacksize, pthread_attr_setstacksize); ALIAS(_pthread_attr_setschedparam, pthread_attr_setschedparam);
ALIAS(_pthread_attr_setschedpolicy, pthread_attr_setschedpolicy); ALIAS(_pthread_attr_setinheritsched, pthread_attr_setinheritsched);
ALIAS(_pthread_attr_setscope, pthread_attr_setscope);
ALIAS(_pthread_cond_broadcast, pthread_cond_broadcast); ALIAS(_pthread_cond_init, pthread_cond_init); ALIAS(_pthread_cond_wait, pthread_cond_wait);
ALIAS(_pthread_create, pthread_create); ALIAS(_pthread_kill, pthread_kill); ALIAS(_pthread_mutex_init, pthread_mutex_init);
ALIAS(_pthread_mutex_lock, pthread_mutex_lock); ALIAS(_pthread_mutex_unlock, pthread_mutex_unlock); ALIAS(_pthread_mutexattr_destroy, pthread_mutexattr_destroy);
ALIAS(_pthread_mutexattr_init, pthread_mutexattr_init); ALIAS(_pthread_mutexattr_settype, pthread_mutexattr_settype); ALIAS(_pthread_once, pthread_once);
ALIAS(_sigprocmask, sigprocmask);
void _pthread_cancel_enter(int maycancel) { (void)maycancel; }
void _pthread_cancel_leave(int maycancel) { (void)maycancel; }
void __pthread_cleanup_push_imp(void (*f)(void *), void *arg, void **info)
{
    struct thr *t = THR(cur_tp());
    info[0] = (void *)f; info[1] = arg; info[2] = t->cleanup;
    t->cleanup = info;
}
void __pthread_cleanup_pop_imp(int run)
{
    struct thr *t = THR(cur_tp());
    void **c = t->cleanup;
    if (!c) return;
    t->cleanup = c[2];
    if (run) ((void (*)(void *))c[0])(c[1]);
}
int pthread_attr_getschedpolicy(const void *a, int *p) { (void)a; *p = 2; return 0; }    /* SCHED_OTHER */
int pthread_attr_getinheritsched(const void *a, int *i) { (void)a; *i = 4; return 0; }   /* PTHREAD_INHERIT_SCHED */
int pthread_attr_getscope(const void *a, int *s) { (void)a; *s = 2; return 0; }          /* PTHREAD_SCOPE_SYSTEM */
int pthread_attr_getstackaddr(const void *a, void **p) { *p = TA(a)->stackaddr; return 0; }
int pthread_attr_setstackaddr(void *a, void *p) { TA(a)->stackaddr = p; return 0; }
ALIAS(_pthread_attr_getschedpolicy, pthread_attr_getschedpolicy); ALIAS(_pthread_attr_getinheritsched, pthread_attr_getinheritsched);
ALIAS(_pthread_attr_getschedparam, pthread_attr_getschedparam); ALIAS(_pthread_attr_getscope, pthread_attr_getscope);
ALIAS(_pthread_attr_getstackaddr, pthread_attr_getstackaddr); ALIAS(_pthread_attr_setstackaddr, pthread_attr_setstackaddr);
