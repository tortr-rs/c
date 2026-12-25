/* iconv: the Unicode forms and the single-byte sets of charsets.h, through a code point. //TRANSLIT and //IGNORE */
#include "charsets.h"

enum { IC_UTF8 = 1000, IC_ASCII, IC_U16, IC_U16BE, IC_U16LE, IC_U32, IC_U32BE, IC_U32LE, IC_UTF7_ };
struct icd { int from, to, ignore, translit, inbom, outbom, le; };
static int ic_name(const char *s, int *ign, int *tr)
{
    static const struct { const char *n; int v; } u[] = { { "UTF8", IC_UTF8 }, { "ASCII", IC_ASCII }, { "USASCII", IC_ASCII }, { "646", IC_ASCII },
        { "ANSIX3.41968", IC_ASCII }, { "C", IC_ASCII }, { "POSIX", IC_ASCII }, { "", IC_UTF8 }, { "UTF16", IC_U16 }, { "UCS2", IC_U16 }, { "UTF16BE", IC_U16BE },
        { "UCS2BE", IC_U16BE }, { "UTF16LE", IC_U16LE }, { "UCS2LE", IC_U16LE }, { "UTF32", IC_U32 }, { "UCS4", IC_U32BE }, { "UTF32BE", IC_U32BE },
        { "UCS4BE", IC_U32BE }, { "UTF32LE", IC_U32LE }, { "UCS4LE", IC_U32LE }, { "WCHART", IC_U32LE }, { "UCS4INTERNAL", IC_U32LE },
        { "UCS2INTERNAL", IC_U16LE }, { "ISO106461", IC_U32BE } };
    char b[48];
    size_t n = 0, i;
    for (; *s && !(s[0] == '/' && s[1] == '/'); s++) if (*s != '-' && *s != '_' && *s != ' ' && n < sizeof b - 1) b[n++] = toupper((unsigned char)*s);
    b[n] = 0;
    if (strcasestr(s, "//IGNORE")) *ign = 1;
    if (strcasestr(s, "//TRANSLIT")) *tr = 1;
    for (i = 0; i < sizeof u / sizeof *u; i++) if (!strcmp(b, u[i].n)) return u[i].v;
    for (i = 0; i < sizeof c_sets / sizeof *c_sets; i++) if (!strcmp(b, c_sets[i].name)) return i;
    for (i = 0; i < sizeof c_setnames / sizeof *c_setnames; i++) if (!strcmp(b, c_setnames[i].name)) return c_setnames[i].set;
    return -1;
}
void *iconv_open(const char *to, const char *from)
{
    struct icd *c;
    int ign = 0, tr = 0, no = 0, t = ic_name(to, &ign, &tr), f = ic_name(from, &no, &no);
    if (t < 0 || f < 0) { errno = EINVAL; return (void *)-1; }
    if (!(c = calloc(1, sizeof *c))) return (void *)-1;
    c->from = f; c->to = t; c->ignore = ign; c->translit = tr;
    c->inbom = f == IC_U16 || f == IC_U32; c->outbom = t == IC_U16 || t == IC_U32;
    return c;
}
int iconv_close(void *c) { free(c); return 0; }
/* a character of s: its length, 0 if it is cut short, -1 if it is none */
static int ic_get(struct icd *c, const unsigned char *s, size_t n, unsigned *u)
{
    int f = c->from, k, l, le;
    if (f == IC_UTF8) {
        if (*s < 0x80) { *u = *s; return 1; }
        l = *s >= 0xf0 && *s < 0xf5 ? 4 : *s >= 0xe0 && *s < 0xf0 ? 3 : *s >= 0xc2 && *s < 0xe0 ? 2 : 0;
        if (!l) return -1;
        *u = *s & (0x7f >> l);
        for (k = 1; k < l; k++) { if ((size_t)k >= n) return 0; if ((s[k] & 0xc0) != 0x80) return -1; *u = *u << 6 | (s[k] & 0x3f); }
        return (l == 3 && *u < 0x800) || (l == 4 && (*u < 0x10000 || *u > 0x10ffff)) || (*u >= 0xd800 && *u < 0xe000) ? -1 : l;
    }
    if (f == IC_ASCII) { *u = *s; return *s < 0x80 ? 1 : -1; }
    if (f < IC_UTF8) { *u = *s < 0x80 ? *s : c_sets[f].up[*s - 0x80]; return *u || !*s ? 1 : -1; }
    le = f == IC_U16LE || f == IC_U32LE || ((f == IC_U16 || f == IC_U32) && c->le);
    if (f <= IC_U16LE) {
        unsigned a, b;
        if (n < 2) return 0;
        a = le ? s[0] | s[1] << 8 : s[0] << 8 | s[1];
        if (a >= 0xdc00 && a < 0xe000) return -1;
        if (a < 0xd800 || a >= 0xe000) { *u = a; return 2; }
        if (n < 4) return 0;
        b = le ? s[2] | s[3] << 8 : s[2] << 8 | s[3];
        if (b < 0xdc00 || b >= 0xe000) return -1;
        *u = 0x10000 + ((a - 0xd800) << 10) + (b - 0xdc00);
        return 4;
    }
    if (n < 4) return 0;
    *u = le ? s[0] | s[1] << 8 | s[2] << 16 | (unsigned)s[3] << 24 : (unsigned)s[0] << 24 | s[1] << 16 | s[2] << 8 | s[3];
    return *u > 0x10ffff || (*u >= 0xd800 && *u < 0xe000) ? -1 : 4;
}
/* into d, at most 4 bytes: how many, or -1 if the set has no such character */
static int ic_put(struct icd *c, unsigned u, unsigned char *d)
{
    int t = c->to, i;
    if (t == IC_UTF8) {
        if (u < 0x80) { d[0] = u; return 1; }
        if (u < 0x800) { d[0] = 0xc0 | u >> 6; d[1] = 0x80 | (u & 63); return 2; }
        if (u < 0x10000) { d[0] = 0xe0 | u >> 12; d[1] = 0x80 | (u >> 6 & 63); d[2] = 0x80 | (u & 63); return 3; }
        d[0] = 0xf0 | u >> 18; d[1] = 0x80 | (u >> 12 & 63); d[2] = 0x80 | (u >> 6 & 63); d[3] = 0x80 | (u & 63);
        return 4;
    }
    if (u < 0x80 && t <= IC_ASCII) { d[0] = u; return 1; }
    if (t == IC_ASCII) return -1;
    if (t < IC_UTF8) { for (i = 0; i < 128; i++) if (c_sets[t].up[i] == u) { d[0] = 0x80 + i; return 1; } return -1; }
    if (t <= IC_U16LE) {
        unsigned w[2] = { u, 0 };
        int n = 1;
        if (u >= 0x10000) { w[0] = 0xd800 + ((u - 0x10000) >> 10); w[1] = 0xdc00 + ((u - 0x10000) & 0x3ff); n = 2; }
        for (i = 0; i < n; i++) if (t == IC_U16LE) { d[2 * i] = w[i]; d[2 * i + 1] = w[i] >> 8; } else { d[2 * i] = w[i] >> 8; d[2 * i + 1] = w[i]; }
        return 2 * n;
    }
    for (i = 0; i < 4; i++) d[i] = u >> (t == IC_U32LE ? 8 * i : 24 - 8 * i);
    return 4;
}
static const char *ic_like(unsigned u)
{
    static const struct { unsigned short u; const char *s; } t[] = { { 0xa0, " " }, { 0xa9, "(C)" }, { 0xab, "<<" }, { 0xae, "(R)" }, { 0xbb, ">>" }, { 0xc6, "AE" },
        { 0xd7, "x" }, { 0xdf, "ss" }, { 0xe6, "ae" }, { 0x152, "OE" }, { 0x153, "oe" }, { 0x2010, "-" }, { 0x2011, "-" }, { 0x2013, "-" }, { 0x2014, "-" }, { 0x2018, "'" },
        { 0x2019, "'" }, { 0x201a, "," }, { 0x201c, "\"" }, { 0x201d, "\"" }, { 0x201e, ",," }, { 0x2022, "o" }, { 0x2026, "..." }, { 0x20ac, "EUR" }, { 0x2122, "(TM)" } };
    static const char base[] = "AAAAAA?CEEEEIIIIDNOOOOO?OUUUUYT?aaaaaa?ceeeeiiiidnooooo?ouuuuyty";
    static char one[2];
    size_t i;
    for (i = 0; i < sizeof t / sizeof *t; i++) if (t[i].u == u) return t[i].s;
    one[0] = u >= 0xc0 && u < 0x100 ? base[u - 0xc0] : '?';
    return one;
}
size_t iconv(void *cd, char **in, size_t *inl, char **out, size_t *outl)
{
    struct icd *c = cd;
    size_t bad = 0;
    if (cd == (void *)-1) { errno = EBADF; return -1; }
    if (!in || !*in) { c->inbom = c->from == IC_U16 || c->from == IC_U32; c->outbom = c->to == IC_U16 || c->to == IC_U32; c->le = 0; return 0; }
    while (*inl) {
        unsigned u = 0;
        unsigned char b[4];
        int l, n;
        if (c->inbom) {                 /* a mark says which end is first, without one it is the big */
            size_t w = c->from == IC_U16 ? 2 : 4;
            const unsigned char *s = (unsigned char *)*in;
            if (*inl < w) { errno = EINVAL; return -1; }
            c->inbom = 0;
            if (w == 2 ? s[0] == 0xff && s[1] == 0xfe : s[0] == 0xff && s[1] == 0xfe && !s[2] && !s[3]) { c->le = 1; *in += w; *inl -= w; continue; }
            if (w == 2 ? s[0] == 0xfe && s[1] == 0xff : !s[0] && !s[1] && s[2] == 0xfe && s[3] == 0xff) { *in += w; *inl -= w; continue; }
        }
        if (c->outbom) {
            n = c->to == IC_U16 ? 2 : 4;
            if (*outl < (size_t)n) { errno = E2BIG; return -1; }
            c->outbom = 0; ic_put(c, 0xfeff, (unsigned char *)*out); *out += n; *outl -= n;
        }
        l = ic_get(c, (unsigned char *)*in, *inl, &u);
        if (!l) { errno = EINVAL; return -1; }
        if (l < 0) { if (!c->ignore) { errno = EILSEQ; return -1; } (*in)++; (*inl)--; bad++; continue; }
        if ((n = ic_put(c, u, b)) < 0) {
            if (c->translit) {
                const char *s = ic_like(u);
                size_t k = strlen(s);
                if (*outl < k) { errno = E2BIG; return -1; }
                memcpy(*out, s, k); *out += k; *outl -= k; bad++;
            } else if (!c->ignore) {        /* a question mark, counted, as FreeBSD's does */
                if (!*outl) { errno = E2BIG; return -1; }
                *(*out)++ = '?'; (*outl)--; bad++;
            } else bad++;
        } else {
            if (*outl < (size_t)n) { errno = E2BIG; return -1; }
            memcpy(*out, b, n); *out += n; *outl -= n;
        }
        *in += l; *inl -= l;
    }
    return bad;
}
#ifdef __FreeBSD__
void *__bsd_iconv_open(const char *t, const char *f) { return iconv_open(t, f); }
size_t __bsd_iconv(void *c, char **i, size_t *il, char **o, size_t *ol) { return iconv(c, i, il, o, ol); }
size_t __bsd___iconv(void *c, char **i, size_t *il, char **o, size_t *ol, unsigned f, size_t *inv) { size_t r = iconv(c, i, il, o, ol); (void)f; if (inv) *inv = r == (size_t)-1 ? 0 : r; return r; }
int __bsd_iconv_close(void *c) { return iconv_close(c); }
int __bsd_iconvctl(void *c, int r, void *a)
{
    struct icd *d = c;
    switch (r) {        /* TRIVIALP, GET_ and SET_TRANSLITERATE, GET_ and SET_DISCARD_ILSEQ */
    case 0: *(int *)a = d->from == d->to; return 0;
    case 1: *(int *)a = d->translit; return 0; case 2: d->translit = *(int *)a; return 0;
    case 3: *(int *)a = d->ignore; return 0; case 4: d->ignore = *(int *)a; return 0;
    }
    errno = EINVAL;
    return -1;
}
const char *__bsd_iconv_canonicalize(const char *n) { return n; }
ALIAS(iconvctl, __bsd_iconvctl); ALIAS(iconv_canonicalize, __bsd_iconv_canonicalize);
#endif
