// SDL2 -> SDL3 compatibility layer for AssaultCube on HarmonyOS.

#include "cube.h"

#undef SDL_Event
#undef SDL_PollEvent

#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <unistd.h>
#include <hilog/log.h>

#undef LOG_DOMAIN
#undef LOG_TAG
#define LOG_DOMAIN 0xD001
#define LOG_TAG "AC"

static void ac_logi(const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG, "%{public}s", buf);
}

extern void ac_setmainthreadid();
extern "C" void AC_GL1_Reset(void);

static SDL_Window *g_ac_window = NULL;
static int g_ac_fullscreen = 0;

static AC_SDL_Event g_ac_pending;
static int g_ac_pending_valid = 0;

/* ---------------- cursor lock / injected mouse deltas ---------------- */

/* While the system cursor is locked (OH_WindowManager_LockCursor with
 * follow=false), XComponent mouse coordinates freeze, so relative motion is
 * fed in from ArkUI's hardware rawDeltaX/Y via AC_InjectMouseDelta. */
static pthread_mutex_t g_inj_mutex = PTHREAD_MUTEX_INITIALIZER;
static float g_inj_dx = 0.0f;
static float g_inj_dy = 0.0f;
static int g_cursor_locked = 0;
static int g_ac_relative = 0;
/* 0: none, 1: lock, 2: unlock; consumed by ArkTS via consumeCursorLockRequest. */
static int g_lock_req = 0;

static void ac_request_lock(int req)
{
    pthread_mutex_lock(&g_inj_mutex);
    g_lock_req = req;
    pthread_mutex_unlock(&g_inj_mutex);
}

extern "C" void AC_InjectMouseDelta(float dx, float dy)
{
    if (dx == 0.0f && dy == 0.0f) return;
    pthread_mutex_lock(&g_inj_mutex);
    g_inj_dx += dx;
    g_inj_dy += dy;
    pthread_mutex_unlock(&g_inj_mutex);
}

extern "C" void AC_SetCursorLocked(int locked)
{
    int changed;
    pthread_mutex_lock(&g_inj_mutex);
    changed = (g_cursor_locked == 0) == (locked != 0);
    g_cursor_locked = locked ? 1 : 0;
    if (!g_cursor_locked) {
        g_inj_dx = 0.0f;
        g_inj_dy = 0.0f;
    }
    pthread_mutex_unlock(&g_inj_mutex);
    if (changed) ac_logi("cursor locked state -> %d", g_cursor_locked);
}

extern "C" int AC_ConsumeCursorLockRequest(void)
{
    pthread_mutex_lock(&g_inj_mutex);
    int r = g_lock_req;
    g_lock_req = 0;
    pthread_mutex_unlock(&g_inj_mutex);
    return r;
}

static bool ac_take_injected_motion(float *dx, float *dy)
{
    pthread_mutex_lock(&g_inj_mutex);
    if (!g_cursor_locked || !g_ac_relative) {
        g_inj_dx = 0.0f;
        g_inj_dy = 0.0f;
        pthread_mutex_unlock(&g_inj_mutex);
        return false;
    }
    float ax = g_inj_dx, ay = g_inj_dy;
    int ix = (int)lrintf(ax);
    int iy = (int)lrintf(ay);
    if (ix == 0 && iy == 0) {
        pthread_mutex_unlock(&g_inj_mutex);
        return false;
    }
    g_inj_dx = ax - (float)ix;
    g_inj_dy = ay - (float)iy;
    pthread_mutex_unlock(&g_inj_mutex);
    *dx = (float)ix;
    *dy = (float)iy;
    return true;
}

/* ---------------- init / version ---------------- */

int AC_Init(Uint32 flags)
{
    Uint32 want = flags & (SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD | SDL_INIT_EVENTS);
    if ((SDL_InitSubSystem)((SDL_InitFlags)want)) return 0;
    return -1;
}

int AC_InitSubSystem(Uint32 flags)
{
    return AC_Init(flags);
}

int AC_GetVersion(SDL_version *ver)
{
    int v = (SDL_GetVersion)();
    int full = SDL_VERSIONNUM(SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v));
    if (ver) {
        ver->major = (Uint8)SDL_VERSIONNUM_MAJOR(v);
        ver->minor = (Uint8)SDL_VERSIONNUM_MINOR(v);
        ver->patch = (Uint8)SDL_VERSIONNUM_MICRO(v);
    }
    return full;
}

/* ---------------- window / display ---------------- */

SDL_Window *AC_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags)
{
    (void)x;
    (void)y;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

    Uint32 sflags = flags & ~(Uint32)SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) sflags |= (Uint32)SDL_WINDOW_FULLSCREEN;
    sflags |= (Uint32)SDL_WINDOW_OPENGL;

    ac_logi("SDL_CreateWindow title=%s w=%d h=%d flags=0x%x", title ? title : "", w, h, (unsigned)sflags);
    SDL_Window *win = (SDL_CreateWindow)(title, w, h, (SDL_WindowFlags)sflags);
    if (win) {
        AC_GL1_Reset();
        g_ac_window = win;
        g_ac_fullscreen = (sflags & SDL_WINDOW_FULLSCREEN) ? 1 : 0;
        ac_logi("SDL_CreateWindow ok, window=%p", (void *)win);
    } else {
        ac_logi("SDL_CreateWindow failed: %s", SDL_GetError());
    }
    return win;
}

void AC_DestroyWindow(SDL_Window *window)
{
    if (window == g_ac_window) {
        g_ac_window = NULL;
        g_ac_fullscreen = 0;
        g_ac_relative = 0;
    }
    if (window) (SDL_DestroyWindow)(window);
}

int AC_SetWindowFullscreen(SDL_Window *window, Uint32 flags)
{
    bool fs = (flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0;
    if (window == g_ac_window) g_ac_fullscreen = fs ? 1 : 0;
    if (!window) return -1;
    (SDL_SetWindowFullscreen)(window, fs);
    return 0;
}

int AC_GetWindowFlags(SDL_Window *window)
{
    Uint64 f = (SDL_GetWindowFlags)(window);
    if (window && window == g_ac_window && g_ac_fullscreen) f |= (Uint64)SDL_WINDOW_FULLSCREEN;
    return (int)f;
}

int AC_ShowCursor(int show)
{
    bool ok = show ? (SDL_ShowCursor)() : (SDL_HideCursor)();
    return ok ? 0 : -1;
}

int AC_SetRelativeMouseMode(int enabled)
{
    SDL_Window *w = g_ac_window;
    if (!w) w = (SDL_GetKeyboardFocus)();
    if (!w) return -1;
    if (!SDL_SetWindowRelativeMouseMode(w, enabled != 0)) {
        ac_logi("SetRelativeMouseMode(%d) failed: err=%s", enabled, SDL_GetError());
        return -1;
    }
    g_ac_relative = enabled ? 1 : 0;
    ac_request_lock(enabled ? 1 : 2);
    ac_logi("relative mouse mode -> %d", enabled != 0);
    return 0;
}

int AC_SetWindowBrightness(SDL_Window *window, float brightness)
{
    (void)window;
    (void)brightness;
    return 0;
}

static SDL_DisplayID ac_display_id(int displayIndex)
{
    SDL_DisplayID id = SDL_GetPrimaryDisplay();
    if (displayIndex == 0) return id;
    int n = 0;
    SDL_DisplayID *ids = SDL_GetDisplays(&n);
    if (ids) {
        if (displayIndex > 0 && displayIndex < n) id = ids[displayIndex];
        SDL_free(ids);
    }
    return id;
}

int AC_GetNumDisplayModes(int displayIndex)
{
    SDL_DisplayID id = ac_display_id(displayIndex);
    int count = 0;
    SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(id, &count);
    if (modes) {
        SDL_free(modes);
        if (count > 0) return count;
    }
    return SDL_GetDesktopDisplayMode(id) ? 1 : 0;
}

int AC_GetDisplayMode(int displayIndex, int modeIndex, SDL_DisplayMode *mode)
{
    if (!mode) return -1;
    SDL_DisplayID id = ac_display_id(displayIndex);
    int count = 0;
    SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(id, &count);
    if (modes) {
        if (count > 0) {
            if (modeIndex >= 0 && modeIndex < count) {
                *mode = *modes[modeIndex];
                SDL_free(modes);
                return 0;
            }
            SDL_free(modes);
            return -1;
        }
        SDL_free(modes);
    }
    const SDL_DisplayMode *dm = SDL_GetDesktopDisplayMode(id);
    if (dm && modeIndex == 0) {
        *mode = *dm;
        return 0;
    }
    return -1;
}

int AC_GetDisplayBounds(int displayIndex, SDL_Rect *rect)
{
    if (!rect) return -1;
    SDL_DisplayID id = ac_display_id(displayIndex);
    return (SDL_GetDisplayBounds)(id, rect) ? 0 : -1;
}

const Uint8 *AC_GetKeyboardState(int *numkeys)
{
    return (const Uint8 *)(const void *)(SDL_GetKeyboardState)(numkeys);
}

/* ---------------- WAV loader ---------------- */

static bool wav_read_exact(stream *f, void *buf, int n)
{
    if (n <= 0) return true;
    return f->read(buf, n) == n;
}

bool ac_wav_load(stream *f, SDL_AudioSpec *spec, Uint8 **data, Uint32 *len)
{
    if (!f || !spec || !data || !len) return false;
    unsigned char hdr[12];
    if (!wav_read_exact(f, hdr, 12)) return false;
    if (memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) return false;

    int fmt_tag = 0, channels = 0, rate = 0, bits = 0;
    bool have_fmt = false;
    Uint8 *pcm = NULL;
    Uint32 pcm_len = 0;

    for (;;) {
        unsigned char ch[8];
        if (!wav_read_exact(f, ch, 8)) break;
        Uint32 csize = (Uint32)ch[4] | ((Uint32)ch[5] << 8) | ((Uint32)ch[6] << 16) | ((Uint32)ch[7] << 24);
        if (memcmp(ch, "fmt ", 4) == 0) {
            if (csize < 16 || csize > 40) break;
            unsigned char fm[40];
            if (!wav_read_exact(f, fm, (int)csize)) break;
            fmt_tag = (int)(fm[0] | (fm[1] << 8));
            channels = (int)(fm[2] | (fm[3] << 8));
            rate = (int)((Uint32)fm[4] | ((Uint32)fm[5] << 8) | ((Uint32)fm[6] << 16) | ((Uint32)fm[7] << 24));
            bits = (int)(fm[14] | (fm[15] << 8));
            have_fmt = true;
            if (csize & 1) {
                unsigned char pad;
                wav_read_exact(f, &pad, 1);
            }
        } else if (memcmp(ch, "data", 4) == 0) {
            if (!have_fmt || csize == 0 || csize > (64u << 20)) break;
            pcm = (Uint8 *)malloc(csize);
            if (!pcm) break;
            if (!wav_read_exact(f, pcm, (int)csize)) {
                free(pcm);
                pcm = NULL;
                break;
            }
            pcm_len = csize;
            break;
        } else {
            if (csize > (64u << 20)) break;
            long pos = f->tell();
            if (!f->seek(pos + (long)csize + (long)(csize & 1))) break;
        }
    }
    if (!pcm) return false;
    if (fmt_tag != 1 || (channels != 1 && channels != 2) || rate <= 0 || (bits != 8 && bits != 16)) {
        free(pcm);
        return false;
    }
    spec->freq = rate;
    spec->channels = channels;
    spec->format = (bits == 8) ? SDL_AUDIO_U8 : SDL_AUDIO_S16;
    *data = pcm;
    *len = pcm_len;
    return true;
}

/* ---------------- event translation ---------------- */

static void ac_set_window_event(AC_SDL_Event *out, Uint8 ev, Sint32 d1, Sint32 d2, Uint32 ts)
{
    out->type = SDL_WINDOWEVENT;
    out->window.event = ev;
    out->window.data1 = d1;
    out->window.data2 = d2;
    out->window.timestamp = ts;
}

int AC_PollEvent(AC_SDL_Event *out)
{
    if (!out) return 0;
    for (;;) {
        if (g_ac_pending_valid) {
            *out = g_ac_pending;
            g_ac_pending_valid = 0;
            return 1;
        }
        float inj_x, inj_y;
        if (ac_take_injected_motion(&inj_x, &inj_y)) {
            memset(out, 0, sizeof(*out));
            out->type = SDL_MOUSEMOTION;
            out->motion.xrel = (int)inj_x;
            out->motion.yrel = (int)inj_y;
            out->motion.timestamp = (Uint32)((SDL_GetTicksNS)() / 1000000ULL);
            return 1;
        }
        SDL_Event e;
        if (!(SDL_PollEvent)(&e)) return 0;
        Uint32 ts = (Uint32)(e.common.timestamp / 1000000ULL);
        switch (e.type) {
            case SDL_EVENT_QUIT:
                memset(out, 0, sizeof(*out));
                out->type = SDL_QUIT;
                out->quit.timestamp = ts;
                return 1;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP: {
                memset(out, 0, sizeof(*out));
                out->type = (e.type == SDL_EVENT_KEY_DOWN) ? SDL_KEYDOWN : SDL_KEYUP;
                SDL_Keycode sym = e.key.key;
                if (sym == SDLK_UNKNOWN && e.key.scancode != SDL_SCANCODE_UNKNOWN) {
                    sym = (SDL_Keycode)(SDLK_SCANCODE_MASK | (Uint32)e.key.scancode);
                }
                out->key.keysym.sym = sym;
                out->key.keysym.scancode = e.key.scancode;
                out->key.keysym.mod = e.key.mod;
                out->key.state = e.key.down ? SDL_PRESSED : SDL_RELEASED;
                out->key.repeat = e.key.repeat ? 1 : 0;
                out->key.timestamp = ts;
                return 1;
            }
            case SDL_EVENT_TEXT_INPUT: {
                memset(out, 0, sizeof(*out));
                out->type = SDL_TEXTINPUT;
                const char *t = e.text.text ? e.text.text : "";
                size_t l = strlen(t);
                if (l > sizeof(out->text.text) - 1) l = sizeof(out->text.text) - 1;
                memcpy(out->text.text, t, l);
                out->text.text[l] = 0;
                out->text.timestamp = ts;
                return 1;
            }
            case SDL_EVENT_MOUSE_MOTION: {
                memset(out, 0, sizeof(*out));
                out->type = SDL_MOUSEMOTION;
                out->motion.x = (int)lrintf(e.motion.x);
                out->motion.y = (int)lrintf(e.motion.y);
                out->motion.xrel = (int)lrintf(e.motion.xrel);
                out->motion.yrel = (int)lrintf(e.motion.yrel);
                out->motion.timestamp = ts;
                return 1;
            }
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                memset(out, 0, sizeof(*out));
                out->type = (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
                out->button.button = e.button.button;
                out->button.state = e.button.down ? SDL_PRESSED : SDL_RELEASED;
                out->button.clicks = e.button.clicks;
                out->button.x = (int)lrintf(e.button.x);
                out->button.y = (int)lrintf(e.button.y);
                out->button.timestamp = ts;
                return 1;
            }
            case SDL_EVENT_MOUSE_WHEEL: {
                memset(out, 0, sizeof(*out));
                out->type = SDL_MOUSEWHEEL;
                out->wheel.x = (int)lrintf(e.wheel.x);
                out->wheel.y = (int)lrintf(e.wheel.y);
                out->wheel.timestamp = ts;
                return 1;
            }
            case SDL_EVENT_WINDOW_SHOWN:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_SHOWN, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_HIDDEN:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_HIDDEN, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_EXPOSED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_EXPOSED, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_MOVED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_MOVED, e.window.data1, e.window.data2, ts);
                return 1;
            case SDL_EVENT_WINDOW_RESIZED: {
                Uint32 w = (Uint32)e.window.data1, h = (Uint32)e.window.data2;
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_SIZE_CHANGED, (Sint32)w, (Sint32)h, ts);
                memset(&g_ac_pending, 0, sizeof(g_ac_pending));
                ac_set_window_event(&g_ac_pending, SDL_WINDOWEVENT_RESIZED, (Sint32)w, (Sint32)h, ts);
                g_ac_pending_valid = 1;
                return 1;
            }
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_SIZE_CHANGED, e.window.data1, e.window.data2, ts);
                return 1;
            case SDL_EVENT_WINDOW_MINIMIZED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_MINIMIZED, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_MAXIMIZED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_MAXIMIZED, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_RESTORED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_RESTORED, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_ENTER, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_LEAVE, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_FOCUS_GAINED, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                memset(out, 0, sizeof(*out));
                ac_set_window_event(out, SDL_WINDOWEVENT_FOCUS_LOST, 0, 0, ts);
                return 1;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                memset(out, 0, sizeof(*out));
                out->type = SDL_QUIT;
                out->quit.timestamp = ts;
                return 1;
            default:
                break;
        }
    }
}

/* ---------------- data dir / main start ---------------- */

static pthread_mutex_t g_dir_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_dir_cond = PTHREAD_COND_INITIALIZER;
static char g_dir[1024] = "";
static int g_dir_set = 0;

void AC_SetDataDir(const char *dir)
{
    if (!dir) return;
    pthread_mutex_lock(&g_dir_mutex);
    strncpy(g_dir, dir, sizeof(g_dir) - 1);
    g_dir[sizeof(g_dir) - 1] = 0;
    g_dir_set = 1;
    pthread_cond_broadcast(&g_dir_cond);
    pthread_mutex_unlock(&g_dir_mutex);
    ac_logi("data dir set: %s", dir);
}

void AC_DBG(const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, "AC/DBG", "%{public}s", buf);
}

void AC_OnMainStart(void)
{
    extern void AC_InstallCrashHandler(void);
    AC_InstallCrashHandler();
    ac_logi("AC_OnMainStart enter");
    pthread_mutex_lock(&g_dir_mutex);
    while (!g_dir_set) pthread_cond_wait(&g_dir_cond, &g_dir_mutex);
    char dir[1024];
    strncpy(dir, g_dir, sizeof(dir) - 1);
    dir[sizeof(dir) - 1] = 0;
    pthread_mutex_unlock(&g_dir_mutex);
    ac_logi("AC_OnMainStart got dir='%s'", dir);

    void ac_setmainthreadid();
    ac_setmainthreadid();
    ac_logi("AC_OnMainStart mainthreadid set");

    if (dir[0]) {
        if (chdir(dir) != 0) {
            ac_logi("chdir(%s) failed: %s", dir, strerror(errno));
        }
    }
    char cwd[512];
    if (!getcwd(cwd, sizeof(cwd))) strcpy(cwd, "?");
    ac_logi("AC main starting, cwd=%s", cwd);
}

void AC_ExitApp(int code)
{
    ac_logi("AC exit, code=%d", code);
    if (!SDL_OpenHarmonyTerminateApplication()) {
        _exit(code);
    }
    for (;;) pause();
}
