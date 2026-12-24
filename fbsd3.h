/* FreeBSD's libc for its own system tools: fstab, string lists, link addresses, uuids, vis, audit, open_memstream */

/* ---- /etc/fstab ---- */

struct fstab { char *spec, *file, *vfstype, *mntops, *type; int freq, passno; };
static FILE *fs_f;
static char fs_line[1024], fs_ty[3], fs_name[256];
void endfsent(void) { if (fs_f) fclose(fs_f); fs_f = 0; }
int setfsent(void) { if (fs_f) { rewind(fs_f); return 1; } return (fs_f = fopen(*fs_name ? fs_name : "/etc/fstab", "r")) != 0; }
void setfstab(const char *f) { strlcpy(fs_name, f ? f : "", sizeof fs_name); }
const char *getfstab(void) { return *fs_name ? fs_name : "/etc/fstab"; }
static char *fs_tok(char **p)
{
    char *s = *p + strspn(*p, " \t\n"), *w, *r = s;
    if (!*s) { *p = s; return 0; }
    for (w = s; *s && !strchr(" \t\n", *s); ) {     /* \040 is a space */
        if (*s == '\\' && s[1] >= '0' && s[1] <= '3' && s[2] && s[3]) { *w++ = (s[1] - '0') << 6 | (s[2] - '0') << 3 | (s[3] - '0'); s += 4; }
        else *w++ = *s++;
    }
    *p = *s ? s + 1 : s;
    *w = 0;
    return r;
}
struct fstab *getfsent(void)
{
    static struct fstab e;
    static const char *const ty[] = { "rw", "rq", "ro", "sw", "xx" };
    if (!fs_f && !setfsent()) return 0;
    while (fgets(fs_line, sizeof fs_line, fs_f)) {
        char *p = fs_line, *a, *o;
        int i;
        if (!(e.spec = fs_tok(&p)) || *e.spec == '#') continue;
        if (!(e.file = fs_tok(&p)) || !(e.vfstype = fs_tok(&p)) || !(e.mntops = fs_tok(&p))) continue;
        a = fs_tok(&p); e.freq = a ? atoi(a) : 0;
        a = fs_tok(&p); e.passno = a ? atoi(a) : 0;
        *fs_ty = 0;
        for (o = e.mntops; o && *o; o = strchr(o, ',') ? strchr(o, ',') + 1 : 0)
            for (i = 0; i < 5; i++) if (!strncmp(o, ty[i], 2) && (!o[2] || o[2] == ',')) { strcpy(fs_ty, ty[i]); goto got; }
    got:
        e.type = *fs_ty ? fs_ty : strcpy(fs_ty, "rw");
        if (!strcmp(e.type, "xx")) continue;
        return &e;
    }
    return 0;
}
struct fstab *getfsspec(const char *n) { struct fstab *e; if (!setfsent()) return 0; while ((e = getfsent())) if (!strcmp(e->spec, n)) return e; return 0; }
struct fstab *getfsfile(const char *n) { struct fstab *e; if (!setfsent()) return 0; while ((e = getfsent())) if (!strcmp(e->file, n)) return e; return 0; }

/* ---- string lists ---- */

typedef struct { char **str; size_t max, cur; } StringList;
StringList *sl_init(void) { StringList *l = calloc(1, sizeof *l); if (l) { l->max = 20; l->str = calloc(20, sizeof(char *)); } return l; }
int sl_add(StringList *l, char *s)
{
    if (l->cur == l->max - 1) { char **n = realloc(l->str, (l->max + 20) * sizeof(char *)); if (!n) return -1; l->str = n; l->max += 20; }
    l->str[l->cur++] = s;
    return 0;
}
void sl_free(StringList *l, int all) { size_t i; if (!l) return; if (all) for (i = 0; i < l->cur; i++) free(l->str[i]); free(l->str); free(l); }
char *sl_find(StringList *l, const char *n) { size_t i; for (i = 0; i < l->cur; i++) if (!strcmp(l->str[i], n)) return l->str[i]; return 0; }

/* ---- link addresses ---- */

struct sdl_ { unsigned char len, family; unsigned short index; unsigned char type, nlen, alen, slen; char data[46]; };
char *link_ntoa(const struct sdl_ *s)
{
    static char b[128];
    char *p = b;
    int i;
    if (s->nlen) { memcpy(p, s->data, s->nlen); p += s->nlen; if (s->alen) *p++ = ':'; }
    for (i = 0; i < s->alen && p < b + 120; i++) p += sprintf(p, i ? ".%x" : "%x", (unsigned char)s->data[s->nlen + i]);
    *p = 0;
    return b;
}
void link_addr(const char *a, struct sdl_ *s)
{
    int n = 0, any = 0;
    const char *c = strchr(a, ':'), *q;
    char *d = s->data;
    unsigned char l = s->len;
    memset((char *)s + 1, 0, l - 1);
    s->family = 18;
    /* a name goes before the first colon, and ends in a digit no hex pair would be */
    if (c && strspn(a, "0123456789abcdefABCDEF") < (size_t)(c - a)) { s->nlen = c - a; memcpy(d, a, s->nlen); d += s->nlen; a = c + 1; }
    for (q = a;; q++) {
        if (isxdigit((unsigned char)*q)) { n = n << 4 | (isdigit((unsigned char)*q) ? *q - '0' : (*q | 32) - 'a' + 10); any = 1; continue; }
        if (any && d < (char *)s + l) { *d++ = n; s->alen++; }
        n = any = 0;
        if (*q != ':' && *q != '.' && *q != '-') break;
    }
}
char *ether_ntoa_r(const struct ether_addr *e, char *b) { const unsigned char *p = (const void *)e; sprintf(b, "%02x:%02x:%02x:%02x:%02x:%02x", p[0], p[1], p[2], p[3], p[4], p[5]); return b; }
char *ether_ntoa(const struct ether_addr *e) { static char b[18]; return ether_ntoa_r(e, b); }
int ether_ntohost(char *h, const struct ether_addr *e) { (void)h; (void)e; return 1; }
char *__inet_ntoa_r(unsigned a, char *b, int n) { return (char *)inet_ntop(AF_INET, &a, b, n); }

/* ---- system calls ---- */

SC(swapon, 85) SC(rfork, 251) SC(adjtime, 140) SC(ntp_adjtime, 176) SC(kldunloadf, 444) SC(jail_get, 506) SC(jail_set, 507)
SC(audit, 445) SC(auditon, 446) SC(getauid, 447) SC(setauid, 448) SC(getaudit, 449) SC(setaudit, 450) SC(getaudit_addr, 451)
SC(setaudit_addr, 452) SC(auditctl, 453) SC(cpuset_getid, 486) SC(fspacectl, 580) SC(bindat, 538) SC(__sysctl, 202) SC(nfssvc, 155)
int swapoff(const char *n, unsigned f) { return fail(sys2(582, n, f)); }
int getosreldate(void) { int v = 0; size_t l = sizeof v; return sysctlbyname("kern.osreldate", &v, &l, 0, 0) < 0 ? -1 : v; }

/* ---- signals and programs ---- */

const char *const sys_signame[33] = { "Signal 0", "HUP", "INT", "QUIT", "ILL", "TRAP", "ABRT", "EMT", "FPE", "KILL", "BUS", "SEGV", "SYS", "PIPE",
    "ALRM", "TERM", "URG", "STOP", "TSTP", "CONT", "CHLD", "TTIN", "TTOU", "IO", "XCPU", "XFSZ", "VTALRM", "PROF", "WINCH", "INFO", "USR1", "USR2" };
const int sys_nsig = 32;
int sig2str(int s, char *b) { if (s < 1 || s > 31) return -1; strcpy(b, sys_signame[s]); return 0; }
int sigblock(int m) { sigset_t s, o; memset(&s, 0, sizeof s); *(int *)&s = m; sigprocmask(SIG_BLOCK, &s, &o); return *(int *)&o; }
int sigsetmask(int m) { sigset_t s, o; memset(&s, 0, sizeof s); *(int *)&s = m; sigprocmask(SIG_SETMASK, &s, &o); return *(int *)&o; }
int execvP(const char *f, const char *path, char *const av[])
{
    char *o = getenv("PATH");
    int e;
    o = o ? strdup(o) : 0;
    setenv("PATH", path, 1);
    execvp(f, av);
    e = errno;
    if (o) setenv("PATH", o, 1); else unsetenv("PATH");
    free(o); errno = e;
    return -1;
}
void *dlfunc(void *h, const char *n) { return dlsym(h, n); }
int daemonfd(int c, int n) { switch (fork()) { case -1: return -1; case 0: break; default: _exit(0); } if (setsid() < 0) return -1; if (c >= 0) fchdir(c); if (n >= 0) { dup2(n, 0); dup2(n, 1); dup2(n, 2); } return 0; }
void cfmakesane(void *t) { struct termios *p = t; memset(p, 0, sizeof *p); p->c_iflag = 0x6b02; p->c_oflag = 3; p->c_cflag = 0x4b00; p->c_lflag = 0x5cb;
    { static const unsigned char cc[20] = { 4, 255, 255, 0177, 027, 025, 022, 010, 3, 034, 032, 031, 021, 023, 026, 017, 1, 0, 024, 255 }; memcpy(p->c_cc, cc, 20); } cfsetspeed(p, 9600); }
int pthread_mutex_isowned_np(void *m) { (void)m; return 1; }

/* ---- accounts ---- */

int setpassent(int s) { (void)s; setpwent(); return 1; }
int setgroupent(int s) { (void)s; setgrent(); return 1; }
int pwcache_userdb(void *a, void *b, void *c, void *d) { (void)a; (void)b; (void)c; (void)d; return -1; }
int pwcache_groupdb(void *a, void *b, void *c, void *d) { (void)a; (void)b; (void)c; (void)d; return -1; }
int innetgr(const char *g, const char *h, const char *u, const char *d) { (void)g; (void)h; (void)u; (void)d; return 0; }
/* a map of NIS there is none of: YPERR_YPBIND */
int yp_get_default_domain(char **d) { static char n[256]; size_t l = sizeof n; *d = n; return sysctlbyname("kern.domainname", n, &l, 0, 0) < 0 || !*n ? 12 : 0; }
int yp_master(char *d, char *m, char **o) { (void)d; (void)m; *o = 0; return 3; }
int yp_match(char *d, char *m, char *k, int kl, char **v, int *vl) { (void)d; (void)m; (void)k; (void)kl; *v = 0; *vl = 0; return 3; }
const char *yperr_string(int e) { return e ? "NIS is not used" : "Success"; }

/* ---- uuids ---- */

struct uuid_ { unsigned lo; unsigned short mid, hi; unsigned char ch, cl, node[6]; };
#define UOK(s) (s ? (void)(*s = 0) : (void)0)
void uuid_create(struct uuid_ *u, unsigned *s) { fail(sys2(392, u, 1)); UOK(s); }
void uuid_create_nil(struct uuid_ *u, unsigned *s) { memset(u, 0, 16); UOK(s); }
int uuid_compare(const struct uuid_ *a, const struct uuid_ *b, unsigned *s) { UOK(s); return a && b ? memcmp(a, b, 16) : (a != 0) - (b != 0); }
int uuid_equal(const struct uuid_ *a, const struct uuid_ *b, unsigned *s) { return !uuid_compare(a, b, s); }
int uuid_is_nil(const struct uuid_ *a, unsigned *s) { static const struct uuid_ z; UOK(s); return !memcmp(a, &z, 16); }
void uuid_to_string(const struct uuid_ *u, char **o, unsigned *s)
{
    UOK(s);
    if (o) asprintf(o, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", u->lo, u->mid, u->hi, u->ch, u->cl, u->node[0], u->node[1], u->node[2], u->node[3], u->node[4], u->node[5]);
}
void uuid_from_string(const char *t, struct uuid_ *u, unsigned *s)
{
    unsigned v[11];
    int i;
    memset(u, 0, 16); UOK(s);
    if (!t || !*t) return;
    if (strlen(t) != 36 || sscanf(t, "%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9, v + 10) != 11) { if (s) *s = 1; return; }
    u->lo = v[0]; u->mid = v[1]; u->hi = v[2]; u->ch = v[3]; u->cl = v[4];
    for (i = 0; i < 6; i++) u->node[i] = v[5 + i];
}
void uuid_enc_le(void *b, const struct uuid_ *u) { memcpy(b, u, 16); }
void uuid_dec_le(const void *b, struct uuid_ *u) { memcpy(u, b, 16); }
void uuid_enc_be(void *b, const struct uuid_ *u) { unsigned char *p = b; memcpy(p, u, 16); p[0] = u->lo >> 24; p[1] = u->lo >> 16; p[2] = u->lo >> 8; p[3] = u->lo; p[4] = u->mid >> 8; p[5] = u->mid; p[6] = u->hi >> 8; p[7] = u->hi; }
void uuid_dec_be(const void *b, struct uuid_ *u) { const unsigned char *p = b; memcpy(u, p, 16); u->lo = (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; u->mid = p[4] << 8 | p[5]; u->hi = p[6] << 8 | p[7]; }

/* ---- unvis: \ooo, \^c, \M-c, \M^c, \n and the like ---- */

int strnunvis(char *d, size_t n, const char *s)
{
    char *o = d, *e = d + n;
    while (*s) {
        int c = *s++, k;
        if (c == '\\' && *s) switch (c = *s++) {
            case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break; case 'b': c = '\b'; break;
            case 'a': c = '\a'; break; case 'v': c = '\v'; break; case 'f': c = '\f'; break; case 's': c = ' '; break; case 'E': c = 033; break;
            case '\n': case '$': continue;
            case '^': c = *s == '?' ? 0177 : *s & 037; if (*s) s++; break;
            case 'M': if (*s == '-' && s[1]) { c = s[1] | 0200; s += 2; } else if (*s == '^' && s[1]) { c = (s[1] == '?' ? 0177 : s[1] & 037) | 0200; s += 2; } break;
            default: if (c >= '0' && c <= '7') { for (c -= '0', k = 0; k < 2 && *s >= '0' && *s <= '7'; k++) c = c * 8 + *s++ - '0'; }
        }
        if (o + 1 >= e) { errno = ENOSPC; return -1; }
        *o++ = c;
    }
    if (o < e) *o = 0;
    return o - d;
}
int strunvis(char *d, const char *s) { return strnunvis(d, (size_t)1 << 40, s); }

/* ---- the rest ---- */

const char *fmtcheck(const char *a, const char *b)
{
    const char *p = a, *q = b;
    if (!a) return b;
    for (;;) {      /* the same conversions in the same order, whatever is around them */
        while (*p && !(*p == '%' && *++p != '%')) p++;
        while (*q && !(*q == '%' && *++q != '%')) q++;
        if (!*p) return a;
        p += strspn(p, "0123456789.-+ #'"); q += strspn(q, "0123456789.-+ #'");
        while (*p && *p == *q && strchr("hlqjztL", *p)) p++, q++;
        if (*p != *q && !(strchr("di", *p) && strchr("di", *q) && *q) && !(strchr("ouxX", *p) && strchr("ouxX", *q) && *q)) return b;
        if (*p) p++;
        if (*q) q++;
    }
}
int cap_rights_contains(const void *a, const void *b) { const unsigned long *x = a, *y = b; return (x[0] & y[0]) == y[0] && (x[1] & y[1]) == y[1]; }
void *__cpuset_alloc(size_t n) { return calloc((n + 63) / 64, 8); }
void __cpuset_free(void *p) { free(p); }
int mallctl(const char *n, void *o, size_t *ol, void *w, size_t wl) { (void)n; (void)o; (void)ol; (void)w; (void)wl; return ENOENT; }
void sdallocx(void *p, size_t n, int f) { (void)n; (void)f; free(p); }
char *__res_ntop_(void) { return 0; }

/* open_memstream: a memory file, copied out at every flush and at the close */
static struct memst { FILE *f; char **b; size_t *n; struct memst *next; } *memsts;
static void memst_sync(FILE *f)
{
    struct memst *m;
    struct stat st;
    char *p;
    for (m = memsts; m && m->f != f; m = m->next) ;
    if (!m || fstat(f->fd, &st) < 0 || !(p = realloc(*m->b, st.st_size + 1))) return;
    if (st.st_size) pread(f->fd, p, st.st_size, 0);
    p[st.st_size] = 0;
    *m->b = p; *m->n = st.st_size;
}
FILE *open_memstream(char **b, size_t *n)
{
    int fd = memfd_create("memstream", 1);
    struct memst *m = malloc(sizeof *m);
    if (fd < 0 || !m || !(m->f = fdopen(fd, "w+"))) { free(m); if (fd >= 0) close(fd); return 0; }
    m->b = b; m->n = n; m->next = memsts; memsts = m;
    *b = calloc(1, 1); *n = 0;
    return m->f;
}
static void memst_close(FILE *f)
{
    struct memst **p, *m;
    if (!memsts) return;
    memst_sync(f);
    for (p = &memsts; (m = *p); p = &m->next) if (m->f == f) { *p = m->next; free(m); return; }
}
