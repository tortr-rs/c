/* where c.h's numbers and structs are not FreeBSD's: the exported function takes FreeBSD's, c.h's own goes by c_NAME.
 * ld.c includes the prototypes (FBSD4_PROTO) as soon as c.h is in */
#ifdef FBSD4_PROTO

struct bglob { size_t pathc, matchc, offs; int flags; char **pathv; void *fn[6]; };
struct blconv { struct lconv l; char more[8]; };
struct btms { int t[4]; };
int glob(const char *, int, int (*)(const char *, int), struct bglob *);
void globfree(struct bglob *);
int fnmatch(const char *, const char *, int);
int ftw(const char *, int (*)(const char *, const struct stat *, int), int);
int nftw(const char *, int (*)(const char *, const struct stat *, int, struct FTW *), int, int);
int clock(void);
int times(struct btms *);
int sigaction(int, const void *, void *);
char *nl_langinfo(int);
struct lconv *localeconv(void);
char *setlocale(int, const char *);
int ilogb(double);
int tcflush(int, int);
int tcflow(int, int);

#else

/* ---- glob ---- */

int glob(const char *p, int fl, int (*err)(const char *, int), struct bglob *g)
{
    glob_t c = { 0 };
    int f = 0, r;
    size_t i, n;
    char **v;
    if (!(fl & 1)) { size_t o = fl & 2 ? g->offs : 0; memset(g, 0, offsetof(struct bglob, fn)); g->offs = o; }
    if (fl & 4) f |= GLOB_ERR;
    if (fl & 8) f |= GLOB_MARK;
    if (fl & 0x10) f |= GLOB_NOCHECK;
    if (fl & 0x20) f |= GLOB_NOSORT;
    if (fl & 0x80) f |= GLOB_BRACE;
    if (fl & 0x800) f |= GLOB_TILDE;
    if (fl & 0x2000) f |= GLOB_NOESCAPE;
    if (fl & 0x200 && !strpbrk(p, "*?[")) f |= GLOB_NOCHECK;      /* GLOB_NOMAGIC */
    r = c_glob(p, f, err, &c);
    g->flags = fl | (strpbrk(p, "*?[") ? 0x100 : 0);
    if (r) { c_globfree(&c); return r == GLOB_NOSPACE ? -1 : r == GLOB_ABORTED ? -2 : -3; }
    n = g->offs + g->pathc;
    if (!(v = realloc(g->pathv, (n + c.gl_pathc + 1) * sizeof *v))) { c_globfree(&c); return -1; }
    if (!g->pathv) for (i = 0; i < g->offs; i++) v[i] = 0;
    for (i = 0; i <= c.gl_pathc; i++) v[n + i] = c.gl_pathv[i];
    free(c.gl_pathv);
    g->pathv = v; g->pathc += c.gl_pathc; g->matchc = c.gl_pathc;
    return 0;
}
void globfree(struct bglob *g)
{
    size_t i;
    if (!g->pathv) return;
    for (i = 0; i < g->pathc; i++) free(g->pathv[g->offs + i]);
    free(g->pathv); g->pathv = 0; g->pathc = g->matchc = 0;
}
int fnmatch(const char *p, const char *s, int f)
{
    return c_fnmatch(p, s, (f & 1 ? FNM_NOESCAPE : 0) | (f & 2 ? FNM_PATHNAME : 0) | (f & 4 ? FNM_PERIOD : 0) | (f & 8 ? 8 : 0) | (f & 16 ? FNM_CASEFOLD : 0));
}

/* ---- walking a tree: FreeBSD's FTW_ types F 0, D 1, DNR 2, DP 3, NS 4, SL 5, SLN 6 ---- */

static const signed char ftw_ty[] = { 0, 1, 2, 4, 5, 3, 6 };
static int (*ftw_fn_)(const char *, const struct stat *, int);
static int (*nftw_fn_)(const char *, const struct stat *, int, struct FTW *);
static int ftw_go(const char *p, const struct stat *s, int t, struct FTW *f) { (void)f; return ftw_fn_(p, s, ftw_ty[t]); }
static int nftw_go(const char *p, const struct stat *s, int t, struct FTW *f) { return nftw_fn_(p, s, ftw_ty[t], f); }
int ftw(const char *p, int (*fn)(const char *, const struct stat *, int), int fd) { ftw_fn_ = fn; return c_nftw(p, ftw_go, fd, 0); }
int nftw(const char *p, int (*fn)(const char *, const struct stat *, int, struct FTW *), int fd, int f)
{
    nftw_fn_ = fn;
    return c_nftw(p, nftw_go, fd, (f & 1 ? FTW_PHYS : 0) | (f & 2 ? FTW_MOUNT : 0) | (f & 4 ? FTW_DEPTH : 0) | (f & 8 ? FTW_CHDIR : 0));
}

/* ---- processor time, 128 a second ---- */

int clock(void)
{
    struct rusage r;
    if (getrusage(0, &r) < 0) return -1;
    return (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 128 + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) * 128 / 1000000;
}
int times(struct btms *t)
{
    struct rusage s, c;
    struct timespec n;
#define T128(v) (int)((v).tv_sec * 128 + (v).tv_usec * 128 / 1000000)
    if (getrusage(0, &s) < 0 || getrusage(-1, &c) < 0) return -1;
    t->t[0] = T128(s.ru_utime); t->t[1] = T128(s.ru_stime); t->t[2] = T128(c.ru_utime); t->t[3] = T128(c.ru_stime);
    clock_gettime(CLOCK_MONOTONIC, &n);
    return n.tv_sec * 128 + n.tv_nsec * 128 / 1000000000;
}

/* the kernel's struct is the program's */
int sigaction(int n, const void *a, void *o) { return fail(sys3(SYS_sigaction, n, a, o)); }

/* ---- locales: any name with UTF-8 in it is taken, what it changes is the character set and its own name ---- */

static char loc_name[7][32] = { "C", "C", "C", "C", "C", "C", "C" };
static const char *const loc_env[7] = { "LC_ALL", "LC_COLLATE", "LC_CTYPE", "LC_MONETARY", "LC_NUMERIC", "LC_TIME", "LC_MESSAGES" };
static int loc_ok(const char *n)
{
    size_t l = strlen(n), i;
    if (!strcmp(n, "C") || !strcmp(n, "POSIX")) return 1;
    for (i = 0; i < l; i++) if (!isalnum((unsigned char)n[i]) && !strchr("_.-@", n[i])) return 0;
    return l < 32 && (strcasestr(n, "utf-8") || strcasestr(n, "utf8"));
}
char *setlocale(int c, const char *n)
{
    static char all[7 * 32];
    char want[7][32];
    int i;
    if (c < 0 || c > 6) return 0;
    if (n) {
        for (i = 1; i < 7; i++) {
            const char *v = n;
            if (c && c != i) { strcpy(want[i], loc_name[i]); continue; }
            if (strchr(n, '/')) {       /* what LC_ALL gave back before: a name a category */
                int k;
                for (k = 1; k < i && v; k++) if ((v = strchr(v, '/'))) v++;
                if (!v || strcspn(v, "/") > 31) return 0;
                snprintf(want[i], 32, "%.*s", (int)strcspn(v, "/"), v);
                if (!loc_ok(want[i])) return 0;
                continue;
            }
            if (!*n && (!(v = getenv("LC_ALL")) || !*v) && (!(v = getenv(loc_env[i])) || !*v) && (!(v = getenv("LANG")) || !*v)) v = "C";
            if (!loc_ok(v)) return 0;
            strcpy(want[i], v);
        }
        for (i = 1; i < 7; i++) strcpy(loc_name[i], want[i]);
    }
    if (c) return loc_name[c];
    for (i = 2; i < 7 && !strcmp(loc_name[i], loc_name[1]); i++) ;
    if (i == 7) return strcpy(all, loc_name[1]);
    snprintf(all, sizeof all, "%s/%s/%s/%s/%s/%s", loc_name[1], loc_name[2], loc_name[3], loc_name[4], loc_name[5], loc_name[6]);
    return all;
}
char *nl_langinfo(int i)
{
    static const char *const day[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    static const char *const mon[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    static char ab[7 + 12][4];
    switch (i) {
    case 0: return strlen(loc_name[2]) > 1 && strcmp(loc_name[2], "POSIX") ? "UTF-8" : "US-ASCII";
    case 1: return "%a %b %e %H:%M:%S %Y"; case 2: return "%m/%d/%y"; case 3: return "%H:%M:%S"; case 4: return "%I:%M:%S %p";
    case 5: return "AM"; case 6: return "PM"; case 50: return "."; case 52: return "^[yY]"; case 53: return "^[nN]";
    case 54: return "yes"; case 55: return "no"; case 57: return "md";
    }
    if (i >= 7 && i < 14) return (char *)day[i - 7];
    if (i >= 14 && i < 21) return memcpy(ab[i - 14], day[i - 14], 3);
    if (i >= 21 && i < 33) return (char *)mon[i - 21];
    if (i >= 33 && i < 45) return memcpy(ab[7 + i - 33], mon[i - 33], 3);
    if (i >= 58 && i < 70) return (char *)mon[i - 58];
    if (i >= 70 && i < 82) return memcpy(ab[7 + i - 70], mon[i - 70], 3);
    return "";
}
struct lconv *localeconv(void)
{
    static struct blconv l;
    l.l = *c_localeconv();
    memset(l.more, 127, sizeof l.more);
    memset((char *)&l + 80, 127, 14);       /* every char member: not known */
    return &l.l;
}

int ilogb(double x) { return x == 0 ? -0x7fffffff : x != x || __builtin_isinf(x) ? 0x7fffffff : c_ilogb(x); }
int tcflush(int fd, int q) { return q < 1 || q > 3 ? (errno = EINVAL, -1) : ioctl(fd, 0x80047410, &q); }     /* TIOCFLUSH */
int tcflow(int fd, int a)
{
    struct termios t;
    unsigned char c;
    switch (a) {
    case 1: return ioctl(fd, 0x2000746f, 0);        /* TIOCSTOP */
    case 2: return ioctl(fd, 0x2000746e, 0);        /* TIOCSTART */
    case 3: case 4:
        if (tcgetattr(fd, &t) < 0) return -1;
        c = t.c_cc[a == 3 ? 13 : 12];               /* VSTOP, VSTART */
        return c != 0xff && write(fd, &c, 1) != 1 ? -1 : 0;
    }
    errno = EINVAL;
    return -1;
}
#endif
