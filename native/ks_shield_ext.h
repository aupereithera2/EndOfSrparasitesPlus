#ifndef LT_KS_SHIELD_EXT_H
#define LT_KS_SHIELD_EXT_H

#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
#include "minhook/src/hde/hde64.h"



static int lt_tguard_readable(const void *addr, size_t len);
static int lt_tguard_writable(const void *addr, size_t len);
static void lt_register_protected_range(uintptr_t base, size_t size, DWORD desired_prot);
static int lt_is_extra_protected_range(const void *addr, size_t size);
static int lt_is_protected_tid(DWORD tid);
static void lt_register_own_veh_handle(PVOID h);

#ifndef STATUS_ACCESS_DENIED
#define STATUS_ACCESS_DENIED ((NTSTATUS)0xC0000022L)
#endif
#ifndef STATUS_INVALID_IMAGE_HASH
#define STATUS_INVALID_IMAGE_HASH ((NTSTATUS)0xC0000428L)
#endif
#ifndef KS_PROCESS_INSTRUMENTATION_CALLBACK
#define KS_PROCESS_INSTRUMENTATION_CALLBACK 40u
#endif
#ifndef FILE_OPEN_BY_FILE_ID
#define FILE_OPEN_BY_FILE_ID 0x00002000u
#endif
#ifndef FILE_DELETE_ON_CLOSE
#define FILE_DELETE_ON_CLOSE 0x00001000u
#endif
#ifndef FILE_SUPERSEDE
#define FILE_SUPERSEDE 0x00000000u
#endif
#ifndef FILE_OPEN
#define FILE_OPEN 0x00000001u
#endif
#ifndef FILE_CREATE
#define FILE_CREATE 0x00000002u
#endif
#ifndef FILE_OPEN_IF
#define FILE_OPEN_IF 0x00000003u
#endif
#ifndef FILE_OVERWRITE
#define FILE_OVERWRITE 0x00000004u
#endif
#ifndef FILE_OVERWRITE_IF
#define FILE_OVERWRITE_IF 0x00000005u
#endif

typedef struct _KS_LIST_ENTRY {
    struct _KS_LIST_ENTRY *Flink;
    struct _KS_LIST_ENTRY *Blink;
} KS_LIST_ENTRY;

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    PWSTR  Buffer;
} KS_UNICODE_STRING;

typedef struct {
    PVOID   Reserved1;
    PVOID   PebBaseAddress;
    PVOID   Reserved2[2];
    ULONG_PTR UniqueProcessId;
    PVOID   Reserved3;
} KS_PROCESS_BASIC_INFORMATION;

typedef struct {
    LONG      ExitStatus;
    PVOID     TebBaseAddress;
    struct {
        PVOID UniqueProcess;
        PVOID UniqueThread;
    } ClientId;
    ULONG_PTR AffinityMask;
    LONG      Priority;
    LONG      BasePriority;
} KS_THREAD_BASIC_INFORMATION;

typedef struct {
    ULONG Version;
    ULONG Reserved;
    PVOID Callback;
} KS_PROCESS_INSTRUMENTATION_CALLBACK_INFORMATION;

#define KS_RO_MAGIC              0x4B53524F50414745ULL
#define KS_MAX_HOOKED_STUBS      256u
#define KS_MAX_FROZEN_DLLS       512u
#define KS_MAX_NATIVE_DIRS       32u
#define KS_MAX_EXE_FF_SITES      8192u
#define KS_MAX_STUB_RANGES       4u
#define KS_NTDLL_BITMAP_BYTES    16384u
#define KS_NTDLL_BITMAP_BITS     (KS_NTDLL_BITMAP_BYTES * 8u)
#define KS_FROZEN_FLAG_SELF      0x0001u
#define KS_FROZEN_FLAG_AGENT     0x0002u
#define KS_FROZEN_FLAG_JVM       0x0004u
#define KS_FROZEN_FLAG_JDK       0x0008u
#define KS_FROZEN_FLAG_MC_NATIVE 0x0010u
#define KS_FROZEN_FLAG_SYSTEM    0x0020u
#define KS_FROZEN_FLAG_MC_RUNTIME 0x0040u

typedef struct {
    uintptr_t stub_start;
    uintptr_t stub_end;
    uintptr_t ret_rip;
} KsHookedStub;

typedef struct {
    uint64_t path_h1;
    uint64_t path_h2;
    uint64_t file_size;
    uint64_t data_h1;
    uint64_t data_h2;
    uint32_t flags;
    uint32_t reserved;
} KsFrozenDll;

typedef struct {
    uintptr_t site_va;
    uint8_t   orig0;
    uint8_t   orig1;
    uint16_t  reserved;
} KsFastFailSite;


typedef union __attribute__((aligned(4096))) {
    struct {
        uint64_t      magic;
        volatile LONG guard_active;
        uint32_t      hooked_stub_count;
        uintptr_t     ntdll_base;
        uintptr_t     ntdll_end;
        uintptr_t     win32u_base;
        uintptr_t     win32u_end;
        uintptr_t     self_base;
        uintptr_t     self_end;
        uintptr_t     kernelbase_base;
        uintptr_t     kernelbase_end;
        uintptr_t     kernel32_base;
        uintptr_t     kernel32_end;
        uintptr_t     jvm_base;
        uintptr_t     jvm_end;
        DWORD         tls_own;
        DWORD         tls_ic_busy;
        uintptr_t     stub_ranges[KS_MAX_STUB_RANGES][2];
        int32_t       ssn_set_info_proc;
        volatile LONG post_restart_lockdown;
        DWORD         self_pid;
        uint32_t      reserved0;
        uint8_t       reserved_pad[0x100u - 0xC8u];
        uint8_t       hooked_stub_bitmap[KS_NTDLL_BITMAP_BYTES];
    } cfg;
    uint8_t pad[20480];
} KsRoPage;

_Static_assert(offsetof(KsRoPage, cfg.guard_active) == 0x08u, "KsRoPage guard_active");
_Static_assert(offsetof(KsRoPage, cfg.ntdll_base) == 0x10u, "KsRoPage ntdll_base");
_Static_assert(offsetof(KsRoPage, cfg.ntdll_end) == 0x18u, "KsRoPage ntdll_end");
_Static_assert(offsetof(KsRoPage, cfg.win32u_base) == 0x20u, "KsRoPage win32u_base");
_Static_assert(offsetof(KsRoPage, cfg.win32u_end) == 0x28u, "KsRoPage win32u_end");
_Static_assert(offsetof(KsRoPage, cfg.self_base) == 0x30u, "KsRoPage self_base");
_Static_assert(offsetof(KsRoPage, cfg.self_end) == 0x38u, "KsRoPage self_end");
_Static_assert(offsetof(KsRoPage, cfg.kernelbase_base) == 0x40u, "KsRoPage kernelbase_base");
_Static_assert(offsetof(KsRoPage, cfg.kernelbase_end) == 0x48u, "KsRoPage kernelbase_end");
_Static_assert(offsetof(KsRoPage, cfg.kernel32_base) == 0x50u, "KsRoPage kernel32_base");
_Static_assert(offsetof(KsRoPage, cfg.kernel32_end) == 0x58u, "KsRoPage kernel32_end");
_Static_assert(offsetof(KsRoPage, cfg.jvm_base) == 0x60u, "KsRoPage jvm_base");
_Static_assert(offsetof(KsRoPage, cfg.jvm_end) == 0x68u, "KsRoPage jvm_end");
_Static_assert(offsetof(KsRoPage, cfg.tls_own) == 0x70u, "KsRoPage tls_own");
_Static_assert(offsetof(KsRoPage, cfg.tls_ic_busy) == 0x74u, "KsRoPage tls_ic_busy");
_Static_assert(offsetof(KsRoPage, cfg.stub_ranges) == 0x78u, "KsRoPage stub_ranges");
_Static_assert(offsetof(KsRoPage, cfg.hooked_stub_bitmap) == 0x100u, "KsRoPage bitmap");
_Static_assert(sizeof(((KsRoPage *)0)->cfg) <= sizeof(((KsRoPage *)0)->pad), "KsRoPage pad");
_Static_assert((sizeof(KsRoPage) % 4096u) == 0, "KsRoPage page multiple");

static KsRoPage g_ks_ro = { .cfg = {
    .magic = KS_RO_MAGIC,
    .guard_active = 0,
    .tls_own = TLS_OUT_OF_INDEXES,
    .tls_ic_busy = TLS_OUT_OF_INDEXES,
    .ssn_set_info_proc = -1
} };


typedef union __attribute__((aligned(4096))) {
    struct {
        KsHookedStub   hooked_stubs[KS_MAX_HOOKED_STUBS];
        KsFrozenDll    frozen_dlls[KS_MAX_FROZEN_DLLS];
        uint32_t       frozen_dll_count;
        uint32_t       native_dir_count;
        uint32_t       exe_ff_patch_count;
        uint32_t       snapshot_sealed;
        KsFastFailSite exe_ff_sites[KS_MAX_EXE_FF_SITES];
        WCHAR          native_dirs_w[KS_MAX_NATIVE_DIRS][MAX_PATH];
        WCHAR          native_dirs_l[KS_MAX_NATIVE_DIRS][MAX_PATH];
        WCHAR          win_dir_l[MAX_PATH];
        WCHAR          sys32_dir_l[MAX_PATH];
        WCHAR          syswow_dir_l[MAX_PATH];
        WCHAR          java_home_l[MAX_PATH];
        WCHAR          java_bin_w[MAX_PATH];
        WCHAR          self_path_l[MAX_PATH];
        WCHAR          agent_path_l[MAX_PATH];
        WCHAR          jvm_path_l[MAX_PATH];
        WCHAR          exe_path_l[MAX_PATH];
        PVOID          veh_handle;
    } s;
    uint8_t pad[262144];
} KsColdPage;

_Static_assert(sizeof(((KsColdPage *)0)->s) <= sizeof(((KsColdPage *)0)->pad), "KsColdPage pad");
_Static_assert((sizeof(KsColdPage) % 4096u) == 0, "KsColdPage page multiple");
static KsColdPage g_ks_cfg;

static SRWLOCK g_ks_ro_lock = SRWLOCK_INIT;
static volatile LONG g_ks_need_pe_refresh = 0;


#define KS_MAX_LDR_TIDS 16
static volatile DWORD g_ks_ldr_tids[KS_MAX_LDR_TIDS];


#define KS_MAX_PENDING_ADMIT_MODS 32u
static void *volatile g_ks_pending_admit_mods[KS_MAX_PENDING_ADMIT_MODS];


#define KS_MAX_TRUSTED_PES 512
typedef struct {
    uintptr_t base;
    uintptr_t end;
} KsPeRange;

typedef union __attribute__((aligned(4096))) {
    struct {
        KsPeRange     ranges[KS_MAX_TRUSTED_PES];
        volatile LONG count;
    } s;
    uint8_t pad[12288];
} KsTrustedPePage;
_Static_assert(sizeof(((KsTrustedPePage *)0)->s) <= sizeof(((KsTrustedPePage *)0)->pad), "KsTrustedPePage pad");

static KsTrustedPePage g_ks_pe_page;
static SRWLOCK g_ks_pe_cache_lock = SRWLOCK_INIT;


#define KS_ASYNC_LOG_RING_SIZE 64
#define KS_SYSCALL_EV_RING_SIZE 64

typedef struct {
    volatile LONG ready;
    DWORD         tid;
    uint32_t      kind;
    uintptr_t     p1;
    uintptr_t     p2;
    uint32_t      u1;
    char          msg[192];
} KsAsyncLogEntry;

typedef struct {
    volatile LONG ready;
    DWORD         tid;
    uintptr_t     ret_rip;
    uintptr_t     caller_ret;
    uintptr_t     status;
    uint32_t      reason;
} KsSyscallEvent;

static KsAsyncLogEntry g_ks_async_log_ring[KS_ASYNC_LOG_RING_SIZE];
static volatile LONG g_ks_async_log_write = 0;
static volatile LONG g_ks_async_log_read = 0;

static KsSyscallEvent g_ks_syscall_ring[KS_SYSCALL_EV_RING_SIZE];
static volatile LONG g_ks_syscall_ev_write = 0;
static volatile LONG64 g_ks_ic_blocked_count = 0;
static volatile LONG64 g_ks_fastfail_blocked_count = 0;
static volatile LONG64 g_ks_file_blocked_count = 0;
static volatile LONG64 g_ks_proc_blocked_count = 0;


#define KS_EMERG_INPROC_SLOTS 32u
#define KS_EMERG_DBG_SLOTS    32u
#define KS_EMERG_STACK_SLOTS  (KS_EMERG_INPROC_SLOTS + KS_EMERG_DBG_SLOTS)
#define KS_EMERG_STACK_SIZE   8192u
static uint8_t g_ks_emerg_stacks[KS_EMERG_STACK_SLOTS][KS_EMERG_STACK_SIZE] __attribute__((aligned(16)));
static volatile LONG g_ks_emerg_stack_idx = 0;

static uintptr_t ks_alloc_emerg_rsp(void) {
    LONG idx = InterlockedIncrement(&g_ks_emerg_stack_idx) - 1;
    if ((uint32_t)idx < KS_EMERG_INPROC_SLOTS) {
        uintptr_t top = (uintptr_t)(&g_ks_emerg_stacks[(uint32_t)idx][KS_EMERG_STACK_SIZE]);
        return (top & ~(uintptr_t)0xFULL) - 0x28ULL;
    }
    void *dyn = lt_vm_alloc(NULL, KS_EMERG_STACK_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (dyn) {
        uintptr_t top = (uintptr_t)dyn + KS_EMERG_STACK_SIZE;
        return (top & ~(uintptr_t)0xFULL) - 0x28ULL;
    }
    uint32_t slot = (uint32_t)idx % KS_EMERG_INPROC_SLOTS;
    uintptr_t top = (uintptr_t)(&g_ks_emerg_stacks[slot][KS_EMERG_STACK_SIZE]);
    return (top & ~(uintptr_t)0xFULL) - 0x28ULL;
}

static void lt_get_emerg_stack_info(uint64_t *out_base, uint32_t *out_slots, uint32_t *out_slot_size) {
    if (out_base) *out_base = (uint64_t)(uintptr_t)&g_ks_emerg_stacks[KS_EMERG_INPROC_SLOTS][0];
    if (out_slots) *out_slots = (uint32_t)KS_EMERG_DBG_SLOTS;
    if (out_slot_size) *out_slot_size = (uint32_t)KS_EMERG_STACK_SIZE;
}

static void __attribute__((noinline)) lt_fastfail_park_stub_ex(void) {
    for (;;) {
        SleepEx(INFINITE, FALSE);
    }
}


static void ks_ro_begin_write(void) {
    AcquireSRWLockExclusive(&g_ks_ro_lock);
    lt_ks_ro_write_enter();
    DWORD oldp = 0;
    lt_vm_protect(&g_ks_ro, sizeof(g_ks_ro), PAGE_READWRITE, &oldp);
    lt_vm_protect(&g_ks_cfg, sizeof(g_ks_cfg), PAGE_READWRITE, &oldp);
}

static void ks_ro_end_write(void) {
    MemoryBarrier();
    DWORD tmp = 0;
    lt_vm_protect(&g_ks_cfg, sizeof(g_ks_cfg), PAGE_READONLY, &tmp);
    lt_vm_protect(&g_ks_ro, sizeof(g_ks_ro), PAGE_READONLY, &tmp);
    lt_ks_ro_write_leave();
    ReleaseSRWLockExclusive(&g_ks_ro_lock);
}

static void ks_seal_ro_pages_register(void) {
    lt_register_protected_range((uintptr_t)&g_ks_ro, sizeof(g_ks_ro), PAGE_READONLY);
    lt_register_protected_range((uintptr_t)&g_ks_cfg, sizeof(g_ks_cfg), PAGE_READONLY);
    lt_register_protected_range((uintptr_t)&g_ks_pe_page, sizeof(g_ks_pe_page), PAGE_READONLY);
}


static void ks_enqueue_async_log(uint32_t kind, uintptr_t p1, uintptr_t p2, uint32_t u1, const char *txt) {
    LONG idx = InterlockedIncrement(&g_ks_async_log_write) - 1;
    KsAsyncLogEntry *e = &g_ks_async_log_ring[(uint32_t)idx % (uint32_t)KS_ASYNC_LOG_RING_SIZE];
    e->ready = 0;
    e->tid = GetCurrentThreadId();
    e->kind = kind;
    e->p1 = p1;
    e->p2 = p2;
    e->u1 = u1;
    if (txt) {
        size_t i = 0;
        while (i + 1 < sizeof(e->msg) && txt[i]) {
            e->msg[i] = txt[i];
            i++;
        }
        e->msg[i] = '\0';
    } else {
        e->msg[0] = '\0';
    }
    MemoryBarrier();
    InterlockedExchange(&e->ready, 1);
}

static void ks_enqueue_syscall_event(uintptr_t ret_rip, uintptr_t caller_ret, uintptr_t status, uint32_t reason) {
    LONG idx = InterlockedIncrement(&g_ks_syscall_ev_write) - 1;
    KsSyscallEvent *e = &g_ks_syscall_ring[(uint32_t)idx % (uint32_t)KS_SYSCALL_EV_RING_SIZE];
    e->ready = 0;
    e->tid = GetCurrentThreadId();
    e->ret_rip = ret_rip;
    e->caller_ret = caller_ret;
    e->status = status;
    e->reason = reason;
    MemoryBarrier();
    InterlockedExchange(&e->ready, 1);
}

static void ks_drain_async_logs(void) {
    LONG w = InterlockedCompareExchange(&g_ks_async_log_write, 0, 0);
    while (g_ks_async_log_read < w) {
        uint32_t slot = (uint32_t)g_ks_async_log_read % (uint32_t)KS_ASYNC_LOG_RING_SIZE;
        KsAsyncLogEntry *e = &g_ks_async_log_ring[slot];
        if (InterlockedCompareExchange(&e->ready, 0, 1) == 1) {
            if (e->msg[0]) {
                OutputDebugStringA(e->msg);
            }
        }
        g_ks_async_log_read++;
    }
}


static void ks_ensure_tls_slots(void) {
    DWORD own = g_ks_ro.cfg.tls_own;
    DWORD busy = g_ks_ro.cfg.tls_ic_busy;
    if (own == TLS_OUT_OF_INDEXES) own = TlsAlloc();
    if (busy == TLS_OUT_OF_INDEXES) busy = TlsAlloc();
    if (own != g_ks_ro.cfg.tls_own || busy != g_ks_ro.cfg.tls_ic_busy) {
        ks_ro_begin_write();
        if (g_ks_ro.cfg.tls_own == TLS_OUT_OF_INDEXES) g_ks_ro.cfg.tls_own = own;
        if (g_ks_ro.cfg.tls_ic_busy == TLS_OUT_OF_INDEXES) g_ks_ro.cfg.tls_ic_busy = busy;
        ks_ro_end_write();
    }
}

static void lt_enter_own(void) {
    DWORD s = g_ks_ro.cfg.tls_own;
    if (s == TLS_OUT_OF_INDEXES) return;
    uintptr_t depth = (uintptr_t)TlsGetValue(s);
    TlsSetValue(s, (LPVOID)(depth + 1u));
}

static void lt_leave_own(void) {
    DWORD s = g_ks_ro.cfg.tls_own;
    if (s == TLS_OUT_OF_INDEXES) return;
    uintptr_t depth = (uintptr_t)TlsGetValue(s);
    if (depth > 0) TlsSetValue(s, (LPVOID)(depth - 1u));
}

static int lt_is_own_tls(void) {
    DWORD s = g_ks_ro.cfg.tls_own;
    if (s == TLS_OUT_OF_INDEXES || s >= 1088u) return 0;
    return TlsGetValue(s) != NULL;
}

static int ks_ldr_tid_enter(DWORD tid) {
    for (int i = 0; i < KS_MAX_LDR_TIDS; ++i) {
        if (InterlockedCompareExchange((volatile LONG *)&g_ks_ldr_tids[i], (LONG)tid, 0) == 0) return i;
    }
    return -1;
}

static void ks_ldr_tid_leave(int slot) {
    if (slot >= 0 && slot < KS_MAX_LDR_TIDS) {
        InterlockedExchange((volatile LONG *)&g_ks_ldr_tids[slot], 0);
    }
}

static int ks_is_tid_in_ldr(DWORD tid) {
    if (!tid) return 0;
    for (int i = 0; i < KS_MAX_LDR_TIDS; ++i) {
        if ((DWORD)InterlockedCompareExchange((volatile LONG *)&g_ks_ldr_tids[i], 0, 0) == tid) return 1;
    }
    return 0;
}

static void lt_ks_register_stub_range(uintptr_t base, size_t size) {
    if (base < 0x10000ULL || size == 0) return;
    uintptr_t end = base + size;
    if (end <= base) return;
    lt_register_protected_range(base, size, PAGE_EXECUTE_READ);
    ks_ro_begin_write();
    for (uint32_t i = 0; i < KS_MAX_STUB_RANGES; ++i) {
        if (g_ks_ro.cfg.stub_ranges[i][0] == base && g_ks_ro.cfg.stub_ranges[i][1] == end) {
            ks_ro_end_write();
            return;
        }
        if (g_ks_ro.cfg.stub_ranges[i][0] == 0) {
            g_ks_ro.cfg.stub_ranges[i][0] = base;
            g_ks_ro.cfg.stub_ranges[i][1] = end;
            ks_ro_end_write();
            return;
        }
    }
    ks_ro_end_write();
}


static void ks_normalize_lower(const WCHAR *src, WCHAR *dst, size_t cap) {
    if (!dst || cap == 0) return;
    dst[0] = L'\0';
    if (!src) return;
    const WCHAR *p = src;
    if (p[0] == L'\\' && p[1] == L'?' && p[2] == L'?' && p[3] == L'\\') p += 4;
    else if (p[0] == L'\\' && p[1] == L'\\' && p[2] == L'?' && p[3] == L'\\') p += 4;
    if (p[0] == L'U' || p[0] == L'u') {
        if (_wcsnicmp(p, L"UNC\\", 4) == 0) p += 2;
    }
    size_t i = 0;
    while (*p && i + 1 < cap) {
        WCHAR c = *p++;
        if (c == L'/') c = L'\\';
        if (c == L'\\' && i >= 2u && dst[i - 1u] == L'\\') continue;
        if (c >= L'A' && c <= L'Z') c = (WCHAR)(c + 32);
        dst[i++] = c;
    }
    dst[i] = L'\0';
}

static void ks_hash_bytes_dual(const void *data, size_t len, uint64_t *h1_out, uint64_t *h2_out) {
    uint64_t h1 = 14695981039346656037ULL;
    uint64_t h2 = 0x9E3779B97F4A7C15ULL;
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; ++i) {
        h1 ^= (uint64_t)p[i];
        h1 *= 1099511628211ULL;
        h2 = ((h2 << 13) | (h2 >> 51)) ^ ((uint64_t)p[i] * 0xBF58476D1CE4E5B9ULL);
        h2 *= 0x94D049BB133111EBULL;
    }
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) >= 0) {
        uint8_t digest[32];
        if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) >= 0) {
            if (BCryptHashData(hHash, (PUCHAR)data, (ULONG)len, 0) >= 0 &&
                BCryptFinishHash(hHash, digest, sizeof(digest), 0) >= 0) {
                uint64_t s1 = 0, s2 = 0, s3 = 0, s4 = 0;
                memcpy(&s1, digest + 0, 8);
                memcpy(&s2, digest + 8, 8);
                memcpy(&s3, digest + 16, 8);
                memcpy(&s4, digest + 24, 8);
                h1 ^= s1 ^ s3;
                h2 ^= s2 ^ s4;
            }
            BCryptDestroyHash(hHash);
        }
        BCryptCloseAlgorithmProvider(hAlg, 0);
    }
    if (h1_out) *h1_out = h1;
    if (h2_out) *h2_out = h2;
}

static void ks_hash_wstr_dual(const WCHAR *s, uint64_t *h1_out, uint64_t *h2_out) {
    size_t n = s ? wcslen(s) : 0;
    uint64_t h1 = 14695981039346656037ULL;
    uint64_t h2 = 0x517CC1B727220A95ULL;
    for (size_t i = 0; i < n; ++i) {
        uint16_t v = (uint16_t)s[i];
        h1 ^= (uint64_t)(v & 0xFFu); h1 *= 1099511628211ULL;
        h1 ^= (uint64_t)(v >> 8);    h1 *= 1099511628211ULL;
        h2 = ((h2 << 7) | (h2 >> 57)) ^ ((uint64_t)v * 0x9E3779B97F4A7C15ULL);
    }
    if (h1_out) *h1_out = h1;
    if (h2_out) *h2_out = h2;
}

static int ks_hash_file_by_path_ex(const WCHAR *path_w, HANDLE existing_handle, uint64_t known_size,
                                   int require_pe_dll,
                                   uint64_t *sz_out, uint64_t *h1_out, uint64_t *h2_out) {
    (void)known_size;
    HANDLE hf = existing_handle;
    int own = 0;
    if (!hf || hf == INVALID_HANDLE_VALUE) {
        if (!path_w || !path_w[0]) return 0;
        hf = CreateFileW(path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hf == INVALID_HANDLE_VALUE) return 0;
        own = 1;
    }
    LARGE_INTEGER li;
    if (!GetFileSizeEx(hf, &li) || li.QuadPart <= 0 || li.QuadPart > (LONGLONG)(64ULL * 1024ULL * 1024ULL)) {
        if (own) CloseHandle(hf);
        return 0;
    }
    SIZE_T fsz = (SIZE_T)li.QuadPart;
    uint8_t *buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, fsz);
    if (!buf) {
        if (own) CloseHandle(hf);
        return 0;
    }
    LARGE_INTEGER zero = { .QuadPart = 0 };
    if (own == 0) SetFilePointerEx(hf, zero, NULL, FILE_BEGIN);
    SIZE_T total = 0;
    while (total < fsz) {
        DWORD chunk = (DWORD)((fsz - total) > 0x400000u ? 0x400000u : (fsz - total));
        DWORD got = 0;
        if (!ReadFile(hf, buf + total, chunk, &got, NULL) || got == 0) break;
        total += got;
    }
    if (own) CloseHandle(hf);
    if (total != fsz) {
        HeapFree(GetProcessHeap(), 0, buf);
        return 0;
    }
    if (require_pe_dll) {
        if (fsz < sizeof(IMAGE_DOS_HEADER) + sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER)) {
            HeapFree(GetProcessHeap(), 0, buf);
            return 0;
        }
        IMAGE_DOS_HEADER dos;
        memcpy(&dos, buf, sizeof(dos));
        if (dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < (LONG)sizeof(IMAGE_DOS_HEADER) ||
            (SIZE_T)dos.e_lfanew + sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER) > fsz) {
            HeapFree(GetProcessHeap(), 0, buf);
            return 0;
        }
        DWORD nt_sig = 0;
        IMAGE_FILE_HEADER fh;
        memcpy(&nt_sig, buf + (SIZE_T)dos.e_lfanew, sizeof(DWORD));
        memcpy(&fh, buf + (SIZE_T)dos.e_lfanew + sizeof(DWORD), sizeof(IMAGE_FILE_HEADER));
        if (nt_sig != IMAGE_NT_SIGNATURE || (fh.Characteristics & IMAGE_FILE_DLL) == 0) {
            HeapFree(GetProcessHeap(), 0, buf);
            return 0;
        }
    }
    uint64_t h1 = 0, h2 = 0;
    ks_hash_bytes_dual(buf, fsz, &h1, &h2);
    HeapFree(GetProcessHeap(), 0, buf);
    if (sz_out) *sz_out = (uint64_t)fsz;
    if (h1_out) *h1_out = h1;
    if (h2_out) *h2_out = h2;
    return 1;
}

static int ks_hash_file_by_path(const WCHAR *path_w, HANDLE existing_handle, uint64_t known_size,
                                uint64_t *sz_out, uint64_t *h1_out, uint64_t *h2_out) {
    return ks_hash_file_by_path_ex(path_w, existing_handle, known_size, 0, sz_out, h1_out, h2_out);
}


static int ks_wstarts_l(const WCHAR *s, const WCHAR *pfx) {
    if (!s || !pfx || !pfx[0]) return 0;
    size_t pl = wcslen(pfx);
    return wcsncmp(s, pfx, pl) == 0;
}

static int ks_is_windows_system_path_l(const WCHAR *canon_l) {
    if (!canon_l || !canon_l[0]) return 0;
    if (g_ks_cfg.s.sys32_dir_l[0] && ks_wstarts_l(canon_l, g_ks_cfg.s.sys32_dir_l)) return 1;
    if (g_ks_cfg.s.syswow_dir_l[0] && ks_wstarts_l(canon_l, g_ks_cfg.s.syswow_dir_l)) return 1;
    if (ks_wstarts_l(canon_l, L"\\systemroot\\system32\\")
            || ks_wstarts_l(canon_l, L"\\systemroot\\syswow64\\")
            || ks_wstarts_l(canon_l, L"\\systemroot\\winsxs\\")) {
        return 1;
    }
    if (ks_wstarts_l(canon_l, L"\\device\\harddiskvolume")
            && (wcsstr(canon_l, L"\\windows\\system32\\") != NULL
                || wcsstr(canon_l, L"\\windows\\syswow64\\") != NULL
                || wcsstr(canon_l, L"\\windows\\winsxs\\") != NULL)) {
        return 1;
    }
    if (g_ks_cfg.s.win_dir_l[0]) {
        size_t wl = wcslen(g_ks_cfg.s.win_dir_l);
        if (wcsncmp(canon_l, g_ks_cfg.s.win_dir_l, wl) == 0) {
            const WCHAR *sub = canon_l + wl;
            if (wcsncmp(sub, L"winsxs\\", 7) == 0 ||
                wcsncmp(sub, L"system32\\", 9) == 0 ||
                wcsncmp(sub, L"syswow64\\", 9) == 0 ||
                wcsncmp(sub, L"microsoft.net\\", 14) == 0 ||
                wcsncmp(sub, L"assembly\\", 9) == 0) {
                return 1;
            }
        }
    }
    if (wcsstr(canon_l, L"\\windows\\system32\\driverstore\\filerepository\\") != NULL) return 1;
    return 0;
}

static int ks_is_allowed_mc_native_basename_ex_l(const WCHAR *base_l, int require_dll_ext, uint32_t *flags_out) {
    if (!base_l || !base_l[0]) return 0;
    if (wcschr(base_l, L'\\') != NULL || wcschr(base_l, L'/') != NULL || wcschr(base_l, L':') != NULL) return 0;
    if (wcsstr(base_l, L"jnidispatch") != NULL) return 0;
    if (wcscmp(base_l, L"instrument") == 0 || wcsstr(base_l, L"instrument.dll") != NULL) return 0;

    size_t len = wcslen(base_l);
    const WCHAR *dot = wcsrchr(base_l, L'.');
    size_t stem_len = len;
    if (require_dll_ext) {
        if (!dot || len <= 4u || wcscmp(base_l + len - 4u, L".dll") != 0) return 0;
        stem_len = len - 4u;
    } else if (dot) {
        if (len <= 4u || wcscmp(base_l + len - 4u, L".dll") != 0) return 0;
        stem_len = len - 4u;
    }
    if (stem_len == 0) return 0;

    static const WCHAR *const kAllowed[] = {
        L"lwjgl", L"glfw", L"openal", L"soft_oal", L"jemalloc", L"jinput",
        L"sapiwrapper", L"freetype", L"vcruntime", L"msvcp",
        L"ucrtbase", L"libogg", L"libvorbisfile", L"libvorbis", L"shaderc", L"stb",
        L"tinyfd", L"assimp", NULL
    };
    for (size_t i = 0; kAllowed[i]; ++i) {
        size_t plen = wcslen(kAllowed[i]);
        if (stem_len >= plen && wcsncmp(base_l, kAllowed[i], plen) == 0) {
            if (stem_len == plen) {
                if (flags_out) *flags_out = KS_FROZEN_FLAG_MC_NATIVE;
                return 1;
            }
            WCHAR next = base_l[plen];
            if (next == L'_' || next == L'-' || (next >= L'0' && next <= L'9')) {
                if (flags_out) *flags_out = KS_FROZEN_FLAG_MC_NATIVE;
                return 1;
            }
        }
    }
    return 0;
}

static int ks_is_allowed_mc_native_basename_l(const WCHAR *base_l, uint32_t *flags_out) {
    return ks_is_allowed_mc_native_basename_ex_l(base_l, 1, flags_out);
}

static int ks_has_path_traversal_or_ads_l(const WCHAR *low) {
    if (!low || !low[0]) return 1;
    if (wcsstr(low, L"\\..\\") != NULL || ks_wstarts_l(low, L"..\\") || wcscmp(low, L"..") == 0) return 1;
    size_t len = wcslen(low);
    if (len >= 3u && wcscmp(low + len - 3u, L"\\..") == 0) return 1;
    const WCHAR *start = low;
    if (start[0] >= L'a' && start[0] <= L'z' && start[1] == L':') start += 2;
    if (wcschr(start, L':') != NULL) return 1;
    return 0;
}

static int ks_is_valid_mc_native_disk_path_l(const WCHAR *canon_l) {
    if (!canon_l || !canon_l[0]) return 0;
    if (ks_has_path_traversal_or_ads_l(canon_l)) return 0;
    if (wcsstr(canon_l, L"jnidispatch") != NULL || wcsstr(canon_l, L"instrument.dll") != NULL) return 0;
    if (wcsstr(canon_l, L"\\mods\\") != NULL || wcsstr(canon_l, L"\\coremods\\") != NULL) return 0;
    int is_drive = (canon_l[0] >= L'a' && canon_l[0] <= L'z' && canon_l[1] == L':' && canon_l[2] == L'\\');
    int is_ntvol = ks_wstarts_l(canon_l, L"\\device\\harddiskvolume");
    if (!is_drive && !is_ntvol) return 0;
    const WCHAR *base = wcsrchr(canon_l, L'\\');
    if (!base || !base[1]) return 0;
    return ks_is_allowed_mc_native_basename_ex_l(base + 1, 1, NULL);
}

static int ks_canonicalize_disk_paths_l(const WCHAR *raw_path,
                                        WCHAR *long_l, size_t long_cap,
                                        WCHAR *full_l, size_t full_cap) {
    if (long_l && long_cap) long_l[0] = L'\0';
    if (full_l && full_cap) full_l[0] = L'\0';
    if (!raw_path || !raw_path[0]) return 0;

    WCHAR clean[MAX_PATH];
    ks_normalize_lower(raw_path, clean, MAX_PATH);
    if (!clean[0] || ks_has_path_traversal_or_ads_l(clean)) return 0;

    if (ks_wstarts_l(clean, L"\\device\\harddiskvolume")) {
        if (full_l && full_cap) {
            wcsncpy(full_l, clean, full_cap - 1u);
            full_l[full_cap - 1u] = L'\0';
        }
        if (long_l && long_cap) {
            wcsncpy(long_l, clean, long_cap - 1u);
            long_l[long_cap - 1u] = L'\0';
        }
        return 1;
    }

    WCHAR full[MAX_PATH];
    DWORD n = GetFullPathNameW(clean, MAX_PATH, full, NULL);
    if (n == 0 || n >= MAX_PATH) {
        if (full_l && full_cap) {
            wcsncpy(full_l, clean, full_cap - 1u);
            full_l[full_cap - 1u] = L'\0';
        }
        if (long_l && long_cap) {
            wcsncpy(long_l, clean, long_cap - 1u);
            long_l[long_cap - 1u] = L'\0';
        }
        return 1;
    }
    if (full_l && full_cap) {
        ks_normalize_lower(full, full_l, full_cap);
    }
    WCHAR long_buf[MAX_PATH];
    DWORD ln = GetLongPathNameW(full, long_buf, MAX_PATH);
    if (ln > 0 && ln < MAX_PATH) {
        if (long_l && long_cap) {
            ks_normalize_lower(long_buf, long_l, long_cap);
        }
    } else if (long_l && long_cap) {
        ks_normalize_lower(full, long_l, long_cap);
    }
    return 1;
}

static int ks_frozen_has_path_lockfree(const WCHAR *canon_l) {
    if (!canon_l || !canon_l[0]) return 0;
    uint64_t ph1 = 0, ph2 = 0;
    ks_hash_wstr_dual(canon_l, &ph1, &ph2);
    uint32_t cnt = __atomic_load_n(&g_ks_cfg.s.frozen_dll_count, __ATOMIC_ACQUIRE);
    if (cnt > KS_MAX_FROZEN_DLLS) cnt = KS_MAX_FROZEN_DLLS;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (g_ks_cfg.s.frozen_dlls[i].path_h1 == ph1 && g_ks_cfg.s.frozen_dlls[i].path_h2 == ph2) {
            return 1;
        }
    }
    return 0;
}


static void ks_insert_frozen_entry_locked(const WCHAR *canon_l, uint64_t fsz,
                                          uint64_t dh1, uint64_t dh2, uint32_t flags) {
    if (!canon_l || !canon_l[0]) return;
    uint64_t ph1 = 0, ph2 = 0;
    ks_hash_wstr_dual(canon_l, &ph1, &ph2);
    uint32_t cnt = g_ks_cfg.s.frozen_dll_count;
    if (cnt > KS_MAX_FROZEN_DLLS) cnt = KS_MAX_FROZEN_DLLS;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (g_ks_cfg.s.frozen_dlls[i].path_h1 == ph1 && g_ks_cfg.s.frozen_dlls[i].path_h2 == ph2) {
            g_ks_cfg.s.frozen_dlls[i].flags |= flags;
            return;
        }
    }
    if (cnt >= KS_MAX_FROZEN_DLLS) return;
    g_ks_cfg.s.frozen_dlls[cnt].path_h1 = ph1;
    g_ks_cfg.s.frozen_dlls[cnt].path_h2 = ph2;
    g_ks_cfg.s.frozen_dlls[cnt].file_size = fsz;
    g_ks_cfg.s.frozen_dlls[cnt].data_h1 = dh1;
    g_ks_cfg.s.frozen_dlls[cnt].data_h2 = dh2;
    g_ks_cfg.s.frozen_dlls[cnt].flags = flags;
    g_ks_cfg.s.frozen_dlls[cnt].reserved = 0;
    __atomic_store_n(&g_ks_cfg.s.frozen_dll_count, cnt + 1u, __ATOMIC_RELEASE);
}

static int ks_is_in_registered_native_dir_l(const WCHAR *canon_l) {
    if (!canon_l || !canon_l[0]) return 0;
    uint32_t dcnt = __atomic_load_n(&g_ks_cfg.s.native_dir_count, __ATOMIC_ACQUIRE);
    if (dcnt > KS_MAX_NATIVE_DIRS) dcnt = KS_MAX_NATIVE_DIRS;
    for (uint32_t i = 0; i < dcnt; ++i) {
        if (g_ks_cfg.s.native_dirs_l[i][0] && ks_wstarts_l(canon_l, g_ks_cfg.s.native_dirs_l[i])) {
            return 1;
        }
    }
    return 0;
}

static int ks_append_native_dir_lower_locked(const WCHAR *dir_l_in) {
    if (!dir_l_in || !dir_l_in[0]) return 0;
    WCHAR norm[MAX_PATH];
    ks_normalize_lower(dir_l_in, norm, MAX_PATH);
    if (!norm[0] || ks_has_path_traversal_or_ads_l(norm)) return 0;
    if (!(norm[0] >= L'a' && norm[0] <= L'z' && norm[1] == L':' && norm[2] == L'\\')) return 0;
    size_t l = wcslen(norm);
    if (l > 0 && norm[l - 1u] != L'\\') {
        if (l + 1u >= MAX_PATH) return 0;
        norm[l++] = L'\\';
        norm[l] = L'\0';
    }

    if (l <= 3u) return 0;
    if (wcsstr(norm, L"\\mods\\") != NULL || wcsstr(norm, L"\\coremods\\") != NULL ||
        wcsstr(norm, L"jnidispatch") != NULL) {
        return 0;
    }
    uint32_t cnt = g_ks_cfg.s.native_dir_count;
    if (cnt > KS_MAX_NATIVE_DIRS) cnt = KS_MAX_NATIVE_DIRS;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (wcscmp(g_ks_cfg.s.native_dirs_l[i], norm) == 0) return 1;
    }
    if (cnt >= KS_MAX_NATIVE_DIRS) return 0;
    wcsncpy(g_ks_cfg.s.native_dirs_w[cnt], norm, MAX_PATH - 1u);
    g_ks_cfg.s.native_dirs_w[cnt][MAX_PATH - 1u] = L'\0';
    wcsncpy(g_ks_cfg.s.native_dirs_l[cnt], norm, MAX_PATH - 1u);
    g_ks_cfg.s.native_dirs_l[cnt][MAX_PATH - 1u] = L'\0';
    __atomic_store_n(&g_ks_cfg.s.native_dir_count, cnt + 1u, __ATOMIC_RELEASE);
    return 1;
}

static void ks_snapshot_add_file(const WCHAR *raw_path, uint32_t flags) {
    if (!raw_path || !raw_path[0]) return;
    if (g_ks_cfg.s.frozen_dll_count >= KS_MAX_FROZEN_DLLS) return;
    WCHAR long_l[MAX_PATH], full_l[MAX_PATH];
    if (!ks_canonicalize_disk_paths_l(raw_path, long_l, MAX_PATH, full_l, MAX_PATH)) return;
    const WCHAR *primary_l = long_l[0] ? long_l : full_l;
    if (!primary_l[0]) return;
    int req_pe = ((flags & (KS_FROZEN_FLAG_MC_NATIVE | KS_FROZEN_FLAG_MC_RUNTIME)) != 0) ? 1 : 0;
    if (req_pe && !ks_is_valid_mc_native_disk_path_l(primary_l)) return;

    int has_primary = ks_frozen_has_path_lockfree(primary_l);
    int has_full = (!full_l[0] || wcscmp(full_l, primary_l) == 0) ? 1 : ks_frozen_has_path_lockfree(full_l);
    if (has_primary && has_full) {
        ks_insert_frozen_entry_locked(primary_l, 0, 0, 0, flags);
        if (full_l[0] && wcscmp(full_l, primary_l) != 0) {
            ks_insert_frozen_entry_locked(full_l, 0, 0, 0, flags);
        }
        return;
    }
    uint64_t fsz = 0, dh1 = 0, dh2 = 0;
    if (!ks_hash_file_by_path_ex(primary_l, NULL, 0ULL, req_pe, &fsz, &dh1, &dh2)) return;
    ks_insert_frozen_entry_locked(primary_l, fsz, dh1, dh2, flags);
    if (full_l[0] && wcscmp(full_l, primary_l) != 0) {
        ks_insert_frozen_entry_locked(full_l, fsz, dh1, dh2, flags);
    }
}

static void ks_snapshot_scan_dir_ex(const WCHAR *dir_w, uint32_t base_flags, int require_mc_allowlist,
                                    int max_depth, int lwjgl_subdirs_only) {
    if (!dir_w || !dir_w[0] || max_depth < 0) return;
    WCHAR pattern[MAX_PATH];
    size_t dl = wcslen(dir_w);
    if (dl == 0 || dl + 8 >= MAX_PATH) return;
    int has_slash = (dir_w[dl - 1] == L'\\' || dir_w[dl - 1] == L'/');

    if (!lwjgl_subdirs_only) {
        if (has_slash) _snwprintf(pattern, MAX_PATH - 1, L"%ls*.dll", dir_w);
        else           _snwprintf(pattern, MAX_PATH - 1, L"%ls\\*.dll", dir_w);
        pattern[MAX_PATH - 1] = L'\0';
        WIN32_FIND_DATAW fd;
        HANDLE hFind = FindFirstFileW(pattern, &fd);
        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
                WCHAR base_l[MAX_PATH];
                ks_normalize_lower(fd.cFileName, base_l, MAX_PATH);
                if (wcscmp(base_l, L"instrument.dll") == 0) continue;
                uint32_t extra = 0;
                if (require_mc_allowlist && !ks_is_allowed_mc_native_basename_ex_l(base_l, 1, &extra)) continue;
                WCHAR full[MAX_PATH];
                if (has_slash) _snwprintf(full, MAX_PATH - 1, L"%ls%ls", dir_w, fd.cFileName);
                else           _snwprintf(full, MAX_PATH - 1, L"%ls\\%ls", dir_w, fd.cFileName);
                full[MAX_PATH - 1] = L'\0';
                ks_snapshot_add_file(full, base_flags | extra);
            } while (FindNextFileW(hFind, &fd));
            FindClose(hFind);
        }
    }

    if (max_depth <= 0) return;

    if (has_slash) _snwprintf(pattern, MAX_PATH - 1, L"%ls*", dir_w);
    else           _snwprintf(pattern, MAX_PATH - 1, L"%ls\\*", dir_w);
    pattern[MAX_PATH - 1] = L'\0';
    WIN32_FIND_DATAW sfd;
    HANDLE hSub = FindFirstFileW(pattern, &sfd);
    if (hSub == INVALID_HANDLE_VALUE) return;
    do {
        if (!(sfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (sfd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (wcscmp(sfd.cFileName, L".") == 0 || wcscmp(sfd.cFileName, L"..") == 0) continue;
        WCHAR sub_l[MAX_PATH];
        ks_normalize_lower(sfd.cFileName, sub_l, MAX_PATH);
        if (wcscmp(sub_l, L"mods") == 0 || wcscmp(sub_l, L"coremods") == 0) continue;
        if (lwjgl_subdirs_only && !ks_wstarts_l(sub_l, L"lwjgl")) continue;
        WCHAR child[MAX_PATH];
        if (has_slash) _snwprintf(child, MAX_PATH - 1, L"%ls%ls", dir_w, sfd.cFileName);
        else           _snwprintf(child, MAX_PATH - 1, L"%ls\\%ls", dir_w, sfd.cFileName);
        child[MAX_PATH - 1] = L'\0';
        ks_snapshot_scan_dir_ex(child, base_flags, require_mc_allowlist, max_depth - 1, 0);
    } while (FindNextFileW(hSub, &sfd));
    FindClose(hSub);
}

static void ks_snapshot_scan_dir(const WCHAR *dir_w, uint32_t base_flags, int require_mc_allowlist) {
    ks_snapshot_scan_dir_ex(dir_w, base_flags, require_mc_allowlist, 0, 0);
}

static void ks_record_native_dir_ex(const WCHAR *dir_raw, int scan_depth, int lwjgl_subdirs_only) {
    if (!dir_raw || !dir_raw[0]) return;
    DWORD attr = GetFileAttributesW(dir_raw);
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) return;
    WCHAR long_l[MAX_PATH], full_l[MAX_PATH];
    if (!ks_canonicalize_disk_paths_l(dir_raw, long_l, MAX_PATH, full_l, MAX_PATH)) return;
    const WCHAR *primary_l = long_l[0] ? long_l : full_l;
    if (!primary_l[0]) return;

    int ok_p = ks_append_native_dir_lower_locked(primary_l);
    if (full_l[0] && wcscmp(full_l, primary_l) != 0) {
        ks_append_native_dir_lower_locked(full_l);
    }
    if (ok_p && attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        ks_snapshot_scan_dir_ex(primary_l, KS_FROZEN_FLAG_MC_NATIVE, 1, scan_depth, lwjgl_subdirs_only);
    }
}

static void ks_record_native_dir(const WCHAR *dir_raw) {
    ks_record_native_dir_ex(dir_raw, 3, 0);
}

static void ks_split_and_record_native_dirs_ex(const WCHAR *list_w, int scan_depth, int lwjgl_subdirs_only) {
    if (!list_w || !list_w[0]) return;
    WCHAR val[2048];
    wcsncpy(val, list_w, 2047);
    val[2047] = L'\0';
    WCHAR *tok = val;
    while (tok && *tok) {
        WCHAR *semi = wcschr(tok, L';');
        if (semi) *semi = L'\0';
        while (*tok == L'"' || *tok == L' ') ++tok;
        size_t tl = wcslen(tok);
        while (tl > 0 && (tok[tl - 1] == L'"' || tok[tl - 1] == L' ')) tok[--tl] = L'\0';
        if (tl > 1 && !(tl == 1 && tok[0] == L'.')) {
            ks_record_native_dir_ex(tok, scan_depth, lwjgl_subdirs_only);
        }
        tok = semi ? (semi + 1) : NULL;
    }
}

static void ks_split_and_record_native_dirs(const WCHAR *list_w) {
    ks_split_and_record_native_dirs_ex(list_w, 3, 0);
}

static void ks_parse_cmdline_native_dirs(void) {
    const WCHAR *cmd = GetCommandLineW();
    if (cmd) {
        static const struct {
            const WCHAR *pfx;
            int          scan_depth;
            int          lwjgl_subdirs_only;
        } kProps[] = {
            { L"-Djava.library.path=",                       3, 0 },
            { L"-Dorg.lwjgl.librarypath=",                   3, 0 },
            { L"-Dorg.lwjgl.system.SharedLibraryExtractPath=", 3, 0 },
            { L"-Djava.io.tmpdir=",                          3, 1 }
        };
        for (size_t pi = 0; pi < sizeof(kProps) / sizeof(kProps[0]); ++pi) {
            const WCHAR *pfx = kProps[pi].pfx;
            size_t plen = wcslen(pfx);
            const WCHAR *p = cmd;
            while ((p = wcsstr(p, pfx)) != NULL) {
                int in_quote = (p > cmd && p[-1] == L'"');
                p += plen;
                if (*p == L'"') { in_quote = 1; ++p; }
                WCHAR val[2048];
                size_t j = 0;
                while (*p && j + 1 < 2048) {
                    if (in_quote) {
                        if (*p == L'"') { ++p; break; }
                    } else {
                        if (*p == L' ' || *p == L'\t') break;
                    }
                    val[j++] = *p++;
                }
                val[j] = L'\0';
                ks_split_and_record_native_dirs_ex(val, kProps[pi].scan_depth, kProps[pi].lwjgl_subdirs_only);
            }
        }
    }

    WCHAR tmp_dir[MAX_PATH];
    DWORD tn = GetTempPathW(MAX_PATH, tmp_dir);
    if (tn > 0 && tn < MAX_PATH) {
        ks_record_native_dir_ex(tmp_dir, 3, 1);
    }
    WCHAR user_prof[MAX_PATH];
    DWORD un = GetEnvironmentVariableW(L"USERPROFILE", user_prof, MAX_PATH);
    if (un > 0 && un + 8u < MAX_PATH) {
        WCHAR lwjgl_home[MAX_PATH];
        if (user_prof[un - 1u] == L'\\' || user_prof[un - 1u] == L'/') {
            _snwprintf(lwjgl_home, MAX_PATH - 1, L"%ls.lwjgl", user_prof);
        } else {
            _snwprintf(lwjgl_home, MAX_PATH - 1, L"%ls\\.lwjgl", user_prof);
        }
        lwjgl_home[MAX_PATH - 1] = L'\0';
        ks_record_native_dir_ex(lwjgl_home, 3, 0);
    }
}

static void ks_scan_loaded_peb_mc_natives_locked(void);
static void ks_record_native_dir_post_seal(const WCHAR *dir_raw);

static void ks_init_system_dirs(void) {
    WCHAR buf[MAX_PATH];
    UINT n = GetWindowsDirectoryW(buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        ks_normalize_lower(buf, g_ks_cfg.s.win_dir_l, MAX_PATH);
        size_t l = wcslen(g_ks_cfg.s.win_dir_l);
        if (l > 0 && g_ks_cfg.s.win_dir_l[l - 1] != L'\\' && l + 1 < MAX_PATH) {
            g_ks_cfg.s.win_dir_l[l] = L'\\';
            g_ks_cfg.s.win_dir_l[l + 1] = L'\0';
        }
    }
    n = GetSystemDirectoryW(buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        ks_normalize_lower(buf, g_ks_cfg.s.sys32_dir_l, MAX_PATH);
        size_t l = wcslen(g_ks_cfg.s.sys32_dir_l);
        if (l > 0 && g_ks_cfg.s.sys32_dir_l[l - 1] != L'\\' && l + 1 < MAX_PATH) {
            g_ks_cfg.s.sys32_dir_l[l] = L'\\';
            g_ks_cfg.s.sys32_dir_l[l + 1] = L'\0';
        }
    }
    n = GetSystemWow64DirectoryW(buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        ks_normalize_lower(buf, g_ks_cfg.s.syswow_dir_l, MAX_PATH);
        size_t l = wcslen(g_ks_cfg.s.syswow_dir_l);
        if (l > 0 && g_ks_cfg.s.syswow_dir_l[l - 1] != L'\\' && l + 1 < MAX_PATH) {
            g_ks_cfg.s.syswow_dir_l[l] = L'\\';
            g_ks_cfg.s.syswow_dir_l[l + 1] = L'\0';
        }
    }
    HMODULE hJvm = GetModuleHandleW(L"jvm.dll");
    if (hJvm && GetModuleFileNameW(hJvm, buf, MAX_PATH) > 0) {
        ks_normalize_lower(buf, g_ks_cfg.s.jvm_path_l, MAX_PATH);
        WCHAR tmp[MAX_PATH];
        wcscpy(tmp, buf);
        WCHAR *slash = wcsrchr(tmp, L'\\');
        if (slash) {
            *slash = L'\0';
            WCHAR *slash2 = wcsrchr(tmp, L'\\');
            if (slash2) *slash2 = L'\0';
            wcsncpy(g_ks_cfg.s.java_bin_w, tmp, MAX_PATH - 1);
            g_ks_cfg.s.java_bin_w[MAX_PATH - 1] = L'\0';
            ks_normalize_lower(tmp, g_ks_cfg.s.java_home_l, MAX_PATH);
            size_t hl = wcslen(g_ks_cfg.s.java_home_l);
            if (hl > 0 && g_ks_cfg.s.java_home_l[hl - 1] != L'\\' && hl + 1 < MAX_PATH) {
                g_ks_cfg.s.java_home_l[hl] = L'\\';
                g_ks_cfg.s.java_home_l[hl + 1] = L'\0';
            }
        }
    }
    if (GetModuleFileNameW(NULL, buf, MAX_PATH) > 0) {
        ks_normalize_lower(buf, g_ks_cfg.s.exe_path_l, MAX_PATH);
    }
}

static void lt_build_frozen_dll_snapshot(const WCHAR *selfPath, const WCHAR *jdkBinDir, const WCHAR *lwjglDir) {
    lt_enter_own();
    int already_sealed = 0;
    ks_ro_begin_write();
    if (!g_ks_cfg.s.snapshot_sealed) {
        ks_init_system_dirs();
        if (selfPath && selfPath[0]) {
            ks_normalize_lower(selfPath, g_ks_cfg.s.self_path_l, MAX_PATH);
            ks_snapshot_add_file(selfPath, KS_FROZEN_FLAG_SELF);
        }
        if (g_ks_cfg.s.jvm_path_l[0]) {
            ks_snapshot_add_file(g_ks_cfg.s.jvm_path_l, KS_FROZEN_FLAG_JVM);
        }
        if (g_ks_cfg.s.java_bin_w[0]) {
            ks_snapshot_scan_dir(g_ks_cfg.s.java_bin_w, KS_FROZEN_FLAG_JDK, 0);
        }
        if (jdkBinDir && jdkBinDir[0]) {
            ks_snapshot_scan_dir(jdkBinDir, KS_FROZEN_FLAG_JDK, 0);
        }
        if (lwjglDir && lwjglDir[0]) {
            ks_record_native_dir(lwjglDir);
        }
        ks_parse_cmdline_native_dirs();
        ks_scan_loaded_peb_mc_natives_locked();
        g_ks_cfg.s.snapshot_sealed = 1u;
    } else {
        already_sealed = 1;
    }
    ks_ro_end_write();
    if (already_sealed) {
        if (selfPath && selfPath[0] && !g_ks_cfg.s.self_path_l[0]) {
            WCHAR sl_long[MAX_PATH], sl_full[MAX_PATH];
            if (ks_canonicalize_disk_paths_l(selfPath, sl_long, MAX_PATH, sl_full, MAX_PATH)) {
                const WCHAR *sl = sl_long[0] ? sl_long : sl_full;
                uint64_t fsz = 0, dh1 = 0, dh2 = 0;
                int hashed = ks_hash_file_by_path(sl, NULL, 0ULL, &fsz, &dh1, &dh2);
                ks_ro_begin_write();
                if (!g_ks_cfg.s.self_path_l[0]) {
                    wcsncpy(g_ks_cfg.s.self_path_l, sl, MAX_PATH - 1u);
                    g_ks_cfg.s.self_path_l[MAX_PATH - 1u] = L'\0';
                }
                if (hashed) {
                    ks_insert_frozen_entry_locked(sl, fsz, dh1, dh2, KS_FROZEN_FLAG_SELF);
                    if (sl_full[0] && wcscmp(sl_full, sl) != 0) {
                        ks_insert_frozen_entry_locked(sl_full, fsz, dh1, dh2, KS_FROZEN_FLAG_SELF);
                    }
                }
                ks_ro_end_write();
            }
        }
        if (lwjglDir && lwjglDir[0]) {
            ks_record_native_dir_post_seal(lwjglDir);
        }
    }
    lt_leave_own();
}

static int lt_verify_image_allowed(const WCHAR *canon_l, HANDLE file_handle, const WCHAR *raw_dbg) {
    (void)raw_dbg;
    if (!canon_l || !canon_l[0]) return 0;
    if (wcsstr(canon_l, L"instrument.dll") != NULL) return 0;
    if (ks_is_windows_system_path_l(canon_l)) return 1;
    if (g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(canon_l, g_ks_cfg.s.java_home_l)) return 1;

    uint64_t ph1 = 0, ph2 = 0;
    ks_hash_wstr_dual(canon_l, &ph1, &ph2);
    uint32_t cnt = __atomic_load_n(&g_ks_cfg.s.frozen_dll_count, __ATOMIC_ACQUIRE);
    if (cnt > KS_MAX_FROZEN_DLLS) cnt = KS_MAX_FROZEN_DLLS;
    for (uint32_t i = 0; i < cnt; ++i) {
        const KsFrozenDll *fd = &g_ks_cfg.s.frozen_dlls[i];
        if (fd->path_h1 == ph1 && fd->path_h2 == ph2) {
            if (!file_handle || file_handle == INVALID_HANDLE_VALUE) return 1;
            uint64_t fsz = 0, dh1 = 0, dh2 = 0;
            if (!ks_hash_file_by_path(canon_l, file_handle, fd->file_size, &fsz, &dh1, &dh2)) {
                return 0;
            }
            return (fsz == fd->file_size && dh1 == fd->data_h1 && dh2 == fd->data_h2) ? 1 : 0;
        }
    }
    return 0;
}

static int lt_is_allowed_bare_dll(const WCHAR *name_w, USHORT byte_len) {
    if (!name_w || byte_len == 0) return 0;
    size_t cch = (size_t)byte_len / sizeof(WCHAR);
    if (cch >= MAX_PATH) cch = MAX_PATH - 1;
    WCHAR tmp[MAX_PATH], low[MAX_PATH];
    memcpy(tmp, name_w, cch * sizeof(WCHAR));
    tmp[cch] = L'\0';
    ks_normalize_lower(tmp, low, MAX_PATH);

    if (wcschr(low, L'\\') != NULL || wcschr(low, L':') != NULL) return 0;
    if (wcsstr(low, L"jnidispatch") != NULL) return 0;
    if (wcscmp(low, L"instrument") == 0 || wcscmp(low, L"instrument.dll") == 0 || wcsstr(low, L"instrument.dll") != NULL) return 0;
    if (ks_is_allowed_mc_native_basename_ex_l(low, 0, NULL)) return 1;
    static const WCHAR *const kSysBare[] = {
        L"api-ms-win-", L"ext-ms-win-", L"ntdll", L"kernel32", L"kernelbase",
        L"kernel.appcore", L"user32", L"gdi32", L"gdi32full", L"win32u",
        L"advapi32", L"sechost", L"rpcrt4", L"ole32", L"oleaut32", L"combase",
        L"shell32", L"shlwapi", L"shcore", L"windows.storage", L"propsys",
        L"profapi", L"ws2_32", L"mswsock", L"dnsapi", L"rasadhlp", L"fwpuclnt",
        L"winnsi", L"nsi", L"dhcpcsvc", L"nlaapi", L"secur32", L"sspicli",
        L"crypt32", L"cryptbase", L"dpapi", L"bcrypt", L"bcryptprimitives",
        L"ncrypt", L"ncryptsslp", L"winmm", L"winmmbase", L"opengl32", L"glu32",
        L"dxgi", L"d3d", L"nvoglv64", L"atio6axx", L"atig6pxx", L"ig9icd64",
        L"igxelpicd64", L"xinput", L"dwmapi", L"uxtheme", L"imm32", L"setupapi",
        L"cfgmgr32", L"devobj", L"version", L"dbghelp", L"psapi", L"iphlpapi",
        L"userenv", L"netapi32", L"wtsapi32", L"winsta", L"avrt", L"mmdevapi",
        L"audioses", L"dsound", L"msacm32", L"ksuser", L"powrprof", L"pdh",
        L"wintrust", L"rsaenh", L"cryptsp", L"ucrtbase", L"msvcp140", L"msvcp_win",
        L"vcruntime140", L"comctl32", L"comdlg32", L"msimg32", L"winspool",
        L"mpr", L"dwrite", L"d2d1", L"usp10", L"clbcatq", L"coremessaging",
        L"coreuicomponents", L"textinputframework", L"inputhost", L"twinapi",
        L"rometadata", L"wintypes", L"coloradapterclient", L"mscms", L"icm32",
        L"ntmarta", L"openal", L"soft_oal", NULL
    };
    for (size_t i = 0; kSysBare[i]; ++i) {
        if (ks_wstarts_l(low, kSysBare[i])) return 1;
    }
    return 0;
}


typedef struct {
    KS_LIST_ENTRY     InLoadOrderLinks;
    KS_LIST_ENTRY     InMemoryOrderLinks;
    KS_LIST_ENTRY     InInitializationOrderLinks;
    PVOID             DllBase;
    PVOID             EntryPoint;
    ULONG             SizeOfImage;
    KS_UNICODE_STRING FullDllName;
    KS_UNICODE_STRING BaseDllName;
} KS_LDR_ENTRY;

static int ks_is_trusted_peb_module_path(const WCHAR *full_w, USHORT byte_len) {
    if (!full_w || byte_len == 0) return 0;
    size_t cch = (size_t)byte_len / sizeof(WCHAR);
    if (cch >= MAX_PATH) cch = MAX_PATH - 1;
    WCHAR raw[MAX_PATH], low[MAX_PATH];
    memcpy(raw, full_w, cch * sizeof(WCHAR));
    raw[cch] = L'\0';
    ks_normalize_lower(raw, low, MAX_PATH);
    if (wcsstr(low, L"jnidispatch") != NULL) return 0;
    if (wcsstr(low, L"instrument.dll") != NULL) return 0;
    if (ks_is_windows_system_path_l(low)) return 1;
    if (g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(low, g_ks_cfg.s.java_home_l)) return 1;
    if (g_ks_cfg.s.exe_path_l[0] && wcscmp(low, g_ks_cfg.s.exe_path_l) == 0) return 1;
    if (g_ks_cfg.s.self_path_l[0] && wcscmp(low, g_ks_cfg.s.self_path_l) == 0) return 1;
    if (g_ks_cfg.s.agent_path_l[0] && wcscmp(low, g_ks_cfg.s.agent_path_l) == 0) return 1;
    if (lt_verify_image_allowed(low, NULL, raw)) return 1;
    return 0;
}


static void ks_scan_loaded_peb_mc_natives_locked(void) {
#if defined(_M_X64) || defined(__x86_64__)
    uintptr_t peb = (uintptr_t)__readgsqword(0x60u);
    if (!peb || !lt_tguard_readable((const void *)(peb + 0x18u), 8)) return;
    uintptr_t ldr = *(const uintptr_t *)(peb + 0x18u);
    if (!ldr || !lt_tguard_readable((const void *)(ldr + 0x10u), sizeof(KS_LIST_ENTRY))) return;
    const KS_LIST_ENTRY *head = (const KS_LIST_ENTRY *)(ldr + 0x10u);
    const KS_LIST_ENTRY *cur = head->Flink;
    int hops = 0;
    while (cur && cur != head && hops++ < 512) {
        if (!lt_tguard_readable(cur, sizeof(KS_LDR_ENTRY))) break;
        const KS_LDR_ENTRY *ent = (const KS_LDR_ENTRY *)cur;
        if (ent->DllBase && ent->SizeOfImage > 0 && ent->FullDllName.Buffer && ent->FullDllName.Length > 0 &&
            lt_tguard_readable(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
            size_t cch = (size_t)(ent->FullDllName.Length / sizeof(WCHAR));
            if (cch >= MAX_PATH) cch = MAX_PATH - 1u;
            WCHAR raw[MAX_PATH], low[MAX_PATH];
            memcpy(raw, ent->FullDllName.Buffer, cch * sizeof(WCHAR));
            raw[cch] = L'\0';
            ks_normalize_lower(raw, low, MAX_PATH);
            if (ks_is_valid_mc_native_disk_path_l(low) &&
                !ks_is_windows_system_path_l(low) &&
                !(g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(low, g_ks_cfg.s.java_home_l))) {
                WCHAR p_long[MAX_PATH], p_full[MAX_PATH];
                if (ks_canonicalize_disk_paths_l(raw, p_long, MAX_PATH, p_full, MAX_PATH)) {
                    const WCHAR *pl = p_long[0] ? p_long : p_full;
                    if (ks_is_valid_mc_native_disk_path_l(pl)) {
                        ks_snapshot_add_file(raw, KS_FROZEN_FLAG_MC_NATIVE);
                        const WCHAR *slash = wcsrchr(pl, L'\\');
                        if (slash && slash > pl + 2) {
                            WCHAR pdir[MAX_PATH];
                            size_t plen = (size_t)(slash - pl) + 1u;
                            if (plen < MAX_PATH) {
                                memcpy(pdir, pl, plen * sizeof(WCHAR));
                                pdir[plen] = L'\0';
                                ks_append_native_dir_lower_locked(pdir);
                            }
                        }
                    }
                }
            }
        }
        cur = cur->Flink;
    }
#endif
}



static int ks_admit_runtime_mc_native_path(const WCHAR *raw_path, const WCHAR *peb_path_opt) {
    if (!raw_path || !raw_path[0]) return 0;

    WCHAR raw_l[MAX_PATH], peb_l[MAX_PATH];
    ks_normalize_lower(raw_path, raw_l, MAX_PATH);
    if (!raw_l[0] || ks_has_path_traversal_or_ads_l(raw_l)) return 0;

    peb_l[0] = L'\0';
    if (peb_path_opt && peb_path_opt[0]) {
        ks_normalize_lower(peb_path_opt, peb_l, MAX_PATH);
        if (peb_l[0] && !ks_is_valid_mc_native_disk_path_l(peb_l)) return 0;
    }


    if (ks_is_windows_system_path_l(raw_l)) return 1;
    if (g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(raw_l, g_ks_cfg.s.java_home_l)) return 1;
    {
        const WCHAR *base = wcsrchr(raw_l, L'\\');
        base = base ? (base + 1) : raw_l;
        if (!ks_is_allowed_mc_native_basename_ex_l(base, 1, NULL)) return 0;
    }

    lt_enter_own();
    WCHAR long_l[MAX_PATH], full_l[MAX_PATH];
    if (!ks_canonicalize_disk_paths_l(raw_l, long_l, MAX_PATH, full_l, MAX_PATH)) {
        lt_leave_own();
        return 0;
    }
    const WCHAR *canon_l = long_l[0] ? long_l : full_l;
    if (!ks_is_valid_mc_native_disk_path_l(canon_l)) {
        lt_leave_own();
        return 0;
    }
    if (ks_is_windows_system_path_l(canon_l) ||
        (g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(canon_l, g_ks_cfg.s.java_home_l))) {
        lt_leave_own();
        return 1;
    }

    int need_canon = !ks_frozen_has_path_lockfree(canon_l);
    int need_full = (full_l[0] && wcscmp(full_l, canon_l) != 0) ? !ks_frozen_has_path_lockfree(full_l) : 0;
    int need_peb = (peb_l[0] && wcscmp(peb_l, canon_l) != 0 && (!full_l[0] || wcscmp(peb_l, full_l) != 0))
                   ? !ks_frozen_has_path_lockfree(peb_l) : 0;
    if (!need_canon && !need_full && !need_peb) {
        lt_leave_own();
        return 1;
    }

    DWORD fattr = GetFileAttributesW(canon_l);
    if (fattr == INVALID_FILE_ATTRIBUTES || (fattr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0) {
        lt_leave_own();
        return 0;
    }

    uint64_t fsz = 0, dh1 = 0, dh2 = 0;
    if (!ks_hash_file_by_path_ex(canon_l, NULL, 0ULL, 1 , &fsz, &dh1, &dh2)) {
        lt_leave_own();
        return 0;
    }

    WCHAR parent_l[MAX_PATH], parent_full_l[MAX_PATH];
    parent_l[0] = L'\0';
    parent_full_l[0] = L'\0';
    {
        const WCHAR *slash = wcsrchr(canon_l, L'\\');
        if (slash && slash > canon_l + 2) {
            size_t plen = (size_t)(slash - canon_l) + 1u;
            if (plen < MAX_PATH) {
                memcpy(parent_l, canon_l, plen * sizeof(WCHAR));
                parent_l[plen] = L'\0';
            }
        }
        if (full_l[0] && wcscmp(full_l, canon_l) != 0) {
            const WCHAR *fslash = wcsrchr(full_l, L'\\');
            if (fslash && fslash > full_l + 2) {
                size_t flen = (size_t)(fslash - full_l) + 1u;
                if (flen < MAX_PATH) {
                    memcpy(parent_full_l, full_l, flen * sizeof(WCHAR));
                    parent_full_l[flen] = L'\0';
                }
            }
        }
    }

    uint32_t fl = KS_FROZEN_FLAG_MC_NATIVE | KS_FROZEN_FLAG_MC_RUNTIME;
    ks_ro_begin_write();
    ks_insert_frozen_entry_locked(canon_l, fsz, dh1, dh2, fl);
    if (full_l[0] && wcscmp(full_l, canon_l) != 0) {
        ks_insert_frozen_entry_locked(full_l, fsz, dh1, dh2, fl);
    }
    if (peb_l[0] && wcscmp(peb_l, canon_l) != 0 && (!full_l[0] || wcscmp(peb_l, full_l) != 0)) {
        ks_insert_frozen_entry_locked(peb_l, fsz, dh1, dh2, fl);
    }
    if (parent_l[0]) {
        ks_append_native_dir_lower_locked(parent_l);
    }
    if (parent_full_l[0] && wcscmp(parent_full_l, parent_l) != 0) {
        ks_append_native_dir_lower_locked(parent_full_l);
    }
    ks_ro_end_write();
    lt_leave_own();
    return 1;
}

static void ks_scan_dir_post_seal_unlocked(const WCHAR *dir_w, int max_depth) {
    if (!dir_w || !dir_w[0] || max_depth < 0) return;
    size_t dl = wcslen(dir_w);
    if (dl == 0 || dl + 8 >= MAX_PATH) return;
    int has_slash = (dir_w[dl - 1] == L'\\' || dir_w[dl - 1] == L'/');
    WCHAR pattern[MAX_PATH];
    if (has_slash) _snwprintf(pattern, MAX_PATH - 1, L"%ls*.dll", dir_w);
    else           _snwprintf(pattern, MAX_PATH - 1, L"%ls\\*.dll", dir_w);
    pattern[MAX_PATH - 1] = L'\0';
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            WCHAR base_l[MAX_PATH];
            ks_normalize_lower(fd.cFileName, base_l, MAX_PATH);
            if (!ks_is_allowed_mc_native_basename_ex_l(base_l, 1, NULL)) continue;
            WCHAR full[MAX_PATH];
            if (has_slash) _snwprintf(full, MAX_PATH - 1, L"%ls%ls", dir_w, fd.cFileName);
            else           _snwprintf(full, MAX_PATH - 1, L"%ls\\%ls", dir_w, fd.cFileName);
            full[MAX_PATH - 1] = L'\0';
            ks_admit_runtime_mc_native_path(full, NULL);
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
    if (max_depth <= 0) return;
    if (has_slash) _snwprintf(pattern, MAX_PATH - 1, L"%ls*", dir_w);
    else           _snwprintf(pattern, MAX_PATH - 1, L"%ls\\*", dir_w);
    pattern[MAX_PATH - 1] = L'\0';
    WIN32_FIND_DATAW sfd;
    HANDLE hSub = FindFirstFileW(pattern, &sfd);
    if (hSub == INVALID_HANDLE_VALUE) return;
    do {
        if (!(sfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (sfd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (wcscmp(sfd.cFileName, L".") == 0 || wcscmp(sfd.cFileName, L"..") == 0) continue;
        WCHAR sub_l[MAX_PATH];
        ks_normalize_lower(sfd.cFileName, sub_l, MAX_PATH);
        if (wcscmp(sub_l, L"mods") == 0 || wcscmp(sub_l, L"coremods") == 0) continue;
        WCHAR child[MAX_PATH];
        if (has_slash) _snwprintf(child, MAX_PATH - 1, L"%ls%ls", dir_w, sfd.cFileName);
        else           _snwprintf(child, MAX_PATH - 1, L"%ls\\%ls", dir_w, sfd.cFileName);
        child[MAX_PATH - 1] = L'\0';
        ks_scan_dir_post_seal_unlocked(child, max_depth - 1);
    } while (FindNextFileW(hSub, &sfd));
    FindClose(hSub);
}

static void ks_record_native_dir_post_seal(const WCHAR *dir_raw) {
    if (!dir_raw || !dir_raw[0]) return;
    DWORD attr = GetFileAttributesW(dir_raw);
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) return;
    WCHAR long_l[MAX_PATH], full_l[MAX_PATH];
    if (!ks_canonicalize_disk_paths_l(dir_raw, long_l, MAX_PATH, full_l, MAX_PATH)) return;
    const WCHAR *primary_l = long_l[0] ? long_l : full_l;
    if (!primary_l[0]) return;
    ks_ro_begin_write();
    int ok_p = ks_append_native_dir_lower_locked(primary_l);
    if (full_l[0] && wcscmp(full_l, primary_l) != 0) {
        ks_append_native_dir_lower_locked(full_l);
    }
    ks_ro_end_write();
    if (ok_p && attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        ks_scan_dir_post_seal_unlocked(primary_l, 3);
    }
}

static void ks_pre_admit_mc_native_for_ldr_us(const WCHAR *buf, USHORT byte_len) {
    if (!buf || byte_len < 2u || (byte_len & 1u) != 0) return;
    size_t cch = (size_t)(byte_len / sizeof(WCHAR));
    if (cch == 0 || cch >= MAX_PATH) return;
    WCHAR raw[MAX_PATH], low[MAX_PATH];
    memcpy(raw, buf, cch * sizeof(WCHAR));
    raw[cch] = L'\0';
    ks_normalize_lower(raw, low, MAX_PATH);
    if (!low[0] || ks_has_path_traversal_or_ads_l(low)) return;
    if (wcsstr(low, L"\\mods\\") != NULL || wcsstr(low, L"\\coremods\\") != NULL) return;
    if (wcsstr(low, L"jnidispatch") != NULL || wcsstr(low, L"instrument.dll") != NULL) return;

    int has_sep = (wcschr(low, L'\\') != NULL || wcschr(low, L':') != NULL);
    if (has_sep) {
        const WCHAR *base = wcsrchr(low, L'\\');
        base = base ? (base + 1) : low;
        if (!ks_is_allowed_mc_native_basename_ex_l(base, 0, NULL)) return;
        size_t blen = wcslen(base);
        if (blen < 4u || wcscmp(base + blen - 4u, L".dll") != 0) {
            size_t ll = wcslen(low);
            if (ll + 4u >= MAX_PATH) return;
            wcscpy(low + ll, L".dll");
        }
        ks_admit_runtime_mc_native_path(low, NULL);
        return;
    }

    if (!ks_is_allowed_mc_native_basename_ex_l(low, 0, NULL)) return;
    WCHAR fname[MAX_PATH];
    size_t ll = wcslen(low);
    if (ll + 5u >= MAX_PATH) return;
    wcscpy(fname, low);
    if (ll < 4u || wcscmp(fname + ll - 4u, L".dll") != 0) {
        wcscpy(fname + ll, L".dll");
    }
    size_t fl = wcslen(fname);
    uint32_t dcnt = __atomic_load_n(&g_ks_cfg.s.native_dir_count, __ATOMIC_ACQUIRE);
    if (dcnt > KS_MAX_NATIVE_DIRS) dcnt = KS_MAX_NATIVE_DIRS;
    lt_enter_own();
    for (uint32_t i = 0; i < dcnt; ++i) {
        const WCHAR *dir = g_ks_cfg.s.native_dirs_l[i];
        if (!dir[0]) continue;
        size_t dl = wcslen(dir);
        if (dl + fl >= MAX_PATH) continue;
        WCHAR cand[MAX_PATH];
        memcpy(cand, dir, dl * sizeof(WCHAR));
        memcpy(cand + dl, fname, (fl + 1u) * sizeof(WCHAR));
        DWORD attr = GetFileAttributesW(cand);
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            if (ks_admit_runtime_mc_native_path(cand, NULL)) break;
        }
    }
    lt_leave_own();
}

static int ks_admit_loaded_mc_native_module(HMODULE hMod) {
    if (!hMod || (uintptr_t)hMod < 0x10000ULL || (((uintptr_t)hMod) & 3u) != 0) return 0;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)hMod;
    if (!lt_tguard_readable(dos, sizeof(*dos)) || dos->e_magic != IMAGE_DOS_SIGNATURE ||
        dos->e_lfanew < (LONG)sizeof(IMAGE_DOS_HEADER) || dos->e_lfanew >= 0x4000) {
        return 0;
    }
    const uint8_t *nt_base = (const uint8_t *)hMod + (size_t)dos->e_lfanew;
    if (!lt_tguard_readable(nt_base, sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER))) return 0;
    DWORD nt_sig = 0;
    IMAGE_FILE_HEADER fh;
    memcpy(&nt_sig, nt_base, sizeof(DWORD));
    memcpy(&fh, nt_base + sizeof(DWORD), sizeof(IMAGE_FILE_HEADER));
    if (nt_sig != IMAGE_NT_SIGNATURE || (fh.Characteristics & IMAGE_FILE_DLL) == 0) return 0;

    WCHAR peb_path[MAX_PATH];
    peb_path[0] = L'\0';
#if defined(_M_X64) || defined(__x86_64__)
    uintptr_t peb = (uintptr_t)__readgsqword(0x60u);
    if (peb && lt_tguard_readable((const void *)(peb + 0x18u), 8)) {
        uintptr_t ldr = *(const uintptr_t *)(peb + 0x18u);
        if (ldr && lt_tguard_readable((const void *)(ldr + 0x10u), sizeof(KS_LIST_ENTRY))) {
            const KS_LIST_ENTRY *head = (const KS_LIST_ENTRY *)(ldr + 0x10u);
            const KS_LIST_ENTRY *cur = head->Flink;
            int hops = 0;
            while (cur && cur != head && hops++ < 512) {
                if (!lt_tguard_readable(cur, sizeof(KS_LDR_ENTRY))) break;
                const KS_LDR_ENTRY *ent = (const KS_LDR_ENTRY *)cur;
                if (ent->DllBase == (PVOID)hMod && ent->FullDllName.Buffer && ent->FullDllName.Length > 0 &&
                    lt_tguard_readable(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
                    size_t cch = (size_t)(ent->FullDllName.Length / sizeof(WCHAR));
                    if (cch >= MAX_PATH) cch = MAX_PATH - 1u;
                    memcpy(peb_path, ent->FullDllName.Buffer, cch * sizeof(WCHAR));
                    peb_path[cch] = L'\0';
                    break;
                }
                cur = cur->Flink;
            }
        }
    }
#endif
    WCHAR mod_path[MAX_PATH];
    mod_path[0] = L'\0';
    if (!peb_path[0] || _wcsnicmp(peb_path, L"\\Device\\", 8) == 0) {
        lt_enter_own();
        DWORD n = GetModuleFileNameW(hMod, mod_path, MAX_PATH);
        lt_leave_own();
        if (n > 0 && n < MAX_PATH) {
            mod_path[n] = L'\0';
        } else if (!peb_path[0]) {
            return 0;
        }
    }
    const WCHAR *src = mod_path[0] ? mod_path : peb_path;
    return ks_admit_runtime_mc_native_path(src, peb_path[0] ? peb_path : NULL);
}

static void ks_enqueue_pending_admit_mod(HMODULE hMod) {
    if (!hMod || (uintptr_t)hMod < 0x10000ULL || (((uintptr_t)hMod) & 3u) != 0) return;
    for (uint32_t i = 0; i < KS_MAX_PENDING_ADMIT_MODS; ++i) {
        if (g_ks_pending_admit_mods[i] == (void *)hMod) return;
    }
    for (uint32_t i = 0; i < KS_MAX_PENDING_ADMIT_MODS; ++i) {
        if (InterlockedCompareExchangePointer((PVOID volatile *)&g_ks_pending_admit_mods[i], (PVOID)hMod, NULL) == NULL) {
            return;
        }
    }
}

static void ks_drain_pending_admit_mods_and_peb(void) {
    for (uint32_t i = 0; i < KS_MAX_PENDING_ADMIT_MODS; ++i) {
        void *m = InterlockedExchangePointer((PVOID volatile *)&g_ks_pending_admit_mods[i], NULL);
        if (m) {
            ks_admit_loaded_mc_native_module((HMODULE)m);
        }
    }
#if defined(_M_X64) || defined(__x86_64__)
    HMODULE cand_mods[16];
    uint32_t cand_cnt = 0;
    uintptr_t peb = (uintptr_t)__readgsqword(0x60u);
    if (peb && lt_tguard_readable((const void *)(peb + 0x18u), 8)) {
        uintptr_t ldr = *(const uintptr_t *)(peb + 0x18u);
        if (ldr && lt_tguard_readable((const void *)(ldr + 0x10u), sizeof(KS_LIST_ENTRY))) {
            const KS_LIST_ENTRY *head = (const KS_LIST_ENTRY *)(ldr + 0x10u);
            const KS_LIST_ENTRY *cur = head->Flink;
            int hops = 0;
            while (cur && cur != head && hops++ < 512 && cand_cnt < 16u) {
                if (!lt_tguard_readable(cur, sizeof(KS_LDR_ENTRY))) break;
                const KS_LDR_ENTRY *ent = (const KS_LDR_ENTRY *)cur;
                if (ent->DllBase && ent->SizeOfImage > 0 && ent->FullDllName.Buffer && ent->FullDllName.Length > 0 &&
                    lt_tguard_readable(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
                    size_t cch = (size_t)(ent->FullDllName.Length / sizeof(WCHAR));
                    if (cch >= MAX_PATH) cch = MAX_PATH - 1u;
                    WCHAR raw[MAX_PATH], low[MAX_PATH];
                    memcpy(raw, ent->FullDllName.Buffer, cch * sizeof(WCHAR));
                    raw[cch] = L'\0';
                    ks_normalize_lower(raw, low, MAX_PATH);
                    if (ks_is_valid_mc_native_disk_path_l(low) &&
                        !ks_is_windows_system_path_l(low) &&
                        !(g_ks_cfg.s.java_home_l[0] && ks_wstarts_l(low, g_ks_cfg.s.java_home_l)) &&
                        ks_is_in_registered_native_dir_l(low) &&
                        !ks_frozen_has_path_lockfree(low)) {
                        cand_mods[cand_cnt++] = (HMODULE)ent->DllBase;
                    }
                }
                cur = cur->Flink;
            }
        }
    }
    for (uint32_t i = 0; i < cand_cnt; ++i) {
        ks_admit_loaded_mc_native_module(cand_mods[i]);
    }
#endif
}

static void ks_refresh_trusted_pe_from_peb(void) {
    AcquireSRWLockExclusive(&g_ks_pe_cache_lock);
    lt_ks_ro_write_enter();
    DWORD oldp = 0;
    lt_vm_protect(&g_ks_pe_page, sizeof(g_ks_pe_page), PAGE_READWRITE, &oldp);
    LONG cnt = 0;
#if defined(_M_X64) || defined(__x86_64__)
    uintptr_t peb = (uintptr_t)__readgsqword(0x60u);
    if (peb && lt_tguard_readable((const void *)(peb + 0x18u), 8)) {
        uintptr_t ldr = *(const uintptr_t *)(peb + 0x18u);
        if (ldr && lt_tguard_readable((const void *)(ldr + 0x10u), sizeof(KS_LIST_ENTRY))) {
            const KS_LIST_ENTRY *head = (const KS_LIST_ENTRY *)(ldr + 0x10u);
            const KS_LIST_ENTRY *cur = head->Flink;
            int hops = 0;
            while (cur && cur != head && hops++ < 512 && cnt < KS_MAX_TRUSTED_PES) {
                if (!lt_tguard_readable(cur, sizeof(KS_LDR_ENTRY))) break;
                const KS_LDR_ENTRY *ent = (const KS_LDR_ENTRY *)cur;
                if (ent->DllBase && ent->SizeOfImage > 0 && ent->FullDllName.Buffer && ent->FullDllName.Length > 0 &&
                    lt_tguard_readable(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
                    if (ks_is_trusted_peb_module_path(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
                        uintptr_t b = (uintptr_t)ent->DllBase;
                        uintptr_t e = b + (uintptr_t)ent->SizeOfImage;
                        if (e > b) {
                            g_ks_pe_page.s.ranges[cnt].base = b;
                            g_ks_pe_page.s.ranges[cnt].end = e;
                            cnt++;
                        }
                    }
                }
                cur = cur->Flink;
            }
        }
    }
#endif

    for (LONG i = 1; i < cnt; ++i) {
        uintptr_t kb = g_ks_pe_page.s.ranges[i].base;
        uintptr_t ke = g_ks_pe_page.s.ranges[i].end;
        LONG j = i - 1;
        while (j >= 0 && g_ks_pe_page.s.ranges[j].base > kb) {
            g_ks_pe_page.s.ranges[j + 1] = g_ks_pe_page.s.ranges[j];
            j--;
        }
        g_ks_pe_page.s.ranges[j + 1].base = kb;
        g_ks_pe_page.s.ranges[j + 1].end = ke;
    }
    g_ks_pe_page.s.count = cnt;
    MemoryBarrier();
    DWORD tmp = 0;
    lt_vm_protect(&g_ks_pe_page, sizeof(g_ks_pe_page), PAGE_READONLY, &tmp);
    lt_ks_ro_write_leave();
    ReleaseSRWLockExclusive(&g_ks_pe_cache_lock);
}

static int ks_is_peb_trusted_addr_lockfree(uintptr_t addr) {
    if (addr < 0x10000ULL) return 0;
    LONG cnt = __atomic_load_n(&g_ks_pe_page.s.count, __ATOMIC_ACQUIRE);
    if (cnt <= 0) return 0;
    if (cnt > KS_MAX_TRUSTED_PES) cnt = KS_MAX_TRUSTED_PES;
    LONG lo = 0, hi = cnt - 1;
    while (lo <= hi) {
        LONG mid = lo + ((hi - lo) >> 1);
        uintptr_t b = g_ks_pe_page.s.ranges[mid].base;
        if (addr < b) {
            hi = mid - 1;
        } else if (addr >= g_ks_pe_page.s.ranges[mid].end) {
            lo = mid + 1;
        } else {
            return 1;
        }
    }
    return 0;
}


static int ks_is_live_peb_trusted_addr_lockfree(uintptr_t addr) {
    if (addr < 0x10000ULL) return 0;
#if defined(_M_X64) || defined(__x86_64__)
    uintptr_t peb = (uintptr_t)__readgsqword(0x60u);
    if (!peb || !lt_tguard_readable((const void *)(peb + 0x18u), 8)) return 0;
    uintptr_t ldr = *(const uintptr_t *)(peb + 0x18u);
    if (!ldr || !lt_tguard_readable((const void *)(ldr + 0x10u), sizeof(KS_LIST_ENTRY))) return 0;
    const KS_LIST_ENTRY *head = (const KS_LIST_ENTRY *)(ldr + 0x10u);
    const KS_LIST_ENTRY *cur = head->Flink;
    int hops = 0;
    while (cur && cur != head && hops++ < 512) {
        if (!lt_tguard_readable(cur, sizeof(KS_LDR_ENTRY))) break;
        const KS_LDR_ENTRY *ent = (const KS_LDR_ENTRY *)cur;
        if (ent->DllBase && ent->SizeOfImage > 0) {
            uintptr_t b = (uintptr_t)ent->DllBase;
            uintptr_t e = b + (uintptr_t)ent->SizeOfImage;
            if (e > b && addr >= b && addr < e) {
                if (ent->FullDllName.Buffer && ent->FullDllName.Length > 0 &&
                    lt_tguard_readable(ent->FullDllName.Buffer, ent->FullDllName.Length) &&
                    ks_is_trusted_peb_module_path(ent->FullDllName.Buffer, ent->FullDllName.Length)) {
                    InterlockedExchange(&g_ks_need_pe_refresh, 1);
                    return 1;
                }
                return 0;
            }
        }
        cur = cur->Flink;
    }
#endif
    return 0;
}



static int ks_is_valid_call_site(uintptr_t ret_addr) {
    if (ret_addr < 0x10008ULL) return 0;
    uint8_t b[8];
    SIZE_T got = 0;
    if (!lt_vm_read_self((const void *)(ret_addr - 8u), b, 8u, &got) || got != 8u) {
        return 0;
    }

    if (b[3] == 0xE8u) return 1;

    if (b[2] == 0xFFu && b[3] == 0x15u) return 1;

    if (b[6] == 0xFFu && (b[7] & 0xF8u) == 0xD0u) return 1;

    if (b[6] == 0xFFu && (b[7] & 0xF8u) == 0x10u && b[7] != 0x14u && b[7] != 0x15u) return 1;

    if (b[5] == 0xFFu && b[6] == 0x14u && (b[7] & 0x07u) != 0x05u) return 1;

    if (b[1] == 0xFFu && b[2] == 0x14u && (b[3] & 0x07u) == 0x05u) return 1;

    if (b[5] == 0xFFu && (b[6] & 0xF8u) == 0x50u && b[6] != 0x54u) return 1;

    if (b[4] == 0xFFu && b[5] == 0x54u) return 1;

    if (b[2] == 0xFFu && (b[3] & 0xF8u) == 0x90u && b[3] != 0x94u) return 1;

    if (b[1] == 0xFFu && b[2] == 0x94u) return 1;
    return 0;
}


static int lt_is_non_disk_object_path_l(const WCHAR *low) {
    if (!low || !low[0]) return 1;
    if (ks_wstarts_l(low, L"\\device\\namedpipe\\") ||
        ks_wstarts_l(low, L"\\\\.\\pipe\\") ||
        ks_wstarts_l(low, L"\\device\\nsi") ||
        ks_wstarts_l(low, L"\\??\\nsi") ||
        ks_wstarts_l(low, L"\\device\\afd") ||
        ks_wstarts_l(low, L"\\device\\tcp") ||
        ks_wstarts_l(low, L"\\device\\udp") ||
        ks_wstarts_l(low, L"\\device\\rawip") ||
        ks_wstarts_l(low, L"\\device\\con") ||
        ks_wstarts_l(low, L"\\device\\null") ||
        ks_wstarts_l(low, L"\\device\\ksecdd") ||
        ks_wstarts_l(low, L"\\device\\cng") ||
        ks_wstarts_l(low, L"\\device\\mountpointmanager") ||
        (ks_wstarts_l(low, L"\\\\.\\physicaldrive") == 0 && ks_wstarts_l(low, L"\\\\.\\harddisk") == 0 && ks_wstarts_l(low, L"\\\\.\\"))) {
        return 1;
    }
    return 0;
}

static void lt_strip_ntfs_suffix_inplace(WCHAR *low) {
    if (!low) return;
    size_t len = wcslen(low);
    while (len > 0 && (low[len - 1] == L'.' || low[len - 1] == L' ')) {
        low[--len] = L'\0';
    }

    WCHAR *start = low;
    if (start[0] >= L'a' && start[0] <= L'z' && start[1] == L':') start += 2;
    WCHAR *ads = wcschr(start, L':');
    if (ads) *ads = L'\0';
    len = wcslen(low);
    while (len > 0 && (low[len - 1] == L'.' || low[len - 1] == L' ')) {
        low[--len] = L'\0';
    }
}

static int lt_has_dangerous_write_ext_l(const WCHAR *low) {
    if (!low || !low[0]) return 0;
    size_t n = wcslen(low);
    static const WCHAR *const kExts[] = {
        L".dll", L".exe", L".sys", L".drv", L".ocx", L".cpl", L".scr",
        L".bat", L".cmd", L".ps1", L".vbs", L".vbe", L".js", L".jse",
        L".wsf", L".wsh", L".msi", L".msp", L".hta", L".com", NULL
    };
    for (size_t i = 0; kExts[i]; ++i) {
        size_t el = wcslen(kExts[i]);
        if (n >= el && wcscmp(low + n - el, kExts[i]) == 0) return 1;
    }
    return 0;
}

static int lt_is_protected_bin_disk_path_l(const WCHAR *low) {
    if (!low || !low[0]) return 0;
    if (g_ks_cfg.s.self_path_l[0] && wcscmp(low, g_ks_cfg.s.self_path_l) == 0) return 1;
    if (g_ks_cfg.s.jvm_path_l[0] && wcscmp(low, g_ks_cfg.s.jvm_path_l) == 0) return 1;
    if (g_ks_cfg.s.agent_path_l[0] && wcscmp(low, g_ks_cfg.s.agent_path_l) == 0) return 1;
    const WCHAR *base = wcsrchr(low, L'\\');
    base = base ? (base + 1) : low;
    if (wcscmp(base, L"transcen-vitals.dll") == 0 ||
        wcscmp(base, L"kanadeshield.dll") == 0 ||
        wcscmp(base, L"kanadeagent.dll") == 0 ||
        wcscmp(base, L"lt_kill_old.dll") == 0) {
        return 1;
    }
    return 0;
}

static int lt_check_protected_bin_open_deny(const WCHAR *raw_w, USHORT raw_chars,
                                            ACCESS_MASK desired, ULONG create_opts, ULONG create_disp,
                                            int is_foreign_caller) {
    if (is_foreign_caller && (create_opts & FILE_OPEN_BY_FILE_ID) != 0) return 1;
    if (!raw_w || raw_chars == 0) return 0;
    size_t cch = raw_chars < MAX_PATH ? (size_t)raw_chars : (size_t)(MAX_PATH - 1);
    WCHAR tmp[MAX_PATH], low[MAX_PATH];
    memcpy(tmp, raw_w, cch * sizeof(WCHAR));
    tmp[cch] = L'\0';
    ks_normalize_lower(tmp, low, MAX_PATH);
    if (lt_is_non_disk_object_path_l(low)) return 0;
    int has_raw_ads = 0;
    {
        const WCHAR *s = low;
        if (s[0] >= L'a' && s[0] <= L'z' && s[1] == L':') s += 2;
        const WCHAR *ads = wcschr(s, L':');
        if (ads && wcscmp(ads, L"::$data") != 0) has_raw_ads = 1;
    }
    lt_strip_ntfs_suffix_inplace(low);

    int is_write_intent =
        ((desired & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA |
                     FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES | DELETE | WRITE_DAC | WRITE_OWNER)) != 0)
        || ((create_opts & FILE_DELETE_ON_CLOSE) != 0)
        || (create_disp == FILE_SUPERSEDE || create_disp == FILE_CREATE ||
            create_disp == FILE_OVERWRITE || create_disp == FILE_OVERWRITE_IF);

    if (lt_is_protected_bin_disk_path_l(low) && (is_foreign_caller || is_write_intent)) {
        return 1;
    }
    if (!is_write_intent) return 0;

    if (is_foreign_caller) {
        return 1;
    }
    if (lt_has_dangerous_write_ext_l(low)) {
        if (has_raw_ads || ks_has_path_traversal_or_ads_l(low) ||
            wcsstr(low, L"\\mods\\") != NULL ||
            wcsstr(low, L"\\coremods\\") != NULL) {
            return 1;
        }
        const WCHAR *base = wcsrchr(low, L'\\');
        base = base ? (base + 1) : low;
        if (ks_is_allowed_mc_native_basename_ex_l(base, 1, NULL)) {
            return 0;
        }
        return 1;
    }
    return 0;
}

static void ks_register_own_agent_path(const WCHAR *raw_path) {
    if (!raw_path || !raw_path[0]) return;
    ks_ro_begin_write();
    ks_normalize_lower(raw_path, g_ks_cfg.s.agent_path_l, MAX_PATH);
    if (!g_ks_cfg.s.self_path_l[0]) {
        ks_normalize_lower(raw_path, g_ks_cfg.s.self_path_l, MAX_PATH);
    }
    ks_ro_end_write();
}

static void ks_enable_post_restart_lockdown(void) {
    if (__atomic_load_n(&g_ks_ro.cfg.post_restart_lockdown, __ATOMIC_ACQUIRE) == 1) return;
    ks_ro_begin_write();
    InterlockedExchange(&g_ks_ro.cfg.post_restart_lockdown, 1);
    ks_ro_end_write();
}

static void ks_check_cmdline_old_pid_lockdown(void) {
    if (InterlockedCompareExchange(&g_agent_loaded_via_agentpath, 0, 0) != 0) {
        ks_enable_post_restart_lockdown();
    }
}

static void lt_reap_old_pid_direct(DWORD oldPid) {
    if (oldPid == 0 || oldPid == GetCurrentProcessId()) return;

    lt_enter_own();
    HANDLE hOld = lt_vm_open_process(PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, oldPid);
    if (!hOld) hOld = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, oldPid);
    if (hOld) {
        for (int attempt = 0; attempt < 8; ++attempt) {
            if (WaitForSingleObject(hOld, 0) != WAIT_TIMEOUT) break;
            lt_vm_terminate_process(hOld, (LONG)0x4B414E41u);
            TerminateProcess(hOld, 0x4B414E41u);
            if (WaitForSingleObject(hOld, 100) != WAIT_TIMEOUT) break;
        }
        CloseHandle(hOld);
    }
    lt_leave_own();
}

static void lt_reap_old_kanade_jvm(void) {
    DWORD oldPid = (DWORD)InterlockedCompareExchange((volatile LONG *)&g_agent_old_pid_val, 0, 0);
    if (oldPid != 0 && oldPid != GetCurrentProcessId()) {
        lt_reap_old_pid_direct(oldPid);
    }
}


static void ks_register_hooked_nt_stub(void *fn) {
    if (!fn || !g_ks_ro.cfg.ntdll_base) return;
    uintptr_t a = (uintptr_t)fn;
    if (a < g_ks_ro.cfg.ntdll_base || a >= g_ks_ro.cfg.ntdll_end) return;
    if (!lt_tguard_readable(fn, 32u)) return;
    const uint8_t *p = (const uint8_t *)fn;
    uintptr_t ret_rip = 0;
    for (size_t off = 0; off + 2u <= 32u; ++off) {
        if (p[off] == 0x0Fu && p[off + 1u] == 0x05u) {
            ret_rip = a + off + 2u;
            break;
        }
    }
    if (!ret_rip) return;
    ks_ro_begin_write();
    uint32_t idx = g_ks_ro.cfg.hooked_stub_count;
    if (idx < KS_MAX_HOOKED_STUBS) {
        g_ks_cfg.s.hooked_stubs[idx].stub_start = a;
        g_ks_cfg.s.hooked_stubs[idx].stub_end = a + 32u;
        g_ks_cfg.s.hooked_stubs[idx].ret_rip = ret_rip;
        g_ks_ro.cfg.hooked_stub_count = idx + 1u;
    }
    uintptr_t slot = (ret_rip - g_ks_ro.cfg.ntdll_base) >> 5;
    if (slot < KS_NTDLL_BITMAP_BITS) {
        g_ks_ro.cfg.hooked_stub_bitmap[slot >> 3] |= (uint8_t)(1u << (slot & 7u));
    }
    ks_ro_end_write();
}


static void lt_scrub_prehooked_ntdll_exports(HMODULE hNt) {
    if (!hNt) return;
    HANDLE hf = INVALID_HANDLE_VALUE;
    WCHAR path[MAX_PATH];
    if (GetSystemDirectoryW(path, MAX_PATH) == 0) return;
    size_t l = wcslen(path);
    if (l + 12u >= MAX_PATH) return;
    wcscpy(path + l, L"\\ntdll.dll");
    hf = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                     NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return;
    HANDLE hSec = CreateFileMappingW(hf, NULL, PAGE_READONLY | SEC_IMAGE, 0, 0, NULL);
    if (!hSec) { CloseHandle(hf); return; }
    const uint8_t *cleanBase = (const uint8_t *)MapViewOfFile(hSec, FILE_MAP_READ, 0, 0, 0);
    if (!cleanBase) { CloseHandle(hSec); CloseHandle(hf); return; }

    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)hNt;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)((const uint8_t *)hNt + dos->e_lfanew);
    if (dos->e_magic == IMAGE_DOS_SIGNATURE && nt->Signature == IMAGE_NT_SIGNATURE) {
        DWORD expRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
        DWORD expSz = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size;
        if (expRva && expSz) {
            const IMAGE_EXPORT_DIRECTORY *ed = (const IMAGE_EXPORT_DIRECTORY *)((const uint8_t *)hNt + expRva);
            const DWORD *names = (const DWORD *)((const uint8_t *)hNt + ed->AddressOfNames);
            const WORD *ords = (const WORD *)((const uint8_t *)hNt + ed->AddressOfNameOrdinals);
            const DWORD *funcs = (const DWORD *)((const uint8_t *)hNt + ed->AddressOfFunctions);
            for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
                const char *fn = (const char *)((const uint8_t *)hNt + names[i]);
                if (!fn) continue;
                if (!( (fn[0] == 'N' && fn[1] == 't') || (fn[0] == 'Z' && fn[1] == 'w') ||
                       (fn[0] == 'L' && fn[1] == 'd' && fn[2] == 'r') ||
                       (fn[0] == 'R' && fn[1] == 't' && fn[2] == 'l') )) continue;
                DWORD rva = funcs[ords[i]];
                if (rva == 0 || (rva >= expRva && rva < expRva + expSz)) continue;
                uint8_t *livePtr = (uint8_t *)hNt + rva;
                const uint8_t *cleanPtr = cleanBase + rva;
                if (!lt_tguard_readable(livePtr, 16) || !lt_tguard_readable(cleanPtr, 16)) continue;
                if (memcmp(livePtr, cleanPtr, 16) != 0) {
                    DWORD oldp = 0, tmp = 0;
                    if (lt_vm_protect(livePtr, 32u, PAGE_EXECUTE_READWRITE, &oldp)) {
                        memcpy(livePtr, cleanPtr, 24u);
                        lt_vm_protect(livePtr, 32u, oldp, &tmp);
                        FlushInstructionCache(GetCurrentProcess(), livePtr, 32u);
                    }
                }
            }
        }
    }
    UnmapViewOfFile(cleanBase);
    CloseHandle(hSec);
    CloseHandle(hf);
}


static void ks_patch_fastfail_range(uintptr_t base, size_t func_start_rva, size_t func_end_rva, size_t img_size) {
    if (func_end_rva <= func_start_rva || func_end_rva > img_size) return;
    if (g_ks_cfg.s.exe_ff_patch_count >= KS_MAX_EXE_FF_SITES) return;

    size_t fn_len = func_end_rva - func_start_rva;
    size_t probe_len = (func_end_rva + 16u <= img_size) ? (fn_len + 16u) : fn_len;
    if (!lt_tguard_readable((const void *)(base + func_start_rva), probe_len)) return;
    size_t pos = func_start_rva;
    while (pos + 2u <= func_end_rva) {
        const uint8_t *p = (const uint8_t *)(base + pos);
        hde64s hs;
        memset(&hs, 0, sizeof(hs));
        unsigned il = hde64_disasm(p, &hs);
        if (il == 0 || (hs.flags & F_ERROR)) { pos++; continue; }
        if (il == 2u && p[0] == 0xCDu && p[1] == 0x29u) {
            if (g_ks_cfg.s.exe_ff_patch_count >= KS_MAX_EXE_FF_SITES) return;
            DWORD oldp = 0, tmp = 0;
            uint8_t *wp = (uint8_t *)(base + pos);
            uint32_t recSlot = KS_MAX_EXE_FF_SITES;
            ks_ro_begin_write();
            if (g_ks_cfg.s.exe_ff_patch_count < KS_MAX_EXE_FF_SITES) {
                recSlot = g_ks_cfg.s.exe_ff_patch_count++;
                g_ks_cfg.s.exe_ff_sites[recSlot].site_va = (uintptr_t)wp;
                g_ks_cfg.s.exe_ff_sites[recSlot].orig0 = wp[0];
                g_ks_cfg.s.exe_ff_sites[recSlot].orig1 = wp[1];
            }
            ks_ro_end_write();
            if (recSlot < KS_MAX_EXE_FF_SITES) {
                if (lt_vm_protect(wp, 2u, PAGE_EXECUTE_READWRITE, &oldp)) {
                    wp[0] = 0x0Fu;
                    wp[1] = 0x0Bu;
                    lt_vm_protect(wp, 2u, oldp, &tmp);
                    FlushInstructionCache(GetCurrentProcess(), wp, 2u);
                }
            }
        }
        pos += il;
    }
}

static void ks_patch_module_fastfail(HMODULE hMod) {
    if (!hMod) return;
    uintptr_t base = (uintptr_t)hMod;
    if (g_ks_ro.cfg.self_base && base >= g_ks_ro.cfg.self_base && base < g_ks_ro.cfg.self_end) return;
    if (!lt_tguard_readable((const void *)base, sizeof(IMAGE_DOS_HEADER))) return;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew >= 0x1000) return;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + (size_t)dos->e_lfanew);
    if (!lt_tguard_readable(nt, sizeof(*nt)) || nt->Signature != IMAGE_NT_SIGNATURE) return;
    size_t imgSize = (size_t)nt->OptionalHeader.SizeOfImage;
    DWORD pdataRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress;
    DWORD pdataSz = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;
    if (pdataRva && pdataSz >= 12u && pdataRva + pdataSz <= imgSize
            && lt_tguard_readable((const void *)(base + pdataRva), pdataSz)) {
        const IMAGE_RUNTIME_FUNCTION_ENTRY *rf = (const IMAGE_RUNTIME_FUNCTION_ENTRY *)(base + pdataRva);
        size_t count = (size_t)pdataSz / sizeof(IMAGE_RUNTIME_FUNCTION_ENTRY);
        for (size_t i = 0; i < count; ++i) {
            if (g_ks_cfg.s.exe_ff_patch_count >= KS_MAX_EXE_FF_SITES) break;
            if (rf[i].BeginAddress < rf[i].EndAddress && rf[i].EndAddress <= imgSize) {
                ks_patch_fastfail_range(base, (size_t)rf[i].BeginAddress, (size_t)rf[i].EndAddress, imgSize);
            }
        }
    }
}

static void lt_patch_all_fastfail(void) {
    static const WCHAR *const kTargets[] = {
        NULL, L"ntdll.dll", L"kernelbase.dll", L"kernel32.dll",
        L"ucrtbase.dll", L"msvcrt.dll", L"msvcp140.dll", L"vcruntime140.dll",
        L"jvm.dll", L"java.dll", NULL
    };
    ks_patch_module_fastfail(GetModuleHandleW(NULL));
    for (size_t i = 1; kTargets[i] != NULL; ++i) {
        HMODULE h = GetModuleHandleW(kTargets[i]);
        if (h) ks_patch_module_fastfail(h);
    }
}

static int ks_is_patched_ff_site(uintptr_t rip) {
    uint32_t cnt = g_ks_cfg.s.exe_ff_patch_count;
    if (cnt > KS_MAX_EXE_FF_SITES) cnt = KS_MAX_EXE_FF_SITES;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (g_ks_cfg.s.exe_ff_sites[i].site_va == rip) return 1;
    }
    return 0;
}

static int ks_unwind_one_frame_x64(PCONTEXT ctx) {
#if defined(_M_X64) || defined(__x86_64__)
    if (!ctx) return 0;
    DWORD64 imgBase = 0;
    PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(ctx->Rip, &imgBase, NULL);
    if (rf) {
        PVOID handlerData = NULL;
        DWORD64 establisherFrame = 0;
        RtlVirtualUnwind(0 , imgBase, ctx->Rip, rf, ctx,
                         &handlerData, &establisherFrame, NULL);
        if (ctx->Rip >= 0x10000ULL) {
            ctx->Rax = 0;
            return 1;
        }
    } else if (ctx->Rsp >= 0x10000ULL) {
        DWORD64 retAddr = 0;
        SIZE_T got = 0;
        if (lt_vm_read_self((const void *)(uintptr_t)ctx->Rsp, &retAddr, sizeof(retAddr), &got)
                && got == sizeof(retAddr) && retAddr >= 0x10000ULL) {
            ctx->Rip = retAddr;
            ctx->Rsp += 8ULL;
            ctx->Rax = 0;
            return 1;
        }
    }
#else
    (void)ctx;
#endif
    return 0;
}

static LONG CALLBACK lt_exe_fastfail_veh(PEXCEPTION_POINTERS ep) {
    if (!ep || !ep->ExceptionRecord || !ep->ContextRecord) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    uintptr_t rip = (uintptr_t)ep->ContextRecord->Rip;

    if (code == 0xC0000409u) {
        uintptr_t sb = g_ks_ro.cfg.self_base;
        uintptr_t se = g_ks_ro.cfg.self_end;

        if (sb && rip >= sb && rip < se && g_self_fastfail_armed != 0ULL) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        InterlockedIncrement64(&g_ks_fastfail_blocked_count);
        ks_enqueue_async_log(0u, rip, (uintptr_t)ep->ContextRecord->Rcx, code, "KS_FF_VEH_CATCH_0409");
        if (!lt_is_protected_tid(GetCurrentThreadId())) {
            ep->ContextRecord->Rsp = (DWORD64)ks_alloc_emerg_rsp();
            ep->ContextRecord->Rip = (DWORD64)(uintptr_t)&lt_fastfail_park_stub_ex;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        if (ks_unwind_one_frame_x64(ep->ContextRecord)) {
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }

    if (code == 0xC000001Du && ks_is_patched_ff_site(rip)) {
        InterlockedIncrement64(&g_ks_fastfail_blocked_count);
        ks_enqueue_async_log(0u, rip, 0, code, "KS_FF_PATCHED_SITE_CATCH");
        if (!lt_is_protected_tid(GetCurrentThreadId())) {
            ep->ContextRecord->Rsp = (DWORD64)ks_alloc_emerg_rsp();
            ep->ContextRecord->Rip = (DWORD64)(uintptr_t)&lt_fastfail_park_stub_ex;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        if (ks_unwind_one_frame_x64(ep->ContextRecord)) {
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void ks_install_fastfail_veh(void) {
    if (!g_ks_cfg.s.veh_handle) {
        PVOID h = AddVectoredExceptionHandler(1u, lt_exe_fastfail_veh);
        if (h) {
            ks_ro_begin_write();
            g_ks_cfg.s.veh_handle = h;
            ks_ro_end_write();
            lt_register_own_veh_handle(h);
        }
    }
}


__attribute__((used)) uintptr_t lt_ic_slow_path(uintptr_t ret_rip, uintptr_t orig_rsp, uintptr_t ret_rax, uintptr_t *out_new_rsp) {
    (void)ret_rax;

    if (lt_is_extra_protected_range((const void *)ret_rip, 1u) ||
        lt_vm_is_ssn_page((const void *)ret_rip, 1u)) {
        return 0;
    }
    for (uint32_t i = 0; i < KS_MAX_STUB_RANGES; ++i) {
        uintptr_t lo = g_ks_ro.cfg.stub_ranges[i][0];
        uintptr_t hi = g_ks_ro.cfg.stub_ranges[i][1];
        if (lo && ret_rip >= lo && ret_rip < hi) return 0;
    }


    if (ks_is_tid_in_ldr(GetCurrentThreadId())) {
        if ((g_ks_ro.cfg.ntdll_base && ret_rip >= g_ks_ro.cfg.ntdll_base && ret_rip < g_ks_ro.cfg.ntdll_end) ||
            (g_ks_ro.cfg.win32u_base && ret_rip >= g_ks_ro.cfg.win32u_base && ret_rip < g_ks_ro.cfg.win32u_end) ||
            ks_is_peb_trusted_addr_lockfree(ret_rip)) {
            return 0;
        }
    }



    {
        int in_ntdll = (g_ks_ro.cfg.ntdll_base && ret_rip >= g_ks_ro.cfg.ntdll_base && ret_rip < g_ks_ro.cfg.ntdll_end);
        int in_win32u = (g_ks_ro.cfg.win32u_base && ret_rip >= g_ks_ro.cfg.win32u_base && ret_rip < g_ks_ro.cfg.win32u_end);
        if (in_ntdll || in_win32u) {
            if (ret_rip >= 0x10002ULL) {
                uint8_t prev2[2] = { 0, 0 };
                SIZE_T got2 = 0;
                if (!lt_vm_read_self((const void *)(ret_rip - 2u), prev2, 2u, &got2) || got2 != 2u) {
                    return 0;
                }
                if (!((prev2[0] == 0x0Fu && prev2[1] == 0x05u) || (prev2[0] == 0xCDu && prev2[1] == 0x2Eu))) {
                    return 0;
                }
            }
            int matched = 0;
            if (in_ntdll) {
                uint32_t cnt = g_ks_ro.cfg.hooked_stub_count;
                if (cnt > KS_MAX_HOOKED_STUBS) cnt = KS_MAX_HOOKED_STUBS;
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (ret_rip >= g_ks_cfg.s.hooked_stubs[i].stub_start &&
                        ret_rip < g_ks_cfg.s.hooked_stubs[i].stub_end) {
                        matched = 1;
                        break;
                    }
                }
            }


            uintptr_t caller_ret = 0;
            SIZE_T got = 0;
            if (orig_rsp >= 0x10000ULL && lt_vm_read_self((const void *)orig_rsp, &caller_ret, sizeof(caller_ret), &got) && got == sizeof(caller_ret)) {

                if ((g_ks_ro.cfg.self_base && caller_ret >= g_ks_ro.cfg.self_base && caller_ret < g_ks_ro.cfg.self_end) ||
                    MH_IsProtectedRange((const void *)caller_ret, 8u) ||
                    lt_is_extra_protected_range((const void *)caller_ret, 1u)) {
                    return 0;
                }
                int trusted_caller =
                    (g_ks_ro.cfg.ntdll_base && caller_ret >= g_ks_ro.cfg.ntdll_base && caller_ret < g_ks_ro.cfg.ntdll_end) ||
                    (g_ks_ro.cfg.kernelbase_base && caller_ret >= g_ks_ro.cfg.kernelbase_base && caller_ret < g_ks_ro.cfg.kernelbase_end) ||
                    (g_ks_ro.cfg.kernel32_base && caller_ret >= g_ks_ro.cfg.kernel32_base && caller_ret < g_ks_ro.cfg.kernel32_end) ||
                    (g_ks_ro.cfg.win32u_base && caller_ret >= g_ks_ro.cfg.win32u_base && caller_ret < g_ks_ro.cfg.win32u_end) ||
                    (g_ks_ro.cfg.jvm_base && caller_ret >= g_ks_ro.cfg.jvm_base && caller_ret < g_ks_ro.cfg.jvm_end) ||
                    ks_is_peb_trusted_addr_lockfree(caller_ret) ||
                    ks_is_live_peb_trusted_addr_lockfree(caller_ret);

                if (trusted_caller) {
                    if (ks_is_valid_call_site(caller_ret)) {
                        return 0;
                    }

                    InterlockedIncrement64(&g_ks_ic_blocked_count);
                    ks_enqueue_syscall_event(ret_rip, caller_ret, ret_rax, 4u);
                    ks_enqueue_async_log(2u, ret_rip, caller_ret, 4u, "IC_SPOOFED_CALLSTACK_SYSCALL");
                    if (!lt_is_protected_tid(GetCurrentThreadId()) && out_new_rsp) {
                        *out_new_rsp = ks_alloc_emerg_rsp();
                        return (uintptr_t)&lt_fastfail_park_stub_ex;
                    }
                    return 0;
                }

                uint32_t reason = matched ? 2u : 3u;
                InterlockedIncrement64(&g_ks_ic_blocked_count);
                ks_enqueue_syscall_event(ret_rip, caller_ret, ret_rax, reason);
                ks_enqueue_async_log(2u, ret_rip, caller_ret, reason,
                                     matched ? "IC_HOOKED_STUB_BYPASS" : "IC_FOREIGN_INDIRECT_SYSCALL");
                if (!lt_is_protected_tid(GetCurrentThreadId()) && out_new_rsp) {
                    *out_new_rsp = ks_alloc_emerg_rsp();
                    return (uintptr_t)&lt_fastfail_park_stub_ex;
                }
            }
            return 0;
        }
    }




    if (ret_rip >= 0x10002ULL) {
        uint8_t prev2[2] = { 0, 0 };
        SIZE_T got2 = 0;
        if (!lt_vm_read_self((const void *)(ret_rip - 2u), prev2, 2u, &got2) || got2 != 2u) {
            return 0;
        }
        if (!((prev2[0] == 0x0Fu && prev2[1] == 0x05u) || (prev2[0] == 0xCDu && prev2[1] == 0x2Eu))) {
            return 0;
        }
    }
    if (ks_is_peb_trusted_addr_lockfree(ret_rip) || ks_is_live_peb_trusted_addr_lockfree(ret_rip)
            || lt_is_extra_protected_range((const void *)ret_rip, 1u)) return 0;
    InterlockedExchange(&g_ks_need_pe_refresh, 1);


    InterlockedIncrement64(&g_ks_ic_blocked_count);
    uintptr_t caller_ret = 0;
    SIZE_T got = 0;
    if (orig_rsp >= 0x10000ULL) lt_vm_read_self((const void *)orig_rsp, &caller_ret, sizeof(caller_ret), &got);
    ks_enqueue_syscall_event(ret_rip, caller_ret, ret_rax, 1u);
    ks_enqueue_async_log(2u, ret_rip, caller_ret, 1u, "IC_FOREIGN_DIRECT_SYSCALL");
    if (!lt_is_protected_tid(GetCurrentThreadId()) && out_new_rsp) {
        *out_new_rsp = ks_alloc_emerg_rsp();
        return (uintptr_t)&lt_fastfail_park_stub_ex;
    }
    return 0;
}

#if defined(_M_X64) || defined(__x86_64__)
void lt_ic_trampoline(void);
__asm__(
".text\n"
".p2align 4\n"
"lt_ic_trampoline:\n"
"    pushq %r10\n"
"    pushq %rax\n"
"    pushq %rcx\n"
"    pushfq\n"
"    cmpl $0, g_ks_ro+8(%rip)\n"
"    je .Lks_ic_fast_exit\n"
"    movl g_ks_ro+0x74(%rip), %ecx\n"
"    cmpl $1088, %ecx\n"
"    jae .Lks_ic_chk_own\n"
"    cmpl $64, %ecx\n"
"    jae .Lks_ic_busy_exp\n"
"    cmpq $0, %gs:0x1480(,%rcx,8)\n"
"    jne .Lks_ic_fast_exit\n"
"    jmp .Lks_ic_chk_own\n"
".Lks_ic_busy_exp:\n"
"    movq %gs:0x1780, %rax\n"
"    testq %rax, %rax\n"
"    jz .Lks_ic_chk_own\n"
"    subl $64, %ecx\n"
"    cmpq $0, (%rax,%rcx,8)\n"
"    jne .Lks_ic_fast_exit\n"
".Lks_ic_chk_own:\n"
"    movl g_ks_ro+0x70(%rip), %ecx\n"
"    cmpl $1088, %ecx\n"
"    jae .Lks_ic_chk_self\n"
"    cmpl $64, %ecx\n"
"    jae .Lks_ic_own_exp\n"
"    cmpq $0, %gs:0x1480(,%rcx,8)\n"
"    jne .Lks_ic_fast_exit\n"
"    jmp .Lks_ic_chk_self\n"
".Lks_ic_own_exp:\n"
"    movq %gs:0x1780, %rax\n"
"    testq %rax, %rax\n"
"    jz .Lks_ic_chk_self\n"
"    subl $64, %ecx\n"
"    cmpq $0, (%rax,%rcx,8)\n"
"    jne .Lks_ic_fast_exit\n"
".Lks_ic_chk_self:\n"
"    cmpq g_ks_ro+0x30(%rip), %r10\n"
"    jb .Lks_ic_chk_stub0\n"
"    cmpq g_ks_ro+0x38(%rip), %r10\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_chk_stub0:\n"
"    cmpq g_ks_ro+0x78(%rip), %r10\n"
"    jb .Lks_ic_chk_stub1\n"
"    cmpq g_ks_ro+0x80(%rip), %r10\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_chk_stub1:\n"
"    cmpq g_ks_ro+0x88(%rip), %r10\n"
"    jb .Lks_ic_chk_stub2\n"
"    cmpq g_ks_ro+0x90(%rip), %r10\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_chk_stub2:\n"
"    cmpq g_ks_ro+0x98(%rip), %r10\n"
"    jb .Lks_ic_chk_stub3\n"
"    cmpq g_ks_ro+0xA0(%rip), %r10\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_chk_stub3:\n"
"    cmpq g_ks_ro+0xA8(%rip), %r10\n"
"    jb .Lks_ic_chk_ntdll\n"
"    cmpq g_ks_ro+0xB0(%rip), %r10\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_chk_ntdll:\n"
"    cmpq g_ks_ro+0x10(%rip), %r10\n"
"    jb .Lks_ic_chk_win32u\n"
"    cmpq g_ks_ro+0x18(%rip), %r10\n"
"    jae .Lks_ic_chk_win32u\n"
"    movq %r10, %rax\n"
"    subq g_ks_ro+0x10(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jb .Lks_ic_fast_exit\n"
"    cmpw $0x050F, -2(%r10)\n"
"    je .Lks_ic_ntdll_is_sys\n"
"    cmpw $0x2ECD, -2(%r10)\n"
"    jne .Lks_ic_fast_exit\n"
".Lks_ic_ntdll_is_sys:\n"
"    shrq $5, %rax\n"
"    cmpq $131072, %rax\n"
"    jae .Lks_ic_chk_caller_fast\n"
"    movq %rax, %rcx\n"
"    shrq $3, %rcx\n"
"    andl $7, %eax\n"
"    pushq %r11\n"
"    leaq g_ks_ro+0x100(%rip), %r11\n"
"    movzbl (%r11,%rcx,1), %ecx\n"
"    popq %r11\n"
"    btl %eax, %ecx\n"
"    jc .Lks_ic_slow\n"
".Lks_ic_chk_caller_fast:\n"
"    movq 32(%rsp), %rcx\n"
"    cmpq g_ks_ro+0x30(%rip), %rcx\n"
"    jb .Lks_ic_cf_ntdll\n"
"    cmpq g_ks_ro+0x38(%rip), %rcx\n"
"    jb .Lks_ic_fast_exit\n"
".Lks_ic_cf_ntdll:\n"
"    cmpq g_ks_ro+0x10(%rip), %rcx\n"
"    jb .Lks_ic_cf_kb\n"
"    cmpq g_ks_ro+0x18(%rip), %rcx\n"
"    jae .Lks_ic_cf_kb\n"
"    movq %rcx, %rax\n"
"    subq g_ks_ro+0x10(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jae .Lks_ic_cf_chk_call\n"
"    jmp .Lks_ic_slow\n"
".Lks_ic_cf_kb:\n"
"    cmpq g_ks_ro+0x40(%rip), %rcx\n"
"    jb .Lks_ic_cf_k32\n"
"    cmpq g_ks_ro+0x48(%rip), %rcx\n"
"    jae .Lks_ic_cf_k32\n"
"    movq %rcx, %rax\n"
"    subq g_ks_ro+0x40(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jae .Lks_ic_cf_chk_call\n"
"    jmp .Lks_ic_slow\n"
".Lks_ic_cf_k32:\n"
"    cmpq g_ks_ro+0x50(%rip), %rcx\n"
"    jb .Lks_ic_cf_jvm\n"
"    cmpq g_ks_ro+0x58(%rip), %rcx\n"
"    jae .Lks_ic_cf_jvm\n"
"    movq %rcx, %rax\n"
"    subq g_ks_ro+0x50(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jae .Lks_ic_cf_chk_call\n"
"    jmp .Lks_ic_slow\n"
".Lks_ic_cf_jvm:\n"
"    cmpq g_ks_ro+0x60(%rip), %rcx\n"
"    jb .Lks_ic_cf_w32u\n"
"    cmpq g_ks_ro+0x68(%rip), %rcx\n"
"    jae .Lks_ic_cf_w32u\n"
"    movq %rcx, %rax\n"
"    subq g_ks_ro+0x60(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jae .Lks_ic_cf_chk_call\n"
"    jmp .Lks_ic_slow\n"
".Lks_ic_cf_w32u:\n"
"    cmpq g_ks_ro+0x20(%rip), %rcx\n"
"    jb .Lks_ic_slow\n"
"    cmpq g_ks_ro+0x28(%rip), %rcx\n"
"    jae .Lks_ic_slow\n"
"    movq %rcx, %rax\n"
"    subq g_ks_ro+0x20(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jb .Lks_ic_slow\n"
".Lks_ic_cf_chk_call:\n"
"    cmpb $0xE8, -5(%rcx)\n"
"    je .Lks_ic_fast_exit\n"
"    cmpw $0x15FF, -6(%rcx)\n"
"    je .Lks_ic_fast_exit\n"
"    jmp .Lks_ic_slow\n"
".Lks_ic_chk_win32u:\n"
"    cmpq g_ks_ro+0x20(%rip), %r10\n"
"    jb .Lks_ic_slow\n"
"    cmpq g_ks_ro+0x28(%rip), %r10\n"
"    jae .Lks_ic_slow\n"
"    movq %r10, %rax\n"
"    subq g_ks_ro+0x20(%rip), %rax\n"
"    cmpq $0x1000, %rax\n"
"    jb .Lks_ic_fast_exit\n"
"    cmpw $0x050F, -2(%r10)\n"
"    je .Lks_ic_chk_caller_fast\n"
"    cmpw $0x2ECD, -2(%r10)\n"
"    je .Lks_ic_chk_caller_fast\n"
"    jmp .Lks_ic_fast_exit\n"
".Lks_ic_fast_exit:\n"
"    popfq\n"
"    popq %rcx\n"
"    popq %rax\n"
"    popq %r10\n"
"    jmp *%r10\n"
".Lks_ic_slow:\n"
"    /* Stack currently has: rflags(0), rcx(8), rax(16), r10(24), orig_rsp(+32) */\n"
"    movq 16(%rsp), %rax\n"
"    leaq 32(%rsp), %rcx\n"
"    pushq %rdx\n"
"    pushq %r8\n"
"    pushq %r9\n"
"    pushq %r11\n"
"    pushq %rbp\n"
"    movq %rsp, %rbp\n"
"    /* Preserve incoming args & volatile XMM0-XMM5 in 16-byte aligned frame:\n"
"       ret_rip = %r10, orig_rsp = %rcx, ret_rax = %rax */\n"
"    subq $144, %rsp\n"
"    andq $-16, %rsp\n"
"    movdqa %xmm0, 48(%rsp)\n"
"    movdqa %xmm1, 64(%rsp)\n"
"    movdqa %xmm2, 80(%rsp)\n"
"    movdqa %xmm3, 96(%rsp)\n"
"    movdqa %xmm4, 112(%rsp)\n"
"    movdqa %xmm5, 128(%rsp)\n"
"    movq $0, 32(%rsp)\n"
"    /* Set tls_ic_busy = 1 */\n"
"    movl g_ks_ro+0x74(%rip), %r11d\n"
"    cmpl $1088, %r11d\n"
"    jae .Lks_ic_set_busy_skip\n"
"    cmpl $64, %r11d\n"
"    jae .Lks_ic_set_busy_exp\n"
"    movq $1, %gs:0x1480(,%r11,8)\n"
"    jmp .Lks_ic_set_busy_skip\n"
".Lks_ic_set_busy_exp:\n"
"    movq %gs:0x1780, %r11\n"
"    testq %r11, %r11\n"
"    jz .Lks_ic_set_busy_skip\n"
"    pushq %rax\n"
"    movl g_ks_ro+0x74(%rip), %eax\n"
"    subl $64, %eax\n"
"    movq $1, (%r11,%rax,8)\n"
"    popq %rax\n"
".Lks_ic_set_busy_skip:\n"
"    movq %rcx, %rdx\n"
"    movq %r10, %rcx\n"
"    movq %rax, %r8\n"
"    leaq 32(%rsp), %r9\n"
"    call lt_ic_slow_path\n"
"    /* Clear tls_ic_busy = 0 */\n"
"    movl g_ks_ro+0x74(%rip), %r11d\n"
"    cmpl $1088, %r11d\n"
"    jae .Lks_ic_clr_busy_skip\n"
"    cmpl $64, %r11d\n"
"    jae .Lks_ic_clr_busy_exp\n"
"    movq $0, %gs:0x1480(,%r11,8)\n"
"    jmp .Lks_ic_clr_busy_skip\n"
".Lks_ic_clr_busy_exp:\n"
"    movq %gs:0x1780, %r11\n"
"    testq %r11, %r11\n"
"    jz .Lks_ic_clr_busy_skip\n"
"    pushq %rax\n"
"    movl g_ks_ro+0x74(%rip), %eax\n"
"    subl $64, %eax\n"
"    movq $0, (%r11,%rax,8)\n"
"    popq %rax\n"
".Lks_ic_clr_busy_skip:\n"
"    testq %rax, %rax\n"
"    jnz .Lks_ic_park_now\n"
"    movdqa 48(%rsp), %xmm0\n"
"    movdqa 64(%rsp), %xmm1\n"
"    movdqa 80(%rsp), %xmm2\n"
"    movdqa 96(%rsp), %xmm3\n"
"    movdqa 112(%rsp), %xmm4\n"
"    movdqa 128(%rsp), %xmm5\n"
"    movq %rbp, %rsp\n"
"    popq %rbp\n"
"    popq %r11\n"
"    popq %r9\n"
"    popq %r8\n"
"    popq %rdx\n"
"    popfq\n"
"    popq %rcx\n"
"    popq %rax\n"
"    popq %r10\n"
"    jmp *%r10\n"
".Lks_ic_park_now:\n"
"    movq 32(%rsp), %rcx\n"
"    movq %rax, %r10\n"
"    movl $0xC0000022, %eax\n"
"    testq %rcx, %rcx\n"
"    jz .Lks_ic_park_keep_rsp\n"
"    movq %rcx, %rsp\n"
".Lks_ic_park_keep_rsp:\n"
"    jmp *%r10\n"
);
#endif

static void ks_populate_module_bounds(HMODULE mod, uintptr_t *out_b, uintptr_t *out_e) {
    *out_b = 0;
    *out_e = 0;
    if (!mod) return;
    uintptr_t b = (uintptr_t)mod;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)b;
    if (!lt_tguard_readable(dos, sizeof(*dos)) || dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(b + (size_t)dos->e_lfanew);
    if (!lt_tguard_readable(nt, sizeof(*nt)) || nt->Signature != IMAGE_NT_SIGNATURE) return;
    *out_b = b;
    *out_e = b + (uintptr_t)nt->OptionalHeader.SizeOfImage;
}

static void ks_sync_ro_bounds_from_tguard(uintptr_t selfBase, size_t selfSize,
                                          HMODULE hNt, HMODULE hK32, HMODULE hKb, HMODULE hJvm) {
    ks_ensure_tls_slots();
    ks_ro_begin_write();
    g_ks_ro.cfg.self_pid = GetCurrentProcessId();
    if (selfBase >= 0x10000ULL && selfSize > 0) {
        g_ks_ro.cfg.self_base = selfBase;
        g_ks_ro.cfg.self_end = selfBase + selfSize;
    }
    ks_populate_module_bounds(hNt, &g_ks_ro.cfg.ntdll_base, &g_ks_ro.cfg.ntdll_end);
    ks_populate_module_bounds(GetModuleHandleW(L"win32u.dll"), &g_ks_ro.cfg.win32u_base, &g_ks_ro.cfg.win32u_end);
    ks_populate_module_bounds(hKb, &g_ks_ro.cfg.kernelbase_base, &g_ks_ro.cfg.kernelbase_end);
    ks_populate_module_bounds(hK32, &g_ks_ro.cfg.kernel32_base, &g_ks_ro.cfg.kernel32_end);
    ks_populate_module_bounds(hJvm, &g_ks_ro.cfg.jvm_base, &g_ks_ro.cfg.jvm_end);
    if (hNt && g_ks_ro.cfg.ssn_set_info_proc < 0) {
        const uint8_t *p = (const uint8_t *)lt_pe_get_export(hNt, "NtSetInformationProcess");
        if (p && lt_tguard_readable(p, 8u) && p[0] == 0x4Cu && p[1] == 0x8Bu && p[2] == 0xD1u && p[3] == 0xB8u) {
            int32_t ssn = (int32_t)((uint32_t)p[4] | ((uint32_t)p[5] << 8));
            if (ssn >= 0 && ssn < 0x1000) g_ks_ro.cfg.ssn_set_info_proc = ssn;
        }
    }
    g_ks_ro.cfg.guard_active = 1;
    ks_ro_end_write();
    ks_seal_ro_pages_register();
}

static LONG ks_sys_nt_set_info_proc(HANDLE proc, ULONG info_class, PVOID info_buf, ULONG info_len) {
#if defined(_M_X64) || defined(__x86_64__)
    int32_t ssn = g_ks_ro.cfg.ssn_set_info_proc;
    if (ssn < 0) return -1;
    register LONG st __asm__("rax");
    register HANDLE r10 __asm__("r10") = proc;
    register ULONG a2 __asm__("rdx") = info_class;
    register PVOID a3 __asm__("r8") = info_buf;
    register ULONG a4 __asm__("r9") = info_len;
    __asm__ volatile(
        "movl %1, %%eax\n\t"
        "syscall\n\t"
        : "=a"(st)
        : "r"(ssn), "r"(r10), "r"(a2), "r"(a3), "r"(a4)
        : "rcx", "r11", "memory"
    );
    return st;
#else
    (void)proc; (void)info_class; (void)info_buf; (void)info_len;
    return -1;
#endif
}

static LONG lt_arm_instrumentation_callback(void) {
#if defined(_M_X64) || defined(__x86_64__)
    if (!g_ks_ro.cfg.guard_active || g_ks_ro.cfg.self_base == 0 || g_ks_ro.cfg.ntdll_base == 0) {
        return -1;
    }
    KS_PROCESS_INSTRUMENTATION_CALLBACK_INFORMATION icInfo;
    icInfo.Version = 0;
    icInfo.Reserved = 0;
    icInfo.Callback = (PVOID)(uintptr_t)&lt_ic_trampoline;
    return ks_sys_nt_set_info_proc((HANDLE)(LONG_PTR)-1, KS_PROCESS_INSTRUMENTATION_CALLBACK,
                                   &icInfo, (ULONG)sizeof(icInfo));
#endif
    return -1;
}


static int ks_scan_codecache_range_safe(uintptr_t start, size_t len) {
    (void)start;
    (void)len;
    return 0;
}

#endif
