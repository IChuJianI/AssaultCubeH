// lang.cpp: runtime localization lookup (en=0, zh-CN=1, zh-TW=2, ru=3)

#include "cube.h"
#include "ac_ttf.h"
#include "lang_data.h"

VARFP(uilang, 0, 1, 3, { ac_ttf_set_lang(uilang); });

void lang_init()
{
    ac_ttf_set_lang(uilang);
}

static const LangEntry *trfind(const char *s)
{
    int lo = 0, hi = lang_entries_count - 1;
    while(lo <= hi)
    {
        int mid = (lo + hi) >> 1;
        int c = strcmp(s, lang_entries[mid].en);
        if(!c) return &lang_entries[mid];
        if(c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return NULL;
}

struct trcacheent { const char *key; const char *en; int l; const char *val; };
static trcacheent trcache[2048];

const char *tr(const char *s)
{
    if(!s || uilang == 0) return s;
    trcacheent &c = trcache[((uintptr_t)s >> 4) & 2047];
    if(c.key == s && c.l == uilang && c.en && !strcmp(c.en, s)) return c.val;
    const LangEntry *e = trfind(s);
    if(!e) return s;
    const char *r = uilang == 1 ? e->zh : (uilang == 2 ? e->tw : e->ru);
    if(!r || !*r) r = s;
    if(r != s) { c.key = s; c.en = e->en; c.l = uilang; c.val = r; }
    return r;
}

const char *trf(const char *fmt, const char *arg)
{
    if(!fmt) return "";
    if(!arg) arg = "";
    const char *t = tr(fmt);
    const char *p = strstr(t, "%s");
    if(!p) return t;
    static char bufs[3][1024];
    static int bufi = 0;
    char *b = bufs[bufi];
    bufi = (bufi + 1) % 3;
    int pre = (int)(p - t), al = (int)strlen(arg), post = (int)strlen(p + 2);
    if(pre > 1000) pre = 1000;
    memcpy(b, t, pre);
    int n = pre;
    if(n + al > 1010) al = 1010 - n;
    memcpy(b + n, arg, al);
    n += al;
    if(n + post > 1022) post = 1022 - n;
    memcpy(b + n, p + 2, post);
    n += post;
    b[n] = '\0';
    return b;
}

#define TRBUFS 32
#define TRBUFSZ 2048
static char trbufs[TRBUFS][TRBUFSZ];
static int trbufi = 0;
static char *trbuf()
{
    char *b = trbufs[trbufi];
    trbufi = (trbufi + 1) % TRBUFS;
    return b;
}

// trfmt: translate a printf-style %s template (translations may use %1..%9 positional refs), then fill the args.
const char *trfmt(const char *fmt, ...)
{
    if(!fmt) return "";
    int argc = 0, seqn = 0;
    for(const char *p = fmt; *p; p++)
    {
        if(*p != '%') continue;
        if(p[1] == '%') { p++; continue; }
        if(p[1] >= '1' && p[1] <= '9') { int n = p[1] - '0'; if(n > argc) argc = n; p++; continue; }
        if(p[1] == 's') { seqn++; if(seqn > argc) argc = seqn; p++; continue; }
    }
    const char *args[10] = { "" };
    va_list ap;
    va_start(ap, fmt);
    for(int i = 1; i <= argc; i++) { const char *a = va_arg(ap, const char *); args[i] = a ? a : ""; }
    va_end(ap);
    const char *t = tr(fmt);
    char *b = trbuf();
    int n = 0, seq = 0;
    for(const char *p = t; *p && n < TRBUFSZ - 1; )
    {
        if(*p == '%' && p[1] == '%') { b[n++] = '%'; p += 2; continue; }
        if(*p == '%' && p[1] == 's')
        {
            int idx = ++seq;
            const char *a = idx <= argc ? args[idx] : "";
            while(*a && n < TRBUFSZ - 1) b[n++] = *a++;
            p += 2;
            continue;
        }
        if(*p == '%' && p[1] >= '1' && p[1] <= '9')
        {
            int idx = p[1] - '0';
            const char *a = idx <= argc ? args[idx] : "";
            while(*a && n < TRBUFSZ - 1) b[n++] = *a++;
            p += 2;
            continue;
        }
        b[n++] = *p++;
    }
    b[n] = '\0';
    return b;
}

struct trcap { const char *b; int len; };

static bool trmatch(const char *p, const char *s, trcap *caps, int depth)
{
    while(*p)
    {
        if(*p == '%')
        {
            if(p[1] == '%') { if(*s != '%') return false; s++; p += 2; continue; }
            const char *sp = p + 1;
            while(*sp && strchr("-+ #0123456789.*", *sp)) sp++;
            while(*sp && strchr("hlLzjt", *sp)) sp++;
            if(!*sp || depth >= 9) return false;
            char conv = *sp;
            const char *np = sp + 1;
            if(conv == 's')
            {
                if(!*np) { caps[depth].b = s; caps[depth].len = (int)strlen(s); return true; }
                for(const char *q = s; ; q++)
                {
                    caps[depth].b = s; caps[depth].len = (int)(q - s);
                    if(trmatch(np, q, caps, depth + 1)) return true;
                    if(!*q) return false;
                }
            }
            const char *start = s;
            if(conv == 'c') { if(!*s) return false; s++; }
            else if(conv == 'd' || conv == 'i' || conv == 'u' || conv == 'x' || conv == 'X' || conv == 'o')
            {
                if(*s == '-' || *s == '+') s++;
                if(!isdigit((unsigned char)*s)) return false;
                while(isdigit((unsigned char)*s)) s++;
            }
            else if(conv == 'f' || conv == 'g' || conv == 'G' || conv == 'e' || conv == 'E')
            {
                if(*s == '-' || *s == '+') s++;
                bool any = false;
                while(isdigit((unsigned char)*s)) { s++; any = true; }
                if(*s == '.') { s++; while(isdigit((unsigned char)*s)) { s++; any = true; } }
                if(!any) return false;
                if(*s == 'e' || *s == 'E')
                {
                    s++;
                    if(*s == '-' || *s == '+') s++;
                    bool ex = false;
                    while(isdigit((unsigned char)*s)) { s++; ex = true; }
                    if(!ex) return false;
                }
            }
            else return false;
            caps[depth].b = start; caps[depth].len = (int)(s - start);
            depth++;
            p = np;
            continue;
        }
        if(*s != *p) return false;
        s++; p++;
    }
    return *s == '\0';
}

static int trpatspecs(const char *p)
{
    int n = 0;
    for(; *p; p++)
    {
        if(*p != '%') continue;
        if(p[1] == '%') { p++; continue; }
        const char *sp = p + 1;
        while(*sp && strchr("-+ #0123456789.*", *sp)) sp++;
        while(*sp && strchr("hlLzjt", *sp)) sp++;
        if(*sp) { n++; p = sp; }
    }
    return n;
}

static const char *trrender(const char *tpl, const trcap *caps, int ncaps)
{
    char *b = trbuf();
    int n = 0;
    for(const char *p = tpl; *p && n < TRBUFSZ - 1; )
    {
        if(*p == '%' && p[1] == '%') { b[n++] = '%'; p += 2; continue; }
        if(*p == '%' && p[1] >= '1' && p[1] <= '9')
        {
            int idx = p[1] - '1';
            if(idx >= 0 && idx < ncaps)
            {
                int len = caps[idx].len;
                if(n + len > TRBUFSZ - 1) len = TRBUFSZ - 1 - n;
                if(len > 0) memcpy(b + n, caps[idx].b, len);
                n += len;
            }
            p += 2;
            continue;
        }
        b[n++] = *p++;
    }
    b[n] = '\0';
    return b;
}

// trm: translate an already formatted message (exact dictionary entry first, then wildcard patterns).
const char *trm(const char *s)
{
    if(!s || uilang == 0 || !*s) return s;
    if(trfind(s)) return tr(s);
    for(int i = 0; i < lang_patterns_count; i++)
    {
        const LangPattern &pt = lang_patterns[i];
        trcap caps[9];
        if(trmatch(pt.en, s, caps, 0))
        {
            const char *tpl = uilang == 1 ? pt.zh : (uilang == 2 ? pt.tw : pt.ru);
            if(!tpl || !*tpl) tpl = pt.en;
            return trrender(tpl, caps, trpatspecs(pt.en));
        }
    }
    return s;
}
