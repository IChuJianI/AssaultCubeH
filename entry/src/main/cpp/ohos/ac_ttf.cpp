// Minimal TrueType font engine for the AssaultCube HarmonyOS port.

#include "ac_ttf.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <unordered_map>
#include <vector>

#include "gl1.h"

extern "C" void AC_DBG(const char *fmt, ...);

namespace
{

const int EM_PX = 56;
const int ATLAS_W = 2048;
const int ATLAS_H = 2048;
const int SUB = 4; // supersampling factor
const int MAX_DEPTH = 6;

inline uint16_t rd16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
inline int16_t rds16(const uint8_t *p) { return (int16_t)((p[0] << 8) | p[1]); }
inline uint32_t rd32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

struct TtfFace
{
    std::vector<uint8_t> data;
    bool valid = false;
    uint32_t cmap4 = 0, cmap12 = 0;
    uint32_t hmtx = 0, loca = 0, glyf = 0;
    uint32_t numGlyphs = 0, numHMetrics = 0;
    int unitsPerEm = 1000;
    int ascender = 800, descender = -200;
    int locaFormat = 0;

    bool open(const char *path);
    uint32_t glyphIndex(uint32_t cp) const;
    uint32_t advanceUnits(uint32_t gid) const;
    bool glyphOutline(uint32_t gid, float a, float b, float c, float d, float e, float f,
                      std::vector<std::vector<std::pair<float, float> > > &contours, int depth) const;
    bool parse(bool log);
};

bool TtfFace::open(const char *path)
{
    FILE *f = fopen(path, "rb");
    if(!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if(sz <= 0) { fclose(f); return false; }
    data.resize((size_t)sz);
    size_t rd = fread(data.data(), 1, (size_t)sz, f);
    fclose(f);
    if(rd != (size_t)sz) { data.clear(); return false; }
    return parse(true);
}

bool TtfFace::parse(bool log)
{
    valid = false;
    if(data.size() < 12) return false;
    const uint8_t *d = data.data();
    uint32_t tag = rd32(d);
    if(tag != 0x00010000 && tag != 0x74727565) // 'true'
    {
        AC_DBG("ttf: unsupported sfnt tag %08x", (unsigned)tag);
        return false;
    }
    uint16_t numTables = rd16(d + 4);
    uint32_t headOff = 0, hheaOff = 0, maxpOff = 0, cmapOff = 0;
    for(int i = 0; i < numTables; i++)
    {
        const uint8_t *rec = d + 12 + i * 16;
        if(rec + 16 > d + data.size()) return false;
        uint32_t t = rd32(rec), off = rd32(rec + 8);
        if(off >= data.size()) continue;
        if(t == 0x68656164) headOff = off;      // head
        else if(t == 0x68686561) hheaOff = off; // hhea
        else if(t == 0x6D617870) maxpOff = off; // maxp
        else if(t == 0x636D6170) cmapOff = off; // cmap
        else if(t == 0x686D7478) hmtx = off;    // hmtx
        else if(t == 0x6C6F6361) loca = off;    // loca
        else if(t == 0x676C7966) glyf = off;    // glyf
    }
    if(!headOff || !hheaOff || !maxpOff || !cmapOff || !hmtx || !loca || !glyf) return false;
    if(headOff + 54 > data.size() || hheaOff + 36 > data.size() || maxpOff + 6 > data.size()) return false;
    unitsPerEm = rd16(d + headOff + 18);
    locaFormat = rds16(d + headOff + 50);
    if(unitsPerEm <= 0) unitsPerEm = 1000;
    ascender = rds16(d + hheaOff + 4);
    descender = rds16(d + hheaOff + 6);
    numHMetrics = rd16(d + hheaOff + 34);
    numGlyphs = rd16(d + maxpOff + 4);
    if(!numGlyphs) return false;
    if(numHMetrics == 0) numHMetrics = 1;

    // cmap: find the best format 12 and format 4 subtables.
    uint32_t cmap4 = 0, cmap12 = 0;
    const uint8_t *c = d + cmapOff;
    if(cmapOff + 4 > data.size()) return false;
    uint16_t n = rd16(c + 2);
    for(int i = 0; i < n; i++)
    {
        const uint8_t *rec = c + 4 + i * 8;
        if((const uint8_t *)rec + 8 > d + data.size()) break;
        uint16_t plat = rd16(rec), enc = rd16(rec + 2);
        uint32_t off = rd32(rec + 4);
        if(cmapOff + off + 4 > data.size()) continue;
        uint16_t fmt = rd16(d + cmapOff + off);
        if(fmt == 12)
        {
            if(!cmap12 || (plat == 3 && enc == 10)) cmap12 = cmapOff + off;
        }
        else if(fmt == 4)
        {
            if(!cmap4 || (plat == 3 && enc == 1)) cmap4 = cmapOff + off;
        }
    }
    if(!cmap4 && !cmap12) return false;
    this->cmap4 = cmap4;
    this->cmap12 = cmap12;
    if(log)
        AC_DBG("ttf: parsed upem=%d glyphs=%d hmetrics=%d locaFmt=%d cmap4=%u cmap12=%u asc=%d desc=%d",
               unitsPerEm, (int)numGlyphs, (int)numHMetrics, locaFormat, (unsigned)(cmap4 ? 1 : 0),
               (unsigned)(cmap12 ? 1 : 0), ascender, descender);
    valid = true;
    return true;
}

uint32_t TtfFace::glyphIndex(uint32_t cp) const
{
    if(!valid) return 0;
    const uint8_t *d = data.data();
    if(cmap12)
    {
        const uint8_t *s = d + cmap12;
        if(cmap12 + 16 <= data.size() && rd16(s) == 12)
        {
            uint32_t ngroups = rd32(s + 12);
            uint32_t lo = 0, hi = ngroups;
            const uint8_t *g = s + 16;
            while(lo < hi)
            {
                uint32_t mid = lo + (hi - lo) / 2;
                if((size_t)(g - d) + (size_t)(mid + 1) * 12 > data.size()) break;
                uint32_t sc = rd32(g + mid * 12), ec = rd32(g + mid * 12 + 4), sg = rd32(g + mid * 12 + 8);
                if(cp < sc) hi = mid;
                else if(cp > ec) lo = mid + 1;
                else
                {
                    uint32_t gid = sg + (cp - sc);
                    return gid < numGlyphs ? gid : 0;
                }
            }
            if(cp <= 0xFFFF && cmap4) { /* fall through to format 4 */ }
            else return 0;
        }
    }
    if(cmap4)
    {
        const uint8_t *s = d + cmap4;
        if(cmap4 + 14 > data.size() || cp > 0xFFFF) return 0;
        uint16_t segCount = rd16(s + 6) / 2;
        const uint8_t *endCodes = s + 14;
        const uint8_t *startCodes = endCodes + segCount * 2 + 2;
        const uint8_t *idDeltas = startCodes + segCount * 2;
        const uint8_t *idRangeOffsets = idDeltas + segCount * 2;
        if((size_t)(idRangeOffsets - d) + segCount * 2 > data.size()) return 0;
        for(uint16_t i = 0; i < segCount; i++)
        {
            uint16_t end = rd16(endCodes + i * 2);
            if(cp > end) continue;
            uint16_t start = rd16(startCodes + i * 2);
            if(cp < start) return 0;
            uint16_t delta = rd16(idDeltas + i * 2);
            uint16_t ro = rd16(idRangeOffsets + i * 2);
            if(ro == 0) return (uint16_t)(cp + delta) % numGlyphs;
            const uint8_t *addr = idRangeOffsets + i * 2 + ro + (cp - start) * 2;
            if(addr + 2 > d + data.size()) return 0;
            uint16_t gid = rd16(addr);
            if(gid == 0) return 0;
            return (uint16_t)(gid + delta) % numGlyphs;
        }
    }
    return 0;
}

uint32_t TtfFace::advanceUnits(uint32_t gid) const
{
    if(!numHMetrics || !numGlyphs) return 0;
    uint32_t idx = gid < numHMetrics ? gid : numHMetrics - 1;
    size_t off = (size_t)hmtx + (size_t)idx * 4;
    if(off + 2 > data.size()) return 0;
    return rd16(data.data() + off);
}

struct Pt
{
    float x, y;
    bool on;
};

bool TtfFace::glyphOutline(uint32_t gid, float a, float b, float c, float d, float e, float f,
                           std::vector<std::vector<std::pair<float, float> > > &contours, int depth) const
{
    if(!valid || gid >= numGlyphs || depth > MAX_DEPTH) return false;
    const uint8_t *base = data.data();
    size_t lo = 0, hi = 0;
    if(locaFormat == 0)
    {
        size_t off = (size_t)loca + (size_t)gid * 2;
        if(off + 4 > data.size()) return false;
        lo = (size_t)rd16(base + off) * 2;
        hi = (size_t)rd16(base + off + 2) * 2;
    }
    else
    {
        size_t off = (size_t)loca + (size_t)gid * 4;
        if(off + 8 > data.size()) return false;
        lo = rd32(base + off);
        hi = rd32(base + off + 4);
    }
    if(hi <= lo) return false;
    size_t goff = (size_t)glyf + lo, gend = (size_t)glyf + hi;
    if(gend > data.size() || goff + 10 > gend) return false;
    const uint8_t *g = base + goff;
    int16_t nContours = rds16(g);

    if(nContours >= 0)
    {
        int np = nContours;
        if(goff + 10 + (size_t)np * 2 + 2 > gend) return false;
        const uint8_t *p = g + 10;
        std::vector<uint16_t> endPts(np);
        for(int i = 0; i < np; i++, p += 2) endPts[i] = rd16(p);
        int nPts = np ? (int)endPts[np - 1] + 1 : 0;
        if(nPts <= 0 || nPts > 60000) return false;
        uint16_t instrLen = rd16(p);
        p += 2 + instrLen;
        std::vector<uint8_t> flags;
        flags.reserve(nPts);
        while((int)flags.size() < nPts && p < base + gend)
        {
            uint8_t fl = *p++;
            flags.push_back(fl);
            if(fl & 8)
            {
                if(p >= base + gend) break;
                uint8_t rep = *p++;
                for(int r = 0; r < rep && (int)flags.size() < nPts; r++) flags.push_back(fl);
            }
        }
        if((int)flags.size() < nPts) return false;
        std::vector<int> xs(nPts), ys(nPts);
        int v = 0;
        for(int i = 0; i < nPts; i++)
        {
            uint8_t fl = flags[i];
            if(fl & 2)
            {
                if(p >= base + gend) return false;
                int dx = *p++;
                v += (fl & 16) ? dx : -dx;
            }
            else if(!(fl & 16))
            {
                if(p + 2 > base + gend) return false;
                v += rds16(p);
                p += 2;
            }
            xs[i] = v;
        }
        v = 0;
        for(int i = 0; i < nPts; i++)
        {
            uint8_t fl = flags[i];
            if(fl & 4)
            {
                if(p >= base + gend) return false;
                int dy = *p++;
                v += (fl & 32) ? dy : -dy;
            }
            else if(!(fl & 32))
            {
                if(p + 2 > base + gend) return false;
                v += rds16(p);
                p += 2;
            }
            ys[i] = v;
        }
        int start = 0;
        for(int ci = 0; ci < np; ci++)
        {
            int end = (int)endPts[ci];
            if(end < start || end >= nPts) break;
            std::vector<Pt> pts;
            pts.reserve(end - start + 1);
            for(int i = start; i <= end; i++)
            {
                // contour point: apply transform in font units (e/f are in font units)
                float x = a * xs[i] + c * ys[i] + e;
                float y = b * xs[i] + d * ys[i] + f;
                Pt pt = { x, y, (flags[i] & 1) != 0 };
                pts.push_back(pt);
            }
            if(!pts.empty())
            {
                contours.emplace_back();
                std::vector<std::pair<float, float> > &outc = contours.back();
                // flatten quadratic curves in font units
                int n = (int)pts.size();
                int first = -1;
                for(int i = 0; i < n; i++) if(pts[i].on) { first = i; break; }
                Pt startPt;
                int idx;
                int remaining;
                if(first < 0)
                {
                    startPt.x = (pts[n - 1].x + pts[0].x) * 0.5f;
                    startPt.y = (pts[n - 1].y + pts[0].y) * 0.5f;
                    startPt.on = true;
                    idx = 0;
                    remaining = n;
                }
                else
                {
                    startPt = pts[first];
                    idx = (first + 1) % n;
                    remaining = n;
                }
                Pt cur = startPt;
                outc.push_back(std::make_pair(cur.x, cur.y));
                int guard = 0;
                while(remaining > 0 && guard++ < n * 2 + 4)
                {
                    const Pt &q = pts[idx];
                    if(q.on)
                    {
                        if(q.x != cur.x || q.y != cur.y) outc.push_back(std::make_pair(q.x, q.y));
                        cur = q;
                        idx = (idx + 1) % n;
                        remaining -= 1;
                    }
                    else
                    {
                        const Pt &r = pts[(idx + 1) % n];
                        if(r.on)
                        {
                            // quad cur -> q -> r
                            const int steps = 8;
                            for(int s = 1; s <= steps; s++)
                            {
                                float t = (float)s / steps, mt = 1.0f - t;
                                float bx = mt * mt * cur.x + 2 * mt * t * q.x + t * t * r.x;
                                float by = mt * mt * cur.y + 2 * mt * t * q.y + t * t * r.y;
                                outc.push_back(std::make_pair(bx, by));
                            }
                            cur = r;
                            idx = (idx + 2) % n;
                            remaining -= 2;
                        }
                        else
                        {
                            float mx = (q.x + r.x) * 0.5f, my = (q.y + r.y) * 0.5f;
                            const int steps = 6;
                            for(int s = 1; s <= steps; s++)
                            {
                                float t = (float)s / steps, mt = 1.0f - t;
                                float bx = mt * mt * cur.x + 2 * mt * t * q.x + t * t * mx;
                                float by = mt * mt * cur.y + 2 * mt * t * q.y + t * t * my;
                                outc.push_back(std::make_pair(bx, by));
                            }
                            cur.x = mx; cur.y = my;
                            idx = (idx + 1) % n;
                            remaining -= 1;
                        }
                    }
                }
            }
            start = end + 1;
        }
        return true;
    }
    else
    {
        // composite glyph
        const uint8_t *p = g + 10;
        int flags = 0;
        do
        {
            if(p + 4 > base + gend) break;
            flags = rd16(p);
            uint32_t childGid = rd16(p + 2);
            p += 4;
            int dx = 0, dy = 0;
            if(flags & 1)
            {
                if(p + 4 > base + gend) break;
                if(flags & 2) { dx = rds16(p); dy = rds16(p + 2); }
                else { dx = rd16(p); dy = rd16(p + 2); }
                p += 4;
            }
            else
            {
                if(p + 2 > base + gend) break;
                if(flags & 2) { dx = (int8_t)p[0]; dy = (int8_t)p[1]; }
                else { dx = p[0]; dy = p[1]; }
                p += 2;
            }
            float ca = 1, cb = 0, cc = 0, cd = 1;
            if(flags & 8)
            {
                if(p + 2 > base + gend) break;
                ca = cd = rds16(p) / 16384.0f;
                p += 2;
            }
            else if(flags & 0x40)
            {
                if(p + 4 > base + gend) break;
                ca = rds16(p) / 16384.0f;
                cd = rds16(p + 2) / 16384.0f;
                p += 4;
            }
            else if(flags & 0x80)
            {
                if(p + 8 > base + gend) break;
                ca = rds16(p) / 16384.0f;
                cb = rds16(p + 2) / 16384.0f; // scale01
                cc = rds16(p + 4) / 16384.0f; // scale10
                cd = rds16(p + 6) / 16384.0f;
                p += 8;
            }
            float ce = (flags & 2) ? (float)dx : 0.0f;
            float cf = (flags & 2) ? (float)dy : 0.0f;
            // compose: child in font units, then parent transform
            float na = a * ca + c * cb;
            float nb = b * ca + d * cb;
            float nc = a * cc + c * cd;
            float nd = b * cc + d * cd;
            float ne = a * ce + c * cf + e;
            float nf = b * ce + d * cf + f;
            glyphOutline(childGid, na, nb, nc, nd, ne, nf, contours, depth + 1);
        } while(flags & 0x20);
        return !contours.empty();
    }
}

struct FaceSlot
{
    TtfFace face;
    int state = 0; // 0=not tried, 1=loaded, -1=failed
};

FaceSlot gSC, gTC, gSans;
TtfFace *gLayout[2] = { NULL, NULL };
int gLang = 1;
bool gInited = false;
bool gActive = false;
int gAscent = 44;

struct Segment { float x0, y0, x1, y1; };

struct CachedGlyph
{
    ACTtfGlyphMetrics m;
    bool uploaded = false;
    bool pending = false;
    int atlasX = 0, atlasY = 0;
    std::vector<uint8_t> pixels; // RGBA upload buffer while pending
};

std::unordered_map<uint32_t, CachedGlyph> gGlyphs;
std::unordered_map<uint32_t, int> gAdvances;
GLuint gTex = 0;
int gAtlasX = 0, gAtlasY = 0, gRowH = 0;

bool loadSlot(FaceSlot &slot, const char *path)
{
    if(slot.state != 0) return slot.state == 1;
    slot.state = slot.face.open(path) ? 1 : -1;
    if(slot.state < 0) AC_DBG("ttf: failed to load %s", path);
    else AC_DBG("ttf: loaded %s (%u bytes)", path, (unsigned)slot.face.data.size());
    return slot.state == 1;
}

void buildLayout()
{
    TtfFace *fa = NULL, *fb = NULL;
    if(gLang == 1)
    {
        if(gSC.state == 1) fa = &gSC.face;
    }
    else if(gLang == 2)
    {
        if(gTC.state == 1) fa = &gTC.face;
        if(gSC.state == 1) fb = &gSC.face;
    }
    else
    {
        if(gSans.state == 1) fa = &gSans.face;
        if(gSC.state == 1) fb = &gSC.face;
    }
    gLayout[0] = fa;
    gLayout[1] = fb;
    gActive = fa != NULL;
    gAdvances.clear();
    if(fa)
    {
        float sc = (float)EM_PX / fa->unitsPerEm;
        int asc = (int)floorf(fa->ascender * sc + 0.5f);
        if(asc < EM_PX / 2) asc = (EM_PX * 3) / 4;
        if(asc > 64) asc = 64;
        gAscent = asc;
    }
    AC_DBG("ttf: layout lang=%d primary=%p fallback=%p ascent=%d active=%d", gLang, (void *)fa, (void *)fb, gAscent, gActive ? 1 : 0);
}

void resetAtlas()
{
    for(auto &kv : gGlyphs)
    {
        kv.second.uploaded = false;
        kv.second.pending = false;
        kv.second.pixels.clear();
    }
    gGlyphs.clear();
    gAtlasX = 0;
    gAtlasY = 0;
    gRowH = 0;
}

struct RasterResult
{
    int w = 0, h = 0, left = 0, top = 0, advance = 0;
    std::vector<uint8_t> alpha;
    std::vector<uint8_t> rgba;
};

void addSpan(int row, float a, float b, int W, float *cov)
{
    if(b <= a) return;
    if(a < 0) a = 0;
    if(b > (float)W) b = (float)W;
    if(b <= a) return;
    int x0 = (int)floorf(a), x1 = (int)ceilf(b);
    if(x1 > W) x1 = W;
    float *crow = cov + row * W;
    for(int x = x0; x < x1; x++)
    {
        float l = a > (float)x ? a : (float)x;
        float r = b < (float)(x + 1) ? b : (float)(x + 1);
        if(r > l) crow[x] += (r - l) / (float)SUB;
    }
}

void rasterizeGlyph(const TtfFace &face, uint32_t gid, RasterResult &res)
{
    float scale = (float)EM_PX / face.unitsPerEm;
    res.advance = (int)floorf(face.advanceUnits(gid) * scale + 0.5f);
    if(res.advance < 0) res.advance = 0;
    if(!gid || gid >= face.numGlyphs) return;

    std::vector<std::vector<std::pair<float, float> > > contours;
    face.glyphOutline(gid, 1, 0, 0, 1, 0, 0, contours, 0);
    if(contours.empty()) return;

    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    std::vector<Segment> segs;
    for(const auto &c : contours)
    {
        int n = (int)c.size();
        if(n < 2) continue;
        for(int i = 0; i < n; i++)
        {
            float x0 = c[i].first * scale, y0 = c[i].second * scale;
            float x1 = c[(i + 1) % n].first * scale, y1 = c[(i + 1) % n].second * scale;
            if(x0 < minX) minX = x0;
            if(x0 > maxX) maxX = x0;
            if(y0 < minY) minY = y0;
            if(y0 > maxY) maxY = y0;
            if(x0 == x1 && y0 == y1) continue;
            Segment s = { x0, y0, x1, y1 };
            segs.push_back(s);
        }
    }
    if(segs.empty()) return;

    int ix0 = (int)floorf(minX) - 1, ix1 = (int)ceilf(maxX) + 1;
    int iy0 = (int)floorf(minY) - 1, iy1 = (int)ceilf(maxY) + 1;
    int W = ix1 - ix0, H = iy1 - iy0;
    if(W <= 0 || H <= 0 || W > 256 || H > 256) return;

    std::vector<float> cov((size_t)W * H, 0.0f);
    struct Cross { float x; int dir; };
    std::vector<Cross> crosses;
    crosses.reserve(64);

    for(int r = 0; r < H; r++)
    {
        float topY = (float)(iy1 - r);
        for(int k = 0; k < SUB; k++)
        {
            float sy = topY - (k + 0.5f) / (float)SUB;
            crosses.clear();
            for(size_t si = 0; si < segs.size(); si++)
            {
                const Segment &s = segs[si];
                if(s.y0 <= sy)
                {
                    if(s.y1 > sy)
                    {
                        float t = (sy - s.y0) / (s.y1 - s.y0);
                        Cross cr = { s.x0 + t * (s.x1 - s.x0), 1 };
                        crosses.push_back(cr);
                    }
                }
                else
                {
                    if(s.y1 <= sy)
                    {
                        float t = (sy - s.y0) / (s.y1 - s.y0);
                        Cross cr = { s.x0 + t * (s.x1 - s.x0), -1 };
                        crosses.push_back(cr);
                    }
                }
            }
            if(crosses.size() < 2) continue;
            std::sort(crosses.begin(), crosses.end(), [](const Cross &a, const Cross &b) { return a.x < b.x; });
            int wind = 0;
            float spanStart = 0;
            for(size_t ci = 0; ci < crosses.size(); ci++)
            {
                int prev = wind;
                wind += crosses[ci].dir;
                if(prev == 0 && wind != 0) spanStart = crosses[ci].x;
                else if(prev != 0 && wind == 0) addSpan(r, spanStart - ix0, crosses[ci].x - ix0, W, cov.data());
            }
        }
    }

    res.w = W;
    res.h = H;
    res.left = ix0;
    res.top = iy1;
    res.alpha.resize((size_t)W * H);
    res.rgba.resize((size_t)W * H * 4);
    for(size_t i = 0; i < (size_t)W * H; i++)
    {
        float c = cov[i];
        if(c < 0) c = 0;
        if(c > 1) c = 1;
        uint8_t a = (uint8_t)(c * 255.0f + 0.5f);
        res.alpha[i] = a;
        res.rgba[i * 4 + 0] = 255;
        res.rgba[i * 4 + 1] = 255;
        res.rgba[i * 4 + 2] = 255;
        res.rgba[i * 4 + 3] = a;
    }
}

const TtfFace *pickFace(uint32_t cp, uint32_t &gid)
{
    for(int i = 0; i < 2; i++)
    {
        const TtfFace *f = gLayout[i];
        if(!f) continue;
        uint32_t g = f->glyphIndex(cp);
        if(g)
        {
            gid = g;
            return f;
        }
    }
    gid = 0;
    return NULL;
}

} // namespace

extern "C" int ac_ttf_init(void)
{
    if(gInited) return gActive ? 1 : 0;
    gInited = true;
    loadSlot(gSC, "/system/fonts/HarmonyOS_Sans_SC.ttf");
    loadSlot(gSans, "/system/fonts/HarmonyOS_Sans.ttf");
    if(gLang == 2) loadSlot(gTC, "/system/fonts/HarmonyOS_Sans_TC.ttf");
    buildLayout();
    AC_DBG("ttf: init active=%d lang=%d", gActive ? 1 : 0, gLang);
    return gActive ? 1 : 0;
}

extern "C" void ac_ttf_set_lang(int lang)
{
    if(lang < 0) lang = 0;
    if(lang > 3) lang = 3;
    gLang = lang;
    if(!gInited) return;
    if(lang == 2) loadSlot(gTC, "/system/fonts/HarmonyOS_Sans_TC.ttf");
    buildLayout();
    resetAtlas();
    // keep the GL texture; referenced texels are overwritten as glyphs are repacked
}

extern "C" int ac_ttf_active(void)
{
    return gActive ? 1 : 0;
}

extern "C" int ac_ttf_ascent(void)
{
    return gAscent;
}

extern "C" int ac_ttf_advance(uint32_t cp)
{
    if(!gActive) return 0;
    auto it = gAdvances.find(cp);
    if(it != gAdvances.end()) return it->second;
    uint32_t gid = 0;
    const TtfFace *face = pickFace(cp, gid);
    int adv = 0;
    if(face)
    {
        float scale = (float)EM_PX / face->unitsPerEm;
        adv = (int)floorf(face->advanceUnits(gid) * scale + 0.5f);
        if(adv < 0) adv = 0;
    }
    gAdvances[cp] = adv;
    return adv;
}

extern "C" int ac_ttf_prepare(uint32_t cp)
{
    if(!gActive) return 0;
    auto it = gGlyphs.find(cp);
    if(it != gGlyphs.end()) return 1;
    uint32_t gid = 0;
    const TtfFace *face = pickFace(cp, gid);
    RasterResult rr;
    if(face) rasterizeGlyph(*face, gid, rr);
    else rr.advance = 0;

    if(rr.w <= 0 || rr.h <= 0)
    {
        CachedGlyph cg;
        cg.m.valid = 1;
        cg.m.w = cg.m.h = 0;
        cg.m.left = cg.m.top = 0;
        cg.m.advance = rr.advance;
        cg.m.u0 = cg.m.v0 = cg.m.u1 = cg.m.v1 = 0;
        cg.uploaded = true;
        gGlyphs[cp] = cg;
        return 1;
    }

    if(gAtlasX + rr.w + 1 > ATLAS_W)
    {
        gAtlasX = 0;
        gAtlasY += gRowH + 1;
        gRowH = 0;
    }
    if(gAtlasY + rr.h + 1 > ATLAS_H)
    {
        resetAtlas();
        return -1;
    }

    CachedGlyph cg;
    cg.atlasX = gAtlasX;
    cg.atlasY = gAtlasY;
    gAtlasX += rr.w + 1;
    if(rr.h > gRowH) gRowH = rr.h;
    cg.m.valid = 1;
    cg.m.w = rr.w;
    cg.m.h = rr.h;
    cg.m.left = rr.left;
    cg.m.top = rr.top;
    cg.m.advance = rr.advance;
    cg.m.u0 = (float)cg.atlasX / (float)ATLAS_W;
    cg.m.v0 = (float)cg.atlasY / (float)ATLAS_H;
    cg.m.u1 = (float)(cg.atlasX + rr.w) / (float)ATLAS_W;
    cg.m.v1 = (float)(cg.atlasY + rr.h) / (float)ATLAS_H;
    cg.pending = true;
    cg.pixels.swap(rr.rgba);
    gGlyphs[cp] = cg;
    return 1;
}

static bool ensureTexture()
{
    if(gTex) return true;
    glGenTextures(1, &gTex);
    if(!gTex) return false;
    glBindTexture(GL_TEXTURE_2D, gTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ATLAS_W, ATLAS_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    return true;
}

extern "C" void ac_ttf_flush(void)
{
    if(!gActive) return;
    bool any = false;
    for(auto &kv : gGlyphs) if(kv.second.pending) { any = true; break; }
    if(!any) return;
    if(!ensureTexture()) return;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, gTex);
    for(auto &kv : gGlyphs)
    {
        CachedGlyph &cg = kv.second;
        if(!cg.pending) continue;
        if(!cg.pixels.empty() && cg.m.w > 0 && cg.m.h > 0)
        {
            glTexSubImage2D(GL_TEXTURE_2D, 0, cg.atlasX, cg.atlasY, cg.m.w, cg.m.h, GL_RGBA, GL_UNSIGNED_BYTE, cg.pixels.data());
        }
        cg.pending = false;
        cg.uploaded = true;
        cg.pixels.clear();
        cg.pixels.shrink_to_fit();
    }
}

extern "C" int ac_ttf_get(uint32_t cp, ACTtfGlyphMetrics *out)
{
    if(!gActive || !out) return 0;
    auto it = gGlyphs.find(cp);
    if(it == gGlyphs.end()) return 0;
    CachedGlyph &cg = it->second;
    if(!cg.uploaded) return 0;
    *out = cg.m;
    return 1;
}

extern "C" void ac_ttf_bind(void)
{
    if(!gActive) return;
    ac_ttf_flush();
    if(gTex) glBindTexture(GL_TEXTURE_2D, gTex);
}

extern "C" void ac_ttf_reload(void)
{
    if(gTex)
    {
        glDeleteTextures(1, &gTex);
        gTex = 0;
    }
    resetAtlas();
}
