#ifndef LT_TIER0_H
#define LT_TIER0_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define LT_ANON_NESTMATE              0x0001u
#define LT_ANON_STRONG_CLD            0x0002u
#define LT_ANON_ACCESS_VM_ANNOTATIONS 0x0004u
#define LT_ANON_INITIALIZE            0x0008u
#define LT_ANON_SKIP_VERIFY           0x0010u
#define LT_ANON_UNLINK_CLD            0x0020u
#define LT_ANON_ANTIDUMP_FIELD        0x0040u
#define LT_ANON_ANTIDUMP_TAGS         0x0080u
#define LT_ANON_STRIP_DEBUG           0x0100u
#define LT_ANON_STRONG_RETAIN         0x0200u
#define LT_ANON_NO_HIDDEN_FLAG        0x0400u

#define LT_TIER0_OP_GET_REFS          (-1)
#define LT_TIER0_OP_DEOPT_CLASS       (-2)
#define LT_TIER0_OP_UNLINK_CLD        (-3)

typedef struct {
    void    *protection_domain;
    void    *dynamic_nest_host;
    void    *class_data;
    uint8_t  is_hidden;
    uint8_t  is_strong;
    uint8_t  can_access_vm_annotations;
    uint8_t  pad[5];
} lt_class_load_info_t;

typedef void   *lt_jnienv_t;
typedef void   *lt_jobject_t;
typedef void   *lt_jclass_t;
typedef int32_t lt_jsize_t;
typedef int32_t lt_jint_t;
typedef int64_t lt_jlong_t;

typedef struct {
    uint32_t full_flags;
    lt_jobject_t host_loader;
    int      stage_err;
} lt_tier0_tls_ctx_t;

typedef struct {
    volatile LONG ready;
    volatile LONG init_spin;
    uint32_t diag_mask;
    uint32_t last_fail;


    uint8_t *local_slab;
    size_t   local_slab_used;
    size_t   local_slab_cap;


    uint32_t jni_env_off;
    uint32_t thr_resource_area_off;
    uint32_t thr_handle_area_off;
    uint32_t thr_pending_exc_off;
    uint32_t klass_java_mirror_off;
    uint32_t klass_cld_off;
    uint32_t klass_next_link_off;
    uint32_t klass_access_flags_off;
    uint32_t ik_constants_off;
    uint32_t ik_methods_off;
    uint32_t ik_init_state_off;
    uint32_t ik_misc_flags_off;
    uint32_t cp_cache_off;
    uint32_t cpc_resolved_refs_off;
    uint32_t cld_class_loader_off;
    uint32_t cld_klasses_off;
    uint32_t cld_mirror_holder_off;
    uint32_t method_code_off;
    uint32_t method_const_off;
    uint32_t method_counters_off;
    uint32_t method_access_flags_off;
    uint32_t method_adapter_off;
    uint32_t method_i2i_off;
    uint32_t method_from_comp_off;
    uint32_t method_from_interp_off;
    uint32_t adapter_c2i_off;
    uint32_t ch_mem_low_off;
    uint32_t ch_mem_high_off;
    uint32_t ch_seg_shift_off;
    uint32_t cb_size_off;
    uint32_t cm_method_off;
    uint32_t nm_state_off;
    uint32_t nm_meta_off;
    uint32_t nm_scopes_data_off;
    uint8_t  ik_linked_state;


    uintptr_t p_cc_heaps_slot;
    uintptr_t nmethod_vtable;
    uintptr_t pp_strong_oop_load;
    uintptr_t pp_weak_oop_load;
    uintptr_t p_jlc_klass_off;
    uintptr_t p_sd_lock_slot;

    uintptr_t fn_jvm_lookup_define_class;
    uintptr_t fn_lookup_define_class;
    uintptr_t fn_arena_amalloc;
    uintptr_t fn_nest_host;
    uintptr_t fn_resolve_from_stream;
    uintptr_t fn_resolve_hidden;
    uintptr_t fn_create_from_stream;
    uintptr_t fn_cld_dec_keep_alive;
    uintptr_t fn_make_local;
    uintptr_t fn_resolve_cld;
    uintptr_t fn_cld_init_holder;
    uintptr_t fn_mutex_lock;
    uintptr_t fn_mutex_unlock;
    uintptr_t fn_post_class_load;
    uintptr_t fn_link_class;
    uintptr_t fn_link_class_impl;
    uintptr_t fn_verifier_verify;
    uintptr_t fn_post_class_prepare;

    uintptr_t fn_rm_ctor;
    uintptr_t fn_rm_dtor;
    uintptr_t fn_cfs_ctor;
    uintptr_t fn_cfp_ctor;
    uintptr_t fn_cfp_parse_stream;
    uintptr_t fn_cfp_post_process;
    uintptr_t fn_cfp_create_ik;
    uintptr_t fn_cfp_alloc_ik;
    uintptr_t fn_cfp_fill_ik;
    uintptr_t fn_cfp_dtor;
    uintptr_t fn_set_nest_host;
    uintptr_t fn_make_not_entrant;
    uintptr_t fn_new_symbol;


    void *stub_ret_void;
    void *stub_ret_true;
    void *tramp_vm_worker;
    void *tramp_create_from_stream;
    void *tramp_link_class;

    void *c_jvm_lookup_define_class;
    void *c_resolve_hidden;
    void *c_resolve_cld;
    void *c_link_class_verified;
    void *c_link_class_noverify;
    void *c_cfs_ctor;
    void *c_rm_ctor;
    void *c_rm_dtor;
    void *c_cfp_parse_stream;
    void *c_cfp_post_process;
    void *c_cfp_ctor;
    void *c_cfp_alloc_ik;
    void *c_set_nest_host;
    void *c_cfp_fill_ik;
    void *c_cfp_create_ik;
    void *c_cfp_dtor;
    void *c_new_symbol;
} lt_tier0_state_t;

#define LT_TIER0_MAX_UNLINKED 256
static lt_tier0_state_t g_tier0 = {0};
static DWORD g_tier0_tls_ctx = TLS_OUT_OF_INDEXES;
static void   *g_tier0_unlinked_iks[LT_TIER0_MAX_UNLINKED];
static uint8_t g_tier0_unlinked_relinked[LT_TIER0_MAX_UNLINKED];
static volatile LONG g_tier0_unlinked_cnt = 0;
static volatile LONG g_tier0_relink_ops = 0;


static int lt_alloc_near_slab(const lt_disk_jvm_t *img);
static void *lt_clone_fn_multi(const lt_disk_jvm_t *img, void *fn_addr, int allow_leaf,
                               const lt_clone_redir_t *redirs, size_t n_redirs);
static void *lt_alloc_slab_data(const void *init_data, size_t size, size_t align);
static void lt_heal_direct_callees_from_disk(const lt_disk_jvm_t *img, void *fn_addr, int depth);

static int lt_tier0_read_disk_ptr(const lt_disk_jvm_t *img, uintptr_t va, uintptr_t *out) {
    return lt_read_clean(img, va, out, sizeof(uintptr_t)) ? 1 : 0;
}

static int lt_tier0_vmstruct(const lt_disk_jvm_t *img, const char *type_name, const char *field_name,
                             uint64_t *out_off, uint64_t *out_addr) {
    uintptr_t a_structs = lt_disk_export_addr(img, "gHotSpotVMStructs");
    uintptr_t a_stride  = lt_disk_export_addr(img, "gHotSpotVMStructEntryArrayStride");
    uintptr_t a_tname   = lt_disk_export_addr(img, "gHotSpotVMStructEntryTypeNameOffset");
    uintptr_t a_fname   = lt_disk_export_addr(img, "gHotSpotVMStructEntryFieldNameOffset");
    uintptr_t a_off     = lt_disk_export_addr(img, "gHotSpotVMStructEntryOffsetOffset");
    uintptr_t a_addr    = lt_disk_export_addr(img, "gHotSpotVMStructEntryAddressOffset");
    uintptr_t structs = 0, stride = 0, oT = 0, oF = 0, oO = 0, oA = 0;
    if (!a_structs || !a_stride || !a_tname || !a_fname || !a_off || !a_addr) return 0;
    if (!lt_tier0_read_disk_ptr(img, a_structs, &structs) ||
        !lt_tier0_read_disk_ptr(img, a_stride, &stride) ||
        !lt_tier0_read_disk_ptr(img, a_tname, &oT) ||
        !lt_tier0_read_disk_ptr(img, a_fname, &oF) ||
        !lt_tier0_read_disk_ptr(img, a_off, &oO) ||
        !lt_tier0_read_disk_ptr(img, a_addr, &oA) ||
        !structs || !stride || stride > 256u) {
        return 0;
    }
    for (uint32_t i = 0; i < 6000u; ++i) {
        uintptr_t ent = structs + (uintptr_t)i * stride;
        const uint8_t *ep = lt_clean_ptr(img, ent, (size_t)stride);
        uintptr_t tva = 0, fva = 0;
        const char *tn, *fn;
        if (!ep) break;
        memcpy(&fva, ep + oF, sizeof(uintptr_t));
        if (!fva) break;
        memcpy(&tva, ep + oT, sizeof(uintptr_t));
        fn = (const char *)lt_clean_ptr(img, fva, 1);
        tn = tva ? (const char *)lt_clean_ptr(img, tva, 1) : "";
        if (!fn || !tn) continue;
        if (strcmp(tn, type_name) == 0 && strcmp(fn, field_name) == 0) {
            if (out_off)  memcpy(out_off, ep + oO, sizeof(uint64_t));
            if (out_addr) memcpy(out_addr, ep + oA, sizeof(uint64_t));
            return 1;
        }
    }
    return 0;
}

static int lt_tier0_vmint(const lt_disk_jvm_t *img, const char *name, int64_t *out_val) {
    uintptr_t a_arr = lt_disk_export_addr(img, "gHotSpotVMIntConstants");
    uintptr_t a_str = lt_disk_export_addr(img, "gHotSpotVMIntConstantEntryArrayStride");
    uintptr_t a_nam = lt_disk_export_addr(img, "gHotSpotVMIntConstantEntryNameOffset");
    uintptr_t a_val = lt_disk_export_addr(img, "gHotSpotVMIntConstantEntryValueOffset");
    uintptr_t arr = 0, stride = 0, oN = 0, oV = 0;
    if (!a_arr || !a_str || !a_nam || !a_val) return 0;
    if (!lt_tier0_read_disk_ptr(img, a_arr, &arr) ||
        !lt_tier0_read_disk_ptr(img, a_str, &stride) ||
        !lt_tier0_read_disk_ptr(img, a_nam, &oN) ||
        !lt_tier0_read_disk_ptr(img, a_val, &oV) ||
        !arr || !stride || stride > 128u) {
        return 0;
    }
    for (uint32_t i = 0; i < 4000u; ++i) {
        uintptr_t ent = arr + (uintptr_t)i * stride;
        const uint8_t *ep = lt_clean_ptr(img, ent, (size_t)stride);
        uintptr_t nva = 0;
        const char *nm;
        if (!ep) break;
        memcpy(&nva, ep + oN, sizeof(uintptr_t));
        if (!nva) break;
        nm = (const char *)lt_clean_ptr(img, nva, 1);
        if (nm && strcmp(nm, name) == 0) {
            int32_t v32 = 0;
            memcpy(&v32, ep + oV, sizeof(int32_t));
            if (out_val) *out_val = (int64_t)v32;
            return 1;
        }
    }
    return 0;
}

static int lt_tier0_find_text_rdata(const lt_disk_jvm_t *img,
                                    uint32_t *out_trva, uint32_t *out_tsz,
                                    uint32_t *out_rrva, uint32_t *out_rsz) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_SECTION_HEADER *sec;
    uint32_t tr = 0, ts = 0, rr = 0, rs = 0;
    if (!img || !img->mapped) return 0;
    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        uint32_t vsz = sec[i].Misc.VirtualSize > sec[i].SizeOfRawData
                ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        if (memcmp(sec[i].Name, ".text", 5) == 0 && sec[i].Name[5] == 0) {
            tr = sec[i].VirtualAddress; ts = vsz;
        } else if (memcmp(sec[i].Name, ".rdata", 6) == 0 && sec[i].Name[6] == 0) {
            rr = sec[i].VirtualAddress; rs = vsz;
        }
    }
    if (!tr || !ts || !rr || !rs) return 0;
    *out_trva = tr; *out_tsz = ts; *out_rrva = rr; *out_rsz = rs;
    return 1;
}

static uintptr_t lt_tier0_find_rdata_str(const lt_disk_jvm_t *img, uint32_t rrva, uint32_t rsz, const char *s) {
    size_t sl = strlen(s);
    if (!img || !img->mapped || sl == 0 || rrva + rsz > img->image_size) return 0;
    for (uint32_t i = rrva; i + sl < rrva + rsz; ++i) {
        if (memcmp(img->mapped + i, s, sl) == 0) {
            return img->base + i;
        }
    }
    return 0;
}

static int lt_tier0_pdata_span(const lt_disk_jvm_t *img, uint32_t rva, uint32_t *out_begin, uint32_t *out_end) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_DATA_DIRECTORY *dir;
    const RUNTIME_FUNCTION *rf;
    uint32_t count, lo = 0, hi, idx = 0, b, e;
    int found = 0;
    if (!img || !img->mapped || !img->image_size) return 0;
    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + (size_t)dos->e_lfanew);
    dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (!dir->VirtualAddress || !dir->Size) return 0;
    rf = (const RUNTIME_FUNCTION *)(img->mapped + dir->VirtualAddress);
    count = dir->Size / (uint32_t)sizeof(RUNTIME_FUNCTION);
    hi = count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2u;
        if (rva < rf[mid].BeginAddress) hi = mid;
        else if (rva >= rf[mid].EndAddress) lo = mid + 1u;
        else { idx = mid; found = 1; break; }
    }
    if (!found) return 0;
    b = rf[idx].BeginAddress;
    e = rf[idx].EndAddress;
    while (idx > 0u && rf[idx - 1u].EndAddress == b &&
            lt_unwind_chains_to_range(img, rf[idx].UnwindData, rf[idx - 1u].BeginAddress, rf[idx - 1u].EndAddress)) {
        idx--;
        b = rf[idx].BeginAddress;
    }
    {
        uint32_t root_b = rf[idx].BeginAddress;
        uint32_t root_e = rf[idx].EndAddress;
        uint32_t fwd = idx;
        while (fwd + 1u < count && rf[fwd + 1u].BeginAddress == e &&
                (lt_unwind_chains_to_range(img, rf[fwd + 1u].UnwindData, root_b, root_e) ||
                 lt_unwind_chains_to_range(img, rf[fwd + 1u].UnwindData, b, e))) {
            fwd++;
            e = rf[fwd].EndAddress;
        }
    }
    if (out_begin) *out_begin = b;
    if (out_end) *out_end = e;
    return 1;
}

static uint32_t lt_tier0_pdata_size(const lt_disk_jvm_t *img, uintptr_t fn_addr) {
    uint32_t b = 0, e = 0;
    if (!img || !lt_in_jvm(img, fn_addr)) return 0;
    if (!lt_tier0_pdata_span(img, (uint32_t)(fn_addr - img->base), &b, &e)) return 0;
    return e - b;
}

static uintptr_t lt_tier0_find_unique_lea_ref_fn(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz, uintptr_t target) {
    uint32_t target_rva = (uint32_t)(target - img->base);
    if (!target || trva + tsz > img->image_size) return 0;
    for (uint32_t off = trva; off + 7u < trva + tsz; ++off) {
        const uint8_t *p = img->mapped + off;
        if ((p[0] == 0x48 || p[0] == 0x4C) && p[1] == 0x8D && (p[2] & 0xC7) == 0x05) {
            int32_t disp = 0;
            uint32_t b = 0, e = 0;
            memcpy(&disp, p + 3, 4);
            if ((uint32_t)((int64_t)off + 7 + disp) == target_rva &&
                    lt_tier0_pdata_span(img, off, &b, &e)) {
                return img->base + b;
            }
        }
    }
    return 0;
}

static int lt_tier0_find_direct_callers(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz,
                                        uintptr_t target, uintptr_t *out_fns, uint32_t *out_szs,
                                        uintptr_t *out_sites, int max_n) {
    uint32_t target_rva = (uint32_t)(target - img->base);
    int n = 0;
    if (!target || trva + tsz > img->image_size) return 0;
    for (uint32_t off = trva; off + 5u < trva + tsz && n < max_n; ++off) {
        if (img->mapped[off] == 0xE8) {
            int32_t rel = 0;
            uint32_t b = 0, e = 0;
            memcpy(&rel, img->mapped + off + 1, 4);
            if ((uint32_t)((int64_t)off + 5 + rel) == target_rva &&
                    lt_tier0_pdata_span(img, off, &b, &e)) {
                out_fns[n] = img->base + b;
                if (out_szs) out_szs[n] = e - b;
                if (out_sites) out_sites[n] = img->base + off;
                n++;
            }
        }
    }
    return n;
}


static uint32_t lt_tier0_scan_fn_limit(const lt_disk_jvm_t *img, uintptr_t fn_addr, uint32_t max_bytes) {
    uint32_t pdata_sz = lt_tier0_pdata_size(img, fn_addr);
    uint32_t pos = 0, max_fwd = 0;
    const uint8_t *code;
    if (pdata_sz >= 256u) return pdata_sz;
    if (!img || !img->mapped || !lt_in_jvm(img, fn_addr)) return 0;
    if ((uintptr_t)(fn_addr - img->base) + max_bytes > img->image_size) {
        max_bytes = (uint32_t)(img->image_size - (uint32_t)(fn_addr - img->base));
    }
    code = img->mapped + (uint32_t)(fn_addr - img->base);
    while (pos < max_bytes) {
        hde64s hs;
        unsigned int ilen = hde64_disasm(code + pos, &hs);
        if (!ilen || pos + ilen > max_bytes) break;
        if (hs.flags & F_RELATIVE) {
            intptr_t rel = (hs.flags & F_IMM8) ? (intptr_t)(int8_t)hs.imm.imm8
                         : (hs.flags & F_IMM32) ? (intptr_t)(int32_t)hs.imm.imm32 : 0;
            if (hs.opcode != 0xE8) {
                intptr_t tgt = (intptr_t)pos + (intptr_t)ilen + rel;
                if (tgt > (intptr_t)max_fwd && tgt < (intptr_t)max_bytes) max_fwd = (uint32_t)tgt;
            }
        }
        if (hs.opcode == 0xC3 && pos + ilen >= max_fwd) {
            uint32_t end = pos + ilen;
            if (end < max_bytes && code[end] == 0xCC) return end;
            if (pdata_sz && end >= pdata_sz) return end;
        }
        pos += ilen;
    }
    return pdata_sz;
}

static int lt_tier0_collect_calls_ex(const lt_disk_jvm_t *img, uintptr_t fn_addr, uint32_t limit,
                                     lt_call_site_t *out, int max_out) {
    const uint8_t *p = lt_clean_ptr(img, fn_addr, limit);
    uint32_t pos = 0;
    int n = 0;
    if (!p || !limit) return 0;
    while (pos < limit && n < max_out) {
        hde64s hs;
        unsigned int ilen = lt_hde64_disasm_safe(p, pos, limit, &hs);
        if (!ilen) break;
        if ((hs.opcode == 0xE8 || hs.opcode == 0xE9) && (hs.flags & F_IMM32)) {
            uintptr_t tgt = fn_addr + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (lt_in_jvm(img, tgt) && (tgt < fn_addr || tgt >= fn_addr + limit)) {
                out[n].offset = pos;
                out[n].target = tgt;
                out[n].is_jmp = (hs.opcode == 0xE9) ? 1 : 0;
                n++;
            }
        }
        pos += ilen;
    }
    return n;
}

static void *lt_tier0_slab_alloc(const lt_disk_jvm_t *img, const void *init, size_t sz, size_t align) {
    if (!g_shield.slab_sealed && lt_alloc_near_slab(img)) {
        void *p = lt_alloc_slab_data(init, sz, align);
        if (p) return p;
    }
    if (!g_tier0.local_slab) {

        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t base = img->base;
        uintptr_t gran = 0x10000u;
        uintptr_t min_a = (base > 0x70000000ULL) ? (base - 0x70000000ULL) : gran;
        uintptr_t max_a = base + 0x70000000ULL;
        size_t cap = 65536u;
        if (max_a < base) max_a = UINTPTR_MAX - cap;
        uintptr_t cur = base + img->image_size;
        cur = (cur + gran - 1u) & ~(gran - 1u);
        while (cur < max_a - cap) {
            if (!lt_vm_query((const void *)cur, &mbi, sizeof(mbi))) break;
            if (mbi.State == MEM_FREE && mbi.RegionSize >= cap) {
                uintptr_t lo = (uintptr_t)mbi.BaseAddress;
                uintptr_t hi = lo + mbi.RegionSize;
                if (lo < min_a) lo = min_a;
                if (hi > max_a) hi = max_a;
                lo = (lo + gran - 1u) & ~(gran - 1u);
                if (hi > lo && hi - lo >= cap) {
                    void *p = lt_vm_alloc((void *)lo, cap, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                    if (p) {
                        g_tier0.local_slab = (uint8_t *)p;
                        g_tier0.local_slab_cap = cap;
                        g_tier0.local_slab_used = 0;
                        break;
                    }
                }
            }
            cur = ((uintptr_t)mbi.BaseAddress + mbi.RegionSize + gran - 1u) & ~(gran - 1u);
            if (!cur) break;
        }
    }
    if (!g_tier0.local_slab) return NULL;
    if (align < 1u) align = 1u;
    size_t aligned = (g_tier0.local_slab_used + align - 1u) & ~(align - 1u);
    if (aligned + sz > g_tier0.local_slab_cap) return NULL;
    uint8_t *dst = g_tier0.local_slab + aligned;
    if (init) memcpy(dst, init, sz); else memset(dst, 0, sz);
    g_tier0.local_slab_used = aligned + sz;
    FlushInstructionCache(GetCurrentProcess(), dst, sz);
    return dst;
}

static void *lt_tier0_emit_tramp(const lt_disk_jvm_t *img, void *target) {
    uint8_t code[12];
    uintptr_t t = (uintptr_t)target;
    code[0] = 0x48; code[1] = 0xB8;
    memcpy(code + 2, &t, 8);
    code[10] = 0xFF; code[11] = 0xE0;
    return lt_tier0_slab_alloc(img, code, sizeof(code), 16u);
}

static void *lt_tier0_clone_fn(const lt_disk_jvm_t *img, uintptr_t fn_addr, int allow_leaf,
                               const lt_clone_redir_t *redirs, size_t n_redirs) {
    if (!fn_addr) return NULL;
    if (!g_shield.slab_sealed) {
        return lt_clone_fn_multi(img, (void *)fn_addr, allow_leaf, redirs, n_redirs);
    }

    uint32_t fn_size = lt_tier0_pdata_size(img, fn_addr);
    if (fn_size == 0 && allow_leaf) {
        uint32_t pos = 0, max_bt = 0;
        const uint8_t *p = lt_clean_ptr(img, fn_addr, 256);
        if (!p) return NULL;
        while (pos < 240u) {
            hde64s hs; unsigned il = hde64_disasm(p + pos, &hs);
            if (!il || pos + il > 240u) return NULL;
            if ((hs.flags & F_RELATIVE) && (hs.flags & F_IMM8)) {
                intptr_t t = (intptr_t)pos + il + (int8_t)hs.imm.imm8;
                if (t < 0) return NULL;
                if ((uint32_t)t > max_bt) max_bt = (uint32_t)t;
            }
            if (hs.opcode == 0xC3 && pos + il > max_bt) { fn_size = pos + il; break; }
            pos += il;
        }
    }
    if (!fn_size || fn_size > 16384u) return NULL;
    const uint8_t *src = lt_clean_ptr(img, fn_addr, fn_size);
    if (!src) return NULL;
    uint8_t *dst = (uint8_t *)lt_tier0_slab_alloc(img, src, fn_size, 16u);
    if (!dst) return NULL;
    uintptr_t orig_start = fn_addr, orig_end = fn_addr + fn_size;
    for (uint32_t pos = 0; pos < fn_size;) {
        hde64s hs; memset(&hs, 0, sizeof(hs));
        unsigned il = hde64_disasm(dst + pos, &hs);
        if (!il || pos + il > fn_size || (hs.flags & 0x0001F000u) || hs.p_67 ||
                hs.opcode == 0xC4 || hs.opcode == 0xC5 || hs.opcode == 0x62 ||
                (hs.opcode == 0xFF && hs.modrm_mod == 3 && hs.modrm_reg == 4)) {
            return NULL;
        }
        uintptr_t orig_next = orig_start + pos + il;
        uintptr_t dst_next = (uintptr_t)dst + pos + il;
        if ((hs.flags & F_MODRM) && hs.modrm_mod == 0 && hs.modrm_rm == 5) {
            uint32_t ib = (hs.flags & F_IMM8) ? 1u : (hs.flags & F_IMM16) ? 2u : (hs.flags & F_IMM32) ? 4u : 0u;
            uint32_t disp_off = il - ib - 4u;
            int32_t od = 0; memcpy(&od, dst + pos + disp_off, 4);
            uintptr_t tgt = orig_next + od;
            for (size_t r = 0; r < n_redirs; ++r)
                if (redirs[r].from && redirs[r].to && tgt == redirs[r].from) { tgt = redirs[r].to; break; }
            intptr_t nd = (intptr_t)tgt - (intptr_t)dst_next;
            if (nd < INT32_MIN || nd > INT32_MAX) return NULL;
            int32_t d32 = (int32_t)nd; memcpy(dst + pos + disp_off, &d32, 4);
        } else if ((hs.flags & F_RELATIVE) && (hs.flags & F_IMM32)) {
            uintptr_t tgt = orig_next + (int32_t)hs.imm.imm32;
            if (tgt < orig_start || tgt >= orig_end) {
                for (size_t r = 0; r < n_redirs; ++r)
                    if (redirs[r].from && redirs[r].to && tgt == redirs[r].from) { tgt = redirs[r].to; break; }
                intptr_t nr = (intptr_t)tgt - (intptr_t)dst_next;
                if (nr < INT32_MIN || nr > INT32_MAX) return NULL;
                int32_t r32 = (int32_t)nr; memcpy(dst + pos + il - 4u, &r32, 4);
            }
        } else if ((hs.flags & F_RELATIVE) && (hs.flags & F_IMM8)) {
            uintptr_t tgt = orig_next + (int8_t)hs.imm.imm8;
            if (tgt < orig_start || tgt >= orig_end) return NULL;
        }
        pos += il;
    }
    FlushInstructionCache(GetCurrentProcess(), dst, fn_size);
    return dst;
}

static void *lt_tier0_resolve_handle_oop(void *obj) {
    uintptr_t v = (uintptr_t)obj;
    if (!v) return NULL;
    if (v & 1u) {
        typedef void *(*fn_wload_t)(void *);
        fn_wload_t fn = g_tier0.pp_weak_oop_load ? *(fn_wload_t *)g_tier0.pp_weak_oop_load : NULL;
        return fn ? fn((void *)(v - 1u)) : NULL;
    } else {
        typedef void *(*fn_load_t)(void *);
        fn_load_t fn = g_tier0.pp_strong_oop_load ? *(fn_load_t *)g_tier0.pp_strong_oop_load : NULL;
        return fn ? fn(obj) : *(void **)obj;
    }
}

static void *lt_tier0_make_handle(void *thread, void *oop) {
    if (!oop || !thread) return NULL;
    uint8_t *ha = *(uint8_t **)((uint8_t *)thread + g_tier0.thr_handle_area_off);
    if (!ha) return NULL;
    uint8_t *hwm = *(uint8_t **)(ha + 0x18);
    uint8_t *max = *(uint8_t **)(ha + 0x20);
    void **slot;
    if ((uintptr_t)hwm <= (uintptr_t)(~(uintptr_t)8u) && hwm + 8u <= max) {
        *(uint8_t **)(ha + 0x18) = hwm + 8u;
        slot = (void **)hwm;
    } else {
        typedef void *(*fn_amalloc_t)(void *, size_t, int);
        slot = (void **)((fn_amalloc_t)g_tier0.fn_arena_amalloc)(ha, 8u, 0);
    }
    if (!slot) return NULL;
    *slot = oop;
    return (void *)slot;
}

static void * __stdcall lt_tier0_create_from_stream_bridge(void *stream, void *name_sym, void *cld,
                                                             void *cl_info, void *thread) {
    typedef void  (*fn_rm_ctor_t)(void *, void *);
    typedef void  (*fn_rm_dtor_t)(void *);
    typedef void *(*fn_cfp_ctor_t)(void *, void *, void *, void *, void *, int, void *);
    typedef void *(*fn_cfp_create_ik_t)(void *, uint8_t, void *, void *);
    typedef void  (*fn_cfp_dtor_t)(void *);

    uint8_t rm[128];
    uint8_t cfp[2048];
    void *ik = NULL;

    memset(rm, 0, sizeof(rm));
    memset(cfp, 0, sizeof(cfp));

    ((fn_rm_ctor_t)g_tier0.c_rm_ctor)(rm, thread);
    ((fn_cfp_ctor_t)g_tier0.c_cfp_ctor)(cfp, stream, name_sym, cld, cl_info, 1, thread);

    if (*(void **)((uint8_t *)thread + g_tier0.thr_pending_exc_off) == NULL) {
        void *dyn_info = (uint8_t *)cl_info + 8;
        ik = ((fn_cfp_create_ik_t)g_tier0.c_cfp_create_ik)(cfp, 0, dyn_info, thread);
        if (*(void **)((uint8_t *)thread + g_tier0.thr_pending_exc_off) != NULL) {
            ik = NULL;
        }
    }

    ((fn_cfp_dtor_t)g_tier0.c_cfp_dtor)(cfp);
    ((fn_rm_dtor_t)g_tier0.c_rm_dtor)(rm);
    return ik;
}

static uint8_t __stdcall lt_tier0_link_class_bridge(void *ik, void *thread) {
    typedef uint8_t (*fn_link_impl_t)(void *, void *);
    uint8_t init_state;
    lt_tier0_tls_ctx_t *ctx;
    if (!ik) return 0;
    init_state = *(uint8_t *)((uint8_t *)ik + g_tier0.ik_init_state_off);
    if (init_state >= g_tier0.ik_linked_state) return 1;
    ctx = (lt_tier0_tls_ctx_t *)TlsGetValue(g_tier0_tls_ctx);
    if (ctx && (ctx->full_flags & LT_ANON_SKIP_VERIFY) && g_tier0.c_link_class_noverify) {
        return ((fn_link_impl_t)g_tier0.c_link_class_noverify)(ik, thread);
    }
    return ((fn_link_impl_t)g_tier0.c_link_class_verified)(ik, thread);
}

static void lt_tier0_unlink_ik_from_cld(void *ik, void *thread) {
    typedef void (*fn_mutex_lock_t)(void *, void *);
    typedef void (*fn_mutex_unlock_t)(void *);
    void *cld;
    void *sd_lock;
    void **pp;
    if (!ik) return;
    cld = *(void **)((uint8_t *)ik + g_tier0.klass_cld_off);
    if (!cld) return;
    sd_lock = g_tier0.p_sd_lock_slot ? *(void **)g_tier0.p_sd_lock_slot : NULL;
    if (sd_lock && g_tier0.fn_mutex_lock && thread) {
        ((fn_mutex_lock_t)g_tier0.fn_mutex_lock)(sd_lock, thread);
    }
    if (*(uint8_t *)((uint8_t *)cld + g_tier0.cld_mirror_holder_off) == 0) {
        LONG cur = g_tier0_unlinked_cnt;
        LONG dup = 0;
        for (LONG i = 0; i < cur; ++i) {
            if (g_tier0_unlinked_iks[i] == ik) { dup = 1; break; }
        }
        if (!dup && cur < LT_TIER0_MAX_UNLINKED) {
            g_tier0_unlinked_iks[cur] = ik;
            g_tier0_unlinked_relinked[cur] = 0;
            MemoryBarrier();
            g_tier0_unlinked_cnt = cur + 1;
        }
    }
    pp = (void **)((uint8_t *)cld + g_tier0.cld_klasses_off);
    while (*pp != NULL) {
        if (*pp == ik) {
            void *next = *(void **)((uint8_t *)ik + g_tier0.klass_next_link_off);
            *pp = next;
            *(void **)((uint8_t *)ik + g_tier0.klass_next_link_off) = NULL;
            break;
        }
        pp = (void **)((uint8_t *)(*pp) + g_tier0.klass_next_link_off);
    }
    if (sd_lock && g_tier0.fn_mutex_unlock && thread) {
        ((fn_mutex_unlock_t)g_tier0.fn_mutex_unlock)(sd_lock);
    }
}

static void lt_tier0_safepoint_relink_all(void) {
    LONG cnt;
    LONG linked_any = 0;
    if (!InterlockedCompareExchange(&g_tier0.ready, 0, 0)) return;
    cnt = g_tier0_unlinked_cnt;
    if (cnt <= 0) return;
    if (cnt > LT_TIER0_MAX_UNLINKED) cnt = LT_TIER0_MAX_UNLINKED;
    for (LONG i = 0; i < cnt; ++i) {
        void *ik = g_tier0_unlinked_iks[i];
        void *cld;
        void **head;
        void *cur;
        int already = 0;
        if (!ik || g_tier0_unlinked_relinked[i]) continue;
        cld = *(void **)((uint8_t *)ik + g_tier0.klass_cld_off);
        if (!cld) continue;
        head = (void **)((uint8_t *)cld + g_tier0.cld_klasses_off);
        for (cur = *head; cur != NULL; cur = *(void **)((uint8_t *)cur + g_tier0.klass_next_link_off)) {
            if (cur == ik) { already = 1; break; }
        }
        if (!already) {
            *(void **)((uint8_t *)ik + g_tier0.klass_next_link_off) = *head;
            *head = ik;
            g_tier0_unlinked_relinked[i] = 1;
            linked_any = 1;
        }
    }
    if (linked_any) {
        InterlockedIncrement(&g_tier0_relink_ops);
    }
}

static void lt_tier0_safepoint_unlink_all(void) {
    LONG cnt;
    if (!InterlockedCompareExchange(&g_tier0.ready, 0, 0)) return;
    cnt = g_tier0_unlinked_cnt;
    if (cnt <= 0) return;
    if (cnt > LT_TIER0_MAX_UNLINKED) cnt = LT_TIER0_MAX_UNLINKED;
    for (LONG i = 0; i < cnt; ++i) {
        void *ik = g_tier0_unlinked_iks[i];
        void *cld;
        void **pp;
        if (!ik || !g_tier0_unlinked_relinked[i]) continue;
        cld = *(void **)((uint8_t *)ik + g_tier0.klass_cld_off);
        if (cld) {
            pp = (void **)((uint8_t *)cld + g_tier0.cld_klasses_off);
            while (*pp != NULL) {
                if (*pp == ik) {
                    *pp = *(void **)((uint8_t *)ik + g_tier0.klass_next_link_off);
                    *(void **)((uint8_t *)ik + g_tier0.klass_next_link_off) = NULL;
                    break;
                }
                pp = (void **)((uint8_t *)(*pp) + g_tier0.klass_next_link_off);
            }
        }
        g_tier0_unlinked_relinked[i] = 0;
    }
}

static void *lt_tier0_class_to_ik(lt_jclass_t cls) {
    void *mirror_oop;
    uint32_t koff;
    if (!cls || !g_tier0.p_jlc_klass_off) return NULL;
    mirror_oop = lt_tier0_resolve_handle_oop(cls);
    if (!mirror_oop) return NULL;
    koff = *(uint32_t *)g_tier0.p_jlc_klass_off;
    return *(void **)((uint8_t *)mirror_oop + koff);
}

static lt_jclass_t __stdcall lt_tier0_vm_worker(lt_jclass_t lookup, const char *name, const uint8_t *buf, lt_jsize_t len,
                                                lt_jobject_t pd, uint8_t init, uint32_t flags, lt_jobject_t classData,
                                                void *thread) {
    typedef void *(*fn_nest_host_t)(void *, void *);
    typedef void *(*fn_new_symbol_t)(const char *, int);
    typedef void *(*fn_cfs_ctor_t)(void *, const uint8_t *, lt_jsize_t, const char *, uint8_t, uint8_t);
    typedef void *(*fn_resolve_hidden_t)(void *, void *, void *, lt_class_load_info_t *, void *);
    typedef void  (*fn_cld_dec_t)(void *);
    typedef lt_jclass_t (*fn_make_local_t)(void *, void *, uint32_t);

    (void)name;
    (void)init;
    lt_tier0_tls_ctx_t *ctx = (lt_tier0_tls_ctx_t *)TlsGetValue(g_tier0_tls_ctx);
    void *ik = lt_tier0_class_to_ik(lookup);
    if (!ik) {
        if (ctx) ctx->stage_err = -10;
        return NULL;
    }


    if (buf == NULL && len == LT_TIER0_OP_GET_REFS) {
        void *cp = *(void **)((uint8_t *)ik + g_tier0.ik_constants_off);
        void *cpc = cp ? *(void **)((uint8_t *)cp + g_tier0.cp_cache_off) : NULL;
        void *refs_handle = cpc ? *(void **)((uint8_t *)cpc + g_tier0.cpc_resolved_refs_off) : NULL;
        void *refs_oop = refs_handle ? lt_tier0_resolve_handle_oop(refs_handle) : NULL;
        return refs_oop ? ((fn_make_local_t)g_tier0.fn_make_local)(thread, refs_oop, 0u) : NULL;
    }
    if (buf == NULL && len == LT_TIER0_OP_DEOPT_CLASS) {
        typedef uint8_t (*fn_make_not_entrant_t)(void *);
        void *methods = *(void **)((uint8_t *)ik + g_tier0.ik_methods_off);
        void *cp = g_tier0.ik_constants_off ? *(void **)((uint8_t *)ik + g_tier0.ik_constants_off) : NULL;
        int32_t mcnt = 0;
        void **mptrs = NULL;
        if (methods) {
            mcnt = *(int32_t *)methods;
            if (mcnt < 0 || mcnt > 4096) mcnt = 0;
            mptrs = (void **)((uint8_t *)methods + 8);
        }
        if (mptrs && g_tier0.method_code_off) {
            for (int32_t i = 0; i < mcnt; ++i) {
                void *m = mptrs[i];
                void *cm_old;
                if (!m) continue;
                cm_old = *(void **)((uint8_t *)m + g_tier0.method_code_off);
                if (cm_old && g_tier0.fn_make_not_entrant) {
                    ((fn_make_not_entrant_t)g_tier0.fn_make_not_entrant)(cm_old);
                }
                if (g_tier0.method_adapter_off && g_tier0.method_from_comp_off &&
                        g_tier0.method_i2i_off && g_tier0.method_from_interp_off) {
                    void *adapter = *(void **)((uint8_t *)m + g_tier0.method_adapter_off);
                    void *c2i = adapter ? *(void **)((uint8_t *)adapter + g_tier0.adapter_c2i_off) : NULL;
                    void *i2i = *(void **)((uint8_t *)m + g_tier0.method_i2i_off);
                    if (c2i) {
                        *(void **)((uint8_t *)m + g_tier0.method_from_comp_off) = c2i;
                    }
                    if (i2i) {
                        *(void **)((uint8_t *)m + g_tier0.method_from_interp_off) = i2i;
                    }
                    *(void **)((uint8_t *)m + g_tier0.method_code_off) = NULL;
                }
            }
        }

        if (g_tier0.fn_make_not_entrant && g_tier0.p_cc_heaps_slot && g_tier0.nmethod_vtable && g_tier0.nm_meta_off) {
            void *heaps = *(void **)g_tier0.p_cc_heaps_slot;
            if (heaps) {
                int32_t hlen = *(int32_t *)heaps;
                void **hdata = *(void ***)((uint8_t *)heaps + 8);
                void *to_deopt[256];
                int nd = 0;
                if (hlen > 0 && hlen <= 16 && hdata) {
                    for (int32_t h = 0; h < hlen; ++h) {
                        uint8_t *heap = (uint8_t *)hdata[h];
                        if (!heap) continue;
                        uint8_t *low = *(uint8_t **)(heap + g_tier0.ch_mem_low_off);
                        uint8_t *high = *(uint8_t **)(heap + g_tier0.ch_mem_high_off);
                        int32_t seg_shift = *(int32_t *)(heap + g_tier0.ch_seg_shift_off);
                        if (!low || !high || high <= low || seg_shift < 4 || seg_shift > 12) continue;
                        uint8_t *p = low;
                        while (p + 0x10u < high) {
                            size_t blk_len = *(size_t *)p;
                            uint8_t used = p[8];
                            size_t step;
                            if (blk_len == 0 || blk_len > 0x1000000u) break;
                            step = blk_len << (unsigned)seg_shift;
                            if (step < 0x10u || p + step > high) break;
                            if (used) {
                                uint8_t *cb = p + 0x10u;
                                if (cb + g_tier0.nm_state_off + 1u <= p + step &&
                                        *(uintptr_t *)cb == g_tier0.nmethod_vtable &&
                                        (uint8_t)cb[g_tier0.nm_state_off] < 2u) {
                                    int hit = 0;
                                    void *nm_m = *(void **)(cb + g_tier0.cm_method_off);
                                    if (nm_m && mptrs) {
                                        for (int32_t i = 0; i < mcnt; ++i) {
                                            if (mptrs[i] == nm_m) { hit = 1; break; }
                                        }
                                    }
                                    if (!hit) {
                                        int32_t cb_sz = *(int32_t *)(cb + g_tier0.cb_size_off);
                                        int32_t moff = *(int32_t *)(cb + g_tier0.nm_meta_off);
                                        int32_t mend = 0;
                                        uintptr_t sd_begin = *(uintptr_t *)(cb + g_tier0.nm_scopes_data_off);
                                        if (cb_sz > 0x140 && (size_t)cb_sz <= step) {
                                            if (sd_begin > (uintptr_t)cb && sd_begin - (uintptr_t)cb <= (uintptr_t)cb_sz) {
                                                mend = (int32_t)(sd_begin - (uintptr_t)cb);
                                            }
                                            if (moff > 0 && mend > moff && mend <= cb_sz && ((mend - moff) & 7) == 0) {
                                                uintptr_t *mp = (uintptr_t *)(cb + moff);
                                                uintptr_t *me = (uintptr_t *)(cb + mend);
                                                for (; mp < me && !hit; ++mp) {
                                                    uintptr_t mv = *mp;
                                                    if (!mv) continue;
                                                    if (mv == (uintptr_t)ik || (cp && mv == (uintptr_t)cp)) {
                                                        hit = 1; break;
                                                    }
                                                    if (mptrs) {
                                                        for (int32_t i = 0; i < mcnt; ++i) {
                                                            if (mv == (uintptr_t)mptrs[i]) { hit = 1; break; }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if (hit) {
                                        to_deopt[nd++] = cb;
                                        if (nd == 256) {
                                            for (int i = 0; i < nd; ++i) {
                                                uint8_t *dcb = (uint8_t *)to_deopt[i];
                                                if (*(uintptr_t *)dcb == g_tier0.nmethod_vtable && (uint8_t)dcb[g_tier0.nm_state_off] < 2u) {
                                                    ((fn_make_not_entrant_t)g_tier0.fn_make_not_entrant)(dcb);
                                                }
                                            }
                                            nd = 0;
                                        }
                                    }
                                }
                            }
                            p += step;
                        }
                    }
                }
                for (int i = 0; i < nd; ++i) {
                    uint8_t *cb = (uint8_t *)to_deopt[i];
                    if (*(uintptr_t *)cb == g_tier0.nmethod_vtable && (uint8_t)cb[g_tier0.nm_state_off] < 2u) {
                        ((fn_make_not_entrant_t)g_tier0.fn_make_not_entrant)(cb);
                    }
                }
            }
        }
        return lookup;
    }
    if (buf == NULL && len == LT_TIER0_OP_UNLINK_CLD) {
        lt_tier0_unlink_ik_from_cld(ik, thread);
        return lookup;
    }

    if (!buf || len <= 0) {
        if (ctx) ctx->stage_err = -11;
        return NULL;
    }

    uint32_t full_flags = ctx ? ctx->full_flags : flags;
    void *host_cld = *(void **)((uint8_t *)ik + g_tier0.klass_cld_off);
    if (!host_cld) {
        if (ctx) ctx->stage_err = -12;
        return NULL;
    }


    void *dyn_nest_host = NULL;
    if (full_flags & LT_ANON_NESTMATE) {
        dyn_nest_host = ((fn_nest_host_t)g_tier0.fn_nest_host)(ik, thread);
        if (*(void **)((uint8_t *)thread + g_tier0.thr_pending_exc_off) != NULL) {
            if (ctx) ctx->stage_err = -13;
            return NULL;
        }
    }


    void *pd_oop = pd ? lt_tier0_resolve_handle_oop(pd) : NULL;
    void *pd_h = pd_oop ? lt_tier0_make_handle(thread, pd_oop) : NULL;
    void *cd_oop = classData ? lt_tier0_resolve_handle_oop(classData) : NULL;
    void *cd_h = cd_oop ? lt_tier0_make_handle(thread, cd_oop) : NULL;


    void *loader_oop = (ctx && ctx->host_loader) ? lt_tier0_resolve_handle_oop(ctx->host_loader) : NULL;
    if (!loader_oop && *(uint8_t *)((uint8_t *)host_cld + g_tier0.cld_mirror_holder_off) == 0) {
        void *cl_h = *(void **)((uint8_t *)host_cld + g_tier0.cld_class_loader_off);
        if (cl_h) loader_oop = lt_tier0_resolve_handle_oop(cl_h);
    }
    void *loader_h = loader_oop ? lt_tier0_make_handle(thread, loader_oop) : NULL;

    uint8_t cfs[96];
    memset(cfs, 0, sizeof(cfs));
    uint8_t need_verify = (full_flags & LT_ANON_SKIP_VERIFY) ? 0u : 1u;
    const char *cfs_src = (full_flags & LT_ANON_STRIP_DEBUG) ? ""
            : ((name && name[0]) ? name : "__JVM_DefineClass__");
    ((fn_cfs_ctor_t)g_tier0.c_cfs_ctor)(cfs, buf, len, cfs_src, need_verify, 0);

    void *name_sym = NULL;
    if (name && name[0] && g_tier0.c_new_symbol) {
        int nlen = 0;
        while (nlen < 65535 && name[nlen] != '\0') nlen++;
        if (nlen > 0) {
            name_sym = ((fn_new_symbol_t)g_tier0.c_new_symbol)(name, nlen);
        }
    }

    lt_class_load_info_t cli;
    memset(&cli, 0, sizeof(cli));
    cli.protection_domain = pd_h;
    cli.dynamic_nest_host = dyn_nest_host;
    cli.class_data = cd_h;
    cli.is_hidden = (full_flags & LT_ANON_NO_HIDDEN_FLAG) ? 0u : 1u;
    cli.is_strong = (full_flags & LT_ANON_STRONG_CLD) ? 1u : 0u;
    cli.can_access_vm_annotations = (full_flags & LT_ANON_ACCESS_VM_ANNOTATIONS) ? 1u : 0u;

    void *new_ik = ((fn_resolve_hidden_t)g_tier0.c_resolve_hidden)(cfs, name_sym, loader_h, &cli, thread);
    if (*(void **)((uint8_t *)thread + g_tier0.thr_pending_exc_off) != NULL || !new_ik) {
        if (ctx) ctx->stage_err = -14;
        return NULL;
    }


    if (!cli.is_strong) {
        void *new_cld = *(void **)((uint8_t *)new_ik + g_tier0.klass_cld_off);
        if (new_cld && g_tier0.fn_cld_dec_keep_alive) {
            ((fn_cld_dec_t)g_tier0.fn_cld_dec_keep_alive)(new_cld);
        }
    }


    if (full_flags & LT_ANON_UNLINK_CLD) {
        lt_tier0_unlink_ik_from_cld(new_ik, thread);
    }

    void *mirror_handle = *(void **)((uint8_t *)new_ik + g_tier0.klass_java_mirror_off);
    void *mirror_oop = mirror_handle ? lt_tier0_resolve_handle_oop(mirror_handle) : NULL;
    return mirror_oop ? ((fn_make_local_t)g_tier0.fn_make_local)(thread, mirror_oop, 0u) : NULL;
}

static uint32_t lt_tier0_find_str_xref(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz,
                                         uint32_t rrva, uint32_t rsz, const char *needle) {
    size_t nlen = strlen(needle) + 1u;
    uint32_t sr = 0;
    const uint8_t *m = img->mapped;
    if (!m || rrva + rsz > img->image_size || trva + tsz > img->image_size) return 0;
    for (uint32_t r = rrva; r + (uint32_t)nlen <= rrva + rsz; ++r) {
        if (memcmp(m + r, needle, nlen) == 0) { sr = r; break; }
    }
    if (!sr) return 0;
    for (uint32_t off = trva; off + 7u <= trva + tsz; ++off) {
        if ((m[off] & 0xF0u) == 0x40u && m[off + 1] == 0x8Du && (m[off + 2] & 0xC7u) == 0x05u) {
            int32_t disp = 0;
            memcpy(&disp, m + off + 3, 4);
            if ((uint32_t)((int64_t)off + 7 + disp) == sr) {
                return off;
            }
        }
    }
    return 0;
}

static int lt_tier0_discover_and_clone(const lt_disk_jvm_t *img) {
    uint32_t trva = 0, tsz = 0, rrva = 0, rsz = 0;
    uint64_t off = 0;
    int64_t ival = 0;
    lt_call_site_t calls[96];
    int nc;

    if (!img || !img->mapped) { g_tier0.last_fail = 1; return 0; }
    if (g_tier0_tls_ctx == TLS_OUT_OF_INDEXES) {
        g_tier0_tls_ctx = TlsAlloc();
        if (g_tier0_tls_ctx == TLS_OUT_OF_INDEXES) { g_tier0.last_fail = 2; return 0; }
    }

    if (!lt_tier0_find_text_rdata(img, &trva, &tsz, &rrva, &rsz)) { g_tier0.last_fail = 3; return 0; }


    if (!lt_tier0_vmstruct(img, "Thread", "_resource_area", &off, NULL)) { g_tier0.last_fail = 4; return 0; }
    g_tier0.thr_resource_area_off = (uint32_t)off;
    g_tier0.thr_handle_area_off = g_tier0.thr_resource_area_off + 8u;
    g_tier0.thr_pending_exc_off = lt_tier0_vmstruct(img, "ThreadShadow", "_pending_exception", &off, NULL) ? (uint32_t)off : 8u;
    if (!lt_tier0_vmstruct(img, "Klass", "_java_mirror", &off, NULL)) { g_tier0.last_fail = 5; return 0; }
    g_tier0.klass_java_mirror_off = (uint32_t)off;
    if (!lt_tier0_vmstruct(img, "Klass", "_class_loader_data", &off, NULL)) { g_tier0.last_fail = 6; return 0; }
    g_tier0.klass_cld_off = (uint32_t)off;
    g_tier0.klass_next_link_off = lt_tier0_vmstruct(img, "Klass", "_next_link", &off, NULL) ? (uint32_t)off : 0x90u;
    g_tier0.klass_access_flags_off = lt_tier0_vmstruct(img, "Klass", "_access_flags", &off, NULL) ? (uint32_t)off : 0xa4u;
    if (!lt_tier0_vmstruct(img, "InstanceKlass", "_constants", &off, NULL)) { g_tier0.last_fail = 7; return 0; }
    g_tier0.ik_constants_off = (uint32_t)off;
    g_tier0.ik_methods_off = lt_tier0_vmstruct(img, "InstanceKlass", "_methods", &off, NULL) ? (uint32_t)off : 0x190u;
    if (!lt_tier0_vmstruct(img, "InstanceKlass", "_init_state", &off, NULL)) { g_tier0.last_fail = 8; return 0; }
    g_tier0.ik_init_state_off = (uint32_t)off;
    if (!lt_tier0_vmstruct(img, "InstanceKlass", "_misc_flags", &off, NULL)) { g_tier0.last_fail = 9; return 0; }
    g_tier0.ik_misc_flags_off = (uint32_t)off;
    if (!lt_tier0_vmstruct(img, "ConstantPool", "_cache", &off, NULL)) { g_tier0.last_fail = 10; return 0; }
    g_tier0.cp_cache_off = (uint32_t)off;
    if (!lt_tier0_vmstruct(img, "ConstantPoolCache", "_resolved_references", &off, NULL)) { g_tier0.last_fail = 11; return 0; }
    g_tier0.cpc_resolved_refs_off = (uint32_t)off;
    g_tier0.cld_class_loader_off = lt_tier0_vmstruct(img, "ClassLoaderData", "_class_loader", &off, NULL) ? (uint32_t)off : 0x8u;
    g_tier0.cld_klasses_off = lt_tier0_vmstruct(img, "ClassLoaderData", "_klasses", &off, NULL) ? (uint32_t)off : 0x38u;
    g_tier0.cld_mirror_holder_off = lt_tier0_vmstruct(img, "ClassLoaderData", "_has_class_mirror_holder", &off, NULL) ? (uint32_t)off : 0x21u;
    g_tier0.method_code_off = lt_tier0_vmstruct(img, "Method", "_code", &off, NULL) ? (uint32_t)off : 0x48u;
    g_tier0.method_const_off = lt_tier0_vmstruct(img, "Method", "_constMethod", &off, NULL) ? (uint32_t)off : 0x8u;
    g_tier0.method_counters_off = lt_tier0_vmstruct(img, "Method", "_method_counters", &off, NULL) ? (uint32_t)off : 0x18u;
    g_tier0.method_access_flags_off = lt_tier0_vmstruct(img, "Method", "_access_flags", &off, NULL) ? (uint32_t)off : 0x28u;
    g_tier0.method_adapter_off = (g_tier0.method_access_flags_off == g_tier0.method_counters_off + 0x10u)
                                 ? (g_tier0.method_counters_off + 8u) : 0x20u;
    g_tier0.method_i2i_off = lt_tier0_vmstruct(img, "Method", "_i2i_entry", &off, NULL) ? (uint32_t)off : 0x38u;
    g_tier0.method_from_comp_off = lt_tier0_vmstruct(img, "Method", "_from_compiled_entry", &off, NULL) ? (uint32_t)off : 0x40u;
    g_tier0.method_from_interp_off = lt_tier0_vmstruct(img, "Method", "_from_interpreted_entry", &off, NULL) ? (uint32_t)off : 0x50u;
    g_tier0.adapter_c2i_off = 0x20u;
    {
        uint64_t cc_addr = 0, ch_mem = 0, vs_low = 0, vs_high = 0;
        if (lt_tier0_vmstruct(img, "CodeCache", "_heaps", NULL, &cc_addr)) {
            g_tier0.p_cc_heaps_slot = (uintptr_t)cc_addr;
        }
        ch_mem = lt_tier0_vmstruct(img, "CodeHeap", "_memory", &off, NULL) ? off : 0x8u;
        vs_low = lt_tier0_vmstruct(img, "VirtualSpace", "_low", &off, NULL) ? off : 0x10u;
        vs_high = lt_tier0_vmstruct(img, "VirtualSpace", "_high", &off, NULL) ? off : 0x18u;
        g_tier0.ch_mem_low_off = (uint32_t)(ch_mem + vs_low);
        g_tier0.ch_mem_high_off = (uint32_t)(ch_mem + vs_high);
        g_tier0.ch_seg_shift_off = lt_tier0_vmstruct(img, "CodeHeap", "_log2_segment_size", &off, NULL) ? (uint32_t)off : 0x100u;
        g_tier0.cb_size_off = lt_tier0_vmstruct(img, "CodeBlob", "_size", &off, NULL) ? (uint32_t)off : 0xcu;
        g_tier0.cm_method_off = lt_tier0_vmstruct(img, "CompiledMethod", "_method", &off, NULL) ? (uint32_t)off : 0x70u;
        g_tier0.nm_state_off = lt_tier0_vmstruct(img, "nmethod", "_state", &off, NULL) ? (uint32_t)off : 0x13bu;
        g_tier0.nm_meta_off = lt_tier0_vmstruct(img, "nmethod", "_metadata_offset", &off, NULL) ? (uint32_t)off : 0x104u;
        g_tier0.nm_scopes_data_off = lt_tier0_vmstruct(img, "CompiledMethod", "_scopes_data_begin", &off, NULL) ? (uint32_t)off : 0x78u;
    }
    g_tier0.ik_linked_state = lt_tier0_vmint(img, "InstanceKlass::linked", &ival) ? (uint8_t)ival : 2u;


    uintptr_t str_incomp = lt_tier0_find_rdata_str(img, rrva, rsz, "Incompatible magic value");
    if (!str_incomp) { g_tier0.last_fail = 12; return 0; }
    g_tier0.fn_cfp_parse_stream = lt_tier0_find_unique_lea_ref_fn(img, trva, tsz, str_incomp);
    if (!g_tier0.fn_cfp_parse_stream) { g_tier0.last_fail = 13; return 0; }

    uintptr_t ps_callers[4];
    if (lt_tier0_find_direct_callers(img, trva, tsz, g_tier0.fn_cfp_parse_stream, ps_callers, NULL, NULL, 4) != 1) {
        g_tier0.last_fail = 14; return 0;
    }
    g_tier0.fn_cfp_ctor = ps_callers[0];

    nc = lt_tier0_collect_calls_ex(img, g_tier0.fn_cfp_ctor, lt_tier0_pdata_size(img, g_tier0.fn_cfp_ctor), calls, 32);
    if (nc < 2) { g_tier0.last_fail = 15; return 0; }

    if (calls[nc - 2].target == g_tier0.fn_cfp_parse_stream) {
        g_tier0.fn_cfp_post_process = calls[nc - 1].target;
    } else {
        int found_ps = 0;
        for (int i = 0; i + 1 < nc; ++i) {
            if (calls[i].target == g_tier0.fn_cfp_parse_stream) {
                g_tier0.fn_cfp_post_process = calls[i + 1].target;
                found_ps = 1; break;
            }
        }
        if (!found_ps) { g_tier0.last_fail = 16; return 0; }
    }

    uintptr_t ctor_callers[8]; uint32_t ctor_cszs[8]; uintptr_t ctor_csites[8];
    int n_ctor_callers = lt_tier0_find_direct_callers(img, trva, tsz, g_tier0.fn_cfp_ctor,
                                                      ctor_callers, ctor_cszs, ctor_csites, 8);
    if (n_ctor_callers < 1) { g_tier0.last_fail = 17; return 0; }


    g_tier0.fn_jvm_lookup_define_class = lt_disk_export_addr(img, "JVM_LookupDefineClass");
    if (!g_tier0.fn_jvm_lookup_define_class) { g_tier0.last_fail = 18; return 0; }

    uint32_t jldc_sz = lt_tier0_pdata_size(img, g_tier0.fn_jvm_lookup_define_class);
    nc = lt_tier0_collect_calls_ex(img, g_tier0.fn_jvm_lookup_define_class, jldc_sz, calls, 32);
    if (nc < 6 || !jldc_sz) { g_tier0.last_fail = 19; return 0; }
    {
        const uint8_t *jp = lt_clean_ptr(img, g_tier0.fn_jvm_lookup_define_class, 64u);
        for (uint32_t pos = 0; jp && pos + 7u < 64u;) {
            hde64s hs; memset(&hs, 0, sizeof(hs));
            unsigned il = hde64_disasm(jp + pos, &hs);
            if (!il) break;
            if (jp[pos] == 0x48 && jp[pos + 1] == 0x8D && jp[pos + 2] == 0x99 && hs.flags & F_DISP32) {
                int32_t d = (int32_t)hs.disp.disp32;
                if (d < 0) { g_tier0.jni_env_off = (uint32_t)(-d); break; }
            }
            pos += il;
        }
    }

    for (int i = nc - 1; i >= 0; --i) {
        uintptr_t t = calls[i].target;
        const uint8_t *tp = lt_clean_ptr(img, t, 8);
        if (tp && tp[0] == 0x4C && tp[1] == 0x8B && tp[2] == 0xDC) {
            g_tier0.fn_lookup_define_class = t;
            break;
        }
    }
    if (!g_tier0.fn_lookup_define_class) g_tier0.fn_lookup_define_class = calls[5].target;


    uint32_t ldc_limit = lt_tier0_scan_fn_limit(img, g_tier0.fn_lookup_define_class, 3072u);
    if (ldc_limit < 256u) { g_tier0.last_fail = 20; return 0; }
    {
        const uint8_t *lp = lt_clean_ptr(img, g_tier0.fn_lookup_define_class, ldc_limit);
        lt_call_site_t lcalls[96];
        int nlc = lt_tier0_collect_calls_ex(img, g_tier0.fn_lookup_define_class, ldc_limit, lcalls, 96);

        for (uint32_t pos = 0; pos + 16u < ldc_limit;) {
            hde64s hs; memset(&hs, 0, sizeof(hs));
            unsigned il = hde64_disasm(lp + pos, &hs);
            if (!il) break;
            int is_tag_test = 0;
            if (pos + 24u < ldc_limit) {
                if (lp[pos] == 0xF6 && (lp[pos + 1] & 0xF8) == 0xC0 && lp[pos + 2] == 0x01) is_tag_test = 1;
                else if ((lp[pos] & 0xF0) == 0x40 && lp[pos + 1] == 0xF6 && (lp[pos + 2] & 0xF8) == 0xC0 && lp[pos + 3] == 0x01) is_tag_test = 1;
            }
            if (!g_tier0.pp_strong_oop_load && is_tag_test) {
                uint32_t sp = pos;
                int found_weak = 0;
                for (int step = 0; step < 12 && sp + 6u < ldc_limit; ++step) {
                    hde64s h2; unsigned il2 = hde64_disasm(lp + sp, &h2);
                    if (!il2) break;
                    if (lp[sp] == 0xFF && lp[sp + 1] == 0x15) {
                        int32_t d = 0; memcpy(&d, lp + sp + 2, 4);
                        uintptr_t ptr = g_tier0.fn_lookup_define_class + sp + 6u + d;
                        if (!found_weak) { g_tier0.pp_weak_oop_load = ptr; found_weak = 1; }
                        else {
                            g_tier0.pp_strong_oop_load = ptr;
                            uint32_t sp2 = sp + 6u;
                            for (int st2 = 0; st2 < 4 && sp2 + 6u < ldc_limit; ++st2) {
                                if (lp[sp2] == 0x8B && lp[sp2 + 1] == 0x15) {
                                    int32_t d2 = 0; memcpy(&d2, lp + sp2 + 2, 4);
                                    g_tier0.p_jlc_klass_off = g_tier0.fn_lookup_define_class + sp2 + 6u + d2;
                                    break;
                                }
                                hde64s h3; unsigned il3 = hde64_disasm(lp + sp2, &h3);
                                if (!il3) break;
                                sp2 += il3;
                            }
                            break;
                        }
                    }
                    sp += il2;
                }
            }
            if (!g_tier0.fn_arena_amalloc && lp[pos] == 0x45 && lp[pos + 1] == 0x33 && lp[pos + 2] == 0xC0) {
                uint32_t sp = pos;
                int saw_8 = 0;
                for (int s = 0; s < 5 && sp + 5u < ldc_limit; ++s) {
                    hde64s h2; unsigned il2 = hde64_disasm(lp + sp, &h2);
                    if (!il2) break;
                    if ((lp[sp] == 0xBA && lp[sp + 1] == 0x08 && lp[sp + 2] == 0x00) ||
                            (lp[sp] == 0x41 && lp[sp + 1] == 0x8D && lp[sp + 2] == 0x50 && lp[sp + 3] == 0x08)) {
                        saw_8 = 1;
                    }
                    if (saw_8 && lp[sp] == 0xE8) {
                        int32_t rel = 0; memcpy(&rel, lp + sp + 1, 4);
                        uintptr_t tgt = g_tier0.fn_lookup_define_class + sp + 5u + rel;
                        uint32_t tsz2 = lt_tier0_pdata_size(img, tgt);
                        if (tsz2 > 0 && tsz2 < 2500u) { g_tier0.fn_arena_amalloc = tgt; break; }
                    }
                    sp += il2;
                }
            }
            pos += il;
        }


        for (int i = 0; i < nlc && !g_tier0.fn_resolve_from_stream; ++i) {
            for (int j = i + 1; j < nlc; ++j) {
                if (lcalls[i].target == lcalls[j].target) {
                    uint32_t rfs_sz = lt_tier0_scan_fn_limit(img, lcalls[i].target, 112u);
                    lt_call_site_t rc[4];
                    if (rfs_sz > 16u && rfs_sz <= 112u &&
                            lt_tier0_collect_calls_ex(img, lcalls[i].target, rfs_sz, rc, 4) == 2 &&
                            rc[0].target != rc[1].target) {
                        uint32_t rh_sz = lt_tier0_scan_fn_limit(img, rc[0].target, 2048u);
                        if (rh_sz >= 250u) {
                            lt_call_site_t rhc[32];
                            int nhc = lt_tier0_collect_calls_ex(img, rc[0].target, rh_sz, rhc, 32);
                            int calls_cfs = 0;
                            for (int k = 0; k < nhc && !calls_cfs; ++k) {
                                for (int m = 0; m < n_ctor_callers; ++m) {
                                    if (rhc[k].target == ctor_callers[m]) { calls_cfs = 1; break; }
                                }
                            }
                            if (calls_cfs) {
                                g_tier0.fn_resolve_from_stream = lcalls[i].target;
                                g_tier0.fn_resolve_hidden = rc[0].target;
                                break;
                            }
                        }
                    }
                }
            }
        }

        for (int i = 1; i < nlc && lcalls[i].target != g_tier0.fn_resolve_from_stream; ++i) {
            uintptr_t tgt = lcalls[i].target;
            uint32_t csz = lt_tier0_pdata_size(img, tgt);
            if (csz < 300u) csz = lt_tier0_scan_fn_limit(img, tgt, 4096u);
            if (csz >= 300u && tgt != g_tier0.fn_arena_amalloc && tgt != lcalls[0].target) {
                int cnt = 0;
                for (int k = 0; k < nlc; ++k) if (lcalls[k].target == tgt) cnt++;
                if (cnt == 1) {
                    g_tier0.fn_nest_host = tgt;
                    break;
                }
            }
        }

        for (int i = nlc - 1; i >= 0; --i) {
            const uint8_t *tp = lt_clean_ptr(img, lcalls[i].target, 16);
            if (tp && tp[0] == 0x48 && tp[1] == 0x85 && tp[2] == 0xD2 && tp[3] == 0x75) {
                g_tier0.fn_make_local = lcalls[i].target;
                break;
            }
        }

        for (int i = 0; i < nlc; ++i) {
            const uint8_t *tp = lt_clean_ptr(img, lcalls[i].target, 16);
            if (tp && tp[0] == 0x80 && tp[1] == 0x79 && tp[2] == (uint8_t)g_tier0.cld_mirror_holder_off &&
                    tp[3] == 0x00 && tp[4] == 0x74 && tp[6] == 0xFF && tp[7] == 0x49 && tp[9] == 0xC3) {
                g_tier0.fn_cld_dec_keep_alive = lcalls[i].target;
                break;
            }
        }
    }
    {
        uint32_t m = 0;
        if (!g_tier0.pp_strong_oop_load) m |= (1u << 8);
        if (!g_tier0.p_jlc_klass_off)    m |= (1u << 9);
        if (!g_tier0.fn_arena_amalloc)   m |= (1u << 10);
        if (!g_tier0.fn_resolve_hidden)  m |= (1u << 11);
        if (!g_tier0.fn_nest_host)       m |= (1u << 12);
        if (!g_tier0.fn_make_local)      m |= (1u << 13);
        if (m) {
            g_tier0.diag_mask = m;
            g_tier0.last_fail = 21;
            return 0;
        }
    }


    nc = lt_tier0_collect_calls_ex(img, g_tier0.fn_resolve_hidden, lt_tier0_pdata_size(img, g_tier0.fn_resolve_hidden), calls, 32);
    if (nc < 10) { g_tier0.last_fail = 22; return 0; }
    {
        int create_idx = -1, unlock_idx = -1;
        for (int i = 0; i < nc; ++i) {
            for (int j = 0; j < n_ctor_callers; ++j) {
                if (calls[i].target == ctor_callers[j]) {
                    g_tier0.fn_create_from_stream = calls[i].target;
                    create_idx = i;
                    break;
                }
            }
            if (create_idx >= 0) break;
        }
        if (create_idx < 1) { g_tier0.last_fail = 23; return 0; }
        g_tier0.fn_resolve_cld = calls[create_idx - 1].target;


        for (int i = create_idx + 1; i + 4 < nc; ++i) {

            if (calls[i].target == g_tier0.fn_cld_dec_keep_alive) continue;
            uint32_t sz_i = lt_tier0_pdata_size(img, calls[i].target);
            if (!g_tier0.fn_cld_init_holder && sz_i > 0 && sz_i <= 80u) {
                const uint8_t *cp = lt_clean_ptr(img, g_tier0.fn_resolve_hidden + calls[i].offset - 12, 16);
                if (cp) { g_tier0.fn_cld_init_holder = calls[i].target; continue; }
            }
        }

        int lc_idx = -1;
        for (int i = create_idx + 1; i < nc; ++i) {
            const uint8_t *np = lt_clean_ptr(img, calls[i].target, 16);
            if (np && np[0] == 0x80 && np[1] == 0xB9 &&
                    ((np[7] == 0x0F && np[8] == 0x82) || np[7] == 0x72)) {
                g_tier0.fn_link_class = calls[i].target;
                lc_idx = i;
                break;
            }
        }
        if (!g_tier0.fn_link_class) { g_tier0.last_fail = 24; return 0; }

        for (int i = create_idx + 1; i < lc_idx; ++i) {
            uint32_t off_m = calls[i].offset;
            uint32_t win = (off_m >= 28u) ? 28u : off_m;
            const uint8_t *rp = lt_clean_ptr(img, g_tier0.fn_resolve_hidden + off_m - win, win);
            if (rp && !g_tier0.p_sd_lock_slot) {
                for (uint32_t k = 0; k + 7u <= win; ++k) {
                    if ((rp[k] == 0x48 || rp[k] == 0x4C) && rp[k + 1] == 0x8B && (rp[k + 2] & 0xC7) == 0x05) {
                        int32_t d = 0; memcpy(&d, rp + k + 3, 4);
                        g_tier0.p_sd_lock_slot = (g_tier0.fn_resolve_hidden + off_m - win) + k + 7u + d;
                        g_tier0.fn_mutex_lock = calls[i].target;
                        if (lc_idx > i + 1) {
                            g_tier0.fn_mutex_unlock = calls[lc_idx - 1].target;
                        }
                        break;
                    }
                }
            }
        }

        for (int i = lc_idx + 1; i < nc; ++i) {
            if (lt_tier0_pdata_size(img, calls[i].target) >= 120u) {
                g_tier0.fn_post_class_load = calls[i].target;
                break;
            }
        }

        {
            const uint8_t *lcp = lt_clean_ptr(img, g_tier0.fn_link_class, 32);
            if (lcp && lcp[0] == 0x80 && lcp[1] == 0xB9 && lcp[7] == 0x0F && lcp[8] == 0x82) {
                int32_t jb_rel = 0; memcpy(&jb_rel, lcp + 9, 4);
                g_tier0.fn_link_class_impl = g_tier0.fn_link_class + 13u + jb_rel;
            } else if (lcp && lcp[0] == 0x80 && lcp[1] == 0xB9 && lcp[7] == 0x72) {
                int8_t jb_rel8 = (int8_t)lcp[8];
                g_tier0.fn_link_class_impl = g_tier0.fn_link_class + 9u + jb_rel8;
            } else {
                g_tier0.last_fail = 25; return 0;
            }
        }
    }


    {
        uint32_t lci_sz = lt_tier0_pdata_size(img, g_tier0.fn_link_class_impl);
        if (lci_sz < 400u) lci_sz = lt_tier0_scan_fn_limit(img, g_tier0.fn_link_class_impl, 4096u);
        const uint8_t *ip = lt_clean_ptr(img, g_tier0.fn_link_class_impl, lci_sz);
        if (!ip || lci_sz < 400u) { g_tier0.last_fail = 26; return 0; }
        for (uint32_t pos = 0; pos + 16u < lci_sz;) {
            hde64s hs; unsigned il = hde64_disasm(ip + pos, &hs);
            if (!il) break;
            if (!g_tier0.fn_verifier_verify && pos + 20u < lci_sz &&
                    ip[pos] == 0xC0 && ip[pos + 1] == 0xEA && ip[pos + 2] == 0x02) {
                uint32_t sp = pos;
                for (int s = 0; s < 6 && sp + 5u < lci_sz; ++s) {
                    hde64s h2; unsigned il2 = hde64_disasm(ip + sp, &h2);
                    if (!il2) break;
                    if (ip[sp] == 0xE8) {
                        int32_t rel = 0; memcpy(&rel, ip + sp + 1, 4);
                        g_tier0.fn_verifier_verify = g_tier0.fn_link_class_impl + sp + 5u + rel;
                        break;
                    }
                    sp += il2;
                }
            }
            if (((ip[pos] == 0x41 && ip[pos + 1] == 0xC6 && ip[pos + 2] == 0x86) ||
                 (ip[pos] == 0xC6 && ip[pos + 1] == 0x86))) {

                uint32_t sp = pos;
                for (int s = 0; s < 16 && sp + 7u < lci_sz; ++s) {
                    hde64s h2; unsigned il2 = hde64_disasm(ip + sp, &h2);
                    if (!il2) break;
                    if (ip[sp] == 0xE8) {
                        int32_t rel = 0; memcpy(&rel, ip + sp + 1, 4);
                        uintptr_t tgt = g_tier0.fn_link_class_impl + sp + 5u + rel;
                        uint32_t tsz2 = lt_tier0_pdata_size(img, tgt);
                        if (tsz2 < 120u) tsz2 = lt_tier0_scan_fn_limit(img, tgt, 1024u);
                        if (tsz2 >= 120u && tgt != g_tier0.fn_mutex_lock && tgt != g_tier0.fn_mutex_unlock) {
                            int has_flag = 0;
                            uint32_t back = (sp >= 24u) ? 24u : sp;
                            for (uint32_t b = 10u; b <= back; ++b) {
                                if (ip[sp - b] == 0x80 && ip[sp - b + 1] == 0x3D) { has_flag = 1; break; }
                            }
                            if (has_flag) {
                                g_tier0.fn_post_class_prepare = tgt;
                                if (ip[sp + 5] == 0xB3 && ip[sp + 6] == 0x01) break;
                            }
                        }
                    }
                    sp += il2;
                }
            }
            pos += il;
        }
        if (!g_tier0.fn_verifier_verify) { g_tier0.last_fail = 27; return 0; }
    }


    uint32_t cfs_lim = lt_tier0_scan_fn_limit(img, g_tier0.fn_create_from_stream, 2048u);
    nc = lt_tier0_collect_calls_ex(img, g_tier0.fn_create_from_stream, cfs_lim, calls, 32);
    if (nc < 6) { g_tier0.last_fail = 28; return 0; }
    {
        int cfp_idx = -1, cik_idx = -1, dtor_idx = -1;
        g_tier0.fn_rm_ctor = calls[0].target;
        for (int i = 0; i < nc; ++i) {
            if (calls[i].target == g_tier0.fn_cfp_ctor) { cfp_idx = i; break; }
        }
        if (cfp_idx < 1 || cfp_idx + 2 >= nc) { g_tier0.last_fail = 29; return 0; }
        g_tier0.fn_cfs_ctor = calls[cfp_idx - 1].target;
        g_tier0.fn_cfp_create_ik = calls[cfp_idx + 1].target;
        cik_idx = cfp_idx + 1;
        for (int i = cik_idx + 1; i + 1 < nc; ++i) {
            uintptr_t cand = calls[i].target;
            uint32_t tsz2 = lt_tier0_pdata_size(img, cand);
            uintptr_t diff = (cand > g_tier0.fn_cfp_ctor) ? (cand - g_tier0.fn_cfp_ctor) : (g_tier0.fn_cfp_ctor - cand);
            if (tsz2 >= 400u && cand != g_tier0.fn_cfp_ctor && diff < 0x10000u) {
                g_tier0.fn_cfp_dtor = cand;
                dtor_idx = i;
                break;
            }
        }
        if (dtor_idx < 0) {
            for (int i = nc - 2; i > cik_idx; --i) {
                uintptr_t cand = calls[i].target;
                uint32_t tsz2 = lt_tier0_pdata_size(img, cand);
                uint32_t nsz = lt_tier0_pdata_size(img, calls[i + 1].target);
                if (tsz2 >= 400u && cand != g_tier0.fn_cfp_ctor && nsz > 0 && nsz <= 150u) {
                    g_tier0.fn_cfp_dtor = cand;
                    dtor_idx = i;
                    break;
                }
            }
        }
        if (dtor_idx < 0 || dtor_idx + 1 >= nc) { g_tier0.last_fail = 30; return 0; }
        g_tier0.fn_rm_dtor = calls[dtor_idx + 1].target;
    }


    nc = lt_tier0_collect_calls_ex(img, g_tier0.fn_cfp_create_ik, lt_tier0_pdata_size(img, g_tier0.fn_cfp_create_ik), calls, 16);
    if (nc < 2) { g_tier0.last_fail = 31; return 0; }
    g_tier0.fn_cfp_alloc_ik = calls[0].target;
    g_tier0.fn_cfp_fill_ik  = calls[nc - 1].target;
    {
        lt_call_site_t fcalls[96];
        int nfc = lt_tier0_collect_calls_ex(img, g_tier0.fn_cfp_fill_ik, lt_tier0_pdata_size(img, g_tier0.fn_cfp_fill_ik), fcalls, 96);
        for (int i = 0; i + 1 < nfc; ++i) {

            if (fcalls[i].offset > 0x180u && fcalls[i].offset < 0x260u) {
                uint32_t s = lt_tier0_pdata_size(img, fcalls[i].target);
                if (s >= 260u && s <= 500u) {
                    const uint8_t *np = lt_clean_ptr(img, fcalls[i].target, 32);
                    if (np && np[0] == 0x48 && np[1] == 0x85 && np[2] == 0xD2) {
                        g_tier0.fn_set_nest_host = fcalls[i].target;
                        break;
                    }
                }
            }
        }
    }


    {
        uint32_t mne_xr = lt_tier0_find_str_xref(img, trva, tsz, rrva, rsz, "made not entrant");
        if (mne_xr > trva + 0x400u) {
            uint32_t lo = mne_xr - 0x400u;
            uint32_t hi = mne_xr + 0x400u;
            if (hi + 10u > trva + tsz) hi = trva + tsz - 10u;
            for (uint32_t off2 = lo; off2 <= hi; ++off2) {
                const uint8_t *p2 = img->mapped + off2;
                if (p2[-1] == 0xCCu && p2[0] == 0xBAu && p2[1] == 0x02u &&
                        p2[2] == 0x00u && p2[3] == 0x00u && p2[4] == 0x00u && p2[5] == 0xE9u) {
                    g_tier0.fn_make_not_entrant = img->base + off2;

                    for (uint32_t q = rrva + 0xF8u; q + 8u <= rrva + rsz; q += 8u) {
                        uint64_t val = 0;
                        memcpy(&val, img->mapped + q, 8);
                        if (val == g_tier0.fn_make_not_entrant) {
                            g_tier0.nmethod_vtable = img->base + (q - 0xF8u);
                            break;
                        }
                    }
                    break;
                }
            }
        }
        uint32_t sym_xr = lt_tier0_find_str_xref(img, trva, tsz, rrva, rsz, "No class name given");
        if (sym_xr >= trva) {
            uint32_t lim = (trva + tsz - sym_xr > 0x180u) ? 0x180u : (trva + tsz - sym_xr);
            const uint8_t *sp = img->mapped + sym_xr;
            uint32_t pos2 = 0;
            uintptr_t last_jmp = 0;
            while (pos2 < lim) {
                hde64s hs2;
                unsigned int il = lt_hde64_disasm_safe(sp, pos2, lim, &hs2);
                if (!il) break;
                if (hs2.opcode == 0xCCu) break;
                if (hs2.opcode == 0xE9u && (hs2.flags & F_IMM32)) {
                    uintptr_t tgt = img->base + sym_xr + pos2 + il + (intptr_t)(int32_t)hs2.imm.imm32;
                    if (lt_in_jvm(img, tgt)) last_jmp = tgt;
                }
                pos2 += il;
            }
            if (last_jmp) g_tier0.fn_new_symbol = last_jmp;
        }
    }


    {
        uint8_t ret_v[1] = { 0xC3 };
        uint8_t ret_t[3] = { 0xB0, 0x01, 0xC3 };
        g_tier0.stub_ret_void = lt_tier0_slab_alloc(img, ret_v, sizeof(ret_v), 16u);
        g_tier0.stub_ret_true = lt_tier0_slab_alloc(img, ret_t, sizeof(ret_t), 16u);
        g_tier0.tramp_vm_worker = lt_tier0_emit_tramp(img, (void *)&lt_tier0_vm_worker);
        g_tier0.tramp_create_from_stream = lt_tier0_emit_tramp(img, (void *)&lt_tier0_create_from_stream_bridge);
        g_tier0.tramp_link_class = lt_tier0_emit_tramp(img, (void *)&lt_tier0_link_class_bridge);
        if (!g_tier0.stub_ret_void || !g_tier0.stub_ret_true || !g_tier0.tramp_vm_worker ||
                !g_tier0.tramp_create_from_stream || !g_tier0.tramp_link_class) {
            g_tier0.last_fail = 32; return 0;
        }
    }


    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_jvm_lookup_define_class, 16);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_cfp_parse_stream, 64);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_cfp_post_process, 40);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_cfp_alloc_ik, 24);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_cfp_fill_ik, 96);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_cfp_dtor, 40);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_link_class_impl, 48);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_resolve_hidden, 32);
    lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_nest_host, 24);
    if (g_tier0.fn_make_not_entrant) {
        lt_heal_direct_callees_from_disk(img, (void *)g_tier0.fn_make_not_entrant, 2);
    }


    g_tier0.c_new_symbol       = g_tier0.fn_new_symbol ? lt_tier0_clone_fn(img, g_tier0.fn_new_symbol, 0, NULL, 0) : NULL;
    g_tier0.c_cfs_ctor         = lt_tier0_clone_fn(img, g_tier0.fn_cfs_ctor, 1, NULL, 0);
    g_tier0.c_rm_ctor          = lt_tier0_clone_fn(img, g_tier0.fn_rm_ctor, 1, NULL, 0);
    g_tier0.c_rm_dtor          = lt_tier0_clone_fn(img, g_tier0.fn_rm_dtor, 0, NULL, 0);
    g_tier0.c_resolve_cld      = lt_tier0_clone_fn(img, g_tier0.fn_resolve_cld, 0, NULL, 0);
    g_tier0.c_cfp_parse_stream = lt_tier0_clone_fn(img, g_tier0.fn_cfp_parse_stream, 0, NULL, 0);
    g_tier0.c_cfp_post_process = lt_tier0_clone_fn(img, g_tier0.fn_cfp_post_process, 0, NULL, 0);
    g_tier0.c_cfp_alloc_ik     = lt_tier0_clone_fn(img, g_tier0.fn_cfp_alloc_ik, 0, NULL, 0);
    g_tier0.c_cfp_dtor         = lt_tier0_clone_fn(img, g_tier0.fn_cfp_dtor, 0, NULL, 0);
    g_tier0.c_set_nest_host    = g_tier0.fn_set_nest_host ? lt_tier0_clone_fn(img, g_tier0.fn_set_nest_host, 0, NULL, 0) : NULL;

    {
        lt_clone_redir_t f_red[1];
        f_red[0].from = g_tier0.fn_set_nest_host;
        f_red[0].to   = (uintptr_t)g_tier0.c_set_nest_host;
        g_tier0.c_cfp_fill_ik = lt_tier0_clone_fn(img, g_tier0.fn_cfp_fill_ik, 0,
                g_tier0.c_set_nest_host ? f_red : NULL, g_tier0.c_set_nest_host ? 1u : 0u);
    }
    {
        lt_clone_redir_t cik_red[2];
        cik_red[0].from = g_tier0.fn_cfp_alloc_ik; cik_red[0].to = (uintptr_t)g_tier0.c_cfp_alloc_ik;
        cik_red[1].from = g_tier0.fn_cfp_fill_ik;  cik_red[1].to = (uintptr_t)g_tier0.c_cfp_fill_ik;
        g_tier0.c_cfp_create_ik = lt_tier0_clone_fn(img, g_tier0.fn_cfp_create_ik, 0, cik_red, 2u);
    }
    {
        lt_clone_redir_t ctor_red[2];
        ctor_red[0].from = g_tier0.fn_cfp_parse_stream; ctor_red[0].to = (uintptr_t)g_tier0.c_cfp_parse_stream;
        ctor_red[1].from = g_tier0.fn_cfp_post_process; ctor_red[1].to = (uintptr_t)g_tier0.c_cfp_post_process;
        g_tier0.c_cfp_ctor = lt_tier0_clone_fn(img, g_tier0.fn_cfp_ctor, 0, ctor_red, 2u);
    }
    {
        lt_clone_redir_t lc_v[1], lc_nv[2];
        size_t nv_n = 1;
        lc_v[0].from = g_tier0.fn_post_class_prepare; lc_v[0].to = (uintptr_t)g_tier0.stub_ret_void;
        g_tier0.c_link_class_verified = lt_tier0_clone_fn(img, g_tier0.fn_link_class_impl, 0,
                g_tier0.fn_post_class_prepare ? lc_v : NULL, g_tier0.fn_post_class_prepare ? 1u : 0u);

        lc_nv[0].from = g_tier0.fn_verifier_verify; lc_nv[0].to = (uintptr_t)g_tier0.stub_ret_true;
        if (g_tier0.fn_post_class_prepare) {
            lc_nv[1].from = g_tier0.fn_post_class_prepare; lc_nv[1].to = (uintptr_t)g_tier0.stub_ret_void;
            nv_n = 2;
        }
        g_tier0.c_link_class_noverify = lt_tier0_clone_fn(img, g_tier0.fn_link_class_impl, 0, lc_nv, nv_n);
    }
    {
        lt_clone_redir_t rh_red[4];
        size_t nr = 3;
        rh_red[0].from = g_tier0.fn_create_from_stream; rh_red[0].to = (uintptr_t)g_tier0.tramp_create_from_stream;
        rh_red[1].from = g_tier0.fn_link_class;         rh_red[1].to = (uintptr_t)g_tier0.tramp_link_class;
        rh_red[2].from = g_tier0.fn_resolve_cld;        rh_red[2].to = (uintptr_t)g_tier0.c_resolve_cld;
        if (g_tier0.fn_post_class_load) {
            rh_red[3].from = g_tier0.fn_post_class_load; rh_red[3].to = (uintptr_t)g_tier0.stub_ret_void;
            nr = 4;
        }
        g_tier0.c_resolve_hidden = lt_tier0_clone_fn(img, g_tier0.fn_resolve_hidden, 0, rh_red, nr);
    }
    {
        lt_clone_redir_t j_red[1];
        j_red[0].from = g_tier0.fn_lookup_define_class;
        j_red[0].to   = (uintptr_t)g_tier0.tramp_vm_worker;
        g_tier0.c_jvm_lookup_define_class = lt_tier0_clone_fn(img, g_tier0.fn_jvm_lookup_define_class, 0, j_red, 1u);
    }

    if (!g_tier0.c_cfs_ctor || !g_tier0.c_rm_ctor || !g_tier0.c_rm_dtor || !g_tier0.c_resolve_cld ||
            !g_tier0.c_cfp_ctor || !g_tier0.c_cfp_parse_stream || !g_tier0.c_cfp_post_process ||
            !g_tier0.c_cfp_create_ik || !g_tier0.c_cfp_alloc_ik || !g_tier0.c_cfp_fill_ik || !g_tier0.c_cfp_dtor ||
            !g_tier0.c_link_class_verified || !g_tier0.c_link_class_noverify ||
            !g_tier0.c_resolve_hidden || !g_tier0.c_jvm_lookup_define_class) {
        if (g_tier0.local_slab) {
            VirtualFree(g_tier0.local_slab, 0, MEM_RELEASE);
            g_tier0.local_slab = NULL;
            g_tier0.local_slab_cap = 0;
            g_tier0.local_slab_used = 0;
        }
        g_tier0.last_fail = 33; return 0;
    }


    if (g_tier0.local_slab && g_tier0.local_slab_cap) {
        DWORD oldp = 0;
        lt_vm_protect(g_tier0.local_slab, g_tier0.local_slab_cap, PAGE_EXECUTE_READ, &oldp);
        lt_register_protected_range((uintptr_t)g_tier0.local_slab, g_tier0.local_slab_cap, PAGE_EXECUTE_READ);
    }

    g_tier0.diag_mask = 0x1u |
            (g_tier0.fn_make_not_entrant ? 0x2u : 0u) |
            (g_tier0.c_new_symbol ? 0x4u : 0u) |
            ((g_tier0.p_cc_heaps_slot && g_tier0.nmethod_vtable) ? 0x8u : 0u);
    InterlockedExchange(&g_tier0.ready, 1);
    return 1;
}

static void lt_tier0_init_with_img(const lt_disk_jvm_t *img) {
    if (InterlockedCompareExchange(&g_tier0.ready, 0, 0)) return;
    while (InterlockedCompareExchange(&g_tier0.init_spin, 1, 0) != 0) Sleep(0);
    if (!InterlockedCompareExchange(&g_tier0.ready, 0, 0)) {
        lt_tier0_discover_and_clone(img);
    }
    InterlockedExchange(&g_tier0.init_spin, 0);
}

static int lt_tier0_ensure_ready(void) {
    if (InterlockedCompareExchange(&g_tier0.ready, 0, 0)) return 1;
    while (InterlockedCompareExchange(&g_tier0.init_spin, 1, 0) != 0) Sleep(0);
    if (!InterlockedCompareExchange(&g_tier0.ready, 0, 0)) {
        if (!g_shield.disk_jvm.mapped) {
            lt_load_disk_jvm_image(&g_shield.disk_jvm);
        }
        if (g_shield.disk_jvm.mapped) {
            lt_tier0_discover_and_clone(&g_shield.disk_jvm);
        } else {
            g_tier0.last_fail = 99;
        }
    }
    InterlockedExchange(&g_tier0.init_spin, 0);
    return InterlockedCompareExchange(&g_tier0.ready, 0, 0) != 0;
}


static lt_jobject_t __stdcall lt_tier0_jni_entry(lt_jnienv_t env, lt_jclass_t caller_cls,
                                                  lt_jclass_t host_or_target, lt_jlong_t name_ptr, lt_jlong_t buf_ptr,
                                                  lt_jint_t len_or_op, lt_jobject_t pd, lt_jint_t flags,
                                                  lt_jobject_t class_data, lt_jobject_t host_loader) {
    typedef lt_jclass_t (*fn_cloned_jldc_t)(lt_jnienv_t, lt_jclass_t, const char *, const uint8_t *, lt_jsize_t,
                                            lt_jobject_t, uint8_t, uint32_t, lt_jobject_t);
    lt_tier0_tls_ctx_t ctx;
    lt_tier0_tls_ctx_t *prev;
    lt_jobject_t res;
    (void)caller_cls;

    if (!lt_tier0_ensure_ready()) return NULL;

    memset(&ctx, 0, sizeof(ctx));
    ctx.full_flags = (uint32_t)flags;
    ctx.host_loader = host_loader;
    prev = (lt_tier0_tls_ctx_t *)TlsGetValue(g_tier0_tls_ctx);
    TlsSetValue(g_tier0_tls_ctx, &ctx);

    res = (lt_jobject_t)((fn_cloned_jldc_t)g_tier0.c_jvm_lookup_define_class)(
            env,
            host_or_target,
            (const char *)(uintptr_t)name_ptr,
            (const uint8_t *)(uintptr_t)buf_ptr,
            (lt_jsize_t)len_or_op,
            pd,
            0u,
            (uint32_t)(flags & 0x0Fu),
            class_data);

    TlsSetValue(g_tier0_tls_ctx, prev);
    return res;
}

#endif
