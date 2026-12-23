/* regex.h: the regex API glibc's and musl's programs call, on c.h's matcher. included at the end of ld.c.
 * both libcs have a 64 byte regex_t and REG_NEWLINE 4, REG_NOSUB 8 (c.h swaps those two). musl keeps re_nsub at 0
 * and 64-bit offsets, which is c.h's own layout; glibc keeps re_nsub at 48 and 32-bit offsets, and its regex_t is
 * GNU's re_pattern_buffer, which re_compile_pattern and re_search use too. for glibc the c.h regex_t hangs off
 * the buffer pointer at 0. */

static int cflags_(int f) { return (f & 3) | (f & 4 ? REG_NEWLINE : 0) | (f & 8 ? REG_NOSUB : 0); }

/* glibc's re_pattern_buffer */
struct gre { regex_t *rx; size_t allocated, used; unsigned long syntax; char *fastmap; unsigned char *translate; size_t re_nsub; unsigned char bits; };
#define GRE_REGS(b) (((b)->bits >> 1) & 3)
#define GRE_NOSUB 0x10
#define GRE_NOTBOL 0x20
#define GRE_NOTEOL 0x40
#define GRE_NEWLINE 0x80

#ifdef __FreeBSD__
/* freebsd regex_t; ours hangs off re_g */
struct fre { int magic; size_t re_nsub; const char *endp; regex_t *rx; };
int regcomp(void *re, const char *p, int fl)
{
    struct fre *f = re;
    regex_t *r = malloc(sizeof *r);
    int e;
    if (!r) return 12;              /* REG_ESPACE */
    if ((e = c_stub_regcomp(r, p, fl))) { free(r); return e; }
    f->magic = 62053; f->re_nsub = r->re_nsub; f->endp = 0; f->rx = r;
    return 0;
}
int regexec(const void *re, const char *s, size_t n, void *pm, int ef) { return c_stub_regexec(((const struct fre *)re)->rx, s, n, pm, ef); }
void regfree(void *re) { struct fre *f = re; if (f->rx) { c_stub_regfree(f->rx); free(f->rx); f->rx = 0; } }
size_t regerror(int e, const void *re, char *b, size_t n) { (void)re; return c_stub_regerror(e, 0, b, n); }
#else
int regcomp(void *re, const char *p, int fl)
{
    regex_t *r;
    int e;
    if (musl_abi) return c_stub_regcomp(re, p, cflags_(fl));
    r = malloc(sizeof *r);
    if ((e = c_stub_regcomp(r, p, cflags_(fl)))) { free(r); return e; }
    memset(re, 0, sizeof(struct gre));
    ((struct gre *)re)->rx = r;
    ((struct gre *)re)->re_nsub = r->re_nsub;
    if (fl & 8) ((struct gre *)re)->bits |= GRE_NOSUB;
    if (fl & 4) ((struct gre *)re)->bits |= GRE_NEWLINE;
    return 0;
}

int regexec(const void *re, const char *s, size_t n, void *pm, int ef)
{
    regmatch_t tmp[32];
    const struct gre *g = re;
    size_t i;
    int e;
    if (musl_abi) return c_stub_regexec(re, s, n, pm, ef);
    if (n > 32) n = 32;
    if (ef & 4) { tmp[0].rm_so = ((int *)pm)[0]; tmp[0].rm_eo = ((int *)pm)[1]; }
    e = c_stub_regexec(g->rx, s, (g->bits & GRE_NOSUB) ? 0 : n, (g->bits & GRE_NOSUB) ? 0 : tmp, ef);
    if (!e && pm && !(g->bits & GRE_NOSUB))
        for (i = 0; i < n; i++) { ((int *)pm)[2 * i] = tmp[i].rm_so; ((int *)pm)[2 * i + 1] = tmp[i].rm_eo; }
    return e;
}

void regfree(void *re)
{
    if (musl_abi) { c_stub_regfree(re); return; }
    if (((struct gre *)re)->rx) { c_stub_regfree(((struct gre *)re)->rx); free(((struct gre *)re)->rx); ((struct gre *)re)->rx = 0; }
}

size_t regerror(int e, const void *re, char *b, size_t n) { (void)re; return c_stub_regerror(e, 0, b, n); }
#endif

/* ---- GNU's interface ---- */

unsigned long re_syntax_options;
#define RE_ICASE (1UL << 22)
#define RE_NO_BK_PARENS (1UL << 13)
#define RE_NO_SUB (1UL << 25)
struct re_registers { unsigned num_regs; int *start, *end; };

unsigned long re_set_syntax(unsigned long s) { unsigned long o = re_syntax_options; re_syntax_options = s; return o; }

const char *re_compile_pattern(const char *p, size_t len, void *buf)
{
    struct gre *g = buf;
    char *pat = malloc(len + 1);
    regex_t *r = malloc(sizeof *r);
    unsigned long syn = re_syntax_options;
    int e, fl = (syn & RE_NO_BK_PARENS ? REG_EXTENDED : 0) | (syn & RE_ICASE ? REG_ICASE : 0) | (g->bits & GRE_NEWLINE ? REG_NEWLINE : 0);
    static char msg[128];
    memcpy(pat, p, len); pat[len] = 0;
    if (g->rx) { c_stub_regfree(g->rx); free(g->rx); g->rx = 0; }
    e = c_stub_regcomp(r, pat, fl);
    free(pat);
    if (e) { c_stub_regerror(e, r, msg, sizeof msg); free(r); return msg; }
    g->rx = r;
    g->syntax = syn;
    g->re_nsub = r->re_nsub;
    g->bits &= ~(3 << 1);               /* regs_allocated: REGS_UNALLOCATED */
    if (syn & RE_NO_SUB) g->bits |= GRE_NOSUB;
    return 0;
}

static int fill_regs(struct gre *g, struct re_registers *regs, const regmatch_t *m, size_t n)
{
    size_t i, need = g->re_nsub + 1;
    int how = GRE_REGS(g);
    if (!regs || (g->bits & GRE_NOSUB)) return 0;
    if (how == 0) {                     /* REGS_UNALLOCATED: ours to allocate */
        size_t k = need > 30 ? need : 30;
        regs->start = malloc(k * sizeof(int)); regs->end = malloc(k * sizeof(int));
        regs->num_regs = k;
        g->bits = (g->bits & ~(3 << 1)) | (1 << 1);
    } else if (how == 1 && regs->num_regs < need) {
        regs->start = realloc(regs->start, need * sizeof(int)); regs->end = realloc(regs->end, need * sizeof(int));
        regs->num_regs = need;
    }
    for (i = 0; i < regs->num_regs; i++) {
        if (i < n && i < need) { regs->start[i] = m[i].rm_so; regs->end[i] = m[i].rm_eo; }
        else regs->start[i] = regs->end[i] = -1;
    }
    return 0;
}

/* one try at position at: the match, if it starts exactly there when anchored */
static int re_try(struct gre *g, const char *s, int size, int at, regmatch_t *m, size_t n)
{
    int ef = 4;                         /* REG_STARTEND */
    if (at > 0 && !((g->bits & GRE_NEWLINE) && s[at - 1] == '\n')) ef |= 1;     /* ^ only at the real start */
    if (g->bits & GRE_NOTBOL) ef |= 1;
    if (g->bits & GRE_NOTEOL) ef |= 2;
    m[0].rm_so = at; m[0].rm_eo = size;
    return c_stub_regexec(g->rx, s, n, m, ef);
}

int re_search(void *buf, const char *s, int size, int start, int range, struct re_registers *regs)
{
    struct gre *g = buf;
    regmatch_t m[32];
    size_t n = g->re_nsub + 1 > 32 ? 32 : g->re_nsub + 1;
    int last = start + range, step = range < 0 ? -1 : 1, at;
    if (!g->rx || start < 0 || start > size) return -1;
    if (last < 0) last = 0;
    if (last > size) last = size;
    if (step > 0) {                     /* forward: regexec finds the leftmost match itself */
        if (re_try(g, s, size, start, m, n)) return -1;
        if (m[0].rm_so > last) return -1;
        fill_regs(g, regs, m, n);
        return m[0].rm_so;
    }
    for (at = start; at >= last; at--) {
        if (!re_try(g, s, size, at, m, n) && m[0].rm_so == at) { fill_regs(g, regs, m, n); return at; }
    }
    return -1;
}

int re_match(void *buf, const char *s, int size, int start, struct re_registers *regs)
{
    struct gre *g = buf;
    regmatch_t m[32];
    size_t n = g->re_nsub + 1 > 32 ? 32 : g->re_nsub + 1;
    if (!g->rx || re_try(g, s, size, start, m, n) || m[0].rm_so != start) return -1;
    fill_regs(g, regs, m, n);
    return m[0].rm_eo - start;
}

/* the two-string forms, for text that is in two pieces: joined, then searched */
int re_search_2(void *buf, const char *a, int al, const char *b, int bl, int start, int range, struct re_registers *regs, int stop)
{
    char *j = malloc(al + bl + 1);
    int r;
    memcpy(j, a, al); memcpy(j + al, b, bl); j[al + bl] = 0;
    r = re_search(buf, j, stop < al + bl ? stop : al + bl, start, range, regs);
    free(j);
    return r;
}
int re_match_2(void *buf, const char *a, int al, const char *b, int bl, int start, struct re_registers *regs, int stop)
{
    char *j = malloc(al + bl + 1);
    int r;
    memcpy(j, a, al); memcpy(j + al, b, bl); j[al + bl] = 0;
    r = re_match(buf, j, stop < al + bl ? stop : al + bl, start, regs);
    free(j);
    return r;
}
void re_set_registers(void *buf, struct re_registers *regs, unsigned n, int *st, int *en)
{
    struct gre *g = buf;
    g->bits = (g->bits & ~(3 << 1)) | (n ? 1 << 1 : 0);
    regs->num_regs = n; regs->start = st; regs->end = en;
}
int re_compile_fastmap(void *buf) { (void)buf; return 0; }
