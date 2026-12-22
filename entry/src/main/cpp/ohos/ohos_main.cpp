// NAPI module "main": hooks used by the ArkTS page to hand the extracted game
// data directory to native AC, forward hardware mouse deltas during cursor lock,
// and drive the system cursor lock.

#include <dlfcn.h>
#include <napi/native_api.h>
#include <stdint.h>
#include <string.h>
#include <string>

extern "C" void AC_SetDataDir(const char *dir);
extern "C" void AC_InjectMouseDelta(float dx, float dy);
extern "C" void AC_SetCursorLocked(int locked);
extern "C" int AC_ConsumeCursorLockRequest(void);
extern "C" void AC_DBG(const char *fmt, ...);

static napi_value GetUndefined(napi_env env)
{
    napi_value undef = NULL;
    napi_get_undefined(env, &undef);
    return undef;
}

static napi_value JS_SetDataDir(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value argv[1];
    if (napi_get_cb_info(env, info, &argc, argv, NULL, NULL) != napi_ok || argc < 1) {
        return GetUndefined(env);
    }
    size_t len = 0;
    if (napi_get_value_string_utf8(env, argv[0], NULL, 0, &len) != napi_ok) {
        return GetUndefined(env);
    }
    std::string s(len + 1, '\0');
    if (napi_get_value_string_utf8(env, argv[0], &s[0], len + 1, &len) == napi_ok) {
        AC_SetDataDir(s.c_str());
    }
    return GetUndefined(env);
}

static napi_value JS_SendMouseDelta(napi_env env, napi_callback_info info)
{
    size_t argc = 2;
    napi_value argv[2];
    double dx = 0.0, dy = 0.0;
    if (napi_get_cb_info(env, info, &argc, argv, NULL, NULL) != napi_ok || argc < 2 ||
        napi_get_value_double(env, argv[0], &dx) != napi_ok ||
        napi_get_value_double(env, argv[1], &dy) != napi_ok) {
        return GetUndefined(env);
    }
    AC_InjectMouseDelta((float)dx, (float)dy);
    return GetUndefined(env);
}

static napi_value JS_ConsumeCursorLockRequest(napi_env env, napi_callback_info info)
{
    (void)info;
    napi_value out = NULL;
    napi_create_int32(env, AC_ConsumeCursorLockRequest(), &out);
    return out;
}

typedef int32_t (*LockCursorFn)(int32_t, bool);
typedef int32_t (*UnlockCursorFn)(int32_t);

static LockCursorFn g_lock_cursor = NULL;
static UnlockCursorFn g_unlock_cursor = NULL;
static bool g_wm_loaded = false;
static int32_t g_last_lock_ret = -9999;
static int32_t g_last_lock_wid = -1;
static int g_last_lock_req = -1;

static void LoadWindowManagerSymbols(void)
{
    if (g_wm_loaded) return;
    g_wm_loaded = true;
    void *h = dlopen("libnative_window_manager.so", RTLD_LAZY | RTLD_GLOBAL);
    if (!h) {
        AC_DBG("dlopen libnative_window_manager.so failed: %s", dlerror());
        return;
    }
    g_lock_cursor = (LockCursorFn)dlsym(h, "OH_WindowManager_LockCursor");
    g_unlock_cursor = (UnlockCursorFn)dlsym(h, "OH_WindowManager_UnlockCursor");
    AC_DBG("wm symbols: lock=%p unlock=%p", (void *)g_lock_cursor, (void *)g_unlock_cursor);
}

static napi_value JS_SetCursorLock(napi_env env, napi_callback_info info)
{
    size_t argc = 2;
    napi_value argv[2];
    int32_t windowId = -1;
    bool locked = false;
    if (napi_get_cb_info(env, info, &argc, argv, NULL, NULL) != napi_ok || argc < 2 ||
        napi_get_value_int32(env, argv[0], &windowId) != napi_ok ||
        napi_get_value_bool(env, argv[1], &locked) != napi_ok) {
        return GetUndefined(env);
    }
    LoadWindowManagerSymbols();
    int32_t ret = -1;
    if (locked) {
        ret = g_lock_cursor ? g_lock_cursor(windowId, false) : -1000;
    } else {
        ret = g_unlock_cursor ? g_unlock_cursor(windowId) : -1000;
    }
    if (ret != g_last_lock_ret || windowId != g_last_lock_wid || (int)locked != g_last_lock_req) {
        g_last_lock_ret = ret;
        g_last_lock_wid = windowId;
        g_last_lock_req = locked ? 1 : 0;
        AC_DBG("setCursorLock(id=%d, locked=%d) -> %d", (int)windowId, locked ? 1 : 0, (int)ret);
    }
    AC_SetCursorLocked(locked && ret == 0);
    napi_value out = NULL;
    napi_create_int32(env, ret, &out);
    return out;
}

static napi_value Init(napi_env env, napi_value exports)
{
    napi_property_descriptor desc[] = {
        { "setDataDir", NULL, JS_SetDataDir, NULL, NULL, NULL, napi_default, NULL },
        { "sendMouseDelta", NULL, JS_SendMouseDelta, NULL, NULL, NULL, napi_default, NULL },
        { "consumeCursorLockRequest", NULL, JS_ConsumeCursorLockRequest, NULL, NULL, NULL, napi_default, NULL },
        { "setCursorLock", NULL, JS_SetCursorLock, NULL, NULL, NULL, napi_default, NULL },
    };
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    return exports;
}

static napi_module ac_main_module = {
    1,
    0,
    NULL,
    Init,
    "main",
    NULL,
    { 0 },
};

extern "C" __attribute__((constructor)) void AC_RegisterMainModule(void)
{
    napi_module_register(&ac_main_module);
}
