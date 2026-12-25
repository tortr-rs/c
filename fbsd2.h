/* more of FreeBSD's libc, libthr and libm for the desktop's programs: what is a system call or two, or math on what
 * c.h has. The long double ones go through double where x87 has no instruction for them */

#undef SC
#define SC(n, nr) long n(long a, long b, long c, long d, long e, long f) { return fail(sys6(nr, a, b, c, d, e, f)); }

/* ---- kqueue, timerfd, inotify, shared memory, System V ipc ---- */

int kqueue(void) { return fail(sys0(362)); }
int kqueuex(unsigned fl) { return fail(sys1(583, fl)); }
int kqueue1(int fl) { return kqueuex(fl & O_CLOEXEC ? 1 : 0); }
SC(kevent, 560) SC(timerfd_create, 585) SC(timerfd_gettime, 586) SC(timerfd_settime, 587) SC(inotify_rm_watch, 594)
int inotify_init1(int fl) { return fail(sys3(577, 2, &fl, sizeof fl)); }        /* __specialfd(SPECIALFD_INOTIFY) */
int inotify_init(void) { return inotify_init1(0); }
int inotify_add_watch(int fd, const char *p, unsigned m) { return fail(sys4(593, fd, -100, p, m)); }
int __sys_shm_open2(const char *p, int fl, mode_t m, int sfl, const char *n) { return fail(sys5(571, p, fl, m, sfl, n)); }
int shm_open(const char *p, int fl, mode_t m) { return __sys_shm_open2(p, fl | O_CLOEXEC, m, 0, 0); }
int memfd_create(const char *name, unsigned fl)
{
    char n[256];
    if (fl & ~0xfc000007u) { errno = EINVAL; return -1; }
    snprintf(n, sizeof n, "memfd:%s", name);
    /* SHM_ANON; SHM_ALLOW_SEALING 1, SHM_GROW_ON_WRITE 2 */
    return __sys_shm_open2((const char *)1, O_RDWR | (fl & 1 ? O_CLOEXEC : 0), 0, 2 | (fl & 2 ? 1 : 0), n);
}
SC(shm_unlink, 483) SC(shm_rename, 572) SC(shmget, 231) SC(shmat, 228) SC(shmdt, 230) SC(shmctl, 512)
SC(semget, 221) SC(semop, 222) SC(msgget, 225) SC(msgsnd, 226) SC(msgrcv, 227) SC(msgctl, 511)
int semctl(int id, int n, int cmd, ...) { va_list ap; long u; va_start(ap, cmd); u = va_arg(ap, long); va_end(ap); return fail(sys4(510, id, n, cmd, &u)); }
int ftok(const char *p, int id)
{
    struct stat st;
    if (stat(p, &st) < 0) return -1;
    return (int)((unsigned)id << 24 | (st.st_dev & 0xff) << 16 | (st.st_ino & 0xffff));
}

/* ---- the rest of the system calls ---- */

SC(mlockall, 324) SC(munlockall, 325) SC(preadv, 289) SC(pwritev, 290) SC(extattr_delete_fd, 373) SC(extattr_delete_file, 358)
SC(kenv, 390) SC(minherit, 250) SC(uuidgen, 392) SC(unmount, 22) SC(revoke, 56) SC(undelete, 205) SC(acct, 51)
SC(getloginclass, 523) SC(fhopen, 298) SC(fhstat, 553) SC(fhstatfs, 558) SC(sysarch, 165) SC(ptrace, 26) SC(jail_attach, 436)
SC(getdirentries, 554) SC(utrace, 335) SC(__cap_rights_get, 515)
long getdents(int fd, void *b, size_t n) { return getdirentries(fd, (long)b, n, 0, 0, 0); }
long __syscall(long n, long a, long b, long c, long d, long e, long f) { return fail(sys6(n, a, b, c, d, e, f)); }
int sched_getcpu(void) { return fail(sys0(581)); }
int amd64_set_gsbase(void *p) { return fail(sys2(165, 131, &p)); }
int waitid(int t, long long id, void *si, int opt) { return fail(sys6(532, t, id, 0, opt, 0, (long)si)) < 0 ? -1 : 0; }
int getpeereid(int s, uid_t *u, gid_t *g)
{
    struct { unsigned ver; uid_t uid; short ng; gid_t gr[16]; int pid; void *pad; } x;     /* struct xucred */
    socklen_t n = sizeof x;
    if (getsockopt(s, 0, 1, &x, &n) < 0) return -1;     /* SOL_LOCAL, LOCAL_PEERCRED */
    *u = x.uid; *g = x.gr[0];
    return 0;
}
int tcgetwinsize(int fd, void *w) { return ioctl(fd, TIOCGWINSZ, w); }
int tcsetwinsize(int fd, const void *w) { return ioctl(fd, TIOCSWINSZ, w); }
int sockatmark(int s) { int a; return ioctl(s, 0x40047307, &a) < 0 ? -1 : a; }
int feature_present(const char *f) { char n[128]; int v; size_t l = sizeof v; snprintf(n, sizeof n, "kern.features.%s", f); return !sysctlbyname(n, &v, &l, 0, 0) && v > 0; }

/* ---- contexts: FreeBSD's kernel saves and loads them ---- */

struct fctx {
    unsigned long mask[2], onstack, rdi, rsi, rdx, rcx, r8, r9, rax, rbx, rbp, r10, r11, r12, r13, r14, r15, trap, addr, flags, err,
        rip, cs, rflags, rsp, ss, len, fmt, own, fp[64], fsbase, gsbase, xfpu, xfpulen, spare[4];
    struct fctx *link;
    struct { char *sp; size_t size; int flags; } stack;
    int uflags, spare2[4];
};
_Static_assert(__builtin_offsetof(struct fctx, link) == 16 + 800, "ucontext_t");
#define CTX(n, nr) __attribute__((naked)) int n(void *a, void *b) { __asm__("mov $" #nr ",%eax; mov %rcx,%r10; syscall; jb 1f; ret; 1: mov %eax,%edi; jmp ctx_err"); }
__attribute__((used)) static int ctx_err(int e) { errno = e; return -1; }
CTX(getcontext, 421) CTX(setcontext, 422) CTX(swapcontext, 423)
static void ctx_run(struct fctx *c, void (*f)(long, long, long, long, long, long), long *a)
{
    f(a[0], a[1], a[2], a[3], a[4], a[5]);
    if (!c->link) exit(0);
    setcontext(c->link, 0);
    abort();
}
void makecontext(struct fctx *c, void (*f)(void), int n, ...)
{
    long *top, *a;
    va_list ap;
    int i;
    if (!c || c->len != 800) return;
    if (n < 0 || n > 6 || !c->stack.sp || c->stack.size < 2048) { c->len = 0; return; }
    top = (long *)((uintptr_t)(c->stack.sp + c->stack.size) & ~15UL);
    a = top - 6;
    va_start(ap, n);
    for (i = 0; i < 6; i++) a[i] = i < n ? va_arg(ap, long) : 0;
    va_end(ap);
    c->rdi = (long)c; c->rsi = (long)f; c->rdx = (long)a; c->rbp = 0;
    c->rsp = c->rbx = (long)(top - 7); c->rip = (long)ctx_run;
}

/* ---- signals, threads, spawn ---- */

int sigorset(sigset_t *d, const sigset_t *a, const sigset_t *b) { int i; for (i = 0; i < 4; i++) ((unsigned *)d)[i] = ((unsigned *)a)[i] | ((unsigned *)b)[i]; return 0; }
int sigandset(sigset_t *d, const sigset_t *a, const sigset_t *b) { int i; for (i = 0; i < 4; i++) ((unsigned *)d)[i] = ((unsigned *)a)[i] & ((unsigned *)b)[i]; return 0; }
void (*sigset(int s, void (*h)(int)))(int) { return signal(s, h); }
int pthread_getschedparam(void *t, int *pol, int *par) { (void)t; *pol = 2; *par = 0; return 0; }
int pthread_setschedparam(void *t, int pol, const int *par) { (void)t; (void)par; return pol == 2 ? 0 : EPERM; }
int __cxa_thread_atexit(void (*f)(void *), void *a, void *d) { return __cxa_thread_atexit_impl(f, a, d); }
int posix_spawn_file_actions_addchdir(spawn_fa *f, const char *p) { return fa_add(f, 4, 0, 0, p, 0, 0); }
int posix_spawn_file_actions_addchdir_np(spawn_fa *f, const char *p) { return fa_add(f, 4, 0, 0, p, 0, 0); }
int posix_spawn_file_actions_addfchdir_np(spawn_fa *f, int fd) { return fa_add(f, 5, fd, 0, 0, 0, 0); }
int posix_spawnattr_getflags(const spawn_at *a, short *f) { *f = (*a)->flags; return 0; }
int posix_spawnattr_getpgroup(const spawn_at *a, int *p) { *p = (*a)->pgrp; return 0; }
int posix_spawnattr_getsigmask(const spawn_at *a, sigset_t *m) { *m = (*a)->mask; return 0; }
int posix_spawnattr_getsigdefault(const spawn_at *a, sigset_t *m) { *m = (*a)->def; return 0; }

/* named semaphores: FreeBSD's struct in a file of /tmp */

void *sem_open(const char *n, int fl, ...)
{
    char p[256];
    struct nsem { unsigned v[4]; } *s, z = { { 0 } };
    va_list ap;
    int fd, made = 0;
    va_start(ap, fl);
    snprintf(p, sizeof p, "/tmp/SEMD%s", *n == '/' ? n + 1 : n);
    if ((fd = open(p, O_RDWR | O_CLOEXEC | (fl & O_EXCL ? O_CREAT | O_EXCL : 0), 0666)) < 0 && (fl & O_CREAT) && errno == ENOENT)
        fd = open(p, O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0666), made = 1;
    if (fl & O_EXCL) made = 1;
    if (fd < 0) { va_end(ap); return 0; }
    if (made) { mode_t m = va_arg(ap, int); fchmod(fd, m); z.v[0] = va_arg(ap, unsigned); write(fd, &z, sizeof z); }
    va_end(ap);
    s = mmap(0, sizeof *s, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return s == MAP_FAILED ? 0 : s;
}
int sem_close(void *s) { return munmap(s, 16); }
int sem_unlink(const char *n) { char p[256]; snprintf(p, sizeof p, "/tmp/SEMD%s", *n == '/' ? n + 1 : n); return unlink(p); }

/* ---- directories, streams, strings ---- */

long telldir(DIR *d) { return d->pos < d->len || !d->len ? (long)lseek(d->fd, 0, SEEK_CUR) << 16 | d->pos : (long)lseek(d->fd, 0, SEEK_CUR) << 16 | d->len; }
void rewinddir(DIR *d) { lseek(d->fd, 0, SEEK_SET); d->pos = d->len = 0; }
/* a position is where the next block starts and how far into this one; from the start again to reach it */
void seekdir(DIR *d, long loc)
{
    if ((loc >> 16) == lseek(d->fd, 0, SEEK_CUR)) { d->pos = loc & 0xffff; return; }
    rewinddir(d);
    while (readdir(d)) if (lseek(d->fd, 0, SEEK_CUR) >= loc >> 16) { d->pos = loc & 0xffff; return; }
}
int versionsort(const struct dirent **a, const struct dirent **b) { return strverscmp((*a)->d_name, (*b)->d_name); }
int readdir_r(DIR *d, struct dirent *e, struct dirent **r)
{
    int o = errno;
    struct dirent *p;
    errno = 0;
    p = readdir(d);
    if (!p && errno) return errno;
    if (p) memcpy(e, p, p->d_reclen);
    *r = p ? e : 0;
    errno = o;
    return 0;
}
int fpurge(FILE *f) { f->n = f->pos = f->ug = 0; return 0; }
int fwide(FILE *f, int m) { (void)f; return m; }
wint_t getwc(FILE *f) { return fgetwc(f); }
wint_t putwc(wchar_t c, FILE *f) { return fputwc(c, f); }
int fputws(const wchar_t *s, FILE *f) { while (*s) if (fputwc(*s++, f) == (wint_t)-1) return -1; return 0; }
wchar_t *fgetws(wchar_t *s, int n, FILE *f)
{
    wchar_t *p = s;
    while (n > 1) { wint_t c = fgetwc(f); if (c == (wint_t)-1) break; *p++ = c; n--; if (c == '\n') break; }
    if (p == s) return 0;
    *p = 0;
    return s;
}
char *strnstr(const char *h, const char *n, size_t l)
{
    size_t k = strlen(n);
    if (!k) return (char *)h;
    for (; l >= k && *h; h++, l--) if (*h == *n && !strncmp(h, n, k)) return (char *)h;
    return 0;
}
char *strerror_l(int e, void *l) { (void)l; return strerror(e); }
void *memset_explicit(void *p, int c, size_t n) { memset(p, c, n); __asm__ volatile("" : : "r"(p) : "memory"); return p; }
int timingsafe_bcmp(const void *a, const void *b, size_t n) { const unsigned char *x = a, *y = b; int r = 0; while (n--) r |= *x++ ^ *y++; return r != 0; }
int timingsafe_memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    int r = 0, done = 0;
    size_t i;
    for (i = 0; i < n; i++) { int d = x[i] - y[i], nz = (d | -d) >> 31; r |= d & nz & ~done; done |= nz; }
    return r;
}
size_t __strlcat_chk(char *d, const char *s, size_t n, size_t dl) { (void)dl; return strlcat(d, s, n); }
int getenv_r(const char *n, char *b, size_t l) { char *v = getenv(n); if (!v) { errno = ENOENT; return -1; } if (strlcpy(b, v, l) >= l) { errno = ERANGE; return -1; } return 0; }
char *ctermid_r(char *b) { return b ? strcpy(b, "/dev/tty") : 0; }
int setlogmask(int m) { static int k = 0xff; int o = k; if (m) k = m; return o; }
int getsubopt(char **o, char *const *t, char **v)
{
    char *s = *o, *e = s + strcspn(s, ","), *q;
    int i;
    if (*e) *e++ = 0;
    *o = e; *v = 0;
    if ((q = strchr(s, '='))) { *q = 0; *v = q + 1; }
    for (i = 0; t[i]; i++) if (!strcmp(s, t[i])) return i;
    if (q) *q = '=';
    *v = s;
    return -1;
}
const char *const sys_errlist[1] = { "" };
const int sys_nerr = 0;
typedef struct { long long quot, rem; } imaxdiv_t_;
imaxdiv_t_ imaxdiv(long long a, long long b) { imaxdiv_t_ r = { a / b, a % b }; return r; }
long jrand48(unsigned short x[3])
{
    unsigned long long v = (x[0] | (unsigned long long)x[1] << 16 | (unsigned long long)x[2] << 32) * 0x5deece66dULL + 0xb;
    x[0] = v; x[1] = v >> 16; x[2] = v >> 32;
    return (int)(v >> 16);
}
char *devname_r(unsigned long dev, mode_t m, char *b, int n)
{
    size_t l = n;
    (void)m;
    if (dev == ~0UL || sysctlbyname("kern.devname", b, &l, &dev, sizeof dev)) snprintf(b, n, "#C%lu", dev);
    return b;
}
char *devname(unsigned long d, mode_t m) { static char b[256]; return devname_r(d, m, b, sizeof b); }

/* chmod's mode strings, kept as the string */
void *setmode(const char *s)
{
    const char *p;
    char *e;
    long v = strtol(s, &e, 8);
    if (*s && !*e) { if (v < 0 || v > 07777) { errno = EINVAL; return 0; } return strdup(s); }
    for (p = s; *p; p++) if (!strchr("ugoa+-=rwxXst,", *p)) { errno = EINVAL; return 0; }
    return *s ? strdup(s) : 0;
}
mode_t getmode(const void *b, mode_t m)
{
    const char *s = b;
    char *e;
    long v = strtol(s, &e, 8);
    if (!*e) return (m & ~07777) | v;
    while (*s) {
        unsigned who = 0, all;
        for (; *s && strchr("ugoa", *s); s++) who |= *s == 'u' ? 04700 : *s == 'g' ? 02070 : *s == 'o' ? 01007 : 07777;
        all = !who;
        if (all) who = 07777;
        while (*s && *s != ',') {
            int op = *s++;
            unsigned bits = 0;
            for (; *s && strchr("rwxXstugo", *s); s++) switch (*s) {
                case 'r': bits |= 0444; break; case 'w': bits |= 0222; break; case 'x': bits |= 0111; break;
                case 'X': if (S_ISDIR(m) || m & 0111) bits |= 0111; break;
                case 's': bits |= 06000; break; case 't': bits |= 01000; break;
                case 'u': bits |= (m >> 6 & 7) * 0111; break; case 'g': bits |= (m >> 3 & 7) * 0111; break; case 'o': bits |= (m & 7) * 0111; break;
            }
            bits &= who;
            if (all && op != '-') { mode_t u = umask(0); umask(u); bits &= ~u; }
            if (op == '+') m |= bits; else if (op == '-') m &= ~bits; else m = (m & ~(who & 0777)) | bits;
        }
        if (*s == ',') s++;
    }
    return m;
}

/* wide strings */
size_t wcsnlen(const wchar_t *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
wchar_t *wcsdup(const wchar_t *s) { size_t n = (wcslen(s) + 1) * sizeof *s; wchar_t *d = malloc(n); return d ? memcpy(d, s, n) : 0; }
wchar_t *wcscat(wchar_t *d, const wchar_t *s) { wcscpy(d + wcslen(d), s); return d; }
size_t wcslcpy(wchar_t *d, const wchar_t *s, size_t n) { size_t l = wcslen(s); if (n) { size_t k = l < n ? l : n - 1; memcpy(d, s, k * sizeof *d); d[k] = 0; } return l; }
size_t wcslcat(wchar_t *d, const wchar_t *s, size_t n) { size_t k = wcsnlen(d, n); return k == n ? n + wcslen(s) : k + wcslcpy(d + k, s, n - k); }
size_t wcsspn(const wchar_t *s, const wchar_t *a) { size_t n = 0; while (s[n] && wcschr(a, s[n])) n++; return n; }
size_t wcscspn(const wchar_t *s, const wchar_t *a) { size_t n = 0; while (s[n] && !wcschr(a, s[n])) n++; return n; }
wchar_t *wcsstr(const wchar_t *h, const wchar_t *n)
{
    size_t k = wcslen(n), i;
    if (!k) return (wchar_t *)h;
    for (; *h; h++) { for (i = 0; i < k && h[i] == n[i]; i++) ; if (i == k) return (wchar_t *)h; }
    return 0;
}
int wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n; a++, b++, n--) { int x = towlower(*a), y = towlower(*b); if (x != y) return x - y; if (!x) break; }
    return 0;
}
int wcscasecmp(const wchar_t *a, const wchar_t *b) { return wcsncasecmp(a, b, -1); }
size_t mbstowcs_l(wchar_t *d, const char *s, size_t n, void *l) { (void)l; return mbstowcs(d, s, n); }
size_t wcsftime_l(wchar_t *d, size_t n, const wchar_t *f, const struct tm *t, void *l) { (void)l; return wcsftime(d, n, f, t); }
unsigned long wctype_l(const char *s, void *l) { (void)l; return wctype(s); }
char *strptime_l(const char *s, const char *f, struct tm *t, void *l) { (void)l; return strptime(s, f, t); }

/* ---- the network ---- */

const unsigned char in6_any_[16] __asm__("in6addr_any") = { 0 };
const unsigned char in6_loop_[16] __asm__("in6addr_loopback") = { [15] = 1 };
int __inet_aton(const char *s, void *a) { return inet_aton(s, a); }
unsigned __inet_addr(const char *s) { return inet_addr(s); }
int *__h_errno(void) { return &h_errno; }
struct hostent *gethostbyname2(const char *n, int af) { return af == AF_INET ? gethostbyname(n) : 0; }

/* hash tables of search.h */
static struct { char *key; void *data; } *hs_t;
static size_t hs_n;
int hcreate(size_t n) { hs_n = n * 2 + 7; return (hs_t = calloc(hs_n, sizeof *hs_t)) != 0; }
void hdestroy(void) { free(hs_t); hs_t = 0; hs_n = 0; }
struct hent { char *key; void *data; };
struct hent *hsearch(struct hent it, int act)
{
    size_t h = 5381, k;
    const char *p;
    for (p = it.key; *p; p++) h = h * 33 + (unsigned char)*p;
    for (k = 0; k < hs_n; k++) {
        size_t i = (h + k) % hs_n;
        if (!hs_t[i].key) { if (!act) break; hs_t[i].key = it.key; hs_t[i].data = it.data; return (struct hent *)&hs_t[i]; }
        if (!strcmp(hs_t[i].key, it.key)) return (struct hent *)&hs_t[i];
    }
    errno = act ? ENOMEM : ESRCH;
    return 0;
}

/* ---- math ---- */

int signgam;
#define F1(n) float n##f(float x) { return n(x); }
#define L1(n) long double n##l(long double x) { return n((double)x); }
int __isfinitef(float x) { return __builtin_isfinite(x); }
int __signbitf(float x) { return __builtin_signbit(x); }
int __fpclassifyf(float x) { return __builtin_fpclassify(1, 2, 4, 8, 16, x); }
int isnanf(float x) { return x != x; }
float nanf(const char *s) { (void)s; return __builtin_nanf(""); }
float fmaf(float a, float b, float c) { return (double)a * b + c; }
long lroundf(float x) { return lround(x); }
long long llroundf(float x) { return llround(x); }
long lroundl(long double x) { return (long)(x < 0 ? x - 0.5L : x + 0.5L); }
long double roundl(long double x) { long double t = __builtin_fabsl(x); t = floorl(t + 0.5L); return x < 0 ? -t : t; }
float modff(float x, float *i) { double d, r = modf(x, &d); *i = d; return r; }
float scalbnf(float x, int n) { return scalbn(x, n); }
float remainderf(float x, float y) { return remainder(x, y); }
int ilogbf(float x) { return ilogb(x); }
float nextafterf(float x, float y)
{
    union { float f; int i; } u = { x };
    if (x != x || y != y) return x + y;
    if (x == y) return y;
    if (x == 0) { u.i = 1; return y < 0 ? -u.f : u.f; }
    if ((x < y) == (x > 0)) u.i++; else u.i--;
    return u.f;
}
float nearbyintf(float x) { return rintf(x); }
F1(asinh) F1(acosh) F1(atanh) F1(erf)
long double fmodl(long double x, long double y)
{
    unsigned short sw;
    do __asm__("fprem; fnstsw %1" : "+t"(x), "=a"(sw) : "u"(y) : "cc"); while (sw & 0x400);
    return x;
}
static long double ylog2x(long double y, long double x) { __asm__("fyl2x" : "=t"(x) : "0"(x), "u"(y) : "st(1)"); return x; }
#define LN2L 0.693147180559945309417232121458176568L
long double log10l(long double x) { return ylog2x(0.301029995663981195213738894724493027L, x); }
long double log1pl(long double x) { return __builtin_fabsl(x) < 0.29L ? ({ long double r = x; __asm__("fyl2xp1" : "=t"(r) : "0"(r), "u"(LN2L) : "st(1)"); r; }) : ylog2x(LN2L, 1 + x); }
long double exp2l(long double x)
{
    long double n = __builtin_fabsl(x) < 16500 ? floorl(x + 0.5L) : x < 0 ? -16500 : 16500, f = x - n;
    if (x != x) return x;
    if (n >= 16500 || n <= -16500) f = 0;
    __asm__("f2xm1" : "+t"(f));
    f += 1;
    __asm__("fscale" : "+t"(f) : "u"(n));
    return f;
}
long double expm1l(long double x)
{
    if (__builtin_fabsl(x) < 0.3L) { long double f = x / LN2L; __asm__("f2xm1" : "+t"(f)); return f; }
    return exp2l(x / LN2L) - 1;
}
long double atan2l(long double y, long double x) { __asm__("fpatan" : "=t"(x) : "0"(x), "u"(y) : "st(1)"); return x; }
long double atanl(long double x) { return atan2l(x, 1); }
long double asinl(long double x) { return atan2l(x, sqrtl((1 - x) * (1 + x))); }
long double acosl(long double x) { return atan2l(sqrtl((1 - x) * (1 + x)), x); }
long double sinhl(long double x) { long double t = expm1l(__builtin_fabsl(x)); t = (t + t / (t + 1)) / 2; return x < 0 ? -t : t; }
long double coshl(long double x) { long double t = expm1l(__builtin_fabsl(x)) + 1; return (t + 1 / t) / 2; }
long double tanhl(long double x) { long double t; if (__builtin_fabsl(x) > 25) return x < 0 ? -1 : 1; t = expm1l(2 * __builtin_fabsl(x)); t = t / (t + 2); return x < 0 ? -t : t; }
long double asinhl(long double x) { long double a = __builtin_fabsl(x), t = log1pl(a + a * a / (1 + sqrtl(a * a + 1))); return x < 0 ? -t : t; }
long double acoshl(long double x) { return ylog2x(LN2L, x + sqrtl((x - 1) * (x + 1))); }
long double atanhl(long double x) { return log1pl(2 * x / (1 - x)) / 2; }
long double tanl(long double x) { long double o; if (__builtin_fabsl(x) >= 0x1p63L) return tan(x); __asm__("fptan" : "=t"(o), "=u"(x) : "0"(x)); return x / o; }
void sincosl(long double x, long double *s, long double *c) { if (__builtin_fabsl(x) >= 0x1p63L) { *s = sin(x); *c = cos(x); return; } __asm__("fsincos" : "=t"(*c), "=u"(*s) : "0"(x)); }
long double fmal(long double a, long double b, long double c) { return a * b + c; }

/* the rounding mode and exception flags, x87's and sse's */
#define MXGET(m) __asm__ volatile("stmxcsr %0" : "=m"(m))
#define MXSET(m) __asm__ volatile("ldmxcsr %0" : : "m"(m))
int fegetround(void) { unsigned short c; __asm__ volatile("fnstcw %0" : "=m"(c)); return c & 0xc00; }
int fesetround(int r)
{
    unsigned short c;
    unsigned m;
    if (r & ~0xc00) return -1;
    __asm__ volatile("fnstcw %0" : "=m"(c)); c = (c & ~0xc00) | r; __asm__ volatile("fldcw %0" : : "m"(c));
    MXGET(m); m = (m & ~0x6000) | r << 3; MXSET(m);
    return 0;
}
typedef struct { unsigned x87[7], mx; } fenv_;
int fegetenv(fenv_ *e) { __asm__ volatile("fnstenv %0; fldenv %0" : "=m"(e->x87)); MXGET(e->mx); return 0; }
int fesetenv(const fenv_ *e) { __asm__ volatile("fldenv %0" : : "m"(e->x87)); MXSET(e->mx); return 0; }
int fetestexcept(int x) { unsigned m; unsigned short s; MXGET(m); __asm__ volatile("fnstsw %0" : "=am"(s)); return (m | s) & x & 0x3f; }
int feclearexcept(int x) { fenv_ e; fegetenv(&e); e.x87[1] &= ~(x & 0x3f); e.mx &= ~(x & 0x3f); return fesetenv(&e); }
int feraiseexcept(int x) { unsigned m; MXGET(m); m |= x & 0x3f; MXSET(m); return 0; }
int feholdexcept(fenv_ *e) { fenv_ n; fegetenv(e); n = *e; n.x87[0] |= 0x3f; n.x87[1] &= ~0x3f; n.mx = (n.mx & ~0x3f) | 0x1f80; return fesetenv(&n); }
int feupdateenv(const fenv_ *e) { int x = fetestexcept(0x3f); fesetenv(e); return feraiseexcept(x); }

/* Bessel functions by their integrals: n even spacing over a period converges to the last digit for |x| < 25, and the
 * asymptotic series does from there on */
static double bes_as(int n, double x, int y)
{
    double mu = 4.0 * n * n, t = 1, p = 1, q = 0, c = x - (n / 2.0 + 0.25) * 3.14159265358979323846;
    int k;
    for (k = 1; k < 30; k++) {
        double u = t * (mu - (2 * k - 1) * (2 * k - 1)) / (k * 8 * x);
        if (fabs(u) > fabs(t) || fabs(u) < 1e-18) break;
        t = u;
        switch (k & 3) { case 1: q += t; break; case 2: p -= t; break; case 3: q -= t; break; default: p += t; }
    }
    return sqrt(0.63661977236758134308 / x) * (y ? p * sin(c) + q * cos(c) : p * cos(c) - q * sin(c));
}
double jn(int n, double x)
{
    double s = 0;
    int k, m;
    if (n < 0) { n = -n; x = -x; }
    if (x < 0) return n & 1 ? -jn(n, -x) : jn(n, -x);
    if (x > 25 && x > n * n) return bes_as(n, x, 0);
    m = 64 + 2 * (int)(x + n);
    for (k = 0; k < m; k++) { double t = 6.28318530717958647693 * k / m; s += cos(n * t - x * sin(t)); }
    return s / m;
}
double j0(double x) { return jn(0, x); }
double j1(double x) { return jn(1, x); }
double y0(double x)
{
    double h, t = 1, s = 0, q;
    int k;
    if (x <= 0) return x == 0 ? -__builtin_inf() : __builtin_nan("");
    if (x > 25) return bes_as(0, x, 1);
    for (h = 0, q = -x * x / 4, k = 1; k < 90; k++) { t *= q / ((double)k * k); h += 1.0 / k; s -= h * t; }
    return 0.63661977236758134308 * ((log(x / 2) + 0.57721566490153286061) * j0(x) + s);
}
double y1(double x) { return x <= 0 ? y0(x) : x > 25 ? bes_as(1, x, 1) : (j1(x) * y0(x) - 0.63661977236758134308 / x) / j0(x); }
double yn(int n, double x)
{
    double a, b;
    int k, s = 1;
    if (n < 0) { n = -n; if (n & 1) s = -1; }
    if (!n) return y0(x);
    a = y0(x); b = y1(x);
    for (k = 1; k < n && b > -__builtin_inf(); k++) { double c = 2.0 * k / x * b - a; a = b; b = c; }
    return s * b;
}
float jnf(int n, float x) { return jn(n, x); }
float ynf(int n, float x) { return yn(n, x); }

/* complex */
typedef double _Complex zd;
typedef float _Complex zf;
typedef long double _Complex zl;
#define RE __real__
#define IM __imag__
static zd zmk(double a, double b) { zd z; RE z = a; IM z = b; return z; }
double cabs(zd z) { return hypot(RE z, IM z); }
double carg_(zd z) { return atan2(IM z, RE z); }
zd cexp(zd z) { double e = exp(RE z); return IM z == 0 ? zmk(e, IM z) : zmk(e * cos(IM z), e * sin(IM z)); }
zd clog(zd z) { return zmk(log(cabs(z)), carg_(z)); }
zd csqrt(zd z)
{
    double a = RE z, b = IM z, t;
    if (a == 0 && b == 0) return zmk(0, b);
    t = sqrt((fabs(a) + cabs(z)) / 2);
    return a >= 0 ? zmk(t, b / (2 * t)) : zmk(fabs(b) / (2 * t), b < 0 || (b == 0 && __builtin_signbit(b)) ? -t : t);
}
zd csin(zd z) { return zmk(sin(RE z) * cosh(IM z), cos(RE z) * sinh(IM z)); }
zd ccos(zd z) { return zmk(cos(RE z) * cosh(IM z), -sin(RE z) * sinh(IM z)); }
float cabsf(zf z) { return hypot(RE z, IM z); }
zf cexpf(zf z) { return cexp(z); }
zf clogf(zf z) { return clog(z); }
zf csqrtf(zf z) { return csqrt(z); }
zf csinf(zf z) { return csin(z); }
zf ccosf(zf z) { return ccos(z); }
long double cabsl(zl z) { return sqrtl(RE z * RE z + IM z * IM z); }
zl cexpl(zl z) { return cexp(z); }
zl clogl(zl z) { return clog(z); }
zl csqrtl(zl z) { return csqrt(z); }

/* one generator whatever state it is given: the caller's array only remembers which seed */
static char *rnd_st;
char *initstate(unsigned seed, char *st, size_t n) { char *o = rnd_st; (void)n; srandom(seed); rnd_st = st; return o; }
char *setstate(char *st) { char *o = rnd_st; rnd_st = st; return o; }
