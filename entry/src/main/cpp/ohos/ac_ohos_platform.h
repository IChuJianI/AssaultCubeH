// HarmonyOS (OHOS) platform replacement for the SDL2/OpenAL/Vorbis/GL1
// dependency set of AssaultCube. Included from platform.h under __OHOS__.

#ifndef AC_OHOS_PLATFORM_H
#define AC_OHOS_PLATFORM_H

#define SDL_DISABLE_OLD_NAMES

#include <SDL3/SDL.h>
#include <setjmp.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "gl1.h"
#include "al1.h"
#include "vorbis_shim.h"
#include "ac_surface.h"
#include "ac_sdl_compat.h"

#ifndef MOD_KEYS_CTRL
#define MOD_KEYS_CTRL (SDL_KMOD_LCTRL | SDL_KMOD_RCTRL)
#endif

#endif /* AC_OHOS_PLATFORM_H */
