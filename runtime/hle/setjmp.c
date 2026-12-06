// The game's setjmp / longjmp (nn's libc, imported by main as setjmp, _setjmp, longjmp, _longjmp). Sword 1.3.2's
// script engine catches errors with them at boot (a protected call: setjmp, run, longjmp back on error), and the
// recompiled code can't take a longjmp on its own: the guest one ends in a jump to the instruction after the setjmp
// call - the middle of a guest function, where there is no host function to dispatch to ("no function at
// 7001664c94", docs/HISTORICO.md item 63).
//
// Here setjmp keeps two things, by jmp_buf and thread:
//  - the guest's callee-saved state (x19-x30, sp, v8-v15), what the guest longjmp would have restored;
//  - the host context of the recompiled function that called setjmp, as it is right after that call returns: the
//    current context unwound until the frame of that function. That frame is still live when longjmp comes (C's rule
//    for setjmp), so restoring the context resumes it after the call, like on the console.
// longjmp puts the guest state back, x0 = the value (1 for 0), and restores the host context.
#include <stdint.h>
#include <string.h>

#include "../gamelib.h"
#include "../hle.h"

// The host function of the guest function holding guest address a (0: none).
static uint64_t host_fn_at(uint64_t a) {
    const GameLibTables *t = gamelib_tables();
    for (uint32_t m = 0; t && m < t->nmods; m++) {
        const GameLibModule *md = &t->mods[m];
        uint64_t n = *md->count;
        if (!n || a < md->addrs[0] || a > md->addrs[n - 1] + 0x100000) continue;
        uint64_t lo = 0, hi = n;  // last start <= a
        while (lo < hi) {
            uint64_t mid = (lo + hi) / 2;
            if (md->addrs[mid] <= a) lo = mid + 1;
            else hi = mid;
        }
        if (lo) return (uint64_t)(uintptr_t)md->fns[lo - 1];
    }
    return 0;
}

#ifdef _WIN32
#include <windows.h>

typedef struct {
    uint64_t buf;  // the guest jmp_buf (0: free slot)
    DWORD tid;
    uint64_t x[12], sp;  // x19..x30
    __uint128_t v[8];    // v8..v15
    CONTEXT host;
} Jmp;
#define NJMP 512
static Jmp g_jmp[NJMP];
static unsigned g_next;
static SRWLOCK g_lock = SRWLOCK_INIT;

static Jmp *slot(uint64_t buf, DWORD tid, bool create) {
    for (int i = 0; i < NJMP; i++)
        if (g_jmp[i].buf == buf && g_jmp[i].tid == tid) return &g_jmp[i];
    if (!create) return NULL;
    Jmp *j = &g_jmp[g_next++ % NJMP];  // (the oldest: a protected call that returned long ago)
    j->buf = buf, j->tid = tid;
    return j;
}

static void do_setjmp(Cpu *c) {
    uint64_t caller = host_fn_at(c->x[30]);
    CONTEXT ctx;
    RtlCaptureContext(&ctx);
    bool found = false;
    for (int depth = 0; caller && depth < 32; depth++) {
        DWORD64 base;
        PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(ctx.Rip, &base, NULL);
        if (!rf) { ctx.Rip = *(DWORD64 *)ctx.Rsp; ctx.Rsp += 8; continue; }  // (a leaf: return address on top)
        if (base + rf->BeginAddress == caller) { found = true; break; }
        PVOID handler;
        DWORD64 frame;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, ctx.Rip, rf, &ctx, &handler, &frame, NULL);
    }
    if (!found) {
        static int logged;
        if (logged++ < 4) LOG("[setjmp] no host frame for the caller at %llx: a longjmp to it would fail\n",
                              (unsigned long long)c->x[30]);
        c->x[0] = 0;
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    Jmp *j = slot(c->x[0], GetCurrentThreadId(), true);
    memcpy(j->x, &c->x[19], sizeof j->x);
    j->sp = c->sp;
    memcpy(j->v, &c->v[8], sizeof j->v);
    j->host = ctx;
    ReleaseSRWLockExclusive(&g_lock);
    c->x[0] = 0;
}

static void do_longjmp(Cpu *c) {
    AcquireSRWLockShared(&g_lock);
    Jmp *j = slot(c->x[0], GetCurrentThreadId(), false);
    ReleaseSRWLockShared(&g_lock);
    if (!j) FATAL("longjmp to %llx: no setjmp for it on this thread\n", (unsigned long long)c->x[0]);
    static int logged;
    if (logged++ < 4) LOG("[setjmp] longjmp to %llx (value %llu), back to %llx\n", (unsigned long long)c->x[0],
                          (unsigned long long)c->x[1], (unsigned long long)j->x[11]);
    memcpy(&c->x[19], j->x, sizeof j->x);
    c->sp = j->sp;
    memcpy(&c->v[8], j->v, sizeof j->v);
    c->x[0] = c->x[1] ? c->x[1] : 1;
    CONTEXT host = j->host;  // (a copy: the slot may be reused by the setjmp the resumed code makes next)
    RtlRestoreContext(&host, NULL);
}

HLE_FUNC("setjmp", hle_setjmp) { do_setjmp(c); }
HLE_FUNC("_setjmp", hle__setjmp) { do_setjmp(c); }
HLE_FUNC("longjmp", hle_longjmp) { do_longjmp(c); }
HLE_FUNC("_longjmp", hle__longjmp) { do_longjmp(c); }
#else
// POSIX (aarch64): the host has no RtlRestoreContext, so the same context is saved and restored here:
//  - setjmp walks the host stack with _Unwind_Backtrace until the frame of the recompiled function that called it
//    (its return address lies in that function), and records that frame's SP, the resume address, and the
//    callee-saved registers the unwinder reconstructs for it (_Unwind_GetGR: x19-x28, fp, lr, d8-d15);
//  - longjmp puts the guest state back and jumps there (host_resume: restores those registers, sp, x0 = value, br).
// That is the same resume RtlRestoreContext does on Windows, with the unwinder and a trampoline doing its part.
#include <pthread.h>
#include <unwind.h>

typedef struct {
    // the host resume context first: host_resume (asm) reads it at fixed offsets
    uint64_t hreg[13];   // host x19..x28, fp, lr        (offset 0)
    uint64_t hfp[8];     // host d8..d15 (raw 64-bit)   (offset 104)
    uintptr_t hsp, hpc;  // the resume point in the recompiled caller (168, 176)
    uint64_t value;      // x0 at the resume           (offset 184)
    // the guest state
    uint64_t buf;  // the guest jmp_buf (0: free slot)
    pthread_t tid;
    uint64_t x[12], sp;  // guest x19..x30
    __uint128_t v[8];    // guest v8..v15
} Jmp;
#define NJMP 512
static Jmp g_jmp[NJMP];
static unsigned g_next;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static Jmp *slot(uint64_t buf, pthread_t tid, bool create) {
    for (int i = 0; i < NJMP; i++)
        if (g_jmp[i].buf == buf && g_jmp[i].tid == tid) return &g_jmp[i];
    if (!create) return NULL;
    Jmp *j = &g_jmp[g_next++ % NJMP];  // (the oldest: a protected call that returned long ago)
    j->buf = buf, j->tid = tid;
    return j;
}

typedef struct { uint64_t target; int depth, found; Jmp *j; } Unwind;

static _Unwind_Reason_Code unwind_cb(struct _Unwind_Context *ctx, void *arg) {
    Unwind *u = arg;
    uintptr_t ip = _Unwind_GetIP(ctx);
    if (!ip || u->depth++ == 0) return _URC_NO_REASON;  // (frame 0 is the helper that called _Unwind_Backtrace)
    if (ip > u->target && ip < u->target + 0x100000) {  // the return address lies in the caller: its frame
        u->j->hsp = _Unwind_GetCFA(ctx);
        u->j->hpc = ip;
        for (int r = 0; r < 10; r++) u->j->hreg[r] = _Unwind_GetGR(ctx, 19 + r);
        u->j->hreg[10] = _Unwind_GetGR(ctx, 29);
        u->j->hreg[11] = _Unwind_GetGR(ctx, 30);
        for (int r = 0; r < 8; r++) u->j->hfp[r] = _Unwind_GetGR(ctx, 72 + r);  // (v8..v15)
        u->found = 1;
        return _URC_END_OF_STACK;
    }
    return _URC_NO_REASON;
}

#if defined(__aarch64__)
// Resume in the recompiled caller: host callee-saved registers, sp and pc from the Jmp; x0 = value.
__attribute__((naked, noreturn)) static void host_resume(Jmp *j) {
    asm volatile(
        "mov x9, x0\n\t"          // j
        "ldp x19, x20, [x9, #0]\n\t"
        "ldp x21, x22, [x9, #16]\n\t"
        "ldp x23, x24, [x9, #32]\n\t"
        "ldp x25, x26, [x9, #48]\n\t"
        "ldp x27, x28, [x9, #64]\n\t"
        "ldp x29, x30, [x9, #80]\n\t"   // fp, lr
        "ldp d8, d9, [x9, #104]\n\t"    // hfp: 13 regs = 104 bytes after hreg[0]
        "ldp d10, d11, [x9, #120]\n\t"
        "ldp d12, d13, [x9, #136]\n\t"
        "ldp d14, d15, [x9, #152]\n\t"
        "ldr x10, [x9, #168]\n\t"       // hsp
        "ldr x11, [x9, #176]\n\t"       // hpc
        "ldr x12, [x9, #184]\n\t"       // value
        "mov sp, x10\n\t"
        "mov x0, x12\n\t"
        "br x11\n\t");
}
#else
static void host_resume(Jmp *j) { (void)j; FATAL("setjmp/longjmp resume is only implemented for aarch64\n"); }
#endif

static void do_setjmp(Cpu *c) {
    uint64_t caller = host_fn_at(c->x[30]);
    pthread_mutex_lock(&g_lock);
    Jmp *j = slot(c->x[0], pthread_self(), true);
    memcpy(j->x, &c->x[19], sizeof j->x);
    j->sp = c->sp;
    memcpy(j->v, &c->v[8], sizeof j->v);
    j->value = 0;
    j->hpc = 0;
    if (caller) {
        Unwind u = {caller, 0, 0, j};
        _Unwind_Backtrace(unwind_cb, &u);
        if (!u.found) j->hpc = 0;
    }
    pthread_mutex_unlock(&g_lock);
    if (!j->hpc) {
        static int logged;
        if (logged++ < 4) LOG("[setjmp] no host frame for the caller at %llx: a longjmp to it would fail\n",
                              (unsigned long long)c->x[30]);
    }
    c->x[0] = 0;
}

static void do_longjmp(Cpu *c) {
    pthread_mutex_lock(&g_lock);
    Jmp *j = slot(c->x[0], pthread_self(), false);
    pthread_mutex_unlock(&g_lock);
    if (!j) FATAL("longjmp to %llx: no setjmp for it on this thread\n", (unsigned long long)c->x[0]);
    if (!j->hpc) FATAL("longjmp to %llx: its setjmp found no host frame to resume\n", (unsigned long long)c->x[0]);
    static int logged;
    if (logged++ < 4) LOG("[setjmp] longjmp to %llx (value %llu), back to %llx\n", (unsigned long long)c->x[0],
                          (unsigned long long)c->x[1], (unsigned long long)j->x[11]);
    memcpy(&c->x[19], j->x, sizeof j->x);
    c->sp = j->sp;
    memcpy(&c->v[8], j->v, sizeof j->v);
    c->x[0] = c->x[1] ? c->x[1] : 1;
    j->value = c->x[0];
    j->buf = 0;  // (the resumed code may make the next setjmp on the same buffer)
    host_resume(j);  // never returns
}

HLE_FUNC("setjmp", hle_setjmp) { do_setjmp(c); }
HLE_FUNC("_setjmp", hle__setjmp) { do_setjmp(c); }
HLE_FUNC("longjmp", hle_longjmp) { do_longjmp(c); }
HLE_FUNC("_longjmp", hle__longjmp) { do_longjmp(c); }
#endif
