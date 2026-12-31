#ifndef LT_100BILLION_GATE_H
#define LT_100BILLION_GATE_H








#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define LT_MG_MAX_SLOTS      3072u
#define LT_MG_SLAB_BYTES     53248u
#define LT_MG_TABLE_BYTES    98304u


#define LT_MG_POL_SYS_STRICT         1u
#define LT_MG_POL_WIN32_FAST         2u
#define LT_MG_POL_JVM_STRICT         3u
#define LT_MG_POL_JVM_BRIDGE         4u
#define LT_MG_POL_JNI_FN             5u
#define LT_MG_POL_JVMTI_FN           6u
#define LT_MG_POL_OWN_ONLY           7u
#define LT_MG_POL_REDEF_ONLY         8u
#define LT_MG_POL_DEOPT_GUARD        9u
#define LT_MG_POL_METHOD_CLEAR_GUARD 10u


#define LT_MG_RET_NTSTATUS       1u
#define LT_MG_RET_ZERO           2u
#define LT_MG_RET_WIN32_ZERO     3u
#define LT_MG_RET_WIN32_INVH     4u
#define LT_MG_RET_WIN32_LSTATUS  5u
#define LT_MG_RET_CRT_NEG1       6u
#define LT_MG_RET_CRT_NULL       7u
#define LT_MG_RET_JNI_ERR        8u
#define LT_MG_RET_JVMTI_DENIED   9u
#define LT_MG_RET_HRESULT_DENY   10u


#define LT_MG_CAT_NTDLL  1u
#define LT_MG_CAT_WIN32  2u
#define LT_MG_CAT_JVM    3u


#define LT_MG_FLAG_NTDLL_STD_SYS 0x0001u
#define LT_MG_FLAG_NORET_PARK    0x0002u

typedef struct {
    void    *target;
    void    *orig_ptr;
    uint64_t deny_ret;
    uint32_t set_last_err;
    uint8_t  policy;
    uint8_t  category;
    uint16_t flags;
} lt_mg_slot_t;

_Static_assert(sizeof(lt_mg_slot_t) == 32u, "lt_mg_slot_t must be 32 bytes");
_Static_assert(LT_MG_MAX_SLOTS * sizeof(lt_mg_slot_t) == LT_MG_TABLE_BYTES, "table size match");

typedef struct {
    const char *name;
    uint8_t     policy;
    uint8_t     ret_kind;
} lt_mg_spec_t;

static lt_mg_slot_t *g_mg_slots = NULL;
static uint8_t      *g_mg_slab = NULL;
static volatile LONG g_mg_slot_count = 0;
static volatile LONG g_mg_ntdll_installed = 0;
static volatile LONG g_mg_win32_installed = 0;
static volatile LONG g_mg_jvm_installed = 0;
static volatile LONG64 g_mg_blocked_count = 0;
static volatile LONG g_mg_tls_depth = 0;
static volatile LONG g_mg_inited = 0;
static volatile LONG g_mg_nt_w32_done = 0;
static volatile LONG g_mg_jvm_done = 0;
static volatile LONG g_mg_def_mask = 0;
static SRWLOCK       g_mg_lock = SRWLOCK_INIT;

static void lt_mg_autoregister_codeheaps(const lt_disk_jvm_t *img);

static int lt_mg_is_in_codeheap(uintptr_t addr) {
    LONG cnt = __atomic_load_n(&g_tguard.codeheap_count, __ATOMIC_ACQUIRE);
    if (cnt <= 0 && g_shield.disk_jvm.mapped) {
        lt_mg_autoregister_codeheaps(&g_shield.disk_jvm);
        cnt = __atomic_load_n(&g_tguard.codeheap_count, __ATOMIC_ACQUIRE);
    }
    if (cnt <= 0) return 0;
    if (cnt > 8) cnt = 8;
    for (LONG i = 0; i < cnt; ++i) {
        const lt_codeheap_t *ch = &g_tguard.codeheaps[i];
        uintptr_t mp = ch->mem_ptr;
        if (mp < 0x10000ULL) continue;

        uintptr_t lo = *(const volatile uintptr_t *)(mp + ch->low_off);
        uintptr_t hi = *(const volatile uintptr_t *)(mp + ch->high_off);
        if (lo >= 0x10000ULL && hi > lo && addr >= lo && addr < hi) {
            return 1;
        }
    }
    return 0;
}

static int lt_mg_is_protected_ik_ptr(void *ik) {
    if (!ik || (uintptr_t)ik < 0x10000ULL) return 0;
    LONG ucnt = g_tier0_unlinked_cnt;
    if (ucnt > LT_TIER0_MAX_UNLINKED) ucnt = LT_TIER0_MAX_UNLINKED;
    for (LONG i = 0; i < ucnt; ++i) {
        if (g_tier0_unlinked_iks[i] == ik) return 1;
    }
    return 0;
}

static int lt_mg_is_protected_method_ptr(void *method_ptr) {
    if (!method_ptr || (uintptr_t)method_ptr < 0x10000ULL) return 0;
    if (!g_tier0.ready || g_tier0.method_const_off == 0) return 0;
    if (!lt_tguard_readable((const uint8_t *)method_ptr + g_tier0.method_const_off, sizeof(void *))) return 0;
    void *cm = *(void **)((uint8_t *)method_ptr + g_tier0.method_const_off);
    if (!cm || (uintptr_t)cm < 0x10000ULL || !lt_tguard_readable((const uint8_t *)cm + 8u, sizeof(void *))) return 0;

    void *cp = *(void **)((uint8_t *)cm + 8u);
    if (!cp || (uintptr_t)cp < 0x10000ULL || !lt_tguard_readable((const uint8_t *)cp + 0x18u, sizeof(void *))) return 0;
    void *ik = *(void **)((uint8_t *)cp + 0x18u);
    return lt_mg_is_protected_ik_ptr(ik);
}



__attribute__((used))
void *lt_mg_dispatch(uint32_t slot_id, void *caller, uint64_t *out_deny_ret, void *arg0) {
    if (!g_mg_slots || slot_id >= LT_MG_MAX_SLOTS) {
        if (out_deny_ret) *out_deny_ret = 0;
        return NULL;
    }
    const lt_mg_slot_t *slot = &g_mg_slots[slot_id];
    void *orig = slot->orig_ptr;
    if (!orig) {
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (caller) {
        caller = (void *)MH_TranslateTrampolineIP((LPCVOID)caller);
    }


    if (lt_is_self_caller(caller) || lt_is_own_tls() || lt_is_in_self_spawn()) {
        return orig;
    }
    if (lt_is_self_scope() && g_shield.exec_slab && g_shield.slab_cap > 0
            && (uintptr_t)caller >= (uintptr_t)g_shield.exec_slab
            && (uintptr_t)caller < (uintptr_t)g_shield.exec_slab + g_shield.slab_cap) {
        return orig;
    }

    uint8_t pol = slot->policy;


    if (pol == LT_MG_POL_OWN_ONLY) {
        if (lt_is_self_scope()) return orig;
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (pol == LT_MG_POL_REDEF_ONLY) {
        if (lt_is_self_scope() || ks_is_own_redef_op(arg0)) return orig;
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (pol == LT_MG_POL_DEOPT_GUARD) {
        if (lt_is_self_scope()) return orig;
        uintptr_t c_addr0 = (uintptr_t)caller;
        if (lt_mg_is_protected_ik_ptr(arg0)
                || (!ks_is_peb_trusted_addr_lockfree(c_addr0) && !ks_is_live_peb_trusted_addr_lockfree(c_addr0))) {
            InterlockedIncrement64(&g_mg_blocked_count);
            InterlockedIncrement64(&g_tguard.blocked_ops);
            if (out_deny_ret) *out_deny_ret = slot->deny_ret;
            return NULL;
        }
        return orig;
    }


    if (pol == LT_MG_POL_METHOD_CLEAR_GUARD) {
        if (lt_is_self_scope()) return orig;
        uintptr_t c_addr0 = (uintptr_t)caller;
        if (lt_mg_is_protected_method_ptr(arg0)
                || (!ks_is_peb_trusted_addr_lockfree(c_addr0) && !ks_is_live_peb_trusted_addr_lockfree(c_addr0))) {
            InterlockedIncrement64(&g_mg_blocked_count);
            InterlockedIncrement64(&g_tguard.blocked_ops);
            if (out_deny_ret) *out_deny_ret = slot->deny_ret;
            return NULL;
        }
        return orig;
    }


    if (pol == LT_MG_POL_JVMTI_FN) {
        if (lt_is_self_scope() || lt_is_own_env_ptr(arg0)) {
            return orig;
        }
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    DWORD saved_gle = 0;
#if defined(_M_X64) || defined(__x86_64__)
    __asm__ __volatile__("movl %%gs:0x68, %0" : "=r"(saved_gle));
#endif
    DWORD tls_s = (DWORD)(InterlockedCompareExchange(&g_mg_tls_depth, 0, 0) - 1);
    if (tls_s != TLS_OUT_OF_INDEXES && tls_s < 1088u) {
        if (TlsGetValue(tls_s) != NULL) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
    }

    uintptr_t c_addr = (uintptr_t)caller;


    if (pol == LT_MG_POL_JNI_FN) {
        if (ks_is_peb_trusted_addr_lockfree(c_addr) || ks_is_live_peb_trusted_addr_lockfree(c_addr)) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (pol == LT_MG_POL_JVM_STRICT || pol == LT_MG_POL_JVM_BRIDGE) {
        if (ks_is_peb_trusted_addr_lockfree(c_addr)) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
        if (pol == LT_MG_POL_JVM_BRIDGE && lt_mg_is_in_codeheap(c_addr)) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
        if (ks_is_live_peb_trusted_addr_lockfree(c_addr)) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (!lt_is_win32_or_crt_wrapper_addr(caller)) {
        if (ks_is_peb_trusted_addr_lockfree(c_addr) || ks_is_live_peb_trusted_addr_lockfree(c_addr)) {
#if defined(_M_X64) || defined(__x86_64__)
            __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
            return orig;
        }
        InterlockedIncrement64(&g_mg_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (slot->set_last_err) SetLastError(slot->set_last_err);
        if ((slot->flags & LT_MG_FLAG_NORET_PARK) != 0 && !lt_is_protected_tid(GetCurrentThreadId())) {
            lt_fastfail_park_stub();
        }
        if (out_deny_ret) *out_deny_ret = slot->deny_ret;
        return NULL;
    }


    if (tls_s != TLS_OUT_OF_INDEXES && tls_s < 1088u) TlsSetValue(tls_s, (LPVOID)1);
    int allowed = 0;
    {
        void *realC = lt_find_non_crt_wrapper_caller(caller);
        if (!realC) {
            allowed = lt_is_pure_os_wrapper_thread_stack(caller) ? 1 : 0;
        } else if (lt_is_self_caller(realC)
                || ks_is_peb_trusted_addr_lockfree((uintptr_t)realC)
                || ks_is_live_peb_trusted_addr_lockfree((uintptr_t)realC)) {
            allowed = 1;
        }
    }
    if (tls_s != TLS_OUT_OF_INDEXES && tls_s < 1088u) TlsSetValue(tls_s, NULL);

    if (allowed) {
#if defined(_M_X64) || defined(__x86_64__)
        __asm__ __volatile__("movl %0, %%gs:0x68" : : "r"(saved_gle));
#endif
        return orig;
    }

    InterlockedIncrement64(&g_mg_blocked_count);
    InterlockedIncrement64(&g_tguard.blocked_ops);
    if (slot->set_last_err) SetLastError(slot->set_last_err);
    if ((slot->flags & LT_MG_FLAG_NORET_PARK) != 0 && !lt_is_protected_tid(GetCurrentThreadId())) {
        lt_fastfail_park_stub();
    }
    if (out_deny_ret) *out_deny_ret = slot->deny_ret;
    return NULL;
}


extern void lt_mg_common_asm(void);
__asm__(
    ".text\n"
    ".align 16\n"
    ".globl lt_mg_common_asm\n"
    ".seh_proc lt_mg_common_asm\n"
    "lt_mg_common_asm:\n"
    "  subq $0xA8, %rsp\n"
    "  .seh_stackalloc 0xA8\n"
    "  .seh_endprologue\n"
    "  movq %rcx, 0x28(%rsp)\n"
    "  movq %rdx, 0x30(%rsp)\n"
    "  movq %r8,  0x38(%rsp)\n"
    "  movq %r9,  0x40(%rsp)\n"
    "  movq %r10, 0x48(%rsp)\n"
    "  movq %r11, 0x50(%rsp)\n"
    "  movdqu %xmm0, 0x60(%rsp)\n"
    "  movdqu %xmm1, 0x70(%rsp)\n"
    "  movdqu %xmm2, 0x80(%rsp)\n"
    "  movdqu %xmm3, 0x90(%rsp)\n"
    "  movl %eax, %ecx\n"
    "  movq 0xA8(%rsp), %rdx\n"
    "  leaq 0x20(%rsp), %r8\n"
    "  movq 0x28(%rsp), %r9\n"
    "  call lt_mg_dispatch\n"
    "  testq %rax, %rax\n"
    "  jz 1f\n"
    "  movq 0x28(%rsp), %rcx\n"
    "  movq 0x30(%rsp), %rdx\n"
    "  movq 0x38(%rsp), %r8\n"
    "  movq 0x40(%rsp), %r9\n"
    "  movq 0x48(%rsp), %r10\n"
    "  movq 0x50(%rsp), %r11\n"
    "  movdqu 0x60(%rsp), %xmm0\n"
    "  movdqu 0x70(%rsp), %xmm1\n"
    "  movdqu 0x80(%rsp), %xmm2\n"
    "  movdqu 0x90(%rsp), %xmm3\n"
    "  addq $0xA8, %rsp\n"
    "  jmpq *%rax\n"
    "1:\n"
    "  movq 0x20(%rsp), %rax\n"
    "  xorps %xmm0, %xmm0\n"
    "  addq $0xA8, %rsp\n"
    "  ret\n"
    ".seh_endproc\n"
);

static void lt_mg_decode_ret(uint8_t ret_kind, uint64_t *deny_ret, uint32_t *last_err) {
    *deny_ret = 0ULL;
    *last_err = 0u;
    switch (ret_kind) {
        case LT_MG_RET_NTSTATUS:      *deny_ret = 0x00000000C0000022ULL; break;
        case LT_MG_RET_ZERO:          *deny_ret = 0ULL; break;
        case LT_MG_RET_WIN32_ZERO:    *deny_ret = 0ULL; *last_err = ERROR_ACCESS_DENIED; break;
        case LT_MG_RET_WIN32_INVH:    *deny_ret = ~0ULL; *last_err = ERROR_ACCESS_DENIED; break;
        case LT_MG_RET_WIN32_LSTATUS: *deny_ret = (uint64_t)ERROR_ACCESS_DENIED; *last_err = ERROR_ACCESS_DENIED; break;
        case LT_MG_RET_CRT_NEG1:      *deny_ret = ~0ULL; break;
        case LT_MG_RET_CRT_NULL:      *deny_ret = 0ULL; break;
        case LT_MG_RET_JNI_ERR:       *deny_ret = ~0ULL; break;
        case LT_MG_RET_JVMTI_DENIED:  *deny_ret = 111ULL; break;
        case LT_MG_RET_HRESULT_DENY:  *deny_ret = 0x0000000080070005ULL; break;
        default: break;
    }
}

static int lt_mg_ensure_storage(void) {
    if (InterlockedCompareExchange(&g_mg_inited, 0, 0) != 0) return 1;
    lt_tls_ensure_slot_p1(&g_mg_tls_depth);
    g_mg_slots = (lt_mg_slot_t *)lt_vm_alloc(NULL, LT_MG_TABLE_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    g_mg_slab  = (uint8_t *)lt_vm_alloc(NULL, LT_MG_SLAB_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!g_mg_slots || !g_mg_slab) return 0;
    memset(g_mg_slots, 0, LT_MG_TABLE_BYTES);
    memset(g_mg_slab, 0xCC, LT_MG_SLAB_BYTES);

    g_mg_slab[0] = 0xFFu; g_mg_slab[1] = 0x25u;
    g_mg_slab[2] = 0x02u; g_mg_slab[3] = 0x00u; g_mg_slab[4] = 0x00u; g_mg_slab[5] = 0x00u;
    g_mg_slab[6] = 0x90u; g_mg_slab[7] = 0x90u;
    {
        uint64_t dst = (uint64_t)(uintptr_t)&lt_mg_common_asm;
        memcpy(g_mg_slab + 8, &dst, 8u);
    }

    for (uint32_t i = 0; i < LT_MG_MAX_SLOTS; ++i) {
        uint8_t *t = g_mg_slab + 16u + (size_t)i * 16u;
        int32_t rel = (int32_t)(0 - (int64_t)(16u + (size_t)i * 16u + 10u));
        t[0] = 0xB8u;
        memcpy(t + 1, &i, 4u);
        t[5] = 0xE9u;
        memcpy(t + 6, &rel, 4u);
        t[10] = 0xCCu; t[11] = 0xCCu; t[12] = 0xCCu; t[13] = 0xCCu; t[14] = 0xCCu; t[15] = 0xCCu;
    }
    FlushInstructionCache((HANDLE)(LONG_PTR)-1, g_mg_slab, LT_MG_SLAB_BYTES);
    {
        DWORD oldp = 0;
        lt_vm_protect(g_mg_slab, LT_MG_SLAB_BYTES, PAGE_EXECUTE_READ, &oldp);
        lt_register_protected_range((uintptr_t)g_mg_slab, LT_MG_SLAB_BYTES, PAGE_EXECUTE_READ);
        lt_ks_register_stub_range((uintptr_t)g_mg_slab, LT_MG_SLAB_BYTES);
        lt_tguard_seal_stub_slab(0, 0, (uintptr_t)g_mg_slab, LT_MG_SLAB_BYTES);
        lt_register_protected_range((uintptr_t)g_mg_slots, LT_MG_TABLE_BYTES, PAGE_READONLY);
    }
    InterlockedExchange(&g_mg_inited, 1);
    return 1;
}

static void lt_mg_table_begin_write(void) {
    DWORD oldp = 0;
    lt_ks_ro_write_enter();
    if (g_mg_slots) lt_vm_protect(g_mg_slots, LT_MG_TABLE_BYTES, PAGE_READWRITE, &oldp);
}

static void lt_mg_table_end_write(void) {
    DWORD oldp = 0;
    MemoryBarrier();
    if (g_mg_slots) lt_vm_protect(g_mg_slots, LT_MG_TABLE_BYTES, PAGE_READONLY, &oldp);
    lt_ks_ro_write_leave();
}

static int lt_mg_already_has_target(void *target) {
    LONG cnt = g_mg_slot_count;
    for (LONG i = 0; i < cnt; ++i) {
        if (g_mg_slots[i].target == target) return 1;
    }
    return 0;
}

static int lt_mg_is_noreturn_thread_exit_export(const char *name) {
    if (!name) return 0;
    return strcmp(name, "RtlExitUserThread") == 0
        || strcmp(name, "FreeLibraryAndExitThread") == 0
        || strcmp(name, "ExitThread") == 0
        || strcmp(name, "_endthread") == 0
        || strcmp(name, "_endthreadex") == 0;
}

static int lt_mg_queue_one_ex(void *target, uint8_t policy, uint8_t ret_kind, uint8_t category, uint16_t extra_flags) {
    if (!target || !g_mg_slots || !g_mg_slab) return 0;
    if ((uint32_t)g_mg_slot_count >= LT_MG_MAX_SLOTS) return 0;
    if (lt_mg_already_has_target(target)) return 0;
    if (!lt_tguard_readable(target, 16u)) return 0;

    uint32_t idx = (uint32_t)g_mg_slot_count;
    void *detour = (void *)(g_mg_slab + 16u + (size_t)idx * 16u);
    void *orig = NULL;
    void *priv_stub = NULL;
    int is_ntdll_std_sys = 0;

    if (category == LT_MG_CAT_NTDLL && g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target >= g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target < g_ks_ro.cfg.ntdll_end
            && lt_tguard_readable(target, 24u)) {
        const uint8_t *p = (const uint8_t *)target;
        if (p[0] == 0x4Cu && p[1] == 0x8Bu && p[2] == 0xD1u && p[3] == 0xB8u
                && p[6] == 0x00u && p[7] == 0x00u
                && p[0x12] == 0x0Fu && p[0x13] == 0x05u && p[0x14] == 0xC3u) {
            uint32_t ssn = (uint32_t)p[4] | ((uint32_t)p[5] << 8);
            priv_stub = lt_alloc_private_syscall_stub(ssn);
            if (priv_stub) is_ntdll_std_sys = 1;
        }
    }

    if (MH_CreateHook(target, detour, &orig) != MH_OK) {
        return 0;
    }

    lt_mg_slot_t *s = &g_mg_slots[idx];
    s->target = target;
    s->orig_ptr = is_ntdll_std_sys ? priv_stub : orig;
    lt_mg_decode_ret(ret_kind, &s->deny_ret, &s->set_last_err);
    s->policy = policy;
    s->category = category;
    s->flags = (uint16_t)((is_ntdll_std_sys ? LT_MG_FLAG_NTDLL_STD_SYS : 0u) | extra_flags);
    g_mg_slot_count = (LONG)(idx + 1u);

    if (category == LT_MG_CAT_NTDLL && g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target >= g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target < g_ks_ro.cfg.ntdll_end) {
        ks_register_hooked_nt_stub(target);
        if (is_ntdll_std_sys && g_tguard.pending_neut_count < 1024u) {
            g_tguard.pending_neut_targets[g_tguard.pending_neut_count++] = target;
        }
    }
    return 1;
}

static int lt_mg_queue_one(void *target, uint8_t policy, uint8_t ret_kind, uint8_t category) {
    return lt_mg_queue_one_ex(target, policy, ret_kind, category, 0u);
}

static LONG lt_mg_queue_export_list(HMODULE mod, const lt_mg_spec_t *specs, size_t count, uint8_t category) {
    LONG added = 0;
    if (!mod || !specs) return 0;
    for (size_t i = 0; i < count; ++i) {
        void *fn = lt_pe_get_export(mod, specs[i].name);
        uint16_t eflags = lt_mg_is_noreturn_thread_exit_export(specs[i].name) ? LT_MG_FLAG_NORET_PARK : 0u;
        if (fn && lt_mg_queue_one_ex(fn, specs[i].policy, specs[i].ret_kind, category, eflags)) {
            added++;
        }
    }
    return added;
}

#include "lt_jvm_internals.h"


static const lt_mg_spec_t k_mg_ntdll_specs[] = {
    { "DbgUiConnectToDbg", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiContinue", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiDebugActiveProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiGetThreadDebugObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "DbgUiIssueRemoteBreakin", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiRemoteBreakin", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiSetThreadDebugObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "DbgUiStopDebugging", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "DbgUiWaitStateChange", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrAddLoadAsDataTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrDisableThreadCalloutsForDll", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrEnumerateLoadedModules", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrQueryProcessModuleInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrRemoveDllDirectory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "LdrUnregisterDllNotification", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAddAtom", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAddAtomEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAddBootEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAddDriverEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAdjustGroupsToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAdjustTokenClaimsAndDeviceGroups", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcAcceptConnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCancelMessage", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcConnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcConnectPortEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCreatePort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCreatePortSection", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCreateResourceReserve", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCreateSectionView", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcCreateSecurityContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcDeletePortSection", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcDeleteResourceReserve", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcDeleteSectionView", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcDeleteSecurityContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcDisconnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcImpersonateClientContainerOfPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcImpersonateClientOfPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcOpenSenderProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcOpenSenderThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcQueryInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcQueryInformationMessage", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcRevokeSecurityContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAlpcSetInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtApphelpCacheControl", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtAreMappedFilesTheSame", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCallEnclave", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCommitComplete", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCommitEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCommitRegistryTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCommitTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompactKeys", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompareObjects", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompareSigningLevels", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompareTokens", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompleteConnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCompressKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtConnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateCrossVmEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateCrossVmMutant", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateDirectoryObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateDirectoryObjectEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateIRTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateJobSet", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateKeyTransacted", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateLowBoxToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateMailslotFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateNamedPipeFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreatePagingFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreatePartition", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreatePort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreatePrivateNamespace", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateProfile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateProfileEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateRegistryTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateSymbolicLinkObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateTokenEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateWaitablePort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateWnfStateName", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtCreateWorkerFactory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteAtom", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteBootEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteDriverEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteObjectAuditAlarm", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeletePrivateNamespace", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteValueKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteWnfStateData", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDeleteWnfStateName", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDisableLastKnownGood", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDisplayString", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDrawText", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtDuplicateToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtEnableLastKnownGood", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtEnumerateBootEntries", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtEnumerateDriverEntries", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtEnumerateSystemEnvironmentValuesEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtEnumerateTransactionObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFilterBootOption", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFilterToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFilterTokenEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFindAtom", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFlushInstallUILanguage", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFlushKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFlushVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFreeUserPhysicalPages", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFreezeRegistry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtFreezeTransactions", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetCachedSigningLevel", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetCompleteWnfStateSubscription", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetDevicePowerState", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetMUIRegistryInfo", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetNextProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetNextThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetNlsSectionPtr", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetNotificationResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtGetWriteWatch", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtImpersonateAnonymousToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtImpersonateClientOfPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtInitializeNlsFiles", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtInitializeRegistry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtInitiatePowerAction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtIsSystemResumeAutomatic", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtIsUILanguageComitted", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtListenPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLoadKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLoadKey2", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLoadKey3", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLoadKeyEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLockProductActivationKeys", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLockRegistryKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtLockVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtMakePermanentObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtMakeTemporaryObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtManageHotPatch", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtManagePartition", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtMapCMFModule", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtModifyBootEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtModifyDriverEntry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenJobObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenObjectAuditAlarm", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenPartition", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenPrivateNamespace", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenRegistryTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenSession", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtOpenTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPlugPlayControl", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrepareComplete", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrepareEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrePrepareComplete", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrePrepareEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrivilegeCheck", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrivilegedServiceAuditAlarm", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPrivilegeObjectAuditAlarm", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPropagationComplete", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtPropagationFailed", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryBootEntryOrder", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryBootOptions", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryDebugFilterState", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryDirectoryObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryDriverEntryOrder", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationAtom", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationByName", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryInformationTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryIntervalProfile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryIoCompletion", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryMultipleValueKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryMutant", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryOpenSubKeys", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryOpenSubKeysEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryPortInformationProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQueryQuotaInformationFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQuerySecurityAttributesToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQuerySecurityPolicy", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQuerySemaphore", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQuerySystemEnvironmentValue", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtQuerySystemEnvironmentValueEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReadFileScatter", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReadOnlyEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReadRequestData", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRecoverEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRecoverResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRecoverTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRegisterProtocolAddressInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRegisterThreadTerminatePort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRenameKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRenameTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplaceKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplacePartitionUnit", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplyPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplyWaitReceivePort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplyWaitReceivePortEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtReplyWaitReplyPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRequestPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRequestWaitReplyPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtResetWriteWatch", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRestoreKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRevertContainerImpersonation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRollbackComplete", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRollbackEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRollbackRegistryTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtRollforwardTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSaveKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSaveKeyEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSaveMergedKeys", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSecureConnectPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSerializeBoot", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetBootEntryOrder", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetBootOptions", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetCachedSigningLevel", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetCachedSigningLevel2", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetDebugFilterState", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetDefaultHardErrorPort", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetDefaultLocale", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetDefaultUILanguage", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetDriverEntryOrder", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetEaFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetHighEventPair", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetHighWaitLowEventPair", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationEnlistment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationResourceManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationSymbolicLink", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationTransaction", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationTransactionManager", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetInformationWorkerFactory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetIntervalProfile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetIRTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetLdtEntries", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetLowEventPair", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetQuotaInformationFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetSystemEnvironmentValue", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetSystemEnvironmentValueEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetSystemPowerState", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetSystemTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetUuidSeed", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetVolumeInformationFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSetWnfProcessNotificationEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtShutdownWorkerFactory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSinglePhaseReject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtStartProfile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtStopProfile", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtSubscribeWnfStateChange", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtTerminateEnclave", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtThawRegistry", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtThawTransactions", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtTraceControl", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtTraceEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtTranslateFilePath", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUmsThreadYield", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUnloadKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUnloadKey2", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUnloadKeyEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUnlockVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUnsubscribeWnfStateChange", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtUpdateWnfStateData", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtVdmControl", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtWaitHighEventPair", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtWaitLowEventPair", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtWriteFileGather", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "NtWriteRequestData", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCloneUserProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateProcessParameters", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateProcessReflection", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDeleteTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlExitUserThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlRemoveVectoredContinueHandler", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlReportException", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlReportExceptionEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetProcessIsCritical", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetThreadIsCritical", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetUnhandledExceptionFilter", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlUpdateTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "TpAllocCleanupGroup", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlAddAccessAllowedAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddAccessAllowedAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddAccessDeniedAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddAccessDeniedAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddAuditAccessAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddAuditAccessAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddMandatoryAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddProcessTrustLabelAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAddScopedPolicyIDAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAllocateAndInitializeSid", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlAllocateAndInitializeSidEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCheckRegistryKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCloneMemoryStream", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateAcl", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlCreateAtomTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateBoundaryDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateEnvironment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateEnvironmentEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateMemoryBlockLookaside", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateProcessParametersWithTemplate", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateRegistryKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlCreateServiceSid", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateUserSecurityObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlCreateUserStack", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDeleteAtomFromAtomTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDeleteBoundaryDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDeleteRegistryValue", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDeregisterSecureMemoryCacheCallback", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlDestroyAtomTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlDestroyEnvironment", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlExpandEnvironmentStrings", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlExpandEnvironmentStrings_U", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlFreeUserStack", LT_MG_POL_SYS_STRICT, LT_MG_RET_ZERO },
    { "RtlImpersonateSelf", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlImpersonateSelfEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlInitializeSid", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlInitializeSidEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlLookupAtomInAtomTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlMakeSelfRelativeSD", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlNewSecurityObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlNewSecurityObjectEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlNewSecurityObjectWithMultipleInheritance", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryAtomInAtomTable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryEnvironmentVariable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryEnvironmentVariable_U", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryProcessBackTraceInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryProcessDebugInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryProcessHeapInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryProcessLockInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryRegistryValues", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlQueryRegistryValuesEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlRegisterSecureMemoryCacheCallback", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlRegisterThreadWithCsrss", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlRemoteCall", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetControlSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetCurrentDirectory_U", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetCurrentEnvironment", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetDaclSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetEnvironmentStrings", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetEnvironmentVar", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetEnvironmentVariable", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetGroupSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetOwnerSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetProcessDebugInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetSaclSecurityDescriptor", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetSecurityDescriptorRMControl", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetSecurityObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetSecurityObjectEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlSetThreadErrorMode", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
    { "RtlWriteRegistryValue", LT_MG_POL_SYS_STRICT, LT_MG_RET_NTSTATUS },
};


static const lt_mg_spec_t k_mg_kernelbase_specs[] = {     { "OpenProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateRemoteThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateRemoteThreadEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SuspendThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ResumeThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "TerminateThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueueUserAPC", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFiberEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ConvertThreadToFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ConvertThreadToFiberEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SwitchToFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAlloc", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAllocEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAllocExNuma", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAlloc2FromApp", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualProtect", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualProtectEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualFree", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualFreeEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualUnlock", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualLock", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReadProcessMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WriteProcessMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFileMappingW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateFileMappingNumaW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateFileMappingFromApp", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "OpenFileMappingW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MapViewOfFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MapViewOfFile3", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MapViewOfFileFromApp", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "UnmapViewOfFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "UnmapViewOfFileEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadPackagedLibrary", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeLibrary", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeLibraryAndExitThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddDllDirectory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RemoveDllDirectory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetDefaultDllDirectories", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetUnhandledExceptionFilter", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "UnhandledExceptionFilter", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugActiveProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugActiveProcessStop", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugBreak", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ContinueDebugEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WaitForDebugEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WaitForDebugEventEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateNamedPipeW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "DeleteFileA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DeleteFileW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MoveFileExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CopyFileExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReplaceFileW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessShutdownParameters", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessWorkingSetSizeEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenProcessToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenThreadToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DuplicateToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DuplicateTokenEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AdjustTokenPrivileges", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ImpersonateLoggedOnUser", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ImpersonateSelf", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RevertToSelf", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RegCreateKeyExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegCreateKeyExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteValueA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteValueW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegLoadKeyA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegLoadKeyW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegUnLoadKeyA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegUnLoadKeyW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegRestoreKeyA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegRestoreKeyW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "EnumSystemLocalesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemLocalesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemLocalesEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemCodePagesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumDateFormatsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumDateFormatsExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumTimeFormatsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumTimeFormatsEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumUILanguagesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumCalendarInfoW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemGeoID", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemLanguageGroupsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetEnvironmentVariableA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetEnvironmentVariableW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadDescription", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessPriorityBoost", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GetProcessMitigationPolicy", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryFullProcessImageNameA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryFullProcessImageNameW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateProcessInternalA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessAllowedAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessAllowedAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessAllowedObjectAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessDeniedAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessDeniedAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAccessDeniedObjectAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAuditAccessAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAuditAccessAceEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAuditAccessObjectAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddMandatoryAce", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AllocateAndInitializeSid", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AllocateUserPhysicalPagesNuma", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AllocConsole", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AttachConsole", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CheckTokenMembership", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CheckTokenMembershipEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ConnectNamedPipe", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateAppContainerToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateConsoleScreenBuffer", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateDirectoryExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateHardLinkA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateHardLinkW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateMemoryResourceNotification", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateRestrictedToken", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateSymbolicLinkW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateWellKnownSid", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DefineDosDeviceW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DeleteVolumeMountPointW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DiscardVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DisconnectNamedPipe", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeConsole", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeUserPhysicalPages", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GenerateConsoleCtrlEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GetLogicalDriveStringsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GetWriteWatch", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OfferVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "PrefetchVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryDosDeviceW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryIdleProcessorCycleTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryIdleProcessorCycleTimeEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryProcessCycleTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueryThreadCycleTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReclaimVirtualMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RegCopyTreeW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegFlushKey", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegNotifyChangeKeyValue", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetKeySecurity", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetKeyValueA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetKeyValueW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "RemoveDirectoryA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RemoveDirectoryW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ResetWriteWatch", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetComputerNameA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetComputerNameEx2W", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetComputerNameExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetComputerNameExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetComputerNameW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetConsoleActiveScreenBuffer", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetConsoleCtrlHandler", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetConsoleMode", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetCurrentDirectoryA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetCurrentDirectoryW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetDynamicTimeZoneInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFileAttributesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFileAttributesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFileTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFileValidData", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetHandleInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetKernelObjectSecurity", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetLocalTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetNamedPipeHandleState", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessAffinityUpdateMode", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessDefaultCpuSets", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessDynamicEHContinuationTargets", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessValidCallTargets", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessValidCallTargetsForMappedView", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetSystemTime", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetSystemTimeAdjustment", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetSystemTimeAdjustmentPrecise", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadGroupAffinity", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadIdealProcessor", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadIdealProcessorEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadSelectedCpuSets", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetTimeZoneInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetTokenInformation", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "TransactNamedPipe", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WaitNamedPipeW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Wow64GetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Wow64SetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Wow64SuspendThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WriteConsoleInputA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WriteConsoleInputW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_kernel32_specs[]   = {     { "WinExec", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateJobObjectA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateJobObjectW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AssignProcessToJobObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "TerminateJobObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetInformationJobObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenJobObjectA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenJobObjectW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateToolhelp32Snapshot", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "Process32First", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Process32Next", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Process32FirstW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Process32NextW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Thread32First", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Thread32Next", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Module32First", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Module32Next", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Module32FirstW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Module32NextW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Heap32ListFirst", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "Heap32ListNext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateRemoteThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SuspendThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ResumeThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "TerminateThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadContext", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueueUserAPC", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFiberEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ConvertThreadToFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SwitchToFiber", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAlloc", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualAllocEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualProtect", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualProtectEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualFree", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "VirtualFreeEx", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReadProcessMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WriteProcessMemory", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateFileMappingA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateFileMappingW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "OpenFileMappingA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "OpenFileMappingW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MapViewOfFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "UnmapViewOfFile", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "LoadLibraryExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeLibrary", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "FreeLibraryAndExitThread", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetDllDirectoryA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetDllDirectoryW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "RegisterWaitForSingleObject", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_LSTATUS },
    { "CreateTimerQueue", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DeleteTimerQueueTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "QueueUserWorkItem", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThreadpoolWork", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThreadpoolTimer", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThreadpoolWait", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateThreadpoolIo", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "TrySubmitThreadpoolCallback", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CreateNamedPipeA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateNamedPipeW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateMailslotA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CreateMailslotW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_INVH },
    { "CallNamedPipeA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CallNamedPipeW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MoveFileA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MoveFileW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MoveFileExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "MoveFileExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CopyFileA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CopyFileW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CopyFileExA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "CopyFileExW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReplaceFileA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ReplaceFileW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GlobalAddAtomA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "GlobalAddAtomW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAtomA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "AddAtomW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugActiveProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugActiveProcessStop", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugBreak", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "DebugBreakProcess", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "ContinueDebugEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WaitForDebugEvent", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetUnhandledExceptionFilter", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "UnhandledExceptionFilter", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemLocalesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemLocalesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemCodePagesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumSystemCodePagesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumDateFormatsA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumDateFormatsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumTimeFormatsA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumTimeFormatsW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceTypesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceTypesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceNamesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceNamesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceLanguagesA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "EnumResourceLanguagesW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WritePrivateProfileStringA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "WritePrivateProfileStringW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFirmwareEnvironmentVariableA", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetFirmwareEnvironmentVariableW", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessAffinityMask", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetProcessPriorityBoost", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO },
    { "SetThreadAffinityMask", LT_MG_POL_SYS_STRICT, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_user32_specs[]     = {     { "DestroyWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CloseWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ShowWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ShowWindowAsync", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowPos", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "MoveWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnableWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowLongA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowLongW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetClassLongA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetClassLongW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetClassLongPtrA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetClassLongPtrW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowDisplayAffinity", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PostMessageA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PostMessageW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SendMessageA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SendMessageW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PostQuitMessage", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BroadcastSystemMessageA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BroadcastSystemMessageW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BroadcastSystemMessageExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BroadcastSystemMessageExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowsHookExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowsHookExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UnhookWindowsHookEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWinEventHook", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UnhookWinEvent", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetTimer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "KillTimer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumChildWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumThreadWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumDesktopWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumDesktopsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumDesktopsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumWindowStationsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumWindowStationsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumPropsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumPropsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumPropsExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumPropsExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CallWindowProcA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CallWindowProcW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GrayStringA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GrayStringW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BlockInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SendInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "keybd_event", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "mouse_event", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ExitWindowsEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LockWorkStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ShutdownBlockReasonCreate", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SwitchDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetThreadDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateDesktopA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateDesktopW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenDesktopA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenDesktopW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RegisterHotKey", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "UnregisterHotKey", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AttachThreadInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetForegroundWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "BringWindowToTop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetActiveWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenClipboard", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetClipboardData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EmptyClipboard", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddClipboardFormatListener", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeWindowMessageFilter", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeWindowMessageFilterEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RegisterWindowMessageA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegisterWindowMessageW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "AllowSetForegroundWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AnimateWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CascadeWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeDisplaySettingsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeDisplaySettingsExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeDisplaySettingsExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeDisplaySettingsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChildWindowFromPoint", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChildWindowFromPointEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CloseDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CloseWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateWindowStationA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateWindowStationW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeleteMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeregisterShellHookWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DestroyMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnableMenuItem", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FindWindowA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FindWindowExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FindWindowExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FindWindowW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FlashWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FlashWindowEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetLastActivePopup", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetTopWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternalGetWindowText", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LockSetForegroundWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenWindowStationA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenWindowStationW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PrintWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RealChildWindowFromPoint", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RegisterDeviceNotificationA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegisterPowerSettingNotification", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegisterShellHookWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegisterSuspendResumeNotification", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RemoveMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RemovePropA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RemovePropW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetDisplayConfig", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetLayeredWindowAttributes", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuContextHelpId", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuDefaultItem", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuInfo", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuItemBitmaps", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuItemInfoA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetMenuItemInfoW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetPhysicalCursorPos", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetProcessDPIAware", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetProcessDpiAwarenessContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetProcessWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetProgmanWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetPropA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetPropW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetTaskmanWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetThreadDpiAwarenessContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetUserObjectInformationA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetUserObjectInformationW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetUserObjectSecurity", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowContextHelpId", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowPlacement", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowRgn", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowRgnEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowTextA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetWindowTextW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SwapMouseButton", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SystemParametersInfoA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SystemParametersInfoForDpi", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SystemParametersInfoW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "TileWindows", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UnregisterDeviceNotification", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UpdateLayeredWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UpdateLayeredWindowIndirect", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UpdateWindowInputSinkHints", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WindowFromPoint", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_win32u_specs[]     = {     { "NtUserDestroyWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserShowWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserShowWindowAsync", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowPos", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserMoveWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetParent", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowLong", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowLongPtr", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetClassLong", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetClassLongPtr", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowDisplayAffinity", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserPostMessage", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserMessageCall", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowsHookEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUnhookWindowsHookEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWinEventHook", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUnhookWinEvent", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetTimer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserKillTimer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserBlockInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSendInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserAttachThreadInput", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSwitchDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetThreadDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCreateDesktopEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserOpenDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserRegisterHotKey", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUnregisterHotKey", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserOpenClipboard", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserEmptyClipboard", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetClipboardData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserBuildHwndList", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserFindWindowEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserGetForegroundWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetActiveWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetFocus", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserModifyUserStartupInfoFlags", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserChangeWindowMessageFilterEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetProcessWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserLockWorkStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCallNextHookEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserChangeDisplaySettings", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCloseDesktop", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCloseWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCreateInputContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserCreateWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserDeferWindowPosAndBand", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserDeleteMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserDestroyInputContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserDestroyMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserEndDeferWindowPosEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserFlashWindowEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserGhostWindowFromHungWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserHungWindowFromGhostWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserLockWindowUpdate", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserOpenWindowStation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserPrintWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserPromoteMouseInPointer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserQueryWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserRealInternalGetMessage", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserRemoveMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserRemoveProp", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetAutoRotation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetBridgeWindowChild", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetChildWindowNoActivate", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetClassWord", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetCursorContents", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetCursorIconData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetDialogControlDpiChangeBehavior", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetDisplayAutoRotationPreferences", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetDisplayConfig", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetFallbackForeground", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetFeatureReportResponse", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetGestureConfig", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetInternalWindowPos", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetLayeredWindowAttributes", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetMirrorRendering", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetProcessDpiAwarenessContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetProcessRestrictionExemption", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetProcessUIAccessZorder", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetProp", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetShellWindowEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetSysColors", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetSystemCursor", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetSystemMenu", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetSystemTimer", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetThreadLayoutHandles", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetThreadState", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowBand", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowCompositionAttribute", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowFeedbackSetting", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowFNID", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowPlacement", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowRgn", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowRgnEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowsHookAW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowStationUser", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSetWindowWord", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserShowScrollBar", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserShowSystemCursor", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserShutdownBlockReasonCreate", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSystemParametersInfo", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserSystemParametersInfoForDpi", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserTrackMouseEvent", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUnloadKeyboardLayout", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUpdateLayeredWindow", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserUserHandleGrantAccess", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "NtUserYieldTask", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_advapi32_specs[]   = {     { "OpenSCManagerA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenSCManagerW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlService", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlServiceExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlServiceExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfigA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfigW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfig2A", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfig2W", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeleteService", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumServicesStatusA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumServicesStatusW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumServicesStatusExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumServicesStatusExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenProcessToken", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenThreadToken", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DuplicateToken", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DuplicateTokenEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AdjustTokenPrivileges", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetThreadToken", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ImpersonateLoggedOnUser", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ImpersonateNamedPipeClient", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LogonUserA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LogonUserW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LogonUserExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LogonUserExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "RegCreateKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegCreateKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegCreateKeyExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegCreateKeyExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSetValueExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteKeyExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteValueA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteValueW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteTreeA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegDeleteTreeW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegLoadKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegLoadKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegUnLoadKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegUnLoadKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegSaveKeyExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegRestoreKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegRestoreKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegReplaceKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RegReplaceKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "InitiateSystemShutdownA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InitiateSystemShutdownW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InitiateSystemShutdownExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InitiateSystemShutdownExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InitiateShutdownA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InitiateShutdownW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AbortSystemShutdownA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AbortSystemShutdownW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetNamedSecurityInfoA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SetNamedSecurityInfoW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SetSecurityInfo", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SetFileSecurityA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetFileSecurityW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CredEnumerateA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CredEnumerateW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CredReadA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CredReadW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaOpenPolicy", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaAddAccountRights", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaRemoveAccountRights", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartTraceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartTraceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlTraceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlTraceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnableTraceEx2", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_shell32_specs[]    = {     { "SHCreateProcessAsUserW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHFileOperationA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHFileOperationW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHEmptyRecycleBinA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHEmptyRecycleBinW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "Shell_NotifyIconA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "Shell_NotifyIconW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ExtractIconExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ExtractIconExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CommandLineToArgvW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHGetFolderPathW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SHChangeNotify", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_ucrtbase_specs[]   = {     { "system", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wsystem", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_popen", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_wpopen", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "raise", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "signal", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "set_terminate", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_set_invalid_parameter_handler", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_spawnl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexeclp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexeclpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_beginthread", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_beginthreadex", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_endthread", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_endthreadex", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "remove", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wremove", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "rename", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wrename", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 }, };
static const lt_mg_spec_t k_mg_msvcrt_specs[]     = {     { "system", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wsystem", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_popen", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_wpopen", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "raise", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "signal", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_spawnvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wspawnvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execlp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execlpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_execvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecle", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexeclp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexeclpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecv", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecve", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecvp", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_wexecvpe", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "_beginthread", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL },
    { "_beginthreadex", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NULL }, };
static const lt_mg_spec_t k_mg_psapi_specs[]      = {     { "EnumProcesses", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumProcessModules", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumProcessModulesEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetModuleInformation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetModuleFileNameExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetModuleFileNameExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetProcessMemoryInfo", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "QueryWorkingSetEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EmptyWorkingSet", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_dbghelp_specs[]    = {     { "SymInitialize", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymInitializeW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymFromName", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymFromNameW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymFromAddr", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymFromAddrW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymLoadModuleEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymLoadModuleExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StackWalk64", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymEnumSymbols", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SymEnumSymbolsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ImageDirectoryEntryToData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ImageDirectoryEntryToDataEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_ole32_specs[]      = {     { "CoGetObject", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY }, };
static const lt_mg_spec_t k_mg_sechost_specs[]    = {     { "OpenSCManagerA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenSCManagerW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "OpenServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartServiceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StartServiceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlService", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlServiceExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ControlServiceExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfigA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfigW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfig2A", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "ChangeServiceConfig2W", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeleteService", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumServicesStatusExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "QueryServiceConfigA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "QueryServiceConfigW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "QueryServiceStatusEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SubscribeServiceChangeNotifications", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaOpenPolicy", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaClose", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaAddAccountRights", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LsaRemoveAccountRights", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LookupAccountNameLocalW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LookupAccountSidLocalW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_rpcrt4_specs[]     = {     { "RpcStringBindingComposeA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcStringBindingComposeW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingFromStringBindingA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingFromStringBindingW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingSetAuthInfoA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingSetAuthInfoW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingSetAuthInfoExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcBindingSetAuthInfoExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerRegisterIf", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerRegisterIf2", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerRegisterIfEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerRegisterIf3", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerUseProtseqEpA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerUseProtseqEpW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcServerListen", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcMgmtStopServerListening", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "NdrClientCall2", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "NdrClientCall3", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "NdrAsyncClientCall", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcImpersonateClient", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcRevertToSelf", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "RpcRevertToSelfEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "UuidCreate", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "UuidCreateSequential", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS }, };
static const lt_mg_spec_t k_mg_combase_specs[]    = {     { "CoCreateInstance", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoCreateInstanceEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoCreateInstanceFromApp", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoGetClassObject", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoRegisterClassObject", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoRevokeClassObject", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoInitializeSecurity", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoSetProxyBlanket", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoImpersonateClient", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoRevertToSelf", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoMarshalInterface", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CoUnmarshalInterface", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "RoActivateInstance", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "RoGetActivationFactory", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CLSIDFromProgID", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CLSIDFromProgIDEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY }, };
static const lt_mg_spec_t k_mg_gdi32_specs[]      = {     { "BitBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StretchBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PlgBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "MaskBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetDIBits", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetDIBits", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateCompatibleDC", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateDCA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateDCW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LineDDA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumObjects", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumMetaFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumEnhMetaFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontResourceA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontResourceW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontResourceExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontResourceExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontMemResourceEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_gdi32full_specs[]  = {     { "BitBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "StretchBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PlgBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "MaskBlt", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetDIBits", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "SetDIBits", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LineDDA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumFontFamiliesExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumObjects", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumMetaFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "EnumEnhMetaFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontResourceExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "AddFontMemResourceEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateDCA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_ws2_32_specs[]     = {     { "WSAStartup", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSASocketA", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSASocketW", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "socket", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "connect", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAConnect", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAConnectByNameW", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAConnectByList", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "bind", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "listen", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "accept", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAAccept", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "getaddrinfo", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "GetAddrInfoW", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "GetAddrInfoExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "gethostbyname", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAAsyncGetHostByName", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 },
    { "WSAIoctl", LT_MG_POL_WIN32_FAST, LT_MG_RET_CRT_NEG1 }, };
static const lt_mg_spec_t k_mg_crypt32_specs[]    = {     { "CertOpenStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertOpenSystemStoreA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertOpenSystemStoreW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertAddCertificateContextToStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertAddEncodedCertificateToStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertDeleteCertificateFromStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertEnumCertificatesInStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertFindCertificateInStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CertVerifyCertificateChainPolicy", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CryptProtectData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CryptUnprotectData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CryptQueryObject", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CryptDecodeObjectEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PFXImportCertStore", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PFXExportCertStoreEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_wintrust_specs[]   = {     { "WinVerifyTrust", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "WinVerifyTrustEx", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminAcquireContext", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminAcquireContext2", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminAddCatalog", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminRemoveCatalog", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminCalcHashFromFileHandle", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATAdminCalcHashFromFileHandle2", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "CryptCATOpen", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY },
    { "WTHelperProvDataFromStateData", LT_MG_POL_WIN32_FAST, LT_MG_RET_HRESULT_DENY }, };
static const lt_mg_spec_t k_mg_userenv_specs[]    = {     { "CreateEnvironmentBlock", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DestroyEnvironmentBlock", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LoadUserProfileA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "LoadUserProfileW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "UnloadUserProfile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CreateAppContainerProfile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeleteAppContainerProfile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "DeriveAppContainerSidFromAppContainerName", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetUserProfileDirectoryA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetUserProfileDirectoryW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetAllUsersProfileDirectoryW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "GetProfilesDirectoryW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_wtsapi32_specs[]   = {     { "WTSEnumerateProcessesA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSEnumerateProcessesW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSEnumerateProcessesExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSEnumerateProcessesExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSTerminateProcess", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSEnumerateSessionsA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSEnumerateSessionsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSQueryUserToken", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSDisconnectSession", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSLogoffSession", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSShutdownSystem", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSSendMessageA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSSendMessageW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSOpenServerA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WTSOpenServerW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_winhttp_specs[]    = {     { "WinHttpOpen", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpConnect", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpOpenRequest", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpSendRequest", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpReceiveResponse", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpReadData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpWriteData", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpGetProxyForUrl", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "WinHttpSetOption", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_wininet_specs[]    = {     { "InternetOpenA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetOpenW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetOpenUrlA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetOpenUrlW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetConnectA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetConnectW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpOpenRequestA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpOpenRequestW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpSendRequestA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpSendRequestW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpSendRequestExA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "HttpSendRequestExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetReadFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "InternetWriteFile", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "FtpOpenFileW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_powrprof_specs[]   = {     { "SetSuspendState", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PowerSetActiveScheme", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PowerWriteACValueIndex", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PowerWriteDCValueIndex", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PowerRegisterSuspendResumeNotification", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "CallNtPowerInformation", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };
static const lt_mg_spec_t k_mg_netapi32_specs[]   = {     { "NetServerEnum", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS }, };
static const lt_mg_spec_t k_mg_shlwapi_specs[]    = {     { "SHRegDeleteUSValueW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHRegDeleteEmptyUSKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHDeleteKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHDeleteKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHDeleteValueA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHDeleteValueW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHCopyKeyA", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHCopyKeyW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHEnumKeyExW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "SHEnumValueW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_LSTATUS },
    { "UrlCanonicalizeW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO },
    { "PathFileExistsW", LT_MG_POL_WIN32_FAST, LT_MG_RET_WIN32_ZERO }, };


static const lt_mg_spec_t k_mg_jvm_strict_specs[] = {     { "JNI_CreateJavaVM", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JNI_GetCreatedJavaVMs", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_BeforeHalt", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_EnqueueOperation", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_InitAgentProperties", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_RaiseSignal", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_DumpAllStacks", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_DumpThreads", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_DumpClassListToFile", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_DumpDynamicArchive", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_LoadLibrary", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_UnloadLibrary", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_FindLibraryEntry", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_NativePath", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO },
    { "JVM_GetVmArguments", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetTemporaryDirectory", LT_MG_POL_JVM_STRICT, LT_MG_RET_ZERO }, };
static const lt_mg_spec_t k_mg_jvm_bridge_specs[] = {     { "JVM_StartThread", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindSignal", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_RegisterSignal", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ResumeThread", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_Interrupt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetThreadPriority", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetNativeThreadName", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetAllThreads", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetThreadInterruptEvent", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GC", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetProperties", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_DefineClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_DefineClassWithSource", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_LookupDefineClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_DefineArchivedModules", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_DefineModule", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_AddModuleExports", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_AddModuleExportsToAll", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_AddModuleExportsToAllUnnamed", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_AddReadsModule", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetBootLoaderUnnamedModule", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindClassFromBootLoader", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindClassFromCaller", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindClassFromClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindLoadedClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_FindPrimitiveClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_LatestUserDefinedLoader", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetSystemPackage", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetSystemPackages", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_InitializeFromArchive", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_LookupLambdaProxyClassFromArchive", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_RegisterLambdaProxyClassForArchiving", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_LogLambdaFormInvoker", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassConstantPool", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetSize", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetTagAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetClassAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetClassAtIfLoaded", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetClassRefIndexAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetFieldAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetFieldAtIfLoaded", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetMethodAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetMethodAtIfLoaded", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetMemberRefInfoAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetNameAndTypeRefIndexAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetNameAndTypeRefInfoAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetIntAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetLongAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetFloatAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetDoubleAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetStringAt", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_ConstantPoolGetUTF8At", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassCPEntriesCount", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassCPTypes", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPClassNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPFieldClassNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPFieldModifiers", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPFieldNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPFieldSignatureUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPMethodClassNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPMethodModifiers", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPMethodNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCPMethodSignatureUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassDeclaredConstructors", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassDeclaredFields", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassDeclaredMethods", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassFieldsCount", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassMethodsCount", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassAccessFlags", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassModifiers", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassAnnotations", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassTypeAnnotations", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassInterfaces", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassSignature", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassSigners", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetClassSigners", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetProtectionDomain", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetNestHost", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetNestMembers", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_AreNestMates", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetPermittedSubclasses", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetRecordComponents", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetSimpleBinaryName", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodParameters", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodTypeAnnotations", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxByteCode", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxByteCodeLength", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxExceptionTableEntry", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxExceptionTableLength", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxExceptionsCount", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxLocalsCount", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxMaxStack", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxModifiers", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxNameUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetMethodIxSignatureUTF", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_IsConstructorIx", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_IsVMGeneratedMethodIx", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_InvokeMethod", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_NewInstanceFromConstructor", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_CallStackWalk", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_MoreStackWalk", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetCallerClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetClassContext", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetStackAccessControlContext", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_IsHiddenClass", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_InitClassName", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_NewArray", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_NewMultiArray", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetArrayElement", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetArrayElement", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_GetPrimitiveArrayElement", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO },
    { "JVM_SetPrimitiveArrayElement", LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO }, };

static const uint16_t k_mg_jni_slots[] = {
    5, 6, 7, 8, 9, 12, 13, 14, 18,
    27, 28, 29, 30, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
    64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78,
    79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93,
    94, 95, 96, 97, 98, 99, 100, 101, 102, 103,
    104, 105, 106, 107, 108, 109, 110, 111, 112,
    113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
    129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
    144, 145, 146, 147, 148, 149, 150, 151, 152, 153,
    154, 155, 156, 157, 158, 159, 160, 161, 162,
    215, 216, 219, 222, 223, 224, 225, 226, 227, 229, 230, 231, 233
};

typedef struct {
    const wchar_t      *dll_name;
    const lt_mg_spec_t *specs;
    size_t              count;
    LONG                bit;
} lt_mg_mod_table_t;

static const lt_mg_mod_table_t k_mg_dyn_win32_mods[] = {
    { L"user32.dll",    k_mg_user32_specs,    sizeof(k_mg_user32_specs)/sizeof(k_mg_user32_specs[0]),       (1L << 0)  },
    { L"win32u.dll",    k_mg_win32u_specs,    sizeof(k_mg_win32u_specs)/sizeof(k_mg_win32u_specs[0]),       (1L << 1)  },
    { L"advapi32.dll",  k_mg_advapi32_specs,  sizeof(k_mg_advapi32_specs)/sizeof(k_mg_advapi32_specs[0]),   (1L << 2)  },
    { L"shell32.dll",   k_mg_shell32_specs,   sizeof(k_mg_shell32_specs)/sizeof(k_mg_shell32_specs[0]),     (1L << 3)  },
    { L"psapi.dll",     k_mg_psapi_specs,     sizeof(k_mg_psapi_specs)/sizeof(k_mg_psapi_specs[0]),         (1L << 4)  },
    { L"dbghelp.dll",   k_mg_dbghelp_specs,   sizeof(k_mg_dbghelp_specs)/sizeof(k_mg_dbghelp_specs[0]),     (1L << 5)  },
    { L"ole32.dll",     k_mg_ole32_specs,     sizeof(k_mg_ole32_specs)/sizeof(k_mg_ole32_specs[0]),         (1L << 6)  },
    { L"sechost.dll",   k_mg_sechost_specs,   sizeof(k_mg_sechost_specs)/sizeof(k_mg_sechost_specs[0]),     (1L << 7)  },
    { L"rpcrt4.dll",    k_mg_rpcrt4_specs,    sizeof(k_mg_rpcrt4_specs)/sizeof(k_mg_rpcrt4_specs[0]),       (1L << 8)  },
    { L"combase.dll",   k_mg_combase_specs,   sizeof(k_mg_combase_specs)/sizeof(k_mg_combase_specs[0]),     (1L << 9)  },
    { L"gdi32.dll",     k_mg_gdi32_specs,     sizeof(k_mg_gdi32_specs)/sizeof(k_mg_gdi32_specs[0]),         (1L << 10) },
    { L"gdi32full.dll", k_mg_gdi32full_specs, sizeof(k_mg_gdi32full_specs)/sizeof(k_mg_gdi32full_specs[0]), (1L << 11) },
    { L"ws2_32.dll",    k_mg_ws2_32_specs,    sizeof(k_mg_ws2_32_specs)/sizeof(k_mg_ws2_32_specs[0]),       (1L << 12) },
    { L"crypt32.dll",   k_mg_crypt32_specs,   sizeof(k_mg_crypt32_specs)/sizeof(k_mg_crypt32_specs[0]),     (1L << 13) },
    { L"wintrust.dll",  k_mg_wintrust_specs,  sizeof(k_mg_wintrust_specs)/sizeof(k_mg_wintrust_specs[0]),   (1L << 14) },
    { L"userenv.dll",   k_mg_userenv_specs,   sizeof(k_mg_userenv_specs)/sizeof(k_mg_userenv_specs[0]),     (1L << 15) },
    { L"wtsapi32.dll",  k_mg_wtsapi32_specs,  sizeof(k_mg_wtsapi32_specs)/sizeof(k_mg_wtsapi32_specs[0]),   (1L << 16) },
    { L"winhttp.dll",   k_mg_winhttp_specs,   sizeof(k_mg_winhttp_specs)/sizeof(k_mg_winhttp_specs[0]),     (1L << 17) },
    { L"wininet.dll",   k_mg_wininet_specs,   sizeof(k_mg_wininet_specs)/sizeof(k_mg_wininet_specs[0]),     (1L << 18) },
    { L"powrprof.dll",  k_mg_powrprof_specs,  sizeof(k_mg_powrprof_specs)/sizeof(k_mg_powrprof_specs[0]),   (1L << 19) },
    { L"netapi32.dll",  k_mg_netapi32_specs,  sizeof(k_mg_netapi32_specs)/sizeof(k_mg_netapi32_specs[0]),   (1L << 20) },
    { L"shlwapi.dll",   k_mg_shlwapi_specs,   sizeof(k_mg_shlwapi_specs)/sizeof(k_mg_shlwapi_specs[0]),     (1L << 21) }
};

static int lt_mg_addr_in_jvm(void *addr) {
    return lt_addr_in_module(addr, LT_MOD(mod_jvm));
}

static int lt_mg_try_register_ga_heaps(uintptr_t heaps_arr, uint64_t len_off, uint64_t data_off,
                                       uint64_t ch_mem, uint64_t vs_low, uint64_t vs_high) {
    if (!lt_tguard_readable((const void *)(heaps_arr + (uintptr_t)len_off), 4u)
            || !lt_tguard_readable((const void *)(heaps_arr + (uintptr_t)data_off), sizeof(void *))) {
        return 0;
    }
    int32_t len = *(const int32_t *)(heaps_arr + (uintptr_t)len_off);
    uintptr_t data = *(const uintptr_t *)(heaps_arr + (uintptr_t)data_off);
    if (len <= 0 || len > 16 || data < 0x10000ULL) return 0;
    int added = 0;
    for (int32_t i = 0; i < len; ++i) {
        if (!lt_tguard_readable((const void *)(data + (size_t)i * sizeof(void *)), sizeof(void *))) break;
        uintptr_t heap = *(const uintptr_t *)(data + (size_t)i * sizeof(void *));
        if (heap < 0x10000ULL) continue;
        uintptr_t mem = heap + (uintptr_t)ch_mem;
        if (!lt_tguard_readable((const void *)(mem + (uintptr_t)vs_low), sizeof(uintptr_t))
                || !lt_tguard_readable((const void *)(mem + (uintptr_t)vs_high), sizeof(uintptr_t))) {
            continue;
        }
        uintptr_t lo = *(const uintptr_t *)(mem + (uintptr_t)vs_low);
        uintptr_t hi = *(const uintptr_t *)(mem + (uintptr_t)vs_high);
        if (lo > 0x10000ULL && hi > lo && (hi - lo) <= (1ULL << 34)) {
            lt_register_codeheap(mem, (size_t)vs_low, (size_t)vs_high);
            added++;
        }
    }
    return added;
}

static volatile LONG g_mg_ch_reg_busy = 0;

static void lt_mg_autoregister_codeheaps(const lt_disk_jvm_t *img) {
    if (!img || !img->mapped) return;
    if (InterlockedCompareExchange(&g_tguard.codeheap_count, 0, 0) > 0) return;
    if (InterlockedCompareExchange(&g_mg_ch_reg_busy, 1, 0) != 0) return;
    uint64_t cc_addr = 0, ch_mem = 0, vs_low = 0, vs_high = 0, ga_len = 0, ga_data = 0, off = 0;
    if (!lt_tier0_vmstruct(img, "CodeCache", "_heaps", NULL, &cc_addr) || cc_addr < 0x10000ULL) {
        InterlockedExchange(&g_mg_ch_reg_busy, 0);
        return;
    }
    ch_mem  = lt_tier0_vmstruct(img, "CodeHeap", "_memory", &off, NULL) ? off : 0x8u;
    vs_low  = lt_tier0_vmstruct(img, "VirtualSpace", "_low", &off, NULL) ? off : 0x10u;
    vs_high = lt_tier0_vmstruct(img, "VirtualSpace", "_high", &off, NULL) ? off : 0x18u;
    if (lt_tier0_vmstruct(img, "GrowableArrayBase", "_len", &off, NULL)
            || lt_tier0_vmstruct(img, "GenericGrowableArray", "_len", &off, NULL)) {
        ga_len = off;
    } else {
        ga_len = 0u;
    }
    if (lt_tier0_vmstruct(img, "GrowableArrayView<CodeHeap*>", "_data", &off, NULL)
            || lt_tier0_vmstruct(img, "GrowableArray<CodeHeap*>", "_data", &off, NULL)) {
        ga_data = off;
    } else {
        ga_data = 8u;
    }
    if (!lt_tguard_readable((const void *)(uintptr_t)cc_addr, sizeof(void *))) {
        InterlockedExchange(&g_mg_ch_reg_busy, 0);
        return;
    }
    uintptr_t heaps_arr = *(const uintptr_t *)(uintptr_t)cc_addr;
    if (heaps_arr < 0x10000ULL) {
        InterlockedExchange(&g_mg_ch_reg_busy, 0);
        return;
    }
    if (lt_mg_try_register_ga_heaps(heaps_arr, ga_len, ga_data, ch_mem, vs_low, vs_high) <= 0) {
        if (lt_mg_try_register_ga_heaps(heaps_arr, 0u, 8u, ch_mem, vs_low, vs_high) <= 0) {
            if (lt_mg_try_register_ga_heaps(heaps_arr, 0u, 16u, ch_mem, vs_low, vs_high) <= 0) {
                (void)lt_mg_try_register_ga_heaps(heaps_arr, 8u, 16u, ch_mem, vs_low, vs_high);
            }
        }
    }
    InterlockedExchange(&g_mg_ch_reg_busy, 0);
}

static void lt_100billion_install_all(lt_vm_t *vm, const struct jvmtiInterface_1_ *jvmti_vt) {
    if (InterlockedCompareExchange(&g_mg_jvm_done, 1, 0) != 0) return;
    if (!lt_mg_ensure_storage()) return;
    if (g_shield.disk_jvm.mapped) {
        lt_mg_autoregister_codeheaps(&g_shield.disk_jvm);
    }

    AcquireSRWLockExclusive(&g_mg_lock);
    lt_enter_own();
    if (g_tguard.priv_ssn_slab) {
        DWORD oldp = 0;
        lt_vm_protect(g_tguard.priv_ssn_slab, 16384u, PAGE_EXECUTE_READWRITE, &oldp);
    }
    lt_mg_table_begin_write();

    LONG n_nt = 0, n_w32 = 0, n_jvm = 0;


    if (g_tguard.mod_ntdll) {
        n_nt += lt_mg_queue_export_list(g_tguard.mod_ntdll, k_mg_ntdll_specs,
                sizeof(k_mg_ntdll_specs) / sizeof(k_mg_ntdll_specs[0]), LT_MG_CAT_NTDLL);
    }


    if (g_tguard.mod_kernelbase) {
        n_w32 += lt_mg_queue_export_list(g_tguard.mod_kernelbase, k_mg_kernelbase_specs,
                sizeof(k_mg_kernelbase_specs) / sizeof(k_mg_kernelbase_specs[0]), LT_MG_CAT_WIN32);
    }
    if (g_tguard.mod_kernel32) {
        n_w32 += lt_mg_queue_export_list(g_tguard.mod_kernel32, k_mg_kernel32_specs,
                sizeof(k_mg_kernel32_specs) / sizeof(k_mg_kernel32_specs[0]), LT_MG_CAT_WIN32);
    }
    if (g_tguard.mod_ucrtbase) {
        n_w32 += lt_mg_queue_export_list(g_tguard.mod_ucrtbase, k_mg_ucrtbase_specs,
                sizeof(k_mg_ucrtbase_specs) / sizeof(k_mg_ucrtbase_specs[0]), LT_MG_CAT_WIN32);
    }
    if (g_tguard.mod_msvcrt) {
        n_w32 += lt_mg_queue_export_list(g_tguard.mod_msvcrt, k_mg_msvcrt_specs,
                sizeof(k_mg_msvcrt_specs) / sizeof(k_mg_msvcrt_specs[0]), LT_MG_CAT_WIN32);
    }
    for (size_t i = 0; i < sizeof(k_mg_dyn_win32_mods) / sizeof(k_mg_dyn_win32_mods[0]); ++i) {
        HMODULE h = GetModuleHandleW(k_mg_dyn_win32_mods[i].dll_name);
        if (h) {
            n_w32 += lt_mg_queue_export_list(h, k_mg_dyn_win32_mods[i].specs,
                    k_mg_dyn_win32_mods[i].count, LT_MG_CAT_WIN32);
            InterlockedOr(&g_mg_def_mask, k_mg_dyn_win32_mods[i].bit);
        }
    }


    HMODULE hJvm = g_tguard.mod_jvm ? g_tguard.mod_jvm : GetModuleHandleW(L"jvm.dll");
    if (hJvm) {
        n_jvm += lt_mg_queue_export_list(hJvm, k_mg_jvm_strict_specs,
                sizeof(k_mg_jvm_strict_specs) / sizeof(k_mg_jvm_strict_specs[0]), LT_MG_CAT_JVM);
        n_jvm += lt_mg_queue_export_list(hJvm, k_mg_jvm_bridge_specs,
                sizeof(k_mg_jvm_bridge_specs) / sizeof(k_mg_jvm_bridge_specs[0]), LT_MG_CAT_JVM);
    }
    if (vm && lt_tguard_readable(vm, sizeof(void *)) && *vm && lt_tguard_readable(*vm, 8u * sizeof(void *))) {
        void *const *vm_vt = *(void *const *const *)vm;
        const uint16_t vm_slots[] = { 3, 4, 5, 7 };
        for (size_t i = 0; i < sizeof(vm_slots) / sizeof(vm_slots[0]); ++i) {
            void *fn = vm_vt[vm_slots[i]];
            if (fn && lt_mg_addr_in_jvm(fn)) {
                if (lt_mg_queue_one(fn, LT_MG_POL_JNI_FN, LT_MG_RET_JNI_ERR, LT_MG_CAT_JVM)) {
                    n_jvm++;
                }
            }
        }
        void *jenv = NULL;
        if ((*vm)->GetEnv && (*vm)->GetEnv(vm, &jenv, LT_RT_VERSION_1_6) == LT_VM_OK
                && jenv && lt_tguard_readable(jenv, sizeof(void *))) {
            void *const *jni_vt = *(void *const *const *)jenv;
            if (jni_vt && lt_tguard_readable(jni_vt, 236u * sizeof(void *))) {
                for (size_t i = 0; i < sizeof(k_mg_jni_slots) / sizeof(k_mg_jni_slots[0]); ++i) {
                    uint16_t sidx = k_mg_jni_slots[i];
                    void *fn = jni_vt[sidx];
                    if (fn && lt_mg_addr_in_jvm(fn)) {
                        uint8_t rk = (sidx == 215 || sidx == 216 || sidx == 219)
                                ? LT_MG_RET_JNI_ERR : LT_MG_RET_ZERO;
                        if (lt_mg_queue_one(fn, LT_MG_POL_JNI_FN, rk, LT_MG_CAT_JVM)) {
                            n_jvm++;
                        }
                    }
                }
            }
        }
    }
    if (jvmti_vt && lt_tguard_readable(jvmti_vt, sizeof(struct jvmtiInterface_1_))) {
        void *const *vt_arr = (void *const *)jvmti_vt;
        size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
        for (size_t i = 1; i < nslots; ++i) {
            void *fn = vt_arr[i];
            if (!fn || !lt_mg_addr_in_jvm(fn)) continue;
            if (fn == (void *)jvmti_vt->Allocate || fn == (void *)jvmti_vt->Deallocate) continue;
            if (lt_mg_queue_one(fn, LT_MG_POL_JVMTI_FN, LT_MG_RET_JVMTI_DENIED, LT_MG_CAT_JVM)) {
                n_jvm++;
            }
        }
    }

    if (hJvm && g_shield.disk_jvm.mapped) {
        n_jvm += lt_ji_install_all_internals(hJvm, &g_shield.disk_jvm);
    }

    lt_mg_table_end_write();
    if (n_nt > 0 || n_w32 > 0 || n_jvm > 0) {
        MH_EnableHook(MH_ALL_HOOKS);
        MH_SealAll();
    }
    if (n_nt > 0) {
        lt_seal_private_syscall_slab();
    }
    InterlockedExchangeAdd(&g_mg_ntdll_installed, n_nt);
    InterlockedExchangeAdd(&g_mg_win32_installed, n_w32);
    InterlockedExchangeAdd(&g_mg_jvm_installed, n_jvm);
    InterlockedExchange(&g_mg_nt_w32_done, 1);
    lt_leave_own();
    ReleaseSRWLockExclusive(&g_mg_lock);
}


static void lt_100billion_check_deferred_dlls(void) {
    if (!InterlockedCompareExchange(&g_mg_inited, 0, 0)) return;
    if (InterlockedExchange(&g_mg_need_deferred, 0) == 0) return;

    LONG mask = InterlockedCompareExchange(&g_mg_def_mask, 0, 0);
    LONG allMask = (1L << (sizeof(k_mg_dyn_win32_mods) / sizeof(k_mg_dyn_win32_mods[0]))) - 1L;
    if ((mask & allMask) == allMask) return;

    AcquireSRWLockExclusive(&g_mg_lock);
    lt_enter_own();
    lt_mg_table_begin_write();
    LONG added = 0;

    for (size_t i = 0; i < sizeof(k_mg_dyn_win32_mods) / sizeof(k_mg_dyn_win32_mods[0]); ++i) {
        if ((mask & k_mg_dyn_win32_mods[i].bit) != 0) continue;
        HMODULE h = GetModuleHandleW(k_mg_dyn_win32_mods[i].dll_name);
        if (h) {
            added += lt_mg_queue_export_list(h, k_mg_dyn_win32_mods[i].specs,
                    k_mg_dyn_win32_mods[i].count, LT_MG_CAT_WIN32);
            InterlockedOr(&g_mg_def_mask, k_mg_dyn_win32_mods[i].bit);
        }
    }

    lt_mg_table_end_write();
    if (added > 0) {
        MH_EnableHook(MH_ALL_HOOKS);
        MH_SealAll();
        InterlockedExchangeAdd(&g_mg_win32_installed, added);
    }
    lt_leave_own();
    ReleaseSRWLockExclusive(&g_mg_lock);
}

static uint64_t lt_100billion_get_packed_counts(void) {
    uint64_t nt_tot  = (uint64_t)(uint32_t)(g_tguard.hooked_ntdll_exact + g_mg_ntdll_installed);
    uint64_t w32_tot = (uint64_t)(uint32_t)(g_tguard.hooked_win32_exact + g_mg_win32_installed);
    uint64_t jvm_tot = (uint64_t)(uint32_t)(g_tguard.hooked_jvm + g_shield.hooked_core
            + g_shield.hooked_internals + g_shield.hooked_wrappers + g_mg_jvm_installed);
    return ((nt_tot & 0xFFFFFu) << 40) | ((w32_tot & 0xFFFFFu) << 20) | (jvm_tot & 0xFFFFFu);
}

#endif