#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "lt_vm_sys.h"
#include "lt_native_trace.h"

static volatile LONG g_agent_loaded_via_agentpath = 0;
static volatile DWORD g_agent_old_pid_val = 0;
static volatile LONG g_boot2_gate_installed = 0;

#define LT_AGENT_RO_MAGIC 0x4C544147524F3156ULL
typedef union {
    struct {
        uint64_t  magic;
        LONG      active;
        DWORD     old_pid;
        uint32_t  key_len;
        char      key_param[128];
        uintptr_t self_base;
        uintptr_t fn_ctl;
    } s;
    uint8_t pad[4096];
} lt_agent_ro_page_t;

static lt_agent_ro_page_t g_agent_ro __attribute__((aligned(4096)));

static int lt_verify_own_jar_abs_path(const wchar_t *raw_wpath);

#include "lt_caocao_guard.h"
#include "jvmti_killer.h"
#include "win32_overlay_exec.h"
#include "lt_dbg_guard_blob.h"

typedef struct {
    uint64_t entity_id;
    uint64_t world_id;
    uint8_t *cipher;
    size_t cipher_len;
    int client;
    uint64_t next_allowed_100ns;
    uint64_t next_allowed_tsc;
    int cooldown_armed;
    int activated;
    int anchored;
    int dismissed;
} lt_cell_t;

#define LT_JVM_ACC_IS_HIDDEN_CLASS ((LONG)0x04000000L)

typedef struct {
    volatile LONG *flag_word;
    int unlocked;
} lt_hidden_slot_t;

typedef struct {
    const uint8_t *bytes;
    int32_t        len;
    int32_t        suppress_cflh;
    uint64_t       klass_ptr;
} lt_redef_req_t;

typedef struct {
    const char    *name;
    const uint8_t *bytes;
    int32_t        len;
    int32_t        _pad;
} lt_boot_def_t;

static jvmtiEnv *transcenTI = NULL;
static lt_ref g_cflh_mirror_ref = NULL;
static void *g_cflh_mid = NULL;

static volatile LONG transcenEarlyOwnOnly = 1;
static DWORD g_tls_patching = TLS_OUT_OF_INDEXES;
static DWORD g_tls_unsealing = TLS_OUT_OF_INDEXES;
static DWORD g_tls_last_err = TLS_OUT_OF_INDEXES;
static CRITICAL_SECTION transcenCS;
static CRITICAL_SECTION transcenHiddenCS;
static volatile LONG transcenCSReady = 0;
static volatile ptrdiff_t g_klass_flags_off = -1;

static uint8_t transcenKey[32];
static int transcenReady = 0;
static BCRYPT_ALG_HANDLE transcenProvider = NULL;
static BCRYPT_KEY_HANDLE transcenCipherKey = NULL;
static uint8_t *transcenKeyObject = NULL;

static lt_cell_t *transcenCells = NULL;
static size_t transcenCellCount = 0;
static size_t transcenCellCap = 0;
static HMODULE g_self_module = NULL;

#define LT_VAULT_RO_MAGIC 0x4C545641554C5431ULL
#define LT_VAULT_RO_MAX_CELLS 64

typedef struct {
    uint64_t entity_id;
    uint64_t world_id;
    uint64_t next_allowed_100ns;
    uint64_t next_allowed_tsc;
    int      cooldown_armed;
    int      activated;
    int      anchored;
    int      dismissed;
    int      client;
    int      _pad;
} lt_vault_ro_cell_t;

typedef struct {
    uint64_t           magic;
    int                key_ready;
    uint8_t            key_protected[32];
    size_t             cell_count;
    lt_vault_ro_cell_t cells[LT_VAULT_RO_MAX_CELLS];
} lt_vault_ro_t;

_Static_assert(sizeof(lt_vault_ro_t) <= 4096, "lt_vault_ro_t must fit in 4KB");

static lt_vault_ro_t *volatile g_transcen_vault_ro = NULL;
static volatile LONG64 g_transcen_vault_busy_ts = 0;

static lt_vault_ro_t *lt_get_vault_ro(void) {
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.vault_ro_ptr != NULL) {
        return (lt_vault_ro_t *)g_tg_ro_anchor.s.vault_ro_ptr;
    }
    return g_transcen_vault_ro;
}

static lt_vault_ro_t *lt_vault_ro_begin_write_locked(int *out_first) {
    lt_vault_ro_t *v = lt_get_vault_ro();
    DWORD oldp = 0;
    *out_first = 0;
    InterlockedExchange64(&g_transcen_vault_busy_ts, (LONG64)(GetTickCount64() | 1ULL));
    if (!v) {
        v = (lt_vault_ro_t *)lt_vm_alloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!v) {
            InterlockedExchange64(&g_transcen_vault_busy_ts, 0);
            return NULL;
        }
        lt_du_inline_zero(v, 4096);
        *out_first = 1;
        return v;
    }
    if (!lt_vm_protect(v, 4096, PAGE_READWRITE, &oldp)) {
        InterlockedExchange64(&g_transcen_vault_busy_ts, 0);
        return NULL;
    }
    return v;
}

static void lt_vault_ro_end_write_locked(lt_vault_ro_t *v, int first) {
    DWORD tmp = 0;
    if (!v) return;
    v->magic = LT_VAULT_RO_MAGIC;
    MemoryBarrier();
    lt_vm_protect(v, 4096, PAGE_READONLY, &tmp);
    g_transcen_vault_ro = v;
    InterlockedExchange64(&g_transcen_vault_busy_ts, 0);
    if (first) {
        lt_tguard_seal_vault_ro((void *)v);
        lt_veh_register_ro_range((uintptr_t)v, 4096u, &g_transcen_vault_busy_ts);
    }
}

static void lt_vault_ro_sync_key_locked(void) {
    int first = 0;
    lt_vault_ro_t *v = lt_vault_ro_begin_write_locked(&first);
    if (!v) return;
    lt_du_inline_copy(v->key_protected, transcenKey, 32);
    v->key_ready = transcenReady;
    lt_vault_ro_end_write_locked(v, first);
}

static void lt_vault_ro_copy_cell_inline(lt_vault_ro_cell_t *dst, const lt_cell_t *src) {
    dst->entity_id          = src->entity_id;
    dst->world_id           = src->world_id;
    dst->next_allowed_100ns = src->next_allowed_100ns;
    dst->next_allowed_tsc   = src->next_allowed_tsc;
    dst->cooldown_armed     = src->cooldown_armed;
    dst->activated          = src->activated;
    dst->anchored           = src->anchored;
    dst->dismissed          = src->dismissed;
    dst->client             = src->client;
}

static void lt_vault_ro_sync_cells_locked(void) {
    int first = 0;
    size_t i, out_n = 0;
    lt_vault_ro_t *v = lt_vault_ro_begin_write_locked(&first);
    if (!v) return;
    if (transcenCellCount <= LT_VAULT_RO_MAX_CELLS) {
        for (i = 0; i < transcenCellCount; ++i) {
            lt_vault_ro_copy_cell_inline(&v->cells[out_n++], &transcenCells[i]);
        }
    } else {

        for (i = 0; i < transcenCellCount && out_n < LT_VAULT_RO_MAX_CELLS; ++i) {
            const lt_cell_t *c = &transcenCells[i];
            if (!c->client && c->anchored && !c->dismissed) {
                lt_vault_ro_copy_cell_inline(&v->cells[out_n++], c);
            }
        }
        for (i = 0; i < transcenCellCount && out_n < LT_VAULT_RO_MAX_CELLS; ++i) {
            const lt_cell_t *c = &transcenCells[i];
            if (!c->client && !(c->anchored && !c->dismissed)) {
                lt_vault_ro_copy_cell_inline(&v->cells[out_n++], c);
            }
        }
        for (i = 0; i < transcenCellCount && out_n < LT_VAULT_RO_MAX_CELLS; ++i) {
            const lt_cell_t *c = &transcenCells[i];
            if (c->client) {
                lt_vault_ro_copy_cell_inline(&v->cells[out_n++], c);
            }
        }
    }
    v->cell_count = out_n;
    lt_vault_ro_end_write_locked(v, first);
}

static const lt_vault_ro_cell_t *lt_vault_ro_find_locked(uint64_t entity_id) {
    const lt_vault_ro_t *v = lt_get_vault_ro();
    size_t i, n;
    if (!v || !lt_mem_readable(v, sizeof(lt_vault_ro_t)) || v->magic != LT_VAULT_RO_MAGIC) {
        return NULL;
    }
    n = v->cell_count;
    if (n > LT_VAULT_RO_MAX_CELLS) n = LT_VAULT_RO_MAX_CELLS;
    for (i = 0; i < n; ++i) {
        if (v->cells[i].entity_id == entity_id) {
            return &v->cells[i];
        }
    }
    return NULL;
}

static void lt_vault_ro_heal_cell_locked(lt_cell_t *cell) {
    const lt_vault_ro_cell_t *ro;
    if (!cell || cell->entity_id == 0) return;
    ro = lt_vault_ro_find_locked(cell->entity_id);
    if (!ro) return;
    if (cell->anchored != ro->anchored) cell->anchored = ro->anchored;
    if (cell->dismissed != ro->dismissed) cell->dismissed = ro->dismissed;
    if (cell->activated != ro->activated) cell->activated = ro->activated;
    if (cell->world_id != ro->world_id) cell->world_id = ro->world_id;
    if (cell->client != ro->client) cell->client = ro->client;
    if (ro->cooldown_armed) {
        if (!cell->cooldown_armed) cell->cooldown_armed = 1;
        if (cell->next_allowed_100ns < ro->next_allowed_100ns) cell->next_allowed_100ns = ro->next_allowed_100ns;
        if (ro->next_allowed_tsc != 0 && (cell->next_allowed_tsc == 0 || (int64_t)(cell->next_allowed_tsc - ro->next_allowed_tsc) < 0)) {
            cell->next_allowed_tsc = ro->next_allowed_tsc;
        }
    }
}

static void lt_ensure_cs(void) {
    if (InterlockedCompareExchange(&transcenCSReady, 1, 0) == 0) {
        InitializeCriticalSection(&transcenCS);
        InitializeCriticalSection(&transcenHiddenCS);
        if (g_tls_patching == TLS_OUT_OF_INDEXES) g_tls_patching = TlsAlloc();
        if (g_tls_unsealing == TLS_OUT_OF_INDEXES) g_tls_unsealing = TlsAlloc();
        if (g_tls_last_err == TLS_OUT_OF_INDEXES) g_tls_last_err = TlsAlloc();
        InterlockedExchange(&transcenCSReady, 2);
    } else {
        while (InterlockedCompareExchange(&transcenCSReady, 2, 2) != 2) Sleep(1);
    }
}

static void lt_set_last_err(jvmtiError err) {
    if (g_tls_last_err != TLS_OUT_OF_INDEXES) {
        TlsSetValue(g_tls_last_err, (LPVOID)(intptr_t)err);
    }
}

static jvmtiError lt_get_last_err(void) {
    if (g_tls_last_err == TLS_OUT_OF_INDEXES) return JVMTI_ERROR_NONE;
    return (jvmtiError)(intptr_t)TlsGetValue(g_tls_last_err);
}

static int lt_klass_has_hidden_bit(uintptr_t klass_ptr) {
    ptrdiff_t off = g_klass_flags_off;
    volatile LONG *p;
    if (klass_ptr < 0x10000ULL || off <= 0) return 0;
    p = (volatile LONG *)(klass_ptr + (uintptr_t)off);
    if (!lt_mem_readable((const void *)p, sizeof(LONG))) return 0;
    return (InterlockedCompareExchange(p, 0, 0) & LT_JVM_ACC_IS_HIDDEN_CLASS) != 0;
}

static void lt_hidden_unlock(uintptr_t klass_ptr, lt_hidden_slot_t *slot) {
    ptrdiff_t off = g_klass_flags_off;
    volatile LONG *p;
    LONG cur, next;
    if (!slot) return;
    slot->flag_word = NULL;
    slot->unlocked = 0;
    if (klass_ptr < 0x10000ULL || off <= 0) return;
    p = (volatile LONG *)(klass_ptr + (uintptr_t)off);
    if (!lt_mem_writable((const void *)p, sizeof(LONG))) return;
    for (;;) {
        cur = InterlockedCompareExchange(p, 0, 0);
        if ((cur & LT_JVM_ACC_IS_HIDDEN_CLASS) == 0) return;
        next = cur & ~LT_JVM_ACC_IS_HIDDEN_CLASS;
        if (InterlockedCompareExchange(p, next, cur) == cur) {
            slot->flag_word = p;
            slot->unlocked = 1;
            return;
        }
    }
}

static void lt_hidden_relock(lt_hidden_slot_t *slot) {
    if (slot && slot->unlocked && slot->flag_word) {
        InterlockedOr(slot->flag_word, LT_JVM_ACC_IS_HIDDEN_CLASS);
        slot->unlocked = 0;
        slot->flag_word = NULL;
    }
}

static void *transcenResolveCleanJvmExport(const char *exportName, size_t verifyBytes) {
    HMODULE hJvm;
    void *liveFn;
    if (!exportName || !*exportName) return NULL;
    hJvm = GetModuleHandleW(L"jvm.dll");
    if (!hJvm) return NULL;
    liveFn = lt_pe_get_export(hJvm, exportName);
    if (liveFn && verifyBytes > 0 && g_shield.disk_jvm.mapped && !MH_IsOwnHookTarget(liveFn, verifyBytes)) {
        const uint8_t *clean = lt_clean_ptr(&g_shield.disk_jvm, (uintptr_t)liveFn, verifyBytes);
        if (clean && lt_mem_readable(liveFn, verifyBytes) && memcmp(liveFn, clean, verifyBytes) != 0) {
            lt_du_atomic_write_code(liveFn, clean, verifyBytes);
        }
    }
    return liveFn;
}

static const struct jvmtiInterface_1_ *transcenApi(void) {
    if (g_shield.private_vtable_ready) return &g_shield.private_vtable;
    if (g_shield.true_vtable_ready) return &g_shield.true_vtable;
    return transcenTI ? *transcenTI : NULL;
}

static int transcenEnsureCapabilities(void) {
    jvmtiCapabilities want_caps;
    if (!transcenTI) return 0;
    if (g_shield.saved_caps_valid &&
            lt_verify_caps_active(transcenTI, transcenApi(), &g_shield.saved_caps)) {
        return 1;
    }
    memset(&want_caps, 0, sizeof(want_caps));
    want_caps.can_retransform_classes = 1;
    want_caps.can_retransform_any_class = 1;
    want_caps.can_generate_all_class_hook_events = 1;
    want_caps.can_redefine_classes = 1;
    want_caps.can_redefine_any_class = 1;
    want_caps.can_tag_objects = 1;
    want_caps.can_get_bytecodes = 1;
    want_caps.can_generate_native_method_bind_events = 1;
    return lt_enforce_capabilities(transcenTI, &want_caps);
}

static int transcenRandom(uint8_t *out, ULONG size) {
    return BCryptGenRandom(NULL, out, size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
}

static int transcenCrypt(const uint8_t *in_buf, size_t in_len, int encrypt,
                         uint8_t **out_buf, size_t *out_len, int *err_code) {
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO auth;
    uint8_t nonce[12], tag[16];
    const uint8_t *source;
    ULONG size, used = 0;
    uint8_t *res;
    NTSTATUS status;

    if (!transcenReady) { *err_code = -2; return 0; }
    if (!in_buf && in_len > 0) { *err_code = -4; return 0; }
    if (encrypt) {
        if (in_len > (size_t)UINT32_MAX - 28u) { *err_code = -4; return 0; }
    } else {
        if (in_len < 28u || (in_len - 28u) > (size_t)UINT32_MAX) { *err_code = -4; return 0; }
    }
    if (!transcenCipherKey) {
        ULONG objectSize = 0, copied = 0;
        uint8_t plainKey[32];
        BCRYPT_ALG_HANDLE prov = NULL;
        uint8_t *keyObj = NULL;
        BCRYPT_KEY_HANDLE ckey = NULL;
        if (BCryptOpenAlgorithmProvider(&prov, BCRYPT_AES_ALGORITHM, NULL, 0) < 0) { *err_code = -1; return 0; }
        if (BCryptSetProperty(prov, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_GCM,
                              sizeof(BCRYPT_CHAIN_MODE_GCM), 0) < 0
                || BCryptGetProperty(prov, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectSize,
                              sizeof(objectSize), &copied, 0) < 0
                || objectSize == 0) {
            BCryptCloseAlgorithmProvider(prov, 0);
            *err_code = -1;
            return 0;
        }
        keyObj = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, objectSize);
        if (!keyObj) {
            BCryptCloseAlgorithmProvider(prov, 0);
            *err_code = -1;
            return 0;
        }
        {
            const lt_vault_ro_t *vro = lt_get_vault_ro();
            if (vro && lt_mem_readable(vro, sizeof(uint64_t) + sizeof(int) + 32)
                    && vro->magic == LT_VAULT_RO_MAGIC && vro->key_ready) {
                memcpy(plainKey, vro->key_protected, 32);
            } else {
                memcpy(plainKey, transcenKey, 32);
            }
        }
        if (!CryptUnprotectMemory(plainKey, 32, CRYPTPROTECTMEMORY_SAME_PROCESS)) {
            SecureZeroMemory(plainKey, sizeof(plainKey));
            HeapFree(GetProcessHeap(), 0, keyObj);
            BCryptCloseAlgorithmProvider(prov, 0);
            *err_code = -3;
            return 0;
        }
        status = BCryptGenerateSymmetricKey(prov, &ckey, keyObj, objectSize, plainKey, 32, 0);
        SecureZeroMemory(plainKey, sizeof(plainKey));
        if (status < 0 || !ckey) {
            HeapFree(GetProcessHeap(), 0, keyObj);
            BCryptCloseAlgorithmProvider(prov, 0);
            *err_code = -1;
            return 0;
        }
        transcenProvider = prov;
        transcenKeyObject = keyObj;
        transcenCipherKey = ckey;
    }

    BCRYPT_INIT_AUTH_MODE_INFO(auth);
    if (encrypt) {
        if (!transcenRandom(nonce, sizeof(nonce))) { *err_code = -1; return 0; }
        memset(tag, 0, sizeof(tag));
    } else {
        memcpy(nonce, in_buf, 12);
        memcpy(tag, in_buf + 12, 16);
    }
    auth.pbNonce = nonce;
    auth.cbNonce = 12;
    auth.pbTag = tag;
    auth.cbTag = 16;

    source = encrypt ? in_buf : (in_buf + 28);
    size = encrypt ? (ULONG)in_len : (ULONG)(in_len - 28u);
    *out_len = (size_t)size + (encrypt ? 28u : 0u);
    res = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, *out_len > 0 ? *out_len : 1u);
    if (!res) { *err_code = -1; return 0; }

    status = encrypt
        ? BCryptEncrypt(transcenCipherKey, (PUCHAR)source, size, &auth, NULL, 0, res + 28, size, &used, 0)
        : BCryptDecrypt(transcenCipherKey, (PUCHAR)source, size, &auth, NULL, 0, res, size, &used, 0);
    if (status < 0) {
        HeapFree(GetProcessHeap(), 0, res);
        *err_code = -1;
        return 0;
    }
    if (encrypt) {
        memcpy(res, nonce, 12);
        memcpy(res + 12, tag, 16);
    }
    *out_buf = res;
    return 1;
}

static lt_cell_t *transcenFind(uint64_t entity_id) {
    size_t i;
    if (entity_id == 0) return NULL;
    for (i = 0; i < transcenCellCount; ++i) {
        if (transcenCells[i].entity_id == entity_id) {
            return &transcenCells[i];
        }
    }
    return NULL;
}

static int transcenReadCell(lt_cell_t *cell, int *out_hp, int *err_code) {
    uint8_t *plain = NULL;
    size_t plain_len = 0;
    int health = 0;
    if (!transcenCrypt(cell->cipher, cell->cipher_len, 0, &plain, &plain_len, err_code)) return 0;
    if (plain_len != 4) {
        SecureZeroMemory(plain, plain_len);
        HeapFree(GetProcessHeap(), 0, plain);
        *err_code = -5;
        return 0;
    }
    memcpy(&health, plain, 4);
    SecureZeroMemory(plain, plain_len);
    HeapFree(GetProcessHeap(), 0, plain);
    if (health < 0 || health > 300) { *err_code = -6; return 0; }
    *out_hp = health;
    return 1;
}

static int transcenWriteCell(lt_cell_t *cell, int health, int *err_code) {
    uint8_t val[4];
    uint8_t *enc = NULL;
    size_t enc_len = 0;
    memcpy(val, &health, 4);
    if (!transcenCrypt(val, 4, 1, &enc, &enc_len, err_code)) {
        SecureZeroMemory(val, sizeof(val));
        return 0;
    }
    SecureZeroMemory(val, sizeof(val));
    if (cell->cipher) HeapFree(GetProcessHeap(), 0, cell->cipher);
    cell->cipher = enc;
    cell->cipher_len = enc_len;
    return 1;
}

static int64_t n_boot(const wchar_t *wpath) {
    HANDLE hf;
    int err = -1;
    if (!wpath) return -1;

    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    if (transcenReady) {
        LeaveCriticalSection(&transcenCS);
        return 1;
    }

    lt_enter_own();
    hf = CreateFileW(wpath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER fsz;
        uint8_t *buf = NULL;
        DWORD rd = 0;
        DATA_BLOB inb, outb;
        if (GetFileSizeEx(hf, &fsz) && fsz.QuadPart > 0 && fsz.QuadPart < 1024 * 1024) {
            buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, (size_t)fsz.QuadPart);
            if (buf && ReadFile(hf, buf, (DWORD)fsz.QuadPart, &rd, NULL) && rd == (DWORD)fsz.QuadPart) {
                inb.cbData = rd;
                inb.pbData = buf;
                memset(&outb, 0, sizeof(outb));
                if (CryptUnprotectData(&inb, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &outb) && outb.cbData == 32) {
                    memcpy(transcenKey, outb.pbData, 32);
                    SecureZeroMemory(outb.pbData, outb.cbData);
                    LocalFree(outb.pbData);
                    err = 0;
                } else {
                    if (outb.pbData) {
                        SecureZeroMemory(outb.pbData, outb.cbData);
                        LocalFree(outb.pbData);
                    }
                    err = -7;
                }
            }
            if (buf) HeapFree(GetProcessHeap(), 0, buf);
        }
        CloseHandle(hf);
    } else if (GetLastError() == ERROR_FILE_NOT_FOUND) {
        DATA_BLOB inb, outb;
        if (transcenRandom(transcenKey, 32)) {
            inb.cbData = 32;
            inb.pbData = transcenKey;
            memset(&outb, 0, sizeof(outb));
            if (CryptProtectData(&inb, L"lt", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &outb)) {
                HANDLE wf = CreateFileW(wpath, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
                if (wf != INVALID_HANDLE_VALUE) {
                    DWORD wr = 0;
                    if (WriteFile(wf, outb.pbData, outb.cbData, &wr, NULL) && wr == outb.cbData) {
                        err = 0;
                    } else {
                        err = -9;
                    }
                    CloseHandle(wf);
                } else {
                    err = -9;
                }
                LocalFree(outb.pbData);
            } else {
                err = -8;
            }
        }
    } else {
        err = -7;
    }
    lt_leave_own();

    if (err == 0 && !CryptProtectMemory(transcenKey, 32, CRYPTPROTECTMEMORY_SAME_PROCESS)) {
        err = -10;
    }
    if (err == 0) {
        transcenReady = 1;
        lt_vault_ro_sync_key_locked();
    } else {
        SecureZeroMemory(transcenKey, sizeof(transcenKey));
    }
    LeaveCriticalSection(&transcenCS);
    return err == 0 ? 1 : err;
}

static volatile LONG g_active_anchored_count = 0;

static void lt_sync_active_anchored_locked(void) {
    LONG cnt = 0;
    size_t i;
    for (i = 0; i < transcenCellCount; ++i) {
        lt_vault_ro_heal_cell_locked(&transcenCells[i]);
        if (transcenCells[i].anchored && !transcenCells[i].dismissed
                && transcenCells[i].world_id != 0 && transcenCells[i].entity_id != 0) {
            cnt++;
        }
    }
    InterlockedExchange(&g_active_anchored_count, cnt);
}

static int64_t n_create(uint64_t entity_id, int client) {
    int err = 0;
    if (entity_id == 0) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    if (transcenFind(entity_id)) {
        LeaveCriticalSection(&transcenCS);
        return 1;
    }
    if (transcenCellCount == transcenCellCap) {
        size_t nextCap = transcenCellCap ? transcenCellCap * 2 : 16;
        lt_cell_t *nextArr = transcenCells
            ? (lt_cell_t *)HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, transcenCells, nextCap * sizeof(lt_cell_t))
            : (lt_cell_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, nextCap * sizeof(lt_cell_t));
        if (!nextArr) {
            LeaveCriticalSection(&transcenCS);
            return -1;
        }
        transcenCells = nextArr;
        transcenCellCap = nextCap;
    }
    {
        lt_cell_t *cell = &transcenCells[transcenCellCount++];
        memset(cell, 0, sizeof(*cell));
        cell->entity_id = entity_id;
        cell->client = (client != 0);
        if (!transcenWriteCell(cell, 300, &err)) {
            transcenCellCount--;
            LeaveCriticalSection(&transcenCS);
            return err;
        }
        lt_vault_ro_sync_cells_locked();
    }
    LeaveCriticalSection(&transcenCS);
    return 1;
}

static void n_purgeEntity(uint64_t entity_id) {
    size_t i;
    if (entity_id == 0) return;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    for (i = 0; i < transcenCellCount; ++i) {
        if (transcenCells[i].entity_id == entity_id) {
            if (transcenCells[i].cipher) HeapFree(GetProcessHeap(), 0, transcenCells[i].cipher);
            transcenCells[i] = transcenCells[transcenCellCount - 1];
            transcenCellCount--;
            lt_vault_ro_sync_cells_locked();
            lt_sync_active_anchored_locked();
            break;
        }
    }
    LeaveCriticalSection(&transcenCS);
}

static int64_t n_read(uint64_t entity_id) {
    lt_cell_t *cell;
    int hp = 300;
    int err = 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell && !transcenReadCell(cell, &hp, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    LeaveCriticalSection(&transcenCS);
    return hp;
}

#define LT_COOLDOWN_100NS 2500000ULL
#define LT_TSC_CAL_WAIT_100NS 400000ULL
#define LT_TSC_MIN_PER_250MS 12500000ULL
#define LT_TSC_MAX_PER_250MS 5000000000ULL

static volatile LONG g_tsc_cal_state = 0;
static int g_tsc_has_rdtscp = 0;
static uint64_t g_tsc_per_250ms = 0;

static inline uint64_t lt_kuser_interrupt_time_100ns(void) {
#if defined(_WIN64)
    volatile uint32_t *low = (volatile uint32_t *)(uintptr_t)0x7FFE0008ULL;
    volatile int32_t *high1 = (volatile int32_t *)(uintptr_t)0x7FFE000CULL;
    volatile int32_t *high2 = (volatile int32_t *)(uintptr_t)0x7FFE0010ULL;
    uint32_t lo;
    int32_t h1;
    int32_t h2;
    do {
        h1 = *high1;
        __asm__ volatile("" ::: "memory");
        lo = *low;
        __asm__ volatile("" ::: "memory");
        h2 = *high2;
    } while (h1 != h2);
    return ((uint64_t)(uint32_t)h1 << 32) | (uint64_t)lo;
#else
    return (uint64_t)GetTickCount64() * 10000ULL;
#endif
}

static inline void lt_cpuid(uint32_t leaf, uint32_t subleaf, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
#if defined(_WIN64) || defined(__x86_64__)
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(subleaf));
#else
    *a = *b = *c = *d = 0;
#endif
}

static inline uint64_t lt_read_tsc_hw(void) {
#if defined(_WIN64) || defined(__x86_64__)
    uint32_t lo = 0, hi = 0;
    if (g_tsc_has_rdtscp) {
        uint32_t aux = 0;
        __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) :: "memory");
    } else {
        __asm__ volatile("lfence\n\trdtsc" : "=a"(lo), "=d"(hi) :: "memory");
    }
    return ((uint64_t)hi << 32) | (uint64_t)lo;
#else
    return 0;
#endif
}

static void lt_clock_ensure_tsc_calibrated_locked(void) {
#if defined(_WIN64) || defined(__x86_64__)
    uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0;
    uint32_t max_ext = 0;
    int invariant_tsc = 0;
    uint64_t start, t0, t1, tsc0, tsc1, dt100ns, dtsc;
    uint64_t per_250ms;
    int guard;

    if (g_tsc_cal_state != 0) return;
    g_tsc_cal_state = -1;

    lt_cpuid(0x80000000U, 0, &eax, &ebx, &ecx, &edx);
    max_ext = eax;
    if (max_ext < 0x80000007U) return;

    lt_cpuid(0x80000007U, 0, &eax, &ebx, &ecx, &edx);
    invariant_tsc = (edx & (1U << 8)) != 0;
    if (!invariant_tsc) return;

    lt_cpuid(0x80000001U, 0, &eax, &ebx, &ecx, &edx);
    g_tsc_has_rdtscp = (edx & (1U << 27)) != 0;

    start = lt_kuser_interrupt_time_100ns();
    t0 = start;
    for (guard = 0; guard < 20000000 && t0 == start; ++guard) {
        __asm__ volatile("pause" ::: "memory");
        t0 = lt_kuser_interrupt_time_100ns();
    }
    if (t0 == start) return;
    tsc0 = lt_read_tsc_hw();

    t1 = t0;
    for (guard = 0; guard < 200000000 && (t1 - t0) < LT_TSC_CAL_WAIT_100NS; ++guard) {
        __asm__ volatile("pause" ::: "memory");
        t1 = lt_kuser_interrupt_time_100ns();
    }
    tsc1 = lt_read_tsc_hw();
    if (t1 <= t0 || tsc1 <= tsc0) return;
    dt100ns = t1 - t0;
    dtsc = tsc1 - tsc0;
    {
        uint64_t q = dtsc / dt100ns;
        uint64_t r = dtsc % dt100ns;
        uint64_t remTerm = (r <= (UINT64_MAX / LT_COOLDOWN_100NS))
                ? ((r * LT_COOLDOWN_100NS) / dt100ns)
                : (((r >> 8) * LT_COOLDOWN_100NS) / ((dt100ns >> 8) ? (dt100ns >> 8) : 1ULL));
        per_250ms = q * LT_COOLDOWN_100NS + remTerm;
    }
    if (per_250ms < LT_TSC_MIN_PER_250MS || per_250ms > LT_TSC_MAX_PER_250MS) return;
    g_tsc_per_250ms = per_250ms;
    g_tsc_cal_state = 1;
#else
    g_tsc_cal_state = -1;
#endif
}

static int64_t n_consume(uint64_t entity_id, uint32_t amount_bits) {
    lt_cell_t *cell;
    int value = 0;
    int err = 0;
    float amount = 0.0f;
    uint64_t now_100ns;
    uint64_t now_tsc = 0;
    int tsc_ready;
    memcpy(&amount, &amount_bits, sizeof(amount));

    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    lt_clock_ensure_tsc_calibrated_locked();
    tsc_ready = (g_tsc_cal_state == 1);
    now_100ns = lt_kuser_interrupt_time_100ns();
    if (tsc_ready) now_tsc = lt_read_tsc_hw();

    cell = transcenFind(entity_id);
    if (!cell) {
        LeaveCriticalSection(&transcenCS);
        return 0;
    }
    lt_vault_ro_heal_cell_locked(cell);
    if (cell->client || !(amount >= 1.0f)) {
        LeaveCriticalSection(&transcenCS);
        return 0;
    }
    if (cell->cooldown_armed) {
        if (now_100ns < cell->next_allowed_100ns) {
            LeaveCriticalSection(&transcenCS);
            return 0;
        }
        if (tsc_ready && cell->next_allowed_tsc != 0 && (int64_t)(now_tsc - cell->next_allowed_tsc) < 0) {
            LeaveCriticalSection(&transcenCS);
            return 0;
        }
    }
    if (!transcenReadCell(cell, &value, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    if (value <= 0) {
        LeaveCriticalSection(&transcenCS);
        return 0;
    }
    if (!transcenWriteCell(cell, value - 1, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    now_100ns = lt_kuser_interrupt_time_100ns();
    cell->next_allowed_100ns = now_100ns + LT_COOLDOWN_100NS;
    if (tsc_ready) {
        now_tsc = lt_read_tsc_hw();
        cell->next_allowed_tsc = now_tsc + g_tsc_per_250ms;
    } else {
        cell->next_allowed_tsc = 0;
    }
    cell->cooldown_armed = 1;
    lt_vault_ro_sync_cells_locked();
    LeaveCriticalSection(&transcenCS);
    return 1;
}

static int64_t n_mirror(uint64_t entity_id, int value) {
    lt_cell_t *cell;
    int err = 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    if (cell && cell->client) {
        int clamped = value < 0 ? 0 : (value > 300 ? 300 : value);
        if (!transcenWriteCell(cell, clamped, &err)) {
            LeaveCriticalSection(&transcenCS);
            return err;
        }
    }
    LeaveCriticalSection(&transcenCS);
    return 1;
}

static int64_t n_save(uint64_t entity_id, uint8_t *io_buf, size_t cap) {
    lt_cell_t *cell;
    int hp = 0, magic = 0x4c545631;
    int err = 0;
    int64_t most = 0, least = 0;
    uint8_t plain[24];
    uint8_t *cipher = NULL;
    size_t cipher_len = 0;
    if (!io_buf || cap < 52 || cap > 65536u || !lt_mem_writable(io_buf, cap)) return -1;
    memcpy(&most, io_buf, 8);
    memcpy(&least, io_buf + 8, 8);

    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (!cell) {
        LeaveCriticalSection(&transcenCS);
        return 0;
    }
    if (!transcenReadCell(cell, &hp, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    memcpy(plain, &most, 8);
    memcpy(plain + 8, &least, 8);
    memcpy(plain + 16, &hp, 4);
    memcpy(plain + 20, &magic, 4);
    if (!transcenCrypt(plain, 24, 1, &cipher, &cipher_len, &err)) {
        SecureZeroMemory(plain, sizeof(plain));
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    SecureZeroMemory(plain, sizeof(plain));
    if (cipher_len > cap) {
        HeapFree(GetProcessHeap(), 0, cipher);
        LeaveCriticalSection(&transcenCS);
        return -1;
    }
    memcpy(io_buf, cipher, cipher_len);
    HeapFree(GetProcessHeap(), 0, cipher);
    LeaveCriticalSection(&transcenCS);
    return (int64_t)cipher_len;
}

static int64_t n_restore(uint64_t entity_id, const uint8_t *in_buf, size_t snap_len) {
    lt_cell_t *cell;
    uint8_t *plain = NULL;
    size_t plen = 0;
    int hp = 0, magic = 0, valid, err = 0;
    int64_t most = 0, least = 0;

    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (!cell) { LeaveCriticalSection(&transcenCS); return -12; }
    lt_vault_ro_heal_cell_locked(cell);
    if (cell->client || cell->activated) { LeaveCriticalSection(&transcenCS); return -13; }
    if (!in_buf || snap_len == 0 || snap_len > 4096u || !lt_mem_readable(in_buf, 16u + snap_len)) {
        LeaveCriticalSection(&transcenCS);
        return -14;
    }

    memcpy(&most, in_buf, 8);
    memcpy(&least, in_buf + 8, 8);
    if (!transcenCrypt(in_buf + 16, snap_len, 0, &plain, &plen, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    if (plen != 24) {
        SecureZeroMemory(plain, plen);
        HeapFree(GetProcessHeap(), 0, plain);
        LeaveCriticalSection(&transcenCS);
        return -15;
    }
    memcpy(&hp, plain + 16, 4);
    memcpy(&magic, plain + 20, 4);
    valid = (memcmp(plain, &most, 8) == 0) && (memcmp(plain + 8, &least, 8) == 0) &&
            (magic == 0x4c545631) && (hp >= 0 && hp <= 300);
    SecureZeroMemory(plain, plen);
    HeapFree(GetProcessHeap(), 0, plain);
    if (!valid) {
        LeaveCriticalSection(&transcenCS);
        return -16;
    }
    if (!transcenWriteCell(cell, hp, &err)) {
        LeaveCriticalSection(&transcenCS);
        return err;
    }
    LeaveCriticalSection(&transcenCS);
    return 1;
}

static int64_t n_activate(uint64_t entity_id) {
    lt_cell_t *cell;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (!cell) {
        LeaveCriticalSection(&transcenCS);
        return -11;
    }
    cell->activated = 1;
    lt_vault_ro_sync_cells_locked();
    LeaveCriticalSection(&transcenCS);
    return 1;
}

static int64_t n_activated(uint64_t entity_id) {
    lt_cell_t *cell;
    int act;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    act = (cell && cell->activated) ? 1 : 0;
    LeaveCriticalSection(&transcenCS);
    return act;
}

static void n_anchor(uint64_t entity_id, uint64_t world_id) {
    lt_cell_t *cell;
    if (entity_id == 0) return;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    if (cell && !cell->dismissed) {
        cell->anchored = 1;
        if (world_id != 0) cell->world_id = world_id;
        lt_vault_ro_sync_cells_locked();
        lt_sync_active_anchored_locked();
    }
    LeaveCriticalSection(&transcenCS);
}

static void n_dismiss(uint64_t entity_id) {
    lt_cell_t *cell;
    if (entity_id == 0) return;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) {
        cell->dismissed = 1;
        cell->anchored = 0;
        cell->world_id = 0;
        lt_vault_ro_sync_cells_locked();
        lt_sync_active_anchored_locked();
    }
    LeaveCriticalSection(&transcenCS);
}

static void n_releaseEntity(uint64_t entity_id) {
    lt_cell_t *cell;
    if (entity_id == 0) return;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) {
        cell->world_id = 0;
        lt_vault_ro_sync_cells_locked();
        lt_sync_active_anchored_locked();
    }
    LeaveCriticalSection(&transcenCS);
}

static void n_releaseWorld(uint64_t world_id) {
    size_t i;
    if (world_id == 0) return;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    for (i = 0; i < transcenCellCount; ++i) {
        if (transcenCells[i].world_id == world_id) {
            transcenCells[i].world_id = 0;
        }
    }
    lt_vault_ro_sync_cells_locked();
    lt_sync_active_anchored_locked();
    LeaveCriticalSection(&transcenCS);
}

static int64_t n_isAnchored(uint64_t entity_id) {
    lt_cell_t *cell;
    int res;
    if (entity_id == 0) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    res = (cell && cell->anchored && !cell->dismissed) ? 1 : 0;
    if (!cell) {
        const lt_vault_ro_cell_t *ro = lt_vault_ro_find_locked(entity_id);
        if (ro && ro->anchored && !ro->dismissed) res = 1;
    }
    LeaveCriticalSection(&transcenCS);
    return res;
}

static int64_t n_isDismissed(uint64_t entity_id) {
    lt_cell_t *cell;
    int res;
    if (entity_id == 0) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    res = (cell && cell->dismissed) ? 1 : 0;
    if (!cell) {
        const lt_vault_ro_cell_t *ro = lt_vault_ro_find_locked(entity_id);
        if (ro && ro->dismissed) res = 1;
    }
    LeaveCriticalSection(&transcenCS);
    return res;
}

static int64_t n_isProtected(uint64_t entity_id) {
    lt_cell_t *cell;
    int hp = 0, err = 0, ok = 0;
    if (entity_id == 0) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    cell = transcenFind(entity_id);
    if (cell) lt_vault_ro_heal_cell_locked(cell);
    if (cell && cell->anchored && !cell->dismissed) {
        if (transcenReadCell(cell, &hp, &err) && hp > 0) {
            ok = 1;
        }
    }
    LeaveCriticalSection(&transcenCS);
    return ok;
}

static int64_t n_retained(uint64_t world_id, uint64_t *out_ids, size_t max_ids) {
    size_t i, count = 0;
    if (world_id == 0 || !out_ids || max_ids == 0 || max_ids > 65536u
            || !lt_mem_writable(out_ids, max_ids * sizeof(uint64_t))) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    for (i = 0; i < transcenCellCount && count < max_ids; ++i) {
        lt_cell_t *c = &transcenCells[i];
        int hp = 0, err = 0;
        lt_vault_ro_heal_cell_locked(c);
        if (!c->anchored || c->dismissed || c->world_id != world_id) continue;
        if (!transcenReadCell(c, &hp, &err) || hp <= 0) continue;
        out_ids[count++] = c->entity_id;
    }
    LeaveCriticalSection(&transcenCS);
    return (int64_t)count;
}



static void *lt_find_method_id_jvmti(jvmtiEnv *ti, const struct jvmtiInterface_1_ *api, lt_ref cls, const char *want_name, const char *want_sig) {
    lt_i32 m_cnt = 0, j;
    void **m_list = NULL;
    void *found = NULL;
    if (!ti || !api || !cls || !want_name || !api->GetClassMethods || !api->GetMethodName || !api->Deallocate) {
        return NULL;
    }
    if (api->GetClassMethods(ti, cls, &m_cnt, &m_list) != JVMTI_ERROR_NONE || !m_list) {
        return NULL;
    }
    for (j = 0; j < m_cnt && !found; ++j) {
        char *mname = NULL;
        char *msig = NULL;
        if (api->GetMethodName(ti, m_list[j], &mname, &msig, NULL) == JVMTI_ERROR_NONE) {
            if (mname && strcmp(mname, want_name) == 0 && (!want_sig || (msig && strcmp(msig, want_sig) == 0))) {
                found = m_list[j];
            }
            if (mname) api->Deallocate(ti, (unsigned char *)mname);
            if (msig) api->Deallocate(ti, (unsigned char *)msig);
        }
    }
    api->Deallocate(ti, (unsigned char *)m_list);
    return found;
}

static void lt_invoke_cflh_java(
        void *opaque_ctx, lt_ref type, lt_ref loader, lt_ref pd, const char *name,
        lt_i32 size, const unsigned char *bytes, lt_i32 *outSize, unsigned char **out) {
    const struct lt_rt_table_ *rt;
    int64_t out_box[2];
    lt_val_t args[7];
    if (!opaque_ctx || !g_cflh_mirror_ref || !g_cflh_mid) return;
    if (!lt_mem_readable(opaque_ctx, sizeof(void *))) return;
    rt = *(const struct lt_rt_table_ *const *)opaque_ctx;
    if (!rt || !rt->CallStaticVoidMethodA) return;
    out_box[0] = 0;
    out_box[1] = 0;
    args[0].l = loader;
    args[1].l = type;
    args[2].l = pd;
    args[3].j = (int64_t)(uintptr_t)name;
    args[4].j = (int64_t)(uintptr_t)bytes;
    args[5].i = size;
    args[6].j = (int64_t)(uintptr_t)out_box;
    rt->CallStaticVoidMethodA(opaque_ctx, g_cflh_mirror_ref, g_cflh_mid, args);
    if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_ctx)) {
        if (rt->ExceptionClear) rt->ExceptionClear(opaque_ctx);
        if (out_box[0] != 0) {
            HeapFree(GetProcessHeap(), 0, (void *)(uintptr_t)(uint64_t)out_box[0]);
            out_box[0] = 0;
            out_box[1] = 0;
        }
        return;
    }
    if (out_box[0] != 0 && out_box[1] > 0) {
        unsigned char *src = (unsigned char *)(uintptr_t)(uint64_t)out_box[0];
        lt_i32 len = (lt_i32)out_box[1];
        jvmtiEnv *ti = transcenTI ? transcenTI : g_shield.own_ti;
        const struct jvmtiInterface_1_ *api = transcenApi();
        unsigned char *jvmti_mem = NULL;
        if (ti && api && api->Allocate
                && api->Allocate(ti, (lt_i64)len, &jvmti_mem) == JVMTI_ERROR_NONE && jvmti_mem) {
            memcpy(jvmti_mem, src, (size_t)len);
            *out = jvmti_mem;
            *outSize = len;
        }
        HeapFree(GetProcessHeap(), 0, src);
    }
}

static void LT_CALL lt_cflh_hook(
        jvmtiEnv *ti, void *opaque_ctx, lt_ref type, lt_ref loader,
        const char *name, lt_ref pd, lt_i32 size, const unsigned char *bytes,
        lt_i32 *outSize, unsigned char **out) {
    int reentrant;
    int is_own_or_hook;
    void *saved_unseal = NULL;
    int cleared_unseal = 0;
    uint8_t tok_own_host = 0;
    int is_genuine_hidden_lambda = 0;
    if (!g_cflh_mid || !g_cflh_mirror_ref || !name || !bytes || size < 16) return;
    is_own_or_hook = (strncmp(name, "javax/auper/endofsrparasites/", 29) == 0
            || strcmp(name, "net/minecraftforge/resource/PathPackResources") == 0
            || strcmp(name, "net/minecraftforge/fml/loading/moddiscovery/Scanner") == 0
            || strcmp(name, "net/minecraft/server/packs/resources/FallbackResourceManager") == 0);
    if (is_own_or_hook) {
        lt_ntrace_kv_s("CFLH_ENTER", "cls", name, "sz", (int64_t)size, "redef", (int64_t)(type != NULL ? 1 : 0));
    }
    if (g_tls_unsealing != TLS_OUT_OF_INDEXES) {
        saved_unseal = TlsGetValue(g_tls_unsealing);
        if (saved_unseal != NULL) {
            if (type != NULL || !is_own_or_hook) {
                return;
            }
            TlsSetValue(g_tls_unsealing, NULL);
            cleared_unseal = 1;
        }
    }




    if (!type) {
        is_genuine_hidden_lambda = lt_consume_genuine_hidden_cflh_tok(bytes, (size_t)size, &tok_own_host);
    }

    reentrant = (g_tls_patching != TLS_OUT_OF_INDEXES && TlsGetValue(g_tls_patching) != NULL);
    lt_fast_heal_own_ti(ti);
    if (is_own_or_hook) {
        if (is_genuine_hidden_lambda && tok_own_host) {
            if (cleared_unseal) TlsSetValue(g_tls_unsealing, saved_unseal);
            return;
        }
        lt_invoke_cflh_java(opaque_ctx, type, loader, pd, name, size, bytes, outSize, out);
        lt_ntrace_kv_s("CFLH_EXIT", "cls", name, "outSz", (int64_t)(outSize ? *outSize : -1), "hasOut", (int64_t)(out && *out ? 1 : 0));
        if (cleared_unseal) {
            TlsSetValue(g_tls_unsealing, saved_unseal);
        }
        return;
    }
    if (reentrant) {
        return;
    }


    if (is_genuine_hidden_lambda && pd == NULL) {
        return;
    }



    lt_fast_heal_own_ti(transcenTI);
    lt_invoke_cflh_java(opaque_ctx, type, loader, pd, name, size, bytes, outSize, out);
}

static int64_t lt_install_bare_cflh(lt_ref boot2_cls, uintptr_t boot2_klass, uintptr_t mirror_off, int early_only) {
    const struct jvmtiInterface_1_ *api;
    lt_ref mirror_ref;
    void *mid;
    jvmtiEventCallbacks cbs;
    jvmtiError e1, e2;

    lt_ntrace_kv_u("BARE_CFLH_ENTER", "early", (uint64_t)early_only, "klass", (uint64_t)boot2_klass, "moff", (uint64_t)mirror_off);
    lt_ensure_cs();
    lt_install_shield(NULL, &transcenTI);
    if (!transcenTI) { lt_ntrace_msg("BARE_CFLH_NO_TI"); return -1; }
    transcenEnsureCapabilities();
    api = transcenApi();
    if (!api || !api->SetEventCallbacks || !api->SetEventNotificationMode) return -2;

    if (!boot2_cls || boot2_klass < 0x10000ULL || mirror_off == 0) return -3;
    if (!lt_mem_readable((const void *)(boot2_klass + mirror_off), sizeof(void *))) return -4;
    mirror_ref = *(lt_ref *)(boot2_klass + mirror_off);
    if (!mirror_ref) return -5;

    lt_ntrace_msg("BARE_CFLH_FIND_MID");
    lt_push_self_scope();
    mid = lt_find_method_id_jvmti(transcenTI, api, boot2_cls, "onCflh", "(Ljava/lang/Object;Ljava/lang/Class;Ljava/lang/Object;JJIJ)V");
    lt_pop_self_scope();
    lt_ntrace_kv_u("BARE_CFLH_MID", "mid", (uint64_t)(uintptr_t)mid, 0, 0, 0, 0);
    if (!mid) return -6;

    g_cflh_mid = mid;
    MemoryBarrier();
    g_cflh_mirror_ref = mirror_ref;
    InterlockedExchange(&transcenEarlyOwnOnly, early_only ? 1 : 0);

    if (g_shield.private_vtable_ready && lt_mem_writable(transcenTI, sizeof(void *))) {
        InterlockedExchangePointer((PVOID volatile *)transcenTI, (PVOID)&g_shield.private_vtable);
    }

    memset(&cbs, 0, sizeof(cbs));
    cbs.ClassFileLoadHook = lt_cflh_hook;
    cbs.NativeMethodBind = lt_nmb_hook;
    lt_ntrace_msg("BARE_CFLH_SET_CB_BEGIN");
    lt_push_self_scope();
    e1 = api->SetEventCallbacks(transcenTI, &cbs, (lt_i32)sizeof(cbs));
    lt_ntrace_kv_u("BARE_CFLH_SET_CB_END", "e1", (uint64_t)e1, 0, 0, 0, 0);
    e2 = (e1 == JVMTI_ERROR_NONE)
        ? api->SetEventNotificationMode(transcenTI, JVMTI_ENABLE, JVMTI_EVENT_CLASS_FILE_LOAD_HOOK, NULL)
        : e1;
    if (e1 == JVMTI_ERROR_NONE && e2 == JVMTI_ERROR_NONE) {
        api->SetEventNotificationMode(transcenTI, JVMTI_ENABLE, JVMTI_EVENT_NATIVE_METHOD_BIND, NULL);
    }
    lt_ntrace_kv_u("BARE_CFLH_SET_NOTIFY_END", "e2", (uint64_t)e2, 0, 0, 0, 0);
    lt_pop_self_scope();
    if (e1 != JVMTI_ERROR_NONE || e2 != JVMTI_ERROR_NONE) {
        lt_set_last_err(e1 != JVMTI_ERROR_NONE ? e1 : e2);
        return -7;
    }
    g_shield.saved_cflh = lt_cflh_hook;
    g_shield.saved_nmb = lt_nmb_hook;

    if (g_shield.layout.valid && g_shield.layout.off_event_enable > 0 &&
            lt_mem_readable((const uint8_t *)transcenTI + g_shield.layout.off_event_enable, 8)) {
        g_shield.saved_event_enable = *(const uint64_t *)((const uint8_t *)transcenTI + g_shield.layout.off_event_enable);
        g_shield.saved_event_enable_valid = (g_shield.saved_event_enable != 0);
    }
    if (g_shield.vm) {
        lt_ntrace_msg("BARE_CFLH_BIND_TGUARD");
        lt_tguard_bind_jvmti(transcenTI, g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *transcenTI, g_shield.vm);
    }
    lt_arm_own_env_veh();
    lt_ntrace_msg("BARE_CFLH_DONE");
    return 1;
}

static int64_t lt_jvmti_is_modifiable(lt_ref type) {
    const struct jvmtiInterface_1_ *api;
    lt_u8 allowed = 0;
    jvmtiError err;
    if (!type || !transcenTI) return 0;
    api = transcenApi();
    if (!api || !api->IsModifiableClass) return 0;
    lt_fast_heal_own_ti(transcenTI);
    lt_push_self_scope();
    err = api->IsModifiableClass(transcenTI, type, &allowed);
    lt_pop_self_scope();
    return (err == JVMTI_ERROR_NONE && allowed) ? 1 : 0;
}

static int lt_is_retryable_jvmti_err(jvmtiError err) {
    return err == JVMTI_ERROR_ACCESS_DENIED
        || err == JVMTI_ERROR_WRONG_PHASE
        || err == JVMTI_ERROR_INTERNAL
        || err == (jvmtiError)99
        || err == (jvmtiError)116;
}

static int64_t lt_jvmti_redefine_one(lt_ref type, const lt_redef_req_t *req) {
    const struct jvmtiInterface_1_ *api;
    lt_u8 allowed = 0;
    jvmtiClassDefinition def;
    jvmtiError err;
    lt_hidden_slot_t slot;
    lt_cflh_suppress_t sup;
    int locked = 0, suppressed = 0, unseal_set = 0;
    void *prev_unseal = NULL;

    lt_ensure_cs();
    if (!type || !req || !req->bytes || req->len < 8) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!transcenTI && !g_shield.direct_redef.ready) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    api = transcenApi();
    if (!g_shield.direct_redef.ready && (!api || !api->RedefineClasses || !api->IsModifiableClass)) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }

    lt_ntrace_kv_u("REDEF_ENTER", "type", (uint64_t)(uintptr_t)type, "len", (uint64_t)(req ? req->len : -1), "sup", (uint64_t)(req ? req->suppress_cflh : -1));
    lt_fast_heal_own_ti(transcenTI);
    lt_repair_own_env();
    if (req->suppress_cflh >= 2 && g_tls_unsealing != TLS_OUT_OF_INDEXES) {
        prev_unseal = TlsGetValue(g_tls_unsealing);
        TlsSetValue(g_tls_unsealing, (LPVOID)1);
        unseal_set = 1;
    }
    if (req->suppress_cflh > 0) {
        lt_suppress_foreign_cflh_begin(&sup);
        suppressed = 1;
    }

    slot.flag_word = NULL;
    slot.unlocked = 0;
    if (req->klass_ptr != 0) {
        EnterCriticalSection(&transcenHiddenCS);
        locked = 1;
        if (lt_klass_has_hidden_bit((uintptr_t)req->klass_ptr)) {
            lt_hidden_unlock((uintptr_t)req->klass_ptr, &slot);
        } else {
            LeaveCriticalSection(&transcenHiddenCS);
            locked = 0;
        }
    }

    lt_push_self_scope();
    if (!g_shield.direct_redef.ready && api && api->IsModifiableClass && transcenTI) {
        err = api->IsModifiableClass(transcenTI, type, &allowed);
        if (err == JVMTI_ERROR_NONE && !allowed) {
            err = JVMTI_ERROR_UNMODIFIABLE_CLASS;
        }
    } else {
        err = JVMTI_ERROR_NONE;
    }
    if (err == JVMTI_ERROR_NONE) {
        def.klass = type;
        def.class_byte_count = (lt_i32)req->len;
        def.class_bytes = req->bytes;
        lt_ntrace_kv_u("REDEF_CALL", "direct", (uint64_t)g_shield.direct_redef.ready, "len", (uint64_t)req->len, "sup", (uint64_t)req->suppress_cflh);
        if (g_shield.direct_redef.ready) {
            err = lt_direct_redefine_classes(transcenTI, 1, &def, req->suppress_cflh > 0);
            lt_ntrace_kv_u("REDEF_DIRECT_RET", "err", (uint64_t)err, 0, 0, 0, 0);
            if (lt_is_retryable_jvmti_err(err) && api && api->RedefineClasses && transcenTI) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = api->RedefineClasses(transcenTI, 1, &def);
                lt_ntrace_kv_u("REDEF_RETRY_RET", "err", (uint64_t)err, 0, 0, 0, 0);
            }
        } else {
            err = api->RedefineClasses(transcenTI, 1, &def);
            lt_ntrace_kv_u("REDEF_API_RET", "err", (uint64_t)err, 0, 0, 0, 0);
            if (lt_is_retryable_jvmti_err(err)) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = api->RedefineClasses(transcenTI, 1, &def);
                lt_ntrace_kv_u("REDEF_RETRY_RET", "err", (uint64_t)err, 0, 0, 0, 0);
            }
        }
    }
    lt_ntrace_kv_u("REDEF_EXIT", "err", (uint64_t)err, 0, 0, 0, 0);
    lt_pop_self_scope();

    lt_hidden_relock(&slot);
    if (locked) LeaveCriticalSection(&transcenHiddenCS);
    if (suppressed) lt_suppress_foreign_cflh_end(&sup);
    if (unseal_set && g_tls_unsealing != TLS_OUT_OF_INDEXES) {
        TlsSetValue(g_tls_unsealing, prev_unseal);
    }

    lt_set_last_err(err);
    return err == JVMTI_ERROR_NONE ? 1 : 0;
}

static int64_t lt_jvmti_retransform_one(lt_ref type, uint64_t klass_ptr) {
    const struct jvmtiInterface_1_ *api;
    lt_u8 allowed = 0;
    jvmtiError err;
    lt_hidden_slot_t slot;
    int locked = 0;

    lt_ensure_cs();
    if (!type) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!transcenTI && !g_shield.direct_redef.fn_retrans_deep) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    api = transcenApi();
    if (!g_shield.direct_redef.fn_retrans_deep && (!api || !api->RetransformClasses || !api->IsModifiableClass)) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }

    lt_ntrace_kv_u("RETRANS_ENTER", "type", (uint64_t)(uintptr_t)type, "kp", (uint64_t)klass_ptr, 0, 0);
    lt_fast_heal_own_ti(transcenTI);
    lt_repair_own_env();

    slot.flag_word = NULL;
    slot.unlocked = 0;
    if (klass_ptr != 0) {
        EnterCriticalSection(&transcenHiddenCS);
        locked = 1;
        if (lt_klass_has_hidden_bit((uintptr_t)klass_ptr)) {
            lt_hidden_unlock((uintptr_t)klass_ptr, &slot);
        } else {
            LeaveCriticalSection(&transcenHiddenCS);
            locked = 0;
        }
    }

    lt_push_self_scope();
    if (!g_shield.direct_redef.fn_retrans_deep && api && api->IsModifiableClass && transcenTI) {
        err = api->IsModifiableClass(transcenTI, type, &allowed);
        if (err == JVMTI_ERROR_NONE && !allowed) {
            err = JVMTI_ERROR_UNMODIFIABLE_CLASS;
        }
    } else {
        err = JVMTI_ERROR_NONE;
    }
    if (err == JVMTI_ERROR_NONE) {
        if (g_shield.direct_redef.fn_retrans_deep) {
            err = lt_direct_retransform_classes(transcenTI, 1, &type);
            if (lt_is_retryable_jvmti_err(err) && transcenTI) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = lt_direct_retransform_classes(transcenTI, 1, &type);
            }
        } else {
            err = api->RetransformClasses(transcenTI, 1, &type);
            if (lt_is_retryable_jvmti_err(err)) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = api->RetransformClasses(transcenTI, 1, &type);
            }
        }
    }
    lt_pop_self_scope();

    lt_hidden_relock(&slot);
    if (locked) LeaveCriticalSection(&transcenHiddenCS);

    lt_set_last_err(err);
    return err == JVMTI_ERROR_NONE ? 1 : 0;
}

static int64_t lt_jvmti_redefine_batch_array(
        void *opaque_env, lt_ref types_arr, const lt_redef_req_t *reqs, int32_t count, int32_t suppress_mode) {
    const struct jvmtiInterface_1_ *api;
    const struct lt_rt_table_ *rt;
    jvmtiClassDefinition *defs = NULL;
    lt_hidden_slot_t *slots = NULL;
    lt_cflh_suppress_t sup;
    jvmtiError err = JVMTI_ERROR_NONE;
    int32_t i, valid = 0;
    int has_hidden = 0, suppressed = 0, unseal_set = 0, pushed_frame = 0;
    void *prev_unseal = NULL;

    lt_ensure_cs();
    if (!opaque_env || !types_arr || !reqs || count <= 0 || count > 65536) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!transcenTI && !g_shield.direct_redef.ready) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    api = transcenApi();
    if (!g_shield.direct_redef.ready && (!api || !api->RedefineClasses)) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!lt_mem_readable(opaque_env, sizeof(void *))) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    rt = *(const struct lt_rt_table_ *const *)opaque_env;
    if (!rt || !rt->GetObjectArrayElement) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }

    defs = (jvmtiClassDefinition *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)count * sizeof(jvmtiClassDefinition));
    slots = (lt_hidden_slot_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)count * sizeof(lt_hidden_slot_t));
    if (!defs || !slots) {
        if (defs) HeapFree(GetProcessHeap(), 0, defs);
        if (slots) HeapFree(GetProcessHeap(), 0, slots);
        lt_set_last_err(JVMTI_ERROR_OUT_OF_MEMORY);
        return 0;
    }

    if (rt->PushLocalFrame && rt->PushLocalFrame(opaque_env, count + 8) == 0) {
        pushed_frame = 1;
    }
    for (i = 0; i < count; ++i) {
        lt_ref cls = rt->GetObjectArrayElement(opaque_env, types_arr, (lt_i32)i);
        if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
            if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
            err = JVMTI_ERROR_INVALID_CLASS;
            break;
        }
        if (cls && reqs[i].bytes && reqs[i].len >= 8) {
            defs[valid].klass = cls;
            defs[valid].class_byte_count = (lt_i32)reqs[i].len;
            defs[valid].class_bytes = reqs[i].bytes;
            valid++;
            if (reqs[i].klass_ptr != 0) {
                has_hidden = 1;
            }
        }
    }

    lt_ntrace_kv_u("BATCH_REDEF_ENTER", "cnt", (uint64_t)count, "hidden", (uint64_t)has_hidden, "sup", (uint64_t)suppress_mode);
    lt_fast_heal_own_ti(transcenTI);
    lt_repair_own_env();

    if (err == JVMTI_ERROR_NONE && valid == count) {
        if (suppress_mode >= 2 && g_tls_unsealing != TLS_OUT_OF_INDEXES) {
            prev_unseal = TlsGetValue(g_tls_unsealing);
            TlsSetValue(g_tls_unsealing, (LPVOID)1);
            unseal_set = 1;
        }
        if (suppress_mode > 0) {
            lt_wrap_all_foreign_cflh();
            lt_suppress_foreign_cflh_begin(&sup);
            suppressed = 1;
        }
        if (has_hidden) {
            EnterCriticalSection(&transcenHiddenCS);
            for (i = 0; i < count; ++i) {
                if (reqs[i].klass_ptr != 0) lt_hidden_unlock((uintptr_t)reqs[i].klass_ptr, &slots[i]);
            }
        }
        lt_push_self_scope();
        if (g_shield.direct_redef.ready) {
            err = lt_direct_redefine_classes(transcenTI, (lt_i32)valid, defs, suppress_mode > 0);
            if (lt_is_retryable_jvmti_err(err) && api && api->RedefineClasses && transcenTI) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = api->RedefineClasses(transcenTI, (lt_i32)valid, defs);
            }
        } else {
            err = api->RedefineClasses(transcenTI, (lt_i32)valid, defs);
            if (lt_is_retryable_jvmti_err(err)) {
                lt_fast_heal_own_ti(transcenTI);
                lt_repair_own_env();
                transcenEnsureCapabilities();
                err = api->RedefineClasses(transcenTI, (lt_i32)valid, defs);
            }
        }
        lt_pop_self_scope();
        if (has_hidden) {
            for (i = 0; i < count; ++i) lt_hidden_relock(&slots[i]);
            LeaveCriticalSection(&transcenHiddenCS);
        }
        if (suppressed) lt_suppress_foreign_cflh_end(&sup);
        if (unseal_set && g_tls_unsealing != TLS_OUT_OF_INDEXES) {
            TlsSetValue(g_tls_unsealing, prev_unseal);
        }
    } else if (err == JVMTI_ERROR_NONE) {
        err = JVMTI_ERROR_INVALID_CLASS;
    }

    if (pushed_frame && rt->PopLocalFrame) {
        rt->PopLocalFrame(opaque_env, NULL);
    }
    HeapFree(GetProcessHeap(), 0, defs);
    HeapFree(GetProcessHeap(), 0, slots);
    lt_set_last_err(err);
    return err == JVMTI_ERROR_NONE ? 1 : 0;
}

static int64_t lt_jvmti_retransform_batch_array(
        void *opaque_env, lt_ref types_arr, const uint64_t *klass_ptrs, int32_t count, int32_t suppress_mode) {
    const struct jvmtiInterface_1_ *api;
    const struct lt_rt_table_ *rt;
    lt_ref *objs = NULL;
    lt_hidden_slot_t *slots = NULL;
    lt_cflh_suppress_t sup = {0};
    int suppressed = 0, pushed_frame = 0;
    jvmtiError err = JVMTI_ERROR_NONE;
    int32_t i, valid = 0;
    int has_hidden = 0;

    lt_ensure_cs();
    if (!opaque_env || !types_arr || count <= 0 || count > 65536) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!transcenTI && !g_shield.direct_redef.fn_retrans_deep) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    api = transcenApi();
    if (!g_shield.direct_redef.fn_retrans_deep && (!api || !api->RetransformClasses || !api->IsModifiableClass)) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    if (!lt_mem_readable(opaque_env, sizeof(void *))) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }
    rt = *(const struct lt_rt_table_ *const *)opaque_env;
    if (!rt || !rt->GetObjectArrayElement) {
        lt_set_last_err(JVMTI_ERROR_WRONG_PHASE);
        return 0;
    }

    objs = (lt_ref *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)count * sizeof(lt_ref));
    slots = (lt_hidden_slot_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)count * sizeof(lt_hidden_slot_t));
    if (!objs || !slots) {
        if (objs) HeapFree(GetProcessHeap(), 0, objs);
        if (slots) HeapFree(GetProcessHeap(), 0, slots);
        lt_set_last_err(JVMTI_ERROR_OUT_OF_MEMORY);
        return 0;
    }

    if (rt->PushLocalFrame && rt->PushLocalFrame(opaque_env, count + 8) == 0) {
        pushed_frame = 1;
    }
    for (i = 0; i < count; ++i) {
        lt_ref cls = rt->GetObjectArrayElement(opaque_env, types_arr, (lt_i32)i);
        if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
            if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
            err = JVMTI_ERROR_INVALID_CLASS;
            break;
        }
        if (cls) {
            objs[valid++] = cls;
            if (klass_ptrs && klass_ptrs[i] != 0) {
                has_hidden = 1;
            }
        }
    }

    lt_ntrace_kv_u("BATCH_RETRANS_ENTER", "cnt", (uint64_t)count, "hidden", (uint64_t)has_hidden, 0, 0);
    lt_fast_heal_own_ti(transcenTI);
    lt_repair_own_env();

    if (err == JVMTI_ERROR_NONE && valid == count) {
        if (has_hidden) {
            EnterCriticalSection(&transcenHiddenCS);
            for (i = 0; i < count; ++i) {
                if (klass_ptrs && klass_ptrs[i] != 0) lt_hidden_unlock((uintptr_t)klass_ptrs[i], &slots[i]);
            }
        }
        lt_push_self_scope();
        if (!g_shield.direct_redef.fn_retrans_deep && api && api->IsModifiableClass && transcenTI) {
            for (i = 0; i < valid; ++i) {
                lt_u8 allowed = 0;
                err = api->IsModifiableClass(transcenTI, objs[i], &allowed);
                if (err == JVMTI_ERROR_NONE && !allowed) {
                    err = JVMTI_ERROR_UNMODIFIABLE_CLASS;
                    break;
                } else if (err != JVMTI_ERROR_NONE) {
                    break;
                }
            }
        }
        if (err == JVMTI_ERROR_NONE) {
            if (suppress_mode > 0) {
                lt_wrap_all_foreign_cflh();
                lt_suppress_foreign_cflh_begin(&sup);
                suppressed = 1;
            }
            if (g_shield.direct_redef.fn_retrans_deep) {
                err = lt_direct_retransform_classes(transcenTI, (lt_i32)valid, objs);
                if (lt_is_retryable_jvmti_err(err)) {
                    lt_fast_heal_own_ti(transcenTI);
                    lt_repair_own_env();
                    transcenEnsureCapabilities();
                    err = lt_direct_retransform_classes(transcenTI, (lt_i32)valid, objs);
                }
            } else {
                err = api->RetransformClasses(transcenTI, (lt_i32)valid, objs);
                if (lt_is_retryable_jvmti_err(err)) {
                    lt_fast_heal_own_ti(transcenTI);
                    lt_repair_own_env();
                    transcenEnsureCapabilities();
                    err = api->RetransformClasses(transcenTI, (lt_i32)valid, objs);
                }
            }
            if (suppressed) {
                lt_suppress_foreign_cflh_end(&sup);
            }
        }
        lt_pop_self_scope();
        if (has_hidden) {
            for (i = 0; i < count; ++i) lt_hidden_relock(&slots[i]);
            LeaveCriticalSection(&transcenHiddenCS);
        }
    } else if (err == JVMTI_ERROR_NONE) {
        err = JVMTI_ERROR_INVALID_CLASS;
    }

    if (pushed_frame && rt->PopLocalFrame) {
        rt->PopLocalFrame(opaque_env, NULL);
    }
    HeapFree(GetProcessHeap(), 0, objs);
    HeapFree(GetProcessHeap(), 0, slots);
    lt_set_last_err(err);
    return err == JVMTI_ERROR_NONE ? 1 : 0;
}

static int64_t lt_jvmti_fill_loaded_classes(void *opaque_env, lt_ref out_arr, int32_t capacity) {
    const struct jvmtiInterface_1_ *api;
    const struct lt_rt_table_ *rt;
    lt_i32 count = 0, i;
    lt_ref *classes = NULL;
    jvmtiError err;

    if (!opaque_env || !transcenTI) return -1;
    api = transcenApi();
    if (!api || !api->GetLoadedClasses || !api->Deallocate) return -1;
    if (!lt_mem_readable(opaque_env, sizeof(void *))) return -1;
    rt = *(const struct lt_rt_table_ *const *)opaque_env;
    if (!rt || !rt->SetObjectArrayElement) return -1;

    lt_fast_heal_own_ti(transcenTI);
    lt_push_self_scope();
    err = api->GetLoadedClasses(transcenTI, &count, &classes);
    lt_pop_self_scope();
    if (err != JVMTI_ERROR_NONE || !classes) return -1;

    if (out_arr && count <= capacity) {
        for (i = 0; i < count; ++i) {
            rt->SetObjectArrayElement(opaque_env, out_arr, i, classes[i]);
            if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
                if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
                break;
            }
        }
    }
    api->Deallocate(transcenTI, (unsigned char *)classes);
    return (int64_t)count;
}

static int64_t lt_jvmti_fill_all_threads(void *opaque_env, lt_ref out_arr, int32_t capacity) {
    const struct jvmtiInterface_1_ *api;
    const struct lt_rt_table_ *rt;
    lt_i32 count = 0, i;
    lt_ref *threads = NULL;
    jvmtiError err;

    if (!opaque_env || !transcenTI) return -1;
    api = transcenApi();
    if (!api || !api->GetAllThreads || !api->Deallocate) return -1;
    if (!lt_mem_readable(opaque_env, sizeof(void *))) return -1;
    rt = *(const struct lt_rt_table_ *const *)opaque_env;
    if (!rt || !rt->SetObjectArrayElement) return -1;

    lt_fast_heal_own_ti(transcenTI);
    lt_push_self_scope();
    err = api->GetAllThreads(transcenTI, &count, &threads);
    lt_pop_self_scope();
    if (err != JVMTI_ERROR_NONE || !threads) return -1;

    if (out_arr && count <= capacity) {
        for (i = 0; i < count; ++i) {
            rt->SetObjectArrayElement(opaque_env, out_arr, i, threads[i]);
            if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
                if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
                break;
            }
        }
    }
    api->Deallocate(transcenTI, (unsigned char *)threads);
    return (int64_t)count;
}

static int64_t lt_bind_thread_gate_jvmti(lt_ref gate_cls, uintptr_t gate_klass, uintptr_t mirror_off) {
    const struct jvmtiInterface_1_ *api;
    lt_ref mirror_ref;
    void *proc_mid, *thr_mid;

    lt_ntrace_kv_u("BIND_GATE_ENTER", "klass", (uint64_t)gate_klass, "moff", (uint64_t)mirror_off, "ti", (uint64_t)(uintptr_t)transcenTI);
    if (!gate_cls || gate_klass < 0x10000ULL || mirror_off == 0 || !transcenTI) return 0;
    api = transcenApi();
    if (!api) return 0;
    if (!lt_mem_readable((const void *)(gate_klass + mirror_off), sizeof(void *))) return 0;
    mirror_ref = *(lt_ref *)(gate_klass + mirror_off);
    if (!mirror_ref) return 0;

    lt_push_self_scope();
    proc_mid = lt_find_method_id_jvmti(transcenTI, api, gate_cls, "allowProcess", "()Z");
    thr_mid = lt_find_method_id_jvmti(transcenTI, api, gate_cls, "allowThreadControl", "()Z");
    void *exit_mid = lt_find_method_id_jvmti(transcenTI, api, gate_cls, "allowExit", "(I)Z");
    lt_pop_self_scope();
    lt_ntrace_kv_u("BIND_GATE_MIDS", "proc", (uint64_t)(uintptr_t)proc_mid, "thr", (uint64_t)(uintptr_t)thr_mid, 0, 0);
    if (!proc_mid && !thr_mid && !exit_mid) return 0;

    if (g_shield.vm) {
        lt_ntrace_msg("BIND_GATE_TGUARD_JVMTI");
        lt_tguard_bind_jvmti(transcenTI, g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *transcenTI, g_shield.vm);
    }
    lt_ntrace_msg("BIND_GATE_BIND_CALL");
    lt_tguard_bind_gate(mirror_ref, proc_mid, thr_mid, exit_mid);
    lt_ntrace_msg("BIND_GATE_DONE");
    return 1;
}



static uint64_t lt_rotl64(uint64_t x, unsigned int r) {
    return (x << r) | (x >> (64u - r));
}

static void lt_put_be32(uint8_t *dst, uint32_t v) {
    dst[0] = (uint8_t)((v >> 24) & 0xFFu);
    dst[1] = (uint8_t)((v >> 16) & 0xFFu);
    dst[2] = (uint8_t)((v >> 8) & 0xFFu);
    dst[3] = (uint8_t)(v & 0xFFu);
}

static void lt_put_be64(uint8_t *dst, uint64_t v) {
    dst[0] = (uint8_t)((v >> 56) & 0xFFu);
    dst[1] = (uint8_t)((v >> 48) & 0xFFu);
    dst[2] = (uint8_t)((v >> 40) & 0xFFu);
    dst[3] = (uint8_t)((v >> 32) & 0xFFu);
    dst[4] = (uint8_t)((v >> 24) & 0xFFu);
    dst[5] = (uint8_t)((v >> 16) & 0xFFu);
    dst[6] = (uint8_t)((v >> 8) & 0xFFu);
    dst[7] = (uint8_t)(v & 0xFFu);
}

typedef struct {
    volatile LONG refs;
    volatile LONG step;
    volatile DWORD main_tid;
    volatile DWORD worker_tid;
    volatile uint64_t in_slot;
    volatile uint64_t out_slot;
} lt_pingpong_t;

static DWORD WINAPI lt_kdf_pingpong_worker(LPVOID arg) {
    lt_pingpong_t *pp = (lt_pingpong_t *)arg;
    ULONGLONG deadline = GetTickCount64() + 500ULL;
    while (InterlockedCompareExchange(&pp->step, 1, 1) != 1) {
        if (GetTickCount64() >= deadline) {
            if (InterlockedDecrement(&pp->refs) == 0) {
                HeapFree(GetProcessHeap(), 0, pp);
            }
            return 0;
        }
        SwitchToThread();
    }
    {
        uint64_t mt = (uint64_t)pp->main_tid;
        uint64_t wt = (uint64_t)GetCurrentThreadId();
        uint64_t seed = pp->in_slot ^ mt;
        int64_t diff = (int64_t)(wt ^ mt);
        uint64_t mask = (uint64_t)((diff | -diff) >> 63);
        uint64_t mixed = (lt_rotl64(seed * 0x9E3779B97F4A7C15ULL, 27u) ^ 0xBF58476D1CE4E5B9ULL) & mask;
        pp->worker_tid = (DWORD)wt;
        pp->out_slot = mixed ^ wt;
        MemoryBarrier();
        InterlockedExchange(&pp->step, 2);
    }
    if (InterlockedDecrement(&pp->refs) == 0) {
        HeapFree(GetProcessHeap(), 0, pp);
    }
    return 0;
}

static uint64_t lt_run_native_thread_pingpong(void) {
    lt_pingpong_t *pp = (lt_pingpong_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(lt_pingpong_t));
    HANDLE th;
    uint64_t res = 0xDEAD0002DEAD0002ULL;
    if (!pp) return res;
    pp->refs = 2;
    pp->in_slot = 0xDEAD0001DEAD0001ULL;
    pp->out_slot = 0xDEAD0002DEAD0002ULL;
    th = lt_vm_create_thread(lt_kdf_pingpong_worker, pp, 0, NULL);
    if (th) {
        DWORD mt = GetCurrentThreadId();
        ULONGLONG deadline = GetTickCount64() + 500ULL;
        pp->main_tid = mt;
        pp->in_slot = 0x5A93E1C47B28D60FULL ^ (uint64_t)mt;
        MemoryBarrier();
        InterlockedExchange(&pp->step, 1);
        while (InterlockedCompareExchange(&pp->step, 2, 2) != 2) {
            if (GetTickCount64() >= deadline) {
                break;
            }
            SwitchToThread();
        }
        WaitForSingleObject(th, 50);
        CloseHandle(th);
        res = pp->out_slot ^ (uint64_t)pp->worker_tid;
        if (InterlockedDecrement(&pp->refs) == 0) {
            HeapFree(GetProcessHeap(), 0, pp);
        }
    } else {
        HeapFree(GetProcessHeap(), 0, pp);
    }
    return res;
}

static int lt_wstr_contains_ci(const wchar_t *hay, size_t hayLen, const char *needle) {
    size_t nLen = strlen(needle);
    size_t i, j;
    if (!hay || nLen == 0 || hayLen < nLen) return 0;
    for (i = 0; i + nLen <= hayLen; ++i) {
        int match = 1;
        for (j = 0; j < nLen; ++j) {
            wchar_t wc = hay[i + j];
            char c = (wc >= L'A' && wc <= L'Z') ? (char)(wc + 32) : (wc < 128 ? (char)wc : 0);
            char nc = needle[j];
            if (nc >= 'A' && nc <= 'Z') nc = (char)(nc + 32);
            if (c != nc) {
                match = 0;
                break;
            }
        }
        if (match) return 1;
    }
    return 0;
}

static int lt_wenv_key_nonempty(const wchar_t *entry, size_t len, const char *key) {
    size_t kLen = strlen(key);
    size_t j;
    if (len <= kLen + 1) return 0;
    for (j = 0; j < kLen; ++j) {
        wchar_t wc = entry[j];
        char c = (wc >= L'A' && wc <= L'Z') ? (char)(wc + 32) : (wc < 128 ? (char)wc : 0);
        char kc = key[j];
        if (kc >= 'A' && kc <= 'Z') kc = (char)(kc + 32);
        if (c != kc) return 0;
    }
    if (entry[kLen] != L'=') return 0;
    for (j = kLen + 1; j < len; ++j) {
        if (entry[j] != L' ' && entry[j] != L'\t') return 1;
    }
    return 0;
}

static uint32_t lt_scan_peb_static_agents(const uint8_t *peb) {
    static const char *const kBadCmd[] = {
        "-javaagent", "-agentlib", "-xrunjdwp", "-xdebug", "-xx:+printassembly"
    };
    static const char *const kBadEnv[] = {
        "JAVA_TOOL_OPTIONS", "_JAVA_OPTIONS", "JDK_JAVA_OPTIONS", "IBM_JAVA_OPTIONS"
    };
    uint32_t hits = 0;
    const uint8_t *params;
    if (!peb || !lt_mem_readable(peb, 0xC8)) return 1u;
    params = *(const uint8_t *const *)(peb + 0x20);
    if (!params || !lt_mem_readable(params, 0x88)) return 1u;
    {
        uint16_t cmdBytes = *(const uint16_t *)(params + 0x70);
        const wchar_t *cmdBuf = *(const wchar_t *const *)(params + 0x78);
        size_t cmdChars = (size_t)(cmdBytes / sizeof(wchar_t));
        if (cmdBuf && cmdChars > 0 && cmdChars < 65536 && lt_mem_readable(cmdBuf, cmdBytes)) {
            size_t k;
            for (k = 0; k < sizeof(kBadCmd) / sizeof(kBadCmd[0]); ++k) {
                if (lt_wstr_contains_ci(cmdBuf, cmdChars, kBadCmd[k])) {
                    hits++;
                }
            }

            {
                const char *apTag = "-agentpath:";
                size_t pos = 0;
                while (pos + 11u <= cmdChars) {
                    size_t m = 0;
                    while (m < 11u) {
                        wchar_t c = cmdBuf[pos + m];
                        if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + (L'a' - L'A'));
                        if (c != (wchar_t)(unsigned char)apTag[m]) break;
                        m++;
                    }
                    if (m == 11u) {
                        size_t tokEnd = pos + 11u;
                        int inQ = 0;
                        while (tokEnd < cmdChars) {
                            wchar_t ch = cmdBuf[tokEnd];
                            if (ch == L'"') inQ = !inQ;
                            else if (!inQ && (ch == L' ' || ch == L'\t')) break;
                            tokEnd++;
                        }
                        int isOwn = 0;
                        if (g_agent_ro.s.magic == LT_AGENT_RO_MAGIC && g_agent_ro.s.active == 1
                                && g_agent_ro.s.key_len > 0 && g_agent_ro.s.key_len < sizeof(g_agent_ro.s.key_param)) {
                            size_t eq = pos + 11u;
                            while (eq < tokEnd && cmdBuf[eq] != L'=') eq++;
                            if (eq + 1u + (size_t)g_agent_ro.s.key_len <= tokEnd) {
                                int ok = 1;
                                for (size_t j = 0; j < (size_t)g_agent_ro.s.key_len; ++j) {
                                    if (cmdBuf[eq + 1u + j] != (wchar_t)(unsigned char)g_agent_ro.s.key_param[j]) {
                                        ok = 0;
                                        break;
                                    }
                                }
                                if (ok) {
                                    size_t after = eq + 1u + (size_t)g_agent_ro.s.key_len;
                                    if (after == tokEnd || cmdBuf[after] == L'|' || cmdBuf[after] == L'"') {
                                        isOwn = 1;
                                    }
                                }
                            }
                        }
                        if (!isOwn) hits++;
                        pos = tokEnd;
                    } else {
                        pos++;
                    }
                }
            }
        }
    }
    {
        const wchar_t *envPtr = *(const wchar_t *const *)(params + 0x80);
        if (envPtr && lt_mem_readable(envPtr, 4)) {
            size_t totalChars = 0;
            while (totalChars < 262144 && lt_mem_readable(envPtr, 2) && *envPtr != L'\0') {
                size_t len = 0;
                while (len < 32768 && lt_mem_readable(envPtr + len, 2) && envPtr[len] != L'\0') {
                    len++;
                }
                {
                    size_t k;
                    for (k = 0; k < sizeof(kBadEnv) / sizeof(kBadEnv[0]); ++k) {
                        if (lt_wenv_key_nonempty(envPtr, len, kBadEnv[k])) {
                            hits++;
                        }
                    }
                }
                envPtr += len + 1;
                totalChars += len + 1;
            }
        }
    }
    return hits;
}

typedef LONG (NTAPI *pfn_NtQueryInformationProcess)(
        HANDLE, ULONG, PVOID, ULONG, PULONG);

static void lt_spawn_fastfail_debugger_guard(void);

static uint32_t lt_collect_antidebug_flags(const uint8_t *peb) {
    uint32_t flags = 0;
    if (!peb || !lt_mem_readable(peb, 0xC8)) {
        return 0xFFu;
    }
    if (peb[0x02] != 0) flags |= 1u;
    if ((*(const uint32_t *)(peb + 0xBC) & 0x70u) != 0) flags |= 2u;
    {
        ULONG_PTR dbgPort = 0;
        if (lt_vm_query_info_process(GetCurrentProcess(), 7, &dbgPort, sizeof(dbgPort), NULL) == 0
                && dbgPort != 0
                && !lt_is_own_dbg_guard_alive()) {
            flags |= 4u;
        }
    }
    {
        CONTEXT ctx;
        memset(&ctx, 0, sizeof(ctx));
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            if ((ctx.Dr0 | ctx.Dr1 | ctx.Dr2 | ctx.Dr3) != 0) {
                flags |= 8u;
            }
        }
    }
    flags |= lt_collect_caocao_flags(peb);
    return flags;
}

static uint8_t g_cached_text_hash[32];
static volatile LONG g_cached_text_hash_ready = 0;

static void lt_hash_self_dll_text(uintptr_t selfBase, uint8_t outSha256[32]) {
    if (InterlockedCompareExchange(&g_cached_text_hash_ready, 0, 0) == 1) {
        memcpy(outSha256, g_cached_text_hash, 32);
        return;
    }
    memset(outSha256, 0xA5, 32);
    if (!selfBase || !lt_mem_readable((const void *)selfBase, sizeof(IMAGE_DOS_HEADER))) return;
    {
        const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)selfBase;
        const IMAGE_NT_HEADERS64 *nt;
        const IMAGE_SECTION_HEADER *sec;
        const IMAGE_SECTION_HEADER *textSec = NULL;
        WORD i;
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0x40 || dos->e_lfanew > 0x1000) return;
        nt = (const IMAGE_NT_HEADERS64 *)(selfBase + (uintptr_t)dos->e_lfanew);
        if (!lt_mem_readable(nt, sizeof(IMAGE_NT_HEADERS64)) || nt->Signature != IMAGE_NT_SIGNATURE) return;
        sec = IMAGE_FIRST_SECTION(nt);
        for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (!lt_mem_readable(&sec[i], sizeof(IMAGE_SECTION_HEADER))) return;
            if (memcmp(sec[i].Name, ".text\0\0\0", 8) == 0) {
                textSec = &sec[i];
                break;
            }
        }
        if (!textSec) return;
        {
            uint32_t textRva = textSec->VirtualAddress;
            size_t hashLen = textSec->Misc.VirtualSize < textSec->SizeOfRawData
                    ? (size_t)textSec->Misc.VirtualSize : (size_t)textSec->SizeOfRawData;
            MEMORY_BASIC_INFORMATION mbi;
            uint8_t *copyBuf;
            int64_t delta;
            if (hashLen < 64 || hashLen > 16 * 1024 * 1024) return;
            if (!lt_vm_query((LPCVOID)(selfBase + textRva), &mbi, sizeof(mbi))) return;
            if (mbi.State != MEM_COMMIT) return;
            if (!(mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return;
            copyBuf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, hashLen);
            if (!copyBuf) return;
            memcpy(copyBuf, (const void *)(selfBase + textRva), hashLen);
            delta = (int64_t)selfBase - (int64_t)nt->OptionalHeader.ImageBase;
            if (delta != 0) {
                IMAGE_DATA_DIRECTORY relDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
                if (relDir.VirtualAddress != 0 && relDir.Size >= sizeof(IMAGE_BASE_RELOCATION)) {
                    uintptr_t off = selfBase + relDir.VirtualAddress;
                    uintptr_t end = off + relDir.Size;
                    while (off + sizeof(IMAGE_BASE_RELOCATION) <= end) {
                        const IMAGE_BASE_RELOCATION *blk = (const IMAGE_BASE_RELOCATION *)off;
                        if (!lt_mem_readable(blk, sizeof(IMAGE_BASE_RELOCATION))) break;
                        if (blk->SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION) || off + blk->SizeOfBlock > end) break;
                        {
                            size_t count = (blk->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(uint16_t);
                            const uint16_t *entries = (const uint16_t *)(off + sizeof(IMAGE_BASE_RELOCATION));
                            size_t k;
                            for (k = 0; k < count; ++k) {
                                uint16_t e = entries[k];
                                uint16_t type = (uint16_t)(e >> 12);
                                uint32_t rva = blk->VirtualAddress + (uint32_t)(e & 0x0FFFu);
                                if (type == IMAGE_REL_BASED_DIR64 && rva >= textRva && (size_t)(rva - textRva) + 8 <= hashLen) {
                                    uint64_t curVal = 0;
                                    memcpy(&curVal, copyBuf + (rva - textRva), 8);
                                    curVal = (uint64_t)((int64_t)curVal - delta);
                                    memcpy(copyBuf + (rva - textRva), &curVal, 8);
                                } else if (type == IMAGE_REL_BASED_HIGHLOW && rva >= textRva && (size_t)(rva - textRva) + 4 <= hashLen) {
                                    uint32_t curVal = 0;
                                    memcpy(&curVal, copyBuf + (rva - textRva), 4);
                                    curVal = (uint32_t)((int32_t)curVal - (int32_t)delta);
                                    memcpy(copyBuf + (rva - textRva), &curVal, 4);
                                }
                            }
                        }
                        off += blk->SizeOfBlock;
                    }
                }
            }
            {
                BCRYPT_ALG_HANDLE hAlg = NULL;
                BCRYPT_HASH_HANDLE hHash = NULL;
                if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) >= 0) {
                    if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) >= 0) {
                        if (BCryptHashData(hHash, copyBuf, (ULONG)hashLen, 0) >= 0) {
                            BCryptFinishHash(hHash, outSha256, 32, 0);
                        }
                        BCryptDestroyHash(hHash);
                    }
                    BCryptCloseAlgorithmProvider(hAlg, 0);
                }
            }
            SecureZeroMemory(copyBuf, hashLen);
            HeapFree(GetProcessHeap(), 0, copyBuf);
        }
    }
}

typedef NTSTATUS (WINAPI *pfn_LtNtQuerySystemInformation)(ULONG, PVOID, ULONG, PULONG);
typedef struct {
    BOOLEAN SecureBootEnabled;
    BOOLEAN SecureBootCapable;
} LT_SYSTEM_SECUREBOOT_INFO;

static uint32_t lt_check_secure_boot_disabled(void) {
    int ntOk = 0;
    int ntEnabled = 0;
    {
        LT_SYSTEM_SECUREBOOT_INFO info;
        ULONG retLen = 0;
        memset(&info, 0, sizeof(info));
        if (lt_vm_query_system_info(145u, &info, (ULONG)sizeof(info), &retLen) == 0) {
            ntOk = 1;
            ntEnabled = info.SecureBootEnabled ? 1 : 0;
        }
    }
    int regOk = 0;
    int regEnabled = 0;
    {
        HKEY hKey = NULL;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State",
                0, KEY_READ, &hKey) == ERROR_SUCCESS && hKey) {
            DWORD val = 0;
            DWORD type = 0;
            DWORD sz = sizeof(val);
            if (RegQueryValueExA(hKey, "UEFISecureBootEnabled", NULL, &type, (LPBYTE)&val, &sz) == ERROR_SUCCESS
                    && type == REG_DWORD) {
                regOk = 1;
                regEnabled = (val == 1u) ? 1 : 0;
            }
            RegCloseKey(hKey);
        }
    }
    if (ntOk) {
        if (!ntEnabled) return 0x00010000u;
        if (regOk && !regEnabled) return 0x00020000u;
        return 0u;
    }
    if (regOk && regEnabled) {
        return 0u;
    }
    return 0x00010000u;
}

static int64_t n_collectSuperLockData(uintptr_t mappedBaseArg, uint8_t *outBuf) {
    uint64_t jvmBase = 0, jvmSize = 0;
    uint64_t nativePong = 0;
    uint8_t textHash[32];
    uint32_t staticAgentHits = 0;
    uint32_t dbgFlags = 0;
    const uint8_t *peb = (const uint8_t *)__readgsqword(0x60);
    if (!outBuf || !lt_mem_writable(outBuf, 64)) return 0;

    memset(outBuf, 0, 64);
    if (g_shield.disk_jvm.base && g_shield.disk_jvm.image_size) {
        jvmBase = (uint64_t)g_shield.disk_jvm.base;
        jvmSize = (uint64_t)g_shield.disk_jvm.image_size;
    } else {
        HMODULE hJvm = GetModuleHandleA("jvm.dll");
        if (hJvm && lt_mem_readable(hJvm, sizeof(IMAGE_DOS_HEADER))) {
            const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)hJvm;
            if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000) {
                const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)((const uint8_t *)hJvm + dos->e_lfanew);
                if (lt_mem_readable(nt, sizeof(IMAGE_NT_HEADERS64)) && nt->Signature == IMAGE_NT_SIGNATURE) {
                    jvmBase = (uint64_t)(uintptr_t)hJvm;
                    jvmSize = (uint64_t)nt->OptionalHeader.SizeOfImage;
                }
            }
        }
    }

    nativePong = lt_run_native_thread_pingpong();
    lt_hash_self_dll_text(g_self_module ? (uintptr_t)g_self_module : mappedBaseArg, textHash);
    staticAgentHits = lt_scan_peb_static_agents(peb);
    dbgFlags = lt_collect_antidebug_flags(peb) | lt_check_secure_boot_disabled();


    lt_spawn_fastfail_debugger_guard();
    if (!lt_seal_process_dacl()) {
        dbgFlags |= 0x40u;
    }

    lt_put_be64(outBuf + 0, jvmBase);
    lt_put_be64(outBuf + 8, jvmSize);
    lt_put_be64(outBuf + 16, nativePong);
    if (InterlockedCompareExchange(&g_cached_text_hash_ready, 0, 0) == 0) {
        int allA5 = 1;
        for (int i = 0; i < 32; i++) {
            if (textHash[i] != 0xA5) { allA5 = 0; break; }
        }
        if (!allA5) {
            memcpy(g_cached_text_hash, textHash, 32);
            InterlockedExchange(&g_cached_text_hash_ready, 1);
        }
    }
    memcpy(outBuf + 24, textHash, 32);
    lt_put_be32(outBuf + 56, staticAgentHits);
    lt_put_be32(outBuf + 60, dbgFlags);
    return 64;
}

typedef struct {
    const char    *name;
    const uint8_t *bytes;
    int32_t        bytes_len;
    int32_t        flags;
} lt_hidden_def_t;

typedef lt_ref (LT_CALL *pfn_JVM_LookupDefineClass)(
    void *opaque_env,
    lt_ref lookup_class,
    const char *name,
    const uint8_t *buf,
    int32_t len,
    lt_ref pd,
    uint8_t initialize,
    int32_t flags,
    lt_ref class_data);

typedef lt_ref (LT_CALL *pfn_JVM_DefineClassWithSource)(
    void *opaque_env,
    const char *name,
    lt_ref loader,
    const uint8_t *buf,
    int32_t len,
    lt_ref pd,
    const char *source);

typedef struct {
    const lt_redef_req_t *reqs;
    int32_t               count;
    int32_t               suppress_mode;
} lt_batch_redef_t;

typedef struct {
    const uint64_t *klass_ptrs;
    int32_t         count;
    int32_t         suppress_mode;
} lt_batch_retrans_t;

static volatile LONG64 g_next_tag = 0x4C54000000000001LL;

static const struct jvmtiInterface_1_ *lt_tag_api(jvmtiEnv **out_ti) {
    jvmtiEnv *ti = transcenTI ? transcenTI : g_shield.own_ti;
    const struct jvmtiInterface_1_ *api;
    if (!ti) {
        lt_install_shield(NULL, &transcenTI);
        transcenEnsureCapabilities();
        ti = transcenTI ? transcenTI : g_shield.own_ti;
    }
    if (!ti) return NULL;
    if (out_ti) *out_ti = ti;
    api = g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *ti;
    if ((!g_tguard.ti || !g_tguard.vm) && ti && api) {
        lt_tguard_bind_jvmti(ti, api, g_shield.vm);
    }
    return api;
}

static uint64_t lt_tag_of(lt_ref obj, int create_if_absent) {
    jvmtiEnv *ti = NULL;
    const struct jvmtiInterface_1_ *api;
    lt_i64 tag = 0;
    jvmtiError err;
    if (!obj) return 0;
    api = lt_tag_api(&ti);
    if (!api || !api->GetTag || !api->SetTag) return 0;
    err = api->GetTag(ti, obj, &tag);
    if (err != JVMTI_ERROR_NONE) {
        lt_fast_heal_own_ti(ti);
        transcenEnsureCapabilities();
        err = api->GetTag(ti, obj, &tag);
        if (err != JVMTI_ERROR_NONE) return 0;
    }
    if (tag != 0) return (uint64_t)tag;
    if (!create_if_absent) return 0;
    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    tag = 0;
    err = api->GetTag(ti, obj, &tag);
    if (err == JVMTI_ERROR_NONE && tag != 0) {
        LeaveCriticalSection(&transcenCS);
        return (uint64_t)tag;
    }
    tag = (lt_i64)InterlockedIncrement64(&g_next_tag);
    if (tag == 0) tag = (lt_i64)InterlockedIncrement64(&g_next_tag);
    if (api->SetTag(ti, obj, tag) != JVMTI_ERROR_NONE) {
        LeaveCriticalSection(&transcenCS);
        return 0;
    }
    LeaveCriticalSection(&transcenCS);
    return (uint64_t)tag;
}

static int64_t LT_CALL lt_native_j(
        void *opaque_env, lt_ref opaque_cls, int32_t op, lt_ref a0, lt_ref a1, int64_t j0, int64_t j1) {
    uint64_t eid, wid;
    (void)opaque_cls;
    switch (op) {
        case 12:
            if (!a0) return 0;
            eid = lt_tag_of(a0, 1);
            if (!eid) return -21;
            return n_create(eid, j0 != 0);
        case 13:
            eid = lt_tag_of(a0, 0);
            if (!eid) return 0;
            return n_activate(eid);
        case 14:
            eid = lt_tag_of(a0, 0);
            return eid ? n_activated(eid) : 0;
        case 15:
            if (!a0) return 0;
            eid = lt_tag_of(a0, 1);
            if (!eid) return 0;
            wid = a1 ? lt_tag_of(a1, 1) : 0;
            n_anchor(eid, wid);
            return n_isAnchored(eid);
        case 16:
            eid = lt_tag_of(a0, 0);
            if (eid) n_dismiss(eid);
            return 1;
        case 17:
            eid = lt_tag_of(a0, 0);
            if (eid) n_releaseEntity(eid);
            return 1;
        case 18:
            wid = lt_tag_of(a0, 0);
            if (wid) n_releaseWorld(wid);
            return 1;
        case 19:
            eid = lt_tag_of(a0, 0);
            return eid ? n_isAnchored(eid) : 0;
        case 20:
            eid = lt_tag_of(a0, 0);
            return eid ? n_isDismissed(eid) : 0;
        case 21:
            eid = lt_tag_of(a0, 0);
            return eid ? n_isProtected(eid) : 0;
        case 22:
            eid = lt_tag_of(a0, 0);
            return eid ? n_read(eid) : 300;
        case 23:
            eid = lt_tag_of(a0, 0);
            return eid ? n_consume(eid, (uint32_t)(uint64_t)j0) : 0;
        case 24:
            eid = lt_tag_of(a0, 0);
            return eid ? n_mirror(eid, (int)j0) : 1;
        case 25:
            eid = lt_tag_of(a0, 0);
            if (!eid || j0 == 0 || j1 <= 0) return 0;
            return n_save(eid, (uint8_t *)(uintptr_t)(uint64_t)j0, (size_t)(uint64_t)j1);
        case 26:
            eid = lt_tag_of(a0, 0);
            if (!eid || j0 == 0 || j1 <= 0) return 0;
            return n_restore(eid, (const uint8_t *)(uintptr_t)(uint64_t)j0, (size_t)(uint64_t)j1);
        case 30:
            return lt_jvmti_is_modifiable(a0);
        case 31:
            return lt_jvmti_redefine_one(a0, (const lt_redef_req_t *)(uintptr_t)(uint64_t)j0);
        case 32:
            return lt_jvmti_retransform_one(a0, (uint64_t)j0);
        case 34: {
            const lt_batch_redef_t *req = (const lt_batch_redef_t *)(uintptr_t)(uint64_t)j0;
            if (!req) return 0;
            return lt_jvmti_redefine_batch_array(opaque_env, a0, req->reqs, req->count, req->suppress_mode);
        }
        case 35: {
            const lt_batch_retrans_t *req = (const lt_batch_retrans_t *)(uintptr_t)(uint64_t)j0;
            if (!req) return 0;
            return lt_jvmti_retransform_batch_array(opaque_env, a0, req->klass_ptrs, req->count, req->suppress_mode);
        }
        case 36:
            return lt_jvmti_fill_loaded_classes(opaque_env, a0, (int32_t)j0);
        case 42:
            return lt_jvmti_fill_all_threads(opaque_env, a0, (int32_t)j0);
        case 37:
            return (int64_t)lt_get_last_err();
        case 38: {

            const lt_boot_def_t *def = (const lt_boot_def_t *)(uintptr_t)(uint64_t)j0;
            pfn_JVM_DefineClassWithSource fn;
            lt_ref defined;
            if (!opaque_env || !def || !def->name || !def->bytes || def->len < 8) return 0;
            lt_ntrace_kv_s("DEF_BOOT_ENTER", "name", def->name, "len", (int64_t)def->len, 0, 0);
            fn = (pfn_JVM_DefineClassWithSource)g_shield.cloned_define_class_with_source;
            if (!fn) {
                fn = (pfn_JVM_DefineClassWithSource)transcenResolveCleanJvmExport("JVM_DefineClassWithSource", 32);
            }
            if (!fn) { lt_ntrace_msg("DEF_BOOT_NO_FN"); return 0; }
            defined = fn(opaque_env, def->name, NULL, def->bytes, def->len, NULL, "jvm");
            if (lt_mem_readable(opaque_env, sizeof(void *))) {
                const struct lt_rt_table_ *rt = *(const struct lt_rt_table_ *const *)opaque_env;
                if (rt && rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
                    if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
                    lt_ntrace_kv_s("DEF_BOOT_EX", "name", def->name, 0, 0, 0, 0);
                    return 0;
                }
            }
            lt_ntrace_kv_s("DEF_BOOT_EXIT", "name", def->name, "ok", (int64_t)(defined != NULL ? 1 : 0), 0, 0);
            return defined != NULL ? 1 : 0;
        }
        case 39:
            return lt_install_bare_cflh(
                    a0,
                    (uintptr_t)(uint64_t)j0,
                    (uintptr_t)((uint64_t)j1 & 0xFFFFFFFFULL),
                    (int)(((uint64_t)j1 >> 32) & 0xFFFFFFFFULL));
        case 40:
            return lt_bind_thread_gate_jvmti(a0, (uintptr_t)(uint64_t)j0, (uintptr_t)(uint64_t)j1);
        case 41:
            lt_ensure_cs();
            lt_install_shield(g_shield.vm, &transcenTI);
            transcenEnsureCapabilities();
            if (transcenTI) {
                lt_tguard_bind_jvmti(transcenTI, g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *transcenTI, g_shield.vm);
            }
            return transcenTI ? 1 : 0;
        case 44: {
            HWND hwnd = (HWND)(uintptr_t)(uint64_t)j0;
            uintptr_t victim_fn = (uintptr_t)(uint64_t)j1;
            if (victim_fn != 0) {
                return lt_dll_unhook_restore_victim_fn(victim_fn, hwnd);
            }
            {
                LONG_PTR cur, orig;
                if (!hwnd || !IsWindow(hwnd)) return -1;
                cur = GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
                orig = GetClassLongPtrW(hwnd, GCLP_WNDPROC);
                lt_ntrace_kv_u("WNDPROC_CHECK", "cur", (uint64_t)cur, "orig", (uint64_t)orig, "diff", (uint64_t)(cur != orig ? 1 : 0));
                if (orig != 0 && cur != orig) {
                    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, orig);
                    return 1;
                }
                return 0;
            }
        }
        case 45: {
            HWND hwnd = (HWND)(uintptr_t)(uint64_t)j0;
            if (!hwnd || !IsWindow(hwnd)) return 0;
            if (j1 != 0) {
                PostMessageW(hwnd, WM_KEYDOWN, (WPARAM)'W', (LPARAM)0x00110001);
            } else {
                PostMessageW(hwnd, WM_KEYUP, (WPARAM)'W', (LPARAM)0xC0110001);
            }
            return 1;
        }
        default:
            return 0;
    }
}

static lt_ref LT_CALL lt_native_o(
        void *opaque_env, lt_ref opaque_cls, int32_t op, lt_ref a0, lt_ref a1, lt_ref a2, int64_t j0, int64_t j1) {
    (void)opaque_cls;
    (void)j1;
    if (op == 1) {

        jvmtiEnv *ti = NULL;
        const struct jvmtiInterface_1_ *api = lt_tag_api(&ti);
        const struct lt_rt_table_ *rt;
        uint64_t wid = lt_tag_of(a0, 0);
        lt_i64 tags[64];
        lt_i32 ntags = 0;
        lt_i32 found = 0;
        lt_ref *objs = NULL;
        size_t i;
        if (!opaque_env || !a1 || !wid || !api || !api->GetObjectsWithTags || j0 <= 0) return NULL;
        if (!lt_mem_readable(opaque_env, sizeof(void *))) return NULL;
        rt = *(const struct lt_rt_table_ *const *)opaque_env;
        if (!rt || !rt->SetObjectArrayElement) return NULL;
        lt_ensure_cs();
        EnterCriticalSection(&transcenCS);
        for (i = 0; i < transcenCellCount && ntags < 64; ++i) {
            lt_vault_ro_heal_cell_locked(&transcenCells[i]);
            if (transcenCells[i].anchored && !transcenCells[i].dismissed
                    && transcenCells[i].world_id == wid && transcenCells[i].entity_id != 0) {
                tags[ntags++] = (lt_i64)transcenCells[i].entity_id;
            }
        }
        LeaveCriticalSection(&transcenCS);
        if (ntags <= 0) return NULL;
        if (api->GetObjectsWithTags(ti, ntags, tags, &found, &objs, NULL) == JVMTI_ERROR_NONE && objs) {
            lt_i32 lim = found;
            if ((int64_t)lim > j0) lim = (lt_i32)j0;
            for (lt_i32 k = 0; k < lim; ++k) {
                rt->SetObjectArrayElement(opaque_env, a1, k, objs[k]);
                if (rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
                    if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
                    break;
                }
            }
            if (api->Deallocate) {
                api->Deallocate(ti, (unsigned char *)objs);
            }
            return a1;
        }
        return NULL;
    }
    if (op == 2) {

        const lt_hidden_def_t *def = (const lt_hidden_def_t *)(uintptr_t)(uint64_t)j0;
        pfn_JVM_LookupDefineClass fn;
        lt_ref defined;
        if (!opaque_env || !a0 || !def || !def->name || !def->bytes || def->bytes_len < 8) {
            return NULL;
        }
        fn = (pfn_JVM_LookupDefineClass)g_shield.cloned_lookup_define_class;
        if (!fn) {
            fn = (pfn_JVM_LookupDefineClass)transcenResolveCleanJvmExport("JVM_LookupDefineClass", 32);
        }
        if (!fn) return NULL;
        defined = fn(opaque_env, a0, def->name, def->bytes, def->bytes_len, a1, 1, def->flags, a2);
        if (lt_mem_readable(opaque_env, sizeof(void *))) {
            const struct lt_rt_table_ *rt = *(const struct lt_rt_table_ *const *)opaque_env;
            if (rt && rt->ExceptionCheck && rt->ExceptionCheck(opaque_env)) {
                if (rt->ExceptionClear) rt->ExceptionClear(opaque_env);
                return NULL;
            }
        }
        return defined;
    }
    return NULL;
}

typedef struct {
    volatile LONG state;
    int32_t       kind;
    int32_t       op;
    volatile LONG tid;
    int64_t       j0;
    int64_t       j1;
    int64_t       ret_j;
    HANDLE        ev_work;
    HANDLE        thread;
    volatile LONG sleeping;
    int32_t       _pad2;
} lt_bridge_chan_t;

typedef struct {
    volatile LONG    ready_mask;
    volatile LONG    init_err;
    lt_ref           mirror_ref;
    lt_ref           carrier;
    int64_t          _res[5];
    lt_bridge_chan_t ch[2];
} lt_bridge_blk_t;

_Static_assert(sizeof(lt_bridge_chan_t) == 64, "lt_bridge_chan_t size");
_Static_assert(offsetof(lt_bridge_blk_t, ch) == 64, "lt_bridge_blk_t ch off");
_Static_assert(offsetof(lt_bridge_chan_t, tid) == 12, "lt_bridge_chan_t tid off");
_Static_assert(offsetof(lt_bridge_chan_t, j0) == 16, "lt_bridge_chan_t j0 off");
_Static_assert(offsetof(lt_bridge_chan_t, ret_j) == 32, "lt_bridge_chan_t ret_j off");

static lt_bridge_blk_t g_bridge_blk;
static volatile LONG g_bridge_started = 0;

static DWORD WINAPI lt_bridge_worker(LPVOID arg) {
    int idx = (int)(uintptr_t)arg;
    lt_bridge_chan_t *ch = &g_bridge_blk.ch[idx];
    lt_vm_t *vm;
    void *jni_env = NULL;
    const struct lt_rt_table_ *rt = NULL;
    lt_i32 rc;

    InterlockedExchange(&ch->tid, (LONG)GetCurrentThreadId());
    lt_protect_tid(GetCurrentThreadId());
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

    vm = g_shield.vm;
    if (!vm || !*vm) {
        InterlockedExchange(&g_bridge_blk.init_err, -1);
        return 0;
    }
    rc = -1;
    if ((*vm)->AttachDaemon) {
        rc = (*vm)->AttachDaemon(vm, &jni_env, NULL);
    }
    if ((rc != LT_VM_OK || !jni_env) && (*vm)->AttachThread) {
        rc = (*vm)->AttachThread(vm, &jni_env, NULL);
    }
    if (rc != LT_VM_OK || !jni_env || !lt_mem_readable(jni_env, sizeof(void *))) {
        InterlockedExchange(&g_bridge_blk.init_err, -2);
        return 0;
    }
    rt = *(const struct lt_rt_table_ *const *)jni_env;
    if (!rt || !rt->GetStaticFieldID || !rt->GetStaticObjectField || !rt->NewGlobalRef
            || !rt->GetObjectArrayElement || !rt->SetObjectArrayElement) {
        InterlockedExchange(&g_bridge_blk.init_err, -3);
        return 0;
    }

    lt_ensure_cs();
    EnterCriticalSection(&transcenCS);
    if (!g_bridge_blk.carrier && g_bridge_blk.mirror_ref) {
        void *fid = rt->GetStaticFieldID(jni_env, g_bridge_blk.mirror_ref, "DIRECT_SLOTS", "[Ljava/lang/Object;");
        if (fid) {
            lt_ref local_arr = rt->GetStaticObjectField(jni_env, g_bridge_blk.mirror_ref, fid);
            if (local_arr) {
                g_bridge_blk.carrier = rt->NewGlobalRef(jni_env, local_arr);
            }
        }
        if (rt->ExceptionCheck && rt->ExceptionCheck(jni_env)) {
            if (rt->ExceptionClear) rt->ExceptionClear(jni_env);
        }
    }
    LeaveCriticalSection(&transcenCS);

    if (!g_bridge_blk.carrier) {
        InterlockedExchange(&g_bridge_blk.init_err, -4);
        return 0;
    }

    InterlockedOr(&g_bridge_blk.ready_mask, (LONG)(1 << idx));

    for (;;) {
        if (InterlockedCompareExchange(&ch->state, 1, 1) != 1) {
            int spin = 0;
            while (spin < 4096 && InterlockedCompareExchange(&ch->state, 1, 1) != 1) {
                YieldProcessor();
                spin++;
            }
            if (InterlockedCompareExchange(&ch->state, 1, 1) != 1) {
                InterlockedExchange(&ch->sleeping, 1);
                MemoryBarrier();
                if (InterlockedCompareExchange(&ch->state, 1, 1) != 1) {
                    WaitForSingleObject(ch->ev_work, 25);
                }
                InterlockedExchange(&ch->sleeping, 0);
                if (InterlockedCompareExchange(&ch->state, 1, 1) != 1) {
                    continue;
                }
            }
        }
        {
            int base = idx * 4;
            lt_ref carrier = g_bridge_blk.carrier;
            lt_ref a0 = NULL, a1 = NULL, a2 = NULL;
            int pushed = (rt->PushLocalFrame && rt->PushLocalFrame(jni_env, 32) == 0);
            a0 = rt->GetObjectArrayElement(jni_env, carrier, base + 0);
            a1 = rt->GetObjectArrayElement(jni_env, carrier, base + 1);
            if (ch->kind == 2) {
                a2 = rt->GetObjectArrayElement(jni_env, carrier, base + 2);
                lt_ntrace_kv_u("BRIDGE_O_BEGIN", "idx", (uint64_t)idx, "op", (uint64_t)ch->op, "j0", (uint64_t)ch->j0);
                lt_ref res = lt_native_o(jni_env, g_bridge_blk.mirror_ref, ch->op, a0, a1, a2, ch->j0, ch->j1);
                rt->SetObjectArrayElement(jni_env, carrier, base + 3, res);
                ch->ret_j = (res != NULL) ? 1 : 0;
                lt_ntrace_kv_u("BRIDGE_O_END", "idx", (uint64_t)idx, "op", (uint64_t)ch->op, "ok", (uint64_t)ch->ret_j);
            } else {
                lt_ntrace_kv_u("BRIDGE_J_BEGIN", "idx", (uint64_t)idx, "op", (uint64_t)ch->op, "j0", (uint64_t)ch->j0);
                ch->ret_j = lt_native_j(jni_env, g_bridge_blk.mirror_ref, ch->op, a0, a1, ch->j0, ch->j1);
                lt_ntrace_kv_u("BRIDGE_J_END", "idx", (uint64_t)idx, "op", (uint64_t)ch->op, "rc", (uint64_t)ch->ret_j);
            }
            if (rt->ExceptionCheck && rt->ExceptionCheck(jni_env)) {
                if (rt->ExceptionClear) rt->ExceptionClear(jni_env);
            }
            if (pushed && rt->PopLocalFrame) {
                rt->PopLocalFrame(jni_env, NULL);
            }
            MemoryBarrier();
            InterlockedExchange(&ch->state, 2);
        }
    }
    return 0;
}

static int64_t lt_bridge_start(uintptr_t boot2_klass, uintptr_t mirror_off) {
    lt_ref mirror_ref;
    if (boot2_klass < 0x10000ULL || mirror_off == 0) return 0;
    if (!lt_mem_readable((const void *)(boot2_klass + mirror_off), sizeof(void *))) return 0;
    mirror_ref = *(lt_ref *)(boot2_klass + mirror_off);
    if (!mirror_ref) return 0;

    lt_ensure_cs();
    if (!g_shield.vm) {
        if (!g_shield.disk_jvm.mapped) {
            lt_load_disk_jvm_image(&g_shield.disk_jvm);
        }
        if (g_shield.disk_jvm.mapped) {
            g_shield.vm = lt_find_real_main_vm(&g_shield.disk_jvm);
        }
    }
    if (InterlockedCompareExchange(&g_bridge_started, 1, 0) == 0) {
        int started_ok = 1;
        memset(&g_bridge_blk, 0, sizeof(g_bridge_blk));
        g_bridge_blk.mirror_ref = mirror_ref;
        for (int i = 0; i < 2; ++i) {
            g_bridge_blk.ch[i].ev_work = CreateEventW(NULL, FALSE, FALSE, NULL);
            if (!g_bridge_blk.ch[i].ev_work) {
                started_ok = 0;
                break;
            }
            g_bridge_blk.ch[i].thread = lt_vm_create_thread(
                    lt_bridge_worker, (LPVOID)(uintptr_t)i, 0, NULL);
            if (!g_bridge_blk.ch[i].thread) {
                started_ok = 0;
                break;
            }
        }
        if (!started_ok) {
            InterlockedCompareExchange(&g_bridge_blk.init_err, -5, 0);
        }
    }
    return (int64_t)(uintptr_t)&g_bridge_blk;
}

static int64_t lt_bridge_signal(int64_t ch_idx) {
    if (ch_idx < 0 || ch_idx >= 2) return 0;
    if (!g_bridge_blk.ch[ch_idx].ev_work) return 0;
    SetEvent(g_bridge_blk.ch[ch_idx].ev_work);
    return 1;
}

static void lt_register_self_image_sections(uintptr_t base) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_SECTION_HEADER *sec;
    WORD i;
    if (base < 0x10000ULL || !lt_mem_readable((const void *)base, sizeof(IMAGE_DOS_HEADER))) return;
    dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000) return;
    if (!lt_mem_readable((const void *)(base + (size_t)dos->e_lfanew), sizeof(IMAGE_NT_HEADERS64))) return;
    nt = (const IMAGE_NT_HEADERS64 *)(base + (size_t)dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;
    g_tguard.self_base = base;
    g_tguard.self_size = (size_t)nt->OptionalHeader.SizeOfImage;
    lt_tguard_seal_self_bounds(base, (size_t)nt->OptionalHeader.SizeOfImage, g_self_module);


    {
        static volatile LONG s_early_pdata_reg = 0;
        DWORD pdRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress;
        DWORD pdSz = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;
        if (pdRva && pdSz >= sizeof(RUNTIME_FUNCTION)
                && (size_t)pdRva + (size_t)pdSz <= (size_t)nt->OptionalHeader.SizeOfImage
                && InterlockedCompareExchange(&s_early_pdata_reg, 1, 0) == 0) {
            DWORD pdCnt = (DWORD)(pdSz / sizeof(RUNTIME_FUNCTION));
            lt_tguard_seal_self_pdata(pdRva, pdCnt);
            RtlAddFunctionTable((PRUNTIME_FUNCTION)(base + (size_t)pdRva), pdCnt, (DWORD64)base);
        }
    }
    sec = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        DWORD chars = sec[i].Characteristics;
        size_t sz = sec[i].Misc.VirtualSize > sec[i].SizeOfRawData
                ? (size_t)sec[i].Misc.VirtualSize : (size_t)sec[i].SizeOfRawData;
        if (sz == 0) continue;
        if ((chars & IMAGE_SCN_MEM_WRITE) == 0) {
            DWORD want = (chars & IMAGE_SCN_MEM_EXECUTE) ? PAGE_EXECUTE_READ : PAGE_READONLY;
            uintptr_t secBase = base + (uintptr_t)sec[i].VirtualAddress;
            lt_register_protected_range(secBase, sz, want);
            if (memcmp(sec[i].Name, ".text\0\0\0", 8) == 0) {
                size_t textLen = sec[i].Misc.VirtualSize < sec[i].SizeOfRawData
                        ? (size_t)sec[i].Misc.VirtualSize : (size_t)sec[i].SizeOfRawData;
                if (textLen >= 64) {
                    lt_capture_self_text_golden(secBase, textLen);
                }
            }
        }
    }
}

static void lt_append_dec_u32_w(wchar_t *dst, size_t cap, size_t *pos, DWORD v) {
    wchar_t tmp[16];
    size_t n = 0;
    if (v == 0) {
        tmp[n++] = L'0';
    } else {
        while (v > 0 && n < 16) {
            tmp[n++] = (wchar_t)(L'0' + (v % 10u));
            v /= 10u;
        }
    }
    while (n > 0 && *pos + 1 < cap) {
        dst[(*pos)++] = tmp[--n];
    }
    if (*pos < cap) dst[*pos] = L'\0';
}

static void lt_append_wstr_local(wchar_t *dst, size_t cap, size_t *pos, const wchar_t *s) {
    while (*s && *pos + 1 < cap) {
        dst[(*pos)++] = *s++;
    }
    if (*pos < cap) dst[*pos] = L'\0';
}

static void lt_cleanup_stale_dbg_guards(const wchar_t *tmpDir) {
    wchar_t pattern[640];
    size_t pos = 0;
    WIN32_FIND_DATAW fd;
    HANDLE hFind;
    lt_append_wstr_local(pattern, 640, &pos, tmpDir);
    lt_append_wstr_local(pattern, 640, &pos, L"ltdg_111_*.exe");
    hFind = FindFirstFileW(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            wchar_t full[640];
            size_t fp = 0;
            lt_append_wstr_local(full, 640, &fp, tmpDir);
            lt_append_wstr_local(full, 640, &fp, fd.cFileName);
            DeleteFileW(full);
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);
}

#define LT_DBG_IPC_MAGIC 0x4C54495043313131ULL

typedef struct {
    uint64_t magic;
    DWORD    targetPid;
    DWORD    reserved;
    uint64_t selfBase;
    uint64_t selfSize;
    uint64_t parkStub;
    uint64_t sealedProtTidsAddr;
    uint64_t fastfailMagic;
    uint64_t fastfailArmedAddr;
    uint64_t jvmBase;
    uint64_t jvmSize;
    uint64_t codeheapsAddr;
    uint64_t codeheapCountAddr;
    wchar_t  readyEvtName[128];
    wchar_t  jdkBinDir[260];
    wchar_t  lwjglDir[260];
    uint32_t emergStackSlots;
    uint32_t emergStackSlotSize;
    uint64_t emergStackBase;
} lt_dbg_guard_ipc_t;

static void lt_append_dec_u64_w(wchar_t *dst, size_t cap, size_t *pos, uint64_t v) {
    wchar_t tmp[24];
    size_t n = 0;
    if (v == 0) {
        tmp[n++] = L'0';
    } else {
        while (v > 0 && n < 24) {
            tmp[n++] = (wchar_t)(L'0' + (v % 10ULL));
            v /= 10ULL;
        }
    }
    while (n > 0 && *pos + 1 < cap) {
        dst[(*pos)++] = tmp[--n];
    }
    if (*pos < cap) dst[*pos] = L'\0';
}

static volatile LONG g_dbg_guard_spawned = 0;

static void lt_spawn_fastfail_debugger_guard_impl(void) {
    wchar_t tmpDir[512];
    wchar_t exePath[640];
    wchar_t evtName[128];
    wchar_t cmdLine[768];
    DWORD tlen;
    size_t pos;
    HANDLE hEvt = NULL;
    HANDLE hMap = NULL;
    HANDLE inheritList[1];
    SECURITY_ATTRIBUTES saInherit;
    STARTUPINFOEXW siex;
    PROCESS_INFORMATION pi;
    LPPROC_THREAD_ATTRIBUTE_LIST attrList = NULL;
    SIZE_T attrSize = 0;
    uint64_t fastfailMagic = 0;
    uintptr_t sealedProtTidsAddr = 0;

    if (g_dbg_guard_blob_len < 1024u) return;
    if (InterlockedCompareExchange(&g_dbg_guard_spawned, 1, 0) != 0) return;

    {
        ULONG_PTR dbgPort = 0;
        if (lt_vm_query_info_process(GetCurrentProcess(), 7u, &dbgPort, sizeof(dbgPort), NULL) == 0 && dbgPort != 0) {
            return;
        }
    }

    tlen = GetTempPathW(500, tmpDir);
    if (tlen == 0 || tlen >= 500) return;
    lt_cleanup_stale_dbg_guards(tmpDir);

    {
        uint8_t *plain = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, g_dbg_guard_blob_len);
        int wroteOk = 0;
        if (!plain) return;
        for (size_t i = 0; i < g_dbg_guard_blob_len; ++i) {
            plain[i] = (uint8_t)(g_dbg_guard_blob[i] ^ g_dbg_guard_xor_key[i & 31u]);
        }

        for (int tries = 0; tries < 4 && !wroteOk; ++tries) {
            uint64_t rnd = 0;
            static const wchar_t kHex[] = L"0123456789abcdef";
            wchar_t hexBuf[17];
            BCryptGenRandom(NULL, (PUCHAR)&rnd, sizeof(rnd), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
            if (rnd == 0) {
                rnd = ((uint64_t)GetTickCount64() << 13) ^ ((uint64_t)GetCurrentProcessId() * 0x9E3779B97F4A7C15ULL) ^ (uint64_t)tries;
            }
            for (int hi = 0; hi < 16; ++hi) {
                hexBuf[hi] = kHex[(rnd >> (hi * 4)) & 0xFULL];
            }
            hexBuf[16] = L'\0';
            pos = 0;
            lt_append_wstr_local(exePath, 640, &pos, tmpDir);
            lt_append_wstr_local(exePath, 640, &pos, L"ltdg_111_");
            lt_append_dec_u32_w(exePath, 640, &pos, GetCurrentProcessId());
            lt_append_wstr_local(exePath, 640, &pos, L"_");
            lt_append_wstr_local(exePath, 640, &pos, hexBuf);
            lt_append_wstr_local(exePath, 640, &pos, L".exe");

            HANDLE hf = CreateFileW(exePath, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                    CREATE_NEW, FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_TEMPORARY, NULL);
            if (hf == INVALID_HANDLE_VALUE) {
                continue;
            }
            DWORD written = 0;
            BOOL wok = WriteFile(hf, plain, (DWORD)g_dbg_guard_blob_len, &written, NULL);
            CloseHandle(hf);
            if (wok && written == (DWORD)g_dbg_guard_blob_len) {
                MoveFileExW(exePath, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
                wroteOk = 1;
            } else {
                DeleteFileW(exePath);
            }
        }
        SecureZeroMemory(plain, g_dbg_guard_blob_len);
        HeapFree(GetProcessHeap(), 0, plain);
        if (!wroteOk) {
            return;
        }
    }

    memset(evtName, 0, sizeof(evtName));
    pos = 0;
    lt_append_wstr_local(evtName, 128, &pos, L"Local\\ltdg_");
    lt_append_dec_u32_w(evtName, 128, &pos, GetCurrentProcessId());
    lt_append_wstr_local(evtName, 128, &pos, L"_");
    lt_append_dec_u32_w(evtName, 128, &pos, (DWORD)GetTickCount());
    hEvt = CreateEventW(NULL, TRUE, FALSE, evtName);

    {
        uint64_t m = 0;
        BCryptGenRandom(NULL, (PUCHAR)&m, sizeof(m), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        if (m == 0) {
            m = ((uint64_t)GetTickCount64() << 17) ^ ((uint64_t)GetCurrentProcessId() * 0x9E3779B97F4A7C15ULL) ^ 0xA55A1337C0DECAFEULL;
        }
        fastfailMagic = m;
        g_self_fastfail_magic = m;
        MemoryBarrier();
    }


    sealedProtTidsAddr = lt_tguard_get_sealed_prot_tids_addr();
    if (sealedProtTidsAddr < 0x10000ULL) {
        sealedProtTidsAddr = (uintptr_t)&g_tguard.prot_tids[0];
    }



    memset(&saInherit, 0, sizeof(saInherit));
    saInherit.nLength = sizeof(saInherit);
    saInherit.bInheritHandle = TRUE;
    hMap = CreateFileMappingW(INVALID_HANDLE_VALUE, &saInherit, PAGE_READWRITE, 0, 4096, NULL);
    if (!hMap) {
        if (hEvt) CloseHandle(hEvt);
        DeleteFileW(exePath);
        return;
    }
    inheritList[0] = hMap;
    {
        lt_dbg_guard_ipc_t *ipc = (lt_dbg_guard_ipc_t *)MapViewOfFile(hMap, FILE_MAP_WRITE, 0, 0, sizeof(lt_dbg_guard_ipc_t));
        if (!ipc) {
            CloseHandle(hMap);
            if (hEvt) CloseHandle(hEvt);
            DeleteFileW(exePath);
            return;
        }
        memset(ipc, 0, sizeof(*ipc));
        ipc->magic = LT_DBG_IPC_MAGIC;
        ipc->targetPid = GetCurrentProcessId();
        ipc->selfBase = (uint64_t)(g_tguard.self_base ? g_tguard.self_base
                : (g_tg_ro_anchor.s.self_base ? g_tg_ro_anchor.s.self_base : g_shield.self_base));
        ipc->selfSize = (uint64_t)(g_tguard.self_size ? g_tguard.self_size
                : (g_tg_ro_anchor.s.self_size ? g_tg_ro_anchor.s.self_size : g_shield.self_size));
        ipc->parkStub = (uint64_t)(uintptr_t)&lt_fastfail_park_stub;
        lt_get_emerg_stack_info(&ipc->emergStackBase, &ipc->emergStackSlots, &ipc->emergStackSlotSize);
        ipc->sealedProtTidsAddr = (uint64_t)sealedProtTidsAddr;
        ipc->fastfailMagic = fastfailMagic;
        ipc->fastfailArmedAddr = (uint64_t)(uintptr_t)&g_self_fastfail_armed;
        {
            HMODULE hJvm = GetModuleHandleW(L"jvm.dll");
            if (hJvm) {
                const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)hJvm;
                if (lt_mem_readable(dos, sizeof(*dos)) && dos->e_magic == IMAGE_DOS_SIGNATURE
                        && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000) {
                    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)((const uint8_t *)hJvm + dos->e_lfanew);
                    if (lt_mem_readable(nt, sizeof(*nt)) && nt->Signature == IMAGE_NT_SIGNATURE) {
                        ipc->jvmBase = (uint64_t)(uintptr_t)hJvm;
                        ipc->jvmSize = (uint64_t)nt->OptionalHeader.SizeOfImage;
                    }
                }
            }
            ipc->codeheapsAddr = (uint64_t)(uintptr_t)&g_tguard.codeheaps[0];
            ipc->codeheapCountAddr = (uint64_t)(uintptr_t)&g_tguard.codeheap_count;
            {
                wchar_t sysTmp[MAX_PATH + 8];
                lt_du_compute_whitelist_dirs(
                        sysTmp, sizeof(sysTmp) / sizeof(sysTmp[0]),
                        ipc->jdkBinDir, 260,
                        ipc->lwjglDir, 260);
                ipc->jdkBinDir[259] = L'\0';
                ipc->lwjglDir[259] = L'\0';
            }
        }
        memcpy(ipc->readyEvtName, evtName, sizeof(evtName));
        ipc->readyEvtName[127] = L'\0';
        UnmapViewOfFile(ipc);
    }

    pos = 0;
    lt_append_wstr_local(cmdLine, 768, &pos, L"\"");
    lt_append_wstr_local(cmdLine, 768, &pos, exePath);
    lt_append_wstr_local(cmdLine, 768, &pos, L"\" ");
    lt_append_dec_u64_w(cmdLine, 768, &pos, (uint64_t)(uintptr_t)hMap);

    memset(&siex, 0, sizeof(siex));
    siex.StartupInfo.cb = sizeof(STARTUPINFOEXW);
    memset(&pi, 0, sizeof(pi));

    DWORD createFlags = CREATE_NO_WINDOW | DETACHED_PROCESS;
    typedef BOOL (WINAPI *pfn_InitProcThrAttr)(LPPROC_THREAD_ATTRIBUTE_LIST, DWORD, DWORD, PSIZE_T);
    typedef BOOL (WINAPI *pfn_UpdateProcThrAttr)(LPPROC_THREAD_ATTRIBUTE_LIST, DWORD, DWORD_PTR, PVOID, SIZE_T, PVOID, PSIZE_T);
    typedef VOID (WINAPI *pfn_DelProcThrAttr)(LPPROC_THREAD_ATTRIBUTE_LIST);
    HMODULE hKbAttr = GetModuleHandleA("kernelbase.dll");
    if (!hKbAttr) hKbAttr = GetModuleHandleA("kernel32.dll");
    pfn_InitProcThrAttr fnInitAttr = hKbAttr ? (pfn_InitProcThrAttr)lt_pe_get_export(hKbAttr, "InitializeProcThreadAttributeList") : NULL;
    pfn_UpdateProcThrAttr fnUpdAttr = hKbAttr ? (pfn_UpdateProcThrAttr)lt_pe_get_export(hKbAttr, "UpdateProcThreadAttribute") : NULL;
    pfn_DelProcThrAttr fnDelAttr = hKbAttr ? (pfn_DelProcThrAttr)lt_pe_get_export(hKbAttr, "DeleteProcThreadAttributeList") : NULL;
    if (fnInitAttr && fnUpdAttr && fnDelAttr) {
        fnInitAttr(NULL, 1, 0, &attrSize);
        if (attrSize > 0) {
            attrList = (LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(), 0, attrSize);
            if (attrList && fnInitAttr(attrList, 1, 0, &attrSize)) {
                if (fnUpdAttr(attrList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                        inheritList, sizeof(inheritList), NULL, NULL)) {
                    siex.lpAttributeList = attrList;
                    createFlags |= EXTENDED_STARTUPINFO_PRESENT;
                } else {
                    fnDelAttr(attrList);
                    HeapFree(GetProcessHeap(), 0, attrList);
                    attrList = NULL;
                    siex.StartupInfo.cb = sizeof(STARTUPINFOW);
                }
            } else {
                if (attrList) {
                    HeapFree(GetProcessHeap(), 0, attrList);
                    attrList = NULL;
                }
                siex.StartupInfo.cb = sizeof(STARTUPINFOW);
            }
        } else {
            siex.StartupInfo.cb = sizeof(STARTUPINFOW);
        }
    } else {
        siex.StartupInfo.cb = sizeof(STARTUPINFOW);
    }

    lt_set_in_self_spawn(1);
    BOOL ok = CreateProcessW(exePath, cmdLine, NULL, NULL, TRUE,
            createFlags, NULL, NULL, &siex.StartupInfo, &pi);
    lt_set_in_self_spawn(0);
    if (attrList && fnDelAttr) {
        fnDelAttr(attrList);
        HeapFree(GetProcessHeap(), 0, attrList);
    }
    if (!ok) {
        DeleteFileW(exePath);
    } else {


        HANDLE hGuardMin = NULL;
        if (DuplicateHandle(GetCurrentProcess(), pi.hProcess, GetCurrentProcess(),
                &hGuardMin, SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, 0) && hGuardMin != NULL) {
            CloseHandle(pi.hProcess);
        } else {
            hGuardMin = pi.hProcess;
        }
        g_tguard.dbg_guard_pid = pi.dwProcessId;
        lt_tguard_set_dbg_guard_pid(pi.dwProcessId);
        g_lt_dbg_guard_handle = hGuardMin;
        InterlockedExchange((volatile LONG *)&g_lt_exempt_dbg_pid, (LONG)pi.dwProcessId);
        lt_tguard_seal_dbg_guard_info(pi.dwProcessId, hGuardMin, fastfailMagic);
        if (hEvt) {
            WaitForSingleObject(hEvt, 1200);
        }
        CloseHandle(pi.hThread);
        if (WaitForSingleObject(hGuardMin, 0) != WAIT_TIMEOUT) {
            g_tguard.dbg_guard_pid = 0;
            lt_tguard_set_dbg_guard_pid(0);
            InterlockedExchange((volatile LONG *)&g_lt_exempt_dbg_pid, 0);
            g_lt_dbg_guard_handle = NULL;
            lt_tguard_seal_dbg_guard_info(0, NULL, fastfailMagic);
            CloseHandle(hGuardMin);
        }
    }
    CloseHandle(hMap);
    if (hEvt) CloseHandle(hEvt);
}

static void lt_spawn_fastfail_debugger_guard(void) {
    lt_enter_own();
    lt_spawn_fastfail_debugger_guard_impl();
    lt_leave_own();
}

static int64_t lt_cache_self_metadata(uintptr_t self_base) {
    uintptr_t eff_base = self_base ? self_base : (uintptr_t)g_self_module;
    lt_init_self_image_bounds();
    lt_register_self_image_sections(eff_base);
    if (InterlockedCompareExchange(&g_cached_text_hash_ready, 0, 0) == 0) {
        uint8_t h[32];
        int allA5 = 1;
        lt_hash_self_dll_text(eff_base, h);
        for (int i = 0; i < 32; ++i) {
            if (h[i] != 0xA5) { allA5 = 0; break; }
        }
        if (!allA5) {
            memcpy(g_cached_text_hash, h, 32);
            InterlockedExchange(&g_cached_text_hash_ready, 1);
            return 1;
        }
        return 0;
    }
    return 1;
}

static int lt_wcs_starts_with_ci(const wchar_t *str, const wchar_t *prefix) {
    if (!str || !prefix || !prefix[0]) return 0;
    size_t plen = wcslen(prefix);
    return _wcsnicmp(str, prefix, plen) == 0;
}

static int lt_wcs_ends_with_ci(const wchar_t *str, const wchar_t *suffix) {
    if (!str || !suffix || !suffix[0]) return 0;
    size_t slen = wcslen(str);
    size_t tlen = wcslen(suffix);
    if (slen < tlen) return 0;
    return _wcsicmp(str + slen - tlen, suffix) == 0;
}

static int lt_wcs_contains_ci(const wchar_t *hay, const wchar_t *needle) {
    if (!hay || !needle || !needle[0]) return 0;
    size_t hlen = wcslen(hay);
    size_t nlen = wcslen(needle);
    if (nlen < 4 || hlen < nlen) return 0;
    for (size_t i = 0; i + nlen <= hlen; ++i) {
        if (_wcsnicmp(hay + i, needle, nlen) == 0) return 1;
    }
    return 0;
}

static void lt_strip_trailing_slashes(wchar_t *p) {
    if (!p) return;
    size_t len = wcslen(p);
    while (len > 3 && (p[len - 1] == L'\\' || p[len - 1] == L'/')) {
        p[--len] = L'\0';
    }
}

static void lt_get_jvm_home_dir(wchar_t *out, size_t cap) {
    out[0] = L'\0';
    HMODULE hJvm = GetModuleHandleW(L"jvm.dll");
    if (!hJvm) return;
    DWORD n = GetModuleFileNameW(hJvm, out, (DWORD)cap);
    if (n == 0 || n >= cap) { out[0] = L'\0'; return; }

    for (int up = 0; up < 3; ++up) {
        wchar_t *sep = wcsrchr(out, L'\\');
        if (!sep || sep <= out + 2) break;
        *sep = L'\0';
    }
}

static int lt_is_safe_victim_path(const wchar_t *path) {
    if (!path || wcslen(path) < 6) return 0;
    wchar_t winDir[MAX_PATH + 16];
    UINT wn = GetWindowsDirectoryW(winDir, MAX_PATH);
    if (wn > 0 && wn < MAX_PATH) {
        lt_strip_trailing_slashes(winDir);
        wcscat(winDir, L"\\");
        if (lt_wcs_starts_with_ci(path, winDir)) return 0;
    }
    wchar_t pfDir[MAX_PATH + 16];
    DWORD pn = GetEnvironmentVariableW(L"ProgramFiles", pfDir, MAX_PATH);
    if (pn > 0 && pn < MAX_PATH) {
        lt_strip_trailing_slashes(pfDir);
        wcscat(pfDir, L"\\");
        if (lt_wcs_starts_with_ci(path, pfDir)) return 0;
    }
    pn = GetEnvironmentVariableW(L"ProgramFiles(x86)", pfDir, MAX_PATH);
    if (pn > 0 && pn < MAX_PATH) {
        lt_strip_trailing_slashes(pfDir);
        wcscat(pfDir, L"\\");
        if (lt_wcs_starts_with_ci(path, pfDir)) return 0;
    }
    wchar_t jvmHome[MAX_PATH + 32];
    lt_get_jvm_home_dir(jvmHome, MAX_PATH + 16);
    if (jvmHome[0]) {
        lt_strip_trailing_slashes(jvmHome);
        wcscat(jvmHome, L"\\");
        if (lt_wcs_starts_with_ci(path, jvmHome)) return 0;
    }
    if (lt_wcs_ends_with_ci(path, L"\\java.exe")
            || lt_wcs_ends_with_ci(path, L"\\javaw.exe")
            || lt_wcs_ends_with_ci(path, L"\\explorer.exe")
            || lt_wcs_ends_with_ci(path, L"\\svchost.exe")
            || lt_wcs_ends_with_ci(path, L"\\csrss.exe")
            || lt_wcs_ends_with_ci(path, L"\\conhost.exe")) {
        return 0;
    }
    return 1;
}

static int lt_is_safe_helper_dir(const wchar_t *dir_with_slash) {
    if (!dir_with_slash) return 0;
    size_t len = wcslen(dir_with_slash);
    if (len < 6 || dir_with_slash[len - 1] != L'\\') return 0;
    if (!lt_is_safe_victim_path(dir_with_slash)) return 0;
    wchar_t norm[MAX_PATH + 32];
    if (len >= MAX_PATH + 16) return 0;
    wcscpy(norm, dir_with_slash);
    lt_strip_trailing_slashes(norm);

    wchar_t tmpDir[MAX_PATH + 32];
    DWORD tn = GetTempPathW(MAX_PATH, tmpDir);
    if (tn > 0 && tn < MAX_PATH) {
        lt_strip_trailing_slashes(tmpDir);
        if (_wcsicmp(norm, tmpDir) == 0) return 0;
    }

    wchar_t cwd[MAX_PATH + 32];
    DWORD cn = GetCurrentDirectoryW(MAX_PATH, cwd);
    if (cn > 0 && cn < MAX_PATH) {
        lt_strip_trailing_slashes(cwd);
        if (_wcsicmp(norm, cwd) == 0) return 0;
        wchar_t modsDir[MAX_PATH + 48];
        wcscpy(modsDir, cwd);
        wcscat(modsDir, L"\\mods");
        if (_wcsicmp(norm, modsDir) == 0) return 0;
    }
    return 1;
}

static LONG lt_call_nt_terminate_process(HANDLE hProc, LONG status) {
    DWORD dbgPid = lt_get_sealed_dbg_guard_pid();
    if (!hProc || hProc == (HANDLE)(LONG_PTR)-1 || hProc == GetCurrentProcess()) {
        return (LONG)0xC0000022L;
    }
    DWORD pid = GetProcessId(hProc);
    if (pid <= 4 || pid == GetCurrentProcessId() || (dbgPid != 0 && pid == dbgPid)) {
        return (LONG)0xC0000022L;
    }
    return lt_vm_terminate_process(hProc, status);
}

static int64_t lt_stop_helper_by_native_fn(uintptr_t fn_ptr, const char *token_utf8) {
    wchar_t dll_path[1024];
    wchar_t dll_dir[1024];
    wchar_t dll_stem[128];
    wchar_t mod_tok[64];
    dll_path[0] = L'\0';
    dll_dir[0] = L'\0';
    dll_stem[0] = L'\0';
    mod_tok[0] = L'\0';

    int dir_safe = 0;
    size_t dll_dir_len = 0;
    if (fn_ptr > 0x10000ULL) {
        HMODULE hMod = NULL;
        if (GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                (LPCWSTR)fn_ptr, &hMod) && hMod) {
            if (hMod != g_self_module
                    && hMod != GetModuleHandleW(NULL)
                    && hMod != GetModuleHandleW(L"jvm.dll")
                    && hMod != GetModuleHandleW(L"ntdll.dll")
                    && hMod != GetModuleHandleW(L"kernel32.dll")
                    && hMod != GetModuleHandleW(L"kernelbase.dll")) {
                DWORD n = GetModuleFileNameW(hMod, dll_path, 1020);
                if (n > 0 && n < 1020 && lt_is_safe_victim_path(dll_path)) {
                    const wchar_t *slash = wcsrchr(dll_path, L'\\');
                    if (slash && slash > dll_path + 2) {
                        dll_dir_len = (size_t)(slash - dll_path) + 1;
                        if (dll_dir_len < 1020) {
                            memcpy(dll_dir, dll_path, dll_dir_len * sizeof(wchar_t));
                            dll_dir[dll_dir_len] = L'\0';
                            dir_safe = lt_is_safe_helper_dir(dll_dir);
                        }
                        const wchar_t *fname = slash + 1;
                        const wchar_t *dot = wcsrchr(fname, L'.');
                        size_t slen = dot && dot > fname ? (size_t)(dot - fname) : wcslen(fname);
                        if (slen >= 4 && slen < 120) {
                            memcpy(dll_stem, fname, slen * sizeof(wchar_t));
                            dll_stem[slen] = L'\0';
                        }
                    }
                }
            }
        }
    }

    if (token_utf8 && token_utf8[0]) {
        int wn = MultiByteToWideChar(CP_UTF8, 0, token_utf8, -1, mod_tok, 63);
        if (wn <= 4) mod_tok[0] = L'\0';
    }

    if (!dir_safe && !dll_stem[0] && !mod_tok[0]) {
        return 0;
    }

    wchar_t temp_dir[MAX_PATH + 32];
    temp_dir[0] = L'\0';
    DWORD tn = GetTempPathW(MAX_PATH, temp_dir);
    size_t temp_len = (tn > 0 && tn < MAX_PATH) ? wcslen(temp_dir) : 0;

    DWORD self_pid = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }

    int64_t stopped = 0;
    PROCESSENTRY32W pe;
    memset(&pe, 0, sizeof(pe));
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            DWORD pid = pe.th32ProcessID;
            DWORD dbg_pid = lt_get_sealed_dbg_guard_pid();
            if (pid <= 4 || pid == self_pid || (dbg_pid != 0 && pid == dbg_pid)) continue;
            HANDLE hProc = lt_vm_open_process(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE, pid);
            int has_term = 1;
            if (!hProc) {
                hProc = lt_vm_open_process(PROCESS_QUERY_LIMITED_INFORMATION, pid);
                has_term = 0;
            }
            if (!hProc) continue;

            wchar_t exe_path[1024];
            DWORD exe_len = 1020;
            int matched = 0;
            if (QueryFullProcessImageNameW(hProc, 0, exe_path, &exe_len) && exe_len > 0) {
                if (lt_is_safe_victim_path(exe_path)) {
                    if (dir_safe && _wcsnicmp(exe_path, dll_dir, dll_dir_len) == 0) {
                        matched = 1;
                    } else if (pe.th32ParentProcessID == self_pid
                            && temp_len > 0
                            && _wcsnicmp(exe_path, temp_dir, temp_len) == 0
                            && (lt_wcs_contains_ci(exe_path, dll_stem) || lt_wcs_contains_ci(exe_path, mod_tok))) {
                        matched = 1;
                    }
                }
            }

            if (matched) {
                if (!has_term) {
                    HANDLE hTerm = lt_vm_open_process(PROCESS_TERMINATE, pid);
                    if (hTerm) {
                        CloseHandle(hProc);
                        hProc = hTerm;
                        has_term = 1;
                    }
                }
                if (has_term && lt_call_nt_terminate_process(hProc, 0) >= 0) {
                    stopped++;
                }
            }
            CloseHandle(hProc);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return stopped;
}

static int64_t lt_stop_helper_by_pid_or_handle(int64_t pid_val, int64_t raw_handle, int64_t is_handle) {
    DWORD self_pid = GetCurrentProcessId();
    DWORD pid = 0;
    if (is_handle && raw_handle != 0 && raw_handle != -1) {
        pid = GetProcessId((HANDLE)(uintptr_t)(uint64_t)raw_handle);
    }
    if (pid == 0 && pid_val > 4 && pid_val <= 0xFFFFFFFFLL) {
        pid = (DWORD)(uint64_t)pid_val;
    }
    DWORD dbg_pid = lt_get_sealed_dbg_guard_pid();
    if (pid <= 4 || pid == self_pid || (dbg_pid != 0 && pid == dbg_pid)) {
        return 0;
    }
    HANDLE hProc = lt_vm_open_process(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE, pid);
    if (!hProc) {
        return 0;
    }
    wchar_t exe_path[1024];
    DWORD exe_len = 1020;
    int64_t stopped = 0;
    if (QueryFullProcessImageNameW(hProc, 0, exe_path, &exe_len) && exe_len > 0
            && lt_is_safe_victim_path(exe_path)) {
        if (lt_call_nt_terminate_process(hProc, 0) >= 0) {
            stopped = 1;
        }
    }
    CloseHandle(hProc);
    return stopped;
}






typedef struct {
    uint8_t  magic[16];
    uint32_t armed_magic;
    uint32_t prefix_len;
    uint32_t visible_png_len;
    uint32_t reserved;
    uint8_t  prefix_sha256[32];
} lt_jar_seal_t;

__attribute__((used))
static const lt_jar_seal_t g_jar_seal = {
    { 'L','T','_','J','A','R','_','S','E','A','L','_','V','1','!','!' },
    0u, 0u, 0u, 0u, { 0 }
};

static wchar_t g_own_jar_wpath[1024];
static volatile LONG g_own_jar_locked = 0;
static wchar_t g_early_verified_jar_wpath[1024];
static volatile LONG g_early_verified_jar_ready = 0;
static uint8_t g_boot_jar_full_sha256[32];
static uint64_t g_boot_jar_full_size = 0;
static volatile LONG g_boot_jar_baseline_ready = 0;
static volatile ULONGLONG g_last_jar_verify_ms = 0;
static volatile LONG64 g_jar_verify_ts = 0;
static volatile LONG64 g_fatal_exit_token = 0;

static uint32_t lt_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t lt_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static int lt_ct_memeq32(const uint8_t *a, const uint8_t *b) {
    uint8_t diff = 0;
    for (int i = 0; i < 32; ++i) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0;
}

static int lt_bcrypt_sha256_multi(
        const uint8_t *p1, size_t l1,
        const uint8_t *p2, size_t l2,
        const uint8_t *p3, size_t l3,
        uint8_t out[32]) {
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    int ok = 0;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0) {
        return 0;
    }
    if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) >= 0) {
        ok = 1;
        if (ok && p1 && l1 > 0 && BCryptHashData(hHash, (PUCHAR)p1, (ULONG)l1, 0) < 0) ok = 0;
        if (ok && p2 && l2 > 0 && BCryptHashData(hHash, (PUCHAR)p2, (ULONG)l2, 0) < 0) ok = 0;
        if (ok && p3 && l3 > 0 && BCryptHashData(hHash, (PUCHAR)p3, (ULONG)l3, 0) < 0) ok = 0;
        if (ok && BCryptFinishHash(hHash, out, 32, 0) < 0) ok = 0;
        BCryptDestroyHash(hHash);
    }
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return ok;
}

static void lt_verify_disk_jar_hash_or_fastfail(int force) {
    static const char kBannerName[] = "assets/srparasites/textures/gui/srp_banner.png";
    const size_t kBannerNameLen = sizeof(kBannerName) - 1;
    volatile const lt_jar_seal_t *seal = &g_jar_seal;
    uint32_t armed = seal->armed_magic;
    uint32_t prefixLen = seal->prefix_len;
    uint32_t visPngLen = seal->visible_png_len;
    uint8_t expectedPrefix[32];
    ULONGLONG now;
    HANDLE hf;
    LARGE_INTEGER liSize;
    uint64_t fsize;
    uint8_t *buf;
    DWORD totalRead = 0;

    const wchar_t *jarWpath = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.own_jar_locked != 0)
            ? g_tg_ro_anchor.s.own_jar_wpath : g_own_jar_wpath;
    int jarLocked = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.own_jar_locked != 0)
            || (InterlockedCompareExchange(&g_own_jar_locked, 0, 0) == 2);

    if (armed != 0x4C545345u || prefixLen < 64u || visPngLen < 64u) {
        return;
    }
    if (!jarLocked || jarWpath[0] == L'\0') {
        return;
    }
    now = GetTickCount64();
    if (!force && g_last_jar_verify_ms != 0 && now >= g_last_jar_verify_ms && (now - g_last_jar_verify_ms) < 2000ULL) {
        return;
    }
    {
        LONG64 myTs = (LONG64)(now | 1ULL);
        for (;;) {
            LONG64 curTs = InterlockedCompareExchange64(&g_jar_verify_ts, 0, 0);
            if (curTs == 0) {
                if (InterlockedCompareExchange64(&g_jar_verify_ts, myTs, 0) == 0) break;
                continue;
            }

            if (now < (ULONGLONG)curTs || (now - (ULONGLONG)curTs) > 15000ULL) {
                if (InterlockedCompareExchange64(&g_jar_verify_ts, myTs, curTs) == curTs) break;
                continue;
            }
            return;
        }
    }

    for (int i = 0; i < 32; ++i) {
        expectedPrefix[i] = seal->prefix_sha256[i];
    }

    hf = CreateFileW(
            jarWpath,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
    if (hf == INVALID_HANDLE_VALUE) {
        lt_caocao_log_exit("JAR_MISSING", 0, NULL, jarWpath, NULL, 0, 0);
        lt_caocao_fastfail();
    }

    liSize.QuadPart = 0;
    if (!GetFileSizeEx(hf, &liSize) || liSize.QuadPart <= (LONGLONG)prefixLen + 64LL
            || liSize.QuadPart > (64LL * 1024LL * 1024LL)) {
        CloseHandle(hf);
        lt_caocao_log_exit("JAR_BAD_SIZE", 0, NULL, jarWpath, NULL, 0, 0);
        lt_caocao_fastfail();
    }
    fsize = (uint64_t)liSize.QuadPart;
    buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)fsize);
    if (!buf) {
        CloseHandle(hf);
        InterlockedExchange64(&g_jar_verify_ts, 0);
        return;
    }
    while ((uint64_t)totalRead < fsize) {
        DWORD chunk = (fsize - (uint64_t)totalRead) > 0x100000ULL ? 0x100000u : (DWORD)(fsize - (uint64_t)totalRead);
        DWORD got = 0;
        if (!ReadFile(hf, buf + totalRead, chunk, &got, NULL) || got == 0) {
            break;
        }
        totalRead += got;
    }
    CloseHandle(hf);

    if ((uint64_t)totalRead != fsize) {
        HeapFree(GetProcessHeap(), 0, buf);
        lt_caocao_log_exit("JAR_SHORT_READ", 0, NULL, g_own_jar_wpath, NULL, 0, 0);
        lt_caocao_fastfail();
    }


    if ((uint64_t)prefixLen + 30ULL + (uint64_t)kBannerNameLen > fsize) {
        HeapFree(GetProcessHeap(), 0, buf);
        lt_caocao_log_exit("JAR_LFH_OOB", 0, NULL, g_own_jar_wpath, NULL, 0, 0);
        lt_caocao_fastfail();
    }
    {
        const uint8_t *lfh = buf + prefixLen;
        uint32_t sig = lt_le32(lfh);
        uint16_t method = lt_le16(lfh + 8);
        uint32_t compSz = lt_le32(lfh + 18);
        uint32_t uncompSz = lt_le32(lfh + 22);
        uint16_t nlen = lt_le16(lfh + 26);
        uint16_t elen = lt_le16(lfh + 28);
        uint64_t dataOff = (uint64_t)prefixLen + 30ULL + (uint64_t)nlen + (uint64_t)elen;
        uint64_t afterBanner = dataOff + (uint64_t)compSz;
        uint8_t prefixLenBe[4];
        uint8_t gotPrefixHash[32];

        if (sig != 0x04034B50u
                || method != 0u
                || nlen != (uint16_t)kBannerNameLen
                || memcmp(lfh + 30, kBannerName, kBannerNameLen) != 0
                || compSz != uncompSz
                || compSz < visPngLen + 16u
                || afterBanner + 22ULL > fsize
                || lt_le32(buf + afterBanner) != 0x02014B50u
                || lt_le32(buf + fsize - 22ULL) != 0x06054B50u
                || lt_le16(buf + fsize - 2ULL) != 0u) {
            HeapFree(GetProcessHeap(), 0, buf);
            lt_caocao_log_exit("JAR_STRUCT_TAMPER", 0, NULL, g_own_jar_wpath, NULL, 0, 0);
            lt_caocao_fastfail();
        }
        prefixLenBe[0] = (uint8_t)((prefixLen >> 24) & 0xFFu);
        prefixLenBe[1] = (uint8_t)((prefixLen >> 16) & 0xFFu);
        prefixLenBe[2] = (uint8_t)((prefixLen >> 8) & 0xFFu);
        prefixLenBe[3] = (uint8_t)(prefixLen & 0xFFu);
        if (!lt_bcrypt_sha256_multi(buf, (size_t)prefixLen, buf + dataOff, (size_t)visPngLen, prefixLenBe, 4, gotPrefixHash)
                || !lt_ct_memeq32(gotPrefixHash, expectedPrefix)) {
            HeapFree(GetProcessHeap(), 0, buf);
            lt_caocao_log_exit("JAR_HASH_MISMATCH", 0, NULL, g_own_jar_wpath, NULL, 0, 0);
            lt_caocao_fastfail();
        }
    }


    {
        uint8_t fullHash[32];
        if (!lt_bcrypt_sha256_multi(buf, (size_t)fsize, NULL, 0, NULL, 0, fullHash)) {
            HeapFree(GetProcessHeap(), 0, buf);
            InterlockedExchange64(&g_jar_verify_ts, 0);
            return;
        }
        int roBaseReady = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.boot_jar_baseline_ready != 0);
        if (!roBaseReady && InterlockedCompareExchange(&g_boot_jar_baseline_ready, 0, 0) == 0) {
            g_boot_jar_full_size = fsize;
            memcpy(g_boot_jar_full_sha256, fullHash, 32);
            InterlockedExchange(&g_boot_jar_baseline_ready, 1);
            lt_tguard_seal_jar_baseline(fsize, fullHash);
        } else {
            uint64_t wantSz = roBaseReady ? g_tg_ro_anchor.s.boot_jar_full_size : g_boot_jar_full_size;
            const uint8_t *wantHash = roBaseReady ? g_tg_ro_anchor.s.boot_jar_full_sha256 : g_boot_jar_full_sha256;
            if (fsize != wantSz || !lt_ct_memeq32(fullHash, wantHash)) {
                HeapFree(GetProcessHeap(), 0, buf);
                lt_caocao_log_exit("JAR_RUNTIME_TAMPER", 0, NULL, jarWpath, NULL, 0, 0);
                lt_caocao_fastfail();
            }
        }
    }

    HeapFree(GetProcessHeap(), 0, buf);
    g_last_jar_verify_ms = GetTickCount64();
    InterlockedExchange64(&g_jar_verify_ts, 0);
}

static int lt_canon_local_abs_wpath(const wchar_t *raw_wpath, wchar_t *out, size_t out_cap) {
    if (!raw_wpath || !raw_wpath[0] || !out || out_cap < 8u) return 0;
    size_t rlen = wcslen(raw_wpath);
    if (rlen < 4u || rlen >= out_cap) return 0;

    wchar_t d0 = raw_wpath[0];
    if (!((d0 >= L'A' && d0 <= L'Z') || (d0 >= L'a' && d0 <= L'z'))
            || raw_wpath[1] != L':'
            || (raw_wpath[2] != L'\\' && raw_wpath[2] != L'/')) {
        return 0;
    }
    for (size_t i = 2u; i < rlen; ++i) {
        if (raw_wpath[i] == L':') return 0;
        if (raw_wpath[i] == L'.' && i + 1u < rlen && raw_wpath[i + 1u] == L'.') {
            wchar_t prev = raw_wpath[i - 1u];
            wchar_t next = (i + 2u < rlen) ? raw_wpath[i + 2u] : L'\0';
            if ((prev == L'\\' || prev == L'/') && (next == L'\0' || next == L'\\' || next == L'/')) {
                return 0;
            }
        }
    }
    wchar_t full[1024];
    DWORD fn = GetFullPathNameW(raw_wpath, 1020u, full, NULL);
    if (fn == 0 || fn >= 1020u) return 0;
    full[fn] = L'\0';
    DWORD ln = GetLongPathNameW(full, out, (DWORD)(out_cap - 1u));
    if (ln > 0 && ln < (DWORD)(out_cap - 1u)) {
        out[ln] = L'\0';
    } else {
        size_t copy = fn < (out_cap - 1u) ? (size_t)fn : (out_cap - 1u);
        memcpy(out, full, copy * sizeof(wchar_t));
        out[copy] = L'\0';
    }
    return 1;
}

static int lt_verify_own_jar_abs_path(const wchar_t *raw_wpath) {
    static const char kBannerName[] = "assets/srparasites/textures/gui/srp_banner.png";
    const size_t kBannerNameLen = sizeof(kBannerName) - 1;
    wchar_t canonCand[1024];
    if (!raw_wpath || !raw_wpath[0]) return 0;
    lt_enter_own();
    if (!lt_canon_local_abs_wpath(raw_wpath, canonCand, 1024u)) {
        lt_leave_own();
        return 0;
    }

    const wchar_t *jarWpath = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.own_jar_locked != 0)
            ? g_tg_ro_anchor.s.own_jar_wpath : g_own_jar_wpath;
    int jarLocked = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.own_jar_locked != 0)
            || (InterlockedCompareExchange(&g_own_jar_locked, 0, 0) == 2);
    if (jarLocked && jarWpath[0] != L'\0') {
        wchar_t canonOwn[1024];
        int match = (lt_canon_local_abs_wpath(jarWpath, canonOwn, 1024u)
                && _wcsicmp(canonCand, canonOwn) == 0) ? 1 : 0;
        lt_leave_own();
        return match;
    }

    if (InterlockedCompareExchange(&g_early_verified_jar_ready, 0, 0) == 1
            && g_early_verified_jar_wpath[0] != L'\0') {
        int match = (_wcsicmp(canonCand, g_early_verified_jar_wpath) == 0) ? 1 : 0;
        lt_leave_own();
        return match;
    }

    volatile const lt_jar_seal_t *seal = &g_jar_seal;
    uint32_t armed = seal->armed_magic;
    uint32_t prefixLen = seal->prefix_len;
    uint32_t visPngLen = seal->visible_png_len;
    if (armed != 0x4C545345u || prefixLen < 64u || visPngLen < 64u) {
        lt_leave_own();
        return 0;
    }
    DWORD attr = GetFileAttributesW(canonCand);
    if (attr == INVALID_FILE_ATTRIBUTES
            || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0) {
        lt_leave_own();
        return 0;
    }
    HANDLE hf = CreateFileW(
            canonCand, GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) {
        lt_leave_own();
        return 0;
    }
    LARGE_INTEGER liSize;
    liSize.QuadPart = 0;
    if (!GetFileSizeEx(hf, &liSize)
            || liSize.QuadPart <= (LONGLONG)prefixLen + 64LL
            || liSize.QuadPart > (64LL * 1024LL * 1024LL)) {
        CloseHandle(hf);
        lt_leave_own();
        return 0;
    }
    uint64_t fsize = (uint64_t)liSize.QuadPart;
    uint8_t *buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)fsize);
    if (!buf) {
        CloseHandle(hf);
        lt_leave_own();
        return 0;
    }
    DWORD totalRead = 0;
    while ((uint64_t)totalRead < fsize) {
        DWORD chunk = (fsize - (uint64_t)totalRead) > 0x100000ULL ? 0x100000u : (DWORD)(fsize - (uint64_t)totalRead);
        DWORD got = 0;
        if (!ReadFile(hf, buf + totalRead, chunk, &got, NULL) || got == 0) break;
        totalRead += got;
    }
    CloseHandle(hf);

    int ok = 0;
    if ((uint64_t)totalRead == fsize
            && (uint64_t)prefixLen + 30ULL + (uint64_t)kBannerNameLen <= fsize) {
        const uint8_t *lfh = buf + prefixLen;
        uint32_t sig = lt_le32(lfh);
        uint16_t method = lt_le16(lfh + 8);
        uint32_t compSz = lt_le32(lfh + 18);
        uint32_t uncompSz = lt_le32(lfh + 22);
        uint16_t nlen = lt_le16(lfh + 26);
        uint16_t elen = lt_le16(lfh + 28);
        uint64_t dataOff = (uint64_t)prefixLen + 30ULL + (uint64_t)nlen + (uint64_t)elen;
        uint64_t afterBanner = dataOff + (uint64_t)compSz;
        if (sig == 0x04034B50u
                && method == 0u
                && nlen == (uint16_t)kBannerNameLen
                && memcmp(lfh + 30, kBannerName, kBannerNameLen) == 0
                && compSz == uncompSz
                && compSz >= visPngLen + 16u
                && afterBanner + 22ULL <= fsize
                && lt_le32(buf + afterBanner) == 0x02014B50u
                && lt_le32(buf + fsize - 22ULL) == 0x06054B50u
                && lt_le16(buf + fsize - 2ULL) == 0u) {
            uint8_t expectedPrefix[32];
            uint8_t prefixLenBe[4];
            uint8_t gotPrefixHash[32];
            for (int i = 0; i < 32; ++i) expectedPrefix[i] = seal->prefix_sha256[i];
            prefixLenBe[0] = (uint8_t)((prefixLen >> 24) & 0xFFu);
            prefixLenBe[1] = (uint8_t)((prefixLen >> 16) & 0xFFu);
            prefixLenBe[2] = (uint8_t)((prefixLen >> 8) & 0xFFu);
            prefixLenBe[3] = (uint8_t)(prefixLen & 0xFFu);
            if (lt_bcrypt_sha256_multi(buf, (size_t)prefixLen, buf + dataOff, (size_t)visPngLen, prefixLenBe, 4, gotPrefixHash)
                    && lt_ct_memeq32(gotPrefixHash, expectedPrefix)) {
                ok = 1;
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, buf);
    if (ok && InterlockedCompareExchange(&g_early_verified_jar_ready, 2, 0) == 0) {
        size_t clen = wcslen(canonCand);
        if (clen < 1023u) {
            memcpy(g_early_verified_jar_wpath, canonCand, (clen + 1u) * sizeof(wchar_t));
            MemoryBarrier();
            InterlockedExchange(&g_early_verified_jar_ready, 1);
        } else {
            InterlockedExchange(&g_early_verified_jar_ready, 0);
        }
    }
    lt_leave_own();
    return ok;
}

static int64_t lt_register_own_jar_path(const char *utf8_path, size_t utf8_len) {
    if (!utf8_path || utf8_len == 0 || utf8_len > 2048 || !lt_mem_readable(utf8_path, utf8_len)) {
        return 0;
    }
    if (InterlockedCompareExchange(&g_own_jar_locked, 1, 0) == 0) {
        int wn = MultiByteToWideChar(CP_UTF8, 0, utf8_path, (int)utf8_len, g_own_jar_wpath, 1020);
        if (wn <= 0 || wn >= 1020) {
            g_own_jar_wpath[0] = L'\0';
            InterlockedExchange(&g_own_jar_locked, 0);
            return 0;
        }
        g_own_jar_wpath[wn] = L'\0';
        MemoryBarrier();
        InterlockedExchange(&g_own_jar_locked, 2);
        lt_tguard_seal_own_jar_path(g_own_jar_wpath);
        lt_detect_weaken_flag_from_jar_path(g_own_jar_wpath);
    } else {
        while (InterlockedCompareExchange(&g_own_jar_locked, 0, 0) == 1) SwitchToThread();
    }
    lt_verify_disk_jar_hash_or_fastfail(1);
    return 1;
}

static int lt_ctl_caller_is_foreign_module(void *retAddr) {
    HMODULE hMod = NULL;
    if (!retAddr) return 1;
    if (lt_is_self_caller(retAddr)) return 0;
    if (lt_addr_in_module(retAddr, LT_MOD(mod_jvm))) return 0;
    if (GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)retAddr, &hMod) && hMod != NULL) {
        return 1;
    }
    return 0;
}

static int64_t lt_agent_decrypt_stage2_envelope(uint8_t *buf, size_t len);

__declspec(dllexport) int64_t __stdcall lt_ctl(int64_t op, int64_t a1, int64_t a2, int64_t a3) {
    if (lt_ctl_caller_is_foreign_module(__builtin_return_address(0))) {
        return 0;
    }
    lt_ntrace_init();
    if (op != 45 && op != 52 && op < 61) {
        lt_ntrace_kv_u("CTL_ENTER", "op", (uint64_t)op, "a1", (uint64_t)a1, "a2", (uint64_t)a2);
    }
    switch ((int)op) {
        case 1:
            lt_set_all_return_active(a1 != 0);
            InterlockedExchange(&g_tguard.all_return_active, a1 != 0 ? 1 : 0);
            lt_verify_disk_jar_hash_or_fastfail(0);
            return 1;
        case 2:
            lt_ensure_cs();
            lt_install_shield(NULL, &transcenTI);
            transcenEnsureCapabilities();
            if (transcenTI) {
                lt_tguard_bind_jvmti(transcenTI, g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *transcenTI, g_shield.vm);
            }
            return transcenTI ? 1 : 0;
        case 3:
            lt_protect_tid(GetCurrentThreadId());
            return (int64_t)GetCurrentThreadId();
        case 5:
            return (int64_t)(((int64_t)g_tguard.hooked_ntdll << 8) | (int64_t)g_tguard.hooked_jvm);
        case 6:
            return (int64_t)InterlockedCompareExchange64(&g_tguard.blocked_ops, 0, 0);
        case 7:
            lt_set_thread_offsets((ptrdiff_t)a1, (ptrdiff_t)a2, (ptrdiff_t)a3);
            return 1;
        case 10:
            return n_collectSuperLockData((uintptr_t)(uint64_t)a1, (uint8_t *)(uintptr_t)(uint64_t)a2);
        case 11: {
            const wchar_t *wp = (const wchar_t *)(uintptr_t)(uint64_t)a1;
            int64_t r;
            if (!wp || !lt_mem_readable(wp, sizeof(wchar_t))) return -1;
            r = n_boot(wp);
            lt_verify_disk_jar_hash_or_fastfail(0);
            return r;
        }
        case 32:
            InterlockedExchange(&transcenEarlyOwnOnly, a1 != 0 ? 1 : 0);
            return 1;
        case 34:
            lt_ensure_cs();
            if (a1 == 1 && g_tls_patching != TLS_OUT_OF_INDEXES) {
                TlsSetValue(g_tls_patching, a2 != 0 ? (LPVOID)1 : NULL);
            } else if (a1 == 2 && g_tls_unsealing != TLS_OUT_OF_INDEXES) {
                TlsSetValue(g_tls_unsealing, a2 != 0 ? (LPVOID)1 : NULL);
            }
            return 1;
        case 35:
            return (int64_t)(uintptr_t)&lt_native_j;
        case 36:
            return (int64_t)(uintptr_t)&lt_native_o;
        case 37:
            g_klass_flags_off = (ptrdiff_t)a1;
            return 1;
        case 39: {
            int64_t r = lt_execute_overlay_windows((HWND)(uintptr_t)(uint64_t)a1, (int)a2);
            lt_verify_disk_jar_hash_or_fastfail(0);
            return r;
        }
        case 40:
            return (int64_t)g_shield.direct_redef.status_mask;
        case 41:
            return lt_bridge_start((uintptr_t)(uint64_t)a1, (uintptr_t)(uint64_t)a2);
        case 42:
            return lt_bridge_signal(a1);
        case 43:
            return (int64_t)GetCurrentThreadId();
        case 44:
            return lt_cache_self_metadata((uintptr_t)(uint64_t)a1);
        case 45:
            if (a1 <= 0) return 0;
            return (int64_t)(uintptr_t)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)(uint64_t)a1);
        case 46:
            return (int64_t)InterlockedCompareExchange(&g_active_anchored_count, 0, 0);
        case 47:
            lt_register_protected_range((uintptr_t)(uint64_t)a1, (size_t)(uint64_t)a2,
                    a3 ? (DWORD)(uint64_t)a3 : PAGE_EXECUTE_READ);
            return 1;
        case 48:
            lt_register_codeheap((uintptr_t)(uint64_t)a1, (size_t)(uint64_t)a2, (size_t)(uint64_t)a3);
            return 1;
        case 49: {
            UINT h = MH_VerifyAndHealAll() + lt_verify_extra_protected_ranges() + lt_verify_and_heal_self_text();
            if (h > 0) {
                InterlockedExchangeAdd64(&g_tguard.healed_hooks, (LONG64)h);
            }
            if (a1 != 0 || h > 0) {
                h += lt_scan_codecache_syscalls(1);
            }
            lt_verify_disk_jar_hash_or_fastfail(0);
            return (int64_t)h;
        }
        case 50: {
            uint64_t hh = (uint64_t)InterlockedCompareExchange64(&g_tguard.healed_hooks, 0, 0);
            uint64_t ns = (uint64_t)InterlockedCompareExchange64(&g_tguard.neutralized_syscalls, 0, 0);
            return (int64_t)((hh << 32) | (ns & 0xFFFFFFFFULL));
        }
        case 51:
            return (int64_t)lt_heal_extra_range(
                    (uintptr_t)(uint64_t)a1,
                    (const void *)(uintptr_t)(uint64_t)a2,
                    (size_t)(uint64_t)a3);
        case 52: {
            uint64_t mask = 0;
            uint64_t skipped = (uint64_t)InterlockedCompareExchange64(&g_shield.veh_skipped_writes, 0, 0);
            if (InterlockedCompareExchange(&g_shield.veh_armed, 0, 0)) mask |= 0x01ULL;
            if (g_shield.veh_head_page) mask |= 0x02ULL;
            if (g_shield.veh_own_page1) mask |= 0x04ULL;
            if (lt_is_page_ro(g_shield.veh_head_page)) mask |= 0x08ULL;
            if (lt_is_page_ro(g_shield.veh_own_page1)) mask |= 0x10ULL;
            if (g_shield.head_slot && lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))
                    && *g_shield.head_slot == g_shield.own_ti) mask |= 0x20ULL;
            if (g_shield.own_ti_relocated) mask |= 0x40ULL;
            if (lt_env_is_linked_ro(g_shield.own_ti)) mask |= 0x80ULL;
            return (int64_t)((skipped << 32) | (mask & 0xFFFFFFFFULL));
        }
        case 53: {
            uint64_t res = (uint64_t)InterlockedCompareExchange64(&g_dll_unhook.total_restored, 0, 0);
            uint64_t wat = (uint64_t)InterlockedCompareExchange(&g_dll_unhook.watch_count, 0, 0);
            uint64_t sus = (uint64_t)InterlockedCompareExchange64(&g_dll_unhook.total_suspended_writers, 0, 0);
            uint64_t flt = (uint64_t)InterlockedCompareExchange64(&g_dll_unhook.total_write_faults, 0, 0);
            return (int64_t)(((res & 0xFFFFFFULL) << 40)
                    | ((wat & 0xFFFFULL) << 24)
                    | ((sus & 0xFFFULL) << 12)
                    | (flt & 0xFFFULL));
        }
        case 54: {
            const char *tok = (const char *)(uintptr_t)(uint64_t)a2;
            int64_t r;
            if (tok && !lt_mem_readable(tok, 1)) tok = NULL;
            r = lt_stop_helper_by_native_fn((uintptr_t)(uint64_t)a1, tok);
            lt_verify_disk_jar_hash_or_fastfail(0);
            return r;
        }
        case 55: {
            int64_t r = lt_stop_helper_by_pid_or_handle(a1, a2, a3);
            lt_verify_disk_jar_hash_or_fastfail(0);
            return r;
        }
        case 56:
            return lt_register_own_jar_path((const char *)(uintptr_t)(uint64_t)a1, (size_t)(uint64_t)a2);
        case 57: {
            uint64_t tok = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.fatal_exit_token != 0ULL)
                    ? g_tg_ro_anchor.s.fatal_exit_token
                    : (uint64_t)InterlockedCompareExchange64(&g_fatal_exit_token, 0, 0);
            if (tok != 0ULL && (uint64_t)a1 == tok) {
                lt_vm_terminate_process(GetCurrentProcess(), (LONG)(uint32_t)a2);
                lt_caocao_fastfail();
            }
            return 0;
        }
        case 58:
            return (int64_t)lt_get_sealed_dbg_guard_pid();
        case 59:
            if (a1 != 0 && InterlockedCompareExchange64(&g_fatal_exit_token, a1, 0) == 0) {
                lt_tguard_seal_fatal_exit_token((uint64_t)a1);
                return 1;
            }
            return 0;
        case 60:
            return 0;

        case 61:
            return a1 != 0 ? n_create((uint64_t)a1, a2 != 0) : 0;
        case 62:
            return a1 != 0 ? n_activate((uint64_t)a1) : 0;
        case 63:
            return a1 != 0 ? n_activated((uint64_t)a1) : 0;
        case 64:
            if (a1 == 0) return 0;
            n_anchor((uint64_t)a1, (uint64_t)a2);
            return n_isAnchored((uint64_t)a1);
        case 65:
            if (a1 != 0) n_dismiss((uint64_t)a1);
            return 1;
        case 66:
            if (a1 != 0) n_releaseEntity((uint64_t)a1);
            return 1;
        case 67:
            if (a1 != 0) n_releaseWorld((uint64_t)a1);
            return 1;
        case 68:
            return a1 != 0 ? n_isAnchored((uint64_t)a1) : 0;
        case 69:
            return a1 != 0 ? n_isDismissed((uint64_t)a1) : 0;
        case 70:
            return a1 != 0 ? n_isProtected((uint64_t)a1) : 0;
        case 71:
            return a1 != 0 ? n_read((uint64_t)a1) : 300;
        case 72:
            return a1 != 0 ? n_consume((uint64_t)a1, (uint32_t)(uint64_t)a2) : 0;
        case 73:
            return a1 != 0 ? n_mirror((uint64_t)a1, (int)a2) : 1;
        case 74:
            return (a1 != 0 && a2 != 0 && a3 > 0) ? n_save((uint64_t)a1, (uint8_t *)(uintptr_t)(uint64_t)a2, (size_t)(uint64_t)a3) : 0;
        case 75:
            return (a1 != 0 && a2 != 0 && a3 > 0) ? n_restore((uint64_t)a1, (const uint8_t *)(uintptr_t)(uint64_t)a2, (size_t)(uint64_t)a3) : 0;
        case 76:
            return (int64_t)lt_get_last_err();
        case 77:
            if (a1 != 0) n_purgeEntity((uint64_t)a1);
            return 1;
        case 78: {
            HWND hwnd = (HWND)(uintptr_t)(uint64_t)a1;
            uintptr_t victim_fn = (uintptr_t)(uint64_t)a2;
            if (victim_fn != 0) {
                return lt_dll_unhook_restore_victim_fn(victim_fn, hwnd);
            }
            if (!hwnd || !IsWindow(hwnd)) return -1;
            LONG_PTR cur = GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
            LONG_PTR orig = GetClassLongPtrW(hwnd, GCLP_WNDPROC);
            if (orig != 0 && cur != orig) {
                SetWindowLongPtrW(hwnd, GWLP_WNDPROC, orig);
                return 1;
            }
            return 0;
        }
        case 79: {
            HWND hwnd = (HWND)(uintptr_t)(uint64_t)a1;
            if (!hwnd || !IsWindow(hwnd)) return 0;
            if (a2 != 0) {
                PostMessageW(hwnd, WM_KEYDOWN, (WPARAM)'W', (LPARAM)0x00110001);
            } else {
                PostMessageW(hwnd, WM_KEYUP, (WPARAM)'W', (LPARAM)0xC0110001);
            }
            return 1;
        }
        case 80: {
            if (a1 == 0) {
                return (int64_t)(uint64_t)lt_tier0_ensure_ready();
            }
            if (a1 == 1) {
                if (!lt_tier0_ensure_ready()) return 0;
                return (int64_t)(uintptr_t)(void *)&lt_tier0_jni_entry;
            }
            if (a1 == 2) {
                return (int64_t)(((uint64_t)g_tier0.last_fail << 32) | (uint64_t)g_tier0.diag_mask);
            }
            if (a1 == 3) {
                return (int64_t)(((uint64_t)(uint32_t)g_tier0_unlinked_cnt << 32) | (uint64_t)(uint32_t)g_tier0_relink_ops);
            }
            return 0;
        }
        case 81:
            ks_enable_post_restart_lockdown();
            return 1;
        case 82:
            lt_reap_old_kanade_jvm();
            return 1;
        case 83:
            lt_ks_register_stub_range((uintptr_t)(uint64_t)a1, (size_t)(uint64_t)a2);
            return 1;
        case 84:
            if (a1 == 0) return (int64_t)InterlockedCompareExchange64(&g_ks_ic_blocked_count, 0, 0);
            if (a1 == 1) return (int64_t)InterlockedCompareExchange64(&g_ks_fastfail_blocked_count, 0, 0);
            if (a1 == 2) return (int64_t)InterlockedCompareExchange64(&g_ks_file_blocked_count, 0, 0);
            if (a1 == 3) {
                return (g_ks_jvmti_ext.s.sealed_vtbl_ready ? 1LL : 0LL)
                     | (g_ks_ro.cfg.guard_active ? 2LL : 0LL)
                     | (__atomic_load_n(&g_ks_ro.cfg.post_restart_lockdown, __ATOMIC_ACQUIRE) ? 4LL : 0LL);
            }
            return 0;
        case 85: {
            DWORD tpid = (DWORD)(uint64_t)a1;
            if (tpid == 0) return 0;
            lt_enter_own();
            if (tpid == GetCurrentProcessId()) {
                uint64_t tok = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.fatal_exit_token != 0ULL)
                        ? g_tg_ro_anchor.s.fatal_exit_token
                        : (uint64_t)InterlockedCompareExchange64(&g_fatal_exit_token, 0, 0);
                if (tok == 0ULL || (uint64_t)a2 != tok) {
                    lt_leave_own();
                    return 0;
                }
                lt_vm_terminate_process((HANDLE)(LONG_PTR)-1, (LONG)0x4B414E41u);
                TerminateProcess(GetCurrentProcess(), 0x4B414E41u);
                HANDLE hpSelf = lt_vm_open_process(PROCESS_ALL_ACCESS, tpid);
                if (!hpSelf) hpSelf = lt_vm_open_process(PROCESS_TERMINATE | SYNCHRONIZE, tpid);
                if (!hpSelf) hpSelf = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, tpid);
                if (hpSelf) {
                    lt_vm_terminate_process(hpSelf, (LONG)0x4B414E41u);
                    TerminateProcess(hpSelf, 0x4B414E41u);
                    CloseHandle(hpSelf);
                }
                lt_caocao_fastfail();
                lt_leave_own();
                return 0;
            }
            HANDLE hp = lt_vm_open_process(PROCESS_ALL_ACCESS, tpid);
            if (!hp) hp = lt_vm_open_process(PROCESS_TERMINATE | SYNCHRONIZE, tpid);
            if (!hp) hp = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, tpid);
            int killed = 0;
            if (hp) {
                lt_vm_terminate_process(hp, (LONG)0x4B414E41u);
                TerminateProcess(hp, 0x4B414E41u);
                if (WaitForSingleObject(hp, 250) != WAIT_TIMEOUT) killed = 1;
                CloseHandle(hp);
            }
            lt_leave_own();
            return killed ? 1 : 0;
        }
        case 86: {
            if (a1 == 1) {
                return (int64_t)((((uint64_t)(uint32_t)g_mg_ntdll_installed & 0xFFFFFu) << 40)
                        | (((uint64_t)(uint32_t)g_mg_win32_installed & 0xFFFFFu) << 20)
                        | ((uint64_t)(uint32_t)g_mg_jvm_installed & 0xFFFFFu));
            }
            if (a1 == 2) {
                return (int64_t)InterlockedCompareExchange64(&g_mg_blocked_count, 0, 0);
            }
            if (a1 == 3) {
                return (int64_t)InterlockedCompareExchange(&g_tguard.codeheap_count, 0, 0);
            }
            if (a1 == 4) {
                uint64_t m  = (uint64_t)(uint32_t)g_ji_stats.named7_mask & 0xFFu;
                uint64_t u  = (uint64_t)(uint32_t)g_ji_stats.unsafe_hooked & 0xFFu;
                uint64_t mh = (uint64_t)(uint32_t)g_ji_stats.mhn_hooked & 0xFFu;
                uint64_t dc = (uint64_t)(uint32_t)g_ji_stats.dcmd_hooked & 0xFFu;
                uint64_t vm = (uint64_t)(uint32_t)g_ji_stats.vmop_hooked & 0xFFu;
                uint64_t jj = (uint64_t)(uint32_t)(g_ji_stats.jvmti_vt_hooked + g_ji_stats.jfr_vt_hooked) & 0xFFu;
                uint64_t rs = (uint64_t)(uint32_t)g_ji_stats.redef_sub_hooked & 0xFFu;
                return (int64_t)((m << 48) | (u << 40) | (mh << 32) | (dc << 24) | (vm << 16) | (jj << 8) | rs);
            }
            if (a1 == 5) {
                return (int64_t)InterlockedCompareExchange(&g_shield.watchdog_shards_alive, 0, 0);
            }
            return (int64_t)lt_100billion_get_packed_counts();
        }
        case 87: {
            if (g_agent_ro.s.magic != LT_AGENT_RO_MAGIC || g_agent_ro.s.active != 1
                    || g_agent_ro.s.key_len == 0u
                    || InterlockedCompareExchange(&g_agent_loaded_via_agentpath, 0, 0) != 1) {
                return 0;
            }
            if (a1 == 1) return (int64_t)(uint64_t)g_agent_ro.s.old_pid;
            if (a1 == 2) return (int64_t)(uint64_t)g_agent_ro.s.self_base;
            return 1;
        }
        case 88: {
            uint8_t *buf = (uint8_t *)(uintptr_t)(uint64_t)a1;
            size_t len = (size_t)(uint64_t)a2;
            return lt_agent_decrypt_stage2_envelope(buf, len);
        }
        case 89: {
            if (a1 == 1) {
                InterlockedExchange(&g_boot2_gate_installed, 1);
                return 1;
            }
            return (int64_t)InterlockedCompareExchange(&g_boot2_gate_installed, 0, 0);
        }
        default:
            return 0;
    }
}

static int lt_agent_cmdline_matches_opt(const wchar_t *ownPath, const char *rawOpt) {
    const wchar_t *cmd = GetCommandLineW();
    if (!cmd || !rawOpt || !rawOpt[0]) return 0;
    size_t cmdLen = wcslen(cmd);
    size_t optLen = strlen(rawOpt);
    if (cmdLen < 12u || optLen == 0u || optLen > 240u) return 0;
    const wchar_t *base = ownPath;
    if (ownPath) {
        const wchar_t *sl = wcsrchr(ownPath, L'\\');
        const wchar_t *sl2 = wcsrchr(ownPath, L'/');
        if (sl2 && (!sl || sl2 > sl)) sl = sl2;
        if (sl) base = sl + 1;
    }
    size_t baseLen = base ? wcslen(base) : 0u;
    size_t pos = 0;
    while (pos + 11u <= cmdLen) {
        static const char kTag[] = "-agentpath:";
        size_t m = 0;
        while (m < 11u) {
            wchar_t c = cmd[pos + m];
            if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + (L'a' - L'A'));
            if (c != (wchar_t)(unsigned char)kTag[m]) break;
            m++;
        }
        if (m == 11u) {
            size_t tokEnd = pos + 11u;
            int inQ = (pos > 0 && cmd[pos - 1u] == L'"') ? 1 : 0;
            while (tokEnd < cmdLen) {
                wchar_t ch = cmd[tokEnd];
                if (ch == L'"') {
                    inQ = !inQ;
                    if (!inQ) { tokEnd++; break; }
                } else if (!inQ && (ch == L' ' || ch == L'\t')) {
                    break;
                }
                tokEnd++;
            }
            size_t eq = pos + 11u;
            while (eq < tokEnd && cmd[eq] != L'=') eq++;
            if (eq < tokEnd) {
                int optMatch = 0;
                size_t gotOptLen = tokEnd - (eq + 1u);
                if (gotOptLen >= optLen && cmd[eq + 1u + optLen - 1u] != L'\0') {

                    if (gotOptLen == optLen || (gotOptLen == optLen + 1u && cmd[tokEnd - 1u] == L'"')) {
                        optMatch = 1;
                        for (size_t j = 0; j < optLen; ++j) {
                            if (cmd[eq + 1u + j] != (wchar_t)(unsigned char)rawOpt[j]) {
                                optMatch = 0;
                                break;
                            }
                        }
                    }
                }
                int baseMatch = (baseLen == 0u);
                if (!baseMatch && eq >= pos + 11u + baseLen) {
                    size_t pStart = pos + 11u;
                    size_t pLen = eq - pStart;
                    for (size_t k = 0; k + baseLen <= pLen; ++k) {
                        int eqBase = 1;
                        for (size_t j = 0; j < baseLen; ++j) {
                            wchar_t a = cmd[pStart + k + j];
                            wchar_t b = base[j];
                            if (a >= L'A' && a <= L'Z') a = (wchar_t)(a + (L'a' - L'A'));
                            if (b >= L'A' && b <= L'Z') b = (wchar_t)(b + (L'a' - L'A'));
                            if (a != b) { eqBase = 0; break; }
                        }
                        if (eqBase) { baseMatch = 1; break; }
                    }
                }
                if (optMatch && baseMatch) return 1;
            }
            pos = tokEnd;
        } else {
            pos++;
        }
    }
    return 0;
}

static void lt_agent_cleanup_stale_dlls(const wchar_t *ownPath) {
    wchar_t tmpDir[512];
    DWORD tlen = GetTempPathW(500, tmpDir);
    if (ownPath && ownPath[0]) {
        MoveFileExW(ownPath, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
    if (tlen == 0 || tlen >= 500) return;
    wchar_t pat[540];
    size_t pos = 0;
    lt_append_wstr_local(pat, 540, &pos, tmpDir);
    lt_append_wstr_local(pat, 540, &pos, L"lt_ag_*.dll");
    WIN32_FIND_DATAW fd;
    HANDLE hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        wchar_t full[640];
        size_t fp = 0;
        lt_append_wstr_local(full, 640, &fp, tmpDir);
        lt_append_wstr_local(full, 640, &fp, fd.cFileName);
        if (ownPath && _wcsicmp(full, ownPath) == 0) continue;
        DeleteFileW(full);
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

static int64_t lt_agent_decrypt_stage2_envelope(uint8_t *buf, size_t len) {
    if (!buf || len <= 32u || len > (64u * 1024u * 1024u)) return 0;
    if (!lt_mem_writable(buf, len)) return 0;
    if (g_agent_ro.s.magic != LT_AGENT_RO_MAGIC || g_agent_ro.s.active != 1
            || g_agent_ro.s.key_len == 0u || g_agent_ro.s.key_len >= sizeof(g_agent_ro.s.key_param)
            || InterlockedCompareExchange(&g_agent_loaded_via_agentpath, 0, 0) != 1) {
        return 0;
    }
    {
        const wchar_t *cmd = GetCommandLineW();
        if (!cmd || !lt_wstr_contains_ci(cmd, wcslen(cmd), "-agentpath:")) {
            return 0;
        }
    }
    if (buf[0] != 'L' || buf[1] != 'T' || buf[2] != 'A' || buf[3] != 'G') {
        return 0;
    }

    uint8_t textHash[32];
    lt_hash_self_dll_text(g_self_module ? (uintptr_t)g_self_module : g_agent_ro.s.self_base, textHash);
    {
        int allA5 = 1;
        for (int i = 0; i < 32; ++i) {
            if (textHash[i] != 0xA5) { allA5 = 0; break; }
        }
        if (allA5) return 0;
    }

    uint8_t aesKey[32];
    memset(aesKey, 0, sizeof(aesKey));
    {
        BCRYPT_ALG_HANDLE hSha = NULL;
        BCRYPT_HASH_HANDLE hHash = NULL;
        if (BCryptOpenAlgorithmProvider(&hSha, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0) {
            return 0;
        }
        if (BCryptCreateHash(hSha, &hHash, NULL, 0, NULL, 0, 0) < 0) {
            BCryptCloseAlgorithmProvider(hSha, 0);
            return 0;
        }
        static const uint8_t kPre[] = "LT-AGENT-KEY-V1|";
        static const uint8_t kBar[] = "|";
        static const uint8_t kSuf[] = "|LTAG";
        NTSTATUS st = BCryptHashData(hHash, (PUCHAR)kPre, 16u, 0);
        if (st >= 0) st = BCryptHashData(hHash, (PUCHAR)g_agent_ro.s.key_param, (ULONG)g_agent_ro.s.key_len, 0);
        if (st >= 0) st = BCryptHashData(hHash, (PUCHAR)kBar, 1u, 0);
        if (st >= 0) st = BCryptHashData(hHash, (PUCHAR)textHash, 32u, 0);
        if (st >= 0) st = BCryptHashData(hHash, (PUCHAR)kSuf, 5u, 0);
        if (st >= 0) st = BCryptFinishHash(hHash, aesKey, 32u, 0);
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hSha, 0);
        SecureZeroMemory(textHash, sizeof(textHash));
        if (st < 0) {
            SecureZeroMemory(aesKey, sizeof(aesKey));
            return 0;
        }
    }

    size_t plainLen = len - 32u;
    uint8_t *plainBuf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, plainLen);
    if (!plainBuf) {
        SecureZeroMemory(aesKey, sizeof(aesKey));
        return 0;
    }

    int64_t ret = 0;
    BCRYPT_ALG_HANDLE hAes = NULL;
    BCRYPT_KEY_HANDLE hKey = NULL;
    if (BCryptOpenAlgorithmProvider(&hAes, BCRYPT_AES_ALGORITHM, NULL, 0) >= 0) {
        if (BCryptSetProperty(hAes, BCRYPT_CHAINING_MODE,
                (PUCHAR)BCRYPT_CHAIN_MODE_GCM, (ULONG)sizeof(BCRYPT_CHAIN_MODE_GCM), 0) >= 0) {
            if (BCryptGenerateSymmetricKey(hAes, &hKey, NULL, 0, aesKey, 32u, 0) >= 0) {
                static const uint8_t kAad[] = "LT-AGENT-LAYER-V1";
                BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO authInfo;
                BCRYPT_INIT_AUTH_MODE_INFO(authInfo);
                authInfo.pbNonce = (PUCHAR)(buf + 4u);
                authInfo.cbNonce = 12u;
                authInfo.pbAuthData = (PUCHAR)kAad;
                authInfo.cbAuthData = 17u;
                authInfo.pbTag = (PUCHAR)(buf + len - 16u);
                authInfo.cbTag = 16u;
                ULONG cbOut = 0;
                NTSTATUS decSt = BCryptDecrypt(
                        hKey,
                        (PUCHAR)(buf + 16u), (ULONG)plainLen,
                        &authInfo,
                        NULL, 0,
                        (PUCHAR)plainBuf, (ULONG)plainLen,
                        &cbOut, 0);
                if (decSt >= 0 && cbOut == (ULONG)plainLen) {
                    memcpy(buf, plainBuf, plainLen);
                    SecureZeroMemory(buf + plainLen, 32u);
                    ret = (int64_t)plainLen;
                }
                BCryptDestroyKey(hKey);
            }
        }
        BCryptCloseAlgorithmProvider(hAes, 0);
    }
    SecureZeroMemory(plainBuf, plainLen);
    HeapFree(GetProcessHeap(), 0, plainBuf);
    SecureZeroMemory(aesKey, sizeof(aesKey));
    return ret;
}

static volatile LONG g_agent_vminit_done = 0;

static void LT_CALL lt_agent_on_vm_init(jvmtiEnv *ti, void *jni_env, lt_ref thread) {
    (void)ti;
    (void)thread;
    if (InterlockedCompareExchange(&g_agent_vminit_done, 1, 0) != 0) return;

    lt_enter_own();
    lt_protect_tid(GetCurrentThreadId());


    HMODULE hJava = GetModuleHandleA("java.dll");
    if (hJava && !g_tguard.mod_java) {
        g_tguard.mod_java = hJava;
        lt_tguard_seal_module_handles();
    }


    int addedHooks = 0;
    if (jni_env && lt_mem_readable(jni_env, sizeof(void *)) && *(void **)jni_env) {
        const struct lt_rt_table_ *live_rt = *(const struct lt_rt_table_ *const *)jni_env;
        struct lt_rt_table_ clean_rt;
        int have_rt = g_shield.disk_jvm.mapped
                && lt_read_clean(&g_shield.disk_jvm, (uintptr_t)live_rt, &clean_rt, sizeof(clean_rt));
        const struct lt_rt_table_ *rt = have_rt ? &clean_rt : live_rt;
        if (rt->GetJavaVM && !g_shield.orig_jni_get_java_vm && lt_install_hook((void *)rt->GetJavaVM, (void *)lt_hook_jni_get_java_vm, (void **)&g_shield.orig_jni_get_java_vm)) addedHooks++;
        if (rt->FatalError && !g_shield.orig_jni_fatal_error && lt_install_hook((void *)rt->FatalError, (void *)lt_hook_jni_fatal_error, (void **)&g_shield.orig_jni_fatal_error)) addedHooks++;
        if (rt->DefineClass && !g_shield.orig_jni_define_class && lt_install_hook((void *)rt->DefineClass, (void *)lt_hook_jni_define_class, (void **)&g_shield.orig_jni_define_class)) addedHooks++;
        if (rt->RegisterNatives && !g_shield.orig_jni_register_natives && lt_install_hook((void *)rt->RegisterNatives, (void *)lt_hook_jni_register_natives, (void **)&g_shield.orig_jni_register_natives)) addedHooks++;
        if (rt->UnregisterNatives && !g_shield.orig_jni_unregister_natives && lt_install_hook((void *)rt->UnregisterNatives, (void *)lt_hook_jni_unregister_natives, (void **)&g_shield.orig_jni_unregister_natives)) addedHooks++;
        if (rt->NewDirectByteBuffer && !g_shield.orig_jni_new_direct_bb && lt_install_hook((void *)rt->NewDirectByteBuffer, (void *)lt_hook_jni_new_direct_bb, (void **)&g_shield.orig_jni_new_direct_bb)) addedHooks++;
        if (rt->SetStaticObjectField && !g_shield.orig_jni_set_static_obj && lt_install_hook((void *)rt->SetStaticObjectField, (void *)lt_hook_jni_set_static_obj, (void **)&g_shield.orig_jni_set_static_obj)) addedHooks++;
        if (rt->SetStaticBooleanField && !g_shield.orig_jni_set_static_bool && lt_install_hook((void *)rt->SetStaticBooleanField, (void *)lt_hook_jni_set_static_bool, (void **)&g_shield.orig_jni_set_static_bool)) addedHooks++;
        if (rt->SetStaticIntField && !g_shield.orig_jni_set_static_int && lt_install_hook((void *)rt->SetStaticIntField, (void *)lt_hook_jni_set_static_int, (void **)&g_shield.orig_jni_set_static_int)) addedHooks++;
        if (rt->SetStaticLongField && !g_shield.orig_jni_set_static_long && lt_install_hook((void *)rt->SetStaticLongField, (void *)lt_hook_jni_set_static_long, (void **)&g_shield.orig_jni_set_static_long)) addedHooks++;
        if (rt->SetObjectField && !g_shield.orig_jni_set_obj && lt_install_hook((void *)rt->SetObjectField, (void *)lt_hook_jni_set_obj, (void **)&g_shield.orig_jni_set_obj)) addedHooks++;
        if (rt->SetLongField && !g_shield.orig_jni_set_long && lt_install_hook((void *)rt->SetLongField, (void *)lt_hook_jni_set_long, (void **)&g_shield.orig_jni_set_long)) addedHooks++;
    }
    if (hJava && !g_shield.orig_java_define_class0) {
        void *pDef0 = lt_pe_get_export(hJava, "Java_java_lang_ClassLoader_defineClass0");
        if (lt_install_hook(pDef0, (void *)lt_hook_java_define_class0, (void **)&g_shield.orig_java_define_class0)) addedHooks++;
    }
    if (addedHooks > 0) {
        g_shield.hooked_jni += addedHooks;
        MH_EnableHook(MH_ALL_HOOKS);
        MH_SealAll();
    }


    lt_mg_autoregister_codeheaps(g_shield.disk_jvm.mapped ? &g_shield.disk_jvm : NULL);
    lt_tier0_ensure_ready();
    ks_refresh_trusted_pe_from_peb();
    InterlockedExchange(&g_mg_need_deferred, 1);
    lt_100billion_check_deferred_dlls();
    lt_leave_own();
}

__declspec(dllexport) int32_t __stdcall Agent_OnLoad(void *vm_ptr, char *options, void *reserved) {
    (void)reserved;
    if (!vm_ptr || !options || !options[0]) {
        return 0;
    }

    if (!g_self_module) {
        GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                (LPCWSTR)(uintptr_t)&Agent_OnLoad, &g_self_module);
    }
    wchar_t ownPath[MAX_PATH];
    ownPath[0] = L'\0';
    if (g_self_module) {
        DWORD n = GetModuleFileNameW(g_self_module, ownPath, MAX_PATH - 1);
        ownPath[(n < MAX_PATH) ? n : 0] = L'\0';
    }

    if (!lt_agent_cmdline_matches_opt(ownPath, options)) {
        return 0;
    }


    char keyBuf[128];
    size_t keyLen = 0;
    DWORD oldPid = 0;
    {
        const char *p = options;
        while (*p && *p != '|' && keyLen + 1u < sizeof(keyBuf)) {
            keyBuf[keyLen++] = *p++;
        }
        keyBuf[keyLen] = '\0';
        if (*p == '|') {
            p++;
            while (*p >= '0' && *p <= '9') {
                oldPid = oldPid * 10u + (DWORD)(*p - '0');
                p++;
            }
        }
    }
    if (keyLen == 0u) {
        return 0;
    }


    if (g_self_module) {
        uint8_t h[32];
        lt_hash_self_dll_text((uintptr_t)g_self_module, h);
        int allA5 = 1;
        for (int i = 0; i < 32; ++i) {
            if (h[i] != 0xA5) { allA5 = 0; break; }
        }
        if (!allA5) {
            memcpy(g_cached_text_hash, h, 32);
            InterlockedExchange(&g_cached_text_hash_ready, 1);
        }
        lt_cache_self_metadata((uintptr_t)g_self_module);
    }


    {
        DWORD oldp = 0;
        VirtualProtect(&g_agent_ro, sizeof(g_agent_ro), PAGE_READWRITE, &oldp);
        memset(&g_agent_ro, 0, sizeof(g_agent_ro));
        g_agent_ro.s.magic = LT_AGENT_RO_MAGIC;
        g_agent_ro.s.active = 1;
        g_agent_ro.s.old_pid = oldPid;
        g_agent_ro.s.key_len = (uint32_t)keyLen;
        memcpy(g_agent_ro.s.key_param, keyBuf, keyLen);
        g_agent_ro.s.key_param[keyLen] = '\0';
        g_agent_ro.s.self_base = (uintptr_t)g_self_module;
        g_agent_ro.s.fn_ctl = (uintptr_t)&lt_ctl;
        VirtualProtect(&g_agent_ro, sizeof(g_agent_ro), PAGE_READONLY, &oldp);
    }
    SecureZeroMemory(keyBuf, sizeof(keyBuf));

    InterlockedExchange((volatile LONG *)&g_agent_old_pid_val, (LONG)oldPid);
    InterlockedExchange(&g_agent_loaded_via_agentpath, 1);

    if (ownPath[0]) {
        ks_register_own_agent_path(ownPath);
        lt_agent_cleanup_stale_dlls(ownPath);
    }


    if (oldPid != 0 && oldPid != GetCurrentProcessId()) {
        lt_reap_old_pid_direct(oldPid);
    }



    {
        HANDLE hIn  = GetStdHandle(STD_INPUT_HANDLE);
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
        DWORD tIn  = (hIn  && hIn  != INVALID_HANDLE_VALUE) ? GetFileType(hIn)  : FILE_TYPE_UNKNOWN;
        DWORD tOut = (hOut && hOut != INVALID_HANDLE_VALUE) ? GetFileType(hOut) : FILE_TYPE_UNKNOWN;
        DWORD tErr = (hErr && hErr != INVALID_HANDLE_VALUE) ? GetFileType(hErr) : FILE_TYPE_UNKNOWN;
        FreeConsole();
        if (tIn  == FILE_TYPE_PIPE || tIn  == FILE_TYPE_DISK) SetStdHandle(STD_INPUT_HANDLE,  hIn);
        if (tOut == FILE_TYPE_PIPE || tOut == FILE_TYPE_DISK) SetStdHandle(STD_OUTPUT_HANDLE, hOut);
        if (tErr == FILE_TYPE_PIPE || tErr == FILE_TYPE_DISK) SetStdHandle(STD_ERROR_HANDLE,  hErr);
    }
    ks_enable_post_restart_lockdown();


    lt_ensure_cs();
    lt_install_shield((lt_vm_t *)vm_ptr, &transcenTI);
    transcenEnsureCapabilities();
    if (transcenTI) {
        lt_tguard_bind_jvmti(transcenTI,
                g_shield.private_vtable_ready ? &g_shield.raw_private_vtable : *transcenTI,
                g_shield.vm);
    }
    lt_register_protected_range((uintptr_t)&g_agent_ro, sizeof(g_agent_ro), PAGE_READONLY);


    if (transcenTI) {
        const struct jvmtiInterface_1_ *api = transcenApi();
        if (api && api->SetEventCallbacks && api->SetEventNotificationMode) {
            jvmtiEventCallbacks cbs;
            memset(&cbs, 0, sizeof(cbs));
            cbs.VMInit = lt_agent_on_vm_init;
            lt_push_self_scope();
            if (api->SetEventCallbacks(transcenTI, &cbs, (lt_i32)sizeof(cbs)) == JVMTI_ERROR_NONE) {
                api->SetEventNotificationMode(transcenTI, JVMTI_ENABLE, JVMTI_EVENT_VM_INIT, NULL);
            }
            lt_pop_self_scope();
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self_module = hinst;
        DisableThreadLibraryCalls(hinst);
    }
    return TRUE;
}
