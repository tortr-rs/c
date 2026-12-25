/* compat.h: what glibc's and musl's programs call that c.h itself does not have. included at the end of ld.c.
 * glibc's internal names (__errno_location, the __*_chk fortify wrappers, __isoc99/__isoc23, __xstat, the ctype
 * tables, __cxa_atexit), musl's (___errno_location), and the thin system calls and small things busybox reaches for */

/* ---- errno and the like ---- */

int h_errno;
int *__h_errno_location(void) { return &h_errno; }

const char *gnu_get_libc_version(void) { return "2.40"; }
const char *gnu_get_libc_release(void) { return "stable"; }
int __libc_single_threaded = 1;
int __libc_current_sigrtmin(void) { return 34; }
int __libc_current_sigrtmax(void) { return 64; }

__attribute__((noreturn)) void __stack_chk_fail(void) { die_("stack smashing detected", 0); }
__attribute__((noreturn)) void __stack_chk_fail_local(void) { __stack_chk_fail(); }
__attribute__((noreturn)) void __chk_fail(void) { die_("a buffer overflow was caught (_chk)", 0); }
__attribute__((noreturn)) void __fortify_fail(const char *m) { die_("fortify: ", m); }
__attribute__((noreturn)) void __assert_fail(const char *a, const char *file, unsigned line, const char *fn)
{
    fprintf(stderr, "%s: %s:%u: %s: assertion `%s' failed\n", __progname ? __progname : "", file, line, fn ? fn : "", a);
    abort();
}

/* ---- atexit with an argument, and the destructors of shared objects ---- */

static struct { void (*f)(void *); void *arg, *dso; } cxa[256];
static int ncxa, cxa_hooked;
static void cxa_run(void) { while (ncxa) { ncxa--; if (cxa[ncxa].f) cxa[ncxa].f(cxa[ncxa].arg); } }
int __cxa_atexit(void (*f)(void *), void *arg, void *dso)
{
    if (!cxa_hooked) { cxa_hooked = 1; atexit(cxa_run); }
    if (ncxa == 256) return -1;
    cxa[ncxa].f = f; cxa[ncxa].arg = arg; cxa[ncxa].dso = dso; ncxa++;
    return 0;
}
void __cxa_finalize(void *dso)
{
    int i;
    for (i = ncxa - 1; i >= 0; i--) if (cxa[i].f && (!dso || cxa[i].dso == dso)) { void (*f)(void *) = cxa[i].f; cxa[i].f = 0; f(cxa[i].arg); }
}
int __cxa_thread_atexit_impl(void (*f)(void *), void *arg, void *dso) { return __cxa_atexit(f, arg, dso); }
void __register_frame_info(const void *a, void *b) { (void)a; (void)b; }
void *__deregister_frame_info(const void *a) { (void)a; return 0; }

/* ---- stdio: glibc's slow ways in, and the _unlocked names ---- */

int __uflow(FILE *f) { return getc(f); }
int __underflow(FILE *f) { int c = getc(f); if (c != EOF) ungetc(c, f); return c; }
int __overflow(FILE *f, int c) { return c == EOF ? (fflush(f) ? EOF : 0) : putc(c, f); }
size_t __fpending(FILE *f) { return f->write ? (size_t)f->n : 0; }
int __freading(FILE *f) { return !f->write; }
int __fwriting(FILE *f) { return f->write; }
void __fpurge(FILE *f) { f->n = 0; f->pos = 0; }
int fileno_unlocked(FILE *f) { return fileno(f); }
char *fgets_unlocked(char *s, int n, FILE *f) { return fgets(s, n, f); }
int fputc_unlocked(int c, FILE *f) { return fputc(c, f); }
int fgetc_unlocked(FILE *f) { return fgetc(f); }
void clearerr_unlocked(FILE *f) { clearerr(f); }

/* ---- the fortify wrappers: the size is checked, then the plain function ---- */

#define CHK(n, len) do { if ((size_t)(n) > (size_t)(len)) __chk_fail(); } while (0)
void *__memcpy_chk(void *d, const void *s, size_t n, size_t dl) { CHK(n, dl); return memcpy(d, s, n); }
void *__memmove_chk(void *d, const void *s, size_t n, size_t dl) { CHK(n, dl); return memmove(d, s, n); }
void *__memset_chk(void *d, int c, size_t n, size_t dl) { CHK(n, dl); return memset(d, c, n); }
void *__mempcpy_chk(void *d, const void *s, size_t n, size_t dl) { CHK(n, dl); return (char *)memcpy(d, s, n) + n; }
char *__strcpy_chk(char *d, const char *s, size_t dl) { CHK(strlen(s) + 1, dl); return strcpy(d, s); }
char *__stpcpy_chk(char *d, const char *s, size_t dl) { size_t l = strlen(s); CHK(l + 1, dl); memcpy(d, s, l + 1); return d + l; }
char *__strcat_chk(char *d, const char *s, size_t dl) { CHK(strlen(d) + strlen(s) + 1, dl); return strcat(d, s); }
char *__strncpy_chk(char *d, const char *s, size_t n, size_t dl) { CHK(n, dl); return strncpy(d, s, n); }
char *__strncat_chk(char *d, const char *s, size_t n, size_t dl) { (void)dl; return strncat(d, s, n); }
ssize_t __read_chk(int fd, void *b, size_t n, size_t bl) { CHK(n, bl); return read(fd, b, n); }
ssize_t __pread_chk(int fd, void *b, size_t n, off_t o, size_t bl) { CHK(n, bl); return pread(fd, b, n, o); }
ssize_t __readlink_chk(const char *p, char *b, size_t n, size_t bl) { CHK(n, bl); return readlink(p, b, n); }
char *__fgets_chk(char *s, size_t sl, int n, FILE *f) { CHK(n, sl); return fgets(s, n, f); }
char *__getcwd_chk(char *b, size_t n, size_t bl) { CHK(n, bl); return getcwd(b, n); }
char *__realpath_chk(const char *p, char *r, size_t rl) { (void)rl; return realpath(p, r); }
int __vsnprintf_chk(char *s, size_t n, int fl, size_t sl, const char *fmt, va_list ap) { (void)fl; CHK(n, sl); return vsnprintf(s, n, fmt, ap); }
int __vsprintf_chk(char *s, int fl, size_t sl, const char *fmt, va_list ap) { (void)fl; return vsnprintf(s, sl, fmt, ap); }
int __snprintf_chk(char *s, size_t n, int fl, size_t sl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = __vsnprintf_chk(s, n, fl, sl, fmt, ap); va_end(ap); return r; }
int __sprintf_chk(char *s, int fl, size_t sl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = __vsprintf_chk(s, fl, sl, fmt, ap); va_end(ap); return r; }
int __vfprintf_chk(FILE *f, int fl, const char *fmt, va_list ap) { (void)fl; return vfprintf(f, fmt, ap); }
int __vprintf_chk(int fl, const char *fmt, va_list ap) { (void)fl; return vfprintf(stdout, fmt, ap); }
int __fprintf_chk(FILE *f, int fl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vfprintf(f, fmt, ap); va_end(ap); (void)fl; return r; }
int __printf_chk(int fl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vfprintf(stdout, fmt, ap); va_end(ap); (void)fl; return r; }
int __vasprintf_chk(char **o, int fl, const char *fmt, va_list ap) { (void)fl; return vasprintf(o, fmt, ap); }
int __asprintf_chk(char **o, int fl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vasprintf(o, fmt, ap); va_end(ap); (void)fl; return r; }
int __vdprintf_chk(int fd, int fl, const char *fmt, va_list ap) { (void)fl; return vdprintf(fd, fmt, ap); }
int __dprintf_chk(int fd, int fl, const char *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vdprintf(fd, fmt, ap); va_end(ap); (void)fl; return r; }
long __fdelt_chk(long d) { if (d < 0 || d >= 1024) __chk_fail(); return d / 64; }

/* wide printf: each conversion done by the narrow printf, %ls and %lc written out as UTF-8 */
static void put_utf8(FILE *f, unsigned c)
{
    if (c < 0x80) fputc(c, f);
    else if (c < 0x800) { fputc(0xc0 | c >> 6, f); fputc(0x80 | (c & 63), f); }
    else if (c < 0x10000) { fputc(0xe0 | c >> 12, f); fputc(0x80 | (c >> 6 & 63), f); fputc(0x80 | (c & 63), f); }
    else { fputc(0xf0 | c >> 18, f); fputc(0x80 | (c >> 12 & 63), f); fputc(0x80 | (c >> 6 & 63), f); fputc(0x80 | (c & 63), f); }
}
static int vfwprintf_(FILE *f, const int *fmt, va_list ap)
{
    char spec[32], out[512];
    int n = 0;
    while (*fmt) {
        int k = 0, longs = 0, c;
        if (*fmt != '%') { put_utf8(f, *fmt++); n++; continue; }
        if (fmt[1] == '%') { fputc('%', f); fmt += 2; n++; continue; }
        spec[k++] = *fmt++;
        while (*fmt && strchr("-+ #0123456789.*hljztL", *fmt) && k < 30) { if (*fmt == 'l') longs++; if (*fmt == '*') { k += snprintf(spec + k, 12, "%d", va_arg(ap, int)); fmt++; continue; } spec[k++] = *fmt++; }
        c = *fmt++;
        spec[k++] = c; spec[k] = 0;
        if (c == 's' && longs) { const int *w = va_arg(ap, const int *); for (; w && *w; w++, n++) put_utf8(f, *w); continue; }
        if (c == 'c' && longs) { put_utf8(f, va_arg(ap, int)); n++; continue; }
        if (c == 'c' || c == 'd' || c == 'i' || c == 'u' || c == 'x' || c == 'X' || c == 'o') {
            if (longs) snprintf(out, sizeof out, spec, va_arg(ap, long)); else snprintf(out, sizeof out, spec, va_arg(ap, int));
        } else if (c == 'e' || c == 'f' || c == 'g' || c == 'E' || c == 'G' || c == 'a') snprintf(out, sizeof out, spec, va_arg(ap, double));
        else if (c == 's' || c == 'p') snprintf(out, sizeof out, spec, va_arg(ap, void *));
        else out[0] = 0;
        fputs(out, f);
        n += strlen(out);
    }
    return n;
}
int vfwprintf(FILE *f, const int *fmt, va_list ap) { return vfwprintf_(f, fmt, ap); }
int vwprintf(const int *fmt, va_list ap) { return vfwprintf_(stdout, fmt, ap); }
int fwprintf(FILE *f, const int *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vfwprintf_(f, fmt, ap); va_end(ap); return r; }
int __fwprintf_chk(FILE *f, int fl, const int *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vfwprintf_(f, fmt, ap); va_end(ap); (void)fl; return r; }
int wprintf(const int *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vwprintf(fmt, ap); va_end(ap); return r; }
int __wprintf_chk(int fl, const int *fmt, ...) { va_list ap; int r; va_start(ap, fmt); r = vwprintf(fmt, ap); va_end(ap); (void)fl; return r; }

/* ---- scanf and strtol under their C99 and C23 names ---- */

int __isoc99_scanf(const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vfscanf(stdin, f, ap); va_end(ap); return r; }
int __isoc99_fscanf(FILE *s, const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vfscanf(s, f, ap); va_end(ap); return r; }
int __isoc99_sscanf(const char *s, const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vsscanf(s, f, ap); va_end(ap); return r; }
int __isoc99_vfscanf(FILE *s, const char *f, va_list ap) { return vfscanf(s, f, ap); }
int __isoc99_vsscanf(const char *s, const char *f, va_list ap) { return vsscanf(s, f, ap); }
int __isoc99_vscanf(const char *f, va_list ap) { return vfscanf(stdin, f, ap); }
int __isoc23_scanf(const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vfscanf(stdin, f, ap); va_end(ap); return r; }
int __isoc23_fscanf(FILE *s, const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vfscanf(s, f, ap); va_end(ap); return r; }
int __isoc23_sscanf(const char *s, const char *f, ...) { va_list ap; int r; va_start(ap, f); r = vsscanf(s, f, ap); va_end(ap); return r; }
int __isoc23_vfscanf(FILE *s, const char *f, va_list ap) { return vfscanf(s, f, ap); }
int __isoc23_vsscanf(const char *s, const char *f, va_list ap) { return vsscanf(s, f, ap); }
long __isoc23_strtol(const char *s, char **e, int b) { return strtol(s, e, b); }
unsigned long __isoc23_strtoul(const char *s, char **e, int b) { return strtoul(s, e, b); }
long long __isoc23_strtoll(const char *s, char **e, int b) { return strtoll(s, e, b); }
unsigned long long __isoc23_strtoull(const char *s, char **e, int b) { return strtoull(s, e, b); }
long __strtol_internal(const char *s, char **e, int b, int g) { (void)g; return strtol(s, e, b); }
unsigned long __strtoul_internal(const char *s, char **e, int b, int g) { (void)g; return strtoul(s, e, b); }

/* ---- glibc's old stat entry points ---- */

int __xstat(int v, const char *p, struct stat *s) { (void)v; return stat(p, s); }
int __lxstat(int v, const char *p, struct stat *s) { (void)v; return lstat(p, s); }
int __fxstat(int v, int fd, struct stat *s) { (void)v; return fstat(fd, s); }
int __xstat64(int v, const char *p, struct stat *s) { (void)v; return stat(p, s); }
int __lxstat64(int v, const char *p, struct stat *s) { (void)v; return lstat(p, s); }
int __fxstat64(int v, int fd, struct stat *s) { (void)v; return fstat(fd, s); }
int __fxstatat(int v, int d, const char *p, struct stat *s, int fl) { (void)v; return fstatat(d, p, s, fl); }

/* ---- glibc's ctype tables, for the isalpha() and toupper() its headers inline ---- */

static unsigned short ctab[384];
static int lowtab[384], uptab[384];
static const unsigned short *ctab_p = ctab + 128;
static const int *low_p = lowtab + 128, *up_p = uptab + 128;
static void ctype_fill(void)
{
    int c;
    if (ctab['A' + 128]) return;
    for (c = -128; c < 256; c++) {
        unsigned short m = 0;
        int u = c < 0 ? c + 256 : c;
        if (c >= 0 && c < 128) {
            if (isupper(c)) m |= 0x100; if (islower(c)) m |= 0x200; if (isalpha(c)) m |= 0x400; if (isdigit(c)) m |= 0x800;
            if (isxdigit(c)) m |= 0x1000; if (isspace(c)) m |= 0x2000; if (isprint(c)) m |= 0x4000; if (isgraph(c)) m |= 0x8000;
            if (c == ' ' || c == '\t') m |= 0x1; if (iscntrl(c)) m |= 0x2; if (ispunct(c)) m |= 0x4; if (isalnum(c)) m |= 0x8;
        }
        ctab[c + 128] = m;
        lowtab[c + 128] = c >= 'A' && c <= 'Z' ? c + 32 : c >= 0 ? c : u;
        uptab[c + 128] = c >= 'a' && c <= 'z' ? c - 32 : c >= 0 ? c : u;
    }
}
const unsigned short **__ctype_b_loc(void) { ctype_fill(); return &ctab_p; }
const int **__ctype_tolower_loc(void) { ctype_fill(); return &low_p; }
const int **__ctype_toupper_loc(void) { ctype_fill(); return &up_p; }
size_t __ctype_get_mb_cur_max(void) { return 4; }

/* ---- messages: gettext's dcgettext, GNU's error() ---- */

char *dcgettext(const char *d, const char *m, int c) { (void)d; (void)c; return (char *)m; }
char *dngettext(const char *d, const char *a, const char *b, unsigned long n) { (void)d; return (char *)(n == 1 ? a : b); }
char *bind_textdomain_codeset(const char *d, const char *c) { (void)d; return (char *)c; }
int error_message_count;
void error(int status, int err, const char *fmt, ...)
{
    va_list ap;
    fflush(stdout);
    fprintf(stderr, "%s: ", program_invocation_name ? program_invocation_name : "");
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    if (err) fprintf(stderr, ": %s", strerror(err));
    fputc('\n', stderr);
    error_message_count++;
    if (status) exit(status);
}
void error_at_line(int status, int err, const char *file, unsigned line, const char *fmt, ...)
{
    va_list ap;
    fflush(stdout);
    fprintf(stderr, "%s:%s:%u: ", program_invocation_name ? program_invocation_name : "", file, line);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    if (err) fprintf(stderr, ": %s", strerror(err));
    fputc('\n', stderr);
    if (status) exit(status);
}

/* ---- multibyte: UTF-8 ---- */

size_t mbsrtowcs(int *d, const char **src, size_t n, void *st)
{
    const unsigned char *s = (const unsigned char *)*src;
    size_t i = 0;
    (void)st;
    while (!d || i < n) {
        int c = *s, k = 0;
        unsigned v;
        if (c < 0x80) { v = c; k = 1; }
        else if ((c & 0xe0) == 0xc0 && (s[1] & 0xc0) == 0x80) { v = (c & 31) << 6 | (s[1] & 63); k = 2; }
        else if ((c & 0xf0) == 0xe0 && (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80) { v = (c & 15) << 12 | (s[1] & 63) << 6 | (s[2] & 63); k = 3; }
        else if ((c & 0xf8) == 0xf0 && (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80 && (s[3] & 0xc0) == 0x80) { v = (c & 7) << 18 | (s[1] & 63) << 12 | (s[2] & 63) << 6 | (s[3] & 63); k = 4; }
        else { errno = EILSEQ; *src = (const char *)s; return (size_t)-1; }
        if (d) d[i] = v;
        if (!v) { if (d) *src = 0; return i; }
        i++; s += k;
    }
    *src = (const char *)s;
    return i;
}

/* ---- the thin system calls busybox wants ---- */

long syscall(long n, ...)
{
    va_list ap;
    long a, b, c, d, e, f;
    va_start(ap, n);
    a = va_arg(ap, long); b = va_arg(ap, long); c = va_arg(ap, long); d = va_arg(ap, long); e = va_arg(ap, long); f = va_arg(ap, long);
    va_end(ap);
    return fail(sys6(n, a, b, c, d, e, f));
}
#define SC(n, ...) return fail(sys6(n, __VA_ARGS__))
#ifndef __FreeBSD__
int adjtimex(void *t) { SC(159, (long)t, 0, 0, 0, 0, 0); }
int capget(void *h, void *d) { SC(125, (long)h, (long)d, 0, 0, 0, 0); }
int capset(void *h, const void *d) { SC(126, (long)h, (long)d, 0, 0, 0, 0); }
int getresuid(uid_t *r, uid_t *e, uid_t *s) { SC(118, (long)r, (long)e, (long)s, 0, 0, 0); }
int getresgid(gid_t *r, gid_t *e, gid_t *s) { SC(120, (long)r, (long)e, (long)s, 0, 0, 0); }
int inotify_init(void) { SC(294, 0, 0, 0, 0, 0, 0); }
int inotify_init1(int fl) { SC(294, fl, 0, 0, 0, 0, 0); }
int inotify_add_watch(int fd, const char *p, uint32_t m) { SC(254, fd, (long)p, m, 0, 0, 0); }
int inotify_rm_watch(int fd, int w) { SC(255, fd, w, 0, 0, 0, 0); }
int klogctl(int t, char *b, int n) { SC(103, t, (long)b, n, 0, 0, 0); }
int msgget(int k, int f) { SC(68, k, f, 0, 0, 0, 0); }
int msgctl(int q, int c, void *b) { SC(71, q, c, (long)b, 0, 0, 0); }
int semget(int k, int n, int f) { SC(64, k, n, f, 0, 0, 0); }
int semop(int s, void *o, size_t n) { SC(65, s, (long)o, n, 0, 0, 0); }
int semctl(int s, int n, int c, ...) { va_list ap; long a; va_start(ap, c); a = va_arg(ap, long); va_end(ap); SC(66, s, n, c, a, 0, 0); }
int shmget(int k, size_t z, int f) { SC(29, k, z, f, 0, 0, 0); }
void *shmat(int s, const void *a, int f) { long r = sys6(30, s, (long)a, f, 0, 0, 0); if (r < 0 && r > -4096) { errno = -r; return (void *)-1; } return (void *)r; }
int shmdt(const void *a) { SC(67, (long)a, 0, 0, 0, 0, 0); }
int shmctl(int s, int c, void *b) { SC(31, s, c, (long)b, 0, 0, 0); }
int personality(unsigned long p) { SC(135, p, 0, 0, 0, 0, 0); }
int pivot_root(const char *n, const char *o) { SC(155, (long)n, (long)o, 0, 0, 0, 0); }
ssize_t readahead(int fd, off_t o, size_t n) { SC(187, fd, o, n, 0, 0, 0); }
int reboot(int how) { SC(169, 0xfee1dead, 672274793, how, 0, 0, 0); }
int setns(int fd, int t) { SC(308, fd, t, 0, 0, 0, 0); }
int unshare(int f) { SC(272, f, 0, 0, 0, 0, 0); }
int swapon(const char *p, int f) { SC(167, (long)p, f, 0, 0, 0, 0); }
int swapoff(const char *p) { SC(168, (long)p, 0, 0, 0, 0, 0); }
int umount2(const char *p, int f) { SC(166, (long)p, f, 0, 0, 0, 0); }
int sigtimedwait(const void *set, void *info, const struct timespec *t) { SC(128, (long)set, (long)info, (long)t, 8, 0, 0); }
#endif
long gethostid(void) { return 0; }

/* sigsetjmp: c.h's setjmp, the mask not kept; a tail jump so the caller's frame is the one that returns twice */
__asm__(".text\n.global sigsetjmp\n.global __sigsetjmp\nsigsetjmp:\n__sigsetjmp:\n jmp setjmp\n"
        ".global siglongjmp\nsiglongjmp:\n jmp longjmp\n");

/* ---- statvfs, from statfs ---- */

#ifndef __FreeBSD__
struct statvfs { unsigned long f_bsize, f_frsize, f_blocks, f_bfree, f_bavail, f_files, f_ffree, f_favail, f_fsid, f_flag, f_namemax; unsigned f_type; int spare[5]; };
static void to_vfs(const struct statfs *s, struct statvfs *v)
{
    memset(v, 0, sizeof *v);
    v->f_bsize = s->f_bsize; v->f_frsize = s->f_frsize ? s->f_frsize : s->f_bsize;
    v->f_blocks = s->f_blocks; v->f_bfree = s->f_bfree; v->f_bavail = s->f_bavail;
    v->f_files = s->f_files; v->f_ffree = s->f_ffree; v->f_favail = s->f_ffree;
    v->f_fsid = (unsigned)s->f_fsid[0]; v->f_flag = s->f_flags; v->f_namemax = s->f_namelen; v->f_type = s->f_type;
}
#else
struct statvfs { unsigned long f_bavail, f_bfree, f_blocks, f_favail, f_ffree, f_files, f_bsize, f_flag, f_frsize, f_fsid, f_namemax; };
static void to_vfs(const struct statfs *s, struct statvfs *v)
{
    memset(v, 0, sizeof *v);
    v->f_bsize = s->f_iosize; v->f_frsize = s->f_bsize;
    v->f_blocks = s->f_blocks; v->f_bfree = s->f_bfree; v->f_bavail = s->f_bavail;
    v->f_files = s->f_files; v->f_ffree = s->f_ffree; v->f_favail = s->f_ffree;
    v->f_fsid = (unsigned)s->f_fsid[0]; v->f_flag = (s->f_flags & 1 ? 1 : 0) | (s->f_flags & 8 ? 2 : 0); v->f_namemax = s->f_namelen;
}
#endif
int statvfs(const char *p, struct statvfs *v) { struct statfs s; if (statfs(p, &s)) return -1; to_vfs(&s, v); return 0; }
int fstatvfs(int fd, struct statvfs *v) { struct statfs s; if (fstatfs(fd, &s)) return -1; to_vfs(&s, v); return 0; }

/* ---- directories ---- */

int alphasort(const struct dirent **a, const struct dirent **b) { return strcoll((*a)->d_name, (*b)->d_name); }
int scandir(const char *path, struct dirent ***out, int (*sel)(const struct dirent *), int (*cmp)(const struct dirent **, const struct dirent **))
{
    DIR *d = opendir(path);
    struct dirent *e, **v = 0;
    size_t n = 0, cap = 0;
    if (!d) return -1;
    while ((e = readdir(d))) {
        if (sel && !sel(e)) continue;
        if (n == cap) { cap = cap ? cap * 2 : 32; v = realloc(v, cap * sizeof *v); }
        v[n] = malloc(sizeof *e);
        memcpy(v[n++], e, sizeof *e);
    }
    closedir(d);
    if (cmp) qsort(v, n, sizeof *v, (int (*)(const void *, const void *))cmp);
    *out = v;
    return n;
}

/* ---- mount tables ---- */

struct mntent { char *mnt_fsname, *mnt_dir, *mnt_type, *mnt_opts; int mnt_freq, mnt_passno; };
FILE *setmntent(const char *f, const char *m) { return fopen(f, m); }
int endmntent(FILE *f) { if (f) fclose(f); return 1; }
static char *mnt_unesc(char *s)
{
    char *r = s, *w = s;
    while (*r) {
        if (r[0] == '\\' && r[1] >= '0' && r[1] <= '3' && r[2] >= '0' && r[2] <= '7' && r[3] >= '0' && r[3] <= '7') { *w++ = (r[1] - '0') * 64 + (r[2] - '0') * 8 + (r[3] - '0'); r += 4; }
        else *w++ = *r++;
    }
    *w = 0;
    return s;
}
struct mntent *getmntent_r(FILE *f, struct mntent *m, char *buf, int n)
{
    while (fgets(buf, n, f)) {
        char *p = buf, *fld[6] = { 0 };
        int k = 0;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || !*p) continue;
        while (k < 6 && *p) {
            while (*p == ' ' || *p == '\t') p++;
            if (!*p || *p == '\n') break;
            fld[k++] = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n') p++;
            if (*p) *p++ = 0;
        }
        if (k < 4) continue;
        m->mnt_fsname = mnt_unesc(fld[0]); m->mnt_dir = mnt_unesc(fld[1]); m->mnt_type = mnt_unesc(fld[2]); m->mnt_opts = mnt_unesc(fld[3]);
        m->mnt_freq = fld[4] ? atoi(fld[4]) : 0; m->mnt_passno = fld[5] ? atoi(fld[5]) : 0;
        return m;
    }
    return 0;
}
struct mntent *getmntent(FILE *f) { static struct mntent m; static char buf[4096]; return getmntent_r(f, &m, buf, sizeof buf); }
char *hasmntopt(const struct mntent *m, const char *o)
{
    size_t l = strlen(o);
    char *s = m->mnt_opts;
    while (s && *s) {
        if (!strncmp(s, o, l) && (s[l] == ',' || s[l] == '=' || !s[l])) return s;
        if ((s = strchr(s, ','))) s++;
    }
    return 0;
}

/* ---- passwd, group, shadow and shells, read from /etc as they are asked for ---- */

static FILE *pw_f, *gr_f, *sh_f;
static char *pw_line, *gr_line;
static struct passwd pw_ent;
static struct group gr_ent;
static char *gr_members[256];
static char *next_field(char **p, int sep) { char *s = *p, *e = s ? strchr(s, sep) : 0; if (e) { *e = 0; *p = e + 1; } else *p = 0; return s ? s : (char *)""; }
void setpwent(void) { if (pw_f) rewind(pw_f); }
void endpwent2(void) { if (pw_f) { fclose(pw_f); pw_f = 0; } }
struct passwd *getpwent(void)
{
    size_t cap = 0;
    if (!pw_f && !(pw_f = fopen("/etc/passwd", "r"))) return 0;
    while (getline(&pw_line, &cap, pw_f) > 0) {
        char *p = pw_line;
        p[strcspn(p, "\n")] = 0;
        if (!*p || *p == '#') continue;
        pw_ent.pw_name = next_field(&p, ':'); pw_ent.pw_passwd = next_field(&p, ':');
        pw_ent.pw_uid = atoi(next_field(&p, ':')); pw_ent.pw_gid = atoi(next_field(&p, ':'));
        pw_ent.pw_gecos = next_field(&p, ':'); pw_ent.pw_dir = next_field(&p, ':'); pw_ent.pw_shell = next_field(&p, ':'); C_PW_CLASS(&pw_ent);
        return &pw_ent;
    }
    return 0;
}
static struct group *gr_next(void)
{
    size_t cap = 0;
    if (!gr_f && !(gr_f = fopen("/etc/group", "r"))) return 0;
    while (getline(&gr_line, &cap, gr_f) > 0) {
        char *p = gr_line, *m;
        int k = 0;
        p[strcspn(p, "\n")] = 0;
        if (!*p || *p == '#') continue;
        gr_ent.gr_name = next_field(&p, ':'); gr_ent.gr_passwd = next_field(&p, ':'); gr_ent.gr_gid = atoi(next_field(&p, ':'));
        m = p;
        while (m && *m && k < 255) gr_members[k++] = next_field(&m, ',');
        gr_members[k] = 0;
        gr_ent.gr_mem = gr_members;
        return &gr_ent;
    }
    return 0;
}
int getgrouplist(const char *user, gid_t g, gid_t *groups, int *n)
{
    struct group *e;
    int k = 0, i;
    if (k < *n) groups[k] = g;
    k++;
    if (gr_f) rewind(gr_f);
    while ((e = gr_next())) {
        if (e->gr_gid == g) continue;
        for (i = 0; e->gr_mem[i]; i++) if (!strcmp(e->gr_mem[i], user)) { if (k < *n) groups[k] = e->gr_gid; k++; break; }
    }
    i = k > *n ? -1 : k;
    *n = k;
    return i;
}
int initgroups(const char *user, gid_t g)
{
    gid_t gs[256];
    int n = 256;
    if (getgrouplist(user, g, gs, &n) < 0) n = 256;
    return setgroups(n, gs);
}
struct spwd { char *sp_namp, *sp_pwdp; long sp_lstchg, sp_min, sp_max, sp_warn, sp_inact, sp_expire; unsigned long sp_flag; };
int getspnam_r(const char *name, struct spwd *sp, char *buf, size_t n, struct spwd **res)
{
    FILE *f = fopen("/etc/shadow", "r");
    *res = 0;
    if (!f) return errno;
    while (fgets(buf, n, f)) {
        char *p = buf;
        buf[strcspn(buf, "\n")] = 0;
        sp->sp_namp = next_field(&p, ':');
        if (strcmp(sp->sp_namp, name)) continue;
        sp->sp_pwdp = next_field(&p, ':');
        sp->sp_lstchg = atol(next_field(&p, ':')); sp->sp_min = atol(next_field(&p, ':')); sp->sp_max = atol(next_field(&p, ':'));
        sp->sp_warn = atol(next_field(&p, ':')); sp->sp_inact = atol(next_field(&p, ':')); sp->sp_expire = atol(next_field(&p, ':'));
        sp->sp_flag = 0;
        *res = sp;
        break;
    }
    fclose(f);
    return 0;
}
char *getusershell(void)
{
    static char line[256];
    if (!sh_f && !(sh_f = fopen("/etc/shells", "r"))) return 0;
    while (fgets(line, sizeof line, sh_f)) { line[strcspn(line, "\n")] = 0; if (*line && *line != '#') return line; }
    return 0;
}
void setusershell(void) { if (sh_f) rewind(sh_f); }
void endusershell(void) { if (sh_f) { fclose(sh_f); sh_f = 0; } }

/* ---- syslog, to /dev/log ---- */

static const char *log_ident;
static int log_opt, log_fac = 8, log_fd = -1;
void openlog(const char *id, int opt, int fac) { log_ident = id; log_opt = opt; if (fac) log_fac = fac; }
void closelog(void) { if (log_fd >= 0) close(log_fd); log_fd = -1; }
void vsyslog(int pri, const char *fmt, va_list ap)
{
    char msg[1024];
    int n;
#ifdef __FreeBSD__
    struct sockaddr_un { unsigned char l, f; char p[104]; } a = { 106, 1, "/var/run/log" };
#else
    struct sockaddr_un { unsigned short f; char p[108]; } a = { 1, "/dev/log" };
#endif
    if (!(pri & 0x3f8)) pri |= log_fac;
    n = snprintf(msg, sizeof msg, "<%d>%s: ", pri, log_ident ? log_ident : (__progname ? __progname : "?"));
    vsnprintf(msg + n, sizeof msg - n, fmt, ap);
    if (log_fd < 0) log_fd = socket(1, 2 | SOCK_CLOEXEC, 0);
    if (log_fd < 0 || sendto(log_fd, msg, strlen(msg), 0, (struct sockaddr *)&a, sizeof a) < 0) {
        if (log_opt & 0x20) fprintf(stderr, "%s\n", msg);   /* LOG_PERROR */
    } else if (log_opt & 0x20) fprintf(stderr, "%s\n", strchr(msg, '>') + 1);
}
void syslog(int pri, const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsyslog(pri, fmt, ap); va_end(ap); }

/* ---- networking odds and ends ---- */

struct ether_addr { unsigned char a[6]; };
struct ether_addr *ether_aton_r(const char *s, struct ether_addr *e)
{
    int i;
    for (i = 0; i < 6; i++) {
        char *end;
        unsigned long v = strtoul(s, &end, 16);
        if (end == s || v > 255 || (i < 5 && *end != ':')) return 0;
        e->a[i] = v;
        s = end + 1;
    }
    return e;
}
struct ether_addr *ether_aton(const char *s) { static struct ether_addr e; return ether_aton_r(s, &e); }
int ether_hostton(const char *h, struct ether_addr *e) { (void)h; (void)e; return -1; }
#ifndef __FreeBSD__
unsigned if_nametoindex(const char *n)
{
    struct { char name[16]; int idx; char pad[20]; } r;
    int fd = socket(2, 2 | 02000000, 0), ok;
    if (fd < 0) return 0;
    memset(&r, 0, sizeof r);
    strncpy(r.name, n, 15);
    ok = ioctl(fd, 0x8933, &r);       /* SIOCGIFINDEX */
    close(fd);
    return ok < 0 ? 0 : r.idx;
}
#else
unsigned if_nametoindex(const char *n)
{
    struct { char name[16]; unsigned short idx; char pad[14]; } r;
    int fd = socket(2, 2 | SOCK_CLOEXEC, 0), ok;
    if (fd < 0) return 0;
    memset(&r, 0, sizeof r);
    strncpy(r.name, n, 15);
    ok = ioctl(fd, 0xc0206920, &r);   /* SIOCGIFINDEX */
    close(fd);
    return ok < 0 ? 0 : r.idx;
}
#endif
#ifndef __FreeBSD__
int getifaddrs(void **a) { (void)a; errno = ENOSYS; return -1; }
#endif
#ifndef __FreeBSD__
void freeifaddrs(void *a) { (void)a; }
#endif
struct hostent *gethostbyaddr(const void *a, unsigned l, int t) { (void)a; (void)l; (void)t; h_errno = 1; return 0; }
int res_mkquery(int op, const char *d, int c, int t, const unsigned char *dt, int dl, const unsigned char *nr, unsigned char *b, int bl)
{ (void)op; (void)d; (void)c; (void)t; (void)dt; (void)dl; (void)nr; (void)b; (void)bl; errno = ENOSYS; return -1; }
int ns_initparse(const unsigned char *m, int l, void *h) { (void)m; (void)l; (void)h; errno = ENOSYS; return -1; }
int ns_parserr(void *h, int s, int n, void *r) { (void)h; (void)s; (void)n; (void)r; errno = ENOSYS; return -1; }
int ns_name_uncompress(const unsigned char *a, const unsigned char *b, const unsigned char *c, char *d, size_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }
unsigned ns_get16(const unsigned char *p) { return p[0] << 8 | p[1]; }
unsigned long ns_get32(const unsigned char *p) { return (unsigned long)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
#ifndef __FreeBSD__
char *crypt(const char *k, const char *s) { (void)k; (void)s; errno = ENOSYS; return 0; }
#endif

/* ---- what glibc's tools ask of the C library about itself ---- */

int backtrace(void **b, int n) { (void)b; (void)n; return 0; }
char **backtrace_symbols(void *const *b, int n) { (void)b; (void)n; return 0; }
void backtrace_symbols_fd(void *const *b, int n, int fd) { (void)b; (void)n; (void)fd; }
struct mallinfo { int arena, ordblks, smblks, hblks, hblkhd, usmblks, fsmblks, uordblks, fordblks, keepcost; };
struct mallinfo mallinfo(void) { struct mallinfo m; memset(&m, 0, sizeof m); return m; }
struct mallinfo mallinfo2(void) { return mallinfo(); }
int mallopt(int p, int v) { (void)p; (void)v; return 1; }
/* sqlite and jemalloc's users size their tables by it. 1 in the size's place is posix_memalign's, the block's start after it */
size_t malloc_usable_size(void *p)
{
    char *h = (char *)p - 16;
    if (!p) return 0;
    if (*(size_t *)h == 1) { char *b = *(char **)(h + 8); return b + malloc_usable_size(b) - (char *)p; }
    return *(size_t *)h - 16;
}
int __register_atfork(void (*a)(void), void (*b)(void), void (*c)(void), void *d) { (void)a; (void)b; (void)c; (void)d; return 0; }

/* ---- second round: what GNU's tools, curl, git, python and their libraries reached for ---- */

/* glibc's large-file names: on x86_64 they are the same functions */
#define ALIAS(n, t) __typeof__(t) n __attribute__((alias(#t)))
#ifndef __FreeBSD__
ALIAS(sendfile64, sendfile);
#endif
ALIAS(open64, open); ALIAS(openat64, openat); ALIAS(lseek64, lseek); ALIAS(stat64, stat); ALIAS(lstat64, lstat);
ALIAS(fstat64, fstat); ALIAS(fstatat64, fstatat); ALIAS(truncate64, truncate); ALIAS(ftruncate64, ftruncate);
ALIAS(getrlimit64, getrlimit); ALIAS(setrlimit64, setrlimit); ALIAS(readdir64, readdir); ALIAS(statfs64, statfs);
ALIAS(statvfs64, statvfs); ALIAS(fstatvfs64, fstatvfs); ALIAS(mkstemp64, mkstemp); ALIAS(pread64, pread);
ALIAS(pwrite64, pwrite); ALIAS(lockf64, lockf); ALIAS(posix_fadvise64, posix_fadvise);
ALIAS(posix_fallocate64, posix_fallocate); ALIAS(fopen64, fopen); ALIAS(freopen64, freopen); ALIAS(mmap64, mmap);
ALIAS(__getdelim, getdelim); ALIAS(__mbrlen, mbrlen); ALIAS(__xpg_basename, basename); ALIAS(__sysconf, sysconf);
int fcntl64(int fd, int cmd, ...) { va_list ap; long a; va_start(ap, cmd); a = va_arg(ap, long); va_end(ap); return fcntl(fd, cmd, a); }
int __open_2(const char *p, int f) { return open(p, f); }
int __open64_2(const char *p, int f) { return open(p, f); }
int __openat_2(int d, const char *p, int f) { return openat(d, p, f); }

/* the fortify ones the first round missed */
size_t __fread_chk(void *p, size_t pl, size_t s, size_t n, FILE *f) { (void)pl; return fread(p, s, n, f); }
void __explicit_bzero_chk(void *p, size_t n, size_t pl) { (void)pl; explicit_bzero(p, n); }
void *__memset_explicit_chk(void *p, int c, size_t n, size_t pl) { (void)pl; memset(p, c, n); __asm__ volatile("" ::: "memory"); return p; }
int __poll_chk(struct pollfd *f, unsigned long n, int t, size_t fl) { (void)fl; return poll(f, n, t); }
ssize_t __readlinkat_chk(int d, const char *p, char *b, size_t n, size_t bl) { CHK(n, bl); return readlinkat(d, p, b, n); }
size_t __strlcpy_chk(char *d, const char *s, size_t n, size_t dl) { CHK(n, dl); return strlcpy(d, s, n); }
size_t __mbstowcs_chk(int *d, const char *s, size_t n, size_t dl) { (void)dl; return mbstowcs((void *)d, s, n); }
size_t __wcrtomb_chk(char *s, int w, void *st, size_t sl) { (void)sl; return wcrtomb(s, w, st); }
void __syslog_chk(int pri, int fl, const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsyslog(pri, fmt, ap); va_end(ap); (void)fl; }
__attribute__((noreturn)) void __longjmp_chk(jmp_buf b, int v) { longjmp(b, v); }
void (*__sysv_signal(int s, void (*h)(int)))(int) { return signal(s, h); }
intmax_t __isoc23_strtoimax(const char *s, char **e, int b) { return strtoll(s, e, b); }
uintmax_t __isoc23_strtoumax(const char *s, char **e, int b) { return strtoull(s, e, b); }
long __isoc23_strtol_l(const char *s, char **e, int b, void *l) { (void)l; return strtol(s, e, b); }
double strtod_l(const char *s, char **e, void *l) { (void)l; return strtod(s, e); }

/* errors */
int strerror_r_gnu_(int e, char *b, size_t n) { snprintf(b, n, "%s", strerror(e)); return 0; }
#ifdef __FreeBSD__
int strerror_r(int e, char *b, size_t n) { return strlcpy(b, strerror(e), n) >= n ? ERANGE : 0; }
#else
char *strerror_r(int e, char *b, size_t n) { (void)b; (void)n; return strerror(e); }     /* glibc's GNU form, what its programs link */
#endif
int __xpg_strerror_r(int e, char *b, size_t n) { return strerror_r_gnu_(e, b, n); }
const char *strerrorname_np(int e) { (void)e; return 0; }
char *secure_getenv(const char *n) { return getuid() == geteuid() && getgid() == getegid() ? getenv(n) : 0; }

/* strings, the wide ones */
void *rawmemchr(const void *s, int c) { const unsigned char *p = s; while (*p != (unsigned char)c) p++; return (void *)p; }
int *wcschr(const int *s, int c) { for (; *s; s++) if (*s == c) return (int *)s; return c ? 0 : (int *)s; }
int *wcsrchr(const int *s, int c) { const int *r = 0; for (; *s; s++) if (*s == c) r = s; return c ? (int *)r : (int *)s; }
int wcsncmp(const int *a, const int *b, size_t n) { for (; n && *a && *a == *b; n--, a++, b++) {} return n ? (*a > *b) - (*a < *b) : 0; }
int *wcsncpy(int *d, const int *s, size_t n) { size_t i; for (i = 0; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
int *wmemchr(const int *s, int c, size_t n) { for (; n; n--, s++) if (*s == c) return (int *)s; return 0; }
int wmemcmp(const int *a, const int *b, size_t n) { for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1; return 0; }
int wcscoll(const int *a, const int *b) { return wcscmp((void *)a, (void *)b); }
size_t wcsxfrm(int *d, const int *s, size_t n) { size_t l = wcslen((void *)s); if (l < n) wcscpy((void *)d, (void *)s); return l; }
int *wcstok(int *s, const int *sep, int **save)
{
    if (!s) s = *save;
    while (*s && wcschr(sep, *s)) s++;
    if (!*s) { *save = s; return 0; }
    { int *t = s; while (*t && !wcschr(sep, *t)) t++; if (*t) *t++ = 0; *save = t; }
    return s;
}
size_t wcsrtombs(char *d, const int **s, size_t n, void *st)
{
    size_t k = 0;
    char b[8];
    (void)st;
    for (;;) {
        int c = **s;
        size_t l = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4, j;
        if (!c) { if (d && k < n) d[k] = 0; if (d) *s = 0; return k; }
        if (d && k + l > n) return k;
        b[0] = l == 1 ? c : l == 2 ? 0xc0 | c >> 6 : l == 3 ? 0xe0 | c >> 12 : 0xf0 | c >> 18;
        for (j = 1; j < l; j++) b[j] = 0x80 | (c >> (6 * (l - 1 - j)) & 63);
        if (d) memcpy(d + k, b, l);
        k += l; (*s)++;
    }
}
size_t wcsftime(int *s, size_t n, const int *f, const struct tm *t)
{
    char nf[256], out[512];
    size_t i, l;
    for (i = 0; f[i] && i < sizeof nf - 1; i++) nf[i] = f[i] < 128 ? f[i] : '?';
    nf[i] = 0;
    l = strftime(out, sizeof out, nf, t);
    if (l >= n) return 0;
    for (i = 0; i <= l; i++) s[i] = (unsigned char)out[i];
    return l;
}
long __isoc23_wcstol(const int *s, int **e, int b) { char n[64]; size_t i; char *ne; long v; for (i = 0; i < 63 && s[i] && s[i] < 128; i++) n[i] = s[i]; n[i] = 0; v = strtol(n, &ne, b); if (e) *e = (int *)s + (ne - n); return v; }
int iswblank(int c) { return c == ' ' || c == '\t'; }
int iswgraph(int c) { return iswprint(c) && c != ' '; }
int iswxdigit(int c) { return c < 128 && isxdigit(c); }
static const char *const wct_names[] = { "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit", 0 };
unsigned long wctype(const char *n) { int i; for (i = 0; wct_names[i]; i++) if (!strcmp(n, wct_names[i])) return i + 1; return 0; }
int iswctype(int c, unsigned long t)
{
    switch (t) {
    case 1: return iswalnum(c); case 2: return iswalpha(c); case 3: return iswblank(c); case 4: return iswcntrl(c);
    case 5: return iswdigit(c); case 6: return iswgraph(c); case 7: return iswlower(c); case 8: return iswprint(c);
    case 9: return iswpunct(c); case 10: return iswspace(c); case 11: return iswupper(c); case 12: return iswxdigit(c);
    }
    return 0;
}
size_t c32rtomb(char *s, unsigned c, void *st) { return wcrtomb(s, c, st); }
size_t c16rtomb(char *s, unsigned short c, void *st) { return wcrtomb(s, c, st); }
size_t mbrtoc32(unsigned *c, const char *s, size_t n, void *st) { int w; size_t r = mbrtowc((void *)&w, s, n, st); if (c && r < (size_t)-2) *c = w; return r; }
int rpmatch(const char *r) { return *r == 'y' || *r == 'Y' ? 1 : *r == 'n' || *r == 'N' ? 0 : -1; }
size_t confstr(int name, char *b, size_t n) { const char *v = name == 0 ? "/bin:/usr/bin" : ""; if (b && n) snprintf(b, n, "%s", v); return strlen(v) + 1; }
char *dcngettext(const char *d, const char *a, const char *b, unsigned long n, int c) { (void)d; (void)c; return (char *)(n == 1 ? a : b); }
void *duplocale(void *l) { return l; }
char *nl_langinfo_l(int i, void *l) { (void)l; return nl_langinfo(i); }

/* the thin system calls */
#ifndef __FreeBSD__
int statx(int d, const char *p, int f, unsigned m, void *b) { SC(332, d, (long)p, f, m, (long)b, 0); }
ssize_t splice(int a, void *ao, int b, void *bo, size_t n, unsigned f) { SC(275, a, (long)ao, b, (long)bo, n, f); }
int sync_file_range(int fd, off_t o, off_t n, unsigned f) { SC(277, fd, o, n, f, 0, 0); }
int fallocate(int fd, int m, off_t o, off_t n) { SC(285, fd, m, o, n, 0, 0); }
int memfd_create(const char *n, unsigned f) { SC(319, (long)n, f, 0, 0, 0, 0); }
int mincore(void *a, size_t n, unsigned char *v) { SC(27, (long)a, n, (long)v, 0, 0, 0); }
int renameat2(int a, const char *b, int c, const char *d, unsigned f) { SC(316, a, (long)b, c, (long)d, f, 0); }
int close_range(unsigned a, unsigned b, int f) { SC(436, a, b, f, 0, 0, 0); }
void closefrom(int fd) { if (sys6(436, fd, ~0U, 0, 0, 0, 0) < 0) { int i; for (i = fd; i < 1024; i++) close(i); } }
int getentropy(void *b, size_t n) { if (n > 256) { errno = EIO; return -1; } return getrandom(b, n, 0) == (ssize_t)n ? 0 : -1; }
int eventfd(unsigned v, int f) { SC(290, v, f, 0, 0, 0, 0); }
int eventfd_read(int fd, uint64_t *v) { return read(fd, v, 8) == 8 ? 0 : -1; }
int eventfd_write(int fd, uint64_t v) { return write(fd, &v, 8) == 8 ? 0 : -1; }
int timerfd_create(int c, int f) { SC(283, c, f, 0, 0, 0, 0); }
int timerfd_settime(int fd, int f, const void *n, void *o) { SC(286, fd, f, (long)n, (long)o, 0, 0); }
int timerfd_gettime(int fd, void *c) { SC(287, fd, (long)c, 0, 0, 0, 0); }
int waitid(int t, int id, void *info, int o) { SC(247, t, id, (long)info, o, 0, 0); }
int setfsuid(unsigned u) { return sys6(122, u, 0, 0, 0, 0, 0); }
int setfsgid(unsigned g) { return sys6(123, g, 0, 0, 0, 0, 0); }
ssize_t process_vm_readv(int p, const void *l, unsigned long ln, const void *r, unsigned long rn, unsigned long f) { SC(310, p, (long)l, ln, (long)r, rn, f); }
ssize_t process_vm_writev(int p, const void *l, unsigned long ln, const void *r, unsigned long rn, unsigned long f) { SC(311, p, (long)l, ln, (long)r, rn, f); }
ssize_t preadv64(int fd, const void *v, int n, off_t o) { SC(295, fd, (long)v, n, o, 0, 0); }
ssize_t pwritev64(int fd, const void *v, int n, off_t o) { SC(296, fd, (long)v, n, o, 0, 0); }
ssize_t preadv64v2(int fd, const void *v, int n, off_t o, int f) { SC(327, fd, (long)v, n, o, 0, f); }
ssize_t pwritev64v2(int fd, const void *v, int n, off_t o, int f) { SC(328, fd, (long)v, n, o, 0, f); }
int sendmmsg(int fd, void *v, unsigned n, int f) { SC(307, fd, (long)v, n, f, 0, 0); }
int recvmmsg(int fd, void *v, unsigned n, int f, void *t) { SC(299, fd, (long)v, n, f, (long)t, 0); }
int fexecve(int fd, char *const a[], char *const e[]) { SC(322, fd, (long)"", (long)a, (long)e, 0x1000, 0); }
int getdtablesize(void) { struct rlimit r; return getrlimit(7, &r) ? 1024 : (int)r.rlim_cur; }
int get_nprocs_conf(void) { return sysconf(83); }
int getloadavg(double *l, int n)
{
    char b[64];
    int fd = open("/proc/loadavg", O_RDONLY), k;
    ssize_t r;
    if (fd < 0) return -1;
    r = read(fd, b, sizeof b - 1); close(fd);
    if (r <= 0) return -1;
    b[r] = 0;
    { char *p = b; for (k = 0; k < n && k < 3; k++) l[k] = strtod(p, &p); }
    return k;
}
int eaccess(const char *p, int m) { return faccessat(-100, p, m, 0x200); }
int euidaccess(const char *p, int m) { return eaccess(p, m); }
int sigwaitinfo(const void *s, void *i) { return sigtimedwait(s, i, 0); }
int sigwait(const void *s, int *sig) { int r = sigtimedwait(s, 0, 0); if (r < 0) return errno; *sig = r; return 0; }

/* extended attributes */
ssize_t getxattr(const char *p, const char *n, void *v, size_t s) { SC(191, (long)p, (long)n, (long)v, s, 0, 0); }
ssize_t lgetxattr(const char *p, const char *n, void *v, size_t s) { SC(192, (long)p, (long)n, (long)v, s, 0, 0); }
ssize_t fgetxattr(int fd, const char *n, void *v, size_t s) { SC(193, fd, (long)n, (long)v, s, 0, 0); }
int setxattr(const char *p, const char *n, const void *v, size_t s, int f) { SC(188, (long)p, (long)n, (long)v, s, f, 0); }
int lsetxattr(const char *p, const char *n, const void *v, size_t s, int f) { SC(189, (long)p, (long)n, (long)v, s, f, 0); }
int fsetxattr(int fd, const char *n, const void *v, size_t s, int f) { SC(190, fd, (long)n, (long)v, s, f, 0); }
ssize_t listxattr(const char *p, char *l, size_t s) { SC(194, (long)p, (long)l, s, 0, 0, 0); }
ssize_t llistxattr(const char *p, char *l, size_t s) { SC(195, (long)p, (long)l, s, 0, 0, 0); }
ssize_t flistxattr(int fd, char *l, size_t s) { SC(196, fd, (long)l, s, 0, 0, 0); }
int removexattr(const char *p, const char *n) { SC(197, (long)p, (long)n, 0, 0, 0, 0); }
int lremovexattr(const char *p, const char *n) { SC(198, (long)p, (long)n, 0, 0, 0, 0); }
int fremovexattr(int fd, const char *n) { SC(199, fd, (long)n, 0, 0, 0, 0); }

/* scheduling */
int sched_setaffinity(int p, size_t n, const void *m) { SC(203, p, n, (long)m, 0, 0, 0); }
int sched_getscheduler(int p) { SC(145, p, 0, 0, 0, 0, 0); }
int sched_setscheduler(int p, int pol, const void *sp) { SC(144, p, pol, (long)sp, 0, 0, 0); }
int sched_getparam(int p, void *sp) { SC(143, p, (long)sp, 0, 0, 0, 0); }
int sched_setparam(int p, const void *sp) { SC(142, p, (long)sp, 0, 0, 0, 0); }
int sched_get_priority_max(int p) { SC(146, p, 0, 0, 0, 0, 0); }
int sched_get_priority_min(int p) { SC(147, p, 0, 0, 0, 0, 0); }
int sched_rr_get_interval(int p, struct timespec *t) { SC(148, p, (long)t, 0, 0, 0, 0); }
#else
int closefrom_(int fd) { return fail(sys3(575, fd, ~0U, 0)); }
void closefrom(int fd) { closefrom_(fd); }
int close_range(unsigned a, unsigned b, int f) { SC(575, a, b, f, 0, 0, 0); }
int getentropy(void *b, size_t n) { if (n > 256) { errno = EINVAL; return -1; } return getrandom(b, n, 0) == (ssize_t)n ? 0 : -1; }
int getdtablesize(void) { SC(89, 0, 0, 0, 0, 0, 0); }
int get_nprocs_conf(void) { return get_nprocs(); }
int getloadavg(double *l, int n)
{
    static const int mib[2] = { 2, 2 };   /* vm.loadavg */
    struct { unsigned ld[3]; long scale; } la;
    size_t sz = sizeof la;
    int k;
    if (sys6(SYS___sysctl, (long)mib, 2, (long)&la, (long)&sz, 0, 0) < 0 || !la.scale) return -1;
    for (k = 0; k < n && k < 3; k++) l[k] = (double)la.ld[k] / la.scale;
    return k;
}
int eaccess(const char *p, int m) { SC(376, (long)p, m, 0, 0, 0, 0); }
int euidaccess(const char *p, int m) { return eaccess(p, m); }
int sigtimedwait(const void *set, void *info, const struct timespec *t) { SC(345, (long)set, (long)info, (long)t, 0, 0, 0); }
int sigwaitinfo(const void *s, void *i) { SC(346, (long)s, (long)i, 0, 0, 0, 0); }
int sigwait(const void *s, int *sig) { long r = sys2(429, s, sig); return r < 0 ? -r : 0; }
int mincore(void *a, size_t n, unsigned char *v) { SC(78, (long)a, n, (long)v, 0, 0, 0); }
int fexecve(int fd, char *const a[], char *const e[]) { SC(492, fd, (long)a, (long)e, 0, 0, 0); }
int getresuid(uid_t *r, uid_t *e, uid_t *s) { SC(360, (long)r, (long)e, (long)s, 0, 0, 0); }
int getresgid(gid_t *r, gid_t *e, gid_t *s) { SC(361, (long)r, (long)e, (long)s, 0, 0, 0); }
int sched_setparam(int p, const void *sp) { SC(327, p, (long)sp, 0, 0, 0, 0); }
int sched_getparam(int p, void *sp) { SC(328, p, (long)sp, 0, 0, 0, 0); }
int sched_setscheduler(int p, int pol, const void *sp) { SC(329, p, pol, (long)sp, 0, 0, 0); }
int sched_getscheduler(int p) { SC(330, p, 0, 0, 0, 0, 0); }
int sched_get_priority_max(int p) { SC(332, p, 0, 0, 0, 0, 0); }
int sched_get_priority_min(int p) { SC(333, p, 0, 0, 0, 0, 0); }
int sched_rr_get_interval(int p, struct timespec *t) { SC(334, p, (long)t, 0, 0, 0, 0); }
int sched_setaffinity(int p, size_t n, const void *m) { SC(488, 3, 2, p ? p : -1, n, (long)m, 0); }
#endif
int __sched_cpucount(size_t n, const unsigned long *m) { int c = 0; size_t i; for (i = 0; i < n / sizeof *m; i++) c += __builtin_popcountl(m[i]); return c; }
void *__sched_cpualloc(size_t n) { return calloc(1, (n + 63) / 64 * 8); }
void __sched_cpufree(void *p) { free(p); }

/* passwd and group, the reentrant forms: the plain ones, copied into the caller's buffer */
static int copy_pw(struct passwd *src, struct passwd *pw, char *b, size_t n, struct passwd **res)
{
    char **f[5] = { &pw->pw_name, &pw->pw_passwd, &pw->pw_gecos, &pw->pw_dir, &pw->pw_shell };
    const char *v[5];
    size_t k = 0, i;
    *res = 0;
    if (!src) return 0;
    *pw = *src;
    v[0] = src->pw_name; v[1] = src->pw_passwd; v[2] = src->pw_gecos; v[3] = src->pw_dir; v[4] = src->pw_shell;
    for (i = 0; i < 5; i++) {
        size_t l = strlen(v[i] ? v[i] : "") + 1;
        if (k + l > n) return ERANGE;
        memcpy(b + k, v[i] ? v[i] : "", l);
        *f[i] = b + k;
        k += l;
    }
    *res = pw;
    return 0;
}
int getpwnam_r(const char *n, struct passwd *pw, char *b, size_t s, struct passwd **r) { return copy_pw(getpwnam(n), pw, b, s, r); }
int getpwuid_r(uid_t u, struct passwd *pw, char *b, size_t s, struct passwd **r) { return copy_pw(getpwuid(u), pw, b, s, r); }
int getgrnam_r(const char *n, struct group *g, char *b, size_t s, struct group **r)
{
    struct group *src = getgrnam(n);
    size_t k = 0, l, i, nm = 0;
    char **mem;
    *r = 0;
    if (!src) return 0;
    while (src->gr_mem && src->gr_mem[nm]) nm++;
    k = (nm + 1) * sizeof(char *);
    if (k > s) return ERANGE;
    mem = (char **)b;
    *g = *src;
    for (i = 0; i < nm; i++) { l = strlen(src->gr_mem[i]) + 1; if (k + l > s) return ERANGE; memcpy(b + k, src->gr_mem[i], l); mem[i] = b + k; k += l; }
    mem[nm] = 0;
    l = strlen(src->gr_name) + 1;
    if (k + l > s) return ERANGE;
    memcpy(b + k, src->gr_name, l); g->gr_name = b + k;
    g->gr_mem = mem;
    *r = g;
    return 0;
}
void setgrent(void) { if (gr_f) rewind(gr_f); }
struct group *getgrent(void) { return gr_next(); }

/* utmpx: nobody is logged in, as far as this libc can tell */
#ifndef __FreeBSD__
void setutxent(void) {}
#endif
#ifndef __FreeBSD__
void endutxent(void) {}
#endif
#ifndef __FreeBSD__
void *getutxent(void) { return 0; }
#endif

/* the network databases: none */
void sethostent(int s) { (void)s; } void endhostent(void) {} void *gethostent(void) { return 0; }
void setnetent(int s) { (void)s; } void endnetent(void) {} void *getnetent(void) { return 0; }
void *getnetbyname(const char *n) { (void)n; return 0; } void *getnetbyaddr(uint32_t a, int t) { (void)a; (void)t; return 0; }
void setprotoent(int s) { (void)s; } void endprotoent(void) {} void *getprotoent(void) { return 0; }
void setservent(int s) { (void)s; } void endservent(void) {} void *getservent(void) { return 0; }
struct protoent_ { char *p_name; char **p_aliases; int p_proto; };
static char *no_alias[1];
static struct protoent_ protos[] = { { "ip", no_alias, 0 }, { "icmp", no_alias, 1 }, { "tcp", no_alias, 6 }, { "udp", no_alias, 17 }, { "ipv6", no_alias, 41 }, { "icmpv6", no_alias, 58 } };
void *getprotobyname(const char *n) { size_t i; for (i = 0; i < sizeof protos / sizeof *protos; i++) if (!strcmp(protos[i].p_name, n)) return &protos[i]; return 0; }
void *getprotobynumber(int p) { size_t i; for (i = 0; i < sizeof protos / sizeof *protos; i++) if (protos[i].p_proto == p) return &protos[i]; return 0; }
#ifndef __FreeBSD__
void *getservbyport(int p, const char *pr) { (void)p; (void)pr; return 0; }
#endif
#ifndef __FreeBSD__
char *if_indextoname(unsigned i, char *n)
{
    struct { char name[16]; int idx; char pad[20]; } r;
    int fd = socket(2, 2 | 02000000, 0), ok;
    if (fd < 0) return 0;
    memset(&r, 0, sizeof r); r.idx = i;
    ok = ioctl(fd, 0x8910, &r);          /* SIOCGIFNAME */
    close(fd);
    if (ok < 0) return 0;
    memcpy(n, r.name, 16);
    return n;
}
#else
char *if_indextoname(unsigned i, char *n) { (void)i; (void)n; errno = ENXIO; return 0; }
#endif
#ifndef __FreeBSD__
void *if_nameindex(void) { errno = ENOSYS; return 0; }
#endif
#ifndef __FreeBSD__
void if_freenameindex(void *p) { (void)p; }
#endif
unsigned long inet_lnaof(unsigned long a) { (void)a; return 0; }
unsigned long inet_netof(unsigned long a) { (void)a; return 0; }
unsigned long inet_makeaddr(unsigned long n, unsigned long h) { return n | h; }

/* the resolver state: res_init and friends answer, the queries are not done this way */
char __res_state_buf[568];
void *__res_state(void) { return __res_state_buf; }
int __res_init(void) { return 0; }
int __res_ninit(void *s) { (void)s; return 0; }
void __res_nclose(void *s) { (void)s; }
#ifndef __FreeBSD__
int res_query(const char *d, int c, int t, unsigned char *a, int al) { (void)d; (void)c; (void)t; (void)a; (void)al; h_errno = 3; return -1; }
#endif
#ifndef __FreeBSD__
int res_nsearch(void *s, const char *d, int c, int t, unsigned char *a, int al) { (void)s; return res_query(d, c, t, a, al); }
#endif
#ifndef __FreeBSD__
int dn_expand(const unsigned char *m, const unsigned char *e, const unsigned char *c, char *d, int l) { (void)m; (void)e; (void)c; (void)d; (void)l; return -1; }
#endif

/* semaphores, on a futex */
static long futex(volatile int *a, int op, int v, const struct timespec *t, int v3);
#ifdef __FreeBSD__
typedef struct { volatile int v; int pad[3]; } sem_t_;        /* FreeBSD's sem_t is 16 bytes */
#else
typedef struct { volatile int v; int pad[7]; } sem_t_;
#endif
int sem_init(sem_t_ *s, int sh, unsigned v) { (void)sh; s->v = v; return 0; }
int sem_destroy(sem_t_ *s) { (void)s; return 0; }
int sem_getvalue(sem_t_ *s, int *v) { *v = s->v; return 0; }
int sem_post(sem_t_ *s) { __atomic_fetch_add(&s->v, 1, __ATOMIC_SEQ_CST); futex(&s->v, 1, 1, 0, 0); return 0; }
int sem_trywait(sem_t_ *s) { int v = s->v; while (v > 0) { if (__atomic_compare_exchange_n(&s->v, &v, v - 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return 0; } errno = EAGAIN; return -1; }
int sem_timedwait(sem_t_ *s, const struct timespec *t)
{
    while (sem_trywait(s)) {
        long r = t ? futex(&s->v, 9 | 256, 0, t, ~0U) : futex(&s->v, 0, 0, 0, 0);   /* FUTEX_WAIT_BITSET, absolute CLOCK_REALTIME */
        if (r == -ETIMEDOUT) { errno = ETIMEDOUT; return -1; }
    }
    return 0;
}
int sem_wait(sem_t_ *s) { return sem_timedwait(s, 0); }
int sem_clockwait(sem_t_ *s, int c, const struct timespec *t) { (void)c; return sem_timedwait(s, t); }

/* pthread attributes and names: one thread, so they keep what they are told */
int pthread_attr_setscope(void *a, int s) { (void)a; (void)s; return 0; }
#ifdef __FreeBSD__
int pthread_attr_init(void *a);
int pthread_getattr_np(unsigned long t, void *a) { (void)t; return pthread_attr_init(a); }
#else
int pthread_getattr_np(unsigned long t, void *a) { (void)t; (void)a; return 0; }
#endif
int pthread_rwlockattr_setkind_np(void *a, int k) { (void)a; (void)k; return 0; }
int pthread_getcpuclockid(unsigned long t, int *c) { (void)t; *c = 2; return 0; }
#ifdef __FreeBSD__
int pthread_setname_np(unsigned long t, const char *n) { long r = sys2(464, ((long *)(t + 0x200))[0], n); return r < 0 ? -r : 0; }   /* thr_set_name */
void pthread_set_name_np(unsigned long t, const char *n) { pthread_setname_np(t, n); }
int pthread_getname_np(unsigned long t, char *n, size_t l) { (void)t; if (l) *n = 0; return 0; }
void pthread_get_name_np(unsigned long t, char *n, size_t l) { pthread_getname_np(t, n, l); }
#else
int pthread_setname_np(unsigned long t, const char *n) { (void)t; return prctl(15, (unsigned long)n, 0, 0, 0) ? errno : 0; }
int pthread_getname_np(unsigned long t, char *n, size_t l) { char b[16]; (void)t; if (prctl(16, (unsigned long)b, 0, 0, 0)) return errno; snprintf(n, l, "%s", b); return 0; }
#endif
void __pthread_register_cancel(void *b) { (void)b; }
void __pthread_unregister_cancel(void *b) { (void)b; }

/* posix_spawn: fork, the file actions, exec. FreeBSD's two types are pointers, so there P() is what they point at */
#ifdef __FreeBSD__
#define SPAWN_SIGDEF 0x10
#define SPAWN_SIGMASK 0x20
#define P(x) (*(x))
#define SPAWN_NEW(x) ((*(x) = calloc(1, sizeof **(x))) ? 0 : ENOMEM)
#define SPAWN_FREE(x) (free(*(x)), *(x) = 0)
#else
#define SPAWN_SIGDEF 4
#define SPAWN_SIGMASK 8
#define P(x) (x)
#define SPAWN_NEW(x) (memset(x, 0, sizeof *(x)), 0)
#define SPAWN_FREE(x) ((void)0)
#endif
typedef struct { int n; struct sa_ { int op, fd, nfd, flags; mode_t mode; char *path; } *a; } spawn_fa_;
typedef struct { short flags; int pgrp; sigset_t def, mask; } spawn_at_;
#ifdef __FreeBSD__
typedef spawn_fa_ *spawn_fa;
typedef spawn_at_ *spawn_at;
#else
typedef spawn_fa_ spawn_fa;
typedef spawn_at_ spawn_at;
#endif
int posix_spawn_file_actions_init(spawn_fa *f) { return SPAWN_NEW(f); }
int posix_spawn_file_actions_destroy(spawn_fa *x) { spawn_fa_ *f = P(x); int i; for (i = 0; i < f->n; i++) free(f->a[i].path); free(f->a); SPAWN_FREE(x); return 0; }
static int fa_add(spawn_fa *x, int op, int fd, int nfd, const char *p, int fl, mode_t m)
{
    spawn_fa_ *f = P(x);
    f->a = realloc(f->a, (f->n + 1) * sizeof *f->a);
    f->a[f->n].op = op; f->a[f->n].fd = fd; f->a[f->n].nfd = nfd; f->a[f->n].flags = fl; f->a[f->n].mode = m; f->a[f->n].path = p ? strdup(p) : 0;
    f->n++;
    return 0;
}
int posix_spawn_file_actions_addclose(spawn_fa *f, int fd) { return fa_add(f, 0, fd, 0, 0, 0, 0); }
int posix_spawn_file_actions_adddup2(spawn_fa *f, int fd, int nfd) { return fa_add(f, 1, fd, nfd, 0, 0, 0); }
int posix_spawn_file_actions_addopen(spawn_fa *f, int fd, const char *p, int fl, mode_t m) { return fa_add(f, 2, fd, 0, p, fl, m); }
int posix_spawn_file_actions_addclosefrom_np(spawn_fa *f, int fd) { return fa_add(f, 3, fd, 0, 0, 0, 0); }
int posix_spawnattr_init(spawn_at *a) { return SPAWN_NEW(a); }
int posix_spawnattr_destroy(spawn_at *a) { SPAWN_FREE(a); return 0; }
int posix_spawnattr_setflags(spawn_at *a, short f) { P(a)->flags = f; return 0; }
int posix_spawnattr_setpgroup(spawn_at *a, int p) { P(a)->pgrp = p; return 0; }
int posix_spawnattr_setsigmask(spawn_at *a, const sigset_t *m) { P(a)->mask = *m; return 0; }
int posix_spawnattr_setsigdefault(spawn_at *a, const sigset_t *m) { P(a)->def = *m; return 0; }
int posix_spawnattr_setschedparam(spawn_at *a, const void *p) { (void)a; (void)p; return 0; }
int posix_spawnattr_setschedpolicy(spawn_at *a, int p) { (void)a; (void)p; return 0; }
static int spawn_(pid_t *pid, const char *path, const spawn_fa *fx, const spawn_at *ax, char *const av[], char *const ev[], int search)
{
    const spawn_fa_ *fa = fx ? P(fx) : 0;
    const spawn_at_ *at = ax ? P(ax) : 0;
    int pfd[2], err = 0;
    pid_t p;
    if (pipe2(pfd, O_CLOEXEC)) return errno;
    p = fork();
    if (p < 0) { close(pfd[0]); close(pfd[1]); return errno; }
    if (!p) {
        int i;
        close(pfd[0]);
        if (at) {
            if (at->flags & 1) { setegid(getgid()); seteuid(getuid()); }      /* POSIX_SPAWN_RESETIDS */
            if (at->flags & 2) setpgid(0, at->pgrp);                          /* POSIX_SPAWN_SETPGROUP */
            if (at->flags & SPAWN_SIGDEF) for (i = 1; i < 65; i++) if (sigismember(&at->def, i)) signal(i, SIG_DFL);
            if (at->flags & SPAWN_SIGMASK) sigprocmask(SIG_SETMASK, &at->mask, 0);
        }
        for (i = 0; fa && i < fa->n; i++) {
            struct sa_ *a = &fa->a[i];
            int r = 0;
            if (a->op == 0) r = close(a->fd);
            else if (a->op == 1) r = a->fd == a->nfd ? fcntl(a->fd, F_SETFD, 0) : dup2(a->fd, a->nfd);
            else if (a->op == 2) { int fd = open(a->path, a->flags, a->mode); if (fd < 0) r = -1; else if (fd != a->fd) { r = dup2(fd, a->fd); close(fd); } }
            else if (a->op == 3) closefrom(a->fd);
            else if (a->op == 4) r = chdir(a->path);
            else if (a->op == 5) r = fchdir(a->fd);
            if (r < 0) goto fail;
        }
        if (search) execvpe(path, av, ev); else execve(path, av, ev);
    fail:
        err = errno;
        write(pfd[1], &err, sizeof err);
        _exit(127);
    }
    close(pfd[1]);
    if (read(pfd[0], &err, sizeof err) != sizeof err) err = 0;
    close(pfd[0]);
    if (err) { waitpid(p, 0, 0); return err; }
    if (pid) *pid = p;
    return 0;
}
int posix_spawn(pid_t *pid, const char *p, const spawn_fa *fa, const spawn_at *at, char *const av[], char *const ev[]) { return spawn_(pid, p, fa, at, av, ev, 0); }
int posix_spawnp(pid_t *pid, const char *p, const spawn_fa *fa, const spawn_at *at, char *const av[], char *const ev[]) { return spawn_(pid, p, fa, at, av, ev, 1); }
#undef P

/* math: what libm had that c.h did not */
double exp10(double x) { return pow(10, x); }
double significand(double x) { int e; return frexp(x, &e) * 2; }
double drem(double x, double y) { return remainder(x, y); }
double scalb(double x, double e) { return ldexp(x, (int)e); }
double gamma(double x) { return lgamma(x); }
double lgamma_r(double x, int *s) { *s = 1; return lgamma(x); }
long double frexpl(long double x, int *e) { return frexp(x, e); }
double nexttoward(double x, long double y) { return nextafter(x, y); }
void sincos(double x, double *s, double *c) { *s = sin(x); *c = cos(x); }
void sincosf(float x, float *s, float *c) { *s = sinf(x); *c = cosf(x); }

/* pseudo terminals */
#ifndef __FreeBSD__
int ptsname_r(int fd, char *b, size_t n) { unsigned p; if (ioctl(fd, 0x80045430, &p)) return errno; snprintf(b, n, "/dev/pts/%u", p); return 0; }
int login_tty(int fd)
{
    setsid();
    if (ioctl(fd, 0x540e, 0)) return -1;      /* TIOCSCTTY */
    dup2(fd, 0); dup2(fd, 1); dup2(fd, 2);
    if (fd > 2) close(fd);
    return 0;
}
int openpty(int *m, int *s, char *name, const void *t, const void *w)
{
    char n[64];
    int mfd = open("/dev/ptmx", O_RDWR | O_NOCTTY), z = 0;
    if (mfd < 0) return -1;
    if (ioctl(mfd, 0x40045431, &z) || ptsname_r(mfd, n, sizeof n)) { close(mfd); return -1; }   /* TIOCSPTLCK 0 */
    if ((*s = open(n, O_RDWR | O_NOCTTY)) < 0) { close(mfd); return -1; }
    if (t) tcsetattr(*s, 0, t);
    if (w) ioctl(*s, 0x5414, (void *)w);
    if (name) strcpy(name, n);
    *m = mfd;
    return 0;
}
#else
int ptsname_r(int fd, char *b, size_t n) { char *p = ptsname(fd); if (!p) return errno; snprintf(b, n, "%s", p); return 0; }
int login_tty(int fd)
{
    setsid();
    if (ioctl(fd, 0x20007461, 0)) return -1;  /* TIOCSCTTY */
    dup2(fd, 0); dup2(fd, 1); dup2(fd, 2);
    if (fd > 2) close(fd);
    return 0;
}
int openpty(int *m, int *s, char *name, const void *t, const void *w)
{
    char n[64];
    int mfd = posix_openpt(O_RDWR | O_NOCTTY);
    if (mfd < 0) return -1;
    if (grantpt(mfd) || unlockpt(mfd) || ptsname_r(mfd, n, sizeof n)) { close(mfd); return -1; }
    if ((*s = open(n, O_RDWR | O_NOCTTY)) < 0) { close(mfd); return -1; }
    if (t) tcsetattr(*s, 0, (void *)t);
    if (w) ioctl(*s, 0x80087467, (void *)w);  /* TIOCSWINSZ */
    if (name) strcpy(name, n);
    *m = mfd;
    return 0;
}
#endif
int forkpty(int *m, char *name, const void *t, const void *w)
{
    int s;
    pid_t p;
    if (openpty(m, &s, name, t, w)) return -1;
    p = fork();
    if (!p) { close(*m); login_tty(s); return 0; }
    close(s);
    return p;
}

/* search trees: a plain unbalanced binary tree */
struct tnode_ { const void *key; struct tnode_ *l, *r; };
void *tsearch(const void *k, void **root, int (*cmp)(const void *, const void *))
{
    struct tnode_ **p = (struct tnode_ **)root;
    while (*p) { int c = cmp(k, (*p)->key); if (!c) return *p; p = c < 0 ? &(*p)->l : &(*p)->r; }
    *p = calloc(1, sizeof **p);
    if (*p) (*p)->key = k;
    return *p;
}
void *tfind(const void *k, void *const *root, int (*cmp)(const void *, const void *))
{
    struct tnode_ *const *p = (struct tnode_ *const *)root;
    while (*p) { int c = cmp(k, (*p)->key); if (!c) return *p; p = c < 0 ? &(*p)->l : &(*p)->r; }
    return 0;
}
void *tdelete(const void *k, void **root, int (*cmp)(const void *, const void *))
{
    struct tnode_ **p = (struct tnode_ **)root, *parent = (struct tnode_ *)root, *d, **q;
    while (*p) { int c = cmp(k, (*p)->key); if (!c) break; parent = *p; p = c < 0 ? &(*p)->l : &(*p)->r; }
    if (!*p) return 0;
    d = *p;
    if (!d->l) *p = d->r;
    else if (!d->r) *p = d->l;
    else { for (q = &d->r; (*q)->l; q = &(*q)->l) {} { struct tnode_ *m = *q; *q = m->r; m->l = d->l; m->r = d->r; *p = m; } }
    free(d);
    return parent;
}
static void twalk_(const struct tnode_ *n, void (*a)(const void *, int, int), int depth)
{
    if (!n) return;
    if (!n->l && !n->r) { a(n, 3, depth); return; }
    a(n, 0, depth); twalk_(n->l, a, depth + 1); a(n, 1, depth); twalk_(n->r, a, depth + 1); a(n, 2, depth);
}
void twalk(const void *root, void (*a)(const void *, int, int)) { twalk_(root, a, 0); }

/* iconv: only UTF-8 to UTF-8 (and ASCII), anything else says it cannot */
void *iconv_open(const char *to, const char *from)
{
    int ok = (!strcasecmp(to, "UTF-8") || !strcasecmp(to, "ASCII")) && (!strcasecmp(from, "UTF-8") || !strcasecmp(from, "ASCII"));
    if (!ok) { errno = EINVAL; return (void *)-1; }
    return (void *)1;
}
size_t iconv(void *cd, char **in, size_t *inl, char **out, size_t *outl)
{
    (void)cd;
    if (!in || !*in) return 0;
    while (*inl) { if (!*outl) { errno = E2BIG; return (size_t)-1; } *(*out)++ = *(*in)++; (*inl)--; (*outl)--; }
    return 0;
}
int iconv_close(void *cd) { (void)cd; return 0; }
void mtrace(void) {}
int dladdr1(const void *a, Dl_info *i, void **e, int f) { (void)e; (void)f; return dladdr(a, i); }
void *_dl_find_object(void *pc, void *r) { (void)pc; (void)r; return (void *)-1; }
