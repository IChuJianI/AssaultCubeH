// SDL2 -> SDL3 compatibility layer for the AssaultCube sources on HarmonyOS.
// Included from ac_ohos_platform.h (after SDL3/SDL.h and the other shims).

#ifndef AC_OHOS_SDL_COMPAT_H
#define AC_OHOS_SDL_COMPAT_H

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdint.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

struct stream;

bool SDL_OpenHarmonyTerminateApplication(void);
void *ac_gl_getprocaddress(const char *name);

/* ---------------- basic macros ---------------- */

#ifndef SDL_TRUE
#define SDL_TRUE 1
#endif
#ifndef SDL_FALSE
#define SDL_FALSE 0
#endif
#define SDL_PRESSED 1
#define SDL_RELEASED 0

#define SDL_PATCHLEVEL SDL_MICRO_VERSION
#define SDL_COMPILEDVERSION SDL_VERSIONNUM(SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION)

#ifndef SDL_INIT_TIMER
#define SDL_INIT_TIMER 0x00000001u
#endif
#ifndef SDL_INIT_NOPARACHUTE
#define SDL_INIT_NOPARACHUTE 0x00100000u
#endif

#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x40000000u

#define SDL_SCANCODE_MASK SDLK_SCANCODE_MASK
#define SDL_NUM_SCANCODES SDL_SCANCODE_COUNT

/* ---------------- keymods / keycodes ---------------- */

#define KMOD_NONE SDL_KMOD_NONE
#define KMOD_LSHIFT SDL_KMOD_LSHIFT
#define KMOD_RSHIFT SDL_KMOD_RSHIFT
#define KMOD_LCTRL SDL_KMOD_LCTRL
#define KMOD_RCTRL SDL_KMOD_RCTRL
#define KMOD_LALT SDL_KMOD_LALT
#define KMOD_RALT SDL_KMOD_RALT
#define KMOD_LGUI SDL_KMOD_LGUI
#define KMOD_RGUI SDL_KMOD_RGUI
#define KMOD_CTRL SDL_KMOD_CTRL
#define KMOD_SHIFT SDL_KMOD_SHIFT
#define KMOD_ALT SDL_KMOD_ALT
#define KMOD_GUI SDL_KMOD_GUI
#define KMOD_NUM SDL_KMOD_NUM
#define KMOD_CAPS SDL_KMOD_CAPS
#define KMOD_MODE SDL_KMOD_MODE

#define SDLK_a 'a'
#define SDLK_b 'b'
#define SDLK_c 'c'
#define SDLK_d 'd'
#define SDLK_e 'e'
#define SDLK_f 'f'
#define SDLK_g 'g'
#define SDLK_h 'h'
#define SDLK_i 'i'
#define SDLK_j 'j'
#define SDLK_k 'k'
#define SDLK_l 'l'
#define SDLK_m 'm'
#define SDLK_n 'n'
#define SDLK_o 'o'
#define SDLK_p 'p'
#define SDLK_q 'q'
#define SDLK_r 'r'
#define SDLK_s 's'
#define SDLK_t 't'
#define SDLK_u 'u'
#define SDLK_v 'v'
#define SDLK_w 'w'
#define SDLK_x 'x'
#define SDLK_y 'y'
#define SDLK_z 'z'

#define SDLK_BACKQUOTE SDLK_GRAVE
#define SDLK_QUOTE SDLK_APOSTROPHE
#define SDLK_QUOTEDBL SDLK_DBLAPOSTROPHE

#ifndef SDLK_AUDIOMUTE
#define SDLK_AUDIOMUTE (SDLK_SCANCODE_MASK | 0x701)
#define SDLK_AUDIONEXT (SDLK_SCANCODE_MASK | 0x702)
#define SDLK_AUDIOPLAY (SDLK_SCANCODE_MASK | 0x703)
#define SDLK_AUDIOPREV (SDLK_SCANCODE_MASK | 0x704)
#define SDLK_AUDIOSTOP (SDLK_SCANCODE_MASK | 0x705)
#define SDLK_BRIGHTNESSDOWN (SDLK_SCANCODE_MASK | 0x706)
#define SDLK_BRIGHTNESSUP (SDLK_SCANCODE_MASK | 0x707)
#define SDLK_CALCULATOR (SDLK_SCANCODE_MASK | 0x708)
#define SDLK_COMPUTER (SDLK_SCANCODE_MASK | 0x709)
#define SDLK_DISPLAYSWITCH (SDLK_SCANCODE_MASK | 0x70A)
#define SDLK_EJECT (SDLK_SCANCODE_MASK | 0x70B)
#define SDLK_KBDILLUMDOWN (SDLK_SCANCODE_MASK | 0x70C)
#define SDLK_KBDILLUMTOGGLE (SDLK_SCANCODE_MASK | 0x70D)
#define SDLK_KBDILLUMUP (SDLK_SCANCODE_MASK | 0x70E)
#define SDLK_MAIL (SDLK_SCANCODE_MASK | 0x70F)
#define SDLK_MEDIASELECT (SDLK_SCANCODE_MASK | 0x710)
#define SDLK_WWW (SDLK_SCANCODE_MASK | 0x711)
#endif

/* ---------------- types ---------------- */

typedef struct AC_SDL_version {
    Uint8 major;
    Uint8 minor;
    Uint8 patch;
} SDL_version;

typedef SDL_Mutex SDL_mutex;
typedef SDL_Condition SDL_cond;
typedef SDL_Semaphore SDL_sem;
typedef SDL_Thread SDL_thread;
typedef SDL_ThreadID SDL_threadID;

#define SDL_ThreadID() SDL_GetCurrentThreadID()

/* ---------------- mutex / cond / sem ---------------- */

#define SDL_mutexP(m) SDL_LockMutex(m)
#define SDL_mutexV(m) SDL_UnlockMutex(m)

static inline int AC_SemWait(SDL_sem *s) { SDL_WaitSemaphore(s); return 0; }
static inline int AC_SemTryWait(SDL_sem *s) { return SDL_TryWaitSemaphore(s) ? 0 : 1; }
static inline int AC_SemWaitTimeout(SDL_sem *s, Uint32 ms) { return SDL_WaitSemaphoreTimeout(s, (Sint32)ms) ? 0 : 1; }
static inline int AC_SemValue(SDL_sem *s) { return (int)SDL_GetSemaphoreValue(s); }
static inline int AC_SemPost(SDL_sem *s) { SDL_SignalSemaphore(s); return 0; }

#define SDL_SemWait(s) AC_SemWait(s)
#define SDL_SemTryWait(s) AC_SemTryWait(s)
#define SDL_SemWaitTimeout(s, ms) AC_SemWaitTimeout((s), (Uint32)(ms))
#define SDL_SemValue(s) AC_SemValue(s)
#define SDL_SemPost(s) AC_SemPost(s)

static inline SDL_cond *AC_CreateCond(void) { return SDL_CreateCondition(); }
static inline void AC_DestroyCond(SDL_cond *c) { SDL_DestroyCondition(c); }
static inline int AC_CondSignal(SDL_cond *c) { SDL_SignalCondition(c); return 0; }
static inline int AC_CondBroadcast(SDL_cond *c) { SDL_BroadcastCondition(c); return 0; }
static inline int AC_CondWait(SDL_cond *c, SDL_mutex *m) { SDL_WaitCondition(c, m); return 0; }
static inline int AC_CondWaitTimeout(SDL_cond *c, SDL_mutex *m, Uint32 ms) { return SDL_WaitConditionTimeout(c, m, (Sint32)ms) ? 0 : 1; }

#define SDL_CreateCond() AC_CreateCond()
#define SDL_DestroyCond(c) AC_DestroyCond(c)
#define SDL_CondSignal(c) AC_CondSignal(c)
#define SDL_CondBroadcast(c) AC_CondBroadcast(c)
#define SDL_CondWait(c, m) AC_CondWait((c), (m))
#define SDL_CondWaitTimeout(c, m, ms) AC_CondWaitTimeout((c), (m), (Uint32)(ms))

/* ---------------- init / version ---------------- */

int AC_Init(Uint32 flags);
int AC_InitSubSystem(Uint32 flags);
int AC_GetVersion(SDL_version *ver);

#define SDL_Init(flags) AC_Init((Uint32)(flags))
#define SDL_InitSubSystem(flags) AC_InitSubSystem((Uint32)(flags))
#define SDL_GetVersion(ver) AC_GetVersion(ver)

/* ---------------- window / cursor / mouse ---------------- */

SDL_Window *AC_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags);
void AC_DestroyWindow(SDL_Window *window);
int AC_SetWindowFullscreen(SDL_Window *window, Uint32 flags);
int AC_GetWindowFlags(SDL_Window *window);
int AC_ShowCursor(int show);
int AC_SetRelativeMouseMode(int enabled);
int AC_SetWindowBrightness(SDL_Window *window, float brightness);
int AC_GetNumDisplayModes(int displayIndex);
int AC_GetDisplayMode(int displayIndex, int modeIndex, SDL_DisplayMode *mode);
int AC_GetDisplayBounds(int displayIndex, SDL_Rect *rect);
const Uint8 *AC_GetKeyboardState(int *numkeys);

#define SDL_CreateWindow(title, x, y, w, h, flags) AC_CreateWindow((title), (x), (y), (w), (h), (Uint32)(flags))
#define SDL_DestroyWindow(window) AC_DestroyWindow(window)
#define SDL_SetWindowFullscreen(window, flags) AC_SetWindowFullscreen((window), (Uint32)(flags))
#define SDL_GetWindowFlags(window) AC_GetWindowFlags(window)
#define SDL_ShowCursor(show) AC_ShowCursor(show)
#define SDL_SetRelativeMouseMode(enabled) AC_SetRelativeMouseMode(enabled)
#define SDL_SetWindowBrightness(window, brightness) AC_SetWindowBrightness((window), (brightness))
#define SDL_SetWindowGrab(window, grabbed) SDL_SetWindowMouseGrab((window), (grabbed) != 0)
#define SDL_GetNumDisplayModes(d) AC_GetNumDisplayModes(d)
#define SDL_GetDisplayMode(d, i, m) AC_GetDisplayMode((d), (i), (m))
#define SDL_GetDisplayBounds(d, r) AC_GetDisplayBounds((d), (r))
#define SDL_GetKeyboardState(n) AC_GetKeyboardState(n)
#define SDL_StartTextInput() (0)
#define SDL_StopTextInput() (0)

#define SDL_GL_GetProcAddress(name) ac_gl_getprocaddress(name)
#define SDL_GL_DeleteContext(ctx) SDL_GL_DestroyContext(ctx)

/* ---------------- audio spec format names ---------------- */

#define AUDIO_U8 SDL_AUDIO_U8
#define AUDIO_S8 SDL_AUDIO_S8
#define AUDIO_U16 ((SDL_AudioFormat)0x0010)
#define AUDIO_S16 SDL_AUDIO_S16

bool ac_wav_load(struct stream *f, SDL_AudioSpec *spec, Uint8 **data, Uint32 *len);
#define SDL_FreeWAV(ptr) SDL_free(ptr)

/* ---------------- events ---------------- */

#define SDL_QUIT 0x100
#define SDL_WINDOWEVENT 0x200
#define SDL_KEYDOWN 0x300
#define SDL_KEYUP 0x301
#define SDL_TEXTINPUT 0x303
#define SDL_MOUSEMOTION 0x400
#define SDL_MOUSEBUTTONDOWN 0x401
#define SDL_MOUSEBUTTONUP 0x402
#define SDL_MOUSEWHEEL 0x403

#define SDL_WINDOWEVENT_NONE 0
#define SDL_WINDOWEVENT_SHOWN 1
#define SDL_WINDOWEVENT_HIDDEN 2
#define SDL_WINDOWEVENT_EXPOSED 3
#define SDL_WINDOWEVENT_MOVED 4
#define SDL_WINDOWEVENT_RESIZED 5
#define SDL_WINDOWEVENT_SIZE_CHANGED 6
#define SDL_WINDOWEVENT_MINIMIZED 7
#define SDL_WINDOWEVENT_MAXIMIZED 8
#define SDL_WINDOWEVENT_RESTORED 9
#define SDL_WINDOWEVENT_ENTER 10
#define SDL_WINDOWEVENT_LEAVE 11
#define SDL_WINDOWEVENT_FOCUS_GAINED 12
#define SDL_WINDOWEVENT_FOCUS_LOST 13

typedef struct AC_SDL_Keysym {
    SDL_Keycode sym;
    SDL_Scancode scancode;
    SDL_Keymod mod;
    Uint32 unused;
} AC_SDL_Keysym;

typedef union AC_SDL_Event {
    Uint32 type;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        Uint8 state;
        Uint8 repeat;
        Uint8 padding2;
        Uint8 padding3;
        AC_SDL_Keysym keysym;
    } key;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        char text[32];
    } text;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        Uint32 which;
        Uint8 state;
        Uint8 padding1;
        Uint8 padding2;
        Uint8 padding3;
        int x, y;
        int xrel, yrel;
    } motion;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        Uint32 which;
        Uint8 button;
        Uint8 state;
        Uint8 clicks;
        Uint8 padding1;
        int x, y;
    } button;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        Uint32 which;
        int x, y;
        Uint32 direction;
        float precise_x, precise_y;
    } wheel;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
        Uint8 event;
        Uint8 padding1;
        Uint8 padding2;
        Uint8 padding3;
        Sint32 data1;
        Sint32 data2;
    } window;
    struct {
        Uint32 type;
        Uint32 timestamp;
        Uint32 windowID;
    } quit;
} AC_SDL_Event;

int AC_PollEvent(AC_SDL_Event *event);

#define SDL_Event AC_SDL_Event
#define SDL_PollEvent(event) AC_PollEvent(event)

/* ---------------- app lifecycle / platform hooks ---------------- */

void AC_ExitApp(int code);
void AC_SetDataDir(const char *dir);
void AC_OnMainStart(void);
void AC_DBG(const char *fmt, ...);
void AC_InjectMouseDelta(float dx, float dy);
void AC_SetCursorLocked(int locked);
int AC_ConsumeCursorLockRequest(void);

#ifdef __cplusplus
}
#endif

#endif /* AC_OHOS_SDL_COMPAT_H */
