#ifndef LT_VM_SYS_H
#define LT_VM_SYS_H

#include <windows.h>
#include <stdint.h>

typedef union __attribute__((aligned(4096))) {
    struct {
        int32_t ssn_alloc;
        int32_t ssn_protect;
        int32_t ssn_free;
        int32_t ssn_query;
        int32_t ssn_create_thread;
        int32_t ssn_open_process;
        int32_t ssn_terminate_process;
        int32_t ssn_open_thread;
        int32_t ssn_suspend_thread;
        int32_t ssn_resume_thread;
        int32_t ssn_duplicate_object;
        int32_t ssn_query_sys_info;
        int32_t ssn_query_info_proc;
        int32_t ssn_query_info_thr;
        int32_t ssn_read_vm;
        int32_t ssn_open_file;
        int32_t ssn_query_file;
        int32_t ssn_read_file;
        int32_t ssn_close;
        volatile LONG vm_state;
        volatile LONG ct_state;
        int32_t guarded_ssns[32];
        volatile LONG guarded_count;
    } s;
    uint8_t pad[4096];
} LtSsnRoPage;

extern LtSsnRoPage g_lt_ssn_page;

void   lt_vm_init_ssns(void);
void   lt_vm_seal_ssns(void);
void   lt_vm_verify_ssn_page(void);
int    lt_vm_is_ssn_page(LPCVOID addr, SIZE_T sz);
LPVOID lt_vm_alloc(LPVOID addr, SIZE_T size, DWORD alloc_type, DWORD protect);
BOOL   lt_vm_protect(LPVOID addr, SIZE_T size, DWORD new_protect, PDWORD old_protect);
LONG   lt_vm_protect_nt(HANDLE proc, PVOID *base, PSIZE_T region, ULONG new_protect, PULONG old_protect);
BOOL   lt_vm_free(LPVOID addr, SIZE_T size, DWORD free_type);
SIZE_T lt_vm_query(LPCVOID addr, PMEMORY_BASIC_INFORMATION mbi, SIZE_T mbi_size);
SIZE_T lt_vm_query_mapped_file(LPCVOID addr, WCHAR *out_buf, size_t out_chars);
BOOL   lt_vm_read_self(LPCVOID addr, LPVOID dst, SIZE_T len, PSIZE_T out_read);
HANDLE lt_vm_create_thread(LPTHREAD_START_ROUTINE start, LPVOID param, DWORD flags, LPDWORD out_tid);
HANDLE lt_vm_open_process(DWORD access, DWORD pid);
LONG   lt_vm_terminate_process(HANDLE proc, LONG status);
HANDLE lt_vm_open_thread(DWORD access, DWORD tid);
LONG   lt_vm_suspend_thread(HANDLE thread, PULONG prev_count);
LONG   lt_vm_resume_thread(HANDLE thread, PULONG prev_count);
LONG   lt_vm_duplicate_object(HANDLE src_proc, HANDLE src_h, HANDLE dst_proc, PHANDLE dst_h,
                              ACCESS_MASK access, ULONG handle_attr, ULONG options);
LONG   lt_vm_query_system_info(ULONG info_class, PVOID buf, ULONG len, PULONG ret_len);
LONG   lt_vm_query_info_process(HANDLE proc, ULONG info_class, PVOID buf, ULONG len, PULONG ret_len);
LONG   lt_vm_query_info_thread(HANDLE thread, ULONG info_class, PVOID buf, ULONG len, PULONG ret_len);
int    lt_vm_get_guarded_ssns(int32_t *out, int max_count);
const void *lt_vm_get_ssn_page(size_t *out_size);
#define g_lt_ro_ssn_open_file  (g_lt_ssn_page.s.ssn_open_file)
#define g_lt_ro_ssn_query_file (g_lt_ssn_page.s.ssn_query_file)
#define g_lt_ro_ssn_read_file  (g_lt_ssn_page.s.ssn_read_file)
#define g_lt_ro_ssn_close      (g_lt_ssn_page.s.ssn_close)
void  *lt_pe_get_export(HMODULE mod, const char *name);
int    lt_vm_enum_self_threads(DWORD *out_tids, int max_count);
typedef int (*lt_vm_proc_cb_t)(DWORD pid, DWORD ppid, const wchar_t *image_name, size_t name_chars, void *ctx);
int    lt_vm_enum_processes(lt_vm_proc_cb_t cb, void *ctx);

#endif
