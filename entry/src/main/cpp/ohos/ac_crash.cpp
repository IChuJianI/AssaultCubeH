// In-process crash handler: logs the faulting context and unwind stack to hilog
// (LOG_FATAL, which is visible on device) before letting the default handler run.

#define _GNU_SOURCE
#include <signal.h>
#include <ucontext.h>
#include <unwind.h>
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include <hilog/log.h>

#undef LOG_DOMAIN
#undef LOG_TAG
#define LOG_DOMAIN 0xD001
#define LOG_TAG "AC/CRASH"

struct AcUnwindState {
    int count;
};

static _Unwind_Reason_Code ac_unwind_cb(struct _Unwind_Context *ctx, void *arg)
{
    AcUnwindState *st = (AcUnwindState *)arg;
    if (st->count >= 48) {
        return _URC_END_OF_STACK;
    }
    uintptr_t ip = (uintptr_t)_Unwind_GetIP(ctx);
    Dl_info info;
    memset(&info, 0, sizeof(info));
    if (dladdr((void *)ip, &info)) {
        uintptr_t off = ip - (uintptr_t)info.dli_fbase;
        OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG,
                     "  #%{public}02d pc=%{public}p %{public}s+0x%{public}lx sym=%{public}s",
                     st->count, (void *)ip,
                     info.dli_fname ? info.dli_fname : "?", (unsigned long)off,
                     info.dli_sname ? info.dli_sname : "?");
    } else {
        OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG,
                     "  #%{public}02d pc=%{public}p", st->count, (void *)ip);
    }
    st->count++;
    return _URC_NO_REASON;
}

static void ac_crash_handler(int sig, siginfo_t *si, void *uctx)
{
    ucontext_t *uc = (ucontext_t *)uctx;
    uintptr_t pc = 0, lr = 0, sp = 0, fp = 0, fault = 0;
    if (uc) {
        pc = uc->uc_mcontext.pc;
        sp = uc->uc_mcontext.sp;
        lr = uc->uc_mcontext.regs[30];
        fp = uc->uc_mcontext.regs[29];
        fault = uc->uc_mcontext.fault_address;
    }
    OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG,
                 "=== CRASH sig=%{public}d code=%{public}d fault=%{public}p pc=%{public}p lr=%{public}p sp=%{public}p fp=%{public}p",
                 sig, si ? si->si_code : 0, (void *)fault, (void *)pc, (void *)lr,
                 (void *)sp, (void *)fp);
    AcUnwindState st = {0};
    _Unwind_Backtrace(ac_unwind_cb, &st);
    OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG, "=== CRASH end (%{public}d frames)", st.count);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sigaction(sig, &sa, NULL);
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, sig);
    sigprocmask(SIG_UNBLOCK, &set, NULL);
    raise(sig);
}

void AC_InstallCrashHandler(void)
{
    static char altstack[64 * 1024];
    stack_t ss;
    ss.ss_sp = altstack;
    ss.ss_size = sizeof(altstack);
    ss.ss_flags = 0;
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = ac_crash_handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
}
