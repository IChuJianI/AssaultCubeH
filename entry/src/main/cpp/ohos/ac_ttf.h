// Minimal TrueType font engine for the AssaultCube HarmonyOS port.
// Rasterizes glyphs (quadratic outlines, 4x4 coverage) into a single GL atlas.

#ifndef AC_TTF_H
#define AC_TTF_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int valid;
    int w, h;
    int left;    // px from pen position to bitmap left edge
    int top;     // px from baseline up to bitmap top edge
    int advance; // px pen advance
    float u0, v0, u1, v1;
} ACTtfGlyphMetrics;

// Loads the font files. Returns 1 when text can be rendered with TTF.
int ac_ttf_init(void);
// Selects the face layout for a UI language (0=en, 1=zh-CN, 2=zh-TW, 3=ru).
void ac_ttf_set_lang(int lang);
int ac_ttf_active(void);
// px offset from the top of a text row (FONTH high) to the baseline.
int ac_ttf_ascent(void);
// Pen advance in px for a codepoint (no rasterization).
int ac_ttf_advance(uint32_t cp);
// Makes sure the glyph is rasterized and packed into the atlas.
// Returns 0 on failure, 1 when ready, -1 when the atlas was reset (caller restarts).
int ac_ttf_prepare(uint32_t cp);
// Uploads all pending glyphs (must be called outside glBegin).
void ac_ttf_flush(void);
// Fetches metrics of an uploaded glyph. Returns 0 if not available.
int ac_ttf_get(uint32_t cp, ACTtfGlyphMetrics *out);
// Binds the atlas texture for drawing (flushes first if needed).
void ac_ttf_bind(void);
// Recreates the GL texture after a GL context reload.
void ac_ttf_reload(void);

#ifdef __cplusplus
}
#endif

#endif
