#ifndef LT_KS_JVMTI_EXT_H
#define LT_KS_JVMTI_EXT_H

#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>





#define KS_MAX_JVMTI_THUNKS 320u
#define KS_VMOP_CACHE_SIZE  128

static int lt_install_hook(void *target, void *detour, void **orig_out);
static inline int lt_is_self_scope(void) { return lt_get_self_depth() > 0; }

typedef struct {
    void    *orig;
    uint16_t slot;
    uint16_t is_internal;
    uint32_t _pad;
} KsJvmtiThunkDesc;

typedef union __attribute__((aligned(4096))) {
    struct {
        struct jvmtiInterface_1_ sealed_vtbl;
        DWORD                    live_vtable_orig_prot;
        int                      sealed_vtbl_ready;
        volatile LONG            restamped_count;
        void                    *vm_op_evaluate;
        void                    *post_cflh_fn;
        void                    *fn_is_valid;
        uintptr_t                jvmti_phase_addr;
        int                      type_vft_slot;
        int                      name_vft_slot;
        int                      doit_vft_slot;
        uint8_t                  redef_type_id;
    } s;
    uint8_t pad[8192];
} KsRoJvmtiExtPage;
_Static_assert(sizeof(((KsRoJvmtiExtPage *)0)->s) <= sizeof(((KsRoJvmtiExtPage *)0)->pad), "KsRoJvmtiExtPage pad");

static KsRoJvmtiExtPage g_ks_jvmti_ext = { .s = {
    .live_vtable_orig_prot = PAGE_READONLY,
    .type_vft_slot = -1,
    .name_vft_slot = -1,
    .doit_vft_slot = -1
} };
static SRWLOCK g_ks_jvmti_ext_lock = SRWLOCK_INIT;
static volatile LONG g_ks_restamped_count = 0;

typedef union __attribute__((aligned(4096))) {
    struct {
        KsJvmtiThunkDesc descs[KS_MAX_JVMTI_THUNKS];
        uint32_t         count;
    } s;
    uint8_t pad[8192];
} KsJvmtiThunkPage;
_Static_assert(sizeof(((KsJvmtiThunkPage *)0)->s) <= sizeof(((KsJvmtiThunkPage *)0)->pad), "KsJvmtiThunkPage pad");
static KsJvmtiThunkPage g_ks_thunk_page;

typedef struct {
    void *vftable;
    int   verdict;
} KsVmOpCacheEntry;

typedef union __attribute__((aligned(4096))) {
    struct {
        KsVmOpCacheEntry entries[KS_VMOP_CACHE_SIZE];
        volatile LONG    count;
    } s;
    uint8_t pad[4096];
} KsVmOpCachePage;
_Static_assert(sizeof(((KsVmOpCachePage *)0)->s) <= sizeof(((KsVmOpCachePage *)0)->pad), "KsVmOpCachePage pad");
static KsVmOpCachePage g_ks_vmop_page;
static SRWLOCK g_ks_vmop_cache_lock = SRWLOCK_INIT;

typedef void       (*pfn_ks_vm_thread_execute)(void *);
typedef void       (*pfn_ks_vm_op_evaluate)(void *);
typedef jvmtiError (*pfn_ks_vm_redef_load)(void *, void *);
typedef void       (*pfn_ks_vm_redef_single)(void *, void *, void *, void *);
typedef uint8_t    (*pfn_ks_jvmti_is_valid)(void *);
typedef void       (*pfn_ks_post_cflh)(void *, void *, void *, void *, void *, void *);

static pfn_ks_vm_thread_execute g_orig_ks_vm_thread_execute = NULL;
static pfn_ks_vm_op_evaluate    g_orig_ks_vm_op_evaluate = NULL;
static pfn_ks_vm_redef_load     g_orig_ks_vm_redef_load = NULL;
static pfn_ks_vm_redef_single   g_orig_ks_vm_redef_single = NULL;
static pfn_ks_jvmti_is_valid    g_orig_ks_jvmti_is_valid = NULL;
static pfn_ks_post_cflh         g_orig_ks_post_cflh = NULL;

static void ks_jvmti_ext_begin_write(void) {
    AcquireSRWLockExclusive(&g_ks_jvmti_ext_lock);
    lt_ks_ro_write_enter();
    DWORD oldp = 0;
    lt_vm_protect(&g_ks_jvmti_ext, sizeof(g_ks_jvmti_ext), PAGE_READWRITE, &oldp);
    lt_vm_protect(&g_ks_thunk_page, sizeof(g_ks_thunk_page), PAGE_READWRITE, &oldp);
}

static void ks_jvmti_ext_end_write(void) {
    MemoryBarrier();
    DWORD tmp = 0;
    lt_vm_protect(&g_ks_thunk_page, sizeof(g_ks_thunk_page), PAGE_READONLY, &tmp);
    lt_vm_protect(&g_ks_jvmti_ext, sizeof(g_ks_jvmti_ext), PAGE_READONLY, &tmp);
    lt_ks_ro_write_leave();
    ReleaseSRWLockExclusive(&g_ks_jvmti_ext_lock);
}


static jvmtiError LT_CALL ks_sealed_jvmti_reject(jvmtiEnv *env) {
    (void)env;
    InterlockedIncrement64(&g_shield.blocked_calls);
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_loaded_classes(jvmtiEnv *env, lt_i32 *cnt, lt_ref **cls) {
    (void)env;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (cls) *cls = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_cl_classes(jvmtiEnv *env, lt_ref cl, lt_i32 *cnt, lt_ref **cls) {
    (void)env; (void)cl;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (cls) *cls = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_all_threads(jvmtiEnv *env, lt_i32 *cnt, lt_ref **thr) {
    (void)env;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (thr) *thr = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_bytecodes(jvmtiEnv *env, void *m, lt_i32 *cnt, unsigned char **bc) {
    (void)env; (void)m;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (bc) *bc = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_cpool(jvmtiEnv *env, lt_ref c, lt_i32 *cc, lt_i32 *bc, unsigned char **cp) {
    (void)env; (void)c;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cc) *cc = 0;
    if (bc) *bc = 0;
    if (cp) *cp = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_tag(jvmtiEnv *env, lt_ref o, int64_t *tag_ptr) {
    (void)env; (void)o;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (tag_ptr) *tag_ptr = 0;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_objs_tags(jvmtiEnv *env, lt_i32 tc, const int64_t *t, lt_i32 *c, lt_ref **o, int64_t **to) {
    (void)env; (void)tc; (void)t;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (c) *c = 0;
    if (o) *o = NULL;
    if (to) *to = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_class_sig(jvmtiEnv *env, lt_ref c, char **sig, char **gen) {
    (void)env; (void)c;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (sig) *sig = NULL;
    if (gen) *gen = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_class_methods(jvmtiEnv *env, lt_ref c, lt_i32 *cnt, void ***m) {
    (void)env; (void)c;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (m) *m = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_class_fields(jvmtiEnv *env, lt_ref c, lt_i32 *cnt, void ***f) {
    (void)env; (void)c;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (cnt) *cnt = 0;
    if (f) *f = NULL;
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_caps(jvmtiEnv *env, jvmtiCapabilities *caps) {
    (void)env;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (caps) memset(caps, 0, sizeof(*caps));
    return JVMTI_ERROR_ACCESS_DENIED;
}
static jvmtiError LT_CALL ks_sealed_get_phase(jvmtiEnv *env, lt_i32 *ph) {
    (void)env;
    InterlockedIncrement64(&g_shield.blocked_calls);
    if (ph) *ph = 8;
    return JVMTI_ERROR_ACCESS_DENIED;
}

static uint32_t ks_init_sealed_and_denied_vtables(void) {
    if (!g_shield.true_vtable_ready) return 0u;
    size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
    const void *const *true_slots = (const void *const *)&g_shield.true_vtable;
    uint32_t sealed_count = 0u;

    ks_jvmti_ext_begin_write();
    void **seal_slots = (void **)&g_ks_jvmti_ext.s.sealed_vtbl;
    void **deny_slots = (void **)&g_shield.denied_vtable;
    memset(&g_ks_jvmti_ext.s.sealed_vtbl, 0, sizeof(g_ks_jvmti_ext.s.sealed_vtbl));
    memset(&g_shield.denied_vtable, 0, sizeof(g_shield.denied_vtable));
    for (size_t i = 0; i < nslots; ++i) {
        if (true_slots[i] != NULL) {
            seal_slots[i] = (void *)ks_sealed_jvmti_reject;
            deny_slots[i] = (void *)ks_sealed_jvmti_reject;
            sealed_count++;
        }
    }

    g_ks_jvmti_ext.s.sealed_vtbl.Allocate = g_shield.true_vtable.Allocate;
    g_ks_jvmti_ext.s.sealed_vtbl.Deallocate = g_shield.true_vtable.Deallocate;
    g_shield.denied_vtable.Allocate = g_shield.true_vtable.Allocate;
    g_shield.denied_vtable.Deallocate = g_shield.true_vtable.Deallocate;
    if (sealed_count >= 2u) sealed_count -= 2u;

    g_ks_jvmti_ext.s.sealed_vtbl.GetLoadedClasses = (void *)ks_sealed_get_loaded_classes;
    g_ks_jvmti_ext.s.sealed_vtbl.GetClassLoaderClasses = (void *)ks_sealed_get_cl_classes;
    g_ks_jvmti_ext.s.sealed_vtbl.GetAllThreads = (void *)ks_sealed_get_all_threads;
    g_ks_jvmti_ext.s.sealed_vtbl.GetBytecodes = (void *)ks_sealed_get_bytecodes;
    g_ks_jvmti_ext.s.sealed_vtbl.GetConstantPool = (void *)ks_sealed_get_cpool;
    g_ks_jvmti_ext.s.sealed_vtbl.GetTag = (void *)ks_sealed_get_tag;
    g_ks_jvmti_ext.s.sealed_vtbl.GetObjectsWithTags = (void *)ks_sealed_get_objs_tags;
    g_ks_jvmti_ext.s.sealed_vtbl.GetClassSignature = (void *)ks_sealed_get_class_sig;
    g_ks_jvmti_ext.s.sealed_vtbl.GetClassMethods = (void *)ks_sealed_get_class_methods;
    g_ks_jvmti_ext.s.sealed_vtbl.GetClassFields = (void *)ks_sealed_get_class_fields;
    g_ks_jvmti_ext.s.sealed_vtbl.GetCapabilities = (void *)ks_sealed_get_caps;
    g_ks_jvmti_ext.s.sealed_vtbl.GetPhase = (void *)ks_sealed_get_phase;

    g_shield.denied_vtable.GetLoadedClasses = (void *)ks_sealed_get_loaded_classes;
    g_shield.denied_vtable.GetClassLoaderClasses = (void *)ks_sealed_get_cl_classes;
    g_shield.denied_vtable.GetAllThreads = (void *)ks_sealed_get_all_threads;
    g_shield.denied_vtable.GetBytecodes = (void *)ks_sealed_get_bytecodes;
    g_shield.denied_vtable.GetConstantPool = (void *)ks_sealed_get_cpool;
    g_shield.denied_vtable.GetTag = (void *)ks_sealed_get_tag;
    g_shield.denied_vtable.GetObjectsWithTags = (void *)ks_sealed_get_objs_tags;
    g_shield.denied_vtable.GetClassSignature = (void *)ks_sealed_get_class_sig;
    g_shield.denied_vtable.GetClassMethods = (void *)ks_sealed_get_class_methods;
    g_shield.denied_vtable.GetClassFields = (void *)ks_sealed_get_class_fields;
    g_shield.denied_vtable.GetCapabilities = (void *)ks_sealed_get_caps;
    g_shield.denied_vtable.GetPhase = (void *)ks_sealed_get_phase;
    ks_jvmti_ext_end_write();
    return sealed_count;
}

static uint32_t ks_seal_global_jvmti_vtable(uint32_t expected_slots) {
    if (!g_shield.live_jvmti_vtable || expected_slots == 0u) return 0u;
    size_t vsz = sizeof(struct jvmtiInterface_1_);
    DWORD oldp = 0, tmp = 0;
    MEMORY_BASIC_INFORMATION mbi;
    if (lt_vm_query(g_shield.live_jvmti_vtable, &mbi, sizeof(mbi)) == sizeof(mbi)) {
        ks_jvmti_ext_begin_write();
        g_ks_jvmti_ext.s.live_vtable_orig_prot = mbi.Protect ? mbi.Protect : PAGE_READONLY;
        ks_jvmti_ext_end_write();
    }
    if (!lt_vm_protect(g_shield.live_jvmti_vtable, vsz, PAGE_READWRITE, &oldp)) {
        return 0u;
    }
    memcpy(g_shield.live_jvmti_vtable, &g_ks_jvmti_ext.s.sealed_vtbl, vsz);
    MemoryBarrier();
    lt_vm_protect(g_shield.live_jvmti_vtable, vsz, g_ks_jvmti_ext.s.live_vtable_orig_prot, &tmp);
    lt_register_protected_range((uintptr_t)g_shield.live_jvmti_vtable, vsz, PAGE_READONLY);
    ks_jvmti_ext_begin_write();
    g_ks_jvmti_ext.s.sealed_vtbl_ready = 1;
    ks_jvmti_ext_end_write();
    return expected_slots;
}

static void ks_restamp_global_jvmti_vtable(void) {
    if (!g_ks_jvmti_ext.s.sealed_vtbl_ready || !g_shield.live_jvmti_vtable) return;
    size_t vsz = sizeof(struct jvmtiInterface_1_);
    if (!lt_mem_readable(g_shield.live_jvmti_vtable, vsz)) return;
    if (memcmp(g_shield.live_jvmti_vtable, &g_ks_jvmti_ext.s.sealed_vtbl, vsz) != 0) {
        DWORD oldp = 0, tmp = 0;
        if (lt_vm_protect(g_shield.live_jvmti_vtable, vsz, PAGE_READWRITE, &oldp)) {
            memcpy(g_shield.live_jvmti_vtable, &g_ks_jvmti_ext.s.sealed_vtbl, vsz);
            MemoryBarrier();
            lt_vm_protect(g_shield.live_jvmti_vtable, vsz, PAGE_READONLY, &tmp);
            InterlockedIncrement(&g_ks_restamped_count);
            ks_enqueue_async_log(1u, (uintptr_t)g_shield.live_jvmti_vtable, 0, 0, "KS_RESTAMP_GLOBAL_JVMTI_VTBL");
        }
    }
}


static int ks_looks_like_jvmti_env_ext(const void *ptr) {
    if (!ptr || ((uintptr_t)ptr & 7u) != 0 || (uintptr_t)ptr < 0x10000ULL) return 0;
    if (!lt_mem_readable(ptr, 0x20u)) return 0;
    const uint8_t *p = (const uint8_t *)ptr;
    size_t off_m = g_shield.layout.valid ? g_shield.layout.off_magic : 8u;
    uint32_t m1 = 0, m2 = 0;
    memcpy(&m1, p + off_m, 4);
    if (m1 == 0x71EEu || m1 == 0xDEADu || m1 == 0xDEFCu) return 1;
    if (off_m >= 8u && lt_mem_readable(p - 8u, 0x20u)) {
        memcpy(&m2, p + off_m - 8u, 4);
        if (m2 == 0x71EEu || m2 == 0xDEADu || m2 == 0xDEFCu) return 1;
    }
    return 0;
}

static int ks_is_jvmti_ext_authorized(const void *env_ptr, void *caller) {
    if (lt_get_self_depth() > 0 || lt_is_own_tls() || lt_is_self_caller(caller)) return 1;
    if (lt_is_own_env_ptr(env_ptr)) return 1;
    if (g_shield.disk_jvm.mapped && lt_in_jvm_ptr(&g_shield.disk_jvm, caller)) return 1;
    if (g_tguard.mod_java && lt_addr_in_module(caller, g_tguard.mod_java)) return 1;
    return 0;
}

void *ks_jvmti_thunk_gate(uint32_t idx, const void *env_or_this, void *caller) {
    if (idx >= g_ks_thunk_page.s.count || idx >= KS_MAX_JVMTI_THUNKS) return NULL;
    const KsJvmtiThunkDesc *d = &g_ks_thunk_page.s.descs[idx];
    if (!d->orig) return NULL;
    if (ks_is_jvmti_ext_authorized(env_or_this, caller)) {
        return d->orig;
    }
    if (d->is_internal && g_shield.disk_jvm.mapped && lt_in_jvm_ptr(&g_shield.disk_jvm, caller) &&
        !ks_looks_like_jvmti_env_ext(env_or_this)) {
        return d->orig;
    }
    InterlockedIncrement64(&g_shield.blocked_calls);
    ks_enqueue_async_log(1u, (uintptr_t)env_or_this, (uintptr_t)caller, d->slot, "KS_JVMTI_THUNK_DENY");
    return NULL;
}

#if defined(_M_X64) || defined(__x86_64__)
extern const uint8_t ks_jvmti_thunk_table[];
extern void ks_jvmti_thunk_common(void);
__asm__ (
    ".text\n"
    ".p2align 4\n"
    ".globl ks_jvmti_thunk_common\n"
    "ks_jvmti_thunk_common:\n"
    "  pushq %rax\n"
    "  pushq %rcx\n"
    "  pushq %rdx\n"
    "  pushq %r8\n"
    "  pushq %r9\n"
    "  subq  $96, %rsp\n"
    "  movaps %xmm0, 32(%rsp)\n"
    "  movaps %xmm1, 48(%rsp)\n"
    "  movaps %xmm2, 64(%rsp)\n"
    "  movaps %xmm3, 80(%rsp)\n"
    "  movl  128(%rsp), %ecx\n"
    "  movq  120(%rsp), %rdx\n"
    "  movq  136(%rsp), %r8\n"
    "  call  ks_jvmti_thunk_gate\n"
    "  movaps 32(%rsp), %xmm0\n"
    "  movaps 48(%rsp), %xmm1\n"
    "  movaps 64(%rsp), %xmm2\n"
    "  movaps 80(%rsp), %xmm3\n"
    "  addq  $96, %rsp\n"
    "  popq  %r9\n"
    "  popq  %r8\n"
    "  popq  %rdx\n"
    "  popq  %rcx\n"
    "  addq  $8, %rsp\n"
    "  testq %rax, %rax\n"
    "  jz    1f\n"
    "  jmpq  *%rax\n"
    "1:\n"
    "  movl  $111, %eax\n"
    "  ret\n"
    ".p2align 4\n"
    ".globl ks_jvmti_thunk_table\n"
    "ks_jvmti_thunk_table:\n"
    ".set _ks_ti, 0\n"
    ".rept 320\n"
    "  movl $_ks_ti, %eax\n"
    "  jmp  ks_jvmti_thunk_common\n"
    "  .p2align 4, 0xCC\n"
    ".set _ks_ti, _ks_ti + 1\n"
    ".endr\n"
);
#endif


static uint32_t ks_count_disk_callers(const lt_disk_jvm_t *img, uintptr_t target, uint32_t stop_at) {
    if (!img || !img->mapped || !target || !lt_in_jvm(img, target)) return 9999u;
    uint32_t scan_end = img->data_rva > 0x1000u ? img->data_rva : img->image_size;
    if (scan_end > img->image_size) scan_end = img->image_size;
    if (scan_end < 0x1005u) return 9999u;
    const uint8_t *base = img->mapped;
    uint32_t cnt = 0u;
    for (uint32_t rva = 0x1000u; rva + 5u <= scan_end; ++rva) {
        if (base[rva] == 0xE8u) {
            int32_t rel = 0;
            memcpy(&rel, base + rva + 1u, 4);
            uintptr_t dst = img->base + (uintptr_t)rva + 5u + (intptr_t)rel;
            if (dst == target && ++cnt >= stop_at) return cnt;
        }
    }
    return cnt;
}

static int ks_contains_uptr(const uintptr_t *arr, size_t n, uintptr_t v) {
    for (size_t i = 0; i < n; ++i) {
        if (arr[i] == v) return 1;
    }
    return 0;
}

static const char *ks_decode_vft_name_fn(uintptr_t fn_addr) {
    if (!fn_addr || !g_shield.disk_jvm.mapped || !lt_in_jvm(&g_shield.disk_jvm, fn_addr)) return NULL;
    const uint8_t *nf = lt_clean_ptr(&g_shield.disk_jvm, fn_addr, 12u);
    if (nf && nf[0] == 0x48u && nf[1] == 0x8Du && nf[2] == 0x05u && nf[7] == 0xC3u) {
        int32_t disp = 0;
        memcpy(&disp, nf + 3, 4);
        uintptr_t sa = fn_addr + 7u + (intptr_t)disp;
        const char *s = (const char *)lt_clean_ptr(&g_shield.disk_jvm, sa, 32u);
        if (s && s[0] >= 0x20 && s[0] <= 0x7E) return s;
    }
    return NULL;
}

static void ks_discover_extra_jvm_targets(const lt_disk_jvm_t *img, void *w_redef) {
    if (!img || !img->mapped) return;
    ks_jvmti_ext_begin_write();
    if (g_shield.vm_redef.vftable) {
        uintptr_t slots[16];
        if (lt_read_clean(img, (uintptr_t)g_shield.vm_redef.vftable, slots, sizeof(slots))) {
            for (int ds = 0; ds < 8; ++ds) {
                if ((void *)slots[ds] == g_shield.vm_redef.doit) {
                    g_ks_jvmti_ext.s.doit_vft_slot = ds;
                    break;
                }
            }
            for (int ns = 0; ns < 16; ++ns) {
                if (!lt_in_jvm(img, slots[ns])) continue;
                const uint8_t *nf = lt_clean_ptr(img, slots[ns], 8u);
                if (nf && nf[0] == 0x48u && nf[1] == 0x8Du && nf[2] == 0x05u && nf[7] == 0xC3u) {
                    int32_t disp = 0;
                    memcpy(&disp, nf + 3, 4);
                    uintptr_t sa = slots[ns] + 7u + (intptr_t)disp;
                    const char *s = (const char *)lt_clean_ptr(img, sa, 16u);
                    if (s && strncmp(s, "RedefineClasses", 15) == 0) {
                        g_ks_jvmti_ext.s.name_vft_slot = ns;
                        break;
                    }
                }
            }
        }
    }

    if (g_shield.vm_redef.vmthread_execute && g_ks_jvmti_ext.s.doit_vft_slot >= 0 &&
        !g_ks_jvmti_ext.s.vm_op_evaluate) {
        lt_call_site_t calls[128];
        size_t n = lt_scan_fn_calls_full(img, g_shield.vm_redef.vmthread_execute, calls, 128);
        uint8_t want_disp = (uint8_t)(g_ks_jvmti_ext.s.doit_vft_slot * 8);
        for (size_t i = 0; i < n; ++i) {
            uintptr_t cand = calls[i].target;
            uint32_t fsz = lt_fn_pdata_size(img, cand);
            if (fsz < 48u || fsz > 512u) continue;
            const uint8_t *code = lt_clean_ptr(img, cand, fsz);
            if (!code) continue;
            int found = 0;
            for (size_t pos = 0; pos + 3u <= fsz; ) {
                hde64s hs;
                unsigned int ilen = lt_hde64_disasm_safe(code, pos, fsz, &hs);
                if (!ilen) break;
                if (hs.opcode == 0xFFu && (hs.flags & F_MODRM) && hs.modrm_reg == 2) {
                    if ((want_disp == 0 && hs.modrm_mod == 0 && hs.modrm_rm != 4 && hs.modrm_rm != 5) ||
                        (want_disp != 0 && hs.modrm_mod == 1 && (hs.flags & F_DISP8) && hs.disp.disp8 == want_disp)) {
                        g_ks_jvmti_ext.s.vm_op_evaluate = (void *)cand;
                        found = 1;
                        break;
                    }
                }
                pos += ilen;
            }
            if (found) break;
        }
    }






    if (w_redef && !g_ks_jvmti_ext.s.fn_is_valid) {
        lt_call_site_t ws[32];
        size_t nw = lt_scan_fn_calls_full(img, w_redef, ws, 32);
        for (size_t i = 0; i < nw && i < 8u; ++i) {
            uint32_t lsz = lt_fn_pdata_size(img, ws[i].target);
            if (lsz < 8u || lsz > 96u) continue;
            const uint8_t *lc = lt_clean_ptr(img, ws[i].target, lsz);
            if (!lc) continue;
            int found = 0;
            for (uint32_t b = 0; b + 4u <= lsz; ++b) {
                if (lc[b] == 0xEEu && lc[b + 1] == 0x71u && lc[b + 2] == 0x00u && lc[b + 3] == 0x00u) {
                    g_ks_jvmti_ext.s.fn_is_valid = (void *)ws[i].target;
                    found = 1;
                    break;
                }
            }
            if (found) break;
        }
    }
    ks_jvmti_ext_end_write();
}

static int ks_classify_vmop_vftable(void *vftable) {
    if (!vftable) return 0;
    if (g_shield.vm_redef.vftable && vftable == g_shield.vm_redef.vftable) return 1;
    LONG cnt = __atomic_load_n(&g_ks_vmop_page.s.count, __ATOMIC_ACQUIRE);
    for (LONG i = 0; i < cnt && i < KS_VMOP_CACHE_SIZE; ++i) {
        if (g_ks_vmop_page.s.entries[i].vftable == vftable) {
            return g_ks_vmop_page.s.entries[i].verdict;
        }
    }
    int verdict = 0;
    int ns = g_ks_jvmti_ext.s.name_vft_slot;
    size_t need = (size_t)(ns + 1) * sizeof(void *);
    if (ns >= 0 && ns < 16 && lt_mem_readable(vftable, need)) {
        uintptr_t name_fn = ((const uintptr_t *)vftable)[ns];
        const char *nm = ks_decode_vft_name_fn(name_fn);
        if (nm) {
            if (strcmp(nm, "RedefineClasses") == 0) {
                verdict = 1;
            } else if (strcmp(nm, "Exit") == 0) {
                verdict = 2;
            } else if (strcmp(nm, "ThreadStop") == 0 ||
                       strcmp(nm, "ChangeBreakpoints") == 0 ||
                       strcmp(nm, "ChangeSingleStep") == 0 ||
                       strcmp(nm, "GetOrSetLocal") == 0 ||
                       strcmp(nm, "PopFrame") == 0 ||
                       strcmp(nm, "ForceEarlyReturn") == 0 ||
                       strcmp(nm, "HeapWalkOperation") == 0 ||
                       strcmp(nm, "HeapIterateOperation") == 0 ||
                       strcmp(nm, "HeapDumper") == 0) {
                verdict = 3;
            }
        }
    }
    if (cnt < KS_VMOP_CACHE_SIZE) {
        AcquireSRWLockExclusive(&g_ks_vmop_cache_lock);
        LONG cur = g_ks_vmop_page.s.count;
        int dup = 0;
        for (LONG i = 0; i < cur && i < KS_VMOP_CACHE_SIZE; ++i) {
            if (g_ks_vmop_page.s.entries[i].vftable == vftable) { dup = 1; break; }
        }
        if (!dup && cur < KS_VMOP_CACHE_SIZE) {
            DWORD oldp = 0, tmp = 0;
            lt_ks_ro_write_enter();
            if (lt_vm_protect(&g_ks_vmop_page, sizeof(g_ks_vmop_page), PAGE_READWRITE, &oldp)) {
                g_ks_vmop_page.s.entries[cur].vftable = vftable;
                g_ks_vmop_page.s.entries[cur].verdict = verdict;
                MemoryBarrier();
                InterlockedExchange(&g_ks_vmop_page.s.count, cur + 1);
                lt_vm_protect(&g_ks_vmop_page, sizeof(g_ks_vmop_page), PAGE_READONLY, &tmp);
            }
            lt_ks_ro_write_leave();
        }
        ReleaseSRWLockExclusive(&g_ks_vmop_cache_lock);
    }
    return verdict;
}

static int ks_is_own_redef_op(void *op) {
    if (!op) return 0;
    if (lt_is_allowed_vm_redef_op(op)) return 1;
    if (lt_mem_readable(op, sizeof(void *))) {
        void *vft = *(void *const *)op;
        if (vft && (vft == (void *)g_shield.direct_redef.slab_vft_normal
                || vft == (void *)g_shield.direct_redef.slab_vft_nocflh)) {
            return 1;
        }
    }
    return 0;
}

static void lt_hook_vm_thread_execute(void *op) {
    if (op && !lt_is_self_scope() && !lt_is_own_tls() && !ks_is_own_redef_op(op) && lt_mem_readable(op, sizeof(void *))) {
        void *vft = *(void *const *)op;
        int v = ks_classify_vmop_vftable(vft);
        if (v == 1) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)__builtin_return_address(0), 1u, "VMTHREAD_DENY_REDEF");
            return;
        } else if (v == 2) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)__builtin_return_address(0), 2u, "VMTHREAD_DENY_EXIT");
            return;
        } else if (v == 3) {
            void *caller = __builtin_return_address(0);
            if (!lt_is_self_caller(caller)) {
                InterlockedIncrement64(&g_shield.blocked_calls);
                ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)caller, 3u, "VMTHREAD_DENY_DANGER_OP");
                return;
            }
        }
    }
    if (g_orig_ks_vm_thread_execute) {
        g_orig_ks_vm_thread_execute(op);
        __asm__ volatile("" ::: "memory");
    }
}

static void lt_hook_vm_op_evaluate(void *op) {
    if (op && lt_mem_readable(op, sizeof(void *))) {
        void *vft = *(void *const *)op;
        if (vft == (void *)g_shield.direct_redef.slab_vft_normal ||
            vft == (void *)g_shield.direct_redef.slab_vft_nocflh ||
            lt_is_allowed_vm_redef_op(op)) {
            if (g_orig_ks_vm_op_evaluate) {
                g_orig_ks_vm_op_evaluate(op);
                __asm__ volatile("" ::: "memory");
            }
            return;
        }

        if (g_shield.disk_jvm.mapped && !lt_in_jvm_ptr(&g_shield.disk_jvm, vft)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)vft, 0, "VMOP_EVAL_DENY_FORGED_VFT");
            return;
        }
        int v = ks_classify_vmop_vftable(vft);
        if (v == 1 || v == 2) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)vft, (uint32_t)v, "VMOP_EVAL_DENY");
            return;
        }
    }
    if (g_orig_ks_vm_op_evaluate) {
        g_orig_ks_vm_op_evaluate(op);
        __asm__ volatile("" ::: "memory");
    }
}

static uint8_t lt_hook_jvmti_is_valid(void *env) {
    if (lt_is_self_scope() || lt_is_own_tls() || lt_is_own_env_ptr(env)) {
        uint8_t r = g_orig_ks_jvmti_is_valid ? g_orig_ks_jvmti_is_valid(env) : 1u;
        __asm__ volatile("" : "+r"(r) :: "memory");
        return r;
    }
    if (env && lt_mem_readable(env, sizeof(void *)) &&
        *(void *const *)env == (void *)&g_shield.denied_vtable) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return 0u;
    }
    if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0) != 0) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return 0u;
    }
    uint8_t r = g_orig_ks_jvmti_is_valid ? g_orig_ks_jvmti_is_valid(env) : 0u;
    __asm__ volatile("" : "+r"(r) :: "memory");
    return r;
}

static void lt_hook_post_cflh(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6) {
    if (!lt_is_self_scope() && !lt_is_own_tls()) {
        if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0) != 0 ||
            InterlockedCompareExchange(&g_global_suppress_foreign_cflh, 0, 0) > 0 ||
            lt_is_tls_suppress_foreign_active()) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return;
        }
    }
    if (g_orig_ks_post_cflh) {
        g_orig_ks_post_cflh(a1, a2, a3, a4, a5, a6);
        __asm__ volatile("" ::: "memory");
    }
}

static jvmtiError lt_hook_vm_redef_load(void *op, void *thread) {
    if (op && !lt_is_self_scope() && !lt_is_own_tls() && !ks_is_own_redef_op(op)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        ks_enqueue_async_log(1u, (uintptr_t)op, 0, 0, "VM_REDEF_LOAD_DENY");
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (g_orig_ks_vm_redef_load) {
        jvmtiError r = g_orig_ks_vm_redef_load(op, thread);
        __asm__ volatile("" : "+r"(r) :: "memory");
        return r;
    }
    return JVMTI_ERROR_ACCESS_DENIED;
}

static void lt_hook_vm_redef_single(void *op, void *k_oop, void *cl, void *thread) {
    if (op && !lt_is_self_scope() && !lt_is_own_tls() && !ks_is_own_redef_op(op)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        ks_enqueue_async_log(1u, (uintptr_t)op, (uintptr_t)k_oop, 0, "VM_REDEF_SINGLE_DENY");
        return;
    }
    if (g_orig_ks_vm_redef_single) {
        g_orig_ks_vm_redef_single(op, k_oop, cl, thread);
        __asm__ volatile("" ::: "memory");
    }
}

static void ks_install_jvmti_thunk_hooks(const lt_disk_jvm_t *img,
                                         void **pre_excl, size_t n_pre_excl,
                                         const uintptr_t *shared_helpers, size_t n_shared) {
#if defined(_M_X64) || defined(__x86_64__)
    if (!g_shield.true_vtable_ready) return;
    uintptr_t hooked_addrs[384];
    size_t n_hooked = 0u;
    for (size_t i = 0; i < n_pre_excl && n_hooked < 384u; ++i) {
        if (pre_excl[i]) hooked_addrs[n_hooked++] = (uintptr_t)pre_excl[i];
    }

    size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
    const void *const *true_slots = (const void *const *)&g_shield.true_vtable;
    for (size_t s = 0; s < nslots; ++s) {
        void *wfn = (void *)true_slots[s];
        if (!wfn || (img && img->mapped && !lt_in_jvm_ptr(img, wfn))) continue;


        if (!ks_contains_uptr(hooked_addrs, n_hooked, (uintptr_t)wfn) &&
            g_ks_thunk_page.s.count < KS_MAX_JVMTI_THUNKS) {
            uint32_t ti = g_ks_thunk_page.s.count;
            void *stub = (void *)(ks_jvmti_thunk_table + (size_t)ti * 16u);
            void *orig_tramp = NULL;
            if (lt_install_hook(wfn, stub, &orig_tramp)) {
                ks_jvmti_ext_begin_write();
                g_ks_thunk_page.s.descs[ti].orig = orig_tramp;
                g_ks_thunk_page.s.descs[ti].slot = (uint16_t)s;
                g_ks_thunk_page.s.descs[ti].is_internal = 0u;
                g_ks_thunk_page.s.count = ti + 1u;
                ks_jvmti_ext_end_write();
                if (g_shield.private_vtable_ready) {

                    ((void **)&g_shield.raw_private_vtable)[s] = orig_tramp;
                    if (((void **)&g_shield.private_vtable)[s] == wfn) {
                        ((void **)&g_shield.private_vtable)[s] = orig_tramp;
                    }
                }
                if (n_hooked < 384u) hooked_addrs[n_hooked++] = (uintptr_t)wfn;
                g_shield.hooked_wrappers++;
            }
        }


        if (img && img->mapped && g_ks_thunk_page.s.count < KS_MAX_JVMTI_THUNKS) {
            void *ifn = lt_find_internal_jvmti_method(img, wfn, shared_helpers, n_shared);
            if (ifn && ifn != wfn && lt_in_jvm_ptr(img, ifn) &&
                !ks_contains_uptr(shared_helpers, n_shared, (uintptr_t)ifn) &&
                !ks_contains_uptr(hooked_addrs, n_hooked, (uintptr_t)ifn) &&
                ks_count_disk_callers(img, (uintptr_t)ifn, 5u) <= 4u) {
                uint32_t ti = g_ks_thunk_page.s.count;
                void *stub = (void *)(ks_jvmti_thunk_table + (size_t)ti * 16u);
                void *orig_tramp = NULL;
                if (lt_install_hook(ifn, stub, &orig_tramp)) {
                    ks_jvmti_ext_begin_write();
                    g_ks_thunk_page.s.descs[ti].orig = orig_tramp;
                    g_ks_thunk_page.s.descs[ti].slot = (uint16_t)s;
                    g_ks_thunk_page.s.descs[ti].is_internal = 1u;
                    g_ks_thunk_page.s.count = ti + 1u;
                    ks_jvmti_ext_end_write();
                    if (n_hooked < 384u) hooked_addrs[n_hooked++] = (uintptr_t)ifn;
                    g_shield.hooked_internals++;
                }
            }
        }
    }
#else
    (void)img; (void)pre_excl; (void)n_pre_excl; (void)shared_helpers; (void)n_shared;
#endif
}

static void ks_install_jvmti_ext_all(const lt_disk_jvm_t *img,
                                     void **pre_excl, size_t n_pre_excl,
                                     const uintptr_t *shared_helpers, size_t n_shared) {
    lt_register_protected_range((uintptr_t)&g_ks_jvmti_ext, sizeof(g_ks_jvmti_ext), PAGE_READONLY);
    lt_register_protected_range((uintptr_t)&g_ks_thunk_page, sizeof(g_ks_thunk_page), PAGE_READONLY);
    lt_register_protected_range((uintptr_t)&g_ks_vmop_page, sizeof(g_ks_vmop_page), PAGE_READONLY);
    if (g_shield.exec_slab && g_shield.slab_cap > 0) {
        lt_ks_register_stub_range((uintptr_t)g_shield.exec_slab, g_shield.slab_cap);
    }

    uint32_t planned = ks_init_sealed_and_denied_vtables();
    ks_discover_extra_jvm_targets(img, g_shield.true_vtable_ready ? (void *)g_shield.true_vtable.RedefineClasses : NULL);
    ks_install_jvmti_thunk_hooks(img, pre_excl, n_pre_excl, shared_helpers, n_shared);

    if (g_shield.vm_redef.vmthread_execute) {
        if (lt_install_hook(g_shield.vm_redef.vmthread_execute, (void *)lt_hook_vm_thread_execute,
                            (void **)&g_orig_ks_vm_thread_execute)) {
            g_shield.hooked_core++;
        }
    }
    if (g_ks_jvmti_ext.s.vm_op_evaluate) {
        if (lt_install_hook(g_ks_jvmti_ext.s.vm_op_evaluate, (void *)lt_hook_vm_op_evaluate,
                            (void **)&g_orig_ks_vm_op_evaluate)) {
            g_shield.hooked_core++;
        }
    }
    if (g_shield.vm_redef.load_new_class_versions) {
        if (lt_install_hook(g_shield.vm_redef.load_new_class_versions, (void *)lt_hook_vm_redef_load,
                            (void **)&g_orig_ks_vm_redef_load)) {
            g_shield.hooked_core++;
        }
    }
    if (g_shield.vm_redef.redefine_single_class) {
        if (lt_install_hook(g_shield.vm_redef.redefine_single_class, (void *)lt_hook_vm_redef_single,
                            (void **)&g_orig_ks_vm_redef_single)) {
            g_shield.hooked_core++;
        }
    }
    if (g_ks_jvmti_ext.s.fn_is_valid) {
        if (lt_install_hook(g_ks_jvmti_ext.s.fn_is_valid, (void *)lt_hook_jvmti_is_valid,
                            (void **)&g_orig_ks_jvmti_is_valid)) {
            g_shield.hooked_core++;
        }
    }
    if (g_ks_jvmti_ext.s.post_cflh_fn) {
        if (lt_install_hook(g_ks_jvmti_ext.s.post_cflh_fn, (void *)lt_hook_post_cflh,
                            (void **)&g_orig_ks_post_cflh)) {
            g_shield.hooked_core++;
        }
    }
    if (planned > 0u) {
        ks_seal_global_jvmti_vtable(planned);
    }
}

static void ks_watchdog_tick_ext(uint64_t tick, int doProtCheck) {
    (void)doProtCheck;
    ks_restamp_global_jvmti_vtable();
    lt_vm_verify_ssn_page();
    ks_drain_async_logs();
    if (InterlockedCompareExchange(&g_ks_need_pe_refresh, 0, 1) == 1) {
        ks_refresh_trusted_pe_from_peb();
    }
    if ((tick & 31u) == 0u) {
        lt_arm_instrumentation_callback();
    }
}

#endif
