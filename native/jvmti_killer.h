#ifndef TRANSCEN_JVMTI_KILLER_H
#define TRANSCEN_JVMTI_KILLER_H

#ifndef LESSIER_JVM_DISK_TABLE_H
#define LESSIER_JVM_DISK_TABLE_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "lt_jvmti_abi.h"
#include "lt_vm_sys.h"
#include <stdint.h>
#include <string.h>
#include "hde64.h"

typedef struct {
    HMODULE module;
    uintptr_t base;
    uintptr_t end;
    uint32_t image_size;
    uint32_t data_rva;
    uint32_t data_size;
    uint32_t pdata_rva;
    uint32_t pdata_size;
    uint8_t *mapped;
} lt_disk_jvm_t;

typedef struct {
    size_t offset;
    uintptr_t target;
    int is_jmp;
} lt_call_site_t;

typedef struct {
    void *ctor;
    void *vftable;
    void *doit;
    void *doit_prologue;
    void *doit_epilogue;
    void *vmthread_execute;
    void *redefine_single_class;
    void *load_new_class_versions;
    void *create_from_stream;
    uintptr_t should_post_cflh_flag;
} lt_vm_redef_targets_t;

static int lt_mem_readable(const void *addr, size_t len) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t cur;
    size_t rem;
    if (!addr || len == 0) return 0;
    cur = (uintptr_t)addr;
    rem = len;
    while (rem) {
        size_t avail, step;
        if (!lt_vm_query((const void *)cur, &mbi, sizeof(mbi))) return 0;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
        avail = mbi.RegionSize - (cur - (uintptr_t)mbi.BaseAddress);
        step = rem < avail ? rem : avail;
        if (!step) return 0;
        cur += step;
        rem -= step;
    }
    return 1;
}

static int lt_mem_writable(const void *addr, size_t len) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t cur;
    size_t rem;
    if (!addr || len == 0) return 0;
    cur = (uintptr_t)addr;
    rem = len;
    while (rem) {
        size_t avail, step;
        if (!lt_vm_query((const void *)cur, &mbi, sizeof(mbi))) return 0;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
        if (!(mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) {
            return 0;
        }
        avail = mbi.RegionSize - (cur - (uintptr_t)mbi.BaseAddress);
        step = rem < avail ? rem : avail;
        if (!step) return 0;
        cur += step;
        rem -= step;
    }
    return 1;
}

static int lt_is_jvmti_version(uint32_t ver) {
    return ((ver & (uint32_t)JVMTI_VERSION_MASK_INTERFACE_TYPE) == (uint32_t)JVMTI_VERSION_INTERFACE_JVMTI)
        && ((ver & 0x0FFF0000u) != 0);
}

static unsigned int lt_hde64_disasm_safe(const uint8_t *buf, size_t pos, size_t limit, hde64s *hs) {
    size_t rem;
    unsigned int ilen;
    if (!buf || !hs || pos >= limit) return 0;
    rem = limit - pos;
    if (rem >= 15u) {
        ilen = hde64_disasm(buf + pos, hs);
    } else {
        uint8_t tmp16[16];
        memset(tmp16, 0, sizeof(tmp16));
        memcpy(tmp16, buf + pos, rem);
        ilen = hde64_disasm(tmp16, hs);
    }
    return (ilen && ilen <= rem) ? ilen : 0;
}

static int lt_in_jvm(const lt_disk_jvm_t *img, uintptr_t addr) {
    return img && img->mapped && addr >= img->base && addr < img->end;
}

static int lt_in_jvm_ptr(const lt_disk_jvm_t *img, const void *p) {
    return lt_in_jvm(img, (uintptr_t)p);
}

static int lt_read_clean(const lt_disk_jvm_t *img, uintptr_t live_addr, void *dst, size_t len) {
    uintptr_t rva;
    if (!img || !img->mapped || live_addr < img->base) return 0;
    rva = live_addr - img->base;
    if (rva >= img->image_size || len > img->image_size - rva) return 0;
    memcpy(dst, img->mapped + rva, len);
    return 1;
}

static const uint8_t *lt_clean_ptr(const lt_disk_jvm_t *img, uintptr_t live_addr, size_t min_bytes) {
    uintptr_t rva;
    if (!img || !img->mapped || live_addr < img->base) return NULL;
    rva = live_addr - img->base;
    if (rva >= img->image_size || min_bytes > img->image_size - rva) return NULL;
    return img->mapped + rva;
}

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    PWSTR Buffer;
} lt_unicode_string_t;

typedef struct {
    ULONG Length;
    HANDLE RootDirectory;
    lt_unicode_string_t *ObjectName;
    ULONG Attributes;
    PVOID SecurityDescriptor;
    PVOID SecurityQualityOfService;
} lt_object_attributes_t;

typedef struct {
    union {
        LONG Status;
        PVOID Pointer;
    };
    ULONG_PTR Information;
} lt_io_status_block_t;

typedef struct {
    LARGE_INTEGER AllocationSize;
    LARGE_INTEGER EndOfFile;
    ULONG NumberOfLinks;
    BOOLEAN DeletePending;
    BOOLEAN Directory;
    USHORT Pad;
} lt_file_standard_info_t;

__attribute__((naked, noinline))
static LONG NTAPI lt_sys_nt_open_file(
        PHANDLE FileHandle, ACCESS_MASK DesiredAccess, lt_object_attributes_t *ObjectAttributes,
        lt_io_status_block_t *IoStatusBlock, ULONG ShareAccess, ULONG OpenOptions) {
    __asm__ __volatile__(
        "movq %rcx, %r10\n\t"
        "movl g_lt_ssn_page+0x3C(%rip), %eax\n\t"
        "syscall\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noinline))
static LONG NTAPI lt_sys_nt_query_info_file(
        HANDLE FileHandle, lt_io_status_block_t *IoStatusBlock, PVOID FileInformation,
        ULONG Length, ULONG FileInformationClass) {
    __asm__ __volatile__(
        "movq %rcx, %r10\n\t"
        "movl g_lt_ssn_page+0x40(%rip), %eax\n\t"
        "syscall\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noinline))
static LONG NTAPI lt_sys_nt_read_file(
        HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
        lt_io_status_block_t *IoStatusBlock, PVOID Buffer, ULONG Length,
        PLARGE_INTEGER ByteOffset, PULONG Key) {
    __asm__ __volatile__(
        "movq %rcx, %r10\n\t"
        "movl g_lt_ssn_page+0x44(%rip), %eax\n\t"
        "syscall\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noinline))
static LONG NTAPI lt_sys_nt_close(HANDLE Handle) {
    __asm__ __volatile__(
        "movq %rcx, %r10\n\t"
        "movl g_lt_ssn_page+0x48(%rip), %eax\n\t"
        "syscall\n\t"
        "ret\n\t"
    );
}

static uint8_t *lt_get_peb(void) {
    uint8_t *peb = NULL;
    __asm__ __volatile__("movq %%gs:0x60, %0" : "=r"(peb));
    return peb;
}

static HMODULE lt_peb_find_module(const wchar_t *base_name_ci, wchar_t *out_full_path, size_t out_cap) {
    uint8_t *peb = lt_get_peb();
    uint8_t *ldr, *head, *cur;
    int guard = 0;
    if (out_full_path && out_cap > 0) out_full_path[0] = L'\0';
    if (!peb || !lt_mem_readable(peb + 0x18, 8)) return NULL;
    ldr = *(uint8_t *const *)(peb + 0x18);
    if (!ldr || !lt_mem_readable(ldr + 0x10, 16)) return NULL;
    head = ldr + 0x10;
    cur = *(uint8_t *const *)head;
    while (cur && cur != head && guard++ < 512) {
        if (!lt_mem_readable(cur, 0x68)) break;
        {
            void *dll_base = *(void *const *)(cur + 0x30);
            USHORT full_len = *(const USHORT *)(cur + 0x48);
            const wchar_t *full_buf = *(const wchar_t *const *)(cur + 0x50);
            USHORT base_len = *(const USHORT *)(cur + 0x58);
            const wchar_t *base_buf = *(const wchar_t *const *)(cur + 0x60);
            if (dll_base && base_buf && base_len > 0 && lt_mem_readable(base_buf, base_len)) {
                size_t chars = base_len / sizeof(wchar_t);
                size_t want_len = wcslen(base_name_ci);
                if (chars == want_len && _wcsnicmp(base_buf, base_name_ci, chars) == 0) {
                    if (out_full_path && out_cap > 1 && full_buf && full_len > 0 && lt_mem_readable(full_buf, full_len)) {
                        size_t fchars = full_len / sizeof(wchar_t);
                        if (fchars >= out_cap) fchars = out_cap - 1;
                        memcpy(out_full_path, full_buf, fchars * sizeof(wchar_t));
                        out_full_path[fchars] = L'\0';
                    }
                    return (HMODULE)dll_base;
                }
            }
        }
        cur = *(uint8_t *const *)cur;
    }
    return NULL;
}

static const uint8_t *lt_pe_mem_export(HMODULE mod, const char *name) {
    const uint8_t *base = (const uint8_t *)mod;
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_DATA_DIRECTORY *dir;
    const IMAGE_EXPORT_DIRECTORY *exp;
    const uint32_t *names, *funcs;
    const uint16_t *ords;
    uint32_t i;
    if (!base || !name || !lt_mem_readable(base, sizeof(IMAGE_DOS_HEADER))) return NULL;
    dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000) return NULL;
    if (!lt_mem_readable(base + dos->e_lfanew, sizeof(IMAGE_NT_HEADERS64))) return NULL;
    nt = (const IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return NULL;
    dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir->VirtualAddress || !dir->Size) return NULL;
    {
        uint32_t img_sz = nt->OptionalHeader.SizeOfImage;
        if (img_sz < sizeof(IMAGE_DOS_HEADER) || dir->VirtualAddress >= img_sz
                || (size_t)dir->VirtualAddress + sizeof(IMAGE_EXPORT_DIRECTORY) > img_sz) return NULL;
        exp = (const IMAGE_EXPORT_DIRECTORY *)(base + dir->VirtualAddress);
        if (!lt_mem_readable(exp, sizeof(IMAGE_EXPORT_DIRECTORY))) return NULL;
        if (!exp->AddressOfNames || !exp->AddressOfFunctions || !exp->AddressOfNameOrdinals) return NULL;
        if (exp->NumberOfNames == 0 || exp->NumberOfFunctions == 0) return NULL;
        if ((size_t)exp->AddressOfNames + (size_t)exp->NumberOfNames * sizeof(uint32_t) > img_sz
                || (size_t)exp->AddressOfNameOrdinals + (size_t)exp->NumberOfNames * sizeof(uint16_t) > img_sz
                || (size_t)exp->AddressOfFunctions + (size_t)exp->NumberOfFunctions * sizeof(uint32_t) > img_sz) {
            return NULL;
        }
        names = (const uint32_t *)(base + exp->AddressOfNames);
        funcs = (const uint32_t *)(base + exp->AddressOfFunctions);
        ords  = (const uint16_t *)(base + exp->AddressOfNameOrdinals);
        if (!lt_mem_readable(names, (size_t)exp->NumberOfNames * sizeof(uint32_t))
                || !lt_mem_readable(ords, (size_t)exp->NumberOfNames * sizeof(uint16_t))
                || !lt_mem_readable(funcs, (size_t)exp->NumberOfFunctions * sizeof(uint32_t))) {
            return NULL;
        }
        {
            size_t want_len = strlen(name);
            for (i = 0; i < exp->NumberOfNames; ++i) {
                uint32_t name_rva = names[i];
                if (name_rva >= img_sz || want_len + 1u > img_sz - name_rva) continue;
                if (!lt_mem_readable(base + name_rva, want_len + 1u)) continue;
                if (memcmp(base + name_rva, name, want_len + 1u) == 0) {
                    uint16_t ord = ords[i];
                    uint32_t rva;
                    if (ord >= exp->NumberOfFunctions) return NULL;
                    rva = funcs[ord];
                    if (rva && rva < img_sz
                            && (rva < dir->VirtualAddress || (size_t)rva >= (size_t)dir->VirtualAddress + (size_t)dir->Size)) {
                        return base + rva;
                    }
                    return NULL;
                }
            }
        }
    }
    return NULL;
}

static int lt_is_clean_syscall_stub(const uint8_t *p, uint32_t *out_ssn) {
    if (!p || !lt_mem_readable(p, 8)) return 0;
    if (p[0] == 0x4C && p[1] == 0x8B && p[2] == 0xD1 && p[3] == 0xB8 && p[6] == 0x00 && p[7] == 0x00) {
        *out_ssn = (uint32_t)p[4] | ((uint32_t)p[5] << 8);
        return 1;
    }
    return 0;
}

static uint32_t lt_resolve_nt_ssn(HMODULE ntdll, const char *name) {
    const uint8_t *stub = lt_pe_mem_export(ntdll, name);
    uint32_t ssn = 0xFFFFFFFFu;
    int k;
    if (!stub) return 0xFFFFFFFFu;
    if (lt_is_clean_syscall_stub(stub, &ssn)) return ssn;

    for (k = 1; k <= 64; ++k) {
        if (lt_is_clean_syscall_stub(stub - (size_t)k * 32u, &ssn)) {
            return ssn + (uint32_t)k;
        }
        if (lt_is_clean_syscall_stub(stub + (size_t)k * 32u, &ssn) && ssn >= (uint32_t)k) {
            return ssn - (uint32_t)k;
        }
    }
    return 0xFFFFFFFFu;
}

static uint8_t *lt_read_file_direct_syscall(const wchar_t *win_path, size_t *out_len) {
    wchar_t nt_path[MAX_PATH * 4 + 8];
    size_t plen;
    lt_unicode_string_t us;
    lt_object_attributes_t oa;
    lt_io_status_block_t iosb;
    lt_file_standard_info_t fsi;
    HANDLE hf = NULL;
    uint8_t *buf = NULL;
    size_t fsz, total = 0;
    LONG st;

    if (out_len) *out_len = 0;
    if (!win_path || !win_path[0]) return NULL;
    lt_vm_init_ssns();
    if (g_lt_ro_ssn_open_file < 0 || g_lt_ro_ssn_query_file < 0
            || g_lt_ro_ssn_read_file < 0 || g_lt_ro_ssn_close < 0) {
        return NULL;
    }

    plen = wcslen(win_path);
    if (plen >= MAX_PATH * 4) return NULL;
    if (plen >= 4 && win_path[0] == L'\\' && win_path[1] == L'?' && win_path[2] == L'?' && win_path[3] == L'\\') {
        memcpy(nt_path, win_path, (plen + 1) * sizeof(wchar_t));
    } else if (plen >= 4 && win_path[0] == L'\\' && win_path[1] == L'\\' && win_path[2] == L'?' && win_path[3] == L'\\') {
        nt_path[0] = L'\\'; nt_path[1] = L'?'; nt_path[2] = L'?'; nt_path[3] = L'\\';
        memcpy(nt_path + 4, win_path + 4, (plen - 3) * sizeof(wchar_t));
    } else {
        nt_path[0] = L'\\'; nt_path[1] = L'?'; nt_path[2] = L'?'; nt_path[3] = L'\\';
        memcpy(nt_path + 4, win_path, (plen + 1) * sizeof(wchar_t));
        plen += 4;
    }

    us.Length = (USHORT)(plen * sizeof(wchar_t));
    us.MaximumLength = (USHORT)((plen + 1) * sizeof(wchar_t));
    us.Buffer = nt_path;
    memset(&oa, 0, sizeof(oa));
    oa.Length = sizeof(oa);
    oa.ObjectName = &us;
    oa.Attributes = 0x00000040u;
    memset(&iosb, 0, sizeof(iosb));

    st = lt_sys_nt_open_file(&hf, 0x00100001u ,
            &oa, &iosb, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            0x00000060u );
    if (st < 0 || !hf) return NULL;

    memset(&fsi, 0, sizeof(fsi));
    memset(&iosb, 0, sizeof(iosb));
    st = lt_sys_nt_query_info_file(hf, &iosb, &fsi, (ULONG)sizeof(fsi), 5u );
    if (st < 0 || fsi.EndOfFile.QuadPart < 0x1000 || fsi.EndOfFile.QuadPart > 128LL * 1024 * 1024) {
        lt_sys_nt_close(hf);
        return NULL;
    }
    fsz = (size_t)fsi.EndOfFile.QuadPart;
    buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, fsz);
    if (!buf) {
        lt_sys_nt_close(hf);
        return NULL;
    }
    while (total < fsz) {
        LARGE_INTEGER off;
        ULONG chunk = (ULONG)((fsz - total) > (4u * 1024u * 1024u) ? (4u * 1024u * 1024u) : (fsz - total));
        off.QuadPart = (LONGLONG)total;
        memset(&iosb, 0, sizeof(iosb));
        st = lt_sys_nt_read_file(hf, NULL, NULL, NULL, &iosb, buf + total, chunk, &off, NULL);
        if (st < 0 || iosb.Information == 0) break;
        total += (size_t)iosb.Information;
    }
    lt_sys_nt_close(hf);
    if (total != fsz) {
        HeapFree(GetProcessHeap(), 0, buf);
        return NULL;
    }
    if (out_len) *out_len = fsz;
    return buf;
}

static int lt_load_disk_jvm_image(lt_disk_jvm_t *out) {
    HMODULE jvm;
    wchar_t path[MAX_PATH * 4];
    DWORD n, total, chunk;
    HANDLE hf;
    LARGE_INTEGER fsz;
    size_t file_len = 0;
    uint8_t *file_buf = NULL, *mapped;
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_SECTION_HEADER *sec;
    uint32_t img_size, hdr_size, data_rva = 0, data_size = 0;
    uintptr_t live_base;
    intptr_t delta;
    IMAGE_DATA_DIRECTORY reloc_dir;
    WORD i;

    if (!out) return 0;
    if (out->mapped && out->base) return 1;

    path[0] = L'\0';
    jvm = lt_peb_find_module(L"jvm.dll", path, sizeof(path) / sizeof(path[0]));
    if (!jvm) {
        jvm = GetModuleHandleW(L"jvm.dll");
    }
    if (!jvm) return 0;
    if (!path[0]) {
        n = GetModuleFileNameW(jvm, path, (DWORD)(sizeof(path) / sizeof(path[0])));
        if (n == 0 || n >= (DWORD)(sizeof(path) / sizeof(path[0]))) return 0;
    }


    file_buf = lt_read_file_direct_syscall(path, &file_len);
    if (!file_buf) {
        hf = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE | FILE_SHARE_WRITE,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hf == INVALID_HANDLE_VALUE) return 0;
        if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart < 0x1000 || fsz.QuadPart > 128LL * 1024 * 1024) {
            CloseHandle(hf);
            return 0;
        }
        file_len = (size_t)fsz.QuadPart;
        file_buf = (uint8_t *)HeapAlloc(GetProcessHeap(), 0, file_len);
        if (!file_buf) {
            CloseHandle(hf);
            return 0;
        }
        total = 0;
        while (total < (DWORD)file_len) {
            chunk = 0;
            if (!ReadFile(hf, file_buf + total, (DWORD)file_len - total, &chunk, NULL) || chunk == 0) break;
            total += chunk;
        }
        CloseHandle(hf);
        if (total != (DWORD)file_len) {
            HeapFree(GetProcessHeap(), 0, file_buf);
            return 0;
        }
    }

    dos = (const IMAGE_DOS_HEADER *)file_buf;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 ||
        (size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS64) > file_len) {
        HeapFree(GetProcessHeap(), 0, file_buf);
        return 0;
    }
    nt = (const IMAGE_NT_HEADERS64 *)(file_buf + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        HeapFree(GetProcessHeap(), 0, file_buf);
        return 0;
    }


    if (lt_mem_readable((const void *)jvm, sizeof(IMAGE_DOS_HEADER))) {
        const IMAGE_DOS_HEADER *ldos = (const IMAGE_DOS_HEADER *)jvm;
        if (ldos->e_magic == IMAGE_DOS_SIGNATURE && ldos->e_lfanew > 0 && ldos->e_lfanew < 0x1000
                && lt_mem_readable((const uint8_t *)jvm + ldos->e_lfanew, sizeof(IMAGE_NT_HEADERS64))) {
            const IMAGE_NT_HEADERS64 *lnt = (const IMAGE_NT_HEADERS64 *)((const uint8_t *)jvm + ldos->e_lfanew);
            if (lnt->Signature == IMAGE_NT_SIGNATURE
                    && (nt->OptionalHeader.SizeOfImage != lnt->OptionalHeader.SizeOfImage
                        || nt->FileHeader.NumberOfSections != lnt->FileHeader.NumberOfSections
                        || nt->FileHeader.TimeDateStamp != lnt->FileHeader.TimeDateStamp)) {
                HeapFree(GetProcessHeap(), 0, file_buf);
                return 0;
            }
        }
    }

    img_size = nt->OptionalHeader.SizeOfImage;
    hdr_size = nt->OptionalHeader.SizeOfHeaders;
    if (img_size < hdr_size || hdr_size > (uint32_t)file_len) {
        HeapFree(GetProcessHeap(), 0, file_buf);
        return 0;
    }

    mapped = (uint8_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, img_size);
    if (!mapped) {
        HeapFree(GetProcessHeap(), 0, file_buf);
        return 0;
    }
    memcpy(mapped, file_buf, hdr_size);

    sec = IMAGE_FIRST_SECTION(nt);
    if ((const uint8_t *)sec < file_buf
            || (size_t)((const uint8_t *)sec - file_buf) + (size_t)nt->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER) > file_len
            || (size_t)((const uint8_t *)sec - file_buf) + (size_t)nt->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER) > hdr_size) {
        HeapFree(GetProcessHeap(), 0, mapped);
        HeapFree(GetProcessHeap(), 0, file_buf);
        return 0;
    }
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        uint32_t va = sec[i].VirtualAddress;
        uint32_t file_off = sec[i].PointerToRawData;
        uint32_t file_sz = sec[i].SizeOfRawData;
        if (file_off < (uint32_t)file_len && va < img_size) {
            uint32_t rem_file = (uint32_t)file_len - file_off;
            uint32_t copy_len = file_sz < rem_file ? file_sz : rem_file;
            if (copy_len > img_size - va) copy_len = img_size - va;
            if (copy_len > 0) memcpy(mapped + va, file_buf + file_off, copy_len);
        }
        if (memcmp(sec[i].Name, ".data", 5) == 0 && sec[i].Name[5] == '\0' && va < img_size) {
            uint32_t dsz = sec[i].Misc.VirtualSize > file_sz ? sec[i].Misc.VirtualSize : file_sz;
            if (dsz > img_size - va) dsz = img_size - va;
            data_rva = va;
            data_size = dsz;
        }
    }

    live_base = (uintptr_t)jvm;
    delta = (intptr_t)(live_base - nt->OptionalHeader.ImageBase);
    reloc_dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (delta != 0 && reloc_dir.VirtualAddress != 0 && reloc_dir.VirtualAddress < img_size
            && reloc_dir.Size >= sizeof(IMAGE_BASE_RELOCATION)) {
        size_t off = (size_t)reloc_dir.VirtualAddress;
        size_t end_off = off + (size_t)reloc_dir.Size;
        if (end_off < off || end_off > (size_t)img_size) end_off = (size_t)img_size;
        while (off + sizeof(IMAGE_BASE_RELOCATION) <= end_off) {
            const IMAGE_BASE_RELOCATION *blk = (const IMAGE_BASE_RELOCATION *)(mapped + off);
            size_t count, k;
            const uint16_t *entries;
            if (blk->SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION) || blk->SizeOfBlock > end_off - off) break;
            count = (blk->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(uint16_t);
            entries = (const uint16_t *)(blk + 1);
            for (k = 0; k < count; ++k) {
                uint16_t type = entries[k] >> 12;
                uint16_t page_off = entries[k] & 0x0FFFu;
                size_t target_rva = (size_t)blk->VirtualAddress + (size_t)page_off;
                if (type == IMAGE_REL_BASED_DIR64 && target_rva <= (size_t)img_size && (size_t)img_size - target_rva >= 8u) {
                    uintptr_t val = 0;
                    memcpy(&val, mapped + target_rva, 8);
                    val = (uintptr_t)((intptr_t)val + delta);
                    memcpy(mapped + target_rva, &val, 8);
                } else if (type == IMAGE_REL_BASED_HIGHLOW && target_rva <= (size_t)img_size && (size_t)img_size - target_rva >= 4u) {
                    uint32_t val = 0;
                    memcpy(&val, mapped + target_rva, 4);
                    val = (uint32_t)((int64_t)val + delta);
                    memcpy(mapped + target_rva, &val, 4);
                }
            }
            off += blk->SizeOfBlock;
        }
    }

    out->pdata_rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress;
    out->pdata_size = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;
    HeapFree(GetProcessHeap(), 0, file_buf);
    out->module = jvm;
    out->base = live_base;
    out->end = live_base + img_size;
    out->image_size = img_size;
    out->data_rva = data_rva;
    out->data_size = data_size;
    out->mapped = mapped;
    return 1;
}

static int lt_unwind_chains_to_range(const lt_disk_jvm_t *img, uint32_t unwind_rva,
                                     uint32_t root_begin, uint32_t cur_end) {
    uint32_t u_rva = unwind_rva;
    int hop;
    if (!img || !img->mapped) return 0;
    for (hop = 0; hop < 8; ++hop) {
        const uint8_t *ui;
        uint8_t flags, code_count;
        size_t chain_off;
        IMAGE_RUNTIME_FUNCTION_ENTRY chain;
        if ((u_rva & 1u) != 0 || (size_t)u_rva + 4u > img->image_size) return 0;
        ui = img->mapped + u_rva;
        flags = (uint8_t)((ui[0] >> 3) & 0x1Fu);
        if ((flags & 0x04u) == 0) return 0;
        code_count = ui[2];
        chain_off = (size_t)u_rva + 4u + (((size_t)code_count + 1u) & ~(size_t)1u) * 2u;
        if (chain_off + sizeof(IMAGE_RUNTIME_FUNCTION_ENTRY) > img->image_size) return 0;
        memcpy(&chain, img->mapped + chain_off, sizeof(chain));
        if (chain.BeginAddress >= root_begin && chain.BeginAddress < cur_end) return 1;
        u_rva = chain.UnwindInfoAddress;
    }
    return 0;
}

static int lt_validate_jvmti_table(const lt_disk_jvm_t *img, const struct jvmtiInterface_1_ *tbl) {
    const void *const *slots = (const void *const *)tbl;
    size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
    int valid = 0;
    size_t i;
    if (tbl->reserved1 != NULL || tbl->reserved67 != NULL || tbl->reserved105 != NULL) return 0;
    if (!lt_in_jvm_ptr(img, (const void *)tbl->SetEventNotificationMode) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->AddCapabilities) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->GetLoadedClasses) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->RedefineClasses) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->RetransformClasses) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->DisposeEnvironment) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->SetEventCallbacks) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->GetBytecodes) ||
        !lt_in_jvm_ptr(img, (const void *)tbl->GetConstantPool)) {
        return 0;
    }
    for (i = 0; i < nslots; ++i) {
        if (slots[i] && lt_in_jvm_ptr(img, slots[i])) ++valid;
    }
    return valid >= 110;
}

static int lt_find_true_jvmti_vtable(const lt_disk_jvm_t *img,
                                     jvmtiEnv *sample_ti,
                                     struct jvmtiInterface_1_ *out_table,
                                     void **out_live_vtable_addr) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_SECTION_HEADER *sec;
    WORD s;

    if (!img || !img->mapped) return 0;
    if (sample_ti && lt_mem_readable(sample_ti, sizeof(void *))) {
        uintptr_t live_vt = (uintptr_t)(*sample_ti);
        if (lt_in_jvm(img, live_vt)) {
            struct jvmtiInterface_1_ cand;
            if (lt_read_clean(img, live_vt, &cand, sizeof(cand)) && lt_validate_jvmti_table(img, &cand)) {
                *out_table = cand;
                if (out_live_vtable_addr) *out_live_vtable_addr = (void *)live_vt;
                return 1;
            }
        }
    }

    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
    sec = IMAGE_FIRST_SECTION(nt);
    for (s = 0; s < nt->FileHeader.NumberOfSections; ++s) {
        uint32_t va, sz, off;
        if (memcmp(sec[s].Name, ".data", 5) != 0 && memcmp(sec[s].Name, ".rdata", 6) != 0) continue;
        va = sec[s].VirtualAddress;
        if (va >= img->image_size) continue;
        sz = sec[s].SizeOfRawData < (img->image_size - va) ? sec[s].SizeOfRawData : (img->image_size - va);
        if (sz < sizeof(struct jvmtiInterface_1_)) continue;
        for (off = 0; off + sizeof(struct jvmtiInterface_1_) <= sz; off += sizeof(void *)) {
            uintptr_t live_addr = img->base + va + off;
            struct jvmtiInterface_1_ cand;
            if (!lt_read_clean(img, live_addr, &cand, sizeof(cand))) break;
            if (lt_validate_jvmti_table(img, &cand)) {
                *out_table = cand;
                if (out_live_vtable_addr) *out_live_vtable_addr = (void *)live_addr;
                return 1;
            }
        }
    }
    return 0;
}

static void *lt_find_true_vm_get_env(const lt_disk_jvm_t *img, lt_vm_t *vm) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_SECTION_HEADER *sec;
    WORD s;

    if (!img || !img->mapped || !vm || !lt_mem_readable(vm, sizeof(void *))) return NULL;
    {
        uintptr_t vt_addr = (uintptr_t)(*vm);
        if (lt_in_jvm(img, vt_addr)) {
            struct lt_vm_table_ clean_vt;
            if (lt_read_clean(img, vt_addr, &clean_vt, sizeof(clean_vt))) {
                void *fn = (void *)clean_vt.GetEnv;
                if (lt_in_jvm_ptr(img, fn)) return fn;
            }
        }
    }

    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
    sec = IMAGE_FIRST_SECTION(nt);
    for (s = 0; s < nt->FileHeader.NumberOfSections; ++s) {
        uint32_t va, sz, off;
        if (memcmp(sec[s].Name, ".data", 5) != 0 && memcmp(sec[s].Name, ".rdata", 6) != 0) continue;
        va = sec[s].VirtualAddress;
        if (va >= img->image_size) continue;
        sz = sec[s].SizeOfRawData < (img->image_size - va) ? sec[s].SizeOfRawData : (img->image_size - va);
        if (sz < sizeof(struct lt_vm_table_)) continue;
        for (off = 0; off + sizeof(struct lt_vm_table_) <= sz; off += sizeof(void *)) {
            struct lt_vm_table_ cand;
            if (!lt_read_clean(img, img->base + va + off, &cand, sizeof(cand))) break;
            if (cand.reserved0 == NULL && cand.reserved1 == NULL && cand.reserved2 == NULL &&
                lt_in_jvm_ptr(img, (const void *)cand.DestroyVM) &&
                lt_in_jvm_ptr(img, (const void *)cand.AttachThread) &&
                lt_in_jvm_ptr(img, (const void *)cand.DetachThread) &&
                lt_in_jvm_ptr(img, (const void *)cand.GetEnv) &&
                lt_in_jvm_ptr(img, (const void *)cand.AttachDaemon)) {
                uintptr_t ge = (uintptr_t)cand.GetEnv;
                const uint8_t *code = lt_clean_ptr(img, ge, 220);
                size_t pos;
                if (!code) continue;
                for (pos = 0; pos < 200; ) {
                    hde64s hs;
                    unsigned int ilen = lt_hde64_disasm_safe(code, pos, 220, &hs);
                    if (!ilen) break;
                    if (hs.opcode == 0xE9) {
                        uintptr_t tgt = ge + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
                        if (lt_in_jvm(img, tgt) && tgt != ge) return (void *)ge;
                    }
                    pos += ilen;
                }
            }
        }
    }
    return (*vm && lt_mem_readable(*vm, sizeof(struct lt_vm_table_))) ? (void *)(*vm)->GetEnv : NULL;
}

static size_t lt_scan_clean_calls(const lt_disk_jvm_t *img, void *fn, size_t max_bytes,
                                  lt_call_site_t *out, size_t max_out) {
    uintptr_t fn_addr;
    const uint8_t *p;
    size_t limit, pos, count = 0;

    if (!fn || !lt_in_jvm_ptr(img, fn) || !out || max_out == 0) return 0;
    fn_addr = (uintptr_t)fn;
    p = lt_clean_ptr(img, fn_addr, 16);
    if (!p) return 0;
    limit = (size_t)(img->end - fn_addr);
    if (limit > max_bytes) limit = max_bytes;

    for (pos = 0; pos < limit && count < max_out; ) {
        hde64s hs;
        unsigned int ilen;
        if (pos > 16 && p[pos] == 0xCC && pos + 1 < limit && p[pos + 1] == 0xCC) break;
        ilen = lt_hde64_disasm_safe(p, pos, limit, &hs);
        if (!ilen) break;
        if (hs.opcode == 0xE8 || hs.opcode == 0xE9) {
            uintptr_t tgt = fn_addr + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (lt_in_jvm(img, tgt) && (tgt < fn_addr || tgt >= fn_addr + limit)) {
                out[count].offset = pos;
                out[count].target = tgt;
                out[count].is_jmp = (hs.opcode == 0xE9);
                count++;
            }
        }
        pos += ilen;
    }
    return count;
}

static int lt_contains_target(const lt_call_site_t *list, size_t n, uintptr_t t) {
    size_t i;
    for (i = 0; i < n; ++i) {
        if (list[i].target == t) return 1;
    }
    return 0;
}

static int lt_contains_uptr(const uintptr_t *arr, size_t n, uintptr_t t) {
    size_t i;
    for (i = 0; i < n; ++i) {
        if (arr[i] == t) return 1;
    }
    return 0;
}

static void *lt_find_get_jvmti_interface(const lt_disk_jvm_t *img, void *vm_get_env) {
    lt_call_site_t sites[32];
    size_t n = lt_scan_clean_calls(img, vm_get_env, 240, sites, 32);
    size_t i;
    for (i = 0; i < n; ++i) {
        if (sites[i].is_jmp) return (void *)sites[i].target;
    }
    return NULL;
}

static size_t lt_collect_shared_wrapper_helpers(const lt_disk_jvm_t *img,
                                                const struct jvmtiInterface_1_ *vt,
                                                uintptr_t *shared_out,
                                                size_t max_shared) {
    lt_call_site_t a[64], b[64], c[64];
    size_t na = lt_scan_clean_calls(img, (void *)vt->RedefineClasses, 512, a, 64);
    size_t nb = lt_scan_clean_calls(img, (void *)vt->RetransformClasses, 512, b, 64);
    size_t nc = lt_scan_clean_calls(img, (void *)vt->DisposeEnvironment, 512, c, 64);
    size_t n_shared = 0, i;

    for (i = 0; i < na && n_shared < max_shared; ++i) {
        if (lt_contains_target(b, nb, a[i].target) &&
            lt_contains_target(c, nc, a[i].target) &&
            !lt_contains_uptr(shared_out, n_shared, a[i].target)) {
            shared_out[n_shared++] = a[i].target;
        }
    }
    return n_shared;
}

static void *lt_find_create_a_jvmti(const lt_disk_jvm_t *img,
                                    void *get_jvmti_if,
                                    const uintptr_t *shared_helpers,
                                    size_t n_shared) {
    lt_call_site_t sites[64];
    size_t n = lt_scan_clean_calls(img, get_jvmti_if, 320, sites, 64);
    void *candidate = NULL;
    size_t i;
    for (i = 0; i < n; ++i) {
        if (sites[i].is_jmp) continue;
        if (!lt_contains_uptr(shared_helpers, n_shared, sites[i].target)) {
            candidate = (void *)sites[i].target;
        }
    }
    return candidate;
}

static void *lt_find_internal_jvmti_method(const lt_disk_jvm_t *img,
                                           void *wrapper_fn,
                                           const uintptr_t *shared_helpers,
                                           size_t n_shared) {
    lt_call_site_t sites[64];
    size_t n = lt_scan_clean_calls(img, wrapper_fn, 560, sites, 64);
    uintptr_t exit_helper;
    size_t i;

    if (n == 0) return NULL;
    if (n >= 4 && n_shared >= 3) {
        exit_helper = shared_helpers[n_shared - 3];
        for (i = n; i-- > 1; ) {
            if (sites[i].target == exit_helper && !lt_contains_uptr(shared_helpers, n_shared, sites[i - 1].target)) {
                return (void *)sites[i - 1].target;
            }
        }
    }
    for (i = n; i-- > 0; ) {
        if (!sites[i].is_jmp && !lt_contains_uptr(shared_helpers, n_shared, sites[i].target)) {
            return (void *)sites[i].target;
        }
    }
    if (n <= 2) {
        for (i = n; i-- > 0; ) {
            if (sites[i].is_jmp && !lt_contains_uptr(shared_helpers, n_shared, sites[i].target)) {
                return (void *)sites[i].target;
            }
        }
    }
    return NULL;
}

static int lt_probe_vm_redef_ctor(const lt_disk_jvm_t *img, uintptr_t cand_ctor, uintptr_t cand_exec,
                                  lt_vm_redef_targets_t *out) {
    const uint8_t *p = lt_clean_ptr(img, cand_ctor, 160);
    size_t pos;
    if (!p) return 0;
    for (pos = 0; pos < 120; ) {
        hde64s hs;
        unsigned int ilen;
        if (pos > 8 && p[pos] == 0xCC && p[pos + 1] == 0xCC) break;
        ilen = hde64_disasm(p + pos, &hs);
        if (!ilen) break;
        if (hs.opcode == 0x8D && (hs.modrm & 0xC7) == 0x05) {
            uintptr_t vft_addr = cand_ctor + pos + ilen + (intptr_t)(int32_t)hs.disp.disp32;
            uintptr_t slots[9];
            if (lt_read_clean(img, vft_addr, slots, sizeof(slots))) {
                int code_ok = 0, k;
                const uint8_t *type_fn;
                for (k = 0; k < 9; ++k) if (lt_in_jvm(img, slots[k])) ++code_ok;
                type_fn = lt_clean_ptr(img, slots[3], 6);
                if (code_ok == 9 && type_fn && type_fn[0] == 0xB8 && type_fn[2] == 0x00 &&
                    type_fn[3] == 0x00 && type_fn[4] == 0x00 && type_fn[5] == 0xC3) {
                    out->ctor = (void *)cand_ctor;
                    out->vftable = (void *)vft_addr;
                    out->doit = (void *)slots[0];
                    out->doit_prologue = (void *)slots[1];
                    out->doit_epilogue = (void *)slots[2];
                    out->vmthread_execute = (void *)cand_exec;
                    return 1;
                }
            }
        }
        pos += ilen;
    }
    return 0;
}

static int lt_lookup_pdata_span(const lt_disk_jvm_t *img, uint32_t rva, uint32_t *out_begin, uint32_t *out_end) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_DATA_DIRECTORY *dir;
    const RUNTIME_FUNCTION *rf;
    uint32_t count, lo = 0, hi, idx = 0;
    int found = 0;
    if (!img || !img->mapped || !img->image_size) return 0;
    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + (size_t)dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (!dir->VirtualAddress || !dir->Size) return 0;
    if ((size_t)dir->VirtualAddress + (size_t)dir->Size > img->image_size) return 0;
    rf = (const RUNTIME_FUNCTION *)(img->mapped + dir->VirtualAddress);
    count = dir->Size / (uint32_t)sizeof(RUNTIME_FUNCTION);
    hi = count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2u;
        if (rva < rf[mid].BeginAddress) {
            hi = mid;
        } else if (rva >= rf[mid].EndAddress) {
            lo = mid + 1u;
        } else {
            idx = mid;
            found = 1;
            break;
        }
    }
    if (!found) return 0;
    {
        uint32_t b = rf[idx].BeginAddress;
        uint32_t e = rf[idx].EndAddress;

        if (rva == b) {
            while (idx + 1u < count && rf[idx + 1u].BeginAddress == e) {
                uint32_t uw_rva = rf[idx + 1u].UnwindData;
                if (!lt_unwind_chains_to_range(img, uw_rva, b, e)) break;
                idx++;
                e = rf[idx].EndAddress;
            }
        }
        if (out_begin) *out_begin = b;
        if (out_end) *out_end = e;
    }
    return 1;
}

static uint32_t lt_fn_pdata_size(const lt_disk_jvm_t *img, uintptr_t addr) {
    uint32_t rva, b = 0, e = 0;
    if (!img || !img->mapped || !lt_in_jvm(img, addr)) return 0;
    rva = (uint32_t)(addr - img->base);
    if (!lt_lookup_pdata_span(img, rva, &b, &e) || b != rva || e <= b) return 0;
    return e - b;
}

static size_t lt_scan_fn_calls_full(const lt_disk_jvm_t *img, void *fn,
                                    lt_call_site_t *out, size_t max_out) {
    uintptr_t fn_addr;
    uint32_t fn_size;
    const uint8_t *p;
    size_t pos = 0, count = 0;
    if (!img || !img->mapped || !fn || !out || max_out == 0) return 0;
    fn_addr = (uintptr_t)fn;
    fn_size = lt_fn_pdata_size(img, fn_addr);
    if (fn_size == 0 || fn_size > 16384u) return 0;
    p = lt_clean_ptr(img, fn_addr, fn_size);
    if (!p) return 0;
    while (pos < fn_size && count < max_out) {
        hde64s hs;
        unsigned int ilen = lt_hde64_disasm_safe(p, pos, fn_size, &hs);
        if (!ilen) break;
        if ((hs.opcode == 0xE8 || hs.opcode == 0xE9) && (hs.flags & F_IMM32)) {
            uintptr_t tgt = fn_addr + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (lt_in_jvm(img, tgt) && (tgt < fn_addr || tgt >= fn_addr + fn_size)) {
                out[count].offset = pos;
                out[count].target = tgt;
                out[count].is_jmp = (hs.opcode == 0xE9) ? 1 : 0;
                count++;
            }
        }
        pos += ilen;
    }
    return count;
}

static void *lt_find_largest_pdata_callee(const lt_disk_jvm_t *img, void *fn, uint32_t min_size) {
    lt_call_site_t sites[128];
    size_t n = lt_scan_fn_calls_full(img, fn, sites, 128);
    size_t i;
    uintptr_t best = 0;
    uint32_t best_sz = 0;
    for (i = 0; i < n; ++i) {
        uint32_t sz = lt_fn_pdata_size(img, sites[i].target);
        if (sz >= min_size && sz > best_sz) {
            best_sz = sz;
            best = sites[i].target;
        }
    }
    return (void *)best;
}

static int lt_find_create_from_stream_and_cflh_flag(const lt_disk_jvm_t *img,
                                                    void *load_new_fn,
                                                    void **out_create,
                                                    uintptr_t *out_flag) {
    lt_call_site_t load_calls[128];
    size_t n_load, i;
    uintptr_t data_lo, data_hi;
    if (out_create) *out_create = NULL;
    if (out_flag) *out_flag = 0;
    if (!img || !img->mapped || !load_new_fn || !img->data_rva || !img->data_size) return 0;
    data_lo = img->base + img->data_rva;
    data_hi = data_lo + img->data_size;
    n_load = lt_scan_fn_calls_full(img, load_new_fn, load_calls, 128);
    for (i = 1; i < n_load; ++i) {
        uintptr_t cand = load_calls[i].target;
        uint32_t fsz = lt_fn_pdata_size(img, cand);
        const uint8_t *code;
        lt_call_site_t inner[64];
        size_t n_inner, k;
        int has_shared_cfs = 0;
        if (fsz < 400u || fsz > 2500u) continue;
        n_inner = lt_scan_fn_calls_full(img, (void *)cand, inner, 64);
        for (k = 0; k < n_inner && !has_shared_cfs; ++k) {
            size_t prev;
            for (prev = 0; prev < i; ++prev) {
                if (load_calls[prev].target == inner[k].target) {
                    has_shared_cfs = 1;
                    break;
                }
            }
        }
        if (!has_shared_cfs) continue;
        code = lt_clean_ptr(img, cand, fsz);
        if (!code) continue;
        for (size_t pos = 0; pos < fsz; ) {
            hde64s hs;
            unsigned int ilen = lt_hde64_disasm_safe(code, pos, fsz, &hs);
            if (!ilen) break;
            if ((hs.flags & F_MODRM) && hs.modrm_mod == 0 && hs.modrm_rm == 5 &&
                    (hs.opcode == 0x38 || hs.opcode == 0x3A ||
                     (hs.opcode == 0x80 && hs.modrm_reg == 7 && (hs.flags & F_IMM8) && hs.imm.imm8 == 0))) {
                uint32_t imm_bytes = (hs.flags & F_IMM8) ? 1u : 0u;
                if (ilen >= imm_bytes + 5u) {
                    int32_t disp = 0;
                    uintptr_t flag_addr;
                    memcpy(&disp, code + pos + (ilen - imm_bytes - 4u), 4);
                    flag_addr = cand + pos + ilen + (intptr_t)disp;
                    if (flag_addr >= data_lo && flag_addr < data_hi) {
                        size_t look = pos + ilen;
                        size_t look_lim = look + 24u;
                        if (look_lim > fsz) look_lim = fsz;
                        while (look < look_lim) {
                            hde64s hs2;
                            unsigned int ilen2 = lt_hde64_disasm_safe(code, look, fsz, &hs2);
                            if (!ilen2) break;
                            if ((hs2.opcode == 0x74 && (hs2.flags & F_IMM8)) ||
                                    (hs2.opcode == 0x0F && hs2.opcode2 == 0x84 && (hs2.flags & F_IMM32))) {
                                intptr_t rel = (hs2.opcode == 0x74)
                                        ? (intptr_t)(int8_t)hs2.imm.imm8
                                        : (intptr_t)(int32_t)hs2.imm.imm32;
                                uintptr_t jtgt = cand + look + ilen2 + rel;
                                if (jtgt > cand + look + ilen2 && jtgt < cand + fsz) {
                                    size_t joff = (size_t)(jtgt - cand);
                                    int has_call_in_branch = 0;
                                    for (k = 0; k < n_inner; ++k) {
                                        if (inner[k].offset > look && inner[k].offset < joff) {
                                            has_call_in_branch = 1;
                                            break;
                                        }
                                    }
                                    if (has_call_in_branch) {
                                        if (out_create) *out_create = (void *)cand;
                                        if (out_flag) *out_flag = flag_addr;
                                        return 1;
                                    }
                                }
                            }
                            look += ilen2;
                        }
                    }
                }
            }
            pos += ilen;
        }
    }
    return 0;
}

static size_t lt_find_caps_offset_in_wrapper(const lt_disk_jvm_t *img, void *w_redef) {
    uint32_t fsz;
    const uint8_t *code;
    size_t pos = 0;
    if (!img || !img->mapped || !w_redef) return 0;
    fsz = lt_fn_pdata_size(img, (uintptr_t)w_redef);
    if (fsz == 0 || fsz > 1024u) return 0;
    code = lt_clean_ptr(img, (uintptr_t)w_redef, fsz);
    if (!code) return 0;
    while (pos < fsz) {
        hde64s hs;
        unsigned int ilen = lt_hde64_disasm_safe(code, pos, fsz, &hs);
        if (!ilen) break;
        if (hs.opcode == 0xF7 && (hs.flags & F_MODRM) && hs.modrm_reg == 0 &&
                hs.modrm_mod == 2 && (hs.flags & F_IMM32) && hs.imm.imm32 == 0x200u) {
            uint32_t off = hs.disp.disp32;
            if (off >= 0x100u && off <= 0x220u) return (size_t)off;
        } else if (hs.opcode == 0xF6 && (hs.flags & F_MODRM) && hs.modrm_reg == 0 &&
                hs.modrm_mod == 2 && (hs.flags & F_IMM8) && hs.imm.imm8 == 0x02u) {
            uint32_t off = hs.disp.disp32;
            if (off >= 0x101u && off <= 0x221u) return (size_t)(off - 1u);
        }
        pos += ilen;
    }
    return 0;
}

static int lt_find_vm_redefine_targets(const lt_disk_jvm_t *img,
                                       void *internal_redefine,
                                       void *internal_retransform,
                                       lt_vm_redef_targets_t *out) {
    lt_call_site_t rc[64], rt[96];
    size_t nrc, nrt, i, j;
    if (!internal_redefine || !internal_retransform || !out) return 0;
    memset(out, 0, sizeof(*out));
    nrc = lt_scan_clean_calls(img, internal_redefine, 640, rc, 64);
    nrt = lt_scan_clean_calls(img, internal_retransform, 1400, rt, 96);

    for (i = 0; i + 1 < nrc; ++i) {
        if (rc[i].is_jmp || rc[i + 1].is_jmp) continue;
        if (rc[i + 1].offset - rc[i].offset > 32) continue;
        for (j = 0; j + 1 < nrt; ++j) {
            if (rt[j].target == rc[i].target && rt[j + 1].target == rc[i + 1].target &&
                rt[j + 1].offset - rt[j].offset <= 32) {
                if (lt_probe_vm_redef_ctor(img, rc[i].target, rc[i + 1].target, out)) {
                    out->redefine_single_class = lt_find_largest_pdata_callee(img, out->doit, 1000u);
                    out->load_new_class_versions = lt_find_largest_pdata_callee(img, out->doit_prologue, 1000u);
                    if (out->load_new_class_versions) {
                        lt_find_create_from_stream_and_cflh_flag(
                                img, out->load_new_class_versions,
                                &out->create_from_stream, &out->should_post_cflh_flag);
                    }
                    return 1;
                }
            }
        }
    }
    return 0;
}

#endif




#ifndef LESSIER_JVMTI_RUNTIME_GUARD_H
#define LESSIER_JVMTI_RUNTIME_GUARD_H

#include "MinHook.h"
static int lt_dll_unhook_should_deny_write(const void *addr, size_t size);
static void lt_veh_register_ro_range(uintptr_t base, size_t size, volatile LONG64 *busy_ts);
#include "ntdll_thread_guard.h"
#include "dll_unhook.h"
#include <stdio.h>
#include <stdlib.h>

#define LT_JVMTI_ENV_MAGIC 0x71EEu
#define LT_SLAB_SIZE (1024u * 1024u)

typedef struct {
    uintptr_t from;
    uintptr_t to;
} lt_clone_redir_t;

typedef struct {
    jvmtiError (LT_CALL *fn_redef_normal)(jvmtiEnv *, lt_i32, const jvmtiClassDefinition *);
    jvmtiError (LT_CALL *fn_redef_nocflh)(jvmtiEnv *, lt_i32, const jvmtiClassDefinition *);
    jvmtiError (LT_CALL *fn_retrans_deep)(jvmtiEnv *, lt_i32, const lt_ref *);
    void *c_i_redef_normal;
    void *c_i_redef_nocflh;
    void *c_i_retrans_deep;
    void *c_ctor_normal;
    void *c_ctor_nocflh;
    void *c_vm_exec;
    void *c_doit;
    void *c_prologue_normal;
    void *c_prologue_nocflh;
    void *c_epilogue;
    void *c_redef_single;
    void *c_load_normal;
    void *c_load_nocflh;
    void *c_create_normal;
    void *c_create_nocflh;
    uint8_t *slab_zero_byte;
    uintptr_t *slab_vft_normal;
    uintptr_t *slab_vft_nocflh;
    size_t caps_off;
    uint32_t status_mask;
    int ready;
    int nocflh_ready;
} lt_direct_redef_state_t;

typedef struct {
    size_t env_size;
    size_t off_magic;
    size_t off_version;
    size_t off_next;
    size_t off_is_retransformable;
    size_t off_callbacks;
    size_t off_event_enable;
    size_t off_caps;
    int off_caps_verified;
    int valid;
} lt_env_layout_t;

typedef struct {
    lt_disk_jvm_t disk_jvm;
    lt_vm_t *vm;
    jvmtiEnv *own_ti;
    jvmtiEnv *shadow_ti;
    void *live_jvmti_vtable;
    struct jvmtiInterface_1_ true_vtable;
    struct jvmtiInterface_1_ raw_private_vtable;
    struct jvmtiInterface_1_ private_vtable;
    struct jvmtiInterface_1_ denied_vtable;
    int true_vtable_ready;
    int private_vtable_ready;

    uint8_t *exec_slab;
    size_t slab_used;
    size_t slab_cap;
    int slab_sealed;
    uint8_t *exec_slab_golden;
    uint64_t exec_slab_hash;

    lt_i32 (LT_CALL *clean_get_env)(lt_vm_t *, void **, lt_i32);
    jvmtiCapabilities saved_caps;
    int saved_caps_valid;
    jvmtiEventClassFileLoadHook saved_cflh;
    jvmtiEventNativeMethodBind saved_nmb;
    void *saved_env_local_storage;
    int saved_env_local_storage_set;
    uint64_t saved_event_enable;
    int saved_event_enable_valid;
    const char *acquire_stage;

    lt_env_layout_t layout;
    jvmtiEnv *volatile *head_slot;

    PVOID veh_handle;
    volatile LONG veh_armed;
    volatile LONG veh_lock;
    volatile LONG veh_lock_depth;
    volatile LONG veh_reg_lock;
    volatile DWORD veh_lock_owner_tid;
    volatile DWORD veh_step_tid;
    uintptr_t veh_step_pages[4];
    int veh_step_count;
    uintptr_t veh_head_page;
    uintptr_t veh_own_page1;
    uintptr_t veh_own_page2;
    volatile LONG veh_extra_count;
    uintptr_t veh_extra_pages[16];
    volatile LONG64 *veh_extra_busy[16];
    int own_ti_relocated;
    uintptr_t self_base;
    size_t self_size;
    volatile LONG64 veh_skipped_writes;
    void *cloned_lookup_define_class;
    void *cloned_define_class_with_source;

    volatile LONG initialized;
    volatile LONG all_return_active;
    volatile LONG reuse_own_ti_on_self;
    volatile LONG stop_watchdog;
    void *volatile allowed_vm_redef_ops[16];
    volatile LONG64 blocked_calls;
    volatile LONG64 swept_envs;
    HANDLE watchdog_thread;
    HANDLE watchdog_shards[4];
    volatile LONG watchdog_shards_alive;
    DWORD tls_self_slot;
    DWORD tls_jplis_slot;
    CRITICAL_SECTION init_cs;
    volatile LONG cs_ready;

    void *fn_vm_get_env;
    void *fn_get_jvmti_interface;
    void *fn_create_a_jvmti;
    void *fn_jvmti_env_ctor;
    lt_vm_redef_targets_t vm_redef;
    lt_direct_redef_state_t direct_redef;
    uint8_t direct_redef_env[0x240];
    uint8_t decoy_env_mem[0x240];

    lt_i32 (LT_CALL *orig_vm_get_env)(lt_vm_t *, void **, lt_i32);
    lt_i32 (LT_CALL *orig_vm_destroy)(lt_vm_t *);
    lt_i32 (LT_CALL *orig_get_jvmti_interface)(lt_vm_t *, void **, lt_i32);
    void *(*orig_create_a_jvmti)(lt_i32);
    void *(*orig_jvmti_env_ctor)(void *, lt_i32);
    lt_i32 (LT_CALL *orig_jni_get_created_vms)(lt_vm_t **, lt_i32, lt_i32 *);
    lt_ref (LT_CALL *orig_jvm_define_class)(void *, const char *, lt_ref, const int8_t *, lt_i32, lt_ref);
    lt_ref (LT_CALL *orig_jvm_define_class_src)(void *, const char *, lt_ref, const int8_t *, lt_i32, lt_ref, const char *);
    lt_ref (LT_CALL *orig_jvm_define_class_cond)(void *, const char *, lt_ref, const int8_t *, lt_i32, lt_ref, const char *, lt_u8);
    lt_ref (LT_CALL *orig_jvm_lookup_define_class)(void *, lt_ref, const char *, const int8_t *, lt_i32, lt_ref, lt_u8, lt_i32, lt_ref);
    lt_ref (LT_CALL *orig_java_define_class0)(void *, lt_ref, lt_ref, lt_ref, lt_ref, lt_ref, lt_i32, lt_i32, lt_ref, lt_u8, lt_i32, lt_ref);
    lt_i32 (LT_CALL *orig_jni_get_java_vm)(void *, lt_vm_t **);
    void (LT_CALL *orig_jni_fatal_error)(void *, const char *);
    lt_ref (LT_CALL *orig_jni_define_class)(void *, const char *, lt_ref, const int8_t *, lt_i32);
    lt_i32 (LT_CALL *orig_jni_register_natives)(void *, lt_ref, const void *, lt_i32);
    lt_i32 (LT_CALL *orig_jni_unregister_natives)(void *, lt_ref);
    lt_ref (LT_CALL *orig_jni_new_direct_bb)(void *, void *, lt_i64);
    void (LT_CALL *orig_jni_set_static_obj)(void *, lt_ref, void *, lt_ref);
    void (LT_CALL *orig_jni_set_static_bool)(void *, lt_ref, void *, lt_u8);
    void (LT_CALL *orig_jni_set_static_int)(void *, lt_ref, void *, lt_i32);
    void (LT_CALL *orig_jni_set_static_long)(void *, lt_ref, void *, lt_i64);
    void (LT_CALL *orig_jni_set_obj)(void *, lt_ref, void *, lt_ref);
    void (LT_CALL *orig_jni_set_long)(void *, lt_ref, void *, lt_i64);

    void *(*orig_vm_redef_ctor)(void *, lt_i32, const jvmtiClassDefinition *, int);
    int (*orig_vm_redef_prologue)(void *);
    void (*orig_vm_redef_doit)(void *);

    jvmtiError (LT_CALL *orig_w_redefine)(jvmtiEnv *, lt_i32, const jvmtiClassDefinition *);
    jvmtiError (LT_CALL *orig_w_retransform)(jvmtiEnv *, lt_i32, const lt_ref *);
    jvmtiError (LT_CALL *orig_w_set_callbacks)(jvmtiEnv *, const jvmtiEventCallbacks *, lt_i32);
    jvmtiError (LT_CALL *orig_w_set_notify)(jvmtiEnv *, jvmtiEventMode, jvmtiEvent, lt_ref);
    jvmtiError (LT_CALL *orig_w_add_caps)(jvmtiEnv *, const jvmtiCapabilities *);
    jvmtiError (LT_CALL *orig_w_rel_caps)(jvmtiEnv *, const jvmtiCapabilities *);
    jvmtiError (LT_CALL *orig_w_dispose)(jvmtiEnv *);
    jvmtiError (LT_CALL *orig_w_get_bytecodes)(jvmtiEnv *, void *, lt_i32 *, unsigned char **);
    jvmtiError (LT_CALL *orig_w_get_cpool)(jvmtiEnv *, lt_ref, lt_i32 *, lt_i32 *, unsigned char **);
    jvmtiError (LT_CALL *orig_w_set_tag)(jvmtiEnv *, lt_ref, lt_i64);
    jvmtiError (LT_CALL *orig_w_get_tag)(jvmtiEnv *, lt_ref, lt_i64 *);
    jvmtiError (LT_CALL *orig_w_iter_heap)(jvmtiEnv *, lt_i32, void *, const void *);
    jvmtiError (LT_CALL *orig_w_iter_inst)(jvmtiEnv *, lt_ref, lt_i32, void *, const void *);
    jvmtiError (LT_CALL *orig_w_follow_refs)(jvmtiEnv *, lt_i32, lt_ref, lt_ref, const void *, const void *);
    jvmtiError (LT_CALL *orig_w_iter_thru)(jvmtiEnv *, lt_i32, lt_ref, const void *, const void *);

    jvmtiError (*orig_i_redefine)(void *, lt_i32, const jvmtiClassDefinition *);
    jvmtiError (*orig_i_retransform)(void *, lt_i32, const lt_ref *);
    jvmtiError (*orig_i_set_callbacks)(void *, const jvmtiEventCallbacks *, lt_i32);
    jvmtiError (*orig_i_set_notify)(void *, jvmtiEventMode, jvmtiEvent, lt_ref);
    jvmtiError (*orig_i_add_caps)(void *, const jvmtiCapabilities *);
    jvmtiError (*orig_i_rel_caps)(void *, const jvmtiCapabilities *);
    jvmtiError (*orig_i_dispose)(void *);
    jvmtiError (*orig_i_get_bytecodes)(void *, void *, lt_i32 *, unsigned char **);
    jvmtiError (*orig_i_get_cpool)(void *, void *, lt_i32 *, lt_i32 *, unsigned char **);
    jvmtiError (*orig_i_set_tag)(void *, lt_ref, lt_i64);
    jvmtiError (*orig_i_get_tag)(void *, lt_ref, lt_i64 *);
    jvmtiError (*orig_i_iter_heap)(void *, lt_i32, void *, const void *);
    jvmtiError (*orig_i_iter_inst)(void *, lt_ref, lt_i32, void *, const void *);
    jvmtiError (*orig_i_follow_refs)(void *, lt_i32, lt_ref, lt_ref, const void *, const void *);
    jvmtiError (*orig_i_iter_thru)(void *, lt_i32, lt_ref, const void *, const void *);

    int hooked_wrappers;
    int hooked_internals;
    int hooked_core;
    int hooked_jni;
} lt_shield_state_t;

static lt_shield_state_t g_shield = {
    .layout = { 0x1b0, 8, 12, 0x10, 0x18, 0x28, 0x160, 0x178, 0, 0 },
    .tls_self_slot = TLS_OUT_OF_INDEXES,
    .tls_jplis_slot = TLS_OUT_OF_INDEXES
};

static void *lt_get_current_jni_env(void) {
    void *jenv = NULL;
    lt_vm_t *vm = g_shield.vm;
    if (!vm || !lt_mem_readable(vm, sizeof(void *)) || !*vm
            || !lt_mem_readable(*vm, sizeof(struct lt_vm_table_))) {
        return NULL;
    }
    if (g_shield.clean_get_env) {
        if (g_shield.clean_get_env(vm, &jenv, LT_RT_VERSION_1_6) == LT_VM_OK) return jenv;
    } else if ((*vm)->GetEnv) {
        if ((*vm)->GetEnv(vm, &jenv, LT_RT_VERSION_1_6) == LT_VM_OK) return jenv;
    }
    return NULL;
}

static int lt_jni_push_local(void **out_jenv, lt_i32 cap) {
    void *jenv = lt_get_current_jni_env();
    const struct lt_rt_table_ *rt;
    if (out_jenv) *out_jenv = NULL;
    if (!jenv || !lt_mem_readable(jenv, sizeof(void *))) return 0;
    rt = *(const struct lt_rt_table_ *const *)jenv;
    if (!rt || !lt_mem_readable(rt, sizeof(struct lt_rt_table_)) || !rt->PushLocalFrame || !rt->PopLocalFrame) return 0;
    if (rt->PushLocalFrame(jenv, cap) == 0) {
        if (out_jenv) *out_jenv = jenv;
        return 1;
    }
    return 0;
}

static void lt_jni_pop_local(void *jenv) {
    const struct lt_rt_table_ *rt;
    if (!jenv) return;
    rt = *(const struct lt_rt_table_ *const *)jenv;
    if (rt && rt->PopLocalFrame) {
        rt->PopLocalFrame(jenv, NULL);
    }
}

static const struct jvmtiInterface_1_ *lt_clean_api(void) {
    if (g_shield.private_vtable_ready) return &g_shield.private_vtable;
    if (g_shield.true_vtable_ready) return &g_shield.true_vtable;
    return g_shield.own_ti ? *g_shield.own_ti : NULL;
}

static int lt_get_self_depth(void) {
    if (g_shield.tls_self_slot == TLS_OUT_OF_INDEXES) return 0;
    return (int)(intptr_t)TlsGetValue(g_shield.tls_self_slot);
}

static void lt_push_self_scope(void) {
    if (g_shield.tls_self_slot == TLS_OUT_OF_INDEXES) return;
    int d = lt_get_self_depth();
    TlsSetValue(g_shield.tls_self_slot, (LPVOID)(intptr_t)(d + 1));
}

static void lt_pop_self_scope(void) {
    if (g_shield.tls_self_slot == TLS_OUT_OF_INDEXES) return;
    int d = lt_get_self_depth();
    TlsSetValue(g_shield.tls_self_slot, (LPVOID)(intptr_t)(d > 0 ? d - 1 : 0));
}

static int lt_is_own_env_ptr(const void *ptr) {
    uintptr_t p, o;
    if (!ptr) return 0;
    if (ptr == (const void *)g_shield.direct_redef_env) return 1;
    if (g_shield.shadow_ti && ptr == (const void *)g_shield.shadow_ti) return 1;
    if (!g_shield.own_ti) return 0;
    p = (uintptr_t)ptr;
    o = (uintptr_t)g_shield.own_ti;
    return (p == o) || (p > o ? (p - o) <= 0x20 : (o - p) <= 0x20);
}

static int lt_is_self_authorized(const void *env_ptr) {
    return lt_get_self_depth() > 0 || lt_is_own_env_ptr(env_ptr);
}

static int lt_is_plausible_env(const jvmtiEnv *cand) {
    uint32_t magic = 0, ver = 0;
    const uint8_t *b;
    if (!cand || !lt_mem_readable(cand, 0x24)) return 0;
    b = (const uint8_t *)cand;
    memcpy(&magic, b + g_shield.layout.off_magic, 4);
    memcpy(&ver, b + g_shield.layout.off_version, 4);
    if (magic != LT_JVMTI_ENV_MAGIC && magic != 0xDEADu && magic != 0xDEFCu) return 0;
    return lt_is_jvmti_version(ver);
}




static int lt_is_walkable_env_node(const jvmtiEnv *cand) {
    uintptr_t p = (uintptr_t)cand;
    size_t sz;
    if (p < 0x10000u || (p & (sizeof(void *) - 1u)) != 0) return 0;
    sz = (g_shield.layout.valid && g_shield.layout.env_size >= 0x40u && g_shield.layout.env_size <= 2048u)
            ? g_shield.layout.env_size
            : 0x1B0u;
    if (g_shield.layout.off_next + sizeof(void *) > sz) {
        sz = g_shield.layout.off_next + sizeof(void *);
    }
    return lt_mem_readable(cand, sz);
}

static void LT_CALL lt_probe_cflh_sentinel(
        jvmtiEnv *jvmti_env, void *opaque_ctx, lt_ref class_being_redefined,
        lt_ref loader, const char *name, lt_ref protection_domain,
        lt_i32 class_data_len, const unsigned char *class_data,
        lt_i32 *new_class_data_len, unsigned char **new_class_data) {
    (void)jvmti_env; (void)opaque_ctx; (void)class_being_redefined; (void)loader;
    (void)name; (void)protection_domain; (void)class_data_len; (void)class_data;
    (void)new_class_data_len; (void)new_class_data;
}

static void lt_refresh_direct_redef_env(void);

static void lt_discover_env_layout(jvmtiEnv *sample, const jvmtiCapabilities *caps, int allow_probe_cb) {
    const uint8_t *p;
    size_t off;
    const struct jvmtiInterface_1_ *api;
    if (!sample || !lt_mem_readable(sample, 0x200)) return;
    p = (const uint8_t *)sample;
    for (off = 8; off <= 0x30; off += 4) {
        uint32_t v = 0;
        memcpy(&v, p + off, 4);
        if (v == LT_JVMTI_ENV_MAGIC) {
            g_shield.layout.off_magic = off;
            g_shield.layout.off_version = off + 4;
            g_shield.layout.off_next = off + 8;
            g_shield.layout.off_is_retransformable = off + 0x10;
            break;
        }
    }
    api = lt_clean_api();
    if (allow_probe_cb && !g_shield.saved_cflh && api && api->SetEventCallbacks) {
        jvmtiEventCallbacks probe;
        jvmtiEventCallbacks empty;
        uintptr_t needle = (uintptr_t)&lt_probe_cflh_sentinel;
        size_t cflh_field_off = offsetof(jvmtiEventCallbacks, ClassFileLoadHook);
        memset(&probe, 0, sizeof(probe));
        memset(&empty, 0, sizeof(empty));
        probe.ClassFileLoadHook = lt_probe_cflh_sentinel;
        lt_push_self_scope();
        if (api->SetEventCallbacks(sample, &probe, (lt_i32)sizeof(probe)) == JVMTI_ERROR_NONE) {
            for (off = 0x10; off + sizeof(uintptr_t) <= 0x200; off += sizeof(uintptr_t)) {
                uintptr_t cur_val = 0;
                memcpy(&cur_val, p + off, sizeof(uintptr_t));
                if (cur_val == needle && off >= cflh_field_off) {
                    g_shield.layout.off_callbacks = off - cflh_field_off;
                    if (g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) + 0x40u > g_shield.layout.env_size) {
                        g_shield.layout.env_size = g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) + 0x40u;
                    }
                    break;
                }
            }
            api->SetEventCallbacks(sample, &empty, (lt_i32)sizeof(empty));
        }
        lt_pop_self_scope();
    }
    if (caps) {
        uint64_t cap0 = 0;
        memcpy(&cap0, caps, 8);
        if (cap0 != 0) {
            size_t min_off = g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks);
            if (min_off < 0x100u) min_off = 0x100u;
            min_off = (min_off + 7u) & ~(size_t)7u;
            for (off = min_off; off + 16u <= 0x200u; off += 8u) {
                uint64_t val = 0;
                memcpy(&val, p + off, 8);
                if ((val & cap0) == cap0) {
                    g_shield.layout.off_caps = off;
                    g_shield.layout.off_caps_verified = 1;
                    if (off >= 0x18u) g_shield.layout.off_event_enable = off - 0x18u;
                    if (off + 16u > g_shield.layout.env_size) {
                        g_shield.layout.env_size = off + 16u;
                    }
                    if (g_shield.layout.off_event_enable + 24u > g_shield.layout.env_size) {
                        g_shield.layout.env_size = g_shield.layout.off_event_enable + 24u;
                    }
                    break;
                }
            }
        }
    }
    g_shield.layout.valid = 1;
    lt_refresh_direct_redef_env();
}

static jvmtiEnv *volatile *lt_find_head_slot_via_chain(jvmtiEnv *needle) {
    uintptr_t start, end, region;
    jvmtiEnv *volatile *best_poisoned = NULL;
    if (!needle || !g_shield.disk_jvm.data_rva || !g_shield.disk_jvm.data_size) return NULL;
    start = g_shield.disk_jvm.base + g_shield.disk_jvm.data_rva;
    end = start + g_shield.disk_jvm.data_size;
    for (region = start; region < end; ) {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t rend;
        if (!lt_vm_query((const void *)region, &mbi, sizeof(mbi))) break;
        rend = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (rend <= region) break;
        if (rend > end) rend = end;
        if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            uintptr_t p = (region + sizeof(uintptr_t) - 1) & ~(sizeof(uintptr_t) - 1);
            for (; p + sizeof(uintptr_t) <= rend; p += sizeof(uintptr_t)) {
                uintptr_t v = *(const uintptr_t *)p;
                jvmtiEnv *cur;
                jvmtiEnv *visited[128];
                int hop, head_plausible;
                if (v < 0x10000u || (v & (sizeof(void *) - 1u)) != 0) continue;
                cur = (jvmtiEnv *)v;
                if (!lt_is_walkable_env_node(cur)) continue;
                head_plausible = lt_is_plausible_env(cur);
                for (hop = 0; hop < 128 && cur; ++hop) {
                    const uint8_t *next_ptr;
                    int k, dup = 0;
                    if (cur == needle) {
                        if (head_plausible) return (jvmtiEnv *volatile *)p;
                        if (!best_poisoned) best_poisoned = (jvmtiEnv *volatile *)p;
                        break;
                    }
                    for (k = 0; k < hop; ++k) {
                        if (visited[k] == cur) { dup = 1; break; }
                    }
                    if (dup) break;
                    visited[hop] = cur;
                    if (!lt_is_walkable_env_node(cur)) break;
                    next_ptr = (const uint8_t *)cur + g_shield.layout.off_next;
                    if (!lt_mem_readable(next_ptr, sizeof(void *))) break;
                    memcpy(&cur, next_ptr, sizeof(void *));
                }
            }
        }
        region = rend;
    }
    return best_poisoned;
}

static jvmtiError LT_CALL lt_denied_jvmti_stub(jvmtiEnv *env) {
    (void)env;
    return JVMTI_ERROR_ACCESS_DENIED;
}

static jvmtiError LT_CALL lt_denied_get_phase(jvmtiEnv *env, jvmtiPhase *phase) {
    (void)env;
    if (phase && lt_mem_writable(phase, sizeof(*phase))) *phase = JVMTI_PHASE_LIVE;
    return JVMTI_ERROR_NONE;
}

static jvmtiError LT_CALL lt_denied_get_version(jvmtiEnv *env, lt_i32 *ver) {
    (void)env;
    if (ver && lt_mem_writable(ver, sizeof(*ver))) *ver = JVMTI_VERSION_1_2;
    return JVMTI_ERROR_NONE;
}

static jvmtiError LT_CALL lt_denied_get_caps(jvmtiEnv *env, jvmtiCapabilities *caps) {
    (void)env;
    if (caps && lt_mem_writable(caps, sizeof(*caps))) memset(caps, 0, sizeof(*caps));
    return JVMTI_ERROR_NONE;
}

static jvmtiError LT_CALL lt_denied_dispose(jvmtiEnv *env) {
    (void)env;
    return JVMTI_ERROR_NONE;
}

static void lt_init_decoy_env_mem(void) {
    memset(g_shield.decoy_env_mem, 0, sizeof(g_shield.decoy_env_mem));
    *(void **)g_shield.decoy_env_mem = (void *)&g_shield.denied_vtable;
    if (g_shield.layout.off_magic + 4 <= sizeof(g_shield.decoy_env_mem)) {
        *(uint32_t *)(g_shield.decoy_env_mem + g_shield.layout.off_magic) = LT_JVMTI_ENV_MAGIC;
    }
    if (g_shield.layout.off_version + 4 <= sizeof(g_shield.decoy_env_mem)) {
        *(uint32_t *)(g_shield.decoy_env_mem + g_shield.layout.off_version) = JVMTI_VERSION_1_2;
    }
}

static void lt_init_denied_vtable(void) {
    void **slots = (void **)&g_shield.denied_vtable;
    size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
    size_t i;
    for (i = 0; i < nslots; ++i) {
        slots[i] = (void *)lt_denied_jvmti_stub;
    }
    g_shield.denied_vtable.GetPhase = lt_denied_get_phase;
    g_shield.denied_vtable.GetVersionNumber = lt_denied_get_version;
    g_shield.denied_vtable.GetCapabilities = lt_denied_get_caps;
    g_shield.denied_vtable.GetPotentialCapabilities = lt_denied_get_caps;
    g_shield.denied_vtable.DisposeEnvironment = lt_denied_dispose;
    lt_init_decoy_env_mem();
}

static void lt_sweep_foreign_jvmti_envs_if_all_return(void) {
    jvmtiEnv *volatile *link;
    jvmtiEnv *cur;
    int hops = 0;

    if (!InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) return;
    if (!g_shield.head_slot && g_shield.own_ti) {
        g_shield.head_slot = lt_find_head_slot_via_chain(g_shield.own_ti);
    }
    if (!g_shield.head_slot || !lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))) return;

    link = g_shield.head_slot;
    cur = *link;
    while (cur && hops++ < 128) {
        uint8_t *eb;
        jvmtiEnv **next_field;
        jvmtiEnv *next;
        MEMORY_BASIC_INFORMATION mbi;

        if (!lt_mem_readable(cur, g_shield.layout.env_size)) break;
        eb = (uint8_t *)cur;
        next_field = (jvmtiEnv **)(eb + g_shield.layout.off_next);
        next = *next_field;

        if (lt_is_own_env_ptr(cur)) {
            void *expected_vt = g_shield.private_vtable_ready
                    ? (void *)&g_shield.private_vtable
                    : g_shield.live_jvmti_vtable;
            if (expected_vt && *(void **)eb != expected_vt) {
                *(void **)eb = expected_vt;
            }
            link = (jvmtiEnv *volatile *)next_field;
            cur = next;
            continue;
        }

        if (!lt_mem_writable((const void *)link, sizeof(void *))) {
            link = (jvmtiEnv *volatile *)next_field;
            cur = next;
            continue;
        }
        if (InterlockedCompareExchangePointer((PVOID volatile *)link, next, cur) != cur) {
            break;
        }
        if (lt_mem_writable(eb, g_shield.layout.env_size)) {
            InterlockedExchangePointer((PVOID volatile *)eb, (PVOID)&g_shield.denied_vtable);
            if (g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= g_shield.layout.env_size) {
                memset(eb + g_shield.layout.off_callbacks, 0, sizeof(jvmtiEventCallbacks));
            }
            if (g_shield.layout.off_event_enable + 0x18 <= g_shield.layout.env_size) {
                memset(eb + g_shield.layout.off_event_enable, 0, 0x18);
            }
            if (g_shield.layout.off_caps_verified
                    && g_shield.layout.off_caps + sizeof(jvmtiCapabilities) <= g_shield.layout.env_size) {
                memset(eb + g_shield.layout.off_caps, 0, sizeof(jvmtiCapabilities));
            }
        }
        InterlockedIncrement64(&g_shield.swept_envs);
        cur = next;
        (void)mbi;
    }
}

typedef struct {
    int active;
} lt_cflh_suppress_t;

static volatile LONG g_tls_suppress_foreign_p1 = 0;
static volatile LONG g_global_suppress_foreign_cflh = 0;
static void lt_wrap_all_foreign_cflh(void);

static int lt_is_tls_suppress_foreign_active(void) {
    LONG slot_p1 = InterlockedCompareExchange(&g_tls_suppress_foreign_p1, 0, 0);
    if (slot_p1 <= 0) return 0;
    return TlsGetValue((DWORD)(slot_p1 - 1)) != NULL;
}

static void lt_suppress_foreign_cflh_begin(lt_cflh_suppress_t *st) {
    DWORD slot;
    if (!st) return;
    st->active = 0;
    slot = lt_tls_ensure_slot_p1(&g_tls_suppress_foreign_p1);
    lt_wrap_all_foreign_cflh();
    InterlockedIncrement(&g_global_suppress_foreign_cflh);
    if (slot != TLS_OUT_OF_INDEXES) {
        intptr_t d = (intptr_t)TlsGetValue(slot);
        TlsSetValue(slot, (LPVOID)(d + 1));
    }
    st->active = 1;
}

static void lt_suppress_foreign_cflh_end(lt_cflh_suppress_t *st) {
    LONG slot_p1;
    if (!st || !st->active) return;
    slot_p1 = InterlockedCompareExchange(&g_tls_suppress_foreign_p1, 0, 0);
    if (slot_p1 > 0) {
        DWORD slot = (DWORD)(slot_p1 - 1);
        intptr_t d = (intptr_t)TlsGetValue(slot);
        TlsSetValue(slot, (LPVOID)(d > 0 ? d - 1 : 0));
    }
    InterlockedDecrement(&g_global_suppress_foreign_cflh);
    st->active = 0;
}

#define LT_CFLH_SLOTS 64
static volatile LONG g_cflh_slot_lock = 0;
static jvmtiEventClassFileLoadHook g_orig_cflh[LT_CFLH_SLOTS];
static jvmtiEnv *volatile g_orig_cflh_env[LT_CFLH_SLOTS];

static int lt_cflh_is_protected_name(const char *name) {
    if (!name) return 0;
    return strncmp(name, "java/", 5) == 0
        || strncmp(name, "jdk/", 4) == 0
        || strncmp(name, "sun/", 4) == 0
        || strncmp(name, "org/lwjgl/", 10) == 0
        || strncmp(name, "javax/auper/endofsrparasites/", 29) == 0;
}

static void lt_fast_heal_own_ti(jvmtiEnv *ti);
static int lt_link_env_to_head(jvmtiEnv *env);

static void LT_CALL lt_cflh_filter_slot(
        int slot, jvmtiEnv *env, void *opaque_ctx, lt_ref cls, lt_ref loader,
        const char *name, lt_ref pd, lt_i32 len, const unsigned char *data,
        lt_i32 *new_len, unsigned char **new_data) {
    if (g_shield.own_ti) {
        lt_fast_heal_own_ti(g_shield.own_ti);
        lt_link_env_to_head(g_shield.own_ti);
    }
    if (name && (strncmp(name, "javax/auper/endofsrparasites/", 29) == 0
            || strcmp(name, "net/minecraftforge/resource/PathPackResources") == 0
            || strcmp(name, "net/minecraft/server/packs/resources/FallbackResourceManager") == 0
            || strcmp(name, "net/minecraftforge/fml/loading/moddiscovery/Scanner") == 0)) {
        if (new_len) *new_len = 0;
        if (new_data) *new_data = NULL;
        if (g_shield.own_ti && g_shield.saved_cflh) {
            g_shield.saved_cflh(g_shield.own_ti, opaque_ctx, cls, loader, name, pd, len, data, new_len, new_data);
        }
        return;
    }
    if (lt_cflh_is_protected_name(name)
            || InterlockedCompareExchange(&g_shield.all_return_active, 0, 0) != 0
            || InterlockedCompareExchange(&g_global_suppress_foreign_cflh, 0, 0) > 0
            || lt_is_tls_suppress_foreign_active()) {
        if (new_len) *new_len = 0;
        if (new_data) *new_data = NULL;
        return;
    }
    {
        jvmtiEventClassFileLoadHook orig_cb = g_orig_cflh[slot];
        if (orig_cb) {
            orig_cb(env, opaque_ctx, cls, loader, name, pd, len, data, new_len, new_data);
            if (new_data && *new_data && new_len && *new_len > 0 && g_shield.saved_cflh && g_shield.own_ti) {
                unsigned char *prev_data = *new_data;
                lt_i32 post_len = 0;
                unsigned char *post_data = NULL;
                g_shield.saved_cflh(g_shield.own_ti, opaque_ctx, cls, loader, name, pd, *new_len, prev_data, &post_len, &post_data);
                if (post_data && post_len > 0) {
                    if (post_data != prev_data) {
                        const struct jvmtiInterface_1_ *api = lt_clean_api();
                        if (api && api->Deallocate) {
                            api->Deallocate(g_shield.own_ti, prev_data);
                        }
                    }
                    *new_data = post_data;
                    *new_len = post_len;
                }
            }
        }
    }
}

#define LT_DEF_CFLH_TRAMP(N) \
static void LT_CALL lt_cflh_tramp_##N( \
        jvmtiEnv *env, void *opaque_ctx, lt_ref cls, lt_ref loader, \
        const char *name, lt_ref pd, lt_i32 len, const unsigned char *data, \
        lt_i32 *new_len, unsigned char **new_data) { \
    lt_cflh_filter_slot(N, env, opaque_ctx, cls, loader, name, pd, len, data, new_len, new_data); \
}
LT_DEF_CFLH_TRAMP(0) LT_DEF_CFLH_TRAMP(1) LT_DEF_CFLH_TRAMP(2) LT_DEF_CFLH_TRAMP(3)
LT_DEF_CFLH_TRAMP(4) LT_DEF_CFLH_TRAMP(5) LT_DEF_CFLH_TRAMP(6) LT_DEF_CFLH_TRAMP(7)
LT_DEF_CFLH_TRAMP(8) LT_DEF_CFLH_TRAMP(9) LT_DEF_CFLH_TRAMP(10) LT_DEF_CFLH_TRAMP(11)
LT_DEF_CFLH_TRAMP(12) LT_DEF_CFLH_TRAMP(13) LT_DEF_CFLH_TRAMP(14) LT_DEF_CFLH_TRAMP(15)
LT_DEF_CFLH_TRAMP(16) LT_DEF_CFLH_TRAMP(17) LT_DEF_CFLH_TRAMP(18) LT_DEF_CFLH_TRAMP(19)
LT_DEF_CFLH_TRAMP(20) LT_DEF_CFLH_TRAMP(21) LT_DEF_CFLH_TRAMP(22) LT_DEF_CFLH_TRAMP(23)
LT_DEF_CFLH_TRAMP(24) LT_DEF_CFLH_TRAMP(25) LT_DEF_CFLH_TRAMP(26) LT_DEF_CFLH_TRAMP(27)
LT_DEF_CFLH_TRAMP(28) LT_DEF_CFLH_TRAMP(29) LT_DEF_CFLH_TRAMP(30) LT_DEF_CFLH_TRAMP(31)
LT_DEF_CFLH_TRAMP(32) LT_DEF_CFLH_TRAMP(33) LT_DEF_CFLH_TRAMP(34) LT_DEF_CFLH_TRAMP(35)
LT_DEF_CFLH_TRAMP(36) LT_DEF_CFLH_TRAMP(37) LT_DEF_CFLH_TRAMP(38) LT_DEF_CFLH_TRAMP(39)
LT_DEF_CFLH_TRAMP(40) LT_DEF_CFLH_TRAMP(41) LT_DEF_CFLH_TRAMP(42) LT_DEF_CFLH_TRAMP(43)
LT_DEF_CFLH_TRAMP(44) LT_DEF_CFLH_TRAMP(45) LT_DEF_CFLH_TRAMP(46) LT_DEF_CFLH_TRAMP(47)
LT_DEF_CFLH_TRAMP(48) LT_DEF_CFLH_TRAMP(49) LT_DEF_CFLH_TRAMP(50) LT_DEF_CFLH_TRAMP(51)
LT_DEF_CFLH_TRAMP(52) LT_DEF_CFLH_TRAMP(53) LT_DEF_CFLH_TRAMP(54) LT_DEF_CFLH_TRAMP(55)
LT_DEF_CFLH_TRAMP(56) LT_DEF_CFLH_TRAMP(57) LT_DEF_CFLH_TRAMP(58) LT_DEF_CFLH_TRAMP(59)
LT_DEF_CFLH_TRAMP(60) LT_DEF_CFLH_TRAMP(61) LT_DEF_CFLH_TRAMP(62) LT_DEF_CFLH_TRAMP(63)

static const jvmtiEventClassFileLoadHook g_cflh_tramps[LT_CFLH_SLOTS] = {
    lt_cflh_tramp_0, lt_cflh_tramp_1, lt_cflh_tramp_2, lt_cflh_tramp_3,
    lt_cflh_tramp_4, lt_cflh_tramp_5, lt_cflh_tramp_6, lt_cflh_tramp_7,
    lt_cflh_tramp_8, lt_cflh_tramp_9, lt_cflh_tramp_10, lt_cflh_tramp_11,
    lt_cflh_tramp_12, lt_cflh_tramp_13, lt_cflh_tramp_14, lt_cflh_tramp_15,
    lt_cflh_tramp_16, lt_cflh_tramp_17, lt_cflh_tramp_18, lt_cflh_tramp_19,
    lt_cflh_tramp_20, lt_cflh_tramp_21, lt_cflh_tramp_22, lt_cflh_tramp_23,
    lt_cflh_tramp_24, lt_cflh_tramp_25, lt_cflh_tramp_26, lt_cflh_tramp_27,
    lt_cflh_tramp_28, lt_cflh_tramp_29, lt_cflh_tramp_30, lt_cflh_tramp_31,
    lt_cflh_tramp_32, lt_cflh_tramp_33, lt_cflh_tramp_34, lt_cflh_tramp_35,
    lt_cflh_tramp_36, lt_cflh_tramp_37, lt_cflh_tramp_38, lt_cflh_tramp_39,
    lt_cflh_tramp_40, lt_cflh_tramp_41, lt_cflh_tramp_42, lt_cflh_tramp_43,
    lt_cflh_tramp_44, lt_cflh_tramp_45, lt_cflh_tramp_46, lt_cflh_tramp_47,
    lt_cflh_tramp_48, lt_cflh_tramp_49, lt_cflh_tramp_50, lt_cflh_tramp_51,
    lt_cflh_tramp_52, lt_cflh_tramp_53, lt_cflh_tramp_54, lt_cflh_tramp_55,
    lt_cflh_tramp_56, lt_cflh_tramp_57, lt_cflh_tramp_58, lt_cflh_tramp_59,
    lt_cflh_tramp_60, lt_cflh_tramp_61, lt_cflh_tramp_62, lt_cflh_tramp_63
};

static int lt_is_cflh_tramp(jvmtiEventClassFileLoadHook fn) {
    int i;
    if (fn == lt_probe_cflh_sentinel) return 1;
    for (i = 0; i < LT_CFLH_SLOTS; ++i) {
        if (g_cflh_tramps[i] == fn) return 1;
    }
    return 0;
}

static jvmtiEventClassFileLoadHook lt_register_cflh_slot(jvmtiEnv *env, jvmtiEventClassFileLoadHook orig) {
    int i, empty = -1, acquired;
    jvmtiEventClassFileLoadHook result = lt_probe_cflh_sentinel;
    if (!orig || lt_is_cflh_tramp(orig)) return orig;
    acquired = lt_spin_acquire(&g_cflh_slot_lock);
    for (i = 0; i < LT_CFLH_SLOTS; ++i) {
        if (g_orig_cflh_env[i] == env) {
            g_orig_cflh[i] = orig;
            MemoryBarrier();
            result = g_cflh_tramps[i];
            if (acquired) lt_spin_release(&g_cflh_slot_lock);
            return result;
        }
        if (empty < 0 && g_orig_cflh_env[i] == NULL) empty = i;
    }
    if (empty >= 0) {
        g_orig_cflh[empty] = orig;
        MemoryBarrier();
        g_orig_cflh_env[empty] = env;
        MemoryBarrier();
        result = g_cflh_tramps[empty];
    }
    if (acquired) lt_spin_release(&g_cflh_slot_lock);
    return result;
}

static void lt_release_cflh_slot(jvmtiEnv *env) {
    int i, acquired;
    if (!env) return;
    acquired = lt_spin_acquire(&g_cflh_slot_lock);
    for (i = 0; i < LT_CFLH_SLOTS; ++i) {
        if (g_orig_cflh_env[i] == env) {
            g_orig_cflh_env[i] = NULL;
            MemoryBarrier();
            g_orig_cflh[i] = NULL;
        }
    }
    if (acquired) lt_spin_release(&g_cflh_slot_lock);
}

static void lt_wrap_all_foreign_cflh(void) {
    jvmtiEnv *cur;
    int hops = 0;
    if (!g_shield.head_slot && g_shield.own_ti) {
        g_shield.head_slot = lt_find_head_slot_via_chain(g_shield.own_ti);
    }
    if (!g_shield.head_slot || !lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))) return;
    cur = *g_shield.head_slot;
    while (cur && hops++ < 128) {
        uint8_t *eb;
        jvmtiEnv *next;
        if (!lt_mem_readable(cur, g_shield.layout.env_size)) break;
        eb = (uint8_t *)cur;
        next = *(jvmtiEnv **)(eb + g_shield.layout.off_next);
        if (!lt_is_own_env_ptr(cur)
                && g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= g_shield.layout.env_size) {
            jvmtiEventCallbacks *cb = (jvmtiEventCallbacks *)(eb + g_shield.layout.off_callbacks);
            if (cb->ClassFileLoadHook && !lt_is_cflh_tramp(cb->ClassFileLoadHook)
                    && lt_mem_writable(&cb->ClassFileLoadHook, sizeof(void *))) {
                cb->ClassFileLoadHook = lt_register_cflh_slot(cur, cb->ClassFileLoadHook);
            }
        }
        cur = next;
    }
}

static lt_i32 LT_CALL lt_hook_vm_get_env(lt_vm_t *vm, void **penv, lt_i32 version) {
    int is_jvmti = lt_is_jvmti_version((uint32_t)version);
    void *caller = __builtin_return_address(0);
    if (is_jvmti && lt_get_self_depth() > 0 && g_shield.own_ti
            && InterlockedCompareExchange(&g_shield.reuse_own_ti_on_self, 0, 0)) {
        if (penv) *penv = g_shield.own_ti;
        return LT_VM_OK;
    }
    if (is_jvmti && lt_get_self_depth() == 0 && !lt_is_self_caller(caller) && !lt_is_own_tls()) {
        void *realCaller = lt_find_non_wrapper_caller(caller);
        int fromJvm = (realCaller && LT_MOD(mod_jvm) && lt_addr_in_module(realCaller, LT_MOD(mod_jvm)))
                || (LT_MOD(mod_jvm) && lt_addr_in_module(caller, LT_MOD(mod_jvm)));
        if (!fromJvm) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
                if (penv) *penv = NULL;
                return LT_VM_EVERSION;
            }

            if (penv) *penv = (void *)g_shield.decoy_env_mem;
            return LT_VM_OK;
        }
    }
    return g_shield.orig_vm_get_env(vm, penv, version);
}

static lt_i32 LT_CALL lt_hook_get_jvmti_interface(lt_vm_t *vm, void **penv, lt_i32 version) {
    void *caller = __builtin_return_address(0);
    if (lt_get_self_depth() == 0 && !lt_is_self_caller(caller) && !lt_is_own_tls()) {
        void *realCaller = lt_find_non_wrapper_caller(caller);
        if (!realCaller || !LT_MOD(mod_jvm) || !lt_addr_in_module(realCaller, LT_MOD(mod_jvm))) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
                if (penv) *penv = NULL;
                return LT_VM_EVERSION;
            }
            if (penv) *penv = (void *)g_shield.decoy_env_mem;
            return LT_VM_OK;
        }
    }
    return g_shield.orig_get_jvmti_interface(vm, penv, version);
}

static void *lt_hook_create_a_jvmti(lt_i32 version) {
    if (lt_get_self_depth() == 0
            && InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return NULL;
    }
    return g_shield.orig_create_a_jvmti(version);
}




static struct lt_vm_table_ g_lt_proxy_vm_vtbl;
static lt_vm_t g_lt_proxy_vm_obj = NULL;

static lt_i32 LT_CALL lt_proxy_vm_destroy(const struct lt_vm_table_ **vm) {
    (void)vm;
    InterlockedIncrement64(&g_shield.blocked_calls);
    return 0;
}

static lt_i32 LT_CALL lt_proxy_vm_attach(const struct lt_vm_table_ **vm, void **penv, void *args) {
    (void)vm;
    if (g_shield.vm && *g_shield.vm && (*g_shield.vm)->AttachThread) {
        return (*g_shield.vm)->AttachThread(g_shield.vm, penv, args);
    }
    return -1;
}

static lt_i32 LT_CALL lt_proxy_vm_detach(const struct lt_vm_table_ **vm) {
    (void)vm;
    if (g_shield.vm && *g_shield.vm && (*g_shield.vm)->DetachThread) {
        return (*g_shield.vm)->DetachThread(g_shield.vm);
    }
    return -1;
}

static lt_i32 LT_CALL lt_proxy_vm_attach_daemon(const struct lt_vm_table_ **vm, void **penv, void *args) {
    (void)vm;
    if (g_shield.vm && *g_shield.vm && (*g_shield.vm)->AttachDaemon) {
        return (*g_shield.vm)->AttachDaemon(g_shield.vm, penv, args);
    }
    return -1;
}

static lt_i32 LT_CALL lt_proxy_vm_get_env(const struct lt_vm_table_ **vm, void **penv, lt_i32 version) {
    (void)vm;
    if (lt_is_jvmti_version((uint32_t)version)) {
        if (penv) *penv = NULL;
        InterlockedIncrement64(&g_shield.blocked_calls);
        return LT_VM_EVERSION;
    }
    if (g_shield.vm && *g_shield.vm && (*g_shield.vm)->GetEnv) {
        return (*g_shield.vm)->GetEnv(g_shield.vm, penv, version);
    }
    return -1;
}

static int lt_is_protected_define_name(const char *name) {
    if (!name) return 0;
    return strncmp(name, "javax/auper/endofsrparasites/", 29) == 0
        || strncmp(name, "java/", 5) == 0
        || strncmp(name, "jdk/", 4) == 0
        || strncmp(name, "sun/", 4) == 0;
}

static lt_i32 LT_CALL lt_hook_vm_destroy(lt_vm_t *vm) {
    (void)vm;
    InterlockedIncrement64(&g_shield.blocked_calls);
    return 0;
}

static void *lt_hook_jvmti_env_ctor(void *self, lt_i32 version) {
    if (lt_get_self_depth() == 0
            && InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return NULL;
    }
    return g_shield.orig_jvmti_env_ctor(self, version);
}

static lt_i32 LT_CALL lt_hook_jni_get_created_vms(lt_vm_t **vmBuf, lt_i32 bufLen, lt_i32 *nVMs) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && g_lt_proxy_vm_obj) {
        if (nVMs && lt_mem_writable(nVMs, sizeof(lt_i32))) *nVMs = 1;
        if (vmBuf && bufLen > 0 && lt_mem_writable(vmBuf, sizeof(lt_vm_t *))) vmBuf[0] = &g_lt_proxy_vm_obj;
        InterlockedIncrement64(&g_shield.blocked_calls);
        return LT_VM_OK;
    }
    return g_shield.orig_jni_get_created_vms(vmBuf, bufLen, nVMs);
}

static lt_i32 LT_CALL lt_hook_jni_get_java_vm(void *env, lt_vm_t **pvm) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && g_lt_proxy_vm_obj) {
        if (pvm && lt_mem_writable(pvm, sizeof(lt_vm_t *))) *pvm = &g_lt_proxy_vm_obj;
        InterlockedIncrement64(&g_shield.blocked_calls);
        return LT_VM_OK;
    }
    return g_shield.orig_jni_get_java_vm(env, pvm);
}

static void LT_CALL lt_hook_jni_fatal_error(void *env, const char *msg) {
    (void)env; (void)msg;
    InterlockedIncrement64(&g_shield.blocked_calls);
    return;
}


static int lt_cp_read_this_class_name(const uint8_t *buf, size_t len, char *out, size_t outCap) {
    if (!buf || len < 16 || !out || outCap < 2) return 0;
    out[0] = '\0';
    if (!lt_mem_readable(buf, len > 65536u ? 65536u : len)) return 0;
    if (buf[0] != 0xCA || buf[1] != 0xFE || buf[2] != 0xBA || buf[3] != 0xBE) return 0;
    uint16_t cpCount = (uint16_t)(((uint16_t)buf[8] << 8) | buf[9]);
    if (cpCount < 2 || cpCount > 4096) return 0;


    uint32_t cpOff[4096];
    uint8_t cpTag[4096];
    size_t pos = 10;
    for (uint16_t idx = 1; idx < cpCount; ++idx) {
        if (pos >= len) return 0;
        uint8_t tag = buf[pos++];
        cpTag[idx] = tag;
        cpOff[idx] = (uint32_t)pos;
        switch (tag) {
            case 1: {
                if (pos + 2 > len) return 0;
                uint16_t ulen = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
                pos += 2 + ulen;
                break;
            }
            case 3: case 4: case 9: case 10: case 11: case 12: case 17: case 18:
                pos += 4;
                break;
            case 5: case 6:
                pos += 8;
                idx++;
                if (idx < cpCount) { cpTag[idx] = 0; cpOff[idx] = 0; }
                break;
            case 7: case 8: case 16: case 19: case 20:
                pos += 2;
                break;
            case 15:
                pos += 3;
                break;
            default:
                return 0;
        }
        if (pos > len) return 0;
    }
    if (pos + 6 > len) return 0;
    uint16_t thisClsIdx = (uint16_t)(((uint16_t)buf[pos + 2] << 8) | buf[pos + 3]);
    if (thisClsIdx < 1 || thisClsIdx >= cpCount || cpTag[thisClsIdx] != 7) return 0;
    size_t cOff = cpOff[thisClsIdx];
    if (cOff + 2 > len) return 0;
    uint16_t nameIdx = (uint16_t)(((uint16_t)buf[cOff] << 8) | buf[cOff + 1]);
    if (nameIdx < 1 || nameIdx >= cpCount || cpTag[nameIdx] != 1) return 0;
    size_t uOff = cpOff[nameIdx];
    if (uOff + 2 > len) return 0;
    uint16_t ulen = (uint16_t)(((uint16_t)buf[uOff] << 8) | buf[uOff + 1]);
    if (uOff + 2 + ulen > len) return 0;
    size_t copy = ulen < (outCap - 1) ? ulen : (outCap - 1);
    memcpy(out, buf + uOff + 2, copy);
    out[copy] = '\0';
    return copy > 0 ? 1 : 0;
}

static int lt_is_protected_define_call(const char *name, const int8_t *buf, lt_i32 len) {
    if (lt_is_protected_define_name(name)) return 1;
    if (buf && len >= 16) {
        char parsed[256];
        if (lt_cp_read_this_class_name((const uint8_t *)buf, (size_t)len, parsed, sizeof(parsed))
                && lt_is_protected_define_name(parsed)) {
            return 1;
        }
    }
    return 0;
}

static lt_ref LT_CALL lt_hook_jni_define_class(void *env, const char *name, lt_ref loader, const int8_t *buf, lt_i32 len) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls() && lt_get_self_depth() == 0 && !lt_is_trusted_caller_addr(caller)) {
        if (lt_is_protected_define_call(name, buf, len) || InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return NULL;
        }
    }
    return g_shield.orig_jni_define_class(env, name, loader, buf, len);
}

static lt_ref LT_CALL lt_hook_jvm_define_class(void *env, const char *name, lt_ref loader, const int8_t *buf, lt_i32 len, lt_ref pd) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls() && lt_get_self_depth() == 0 && !lt_is_trusted_caller_addr(caller)
            && lt_is_protected_define_call(name, buf, len)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return NULL;
    }
    return g_shield.orig_jvm_define_class(env, name, loader, buf, len, pd);
}

static lt_ref LT_CALL lt_hook_jvm_define_class_src(void *env, const char *name, lt_ref loader, const int8_t *buf, lt_i32 len, lt_ref pd, const char *src) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls() && lt_get_self_depth() == 0 && !lt_is_trusted_caller_addr(caller)
            && lt_is_protected_define_call(name, buf, len)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return NULL;
    }
    return g_shield.orig_jvm_define_class_src(env, name, loader, buf, len, pd, src);
}

static lt_ref LT_CALL lt_hook_jvm_define_class_cond(void *env, const char *name, lt_ref loader, const int8_t *buf, lt_i32 len, lt_ref pd, const char *src, lt_u8 verify) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls() && lt_get_self_depth() == 0 && !lt_is_trusted_caller_addr(caller)
            && lt_is_protected_define_call(name, buf, len)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return NULL;
    }
    return g_shield.orig_jvm_define_class_cond(env, name, loader, buf, len, pd, src, verify);
}

static int lt_is_own_class_jclass(lt_ref cls);


typedef struct {
    volatile LONG tid;
    volatile LONG armed;
    uint32_t len;
    uint64_t hash;
    uint8_t is_own_host;
} lt_hidden_cflh_tok_t;

static lt_hidden_cflh_tok_t g_lt_hidden_toks[64];

static uint64_t lt_fnv1a64(const uint8_t *buf, size_t len) {
    uint64_t h = 14695981039346656037ULL;
    size_t i;
    for (i = 0; i < len; ++i) {
        h ^= (uint64_t)buf[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static lt_hidden_cflh_tok_t *lt_arm_hidden_cflh_tok(const uint8_t *buf, size_t len, uint8_t is_own_host) {
    DWORD tid = GetCurrentThreadId();
    uint64_t h = lt_fnv1a64(buf, len);
    int i, empty = -1;
    for (i = 0; i < 64; ++i) {
        if ((DWORD)g_lt_hidden_toks[i].tid == tid) {
            empty = i;
            break;
        }
        if (empty < 0 && g_lt_hidden_toks[i].armed == 0) {
            empty = i;
        }
    }
    if (empty < 0) return NULL;
    lt_hidden_cflh_tok_t *slot = &g_lt_hidden_toks[empty];
    InterlockedExchange(&slot->armed, 0);
    slot->tid = (LONG)tid;
    slot->len = (uint32_t)len;
    slot->hash = h;
    slot->is_own_host = is_own_host;
    MemoryBarrier();
    InterlockedExchange(&slot->armed, 1);
    return slot;
}

static int lt_consume_genuine_hidden_cflh_tok(const uint8_t *buf, size_t len, uint8_t *out_is_own_host) {
    DWORD tid;
    int i;
    if (!buf || len < 16) return 0;
    tid = GetCurrentThreadId();
    for (i = 0; i < 64; ++i) {
        lt_hidden_cflh_tok_t *slot = &g_lt_hidden_toks[i];
        if (slot->armed != 0 && (DWORD)slot->tid == tid && slot->len == (uint32_t)len) {
            if (lt_fnv1a64(buf, len) == slot->hash) {
                uint8_t own = slot->is_own_host;
                InterlockedExchange(&slot->armed, 0);
                if (out_is_own_host) *out_is_own_host = own;
                return 1;
            }
        }
    }
    return 0;
}





static int lt_cp_is_genuine_jdk_lambda(const uint8_t *buf, size_t len) {
    uint16_t cpCount, idx, superClsIdx, ifaceCount, fieldCount, methodCount, m;
    size_t pos;
    uint8_t cpTag[1024];
    size_t cpOff[1024];
    if (!buf || len < 24) return 0;
    if (buf[0] != 0xCA || buf[1] != 0xFE || buf[2] != 0xBA || buf[3] != 0xBE) return 0;
    cpCount = (uint16_t)(((uint16_t)buf[8] << 8) | buf[9]);
    if (cpCount < 4 || cpCount > 1024) return 0;
    pos = 10;
    for (idx = 1; idx < cpCount; ++idx) {
        uint8_t tag;
        if (pos >= len) return 0;
        tag = buf[pos++];
        cpTag[idx] = tag;
        cpOff[idx] = pos;
        switch (tag) {
            case 1: {
                uint16_t ulen;
                if (pos + 2 > len) return 0;
                ulen = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
                pos += 2 + ulen;
                break;
            }
            case 3: case 4: case 9: case 10: case 11: case 12: case 17: case 18:
                pos += 4;
                break;
            case 5: case 6:
                pos += 8;
                idx++;
                if (idx < cpCount) { cpTag[idx] = 0; cpOff[idx] = 0; }
                break;
            case 7: case 8: case 16: case 19: case 20:
                pos += 2;
                break;
            case 15:
                pos += 3;
                break;
            default:
                return 0;
        }
        if (pos > len) return 0;
    }
    if (pos + 8 > len) return 0;

    superClsIdx = (uint16_t)(((uint16_t)buf[pos + 4] << 8) | buf[pos + 5]);
    if (superClsIdx < 1 || superClsIdx >= cpCount || cpTag[superClsIdx] != 7) return 0;
    {
        size_t sOff = cpOff[superClsIdx];
        uint16_t nameIdx, ulen;
        size_t uOff;
        if (sOff + 2 > len) return 0;
        nameIdx = (uint16_t)(((uint16_t)buf[sOff] << 8) | buf[sOff + 1]);
        if (nameIdx < 1 || nameIdx >= cpCount || cpTag[nameIdx] != 1) return 0;
        uOff = cpOff[nameIdx];
        if (uOff + 2 > len) return 0;
        ulen = (uint16_t)(((uint16_t)buf[uOff] << 8) | buf[uOff + 1]);
        if (uOff + 2 + ulen > len) return 0;
        if (ulen != 16 || memcmp(buf + uOff + 2, "java/lang/Object", 16) != 0) return 0;
    }
    pos += 6;
    if (pos + 2 > len) return 0;
    ifaceCount = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
    pos += 2 + (size_t)ifaceCount * 2;
    if (pos + 2 > len) return 0;
    fieldCount = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
    pos += 2;
    for (m = 0; m < fieldCount; ++m) {
        uint16_t ac, a;
        if (pos + 8 > len) return 0;
        ac = (uint16_t)(((uint16_t)buf[pos + 6] << 8) | buf[pos + 7]);
        pos += 8;
        for (a = 0; a < ac; ++a) {
            uint32_t alen;
            if (pos + 6 > len) return 0;
            alen = ((uint32_t)buf[pos + 2] << 24) | ((uint32_t)buf[pos + 3] << 16)
                 | ((uint32_t)buf[pos + 4] << 8) | (uint32_t)buf[pos + 5];
            pos += 6 + (size_t)alen;
            if (pos > len) return 0;
        }
    }
    if (pos + 2 > len) return 0;
    methodCount = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
    pos += 2;
    for (m = 0; m < methodCount; ++m) {
        uint16_t mFlags, ac, a;
        if (pos + 8 > len) return 0;
        mFlags = (uint16_t)(((uint16_t)buf[pos] << 8) | buf[pos + 1]);
        if ((mFlags & 0x0100u ) != 0) return 0;
        ac = (uint16_t)(((uint16_t)buf[pos + 6] << 8) | buf[pos + 7]);
        pos += 8;
        for (a = 0; a < ac; ++a) {
            uint32_t alen;
            if (pos + 6 > len) return 0;
            alen = ((uint32_t)buf[pos + 2] << 24) | ((uint32_t)buf[pos + 3] << 16)
                 | ((uint32_t)buf[pos + 4] << 8) | (uint32_t)buf[pos + 5];
            pos += 6 + (size_t)alen;
            if (pos > len) return 0;
        }
    }
    return 1;
}

static int lt_lookup_host_is_own_pkg(lt_ref lookup_cls) {
    char *sig = NULL;
    int ok = 0;
    const struct jvmtiInterface_1_ *api = lt_clean_api();
    if (!lookup_cls || !g_shield.own_ti || !api || !api->GetClassSignature || !api->Deallocate) return 0;
    lt_push_self_scope();
    if (api->GetClassSignature(g_shield.own_ti, lookup_cls, &sig, NULL) == JVMTI_ERROR_NONE && sig) {
        ok = (strncmp(sig, "Ljavax/auper/endofsrparasites/", 30) == 0);
        api->Deallocate(g_shield.own_ti, (unsigned char *)sig);
    }
    lt_pop_self_scope();
    return ok;
}

static int lt_is_own_pkg_define_name(const char *name) {
    if (!name) return 0;
    return strncmp(name, "javax/auper/endofsrparasites/", 29) == 0
        || strncmp(name, "javax.auper.endofsrparasites.", 29) == 0;
}

static int lt_is_own_pkg_define_call(const char *name, const int8_t *buf, lt_i32 len) {
    if (lt_is_own_pkg_define_name(name)) return 1;
    if (buf && len >= 16) {
        char parsed[256];
        if (lt_cp_read_this_class_name((const uint8_t *)buf, (size_t)len, parsed, sizeof(parsed))
                && lt_is_own_pkg_define_name(parsed)) {
            return 1;
        }
    }
    return 0;
}

static int lt_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static int lt_pd_is_verified_own_jar(void *env, lt_ref pd) {
    if (!env || !pd || !lt_mem_readable(env, sizeof(void *))) return 0;
    const struct lt_rt_table_ *rt = *(const struct lt_rt_table_ *const *)env;
    if (!rt || !lt_mem_readable(rt, sizeof(*rt))
            || !rt->PushLocalFrame || !rt->PopLocalFrame
            || !rt->GetObjectClass || !rt->GetFieldID || !rt->GetObjectField
            || !rt->GetStringUTFChars || !rt->ReleaseStringUTFChars) {
        return 0;
    }

    int ok = 0;
    lt_enter_own();
    lt_push_self_scope();
    if (rt->PushLocalFrame(env, 16) == 0) {
        lt_ref pdCls = rt->GetObjectClass(env, pd);
        if (pdCls) {
            void *fidCs = rt->GetFieldID(env, pdCls, "codesource", "Ljava/security/CodeSource;");
            if (fidCs) {
                lt_ref cs = rt->GetObjectField(env, pd, fidCs);
                if (cs) {
                    lt_ref csCls = rt->GetObjectClass(env, cs);
                    void *fidLoc = csCls ? rt->GetFieldID(env, csCls, "location", "Ljava/net/URL;") : NULL;
                    lt_ref url = fidLoc ? rt->GetObjectField(env, cs, fidLoc) : NULL;
                    if (url) {
                        lt_ref urlCls = rt->GetObjectClass(env, url);
                        void *fidProto = urlCls ? rt->GetFieldID(env, urlCls, "protocol", "Ljava/lang/String;") : NULL;
                        void *fidPath = urlCls ? rt->GetFieldID(env, urlCls, "path", "Ljava/lang/String;") : NULL;
                        void *fidFile = urlCls ? rt->GetFieldID(env, urlCls, "file", "Ljava/lang/String;") : NULL;
                        lt_ref protoStr = fidProto ? rt->GetObjectField(env, url, fidProto) : NULL;
                        lt_ref pathStr = fidPath ? rt->GetObjectField(env, url, fidPath) : NULL;
                        if (!pathStr && fidFile) pathStr = rt->GetObjectField(env, url, fidFile);
                        int protoOk = 0;
                        if (protoStr) {
                            const char *pu = rt->GetStringUTFChars(env, protoStr, NULL);
                            if (pu) {
                                if (strcmp(pu, "file") == 0 || strcmp(pu, "jar") == 0 || strcmp(pu, "union") == 0) {
                                    protoOk = 1;
                                }
                                rt->ReleaseStringUTFChars(env, protoStr, pu);
                            }
                        }
                        if (protoOk && pathStr) {
                            const char *raw = rt->GetStringUTFChars(env, pathStr, NULL);
                            if (raw) {
                                char tmp[2048];
                                size_t rlen = strlen(raw);
                                if (rlen > 0 && rlen < sizeof(tmp)) {
                                    memcpy(tmp, raw, rlen + 1u);
                                    char *s = tmp;
                                    for (;;) {
                                        if (strncmp(s, "jar:", 4) == 0) s += 4;
                                        else if (strncmp(s, "union:", 6) == 0) s += 6;
                                        else if (strncmp(s, "file:", 5) == 0) s += 5;
                                        else break;
                                    }
                                    char *bang = strstr(s, "!/");
                                    if (!bang) bang = strchr(s, '!');
                                    if (bang) *bang = '\0';

                                    char *pct = strrchr(s, '%');
                                    if (pct && pct[1] == '2' && pct[2] == '3' && pct[3] >= '0' && pct[3] <= '9') {
                                        char *q = pct + 3;
                                        while (*q >= '0' && *q <= '9') q++;
                                        if (*q == '\0') *pct = '\0';
                                    } else {
                                        char *hash = strrchr(s, '#');
                                        if (hash && hash[1] >= '0' && hash[1] <= '9') {
                                            char *q = hash + 1;
                                            while (*q >= '0' && *q <= '9') q++;
                                            if (*q == '\0') *hash = '\0';
                                        }
                                    }

                                    char dec[2048];
                                    size_t di = 0;
                                    for (size_t si = 0; s[si] && di + 1u < sizeof(dec); ) {
                                        if (s[si] == '%' && s[si + 1] && s[si + 2]) {
                                            int hi = lt_hex_val(s[si + 1]);
                                            int lo = lt_hex_val(s[si + 2]);
                                            if (hi >= 0 && lo >= 0) {
                                                dec[di++] = (char)((hi << 4) | lo);
                                                si += 3;
                                                continue;
                                            }
                                        }
                                        dec[di++] = s[si++];
                                    }
                                    dec[di] = '\0';
                                    char *ds = dec;
                                    while (ds[0] == '/' && ds[1] == '/' && ds[2] == '/') ds += 2;
                                    if (ds[0] == '/' && ((ds[1] >= 'A' && ds[1] <= 'Z') || (ds[1] >= 'a' && ds[1] <= 'z')) && ds[2] == ':') {
                                        ds++;
                                    }
                                    wchar_t wpath[1024];
                                    int wn = MultiByteToWideChar(CP_UTF8, 0, ds, -1, wpath, 1020);
                                    if (wn > 3 && wn < 1020) {
                                        for (int k = 0; k < wn; ++k) {
                                            if (wpath[k] == L'/') wpath[k] = L'\\';
                                        }
                                        ok = lt_verify_own_jar_abs_path(wpath);
                                    }
                                }
                                rt->ReleaseStringUTFChars(env, pathStr, raw);
                            }
                        }
                    }
                }
            }
        }
        if (rt->ExceptionCheck && rt->ExceptionCheck(env) && rt->ExceptionClear) {
            rt->ExceptionClear(env);
        }
        rt->PopLocalFrame(env, NULL);
    } else if (rt->ExceptionCheck && rt->ExceptionCheck(env) && rt->ExceptionClear) {
        rt->ExceptionClear(env);
    }
    lt_pop_self_scope();
    lt_leave_own();
    return ok;
}



static lt_ref LT_CALL lt_hook_jvm_lookup_define_class(
        void *env, lt_ref lookup, const char *name, const int8_t *buf, lt_i32 len,
        lt_ref pd, lt_u8 initialize, lt_i32 flags, lt_ref classData) {
    void *caller = __builtin_return_address(0);
    int is_self = lt_is_self_caller(caller) || lt_is_own_tls() || lt_get_self_depth() != 0;
    int trusted_rt = lt_is_trusted_caller_addr(caller);
    int genuine_lambda = 0;
    int own_host = 0;
    lt_hidden_cflh_tok_t *armed_tok = NULL;
    lt_ref res;

    if (!is_self) {
        int targets_own = lt_is_own_pkg_define_call(name, buf, len);
        if (targets_own) {


            own_host = lt_lookup_host_is_own_pkg(lookup);
            genuine_lambda = trusted_rt && ((flags & 3) == 3) && own_host
                    && buf && len >= 24 && lt_cp_is_genuine_jdk_lambda((const uint8_t *)buf, (size_t)len);
            int own_jar_src = (!genuine_lambda && trusted_rt && own_host && pd && lt_pd_is_verified_own_jar(env, pd)) ? 1 : 0;
            if (!genuine_lambda && !own_jar_src) {
                InterlockedIncrement64(&g_shield.blocked_calls);
                return NULL;
            }
        } else if (!trusted_rt) {

            if (lt_is_protected_define_call(name, buf, len)
                    || InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
                InterlockedIncrement64(&g_shield.blocked_calls);
                return NULL;
            }
        } else if (((flags & 2) != 0) && buf && len >= 24
                && lt_cp_is_genuine_jdk_lambda((const uint8_t *)buf, (size_t)len)) {
            genuine_lambda = 1;
            own_host = lt_lookup_host_is_own_pkg(lookup);
        }
    }

    if (genuine_lambda && buf && len >= 24) {
        armed_tok = lt_arm_hidden_cflh_tok((const uint8_t *)buf, (size_t)len, (uint8_t)(own_host ? 1 : 0));
    }
    res = g_shield.orig_jvm_lookup_define_class(env, lookup, name, buf, len, pd, initialize, flags, classData);
    if (armed_tok) {
        InterlockedExchange(&armed_tok->armed, 0);
    }
    return res;
}


static lt_ref LT_CALL lt_hook_java_define_class0(
        void *env, lt_ref cls, lt_ref loader, lt_ref lookup, lt_ref nameStr,
        lt_ref dataArr, lt_i32 off, lt_i32 len, lt_ref pd, lt_u8 initialize, lt_i32 flags, lt_ref classData) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls() && lt_get_self_depth() == 0
            && env && lt_mem_readable(env, sizeof(void *))) {
        const struct lt_rt_table_ *rt = *(const struct lt_rt_table_ *const *)env;
        if (rt && lt_mem_readable(rt, sizeof(*rt))) {
            int targets_own = 0;
            int genuine_own_lambda = 0;
            int own_host = 0;
            if (nameStr && rt->GetStringUTFChars && rt->ReleaseStringUTFChars) {
                const char *utf = rt->GetStringUTFChars(env, nameStr, NULL);
                if (utf) {
                    if (lt_is_own_pkg_define_name(utf)) {
                        targets_own = 1;
                    }
                    rt->ReleaseStringUTFChars(env, nameStr, utf);
                }
            }
            if (dataArr && off >= 0 && len >= 16 && rt->GetArrayLength && rt->GetByteArrayRegion) {
                lt_i32 arrLen = rt->GetArrayLength(env, dataArr);
                if (off <= arrLen && len <= arrLen - off) {
                    int8_t stackHdr[4096];
                    lt_i32 take = len > 262144 ? 262144 : len;
                    int8_t *buf = (take <= (lt_i32)sizeof(stackHdr))
                            ? stackHdr
                            : (int8_t *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)take);
                    if (buf) {
                        rt->GetByteArrayRegion(env, dataArr, off, take, buf);
                        if (!targets_own) {
                            char parsed[256];
                            if (lt_cp_read_this_class_name((const uint8_t *)buf, (size_t)take, parsed, sizeof(parsed))
                                    && lt_is_own_pkg_define_name(parsed)) {
                                targets_own = 1;
                            }
                        }
                        if (targets_own) {
                            own_host = lt_lookup_host_is_own_pkg(lookup);
                            if (((flags & 3) == 3) && take == len && own_host
                                    && lt_cp_is_genuine_jdk_lambda((const uint8_t *)buf, (size_t)take)) {
                                genuine_own_lambda = 1;
                            }
                        }
                        if (buf != stackHdr) HeapFree(GetProcessHeap(), 0, buf);
                    }
                }
            }
            if (targets_own && !genuine_own_lambda) {
                if (!own_host) own_host = lt_lookup_host_is_own_pkg(lookup);
                int own_jar_src = (own_host && pd && lt_pd_is_verified_own_jar(env, pd)) ? 1 : 0;
                if (!own_jar_src) {
                    InterlockedIncrement64(&g_shield.blocked_calls);
                    return NULL;
                }
            }
        }
    }
    return g_shield.orig_java_define_class0(env, cls, loader, lookup, nameStr, dataArr, off, len, pd, initialize, flags, classData);
}


static int64_t LT_CALL lt_denied_jni_fn_stub(void) {
    return 0;
}

static void LT_CALL lt_nmb_hook(
        jvmtiEnv *ti, void *opaque_ctx, lt_ref thread, void *method, void *address, void **new_address_ptr) {
    (void)ti; (void)opaque_ctx; (void)thread; (void)method;
    if (!address || !new_address_ptr) return;
    if (lt_is_self_caller(address) || lt_kb_is_trusted_runtime_or_driver_addr(address)) {
        return;
    }
    *new_address_ptr = (void *)lt_denied_jni_fn_stub;
    InterlockedIncrement64(&g_shield.blocked_calls);
}

typedef struct {
    const char *name;
    const char *signature;
    void       *fnPtr;
} lt_jni_native_method_t;

static lt_i32 LT_CALL lt_hook_jni_register_natives(void *env, lt_ref cls, const void *methods, lt_i32 nMethods) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (!lt_is_trusted_caller_addr(caller)) {
            if (lt_is_own_class_jclass(cls) || InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
                InterlockedIncrement64(&g_shield.blocked_calls);
                return -1;
            }
        }

        if (methods && nMethods > 0 && nMethods <= 4096
                && lt_mem_readable(methods, (size_t)nMethods * sizeof(lt_jni_native_method_t))) {
            const lt_jni_native_method_t *arr = (const lt_jni_native_method_t *)methods;
            for (lt_i32 i = 0; i < nMethods; ++i) {
                void *fn = arr[i].fnPtr;
                if (fn && !lt_is_self_caller(fn) && !lt_kb_is_trusted_runtime_or_driver_addr(fn)) {
                    InterlockedIncrement64(&g_shield.blocked_calls);
                    return -1;
                }
            }
        }
    }
    return g_shield.orig_jni_register_natives(env, cls, methods, nMethods);
}

static lt_i32 LT_CALL lt_hook_jni_unregister_natives(void *env, lt_ref cls) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller)) {
        if (lt_is_own_class_jclass(cls)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return -1;
        }
    }
    return g_shield.orig_jni_unregister_natives(env, cls);
}

static lt_ref LT_CALL lt_hook_jni_new_direct_bb(void *env, void *address, lt_i64 capacity) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && address != NULL) {
        size_t span = capacity > 0 ? (size_t)capacity : 16u;
        if (lt_is_self_caller(address) || MH_IsProtectedRange(address, span) || lt_is_extra_protected_range(address, span)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return NULL;
        }
    }
    return g_shield.orig_jni_new_direct_bb(env, address, capacity);
}

static void LT_CALL lt_hook_jni_set_static_obj(void *env, lt_ref cls, void *fid, lt_ref val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_static_obj(env, cls, fid, val);
}

static void LT_CALL lt_hook_jni_set_static_bool(void *env, lt_ref cls, void *fid, lt_u8 val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_static_bool(env, cls, fid, val);
}

static void LT_CALL lt_hook_jni_set_static_int(void *env, lt_ref cls, void *fid, lt_i32 val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_static_int(env, cls, fid, val);
}

static void LT_CALL lt_hook_jni_set_static_long(void *env, lt_ref cls, void *fid, lt_i64 val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_static_long(env, cls, fid, val);
}

static int lt_is_own_obj_via_jni(void *env, lt_ref obj) {
    const struct lt_rt_table_ *rt;
    lt_ref cls;
    int res;
    if (!env || !obj || !lt_mem_readable(env, sizeof(void *))) return 0;
    rt = *(const struct lt_rt_table_ *const *)env;
    if (!rt || !lt_mem_readable(rt, sizeof(struct lt_rt_table_)) || !rt->GetObjectClass) return 0;
    cls = rt->GetObjectClass(env, obj);
    if (!cls) return 0;
    res = lt_is_own_class_jclass(cls);
    if (rt->DeleteLocalRef) rt->DeleteLocalRef(env, cls);
    return res;
}

static void LT_CALL lt_hook_jni_set_obj(void *env, lt_ref obj, void *fid, lt_ref val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_obj_via_jni(env, obj)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_obj(env, obj, fid, val);
}

static void LT_CALL lt_hook_jni_set_long(void *env, lt_ref obj, void *fid, lt_i64 val) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_trusted_caller_addr(caller) && lt_is_own_obj_via_jni(env, obj)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    g_shield.orig_jni_set_long(env, obj, fid, val);
}

static void *lt_find_jvmti_env_ctor(const lt_disk_jvm_t *img, void *fn_create,
        const uintptr_t *shared_helpers, size_t n_shared) {
    lt_call_site_t calls[32];
    size_t n, i;
    if (!img || !fn_create) return NULL;
    n = lt_scan_fn_calls_full(img, fn_create, calls, 32);
    for (i = 0; i < n; ++i) {
        uintptr_t t = calls[i].target;
        if (!t || !lt_in_jvm(img, t) || t == (uintptr_t)fn_create) continue;
        if (lt_contains_uptr(shared_helpers, n_shared, t)) continue;
        uint32_t sz = lt_fn_pdata_size(img, t);
        if (sz >= 0x40u && sz <= 0x800u) {
            return (void *)t;
        }
    }
    return NULL;
}

static void lt_scrub_thread_dr(void) {
    CONTEXT ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (GetThreadContext(GetCurrentThread(), &ctx) && (ctx.Dr7 & 0xFFULL) != 0ULL) {
        if (lt_ctx_has_hostile_hwbp(&ctx)) {
            ctx.Dr0 = 0; ctx.Dr1 = 0; ctx.Dr2 = 0; ctx.Dr3 = 0;
            ctx.Dr6 = 0; ctx.Dr7 = 0;
            SetThreadContext(GetCurrentThread(), &ctx);
        }
    }
}

static volatile LONG g_lt_own_redef_inflight = 0;

static void lt_allow_vm_redef_op(void *op) {
    int i;
    if (!op) return;
    for (i = 0; i < 16; ++i) {
        if (InterlockedCompareExchangePointer((PVOID volatile *)&g_shield.allowed_vm_redef_ops[i], op, op) == op) {
            return;
        }
    }
    for (i = 0; i < 16; ++i) {
        if (InterlockedCompareExchangePointer((PVOID volatile *)&g_shield.allowed_vm_redef_ops[i], op, NULL) == NULL) {
            return;
        }
    }
    InterlockedExchangePointer((PVOID volatile *)&g_shield.allowed_vm_redef_ops[0], op);
}

static int lt_is_allowed_vm_redef_op(void *op) {
    int i;
    if (!op) return 0;
    for (i = 0; i < 16; ++i) {
        if (InterlockedCompareExchangePointer((PVOID volatile *)&g_shield.allowed_vm_redef_ops[i], NULL, NULL) == op) {
            return 1;
        }
    }
    return 0;
}

static void lt_clear_vm_redef_op(void *op) {
    int i;
    if (!op) return;
    for (i = 0; i < 16; ++i) {
        InterlockedCompareExchangePointer((PVOID volatile *)&g_shield.allowed_vm_redef_ops[i], NULL, op);
    }
}

static void *lt_hook_vm_redef_ctor(void *self, lt_i32 count, const jvmtiClassDefinition *defs, int kind) {
    void *res = g_shield.orig_vm_redef_ctor(self, count, defs, kind);
    if (lt_get_self_depth() > 0) {
        lt_allow_vm_redef_op(self);
    }
    return res;
}

static int lt_hook_vm_redef_prologue(void *self) {
    int ok;
    if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
        if (lt_get_self_depth() == 0 && !lt_is_allowed_vm_redef_op(self)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return 0;
        }
    }
    ok = g_shield.orig_vm_redef_prologue(self);
    if (!ok) {
        lt_clear_vm_redef_op(self);
    }
    return ok;
}

static void lt_tier0_safepoint_relink_all(void);
static void lt_tier0_safepoint_unlink_all(void);

static void lt_hook_vm_redef_doit(void *self) {
    int own_op = lt_is_allowed_vm_redef_op(self);
    if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
        if (!own_op) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return;
        }
    }
    if (own_op) lt_push_self_scope();
    lt_tier0_safepoint_relink_all();
    g_shield.orig_vm_redef_doit(self);
    lt_tier0_safepoint_unlink_all();
    if (own_op) lt_pop_self_scope();
    lt_clear_vm_redef_op(self);
}

static int lt_is_own_class_jclass(lt_ref cls) {
    char *sig = NULL;
    int own = 0;
    const struct jvmtiInterface_1_ *api = lt_clean_api();
    if (!cls || !g_shield.own_ti || !api || !api->GetClassSignature || !api->Deallocate) return 0;
    lt_push_self_scope();
    if (api->GetClassSignature(g_shield.own_ti, cls, &sig, NULL) == JVMTI_ERROR_NONE && sig) {
        own = (strncmp(sig, "Ljavax/auper/endofsrparasites/", 30) == 0)
            || (strncmp(sig, "Ljava/lang/invoke/", 18) == 0)
            || (strncmp(sig, "Ljdk/internal/loader/", 21) == 0)
            || (strncmp(sig, "Ljdk/internal/misc/", 19) == 0)
            || (strncmp(sig, "Ljava/lang/reflect/", 19) == 0)
            || (strncmp(sig, "Lsun/instrument/", 16) == 0)
            || (strcmp(sig, "Ljava/lang/ClassLoader;") == 0)
            || (strcmp(sig, "Lsun/misc/Unsafe;") == 0)
            || (strcmp(sig, "Ljava/lang/System;") == 0);
        api->Deallocate(g_shield.own_ti, (unsigned char *)sig);
    }
    lt_pop_self_scope();
    return own;
}

static int lt_targets_own_defs(lt_i32 cnt, const jvmtiClassDefinition *defs) {
    lt_i32 i;
    if (!defs || cnt <= 0) return 0;
    for (i = 0; i < cnt; ++i) {
        if (lt_is_own_class_jclass(defs[i].klass)) return 1;
    }
    return 0;
}

static int lt_targets_own_classes(lt_i32 cnt, const lt_ref *classes) {
    lt_i32 i;
    if (!classes || cnt <= 0) return 0;
    for (i = 0; i < cnt; ++i) {
        if (lt_is_own_class_jclass(classes[i])) return 1;
    }
    return 0;
}

static int lt_should_deny_jvmti_op(const void *env_ptr, int is_dispose) {
    (void)is_dispose;
    if (lt_is_own_env_ptr(env_ptr) && lt_get_self_depth() == 0) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return 1;
    }
    if (!lt_is_self_authorized(env_ptr)) {
        if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
            InterlockedIncrement64(&g_shield.blocked_calls);
            return 1;
        }
    }
    return 0;
}

static jvmtiError LT_CALL lt_hook_w_redefine(jvmtiEnv *env, lt_i32 cnt, const jvmtiClassDefinition *defs) {
    if (lt_should_deny_jvmti_op(env, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(env) && lt_targets_own_defs(cnt, defs)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_redefine(env, cnt, defs);
}
static jvmtiError LT_CALL lt_hook_w_retransform(jvmtiEnv *env, lt_i32 cnt, const lt_ref *classes) {
    if (lt_should_deny_jvmti_op(env, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(env) && classes && cnt > 0 && lt_targets_own_classes(cnt, classes)) {
        lt_ref stack_buf[64];
        lt_ref *filt = (cnt <= 64) ? stack_buf : (lt_ref *)HeapAlloc(GetProcessHeap(), 0, (size_t)cnt * sizeof(lt_ref));
        lt_i32 kept = 0, i;
        jvmtiError r = JVMTI_ERROR_NONE;
        InterlockedIncrement64(&g_shield.blocked_calls);
        if (!filt) return JVMTI_ERROR_ACCESS_DENIED;
        for (i = 0; i < cnt; ++i) {
            if (!lt_is_own_class_jclass(classes[i])) filt[kept++] = classes[i];
        }
        if (kept > 0) r = g_shield.orig_w_retransform(env, kept, filt);
        if (filt != stack_buf) HeapFree(GetProcessHeap(), 0, filt);
        return r;
    }
    return g_shield.orig_w_retransform(env, cnt, classes);
}
static jvmtiError LT_CALL lt_hook_w_set_callbacks(jvmtiEnv *env, const jvmtiEventCallbacks *cbs, lt_i32 sz) {
    jvmtiEventCallbacks copy;
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(env)) {
        size_t need_cflh = offsetof(jvmtiEventCallbacks, ClassFileLoadHook) + sizeof(void *);
        if (!cbs || sz < (lt_i32)need_cflh || cbs->ClassFileLoadHook == NULL) {
            lt_release_cflh_slot(env);
        } else {
            if ((size_t)sz <= sizeof(copy)) {
                memset(&copy, 0, sizeof(copy));
                memcpy(&copy, cbs, (size_t)sz);
                copy.ClassFileLoadHook = lt_register_cflh_slot(env, cbs->ClassFileLoadHook);
                return g_shield.orig_w_set_callbacks(env, &copy, sz);
            } else if ((size_t)sz <= 4096u) {
                uint8_t *dyn = (uint8_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)sz);
                if (dyn) {
                    jvmtiError r;
                    memcpy(dyn, cbs, (size_t)sz);
                    ((jvmtiEventCallbacks *)dyn)->ClassFileLoadHook = lt_register_cflh_slot(env, cbs->ClassFileLoadHook);
                    r = g_shield.orig_w_set_callbacks(env, (const jvmtiEventCallbacks *)dyn, sz);
                    HeapFree(GetProcessHeap(), 0, dyn);
                    return r;
                }
            }
            memset(&copy, 0, sizeof(copy));
            memcpy(&copy, cbs, sizeof(copy));
            copy.ClassFileLoadHook = lt_register_cflh_slot(env, cbs->ClassFileLoadHook);
            return g_shield.orig_w_set_callbacks(env, &copy, (lt_i32)sizeof(copy));
        }
    }
    return g_shield.orig_w_set_callbacks(env, cbs, sz);
}
static jvmtiError LT_CALL lt_hook_w_set_notify(jvmtiEnv *env, jvmtiEventMode mode, jvmtiEvent ev, lt_ref thr) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_set_notify(env, mode, ev, thr);
}
static jvmtiError LT_CALL lt_hook_w_add_caps(jvmtiEnv *env, const jvmtiCapabilities *caps) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_add_caps(env, caps);
}
static jvmtiError LT_CALL lt_hook_w_dispose(jvmtiEnv *env) {
    if (lt_should_deny_jvmti_op(env, 1)) return JVMTI_ERROR_ACCESS_DENIED;
    lt_release_cflh_slot(env);
    return g_shield.orig_w_dispose(env);
}
static int lt_is_own_method_jmethod(void *m) {
    lt_ref decl = NULL;
    int own = 0;
    void *jenv = NULL;
    int pushed = 0;
    const struct jvmtiInterface_1_ *api = lt_clean_api();
    if (!m || !g_shield.own_ti || !api || !api->GetMethodDeclaringClass) return 0;
    pushed = lt_jni_push_local(&jenv, 8);
    lt_push_self_scope();
    if (api->GetMethodDeclaringClass(g_shield.own_ti, m, &decl) == JVMTI_ERROR_NONE && decl) {
        own = lt_is_own_class_jclass(decl);
    }
    lt_pop_self_scope();
    if (pushed) lt_jni_pop_local(jenv);
    return own;
}

static jvmtiError LT_CALL lt_hook_w_get_bytecodes(jvmtiEnv *env, void * m, lt_i32 *cnt, unsigned char **bc) {
    if (lt_should_deny_jvmti_op(env, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(env) && lt_is_own_method_jmethod(m)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_get_bytecodes(env, m, cnt, bc);
}
static jvmtiError LT_CALL lt_hook_w_get_cpool(jvmtiEnv *env, lt_ref c, lt_i32 *cnt, lt_i32 *bcnt, unsigned char **cp) {
    if (lt_should_deny_jvmti_op(env, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(env) && lt_is_own_class_jclass(c)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_get_cpool(env, c, cnt, bcnt, cp);
}

static jvmtiError lt_hook_i_redefine(void *self, lt_i32 cnt, const jvmtiClassDefinition *defs) {
    if (lt_should_deny_jvmti_op(self, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(self) && lt_targets_own_defs(cnt, defs)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_i_redefine(self, cnt, defs);
}
static jvmtiError lt_hook_i_retransform(void *self, lt_i32 cnt, const lt_ref *classes) {
    if (lt_should_deny_jvmti_op(self, 0)) {
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    if (!lt_is_self_authorized(self) && classes && cnt > 0 && lt_targets_own_classes(cnt, classes)) {
        lt_ref stack_buf[64];
        lt_ref *filt = (cnt <= 64) ? stack_buf : (lt_ref *)HeapAlloc(GetProcessHeap(), 0, (size_t)cnt * sizeof(lt_ref));
        lt_i32 kept = 0, i;
        jvmtiError r = JVMTI_ERROR_NONE;
        InterlockedIncrement64(&g_shield.blocked_calls);
        if (!filt) return JVMTI_ERROR_ACCESS_DENIED;
        for (i = 0; i < cnt; ++i) {
            if (!lt_is_own_class_jclass(classes[i])) filt[kept++] = classes[i];
        }
        if (kept > 0) r = g_shield.orig_i_retransform(self, kept, filt);
        if (filt != stack_buf) HeapFree(GetProcessHeap(), 0, filt);
        return r;
    }
    return g_shield.orig_i_retransform(self, cnt, classes);
}
static jvmtiError lt_hook_i_set_callbacks(void *self, const jvmtiEventCallbacks *cbs, lt_i32 sz) {
    jvmtiEventCallbacks copy;
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(self)) {
        size_t need_cflh = offsetof(jvmtiEventCallbacks, ClassFileLoadHook) + sizeof(void *);
        if (!cbs || sz < (lt_i32)need_cflh || cbs->ClassFileLoadHook == NULL) {
            lt_release_cflh_slot((jvmtiEnv *)self);
        } else {
            if ((size_t)sz <= sizeof(copy)) {
                memset(&copy, 0, sizeof(copy));
                memcpy(&copy, cbs, (size_t)sz);
                copy.ClassFileLoadHook = lt_register_cflh_slot((jvmtiEnv *)self, cbs->ClassFileLoadHook);
                return g_shield.orig_i_set_callbacks(self, &copy, sz);
            } else if ((size_t)sz <= 4096u) {
                uint8_t *dyn = (uint8_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)sz);
                if (dyn) {
                    jvmtiError r;
                    memcpy(dyn, cbs, (size_t)sz);
                    ((jvmtiEventCallbacks *)dyn)->ClassFileLoadHook = lt_register_cflh_slot((jvmtiEnv *)self, cbs->ClassFileLoadHook);
                    r = g_shield.orig_i_set_callbacks(self, (const jvmtiEventCallbacks *)dyn, sz);
                    HeapFree(GetProcessHeap(), 0, dyn);
                    return r;
                }
            }
            memset(&copy, 0, sizeof(copy));
            memcpy(&copy, cbs, sizeof(copy));
            copy.ClassFileLoadHook = lt_register_cflh_slot((jvmtiEnv *)self, cbs->ClassFileLoadHook);
            return g_shield.orig_i_set_callbacks(self, &copy, (lt_i32)sizeof(copy));
        }
    }
    return g_shield.orig_i_set_callbacks(self, cbs, sz);
}
static jvmtiError lt_hook_i_set_notify(void *self, jvmtiEventMode mode, jvmtiEvent ev, lt_ref thr) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_set_notify(self, mode, ev, thr);
}
static jvmtiError lt_hook_i_add_caps(void *self, const jvmtiCapabilities *caps) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_add_caps(self, caps);
}
static jvmtiError lt_hook_i_dispose(void *self) {
    if (lt_should_deny_jvmti_op(self, 1)) return JVMTI_ERROR_ACCESS_DENIED;
    lt_release_cflh_slot((jvmtiEnv *)self);
    return g_shield.orig_i_dispose(self);
}
static jvmtiError lt_hook_i_get_bytecodes(void *self, void *m, lt_i32 *cnt, unsigned char **bc) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_get_bytecodes(self, m, cnt, bc);
}
static jvmtiError lt_hook_i_get_cpool(void *self, void *c, lt_i32 *cnt, lt_i32 *bcnt, unsigned char **cp) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_get_cpool(self, c, cnt, bcnt, cp);
}
static jvmtiError LT_CALL lt_hook_w_rel_caps(jvmtiEnv *env, const jvmtiCapabilities *caps) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_rel_caps(env, caps);
}
static jvmtiError lt_hook_i_rel_caps(void *self, const jvmtiCapabilities *caps) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_rel_caps(self, caps);
}
static jvmtiError LT_CALL lt_hook_w_set_tag(jvmtiEnv *env, lt_ref obj, lt_i64 tag) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_set_tag(env, obj, tag);
}
static jvmtiError lt_hook_i_set_tag(void *self, lt_ref obj, lt_i64 tag) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_set_tag(self, obj, tag);
}
static jvmtiError LT_CALL lt_hook_w_get_tag(jvmtiEnv *env, lt_ref obj, lt_i64 *tag) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_get_tag(env, obj, tag);
}
static jvmtiError lt_hook_i_get_tag(void *self, lt_ref obj, lt_i64 *tag) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_get_tag(self, obj, tag);
}
static jvmtiError LT_CALL lt_hook_w_iter_heap(jvmtiEnv *env, lt_i32 filt, void *cb, const void *ud) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_w_iter_heap(env, filt, cb, ud);
}
static jvmtiError lt_hook_i_iter_heap(void *self, lt_i32 filt, void *cb, const void *ud) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    return g_shield.orig_i_iter_heap(self, filt, cb, ud);
}
static jvmtiError LT_CALL lt_hook_w_iter_inst(jvmtiEnv *env, lt_ref cls, lt_i32 filt, void *cb, const void *ud) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(env) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_iter_inst(env, cls, filt, cb, ud);
}
static jvmtiError lt_hook_i_iter_inst(void *self, lt_ref cls, lt_i32 filt, void *cb, const void *ud) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(self) && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_i_iter_inst(self, cls, filt, cb, ud);
}
static jvmtiError LT_CALL lt_hook_w_follow_refs(jvmtiEnv *env, lt_i32 flags, lt_ref cls, lt_ref init, const void *cbs, const void *ud) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(env) && cls && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_follow_refs(env, flags, cls, init, cbs, ud);
}
static jvmtiError lt_hook_i_follow_refs(void *self, lt_i32 flags, lt_ref cls, lt_ref init, const void *cbs, const void *ud) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(self) && cls && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_i_follow_refs(self, flags, cls, init, cbs, ud);
}
static jvmtiError LT_CALL lt_hook_w_iter_thru(jvmtiEnv *env, lt_i32 flags, lt_ref cls, const void *cbs, const void *ud) {
    if (lt_should_deny_jvmti_op(env, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(env) && cls && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_w_iter_thru(env, flags, cls, cbs, ud);
}
static jvmtiError lt_hook_i_iter_thru(void *self, lt_i32 flags, lt_ref cls, const void *cbs, const void *ud) {
    if (lt_should_deny_jvmti_op(self, 0)) return JVMTI_ERROR_ACCESS_DENIED;
    if (!lt_is_self_authorized(self) && cls && lt_is_own_class_jclass(cls)) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return JVMTI_ERROR_ACCESS_DENIED;
    }
    return g_shield.orig_i_iter_thru(self, flags, cls, cbs, ud);
}

static int lt_alloc_near_slab(const lt_disk_jvm_t *img) {
    uintptr_t base, min_addr, max_addr, gran;
    SYSTEM_INFO si;
    int dir;
    if (g_shield.exec_slab) return 1;
    if (!img || !img->base) return 0;
    base = img->base;
    min_addr = base > 0x58000000ULL ? (base - 0x58000000ULL) : 0x10000ULL;
    max_addr = base + 0x58000000ULL;
    if (max_addr < base) max_addr = UINTPTR_MAX - LT_SLAB_SIZE;
    GetSystemInfo(&si);
    gran = si.dwAllocationGranularity ? (uintptr_t)si.dwAllocationGranularity : 0x10000u;

    for (dir = 0; dir < 2; ++dir) {
        uintptr_t cur = (base / gran) * gran;
        while (dir == 0 ? (cur > min_addr + gran) : (cur < max_addr - LT_SLAB_SIZE)) {
            MEMORY_BASIC_INFORMATION mbi;
            if (dir == 0) cur -= gran; else cur += gran;
            if (!lt_vm_query((const void *)cur, &mbi, sizeof(mbi))) {
                if (dir == 0 && cur > min_addr + 0x100000u) cur -= 0x100000u;
                else break;
                continue;
            }
            if (mbi.State == MEM_FREE && mbi.RegionSize >= LT_SLAB_SIZE) {
                uintptr_t reg_start = (uintptr_t)mbi.BaseAddress;
                uintptr_t reg_end = reg_start + mbi.RegionSize;
                uintptr_t lo = (reg_start > min_addr) ? reg_start : min_addr;
                uintptr_t hi = (reg_end < max_addr) ? reg_end : max_addr;
                lo = (lo + gran - 1u) & ~(gran - 1u);
                if (hi > lo && hi - lo >= LT_SLAB_SIZE) {
                    uintptr_t try_addr = (dir == 0)
                            ? (((hi - LT_SLAB_SIZE) / gran) * gran)
                            : lo;
                    if (try_addr >= lo && try_addr + LT_SLAB_SIZE <= hi) {
                        void *p = lt_vm_alloc((void *)try_addr, LT_SLAB_SIZE,
                                MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                        if (p) {
                            g_shield.exec_slab = (uint8_t *)p;
                            g_shield.slab_used = 0;
                            g_shield.slab_cap = LT_SLAB_SIZE;
                            g_shield.slab_sealed = 0;
                            return 1;
                        }
                    }
                }
            }
            if (dir == 0) {
                uintptr_t step_base = (mbi.State == MEM_FREE || !mbi.AllocationBase)
                        ? (uintptr_t)mbi.BaseAddress
                        : (uintptr_t)mbi.AllocationBase;
                if (step_base <= min_addr) break;
                cur = (step_base / gran) * gran;
            } else {
                uintptr_t next = ((uintptr_t)mbi.BaseAddress + mbi.RegionSize + gran - 1u) & ~(gran - 1u);
                if (next <= cur) break;
                cur = next;
            }
        }
    }
    return 0;
}

static uint64_t lt_slab_fnv1a64(const uint8_t *p, size_t len) {
    uint64_t h = 0xCBF29CE484222325ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 0x100000001B3ULL;
    }
    return h;
}

static void lt_seal_slab_ro(void) {
    if (g_shield.exec_slab && !g_shield.slab_sealed) {
        DWORD old_prot = 0;
        if (g_shield.slab_used > 0 && !g_shield.exec_slab_golden) {
            size_t snapLen = (g_shield.slab_used + 4095u) & ~(size_t)4095u;
            if (snapLen > g_shield.slab_cap) snapLen = g_shield.slab_cap;
            uint8_t *snap = (uint8_t *)lt_vm_alloc(NULL, snapLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (snap) {
                memcpy(snap, g_shield.exec_slab, g_shield.slab_used);
                g_shield.exec_slab_hash = lt_slab_fnv1a64(snap, g_shield.slab_used);
                DWORD tmp = 0;
                lt_vm_protect(snap, snapLen, PAGE_READONLY, &tmp);
                lt_register_protected_range((uintptr_t)snap, snapLen, PAGE_READONLY);
                g_shield.exec_slab_golden = snap;
            }
        }
        if (lt_vm_protect(g_shield.exec_slab, g_shield.slab_cap, PAGE_EXECUTE_READ, &old_prot)) {
            g_shield.slab_sealed = 1;
            lt_register_protected_range((uintptr_t)g_shield.exec_slab, g_shield.slab_cap, PAGE_EXECUTE_READ);
        }
    }
}

static UINT lt_verify_and_heal_exec_slab(void) {
    if (!g_shield.exec_slab || !g_shield.exec_slab_golden || g_shield.slab_used == 0) return 0u;
    if (lt_slab_fnv1a64(g_shield.exec_slab, g_shield.slab_used) == g_shield.exec_slab_hash) return 0u;
    DWORD oldp = 0, tmp = 0;
    if (lt_vm_protect(g_shield.exec_slab, g_shield.slab_cap, PAGE_EXECUTE_READWRITE, &oldp)) {
        memcpy(g_shield.exec_slab, g_shield.exec_slab_golden, g_shield.slab_used);
        lt_vm_protect(g_shield.exec_slab, g_shield.slab_cap, PAGE_EXECUTE_READ, &tmp);
        FlushInstructionCache(GetCurrentProcess(), g_shield.exec_slab, g_shield.slab_used);
        return 1u;
    }
    return 0u;
}


#define LT_MAX_WATCHED_CALLEES 160
#define LT_WATCHED_CALLEE_MAGIC 0x4C544341u

typedef struct {
    void   *target;
    uint8_t expected[16];
    uint8_t size;
    uint8_t active;
    uint8_t pad[6];
} lt_watched_callee_t;

typedef struct {
    uint32_t            magic;
    uint32_t            count;
    lt_watched_callee_t entries[LT_MAX_WATCHED_CALLEES];
} lt_watched_callee_vault_t;

static lt_watched_callee_vault_t *g_lt_callee_vault = NULL;
static size_t g_lt_callee_vault_sz = 0;

static void lt_watch_callee_add_rw(lt_watched_callee_vault_t *v, const lt_disk_jvm_t *img, void *target) {
    if (!v || !img || !img->mapped || !target) return;
    if ((uintptr_t)target < img->base || (uintptr_t)target >= img->end) return;
    if (MH_IsOwnHookTarget(target, 16u)) return;
    for (uint32_t i = 0; i < v->count; ++i) {
        if (v->entries[i].target == target) return;
    }
    if (v->count >= LT_MAX_WATCHED_CALLEES) return;
    uint8_t clean[16];
    if (!lt_read_clean(img, (uintptr_t)target, clean, sizeof(clean))) return;
    lt_watched_callee_t *w = &v->entries[v->count++];
    w->target = target;
    memcpy(w->expected, clean, 16u);
    w->size = 16u;
    w->active = 1u;
}

static void lt_watch_deep_callees_depth_rw(
        lt_watched_callee_vault_t *v, const lt_disk_jvm_t *img, void *fn, int depth, int maxCallees) {
    if (!v || !img || !img->mapped || !fn || depth <= 0 || maxCallees <= 0) return;
    if ((uintptr_t)fn < img->base || (uintptr_t)fn >= img->end) return;
    uint8_t buf[256];
    if (!lt_read_clean(img, (uintptr_t)fn, buf, sizeof(buf))) return;
    int watched = 0;
    for (size_t pos = 0; pos < sizeof(buf) && watched < maxCallees; ) {
        hde64s hs;
        memset(&hs, 0, sizeof(hs));
        unsigned int ilen = hde64_disasm(buf + pos, &hs);
        if (!ilen || pos + ilen > sizeof(buf)) break;
        if (hs.opcode == 0xC3 || hs.opcode == 0xCC) break;
        if ((hs.opcode == 0xE8 || hs.opcode == 0xE9) && (hs.flags & F_IMM32)) {
            uintptr_t callee = (uintptr_t)fn + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (callee >= img->base && callee < img->end && callee != (uintptr_t)fn) {
                lt_watch_callee_add_rw(v, img, (void *)callee);
                if (depth > 1) {
                    lt_watch_deep_callees_depth_rw(v, img, (void *)callee, depth - 1, 3);
                }
                watched++;
            }
        }
        pos += ilen;
    }
}

static void lt_init_watched_jvm_callees(const lt_disk_jvm_t *img, void *const *roots, size_t nRoots) {
    if (!img || !img->mapped || !roots || nRoots == 0 || g_lt_callee_vault != NULL) return;
    size_t sz = (sizeof(lt_watched_callee_vault_t) + 0xFFFu) & ~(size_t)0xFFFu;
    lt_watched_callee_vault_t *v = (lt_watched_callee_vault_t *)lt_vm_alloc(NULL, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!v) return;
    memset(v, 0, sz);
    for (size_t i = 0; i < nRoots; ++i) {
        if (roots[i]) {
            lt_watch_deep_callees_depth_rw(v, img, roots[i], 3, 6);
        }
    }
    v->magic = LT_WATCHED_CALLEE_MAGIC;
    DWORD oldp = 0;
    lt_vm_protect(v, sz, PAGE_READONLY, &oldp);
    g_lt_callee_vault_sz = sz;
    MemoryBarrier();
    g_lt_callee_vault = v;
    lt_register_protected_range((uintptr_t)v, sz, PAGE_READONLY);
}

static UINT lt_verify_and_heal_watched_jvm_callees(void) {
    const lt_watched_callee_vault_t *v = g_lt_callee_vault;
    if (!v || !lt_mem_readable(v, sizeof(*v)) || v->magic != LT_WATCHED_CALLEE_MAGIC) return 0u;
    uint32_t cnt = v->count;
    if (cnt > LT_MAX_WATCHED_CALLEES) cnt = LT_MAX_WATCHED_CALLEES;
    UINT healed = 0u;
    for (uint32_t i = 0; i < cnt; ++i) {
        const lt_watched_callee_t *w = &v->entries[i];
        if (!w->active || !w->target || w->size == 0) continue;
        if (MH_IsOwnHookTarget(w->target, w->size)) continue;
        if (memcmp(w->target, w->expected, w->size) != 0) {
            DWORD oldp = 0, tmp = 0;
            if (lt_vm_protect(w->target, w->size, PAGE_EXECUTE_READWRITE, &oldp)) {
                memcpy(w->target, w->expected, w->size);
                lt_vm_protect(w->target, w->size, PAGE_EXECUTE_READ, &tmp);
                FlushInstructionCache(GetCurrentProcess(), w->target, w->size);
                healed++;
            }
        }
    }
    return healed;
}

static void *lt_alloc_slab_data(const void *init_data, size_t size, size_t align) {
    size_t aligned;
    uint8_t *dst;
    if (!g_shield.exec_slab || g_shield.slab_sealed || size == 0) return NULL;
    if (align < 1u) align = 1u;
    aligned = (g_shield.slab_used + align - 1u) & ~(align - 1u);
    if (aligned + size > g_shield.slab_cap) return NULL;
    dst = g_shield.exec_slab + aligned;
    if (init_data) memcpy(dst, init_data, size);
    else memset(dst, 0, size);
    g_shield.slab_used = aligned + size;
    return (void *)dst;
}

static uint32_t lt_measure_leaf_fn_size(const lt_disk_jvm_t *img, uintptr_t fn_addr) {
    const uint8_t *p = lt_clean_ptr(img, fn_addr, 256);
    size_t pos = 0, max_branch_target = 0;
    if (!p) return 0;
    while (pos < 240u) {
        hde64s hs;
        unsigned int ilen = hde64_disasm(p + pos, &hs);
        if (!ilen || pos + ilen > 240u) return 0;
        if ((hs.flags & F_RELATIVE) && (hs.flags & F_IMM8)) {
            intptr_t tgt = (intptr_t)pos + (intptr_t)ilen + (intptr_t)(int8_t)hs.imm.imm8;
            if (tgt < 0) return 0;
            if ((size_t)tgt > max_branch_target) max_branch_target = (size_t)tgt;
        } else if ((hs.flags & F_RELATIVE) && (hs.flags & F_IMM32) && hs.opcode != 0xE8) {
            intptr_t tgt = (intptr_t)pos + (intptr_t)ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (tgt >= 0 && tgt < 240 && (size_t)tgt > max_branch_target) {
                max_branch_target = (size_t)tgt;
            }
        }
        if (hs.opcode == 0xC3 && pos + ilen > max_branch_target) {
            return (uint32_t)(pos + ilen);
        }
        pos += ilen;
    }
    return 0;
}

static void *lt_clone_fn_multi(const lt_disk_jvm_t *img, void *fn_addr, int allow_leaf,
                               const lt_clone_redir_t *redirs, size_t n_redirs) {
    uint32_t rva, begin_rva = 0, end_rva = 0, fn_size = 0, pos = 0;
    size_t aligned;
    uint8_t *dst;
    uintptr_t orig_start, orig_end;
    if (!img || !img->mapped || !lt_in_jvm_ptr(img, fn_addr)) return NULL;
    if (g_shield.slab_sealed || !lt_alloc_near_slab(img)) return NULL;
    rva = (uint32_t)((uintptr_t)fn_addr - img->base);
    if (lt_lookup_pdata_span(img, rva, &begin_rva, &end_rva) && begin_rva == rva) {
        fn_size = end_rva - begin_rva;
    } else if (allow_leaf) {
        fn_size = lt_measure_leaf_fn_size(img, (uintptr_t)fn_addr);
        begin_rva = rva;
        end_rva = rva + fn_size;
    } else {
        return NULL;
    }
    if (fn_size == 0 || fn_size > 16384u) return NULL;

    aligned = (g_shield.slab_used + 15u) & ~(size_t)15u;
    if (aligned + fn_size > g_shield.slab_cap) return NULL;

    dst = g_shield.exec_slab + aligned;
    orig_start = img->base + begin_rva;
    orig_end = img->base + end_rva;
    if (!lt_read_clean(img, orig_start, dst, fn_size)) return NULL;

    while (pos < fn_size) {
        hde64s hs;
        unsigned int ilen;
        uintptr_t orig_next, dst_next;
        memset(&hs, 0, sizeof(hs));
        ilen = hde64_disasm(dst + pos, &hs);
        if (!ilen || pos + ilen > fn_size || (hs.flags & 0x0001F000u) ||
                hs.p_67 || hs.opcode == 0xC4 || hs.opcode == 0xC5 || hs.opcode == 0x62) {
            return NULL;
        }
        if (hs.opcode == 0xFF && hs.modrm_mod == 3 && hs.modrm_reg == 4) {
            return NULL;
        }
        orig_next = orig_start + pos + ilen;
        dst_next = (uintptr_t)dst + pos + ilen;

        if ((hs.flags & F_MODRM) && hs.modrm_mod == 0 && hs.modrm_rm == 5) {
            uint32_t imm_bytes = (hs.flags & F_IMM8) ? 1u
                               : (hs.flags & F_IMM16) ? 2u
                               : (hs.flags & F_IMM32) ? 4u
                               : (hs.flags & F_IMM64) ? 8u : 0u;
            uint32_t disp_off;
            int32_t old_disp = 0, d32;
            uintptr_t target;
            intptr_t new_disp;
            size_t r;
            if (ilen < imm_bytes + 5u) return NULL;
            disp_off = ilen - imm_bytes - 4u;
            memcpy(&old_disp, dst + pos + disp_off, 4);
            target = orig_next + (intptr_t)old_disp;
            for (r = 0; r < n_redirs; ++r) {
                if (redirs[r].from && redirs[r].to && target == redirs[r].from) {
                    target = redirs[r].to;
                    break;
                }
            }
            new_disp = (intptr_t)target - (intptr_t)dst_next;
            if (new_disp < INT32_MIN || new_disp > INT32_MAX) return NULL;
            d32 = (int32_t)new_disp;
            memcpy(dst + pos + disp_off, &d32, 4);
        } else if (hs.flags & F_RELATIVE) {
            if (hs.flags & F_IMM8) {
                uintptr_t target = orig_next + (intptr_t)(int8_t)hs.imm.imm8;
                if (target < orig_start || target >= orig_end) return NULL;
            } else if (hs.flags & F_IMM32) {
                uint32_t rel_off;
                int32_t old_rel;
                uintptr_t target;
                if (ilen < 4u) return NULL;
                rel_off = ilen - 4u;
                old_rel = (int32_t)hs.imm.imm32;
                target = orig_next + (intptr_t)old_rel;
                if (target < orig_start || target >= orig_end) {
                    intptr_t new_rel;
                    int32_t r32;
                    size_t r;
                    for (r = 0; r < n_redirs; ++r) {
                        if (redirs[r].from && redirs[r].to && target == redirs[r].from) {
                            target = redirs[r].to;
                            break;
                        }
                    }
                    new_rel = (intptr_t)target - (intptr_t)dst_next;
                    if (new_rel < INT32_MIN || new_rel > INT32_MAX) return NULL;
                    r32 = (int32_t)new_rel;
                    memcpy(dst + pos + rel_off, &r32, 4);
                }
            }
        }
        pos += ilen;
    }

    g_shield.slab_used = aligned + fn_size;
    FlushInstructionCache(GetCurrentProcess(), dst, fn_size);
    return (void *)dst;
}

static void *lt_clone_fn_redirect(const lt_disk_jvm_t *img, void *fn_addr,
                                  void *redirect_from, void *redirect_to) {
    lt_clone_redir_t r;
    r.from = (uintptr_t)redirect_from;
    r.to = (uintptr_t)redirect_to;
    return lt_clone_fn_multi(img, fn_addr, 0, (redirect_from && redirect_to) ? &r : NULL,
                             (redirect_from && redirect_to) ? 1u : 0u);
}

static void *lt_clone_fn(const lt_disk_jvm_t *img, void *fn_addr) {
    return lt_clone_fn_redirect(img, fn_addr, NULL, NULL);
}

static void lt_repair_prologue_bytes(void *target, const uint8_t *expected, size_t len) {
    if (!target || !expected || !len || !lt_mem_readable(target, len)) return;
    if (MH_IsOwnHookTarget(target, len)) return;
    if (memcmp(target, expected, len) == 0) return;
    lt_du_atomic_write_code(target, expected, len);
}

static void lt_heal_callees_depth(const lt_disk_jvm_t *img, void *fn_addr, int depth, int max_callees) {
    uint8_t buf[384];
    int healed = 0;
    size_t pos;
    if (!img || !img->mapped || !fn_addr || !lt_in_jvm_ptr(img, fn_addr) || depth <= 0 || max_callees <= 0) return;
    if (!lt_read_clean(img, (uintptr_t)fn_addr, buf, sizeof(buf))) return;
    for (pos = 0; pos < sizeof(buf) && healed < max_callees; ) {
        hde64s hs;
        unsigned int ilen;
        memset(&hs, 0, sizeof(hs));
        ilen = lt_hde64_disasm_safe(buf, pos, sizeof(buf), &hs);
        if (!ilen) break;
        if (hs.opcode == 0xC3 || hs.opcode == 0xCC) break;
        if ((hs.opcode == 0xE8 || hs.opcode == 0xE9) && (hs.flags & F_IMM32)) {
            uintptr_t callee = (uintptr_t)fn_addr + pos + ilen + (intptr_t)(int32_t)hs.imm.imm32;
            if (lt_in_jvm(img, callee) && callee != (uintptr_t)fn_addr) {
                uint8_t clean[16];
                if (lt_read_clean(img, callee, clean, sizeof(clean))) {
                    lt_repair_prologue_bytes((void *)callee, clean, sizeof(clean));
                    if (depth > 1) lt_heal_callees_depth(img, (void *)callee, depth - 1, 3);
                    healed++;
                }
            }
        }
        pos += ilen;
    }
}

static void lt_heal_direct_callees_from_disk(const lt_disk_jvm_t *img, void *fn_addr, int max_callees) {
    lt_heal_callees_depth(img, fn_addr, 2, max_callees);
}

static uintptr_t lt_disk_export_addr(const lt_disk_jvm_t *img, const char *name) {
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    const IMAGE_DATA_DIRECTORY *dir;
    const IMAGE_EXPORT_DIRECTORY *exp;
    const uint32_t *names, *funcs;
    const uint16_t *ords;
    uint32_t i;
    if (!img || !img->mapped || !name) return 0;
    dos = (const IMAGE_DOS_HEADER *)img->mapped;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    nt = (const IMAGE_NT_HEADERS64 *)(img->mapped + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir->VirtualAddress || !dir->Size
            || (size_t)dir->VirtualAddress + sizeof(IMAGE_EXPORT_DIRECTORY) > img->image_size) return 0;
    exp = (const IMAGE_EXPORT_DIRECTORY *)(img->mapped + dir->VirtualAddress);
    if (!exp->AddressOfNames || !exp->AddressOfFunctions || !exp->AddressOfNameOrdinals) return 0;
    if (exp->NumberOfNames == 0 || exp->NumberOfFunctions == 0) return 0;
    if ((size_t)exp->AddressOfNames + (size_t)exp->NumberOfNames * sizeof(uint32_t) > img->image_size
            || (size_t)exp->AddressOfNameOrdinals + (size_t)exp->NumberOfNames * sizeof(uint16_t) > img->image_size
            || (size_t)exp->AddressOfFunctions + (size_t)exp->NumberOfFunctions * sizeof(uint32_t) > img->image_size) {
        return 0;
    }
    names = (const uint32_t *)(img->mapped + exp->AddressOfNames);
    funcs = (const uint32_t *)(img->mapped + exp->AddressOfFunctions);
    ords  = (const uint16_t *)(img->mapped + exp->AddressOfNameOrdinals);
    {
        size_t want_len = strlen(name);
        for (i = 0; i < exp->NumberOfNames; i++) {
            uint32_t name_rva = names[i];
            if (name_rva >= img->image_size || want_len + 1u > img->image_size - name_rva) continue;
            if (memcmp(img->mapped + name_rva, name, want_len + 1u) == 0) {
                uint16_t ord = ords[i];
                uint32_t rva;
                if (ord >= exp->NumberOfFunctions) return 0;
                rva = funcs[ord];
                if (rva && rva < img->image_size
                        && (rva < dir->VirtualAddress || (size_t)rva >= (size_t)dir->VirtualAddress + (size_t)dir->Size)) {
                    return img->base + rva;
                }
                return 0;
            }
        }
    }
    return 0;
}

#include "lt_tier0.h"

static void lt_clone_jvm_define_exports(const lt_disk_jvm_t *img) {
    uintptr_t aLookup, aDefine;
    void *fnLookup, *fnDefine;
    if (!img || !img->mapped || g_shield.slab_sealed || !lt_alloc_near_slab(img)) return;
    if (!g_shield.cloned_lookup_define_class) {
        aLookup = lt_disk_export_addr(img, "JVM_LookupDefineClass");
        fnLookup = aLookup ? (void *)aLookup : lt_pe_get_export((HMODULE)img->base, "JVM_LookupDefineClass");
        if (fnLookup && lt_in_jvm_ptr(img, fnLookup)) {
            lt_heal_direct_callees_from_disk(img, fnLookup, 4);
            g_shield.cloned_lookup_define_class = lt_clone_fn(img, fnLookup);
        }
    }
    if (!g_shield.cloned_define_class_with_source) {
        aDefine = lt_disk_export_addr(img, "JVM_DefineClassWithSource");
        fnDefine = aDefine ? (void *)aDefine : lt_pe_get_export((HMODULE)img->base, "JVM_DefineClassWithSource");
        if (fnDefine && lt_in_jvm_ptr(img, fnDefine)) {
            lt_heal_direct_callees_from_disk(img, fnDefine, 4);
            g_shield.cloned_define_class_with_source = lt_clone_fn(img, fnDefine);
        }
    }
    if (g_shield.cloned_lookup_define_class) {
        g_shield.direct_redef.status_mask |= 512u;
    }
    if (g_shield.cloned_define_class_with_source) {
        g_shield.direct_redef.status_mask |= 1024u;
    }
    lt_tier0_init_with_img(img);
}

static int lt_is_valid_main_vm_slot(const lt_disk_jvm_t *img, uintptr_t cand) {
    uintptr_t vt = 0, live_vt = 0;
    struct lt_vm_table_ clean_iface;
    if (!img || !img->mapped || !lt_in_jvm(img, cand)) return 0;
    if (!lt_read_clean(img, cand, &vt, sizeof(uintptr_t)) || !lt_in_jvm(img, vt)) {
        if (!lt_mem_readable((const void *)cand, sizeof(uintptr_t))) return 0;
        vt = *(const uintptr_t *)cand;
        if (!lt_in_jvm(img, vt)) return 0;
    }
    if (!lt_read_clean(img, vt, &clean_iface, sizeof(clean_iface))) return 0;
    if (!(clean_iface.reserved0 == NULL
            && clean_iface.reserved1 == NULL
            && clean_iface.reserved2 == NULL
            && lt_in_jvm_ptr(img, (const void *)clean_iface.DestroyVM)
            && lt_in_jvm_ptr(img, (const void *)clean_iface.AttachThread)
            && lt_in_jvm_ptr(img, (const void *)clean_iface.DetachThread)
            && lt_in_jvm_ptr(img, (const void *)clean_iface.GetEnv)
            && lt_in_jvm_ptr(img, (const void *)clean_iface.AttachDaemon)
            && (const void *)clean_iface.GetEnv != (const void *)clean_iface.DestroyVM)) {
        return 0;
    }
    if (lt_mem_readable((const void *)cand, sizeof(uintptr_t))) {
        live_vt = *(const uintptr_t *)cand;
        if (live_vt != vt && lt_mem_writable((const void *)cand, sizeof(uintptr_t))) {
            *(uintptr_t *)cand = vt;
        }
    }
    return 1;
}

static lt_vm_t *lt_find_real_main_vm(const lt_disk_jvm_t *img) {
    uintptr_t start, end, region, fn_addr;
    if (!img || !img->mapped) return NULL;
    fn_addr = lt_disk_export_addr(img, "JNI_GetCreatedJavaVMs");
    if (!fn_addr && img->module) {
        fn_addr = (uintptr_t)lt_pe_get_export(img->module, "JNI_GetCreatedJavaVMs");
    }
    if (fn_addr && lt_in_jvm(img, fn_addr)) {
        uintptr_t cur = fn_addr;
        for (int depth = 0; depth < 3; depth++) {
            const uint8_t *code = lt_clean_ptr(img, cur, 96);
            size_t pos = 0;
            int followed_jmp = 0;
            if (!code) break;
            for (int step = 0; step < 24 && pos < 96; step++) {
                hde64s hs;
                unsigned int ilen = lt_hde64_disasm_safe(code, pos, 96, &hs);
                if (!ilen || (hs.flags & F_ERROR)) break;
                if ((hs.flags & F_MODRM) && hs.modrm_mod == 0 && hs.modrm_rm == 5) {
                    uintptr_t cand = cur + pos + ilen + (int32_t)hs.disp.disp32;
                    if (lt_is_valid_main_vm_slot(img, cand)) {
                        return (lt_vm_t *)cand;
                    }
                }
                if (hs.opcode == 0xE9 && pos + ilen <= 96) {
                    uintptr_t target = cur + pos + ilen + (int32_t)hs.imm.imm32;
                    if (lt_in_jvm(img, target)) {
                        cur = target;
                        followed_jmp = 1;
                        break;
                    }
                }
                if (hs.opcode == 0xC3 || hs.opcode == 0xE9) break;
                pos += ilen;
            }
            if (!followed_jmp) break;
        }
    }
    if (!img->data_rva || !img->data_size) return NULL;
    start = img->base + img->data_rva;
    end = start + img->data_size;
    for (region = start; region < end; ) {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t rend;
        if (!lt_vm_query((const void *)region, &mbi, sizeof(mbi))) break;
        rend = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (rend <= region) break;
        if (rend > end) rend = end;
        if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            uintptr_t p = (region + sizeof(uintptr_t) - 1) & ~(sizeof(uintptr_t) - 1);
            for (; p + sizeof(uintptr_t) <= rend; p += sizeof(uintptr_t)) {
                if (lt_is_valid_main_vm_slot(img, p)) {
                    return (lt_vm_t *)p;
                }
            }
        }
        region = rend;
    }
    return NULL;
}

static int lt_is_valid_real_env(const lt_disk_jvm_t *img, const jvmtiEnv *cand) {
    const void *vt;
    uint32_t magic = 0, ver = 0;
    const uint8_t *b;
    if (!img || !cand || !lt_mem_readable(cand, 0x1b0)) return 0;
    vt = *(const void *const *)cand;
    if (vt != (const void *)&g_shield.private_vtable && !lt_in_jvm_ptr(img, vt)) return 0;
    b = (const uint8_t *)cand;
    memcpy(&magic, b + g_shield.layout.off_magic, 4);
    memcpy(&ver, b + g_shield.layout.off_version, 4);
    return magic == LT_JVMTI_ENV_MAGIC && lt_is_jvmti_version(ver);
}

static int lt_probe_live_env(jvmtiEnv *cand, const struct jvmtiInterface_1_ *api) {
    jvmtiPhase phase = JVMTI_PHASE_DEAD;
    lt_i32 cls_count = 0;
    lt_ref *classes = NULL;
    int modifiable_ok = 0;
    void *jenv = NULL;
    int pushed = 0;
    if (!cand || !api || !api->GetPhase || !api->GetLoadedClasses || !api->Deallocate) return 0;

    if (!lt_mem_writable((void *)cand, sizeof(void *))) return 0;
    lt_push_self_scope();
    if (api->GetPhase(cand, &phase) != JVMTI_ERROR_NONE) {
        lt_pop_self_scope();
        return 0;
    }
    if (phase != JVMTI_PHASE_LIVE && phase != JVMTI_PHASE_ONLOAD &&
            phase != JVMTI_PHASE_START && phase != JVMTI_PHASE_PRIMORDIAL) {
        lt_pop_self_scope();
        return 0;
    }



    if (phase != JVMTI_PHASE_LIVE) {
        jvmtiCapabilities probe_caps;
        unsigned char *probe_mem = NULL;
        int ok = 1;
        memset(&probe_caps, 0, sizeof(probe_caps));
        if (api->GetCapabilities && api->GetCapabilities(cand, &probe_caps) != JVMTI_ERROR_NONE) {
            ok = 0;
        }
        if (ok && api->Allocate) {
            if (api->Allocate(cand, 16, &probe_mem) != JVMTI_ERROR_NONE || !probe_mem) {
                ok = 0;
            } else {
                api->Deallocate(cand, probe_mem);
            }
        }
        lt_pop_self_scope();
        return ok;
    }
    pushed = lt_jni_push_local(&jenv, 64);
    if (api->GetLoadedClasses(cand, &cls_count, &classes) != JVMTI_ERROR_NONE) {
        if (pushed) lt_jni_pop_local(jenv);
        lt_pop_self_scope();
        return 0;
    }
    if (cls_count > 50 && classes) {
        if (api->IsModifiableClass) {



            for (lt_i32 i = 0; i < cls_count; ++i) {
                lt_u8 is_mod = 0;
                if (classes[i] && api->IsModifiableClass(cand, classes[i], &is_mod) == JVMTI_ERROR_NONE && is_mod) {
                    modifiable_ok = 1;
                    break;
                }
            }
        } else {
            modifiable_ok = 1;
        }
    }
    if (classes) api->Deallocate(cand, (unsigned char *)classes);
    if (pushed) lt_jni_pop_local(jenv);
    lt_pop_self_scope();
    return (cls_count > 50) && modifiable_ok;
}

static int lt_verify_caps_active(jvmtiEnv *env, const struct jvmtiInterface_1_ *api,
                                 const jvmtiCapabilities *want) {
    uint64_t w0 = 0, w1 = 0;
    if (!env || !api || !want) return 1;
    memcpy(&w0, want, 8);
    memcpy(&w1, ((const uint8_t *)want) + 8, 8);
    if (api->GetCapabilities) {
        jvmtiCapabilities got;
        uint64_t g0 = 0, g1 = 0;
        memset(&got, 0, sizeof(got));
        lt_push_self_scope();
        if (api->GetCapabilities(env, &got) != JVMTI_ERROR_NONE) {
            lt_pop_self_scope();
            return 0;
        }
        lt_pop_self_scope();
        memcpy(&g0, &got, 8);
        memcpy(&g1, ((const uint8_t *)&got) + 8, 8);
        if ((g0 & w0) != w0 || (g1 & w1) != w1) return 0;
    }
    if (g_shield.layout.valid && g_shield.layout.off_caps_verified
            && lt_mem_readable((const uint8_t *)env + g_shield.layout.off_caps, 16)) {
        const uint64_t *raw = (const uint64_t *)((const uint8_t *)env + g_shield.layout.off_caps);
        if ((raw[0] & w0) != w0 || (raw[1] & w1) != w1) return 0;
    }
    return 1;
}

static jvmtiEnv *lt_find_donor_env_in_data(const lt_disk_jvm_t *img, jvmtiEnv *volatile **out_head_slot) {
    uintptr_t start, end, region;
    if (out_head_slot) *out_head_slot = NULL;
    if (!img || !img->mapped || !img->data_rva || !img->data_size) return NULL;
    start = img->base + img->data_rva;
    end = start + img->data_size;
    for (region = start; region < end; ) {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t rend;
        if (!lt_vm_query((const void *)region, &mbi, sizeof(mbi))) break;
        rend = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (rend <= region) break;
        if (rend > end) rend = end;
        if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            uintptr_t p = (region + sizeof(uintptr_t) - 1) & ~(sizeof(uintptr_t) - 1);
            for (; p + sizeof(uintptr_t) <= rend; p += sizeof(uintptr_t)) {
                uintptr_t v = *(const uintptr_t *)p;
                jvmtiEnv *cand;
                if (v < 0x10000u) continue;
                cand = (jvmtiEnv *)v;
                if (lt_is_valid_real_env(img, cand)) {
                    if (out_head_slot) *out_head_slot = (jvmtiEnv *volatile *)p;
                    return cand;
                }
            }
        }
        region = rend;
    }
    return NULL;
}

static void lt_repair_own_env(void);

static void lt_fast_heal_own_ti(jvmtiEnv *ti) {
    uint8_t *eb;
    if (!ti || !g_shield.layout.valid || !lt_mem_writable((void *)ti, g_shield.layout.env_size)) return;
    eb = (uint8_t *)ti;
    if (g_shield.private_vtable_ready && *(void *const *)eb != (void *)&g_shield.private_vtable) {
        InterlockedExchangePointer((PVOID volatile *)eb, (PVOID)&g_shield.private_vtable);
    }
    if (*(const uint32_t *)(eb + g_shield.layout.off_magic) != LT_JVMTI_ENV_MAGIC) {
        *(uint32_t *)(eb + g_shield.layout.off_magic) = LT_JVMTI_ENV_MAGIC;
    }
    if (!lt_is_jvmti_version(*(const uint32_t *)(eb + g_shield.layout.off_version))) {
        *(uint32_t *)(eb + g_shield.layout.off_version) = JVMTI_VERSION_1_2;
    }
    if (eb[g_shield.layout.off_is_retransformable] == 0) {
        eb[g_shield.layout.off_is_retransformable] = 1;
    }
    if (g_shield.saved_caps_valid && g_shield.layout.off_caps_verified) {
        uint64_t c0 = 0, c1 = 0;
        uint64_t *dst0 = (uint64_t *)(eb + g_shield.layout.off_caps);
        uint64_t *dst1 = (uint64_t *)(eb + g_shield.layout.off_caps + 8);
        memcpy(&c0, &g_shield.saved_caps, 8);
        memcpy(&c1, ((const uint8_t *)&g_shield.saved_caps) + 8, 8);
        if ((*dst0 & c0) != c0) *dst0 |= c0;
        if ((*dst1 & c1) != c1) *dst1 |= c1;
    }
    if ((g_shield.saved_cflh || g_shield.saved_nmb)
            && g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= g_shield.layout.env_size) {
        jvmtiEventCallbacks *cb = (jvmtiEventCallbacks *)(eb + g_shield.layout.off_callbacks);
        if (g_shield.saved_cflh && cb->ClassFileLoadHook != g_shield.saved_cflh) cb->ClassFileLoadHook = g_shield.saved_cflh;
        if (g_shield.saved_nmb && cb->NativeMethodBind != g_shield.saved_nmb) cb->NativeMethodBind = g_shield.saved_nmb;
    }
    if (g_shield.saved_event_enable_valid && g_shield.layout.off_event_enable > 0) {
        uint64_t *ee = (uint64_t *)(eb + g_shield.layout.off_event_enable);
        if ((*ee & g_shield.saved_event_enable) != g_shield.saved_event_enable) *ee |= g_shield.saved_event_enable;
    }
}

static jvmtiEnv *lt_resolve_priv_env(jvmtiEnv *env) {
    if (g_shield.own_ti && (!env || env == g_shield.shadow_ti)) {
        env = g_shield.own_ti;
    }
    lt_fast_heal_own_ti(env);
    return env;
}

static int lt_x64_insn_len(const uint8_t *code, int *out_is_rep_str);

static LONG CALLBACK lt_shadow_ti_veh(PEXCEPTION_POINTERS ep) {
    if (ep && ep->ExceptionRecord && ep->ContextRecord
            && ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION
            && ep->ExceptionRecord->NumberParameters >= 2
            && ep->ExceptionRecord->ExceptionInformation[0] == 1
            && g_shield.shadow_ti != NULL) {
        uintptr_t fault_addr = (uintptr_t)ep->ExceptionRecord->ExceptionInformation[1];
        uintptr_t base = (uintptr_t)g_shield.shadow_ti;
        if (fault_addr >= base && fault_addr < base + 4096) {
            int is_rep = 0;
            uintptr_t rip = (uintptr_t)ep->ContextRecord->Rip;
            int ilen = lt_x64_insn_len((const uint8_t *)rip, &is_rep);
            if (ilen > 0) {
                if (is_rep) ep->ContextRecord->Rcx = 0;
                ep->ContextRecord->Rip = (DWORD64)(rip + (uintptr_t)ilen);
                return EXCEPTION_CONTINUE_EXECUTION;
            }
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static jvmtiEnv *lt_ensure_shadow_ti(void) {
    uint8_t *page;
    DWORD oldp = 0;
    size_t esz;
    if (g_shield.shadow_ti) return g_shield.shadow_ti;
    if (!g_shield.own_ti || !g_shield.private_vtable_ready) return g_shield.own_ti;
    lt_fast_heal_own_ti(g_shield.own_ti);
    page = (uint8_t *)lt_vm_alloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!page) return g_shield.own_ti;
    esz = g_shield.layout.env_size ? g_shield.layout.env_size : 0x1b0;
    if (esz > 2048) esz = 2048;
    if (lt_mem_readable(g_shield.own_ti, esz)) {
        memcpy(page, g_shield.own_ti, esz);
    }
    *(const struct jvmtiInterface_1_ **)page = &g_shield.private_vtable;
    *(uint32_t *)(page + g_shield.layout.off_magic) = LT_JVMTI_ENV_MAGIC;
    *(uint32_t *)(page + g_shield.layout.off_version) = JVMTI_VERSION_1_2;
    page[g_shield.layout.off_is_retransformable] = 1;
    g_shield.shadow_ti = (jvmtiEnv *)page;
    lt_register_own_veh_handle(AddVectoredExceptionHandler(1, lt_shadow_ti_veh));
    lt_vm_protect(page, 4096, PAGE_READONLY, &oldp);
    lt_register_protected_range((uintptr_t)page, 4096, PAGE_READONLY);
    return g_shield.shadow_ti;
}

static jvmtiError LT_CALL lt_priv_SetEventNotificationMode(jvmtiEnv *env, jvmtiEventMode mode, jvmtiEvent ev, lt_ref thr) {
    jvmtiError err;
    env = lt_resolve_priv_env(env);
    lt_push_self_scope();
    err = g_shield.raw_private_vtable.SetEventNotificationMode(env, mode, ev, thr);
    lt_pop_self_scope();
    return err;
}
static jvmtiError LT_CALL lt_priv_IsModifiableClass(jvmtiEnv *env, lt_ref cls, lt_u8 *out) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.IsModifiableClass(env, cls, out);
}
static jvmtiError LT_CALL lt_priv_Allocate(jvmtiEnv *env, lt_i64 sz, unsigned char **out) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.Allocate(env, sz, out);
}
static jvmtiError LT_CALL lt_priv_Deallocate(jvmtiEnv *env, unsigned char *mem) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.Deallocate(env, mem);
}
static jvmtiError LT_CALL lt_priv_GetClassSignature(jvmtiEnv *env, lt_ref cls, char **sig, char **gen) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.GetClassSignature(env, cls, sig, gen);
}
static jvmtiError LT_CALL lt_priv_GetLoadedClasses(jvmtiEnv *env, lt_i32 *cnt, lt_ref **cls) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.GetLoadedClasses(env, cnt, cls);
}
static int lt_link_env_to_head(jvmtiEnv *env);

static jvmtiError LT_CALL lt_priv_RedefineClasses(jvmtiEnv *env, lt_i32 cnt, const jvmtiClassDefinition *defs) {
    jvmtiError err;
    env = lt_resolve_priv_env(env);
    lt_link_env_to_head(env);
    lt_wrap_all_foreign_cflh();
    lt_push_self_scope();
    InterlockedIncrement(&g_lt_own_redef_inflight);
    err = g_shield.raw_private_vtable.RedefineClasses(env, cnt, defs);
    InterlockedDecrement(&g_lt_own_redef_inflight);
    lt_pop_self_scope();
    return err;
}
static jvmtiError LT_CALL lt_priv_GetCapabilities(jvmtiEnv *env, jvmtiCapabilities *caps) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.GetCapabilities(env, caps);
}
static jvmtiError LT_CALL lt_priv_GetPotentialCapabilities(jvmtiEnv *env, jvmtiCapabilities *caps) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.GetPotentialCapabilities(env, caps);
}
static jvmtiError LT_CALL lt_priv_GetPhase(jvmtiEnv *env, jvmtiPhase *phase_ptr) {
    env = lt_resolve_priv_env(env);
    return g_shield.raw_private_vtable.GetPhase(env, phase_ptr);
}
static jvmtiError LT_CALL lt_priv_GetThreadLocalStorage(jvmtiEnv *env, lt_ref thr, void **data) {
    env = lt_resolve_priv_env(env);
    if (!data) return (jvmtiError)100;
    if (thr == NULL && g_shield.tls_jplis_slot != TLS_OUT_OF_INDEXES) {
        *data = TlsGetValue(g_shield.tls_jplis_slot);
        return JVMTI_ERROR_NONE;
    }
    return g_shield.raw_private_vtable.GetThreadLocalStorage(env, thr, data);
}
static jvmtiError LT_CALL lt_priv_SetThreadLocalStorage(jvmtiEnv *env, lt_ref thr, const void *data) {
    env = lt_resolve_priv_env(env);
    if (thr == NULL && g_shield.tls_jplis_slot != TLS_OUT_OF_INDEXES) {
        TlsSetValue(g_shield.tls_jplis_slot, (LPVOID)data);
        if (g_shield.raw_private_vtable.SetThreadLocalStorage) {
            g_shield.raw_private_vtable.SetThreadLocalStorage(env, NULL, data);
        }
        return JVMTI_ERROR_NONE;
    }
    return g_shield.raw_private_vtable.SetThreadLocalStorage(env, thr, data);
}
static jvmtiError LT_CALL lt_priv_SetEventCallbacks(jvmtiEnv *env, const jvmtiEventCallbacks *cbs, lt_i32 sz) {
    jvmtiError err;
    env = lt_resolve_priv_env(env);
    lt_push_self_scope();
    err = g_shield.raw_private_vtable.SetEventCallbacks(env, cbs, sz);
    lt_pop_self_scope();
    return err;
}
static jvmtiError LT_CALL lt_priv_AddCapabilities(jvmtiEnv *env, const jvmtiCapabilities *caps) {
    jvmtiError err;
    env = lt_resolve_priv_env(env);
    lt_push_self_scope();
    err = g_shield.raw_private_vtable.AddCapabilities(env, caps);
    lt_pop_self_scope();
    return err;
}
static jvmtiError LT_CALL lt_priv_GetEnvironmentLocalStorage(jvmtiEnv *env, void **data) {
    env = lt_resolve_priv_env(env);
    if (!data) return (jvmtiError)100;
    if (g_shield.saved_env_local_storage_set) {
        *data = g_shield.saved_env_local_storage;
        return JVMTI_ERROR_NONE;
    }
    return g_shield.raw_private_vtable.GetEnvironmentLocalStorage(env, data);
}
static jvmtiError LT_CALL lt_priv_SetEnvironmentLocalStorage(jvmtiEnv *env, const void *data) {
    env = lt_resolve_priv_env(env);
    g_shield.saved_env_local_storage = (void *)data;
    g_shield.saved_env_local_storage_set = 1;
    if (g_shield.raw_private_vtable.SetEnvironmentLocalStorage) {
        g_shield.raw_private_vtable.SetEnvironmentLocalStorage(env, data);
    }
    return JVMTI_ERROR_NONE;
}
static jvmtiError LT_CALL lt_priv_RetransformClasses(jvmtiEnv *env, lt_i32 cnt, const lt_ref *classes) {
    jvmtiError err;
    env = lt_resolve_priv_env(env);
    lt_link_env_to_head(env);
    lt_wrap_all_foreign_cflh();
    lt_push_self_scope();
    InterlockedIncrement(&g_lt_own_redef_inflight);
    err = g_shield.raw_private_vtable.RetransformClasses(env, cnt, classes);
    InterlockedDecrement(&g_lt_own_redef_inflight);
    lt_pop_self_scope();
    return err;
}

static void lt_init_local_direct_redef_env(uint8_t out_env[0x240]) {
    size_t caps_off = g_shield.direct_redef.caps_off;
    size_t off_magic = g_shield.layout.valid ? g_shield.layout.off_magic : 8u;
    size_t off_ver = g_shield.layout.valid ? g_shield.layout.off_version : 12u;
    size_t off_retrans = g_shield.layout.valid ? g_shield.layout.off_is_retransformable : 0x18u;
    if (caps_off == 0) {
        caps_off = (g_shield.layout.valid && g_shield.layout.off_caps) ? g_shield.layout.off_caps : 0x178u;
    }
    memset(out_env, 0, 0x240);
    *(void **)(out_env + 0) = (void *)&g_shield.private_vtable;
    if (off_magic + 4u <= 0x240u) {
        *(uint32_t *)(out_env + off_magic) = LT_JVMTI_ENV_MAGIC;
    }
    if (off_ver + 4u <= 0x240u) {
        *(uint32_t *)(out_env + off_ver) = JVMTI_VERSION_1_2;
    }
    if (off_retrans < 0x240u) {
        out_env[off_retrans] = 1;
    }
    if (caps_off + sizeof(jvmtiCapabilities) <= 0x240u) {
        jvmtiCapabilities dc;
        memset(&dc, 0, sizeof(dc));
        dc.can_redefine_classes = 1;
        dc.can_redefine_any_class = 1;
        dc.can_retransform_classes = 1;
        dc.can_retransform_any_class = 1;
        memcpy(out_env + caps_off, &dc, sizeof(dc));
    }
}

static void lt_refresh_direct_redef_env(void) {
    lt_init_local_direct_redef_env(g_shield.direct_redef_env);
}

static int lt_is_own_slab_redef_op(const void *self) {
    if (!self || !lt_mem_readable(self, sizeof(void *))) return 0;
    void *vft = *(void *const *)self;
    if (vft && ((g_shield.direct_redef.slab_vft_normal && vft == (void *)g_shield.direct_redef.slab_vft_normal)
             || (g_shield.direct_redef.slab_vft_nocflh && vft == (void *)g_shield.direct_redef.slab_vft_nocflh))) {
        return 1;
    }
    return lt_is_allowed_vm_redef_op((void *)self);
}

static void lt_direct_vm_redef_doit(void *self) {
    typedef void (*fn_doit_t)(void *);
    if (!g_shield.direct_redef.c_doit || !lt_is_own_slab_redef_op(self)
            || InterlockedCompareExchange(&g_lt_own_redef_inflight, 0, 0) <= 0) {
        InterlockedIncrement64(&g_shield.blocked_calls);
        return;
    }
    lt_push_self_scope();
    lt_tier0_safepoint_relink_all();
    ((fn_doit_t)g_shield.direct_redef.c_doit)(self);
    lt_tier0_safepoint_unlink_all();
    lt_pop_self_scope();
}

static void lt_init_direct_redefine(const lt_disk_jvm_t *img,
                                    void *w_redef, void *i_redef, void *i_retrans,
                                    void **out_c_w_redef, void **out_c_i_retrans) {
    lt_direct_redef_state_t *dr = &g_shield.direct_redef;
    const lt_vm_redef_targets_t *vt;
    uintptr_t clean_vft[9];
    uint8_t zero_init = 0;

    if (out_c_w_redef) *out_c_w_redef = NULL;
    if (out_c_i_retrans) *out_c_i_retrans = NULL;
    if (dr->ready) {
        if (out_c_w_redef) *out_c_w_redef = (void *)dr->fn_redef_normal;
        if (out_c_i_retrans) *out_c_i_retrans = dr->c_i_retrans_deep;
        return;
    }
    if (!img || !img->mapped || g_shield.slab_sealed || !lt_alloc_near_slab(img)) return;
    if (!i_redef || !i_retrans) return;
    if (!lt_find_vm_redefine_targets(img, i_redef, i_retrans, &g_shield.vm_redef)) return;
    vt = &g_shield.vm_redef;
    if (!vt->ctor || !vt->vftable || !vt->doit || !vt->doit_prologue || !vt->doit_epilogue ||
            !vt->vmthread_execute) {
        return;
    }
    if (!lt_read_clean(img, (uintptr_t)vt->vftable, clean_vft, sizeof(clean_vft))) return;

    dr->c_redef_single = vt->redefine_single_class
            ? lt_clone_fn_multi(img, vt->redefine_single_class, 0, NULL, 0) : NULL;
    dr->c_epilogue = lt_clone_fn_multi(img, vt->doit_epilogue, 0, NULL, 0);
    dr->c_vm_exec = lt_clone_fn_multi(img, vt->vmthread_execute, 0, NULL, 0);
    if (dr->c_redef_single) {
        lt_clone_redir_t r = { (uintptr_t)vt->redefine_single_class, (uintptr_t)dr->c_redef_single };
        dr->c_doit = lt_clone_fn_multi(img, vt->doit, 0, &r, 1u);
    } else {
        dr->c_doit = lt_clone_fn_multi(img, vt->doit, 0, NULL, 0);
    }

    dr->c_create_normal = vt->create_from_stream
            ? lt_clone_fn_multi(img, vt->create_from_stream, 0, NULL, 0) : NULL;
    if (vt->load_new_class_versions) {
        if (dr->c_create_normal) {
            lt_clone_redir_t r_cfs_n = { (uintptr_t)vt->create_from_stream, (uintptr_t)dr->c_create_normal };
            dr->c_load_normal = lt_clone_fn_multi(img, vt->load_new_class_versions, 0, &r_cfs_n, 1u);
        } else {
            dr->c_load_normal = lt_clone_fn_multi(img, vt->load_new_class_versions, 0, NULL, 0);
        }
    }
    if (dr->c_load_normal) {
        lt_clone_redir_t r = { (uintptr_t)vt->load_new_class_versions, (uintptr_t)dr->c_load_normal };
        dr->c_prologue_normal = lt_clone_fn_multi(img, vt->doit_prologue, 0, &r, 1u);
    } else {
        dr->c_prologue_normal = lt_clone_fn_multi(img, vt->doit_prologue, 0, NULL, 0);
    }
    if (dr->c_doit && dr->c_prologue_normal && dr->c_epilogue) {
        uintptr_t vft_n[9];
        memcpy(vft_n, clean_vft, sizeof(vft_n));
        vft_n[0] = (uintptr_t)&lt_direct_vm_redef_doit;
        vft_n[1] = (uintptr_t)dr->c_prologue_normal;
        vft_n[2] = (uintptr_t)dr->c_epilogue;
        dr->slab_vft_normal = (uintptr_t *)lt_alloc_slab_data(vft_n, sizeof(vft_n), 8u);
        if (dr->slab_vft_normal) {
            lt_clone_redir_t r = { (uintptr_t)vt->vftable, (uintptr_t)dr->slab_vft_normal };
            dr->c_ctor_normal = lt_clone_fn_multi(img, vt->ctor, 1, &r, 1u);
        }
    }
    if (dr->c_ctor_normal && dr->c_vm_exec) {
        lt_clone_redir_t r_exec[2] = {
            { (uintptr_t)vt->ctor, (uintptr_t)dr->c_ctor_normal },
            { (uintptr_t)vt->vmthread_execute, (uintptr_t)dr->c_vm_exec }
        };
        dr->c_i_redef_normal = lt_clone_fn_multi(img, i_redef, 0, r_exec, 2u);
        dr->c_i_retrans_deep = lt_clone_fn_multi(img, i_retrans, 0, r_exec, 2u);
        if (w_redef && dr->c_i_redef_normal) {
            lt_clone_redir_t r_w = { (uintptr_t)i_redef, (uintptr_t)dr->c_i_redef_normal };
            dr->fn_redef_normal = (jvmtiError (LT_CALL *)(jvmtiEnv *, lt_i32, const jvmtiClassDefinition *))
                    lt_clone_fn_multi(img, w_redef, 0, &r_w, 1u);
        }
        if (g_shield.true_vtable.RetransformClasses && dr->c_i_retrans_deep) {
            void *w_retrans = (void *)g_shield.true_vtable.RetransformClasses;
            lt_clone_redir_t r_rt = { (uintptr_t)i_retrans, (uintptr_t)dr->c_i_retrans_deep };
            dr->fn_retrans_deep = (jvmtiError (LT_CALL *)(jvmtiEnv *, lt_i32, const lt_ref *))
                    lt_clone_fn_multi(img, w_retrans, 0, &r_rt, 1u);
        }
    }

    if (vt->create_from_stream && vt->should_post_cflh_flag && dr->c_doit && dr->c_epilogue && dr->c_vm_exec) {
        dr->slab_zero_byte = (uint8_t *)lt_alloc_slab_data(&zero_init, 1u, 8u);
        if (dr->slab_zero_byte) {
            lt_clone_redir_t r_cfs = { vt->should_post_cflh_flag, (uintptr_t)dr->slab_zero_byte };
            dr->c_create_nocflh = lt_clone_fn_multi(img, vt->create_from_stream, 0, &r_cfs, 1u);
            if (dr->c_create_nocflh) {
                lt_clone_redir_t r_load = { (uintptr_t)vt->create_from_stream, (uintptr_t)dr->c_create_nocflh };
                dr->c_load_nocflh = lt_clone_fn_multi(img, vt->load_new_class_versions, 0, &r_load, 1u);
            }
            if (dr->c_load_nocflh) {
                lt_clone_redir_t r_pro = { (uintptr_t)vt->load_new_class_versions, (uintptr_t)dr->c_load_nocflh };
                dr->c_prologue_nocflh = lt_clone_fn_multi(img, vt->doit_prologue, 0, &r_pro, 1u);
            }
            if (dr->c_prologue_nocflh) {
                uintptr_t vft_nc[9];
                memcpy(vft_nc, clean_vft, sizeof(vft_nc));
                vft_nc[0] = (uintptr_t)&lt_direct_vm_redef_doit;
                vft_nc[1] = (uintptr_t)dr->c_prologue_nocflh;
                vft_nc[2] = (uintptr_t)dr->c_epilogue;
                dr->slab_vft_nocflh = (uintptr_t *)lt_alloc_slab_data(vft_nc, sizeof(vft_nc), 8u);
                if (dr->slab_vft_nocflh) {
                    lt_clone_redir_t r_ctor = { (uintptr_t)vt->vftable, (uintptr_t)dr->slab_vft_nocflh };
                    dr->c_ctor_nocflh = lt_clone_fn_multi(img, vt->ctor, 1, &r_ctor, 1u);
                }
            }
            if (dr->c_ctor_nocflh) {
                lt_clone_redir_t r_nc[2] = {
                    { (uintptr_t)vt->ctor, (uintptr_t)dr->c_ctor_nocflh },
                    { (uintptr_t)vt->vmthread_execute, (uintptr_t)dr->c_vm_exec }
                };
                dr->c_i_redef_nocflh = lt_clone_fn_multi(img, i_redef, 0, r_nc, 2u);
                if (w_redef && dr->c_i_redef_nocflh) {
                    lt_clone_redir_t r_w = { (uintptr_t)i_redef, (uintptr_t)dr->c_i_redef_nocflh };
                    dr->fn_redef_nocflh = (jvmtiError (LT_CALL *)(jvmtiEnv *, lt_i32, const jvmtiClassDefinition *))
                            lt_clone_fn_multi(img, w_redef, 0, &r_w, 1u);
                }
            }
        }
    }

    dr->caps_off = lt_find_caps_offset_in_wrapper(img, w_redef);
    lt_refresh_direct_redef_env();

    dr->nocflh_ready = (dr->fn_redef_nocflh != NULL);
    dr->ready = (dr->fn_redef_normal != NULL);
    dr->status_mask =
        (dr->ready ? 1u : 0u) |
        (dr->c_ctor_normal ? 2u : 0u) |
        (dr->c_vm_exec ? 4u : 0u) |
        (dr->c_doit ? 8u : 0u) |
        (dr->c_prologue_normal ? 16u : 0u) |
        (dr->c_epilogue ? 32u : 0u) |
        (dr->c_redef_single ? 64u : 0u) |
        (dr->c_load_normal ? 128u : 0u) |
        (dr->nocflh_ready ? 256u : 0u);
    if (out_c_w_redef) *out_c_w_redef = (void *)dr->fn_redef_normal;
    if (out_c_i_retrans) *out_c_i_retrans = dr->c_i_retrans_deep;
}

static jvmtiError lt_direct_redefine_classes(jvmtiEnv *env_or_null, lt_i32 cnt,
                                            const jvmtiClassDefinition *defs, int bypass_cflh) {
    uint64_t local_env_buf[0x240 / 8];
    jvmtiEnv *priv_env = (jvmtiEnv *)local_env_buf;
    jvmtiError err;
    if (g_shield.direct_redef.ready) {
        lt_init_local_direct_redef_env((uint8_t *)local_env_buf);
    }
    if (bypass_cflh && g_shield.direct_redef.nocflh_ready && g_shield.direct_redef.fn_redef_nocflh) {
        lt_push_self_scope();
        InterlockedIncrement(&g_lt_own_redef_inflight);
        err = g_shield.direct_redef.fn_redef_nocflh(priv_env, cnt, defs);
        InterlockedDecrement(&g_lt_own_redef_inflight);
        lt_pop_self_scope();
        return err;
    }
    if (g_shield.direct_redef.ready && g_shield.direct_redef.fn_redef_normal) {
        lt_wrap_all_foreign_cflh();
        lt_push_self_scope();
        InterlockedIncrement(&g_lt_own_redef_inflight);
        err = g_shield.direct_redef.fn_redef_normal(priv_env, cnt, defs);
        InterlockedDecrement(&g_lt_own_redef_inflight);
        lt_pop_self_scope();
        return err;
    }
    if (g_shield.private_vtable_ready && g_shield.raw_private_vtable.RedefineClasses) {
        jvmtiEnv *use_env = lt_resolve_priv_env(env_or_null ? env_or_null : g_shield.own_ti);
        if (use_env) {
            lt_link_env_to_head(use_env);
            lt_wrap_all_foreign_cflh();
            lt_push_self_scope();
            InterlockedIncrement(&g_lt_own_redef_inflight);
            err = g_shield.raw_private_vtable.RedefineClasses(use_env, cnt, defs);
            InterlockedDecrement(&g_lt_own_redef_inflight);
            lt_pop_self_scope();
            return err;
        }
    }
    return JVMTI_ERROR_WRONG_PHASE;
}

static jvmtiError lt_direct_retransform_classes(jvmtiEnv *env_or_null, lt_i32 cnt, const lt_ref *classes) {
    uint64_t local_env_buf[0x240 / 8];
    jvmtiEnv *use_env = lt_resolve_priv_env(env_or_null ? env_or_null : g_shield.own_ti);
    jvmtiError err;
    if (use_env) {
        lt_link_env_to_head(use_env);
    } else if (g_shield.direct_redef.fn_retrans_deep) {
        lt_init_local_direct_redef_env((uint8_t *)local_env_buf);
        use_env = (jvmtiEnv *)local_env_buf;
    }
    if (!use_env) return JVMTI_ERROR_WRONG_PHASE;
    if (g_shield.direct_redef.fn_retrans_deep) {
        lt_wrap_all_foreign_cflh();
        lt_push_self_scope();
        InterlockedIncrement(&g_lt_own_redef_inflight);
        err = g_shield.direct_redef.fn_retrans_deep(use_env, cnt, classes);
        InterlockedDecrement(&g_lt_own_redef_inflight);
        lt_pop_self_scope();
        return err;
    }
    if (g_shield.private_vtable_ready && g_shield.raw_private_vtable.RetransformClasses) {
        lt_wrap_all_foreign_cflh();
        lt_push_self_scope();
        InterlockedIncrement(&g_lt_own_redef_inflight);
        err = g_shield.raw_private_vtable.RetransformClasses(use_env, cnt, classes);
        InterlockedDecrement(&g_lt_own_redef_inflight);
        lt_pop_self_scope();
        return err;
    }
    return JVMTI_ERROR_WRONG_PHASE;
}

static int lt_init_private_vtable(jvmtiEnv *sample_ti) {
    size_t nslots = sizeof(struct jvmtiInterface_1_) / sizeof(void *);
    void **priv;
    size_t i;
    if (g_shield.private_vtable_ready) return 1;
    if (!g_shield.true_vtable_ready) {
        if (g_shield.disk_jvm.mapped &&
                lt_find_true_jvmti_vtable(&g_shield.disk_jvm, sample_ti,
                                          &g_shield.true_vtable, &g_shield.live_jvmti_vtable)) {
            g_shield.true_vtable_ready = 1;
        } else if (sample_ti && lt_mem_readable(sample_ti, sizeof(void *)) && *sample_ti &&
                   lt_mem_readable(*sample_ti, sizeof(struct jvmtiInterface_1_))) {
            g_shield.true_vtable = *(*sample_ti);
            g_shield.live_jvmti_vtable = (void *)(*sample_ti);
            g_shield.true_vtable_ready = 1;
        }
    }
    if (!g_shield.true_vtable_ready) return 0;
    memcpy(&g_shield.raw_private_vtable, &g_shield.true_vtable, sizeof(struct jvmtiInterface_1_));
    if (g_shield.disk_jvm.mapped && !g_shield.slab_sealed) {
        uintptr_t sh_helpers[64];
        size_t n_sh = lt_collect_shared_wrapper_helpers(&g_shield.disk_jvm, &g_shield.true_vtable, sh_helpers, 64);
        void *w_redef = (void *)g_shield.true_vtable.RedefineClasses;
        void *w_retrans = (void *)g_shield.true_vtable.RetransformClasses;
        void *w_loaded = (void *)g_shield.true_vtable.GetLoadedClasses;
        void *i_redef = w_redef ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, w_redef, sh_helpers, n_sh) : NULL;
        void *i_retrans = w_retrans ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, w_retrans, sh_helpers, n_sh) : NULL;
        void *i_loaded = w_loaded ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, w_loaded, sh_helpers, n_sh) : NULL;
        void *c_w_redef_direct = NULL;
        void *c_i_retrans_direct = NULL;
        void *c_i_redef = NULL;
        void *c_i_retrans = NULL;
        void *c_i_loaded = i_loaded ? lt_clone_fn(&g_shield.disk_jvm, i_loaded) : NULL;
        lt_init_direct_redefine(&g_shield.disk_jvm, w_redef, i_redef, i_retrans,
                                &c_w_redef_direct, &c_i_retrans_direct);
        c_i_redef = g_shield.direct_redef.c_i_redef_normal
                ? g_shield.direct_redef.c_i_redef_normal
                : (i_redef ? lt_clone_fn(&g_shield.disk_jvm, i_redef) : NULL);
        c_i_retrans = c_i_retrans_direct
                ? c_i_retrans_direct
                : (i_retrans ? lt_clone_fn(&g_shield.disk_jvm, i_retrans) : NULL);

        void *orig_internals[160];
        void *cloned_internals[160];
        size_t n_cloned_internals = 0;

        priv = (void **)&g_shield.raw_private_vtable;
        for (i = 0; i < nslots; ++i) {
            if (priv[i] && lt_in_jvm_ptr(&g_shield.disk_jvm, priv[i])) {
                void *cloned = NULL;
                if (priv[i] == w_redef && c_w_redef_direct) {
                    cloned = c_w_redef_direct;
                } else if (priv[i] == w_redef && c_i_redef) {
                    cloned = lt_clone_fn_redirect(&g_shield.disk_jvm, priv[i], i_redef, c_i_redef);
                } else if (priv[i] == w_retrans && g_shield.direct_redef.fn_retrans_deep) {
                    cloned = (void *)g_shield.direct_redef.fn_retrans_deep;
                } else if (priv[i] == w_retrans && c_i_retrans) {
                    cloned = lt_clone_fn_redirect(&g_shield.disk_jvm, priv[i], i_retrans, c_i_retrans);
                } else if (priv[i] == w_loaded && c_i_loaded) {
                    cloned = lt_clone_fn_redirect(&g_shield.disk_jvm, priv[i], i_loaded, c_i_loaded);
                } else {
                    void *internal_fn = lt_find_internal_jvmti_method(&g_shield.disk_jvm, priv[i], sh_helpers, n_sh);
                    if (internal_fn && internal_fn != priv[i] && lt_in_jvm_ptr(&g_shield.disk_jvm, internal_fn)) {
                        void *c_internal = NULL;
                        size_t k;
                        int cached = 0;
                        for (k = 0; k < n_cloned_internals; ++k) {
                            if (orig_internals[k] == internal_fn) {
                                c_internal = cloned_internals[k];
                                cached = 1;
                                break;
                            }
                        }
                        if (!cached) {
                            c_internal = lt_clone_fn_multi(&g_shield.disk_jvm, internal_fn, 1, NULL, 0);
                            if (n_cloned_internals < 160) {
                                orig_internals[n_cloned_internals] = internal_fn;
                                cloned_internals[n_cloned_internals] = c_internal;
                                n_cloned_internals++;
                            }
                        }
                        if (c_internal) {
                            cloned = lt_clone_fn_redirect(&g_shield.disk_jvm, priv[i], internal_fn, c_internal);
                        } else if (priv[i] == (void *)g_shield.true_vtable.SetEventCallbacks
                                || priv[i] == (void *)g_shield.true_vtable.SetEventNotificationMode
                                || priv[i] == (void *)g_shield.true_vtable.AddCapabilities
                                || priv[i] == (void *)g_shield.true_vtable.IsModifiableClass
                                || priv[i] == (void *)g_shield.true_vtable.GetAllThreads
                                || priv[i] == (void *)g_shield.true_vtable.GetThreadInfo
                                || priv[i] == (void *)g_shield.true_vtable.GetClassSignature
                                || priv[i] == (void *)g_shield.true_vtable.Allocate
                                || priv[i] == (void *)g_shield.true_vtable.Deallocate
                                || priv[i] == (void *)g_shield.true_vtable.GetCapabilities
                                || priv[i] == (void *)g_shield.true_vtable.GetPotentialCapabilities
                                || priv[i] == (void *)g_shield.true_vtable.GetPhase
                                || priv[i] == (void *)g_shield.true_vtable.GetTag
                                || priv[i] == (void *)g_shield.true_vtable.SetTag
                                || priv[i] == (void *)g_shield.true_vtable.GetObjectsWithTags) {
                            lt_heal_direct_callees_from_disk(&g_shield.disk_jvm, priv[i], 4);
                        }
                    }
                }
                if (!cloned) {
                    cloned = lt_clone_fn(&g_shield.disk_jvm, priv[i]);
                }
                if (cloned) priv[i] = cloned;
            }
        }
    }
    memcpy(&g_shield.private_vtable, &g_shield.raw_private_vtable, sizeof(struct jvmtiInterface_1_));
    if (g_shield.raw_private_vtable.SetEventNotificationMode) g_shield.private_vtable.SetEventNotificationMode = lt_priv_SetEventNotificationMode;
    if (g_shield.raw_private_vtable.IsModifiableClass) g_shield.private_vtable.IsModifiableClass = lt_priv_IsModifiableClass;
    if (g_shield.raw_private_vtable.Allocate) g_shield.private_vtable.Allocate = lt_priv_Allocate;
    if (g_shield.raw_private_vtable.Deallocate) g_shield.private_vtable.Deallocate = lt_priv_Deallocate;
    if (g_shield.raw_private_vtable.GetClassSignature) g_shield.private_vtable.GetClassSignature = lt_priv_GetClassSignature;
    if (g_shield.raw_private_vtable.GetLoadedClasses) g_shield.private_vtable.GetLoadedClasses = lt_priv_GetLoadedClasses;
    if (g_shield.raw_private_vtable.RedefineClasses) g_shield.private_vtable.RedefineClasses = lt_priv_RedefineClasses;
    if (g_shield.raw_private_vtable.GetCapabilities) g_shield.private_vtable.GetCapabilities = lt_priv_GetCapabilities;
    if (g_shield.raw_private_vtable.GetPotentialCapabilities) g_shield.private_vtable.GetPotentialCapabilities = lt_priv_GetPotentialCapabilities;
    if (g_shield.raw_private_vtable.GetPhase) g_shield.private_vtable.GetPhase = lt_priv_GetPhase;
    if (g_shield.raw_private_vtable.GetThreadLocalStorage) g_shield.private_vtable.GetThreadLocalStorage = lt_priv_GetThreadLocalStorage;
    if (g_shield.raw_private_vtable.SetThreadLocalStorage) g_shield.private_vtable.SetThreadLocalStorage = lt_priv_SetThreadLocalStorage;
    if (g_shield.raw_private_vtable.SetEventCallbacks) g_shield.private_vtable.SetEventCallbacks = lt_priv_SetEventCallbacks;
    if (g_shield.raw_private_vtable.AddCapabilities) g_shield.private_vtable.AddCapabilities = lt_priv_AddCapabilities;
    if (g_shield.raw_private_vtable.GetEnvironmentLocalStorage) g_shield.private_vtable.GetEnvironmentLocalStorage = lt_priv_GetEnvironmentLocalStorage;
    if (g_shield.raw_private_vtable.SetEnvironmentLocalStorage) g_shield.private_vtable.SetEnvironmentLocalStorage = lt_priv_SetEnvironmentLocalStorage;
    if (g_shield.raw_private_vtable.RetransformClasses) g_shield.private_vtable.RetransformClasses = lt_priv_RetransformClasses;
    g_shield.private_vtable_ready = 1;

    {
        typedef struct {
            uint64_t magic;
            struct jvmtiInterface_1_ priv;
            struct jvmtiInterface_1_ raw;
        } lt_ro_vt_t;
        if (g_tg_ro_anchor.s.shield_ro_vtables == NULL) {
            lt_ro_vt_t *rv = (lt_ro_vt_t *)lt_vm_alloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (rv) {
                DWORD tmp = 0;
                memset(rv, 0, 4096);
                rv->magic = 0x4C54565441424C31ULL;
                memcpy(&rv->priv, &g_shield.private_vtable, sizeof(struct jvmtiInterface_1_));
                memcpy(&rv->raw, &g_shield.raw_private_vtable, sizeof(struct jvmtiInterface_1_));
                MemoryBarrier();
                lt_vm_protect(rv, 4096, PAGE_READONLY, &tmp);
                lt_tguard_seal_shield_extras((void *)g_shield.saved_cflh, (void *)rv);
                lt_register_protected_range((uintptr_t)rv, 4096, PAGE_READONLY);
            }
        }
    }
    return 1;
}

static int lt_is_dedicated_private_page(const void *p) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t page;
    if (!p) return 0;
    page = (uintptr_t)p & ~(uintptr_t)0xFFFu;
    if (!lt_vm_query((LPCVOID)page, &mbi, sizeof(mbi))) return 0;
    return mbi.State == MEM_COMMIT
        && mbi.Type == MEM_PRIVATE
        && (uintptr_t)mbi.AllocationBase == page
        && (uintptr_t)mbi.BaseAddress == page
        && mbi.RegionSize == 4096u;
}

static int lt_is_page_ro(uintptr_t page) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!page) return 0;
    if (!lt_vm_query((LPCVOID)page, &mbi, sizeof(mbi))) return 0;
    return mbi.State == MEM_COMMIT && (mbi.Protect & 0xFFu) == PAGE_READONLY;
}

static int lt_link_env_to_head(jvmtiEnv *env) {
    int attempt;
    if (!env || !g_shield.head_slot || !lt_mem_writable((const void *)g_shield.head_slot, sizeof(void *))) return 0;
    if (!lt_mem_writable((uint8_t *)env + g_shield.layout.off_next, sizeof(void *))) return 0;
    for (attempt = 0; attempt < 8; ++attempt) {
        jvmtiEnv *head = (jvmtiEnv *)InterlockedCompareExchangePointer(
                (PVOID volatile *)g_shield.head_slot, NULL, NULL);
        jvmtiEnv *scan = head;
        int already = 0, k;
        if (head == env) return 0;
        for (k = 0; k < 128 && scan; ++k) {
            if (scan == env) { already = 1; break; }
            if (!lt_is_walkable_env_node(scan)) break;
            if (!lt_mem_readable((const uint8_t *)scan + g_shield.layout.off_next, sizeof(void *))) break;
            scan = *(jvmtiEnv *const *)((const uint8_t *)scan + g_shield.layout.off_next);
        }
        if (already) return 0;
        *(jvmtiEnv **)((uint8_t *)env + g_shield.layout.off_next) = head;
        if (InterlockedCompareExchangePointer((PVOID volatile *)g_shield.head_slot, env, head) == head) {
            return 1;
        }
    }
    return 0;
}


static int lt_move_env_to_head(jvmtiEnv *old_env, jvmtiEnv *new_env) {
    int attempt;
    if (!new_env || !g_shield.head_slot || !lt_mem_writable((const void *)g_shield.head_slot, sizeof(void *))) return 0;
    if (!lt_mem_writable((uint8_t *)new_env + g_shield.layout.off_next, sizeof(void *))) return 0;
    for (attempt = 0; attempt < 8; ++attempt) {
        jvmtiEnv *head = (jvmtiEnv *)InterlockedCompareExchangePointer(
                (PVOID volatile *)g_shield.head_slot, NULL, NULL);
        jvmtiEnv *visited[128];
        int vcnt = 0;
        jvmtiEnv *cur = head;
        jvmtiEnv *prev = NULL;
        int blocked = 0;
        if (old_env == NULL && head == new_env) return 1;
        while (cur && vcnt < 128) {
            int i, dup = 0;
            jvmtiEnv *next_env = NULL;
            for (i = 0; i < vcnt; ++i) {
                if (visited[i] == cur) { dup = 1; break; }
            }
            if (dup) break;
            visited[vcnt++] = cur;
            if (!lt_is_walkable_env_node(cur)) break;
            if (!lt_mem_readable((const uint8_t *)cur + g_shield.layout.off_next, sizeof(void *))) break;
            next_env = *(jvmtiEnv *const *)((const uint8_t *)cur + g_shield.layout.off_next);
            if ((old_env && cur == old_env) || cur == new_env) {
                if (prev == NULL) {
                    if (InterlockedCompareExchangePointer((PVOID volatile *)g_shield.head_slot, next_env, cur) != cur) {
                        blocked = 1;
                        break;
                    }
                    cur = next_env;
                    continue;
                } else if (lt_mem_writable((uint8_t *)prev + g_shield.layout.off_next, sizeof(void *))) {
                    if (InterlockedCompareExchangePointer(
                            (PVOID volatile *)((uint8_t *)prev + g_shield.layout.off_next), next_env, cur) != cur) {
                        blocked = 1;
                        break;
                    }
                    cur = next_env;
                    continue;
                } else {

                    return 0;
                }
            }
            prev = cur;
            cur = next_env;
        }
        if (blocked) continue;
        head = (jvmtiEnv *)InterlockedCompareExchangePointer(
                (PVOID volatile *)g_shield.head_slot, NULL, NULL);
        if (head == new_env) return 1;

        cur = head;
        for (vcnt = 0; cur && vcnt < 128; ++vcnt) {
            if (cur == new_env) { blocked = 1; break; }
            if (!lt_is_walkable_env_node(cur)) break;
            if (!lt_mem_readable((const uint8_t *)cur + g_shield.layout.off_next, sizeof(void *))) break;
            cur = *(jvmtiEnv *const *)((const uint8_t *)cur + g_shield.layout.off_next);
        }
        if (blocked) continue;
        *(jvmtiEnv **)((uint8_t *)new_env + g_shield.layout.off_next) = head;
        if (InterlockedCompareExchangePointer((PVOID volatile *)g_shield.head_slot, new_env, head) == head) {
            return 1;
        }
    }
    return 0;
}

static int lt_modrm_len(const uint8_t *p, int max_len) {
    uint8_t modrm, mod, rm;
    int len = 1;
    if (max_len < 1) return 0;
    modrm = p[0];
    mod = (modrm >> 6) & 3;
    rm = modrm & 7;
    if (mod != 3 && rm == 4) {
        uint8_t sib;
        if (max_len < 2) return 0;
        sib = p[1];
        len++;
        if (mod == 0 && (sib & 7) == 5) {
            len += 4;
        }
    }
    if (mod == 0 && rm == 5) {
        len += 4;
    } else if (mod == 1) {
        len += 1;
    } else if (mod == 2) {
        len += 4;
    }
    return (len <= max_len) ? len : 0;
}

static int lt_readable_up_to_15(const uint8_t *code) {
    uintptr_t cur;
    int got = 0;
    if (!code) return 0;
    cur = (uintptr_t)code;
    while (got < 15) {
        MEMORY_BASIC_INFORMATION mbi;
        size_t avail;
        int take;
        if (!lt_vm_query((const void *)cur, &mbi, sizeof(mbi))) break;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) break;
        avail = mbi.RegionSize - (cur - (uintptr_t)mbi.BaseAddress);
        if (!avail) break;
        take = (15 - got < (int)avail) ? (15 - got) : (int)avail;
        got += take;
        cur += (uintptr_t)take;
    }
    return got;
}

static int lt_x64_insn_len(const uint8_t *code, int *out_is_rep_str) {
    int i = 0;
    int has_66 = 0, has_67 = 0, has_rep = 0, has_rex_w = 0;
    int max_len;
    uint8_t op;
    if (out_is_rep_str) *out_is_rep_str = 0;
    max_len = lt_readable_up_to_15(code);
    if (max_len < 1) return 0;
    while (i < 6 && i < max_len) {
        uint8_t b = code[i];
        if (b == 0x66) { has_66 = 1; i++; continue; }
        if (b == 0x67) { has_67 = 1; i++; continue; }
        if (b == 0xF2 || b == 0xF3) { has_rep = 1; i++; continue; }
        if (b == 0xF0 || b == 0x2E || b == 0x3E || b == 0x26 || b == 0x36 || b == 0x64 || b == 0x65) {
            i++; continue;
        }
        break;
    }
    if (i < 10 && i < max_len && (code[i] & 0xF0) == 0x40) {
        has_rex_w = (code[i] & 0x08) != 0;
        i++;
    }
    if (i >= max_len) return 0;
    op = code[i++];

    if (op == 0xAA || op == 0xAB || op == 0xA4 || op == 0xA5) {
        if (out_is_rep_str && has_rep) *out_is_rep_str = 1;
        return i;
    }

    if (op == 0xA2 || op == 0xA3) {
        int moffs = has_67 ? 4 : 8;
        return (i + moffs <= max_len) ? (i + moffs) : 0;
    }

    if (op == 0x88 || op == 0x89 || op == 0x86 || op == 0x87
            || op == 0x00 || op == 0x01 || op == 0x08 || op == 0x09
            || op == 0x10 || op == 0x11 || op == 0x18 || op == 0x19
            || op == 0x20 || op == 0x21 || op == 0x28 || op == 0x29
            || op == 0x30 || op == 0x31 || op == 0xFE || op == 0xFF
            || op == 0xD0 || op == 0xD1 || op == 0xD2 || op == 0xD3) {
        int m = lt_modrm_len(code + i, max_len - i);
        return m > 0 ? (i + m) : 0;
    }

    if (op == 0xC6 || op == 0x80 || op == 0x83 || op == 0xC0 || op == 0xC1) {
        int m = lt_modrm_len(code + i, max_len - i);
        return (m > 0 && i + m + 1 <= max_len) ? (i + m + 1) : 0;
    }

    if (op == 0xC7 || op == 0x81) {
        int m = lt_modrm_len(code + i, max_len - i);
        int imm = (has_66 && !has_rex_w) ? 2 : 4;
        return (m > 0 && i + m + imm <= max_len) ? (i + m + imm) : 0;
    }

    if (op == 0xF6 || op == 0xF7) {
        int m;
        int reg;
        int imm = 0;
        if (i >= max_len) return 0;
        m = lt_modrm_len(code + i, max_len - i);
        reg = (code[i] >> 3) & 7;
        if (reg == 0 || reg == 1) imm = (op == 0xF6) ? 1 : ((has_66 && !has_rex_w) ? 2 : 4);
        return (m > 0 && i + m + imm <= max_len) ? (i + m + imm) : 0;
    }

    if (op == 0xC5 && i + 2 <= max_len) {
        uint8_t op2 = code[i + 1];
        i += 2;
        if (op2 == 0x7F || op2 == 0x11 || op2 == 0x29 || op2 == 0x2B || op2 == 0xE7 || op2 == 0xD6 || op2 == 0x13 || op2 == 0x17) {
            int m = lt_modrm_len(code + i, max_len - i);
            return m > 0 ? (i + m) : 0;
        }
        return 0;
    }
    if (op == 0xC4 && i + 3 <= max_len) {
        uint8_t mmmmm = code[i] & 0x1Fu;
        uint8_t op2 = code[i + 2];
        i += 3;
        if ((mmmmm == 1u && (op2 == 0x7F || op2 == 0x11 || op2 == 0x29 || op2 == 0x2B || op2 == 0xE7 || op2 == 0xD6 || op2 == 0x13 || op2 == 0x17))
                || (mmmmm == 2u && (op2 == 0x2E || op2 == 0x2F || op2 == 0x8E))) {
            int m = lt_modrm_len(code + i, max_len - i);
            return m > 0 ? (i + m) : 0;
        }
        return 0;
    }

    if (op == 0x62 && i + 4 <= max_len) {
        uint8_t mm = code[i] & 0x03u;
        uint8_t op2 = code[i + 3];
        i += 4;
        if (mm == 1u && (op2 == 0x7F || op2 == 0x11 || op2 == 0x29 || op2 == 0x2B || op2 == 0xE7 || op2 == 0xD6 || op2 == 0x13 || op2 == 0x17)) {
            int m = lt_modrm_len(code + i, max_len - i);
            return m > 0 ? (i + m) : 0;
        }
        return 0;
    }

    if (op == 0x0F && i < max_len) {
        uint8_t op2 = code[i++];
        if (op2 == 0xBA) {
            int m = lt_modrm_len(code + i, max_len - i);
            return (m > 0 && i + m + 1 <= max_len) ? (i + m + 1) : 0;
        }
        if (op2 == 0xB0 || op2 == 0xB1 || op2 == 0xC0 || op2 == 0xC1 || op2 == 0xC3 || op2 == 0xC7
                || op2 == 0xAB || op2 == 0xB3 || op2 == 0xBB
                || op2 == 0x11 || op2 == 0x29 || op2 == 0x2B || op2 == 0x7F
                || op2 == 0xD6 || op2 == 0xE7 || op2 == 0x13 || op2 == 0x17) {
            int m = lt_modrm_len(code + i, max_len - i);
            return m > 0 ? (i + m) : 0;
        }
    }
    return 0;
}

static void lt_init_self_image_bounds(void) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t base;
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS64 *nt;
    if (g_shield.self_base != 0) return;
    if (!lt_vm_query((const void *)&lt_init_self_image_bounds, &mbi, sizeof(mbi))) return;
    base = (uintptr_t)mbi.AllocationBase;
    if (!base || !lt_mem_readable((const void *)base, sizeof(IMAGE_DOS_HEADER))) return;
    dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    if (!lt_mem_readable((const void *)(base + (size_t)dos->e_lfanew), sizeof(IMAGE_NT_HEADERS64))) return;
    nt = (const IMAGE_NT_HEADERS64 *)(base + (size_t)dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;
    g_shield.self_base = base;
    g_shield.self_size = (size_t)nt->OptionalHeader.SizeOfImage;
    lt_tguard_seal_shield_anchor(g_shield.own_ti, (void *)g_shield.head_slot,
            g_shield.veh_head_page, g_shield.veh_own_page1, g_shield.veh_own_page2,
            g_shield.self_base, g_shield.self_size, g_shield.veh_armed);
}

static int lt_is_trusted_writer_rip(uintptr_t rip) {
    uintptr_t sb = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.shield_self_base >= 0x10000ULL)
            ? g_tg_ro_anchor.s.shield_self_base : g_shield.self_base;
    size_t ss = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.shield_self_size > 0)
            ? g_tg_ro_anchor.s.shield_self_size : g_shield.self_size;
    if (lt_get_self_depth() > 0) return 1;
    if (sb && rip >= sb && rip < sb + ss) return 1;
    if (g_shield.exec_slab && rip >= (uintptr_t)g_shield.exec_slab
            && rip < (uintptr_t)g_shield.exec_slab + g_shield.slab_cap) return 1;
    if (g_shield.disk_jvm.mapped && lt_in_jvm_ptr(&g_shield.disk_jvm, (const void *)rip)) return 1;
    return 0;
}

static void lt_veh_acquire_lock(void) {
    int fresh = lt_spin_acquire(&g_shield.veh_lock);
    if (fresh) {
        g_shield.veh_lock_owner_tid = GetCurrentThreadId();
        g_shield.veh_lock_depth = 1;
    } else {
        g_shield.veh_lock_depth++;
    }
}

static void lt_veh_release_lock(void) {
    if (g_shield.veh_lock_depth > 1) {
        g_shield.veh_lock_depth--;
        return;
    }
    g_shield.veh_lock_depth = 0;
    g_shield.veh_lock_owner_tid = 0;
    lt_spin_release(&g_shield.veh_lock);
}

static int lt_veh_extra_page_is_busy(uintptr_t page) {
    LONG ecnt = InterlockedCompareExchange(&g_shield.veh_extra_count, 0, 0);
    for (LONG ei = 0; ei < ecnt && ei < 16; ++ei) {
        if (g_shield.veh_extra_pages[ei] == page) {
            return lt_busy_ts_is_active(g_shield.veh_extra_busy[ei]);
        }
    }
    return 0;
}

static LONG CALLBACK lt_own_env_veh(PEXCEPTION_POINTERS ep) {
    DWORD code;
    DWORD savedErr;
    int roOk;
    LONG armed;
    uintptr_t head_page, own_p1, own_p2, sb;
    size_t ss;
    void *hslot;
    void *oti;
    if (!ep || !ep->ExceptionRecord || !ep->ContextRecord) return EXCEPTION_CONTINUE_SEARCH;
    roOk = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC);
    armed = (roOk && g_tg_ro_anchor.s.shield_veh_armed)
            ? g_tg_ro_anchor.s.shield_veh_armed
            : InterlockedCompareExchange(&g_shield.veh_armed, 0, 0);
    if (!armed) return EXCEPTION_CONTINUE_SEARCH;
    head_page = (roOk && g_tg_ro_anchor.s.shield_veh_head_page) ? g_tg_ro_anchor.s.shield_veh_head_page : g_shield.veh_head_page;
    own_p1 = (roOk && g_tg_ro_anchor.s.shield_veh_own_page1) ? g_tg_ro_anchor.s.shield_veh_own_page1 : g_shield.veh_own_page1;
    own_p2 = (roOk && g_tg_ro_anchor.s.shield_veh_own_page2) ? g_tg_ro_anchor.s.shield_veh_own_page2 : g_shield.veh_own_page2;
    sb = (roOk && g_tg_ro_anchor.s.shield_self_base >= 0x10000ULL) ? g_tg_ro_anchor.s.shield_self_base : g_shield.self_base;
    ss = (roOk && g_tg_ro_anchor.s.shield_self_size > 0) ? g_tg_ro_anchor.s.shield_self_size : g_shield.self_size;
    hslot = (roOk && g_tg_ro_anchor.s.shield_head_slot) ? g_tg_ro_anchor.s.shield_head_slot : (void *)g_shield.head_slot;
    oti = (roOk && g_tg_ro_anchor.s.shield_own_ti) ? g_tg_ro_anchor.s.shield_own_ti : (void *)g_shield.own_ti;
    code = ep->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_SINGLE_STEP) {
        if (g_shield.veh_step_tid == GetCurrentThreadId()) {
            uintptr_t pages[4];
            int pcnt = g_shield.veh_step_count;
            int pi;
            DWORD oldp = 0;
            if (pcnt > 4) pcnt = 4;
            for (pi = 0; pi < pcnt; ++pi) {
                pages[pi] = g_shield.veh_step_pages[pi];
                g_shield.veh_step_pages[pi] = 0;
            }
            g_shield.veh_step_count = 0;
            g_shield.veh_step_tid = 0;
            for (pi = 0; pi < pcnt; ++pi) {
                if (pages[pi] != 0 && !lt_veh_extra_page_is_busy(pages[pi])) {
                    lt_vm_protect((LPVOID)pages[pi], 4096, PAGE_READONLY, &oldp);
                }
            }
            lt_veh_release_lock();
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (code == EXCEPTION_ACCESS_VIOLATION
            && ep->ExceptionRecord->NumberParameters >= 2
            && ep->ExceptionRecord->ExceptionInformation[0] == 1) {
        uintptr_t fault_addr = (uintptr_t)ep->ExceptionRecord->ExceptionInformation[1];
        uintptr_t fault_page = fault_addr & ~(uintptr_t)0xFFFu;
        int is_extra_ro = 0;
        if (fault_page != 0) {
            LONG ecnt = InterlockedCompareExchange(&g_shield.veh_extra_count, 0, 0);
            for (LONG ei = 0; ei < ecnt && ei < 16; ++ei) {
                if (g_shield.veh_extra_pages[ei] == fault_page) {
                    is_extra_ro = 1;
                    break;
                }
            }
        }
        if (fault_page != 0 && (fault_page == head_page
                || fault_page == own_p1
                || fault_page == own_p2
                || is_extra_ro)) {
            uintptr_t rip = (uintptr_t)ep->ContextRecord->Rip;
            savedErr = GetLastError();
            if (is_extra_ro) {
                int in_self_only = (sb && rip >= sb && rip < sb + ss);
                if (!in_self_only) {
                    int is_rep = 0;
                    int insn_len = lt_x64_insn_len((const uint8_t *)rip, &is_rep);
                    if (insn_len > 0) {
                        if (is_rep) {
                            ep->ContextRecord->Rcx = 0;
                        }
                        ep->ContextRecord->Rip = (DWORD64)(rip + (uintptr_t)insn_len);
                        InterlockedIncrement64(&g_shield.veh_skipped_writes);
                        SetLastError(savedErr);
                        return EXCEPTION_CONTINUE_EXECUTION;
                    }
                    if (!lt_is_protected_tid(GetCurrentThreadId())) {
                        InterlockedIncrement64(&g_shield.veh_skipped_writes);
                        ep->ContextRecord->Rsp = (ep->ContextRecord->Rsp & ~(DWORD64)0xFULL) - 8ULL;
                        ep->ContextRecord->Rip = (DWORD64)(uintptr_t)&lt_fastfail_park_stub;
                        SetLastError(savedErr);
                        return EXCEPTION_CONTINUE_EXECUTION;
                    }
                    SetLastError(savedErr);
                    return EXCEPTION_CONTINUE_SEARCH;
                }
            } else {
                uintptr_t fault_hi = (fault_addr <= UINTPTR_MAX - 63u) ? (fault_addr + 63u) : UINTPTR_MAX;
                int in_head = (hslot != NULL
                        && fault_hi >= (uintptr_t)hslot
                        && fault_addr < (uintptr_t)hslot + sizeof(void *));
                int in_own = (own_p1 != 0 && (fault_page == own_p1 || fault_page == own_p2))
                        || (oti != NULL && g_shield.layout.valid
                            && fault_hi >= (uintptr_t)oti
                            && fault_addr < (uintptr_t)oti + g_shield.layout.env_size);
                if ((in_head || in_own) && !lt_is_trusted_writer_rip(rip)) {
                    int is_rep = 0;
                    int insn_len = lt_x64_insn_len((const uint8_t *)rip, &is_rep);
                    if (insn_len > 0) {
                        if (is_rep) {
                            ep->ContextRecord->Rcx = 0;
                        }
                        ep->ContextRecord->Rip = (DWORD64)(rip + (uintptr_t)insn_len);
                        InterlockedIncrement64(&g_shield.veh_skipped_writes);
                        SetLastError(savedErr);
                        return EXCEPTION_CONTINUE_EXECUTION;
                    }
                    if (!lt_is_protected_tid(GetCurrentThreadId())) {
                        InterlockedIncrement64(&g_shield.veh_skipped_writes);
                        ep->ContextRecord->Rsp = (ep->ContextRecord->Rsp & ~(DWORD64)0xFULL) - 8ULL;
                        ep->ContextRecord->Rip = (DWORD64)(uintptr_t)&lt_fastfail_park_stub;
                        SetLastError(savedErr);
                        return EXCEPTION_CONTINUE_EXECUTION;
                    }
                    SetLastError(savedErr);
                    return EXCEPTION_CONTINUE_SEARCH;
                }
            }
            {
                DWORD oldp = 0;
                DWORD my_tid = GetCurrentThreadId();
                int already_in_step = (g_shield.veh_step_tid == my_tid && g_shield.veh_lock_owner_tid == my_tid);
                if (!already_in_step) {
                    lt_veh_acquire_lock();
                    g_shield.veh_step_count = 0;
                    g_shield.veh_step_tid = my_tid;
                }
                lt_vm_protect((LPVOID)fault_page, 4096, PAGE_READWRITE, &oldp);
                {
                    int found = 0, pi;
                    for (pi = 0; pi < g_shield.veh_step_count && pi < 4; ++pi) {
                        if (g_shield.veh_step_pages[pi] == fault_page) { found = 1; break; }
                    }
                    if (!found && g_shield.veh_step_count < 4) {
                        g_shield.veh_step_pages[g_shield.veh_step_count++] = fault_page;
                    }
                }
                ep->ContextRecord->EFlags |= 0x100u;
                SetLastError(savedErr);
                return EXCEPTION_CONTINUE_EXECUTION;
            }
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void lt_apply_veh_pages_ro(void) {
    DWORD oldp = 0;
    if (!InterlockedCompareExchange(&g_shield.veh_armed, 0, 0)) return;
    if (g_shield.veh_head_page) {
        lt_vm_protect((LPVOID)g_shield.veh_head_page, 4096, PAGE_READONLY, &oldp);
    }
    if (g_shield.veh_own_page1 && g_shield.veh_own_page1 != g_shield.veh_head_page) {
        lt_vm_protect((LPVOID)g_shield.veh_own_page1, 4096, PAGE_READONLY, &oldp);
    }
    if (g_shield.veh_own_page2 && g_shield.veh_own_page2 != g_shield.veh_own_page1
            && g_shield.veh_own_page2 != g_shield.veh_head_page) {
        lt_vm_protect((LPVOID)g_shield.veh_own_page2, 4096, PAGE_READONLY, &oldp);
    }
    {
        LONG ecnt = InterlockedCompareExchange(&g_shield.veh_extra_count, 0, 0);
        for (LONG ei = 0; ei < ecnt && ei < 16; ++ei) {
            uintptr_t ep = g_shield.veh_extra_pages[ei];
            volatile LONG64 *busy = g_shield.veh_extra_busy[ei];
            if (ep && !lt_busy_ts_is_active(busy)) {
                lt_vm_protect((LPVOID)ep, 4096, PAGE_READONLY, &oldp);
            }
        }
    }
}

static void lt_ensure_own_veh_handle(void) {
    int acquired;
    if (InterlockedCompareExchangePointer((PVOID volatile *)&g_shield.veh_handle, NULL, NULL) != NULL) return;
    acquired = lt_spin_acquire(&g_shield.veh_reg_lock);
    if (!g_shield.veh_handle) {
        PVOID h = AddVectoredExceptionHandler(1, lt_own_env_veh);
        if (h) {
            InterlockedExchangePointer((PVOID volatile *)&g_shield.veh_handle, h);
            lt_register_own_veh_handle(h);
        }
    }
    if (acquired) lt_spin_release(&g_shield.veh_reg_lock);
}

static void lt_veh_register_ro_range(uintptr_t base, size_t size, volatile LONG64 *busy_ts) {
    uintptr_t p, end_p;
    int acquired;
    if (base < 0x10000u || size == 0) return;
    lt_init_self_image_bounds();
    lt_ensure_own_veh_handle();
    p = base & ~(uintptr_t)0xFFFu;
    end_p = (base + size - 1u) & ~(uintptr_t)0xFFFu;
    acquired = lt_spin_acquire(&g_shield.veh_reg_lock);
    while (p <= end_p) {
        int exists = 0;
        LONG ecnt = g_shield.veh_extra_count;
        for (LONG i = 0; i < ecnt && i < 16; ++i) {
            if (g_shield.veh_extra_pages[i] == p) {
                if (busy_ts) g_shield.veh_extra_busy[i] = busy_ts;
                exists = 1;
                break;
            }
        }
        if (!exists && ecnt >= 0 && ecnt < 16) {
            g_shield.veh_extra_busy[ecnt] = busy_ts;
            g_shield.veh_extra_pages[ecnt] = p;
            MemoryBarrier();
            InterlockedExchange(&g_shield.veh_extra_count, ecnt + 1);
        }
        lt_register_protected_range_ex(p, 4096, PAGE_READONLY, busy_ts);
        if (p == end_p) break;
        p += 4096u;
    }
    if (acquired) lt_spin_release(&g_shield.veh_reg_lock);
    if (g_shield.veh_handle) {
        InterlockedExchange(&g_shield.veh_armed, 1);
    }
}

static void lt_arm_own_env_veh(void) {
    uintptr_t new_head = 0, new_own1 = 0, new_own2 = 0;
    if (!g_shield.own_ti || !g_shield.layout.valid) return;
    lt_init_self_image_bounds();
    lt_ensure_own_veh_handle();
    if (!g_shield.veh_handle) return;
    new_head = g_shield.head_slot ? ((uintptr_t)g_shield.head_slot & ~(uintptr_t)0xFFFu) : 0;
    if (lt_is_dedicated_private_page(g_shield.own_ti)) {
        uintptr_t p1 = (uintptr_t)g_shield.own_ti & ~(uintptr_t)0xFFFu;
        uintptr_t p2 = ((uintptr_t)g_shield.own_ti + g_shield.layout.env_size - 1u) & ~(uintptr_t)0xFFFu;
        new_own1 = p1;
        if (p2 != p1 && lt_is_dedicated_private_page((const void *)p2)) {
            new_own2 = p2;
        }
    }
    if (InterlockedCompareExchange(&g_shield.veh_armed, 0, 0)
            && g_shield.veh_head_page == new_head
            && g_shield.veh_own_page1 == new_own1
            && g_shield.veh_own_page2 == new_own2
            && (!g_shield.head_slot || (lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))
                    && *g_shield.head_slot == g_shield.own_ti))
            && (!new_head || lt_is_page_ro(new_head))
            && (!new_own1 || lt_is_page_ro(new_own1))
            && (!new_own2 || lt_is_page_ro(new_own2))) {
        lt_ntrace_kv_u("ARM_VEH_EARLY_OK", "head_p", new_head, "own_p1", new_own1, "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti);
        return;
    }
    lt_ntrace_kv_u("ARM_VEH_ENTER", "head_p", new_head, "own_p1", new_own1, "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti);
    g_lt_ext_veh_lock = &g_shield.veh_lock;
    g_lt_ext_veh_owner = &g_shield.veh_lock_owner_tid;
    lt_veh_acquire_lock();
    if (InterlockedCompareExchange(&g_shield.veh_armed, 0, 0)) {
        DWORD oldp = 0;
        if (g_shield.veh_head_page) lt_vm_protect((LPVOID)g_shield.veh_head_page, 4096, PAGE_READWRITE, &oldp);
        if (g_shield.veh_own_page1) lt_vm_protect((LPVOID)g_shield.veh_own_page1, 4096, PAGE_READWRITE, &oldp);
        if (g_shield.veh_own_page2) lt_vm_protect((LPVOID)g_shield.veh_own_page2, 4096, PAGE_READWRITE, &oldp);
    }

    if (g_shield.head_slot) {
        int mv = lt_move_env_to_head(NULL, g_shield.own_ti);
        lt_ntrace_kv_u("ARM_VEH_MOVE_HEAD", "mv", (uint64_t)mv, "head_val", (uint64_t)(uintptr_t)(*g_shield.head_slot), "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti);
        (void)mv;
    }
    g_shield.veh_head_page = new_head;
    g_shield.veh_own_page1 = new_own1;
    g_shield.veh_own_page2 = new_own2;
    if (new_head || new_own1) {
        InterlockedExchange(&g_shield.veh_armed, 1);
        lt_apply_veh_pages_ro();
    }
    lt_veh_release_lock();
    lt_tguard_seal_shield_anchor(g_shield.own_ti, (void *)g_shield.head_slot,
            g_shield.veh_head_page, g_shield.veh_own_page1, g_shield.veh_own_page2,
            g_shield.self_base, g_shield.self_size, g_shield.veh_armed);
    lt_ntrace_kv_u("ARM_VEH_DONE", "armed", (uint64_t)g_shield.veh_armed, "head_ro", (uint64_t)lt_is_page_ro(new_head), "own_ro", (uint64_t)lt_is_page_ro(new_own1));
    if (new_head) lt_register_protected_range(new_head, 4096, PAGE_READONLY);
    if (new_own1 && new_own1 != new_head) lt_register_protected_range(new_own1, 4096, PAGE_READONLY);
    if (new_own2 && new_own2 != new_own1 && new_own2 != new_head) lt_register_protected_range(new_own2, 4096, PAGE_READONLY);
}

static int lt_env_is_linked_ro(jvmtiEnv *env) {
    jvmtiEnv *scan;
    int k;
    if (!env || !g_shield.head_slot || !lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))) return 1;
    scan = *g_shield.head_slot;
    for (k = 0; k < 128 && scan; ++k) {
        if (scan == env) return 1;
        if (!lt_is_walkable_env_node(scan)) break;
        if (!lt_mem_readable((const uint8_t *)scan + g_shield.layout.off_next, sizeof(void *))) break;
        scan = *(jvmtiEnv *const *)((const uint8_t *)scan + g_shield.layout.off_next);
    }
    return 0;
}

static void lt_repair_own_env(void) {
    uint8_t *eb;
    int need_cflh_enable = 0;
    int was_armed = InterlockedCompareExchange(&g_shield.veh_armed, 0, 0) != 0;
    if (!g_shield.own_ti || !g_shield.layout.valid || !lt_mem_readable(g_shield.own_ti, g_shield.layout.env_size)) return;
    eb = (uint8_t *)g_shield.own_ti;


    {
        void *expected_vt = g_shield.private_vtable_ready
                ? (void *)&g_shield.private_vtable
                : g_shield.live_jvmti_vtable;
        if (expected_vt && *(void *const *)eb != expected_vt) need_cflh_enable |= 1;
    }
    {
        uint32_t magic = *(const uint32_t *)(eb + g_shield.layout.off_magic);
        uint32_t ver = *(const uint32_t *)(eb + g_shield.layout.off_version);
        if (magic != LT_JVMTI_ENV_MAGIC || !lt_is_jvmti_version(ver)) need_cflh_enable |= 2;
    }
    if (eb[g_shield.layout.off_is_retransformable] == 0) {
        need_cflh_enable |= 128;
    }
    if (g_shield.saved_caps_valid && g_shield.layout.off_caps_verified) {
        uint64_t c0 = 0, c1 = 0;
        uint64_t cur0 = *(const uint64_t *)(eb + g_shield.layout.off_caps);
        uint64_t cur1 = *(const uint64_t *)(eb + g_shield.layout.off_caps + 8);
        memcpy(&c0, &g_shield.saved_caps, 8);
        memcpy(&c1, ((const uint8_t *)&g_shield.saved_caps) + 8, 8);
        if ((cur0 & c0) != c0 || (cur1 & c1) != c1) need_cflh_enable |= 4;
    }
    if ((g_shield.saved_cflh || g_shield.saved_nmb)
            && g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= g_shield.layout.env_size) {
        const jvmtiEventCallbacks *cb = (const jvmtiEventCallbacks *)(eb + g_shield.layout.off_callbacks);
        if (g_shield.saved_cflh && cb->ClassFileLoadHook != g_shield.saved_cflh) need_cflh_enable |= 8;
        if (g_shield.saved_nmb && cb->NativeMethodBind != g_shield.saved_nmb) need_cflh_enable |= 8;
    }
    if (g_shield.saved_event_enable_valid && g_shield.layout.off_event_enable > 0) {
        uint64_t cur_ee = *(const uint64_t *)(eb + g_shield.layout.off_event_enable);
        if ((cur_ee & g_shield.saved_event_enable) != g_shield.saved_event_enable) need_cflh_enable |= 16;
    }
    if (!lt_env_is_linked_ro(g_shield.own_ti)) {
        need_cflh_enable |= 32;
    } else if (was_armed && g_shield.head_slot
            && lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *))
            && *g_shield.head_slot != g_shield.own_ti) {
        need_cflh_enable |= 64;
    }

    if (!need_cflh_enable) {
        if (was_armed && InterlockedCompareExchange(&g_shield.veh_lock, 0, 0) == 0) {
            int any_unlocked = (g_shield.veh_head_page && !lt_is_page_ro(g_shield.veh_head_page))
                    || (g_shield.veh_own_page1 && !lt_is_page_ro(g_shield.veh_own_page1))
                    || (g_shield.veh_own_page2 && !lt_is_page_ro(g_shield.veh_own_page2));
            if (!any_unlocked) {
                LONG ecnt = InterlockedCompareExchange(&g_shield.veh_extra_count, 0, 0);
                for (LONG ei = 0; ei < ecnt && ei < 16; ++ei) {
                    uintptr_t ep = g_shield.veh_extra_pages[ei];
                    volatile LONG64 *busy = g_shield.veh_extra_busy[ei];
                    if (ep && !lt_busy_ts_is_active(busy) && !lt_is_page_ro(ep)) {
                        any_unlocked = 1;
                        break;
                    }
                }
            }
            if (any_unlocked) {
                if (lt_spin_try_acquire(&g_shield.veh_lock)) {
                    g_shield.veh_lock_owner_tid = GetCurrentThreadId();
                    g_shield.veh_lock_depth = 1;
                    lt_apply_veh_pages_ro();
                    lt_veh_release_lock();
                }
            }
        }
        return;
    }

    lt_ntrace_kv_u("REPAIR_ENTER", "mask", (uint64_t)need_cflh_enable,
            "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti,
            "head_val", (uint64_t)(uintptr_t)(g_shield.head_slot && lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *)) ? *g_shield.head_slot : NULL));
    {
        int locked_veh = 0;
        if (g_shield.veh_handle != NULL || was_armed) {
            lt_veh_acquire_lock();
            locked_veh = 1;
            was_armed = InterlockedCompareExchange(&g_shield.veh_armed, 0, 0) != 0;
            if (was_armed) {
                DWORD oldp = 0;
                if (g_shield.veh_head_page) lt_vm_protect((LPVOID)g_shield.veh_head_page, 4096, PAGE_READWRITE, &oldp);
                if (g_shield.veh_own_page1) lt_vm_protect((LPVOID)g_shield.veh_own_page1, 4096, PAGE_READWRITE, &oldp);
                if (g_shield.veh_own_page2) lt_vm_protect((LPVOID)g_shield.veh_own_page2, 4096, PAGE_READWRITE, &oldp);
            }
        }
        {
            void *expected_vt = g_shield.private_vtable_ready
                    ? (void *)&g_shield.private_vtable
                    : g_shield.live_jvmti_vtable;
            if (expected_vt && *(void **)eb != expected_vt && lt_mem_writable(eb, sizeof(void *))) {
                InterlockedExchangePointer((PVOID volatile *)eb, expected_vt);
            }
        }
        if (lt_mem_writable(eb + g_shield.layout.off_magic, 8)) {
            uint32_t *magic = (uint32_t *)(eb + g_shield.layout.off_magic);
            uint32_t *ver = (uint32_t *)(eb + g_shield.layout.off_version);
            if (*magic != LT_JVMTI_ENV_MAGIC) *magic = LT_JVMTI_ENV_MAGIC;
            if (!lt_is_jvmti_version(*ver)) *ver = JVMTI_VERSION_1_2;
        }
        if (lt_mem_writable(eb + g_shield.layout.off_is_retransformable, 1) &&
                eb[g_shield.layout.off_is_retransformable] == 0) {
            eb[g_shield.layout.off_is_retransformable] = 1;
        }
        if (g_shield.saved_caps_valid && g_shield.layout.off_caps_verified
                && lt_mem_writable(eb + g_shield.layout.off_caps, 16)) {
            uint64_t c0 = 0, c1 = 0;
            uint64_t *dst0 = (uint64_t *)(eb + g_shield.layout.off_caps);
            uint64_t *dst1 = (uint64_t *)(eb + g_shield.layout.off_caps + 8);
            memcpy(&c0, &g_shield.saved_caps, 8);
            memcpy(&c1, ((const uint8_t *)&g_shield.saved_caps) + 8, 8);
            *dst0 |= c0;
            *dst1 |= c1;
        }
        if ((g_shield.saved_cflh || g_shield.saved_nmb)
                && g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= g_shield.layout.env_size
                && lt_mem_writable(eb + g_shield.layout.off_callbacks, sizeof(jvmtiEventCallbacks))) {
            jvmtiEventCallbacks *cb = (jvmtiEventCallbacks *)(eb + g_shield.layout.off_callbacks);
            if (g_shield.saved_cflh) cb->ClassFileLoadHook = g_shield.saved_cflh;
            if (g_shield.saved_nmb) cb->NativeMethodBind = g_shield.saved_nmb;
        }
        if (g_shield.saved_event_enable_valid && g_shield.layout.off_event_enable > 0
                && lt_mem_writable(eb + g_shield.layout.off_event_enable, 8)) {
            uint64_t *ee = (uint64_t *)(eb + g_shield.layout.off_event_enable);
            *ee |= g_shield.saved_event_enable;
        }
        if (g_shield.head_slot) {
            lt_move_env_to_head(NULL, g_shield.own_ti);
        } else {
            lt_link_env_to_head(g_shield.own_ti);
        }
        if (locked_veh) {
            if (was_armed) lt_apply_veh_pages_ro();
            lt_veh_release_lock();
        }
    }
    lt_ntrace_kv_u("REPAIR_RELOCKED", "mask", (uint64_t)need_cflh_enable,
            "head_val", (uint64_t)(uintptr_t)(g_shield.head_slot && lt_mem_readable((const void *)g_shield.head_slot, sizeof(void *)) ? *g_shield.head_slot : NULL),
            "skip", (uint64_t)InterlockedCompareExchange64(&g_shield.veh_skipped_writes, 0, 0));
    if (g_shield.saved_cflh && (need_cflh_enable & (8 | 16)) != 0
            && g_shield.vm && g_shield.fn_vm_get_env && lt_get_current_jni_env() != NULL) {
        const struct jvmtiInterface_1_ *api = lt_clean_api();
        if (api && api->SetEventNotificationMode) {
            lt_push_self_scope();
            if (api->SetEventCallbacks) {
                jvmtiEventCallbacks cbs;
                jvmtiError re1;
                memset(&cbs, 0, sizeof(cbs));
                cbs.ClassFileLoadHook = g_shield.saved_cflh;
                cbs.NativeMethodBind = g_shield.saved_nmb;
                re1 = api->SetEventCallbacks(g_shield.own_ti, &cbs, sizeof(cbs));
                lt_ntrace_kv_u("REPAIR_SET_CB", "err", (uint64_t)re1, 0, 0, 0, 0);
                (void)re1;
            }
            {
                jvmtiError re2 = api->SetEventNotificationMode(g_shield.own_ti, JVMTI_ENABLE, JVMTI_EVENT_CLASS_FILE_LOAD_HOOK, NULL);
                if (g_shield.saved_nmb) {
                    api->SetEventNotificationMode(g_shield.own_ti, JVMTI_ENABLE, JVMTI_EVENT_NATIVE_METHOD_BIND, NULL);
                }
                lt_ntrace_kv_u("REPAIR_SET_NOTIFY", "err", (uint64_t)re2, 0, 0, 0, 0);
                (void)re2;
            }
            lt_pop_self_scope();
        }
    }
}

static int lt_enforce_capabilities(jvmtiEnv *ti, const jvmtiCapabilities *want_caps) {
    const struct jvmtiInterface_1_ *api = lt_clean_api();
    jvmtiCapabilities potential, req;
    jvmtiError err = JVMTI_ERROR_INTERNAL;
    if (!ti || !api) return 0;

    memset(&potential, 0, sizeof(potential));
    memset(&req, 0, sizeof(req));

    if (api->GetPotentialCapabilities) {
        lt_push_self_scope();
        api->GetPotentialCapabilities(ti, &potential);
        lt_pop_self_scope();
    }

    if (want_caps) {
        if (potential.can_retransform_classes) {
            req.can_retransform_classes = want_caps->can_retransform_classes ? 1 : 0;
            req.can_retransform_any_class = (want_caps->can_retransform_any_class && potential.can_retransform_any_class) ? 1 : 0;
            req.can_generate_all_class_hook_events = (want_caps->can_generate_all_class_hook_events && potential.can_generate_all_class_hook_events) ? 1 : 0;
            req.can_redefine_classes = (want_caps->can_redefine_classes && potential.can_redefine_classes) ? 1 : 0;
            req.can_redefine_any_class = (want_caps->can_redefine_any_class && potential.can_redefine_any_class) ? 1 : 0;
            req.can_tag_objects = (want_caps->can_tag_objects && potential.can_tag_objects) ? 1 : 0;
            req.can_get_bytecodes = (want_caps->can_get_bytecodes && potential.can_get_bytecodes) ? 1 : 0;
        } else {
            req.can_retransform_classes = 1;
            req.can_redefine_classes = 1;
            req.can_tag_objects = 1;
            req.can_get_bytecodes = 1;
        }
    } else {
        req.can_retransform_classes = 1;
        req.can_redefine_classes = 1;
        req.can_tag_objects = 1;
        req.can_get_bytecodes = 1;
    }

    if (api->AddCapabilities) {
        lt_push_self_scope();
        err = api->AddCapabilities(ti, &req);
        lt_pop_self_scope();
        if (err == JVMTI_ERROR_NONE) {
            lt_discover_env_layout(ti, &req, 0);
        }
    }

    if (err != JVMTI_ERROR_NONE || !lt_verify_caps_active(ti, api, &req)) {
        if (g_shield.disk_jvm.mapped && g_shield.true_vtable_ready && g_shield.true_vtable.AddCapabilities) {
            lt_heal_direct_callees_from_disk(&g_shield.disk_jvm, (void *)g_shield.true_vtable.AddCapabilities, 4);
            if (api->AddCapabilities) {
                lt_push_self_scope();
                err = api->AddCapabilities(ti, &req);
                lt_pop_self_scope();
                if (err == JVMTI_ERROR_NONE) {
                    lt_discover_env_layout(ti, &req, 0);
                }
            }
        }
    }

    if (err != JVMTI_ERROR_NONE || !lt_verify_caps_active(ti, api, &req)) {
        uint8_t *eb = (uint8_t *)ti;
        if (g_shield.layout.off_caps_verified && lt_mem_writable(eb + g_shield.layout.off_caps, 16)) {
            uint64_t c0 = 0, c1 = 0;
            memcpy(&c0, &req, 8);
            memcpy(&c1, ((const uint8_t *)&req) + 8, 8);
            *(uint64_t *)(eb + g_shield.layout.off_caps) |= c0;
            *(uint64_t *)(eb + g_shield.layout.off_caps + 8) |= c1;
            if (lt_mem_writable(eb + g_shield.layout.off_is_retransformable, 1)) {
                eb[g_shield.layout.off_is_retransformable] = 1;
            }
            err = JVMTI_ERROR_NONE;
        }
    }

    g_shield.saved_caps = req;
    g_shield.saved_caps_valid = 1;
    lt_discover_env_layout(ti, &req, 0);
    return err == JVMTI_ERROR_NONE;
}

static jvmtiEnv *lt_relocate_own_ti_to_page(jvmtiEnv *orig, const jvmtiCapabilities *want_caps) {
    size_t esz, copy_sz, off;
    uintptr_t d0;
    uint8_t *page;
    jvmtiEnv *old_next = NULL;
    if (!orig || !g_shield.layout.valid) return NULL;
    if (lt_is_dedicated_private_page(orig)) return orig;
    esz = g_shield.layout.env_size;
    if (esz < 0x100u || esz > 2048u) return NULL;
    copy_sz = (esz < 0x240u && lt_mem_readable(orig, 0x240u)) ? 0x240u : esz;
    if (!lt_mem_readable(orig, copy_sz)) return NULL;
    page = (uint8_t *)lt_vm_alloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!page) return NULL;
    d0 = (uintptr_t)orig;
    memcpy(page, orig, copy_sz);
    for (off = 8u; off + sizeof(uintptr_t) <= copy_sz; off += sizeof(uintptr_t)) {
        uintptr_t v = *(const uintptr_t *)(page + off);
        if (v >= d0 && v < d0 + copy_sz) {
            *(uintptr_t *)(page + off) = (uintptr_t)page + (v - d0);
        }
    }
    if (g_shield.private_vtable_ready) {
        *(void **)(page + 0) = (void *)&g_shield.private_vtable;
    }
    old_next = *(jvmtiEnv *const *)((const uint8_t *)orig + g_shield.layout.off_next);
    if (!g_shield.head_slot) {
        g_shield.head_slot = lt_find_head_slot_via_chain(orig);
    }
    if (!g_shield.head_slot) {
        lt_vm_free(page, 0, MEM_RELEASE);
        return NULL;
    }
    if (!lt_move_env_to_head(orig, (jvmtiEnv *)page)) {
        lt_vm_free(page, 0, MEM_RELEASE);
        return NULL;
    }
    if (!lt_probe_live_env((jvmtiEnv *)page, lt_clean_api())
            || (want_caps && !lt_verify_caps_active((jvmtiEnv *)page, lt_clean_api(), want_caps))) {
        if (g_shield.head_slot) {
            *(jvmtiEnv **)((uint8_t *)orig + g_shield.layout.off_next) = old_next;
            lt_move_env_to_head((jvmtiEnv *)page, orig);
        }

        InterlockedExchangePointer((PVOID volatile *)page, (PVOID)&g_shield.denied_vtable);
        if (g_shield.layout.off_callbacks + sizeof(jvmtiEventCallbacks) <= copy_sz) {
            memset(page + g_shield.layout.off_callbacks, 0, sizeof(jvmtiEventCallbacks));
        }
        return NULL;
    }
    g_shield.own_ti_relocated = 1;
    return (jvmtiEnv *)page;
}

static int lt_acquire_jvmti_resilient(lt_vm_t *vm, jvmtiEnv **out_ti, const jvmtiCapabilities *want_caps) {
    int has_disk = g_shield.disk_jvm.mapped != NULL;
    lt_vm_t *eff_vm = vm;
    void *pristine_get_env = NULL;
    void *deep_get = NULL;
    void *cloned_deep = NULL;
    void *cloned_ge = NULL;
    lt_i32 (LT_CALL *eff_get_env)(lt_vm_t *, void **, lt_i32) = NULL;
    jvmtiEnv *got_ti = NULL;
    const char *stage = "stage1-cloned-getenv";
    int synthesized = 0;
    lt_i32 st;

    if (!out_ti) return 0;

    if (has_disk && (!eff_vm || !lt_mem_readable(eff_vm, sizeof(void *)) || !lt_in_jvm_ptr(&g_shield.disk_jvm, (const void *)(*eff_vm)))) {
        lt_vm_t *real_vm = lt_find_real_main_vm(&g_shield.disk_jvm);
        if (real_vm) {
            eff_vm = real_vm;
            g_shield.vm = real_vm;
        }
    }
    if (!eff_vm) return 0;

    pristine_get_env = has_disk ? lt_find_true_vm_get_env(&g_shield.disk_jvm, eff_vm)
                                : ((lt_mem_readable(eff_vm, sizeof(void *)) && *eff_vm
                                    && lt_mem_readable(*eff_vm, sizeof(struct lt_vm_table_)))
                                    ? (void *)(*eff_vm)->GetEnv : NULL);
    g_shield.fn_vm_get_env = pristine_get_env;

    if (has_disk && !g_shield.true_vtable_ready) {
        if (lt_find_true_jvmti_vtable(&g_shield.disk_jvm, NULL, &g_shield.true_vtable, &g_shield.live_jvmti_vtable)) {
            g_shield.true_vtable_ready = 1;
        }
    }

    if (has_disk && pristine_get_env) {
        deep_get = lt_find_get_jvmti_interface(&g_shield.disk_jvm, pristine_get_env);
        g_shield.fn_get_jvmti_interface = deep_get;
        if (!g_shield.clean_get_env) {
            void *create_fn = NULL;
            void *cloned_create = NULL;
            if (deep_get && g_shield.true_vtable_ready) {
                uintptr_t sh_ge[64];
                size_t n_sh_ge = lt_collect_shared_wrapper_helpers(&g_shield.disk_jvm, &g_shield.true_vtable, sh_ge, 64);
                create_fn = lt_find_create_a_jvmti(&g_shield.disk_jvm, deep_get, sh_ge, n_sh_ge);
                if (create_fn && lt_in_jvm_ptr(&g_shield.disk_jvm, create_fn)) {
                    cloned_create = lt_clone_fn_multi(&g_shield.disk_jvm, create_fn, 1, NULL, 0);
                }
            }
            cloned_deep = deep_get
                    ? (cloned_create
                            ? lt_clone_fn_redirect(&g_shield.disk_jvm, deep_get, create_fn, cloned_create)
                            : lt_clone_fn(&g_shield.disk_jvm, deep_get))
                    : NULL;
            cloned_ge = lt_clone_fn_redirect(&g_shield.disk_jvm, pristine_get_env, deep_get, cloned_deep);
            if (cloned_ge) {
                g_shield.clean_get_env = (lt_i32 (LT_CALL *)(lt_vm_t *, void **, lt_i32))cloned_ge;
            }
        }
    }

    eff_get_env = g_shield.clean_get_env ? g_shield.clean_get_env
                                         : (lt_i32 (LT_CALL *)(lt_vm_t *, void **, lt_i32))pristine_get_env;


    if (eff_get_env) {
        lt_push_self_scope();
        st = eff_get_env(eff_vm, (void **)&got_ti, JVMTI_VERSION_1_2);
        lt_pop_self_scope();
        if (st == LT_VM_OK && (!has_disk || lt_is_valid_real_env(&g_shield.disk_jvm, got_ti))) {
            lt_init_private_vtable(got_ti);
            if (!lt_probe_live_env(got_ti, lt_clean_api())) {
                got_ti = NULL;
            }
        } else {
            got_ti = NULL;
        }
    }


    if (!got_ti && has_disk && deep_get && eff_get_env) {
        lt_heal_direct_callees_from_disk(&g_shield.disk_jvm, deep_get, 6);
        stage = "stage2-healed-create";
        lt_push_self_scope();
        st = eff_get_env(eff_vm, (void **)&got_ti, JVMTI_VERSION_1_2);
        lt_pop_self_scope();
        if (st == LT_VM_OK && lt_is_valid_real_env(&g_shield.disk_jvm, got_ti)) {
            lt_init_private_vtable(got_ti);
            if (!lt_probe_live_env(got_ti, lt_clean_api())) {
                got_ti = NULL;
            }
        } else {
            got_ti = NULL;
        }
    }

    if (got_ti) {
        jvmtiEnv *volatile *chain_head;
        lt_discover_env_layout(got_ti, NULL, 1);
        chain_head = lt_find_head_slot_via_chain(got_ti);
        if (chain_head) {
            g_shield.head_slot = chain_head;
        } else if (has_disk) {
            jvmtiEnv *volatile *donor_head = NULL;
            if (lt_find_donor_env_in_data(&g_shield.disk_jvm, &donor_head) && donor_head) {
                g_shield.head_slot = donor_head;
                lt_link_env_to_head(got_ti);
            }
        }
    }


    if (!got_ti && has_disk) {
        jvmtiEnv *volatile *head_slot = NULL;
        jvmtiEnv *donor = lt_find_donor_env_in_data(&g_shield.disk_jvm, &head_slot);
        void *vtable_ptr = NULL;
        if (donor) {
            lt_init_private_vtable(donor);
            if (lt_probe_live_env(donor, lt_clean_api())) {
                vtable_ptr = *(void *const *)donor;
                lt_discover_env_layout(donor, NULL, 0);
            } else {
                donor = NULL;
            }
        }
        if (!vtable_ptr) {
            if (lt_find_true_jvmti_vtable(&g_shield.disk_jvm, NULL, &g_shield.true_vtable, &vtable_ptr)) {
                g_shield.true_vtable_ready = 1;
                g_shield.live_jvmti_vtable = vtable_ptr;
                g_shield.layout.env_size = 0x1b0;
                g_shield.layout.off_magic = 8;
                g_shield.layout.off_version = 12;
                g_shield.layout.off_next = 0x10;
                g_shield.layout.off_is_retransformable = 0x18;
                g_shield.layout.off_callbacks = 0x28;
                g_shield.layout.off_event_enable = 0x160;
                g_shield.layout.off_caps = 0x178;
                g_shield.layout.valid = 1;
            }
        }
        if (vtable_ptr) {
            size_t esz = g_shield.layout.env_size ? g_shield.layout.env_size : 0x1b0;
            uint8_t *synth = (esz <= 4096u)
                    ? (uint8_t *)lt_vm_alloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)
                    : NULL;
            if (synth) {
                if (donor) {
                    size_t off;
                    uintptr_t d0 = (uintptr_t)donor;
                    memcpy(synth, donor, esz);
                    for (off = 8; off + sizeof(uintptr_t) <= esz; off += sizeof(uintptr_t)) {
                        uintptr_t v = *(const uintptr_t *)(synth + off);
                        if (v >= d0 && v < d0 + esz) {
                            *(uintptr_t *)(synth + off) = (uintptr_t)synth + (v - d0);
                        }
                    }
                }
                *(void **)(synth + 0) = vtable_ptr;
                *(uint32_t *)(synth + g_shield.layout.off_magic) = LT_JVMTI_ENV_MAGIC;
                *(uint32_t *)(synth + g_shield.layout.off_version) = JVMTI_VERSION_1_2;
                *(void **)(synth + g_shield.layout.off_next) = NULL;
                synth[g_shield.layout.off_is_retransformable] = 1;
                memset(synth + g_shield.layout.off_callbacks, 0, sizeof(jvmtiEventCallbacks));
                memset(synth + g_shield.layout.off_event_enable, 0, 24);
                memset(synth + g_shield.layout.off_caps, 0, 16);
                if (want_caps) memcpy(synth + g_shield.layout.off_caps, want_caps, sizeof(*want_caps));
                lt_init_private_vtable((jvmtiEnv *)synth);
                if (lt_probe_live_env((jvmtiEnv *)synth, lt_clean_api())) {
                    lt_discover_env_layout((jvmtiEnv *)synth, NULL, 1);
                    if (head_slot) {
                        g_shield.head_slot = head_slot;
                        lt_link_env_to_head((jvmtiEnv *)synth);
                    }
                    got_ti = (jvmtiEnv *)synth;
                    synthesized = 1;
                    stage = donor ? "stage4-synthesized-donor" : "stage4-synthesized-disk-vtable";
                } else {
                    lt_vm_free(synth, 0, MEM_RELEASE);
                }
            }
        }
    }

    if (!got_ti) return 0;


    lt_init_private_vtable(got_ti);
    if (g_shield.private_vtable_ready && lt_mem_writable(got_ti, sizeof(void *))) {
        InterlockedExchangePointer((PVOID volatile *)got_ti, (PVOID)&g_shield.private_vtable);
    }
    g_shield.own_ti = got_ti;
    *out_ti = got_ti;
    g_shield.acquire_stage = stage;

    if (want_caps) {
        if (!synthesized) {
            lt_enforce_capabilities(got_ti, want_caps);
        } else {
            g_shield.saved_caps = *want_caps;
            g_shield.saved_caps_valid = 1;
            lt_discover_env_layout(got_ti, want_caps, 0);
        }
    }
    if (!synthesized) {
        const jvmtiCapabilities *reloc_caps = g_shield.saved_caps_valid ? &g_shield.saved_caps : want_caps;
        jvmtiEnv *reloc = lt_relocate_own_ti_to_page(got_ti, reloc_caps);
        if (reloc && reloc != got_ti) {
            got_ti = reloc;
            g_shield.own_ti = reloc;
            *out_ti = reloc;
        }
    }
    return 1;
}

#include "ks_jvmti_ext.h"
#include "lt_100billion_gate.h"

typedef LONG (NTAPI *lt_nt_set_timer_res_fn)(ULONG, BOOLEAN, PULONG);
typedef LONG (NTAPI *lt_nt_delay_exec_fn)(BOOLEAN, PLARGE_INTEGER);

static DWORD WINAPI lt_watchdog_loop(LPVOID arg) {
    int resumeTick = 0;
    int hotBurst = 0;
    LONG64 prevHealedHooks = InterlockedCompareExchange64(&g_tguard.healed_hooks, 0, 0);
    LONG64 prevVehSkips = InterlockedCompareExchange64(&g_shield.veh_skipped_writes, 0, 0);
    HMODULE hNt = GetModuleHandleW(L"ntdll.dll");
    lt_nt_set_timer_res_fn pSetRes = hNt ? (lt_nt_set_timer_res_fn)lt_pe_get_export(hNt, "NtSetTimerResolution") : NULL;
    lt_nt_delay_exec_fn pDelay = hNt ? (lt_nt_delay_exec_fn)lt_pe_get_export(hNt, "NtDelayExecution") : NULL;
    ULONG curRes = 0;
    LARGE_INTEGER shortDelay;
    shortDelay.QuadPart = -1000LL;
    (void)arg;
    lt_protect_tid(GetCurrentThreadId());
    if (pSetRes) {
        pSetRes(5000u, TRUE, &curRes);
    }
    lt_ntrace_kv_u("WATCHDOG_START", "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti,
            "head_slot", (uint64_t)(uintptr_t)g_shield.head_slot,
            "armed", (uint64_t)g_shield.veh_armed);
    for (;;) {
        int relinked = 0;
        int tick = ++resumeTick;
        if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC) {
            if (g_tg_ro_anchor.s.shield_own_ti && g_shield.own_ti != (jvmtiEnv *)g_tg_ro_anchor.s.shield_own_ti) {
                g_shield.own_ti = (jvmtiEnv *)g_tg_ro_anchor.s.shield_own_ti;
            }
            if (g_tg_ro_anchor.s.shield_head_slot && (void *)g_shield.head_slot != g_tg_ro_anchor.s.shield_head_slot) {
                g_shield.head_slot = (jvmtiEnv *volatile *)g_tg_ro_anchor.s.shield_head_slot;
            }
            if (g_tg_ro_anchor.s.shield_veh_head_page && g_shield.veh_head_page != g_tg_ro_anchor.s.shield_veh_head_page) {
                g_shield.veh_head_page = g_tg_ro_anchor.s.shield_veh_head_page;
            }
            if (g_tg_ro_anchor.s.shield_veh_own_page1 && g_shield.veh_own_page1 != g_tg_ro_anchor.s.shield_veh_own_page1) {
                g_shield.veh_own_page1 = g_tg_ro_anchor.s.shield_veh_own_page1;
            }
            if (g_tg_ro_anchor.s.shield_veh_own_page2 && g_shield.veh_own_page2 != g_tg_ro_anchor.s.shield_veh_own_page2) {
                g_shield.veh_own_page2 = g_tg_ro_anchor.s.shield_veh_own_page2;
            }
            if (g_tg_ro_anchor.s.shield_self_base
                    && (g_shield.self_base != g_tg_ro_anchor.s.shield_self_base
                        || g_shield.self_size != g_tg_ro_anchor.s.shield_self_size)) {
                g_shield.self_base = g_tg_ro_anchor.s.shield_self_base;
                g_shield.self_size = g_tg_ro_anchor.s.shield_self_size;
            }
            if (g_tg_ro_anchor.s.shield_veh_armed && InterlockedCompareExchange(&g_shield.veh_armed, 0, 0) == 0) {
                InterlockedExchange(&g_shield.veh_armed, 1);
            }
            if (g_tg_ro_anchor.s.shield_saved_cflh && (void *)g_shield.saved_cflh != g_tg_ro_anchor.s.shield_saved_cflh) {
                g_shield.saved_cflh = (jvmtiEventClassFileLoadHook)g_tg_ro_anchor.s.shield_saved_cflh;
            } else if (!g_tg_ro_anchor.s.shield_saved_cflh && g_shield.saved_cflh) {
                lt_tguard_seal_shield_extras((void *)g_shield.saved_cflh, NULL);
            }
            if (g_tg_ro_anchor.s.shield_ro_vtables) {
                typedef struct {
                    uint64_t magic;
                    struct jvmtiInterface_1_ priv;
                    struct jvmtiInterface_1_ raw;
                } lt_ro_vt_t;
                const lt_ro_vt_t *rv = (const lt_ro_vt_t *)g_tg_ro_anchor.s.shield_ro_vtables;
                if (rv->magic == 0x4C54565441424C31ULL) {
                    if (memcmp(&g_shield.private_vtable, &rv->priv, sizeof(struct jvmtiInterface_1_)) != 0) {
                        memcpy(&g_shield.private_vtable, &rv->priv, sizeof(struct jvmtiInterface_1_));
                    }
                    if (memcmp(&g_shield.raw_private_vtable, &rv->raw, sizeof(struct jvmtiInterface_1_)) != 0) {
                        memcpy(&g_shield.raw_private_vtable, &rv->raw, sizeof(struct jvmtiInterface_1_));
                    }
                    g_shield.private_vtable_ready = 1;
                }
            }
        }
        LONG64 curHealedHooks = InterlockedCompareExchange64(&g_tguard.healed_hooks, 0, 0);
        LONG64 curVehSkips = InterlockedCompareExchange64(&g_shield.veh_skipped_writes, 0, 0);
        int externalAlert = (curHealedHooks > prevHealedHooks) || (curVehSkips > prevVehSkips);
        if (externalAlert) {
            prevHealedHooks = curHealedHooks;
            prevVehSkips = curVehSkips;
            hotBurst = 64;
        }
        if (hotBurst > 0 || (tick & 7) == 0) {
            int doProtCheck = ((tick & 31) == 0 || externalAlert || hotBurst > 0);
            UINT mh_healed = MH_VerifyAndHealEx(doProtCheck ? TRUE : FALSE);
            UINT range_healed = lt_verify_extra_protected_ranges()
                    + lt_verify_and_reblind_hotspot_sa()
                    + lt_verify_and_heal_watched_jvm_callees();
            UINT text_healed = ((tick & 31) == 0 || externalAlert || mh_healed > 0 || range_healed > 0)
                    ? (lt_verify_and_heal_self_text() + lt_verify_and_heal_exec_slab()) : 0u;
            ks_watchdog_tick_ext((uint64_t)tick, doProtCheck);
            if ((tick & 31) == 0) {
                lt_scrub_thread_dr();
                lt_patrol_rogue_threads();
            }
            if (mh_healed > 0 || range_healed > 0 || text_healed > 0 || externalAlert) {
                if (mh_healed > 0 || range_healed > 0 || text_healed > 0) {
                    prevHealedHooks = InterlockedExchangeAdd64(&g_tguard.healed_hooks, (LONG64)(mh_healed + range_healed + text_healed))
                            + (LONG64)(mh_healed + range_healed + text_healed);
                    lt_ntrace_kv_u("WATCHDOG_HEALED", "tick", (uint64_t)tick, "mh", (uint64_t)mh_healed, "rng", (uint64_t)(range_healed + text_healed));
                }
                hotBurst = 64;

                lt_scan_codecache_syscalls(1);
            }
        }
        if (g_shield.own_ti) {
            if (!InterlockedCompareExchange(&g_shield.veh_armed, 0, 0)
                    && InterlockedCompareExchange(&g_shield.initialized, 0, 0)) {
                lt_arm_own_env_veh();
            }
            lt_fast_heal_own_ti(g_shield.own_ti);
            relinked = !lt_env_is_linked_ro(g_shield.own_ti);
        }
        lt_repair_own_env();
        if (relinked) {
            hotBurst = 64;
        }
        if ((tick & 15) == 0) {
            lt_resume_all_protected_tids();
        }
        if ((tick & 63) == 0) {
            lt_ntrace_kv_u("WATCHDOG_HB", "tick", (uint64_t)tick,
                    "armed", (uint64_t)g_shield.veh_armed,
                    "skip", (uint64_t)InterlockedCompareExchange64(&g_shield.veh_skipped_writes, 0, 0));
            lt_scan_codecache_syscalls(0);
            lt_caocao_runtime_patrol();
            lt_100billion_check_deferred_dlls();
        }
        if (InterlockedCompareExchange(&g_shield.all_return_active, 0, 0)) {
            lt_sweep_foreign_jvmti_envs_if_all_return();
            if ((tick & 7) == 0) {
                lt_dll_unhook_verify_and_heal(1);
            }
            Sleep(5);
        } else {
            lt_wrap_all_foreign_cflh();
            if (hotBurst > 0) {
                hotBurst--;
                SwitchToThread();
            } else if (pDelay) {
                pDelay(FALSE, &shortDelay);
            } else {
                Sleep(1);
            }
        }
    }
    return 0;
}

static DWORD WINAPI lt_watchdog_shard_loop(LPVOID arg) {
    UINT shardId = (UINT)(uintptr_t)arg;
    UINT tick = shardId;
    lt_protect_tid(GetCurrentThreadId());
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    InterlockedIncrement(&g_shield.watchdog_shards_alive);
    for (;;) {
        tick++;

        BOOL checkPages = ((tick & 7u) == 0u) ? TRUE : FALSE;
        (void)MH_VerifyAndHealShard(shardId, 4u, checkPages);
        if ((tick & 15u) == (shardId & 15u)) {
            lt_resume_all_protected_tids();
        }
        if (shardId == 0u && (tick & 31u) == 0u) {
            lt_100billion_check_deferred_dlls();
        }
        if (shardId == 1u && (tick & 63u) == 0u) {
            if (g_shield.own_ti) lt_fast_heal_own_ti(g_shield.own_ti);
        }
        Sleep(4);
    }
    return 0;
}

static int lt_install_hook(void *target, void *detour, void **orig_out) {
    void *orig = NULL;
    MH_STATUS st;
    if (!target || !detour || !orig_out) return 0;
    lt_enter_own();
    st = MH_CreateHook(target, detour, &orig);
    if (st != MH_OK && st != MH_ERROR_ALREADY_CREATED) {
        lt_leave_own();
        return 0;
    }
    if (orig) *orig_out = orig;
    if (!*orig_out) {
        lt_leave_own();
        return 0;
    }
    st = MH_EnableHook(target);
    lt_leave_own();
    return st == MH_OK || st == MH_ERROR_ENABLED;
}

static void lt_install_shield(lt_vm_t *vm, jvmtiEnv **out_ti) {
    int disk_ok;
    void *true_get_env;
    MH_STATUS mh;
    uintptr_t shared_helpers[64];
    size_t n_shared = 0;

    if (InterlockedCompareExchange(&g_shield.cs_ready, 1, 0) == 0) {
        InitializeCriticalSection(&g_shield.init_cs);
        InterlockedExchange(&g_shield.cs_ready, 2);
    } else {
        while (InterlockedCompareExchange(&g_shield.cs_ready, 0, 0) != 2) Sleep(1);
    }

    EnterCriticalSection(&g_shield.init_cs);
    if (InterlockedCompareExchange(&g_shield.initialized, 0, 0)) {
        if (out_ti && !*out_ti && g_shield.own_ti) *out_ti = g_shield.own_ti;
        LeaveCriticalSection(&g_shield.init_cs);
        return;
    }

    if (g_shield.tls_self_slot == TLS_OUT_OF_INDEXES) {
        g_shield.tls_self_slot = TlsAlloc();
    }
    if (g_shield.tls_jplis_slot == TLS_OUT_OF_INDEXES) {
        g_shield.tls_jplis_slot = TlsAlloc();
    }
    if (vm) {
        g_shield.vm = vm;
    } else {
        vm = g_shield.vm;
    }
    lt_init_denied_vtable();

    disk_ok = lt_load_disk_jvm_image(&g_shield.disk_jvm);
    if (!g_shield.vm && disk_ok) {
        g_shield.vm = lt_find_real_main_vm(&g_shield.disk_jvm);
        vm = g_shield.vm;
    }

    if (out_ti && !*out_ti) {
        jvmtiCapabilities want_caps;
        memset(&want_caps, 0, sizeof(want_caps));
        want_caps.can_retransform_classes = 1;
        want_caps.can_retransform_any_class = 1;
        want_caps.can_generate_all_class_hook_events = 1;
        want_caps.can_redefine_classes = 1;
        want_caps.can_redefine_any_class = 1;
        want_caps.can_tag_objects = 1;
        want_caps.can_get_bytecodes = 1;
        want_caps.can_generate_native_method_bind_events = 1;
        lt_acquire_jvmti_resilient(vm, out_ti, &want_caps);
    } else if (out_ti && *out_ti) {
        g_shield.own_ti = *out_ti;
        lt_init_private_vtable(g_shield.own_ti);
        lt_discover_env_layout(g_shield.own_ti, NULL, 0);
        if (!g_shield.head_slot) {
            g_shield.head_slot = lt_find_head_slot_via_chain(g_shield.own_ti);
        }
    }
    lt_init_decoy_env_mem();

    true_get_env = g_shield.fn_vm_get_env
        ? g_shield.fn_vm_get_env
        : ((disk_ok && g_shield.vm) ? lt_find_true_vm_get_env(&g_shield.disk_jvm, g_shield.vm)
                                    : ((g_shield.vm && lt_mem_readable(g_shield.vm, sizeof(void *)) && *g_shield.vm
                                        && lt_mem_readable(*g_shield.vm, sizeof(struct lt_vm_table_)))
                                        ? (void *)(*g_shield.vm)->GetEnv : NULL));
    g_shield.fn_vm_get_env = true_get_env;

    if (!g_shield.private_vtable_ready) {
        lt_init_private_vtable(g_shield.own_ti);
    }
    if (g_shield.private_vtable_ready && g_shield.own_ti && lt_mem_writable(g_shield.own_ti, sizeof(void *))) {
        InterlockedExchangePointer((PVOID volatile *)g_shield.own_ti, (PVOID)&g_shield.private_vtable);
    }
    if (disk_ok) {
        lt_clone_jvm_define_exports(&g_shield.disk_jvm);
    }
    lt_seal_slab_ro();

    if (g_shield.own_ti) {
        if (!g_shield.head_slot) {
            g_shield.head_slot = lt_find_head_slot_via_chain(g_shield.own_ti);
        }
        lt_wrap_all_foreign_cflh();
        lt_arm_own_env_veh();
    }

    mh = MH_Initialize();
    if (mh != MH_OK && mh != MH_ERROR_ALREADY_INITIALIZED) {
        LeaveCriticalSection(&g_shield.init_cs);
        return;
    }

    lt_install_thread_guard();

    if (disk_ok && g_shield.true_vtable_ready) {
        n_shared = lt_collect_shared_wrapper_helpers(&g_shield.disk_jvm, &g_shield.true_vtable, shared_helpers, 64);
        g_shield.fn_get_jvmti_interface = lt_find_get_jvmti_interface(&g_shield.disk_jvm, true_get_env);
        if (g_shield.fn_get_jvmti_interface) {
            g_shield.fn_create_a_jvmti = lt_find_create_a_jvmti(&g_shield.disk_jvm, g_shield.fn_get_jvmti_interface,
                                                                shared_helpers, n_shared);
        }
    }


    memset(&g_lt_proxy_vm_vtbl, 0, sizeof(g_lt_proxy_vm_vtbl));
    g_lt_proxy_vm_vtbl.DestroyVM = lt_proxy_vm_destroy;
    g_lt_proxy_vm_vtbl.AttachThread = lt_proxy_vm_attach;
    g_lt_proxy_vm_vtbl.DetachThread = lt_proxy_vm_detach;
    g_lt_proxy_vm_vtbl.GetEnv = lt_proxy_vm_get_env;
    g_lt_proxy_vm_vtbl.AttachDaemon = lt_proxy_vm_attach_daemon;
    g_lt_proxy_vm_obj = &g_lt_proxy_vm_vtbl;

    if (lt_install_hook(g_shield.fn_vm_get_env, (void *)lt_hook_vm_get_env, (void **)&g_shield.orig_vm_get_env)) g_shield.hooked_core++;
    if (lt_install_hook(g_shield.fn_get_jvmti_interface, (void *)lt_hook_get_jvmti_interface, (void **)&g_shield.orig_get_jvmti_interface)) g_shield.hooked_core++;
    if (lt_install_hook(g_shield.fn_create_a_jvmti, (void *)lt_hook_create_a_jvmti, (void **)&g_shield.orig_create_a_jvmti)) g_shield.hooked_core++;
    if (g_shield.vm && lt_mem_readable(g_shield.vm, sizeof(void *)) && *g_shield.vm) {
        struct lt_vm_table_ clean_vm;
        int have_vm = disk_ok && lt_read_clean(&g_shield.disk_jvm, (uintptr_t)(*g_shield.vm), &clean_vm, sizeof(clean_vm));
        const struct lt_vm_table_ *vmvt = have_vm ? &clean_vm : *g_shield.vm;
        if (vmvt->DestroyVM && lt_install_hook((void *)vmvt->DestroyVM, (void *)lt_hook_vm_destroy, (void **)&g_shield.orig_vm_destroy)) {
            g_shield.hooked_jni++;
        }
        void *jenv = lt_get_current_jni_env();
        if (jenv && lt_mem_readable(jenv, sizeof(void *)) && *(void **)jenv) {
            struct lt_rt_table_ clean_rt;
            const struct lt_rt_table_ *live_rt = *(const struct lt_rt_table_ *const *)jenv;
            int have_rt = disk_ok && lt_read_clean(&g_shield.disk_jvm, (uintptr_t)live_rt, &clean_rt, sizeof(clean_rt));
            const struct lt_rt_table_ *rt = have_rt ? &clean_rt : live_rt;
            if (rt->GetJavaVM && lt_install_hook((void *)rt->GetJavaVM, (void *)lt_hook_jni_get_java_vm, (void **)&g_shield.orig_jni_get_java_vm)) g_shield.hooked_jni++;
            if (rt->FatalError && lt_install_hook((void *)rt->FatalError, (void *)lt_hook_jni_fatal_error, (void **)&g_shield.orig_jni_fatal_error)) g_shield.hooked_jni++;
            if (rt->DefineClass && lt_install_hook((void *)rt->DefineClass, (void *)lt_hook_jni_define_class, (void **)&g_shield.orig_jni_define_class)) g_shield.hooked_jni++;
            if (rt->RegisterNatives && lt_install_hook((void *)rt->RegisterNatives, (void *)lt_hook_jni_register_natives, (void **)&g_shield.orig_jni_register_natives)) g_shield.hooked_jni++;
            if (rt->UnregisterNatives && lt_install_hook((void *)rt->UnregisterNatives, (void *)lt_hook_jni_unregister_natives, (void **)&g_shield.orig_jni_unregister_natives)) g_shield.hooked_jni++;
            if (rt->NewDirectByteBuffer && lt_install_hook((void *)rt->NewDirectByteBuffer, (void *)lt_hook_jni_new_direct_bb, (void **)&g_shield.orig_jni_new_direct_bb)) g_shield.hooked_jni++;
            if (rt->SetStaticObjectField && lt_install_hook((void *)rt->SetStaticObjectField, (void *)lt_hook_jni_set_static_obj, (void **)&g_shield.orig_jni_set_static_obj)) g_shield.hooked_jni++;
            if (rt->SetStaticBooleanField && lt_install_hook((void *)rt->SetStaticBooleanField, (void *)lt_hook_jni_set_static_bool, (void **)&g_shield.orig_jni_set_static_bool)) g_shield.hooked_jni++;
            if (rt->SetStaticIntField && lt_install_hook((void *)rt->SetStaticIntField, (void *)lt_hook_jni_set_static_int, (void **)&g_shield.orig_jni_set_static_int)) g_shield.hooked_jni++;
            if (rt->SetStaticLongField && lt_install_hook((void *)rt->SetStaticLongField, (void *)lt_hook_jni_set_static_long, (void **)&g_shield.orig_jni_set_static_long)) g_shield.hooked_jni++;
            if (rt->SetObjectField && lt_install_hook((void *)rt->SetObjectField, (void *)lt_hook_jni_set_obj, (void **)&g_shield.orig_jni_set_obj)) g_shield.hooked_jni++;
            if (rt->SetLongField && lt_install_hook((void *)rt->SetLongField, (void *)lt_hook_jni_set_long, (void **)&g_shield.orig_jni_set_long)) g_shield.hooked_jni++;
        }
    }
    if (g_tguard.mod_jvm) {
        void *p;
        p = disk_ok ? (void *)lt_disk_export_addr(&g_shield.disk_jvm, "JNI_GetCreatedJavaVMs") : NULL;
        if (!p) p = lt_pe_get_export(g_tguard.mod_jvm, "JNI_GetCreatedJavaVMs");
        if (lt_install_hook(p, (void *)lt_hook_jni_get_created_vms, (void **)&g_shield.orig_jni_get_created_vms)) g_shield.hooked_jni++;

        p = disk_ok ? (void *)lt_disk_export_addr(&g_shield.disk_jvm, "JVM_DefineClass") : NULL;
        if (!p) p = lt_pe_get_export(g_tguard.mod_jvm, "JVM_DefineClass");
        if (lt_install_hook(p, (void *)lt_hook_jvm_define_class, (void **)&g_shield.orig_jvm_define_class)) g_shield.hooked_jni++;

        p = disk_ok ? (void *)lt_disk_export_addr(&g_shield.disk_jvm, "JVM_DefineClassWithSource") : NULL;
        if (!p) p = lt_pe_get_export(g_tguard.mod_jvm, "JVM_DefineClassWithSource");
        if (lt_install_hook(p, (void *)lt_hook_jvm_define_class_src, (void **)&g_shield.orig_jvm_define_class_src)) g_shield.hooked_jni++;

        p = disk_ok ? (void *)lt_disk_export_addr(&g_shield.disk_jvm, "JVM_DefineClassWithSourceCond") : NULL;
        if (!p) p = lt_pe_get_export(g_tguard.mod_jvm, "JVM_DefineClassWithSourceCond");
        if (lt_install_hook(p, (void *)lt_hook_jvm_define_class_cond, (void **)&g_shield.orig_jvm_define_class_cond)) g_shield.hooked_jni++;

        p = disk_ok ? (void *)lt_disk_export_addr(&g_shield.disk_jvm, "JVM_LookupDefineClass") : NULL;
        if (!p) p = lt_pe_get_export(g_tguard.mod_jvm, "JVM_LookupDefineClass");
        if (lt_install_hook(p, (void *)lt_hook_jvm_lookup_define_class, (void **)&g_shield.orig_jvm_lookup_define_class)) g_shield.hooked_jni++;
    }
    if (g_tguard.mod_java) {
        void *pDef0 = lt_pe_get_export(g_tguard.mod_java, "Java_java_lang_ClassLoader_defineClass0");
        if (lt_install_hook(pDef0, (void *)lt_hook_java_define_class0, (void **)&g_shield.orig_java_define_class0)) g_shield.hooked_jni++;
    }

    if (g_shield.true_vtable_ready) {
        struct jvmtiInterface_1_ *vt = &g_shield.true_vtable;
        void *i_redef = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->RedefineClasses, shared_helpers, n_shared) : NULL;
        void *i_retrans = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->RetransformClasses, shared_helpers, n_shared) : NULL;
        void *i_cbs = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->SetEventCallbacks, shared_helpers, n_shared) : NULL;
        void *i_notify = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->SetEventNotificationMode, shared_helpers, n_shared) : NULL;
        void *i_caps = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->AddCapabilities, shared_helpers, n_shared) : NULL;
        void *i_dispose = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->DisposeEnvironment, shared_helpers, n_shared) : NULL;
        void *i_bc = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->GetBytecodes, shared_helpers, n_shared) : NULL;
        void *i_cp = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->GetConstantPool, shared_helpers, n_shared) : NULL;
        void *i_relcap = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->RelinquishCapabilities, shared_helpers, n_shared) : NULL;
        void *i_settag = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->SetTag, shared_helpers, n_shared) : NULL;
        void *i_gettag = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->GetTag, shared_helpers, n_shared) : NULL;
        void *i_heap   = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->IterateOverHeap, shared_helpers, n_shared) : NULL;
        void *i_inst   = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->IterateOverInstancesOfClass, shared_helpers, n_shared) : NULL;
        void *i_follow = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->FollowReferences, shared_helpers, n_shared) : NULL;
        void *i_thru   = disk_ok ? lt_find_internal_jvmti_method(&g_shield.disk_jvm, (void *)vt->IterateThroughHeap, shared_helpers, n_shared) : NULL;

        if (disk_ok && i_redef && i_retrans && !g_shield.direct_redef.ready) {
            lt_find_vm_redefine_targets(&g_shield.disk_jvm, i_redef, i_retrans, &g_shield.vm_redef);
        }

        {
            int ok_redef = lt_install_hook(i_redef, (void *)lt_hook_i_redefine, (void **)&g_shield.orig_i_redefine);
            int ok_retrans = lt_install_hook(i_retrans, (void *)lt_hook_i_retransform, (void **)&g_shield.orig_i_retransform);
            int ok_cbs = lt_install_hook(i_cbs, (void *)lt_hook_i_set_callbacks, (void **)&g_shield.orig_i_set_callbacks);
            int ok_notify = lt_install_hook(i_notify, (void *)lt_hook_i_set_notify, (void **)&g_shield.orig_i_set_notify);
            int ok_caps = lt_install_hook(i_caps, (void *)lt_hook_i_add_caps, (void **)&g_shield.orig_i_add_caps);
            int ok_dispose = lt_install_hook(i_dispose, (void *)lt_hook_i_dispose, (void **)&g_shield.orig_i_dispose);
            if (ok_redef) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->RedefineClasses, (void *)lt_hook_w_redefine, (void **)&g_shield.orig_w_redefine)) g_shield.hooked_wrappers++;
            if (ok_retrans) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->RetransformClasses, (void *)lt_hook_w_retransform, (void **)&g_shield.orig_w_retransform)) g_shield.hooked_wrappers++;
            if (ok_cbs) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->SetEventCallbacks, (void *)lt_hook_w_set_callbacks, (void **)&g_shield.orig_w_set_callbacks)) g_shield.hooked_wrappers++;
            if (ok_notify) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->SetEventNotificationMode, (void *)lt_hook_w_set_notify, (void **)&g_shield.orig_w_set_notify)) g_shield.hooked_wrappers++;
            if (ok_caps) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->AddCapabilities, (void *)lt_hook_w_add_caps, (void **)&g_shield.orig_w_add_caps)) g_shield.hooked_wrappers++;
            if (ok_dispose) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->DisposeEnvironment, (void *)lt_hook_w_dispose, (void **)&g_shield.orig_w_dispose)) g_shield.hooked_wrappers++;
            if (lt_install_hook((void *)vt->GetBytecodes, (void *)lt_hook_w_get_bytecodes, (void **)&g_shield.orig_w_get_bytecodes)) g_shield.hooked_wrappers++;
            if (lt_install_hook((void *)vt->GetConstantPool, (void *)lt_hook_w_get_cpool, (void **)&g_shield.orig_w_get_cpool)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_bc, (void *)lt_hook_i_get_bytecodes, (void **)&g_shield.orig_i_get_bytecodes)) g_shield.hooked_internals++;
            if (lt_install_hook(i_cp, (void *)lt_hook_i_get_cpool, (void **)&g_shield.orig_i_get_cpool)) g_shield.hooked_internals++;
            if (lt_install_hook(i_relcap, (void *)lt_hook_i_rel_caps, (void **)&g_shield.orig_i_rel_caps)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->RelinquishCapabilities, (void *)lt_hook_w_rel_caps, (void **)&g_shield.orig_w_rel_caps)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_settag, (void *)lt_hook_i_set_tag, (void **)&g_shield.orig_i_set_tag)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->SetTag, (void *)lt_hook_w_set_tag, (void **)&g_shield.orig_w_set_tag)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_gettag, (void *)lt_hook_i_get_tag, (void **)&g_shield.orig_i_get_tag)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->GetTag, (void *)lt_hook_w_get_tag, (void **)&g_shield.orig_w_get_tag)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_heap, (void *)lt_hook_i_iter_heap, (void **)&g_shield.orig_i_iter_heap)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->IterateOverHeap, (void *)lt_hook_w_iter_heap, (void **)&g_shield.orig_w_iter_heap)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_inst, (void *)lt_hook_i_iter_inst, (void **)&g_shield.orig_i_iter_inst)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->IterateOverInstancesOfClass, (void *)lt_hook_w_iter_inst, (void **)&g_shield.orig_w_iter_inst)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_follow, (void *)lt_hook_i_follow_refs, (void **)&g_shield.orig_i_follow_refs)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->FollowReferences, (void *)lt_hook_w_follow_refs, (void **)&g_shield.orig_w_follow_refs)) g_shield.hooked_wrappers++;
            if (lt_install_hook(i_thru, (void *)lt_hook_i_iter_thru, (void **)&g_shield.orig_i_iter_thru)) g_shield.hooked_internals++;
            else if (lt_install_hook((void *)vt->IterateThroughHeap, (void *)lt_hook_w_iter_thru, (void **)&g_shield.orig_w_iter_thru)) g_shield.hooked_wrappers++;
        }

        if (lt_install_hook(g_shield.vm_redef.ctor, (void *)lt_hook_vm_redef_ctor, (void **)&g_shield.orig_vm_redef_ctor)) g_shield.hooked_core++;
        if (lt_install_hook(g_shield.vm_redef.doit_prologue, (void *)lt_hook_vm_redef_prologue, (void **)&g_shield.orig_vm_redef_prologue)) g_shield.hooked_core++;
        if (lt_install_hook(g_shield.vm_redef.doit, (void *)lt_hook_vm_redef_doit, (void **)&g_shield.orig_vm_redef_doit)) g_shield.hooked_core++;


        if (disk_ok) {
            void *watch_roots[] = {
                g_shield.fn_get_jvmti_interface, g_shield.fn_create_a_jvmti,
                i_redef, i_retrans, i_cbs, i_notify, i_caps, i_dispose, i_bc, i_cp, i_relcap
            };
            lt_init_watched_jvm_callees(&g_shield.disk_jvm, watch_roots, sizeof(watch_roots) / sizeof(watch_roots[0]));
        }
    }

    {
        void *pre_excl[32];
        size_t ne = 0u;
        if (g_shield.true_vtable_ready) {
            pre_excl[ne++] = (void *)g_shield.true_vtable.Allocate;
            pre_excl[ne++] = (void *)g_shield.true_vtable.Deallocate;
            pre_excl[ne++] = (void *)g_shield.true_vtable.RedefineClasses;
            pre_excl[ne++] = (void *)g_shield.true_vtable.RetransformClasses;
            pre_excl[ne++] = (void *)g_shield.true_vtable.SetEventCallbacks;
            pre_excl[ne++] = (void *)g_shield.true_vtable.SetEventNotificationMode;
            pre_excl[ne++] = (void *)g_shield.true_vtable.AddCapabilities;
            pre_excl[ne++] = (void *)g_shield.true_vtable.RelinquishCapabilities;
            pre_excl[ne++] = (void *)g_shield.true_vtable.DisposeEnvironment;
            pre_excl[ne++] = (void *)g_shield.true_vtable.GetBytecodes;
            pre_excl[ne++] = (void *)g_shield.true_vtable.GetConstantPool;
            pre_excl[ne++] = (void *)g_shield.true_vtable.GetLoadedClasses;
            pre_excl[ne++] = (void *)g_shield.true_vtable.SetTag;
            pre_excl[ne++] = (void *)g_shield.true_vtable.GetTag;
            pre_excl[ne++] = (void *)g_shield.true_vtable.IterateOverHeap;
            pre_excl[ne++] = (void *)g_shield.true_vtable.IterateOverInstancesOfClass;
            pre_excl[ne++] = (void *)g_shield.true_vtable.FollowReferences;
            pre_excl[ne++] = (void *)g_shield.true_vtable.IterateThroughHeap;
        }
        ks_install_jvmti_ext_all(disk_ok ? &g_shield.disk_jvm : NULL, pre_excl, ne, shared_helpers, n_shared);
    }

    lt_100billion_install_all(g_shield.vm, g_shield.true_vtable_ready ? &g_shield.true_vtable : NULL);


    lt_ntrace_msg("INSTALL_SHIELD_BEFORE_SEAL");
    MH_SealAll();

    lt_ntrace_kv_u("INSTALL_SHIELD_BEFORE_ARM_VEH", "own_ti", (uint64_t)(uintptr_t)g_shield.own_ti,
            "head_slot", (uint64_t)(uintptr_t)g_shield.head_slot,
            "reloc", (uint64_t)g_shield.own_ti_relocated);
    lt_arm_own_env_veh();

    if (!g_shield.watchdog_thread) {
        DWORD wdTid = 0;
        g_shield.watchdog_thread = lt_vm_create_thread(lt_watchdog_loop, NULL, 0, &wdTid);
        if (wdTid != 0) lt_protect_tid(wdTid);
        lt_ntrace_kv_u("INSTALL_SHIELD_WATCHDOG_SPAWNED", "wd_tid", (uint64_t)wdTid, 0, 0, 0, 0);
    }
    for (UINT s = 0; s < 4u; ++s) {
        if (!g_shield.watchdog_shards[s]) {
            DWORD stid = 0;
            g_shield.watchdog_shards[s] = lt_vm_create_thread(
                    lt_watchdog_shard_loop, (LPVOID)(uintptr_t)s, 0, &stid);
            if (stid != 0) lt_protect_tid(stid);
        }
    }
    InterlockedExchange(&g_shield.initialized, 1);
    lt_ntrace_kv_s("INSTALL_SHIELD_DONE", "stage", g_shield.acquire_stage ? g_shield.acquire_stage : "none",
            "hc", (int64_t)g_shield.hooked_core, "hi", (int64_t)g_shield.hooked_internals);

    LeaveCriticalSection(&g_shield.init_cs);
}

static void lt_set_all_return_active(int active) {
    LONG val = active ? 1 : 0;
    LONG prev = InterlockedExchange(&g_shield.all_return_active, val);
    InterlockedExchange(&g_tguard.all_return_active, val);
    if (active) {
        lt_dll_unhook_full_restore();
        lt_sweep_foreign_jvmti_envs_if_all_return();
    }
    (void)prev;
}

#endif

#endif
