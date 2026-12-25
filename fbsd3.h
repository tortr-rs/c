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

/* where a thread's stack is: a javascript engine watches it */
int pthread_attr_get_np(unsigned long th, void *a)
{
    struct thr *t = THR(th);
    if (th == tp_addr) {
        unsigned long top = 0;
        size_t l = sizeof top;
        struct rlimit r;
        if (sysctlbyname("kern.usrstack", &top, &l, 0, 0) < 0 || getrlimit(RLIMIT_STACK, &r) < 0) return EINVAL;
        TA(a)->stacksize = r.rlim_cur; TA(a)->stackaddr = (char *)top - r.rlim_cur;
    } else { TA(a)->stacksize = t->stacksz; TA(a)->stackaddr = (char *)t->map + 4096; }
    TA(a)->detach = t->state == 1;
    return 0;
}

/* ---- the resolver: one question to each name server of resolv.conf, the raw answer back ---- */

int __dn_skipname(const unsigned char *p, const unsigned char *e)
{
    const unsigned char *s = p;
    while (p < e) { if (!*p) return p + 1 - s; if ((*p & 0xc0) == 0xc0) return p + 2 <= e ? p + 2 - s : -1; p += *p + 1; }
    return -1;
}
int __dn_expand(const unsigned char *m, const unsigned char *e, const unsigned char *c, char *d, int l)
{
    const unsigned char *p = c;
    int used = -1, hops = 0, n = 0, i;
    if (l < 1) return -1;
    while (p < e && *p) {
        if ((*p & 0xc0) == 0xc0) {
            if (p + 2 > e || ++hops > 64) return -1;
            if (used < 0) used = p + 2 - c;
            p = m + ((p[0] & 0x3f) << 8 | p[1]);
            continue;
        }
        if (*p > 63 || p + *p >= e || n + *p + 2 > l) return -1;
        if (n) d[n++] = '.';
        for (i = 0; i < *p; i++) d[n++] = p[1 + i];
        p += *p + 1;
    }
    if (p >= e) return -1;
    d[n] = 0;
    return used < 0 ? p + 1 - c : used;
}
static int res_ask(const char *ns, const unsigned char *q, int ql, unsigned char *a, int al, int tcp)
{
    struct sockaddr_in s4 = { 0 };
    struct sockaddr_in6 s6 = { 0 };
    struct sockaddr *sa = (void *)&s4;
    socklen_t sl = sizeof s4;
    struct pollfd p = { 0 };
    int n = -1, got = 0;
    if (inet_pton(AF_INET, ns, &s4.sin_addr) == 1) { s4.sin_len = sizeof s4; s4.sin_family = AF_INET; s4.sin_port = htons(53); }
    else if (inet_pton(AF_INET6, ns, &s6.sin6_addr) == 1) { s6.sin6_len = sizeof s6; s6.sin6_family = AF_INET6; s6.sin6_port = htons(53); sa = (void *)&s6; sl = sizeof s6; }
    else return -1;
    if ((p.fd = socket(sa->sa_family, (tcp ? SOCK_STREAM : SOCK_DGRAM) | SOCK_CLOEXEC, 0)) < 0) return -1;
    if (connect(p.fd, sa, sl) < 0) goto out;
    p.events = POLLIN;
    if (!tcp) {
        if (write(p.fd, q, ql) != ql) goto out;
        while (poll(&p, 1, 3000) > 0 && (n = read(p.fd, a, al)) >= 0) if (n >= 12 && a[0] == q[0] && a[1] == q[1]) break;
        if (n < 12) n = -1;
    } else {
        unsigned char h[2] = { ql >> 8, ql };
        int want;
        if (write(p.fd, h, 2) != 2 || write(p.fd, q, ql) != ql) goto out;
        while (got < 2 && poll(&p, 1, 3000) > 0) { int k = read(p.fd, h + got, 2 - got); if (k <= 0) goto out; got += k; }
        if (got < 2) goto out;
        want = h[0] << 8 | h[1];
        if (want > al) want = al;
        for (got = 0; got < want && poll(&p, 1, 3000) > 0; ) { int k = read(p.fd, a + got, want - got); if (k <= 0) break; got += k; }
        n = got == want && got >= 12 ? got : -1;
    }
out:
    close(p.fd);
    return n;
}
static int res_ask_all(const unsigned char *q, int ql, unsigned char *a, int al)
{
    char l[256], ns[3][64];
    int n = 0, i, t, r = -1;
    FILE *f = fopen("/etc/resolv.conf", "r");
    while (f && n < 3 && fgets(l, sizeof l, f)) if (sscanf(l, "nameserver %63s", ns[n]) == 1) n++;
    if (f) fclose(f);
    if (!n) strcpy(ns[n++], "127.0.0.1");
    for (t = 0; t < 2; t++) for (i = 0; i < n; i++) if ((r = res_ask(ns[i], q, ql, a, al, 0)) > 0) {
        if (a[2] & 2) { int k = res_ask(ns[i], q, ql, a, al, 1); if (k > 0) r = k; }     /* cut short: by TCP */
        return r;
    }
    h_errno = 2;        /* TRY_AGAIN */
    return -1;
}
int __res_nmkquery(void *st, int op, const char *d, int c, int t, const unsigned char *x, int xl, const unsigned char *nr, unsigned char *b, int bl)
{
    unsigned char *p = b + 12;
    unsigned short id;
    (void)st; (void)x; (void)xl; (void)nr;
    if (bl < 12 + (int)strlen(d) + 6) return -1;
    memset(b, 0, 12);
    arc4random_buf(&id, 2);
    b[0] = id >> 8; b[1] = id; b[2] = op << 3 | 1; b[5] = 1;
    while (*d) {
        size_t k = strcspn(d, ".");
        if (!k || k > 63) return -1;
        *p++ = k; memcpy(p, d, k); p += k; d += k;
        if (*d == '.') d++;
    }
    *p++ = 0; *p++ = t >> 8; *p++ = t; *p++ = c >> 8; *p++ = c;
    return p - b;
}
int __res_nsend(void *st, const unsigned char *q, int ql, unsigned char *a, int al) { (void)st; return res_ask_all(q, ql, a, al); }
int __res_nquery(void *st, const char *d, int c, int t, unsigned char *a, int al)
{
    unsigned char q[512];
    int ql = __res_nmkquery(st, 0, d, c, t, 0, 0, 0, q, sizeof q), n;
    if (ql < 0) { h_errno = 3; return -1; }
    if ((n = res_ask_all(q, ql, a, al)) < 0) return -1;
    if (a[3] & 15 || !(a[6] | a[7])) { h_errno = (a[3] & 15) == 3 ? 1 : (a[3] & 15) == 2 ? 2 : a[3] & 15 ? 3 : 4; return -1; }
    return n;
}
int __res_nsearch(void *st, const char *d, int c, int t, unsigned char *a, int al) { return __res_nquery(st, d, c, t, a, al); }
int __res_query(const char *d, int c, int t, unsigned char *a, int al) { return __res_nquery(0, d, c, t, a, al); }
int __res_search(const char *d, int c, int t, unsigned char *a, int al) { return __res_nquery(0, d, c, t, a, al); }
int __res_send(const unsigned char *q, int ql, unsigned char *a, int al) { return res_ask_all(q, ql, a, al); }
void __res_ndestroy(void *st) { (void)st; }
void __res_setservers(void *st, const void *s, int n) { (void)st; (void)s; (void)n; }
ALIAS(res_query, __res_query); ALIAS(res_nsearch, __res_nsearch); ALIAS(dn_expand, __dn_expand); ALIAS(res_nquery, __res_nquery);

/* ---- /etc/services, and the reentrant forms ---- */

static int serv_find(const char *n, int port, const char *pr, struct servent *r, char *b, size_t bl, struct servent **out)
{
    static char *none[1];
    char l[256];
    FILE *f = fopen("/etc/services", "r");
    *out = 0;
    while (f && fgets(l, sizeof l, f)) {
        char nm[64], pp[16], *a, *sv;
        int p, hit;
        l[strcspn(l, "#\n")] = 0;
        if (sscanf(l, "%63s %d/%15s", nm, &p, pp) != 3 || (pr && strcmp(pr, pp))) continue;
        hit = n ? !strcmp(n, nm) : htons(p) == port;
        if (!hit && n) for (strtok_r(l, " \t", &sv), strtok_r(0, " \t", &sv); (a = strtok_r(0, " \t", &sv)); ) hit |= !strcmp(a, n);
        if (!hit) continue;
        fclose(f);
        if (strlen(nm) + strlen(pp) + 2 > bl) return ERANGE;
        r->s_name = strcpy(b, nm); r->s_proto = strcpy(b + strlen(nm) + 1, pp); r->s_aliases = none; r->s_port = htons(p);
        *out = r;
        return 0;
    }
    if (f) fclose(f);
    return 0;
}
int getservbyname_r(const char *n, const char *p, struct servent *r, char *b, size_t l, struct servent **o) { return serv_find(n, 0, p, r, b, l, o); }
int getservbyport_r(int n, const char *p, struct servent *r, char *b, size_t l, struct servent **o) { return serv_find(0, n, p, r, b, l, o); }
struct servent *getservbyport(int n, const char *p) { static struct servent s, *o; static char b[96]; return serv_find(0, n, p, &s, b, sizeof b, &o) ? 0 : o; }
struct servent *fb_getservbyname(const char *n, const char *p) __asm__("getservbyname");
struct servent *fb_getservbyname(const char *n, const char *p) { static struct servent s, *o; static char b[96]; return serv_find(n, 0, p, &s, b, sizeof b, &o) ? 0 : o; }
int getprotobyname_r(const char *n, struct protoent_ *r, char *b, size_t l, struct protoent_ **o) { struct protoent_ *p = getprotobyname(n); (void)b; (void)l; if (p) *r = *p; *o = p ? r : 0; return 0; }
int getprotobynumber_r(int n, struct protoent_ *r, char *b, size_t l, struct protoent_ **o) { struct protoent_ *p = getprotobynumber(n); (void)b; (void)l; if (p) *r = *p; *o = p ? r : 0; return 0; }
int gethostbyname_r(const char *n, struct hostent *r, char *b, size_t l, struct hostent **o, int *e)
{
    struct hostent *h = gethostbyname(n);
    (void)b; (void)l;
    if (h) *r = *h; else *e = h_errno;
    *o = h ? r : 0;
    return h ? 0 : ENOENT;
}
int gethostbyaddr_r(const void *a, unsigned al, int t, struct hostent *r, char *b, size_t l, struct hostent **o, int *e) { (void)a; (void)al; (void)t; (void)r; (void)b; (void)l; *o = 0; *e = 1; return ENOENT; }

int mount(const char *type, const char *dir, int fl, void *data) { return fail(sys4(21, type, dir, fl, data)); }
CTX(sendfile, 393)      /* seven arguments: the last is where the call left it, on the stack */

/* ---- more names ---- */

int check_utility_compat(const char *u) { (void)u; return 0; }
wchar_t *wcsncat(wchar_t *d, const wchar_t *s, size_t n) { size_t l = wcslen(d), k = wcsnlen(s, n); memcpy(d + l, s, k * sizeof *d); d[l + k] = 0; return d; }
wchar_t *wcspbrk(const wchar_t *s, const wchar_t *a) { for (; *s; s++) if (wcschr(a, *s)) return (wchar_t *)s; return 0; }
/* vis with characters of the caller's to encode as well */
static char *svis_(char *d, int c, int fl, int nx, const char *x)
{
    if (c && strchr(x, c)) { *d++ = '\\'; { *d++ = '0' + (c >> 6 & 3); *d++ = '0' + (c >> 3 & 7); *d++ = '0' + (c & 7); } *d = 0; return d; }
    return vis_(d, c, fl, nx);
}
char *svis(char *d, int c, int fl, int nx, const char *x) { return svis_(d, c & 255, fl, nx, x); }
int strsvisx(char *d, const char *s, size_t n, int fl, const char *x) { char *p = d; *d = 0; while (n--) { p = svis_(p, *s & 255, fl, n ? s[1] : 0, x); s++; } *p = 0; return p - d; }
int strsvis(char *d, const char *s, int fl, const char *x) { return strsvisx(d, s, strlen(s), fl, x); }
int strsnvisx(char *d, size_t dl, const char *s, size_t n, int fl, const char *x)
{
    char *t = malloc(n * 4 + 1);
    int l;
    if (!t) return -1;
    l = strsvisx(t, s, n, fl, x);
    if ((size_t)l >= dl) { free(t); errno = ENOSPC; return -1; }
    memcpy(d, t, l + 1);
    free(t);
    return l;
}
int strsnvis(char *d, size_t dl, const char *s, int fl, const char *x) { return strsnvisx(d, dl, s, strlen(s), fl, x); }
int strsenvisx(char *d, size_t dl, const char *s, size_t n, int fl, const char *x, int *err) { (void)err; return strsnvisx(d, dl, s, n, fl, x); }
int strenvisx(char *d, size_t dl, const char *s, size_t n, int fl, int *err) { (void)err; return strsnvisx(d, dl, s, n, fl, ""); }

/* NI_: NUMERICHOST 2, NAMEREQD 4, NUMERICSERV 8, DGRAM 0x10. there is no lookup by address: a number is the name */
int getnameinfo(const struct sockaddr *sa, socklen_t l, char *host, size_t hl, char *serv, size_t sl, int fl)
{
    char b[128];
    (void)l;
    if (sa->sa_family == 18) {          /* a link: its name, or its address */
        const struct sdl_ *d = (const void *)sa;
        if (host && hl) {
            if (d->nlen) snprintf(host, hl, "%.*s", d->nlen, d->data);
            else if (!d->alen) snprintf(host, hl, "link#%d", d->index);
            else { int i, n = 0; for (i = 0; i < d->alen && n + 4 < (int)sizeof b; i++) n += sprintf(b + n, i ? ":%02x" : "%02x", (unsigned char)d->data[i]); strlcpy(host, b, hl); }
        }
        if (serv && sl) *serv = 0;
        return 0;
    }
    if (sa->sa_family == AF_UNIX) { if (host && hl) strlcpy(host, "localhost", hl); if (serv && sl) strlcpy(serv, sa->sa_data, sl); return 0; }
    if (sa->sa_family != AF_INET && sa->sa_family != AF_INET6) return 5;     /* EAI_FAMILY */
    if (host && hl) {
        const struct sockaddr_in6 *s6 = (const void *)sa;
        if (fl & 4) return 8;           /* EAI_NONAME */
        if (sa->sa_family == AF_INET) inet_ntop(AF_INET, &((const struct sockaddr_in *)sa)->sin_addr, b, sizeof b);
        else {
            struct in6_addr a = s6->sin6_addr;
            unsigned char *x = (void *)&a;
            unsigned sc = s6->sin6_scope_id;
            char nm[32];
            if (x[0] == 0xfe && (x[1] & 0xc0) == 0x80) { if (!sc) sc = x[2] << 8 | x[3]; x[2] = x[3] = 0; }      /* the kernel keeps it inside */
            inet_ntop(AF_INET6, &a, b, sizeof b);
            if (sc) { if (if_indextoname(sc, nm)) snprintf(b + strlen(b), 40, "%%%s", nm); else snprintf(b + strlen(b), 40, "%%%u", sc); }
        }
        if (strlcpy(host, b, hl) >= hl) return 14;      /* EAI_OVERFLOW */
    }
    if (serv && sl) {
        int port = ((const struct sockaddr_in *)sa)->sin_port;
        struct servent *s = fl & 8 ? 0 : getservbyport(port, fl & 0x10 ? "udp" : "tcp");
        if (s) strlcpy(serv, s->s_name, sl); else snprintf(serv, sl, "%d", ntohs(port));
    }
    return 0;
}

/* ---- MAC labels: this libc has none, and says so ---- */

#define MACNO(n) int n() { errno = ENOSYS; return -1; }
MACNO(mac_prepare) MACNO(mac_prepare_type) MACNO(mac_prepare_ifnet_label) MACNO(mac_prepare_process_label) MACNO(mac_prepare_packet_label)
MACNO(mac_get_pid) MACNO(mac_get_proc) MACNO(mac_get_peer) MACNO(mac_execve)

/* ---- wordexp: tilde, $NAME and ${NAME}, quotes and globs. a command to run is refused, WRDE_CMDSUB ---- */

struct wexp { size_t wordc; char **wordv; size_t offs; char *strings; size_t nbytes; };
static int wx_add(struct wexp *w, char *s)
{
    char **v = realloc(w->wordv, (w->offs + w->wordc + 2) * sizeof *v);
    size_t i;
    if (!v) return 4;
    if (!w->wordv) for (i = 0; i < w->offs; i++) v[i] = 0;
    w->wordv = v;
    v[w->offs + w->wordc++] = s;
    v[w->offs + w->wordc] = 0;
    return 0;
}
void wordfree(struct wexp *w)
{
    size_t i;
    for (i = 0; w->wordv && i < w->wordc; i++) free(w->wordv[w->offs + i]);
    free(w->wordv); w->wordv = 0; w->wordc = 0;
}
int wordexp(const char *p, struct wexp *w, int fl)
{
    size_t cap = strlen(p) * 2 + 256, n = 0;
    char *b = malloc(cap), *g = malloc(cap);        /* the word, and it as a pattern: what was quoted is escaped */
    size_t gn = 0;
    int in = 0, q = 0, magic = 0, err = 0, start = 1;
    if (fl & 8) wordfree(w);
    if (!(fl & 1)) { w->wordc = 0; w->wordv = 0; if (!(fl & 2)) w->offs = 0; w->strings = 0; w->nbytes = 0; }
    if (!b || !g) { free(b); free(g); return 4; }
#define WPUT(c, lit) do { char c_ = (c); \
        if (gn + 4 > cap) { cap *= 2; b = realloc(b, cap); g = realloc(g, cap); if (!b || !g) return 4; } \
        if ((lit) && strchr("*?[]\\{}~", c_)) g[gn++] = '\\'; \
        b[n++] = c_; g[gn++] = c_; in = 1; } while (0)
    for (;; p++) {
        if (!*p || (!q && strchr(" \t\n", *p))) {
            if (in) {
                b[n] = g[gn] = 0;
                if (magic) {
                    glob_t gl = { 0 };
                    size_t i;
                    if (!c_glob(g, 0, 0, &gl) && gl.gl_pathc) for (i = 0; i < gl.gl_pathc && !err; i++) err = wx_add(w, strdup(gl.gl_pathv[i]));
                    else err = wx_add(w, strdup(b));
                    c_globfree(&gl);
                } else err = wx_add(w, strdup(b));
                if (err) break;
            }
            n = gn = 0; in = magic = 0; start = 1;
            if (!*p) { if (q) err = 6; break; }
            continue;
        }
        if (start && !q && *p == '~') {
            size_t l = strcspn(p + 1, "/ \t\n\"'$\\");
            const char *h = 0;
            if (!l) h = getenv("HOME");
            else { char u[64]; struct passwd *pw; snprintf(u, sizeof u, "%.*s", (int)l, p + 1); if ((pw = getpwnam(u))) h = pw->pw_dir; }
            start = 0;
            if (h) { while (*h) WPUT(*h++, 1); p += l; continue; }
        }
        start = 0;
        if (q != '\'' && *p == '\\' && p[1]) {
            p++;
            if (q == '"' && !strchr("$`\"\\\n", *p)) WPUT('\\', 1);
            if (*p != '\n') WPUT(*p, 1);
        } else if (!q && (*p == '\'' || *p == '"')) { q = *p; in = 1; }
        else if (q && *p == q) q = 0;
        else if (q != '\'' && (*p == '`' || (*p == '$' && p[1] == '('))) { err = 3; break; }
        else if (q != '\'' && *p == '$' && (p[1] == '{' || isalpha((unsigned char)p[1]) || p[1] == '_')) {
            char nm[128];
            const char *s = p + 1 + (p[1] == '{'), *e = s, *v;
            while (isalnum((unsigned char)*e) || *e == '_') e++;
            if (p[1] == '{' && *e != '}') { err = 6; break; }
            snprintf(nm, sizeof nm, "%.*s", (int)(e - s), s);
            if (!(v = getenv(nm)) && fl & 0x20) { err = 2; break; }
            for (; v && *v; v++) {
                if (!q && strchr(" \t\n", *v)) { if (in) { b[n] = 0; if ((err = wx_add(w, strdup(b)))) break; } n = gn = 0; in = 0; continue; }
                WPUT(*v, q);
            }
            if (err) break;
            p = p[1] == '{' ? e : e - 1;
        } else if (!q && strchr("|&;<>(){}", *p)) { err = 1; break; }
        else { if (!q && strchr("*?[", *p)) magic = 1; WPUT(*p, q); }
    }
#undef WPUT
    free(b); free(g);
    if (!err && !w->wordv) { w->wordv = calloc(w->offs + 1, sizeof(char *)); if (!w->wordv) err = 4; }
    return err;
}

/* ---- the odd ones ---- */

const char *const sys_siglist[33] = { "Signal 0", "Hangup", "Interrupt", "Quit", "Illegal instruction", "Trace/BPT trap", "Abort trap", "EMT trap",
    "Floating point exception", "Killed", "Bus error", "Segmentation fault", "Bad system call", "Broken pipe", "Alarm clock", "Terminated",
    "Urgent I/O condition", "Suspended (signal)", "Suspended", "Continued", "Child exited", "Stopped (tty input)", "Stopped (tty output)",
    "I/O possible", "Cputime limit exceeded", "Filesize limit exceeded", "Virtual timer expired", "Profiling timer expired",
    "Window size changes", "Information request", "User defined signal 1", "User defined signal 2", "Unknown signal" };
void *getdiskbyname(const char *n) { (void)n; return 0; }
void *dbopen(const char *f, int fl, int m, int t, const void *i) { (void)f; (void)fl; (void)m; (void)t; (void)i; errno = EOPNOTSUPP; return 0; }
void *dbm_open(const char *f, int fl, int m) { (void)f; (void)fl; (void)m; errno = EOPNOTSUPP; return 0; }
char *fdevname_r(int fd, char *b, int n) { struct { int len; void *buf; } a = { n, b }; return ioctl(fd, 0x80106678, &a) < 0 ? 0 : b; }     /* FIODGNAME */
int getpwent_r(struct passwd *pw, char *b, size_t n, struct passwd **r)
{
    struct passwd *p = getpwent();
    *r = 0;
    return p ? copy_pw(p, pw, b, n, r) : 0;
}
void herror(const char *s) { static const char *const e[] = { "Resolver Error 0 (no error)", "Unknown host", "Host name lookup failure", "Unknown server error", "No address associated with name" }; fprintf(stderr, "%s%s%s\n", s && *s ? s : "", s && *s ? ": " : "", e[h_errno >= 0 && h_errno < 5 ? h_errno : 0]); }
const char *__hstrerror(int e) { static const char *const m[] = { "Resolver Error 0 (no error)", "Unknown host", "Host name lookup failure", "Unknown server error", "No address associated with name" }; return m[e >= 0 && e < 5 ? e : 0]; }
unsigned __inet_makeaddr_(unsigned n, unsigned h) { return htonl((n < 128 ? n << 24 : n < 65536 ? n << 16 : n < 1 << 24 ? n << 8 : n) | h); }
int __b64_ntop(const unsigned char *s, size_t n, char *d, size_t dl)
{
    static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0;
    for (; n; ) {
        unsigned v = s[0] << 16 | (n > 1 ? s[1] << 8 : 0) | (n > 2 ? s[2] : 0);
        if (o + 5 > dl) return -1;
        d[o++] = t[v >> 18]; d[o++] = t[v >> 12 & 63]; d[o++] = n > 1 ? t[v >> 6 & 63] : '='; d[o++] = n > 2 ? t[v & 63] : '=';
        s += n < 3 ? n : 3; n -= n < 3 ? n : 3;
    }
    if (o >= dl) return -1;
    d[o] = 0;
    return o;
}
int __b64_pton(const char *s, unsigned char *d, size_t dl)
{
    static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned v = 0;
    int k = 0, pad = 0;
    size_t o = 0;
    for (; *s; s++) {
        const char *p;
        if (strchr(" \t\r\n", *s)) continue;
        if (*s == '=') { pad++; continue; }
        if (pad || !(p = strchr(t, *s))) return -1;
        v = v << 6 | (unsigned)(p - t);
        if (++k % 4 == 1) continue;
        if (d) { if (o >= dl) return -1; d[o] = v >> (k % 4 == 2 ? 4 : k % 4 == 3 ? 2 : 0); }
        o++;
    }
    return (k + pad) % 4 || pad > 2 ? -1 : (int)o;
}

/* wide scanf: the text and the format in UTF-8, what %ls and %lc give back is c_scan's business */
int vswscanf(const wchar_t *s, const wchar_t *f, va_list ap)
{
    size_t n = wcslen(s) * 4 + 1, m = wcslen(f) * 4 + 1;
    char *a = malloc(n), *b = malloc(m);
    int r = -1;
    if (a && b && wcstombs(a, s, n) != (size_t)-1 && wcstombs(b, f, m) != (size_t)-1) r = vsscanf(a, b, ap);
    free(a); free(b);
    return r;
}
int swscanf(const wchar_t *s, const wchar_t *f, ...) { va_list ap; int r; va_start(ap, f); r = vswscanf(s, f, ap); va_end(ap); return r; }

/* /etc/ttys: name, "command", type, then on, off, secure, window="..", group=.. and so on */
struct ttyent { char *ty_name, *ty_getty, *ty_type; int ty_status; char *ty_window, *ty_comment, *ty_group; };
static FILE *c_ttys;
/* the word at *p, its quotes gone, and *p at the next. 0 when there is none */
static char *tty_word(char **p)
{
    char *s = *p, *w, *d;
    int q = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) { *p = s; return 0; }
    for (w = d = s; *s && (q || (*s != ' ' && *s != '\t')); s++) {
        if (*s == '"') { q = !q; continue; }
        if (q && *s == '\\' && s[1] == '"') s++;
        *d++ = *s;
    }
    if (*s) s++;
    *d = 0; *p = s;
    return w;
}
int setttyent(void) { if (c_ttys) rewind(c_ttys); else c_ttys = fopen("/etc/ttys", "re"); return c_ttys != 0; }
int endttyent(void) { int r = 1; if (c_ttys) { r = fclose(c_ttys) != EOF; c_ttys = 0; } return r; }
struct ttyent *getttyent(void)
{
    static struct ttyent t;
    static char *line;
    static size_t cap;
    static const struct { const char *n; int set, clr; } f[] = { { "off", 0, 1 }, { "on", 1, 0 }, { "secure", 2, 0 }, { "insecure", 0, 2 },
        { "dialup", 4, 0 }, { "network", 8, 0 }, { "onifexists", 0x10, 0 }, { "onifconsole", 0x20, 0 } };
    char *p, *w, *c;
    ssize_t n;
    size_t i;
    if (!c_ttys && !setttyent()) return 0;
    do {
        if ((n = getline(&line, &cap, c_ttys)) < 0) return 0;
        if (n && line[n - 1] == '\n') line[n - 1] = 0;
        for (p = line; *p == ' ' || *p == '\t'; p++) ;
    } while (!*p || *p == '#');
    memset(&t, 0, sizeof t);
    t.ty_group = (char *)"none";
    c = 0;
    { int q = 0; char *s; for (s = p; *s; s++) if (*s == '"') q = !q; else if (*s == '#' && !q) { *s = 0; c = s + 1; break; } }
    t.ty_name = tty_word(&p);
    if ((t.ty_getty = tty_word(&p))) t.ty_type = tty_word(&p);
    while (t.ty_type && (w = tty_word(&p))) {
        for (i = 0; i < sizeof f / sizeof *f; i++) if (!strcmp(w, f[i].n)) { t.ty_status = (t.ty_status & ~f[i].clr) | f[i].set; break; }
        if (i < sizeof f / sizeof *f) continue;
        if (!strncmp(w, "window=", 7)) t.ty_window = w + 7;
        else if (!strncmp(w, "group=", 6)) t.ty_group = w + 6;
        else break;
    }
    if (t.ty_status & 0x10) {           /* on if there is such a device */
        char d[64];
        struct stat st;
        snprintf(d, sizeof d, "/dev/%s", t.ty_name);
        if (!stat(d, &st)) t.ty_status |= 1;
    }
    if (t.ty_status & 0x20) {           /* on if it is a console: kern.console is "in use,/available," */
        char b[256], *e, *k;
        size_t l = sizeof b - 1;
        if (!sysctlbyname("kern.console", b, &l, 0, 0)) {
            b[l < sizeof b ? l : sizeof b - 1] = 0;
            if ((e = strchr(b, '/'))) *e = 0;
            for (k = strtok_r(b, ",", &e); k; k = strtok_r(0, ",", &e)) if (!strcmp(k, t.ty_name)) t.ty_status |= 1;
        }
    }
    if (c) { while (*c == ' ' || *c == '\t') c++; if (*c) t.ty_comment = c; }
    return &t;
}
struct ttyent *getttynam(const char *n)
{
    struct ttyent *t;
    if (!strncmp(n, "/dev/", 5)) n += 5;
    if (!setttyent()) return 0;
    while ((t = getttyent()) && strcmp(n, t->ty_name)) ;
    endttyent();
    return t;
}
int isdialuptty(const char *n) { struct ttyent *t = getttynam(n); return t && t->ty_status & 4; }
int isnettty(const char *n) { struct ttyent *t = getttynam(n); return t && t->ty_status & 8; }
