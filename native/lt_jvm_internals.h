#ifndef LT_JVM_INTERNALS_H
#define LT_JVM_INTERNALS_H












#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    volatile LONG unsafe_hooked;
    volatile LONG mhn_hooked;
    volatile LONG dcmd_hooked;
    volatile LONG vmop_hooked;
    volatile LONG jvmti_vt_hooked;
    volatile LONG jfr_vt_hooked;
    volatile LONG redef_sub_hooked;
    volatile LONG named7_mask;
} lt_ji_stats_t;

static lt_ji_stats_t g_ji_stats = {0};

static int lt_find_section(const lt_disk_jvm_t *img, const char *name, uint32_t *out_rva, uint32_t *out_sz) {
    if (!img || !img->mapped || !name) return 0;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)img->mapped;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    size_t nlen = strlen(name);
    if (nlen > 8u) nlen = 8u;
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (memcmp(sec[i].Name, name, nlen) == 0 && (nlen == 8u || sec[i].Name[nlen] == 0)) {
            uint32_t vsz = sec[i].Misc.VirtualSize > sec[i].SizeOfRawData
                    ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
            if (out_rva) *out_rva = sec[i].VirtualAddress;
            if (out_sz)  *out_sz  = vsz;
            return (vsz > 0) ? 1 : 0;
        }
    }
    return 0;
}

static int lt_ji_is_text_va(const lt_disk_jvm_t *img, uintptr_t va) {
    if (!img || !img->mapped || va < img->base || va >= img->end) return 0;
    uint32_t rva = (uint32_t)(va - img->base);
    uint32_t trva = 0, tsz = 0;
    if (!lt_find_section(img, ".text", &trva, &tsz)) return 0;
    return (rva >= trva && rva < trva + tsz) ? 1 : 0;
}

static int lt_ji_read_cstr_clean(const lt_disk_jvm_t *img, uintptr_t va, char *out, size_t cap) {
    if (!img || !out || cap < 2 || va < img->base || va >= img->end) return 0;
    const char *p = (const char *)lt_clean_ptr(img, va, 1u);
    if (!p) return 0;
    size_t i = 0;
    for (; i + 1 < cap; ++i) {
        const char *q = (const char *)lt_clean_ptr(img, va + i, 1u);
        if (!q) return 0;
        char c = *q;
        if (c == '\0') break;
        if ((unsigned char)c < 0x20u || (unsigned char)c > 0x7Eu) return 0;
        out[i] = c;
    }
    out[i] = '\0';
    return (i > 0) ? 1 : 0;
}

static int lt_ji_should_hook_unsafe_name(const char *nm) {
    if (!nm || !nm[0]) return 0;

    if (strncmp(nm, "get", 3) == 0 && strncmp(nm, "getAnd", 6) != 0) return 0;
    if (strcmp(nm, "park") == 0 || strcmp(nm, "unpark") == 0) return 0;
    if (strcmp(nm, "loadFence") == 0 || strcmp(nm, "storeFence") == 0 || strcmp(nm, "fullFence") == 0) return 0;
    if (strcmp(nm, "arrayBaseOffset0") == 0 || strcmp(nm, "arrayIndexScale0") == 0) return 0;
    if (strcmp(nm, "addressSize0") == 0 || strcmp(nm, "pageSize") == 0) return 0;
    if (strcmp(nm, "shouldBeInitialized0") == 0 || strcmp(nm, "ensureClassInitialized0") == 0) return 0;
    if (strcmp(nm, "isBigEndian0") == 0 || strcmp(nm, "unalignedAccess0") == 0) return 0;
    if (strcmp(nm, "getLoadAverage0") == 0) return 0;

    return 1;
}


static LONG lt_ji_hook_jni_reg_table(const lt_disk_jvm_t *img, const char *anchor_name, int is_unsafe_filter) {
    if (!img || !img->mapped || !anchor_name) return 0;
    uint32_t rrva = 0, rsz = 0;
    if (!lt_find_section(img, ".rdata", &rrva, &rsz)) return 0;
    uintptr_t str_va = lt_tier0_find_rdata_str(img, rrva, rsz, anchor_name);
    if (!str_va) return 0;

    const char *scan_secs[2] = { ".data", ".rdata" };
    LONG added = 0;

    for (int si = 0; si < 2 && added == 0; ++si) {
        uint32_t srva = 0, ssz = 0;
        if (!lt_find_section(img, scan_secs[si], &srva, &ssz) || ssz < 24u) continue;
        uintptr_t s_base = img->base + (uintptr_t)srva;
        const uint8_t *buf = lt_clean_ptr(img, s_base, ssz);
        if (!buf) continue;

        for (uint32_t off = 0; off + 24u <= ssz; off += 8u) {
            uintptr_t v0 = 0, v1 = 0, v2 = 0;
            memcpy(&v0, buf + off, 8u);
            if (v0 != str_va) continue;
            memcpy(&v1, buf + off + 8u, 8u);
            memcpy(&v2, buf + off + 16u, 8u);
            char sig[64];
            if (!lt_ji_read_cstr_clean(img, v1, sig, sizeof(sig)) || sig[0] != '(') continue;
            if (!lt_ji_is_text_va(img, v2)) continue;


            uint32_t start = off;
            while (start >= 24u) {
                uintptr_t pn = 0, ps = 0, pf = 0;
                char tmpn[64], tmps[64];
                memcpy(&pn, buf + start - 24u, 8u);
                memcpy(&ps, buf + start - 16u, 8u);
                memcpy(&pf, buf + start - 8u, 8u);
                if (lt_ji_read_cstr_clean(img, pn, tmpn, sizeof(tmpn))
                        && lt_ji_read_cstr_clean(img, ps, tmps, sizeof(tmps)) && tmps[0] == '('
                        && lt_ji_is_text_va(img, pf)) {
                    start -= 24u;
                } else {
                    break;
                }
            }

            uint32_t cur = start;
            while (cur + 24u <= ssz) {
                uintptr_t cn = 0, cs = 0, cf = 0;
                char nm[64], sg[64];
                memcpy(&cn, buf + cur, 8u);
                memcpy(&cs, buf + cur + 8u, 8u);
                memcpy(&cf, buf + cur + 16u, 8u);
                if (!lt_ji_read_cstr_clean(img, cn, nm, sizeof(nm))
                        || !lt_ji_read_cstr_clean(img, cs, sg, sizeof(sg)) || sg[0] != '('
                        || !lt_ji_is_text_va(img, cf)) {
                    break;
                }
                if (!is_unsafe_filter || lt_ji_should_hook_unsafe_name(nm)) {
                    if (lt_mg_queue_one((void *)cf, LT_MG_POL_JVM_BRIDGE, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                        added++;
                    }
                }
                cur += 24u;
            }
            break;
        }
    }
    return added;
}

static int lt_ji_str_ends_with(const char *s, const char *suf) {
    size_t sl = strlen(s), fl = strlen(suf);
    return (sl >= fl && strcmp(s + sl - fl, suf) == 0) ? 1 : 0;
}

static int lt_ji_is_dangerous_vmop_vtable(const char *nm) {
    static const char *const kDangerVmOps[] = {
        "??_7VM_Exit@@6B@",
        "??_7VM_ChangeBreakpoints@@6B@",
        "??_7VM_ChangeSingleStep@@6B@",
        "??_7VM_DumpHashtable@@6B@",
        "??_7VM_DumpTouchedMethods@@6B@",
        "??_7VM_HeapDumper@@6B@",
        "??_7VM_ThreadDump@@6B@",
        "??_7VM_FindDeadlocks@@6B@",
        "??_7VM_GetCurrentLocation@@6B@",
        "??_7VM_GetAllStackTraces@@6B@",
        "??_7VM_GetThreadListStackTraces@@6B@",
        "??_7VM_GetMultipleStackTraces@@6B@",
        "??_7VM_GetFrameCount@@6B@",
        "??_7VM_GetFrameLocation@@6B@",
        "??_7VM_GetOrSetLocal@@6B@",
        "??_7VM_SetFramePop@@6B@",
        "??_7VM_UpdateForPopTopFrame@@6B@",
        "??_7VM_EnterInterpOnlyMode@@6B@",
        "??_7VM_RedefineClasses@@6B@",
        "??_7VM_PopulateDumpSharedSpace@@6B@",
        "??_7VM_PrintThreads@@6B@",
        "??_7VM_PrintJNI@@6B@",
        "??_7VM_PrintMetadata@@6B@",
        "??_7VM_HeapInspect@@6B@",
        "??_7VM_JvmtiPostObjectFree@@6B@",
        "??_7VM_EnhanceRedefineClasses@@6B@",
        NULL
    };
    for (size_t i = 0; kDangerVmOps[i]; ++i) {
        if (strcmp(nm, kDangerVmOps[i]) == 0) return 1;
    }
    return 0;
}


static LONG lt_ji_hook_exported_vtables(HMODULE hJvm, const lt_disk_jvm_t *img) {
    if (!hJvm || !img || !img->mapped) return 0;
    const uint8_t *base = (const uint8_t *)hJvm;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (!lt_tguard_readable(dos, sizeof(*dos)) || dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (!lt_tguard_readable(nt, sizeof(*nt)) || nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    DWORD expRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    if (!expRva) return 0;
    const IMAGE_EXPORT_DIRECTORY *ed = (const IMAGE_EXPORT_DIRECTORY *)(base + expRva);
    if (!lt_tguard_readable(ed, sizeof(*ed)) || !ed->NumberOfNames) return 0;

    const DWORD *names = (const DWORD *)(base + ed->AddressOfNames);
    const WORD  *ords  = (const WORD  *)(base + ed->AddressOfNameOrdinals);
    const DWORD *funcs = (const DWORD *)(base + ed->AddressOfFunctions);


    void *base_dcmd_exec = NULL;
    {
        void *vtBase = lt_pe_get_export(hJvm, "??_7DCmd@@6B@");
        if (vtBase && lt_tguard_readable(vtBase, 3u * sizeof(void *))) {
            base_dcmd_exec = ((void *const *)vtBase)[2];
        }
    }

    LONG added = 0;
    for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
        const char *nm = (const char *)(base + names[i]);
        if (!nm || nm[0] != '?' || nm[1] != '?' || nm[2] != '_' || nm[3] != '7') continue;
        DWORD rva = funcs[ords[i]];
        if (!rva) continue;
        void *const *vt = (void *const *)(base + rva);


        if (lt_ji_str_ends_with(nm, "DCmd@@6B@") && strcmp(nm, "??_7DCmd@@6B@") != 0
                && strstr(nm, "DCmdFactoryImpl") == NULL && strstr(nm, "DCmdWithParser") == NULL) {
            if (lt_tguard_readable(vt, 3u * sizeof(void *))) {
                void *fn = vt[2];
                if (fn && fn != base_dcmd_exec && lt_ji_is_text_va(img, (uintptr_t)fn)) {
                    if (lt_mg_queue_one(fn, LT_MG_POL_OWN_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                        g_ji_stats.dcmd_hooked++;
                        added++;
                    }
                }
            }
            continue;
        }


        if (strcmp(nm, "??_7AdjustAndCleanMetadata@VM_RedefineClasses@@6B@") == 0
                || strcmp(nm, "??_7CheckClass@VM_RedefineClasses@@6B@") == 0) {
            if (lt_tguard_readable(vt, sizeof(void *))) {
                void *fn = vt[0];
                if (fn && lt_ji_is_text_va(img, (uintptr_t)fn)) {
                    if (lt_mg_queue_one(fn, LT_MG_POL_REDEF_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                        g_ji_stats.vmop_hooked++;
                        added++;
                    }
                    if (strcmp(nm, "??_7AdjustAndCleanMetadata@VM_RedefineClasses@@6B@") == 0) {
                        InterlockedOr(&g_ji_stats.named7_mask, 0x04);
                    }
                }
            }
            continue;
        }


        if (lt_ji_is_dangerous_vmop_vtable(nm)) {
            if (lt_tguard_readable(vt, sizeof(void *))) {
                void *fn = vt[0];
                if (fn && lt_ji_is_text_va(img, (uintptr_t)fn)) {
                    uint8_t pol = (strcmp(nm, "??_7VM_RedefineClasses@@6B@") == 0)
                            ? LT_MG_POL_REDEF_ONLY : LT_MG_POL_OWN_ONLY;
                    if (lt_mg_queue_one(fn, pol, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                        g_ji_stats.vmop_hooked++;
                        added++;
                    }
                }
            }
            continue;
        }


        if (strncmp(nm, "??_7Jvmti", 9) == 0 && strstr(nm, "DCmd") == NULL
                && strcmp(nm, "??_7JvmtiAgentThread@@6B@") != 0) {
            if (lt_tguard_readable(vt, 2u * sizeof(void *))) {

                for (int s = 0; s < 2; ++s) {
                    void *fn = vt[s];
                    if (fn && lt_ji_is_text_va(img, (uintptr_t)fn)) {
                        uint32_t sz = lt_tier0_pdata_size(img, (uintptr_t)fn);
                        if (sz >= 48u && lt_mg_queue_one(fn, LT_MG_POL_REDEF_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                            g_ji_stats.jvmti_vt_hooked++;
                            added++;
                        }
                    }
                }
            }
            continue;
        }


        if (strncmp(nm, "??_7Jfr", 7) == 0 && strstr(nm, "DCmd") == NULL) {
            if (lt_tguard_readable(vt, 3u * sizeof(void *))) {
                for (int s = 0; s < 3; ++s) {
                    void *fn = vt[s];
                    if (fn && lt_ji_is_text_va(img, (uintptr_t)fn)) {
                        uint32_t sz = lt_tier0_pdata_size(img, (uintptr_t)fn);
                        if (sz >= 64u && lt_mg_queue_one(fn, LT_MG_POL_OWN_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                            g_ji_stats.jfr_vt_hooked++;
                            added++;
                            break;
                        }
                    }
                }
            }
            continue;
        }
    }
    return added;
}


static uintptr_t lt_ji_find_rdata_cstr_containing(const lt_disk_jvm_t *img, uint32_t rrva, uint32_t rsz, const char *substr) {
    if (!img || !img->mapped || !substr || !substr[0] || !rsz) return 0;
    const uint8_t *rb = lt_clean_ptr(img, img->base + (uintptr_t)rrva, rsz);
    if (!rb) return 0;
    size_t slen = strlen(substr);
    for (uint32_t i = 0; i + slen <= rsz; ++i) {
        if (rb[i] == (uint8_t)substr[0] && memcmp(rb + i, substr, slen) == 0) {
            uint32_t start = i;
            while (start > 0 && rb[start - 1] >= 0x20u && rb[start - 1] <= 0x7Eu) {
                start--;
                if (i - start > 128u) break;
            }
            return img->base + (uintptr_t)rrva + (uintptr_t)start;
        }
    }
    return 0;
}


static uintptr_t lt_ji_find_any_lea_ref_fn(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz, uintptr_t target_va) {
    if (!img || !img->mapped || !target_va || !tsz) return 0;
    const uint8_t *tb = lt_clean_ptr(img, img->base + (uintptr_t)trva, tsz);
    if (!tb) return 0;
    uintptr_t tbase = img->base + (uintptr_t)trva;
    for (uint32_t pos = 0; pos + 7u <= tsz; ++pos) {
        if ((tb[pos] == 0x48u || tb[pos] == 0x4Cu) && tb[pos + 1] == 0x8Du && (tb[pos + 2] & 0xC7u) == 0x05u) {
            int32_t disp = 0;
            memcpy(&disp, tb + pos + 3, 4u);
            if (tbase + pos + 7u + (intptr_t)disp == target_va) {

                const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)img->mapped;
                const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
                DWORD pdRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress;
                DWORD pdSz  = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;
                if (pdRva && pdSz >= sizeof(RUNTIME_FUNCTION)) {
                    const RUNTIME_FUNCTION *rf = (const RUNTIME_FUNCTION *)lt_clean_ptr(img, img->base + pdRva, pdSz);
                    DWORD cnt = pdSz / sizeof(RUNTIME_FUNCTION);
                    uint32_t cur_rva = trva + pos;
                    if (rf) {
                        DWORD lo = 0, hi = cnt;
                        while (lo < hi) {
                            DWORD mid = lo + ((hi - lo) >> 1);
                            if (cur_rva < rf[mid].BeginAddress) hi = mid;
                            else if (cur_rva >= rf[mid].EndAddress) lo = mid + 1;
                            else return img->base + (uintptr_t)rf[mid].BeginAddress;
                        }
                    }
                }
            }
        }
    }
    return 0;
}


static uintptr_t lt_ji_find_fn_by_anchor_or_parent(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz,
                                                   uint32_t rrva, uint32_t rsz,
                                                   const char *anchor_str, uintptr_t parent_fn) {
    uintptr_t str_va = lt_tier0_find_rdata_str(img, rrva, rsz, anchor_str);
    if (!str_va) str_va = lt_ji_find_rdata_cstr_containing(img, rrva, rsz, anchor_str);
    if (!str_va) return 0;
    uintptr_t uniq = lt_tier0_find_unique_lea_ref_fn(img, trva, tsz, str_va);
    if (uniq) return uniq;
    if (parent_fn) {
        uint32_t psz = lt_tier0_pdata_size(img, parent_fn);
        if (psz >= 32u && psz <= 16384u) {
            lt_call_site_t calls[64];
            int nc = lt_tier0_collect_calls_ex(img, parent_fn, psz, calls, 64);
            for (int i = 0; i < nc; ++i) {
                uintptr_t c = calls[i].target;
                uint32_t csz = lt_tier0_pdata_size(img, c);
                if (csz < 32u || csz > 16384u) continue;
                const uint8_t *p = lt_clean_ptr(img, c, csz);
                if (!p) continue;
                for (uint32_t pos = 0; pos + 7u <= csz;) {
                    hde64s hs; memset(&hs, 0, sizeof(hs));
                    unsigned il = hde64_disasm(p + pos, &hs);
                    if (!il) break;
                    if ((p[pos] == 0x48u || p[pos] == 0x4Cu) && p[pos + 1] == 0x8Du && (p[pos + 2] & 0xC7u) == 0x05u) {
                        int32_t disp = 0; memcpy(&disp, p + pos + 3, 4u);
                        if (c + pos + il + (intptr_t)disp == str_va) return c;
                    }
                    pos += il;
                }
            }
        }
    }
    return lt_ji_find_any_lea_ref_fn(img, trva, tsz, str_va);
}


static LONG lt_ji_hook_exclusive_callees(const lt_disk_jvm_t *img, uint32_t trva, uint32_t tsz,
                                         uintptr_t parent_fn, uint32_t min_sz, int max_callers,
                                         uint8_t policy, uint8_t ret_kind, int max_to_hook) {
    if (!parent_fn) return 0;
    uint32_t psz = lt_tier0_pdata_size(img, parent_fn);
    if (psz < 32u || psz > 16384u) return 0;
    lt_call_site_t calls[64];
    int nc = lt_tier0_collect_calls_ex(img, parent_fn, psz, calls, 64);
    LONG added = 0;
    for (int i = 0; i < nc && added < max_to_hook; ++i) {
        uintptr_t tgt = calls[i].target;
        uint32_t csz = lt_tier0_pdata_size(img, tgt);
        if (csz < min_sz || csz > 8192u) continue;
        uintptr_t callers[8];
        int ncall = lt_tier0_find_direct_callers(img, trva, tsz, tgt, callers, NULL, NULL, 8);
        if (ncall > 0 && ncall <= max_callers) {
            if (lt_mg_queue_one((void *)tgt, policy, ret_kind, LT_MG_CAT_JVM)) {
                g_ji_stats.redef_sub_hooked++;
                added++;
            }
        }
    }
    return added;
}


static int lt_ji_matches_method_clear_code(const lt_disk_jvm_t *img, uintptr_t fn, uint32_t code_off) {
    uint32_t sz = lt_tier0_pdata_size(img, fn);
    if (sz < 24u || sz > 220u || code_off > 0x7Fu) return 0;
    const uint8_t *p = lt_clean_ptr(img, fn, sz);
    if (!p) return 0;
    int writes_code_zero = 0;
    for (uint32_t i = 0; i + 8u <= sz; ++i) {

        if (p[i] == 0x48u && p[i + 1] == 0xC7u && p[i + 2] == 0x41u && p[i + 3] == (uint8_t)code_off
                && p[i + 4] == 0 && p[i + 5] == 0 && p[i + 6] == 0 && p[i + 7] == 0) {
            writes_code_zero = 1;
            break;
        }

        if ((p[i] == 0x48u || p[i] == 0x4Cu) && p[i + 1] == 0x89u
                && (p[i + 2] & 0xC7u) == 0x41u && p[i + 3] == (uint8_t)code_off) {
            writes_code_zero = 1;
            break;
        }
    }
    return writes_code_zero;
}

static LONG lt_ji_hook_named_internals(HMODULE hJvm, const lt_disk_jvm_t *img) {
    if (!hJvm || !img || !img->mapped) return 0;
    uint32_t trva = 0, tsz = 0, rrva = 0, rsz = 0;
    if (!lt_find_section(img, ".text", &trva, &tsz) || !lt_find_section(img, ".rdata", &rrva, &rsz)) {
        return 0;
    }
    LONG added = 0;

    uintptr_t redef_prologue = (uintptr_t)g_shield.vm_redef.doit_prologue;
    uintptr_t redef_doit     = (uintptr_t)g_shield.vm_redef.doit;
    if (!redef_doit || !redef_prologue) {
        void *vtRedef = lt_pe_get_export(hJvm, "??_7VM_RedefineClasses@@6B@");
        if (vtRedef && lt_tguard_readable(vtRedef, 3u * sizeof(void *))) {
            if (!redef_doit)     redef_doit     = (uintptr_t)((void *const *)vtRedef)[0];
            if (!redef_prologue) redef_prologue = (uintptr_t)((void *const *)vtRedef)[1];
        }
    }


    uintptr_t fn_load_new = lt_ji_find_fn_by_anchor_or_parent(
            img, trva, tsz, rrva, rsz, "load_new_class_versions", redef_prologue);
    if (fn_load_new) {
        if (lt_mg_queue_one((void *)fn_load_new, LT_MG_POL_REDEF_ONLY, LT_MG_RET_JVMTI_DENIED, LT_MG_CAT_JVM)) {
            g_ji_stats.redef_sub_hooked++;
            added++;
        }
        InterlockedOr(&g_ji_stats.named7_mask, 0x01);
        added += lt_ji_hook_exclusive_callees(img, trva, tsz, fn_load_new, 120u, 2,
                LT_MG_POL_REDEF_ONLY, LT_MG_RET_JVMTI_DENIED, 6);
    } else if (redef_prologue) {
        LONG sub = lt_ji_hook_exclusive_callees(img, trva, tsz, redef_prologue, 120u, 2,
                LT_MG_POL_REDEF_ONLY, LT_MG_RET_JVMTI_DENIED, 6);
        if (sub > 0) InterlockedOr(&g_ji_stats.named7_mask, 0x01);
        added += sub;
    }


    uintptr_t fn_redef_single = lt_ji_find_fn_by_anchor_or_parent(
            img, trva, tsz, rrva, rsz, "redefine_single_class", redef_doit);
    if (fn_redef_single) {
        if (lt_mg_queue_one((void *)fn_redef_single, LT_MG_POL_REDEF_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
            g_ji_stats.redef_sub_hooked++;
            added++;
        }
        InterlockedOr(&g_ji_stats.named7_mask, 0x02);
        LONG sub = lt_ji_hook_exclusive_callees(img, trva, tsz, fn_redef_single, 64u, 4,
                LT_MG_POL_REDEF_ONLY, LT_MG_RET_ZERO, 12);
        if (sub > 0) InterlockedOr(&g_ji_stats.named7_mask, 0x08);
        added += sub;
    }


    {
        void *vtAdj = lt_pe_get_export(hJvm, "??_7AdjustAndCleanMetadata@VM_RedefineClasses@@6B@");
        if (vtAdj && lt_tguard_readable(vtAdj, sizeof(void *))) {
            uintptr_t fn_adj = (uintptr_t)((void *const *)vtAdj)[0];
            if (fn_adj && lt_ji_is_text_va(img, fn_adj)) {
                LONG sub = lt_ji_hook_exclusive_callees(img, trva, tsz, fn_adj, 120u, 3,
                        LT_MG_POL_REDEF_ONLY, LT_MG_RET_ZERO, 6);
                if (sub > 0) InterlockedOr(&g_ji_stats.named7_mask, 0x04);
                added += sub;
            }
        }
    }


    {
        void *vtDeopt = lt_pe_get_export(hJvm, "??_7VM_DeoptimizeFrame@@6B@");
        uintptr_t fn_deopt_frame = (vtDeopt && lt_tguard_readable(vtDeopt, sizeof(void *)))
                ? (uintptr_t)((void *const *)vtDeopt)[0] : 0;
        uintptr_t fn_deopt_str = lt_ji_find_fn_by_anchor_or_parent(
                img, trva, tsz, rrva, rsz, "Deoptimizing", fn_deopt_frame);
        if (fn_deopt_str) {
            if (lt_mg_queue_one((void *)fn_deopt_str, LT_MG_POL_DEOPT_GUARD, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                g_ji_stats.redef_sub_hooked++;
                added++;
            }
            InterlockedOr(&g_ji_stats.named7_mask, 0x20);
        }

        if (redef_doit) {
            LONG sub = lt_ji_hook_exclusive_callees(img, trva, tsz, redef_doit, 120u, 2,
                    LT_MG_POL_DEOPT_GUARD, LT_MG_RET_ZERO, 6);
            if (sub > 0) InterlockedOr(&g_ji_stats.named7_mask, 0x10);
            added += sub;
        }
    }


    {
        uint64_t mcode_off = 0x48u;
        (void)lt_tier0_vmstruct(img, "Method", "_code", &mcode_off, NULL);
        uintptr_t parents[3] = { fn_redef_single, redef_doit, g_tier0.fn_make_not_entrant };
        int found_clear = 0;
        for (int pi = 0; pi < 3 && !found_clear; ++pi) {
            if (!parents[pi]) continue;
            uint32_t psz = lt_tier0_pdata_size(img, parents[pi]);
            if (psz < 32u || psz > 16384u) continue;
            lt_call_site_t calls[64];
            int nc = lt_tier0_collect_calls_ex(img, parents[pi], psz, calls, 64);
            for (int i = 0; i < nc && !found_clear; ++i) {
                if (lt_ji_matches_method_clear_code(img, calls[i].target, (uint32_t)mcode_off)) {
                    if (lt_mg_queue_one((void *)calls[i].target, LT_MG_POL_METHOD_CLEAR_GUARD, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                        g_ji_stats.redef_sub_hooked++;
                        added++;
                    }
                    InterlockedOr(&g_ji_stats.named7_mask, 0x40);
                    found_clear = 1;
                }
            }
        }
    }


    {
        uintptr_t fn_attach = lt_ji_find_fn_by_anchor_or_parent(
                img, trva, tsz, rrva, rsz, "Attach Listener", 0);
        if (fn_attach) {
            if (lt_mg_queue_one((void *)fn_attach, LT_MG_POL_OWN_ONLY, LT_MG_RET_ZERO, LT_MG_CAT_JVM)) {
                g_ji_stats.redef_sub_hooked++;
                added++;
            }
            InterlockedOr(&g_ji_stats.named7_mask, 0x80);
        }
    }

    return added;
}

static LONG lt_ji_install_all_internals(HMODULE hJvm, const lt_disk_jvm_t *img) {
    if (!hJvm || !img || !img->mapped) return 0;
    LONG total = 0;
    LONG u = lt_ji_hook_jni_reg_table(img, "allocateMemory0", 1);
    LONG m = lt_ji_hook_jni_reg_table(img, "setCallSiteTargetNormal", 0);
    g_ji_stats.unsafe_hooked += u;
    g_ji_stats.mhn_hooked += m;
    total += u + m;
    total += lt_ji_hook_exported_vtables(hJvm, img);
    total += lt_ji_hook_named_internals(hJvm, img);
    return total;
}

#endif
