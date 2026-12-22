// Minimal SDL2-style software surface + SDL_image replacement (stb_image).

#include "cube.h"
#include <SDL3/SDL.h>
#include <errno.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#define STBI_ONLY_PSD
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_GIF
#include "stb_image.h"

struct AcChan { int shift; int bits; };

static AcChan mask_chan(Uint32 mask) {
    AcChan c = {0, 0};
    if (!mask) return c;
    int s = 0;
    while (!(mask & 1u)) { mask >>= 1; s++; }
    int b = 0;
    while (mask & 1u) { mask >>= 1; b++; }
    c.shift = s;
    c.bits = b;
    return c;
}

static Uint8 chan_get(Uint32 px, AcChan c) {
    if (!c.bits) return 0;
    Uint32 v = (px >> c.shift) & ((1u << c.bits) - 1u);
    if (c.bits >= 8) return (Uint8)(v >> (c.bits - 8));
    return (Uint8)((v * 255u) / ((1u << c.bits) - 1u));
}

static Uint32 chan_put(Uint8 v, AcChan c) {
    if (!c.bits) return 0;
    Uint32 m = (1u << c.bits) - 1u;
    Uint32 q = c.bits >= 8 ? ((Uint32)v << (c.bits - 8)) : (((Uint32)v * m + 127u) / 255u);
    return (q & m) << c.shift;
}

static Uint32 read_px(const AC_Surface *s, int x, int y) {
    const Uint8 *row = (const Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
    switch (s->format->BytesPerPixel) {
        case 1: return row[x];
        case 2: return ((const Uint16 *)(const void *)row)[x];
        case 3: {
            const Uint8 *p = row + (size_t)x * 3;
            return (Uint32)p[0] | ((Uint32)p[1] << 8) | ((Uint32)p[2] << 16);
        }
        case 4: return ((const Uint32 *)(const void *)row)[x];
    }
    return 0;
}

static void write_px(AC_Surface *s, int x, int y, Uint32 px) {
    Uint8 *row = (Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
    switch (s->format->BytesPerPixel) {
        case 1: row[x] = (Uint8)px; break;
        case 2: ((Uint16 *)(void *)row)[x] = (Uint16)px; break;
        case 3: {
            Uint8 *p = row + (size_t)x * 3;
            p[0] = (Uint8)(px & 0xff);
            p[1] = (Uint8)((px >> 8) & 0xff);
            p[2] = (Uint8)((px >> 16) & 0xff);
            break;
        }
        case 4: ((Uint32 *)(void *)row)[x] = px; break;
    }
}

static AC_Surface *alloc_surface(int w, int h, int depth, Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
    if (w <= 0 || h <= 0) return NULL;
    if (depth <= 0) {
        depth = 32;
        Rmask = 0x000000ff; Gmask = 0x0000ff00; Bmask = 0x00ff0000; Amask = 0xff000000;
    }
    if (depth == 16 && !Rmask && !Gmask && !Bmask && !Amask) {
        Rmask = 0xF800; Gmask = 0x07E0; Bmask = 0x001F;
    } else if (depth == 24 && !Rmask && !Gmask && !Bmask && !Amask) {
        Rmask = 0x0000ff; Gmask = 0x00ff00; Bmask = 0xff0000;
    } else if (depth == 32 && !Rmask && !Gmask && !Bmask && !Amask) {
        Rmask = 0x000000ff; Gmask = 0x0000ff00; Bmask = 0x00ff0000; Amask = 0xff000000;
    }
    AC_Surface *s = (AC_Surface *)calloc(1, sizeof(AC_Surface));
    if (!s) return NULL;
    AC_PixelFormat *fmt = (AC_PixelFormat *)calloc(1, sizeof(AC_PixelFormat));
    if (!fmt) { free(s); return NULL; }
    s->w = w;
    s->h = h;
    s->format = fmt;
    fmt->BitsPerPixel = depth;
    fmt->BytesPerPixel = depth / 8;
    if (fmt->BytesPerPixel < 1) fmt->BytesPerPixel = 1;
    fmt->Rmask = Rmask; fmt->Gmask = Gmask; fmt->Bmask = Bmask; fmt->Amask = Amask;
    s->alpha_mod = 255;
    s->pitch = ((w * fmt->BytesPerPixel) + 3) & ~3;
    s->pixels = new (std::nothrow) Uint8[(size_t)s->pitch * (size_t)h];
    if (!s->pixels) { free(fmt); free(s); return NULL; }
    memset(s->pixels, 0, (size_t)s->pitch * (size_t)h);
    s->owns_pixels = 1;
    if (depth == 8) {
        AC_Palette *pal = (AC_Palette *)calloc(1, sizeof(AC_Palette));
        if (pal) {
            pal->ncolors = 256;
            pal->colors = (SDL_Color *)calloc(256, sizeof(SDL_Color));
            if (pal->colors) {
                for (int i = 0; i < 256; i++) {
                    pal->colors[i].r = pal->colors[i].g = pal->colors[i].b = (Uint8)i;
                    pal->colors[i].a = 255;
                }
                fmt->palette = pal;
                s->owns_palette = 1;
            } else {
                free(pal);
            }
        }
    }
    return s;
}

extern "C" AC_Surface *AC_CreateRGBSurface(Uint32 flags, int width, int height, int depth,
                                           Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
    (void)flags;
    return alloc_surface(width, height, depth, Rmask, Gmask, Bmask, Amask);
}

extern "C" AC_Surface *AC_CreateRGBSurfaceFrom(void *pixels, int width, int height, int depth, int pitch,
                                               Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
    if (!pixels || width <= 0 || height <= 0) return NULL;
    if (depth == 24 && !Rmask && !Gmask && !Bmask) {
        Rmask = 0x0000ff; Gmask = 0x00ff00; Bmask = 0xff0000;
    }
    AC_Surface *s = (AC_Surface *)calloc(1, sizeof(AC_Surface));
    if (!s) return NULL;
    AC_PixelFormat *fmt = (AC_PixelFormat *)calloc(1, sizeof(AC_PixelFormat));
    if (!fmt) { free(s); return NULL; }
    s->w = width;
    s->h = height;
    s->pitch = pitch ? pitch : width * (depth / 8);
    s->pixels = pixels;
    s->format = fmt;
    s->owns_pixels = 0;
    s->alpha_mod = 255;
    fmt->BitsPerPixel = depth;
    fmt->BytesPerPixel = depth / 8;
    fmt->Rmask = Rmask; fmt->Gmask = Gmask; fmt->Bmask = Bmask; fmt->Amask = Amask;
    return s;
}

extern "C" void AC_FreeSurface(AC_Surface *s) {
    if (!s) return;
    if (s->owns_pixels && s->pixels) delete[] (Uint8 *)s->pixels;
    if (s->format) {
        if (s->owns_palette && s->format->palette) {
            free(s->format->palette->colors);
            free(s->format->palette);
        }
        free(s->format);
    }
    free(s);
}

extern "C" int AC_BlitSurface(const AC_Surface *src, const void *srcrect, AC_Surface *dst, void *dstrect) {
    (void)srcrect; (void)dstrect;
    if (!src || !dst || !src->pixels || !dst->pixels || !src->format || !dst->format) return -1;
    int w = src->w < dst->w ? src->w : dst->w;
    int h = src->h < dst->h ? src->h : dst->h;
    int sbpp = src->format->BytesPerPixel;
    int dbpp = dst->format->BytesPerPixel;
    bool src_pal = src->format->palette != NULL;
    bool src_has_a = src->format->Amask != 0;
    AcChan sr = mask_chan(src->format->Rmask), sg = mask_chan(src->format->Gmask),
           sb = mask_chan(src->format->Bmask), sa = mask_chan(src->format->Amask);
    AcChan dr = mask_chan(dst->format->Rmask), dg = mask_chan(dst->format->Gmask),
           db = mask_chan(dst->format->Bmask), da = mask_chan(dst->format->Amask);
    bool dst_pal = dst->format->palette != NULL;
    for (int y = 0; y < h; y++) {
        const Uint8 *srow = (const Uint8 *)src->pixels + (size_t)y * (size_t)src->pitch;
        Uint8 *drow = (Uint8 *)dst->pixels + (size_t)y * (size_t)dst->pitch;
        for (int x = 0; x < w; x++) {
            Uint32 spx;
            if (sbpp == 1) spx = srow[x];
            else if (sbpp == 2) spx = ((const Uint16 *)(const void *)srow)[x];
            else if (sbpp == 3) { const Uint8 *p = srow + (size_t)x * 3; spx = (Uint32)p[0] | ((Uint32)p[1] << 8) | ((Uint32)p[2] << 16); }
            else spx = ((const Uint32 *)(const void *)srow)[x];
            Uint8 r = 0, g = 0, b = 0, a = 255;
            bool transparent = false;
            if (src_pal) {
                Uint32 idx = spx & 0xff;
                if (src->has_colorkey && idx == src->colorkey) transparent = true;
                else if ((int)idx < src->format->palette->ncolors) {
                    const SDL_Color &c = src->format->palette->colors[idx];
                    r = c.r; g = c.g; b = c.b;
                    a = src_has_a ? c.a : 255;
                }
            } else if (src->has_colorkey && spx == src->colorkey) {
                transparent = true;
            } else {
                r = chan_get(spx, sr);
                g = chan_get(spx, sg);
                b = chan_get(spx, sb);
                a = src_has_a ? chan_get(spx, sa) : 255;
            }
            if (transparent) {
                r = g = b = a = 0;
            } else if (src_has_a && src->alpha_mod != 255) {
                a = (Uint8)(((unsigned)a * src->alpha_mod) / 255u);
            }
            if (dbpp == 1) {
                drow[x] = r;
            } else {
                Uint32 dpx;
                if (dst_pal) {
                    dpx = r;
                } else {
                    dpx = chan_put(r, dr) | chan_put(g, dg) | chan_put(b, db);
                    if (dst->format->Amask) dpx |= chan_put(a, da);
                }
                if (dbpp == 2) ((Uint16 *)(void *)drow)[x] = (Uint16)dpx;
                else if (dbpp == 3) {
                    Uint8 *p = drow + (size_t)x * 3;
                    p[0] = (Uint8)(dpx & 0xff);
                    p[1] = (Uint8)((dpx >> 8) & 0xff);
                    p[2] = (Uint8)((dpx >> 16) & 0xff);
                } else {
                    ((Uint32 *)(void *)drow)[x] = dpx;
                }
            }
        }
    }
    return 0;
}

extern "C" int AC_SetSurfaceAlphaMod(AC_Surface *s, Uint8 alpha) {
    if (!s) return -1;
    s->alpha_mod = alpha;
    return 0;
}

extern "C" int AC_SetColorKey(AC_Surface *s, int flag, Uint32 key) {
    if (!s) return -1;
    s->has_colorkey = flag ? 1 : 0;
    s->colorkey = key;
    return 0;
}

extern "C" int AC_GetColorKey(AC_Surface *s, Uint32 *key) {
    if (key) *key = 0;
    if (!s || !s->has_colorkey) return -1;
    if (key) *key = s->colorkey;
    return 0;
}

// ---- image loading via stb_image ----

static bool png_gray_trns(const unsigned char *d, int len, Uint32 *key) {
    static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    if (len < 8 || memcmp(d, sig, 8) != 0) return false;
    int off = 8, color_type = -1, bit_depth = -1;
    while (off + 12 <= len) {
        unsigned plen = ((unsigned)d[off] << 24) | ((unsigned)d[off + 1] << 16) | ((unsigned)d[off + 2] << 8) | (unsigned)d[off + 3];
        const unsigned char *type = d + off + 4;
        const unsigned char *data = d + off + 8;
        if (off + 12 + (long)plen > len) break;
        if (memcmp(type, "IHDR", 4) == 0 && plen >= 13) {
            bit_depth = data[8];
            color_type = data[9];
        } else if (memcmp(type, "tRNS", 4) == 0) {
            if (color_type == 0 && bit_depth == 8 && plen >= 2) {
                *key = ((Uint32)data[0] << 8) | (Uint32)data[1];
                return true;
            }
            if (color_type == 0 && bit_depth < 8 && plen >= 2) {
                *key = ((Uint32)data[0] << 8) | (Uint32)data[1];
                return true;
            }
            return false;
        } else if (memcmp(type, "IDAT", 4) == 0) {
            break;
        }
        off += 12 + (int)plen;
    }
    return false;
}

struct StbiMemReader { const unsigned char *data; int len; int pos; };

static int stbi_mem_read(void *user, char *out, int size) {
    StbiMemReader *m = (StbiMemReader *)user;
    int avail = m->len - m->pos;
    if (avail <= 0) return 0;
    if (size > avail) size = avail;
    memcpy(out, m->data + m->pos, (size_t)size);
    m->pos += size;
    return size;
}

static void stbi_mem_skip(void *user, int n) {
    StbiMemReader *m = (StbiMemReader *)user;
    int p = m->pos + n;
    if (p < 0) p = 0;
    if (p > m->len) p = m->len;
    m->pos = p;
}

static int stbi_mem_eof(void *user) {
    StbiMemReader *m = (StbiMemReader *)user;
    return m->pos >= m->len;
}

extern "C" AC_Surface *AC_LoadImageMemory(const void *data, int len) {
    if (!data || len <= 0) return NULL;
    int w = 0, h = 0, comp = 0;
    StbiMemReader mr = { (const unsigned char *)data, len, 0 };
    stbi_io_callbacks cb = { stbi_mem_read, stbi_mem_skip, stbi_mem_eof };
    unsigned char *px = stbi_load_from_callbacks(&cb, &mr, &w, &h, &comp, 0);
    if (!px || w <= 0 || h <= 0 || comp <= 0) {
        AC_DBG("AC_LoadImageMemory failed: len=%d", len);
        if (px) stbi_image_free(px);
        return NULL;
    }
    AC_Surface *s = NULL;
    if (comp == 1) {
        s = alloc_surface(w, h, 8, 0, 0, 0, 0);
        if (s) {
            for (int y = 0; y < h; y++) {
                Uint8 *row = (Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
                memcpy(row, px + (size_t)y * (size_t)w, (size_t)w);
            }
            Uint32 key = 0;
            if (png_gray_trns((const unsigned char *)data, len, &key)) {
                s->has_colorkey = 1;
                s->colorkey = key;
            }
        }
    } else if (comp == 2) {
        s = alloc_surface(w, h, 32, 0x000000ff, 0x0000ff00, 0x00ff0000, 0xff000000);
        if (s) {
            for (int y = 0; y < h; y++) {
                const Uint8 *src = px + (size_t)y * (size_t)w * 2;
                Uint8 *row = (Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
                for (int x = 0; x < w; x++) {
                    Uint8 g = src[x * 2], a = src[x * 2 + 1];
                    row[x * 4 + 0] = g; row[x * 4 + 1] = g; row[x * 4 + 2] = g; row[x * 4 + 3] = a;
                }
            }
        }
    } else if (comp == 3) {
        s = alloc_surface(w, h, 24, 0x0000ff, 0x00ff00, 0xff0000, 0);
        if (s) {
            for (int y = 0; y < h; y++) {
                memcpy((Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch, px + (size_t)y * (size_t)w * 3, (size_t)w * 3);
            }
        }
    } else {
        s = alloc_surface(w, h, 32, 0x000000ff, 0x0000ff00, 0x00ff0000, 0xff000000);
        if (s) {
            for (int y = 0; y < h; y++) {
                memcpy((Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch, px + (size_t)y * (size_t)w * 4, (size_t)w * 4);
            }
        }
    }
    stbi_image_free(px);
    return s;
}

extern "C" AC_Surface *AC_LoadImageFile(const char *file) {
    if (!file) return NULL;
    FILE *fp = fopen(file, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long sz = ftell(fp);
    if (sz <= 0 || sz > (256L << 20)) { fclose(fp); return NULL; }
    fseek(fp, 0, SEEK_SET);
    unsigned char *buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    if (got != (size_t)sz) { free(buf); return NULL; }
    AC_Surface *s = AC_LoadImageMemory(buf, (int)sz);
    free(buf);
    return s;
}

extern "C" bool AC_SaveBMPStream(const AC_Surface *s, stream *f) {
    if (!s || !f || !s->pixels || !s->format) return false;
    int w = s->w, h = s->h;
    int rowbytes = w * 3;
    int pad = (4 - (rowbytes & 3)) & 3;
    int imgsize = (rowbytes + pad) * h;
    unsigned char hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B'; hdr[1] = 'M';
    unsigned fsize = 54 + (unsigned)imgsize;
    hdr[2] = (unsigned char)(fsize); hdr[3] = (unsigned char)(fsize >> 8);
    hdr[4] = (unsigned char)(fsize >> 16); hdr[5] = (unsigned char)(fsize >> 24);
    hdr[10] = 54;
    hdr[14] = 40;
    hdr[18] = (unsigned char)w; hdr[19] = (unsigned char)(w >> 8); hdr[20] = (unsigned char)(w >> 16); hdr[21] = (unsigned char)(w >> 24);
    hdr[22] = (unsigned char)h; hdr[23] = (unsigned char)(h >> 8); hdr[24] = (unsigned char)(h >> 16); hdr[25] = (unsigned char)(h >> 24);
    hdr[26] = 1; hdr[28] = 24;
    hdr[34] = (unsigned char)imgsize; hdr[35] = (unsigned char)(imgsize >> 8);
    hdr[36] = (unsigned char)(imgsize >> 16); hdr[37] = (unsigned char)(imgsize >> 24);
    if (f->write(hdr, 54) != 54) return false;
    AcChan r = mask_chan(s->format->Rmask), g = mask_chan(s->format->Gmask), b = mask_chan(s->format->Bmask);
    unsigned char *row = (unsigned char *)calloc(1, (size_t)(rowbytes + pad));
    if (!row) return false;
    bool ok = true;
    for (int y = h - 1; y >= 0 && ok; y--) {
        const unsigned char *src = (const unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch;
        for (int x = 0; x < w; x++) {
            Uint32 px;
            int bpp = s->format->BytesPerPixel;
            if (bpp == 4) px = ((const Uint32 *)(const void *)src)[x];
            else if (bpp == 3) { const unsigned char *p = src + (size_t)x * 3; px = (Uint32)p[0] | ((Uint32)p[1] << 8) | ((Uint32)p[2] << 16); }
            else if (bpp == 2) px = ((const Uint16 *)(const void *)src)[x];
            else px = src[x];
            row[x * 3 + 0] = chan_get(px, b);
            row[x * 3 + 1] = chan_get(px, g);
            row[x * 3 + 2] = chan_get(px, r);
        }
        if (f->write(row, rowbytes + pad) != rowbytes + pad) ok = false;
    }
    free(row);
    return ok;
}
