// Minimal SDL2-style software surface + SDL_image replacement for AssaultCube
// on HarmonyOS (SDL3 has no compatible SDL_Surface API).

#ifndef AC_OHOS_SURFACE_H
#define AC_OHOS_SURFACE_H

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct stream;

typedef struct AC_Palette {
    int ncolors;
    SDL_Color *colors;
} AC_Palette;

typedef struct AC_PixelFormat {
    int BitsPerPixel;
    int BytesPerPixel;
    Uint32 Rmask, Gmask, Bmask, Amask;
    AC_Palette *palette;
} AC_PixelFormat;

typedef struct AC_Surface {
    int w, h;
    int pitch;
    void *pixels;
    AC_PixelFormat *format;
    int owns_pixels;
    int owns_palette;
    Uint8 alpha_mod;
    int has_colorkey;
    Uint32 colorkey;
} AC_Surface;

AC_Surface *AC_CreateRGBSurface(Uint32 flags, int width, int height, int depth,
                                Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask);
AC_Surface *AC_CreateRGBSurfaceFrom(void *pixels, int width, int height, int depth, int pitch,
                                    Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask);
void AC_FreeSurface(AC_Surface *s);
int AC_BlitSurface(const AC_Surface *src, const void *srcrect, AC_Surface *dst, void *dstrect);
int AC_SetSurfaceAlphaMod(AC_Surface *s, Uint8 alpha);
int AC_SetColorKey(AC_Surface *s, int flag, Uint32 key);
int AC_GetColorKey(AC_Surface *s, Uint32 *key);

AC_Surface *AC_LoadImageFile(const char *file);
AC_Surface *AC_LoadImageMemory(const void *data, int len);
bool AC_SaveBMPStream(const AC_Surface *s, struct stream *f);

#define SDL_Surface AC_Surface
#define SDL_PixelFormat AC_PixelFormat
#define SDL_Palette AC_Palette
#define SDL_SWSURFACE 0
#define SDL_CreateRGBSurface AC_CreateRGBSurface
#define SDL_CreateRGBSurfaceFrom AC_CreateRGBSurfaceFrom
#define SDL_FreeSurface AC_FreeSurface
#define SDL_BlitSurface AC_BlitSurface
#define SDL_SetSurfaceAlphaMod AC_SetSurfaceAlphaMod
#define SDL_SetColorKey AC_SetColorKey
#define SDL_GetColorKey AC_GetColorKey
#define IMG_Load AC_LoadImageFile

#ifdef __cplusplus
}
#endif

#endif /* AC_OHOS_SURFACE_H */
