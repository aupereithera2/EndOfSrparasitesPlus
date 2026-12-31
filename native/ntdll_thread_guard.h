#ifndef LESSIER_NTDLL_THREAD_GUARD_H
#define LESSIER_NTDLL_THREAD_GUARD_H

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "MinHook.h"
#include "lt_proc_guard.h"

#define LT_MAX_PROT_TIDS 64
#define LT_MAX_EXTRA_PROT_RANGES 64
#define LT_MAX_CODEHEAPS 16

typedef LONG (NTAPI *pfn_NtSuspendThread)(HANDLE, PULONG);
typedef LONG (NTAPI *pfn_NtResumeThread)(HANDLE, PULONG);
typedef LONG (NTAPI *pfn_NtSuspendProcess)(HANDLE);
typedef LONG (NTAPI *pfn_NtTerminateThread)(HANDLE, LONG);
typedef LONG (NTAPI *pfn_NtSetContextThread)(HANDLE, PCONTEXT);
typedef LONG (NTAPI *pfn_NtTerminateProcess)(HANDLE, LONG);
typedef LONG (NTAPI *pfn_NtProtectVirtualMemory)(HANDLE, PVOID *, PSIZE_T, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtWriteVirtualMemory)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
typedef LONG (NTAPI *pfn_NtFreeVirtualMemory)(HANDLE, PVOID *, PSIZE_T, ULONG);
typedef LONG (NTAPI *pfn_NtOpenSection)(PHANDLE, ACCESS_MASK, PVOID);
typedef LONG (NTAPI *pfn_NtUnmapViewOfSection)(HANDLE, PVOID);
typedef LONG (NTAPI *pfn_NtOpenProcess)(PHANDLE, ACCESS_MASK, PVOID, PVOID);
typedef LONG (NTAPI *pfn_NtQueueApcThread)(HANDLE, PVOID, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_NtQueueApcThreadEx)(HANDLE, HANDLE, PVOID, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_NtQueueApcThreadEx2)(HANDLE, HANDLE, ULONG, PVOID, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_NtDuplicateObject)(HANDLE, HANDLE, HANDLE, PHANDLE, ACCESS_MASK, ULONG, ULONG);
typedef LONG (NTAPI *pfn_NtCreateThreadEx)(
    PHANDLE, ACCESS_MASK, PVOID, HANDLE, PVOID, PVOID, ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
typedef LONG (NTAPI *pfn_NtAssignProcessToJobObject)(HANDLE, HANDLE);
typedef LONG (NTAPI *pfn_NtSetInformationJobObject)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtTerminateJobObject)(HANDLE, LONG);
typedef PVOID (NTAPI *pfn_RtlAddVectoredExceptionHandler)(ULONG, PVECTORED_EXCEPTION_HANDLER);
typedef ULONG (NTAPI *pfn_RtlRemoveVectoredExceptionHandler)(PVOID);
typedef PVOID (NTAPI *pfn_RtlAddVectoredContinueHandler)(ULONG, PVECTORED_EXCEPTION_HANDLER);
typedef LONG (NTAPI *pfn_NtSetInformationThread)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtSetInformationProcess)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtContinue)(PCONTEXT, BOOLEAN);
typedef LONG (NTAPI *pfn_NtContinueEx)(PCONTEXT, PVOID);
typedef LONG (NTAPI *pfn_NtOpenFile)(PHANDLE, ACCESS_MASK, PVOID, PVOID, ULONG, ULONG);
typedef LONG (NTAPI *pfn_NtCreateFile)(
    PHANDLE, ACCESS_MASK, PVOID, PVOID, PLARGE_INTEGER, ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtCreateUserProcess)(
    PHANDLE, PHANDLE, ACCESS_MASK, ACCESS_MASK, PVOID, PVOID, ULONG, ULONG, PVOID, PVOID, PVOID);
typedef HANDLE (WINAPI *pfn_CreateFileW)(
    LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef BOOL (WINAPI *pfn_CreateProcessW)(
    LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
typedef BOOL (WINAPI *pfn_CreateProcessA)(
    LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR, LPSTARTUPINFOA, LPPROCESS_INFORMATION);
typedef BOOL (WINAPI *pfn_CreateProcessAsUserW)(
    HANDLE, LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
typedef BOOL (WINAPI *pfn_CreateProcessAsUserA)(
    HANDLE, LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR, LPSTARTUPINFOA, LPPROCESS_INFORMATION);
typedef BOOL (WINAPI *pfn_CreateProcessWithLogonW)(
    LPCWSTR, LPCWSTR, LPCWSTR, DWORD, LPCWSTR, LPWSTR, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
typedef BOOL (WINAPI *pfn_CreateProcessWithTokenW)(
    HANDLE, DWORD, LPCWSTR, LPWSTR, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
typedef void (__stdcall *pfn_JVM_SuspendThread)(void *, void *);
typedef void (__stdcall *pfn_JVM_StopThread)(void *, void *, void *);
typedef void (__cdecl *pfn_JVM_Halt)(int);
typedef void (__cdecl *pfn_JVM_Exit)(int);
typedef void (WINAPI *pfn_ExitProcess)(UINT);
typedef void (NTAPI *pfn_RtlExitUserProcess)(LONG);
typedef void (WINAPI *pfn_RaiseFailFastException)(PEXCEPTION_RECORD, PCONTEXT, DWORD);
typedef void (__cdecl *pfn_c_exit)(int);
typedef void (__cdecl *pfn_c_abort)(void);
typedef void (__cdecl *pfn_invoke_watson)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t);


typedef LONG (NTAPI *pfn_LdrLoadDll)(PWCHAR, PULONG, PVOID, PHANDLE);
typedef LONG (NTAPI *pfn_LdrGetDllHandle)(PWSTR, PULONG, PVOID, PVOID *);
typedef LONG (NTAPI *pfn_LdrGetDllHandleEx)(ULONG, PWSTR, PULONG, PVOID, PVOID *);
typedef BOOL (WINAPI *pfn_SetDllDirectoryW)(LPCWSTR);
typedef BOOL (WINAPI *pfn_SetDllDirectoryA)(LPCSTR);
typedef PVOID (WINAPI *pfn_AddDllDirectory)(LPCWSTR);
typedef BOOL (WINAPI *pfn_SetDefaultDllDirectories)(DWORD);
typedef LONG (NTAPI *pfn_NtCreateSection)(PHANDLE, ACCESS_MASK, PVOID, PLARGE_INTEGER, ULONG, ULONG, HANDLE);
typedef LONG (NTAPI *pfn_NtCreateSectionEx)(PHANDLE, ACCESS_MASK, PVOID, PLARGE_INTEGER, ULONG, ULONG, HANDLE, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtMapViewOfSection)(HANDLE, HANDLE, PVOID *, ULONG_PTR, SIZE_T, PLARGE_INTEGER, PSIZE_T, ULONG, ULONG, ULONG);
typedef LONG (NTAPI *pfn_NtMapViewOfSectionEx)(HANDLE, HANDLE, PVOID *, PLARGE_INTEGER, PSIZE_T, ULONG, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtAllocateVirtualMemory)(HANDLE, PVOID *, ULONG_PTR, PSIZE_T, ULONG, ULONG);
typedef LONG (NTAPI *pfn_NtAllocateVirtualMemoryEx)(HANDLE, PVOID *, PSIZE_T, ULONG, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtUnmapViewOfSectionEx)(HANDLE, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtReadVirtualMemory)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
typedef LONG (NTAPI *pfn_NtSetInformationVirtualMemory)(HANDLE, ULONG, ULONG_PTR, PVOID, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtCreateThread)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, PVOID, PCONTEXT, PVOID, BOOLEAN);
typedef LONG (NTAPI *pfn_NtAlertThread)(HANDLE);
typedef LONG (NTAPI *pfn_NtCreateJobObject)(PHANDLE, ACCESS_MASK, PVOID);
typedef LONG (NTAPI *pfn_NtRaiseException)(PEXCEPTION_RECORD, PCONTEXT, BOOLEAN);
typedef LONG (NTAPI *pfn_NtRaiseHardError)(LONG, ULONG, ULONG, PULONG_PTR, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtCreateDebugObject)(PHANDLE, ACCESS_MASK, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtDebugActiveProcess)(HANDLE, HANDLE);
typedef LONG (NTAPI *pfn_RtlCreateProcessParametersEx)(PVOID *, PVOID, PVOID, PVOID, PVOID, PVOID, PVOID, PVOID, PVOID, PVOID, ULONG);
typedef void (NTAPI *pfn_RtlReportFatalFailure)(PVOID);
typedef LONG (NTAPI *pfn_NtSetInformationFile)(HANDLE, PVOID, PVOID, ULONG, ULONG);
typedef LONG (NTAPI *pfn_NtDeleteFile)(PVOID);
typedef BOOL (WINAPI *pfn_TerminateProcess)(HANDLE, UINT);
typedef void (WINAPI *pfn_FatalExit)(int);
typedef LONG (WINAPI *pfn_UnhandledExceptionFilter)(PEXCEPTION_POINTERS);
typedef DWORD (WINAPI *pfn_SuspendThread)(HANDLE);
typedef BOOL (WINAPI *pfn_TerminateThread)(HANDLE, DWORD);
typedef UINT (WINAPI *pfn_WinExec)(LPCSTR, UINT);
typedef BOOL (WINAPI *pfn_EndTask)(HWND, BOOL, BOOL);
typedef void (WINAPI *pfn_PostQuitMessage)(int);
typedef BOOL (WINAPI *pfn_DestroyWindow)(HWND);
typedef LRESULT (WINAPI *pfn_SendMessageW)(HWND, UINT, WPARAM, LPARAM);
typedef LRESULT (WINAPI *pfn_SendMessageA)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_PostMessageW)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_PostMessageA)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_PostThreadMessageW)(DWORD, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_PostThreadMessageA)(DWORD, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_SendNotifyMessageW)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (WINAPI *pfn_SendNotifyMessageA)(HWND, UINT, WPARAM, LPARAM);
typedef LRESULT (WINAPI *pfn_SendMessageTimeoutW)(HWND, UINT, WPARAM, LPARAM, UINT, UINT, PDWORD_PTR);
typedef LRESULT (WINAPI *pfn_SendMessageTimeoutA)(HWND, UINT, WPARAM, LPARAM, UINT, UINT, PDWORD_PTR);
typedef BOOL (WINAPI *pfn_SendMessageCallbackW)(HWND, UINT, WPARAM, LPARAM, SENDASYNCPROC, ULONG_PTR);
typedef BOOL (WINAPI *pfn_SendMessageCallbackA)(HWND, UINT, WPARAM, LPARAM, SENDASYNCPROC, ULONG_PTR);
typedef BOOL (WINAPI *pfn_ShowWindow)(HWND, int);
typedef FARPROC (WINAPI *pfn_GetProcAddress)(HMODULE, LPCSTR);
typedef LONG (NTAPI *pfn_LdrGetProcedureAddressForCaller)(PVOID, PVOID, ULONG, PVOID *, ULONG, PVOID);
typedef LONG (NTAPI *pfn_LdrGetProcedureAddress)(PVOID, PVOID, ULONG, PVOID *);
typedef LONG (NTAPI *pfn_TpAllocWork)(PVOID *, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_TpAllocTimer)(PVOID *, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_TpAllocWait)(PVOID *, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_TpAllocIoCompletion)(PVOID *, HANDLE, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_RtlQueueWorkItem)(PVOID, PVOID, ULONG);
typedef PVOID (WINAPI *pfn_VirtualAlloc2)(HANDLE, PVOID, SIZE_T, ULONG, ULONG, PVOID, ULONG);
typedef LPVOID (WINAPI *pfn_MapViewOfFileEx)(HANDLE, DWORD, DWORD, DWORD, SIZE_T, LPVOID);
typedef HANDLE (WINAPI *pfn_HeapCreate)(DWORD, SIZE_T, SIZE_T);
typedef PVOID (NTAPI *pfn_RtlCreateHeap)(ULONG, PVOID, SIZE_T, SIZE_T, PVOID, PVOID);
typedef HWND (WINAPI *pfn_CreateWindowExW)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
typedef HWND (WINAPI *pfn_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
typedef HWND (WINAPI *pfn_SetParent)(HWND, HWND);
typedef LONG_PTR (WINAPI *pfn_SetWindowLongPtrW)(HWND, int, LONG_PTR);
typedef LONG_PTR (WINAPI *pfn_SetWindowLongPtrA)(HWND, int, LONG_PTR);
typedef void (__cdecl *pfn_c_terminate)(void);
typedef HINSTANCE (WINAPI *pfn_ShellExecuteW)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
typedef HINSTANCE (WINAPI *pfn_ShellExecuteA)(HWND, LPCSTR, LPCSTR, LPCSTR, LPCSTR, INT);
typedef BOOL (WINAPI *pfn_ShellExecuteExW)(PVOID);
typedef BOOL (WINAPI *pfn_ShellExecuteExA)(PVOID);
typedef BOOL (WINAPI *pfn_CreateTimerQueueTimer)(PHANDLE, HANDLE, WAITORTIMERCALLBACK, PVOID, DWORD, DWORD, ULONG);


typedef LONG (NTAPI *pfn_NtOpenThread)(PHANDLE, ACCESS_MASK, PVOID, PVOID);
typedef LONG (NTAPI *pfn_NtGetContextThread)(HANDLE, PCONTEXT);
typedef LONG (NTAPI *pfn_NtCreateProcessStateChange)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, ULONG64);
typedef LONG (NTAPI *pfn_NtChangeProcessState)(HANDLE, HANDLE, ULONG, PVOID, SIZE_T, ULONG64);
typedef LONG (NTAPI *pfn_NtCreateThreadStateChange)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, ULONG64);
typedef LONG (NTAPI *pfn_NtChangeThreadState)(HANDLE, HANDLE, ULONG, PVOID, SIZE_T, ULONG64);
typedef LONG (NTAPI *pfn_RtlCreateUserThread)(HANDLE, PVOID, BOOLEAN, ULONG, SIZE_T, SIZE_T, PVOID, PVOID, PHANDLE, PVOID);
typedef LONG (NTAPI *pfn_NtAlertResumeThread)(HANDLE, PULONG);
typedef LONG (NTAPI *pfn_NtAlertThreadByThreadId)(HANDLE);
typedef LONG (NTAPI *pfn_NtTestAlert)(void);
typedef LONG (NTAPI *pfn_NtImpersonateThread)(HANDLE, HANDLE, PVOID);
typedef LONG (NTAPI *pfn_NtSetInformationToken)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtSetInformationObject)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtSetSecurityObject)(HANDLE, ULONG, PVOID);
typedef LONG (NTAPI *pfn_NtDeviceIoControlFile)(HANDLE, HANDLE, PVOID, PVOID, PVOID, ULONG, PVOID, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtFsControlFile)(HANDLE, HANDLE, PVOID, PVOID, PVOID, ULONG, PVOID, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtLoadDriver)(PVOID);
typedef LONG (NTAPI *pfn_NtUnloadDriver)(PVOID);
typedef LONG (NTAPI *pfn_NtSystemDebugControl)(ULONG, PVOID, ULONG, PVOID, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtSetSystemInformation)(ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtShutdownSystem)(ULONG);
typedef LONG (NTAPI *pfn_NtFlushInstructionCache)(HANDLE, PVOID, SIZE_T);
typedef LONG (NTAPI *pfn_NtAllocateUserPhysicalPages)(HANDLE, PULONG_PTR, PULONG_PTR);
typedef LONG (NTAPI *pfn_NtMapUserPhysicalPages)(PVOID, ULONG_PTR, PULONG_PTR);
typedef LONG (NTAPI *pfn_NtMapUserPhysicalPagesScatter)(PVOID *, ULONG_PTR, PULONG_PTR);
typedef LONG (NTAPI *pfn_NtExtendSection)(HANDLE, PLARGE_INTEGER);
typedef LONG (NTAPI *pfn_NtCreateEnclave)(HANDLE, PVOID *, ULONG_PTR, SIZE_T, SIZE_T, ULONG, PVOID, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtLoadEnclaveData)(HANDLE, PVOID, PVOID, SIZE_T, ULONG, PVOID, ULONG, PSIZE_T, PULONG);
typedef LONG (NTAPI *pfn_NtInitializeEnclave)(HANDLE, PVOID, PVOID, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtWriteFile)(HANDLE, HANDLE, PVOID, PVOID, PVOID, PVOID, ULONG, PLARGE_INTEGER, PULONG);
typedef void (NTAPI *pfn_RtlRestoreContext)(PCONTEXT, PEXCEPTION_RECORD);
typedef LONG (NTAPI *pfn_LdrUnloadDll)(PVOID);
typedef LONG (NTAPI *pfn_LdrAddDllDirectory)(PVOID, PVOID *);
typedef LONG (NTAPI *pfn_LdrSetDllDirectory)(PVOID);
typedef LONG (NTAPI *pfn_LdrSetDefaultDllDirectories)(ULONG);
typedef LONG (NTAPI *pfn_LdrRegisterDllNotification)(ULONG, PVOID, PVOID, PVOID *);
typedef LONG (NTAPI *pfn_RtlCreateUserProcess)(PVOID, ULONG, PVOID, PVOID, PVOID, HANDLE, BOOLEAN, HANDLE, HANDLE, PVOID);
typedef LONG (NTAPI *pfn_RtlCreateUserProcessEx)(PVOID, PVOID, PVOID, PVOID, HANDLE, ULONG, HANDLE, HANDLE, PVOID);
typedef BOOLEAN (NTAPI *pfn_RtlAddFunctionTable)(PRUNTIME_FUNCTION, ULONG, DWORD64);
typedef BOOLEAN (NTAPI *pfn_RtlInstallFunctionTableCallback)(DWORD64, DWORD64, ULONG, PVOID, PVOID, PCWSTR);
typedef BOOLEAN (NTAPI *pfn_RtlDeleteFunctionTable)(PRUNTIME_FUNCTION);
typedef LONG (NTAPI *pfn_NtDebugContinue)(HANDLE, PVOID, LONG);
typedef LONG (NTAPI *pfn_NtRemoveProcessDebug)(HANDLE, HANDLE);
typedef LONG (NTAPI *pfn_NtSetInformationDebugObject)(HANDLE, ULONG, PVOID, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtWaitForDebugEvent)(HANDLE, BOOLEAN, PLARGE_INTEGER, PVOID);
typedef LONG (NTAPI *pfn_TpAllocAlpcCompletion)(PVOID *, HANDLE, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_TpAllocJobNotification)(PVOID *, HANDLE, PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_TpSimpleTryPost)(PVOID, PVOID, PVOID);
typedef LONG (NTAPI *pfn_RtlRegisterWait)(PHANDLE, HANDLE, PVOID, PVOID, ULONG, ULONG);
typedef LONG (NTAPI *pfn_RtlCreateTimer)(HANDLE, PHANDLE, PVOID, PVOID, ULONG, ULONG, ULONG);
typedef LONG (NTAPI *pfn_RtlCreateTimerQueue)(PHANDLE);
typedef LONG (NTAPI *pfn_NtCreateTimer)(PHANDLE, ACCESS_MASK, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtCreateTimer2)(PHANDLE, PVOID, PVOID, ULONG, ACCESS_MASK);
typedef LONG (NTAPI *pfn_NtSetTimer)(HANDLE, PLARGE_INTEGER, PVOID, PVOID, BOOLEAN, LONG, PBOOLEAN);
typedef LONG (NTAPI *pfn_NtSetTimerEx)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtCreateTransaction)(PHANDLE, ACCESS_MASK, PVOID, PVOID, HANDLE, ULONG, ULONG, ULONG, PLARGE_INTEGER, PVOID);
typedef LONG (NTAPI *pfn_NtRollbackTransaction)(HANDLE, BOOLEAN);
typedef LONG (NTAPI *pfn_NtAdjustPrivilegesToken)(HANDLE, BOOLEAN, PVOID, ULONG, PVOID, PULONG);
typedef LONG (NTAPI *pfn_NtOpenProcessToken)(HANDLE, ACCESS_MASK, PHANDLE);
typedef LONG (NTAPI *pfn_NtOpenProcessTokenEx)(HANDLE, ACCESS_MASK, ULONG, PHANDLE);
typedef LONG (NTAPI *pfn_NtSetValueKey)(HANDLE, PVOID, ULONG, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *pfn_NtCreateKey)(PHANDLE, ACCESS_MASK, PVOID, ULONG, PVOID, ULONG, PULONG);
typedef LONG (NTAPI *pfn_NtDeleteKey)(HANDLE);
typedef LONG (NTAPI *pfn_NtResumeProcess)(HANDLE);
typedef LONG (NTAPI *pfn_RtlAdjustPrivilege)(ULONG, BOOLEAN, BOOLEAN, PBOOLEAN);

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    PSTR   Buffer;
} lt_nt_ansi_str_t;

typedef struct {
    uintptr_t         base;
    size_t            size;
    DWORD             desired_prot;
    volatile LONG64  *busy_ts;
} lt_prot_range_t;

typedef struct {
    uintptr_t mem_ptr;
    size_t    low_off;
    size_t    high_off;
    uintptr_t scan_cursor;
} lt_codeheap_t;

typedef struct {
    volatile LONG installed;
    volatile LONG prot_tids[LT_MAX_PROT_TIDS];
    volatile LONG64 blocked_ops;
    volatile LONG64 healed_hooks;
    volatile LONG64 neutralized_syscalls;
    volatile LONG all_return_active;
    volatile DWORD dbg_guard_pid;
    DWORD tls_in_self_spawn;

    lt_prot_range_t extra_ranges[LT_MAX_EXTRA_PROT_RANGES];
    volatile LONG   extra_range_count;
    volatile LONG   extra_reg_lock;
    lt_codeheap_t   codeheaps[LT_MAX_CODEHEAPS];
    volatile LONG   codeheap_count;
    volatile LONG64 last_full_scan_ms;

    HMODULE mod_self;
    HMODULE mod_exe;
    uintptr_t self_base;
    size_t self_size;
    DWORD self_pdata_rva;
    DWORD self_pdata_count;
    HMODULE mod_jvm;
    HMODULE mod_java;
    HMODULE mod_instrument;
    HMODULE mod_ntdll;
    HMODULE mod_kernel32;
    HMODULE mod_kernelbase;
    HMODULE mod_ucrtbase;
    HMODULE mod_msvcrt;
    wchar_t jdk_bin_dir[512];
    size_t  jdk_bin_dir_len;
    wchar_t win_sys_dir[512];
    size_t  win_sys_dir_len;

    pfn_NtSuspendThread orig_nt_suspend_thread;
    pfn_NtResumeThread fn_nt_resume_thread;
    pfn_NtSuspendProcess orig_nt_suspend_process;
    pfn_NtTerminateThread orig_nt_terminate_thread;
    pfn_NtSetContextThread orig_nt_set_context_thread;
    pfn_NtTerminateProcess orig_nt_terminate_process;
    pfn_NtProtectVirtualMemory orig_nt_protect_vm;
    pfn_NtWriteVirtualMemory orig_nt_write_vm;
    pfn_NtFreeVirtualMemory orig_nt_free_vm;
    pfn_NtOpenSection orig_nt_open_section;
    pfn_NtUnmapViewOfSection orig_nt_unmap_view;
    pfn_NtOpenProcess orig_nt_open_process;
    pfn_NtQueueApcThread orig_nt_queue_apc;
    pfn_NtQueueApcThreadEx orig_nt_queue_apc_ex;
    pfn_NtQueueApcThreadEx2 orig_nt_queue_apc_ex2;
    pfn_NtDuplicateObject orig_nt_duplicate_object;
    pfn_NtCreateThreadEx orig_nt_create_thread_ex;
    pfn_NtAssignProcessToJobObject orig_nt_assign_proc_job;
    pfn_NtSetInformationJobObject orig_nt_set_info_job;
    pfn_NtTerminateJobObject orig_nt_terminate_job;
    pfn_RtlAddVectoredExceptionHandler orig_rtl_add_veh;
    pfn_RtlRemoveVectoredExceptionHandler orig_rtl_remove_veh;
    pfn_RtlAddVectoredContinueHandler orig_rtl_add_vch;
    pfn_NtSetInformationThread orig_nt_set_info_thread;
    pfn_NtSetInformationProcess orig_nt_set_info_process;
    pfn_NtContinue orig_nt_continue;
    pfn_NtContinueEx orig_nt_continue_ex;
    pfn_NtOpenFile orig_nt_open_file;
    pfn_NtCreateFile orig_nt_create_file;
    pfn_NtCreateUserProcess orig_nt_create_user_process;
    pfn_NtCreateProcessEx orig_nt_create_process_ex;
    pfn_NtCreateProcess orig_nt_create_process;
    pfn_CreateFileW orig_kb_create_file_w;
    pfn_CreateFileW orig_k32_create_file_w;
    int k32_cfw_hooked;
    pfn_CreateProcessInternalW orig_kb_create_process_internal_w;
    pfn_CreateProcessW orig_kb_create_process_w;
    pfn_CreateProcessA orig_kb_create_process_a;
    pfn_CreateProcessW orig_k32_create_process_w;
    pfn_CreateProcessA orig_k32_create_process_a;
    pfn_CreateProcessAsUserW orig_adv_cp_as_user_w;
    pfn_CreateProcessAsUserA orig_adv_cp_as_user_a;
    pfn_CreateProcessWithLogonW orig_adv_cp_with_logon_w;
    pfn_CreateProcessWithTokenW orig_adv_cp_with_token_w;
    pfn_ExitProcess orig_k32_exit_process;
    pfn_ExitProcess orig_kb_exit_process;
    pfn_RtlExitUserProcess orig_rtl_exit_user_process;
    pfn_RaiseFailFastException orig_raise_fail_fast;
    pfn_c_exit orig_ucrt_exit;
    pfn_c_exit orig_ucrt_exit_fn;
    pfn_c_exit orig_ucrt_Exit_fn;
    pfn_c_exit orig_ucrt_quick_exit;
    pfn_c_abort orig_ucrt_abort;
    pfn_c_exit orig_msvcrt_exit;
    pfn_c_exit orig_msvcrt_exit_fn;
    pfn_c_abort orig_msvcrt_abort;

    pfn_JVM_SuspendThread orig_jvm_suspend_thread;
    pfn_JVM_StopThread orig_jvm_stop_thread;
    pfn_JVM_Halt orig_jvm_halt;
    pfn_JVM_Exit orig_jvm_exit;


    pfn_LdrLoadDll orig_ldr_load_dll;
    pfn_LdrGetDllHandle orig_ldr_get_dll_handle;
    pfn_LdrGetDllHandleEx orig_ldr_get_dll_handle_ex;
    pfn_SetDllDirectoryW orig_set_dll_dir_w;
    pfn_SetDllDirectoryA orig_set_dll_dir_a;
    pfn_AddDllDirectory orig_add_dll_dir;
    pfn_SetDefaultDllDirectories orig_set_default_dll_dirs;
    pfn_NtCreateSection orig_nt_create_section;
    pfn_NtCreateSectionEx orig_nt_create_section_ex;
    pfn_NtMapViewOfSection orig_nt_map_view;
    pfn_NtMapViewOfSectionEx orig_nt_map_view_ex;
    pfn_NtAllocateVirtualMemory orig_nt_alloc_vm;
    pfn_NtAllocateVirtualMemoryEx orig_nt_alloc_vm_ex;
    pfn_NtUnmapViewOfSectionEx orig_nt_unmap_view_ex;
    pfn_NtReadVirtualMemory orig_nt_read_vm;
    pfn_NtSetInformationVirtualMemory orig_nt_set_info_vm;
    pfn_NtCreateThread orig_nt_create_thread;
    pfn_NtAlertThread orig_nt_alert_thread;
    pfn_NtCreateJobObject orig_nt_create_job;
    pfn_NtRaiseException orig_nt_raise_exception;
    pfn_NtRaiseHardError orig_nt_raise_hard_error;
    pfn_NtCreateDebugObject orig_nt_create_debug_obj;
    pfn_NtDebugActiveProcess orig_nt_debug_active_proc;
    pfn_RtlCreateProcessParametersEx orig_rtl_create_proc_params_ex;
    pfn_RtlReportFatalFailure orig_rtl_report_fatal_failure;
    pfn_NtSetInformationFile orig_nt_set_info_file;
    pfn_NtDeleteFile orig_nt_delete_file;
    pfn_TerminateProcess orig_terminate_process;
    pfn_FatalExit orig_fatal_exit;
    pfn_UnhandledExceptionFilter orig_unhandled_ex_filter;
    pfn_SuspendThread orig_suspend_thread;
    pfn_TerminateThread orig_terminate_thread;
    pfn_WinExec orig_win_exec;
    pfn_EndTask orig_end_task;
    pfn_PostQuitMessage orig_post_quit_msg;
    pfn_DestroyWindow orig_destroy_window;
    pfn_SendMessageW orig_send_msg_w;
    pfn_SendMessageA orig_send_msg_a;
    pfn_PostMessageW orig_post_msg_w;
    pfn_PostMessageA orig_post_msg_a;
    pfn_PostThreadMessageW orig_post_thread_msg_w;
    pfn_PostThreadMessageA orig_post_thread_msg_a;
    pfn_SendNotifyMessageW orig_send_notify_msg_w;
    pfn_SendNotifyMessageA orig_send_notify_msg_a;
    pfn_SendMessageTimeoutW orig_send_msg_timeout_w;
    pfn_SendMessageTimeoutA orig_send_msg_timeout_a;
    pfn_SendMessageCallbackW orig_send_msg_callback_w;
    pfn_SendMessageCallbackA orig_send_msg_callback_a;
    pfn_ShowWindow orig_show_window;
    pfn_invoke_watson orig_ucrt_invoke_watson;
    pfn_invoke_watson orig_msvcrt_invoke_watson;
    pfn_GetProcAddress orig_kb_get_proc_address;
    pfn_GetProcAddress orig_k32_get_proc_address;
    pfn_LdrGetProcedureAddressForCaller orig_ldr_get_proc_addr_caller;
    pfn_LdrGetProcedureAddress orig_ldr_get_proc_addr;
    pfn_TpAllocWork orig_tp_alloc_work;
    pfn_TpAllocTimer orig_tp_alloc_timer;
    pfn_TpAllocWait orig_tp_alloc_wait;
    pfn_TpAllocIoCompletion orig_tp_alloc_io;
    pfn_RtlQueueWorkItem orig_rtl_queue_work_item;
    pfn_VirtualAlloc2 orig_kb_virtual_alloc2;
    pfn_MapViewOfFileEx orig_kb_map_view_ex;
    pfn_HeapCreate orig_kb_heap_create;
    pfn_RtlCreateHeap orig_rtl_create_heap;
    pfn_CreateWindowExW orig_u32_create_window_w;
    pfn_CreateWindowExA orig_u32_create_window_a;
    pfn_SetParent orig_u32_set_parent;
    pfn_SetWindowLongPtrW orig_u32_set_window_long_ptr_w;
    pfn_SetWindowLongPtrA orig_u32_set_window_long_ptr_a;
    pfn_c_terminate orig_ucrt_terminate;
    pfn_c_terminate orig_vcr_std_terminate;
    pfn_ShellExecuteW orig_shell_exec_w;
    pfn_ShellExecuteA orig_shell_exec_a;
    pfn_ShellExecuteExW orig_shell_exec_ex_w;
    pfn_ShellExecuteExA orig_shell_exec_ex_a;
    pfn_CreateTimerQueueTimer orig_create_timer_queue_timer;

    pfn_NtOpenThread orig_nt_open_thread;
    pfn_NtGetContextThread orig_nt_get_context_thread;
    pfn_NtCreateProcessStateChange orig_nt_create_proc_state_chg;
    pfn_NtChangeProcessState orig_nt_change_proc_state;
    pfn_NtCreateThreadStateChange orig_nt_create_thr_state_chg;
    pfn_NtChangeThreadState orig_nt_change_thr_state;
    pfn_RtlCreateUserThread orig_rtl_create_user_thread;
    pfn_NtAlertResumeThread orig_nt_alert_resume_thread;
    pfn_NtAlertThreadByThreadId orig_nt_alert_thread_by_tid;
    pfn_NtTestAlert orig_nt_test_alert;
    pfn_NtImpersonateThread orig_nt_impersonate_thread;
    pfn_NtSetInformationToken orig_nt_set_info_token;
    pfn_NtSetInformationObject orig_nt_set_info_object;
    pfn_NtSetSecurityObject orig_nt_set_security_object;
    pfn_NtDeviceIoControlFile orig_nt_device_ioctl;
    pfn_NtFsControlFile orig_nt_fs_ctrl_file;
    pfn_NtLoadDriver orig_nt_load_driver;
    pfn_NtUnloadDriver orig_nt_unload_driver;
    pfn_NtSystemDebugControl orig_nt_sys_debug_ctrl;
    pfn_NtSetSystemInformation orig_nt_set_sys_info;
    pfn_NtShutdownSystem orig_nt_shutdown_sys;
    pfn_NtFlushInstructionCache orig_nt_flush_icache;
    pfn_NtAllocateUserPhysicalPages orig_nt_alloc_phys_pages;
    pfn_NtMapUserPhysicalPages orig_nt_map_phys_pages;
    pfn_NtMapUserPhysicalPagesScatter orig_nt_map_phys_scatter;
    pfn_NtExtendSection orig_nt_extend_section;
    pfn_NtCreateEnclave orig_nt_create_enclave;
    pfn_NtLoadEnclaveData orig_nt_load_enclave_data;
    pfn_NtInitializeEnclave orig_nt_init_enclave;
    pfn_NtWriteFile orig_nt_write_file;
    pfn_RtlRestoreContext orig_rtl_restore_context;
    pfn_LdrUnloadDll orig_ldr_unload_dll;
    pfn_LdrAddDllDirectory orig_ldr_add_dll_dir;
    pfn_LdrSetDllDirectory orig_ldr_set_dll_dir;
    pfn_LdrSetDefaultDllDirectories orig_ldr_set_default_dll_dirs;
    pfn_LdrRegisterDllNotification orig_ldr_reg_dll_notif;
    pfn_RtlCreateUserProcess orig_rtl_create_user_proc;
    pfn_RtlCreateUserProcessEx orig_rtl_create_user_proc_ex;
    pfn_RtlAddFunctionTable orig_rtl_add_func_table;
    pfn_RtlInstallFunctionTableCallback orig_rtl_install_func_table_cb;
    pfn_RtlDeleteFunctionTable orig_rtl_delete_func_table;
    pfn_NtDebugContinue orig_nt_debug_continue;
    pfn_NtRemoveProcessDebug orig_nt_remove_proc_debug;
    pfn_NtSetInformationDebugObject orig_nt_set_info_debug_obj;
    pfn_NtWaitForDebugEvent orig_nt_wait_debug_event;
    pfn_TpAllocAlpcCompletion orig_tp_alloc_alpc;
    pfn_TpAllocAlpcCompletion orig_tp_alloc_alpc_ex;
    pfn_TpAllocJobNotification orig_tp_alloc_job_notif;
    pfn_TpSimpleTryPost orig_tp_simple_try_post;
    pfn_RtlRegisterWait orig_rtl_register_wait;
    pfn_RtlCreateTimer orig_rtl_create_timer;
    pfn_RtlCreateTimerQueue orig_rtl_create_timer_queue;
    pfn_NtCreateTimer orig_nt_create_timer;
    pfn_NtCreateTimer2 orig_nt_create_timer2;
    pfn_NtSetTimer orig_nt_set_timer;
    pfn_NtSetTimerEx orig_nt_set_timer_ex;
    pfn_NtCreateTransaction orig_nt_create_tx;
    pfn_NtRollbackTransaction orig_nt_rollback_tx;
    pfn_NtAdjustPrivilegesToken orig_nt_adjust_priv_token;
    pfn_NtOpenProcessToken orig_nt_open_proc_token;
    pfn_NtOpenProcessTokenEx orig_nt_open_proc_token_ex;
    pfn_NtSetValueKey orig_nt_set_value_key;
    pfn_NtCreateKey orig_nt_create_key;
    pfn_NtDeleteKey orig_nt_delete_key;
    pfn_NtResumeProcess orig_nt_resume_process;
    pfn_RtlAdjustPrivilege orig_rtl_adjust_privilege;
    uint8_t *priv_ssn_slab;
    uint32_t priv_ssn_used;
    void    *pending_neut_targets[1024];
    uint32_t pending_neut_count;
    HMODULE mod_user32;
    HMODULE mod_win32u;
    HMODULE mod_advapi32;
    HMODULE mod_vcruntime140;
    DWORD tls_in_sym_gate;

    ptrdiff_t off_thread_eetop;
    ptrdiff_t off_jt_osthread;
    ptrdiff_t off_ost_tid;
    jvmtiEnv *ti;
    const struct jvmtiInterface_1_ *ti_api;
    lt_vm_t *vm;
    lt_ref gate_mirror_ref;
    void *allow_thread_ctrl_mid;
    void *allow_process_mid;
    void *allow_exit_mid;
    DWORD tls_in_gate;

    int hooked_ntdll;
    int hooked_jvm;
    int hooked_ntdll_exact;
    int hooked_win32_exact;
} lt_thread_guard_t;

static lt_thread_guard_t g_tguard;

#define LT_TG_SEALED_MAGIC 0x4C545447u
#define LT_MAX_OWN_VEHS 8



typedef struct {
    uint32_t        magic;
    uint32_t        reserved;
    DWORD           dbg_guard_pid;
    LONG            extra_range_count;
    LONG            own_veh_count;
    LONG            pad0;
    uintptr_t       self_text_base;
    size_t          self_text_size;
    uint8_t        *self_text_golden;
    size_t          self_text_golden_alloc;
    DWORD           prot_tids[LT_MAX_PROT_TIDS];
    PVOID           own_veh_handles[LT_MAX_OWN_VEHS];
    lt_prot_range_t extra_ranges[LT_MAX_EXTRA_PROT_RANGES];
} lt_tguard_sealed_t;
_Static_assert(sizeof(lt_tguard_sealed_t) <= 4096, "lt_tguard_sealed_t must fit in 4KB");

static lt_tguard_sealed_t *g_tg_sealed = NULL;
static volatile LONG g_tg_sealed_lock = 0;

#define LT_TG_RO_MAGIC 0x4C54524Fu

typedef struct {
    pfn_NtSuspendThread orig_nt_suspend_thread;
    pfn_NtSuspendProcess orig_nt_suspend_process;
    pfn_NtTerminateThread orig_nt_terminate_thread;
    pfn_NtSetContextThread orig_nt_set_context_thread;
    pfn_NtTerminateProcess orig_nt_terminate_process;
    pfn_NtProtectVirtualMemory orig_nt_protect_vm;
    pfn_NtWriteVirtualMemory orig_nt_write_vm;
    pfn_NtFreeVirtualMemory orig_nt_free_vm;
    pfn_NtOpenSection orig_nt_open_section;
    pfn_NtUnmapViewOfSection orig_nt_unmap_view;
    pfn_NtOpenProcess orig_nt_open_process;
    pfn_NtQueueApcThread orig_nt_queue_apc;
    pfn_NtQueueApcThreadEx orig_nt_queue_apc_ex;
    pfn_NtQueueApcThreadEx2 orig_nt_queue_apc_ex2;
    pfn_NtDuplicateObject orig_nt_duplicate_object;
    pfn_NtCreateThreadEx orig_nt_create_thread_ex;
    pfn_NtAssignProcessToJobObject orig_nt_assign_proc_job;
    pfn_NtSetInformationJobObject orig_nt_set_info_job;
    pfn_NtTerminateJobObject orig_nt_terminate_job;
    pfn_RtlAddVectoredExceptionHandler orig_rtl_add_veh;
    pfn_RtlRemoveVectoredExceptionHandler orig_rtl_remove_veh;
    pfn_RtlAddVectoredContinueHandler orig_rtl_add_vch;
    pfn_NtSetInformationThread orig_nt_set_info_thread;
    pfn_NtSetInformationProcess orig_nt_set_info_process;
    pfn_NtContinue orig_nt_continue;
    pfn_NtContinueEx orig_nt_continue_ex;
    pfn_NtOpenFile orig_nt_open_file;
    pfn_NtCreateFile orig_nt_create_file;
    pfn_NtCreateUserProcess orig_nt_create_user_process;
    pfn_NtCreateProcessEx orig_nt_create_process_ex;
    pfn_NtCreateProcess orig_nt_create_process;
    pfn_CreateFileW orig_kb_create_file_w;
    pfn_CreateFileW orig_k32_create_file_w;
    pfn_CreateProcessInternalW orig_kb_create_process_internal_w;
    pfn_CreateProcessW orig_kb_create_process_w;
    pfn_CreateProcessA orig_kb_create_process_a;
    pfn_CreateProcessW orig_k32_create_process_w;
    pfn_CreateProcessA orig_k32_create_process_a;
    pfn_CreateProcessAsUserW orig_adv_cp_as_user_w;
    pfn_CreateProcessAsUserA orig_adv_cp_as_user_a;
    pfn_CreateProcessWithLogonW orig_adv_cp_with_logon_w;
    pfn_CreateProcessWithTokenW orig_adv_cp_with_token_w;
    pfn_ExitProcess orig_k32_exit_process;
    pfn_ExitProcess orig_kb_exit_process;
    pfn_RtlExitUserProcess orig_rtl_exit_user_process;
    pfn_RaiseFailFastException orig_raise_fail_fast;
    pfn_c_exit orig_ucrt_exit;
    pfn_c_exit orig_ucrt_exit_fn;
    pfn_c_exit orig_ucrt_Exit_fn;
    pfn_c_exit orig_ucrt_quick_exit;
    pfn_c_abort orig_ucrt_abort;
    pfn_c_exit orig_msvcrt_exit;
    pfn_c_exit orig_msvcrt_exit_fn;
    pfn_c_abort orig_msvcrt_abort;
    pfn_JVM_SuspendThread orig_jvm_suspend_thread;
    pfn_JVM_StopThread orig_jvm_stop_thread;
    pfn_JVM_Halt orig_jvm_halt;
    pfn_JVM_Exit orig_jvm_exit;
    pfn_LdrLoadDll orig_ldr_load_dll;
    pfn_LdrGetDllHandle orig_ldr_get_dll_handle;
    pfn_LdrGetDllHandleEx orig_ldr_get_dll_handle_ex;
    pfn_SetDllDirectoryW orig_set_dll_dir_w;
    pfn_SetDllDirectoryA orig_set_dll_dir_a;
    pfn_AddDllDirectory orig_add_dll_dir;
    pfn_SetDefaultDllDirectories orig_set_default_dll_dirs;
    pfn_NtCreateSection orig_nt_create_section;
    pfn_NtCreateSectionEx orig_nt_create_section_ex;
    pfn_NtMapViewOfSection orig_nt_map_view;
    pfn_NtMapViewOfSectionEx orig_nt_map_view_ex;
    pfn_NtAllocateVirtualMemory orig_nt_alloc_vm;
    pfn_NtAllocateVirtualMemoryEx orig_nt_alloc_vm_ex;
    pfn_NtUnmapViewOfSectionEx orig_nt_unmap_view_ex;
    pfn_NtReadVirtualMemory orig_nt_read_vm;
    pfn_NtSetInformationVirtualMemory orig_nt_set_info_vm;
    pfn_NtCreateThread orig_nt_create_thread;
    pfn_NtAlertThread orig_nt_alert_thread;
    pfn_NtCreateJobObject orig_nt_create_job;
    pfn_NtRaiseException orig_nt_raise_exception;
    pfn_NtRaiseHardError orig_nt_raise_hard_error;
    pfn_NtCreateDebugObject orig_nt_create_debug_obj;
    pfn_NtDebugActiveProcess orig_nt_debug_active_proc;
    pfn_RtlCreateProcessParametersEx orig_rtl_create_proc_params_ex;
    pfn_RtlReportFatalFailure orig_rtl_report_fatal_failure;
    pfn_NtSetInformationFile orig_nt_set_info_file;
    pfn_NtDeleteFile orig_nt_delete_file;
    pfn_TerminateProcess orig_terminate_process;
    pfn_FatalExit orig_fatal_exit;
    pfn_UnhandledExceptionFilter orig_unhandled_ex_filter;
    pfn_SuspendThread orig_suspend_thread;
    pfn_TerminateThread orig_terminate_thread;
    pfn_WinExec orig_win_exec;
    pfn_EndTask orig_end_task;
    pfn_PostQuitMessage orig_post_quit_msg;
    pfn_DestroyWindow orig_destroy_window;
    pfn_SendMessageW orig_send_msg_w;
    pfn_SendMessageA orig_send_msg_a;
    pfn_PostMessageW orig_post_msg_w;
    pfn_PostMessageA orig_post_msg_a;
    pfn_PostThreadMessageW orig_post_thread_msg_w;
    pfn_PostThreadMessageA orig_post_thread_msg_a;
    pfn_SendNotifyMessageW orig_send_notify_msg_w;
    pfn_SendNotifyMessageA orig_send_notify_msg_a;
    pfn_SendMessageTimeoutW orig_send_msg_timeout_w;
    pfn_SendMessageTimeoutA orig_send_msg_timeout_a;
    pfn_SendMessageCallbackW orig_send_msg_callback_w;
    pfn_SendMessageCallbackA orig_send_msg_callback_a;
    pfn_ShowWindow orig_show_window;
    pfn_invoke_watson orig_ucrt_invoke_watson;
    pfn_invoke_watson orig_msvcrt_invoke_watson;
    pfn_GetProcAddress orig_kb_get_proc_address;
    pfn_GetProcAddress orig_k32_get_proc_address;
    pfn_LdrGetProcedureAddressForCaller orig_ldr_get_proc_addr_caller;
    pfn_LdrGetProcedureAddress orig_ldr_get_proc_addr;
    pfn_TpAllocWork orig_tp_alloc_work;
    pfn_TpAllocTimer orig_tp_alloc_timer;
    pfn_TpAllocWait orig_tp_alloc_wait;
    pfn_TpAllocIoCompletion orig_tp_alloc_io;
    pfn_RtlQueueWorkItem orig_rtl_queue_work_item;
    pfn_VirtualAlloc2 orig_kb_virtual_alloc2;
    pfn_MapViewOfFileEx orig_kb_map_view_ex;
    pfn_HeapCreate orig_kb_heap_create;
    pfn_RtlCreateHeap orig_rtl_create_heap;
    pfn_CreateWindowExW orig_u32_create_window_w;
    pfn_CreateWindowExA orig_u32_create_window_a;
    pfn_SetParent orig_u32_set_parent;
    pfn_SetWindowLongPtrW orig_u32_set_window_long_ptr_w;
    pfn_SetWindowLongPtrA orig_u32_set_window_long_ptr_a;
    pfn_c_terminate orig_ucrt_terminate;
    pfn_c_terminate orig_vcr_std_terminate;
    pfn_ShellExecuteW orig_shell_exec_w;
    pfn_ShellExecuteA orig_shell_exec_a;
    pfn_ShellExecuteExW orig_shell_exec_ex_w;
    pfn_ShellExecuteExA orig_shell_exec_ex_a;
    pfn_CreateTimerQueueTimer orig_create_timer_queue_timer;
    pfn_NtOpenThread orig_nt_open_thread;
    pfn_NtGetContextThread orig_nt_get_context_thread;
    pfn_NtCreateProcessStateChange orig_nt_create_proc_state_chg;
    pfn_NtChangeProcessState orig_nt_change_proc_state;
    pfn_NtCreateThreadStateChange orig_nt_create_thr_state_chg;
    pfn_NtChangeThreadState orig_nt_change_thr_state;
    pfn_RtlCreateUserThread orig_rtl_create_user_thread;
    pfn_NtAlertResumeThread orig_nt_alert_resume_thread;
    pfn_NtAlertThreadByThreadId orig_nt_alert_thread_by_tid;
    pfn_NtTestAlert orig_nt_test_alert;
    pfn_NtImpersonateThread orig_nt_impersonate_thread;
    pfn_NtSetInformationToken orig_nt_set_info_token;
    pfn_NtSetInformationObject orig_nt_set_info_object;
    pfn_NtSetSecurityObject orig_nt_set_security_object;
    pfn_NtDeviceIoControlFile orig_nt_device_ioctl;
    pfn_NtFsControlFile orig_nt_fs_ctrl_file;
    pfn_NtLoadDriver orig_nt_load_driver;
    pfn_NtUnloadDriver orig_nt_unload_driver;
    pfn_NtSystemDebugControl orig_nt_sys_debug_ctrl;
    pfn_NtSetSystemInformation orig_nt_set_sys_info;
    pfn_NtShutdownSystem orig_nt_shutdown_sys;
    pfn_NtFlushInstructionCache orig_nt_flush_icache;
    pfn_NtAllocateUserPhysicalPages orig_nt_alloc_phys_pages;
    pfn_NtMapUserPhysicalPages orig_nt_map_phys_pages;
    pfn_NtMapUserPhysicalPagesScatter orig_nt_map_phys_scatter;
    pfn_NtExtendSection orig_nt_extend_section;
    pfn_NtCreateEnclave orig_nt_create_enclave;
    pfn_NtLoadEnclaveData orig_nt_load_enclave_data;
    pfn_NtInitializeEnclave orig_nt_init_enclave;
    pfn_NtWriteFile orig_nt_write_file;
    pfn_RtlRestoreContext orig_rtl_restore_context;
    pfn_LdrUnloadDll orig_ldr_unload_dll;
    pfn_LdrAddDllDirectory orig_ldr_add_dll_dir;
    pfn_LdrSetDllDirectory orig_ldr_set_dll_dir;
    pfn_LdrSetDefaultDllDirectories orig_ldr_set_default_dll_dirs;
    pfn_LdrRegisterDllNotification orig_ldr_reg_dll_notif;
    pfn_RtlCreateUserProcess orig_rtl_create_user_proc;
    pfn_RtlCreateUserProcessEx orig_rtl_create_user_proc_ex;
    pfn_RtlAddFunctionTable orig_rtl_add_func_table;
    pfn_RtlInstallFunctionTableCallback orig_rtl_install_func_table_cb;
    pfn_RtlDeleteFunctionTable orig_rtl_delete_func_table;
    pfn_NtDebugContinue orig_nt_debug_continue;
    pfn_NtRemoveProcessDebug orig_nt_remove_proc_debug;
    pfn_NtSetInformationDebugObject orig_nt_set_info_debug_obj;
    pfn_NtWaitForDebugEvent orig_nt_wait_debug_event;
    pfn_TpAllocAlpcCompletion orig_tp_alloc_alpc;
    pfn_TpAllocAlpcCompletion orig_tp_alloc_alpc_ex;
    pfn_TpAllocJobNotification orig_tp_alloc_job_notif;
    pfn_TpSimpleTryPost orig_tp_simple_try_post;
    pfn_RtlRegisterWait orig_rtl_register_wait;
    pfn_RtlCreateTimer orig_rtl_create_timer;
    pfn_RtlCreateTimerQueue orig_rtl_create_timer_queue;
    pfn_NtCreateTimer orig_nt_create_timer;
    pfn_NtCreateTimer2 orig_nt_create_timer2;
    pfn_NtSetTimer orig_nt_set_timer;
    pfn_NtSetTimerEx orig_nt_set_timer_ex;
    pfn_NtCreateTransaction orig_nt_create_tx;
    pfn_NtRollbackTransaction orig_nt_rollback_tx;
    pfn_NtAdjustPrivilegesToken orig_nt_adjust_priv_token;
    pfn_NtOpenProcessToken orig_nt_open_proc_token;
    pfn_NtOpenProcessTokenEx orig_nt_open_proc_token_ex;
    pfn_NtSetValueKey orig_nt_set_value_key;
    pfn_NtCreateKey orig_nt_create_key;
    pfn_NtDeleteKey orig_nt_delete_key;
    pfn_NtResumeProcess orig_nt_resume_process;
    pfn_RtlAdjustPrivilege orig_rtl_adjust_privilege;
} lt_tg_origs_t;




typedef union {
    struct {
        uint32_t            magic;
        uint32_t            gate_bound;
        lt_tguard_sealed_t *sealed;
        uintptr_t           self_base;
        size_t              self_size;
        DWORD               self_pdata_rva;
        DWORD               self_pdata_count;
        HMODULE             mod_self;
        HMODULE             mod_exe;
        HMODULE             mod_jvm;
        HMODULE             mod_java;
        HMODULE             mod_instrument;
        HMODULE             mod_ntdll;
        HMODULE             mod_kernel32;
        HMODULE             mod_kernelbase;
        HMODULE             mod_ucrtbase;
        HMODULE             mod_msvcrt;
        void               *shield_own_ti;
        void               *shield_head_slot;
        uintptr_t           shield_veh_head_page;
        uintptr_t           shield_veh_own_page1;
        uintptr_t           shield_veh_own_page2;
        uintptr_t           shield_self_base;
        size_t              shield_self_size;
        LONG                shield_veh_armed;
        LONG                shield_pad;
        void               *shield_saved_cflh;
        void               *shield_ro_vtables;
        void               *vault_ro_ptr;
        uintptr_t           priv_ssn_slab_base;
        size_t              priv_ssn_slab_size;
        uintptr_t           mg_slab_base;
        size_t              mg_slab_size;
        lt_ref              gate_mirror_ref;
        void               *allow_thread_ctrl_mid;
        void               *allow_process_mid;
        void               *allow_exit_mid;
        HANDLE              dbg_guard_handle;
        DWORD               dbg_guard_pid;
        uint64_t            fastfail_magic;
        uint64_t            fatal_exit_token;
        LONG                own_jar_locked;
        LONG                boot_jar_baseline_ready;
        uint64_t            boot_jar_full_size;
        uint8_t             boot_jar_full_sha256[32];
        wchar_t             own_jar_wpath[1024];
        lt_tg_origs_t       orig;
    } s;
    uint8_t pad[8192];
} lt_tg_ro_anchor_t;

_Static_assert(sizeof(lt_tg_ro_anchor_t) == 8192, "lt_tg_ro_anchor_t must fit in 8KB");
static lt_tg_ro_anchor_t g_tg_ro_anchor __attribute__((aligned(4096)));
static volatile LONG g_tg_ro_lock = 0;

#define LT_ORIG(field) \
    ((g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.orig.field) \
        ? g_tg_ro_anchor.s.orig.field : g_tguard.field)

#define LT_MOD(field) \
    ((g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.field) \
        ? g_tg_ro_anchor.s.field : g_tguard.field)

static int lt_spin_try_acquire(volatile LONG *lock) {
    LONG myTid = (LONG)GetCurrentThreadId();
    LONG cur;
    if (myTid == 0) myTid = 4;
    if (InterlockedCompareExchange(lock, myTid, 0) == 0) return 1;
    cur = InterlockedCompareExchange(lock, 0, 0);
    if ((cur & 3) != 0 && InterlockedCompareExchange(lock, myTid, cur) == cur) {
        return 1;
    }
    return 0;
}


static int lt_spin_acquire(volatile LONG *lock) {
    LONG myTid = (LONG)GetCurrentThreadId();
    int spins = 0;
    ULONGLONG startMs = 0;
    if (myTid == 0) myTid = 4;
    if (InterlockedCompareExchange(lock, 0, 0) == myTid) return 0;
    while (InterlockedCompareExchange(lock, myTid, 0) != 0) {
        LONG cur = InterlockedCompareExchange(lock, 0, 0);
        if (cur == myTid) return 0;
        if (spins < 1024) {
            YieldProcessor();
            spins++;
            continue;
        }
        if (startMs == 0) {
            startMs = GetTickCount64();
        }
        SwitchToThread();

        if ((cur & 3) != 0 && (GetTickCount64() - startMs) >= 20ULL) {
            if (InterlockedCompareExchange(lock, myTid, cur) == cur) {
                return 1;
            }
        }
    }
    return 1;
}

static void lt_spin_release(volatile LONG *lock) {
    LONG myTid = (LONG)GetCurrentThreadId();
    if (myTid == 0) myTid = 4;
    InterlockedCompareExchange(lock, 0, myTid);
}

static int lt_busy_ts_is_active(volatile LONG64 *busy_ts) {
    if (!busy_ts) return 0;
    LONG64 v = InterlockedCompareExchange64(busy_ts, 0, 0);
    if (v == 0) return 0;
    ULONGLONG now = GetTickCount64();
    ULONGLONG start = (ULONGLONG)v;
    return (now >= start && (now - start) < 100ULL) ? 1 : 0;
}


static DWORD lt_tls_ensure_slot_p1(volatile LONG *slot_p1) {
    LONG cur = InterlockedCompareExchange(slot_p1, 0, 0);
    if (cur > 0) return (DWORD)(cur - 1);
    DWORD s = TlsAlloc();
    if (s == TLS_OUT_OF_INDEXES) return TLS_OUT_OF_INDEXES;
    if (InterlockedCompareExchange(slot_p1, (LONG)(s + 1u), 0) != 0) {
        TlsFree(s);
        cur = InterlockedCompareExchange(slot_p1, 0, 0);
        return cur > 0 ? (DWORD)(cur - 1) : TLS_OUT_OF_INDEXES;
    }
    return s;
}

static int lt_ro_anchor_begin_write(void) {
    DWORD oldp = 0;
    lt_spin_acquire(&g_tg_ro_lock);
    if (!lt_vm_protect(&g_tg_ro_anchor, sizeof(g_tg_ro_anchor), PAGE_READWRITE, &oldp)) {
        lt_spin_release(&g_tg_ro_lock);
        return 0;
    }
    return 1;
}

static void lt_ro_anchor_end_write(void) {
    DWORD tmp = 0;
    g_tg_ro_anchor.s.magic = LT_TG_RO_MAGIC;
    MemoryBarrier();
    lt_vm_protect(&g_tg_ro_anchor, sizeof(g_tg_ro_anchor), PAGE_READONLY, &tmp);
    lt_spin_release(&g_tg_ro_lock);
}

static lt_tguard_sealed_t *lt_get_sealed_vault(void) {
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.sealed != NULL) {
        return g_tg_ro_anchor.s.sealed;
    }
    return g_tg_sealed;
}

static void lt_tg_sealed_acquire(void) {
    lt_spin_acquire(&g_tg_sealed_lock);
}

static void lt_tg_sealed_release(void) {
    lt_spin_release(&g_tg_sealed_lock);
}

static lt_tguard_sealed_t *lt_tg_sealed_ensure_writable_locked(void) {
    DWORD oldp = 0;
    lt_tguard_sealed_t *cur = lt_get_sealed_vault();
    if (cur == NULL) {
        lt_tguard_sealed_t *v = (lt_tguard_sealed_t *)lt_vm_alloc(
                NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!v) return NULL;
        memset(v, 0, sizeof(*v));
        v->magic = LT_TG_SEALED_MAGIC;
        MemoryBarrier();
        g_tg_sealed = v;
        if (lt_ro_anchor_begin_write()) {
            g_tg_ro_anchor.s.sealed = v;
            lt_ro_anchor_end_write();
        }
        return v;
    }
    if (g_tg_sealed != cur) g_tg_sealed = cur;
    if (!lt_vm_protect(cur, 4096, PAGE_READWRITE, &oldp)) {
        return NULL;
    }
    return cur;
}

static void lt_tg_sealed_reseal_locked(void) {
    DWORD tmp = 0;
    lt_tguard_sealed_t *cur = lt_get_sealed_vault();
    if (cur != NULL) {
        MemoryBarrier();
        lt_vm_protect(cur, 4096, PAGE_READONLY, &tmp);
    }
}

static uintptr_t lt_tguard_get_sealed_prot_tids_addr(void) {
    uintptr_t addr = 0;
    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (v) {
        addr = (uintptr_t)&v->prot_tids[0];
        lt_tg_sealed_reseal_locked();
    }
    lt_tg_sealed_release();
    return addr;
}

static void lt_tguard_seal_self_bounds(uintptr_t base, size_t size, HMODULE mod_self) {
    if (lt_ro_anchor_begin_write()) {
        if (base >= 0x10000ULL && size > 0) {
            g_tg_ro_anchor.s.self_base = base;
            g_tg_ro_anchor.s.self_size = size;
        }
        if (mod_self != NULL) {
            g_tg_ro_anchor.s.mod_self = mod_self;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_self_pdata(DWORD pdRva, DWORD pdCount) {
    if (pdRva == 0 || pdCount == 0) return;
    g_tguard.self_pdata_rva = pdRva;
    g_tguard.self_pdata_count = pdCount;
    if (lt_ro_anchor_begin_write()) {
        g_tg_ro_anchor.s.self_pdata_rva = pdRva;
        g_tg_ro_anchor.s.self_pdata_count = pdCount;
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_dbg_guard_info(DWORD pid, HANDLE hGuard, uint64_t magic) {
    if (lt_ro_anchor_begin_write()) {
        g_tg_ro_anchor.s.dbg_guard_pid = pid;
        g_tg_ro_anchor.s.dbg_guard_handle = hGuard;
        if (magic != 0) {
            g_tg_ro_anchor.s.fastfail_magic = magic;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_fatal_exit_token(uint64_t tok) {
    if (tok == 0ULL) return;
    if (lt_ro_anchor_begin_write()) {
        if (g_tg_ro_anchor.s.fatal_exit_token == 0ULL) {
            g_tg_ro_anchor.s.fatal_exit_token = tok;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_own_jar_path(const wchar_t *wpath) {
    if (!wpath || !wpath[0]) return;
    if (lt_ro_anchor_begin_write()) {
        if (g_tg_ro_anchor.s.own_jar_locked == 0) {
            size_t n = wcslen(wpath);
            if (n > 1020) n = 1020;
            memcpy(g_tg_ro_anchor.s.own_jar_wpath, wpath, n * sizeof(wchar_t));
            g_tg_ro_anchor.s.own_jar_wpath[n] = L'\0';
            g_tg_ro_anchor.s.own_jar_locked = 1;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_jar_baseline(uint64_t fsize, const uint8_t sha[32]) {
    if (!sha || fsize == 0) return;
    if (lt_ro_anchor_begin_write()) {
        if (g_tg_ro_anchor.s.boot_jar_baseline_ready == 0) {
            g_tg_ro_anchor.s.boot_jar_full_size = fsize;
            memcpy(g_tg_ro_anchor.s.boot_jar_full_sha256, sha, 32);
            g_tg_ro_anchor.s.boot_jar_baseline_ready = 1;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_shield_anchor(
        void *own_ti, void *head_slot,
        uintptr_t veh_head_page, uintptr_t veh_own_page1, uintptr_t veh_own_page2,
        uintptr_t self_base, size_t self_size, LONG veh_armed) {
    if (lt_ro_anchor_begin_write()) {
        if (own_ti) g_tg_ro_anchor.s.shield_own_ti = own_ti;
        if (head_slot) g_tg_ro_anchor.s.shield_head_slot = head_slot;
        if (veh_head_page) g_tg_ro_anchor.s.shield_veh_head_page = veh_head_page;
        if (veh_own_page1) g_tg_ro_anchor.s.shield_veh_own_page1 = veh_own_page1;
        if (veh_own_page2) g_tg_ro_anchor.s.shield_veh_own_page2 = veh_own_page2;
        if (self_base >= 0x10000ULL && self_size > 0) {
            g_tg_ro_anchor.s.shield_self_base = self_base;
            g_tg_ro_anchor.s.shield_self_size = self_size;
        }
        if (veh_armed) g_tg_ro_anchor.s.shield_veh_armed = 1;
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_shield_extras(void *saved_cflh, void *ro_vtables) {
    if (lt_ro_anchor_begin_write()) {
        if (saved_cflh) g_tg_ro_anchor.s.shield_saved_cflh = saved_cflh;
        if (ro_vtables) g_tg_ro_anchor.s.shield_ro_vtables = ro_vtables;
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_vault_ro(void *vault_ro) {
    if (!vault_ro) return;
    if (lt_ro_anchor_begin_write()) {
        g_tg_ro_anchor.s.vault_ro_ptr = vault_ro;
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_stub_slab(
        uintptr_t priv_base, size_t priv_size, uintptr_t mg_base, size_t mg_size) {
    if (lt_ro_anchor_begin_write()) {
        if (priv_base >= 0x10000ULL && priv_size > 0) {
            g_tg_ro_anchor.s.priv_ssn_slab_base = priv_base;
            g_tg_ro_anchor.s.priv_ssn_slab_size = priv_size;
        }
        if (mg_base >= 0x10000ULL && mg_size > 0) {
            g_tg_ro_anchor.s.mg_slab_base = mg_base;
            g_tg_ro_anchor.s.mg_slab_size = mg_size;
        }
        lt_ro_anchor_end_write();
    }
}

static void lt_tguard_seal_module_handles(void) {
    if (lt_ro_anchor_begin_write()) {
        if (g_tguard.mod_self) g_tg_ro_anchor.s.mod_self = g_tguard.mod_self;
        if (g_tguard.mod_exe) g_tg_ro_anchor.s.mod_exe = g_tguard.mod_exe;
        if (g_tguard.mod_jvm) g_tg_ro_anchor.s.mod_jvm = g_tguard.mod_jvm;
        if (g_tguard.mod_java) g_tg_ro_anchor.s.mod_java = g_tguard.mod_java;
        if (g_tguard.mod_instrument) g_tg_ro_anchor.s.mod_instrument = g_tguard.mod_instrument;
        if (g_tguard.mod_ntdll) g_tg_ro_anchor.s.mod_ntdll = g_tguard.mod_ntdll;
        if (g_tguard.mod_kernel32) g_tg_ro_anchor.s.mod_kernel32 = g_tguard.mod_kernel32;
        if (g_tguard.mod_kernelbase) g_tg_ro_anchor.s.mod_kernelbase = g_tguard.mod_kernelbase;
        if (g_tguard.mod_ucrtbase) g_tg_ro_anchor.s.mod_ucrtbase = g_tguard.mod_ucrtbase;
        if (g_tguard.mod_msvcrt) g_tg_ro_anchor.s.mod_msvcrt = g_tguard.mod_msvcrt;
        lt_ro_anchor_end_write();
    }
}

static DWORD lt_get_sealed_dbg_guard_pid(void) {
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.dbg_guard_pid != 0) {
        return g_tg_ro_anchor.s.dbg_guard_pid;
    }
    lt_tguard_sealed_t *v = lt_get_sealed_vault();
    if (v != NULL && v->magic == LT_TG_SEALED_MAGIC && v->dbg_guard_pid != 0) {
        return v->dbg_guard_pid;
    }
    return g_tguard.dbg_guard_pid;
}

static DWORD lt_ro_get_dbg_guard_pid(void) {
    return lt_get_sealed_dbg_guard_pid();
}

static HANDLE lt_ro_get_dbg_guard_handle(void) {
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.dbg_guard_handle != NULL) {
        return g_tg_ro_anchor.s.dbg_guard_handle;
    }
    return NULL;
}

static uint64_t lt_ro_get_fastfail_magic(void) {
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.fastfail_magic != 0) {
        return g_tg_ro_anchor.s.fastfail_magic;
    }
    return 0;
}

static int lt_ro_copy_prot_tids(DWORD *out, int max_out) {
    int n = 0;
    if (!out || max_out <= 0) return 0;
    lt_tguard_sealed_t *v = lt_get_sealed_vault();
    if (v != NULL && v->magic == LT_TG_SEALED_MAGIC) {
        for (int i = 0; i < LT_MAX_PROT_TIDS && n < max_out; ++i) {
            if (v->prot_tids[i] != 0) {
                out[n++] = v->prot_tids[i];
            }
        }
        return n;
    }
    for (int i = 0; i < LT_MAX_PROT_TIDS && n < max_out; ++i) {
        DWORD tid = (DWORD)InterlockedCompareExchange(&g_tguard.prot_tids[i], 0, 0);
        if (tid != 0) out[n++] = tid;
    }
    return n;
}

static void lt_tguard_set_dbg_guard_pid(DWORD pid) {
    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (v) {
        v->dbg_guard_pid = pid;
        lt_tg_sealed_reseal_locked();
    }
    lt_tg_sealed_release();
}

static void lt_register_own_veh_handle(PVOID h) {
    if (!h) return;
    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (v) {
        int dup = 0;
        for (LONG i = 0; i < v->own_veh_count && i < LT_MAX_OWN_VEHS; ++i) {
            if (v->own_veh_handles[i] == h) { dup = 1; break; }
        }
        if (!dup && v->own_veh_count < LT_MAX_OWN_VEHS) {
            v->own_veh_handles[v->own_veh_count++] = h;
        }
        lt_tg_sealed_reseal_locked();
    }
    lt_tg_sealed_release();
}

static int lt_is_own_veh_handle(PVOID h) {
    lt_tguard_sealed_t *v = lt_get_sealed_vault();
    if (!h || !v || v->magic != LT_TG_SEALED_MAGIC) return 0;
    LONG cnt = v->own_veh_count;
    if (cnt > LT_MAX_OWN_VEHS) cnt = LT_MAX_OWN_VEHS;
    for (LONG i = 0; i < cnt; ++i) {
        if (v->own_veh_handles[i] == h) return 1;
    }
    return 0;
}

static void lt_register_protected_range(uintptr_t base, size_t size, DWORD desired_prot);

static void lt_capture_self_text_golden(uintptr_t textBase, size_t textSize) {
    if (textBase < 0x10000ULL || textSize < 64u || textSize > 8u * 1024u * 1024u) return;
    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (!v) { lt_tg_sealed_release(); return; }
    if (v->self_text_golden != NULL) {
        lt_tg_sealed_reseal_locked();
        lt_tg_sealed_release();
        return;
    }
    size_t allocSz = (textSize + 0xFFFu) & ~(size_t)0xFFFu;
    uint8_t *copy = (uint8_t *)lt_vm_alloc(NULL, allocSz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (copy) {
        DWORD tmp = 0;
        memcpy(copy, (const void *)textBase, textSize);
        lt_vm_protect(copy, allocSz, PAGE_READONLY, &tmp);
        v->self_text_base = textBase;
        v->self_text_size = textSize;
        v->self_text_golden = copy;
        v->self_text_golden_alloc = allocSz;
    }
    lt_tg_sealed_reseal_locked();
    lt_tg_sealed_release();
    if (copy) {
        lt_register_protected_range((uintptr_t)copy, allocSz, PAGE_READONLY);
    }
}

static UINT lt_verify_and_heal_self_text(void) {
    lt_tguard_sealed_t *v = lt_get_sealed_vault();
    UINT healed = 0;
    if (!v || v->magic != LT_TG_SEALED_MAGIC || !v->self_text_golden || !v->self_text_base || !v->self_text_size) {
        return 0;
    }
    if (memcmp((const void *)v->self_text_base, v->self_text_golden, v->self_text_size) == 0) {
        return 0;
    }

    size_t off = 0;
    while (off < v->self_text_size) {
        size_t chunk = v->self_text_size - off;
        if (chunk > 4096u) chunk = 4096u;
        uint8_t *dst = (uint8_t *)(v->self_text_base + off);
        const uint8_t *src = v->self_text_golden + off;
        if (memcmp(dst, src, chunk) != 0) {
            DWORD oldp = 0, tmp = 0;
            if (lt_vm_protect(dst, chunk, PAGE_EXECUTE_READWRITE, &oldp)) {
                memcpy(dst, src, chunk);
                lt_vm_protect(dst, chunk, PAGE_EXECUTE_READ, &tmp);
                FlushInstructionCache(GetCurrentProcess(), dst, chunk);
                healed++;
            }
        }
        off += chunk;
    }
    return healed;
}

static void lt_tguard_bind_jvmti(jvmtiEnv *ti, const struct jvmtiInterface_1_ *api, lt_vm_t *vm) {
    g_tguard.ti = ti;
    g_tguard.ti_api = api;
    if (vm) g_tguard.vm = vm;
    lt_tls_ensure_slot_p1((volatile LONG *)&g_tguard.tls_in_gate);
}

static void lt_tguard_bind_gate(lt_ref mirror_ref, void *allow_proc_mid, void *allow_thr_mid, void *allow_exit_mid) {
    lt_tls_ensure_slot_p1((volatile LONG *)&g_tguard.tls_in_gate);
    g_tguard.allow_process_mid = allow_proc_mid;
    g_tguard.allow_thread_ctrl_mid = allow_thr_mid;
    g_tguard.allow_exit_mid = allow_exit_mid;
    MemoryBarrier();
    g_tguard.gate_mirror_ref = mirror_ref;
    if (lt_ro_anchor_begin_write()) {
        g_tg_ro_anchor.s.gate_mirror_ref = mirror_ref;
        g_tg_ro_anchor.s.allow_process_mid = allow_proc_mid;
        g_tg_ro_anchor.s.allow_thread_ctrl_mid = allow_thr_mid;
        g_tg_ro_anchor.s.allow_exit_mid = allow_exit_mid;
        if (mirror_ref && allow_exit_mid) {
            g_tg_ro_anchor.s.gate_bound = 1u;
        }
        lt_ro_anchor_end_write();
    }
}

static void __attribute__((noinline)) lt_fastfail_park_stub(void) {
    for (;;) {
        SleepEx(INFINITE, FALSE);
    }
}

static void lt_set_thread_offsets(ptrdiff_t off_eetop, ptrdiff_t off_osthread, ptrdiff_t off_tid) {
    g_tguard.off_thread_eetop = off_eetop;
    g_tguard.off_jt_osthread = off_osthread;
    g_tguard.off_ost_tid = off_tid;
}

static void lt_protect_tid(DWORD tid) {
    int i;
    int added = 0;
    if (tid == 0) return;
    for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
        LONG cur = InterlockedCompareExchange(&g_tguard.prot_tids[i], 0, 0);
        if ((DWORD)cur == tid) break;
        if (cur == 0 && InterlockedCompareExchange(&g_tguard.prot_tids[i], (LONG)tid, 0) == 0) { added = 1; break; }
    }
    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (v) {
        int found = 0;
        for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
            if (v->prot_tids[i] == tid) { found = 1; break; }
        }
        if (!found) {
            for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
                if (v->prot_tids[i] == 0) { v->prot_tids[i] = tid; added = 1; break; }
            }
        }
        lt_tg_sealed_reseal_locked();
    }
    lt_tg_sealed_release();
    if (added) {
        lt_seal_thread_dacl_by_tid(tid);
    }
}

static int lt_is_protected_tid(DWORD tid) {
    int i;
    lt_tguard_sealed_t *v;
    if (tid == 0) return 0;
    v = lt_get_sealed_vault();
    if (v != NULL && v->magic == LT_TG_SEALED_MAGIC) {
        for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
            if (v->prot_tids[i] == tid) return 1;
        }
    }
    for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
        LONG cur = InterlockedCompareExchange(&g_tguard.prot_tids[i], 0, 0);
        if (cur != 0 && (DWORD)cur == tid) return 1;
    }
    return 0;
}

static int lt_tguard_readable(const void *addr, size_t len) {
    uintptr_t cur = (uintptr_t)addr;
    size_t rem = len;
    if (!addr || len == 0 || cur < 0x10000ULL) return 0;
    while (rem > 0) {
        MEMORY_BASIC_INFORMATION mbi;
        size_t off, avail;
        if (!lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi))) return 0;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) return 0;
        off = (size_t)(cur - (uintptr_t)mbi.BaseAddress);
        if (off >= mbi.RegionSize) return 0;
        avail = mbi.RegionSize - off;
        if (avail >= rem) return 1;
        cur += avail;
        rem -= avail;
    }
    return 1;
}

static int lt_tguard_writable(const void *addr, size_t len) {
    uintptr_t cur = (uintptr_t)addr;
    size_t rem = len;
    if (!addr || len == 0 || cur < 0x10000ULL) return 0;
    while (rem > 0) {
        MEMORY_BASIC_INFORMATION mbi;
        DWORD bp;
        size_t off, avail;
        if (!lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi))) return 0;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) return 0;
        bp = mbi.Protect & 0xFFu;
        if (bp != PAGE_READWRITE && bp != PAGE_WRITECOPY
                && bp != PAGE_EXECUTE_READWRITE && bp != PAGE_EXECUTE_WRITECOPY) {
            return 0;
        }
        off = (size_t)(cur - (uintptr_t)mbi.BaseAddress);
        if (off >= mbi.RegionSize) return 0;
        avail = mbi.RegionSize - off;
        if (avail >= rem) return 1;
        cur += avail;
        rem -= avail;
    }
    return 1;
}

static void lt_extra_reg_acquire(void) {
    lt_spin_acquire(&g_tguard.extra_reg_lock);
}

static void lt_extra_reg_release(void) {
    lt_spin_release(&g_tguard.extra_reg_lock);
}

static void lt_register_protected_range_ex(uintptr_t base, size_t size, DWORD desired_prot, volatile LONG64 *busy_ts) {
    LONG cnt, i;
    uintptr_t aligned_base, aligned_end;
    size_t aligned_sz;
    if (base < 0x10000ULL || size == 0) return;
    aligned_base = base & ~(uintptr_t)0xFFFu;
    aligned_end = (base + size + 0xFFFu) & ~(uintptr_t)0xFFFu;
    if (aligned_end <= aligned_base) return;
    aligned_sz = (size_t)(aligned_end - aligned_base);
    if (desired_prot == 0) desired_prot = PAGE_EXECUTE_READ;
    lt_extra_reg_acquire();
    cnt = g_tguard.extra_range_count;
    if (cnt < 0) cnt = 0;
    if (cnt > LT_MAX_EXTRA_PROT_RANGES) cnt = LT_MAX_EXTRA_PROT_RANGES;
    int exists = 0;
    for (i = 0; i < cnt; ++i) {
        if (g_tguard.extra_ranges[i].base == aligned_base && g_tguard.extra_ranges[i].size == aligned_sz) {
            if (busy_ts) g_tguard.extra_ranges[i].busy_ts = busy_ts;
            exists = 1;
            break;
        }
    }
    if (!exists && cnt < LT_MAX_EXTRA_PROT_RANGES) {
        g_tguard.extra_ranges[cnt].base = aligned_base;
        g_tguard.extra_ranges[cnt].size = aligned_sz;
        g_tguard.extra_ranges[cnt].desired_prot = desired_prot;
        g_tguard.extra_ranges[cnt].busy_ts = busy_ts;
        MemoryBarrier();
        InterlockedExchange(&g_tguard.extra_range_count, cnt + 1);
    }
    lt_extra_reg_release();

    lt_tg_sealed_acquire();
    lt_tguard_sealed_t *v = lt_tg_sealed_ensure_writable_locked();
    if (v) {
        int sexists = 0;
        for (i = 0; i < v->extra_range_count && i < LT_MAX_EXTRA_PROT_RANGES; ++i) {
            if (v->extra_ranges[i].base == aligned_base && v->extra_ranges[i].size == aligned_sz) {
                if (busy_ts) v->extra_ranges[i].busy_ts = busy_ts;
                sexists = 1;
                break;
            }
        }
        if (!sexists && v->extra_range_count < LT_MAX_EXTRA_PROT_RANGES) {
            LONG sc = v->extra_range_count;
            v->extra_ranges[sc].base = aligned_base;
            v->extra_ranges[sc].size = aligned_sz;
            v->extra_ranges[sc].desired_prot = desired_prot;
            v->extra_ranges[sc].busy_ts = busy_ts;
            v->extra_range_count = sc + 1;
        }
        lt_tg_sealed_reseal_locked();
    }
    lt_tg_sealed_release();
}

static void lt_register_protected_range(uintptr_t base, size_t size, DWORD desired_prot) {
    lt_register_protected_range_ex(base, size, desired_prot, NULL);
}

static int lt_is_extra_protected_range(const void *addr, size_t size) {
    uintptr_t lo, hi;
    LONG cnt, i;
    lt_tguard_sealed_t *v;
    if (!addr) return 0;
    lo = (uintptr_t)addr;
    hi = lo + (size > 0 ? size : 1u);
    if (hi < lo) hi = ~(uintptr_t)0;
    {
        uintptr_t alo = (uintptr_t)&g_tg_ro_anchor;
        uintptr_t ahi = alo + sizeof(g_tg_ro_anchor);
        if (lo < ahi && hi > alo) return 1;
    }
    v = lt_get_sealed_vault();
    if (v != NULL) {
        uintptr_t vlo = (uintptr_t)v;
        uintptr_t vhi = vlo + 4096u;
        if (lo < vhi && hi > vlo) return 1;
        if (v->magic == LT_TG_SEALED_MAGIC) {
            LONG scnt = v->extra_range_count;
            if (scnt > LT_MAX_EXTRA_PROT_RANGES) scnt = LT_MAX_EXTRA_PROT_RANGES;
            for (i = 0; i < scnt; ++i) {
                uintptr_t rlo = v->extra_ranges[i].base;
                uintptr_t rhi = rlo + v->extra_ranges[i].size;
                if (lo < rhi && hi > rlo) return 1;
            }
        }
    }
    cnt = InterlockedCompareExchange(&g_tguard.extra_range_count, 0, 0);
    if (cnt > LT_MAX_EXTRA_PROT_RANGES) cnt = LT_MAX_EXTRA_PROT_RANGES;
    for (i = 0; i < cnt; ++i) {
        uintptr_t rlo = g_tguard.extra_ranges[i].base;
        uintptr_t rhi = rlo + g_tguard.extra_ranges[i].size;
        if (lo < rhi && hi > rlo) return 1;
    }
    return 0;
}

static int lt_extra_range_denies_protect(const void *addr, size_t size, ULONG new_prot) {
    uintptr_t lo, hi;
    LONG cnt, i;
    lt_tguard_sealed_t *v;
    DWORD base_prot = new_prot & 0xFFu;
    int is_guard_or_na = (new_prot & (PAGE_NOACCESS | PAGE_GUARD)) != 0 || base_prot == PAGE_NOACCESS;
    if (!addr) return 0;
    lo = (uintptr_t)addr;
    hi = lo + (size > 0 ? size : 1u);
    if (hi < lo) hi = ~(uintptr_t)0;
    {
        uintptr_t alo = (uintptr_t)&g_tg_ro_anchor;
        uintptr_t ahi = alo + sizeof(g_tg_ro_anchor);
        if (lo < ahi && hi > alo) {
            if (is_guard_or_na || base_prot != PAGE_READONLY) return 1;
        }
    }
    v = lt_get_sealed_vault();
    if (v != NULL) {
        uintptr_t vlo = (uintptr_t)v;
        uintptr_t vhi = vlo + 4096u;
        if (lo < vhi && hi > vlo) {
            if (is_guard_or_na || base_prot != PAGE_READONLY) return 1;
        }
        if (v->magic == LT_TG_SEALED_MAGIC) {
            LONG scnt = v->extra_range_count;
            if (scnt > LT_MAX_EXTRA_PROT_RANGES) scnt = LT_MAX_EXTRA_PROT_RANGES;
            for (i = 0; i < scnt; ++i) {
                uintptr_t rlo = v->extra_ranges[i].base;
                uintptr_t rhi = rlo + v->extra_ranges[i].size;
                if (lo < rhi && hi > rlo) {
                    DWORD want = v->extra_ranges[i].desired_prot & 0xFFu;
                    if (is_guard_or_na) return 1;
                    if (want == PAGE_READONLY) {
                        if (base_prot != PAGE_READONLY) return 1;
                    } else {
                        if (base_prot != PAGE_EXECUTE_READ && base_prot != PAGE_EXECUTE) return 1;
                    }
                }
            }
        }
    }
    cnt = InterlockedCompareExchange(&g_tguard.extra_range_count, 0, 0);
    if (cnt > LT_MAX_EXTRA_PROT_RANGES) cnt = LT_MAX_EXTRA_PROT_RANGES;
    for (i = 0; i < cnt; ++i) {
        uintptr_t rlo = g_tguard.extra_ranges[i].base;
        uintptr_t rhi = rlo + g_tguard.extra_ranges[i].size;
        if (lo < rhi && hi > rlo) {
            DWORD want = g_tguard.extra_ranges[i].desired_prot & 0xFFu;
            if (is_guard_or_na) return 1;
            if (want == PAGE_READONLY) {
                if (base_prot != PAGE_READONLY) return 1;
            } else {
                if (base_prot != PAGE_EXECUTE_READ && base_prot != PAGE_EXECUTE) return 1;
            }
        }
    }
    return 0;
}

static int lt_heal_extra_range(uintptr_t base, const void *data, size_t len) {
    LONG cnt, i;
    int ok = 0;
    if (base < 0x10000ULL || !data || len == 0 || !lt_tguard_readable(data, len)) return 0;
    lt_extra_reg_acquire();
    cnt = g_tguard.extra_range_count;
    for (i = 0; i < cnt; ++i) {
        uintptr_t rlo = g_tguard.extra_ranges[i].base;
        size_t rsz = g_tguard.extra_ranges[i].size;
        uintptr_t rhi = rlo + rsz;
        if (base == rlo && rsz >= len && rhi > rlo) {
            DWORD want = g_tguard.extra_ranges[i].desired_prot;
            DWORD oldp = 0, tmp = 0;
            if (lt_vm_protect((LPVOID)rlo, rsz, PAGE_EXECUTE_READWRITE, &oldp)) {
                memcpy((void *)base, data, len);
                lt_vm_protect((LPVOID)rlo, rsz, want, &tmp);
                FlushInstructionCache(GetCurrentProcess(), (LPCVOID)base, len);
                ok = 1;
            }
            break;
        }
    }
    lt_extra_reg_release();
    return ok;
}

static volatile LONG *g_lt_ext_veh_lock = NULL;
static volatile DWORD *g_lt_ext_veh_owner = NULL;
static volatile LONG g_lt_ks_ro_write_depth = 0;

static void lt_ks_ro_write_enter(void) {
    lt_extra_reg_acquire();
    InterlockedIncrement(&g_lt_ks_ro_write_depth);
    lt_extra_reg_release();
}

static void lt_ks_ro_write_leave(void) {
    InterlockedDecrement(&g_lt_ks_ro_write_depth);
}

static UINT lt_verify_extra_protected_ranges(void) {
    UINT healed = 0;

    if (lt_spin_try_acquire(&g_tg_ro_lock)) {
        if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC) {
            MEMORY_BASIC_INFORMATION ambi;
            if (lt_vm_query(&g_tg_ro_anchor, &ambi, sizeof(ambi)) && ambi.State == MEM_COMMIT
                    && ((ambi.Protect & 0xFFu) != PAGE_READONLY || (ambi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)) {
                DWORD oldp = 0;
                if (lt_vm_protect(&g_tg_ro_anchor, sizeof(g_tg_ro_anchor), PAGE_READONLY, &oldp)) healed++;
            }
            if (g_tg_ro_anchor.s.sealed != NULL && g_tg_sealed != g_tg_ro_anchor.s.sealed) {
                g_tg_sealed = g_tg_ro_anchor.s.sealed;
                healed++;
            }
        }
        lt_spin_release(&g_tg_ro_lock);
    }

    if (lt_spin_try_acquire(&g_tg_sealed_lock)) {
        lt_tguard_sealed_t *sv = lt_get_sealed_vault();
        if (sv != NULL && sv->magic == LT_TG_SEALED_MAGIC) {
            MEMORY_BASIC_INFORMATION vmbi;
            if (lt_vm_query(sv, &vmbi, sizeof(vmbi)) && vmbi.State == MEM_COMMIT
                    && ((vmbi.Protect & 0xFFu) != PAGE_READONLY || (vmbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)) {
                DWORD oldp = 0;
                if (lt_vm_protect(sv, 4096, PAGE_READONLY, &oldp)) healed++;
            }
            for (int t = 0; t < LT_MAX_PROT_TIDS; ++t) {
                DWORD stid = sv->prot_tids[t];
                if (stid != 0 && (DWORD)InterlockedCompareExchange(&g_tguard.prot_tids[t], 0, 0) != stid) {
                    InterlockedExchange(&g_tguard.prot_tids[t], (LONG)stid);
                    healed++;
                }
            }
            if (sv->extra_range_count > 0 && sv->extra_range_count <= LT_MAX_EXTRA_PROT_RANGES) {
                lt_extra_reg_acquire();
                LONG sc = sv->extra_range_count;
                if (g_tguard.extra_range_count < sc
                        || memcmp(g_tguard.extra_ranges, sv->extra_ranges, (size_t)sc * sizeof(lt_prot_range_t)) != 0) {
                    for (LONG k = 0; k < sc; ++k) g_tguard.extra_ranges[k] = sv->extra_ranges[k];
                    MemoryBarrier();
                    if (g_tguard.extra_range_count < sc) {
                        InterlockedExchange(&g_tguard.extra_range_count, sc);
                    }
                    healed++;
                }
                lt_extra_reg_release();
            }
        }
        lt_spin_release(&g_tg_sealed_lock);
    }
    LONG cnt = InterlockedCompareExchange(&g_tguard.extra_range_count, 0, 0);
    if (cnt < 0) cnt = 0;
    if (cnt > LT_MAX_EXTRA_PROT_RANGES) cnt = LT_MAX_EXTRA_PROT_RANGES;
    for (LONG i = 0; i < cnt; ++i) {
        int took_veh_lock = 0;
        lt_extra_reg_acquire();
        uintptr_t cur = g_tguard.extra_ranges[i].base;
        uintptr_t end = cur + g_tguard.extra_ranges[i].size;
        DWORD want = g_tguard.extra_ranges[i].desired_prot;
        volatile LONG64 *busy_ts = g_tguard.extra_ranges[i].busy_ts;
        if (lt_busy_ts_is_active(busy_ts)) {
            lt_extra_reg_release();
            continue;
        }

        if ((want & 0xFFu) == PAGE_READONLY && __atomic_load_n(&g_lt_ks_ro_write_depth, __ATOMIC_ACQUIRE) > 0) {
            lt_extra_reg_release();
            continue;
        }

        if ((want & 0xFFu) == PAGE_READONLY && g_lt_ext_veh_lock != NULL) {
            if (!lt_spin_try_acquire(g_lt_ext_veh_lock)) {
                lt_extra_reg_release();
                continue;
            }
            if (g_lt_ext_veh_owner != NULL) {
                *g_lt_ext_veh_owner = GetCurrentThreadId();
            }
            took_veh_lock = 1;
        }
        while (cur < end) {
            MEMORY_BASIC_INFORMATION mbi;
            uintptr_t r_end;
            if (!lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi))) break;
            r_end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
            if (r_end <= cur) break;
            if (r_end > end) r_end = end;
            if (mbi.State == MEM_COMMIT) {
                DWORD baseProt = mbi.Protect & 0xFFu;
                DWORD wantBase = want & 0xFFu;
                if (baseProt != wantBase || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
                    DWORD oldp = 0;
                    if (lt_vm_protect((LPVOID)cur, (SIZE_T)(r_end - cur), want, &oldp)) {
                        healed++;
                    }
                }
            }
            cur = r_end;
        }
        if (took_veh_lock) {
            if (g_lt_ext_veh_owner != NULL) {
                *g_lt_ext_veh_owner = 0;
            }
            lt_spin_release(g_lt_ext_veh_lock);
        }
        lt_extra_reg_release();
    }
    return healed;
}

static void lt_register_codeheap(uintptr_t mem_ptr, size_t low_off, size_t high_off) {
    LONG cnt, i;
    if (mem_ptr < 0x10000ULL || low_off > 0x200u || high_off > 0x200u) return;
    lt_extra_reg_acquire();
    cnt = g_tguard.codeheap_count;
    for (i = 0; i < cnt; ++i) {
        if (g_tguard.codeheaps[i].mem_ptr == mem_ptr) {
            lt_extra_reg_release();
            return;
        }
    }
    if (cnt < LT_MAX_CODEHEAPS) {
        g_tguard.codeheaps[cnt].mem_ptr = mem_ptr;
        g_tguard.codeheaps[cnt].low_off = low_off;
        g_tguard.codeheaps[cnt].high_off = high_off;
        g_tguard.codeheaps[cnt].scan_cursor = 0;
        MemoryBarrier();
        InterlockedExchange(&g_tguard.codeheap_count, cnt + 1);
    }
    lt_extra_reg_release();
}

static int lt_is_guarded_ssn(int32_t ssn, const int32_t *guarded, int n_guarded) {
    for (int i = 0; i < n_guarded; ++i) {
        if (guarded[i] == ssn) return 1;
    }
    return 0;
}




static UINT lt_scan_codecache_syscalls(int full_scan) {
    LONG cnt = InterlockedCompareExchange(&g_tguard.codeheap_count, 0, 0);
    int32_t guarded[32];
    int n_guarded;
    UINT neutralized = 0;
    size_t budget = full_scan ? (size_t)0x20000000u : (size_t)(256u * 1024u);
    if (cnt <= 0) return 0;
    if (full_scan) {
        LONG64 now_ms = (LONG64)GetTickCount64();
        LONG64 prev_ms = InterlockedCompareExchange64(&g_tguard.last_full_scan_ms, 0, 0);
        if (prev_ms > 0 && (now_ms - prev_ms) < 2000LL) {
            return 0;
        }
        InterlockedExchange64(&g_tguard.last_full_scan_ms, now_ms);
    }
    n_guarded = lt_vm_get_guarded_ssns(guarded, 32);

    for (LONG idx = 0; idx < cnt && budget > 0; ++idx) {
        lt_codeheap_t *ch = &g_tguard.codeheaps[idx];
        uintptr_t low = 0, high = 0, cur;
        if (!lt_tguard_readable((const void *)(ch->mem_ptr + ch->low_off), sizeof(uintptr_t))
                || !lt_tguard_readable((const void *)(ch->mem_ptr + ch->high_off), sizeof(uintptr_t))) {
            continue;
        }
        low = *(const uintptr_t *)(ch->mem_ptr + ch->low_off);
        high = *(const uintptr_t *)(ch->mem_ptr + ch->high_off);
        if (low < 0x10000ULL || high <= low || (high - low) > (1ULL << 34)) continue;

        cur = (full_scan || ch->scan_cursor < low || ch->scan_cursor >= high) ? low : ch->scan_cursor;
        while (cur < high && budget > 0) {
            MEMORY_BASIC_INFORMATION mbi;
            uintptr_t r_end, slice_end;
            if (!lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi))) break;
            r_end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
            if (r_end <= cur) break;
            if (r_end > high) r_end = high;

            if (mbi.State == MEM_COMMIT && ((mbi.Protect & 0xFFu) == PAGE_EXECUTE_READWRITE)
                    && (mbi.Protect & PAGE_GUARD) == 0) {
                size_t span = (size_t)(r_end - cur);
                if (span > budget) span = budget;
                slice_end = cur + span;

                uintptr_t pcur = cur;
                while (pcur < slice_end) {
                    uintptr_t pend = (pcur + 4096u) & ~(uintptr_t)0xFFFu;
                    if (pend <= pcur || pend > slice_end) pend = slice_end;
                    if (lt_is_extra_protected_range((const void *)pcur, (size_t)(pend - pcur))
                            || MH_IsProtectedRange((LPCVOID)pcur, (size_t)(pend - pcur))) {
                        pcur = pend;
                        continue;
                    }

                    uintptr_t run_end = pend;
                    while (run_end < slice_end) {
                        uintptr_t nxt = run_end + 4096u;
                        if (nxt > slice_end) nxt = slice_end;
                        if (lt_is_extra_protected_range((const void *)run_end, (size_t)(nxt - run_end))
                                || MH_IsProtectedRange((LPCVOID)run_end, (size_t)(nxt - run_end))) {
                            break;
                        }
                        run_end = nxt;
                    }
                    uint8_t *base = (uint8_t *)pcur;
                    size_t len = (size_t)(run_end - pcur);
                    for (size_t off = 5; off + 2 <= len; ++off) {
                        if (base[off] != 0x0Fu || base[off + 1] != 0x05u) continue;
                        if (base[off - 5] != 0xB8u || base[off - 2] != 0x00u || base[off - 1] != 0x00u) continue;
                        int32_t ssn = (int32_t)((uint32_t)base[off - 4] | ((uint32_t)base[off - 3] << 8));
                        int has_ret = (off + 2 < len && base[off + 2] == 0xC3u);
                        int hit = 0;

                        if (off >= 8) {
                            int is_mov_r10 = ((base[off - 8] == 0x4Cu && base[off - 7] == 0x8Bu && base[off - 6] == 0xD1u)
                                    || (base[off - 8] == 0x49u && base[off - 7] == 0x89u && base[off - 6] == 0xCAu));
                            if (is_mov_r10 && (has_ret || lt_is_guarded_ssn(ssn, guarded, n_guarded))) {
                                hit = 1;
                            }
                        }
                        if (!hit && has_ret && lt_is_guarded_ssn(ssn, guarded, n_guarded)) {
                            hit = 1;
                        }

                        if (hit) {
                            uint16_t expected16 = 0x050Fu;
                            if (__atomic_compare_exchange_n((uint16_t *)(base + off), &expected16, (uint16_t)0xD0F7u,
                                    0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
                                FlushInstructionCache(GetCurrentProcess(), base + off, 2);
                                InterlockedIncrement64(&g_tguard.neutralized_syscalls);
                                InterlockedIncrement64(&g_tguard.blocked_ops);
                                neutralized++;
                            }
                        }
                    }
                    pcur = run_end;
                }
                budget -= span;
                cur = slice_end;
            } else {
                cur = r_end;
            }
        }
        if (!full_scan) {
            if (cur >= high) {
                ch->scan_cursor = low;
            } else {

                ch->scan_cursor = (cur > low + 16u) ? (cur - 16u) : low;
            }
        }
    }
    return neutralized;
}

static int lt_addr_in_module(void *addr, HMODULE mod) {
    uintptr_t p, base;
    const IMAGE_DOS_HEADER *dos;
    const IMAGE_NT_HEADERS *nt;
    if (!addr || !mod) return 0;
    p = (uintptr_t)addr;
    base = (uintptr_t)mod;
    if (p < base) return 0;
    dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    nt = (const IMAGE_NT_HEADERS *)(base + (uintptr_t)dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    return p < base + (uintptr_t)nt->OptionalHeader.SizeOfImage;
}

static int lt_is_self_caller(void *retAddr);
static int lt_is_trusted_caller_addr(void *addr);

static int lt_is_system_runtime_caller(void *retAddr) {
    return lt_addr_in_module(retAddr, LT_MOD(mod_jvm))
        || lt_addr_in_module(retAddr, LT_MOD(mod_java))
        || lt_addr_in_module(retAddr, LT_MOD(mod_ntdll))
        || lt_addr_in_module(retAddr, LT_MOD(mod_kernel32))
        || lt_addr_in_module(retAddr, LT_MOD(mod_kernelbase))
        || lt_addr_in_module(retAddr, LT_MOD(mod_ucrtbase))
        || lt_addr_in_module(retAddr, LT_MOD(mod_msvcrt));
}

static int lt_is_win32_wrapper_addr(void *addr) {
    return lt_addr_in_module(addr, LT_MOD(mod_ntdll))
        || lt_addr_in_module(addr, LT_MOD(mod_kernelbase))
        || lt_addr_in_module(addr, LT_MOD(mod_kernel32));
}

static int lt_is_win32_or_crt_wrapper_addr(void *addr) {
    return lt_is_win32_wrapper_addr(addr)
        || lt_addr_in_module(addr, LT_MOD(mod_ucrtbase))
        || lt_addr_in_module(addr, LT_MOD(mod_msvcrt));
}


static PRUNTIME_FUNCTION lt_lookup_self_pdata_entry(DWORD64 rip, DWORD64 *outBase) {
    uintptr_t sb = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_base)
            ? g_tg_ro_anchor.s.self_base : g_tguard.self_base;
    size_t ssz = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_size)
            ? g_tg_ro_anchor.s.self_size : g_tguard.self_size;
    DWORD pdRva = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_pdata_rva)
            ? g_tg_ro_anchor.s.self_pdata_rva : g_tguard.self_pdata_rva;
    DWORD pdCnt = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_pdata_count)
            ? g_tg_ro_anchor.s.self_pdata_count : g_tguard.self_pdata_count;
    if (sb < 0x10000ULL || ssz < 0x1000u || !pdRva || !pdCnt) return NULL;
    if ((uintptr_t)rip < sb || (uintptr_t)rip >= sb + ssz) return NULL;
    DWORD rva = (DWORD)((uintptr_t)rip - sb);
    const RUNTIME_FUNCTION *tbl = (const RUNTIME_FUNCTION *)(sb + (size_t)pdRva);
    DWORD lo = 0, hi = pdCnt;
    while (lo < hi) {
        DWORD mid = lo + ((hi - lo) >> 1);
        if (rva < tbl[mid].BeginAddress) {
            hi = mid;
        } else if (rva >= tbl[mid].EndAddress) {
            lo = mid + 1u;
        } else {
            if (outBase) *outBase = (DWORD64)sb;
            return (PRUNTIME_FUNCTION)&tbl[mid];
        }
    }
    return NULL;
}

static int lt_is_own_leaf_stub_addr(void *addr) {
    uintptr_t p = (uintptr_t)addr;
    uintptr_t pBase = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.priv_ssn_slab_base >= 0x10000ULL)
            ? g_tg_ro_anchor.s.priv_ssn_slab_base : (uintptr_t)g_tguard.priv_ssn_slab;
    size_t pSize = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.priv_ssn_slab_size > 0)
            ? g_tg_ro_anchor.s.priv_ssn_slab_size : (pBase ? 16384u : 0u);
    if (!addr || p < 0x10000ULL) return 0;
    if (pBase >= 0x10000ULL && pSize > 0 && p >= pBase && (p - pBase) < pSize) {
        return 1;
    }
    if (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC
            && g_tg_ro_anchor.s.mg_slab_base >= 0x10000ULL
            && g_tg_ro_anchor.s.mg_slab_size > 0
            && p >= g_tg_ro_anchor.s.mg_slab_base
            && (p - g_tg_ro_anchor.s.mg_slab_base) < g_tg_ro_anchor.s.mg_slab_size) {
        return 1;
    }
    return 0;
}

static int lt_is_own_detour_frame(void *addr) {
    if (!addr || !lt_is_self_caller(addr)) return 0;
    size_t ssz = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_size)
            ? g_tg_ro_anchor.s.self_size : g_tguard.self_size;
    DWORD64 imgBase = 0;
    PRUNTIME_FUNCTION rf = lt_lookup_self_pdata_entry((DWORD64)(uintptr_t)addr, &imgBase);
    if (!rf || !imgBase || ssz < 0x1000u) return 0;
    for (int hop = 0; hop < 8 && rf; ++hop) {
        DWORD ud = rf->UnwindData;
        if ((ud & 1u) != 0) {
            DWORD parentRva = ud & ~1u;
            if ((size_t)parentRva + sizeof(RUNTIME_FUNCTION) > ssz) break;
            rf = (PRUNTIME_FUNCTION)((uintptr_t)imgBase + (size_t)parentRva);
            continue;
        }
        if ((size_t)ud + 4u > ssz) break;
        const uint8_t *ui = (const uint8_t *)((uintptr_t)imgBase + (size_t)ud);
        if (((ui[0] >> 3) & 0x4u) == 0) break;
        size_t chainOff = (size_t)ud + 4u + (size_t)(((uint32_t)ui[2] + 1u) & ~1u) * 2u;
        if (chainOff + sizeof(RUNTIME_FUNCTION) > ssz) break;
        rf = (PRUNTIME_FUNCTION)((uintptr_t)imgBase + chainOff);
    }
    if (!rf) return 0;
    return MH_IsOwnDetourFunction((LPCVOID)((uintptr_t)imgBase + (size_t)rf->BeginAddress)) ? 1 : 0;
}



static int lt_is_synthetic_hook_stub_addr(void *addr) {
    if (!addr) return 0;
    if (lt_is_own_leaf_stub_addr(addr)) return 1;
    if (MH_IsTrampolineAddress((LPCVOID)addr)) return 1;
    if (lt_is_own_detour_frame(addr)) return 1;
    return 0;
}




static __attribute__((noinline)) USHORT lt_capture_stack_backtrace(ULONG skip, ULONG maxF, void **frames) {
    if (!frames || maxF == 0) return 0;
    uintptr_t stackBase = 0, stackLimit = 0;
    __asm__ __volatile__("movq %%gs:0x08, %0" : "=r"(stackBase));
    __asm__ __volatile__("movq %%gs:0x10, %0" : "=r"(stackLimit));
    if (stackBase <= stackLimit || stackLimit < 0x10000ULL) return 0;

    CONTEXT ctx;
    memset(&ctx, 0, sizeof(ctx));
    RtlCaptureContext(&ctx);

    UNWIND_HISTORY_TABLE hist;
    memset(&hist, 0, sizeof(hist));

    USHORT captured = 0;
    ULONG depth = 0;
    ULONG effSkip = skip + 1u;
    ULONG maxSteps = effSkip + maxF + 8u;
    for (ULONG step = 0; step < maxSteps && captured < maxF; ++step) {
        DWORD64 rip = ctx.Rip;
        if (rip < 0x10000ULL || rip >= 0x00007FFFFFFF0000ULL) break;
        rip = (DWORD64)(uintptr_t)MH_TranslateTrampolineIP((LPCVOID)(uintptr_t)rip);
        ctx.Rip = rip;
        if (rip < 0x10000ULL || rip >= 0x00007FFFFFFF0000ULL) break;
        if (depth >= effSkip) {
            frames[captured++] = (void *)(uintptr_t)rip;
        }
        depth++;

        DWORD64 imgBase = 0;
        PRUNTIME_FUNCTION rf = lt_lookup_self_pdata_entry(rip, &imgBase);
        if (!rf) {
            rf = RtlLookupFunctionEntry(rip, &imgBase, &hist);
        }
        if (rf) {
            if (ctx.Rsp < (DWORD64)stackLimit || ctx.Rsp + 8ULL > (DWORD64)stackBase) break;
            PVOID hData = NULL;
            DWORD64 estFrame = 0;
            DWORD64 prevRsp = ctx.Rsp;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, imgBase, rip, rf, &ctx, &hData, &estFrame, NULL);
            if (ctx.Rsp <= prevRsp || ctx.Rsp > (DWORD64)stackBase || ctx.Rip < 0x10000ULL) break;
        } else {


            if (step == 0 || lt_is_self_caller((void *)(uintptr_t)rip)
                    || lt_is_own_leaf_stub_addr((void *)(uintptr_t)rip)
                    || lt_is_win32_or_crt_wrapper_addr((void *)(uintptr_t)rip)) {
                if (ctx.Rsp < (DWORD64)stackLimit || ctx.Rsp + 8ULL > (DWORD64)stackBase || (ctx.Rsp & 7ULL) != 0) break;
                DWORD64 retRip = *(const DWORD64 *)(uintptr_t)ctx.Rsp;
                ctx.Rsp += 8ULL;
                ctx.Rip = retRip;
                if (retRip < 0x10000ULL) break;
            } else {
                break;
            }
        }
    }
    return captured;
}


static void *lt_find_non_wrapper_caller(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (directCaller && !lt_is_win32_wrapper_addr(directCaller)) {
        return directCaller;
    }
    void *frames[48];
    USHORT n = lt_capture_stack_backtrace(1, 48, frames);
    int passedWrapper = 0;
    for (USHORT i = 0; i < n; ++i) {
        void *f = frames[i];
        if (!f) continue;
        if (!passedWrapper && lt_is_self_caller(f)) continue;
        if (lt_is_synthetic_hook_stub_addr(f)) continue;
        if (lt_is_win32_wrapper_addr(f)) {
            passedWrapper = 1;
            continue;
        }
        return f;
    }
    return NULL;
}




static int lt_is_pure_os_loader_thread_stack(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (!directCaller || !lt_addr_in_module(directCaller, LT_MOD(mod_ntdll))) {
        return 0;
    }
    void *frames[48];
    USHORT n = lt_capture_stack_backtrace(1, 48, frames);
    if (n < 2 || n >= 48) {
        return 0;
    }
    int passedWrapper = 0;
    int wrapperCount = 0;
    void *lastValid = NULL;
    for (USHORT i = 0; i < n; ++i) {
        void *f = frames[i];
        if (!f) continue;
        if (!passedWrapper && lt_is_self_caller(f)) continue;
        if (lt_is_synthetic_hook_stub_addr(f)) continue;
        if (lt_is_win32_wrapper_addr(f)) {
            passedWrapper = 1;
            wrapperCount++;
            lastValid = f;
            continue;
        }
        return 0;
    }
    return (wrapperCount >= 2 && lastValid && lt_addr_in_module(lastValid, LT_MOD(mod_ntdll))) ? 1 : 0;
}






static int lt_is_pure_os_wrapper_thread_stack(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (!directCaller || !lt_is_win32_or_crt_wrapper_addr(directCaller)) {
        return 0;
    }
    void *frames[48];
    USHORT n = lt_capture_stack_backtrace(1, 48, frames);
    if (n < 1 || n >= 48) {
        return 0;
    }
    int passedWrapper = 0;
    int wrapperCount = 0;
    void *lastValid = NULL;
    for (USHORT i = 0; i < n; ++i) {
        void *f = frames[i];
        if (!f) continue;
        if (!passedWrapper && lt_is_self_caller(f)) continue;
        if (lt_is_synthetic_hook_stub_addr(f)) continue;
        if (lt_is_win32_or_crt_wrapper_addr(f)) {
            passedWrapper = 1;
            wrapperCount++;
            lastValid = f;
            continue;
        }
        return 0;
    }
    return (wrapperCount >= 1 && lastValid && lt_addr_in_module(lastValid, LT_MOD(mod_ntdll))) ? 1 : 0;
}


static void *lt_find_non_crt_wrapper_caller(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (directCaller && !lt_is_win32_or_crt_wrapper_addr(directCaller)) {
        return directCaller;
    }
    void *frames[48];
    USHORT n = lt_capture_stack_backtrace(1, 48, frames);
    int passedWrapper = 0;
    for (USHORT i = 0; i < n; ++i) {
        void *f = frames[i];
        if (!f) continue;
        if (!passedWrapper && lt_is_self_caller(f)) continue;
        if (lt_is_synthetic_hook_stub_addr(f)) continue;
        if (lt_is_win32_or_crt_wrapper_addr(f)) {
            passedWrapper = 1;
            continue;
        }
        return f;
    }
    return NULL;
}

static DWORD lt_resolve_proc_pid(HANDLE h, int *out_unknown) {
    if (out_unknown) *out_unknown = 0;
    if (h == (HANDLE)(LONG_PTR)-1) return GetCurrentProcessId();
    if (h == NULL) return 0;
    DWORD pid = GetProcessId(h);
    if (pid != 0) return pid;
    {
        struct {
            LONG_PTR ExitStatus;
            PVOID PebBaseAddress;
            ULONG_PTR AffinityMask;
            LONG BasePriority;
            ULONG_PTR UniqueProcessId;
            ULONG_PTR InheritedFromUniqueProcessId;
        } pbi;
        ULONG retLen = 0;
        memset(&pbi, 0, sizeof(pbi));
        if (lt_vm_query_info_process(h, 0u, &pbi, sizeof(pbi), &retLen) == 0 && pbi.UniqueProcessId != 0) {
            return (DWORD)pbi.UniqueProcessId;
        }
    }
    if (out_unknown) *out_unknown = 1;
    return 0;
}

static int lt_proc_handle_is_self_or_opaque(HANDLE h, int include_dbg, void *caller) {
    if (h == (HANDLE)(LONG_PTR)-1) return 1;
    if (h == NULL) return 0;
    int unknown = 0;
    DWORD pid = lt_resolve_proc_pid(h, &unknown);
    if (pid != 0) {
        if (pid == GetCurrentProcessId()) return 1;
        if (include_dbg) {
            DWORD dbgPid = lt_get_sealed_dbg_guard_pid();
            if (dbgPid != 0 && pid == dbgPid) return 1;
        }
        return 0;
    }
    return (unknown && !lt_is_self_caller(caller)) ? 1 : 0;
}

static DWORD lt_resolve_thread_tid(HANDLE h, int *out_unknown) {
    if (out_unknown) *out_unknown = 0;
    if (h == (HANDLE)(LONG_PTR)-2) return GetCurrentThreadId();
    if (h == NULL) return 0;
    DWORD tid = GetThreadId(h);
    if (tid != 0) return tid;
    {
        struct {
            LONG_PTR ExitStatus;
            PVOID TebBaseAddress;
            HANDLE UniqueProcess;
            HANDLE UniqueThread;
            ULONG_PTR AffinityMask;
            LONG Priority;
            LONG BasePriority;
        } tbi;
        ULONG retLen = 0;
        memset(&tbi, 0, sizeof(tbi));
        if (lt_vm_query_info_thread(h, 0u, &tbi, sizeof(tbi), &retLen) == 0 && tbi.UniqueThread != NULL) {
            return (DWORD)(uintptr_t)tbi.UniqueThread;
        }
    }
    if (out_unknown) *out_unknown = 1;
    return 0;
}

static LONG NTAPI lt_hook_nt_suspend_thread(HANDLE ThreadHandle, PULONG PreviousSuspendCount) {
    int unknown = 0;
    DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
    if ((tid != 0 && lt_is_protected_tid(tid))
            || (unknown && !lt_addr_in_module(lt_find_non_wrapper_caller(__builtin_return_address(0)), LT_MOD(mod_jvm)))) {
        if (PreviousSuspendCount && lt_tguard_writable(PreviousSuspendCount, sizeof(ULONG))) {
            *PreviousSuspendCount = 0;
        }
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        pfn_NtSuspendThread orig = LT_ORIG(orig_nt_suspend_thread);
        return orig ? orig(ThreadHandle, PreviousSuspendCount) : 0;
    }
}

static LONG NTAPI lt_hook_nt_suspend_process(HANDLE ProcessHandle) {
    void *caller = __builtin_return_address(0);
    if (lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, caller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        pfn_NtSuspendProcess orig = LT_ORIG(orig_nt_suspend_process);
        return orig ? orig(ProcessHandle) : 0;
    }
}

static LONG NTAPI lt_hook_nt_terminate_thread(HANDLE ThreadHandle, LONG ExitStatus) {
    if (ThreadHandle != NULL && ThreadHandle != (HANDLE)(LONG_PTR)-2) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
        if ((tid != 0 && tid != GetCurrentThreadId() && lt_is_protected_tid(tid))
                || (unknown && !lt_addr_in_module(lt_find_non_wrapper_caller(__builtin_return_address(0)), LT_MOD(mod_jvm)))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return 0;
        }
    }
    {
        pfn_NtTerminateThread orig = LT_ORIG(orig_nt_terminate_thread);
        return orig ? orig(ThreadHandle, ExitStatus) : 0;
    }
}

static int lt_is_hwbp_protected_addr(uintptr_t addr) {
    void *p;
    if (addr < 0x10000ULL) return 0;
    p = (void *)addr;
    return lt_is_self_caller(p)
        || MH_IsProtectedRange(p, 16u)
        || lt_is_extra_protected_range(p, 16u)
        || lt_addr_in_module(p, LT_MOD(mod_ntdll))
        || lt_addr_in_module(p, LT_MOD(mod_jvm))
        || lt_addr_in_module(p, LT_MOD(mod_kernelbase))
        || lt_addr_in_module(p, LT_MOD(mod_kernel32));
}


static int lt_ctx_has_hostile_hwbp(const CONTEXT *ctx) {
    if (!ctx || ((uintptr_t)ctx < 0x10000ULL)) return 0;
    if ((ctx->ContextFlags & 0x10u) == 0) return 0;
    if ((ctx->Dr7 & 0xFFULL) == 0ULL) return 0;
    if (((ctx->Dr7 & 0x03ULL) && lt_is_hwbp_protected_addr((uintptr_t)ctx->Dr0))
            || ((ctx->Dr7 & 0x0CULL) && lt_is_hwbp_protected_addr((uintptr_t)ctx->Dr1))
            || ((ctx->Dr7 & 0x30ULL) && lt_is_hwbp_protected_addr((uintptr_t)ctx->Dr2))
            || ((ctx->Dr7 & 0xC0ULL) && lt_is_hwbp_protected_addr((uintptr_t)ctx->Dr3))) {
        return 1;
    }
    return 0;
}

static LONG NTAPI lt_hook_nt_set_context_thread(HANDLE ThreadHandle, PCONTEXT Context) {
    void *caller = __builtin_return_address(0);
    if (ThreadHandle != NULL && ThreadHandle != (HANDLE)(LONG_PTR)-2) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
        if ((tid != 0 && tid != GetCurrentThreadId() && lt_is_protected_tid(tid))
                || unknown) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_addr_in_module(realCaller, LT_MOD(mod_jvm))) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return 0;
            }
        }
    }

    if (Context != NULL && !lt_is_self_caller(caller)
            && lt_tguard_readable(Context, sizeof(CONTEXT))
            && lt_ctx_has_hostile_hwbp(Context)) {
        CONTEXT cleanCtx = *Context;

        cleanCtx.ContextFlags &= ~0x00000040u;
        cleanCtx.Dr0 = 0;
        cleanCtx.Dr1 = 0;
        cleanCtx.Dr2 = 0;
        cleanCtx.Dr3 = 0;
        cleanCtx.Dr6 = 0;
        cleanCtx.Dr7 = 0;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        pfn_NtSetContextThread orig = LT_ORIG(orig_nt_set_context_thread);
        return orig ? orig(ThreadHandle, &cleanCtx) : 0;
    }
    {
        pfn_NtSetContextThread orig = LT_ORIG(orig_nt_set_context_thread);
        return orig ? orig(ThreadHandle, Context) : 0;
    }
}

static LONG NTAPI lt_hook_nt_set_information_thread(
        HANDLE ThreadHandle, ULONG ThreadInformationClass,
        PVOID ThreadInformation, ULONG ThreadInformationLength) {

    if (ThreadInformationClass == 0x11u) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }

    if (ThreadHandle != NULL
            && (ThreadInformationClass == 0u || ThreadInformationClass == 1u
                || ThreadInformationClass == 2u || ThreadInformationClass == 3u
                || ThreadInformationClass == 4u || ThreadInformationClass == 5u
                || ThreadInformationClass == 15u || ThreadInformationClass == 18u)) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
        if ((tid != 0 && lt_is_protected_tid(tid)) || unknown) {
            void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
            if (!lt_is_trusted_caller_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtSetInformationThread orig = LT_ORIG(orig_nt_set_info_thread);
        return orig ? orig(ThreadHandle, ThreadInformationClass, ThreadInformation, ThreadInformationLength)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_set_information_process(
        HANDLE ProcessHandle, ULONG ProcessInformationClass,
        PVOID ProcessInformation, ULONG ProcessInformationLength) {
    if (ProcessInformationClass == 0x28u
            || ProcessInformationClass == 0x1Du
            || ProcessInformationClass == 0x1Fu
            || ProcessInformationClass == 0x34u ) {
        void *caller = __builtin_return_address(0);
        void *realCaller = lt_find_non_wrapper_caller(caller);
        if (lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, realCaller)
                && !lt_is_self_caller(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtSetInformationProcess orig = LT_ORIG(orig_nt_set_info_process);
        return orig ? orig(ProcessHandle, ProcessInformationClass, ProcessInformation, ProcessInformationLength)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_continue(PCONTEXT Context, BOOLEAN TestAlert) {
    if (Context != NULL && ((uintptr_t)Context >= 0x10000ULL)
            && !lt_is_self_caller(__builtin_return_address(0))
            && lt_tguard_readable(Context, sizeof(CONTEXT))
            && lt_ctx_has_hostile_hwbp(Context)) {
        CONTEXT cleanCtx = *Context;
        cleanCtx.ContextFlags &= ~0x00000040u;
        cleanCtx.Dr0 = 0;
        cleanCtx.Dr1 = 0;
        cleanCtx.Dr2 = 0;
        cleanCtx.Dr3 = 0;
        cleanCtx.Dr6 = 0;
        cleanCtx.Dr7 = 0;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        pfn_NtContinue orig = LT_ORIG(orig_nt_continue);
        return orig ? orig(&cleanCtx, TestAlert) : (LONG)0xC0000001L;
    }
    {
        pfn_NtContinue orig = LT_ORIG(orig_nt_continue);
        return orig ? orig(Context, TestAlert) : (LONG)0xC0000001L;
    }
}

static LONG NTAPI lt_hook_nt_continue_ex(PCONTEXT Context, PVOID ContinueArgument) {
    if (Context != NULL && ((uintptr_t)Context >= 0x10000ULL)
            && !lt_is_self_caller(__builtin_return_address(0))
            && lt_tguard_readable(Context, sizeof(CONTEXT))
            && lt_ctx_has_hostile_hwbp(Context)) {
        CONTEXT cleanCtx = *Context;
        cleanCtx.ContextFlags &= ~0x00000040u;
        cleanCtx.Dr0 = 0;
        cleanCtx.Dr1 = 0;
        cleanCtx.Dr2 = 0;
        cleanCtx.Dr3 = 0;
        cleanCtx.Dr6 = 0;
        cleanCtx.Dr7 = 0;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        pfn_NtContinueEx orig = LT_ORIG(orig_nt_continue_ex);
        return orig ? orig(&cleanCtx, ContinueArgument) : (LONG)0xC0000001L;
    }
    {
        pfn_NtContinueEx orig = LT_ORIG(orig_nt_continue_ex);
        return orig ? orig(Context, ContinueArgument) : (LONG)0xC0000001L;
    }
}

static int lt_kb_is_trusted_runtime_or_driver_addr(void *addr);
static int lt_is_own_tls(void);

static PVOID NTAPI lt_hook_rtl_add_vch(ULONG First, PVECTORED_EXCEPTION_HANDLER Handler) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (!Handler || !lt_kb_is_trusted_runtime_or_driver_addr((void *)(uintptr_t)Handler)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return NULL;
        }
        if (First != 0 && !lt_is_trusted_caller_addr(caller) && !lt_is_trusted_caller_addr((void *)(uintptr_t)Handler)) {
            First = 0;
            InterlockedIncrement64(&g_tguard.blocked_ops);
        }
    }
    {
        pfn_RtlAddVectoredContinueHandler orig = LT_ORIG(orig_rtl_add_vch);
        return orig ? orig(First, Handler) : NULL;
    }
}

static int lt_wprefix_ci(const wchar_t *path, const wchar_t *prefix, size_t plen) {
    if (!path || !prefix || plen == 0) return 0;
    for (size_t i = 0; i < plen; ++i) {
        wchar_t a = path[i], b = prefix[i];
        if (a == L'\0') return 0;
        if (a == L'/') a = L'\\';
        if (b == L'/') b = L'\\';
        if (a >= L'A' && a <= L'Z') a = (wchar_t)(a + (L'a' - L'A'));
        if (b >= L'A' && b <= L'Z') b = (wchar_t)(b + (L'a' - L'A'));
        if (a != b) return 0;
    }
    return 1;
}

static int lt_is_trusted_exit_module(HMODULE hMod) {
    wchar_t modPath[512];
    DWORD len;
    if (!hMod) return 0;
    if (hMod == LT_MOD(mod_exe)
            || hMod == LT_MOD(mod_jvm)
            || hMod == LT_MOD(mod_java)
            || hMod == LT_MOD(mod_ntdll)
            || hMod == LT_MOD(mod_kernel32)
            || hMod == LT_MOD(mod_kernelbase)
            || hMod == LT_MOD(mod_ucrtbase)
            || hMod == LT_MOD(mod_msvcrt)
            || hMod == LT_MOD(mod_self)) {
        return 1;
    }
    len = GetModuleFileNameW(hMod, modPath, 510);
    if (len == 0 || len >= 510) return 0;
    modPath[len] = L'\0';
    if (lt_wbuf_contains_ci_ascii(modPath, (size_t)len, "instrument.dll")) {
        return 0;
    }
    if (g_tguard.win_sys_dir_len > 0 && lt_wprefix_ci(modPath, g_tguard.win_sys_dir, g_tguard.win_sys_dir_len)) {
        return 1;
    }
    if (g_tguard.jdk_bin_dir_len > 0 && lt_wprefix_ci(modPath, g_tguard.jdk_bin_dir, g_tguard.jdk_bin_dir_len)) {
        return 1;
    }
    return 0;
}

static int lt_should_allow_process_exit(int status, int *isJavaThreadOut) {
    (void)status;
    if (isJavaThreadOut) {
        *isJavaThreadOut = 0;
        if (g_tguard.vm && lt_tguard_readable(g_tguard.vm, sizeof(void *))
                && *g_tguard.vm && (*g_tguard.vm)->GetEnv) {
            void *env = NULL;
            if ((*g_tguard.vm)->GetEnv(g_tguard.vm, &env, LT_RT_VERSION_1_6) == LT_VM_OK && env != NULL) {
                *isJavaThreadOut = 1;
            }
        }
    }
    return 0;
}

static LONG NTAPI lt_hook_nt_terminate_process(HANDLE ProcessHandle, LONG ExitStatus) {
    void *caller = __builtin_return_address(0);
    if (ProcessHandle == NULL || ProcessHandle == (HANDLE)(LONG_PTR)-1) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        int unknown = 0;
        DWORD targetPid = lt_resolve_proc_pid(ProcessHandle, &unknown);
        DWORD dbgPid = lt_get_sealed_dbg_guard_pid();
        if (targetPid == GetCurrentProcessId()) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return 0;
        }
        if ((dbgPid != 0 && targetPid == dbgPid)
                || (unknown && !lt_is_self_caller(caller))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtTerminateProcess orig = LT_ORIG(orig_nt_terminate_process);
        return orig ? orig(ProcessHandle, ExitStatus) : 0;
    }
}

static void WINAPI lt_hook_k32_exit_process(UINT uExitCode) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit((int)uExitCode, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) {
            lt_fastfail_park_stub();
        }
        return;
    }
    {
        pfn_ExitProcess orig = LT_ORIG(orig_k32_exit_process);
        if (orig) orig(uExitCode);
    }
}

static void WINAPI lt_hook_kb_exit_process(UINT uExitCode) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit((int)uExitCode, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) {
            lt_fastfail_park_stub();
        }
        return;
    }
    {
        pfn_ExitProcess orig = LT_ORIG(orig_kb_exit_process);
        if (orig) orig(uExitCode);
    }
}

static void NTAPI lt_hook_rtl_exit_user_process(LONG ExitStatus) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit((int)ExitStatus, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) {
            lt_fastfail_park_stub();
        }
        return;
    }
    {
        pfn_RtlExitUserProcess orig = LT_ORIG(orig_rtl_exit_user_process);
        if (orig) orig(ExitStatus);
    }
}

static void WINAPI lt_hook_raise_fail_fast(PEXCEPTION_RECORD pEx, PCONTEXT pCtx, DWORD dwFlags) {
    if (!lt_is_self_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_RaiseFailFastException orig = LT_ORIG(orig_raise_fail_fast);
        if (orig) orig(pEx, pCtx, dwFlags);
    }
}

static void __cdecl lt_hook_ucrt_exit(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_ucrt_exit);
    if (orig) orig(code);
}

static void __cdecl lt_hook_ucrt_exit_fn(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_ucrt_exit_fn);
    if (orig) orig(code);
}

static void __cdecl lt_hook_ucrt_Exit_fn(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_ucrt_Exit_fn);
    if (orig) orig(code);
}

static void __cdecl lt_hook_ucrt_quick_exit(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_ucrt_quick_exit);
    if (orig) orig(code);
}

static void __cdecl lt_hook_ucrt_abort(void) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_abort orig = LT_ORIG(orig_ucrt_abort);
    if (orig) orig();
}

static void __cdecl lt_hook_msvcrt_exit(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_msvcrt_exit);
    if (orig) orig(code);
}

static void __cdecl lt_hook_msvcrt_exit_fn(int code) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(code, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_exit orig = LT_ORIG(orig_msvcrt_exit_fn);
    if (orig) orig(code);
}

static void __cdecl lt_hook_msvcrt_abort(void) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_abort orig = LT_ORIG(orig_msvcrt_abort);
    if (orig) orig();
}

static void __cdecl lt_hook_jvm_halt(int code) {
    if (!lt_should_allow_process_exit(code, NULL)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_JVM_Halt orig = LT_ORIG(orig_jvm_halt);
        if (orig) orig(code);
    }
}

static void __cdecl lt_hook_jvm_exit(int code) {
    if (!lt_should_allow_process_exit(code, NULL)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_JVM_Exit orig = LT_ORIG(orig_jvm_exit);
        if (orig) orig(code);
    }
}

static void __cdecl lt_hook_crt_invoke_watson(
        const wchar_t *expr, const wchar_t *func, const wchar_t *file,
        unsigned int line, uintptr_t reserved) {
    int isJavaThread = 0;
    (void)expr; (void)func; (void)file; (void)line; (void)reserved;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    {
        pfn_invoke_watson orig = LT_ORIG(orig_ucrt_invoke_watson);
        if (orig) orig(expr, func, file, line, reserved);
    }
}

static void __cdecl lt_hook_msvcrt_invoke_watson(
        const wchar_t *expr, const wchar_t *func, const wchar_t *file,
        unsigned int line, uintptr_t reserved) {
    int isJavaThread = 0;
    (void)expr; (void)func; (void)file; (void)line; (void)reserved;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    {
        pfn_invoke_watson orig = LT_ORIG(orig_msvcrt_invoke_watson);
        if (orig) orig(expr, func, file, line, reserved);
    }
}

static int lt_prot_grants_write(ULONG prot) {
    ULONG baseProt = prot & 0xFFu;
    return baseProt == PAGE_READWRITE
        || baseProt == PAGE_WRITECOPY
        || baseProt == PAGE_EXECUTE_READWRITE
        || baseProt == PAGE_EXECUTE_WRITECOPY;
}

static int lt_is_self_caller(void *retAddr) {
    uintptr_t p = (uintptr_t)retAddr;
    uintptr_t sb = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_base >= 0x10000ULL)
            ? g_tg_ro_anchor.s.self_base : g_tguard.self_base;
    size_t ss = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.self_size > 0)
            ? g_tg_ro_anchor.s.self_size : g_tguard.self_size;
    HMODULE ms = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.mod_self != NULL)
            ? g_tg_ro_anchor.s.mod_self : g_tguard.mod_self;
    if (!retAddr) return 0;
    if (sb >= 0x10000ULL && ss > 0 && p >= sb && (p - sb) < ss) {
        return 1;
    }
    return ms != NULL && lt_addr_in_module(retAddr, ms);
}

#include "ks_shield_ext.h"

static int lt_prot_is_mh_hostile(ULONG prot) {
    DWORD baseProt = prot & 0xFFu;
    return (prot & (PAGE_NOACCESS | PAGE_GUARD)) != 0
        || baseProt == PAGE_NOACCESS
        || baseProt == PAGE_READONLY
        || lt_prot_grants_write(prot);
}

static int lt_pair_ptrs_readable(const void *p1, size_t l1, const void *p2, size_t l2) {
    uintptr_t a1 = (uintptr_t)p1, a2 = (uintptr_t)p2;
    if (!p1 || !p2 || a1 < 0x10000ULL || a2 < 0x10000ULL) return 0;
    if ((a1 & ~(uintptr_t)0xFFFu) == (a2 & ~(uintptr_t)0xFFFu)) {
        uintptr_t lo = a1 < a2 ? a1 : a2;
        uintptr_t hi1 = a1 + l1;
        uintptr_t hi2 = a2 + l2;
        uintptr_t hi = hi1 > hi2 ? hi1 : hi2;
        if (hi > lo) return lt_tguard_readable((const void *)lo, (size_t)(hi - lo));
    }
    return lt_tguard_readable(p1, l1) && lt_tguard_readable(p2, l2);
}

static void lt_align_page_range(PVOID reqBase, SIZE_T reqSize, PVOID *outBase, SIZE_T *outSize) {
    uintptr_t pLo = (uintptr_t)reqBase & ~(uintptr_t)0xFFFu;
    SIZE_T effSz = reqSize > 0 ? reqSize : 1u;
    uintptr_t rawEnd = (uintptr_t)reqBase + effSz;
    uintptr_t pHi = (rawEnd < (uintptr_t)reqBase) ? ~(uintptr_t)0xFFFu : ((rawEnd + 0xFFFu) & ~(uintptr_t)0xFFFu);
    if (pHi <= pLo) pHi = pLo + 0x1000u;
    *outBase = (PVOID)pLo;
    *outSize = (SIZE_T)(pHi - pLo);
}

static void lt_get_alloc_span(PVOID addr, PVOID *outBase, SIZE_T *outSize) {
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t allocBase, cur, end;
    int hops = 0;
    *outBase = (PVOID)((uintptr_t)addr & ~(uintptr_t)0xFFFu);
    *outSize = 4096u;
    if (!addr || !lt_vm_query(addr, &mbi, sizeof(mbi)) || mbi.State == MEM_FREE) return;
    allocBase = (uintptr_t)mbi.AllocationBase;
    if (allocBase < 0x10000ULL) allocBase = (uintptr_t)mbi.BaseAddress;
    cur = allocBase;
    end = allocBase;
    while (hops++ < 256 && lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi))) {
        if (mbi.State == MEM_FREE || (uintptr_t)mbi.AllocationBase != allocBase || mbi.RegionSize == 0) break;
        end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (end <= cur) break;
        cur = end;
    }
    if (end > allocBase) {
        *outBase = (PVOID)allocBase;
        *outSize = (SIZE_T)(end - allocBase);
    }
}

static LONG NTAPI lt_hook_nt_protect_virtual_memory(
        HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T NumberOfBytesToProtect,
        ULONG NewAccessProtection, PULONG OldAccessProtection) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL && NumberOfBytesToProtect != NULL
            && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (lt_pair_ptrs_readable(BaseAddress, sizeof(PVOID), NumberOfBytesToProtect, sizeof(SIZE_T))) {
            PVOID reqBase = *BaseAddress;
            SIZE_T reqSize = *NumberOfBytesToProtect;
            if (reqBase != NULL) {
                PVOID pBase = NULL;
                SIZE_T pSize = 0;
                lt_align_page_range(reqBase, reqSize, &pBase, &pSize);
                int blocked = lt_extra_range_denies_protect(pBase, pSize, NewAccessProtection)
                        || (lt_prot_is_mh_hostile(NewAccessProtection) && MH_IsProtectedRange(pBase, pSize))
                        || ((lt_prot_grants_write(NewAccessProtection)
                                || (NewAccessProtection & (PAGE_NOACCESS | PAGE_GUARD)) != 0
                                || (NewAccessProtection & 0xFFu) == PAGE_NOACCESS)
                            && lt_dll_unhook_should_deny_write(pBase, pSize));
                if (blocked) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    if (InterlockedCompareExchange(&g_tguard.all_return_active, 0, 0)) {
        return lt_vm_protect_nt(ProcessHandle, BaseAddress, NumberOfBytesToProtect,
                NewAccessProtection, OldAccessProtection);
    }
    {
        pfn_NtProtectVirtualMemory orig = LT_ORIG(orig_nt_protect_vm);
        return orig
            ? orig(ProcessHandle, BaseAddress, NumberOfBytesToProtect,
                    NewAccessProtection, OldAccessProtection)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_write_virtual_memory(
        HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer,
        SIZE_T NumberOfBytesToWrite, PSIZE_T NumberOfBytesWritten) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL && NumberOfBytesToWrite > 0
            && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (MH_IsProtectedRange(BaseAddress, NumberOfBytesToWrite)
                || lt_is_extra_protected_range(BaseAddress, NumberOfBytesToWrite)
                || lt_dll_unhook_should_deny_write(BaseAddress, NumberOfBytesToWrite)) {
            if (NumberOfBytesWritten && lt_tguard_writable(NumberOfBytesWritten, sizeof(SIZE_T))) {
                *NumberOfBytesWritten = 0;
            }
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtWriteVirtualMemory orig = LT_ORIG(orig_nt_write_vm);
        return orig
            ? orig(ProcessHandle, BaseAddress, Buffer,
                    NumberOfBytesToWrite, NumberOfBytesWritten)
            : (LONG)0xC0000022L;
    }
}

static int lt_tg_wbuf_eq_ci_ascii(const wchar_t *buf, size_t len, const char *lit, size_t llen) {
    if (len != llen) return 0;
    for (size_t i = 0; i < llen; ++i) {
        wchar_t wc = buf[i];
        int c = (wc < 128) ? ((wc >= L'A' && wc <= L'Z') ? (int)(wc + (L'a' - L'A')) : (int)wc) : (int)wc;
        if (c != (int)lit[i]) return 0;
    }
    return 1;
}

static int lt_wbuf_is_short_alias(const wchar_t *base, size_t blen, const char *pfx, size_t plen) {

    if (blen < plen + 6u || blen > 12u) return 0;
    for (size_t i = 0; i < plen; ++i) {
        wchar_t wc = base[i];
        int c = (wc < 128) ? ((wc >= L'A' && wc <= L'Z') ? (int)(wc + (L'a' - L'A')) : (int)wc) : (int)wc;
        if (c != (int)pfx[i]) return 0;
    }
    if (base[plen] != L'~') return 0;
    size_t j = plen + 1u;
    if (j >= blen - 4u) return 0;
    while (j < blen - 4u) {
        if (base[j] < L'0' || base[j] > L'9') return 0;
        j++;
    }
    return lt_tg_wbuf_eq_ci_ascii(base + blen - 4u, 4u, ".dll", 4u);
}

static int lt_wbuf_is_guarded_sysdll(const wchar_t *buf, size_t wlen, int *isNtdllOut) {
    size_t start = 0, blen;
    const wchar_t *base;
    if (isNtdllOut) *isNtdllOut = 0;
    if (!buf || wlen < 9u) return 0;

    for (size_t k = wlen; k > 0; --k) {
        if (buf[k - 1u] == L'\\' || buf[k - 1u] == L'/') {
            start = k;
            break;
        }
    }
    base = buf + start;
    blen = wlen - start;

    for (size_t k = 0; k < blen; ++k) {
        if (base[k] == L':') {
            blen = k;
            break;
        }
    }

    while (blen > 0 && (base[blen - 1u] == L' ' || base[blen - 1u] == L'.')) {
        blen--;
    }
    if (blen < 9u) return 0;
    if ((base[blen - 1u] != L'l' && base[blen - 1u] != L'L') || base[blen - 4u] != L'.') return 0;
    if (lt_tg_wbuf_eq_ci_ascii(base, blen, "ntdll.dll", 9u)
            || lt_wbuf_is_short_alias(base, blen, "ntdll", 5u)) {
        if (isNtdllOut) *isNtdllOut = 1;
        return 1;
    }
    if (lt_tg_wbuf_eq_ci_ascii(base, blen, "kernelbase.dll", 14u)
            || lt_tg_wbuf_eq_ci_ascii(base, blen, "kernel32.dll", 12u)
            || lt_wbuf_is_short_alias(base, blen, "kernel", 6u)) {
        return 1;
    }
    return 0;
}

static int lt_path_is_guarded_sysdll_w(LPCWSTR path, int *isNtdllOut) {
    if (!path) {
        if (isNtdllOut) *isNtdllOut = 0;
        return 0;
    }
    return lt_wbuf_is_guarded_sysdll(path, wcslen(path), isNtdllOut);
}

static int lt_wbuf_ends_with_ntdll(const wchar_t *buf, size_t wlen) {
    return lt_wbuf_is_guarded_sysdll(buf, wlen, NULL);
}

static int lt_is_trusted_caller_addr(void *addr) {
    HMODULE hMod = NULL;
    if (!addr) return 0;
    if (lt_is_self_caller(addr) || lt_is_system_runtime_caller(addr)) return 1;
    if (ks_is_peb_trusted_addr_lockfree((uintptr_t)addr) || ks_is_live_peb_trusted_addr_lockfree((uintptr_t)addr)) return 1;
    if (GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)addr, &hMod) && hMod != NULL) {
        return lt_is_trusted_exit_module(hMod);
    }
    return 0;
}

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    PWSTR  Buffer;
} lt_nt_unicode_str_t;

typedef struct {
    ULONG                Length;
    HANDLE               RootDirectory;
    lt_nt_unicode_str_t *ObjectName;
    ULONG                Attributes;
    PVOID                SecurityDescriptor;
    PVOID                SecurityQualityOfService;
} lt_nt_obj_attr_t;

typedef struct {
    HANDLE UniqueProcess;
    HANDLE UniqueThread;
} lt_nt_client_id_t;

static LONG NTAPI lt_hook_nt_free_virtual_memory(
        HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize, ULONG FreeType) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL && RegionSize != NULL
            && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (lt_pair_ptrs_readable(BaseAddress, sizeof(PVOID), RegionSize, sizeof(SIZE_T))) {
            PVOID reqBase = *BaseAddress;
            SIZE_T reqSize = *RegionSize;
            if (reqBase != NULL) {
                PVOID chkBase = reqBase;
                SIZE_T chkSize = reqSize;
                if ((FreeType & MEM_RELEASE) != 0 || reqSize == 0) {
                    lt_get_alloc_span(reqBase, &chkBase, &chkSize);
                } else {
                    lt_align_page_range(reqBase, reqSize, &chkBase, &chkSize);
                }
                if (MH_IsProtectedRange(chkBase, chkSize) || lt_is_extra_protected_range(chkBase, chkSize)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtFreeVirtualMemory orig = LT_ORIG(orig_nt_free_vm);
        return orig
            ? orig(ProcessHandle, BaseAddress, RegionSize, FreeType)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_open_section(
        PHANDLE SectionHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes) {
    if (ObjectAttributes != NULL && lt_tguard_readable(ObjectAttributes, sizeof(lt_nt_obj_attr_t))) {
        const lt_nt_obj_attr_t *oa = (const lt_nt_obj_attr_t *)ObjectAttributes;
        if (oa->ObjectName != NULL && lt_tguard_readable(oa->ObjectName, sizeof(lt_nt_unicode_str_t))) {
            const lt_nt_unicode_str_t *us = oa->ObjectName;
            if (us->Buffer != NULL && us->Length >= 18u && us->Length <= 65534u && (us->Length & 1u) == 0
                    && lt_tguard_readable(us->Buffer, us->Length)) {
                if (lt_wbuf_ends_with_ntdll(us->Buffer, (size_t)(us->Length / sizeof(wchar_t)))) {
                    void *realCaller = lt_find_non_crt_wrapper_caller(__builtin_return_address(0));
                    if (!lt_is_self_caller(realCaller) && !lt_is_system_runtime_caller(realCaller)) {
                        InterlockedIncrement64(&g_tguard.blocked_ops);
                        return (LONG)0xC0000022L;
                    }
                }
            }
        }
    }
    {
        pfn_NtOpenSection orig = LT_ORIG(orig_nt_open_section);
        return orig
            ? orig(SectionHandle, DesiredAccess, ObjectAttributes)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_unmap_view_of_section(HANDLE ProcessHandle, PVOID BaseAddress) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL
            && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        PVOID spanBase = BaseAddress;
        SIZE_T spanSize = 4096u;
        lt_get_alloc_span(BaseAddress, &spanBase, &spanSize);
        if (lt_is_self_caller(BaseAddress)
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_ntdll))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_kernel32))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_kernelbase))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_jvm))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_java))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_ucrtbase))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_msvcrt))
                || MH_IsProtectedRange(spanBase, spanSize)
                || lt_is_extra_protected_range(spanBase, spanSize)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtUnmapViewOfSection orig = LT_ORIG(orig_nt_unmap_view);
        return orig
            ? orig(ProcessHandle, BaseAddress)
            : (LONG)0xC0000022L;
    }
}

#define LT_SAFE_PROC_RIGHTS ((ACCESS_MASK)(SYNCHRONIZE | PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION))
#define LT_SAFE_THR_RIGHTS  ((ACCESS_MASK)(SYNCHRONIZE | THREAD_QUERY_INFORMATION | THREAD_QUERY_LIMITED_INFORMATION))

static LONG NTAPI lt_hook_nt_open_process(
        PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, PVOID ClientId) {
    if (!lt_is_handle_guard_weakened() && ClientId != NULL && lt_tguard_readable(ClientId, sizeof(lt_nt_client_id_t))) {
        const lt_nt_client_id_t *cid = (const lt_nt_client_id_t *)ClientId;
        DWORD reqPid = (DWORD)(uintptr_t)cid->UniqueProcess;
        DWORD dbgPid = lt_get_sealed_dbg_guard_pid();
        DWORD selfPid = GetCurrentProcessId();
        int targetIsSelfOrDbg = (reqPid == selfPid || (dbgPid != 0 && reqPid == dbgPid));
        if (!targetIsSelfOrDbg && reqPid == 0 && cid->UniqueThread != NULL) {

            DWORD reqTid = (DWORD)(uintptr_t)cid->UniqueThread;
            if (lt_is_protected_tid(reqTid)) {
                targetIsSelfOrDbg = 1;
            } else {
                HANDLE ht = lt_vm_open_thread(THREAD_QUERY_LIMITED_INFORMATION, reqTid);
                if (ht) {
                    struct {
                        LONG_PTR ExitStatus;
                        PVOID TebBaseAddress;
                        HANDLE UniqueProcess;
                        HANDLE UniqueThread;
                        ULONG_PTR AffinityMask;
                        LONG Priority;
                        LONG BasePriority;
                    } tbi;
                    ULONG rlen = 0;
                    memset(&tbi, 0, sizeof(tbi));
                    if (lt_vm_query_info_thread(ht, 0u, &tbi, sizeof(tbi), &rlen) == 0) {
                        DWORD ownPid = (DWORD)(uintptr_t)tbi.UniqueProcess;
                        if (ownPid == selfPid || (dbgPid != 0 && ownPid == dbgPid)) {
                            targetIsSelfOrDbg = 1;
                        }
                    } else {
                        targetIsSelfOrDbg = 1;
                    }
                    CloseHandle(ht);
                } else {
                    targetIsSelfOrDbg = 1;
                }
            }
        }
        if (targetIsSelfOrDbg) {

            int dangerousRights = (DesiredAccess & ~LT_SAFE_PROC_RIGHTS) != 0;
            int missingQuery = (DesiredAccess & (PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION)) == 0;
            if (dangerousRights || missingQuery) {
                void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
                if (!lt_is_trusted_caller_addr(realCaller)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtOpenProcess orig = LT_ORIG(orig_nt_open_process);
        return orig
            ? orig(ProcessHandle, DesiredAccess, ObjectAttributes, ClientId)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_duplicate_object(
        HANDLE SourceProcessHandle, HANDLE SourceHandle,
        HANDLE TargetProcessHandle, PHANDLE TargetHandle,
        ACCESS_MASK DesiredAccess, ULONG HandleAttributes, ULONG Options) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_handle_guard_weakened() && !lt_is_self_caller(caller) && SourceHandle != NULL) {
        int closeSource = (Options & DUPLICATE_CLOSE_SOURCE) != 0;
        int sameAccess = (Options & DUPLICATE_SAME_ACCESS) != 0;
        int procRights = (DesiredAccess & ~LT_SAFE_PROC_RIGHTS) != 0;
        int thrRights = (DesiredAccess & ~LT_SAFE_THR_RIGHTS) != 0;
        int srcIsLocalSelf = (SourceProcessHandle == (HANDLE)(LONG_PTR)-1);
        int srcProcIsSelfOrDbg = srcIsLocalSelf ? 1 : lt_proc_handle_is_self_or_opaque(SourceProcessHandle, 1, caller);
        if (srcProcIsSelfOrDbg) {
            if (!srcIsLocalSelf) {

                int srcUnk = 0;
                DWORD srcPid = lt_resolve_proc_pid(SourceProcessHandle, &srcUnk);
                if (srcPid != GetCurrentProcessId()) {
                    void *realCaller = lt_find_non_wrapper_caller(caller);
                    if (!lt_is_trusted_caller_addr(realCaller)) {
                        InterlockedIncrement64(&g_tguard.blocked_ops);
                        return (LONG)0xC0000022L;
                    }
                } else {
                    srcIsLocalSelf = 1;
                }
            }
            if (srcIsLocalSelf) {
                if (SourceHandle == (HANDLE)(LONG_PTR)-1) {
                    int missingQuery = !sameAccess
                            && (DesiredAccess & (PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION)) == 0;
                    if (closeSource || sameAccess || procRights || missingQuery) {
                        void *realCaller = lt_find_non_wrapper_caller(caller);
                        if (!lt_is_trusted_caller_addr(realCaller)) {
                            InterlockedIncrement64(&g_tguard.blocked_ops);
                            return (LONG)0xC0000022L;
                        }
                    }
                } else if (SourceHandle == (HANDLE)(LONG_PTR)-2) {
                    int missingQuery = !sameAccess
                            && (DesiredAccess & (THREAD_QUERY_INFORMATION | THREAD_QUERY_LIMITED_INFORMATION)) == 0;
                    if (closeSource || missingQuery || thrRights) {
                        void *realCaller = lt_find_non_wrapper_caller(caller);
                        int jvmSelfAttach = 0;
                        if (!closeSource && TargetProcessHandle == (HANDLE)(LONG_PTR)-1
                                && realCaller && lt_addr_in_module(realCaller, LT_MOD(mod_jvm))) {
                            jvmSelfAttach = 1;
                        }
                        if (!jvmSelfAttach && !lt_is_trusted_caller_addr(realCaller)) {
                            InterlockedIncrement64(&g_tguard.blocked_ops);
                            return (LONG)0xC0000022L;
                        }
                    }
                } else if (closeSource || sameAccess || procRights || thrRights) {

                    struct {
                        LONG_PTR ExitStatus;
                        PVOID PebBaseAddress;
                        ULONG_PTR AffinityMask;
                        LONG BasePriority;
                        ULONG_PTR UniqueProcessId;
                        ULONG_PTR InheritedFromUniqueProcessId;
                    } pbi;
                    ULONG rlen = 0;
                    LONG pst = lt_vm_query_info_process(SourceHandle, 0u, &pbi, sizeof(pbi), &rlen);
                    if (pst == 0 && pbi.UniqueProcessId != 0) {
                        DWORD pid = (DWORD)pbi.UniqueProcessId;
                        DWORD dbgPid = lt_get_sealed_dbg_guard_pid();
                        if (pid == GetCurrentProcessId() || (dbgPid != 0 && pid == dbgPid)) {
                            void *realCaller = lt_find_non_wrapper_caller(caller);
                            if (!lt_is_trusted_caller_addr(realCaller)) {
                                InterlockedIncrement64(&g_tguard.blocked_ops);
                                return (LONG)0xC0000022L;
                            }
                        }
                    } else if (pst == (LONG)0xC0000022L ) {
                        void *realCaller = lt_find_non_wrapper_caller(caller);
                        if (!lt_is_trusted_caller_addr(realCaller)) {
                            InterlockedIncrement64(&g_tguard.blocked_ops);
                            return (LONG)0xC0000022L;
                        }
                    } else if (pst == (LONG)0xC0000024L ) {
                        struct {
                            LONG_PTR ExitStatus;
                            PVOID TebBaseAddress;
                            HANDLE UniqueProcess;
                            HANDLE UniqueThread;
                            ULONG_PTR AffinityMask;
                            LONG Priority;
                            LONG BasePriority;
                        } tbi;
                        LONG tst = lt_vm_query_info_thread(SourceHandle, 0u, &tbi, sizeof(tbi), &rlen);
                        if (tst == 0 && tbi.UniqueThread != NULL) {
                            DWORD tid = (DWORD)(uintptr_t)tbi.UniqueThread;
                            if (tid != 0 && lt_is_protected_tid(tid)) {
                                int missingQuery = !sameAccess
                                        && (DesiredAccess & (THREAD_QUERY_INFORMATION | THREAD_QUERY_LIMITED_INFORMATION)) == 0;
                                if (closeSource || missingQuery || (tid != GetCurrentThreadId() && (sameAccess || thrRights))) {
                                    void *realCaller = lt_find_non_wrapper_caller(caller);
                                    if (!lt_is_trusted_caller_addr(realCaller)) {
                                        InterlockedIncrement64(&g_tguard.blocked_ops);
                                        return (LONG)0xC0000022L;
                                    }
                                }
                            }
                        } else if (tst == (LONG)0xC0000022L) {
                            void *realCaller = lt_find_non_wrapper_caller(caller);
                            if (!lt_is_trusted_caller_addr(realCaller)) {
                                InterlockedIncrement64(&g_tguard.blocked_ops);
                                return (LONG)0xC0000022L;
                            }
                        }
                    }
                }
            }
        }
    }
    {
        pfn_NtDuplicateObject orig = LT_ORIG(orig_nt_duplicate_object);
        return orig
            ? orig(SourceProcessHandle, SourceHandle, TargetProcessHandle, TargetHandle,
                   DesiredAccess, HandleAttributes, Options)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_thread_ex(
        PHANDLE ThreadHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes,
        HANDLE ProcessHandle, PVOID StartRoutine, PVOID Argument, ULONG CreateFlags,
        SIZE_T ZeroBits, SIZE_T StackSize, SIZE_T MaximumStackSize, PVOID AttributeList) {

    if ((CreateFlags & 0x00000004u) != 0) {
        void *caller = __builtin_return_address(0);
        if (lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, caller)
                && !lt_is_self_caller(caller)) {
            CreateFlags &= ~0x00000004u;
            InterlockedIncrement64(&g_tguard.blocked_ops);
        }
    }
    {
        pfn_NtCreateThreadEx orig = LT_ORIG(orig_nt_create_thread_ex);
        return orig
            ? orig(ThreadHandle, DesiredAccess, ObjectAttributes, ProcessHandle,
                   StartRoutine, Argument, CreateFlags, ZeroBits, StackSize, MaximumStackSize, AttributeList)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_assign_process_to_job_object(HANDLE JobHandle, HANDLE ProcessHandle) {
    void *caller = __builtin_return_address(0);
    void *realCaller = lt_find_non_wrapper_caller(caller);
    if (lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, realCaller)
            && !lt_is_self_caller(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtAssignProcessToJobObject orig = LT_ORIG(orig_nt_assign_proc_job);
        return orig ? orig(JobHandle, ProcessHandle) : (LONG)0xC0000022L;
    }
}

static int lt_job_targets_self_or_opaque(HANDLE JobHandle) {
    DWORD savedErr = GetLastError();
    BOOL inJob = FALSE;
    int hit = 0;
    if (IsProcessInJob(GetCurrentProcess(), JobHandle, &inJob)) {
        hit = inJob ? 1 : 0;
    } else if (GetLastError() == ERROR_ACCESS_DENIED) {

        hit = 1;
    }
    SetLastError(savedErr);
    return hit;
}

static LONG NTAPI lt_hook_nt_set_information_job_object(
        HANDLE JobHandle, ULONG JobObjectInformationClass,
        PVOID JobObjectInformation, ULONG JobObjectInformationLength) {
    if (JobHandle != NULL && JobObjectInformation != NULL
            && (JobObjectInformationClass == 2u || JobObjectInformationClass == 9u)
            && JobObjectInformationLength >= sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION)
            && lt_tguard_readable(JobObjectInformation, sizeof(JOBOBJECT_BASIC_LIMIT_INFORMATION))) {
        const JOBOBJECT_BASIC_LIMIT_INFORMATION *bli =
                (const JOBOBJECT_BASIC_LIMIT_INFORMATION *)JobObjectInformation;
        if ((bli->LimitFlags & (JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
                | JOB_OBJECT_LIMIT_PROCESS_TIME | JOB_OBJECT_LIMIT_JOB_TIME)) != 0) {
            if (lt_job_targets_self_or_opaque(JobHandle)) {
                void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
                if (!lt_is_self_caller(realCaller)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtSetInformationJobObject orig = LT_ORIG(orig_nt_set_info_job);
        return orig
            ? orig(JobHandle, JobObjectInformationClass, JobObjectInformation, JobObjectInformationLength)
            : (LONG)0xC0000022L;
    }
}

static int lt_is_in_self_spawn(void);

static LONG NTAPI lt_hook_nt_queue_apc_thread(
        HANDLE ThreadHandle, PVOID ApcRoutine, PVOID ApcArgument1, PVOID ApcArgument2, PVOID ApcArgument3) {
    void *directCaller = __builtin_return_address(0);
    if (!lt_is_self_caller(directCaller) && !lt_is_own_tls()) {
        if (ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
        if (ThreadHandle != NULL) {
            int unknown = 0;
            DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
            if ((tid != 0 && lt_is_protected_tid(tid)) || unknown) {
                void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
                if (!lt_is_trusted_caller_addr(realCaller)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtQueueApcThread orig = LT_ORIG(orig_nt_queue_apc);
        return orig
            ? orig(ThreadHandle, ApcRoutine, ApcArgument1, ApcArgument2, ApcArgument3)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_queue_apc_thread_ex(
        HANDLE ThreadHandle, HANDLE UserApcReserveHandle, PVOID ApcRoutine,
        PVOID ApcArgument1, PVOID ApcArgument2, PVOID ApcArgument3) {
    void *directCaller = __builtin_return_address(0);
    if (!lt_is_self_caller(directCaller) && !lt_is_own_tls()) {
        if (ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
        if (ThreadHandle != NULL) {
            int unknown = 0;
            DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
            if ((tid != 0 && lt_is_protected_tid(tid)) || unknown) {
                void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
                if (!lt_is_trusted_caller_addr(realCaller)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtQueueApcThreadEx orig = LT_ORIG(orig_nt_queue_apc_ex);
        return orig
            ? orig(ThreadHandle, UserApcReserveHandle, ApcRoutine, ApcArgument1, ApcArgument2, ApcArgument3)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_queue_apc_thread_ex2(
        HANDLE ThreadHandle, HANDLE UserApcReserveHandle, ULONG QueueUserApcFlags,
        PVOID ApcRoutine, PVOID ApcArgument1, PVOID ApcArgument2, PVOID ApcArgument3) {
    void *directCaller = __builtin_return_address(0);
    if (!lt_is_self_caller(directCaller) && !lt_is_own_tls()) {
        if (ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
        if (ThreadHandle != NULL) {
            int unknown = 0;
            DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
            if ((tid != 0 && lt_is_protected_tid(tid)) || unknown) {
                void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
                if (!lt_is_trusted_caller_addr(realCaller)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtQueueApcThreadEx2 orig = LT_ORIG(orig_nt_queue_apc_ex2);
        return orig
            ? orig(ThreadHandle, UserApcReserveHandle, QueueUserApcFlags,
                   ApcRoutine, ApcArgument1, ApcArgument2, ApcArgument3)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_terminate_job_object(HANDLE JobHandle, LONG ExitStatus) {
    if (JobHandle != NULL) {
        if (lt_job_targets_self_or_opaque(JobHandle)) {
            if (!lt_should_allow_process_exit((int)ExitStatus, NULL)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return 0;
            }
        }
    }
    {
        pfn_NtTerminateJobObject orig = LT_ORIG(orig_nt_terminate_job);
        return orig ? orig(JobHandle, ExitStatus) : 0;
    }
}

static PVOID NTAPI lt_hook_rtl_add_veh(ULONG First, PVECTORED_EXCEPTION_HANDLER Handler) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (!Handler || !lt_kb_is_trusted_runtime_or_driver_addr((void *)(uintptr_t)Handler)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return NULL;
        }
        if (First != 0 && !lt_is_trusted_caller_addr(caller) && !lt_is_trusted_caller_addr((void *)(uintptr_t)Handler)) {
            First = 0;
            InterlockedIncrement64(&g_tguard.blocked_ops);
        }
    }
    {
        pfn_RtlAddVectoredExceptionHandler orig = LT_ORIG(orig_rtl_add_veh);
        return orig ? orig(First, Handler) : NULL;
    }
}

static ULONG NTAPI lt_hook_rtl_remove_veh(PVOID Handle) {
    if (lt_is_own_veh_handle(Handle) && !lt_is_self_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        pfn_RtlRemoveVectoredExceptionHandler orig = LT_ORIG(orig_rtl_remove_veh);
        return orig ? orig(Handle) : 0;
    }
}

static int lt_nt_oa_blocks_sysdll_open(PVOID ObjectAttributes, void *caller) {
    uintptr_t oaAddr, usAddr, bufAddr;
    const lt_nt_obj_attr_t *oa;
    const lt_nt_unicode_str_t *us;
    int isNtdll = 0;
    if (ObjectAttributes == NULL) return 0;
    oaAddr = (uintptr_t)ObjectAttributes;
    if (oaAddr < 0x10000ULL || oaAddr >= 0x00007FFFFFFF0000ULL || (oaAddr & 3u) != 0) return 0;
    if (!lt_tguard_readable(ObjectAttributes, sizeof(lt_nt_obj_attr_t))) return 0;
    oa = (const lt_nt_obj_attr_t *)ObjectAttributes;
    usAddr = (uintptr_t)oa->ObjectName;
    if (usAddr < 0x10000ULL || usAddr >= 0x00007FFFFFFF0000ULL || (usAddr & 1u) != 0) return 0;
    if (!lt_tguard_readable(oa->ObjectName, sizeof(lt_nt_unicode_str_t))) return 0;
    us = oa->ObjectName;
    if (us->Length < 18u || us->Length > 65534u || (us->Length & 1u) != 0) return 0;
    bufAddr = (uintptr_t)us->Buffer;
    if (bufAddr < 0x10000ULL || bufAddr >= 0x00007FFFFFFF0000ULL) return 0;

    {
        size_t totalW = (size_t)(us->Length / sizeof(wchar_t));
        size_t tailW = totalW > 256u ? 256u : totalW;
        const wchar_t *tailBuf = us->Buffer + (totalW - tailW);
        if (!lt_tguard_readable(tailBuf, tailW * sizeof(wchar_t))) return 0;
        if (!lt_wbuf_is_guarded_sysdll(tailBuf, tailW, &isNtdll)) {
            return 0;
        }
    }
    {
        void *realCaller = lt_find_non_crt_wrapper_caller(caller);
        if (isNtdll) {
            if (lt_is_self_caller(realCaller) || lt_is_system_runtime_caller(realCaller)) return 0;
        } else {
            if (lt_is_trusted_caller_addr(realCaller)) return 0;
        }
    }
    return 1;
}

static int lt_nt_oa_should_deny_ext(PVOID ObjectAttributes, ACCESS_MASK desired, ULONG opts, ULONG disp, void *caller) {
    if (lt_is_self_caller(caller) || lt_is_own_tls() || lt_is_in_self_spawn()) return 0;
    if (!ObjectAttributes || !lt_tguard_readable(ObjectAttributes, sizeof(lt_nt_obj_attr_t))) return 0;
    const lt_nt_obj_attr_t *oa = (const lt_nt_obj_attr_t *)ObjectAttributes;
    if (!oa->ObjectName || !lt_tguard_readable(oa->ObjectName, sizeof(lt_nt_unicode_str_t))) return 0;
    const lt_nt_unicode_str_t *us = oa->ObjectName;
    if (!us->Buffer || us->Length < 2u || (us->Length & 1u) != 0 || !lt_tguard_readable(us->Buffer, us->Length)) return 0;
    void *realC = lt_find_non_crt_wrapper_caller(caller);
    int foreign = (!realC && lt_is_pure_os_wrapper_thread_stack(caller))
            ? 0
            : (!realC || !lt_kb_is_trusted_runtime_or_driver_addr(realC));
    return lt_check_protected_bin_open_deny(us->Buffer, (USHORT)(us->Length / sizeof(wchar_t)), desired, opts, disp, foreign);
}

static LONG NTAPI lt_hook_nt_open_file(
        PHANDLE FileHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes,
        PVOID IoStatusBlock, ULONG ShareAccess, ULONG OpenOptions) {
    void *caller = __builtin_return_address(0);
    if (lt_nt_oa_blocks_sysdll_open(ObjectAttributes, caller)
            || lt_nt_oa_should_deny_ext(ObjectAttributes, DesiredAccess, OpenOptions, FILE_OPEN, caller)) {
        InterlockedIncrement64(&g_ks_file_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtOpenFile orig = LT_ORIG(orig_nt_open_file);
        return orig ? orig(FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, ShareAccess, OpenOptions)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_file(
        PHANDLE FileHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes,
        PVOID IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes,
        ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions,
        PVOID EaBuffer, ULONG EaLength) {
    void *caller = __builtin_return_address(0);
    if (lt_nt_oa_blocks_sysdll_open(ObjectAttributes, caller)
            || lt_nt_oa_should_deny_ext(ObjectAttributes, DesiredAccess, CreateOptions, CreateDisposition, caller)) {
        InterlockedIncrement64(&g_ks_file_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateFile orig = LT_ORIG(orig_nt_create_file);
        return orig ? orig(FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, AllocationSize,
                FileAttributes, ShareAccess, CreateDisposition, CreateOptions, EaBuffer, EaLength)
                    : (LONG)0xC0000022L;
    }
}

static HANDLE WINAPI lt_hook_k32_create_file_w(
        LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
        LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
        DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
    int isNtdll = 0;
    if (lpFileName && lt_path_is_guarded_sysdll_w(lpFileName, &isNtdll)) {
        void *realCaller = lt_find_non_crt_wrapper_caller(__builtin_return_address(0));
        int allowed = isNtdll
                ? (lt_is_self_caller(realCaller) || lt_is_system_runtime_caller(realCaller))
                : lt_is_trusted_caller_addr(realCaller);
        if (!allowed) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return INVALID_HANDLE_VALUE;
        }
    }
    {
        pfn_CreateFileW orig = LT_ORIG(orig_k32_create_file_w);
        return orig
            ? orig(lpFileName, dwDesiredAccess, dwShareMode,
                    lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile)
            : INVALID_HANDLE_VALUE;
    }
}

static HANDLE WINAPI lt_hook_kb_create_file_w(
        LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
        LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
        DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
    int isNtdll = 0;
    if (lpFileName && lt_path_is_guarded_sysdll_w(lpFileName, &isNtdll)) {
        void *caller = (void *)MH_TranslateTrampolineIP((LPCVOID)__builtin_return_address(0));
        int fromHookedK32 = (g_tguard.k32_cfw_hooked && lt_addr_in_module(caller, LT_MOD(mod_kernel32)));
        if (!fromHookedK32) {
            void *realCaller = lt_find_non_crt_wrapper_caller(caller);
            int allowed = isNtdll
                    ? (lt_is_self_caller(realCaller) || lt_is_system_runtime_caller(realCaller))
                    : lt_is_trusted_caller_addr(realCaller);
            if (!allowed) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                SetLastError(ERROR_ACCESS_DENIED);
                return INVALID_HANDLE_VALUE;
            }
        }
    }
    {
        pfn_CreateFileW orig = LT_ORIG(orig_kb_create_file_w);
        return orig
            ? orig(lpFileName, dwDesiredAccess, dwShareMode,
                    lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile)
            : INVALID_HANDLE_VALUE;
    }
}

static DWORD lt_resolve_jthread_tid(void *jthread_handle) {
    uintptr_t oop, jt, ost;
    if (!jthread_handle || g_tguard.off_thread_eetop <= 0
            || g_tguard.off_jt_osthread <= 0 || g_tguard.off_ost_tid <= 0) {
        return 0;
    }
    if (!lt_tguard_readable(jthread_handle, sizeof(uintptr_t))) return 0;
    oop = *(const uintptr_t *)jthread_handle;
    if (oop < 0x10000ULL || !lt_tguard_readable((const void *)(oop + (uintptr_t)g_tguard.off_thread_eetop), sizeof(uintptr_t))) {
        return 0;
    }
    jt = *(const uintptr_t *)(oop + (uintptr_t)g_tguard.off_thread_eetop);
    if (jt < 0x10000ULL || !lt_tguard_readable((const void *)(jt + (uintptr_t)g_tguard.off_jt_osthread), sizeof(uintptr_t))) {
        return 0;
    }
    ost = *(const uintptr_t *)(jt + (uintptr_t)g_tguard.off_jt_osthread);
    if (ost < 0x10000ULL || !lt_tguard_readable((const void *)(ost + (uintptr_t)g_tguard.off_ost_tid), sizeof(DWORD))) {
        return 0;
    }
    return *(const DWORD *)(ost + (uintptr_t)g_tguard.off_ost_tid);
}

static void lt_set_in_self_spawn(int on) {
    LONG p1 = InterlockedCompareExchange((volatile LONG *)&g_tguard.tls_in_self_spawn, 0, 0);
    if (p1 > 0) {
        TlsSetValue((DWORD)(p1 - 1), on ? (LPVOID)1 : NULL);
    }
}

static int lt_is_in_self_spawn(void) {
    LONG p1 = InterlockedCompareExchange((volatile LONG *)&g_tguard.tls_in_self_spawn, 0, 0);
    return p1 > 0 && TlsGetValue((DWORD)(p1 - 1)) != NULL;
}

static int lt_gate_allows_thread_control(void *ctx) {
    const struct lt_rt_table_ *rt;
    lt_u8 ok;
    LONG gateSlotP1;
    int roBound = (g_tg_ro_anchor.s.magic == LT_TG_RO_MAGIC && g_tg_ro_anchor.s.gate_bound != 0);
    lt_ref gateRef = roBound ? g_tg_ro_anchor.s.gate_mirror_ref : g_tguard.gate_mirror_ref;
    void *thrMid = roBound ? g_tg_ro_anchor.s.allow_thread_ctrl_mid : g_tguard.allow_thread_ctrl_mid;
    if (!ctx) return 0;
    if (!gateRef || !thrMid) return roBound ? 0 : 1;
    gateSlotP1 = InterlockedCompareExchange((volatile LONG *)&g_tguard.tls_in_gate, 0, 0);
    if (gateSlotP1 > 0) {
        if (TlsGetValue((DWORD)(gateSlotP1 - 1)) != NULL) return 1;
    }
    if (!lt_tguard_readable(ctx, sizeof(void *))) return 0;
    rt = *(const struct lt_rt_table_ *const *)ctx;
    if (!rt || !rt->CallStaticBooleanMethodA) return 0;
    if (gateSlotP1 > 0) {
        TlsSetValue((DWORD)(gateSlotP1 - 1), (LPVOID)1);
    }
    ok = rt->CallStaticBooleanMethodA(ctx, gateRef, thrMid, NULL);
    if (rt->ExceptionCheck && rt->ExceptionCheck(ctx)) {
        if (rt->ExceptionClear) rt->ExceptionClear(ctx);
        ok = 0;
    }
    if (gateSlotP1 > 0) {
        TlsSetValue((DWORD)(gateSlotP1 - 1), NULL);
    }
    return ok ? 1 : 0;
}

static BOOL WINAPI lt_hook_kb_create_process_internal_w(
        HANDLE hUserToken, LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi,
        PHANDLE hNewToken) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessInternalW orig = LT_ORIG(orig_kb_create_process_internal_w);
        return orig
            ? orig(hUserToken, app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi, hNewToken)
            : FALSE;
    }
}

static BOOL WINAPI lt_hook_kb_create_process_w(
        LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessW orig = LT_ORIG(orig_kb_create_process_w);
        return orig ? orig(app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_kb_create_process_a(
        LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCSTR cwd, LPSTARTUPINFOA si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessA orig = LT_ORIG(orig_kb_create_process_a);
        return orig ? orig(app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_k32_create_process_w(
        LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessW orig = LT_ORIG(orig_k32_create_process_w);
        return orig ? orig(app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_k32_create_process_a(
        LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCSTR cwd, LPSTARTUPINFOA si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessA orig = LT_ORIG(orig_k32_create_process_a);
        return orig ? orig(app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_adv_cp_as_user_w(
        HANDLE hTok, LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessAsUserW orig = LT_ORIG(orig_adv_cp_as_user_w);
        return orig ? orig(hTok, app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_adv_cp_as_user_a(
        HANDLE hTok, LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
        BOOL inherit, DWORD flags, LPVOID envBlock, LPCSTR cwd, LPSTARTUPINFOA si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessAsUserA orig = LT_ORIG(orig_adv_cp_as_user_a);
        return orig ? orig(hTok, app, cmd, pa, ta, inherit, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_adv_cp_with_logon_w(
        LPCWSTR user, LPCWSTR dom, LPCWSTR pass, DWORD logonFlags, LPCWSTR app, LPWSTR cmd,
        DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessWithLogonW orig = LT_ORIG(orig_adv_cp_with_logon_w);
        return orig ? orig(user, dom, pass, logonFlags, app, cmd, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static BOOL WINAPI lt_hook_adv_cp_with_token_w(
        HANDLE hTok, DWORD logonFlags, LPCWSTR app, LPWSTR cmd,
        DWORD flags, LPVOID envBlock, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateProcessWithTokenW orig = LT_ORIG(orig_adv_cp_with_token_w);
        return orig ? orig(hTok, logonFlags, app, cmd, flags, envBlock, cwd, si, pi) : FALSE;
    }
}

static LONG NTAPI lt_hook_nt_create_user_process(
        PHANDLE ProcessHandle, PHANDLE ThreadHandle, ACCESS_MASK ProcessDesiredAccess, ACCESS_MASK ThreadDesiredAccess,
        PVOID ProcessObjectAttributes, PVOID ThreadObjectAttributes, ULONG ProcessFlags, ULONG ThreadFlags,
        PVOID ProcessParameters, PVOID CreateInfo, PVOID AttributeList) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateUserProcess orig = LT_ORIG(orig_nt_create_user_process);
        return orig
            ? orig(ProcessHandle, ThreadHandle, ProcessDesiredAccess, ThreadDesiredAccess,
                ProcessObjectAttributes, ThreadObjectAttributes, ProcessFlags, ThreadFlags,
                ProcessParameters, CreateInfo, AttributeList)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_process_ex(
        PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, HANDLE ParentProcess,
        ULONG Flags, HANDLE SectionHandle, HANDLE DebugPort, HANDLE ExceptionPort, BOOLEAN InJob) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateProcessEx orig = LT_ORIG(orig_nt_create_process_ex);
        return orig
            ? orig(ProcessHandle, DesiredAccess, ObjectAttributes, ParentProcess,
                Flags, SectionHandle, DebugPort, ExceptionPort, InJob)
            : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_process(
        PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, HANDLE ParentProcess,
        BOOLEAN InheritObjectTable, HANDLE SectionHandle, HANDLE DebugPort, HANDLE ExceptionPort) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateProcess orig = LT_ORIG(orig_nt_create_process);
        return orig
            ? orig(ProcessHandle, DesiredAccess, ObjectAttributes, ParentProcess,
                InheritObjectTable, SectionHandle, DebugPort, ExceptionPort)
            : (LONG)0xC0000022L;
    }
}

static int lt_is_protected_jthread_name(void *jthread) {
    jvmtiEnv *ti = g_tguard.ti;
    const struct jvmtiInterface_1_ *api = g_tguard.ti_api ? g_tguard.ti_api : (ti ? *ti : NULL);
    jvmtiThreadInfo tinfo;
    int prot = 0;
    if (!jthread || !ti || !api || !api->GetThreadInfo) return 0;
    memset(&tinfo, 0, sizeof(tinfo));
    if (api->GetThreadInfo(ti, (lt_ref)jthread, &tinfo) == JVMTI_ERROR_NONE && tinfo.name) {
        const char *cname = tinfo.name;
        if (strcmp(cname, "main") == 0
                || strcmp(cname, "Render thread") == 0
                || strcmp(cname, "Server thread") == 0
                || strncmp(cname, "modloading-worker-", 18) == 0
                || strncmp(cname, "Netty ", 6) == 0
                || strncmp(cname, "Worker-Main-", 12) == 0
                || strncmp(cname, "IO-Worker-", 10) == 0
                || strncmp(cname, "ForkJoinPool", 12) == 0
                || strncmp(cname, "lt-", 3) == 0
                || strncmp(cname, "LessierTranscen", 15) == 0) {
            prot = 1;
        }
        if (api->Deallocate) {
            api->Deallocate(ti, (unsigned char *)tinfo.name);
        }
    }
    return prot;
}

static int lt_is_protected_jthread(void *jthread) {
    DWORD tid = lt_resolve_jthread_tid(jthread);
    if (tid != 0 && lt_is_protected_tid(tid)) {
        return 1;
    }
    return lt_is_protected_jthread_name(jthread);
}

static void __stdcall lt_hook_jvm_suspend_thread(void *ctx, void *jthread) {
    if (lt_is_protected_jthread(jthread)
            || InterlockedCompareExchange(&g_tguard.all_return_active, 0, 0)
            || !lt_gate_allows_thread_control(ctx)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_JVM_SuspendThread orig = LT_ORIG(orig_jvm_suspend_thread);
        if (orig) orig(ctx, jthread);
    }
}

static void __stdcall lt_hook_jvm_stop_thread(void *ctx, void *jthread, void *throwable) {
    if (lt_is_protected_jthread(jthread)
            || InterlockedCompareExchange(&g_tguard.all_return_active, 0, 0)
            || !lt_gate_allows_thread_control(ctx)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_JVM_StopThread orig = LT_ORIG(orig_jvm_stop_thread);
        if (orig) orig(ctx, jthread, throwable);
    }
}

static void lt_resume_all_protected_tids(void) {
    DWORD selfTid = GetCurrentThreadId();
    int i;
    for (i = 0; i < LT_MAX_PROT_TIDS; ++i) {
        DWORD tid = (DWORD)InterlockedCompareExchange(&g_tguard.prot_tids[i], 0, 0);
        if (tid == 0 || tid == selfTid) continue;
        HANDLE h = lt_vm_open_thread(THREAD_SUSPEND_RESUME, tid);
        if (h) {
            ULONG prev = 0;
            int guard = 0;
            while (guard++ < 16 && lt_vm_resume_thread(h, &prev) >= 0 && prev > 1) {
            }
            CloseHandle(h);
        }
    }
}






static int lt_kb_wbuf_contains_ci(const wchar_t *buf, size_t wlen, const char *needle) {
    size_t nlen;
    if (!buf || !needle) return 0;
    nlen = strlen(needle);
    if (nlen == 0 || wlen < nlen) return 0;
    for (size_t i = 0; i + nlen <= wlen; ++i) {
        size_t j = 0;
        for (; j < nlen; ++j) {
            wchar_t wc = buf[i + j];
            if (wc == L'/') wc = L'\\';
            int a = (wc < 128) ? ((wc >= L'A' && wc <= L'Z') ? (int)(wc + 32) : (int)wc) : (int)wc;
            int b = (unsigned char)needle[j];
            if (b >= 'A' && b <= 'Z') b += 32;
            if (b == '/') b = '\\';
            if (a != b) break;
        }
        if (j == nlen) return 1;
    }
    return 0;
}

static int lt_kb_wbuf_starts_ci(const wchar_t *buf, size_t wlen, const char *pfx) {
    size_t plen;
    if (!buf || !pfx) return 0;
    plen = strlen(pfx);
    if (wlen < plen) return 0;
    for (size_t i = 0; i < plen; ++i) {
        wchar_t wc = buf[i];
        int a = (wc < 128) ? ((wc >= L'A' && wc <= L'Z') ? (int)(wc + 32) : (int)wc) : (int)wc;
        int b = (unsigned char)pfx[i];
        if (b >= 'A' && b <= 'Z') b += 32;
        if (a != b) return 0;
    }
    return 1;
}

static const wchar_t *lt_kb_wbasename(const wchar_t *buf, size_t wlen, size_t *outLen) {
    size_t start = 0;
    for (size_t k = wlen; k > 0; --k) {
        if (buf[k - 1] == L'\\' || buf[k - 1] == L'/') {
            start = k;
            break;
        }
    }
    if (outLen) *outLen = wlen - start;
    return buf + start;
}

static int lt_kb_is_whitelisted_mc_native_base(const wchar_t *base, size_t blen) {
    if (!base || blen < 3u || blen >= MAX_PATH) return 0;
    WCHAR tmp[MAX_PATH], low[MAX_PATH];
    memcpy(tmp, base, blen * sizeof(WCHAR));
    tmp[blen] = L'\0';
    ks_normalize_lower(tmp, low, MAX_PATH);
    return ks_is_allowed_mc_native_basename_ex_l(low, 0, NULL);
}

static int lt_kb_is_instrument_dll_w(const wchar_t *buf, size_t wlen) {
    if (!buf || wlen < 10u) return 0;
    if (lt_kb_wbuf_contains_ci(buf, wlen, "instrument.dll")) return 1;
    size_t blen = 0;
    const wchar_t *base = lt_kb_wbasename(buf, wlen, &blen);
    if (blen == 10u && lt_kb_wbuf_starts_ci(base, blen, "instrument")) return 1;
    if (blen == 14u && lt_kb_wbuf_starts_ci(base, blen, "instrument.dll")) return 1;
    return 0;
}

static int lt_kb_is_trusted_nt_image_path_w(const wchar_t *path, size_t len) {
    if (!path || len < 4u) return 0;
    if (lt_kb_is_instrument_dll_w(path, len)
            || lt_kb_wbuf_contains_ci(path, len, "jnidispatch")
            || lt_kb_wbuf_contains_ci(path, len, "\\mods\\")
            || lt_kb_wbuf_contains_ci(path, len, "/mods/")
            || lt_kb_wbuf_contains_ci(path, len, "\\coremods\\")
            || lt_kb_wbuf_contains_ci(path, len, "/coremods/")
            || lt_kb_wbuf_contains_ci(path, len, "..\\")
            || lt_kb_wbuf_contains_ci(path, len, "../")) {
        return 0;
    }
    if (lt_kb_wbuf_contains_ci(path, len, "\\windows\\system32\\")
            || lt_kb_wbuf_contains_ci(path, len, "\\windows\\syswow64\\")
            || lt_kb_wbuf_contains_ci(path, len, "\\windows\\winsxs\\")
            || lt_kb_wbuf_contains_ci(path, len, "\\program files\\")
            || lt_kb_wbuf_contains_ci(path, len, "\\program files (x86)\\")) {
        return 1;
    }
    if (g_tguard.jdk_bin_dir_len > 2u) {
        if (lt_wprefix_ci(path, g_tguard.jdk_bin_dir, g_tguard.jdk_bin_dir_len)) {
            return 1;
        }

        if (g_tguard.jdk_bin_dir[1] == L':') {
            const wchar_t *tail = g_tguard.jdk_bin_dir + 2;
            size_t tlen = g_tguard.jdk_bin_dir_len - 2u;
            if (tlen >= 4u && len >= tlen) {
                for (size_t i = 0; i + tlen <= len; ++i) {
                    if (lt_wprefix_ci(path + i, tail, tlen)) return 1;
                }
            }
        }
    }
    {
        size_t blen = 0;
        const wchar_t *base = lt_kb_wbasename(path, len, &blen);
        if (lt_kb_is_whitelisted_mc_native_base(base, blen)) return 1;
    }
    return 0;
}

static int lt_kb_is_trusted_image_file_handle(HANDLE hFile) {
    typedef LONG (NTAPI *pfn_NtQueryObject_t)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    static pfn_NtQueryObject_t s_nt_query_object = NULL;
    if (!hFile || hFile == INVALID_HANDLE_VALUE) return 0;
    if (!s_nt_query_object && LT_MOD(mod_ntdll)) {
        s_nt_query_object = (pfn_NtQueryObject_t)lt_pe_get_export(LT_MOD(mod_ntdll), "NtQueryObject");
    }
    if (s_nt_query_object) {
        struct {
            USHORT Length;
            USHORT MaximumLength;
            PWSTR  Buffer;
            WCHAR  Data[512];
        } obi;
        ULONG retLen = 0;
        memset(&obi, 0, sizeof(obi));
        if (s_nt_query_object(hFile, 1u , &obi, (ULONG)sizeof(obi), &retLen) >= 0
                && obi.Buffer && obi.Length >= 4u && (obi.Length & 1u) == 0u) {
            size_t n = (size_t)(obi.Length / sizeof(WCHAR));
            if (n > 510u) n = 510u;
            return lt_kb_is_trusted_nt_image_path_w(obi.Buffer, n);
        }
    }
    wchar_t pathBuf[512];
    DWORD len = GetFinalPathNameByHandleW(hFile, pathBuf, 510, VOLUME_NAME_NT);
    if (len == 0 || len >= 510) return 0;
    pathBuf[len] = L'\0';
    return lt_kb_is_trusted_nt_image_path_w(pathBuf, len);
}

static int lt_kb_is_trusted_runtime_or_driver_addr(void *addr) {
    HMODULE hMod = NULL;
    wchar_t modPath[512];
    DWORD len;
    if (!addr) return 0;

    if (lt_is_self_caller(addr) || lt_is_system_runtime_caller(addr)) return 1;
    if (g_tguard.mod_user32 && lt_addr_in_module(addr, g_tguard.mod_user32)) return 1;
    if (g_tguard.mod_win32u && lt_addr_in_module(addr, g_tguard.mod_win32u)) return 1;
    if (ks_is_peb_trusted_addr_lockfree((uintptr_t)addr) || ks_is_live_peb_trusted_addr_lockfree((uintptr_t)addr)) return 1;
    if (ks_is_tid_in_ldr(GetCurrentThreadId())) {


        SIZE_T n = lt_vm_query_mapped_file(addr, modPath, 510);
        return (n > 0) ? lt_kb_is_trusted_nt_image_path_w(modPath, n) : 0;
    }
    if (!GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)addr, &hMod) || !hMod) {
        return 0;
    }
    if (lt_is_trusted_exit_module(hMod)) return 1;
    len = GetModuleFileNameW(hMod, modPath, 510);
    if (len == 0 || len >= 510) return 0;
    modPath[len] = L'\0';
    return lt_kb_is_trusted_nt_image_path_w(modPath, len);
}

static int lt_kb_is_own_dll_name_us(const lt_nt_unicode_str_t *us) {
    if (!us || !us->Buffer || us->Length < 10u || us->Length > 65534u || (us->Length & 1u) != 0) return 0;
    size_t wlen = (size_t)(us->Length / sizeof(wchar_t));
    if (!lt_tguard_readable(us->Buffer, us->Length)) return 0;
    return lt_kb_wbuf_contains_ci(us->Buffer, wlen, "transcen-vitals")
        || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "vitals_layer");
}

static int lt_kb_should_block_ldr_load_dll(const lt_nt_unicode_str_t *us, void *caller) {
    if (lt_is_self_caller(caller) || lt_is_own_tls() || lt_is_in_self_spawn()) return 0;
    if (!us || !us->Buffer || us->Length < 2u || us->Length > 65534u || (us->Length & 1u) != 0) return 0;
    size_t wlen = (size_t)(us->Length / sizeof(wchar_t));
    if (!lt_tguard_readable(us->Buffer, us->Length)) return 0;
    if (lt_kb_is_instrument_dll_w(us->Buffer, wlen)
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "jnidispatch")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\mods\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "/mods/")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\coremods\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "/coremods/")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "..\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "../")) {
        return 1;
    }
    int hasSep = 0;
    for (size_t i = 0; i < wlen; ++i) {
        if (us->Buffer[i] == L'\\' || us->Buffer[i] == L'/' || us->Buffer[i] == L':') {
            hasSep = 1;
            break;
        }
    }
    if (!hasSep) {

        return 0;
    }

    if ((g_tguard.win_sys_dir_len > 0 && lt_wprefix_ci(us->Buffer, g_tguard.win_sys_dir, g_tguard.win_sys_dir_len))
            || (g_tguard.jdk_bin_dir_len > 0 && lt_wprefix_ci(us->Buffer, g_tguard.jdk_bin_dir, g_tguard.jdk_bin_dir_len))
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\windows\\system32\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\windows\\syswow64\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\windows\\winsxs\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\program files\\")
            || lt_kb_wbuf_contains_ci(us->Buffer, wlen, "\\program files (x86)\\")) {
        return 0;
    }
    size_t blen = 0;
    const wchar_t *base = lt_kb_wbasename(us->Buffer, wlen, &blen);
    void *realCaller = lt_find_non_wrapper_caller(caller);
    if (lt_kb_is_whitelisted_mc_native_base(base, blen)) {

        int isUnc = (wlen >= 2u && (us->Buffer[0] == L'\\' || us->Buffer[0] == L'/')
                && (us->Buffer[1] == L'\\' || us->Buffer[1] == L'/')
                && !(wlen >= 4u && us->Buffer[2] == L'?' && (us->Buffer[3] == L'\\' || us->Buffer[3] == L'/')))
                || lt_kb_wbuf_starts_ci(us->Buffer, wlen, "\\??\\unc\\")
                || lt_kb_wbuf_starts_ci(us->Buffer, wlen, "/?""?/unc/")
                || lt_kb_wbuf_starts_ci(us->Buffer, wlen, "\\\\?\\unc\\")
                || lt_kb_wbuf_starts_ci(us->Buffer, wlen, "//?/unc/");
        int hasAds = 0;
        for (size_t k = 0; k < wlen; ++k) {
            if (us->Buffer[k] == L':') {
                if (!(k == 1u || (k == 5u && (us->Buffer[0] == L'\\' || us->Buffer[0] == L'/')))) {
                    hasAds = 1;
                    break;
                }
            }
        }
        if (!isUnc && !hasAds && ((realCaller && lt_kb_is_trusted_runtime_or_driver_addr(realCaller))
                || (!realCaller && lt_is_pure_os_loader_thread_stack(caller)))) {
            return 0;
        }
        return 1;
    }

    if (realCaller && lt_addr_in_module(realCaller, LT_MOD(mod_ntdll))) return 0;
    return 1;
}

static volatile LONG g_mg_need_deferred = 0;

static LONG NTAPI lt_hook_ldr_load_dll(
        PWCHAR PathToFile, PULONG Flags, PVOID ModuleFileName, PHANDLE ModuleHandle) {
    void *caller = __builtin_return_address(0);
    int isSelfOrOwn = (lt_is_self_caller(caller) || lt_is_own_tls() || lt_is_in_self_spawn()) ? 1 : 0;
    int callerTrustedForAdmit = 0;
    const lt_nt_unicode_str_t *validUs = NULL;
    if (ModuleFileName && lt_tguard_readable(ModuleFileName, sizeof(lt_nt_unicode_str_t))) {
        const lt_nt_unicode_str_t *us = (const lt_nt_unicode_str_t *)ModuleFileName;
        if (lt_kb_should_block_ldr_load_dll(us, caller)) {
            if (ModuleHandle && lt_tguard_writable(ModuleHandle, sizeof(HANDLE))) *ModuleHandle = NULL;
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
        if (!isSelfOrOwn
                && us->Buffer && us->Length >= 2u && (us->Length & 1u) == 0
                && lt_tguard_readable(us->Buffer, us->Length)) {
            validUs = us;
            size_t cch = (size_t)(us->Length / sizeof(wchar_t));
            int hasSep = 0;
            for (size_t k = 0; k < cch; ++k) {
                if (us->Buffer[k] == L'\\' || us->Buffer[k] == L'/' || us->Buffer[k] == L':') { hasSep = 1; break; }
            }
            if (!hasSep && !lt_is_allowed_bare_dll(us->Buffer, us->Length)) {
                void *realC = lt_find_non_wrapper_caller(caller);
                if (!lt_kb_is_trusted_runtime_or_driver_addr(realC)) {
                    if (ModuleHandle && lt_tguard_writable(ModuleHandle, sizeof(HANDLE))) *ModuleHandle = NULL;
                    ks_enqueue_async_log(1u, (uintptr_t)realC, 0, us->Length, "KS_BLOCK_BARE_DLL");
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    DWORD curTid = GetCurrentThreadId();
    if (!isSelfOrOwn) {
        void *admitRealC = lt_find_non_wrapper_caller(caller);
        if (!admitRealC) {
            callerTrustedForAdmit = lt_is_pure_os_loader_thread_stack(caller) ? 1 : 0;
        } else if (lt_is_self_caller(admitRealC)
                || lt_is_system_runtime_caller(admitRealC)
                || ks_is_peb_trusted_addr_lockfree((uintptr_t)admitRealC)
                || ks_is_live_peb_trusted_addr_lockfree((uintptr_t)admitRealC)) {
            callerTrustedForAdmit = 1;
        }

        if (callerTrustedForAdmit && validUs && !ks_is_tid_in_ldr(curTid)) {
            ks_pre_admit_mc_native_for_ldr_us(validUs->Buffer, validUs->Length);
        }
    }
    {
        pfn_LdrLoadDll orig = LT_ORIG(orig_ldr_load_dll);
        int ldrSlot = ks_ldr_tid_enter(curTid);
        LONG st = orig ? orig(PathToFile, Flags, ModuleFileName, ModuleHandle) : (LONG)0xC0000022L;
        ks_ldr_tid_leave(ldrSlot);
        if (st == 0 && !isSelfOrOwn) {
            HMODULE loadedMod = NULL;
            if (ModuleHandle && lt_tguard_readable(ModuleHandle, sizeof(HANDLE))) {
                loadedMod = (HMODULE)(*ModuleHandle);
            }
            InterlockedExchange(&g_mg_need_deferred, 1);
            if (!ks_is_tid_in_ldr(curTid)) {
                if (callerTrustedForAdmit) {
                    if (loadedMod) {
                        ks_admit_loaded_mc_native_module(loadedMod);
                    }
                    ks_drain_pending_admit_mods_and_peb();
                }
                InterlockedExchange(&g_ks_need_pe_refresh, 0);
                ks_refresh_trusted_pe_from_peb();
            } else {
                if (callerTrustedForAdmit && loadedMod) {
                    ks_enqueue_pending_admit_mod(loadedMod);
                }
                InterlockedExchange(&g_ks_need_pe_refresh, 1);
            }
        }
        __asm__ volatile("" : "+r"(st) :: "memory");
        return st;
    }
}

static LONG NTAPI lt_hook_ldr_get_dll_handle(
        PWSTR DllPath, PULONG DllCharacteristics, PVOID DllName, PVOID *DllHandle) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && DllName && lt_tguard_readable(DllName, sizeof(lt_nt_unicode_str_t))) {
        if (lt_kb_is_own_dll_name_us((const lt_nt_unicode_str_t *)DllName)) {
            if (DllHandle && lt_tguard_writable(DllHandle, sizeof(PVOID))) *DllHandle = NULL;
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000135L;
        }
    }
    {
        pfn_LdrGetDllHandle orig = LT_ORIG(orig_ldr_get_dll_handle);
        LONG st = orig ? orig(DllPath, DllCharacteristics, DllName, DllHandle) : (LONG)0xC0000135L;
        if (st == 0 && !lt_is_self_caller(caller) && DllHandle && lt_tguard_readable(DllHandle, sizeof(PVOID))) {
            if ((HMODULE)(*DllHandle) == LT_MOD(mod_self)) {
                if (lt_tguard_writable(DllHandle, sizeof(PVOID))) *DllHandle = NULL;
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000135L;
            }
        }
        return st;
    }
}

static LONG NTAPI lt_hook_ldr_get_dll_handle_ex(
        ULONG Flags, PWSTR DllPath, PULONG DllCharacteristics, PVOID DllName, PVOID *DllHandle) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && DllName && lt_tguard_readable(DllName, sizeof(lt_nt_unicode_str_t))) {
        if (lt_kb_is_own_dll_name_us((const lt_nt_unicode_str_t *)DllName)) {
            if (DllHandle && lt_tguard_writable(DllHandle, sizeof(PVOID))) *DllHandle = NULL;
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000135L;
        }
    }
    {
        pfn_LdrGetDllHandleEx orig = LT_ORIG(orig_ldr_get_dll_handle_ex);
        LONG st = orig ? orig(Flags, DllPath, DllCharacteristics, DllName, DllHandle) : (LONG)0xC0000135L;
        if (st == 0 && !lt_is_self_caller(caller) && DllHandle && lt_tguard_readable(DllHandle, sizeof(PVOID))) {
            if ((HMODULE)(*DllHandle) == LT_MOD(mod_self)) {
                if (lt_tguard_writable(DllHandle, sizeof(PVOID))) *DllHandle = NULL;
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000135L;
            }
        }
        return st;
    }
}

static BOOL WINAPI lt_hook_set_dll_dir_w(LPCWSTR lpPathName) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_SetDllDirectoryW orig = LT_ORIG(orig_set_dll_dir_w);
        return orig ? orig(lpPathName) : FALSE;
    }
}

static BOOL WINAPI lt_hook_set_dll_dir_a(LPCSTR lpPathName) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_SetDllDirectoryA orig = LT_ORIG(orig_set_dll_dir_a);
        return orig ? orig(lpPathName) : FALSE;
    }
}

static PVOID WINAPI lt_hook_add_dll_dir(LPCWSTR NewDirectory) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return NULL;
    }
    {
        pfn_AddDllDirectory orig = LT_ORIG(orig_add_dll_dir);
        return orig ? orig(NewDirectory) : NULL;
    }
}

static BOOL WINAPI lt_hook_set_default_dll_dirs(DWORD DirectoryFlags) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_SetDefaultDllDirectories orig = LT_ORIG(orig_set_default_dll_dirs);
        return orig ? orig(DirectoryFlags) : FALSE;
    }
}

static int lt_kb_prot_is_exec(ULONG prot) {
    DWORD base = prot & 0xFFu;
    return base == PAGE_EXECUTE || base == PAGE_EXECUTE_READ
        || base == PAGE_EXECUTE_READWRITE || base == PAGE_EXECUTE_WRITECOPY;
}

static LONG NTAPI lt_hook_nt_create_section(
        PHANDLE SectionHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes,
        PLARGE_INTEGER MaximumSize, ULONG SectionPageProtection, ULONG AllocationAttributes, HANDLE FileHandle) {
    if (lt_kb_prot_is_exec(SectionPageProtection) || (AllocationAttributes & SEC_IMAGE) != 0) {
        void *directCaller = __builtin_return_address(0);
        void *realCaller = lt_find_non_wrapper_caller(directCaller);
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            int okParallelLdr = ((AllocationAttributes & SEC_IMAGE) != 0
                    && FileHandle != NULL
                    && lt_is_pure_os_loader_thread_stack(directCaller)
                    && lt_kb_is_trusted_image_file_handle(FileHandle));
            if (!okParallelLdr) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtCreateSection orig = LT_ORIG(orig_nt_create_section);
        return orig ? orig(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize,
                           SectionPageProtection, AllocationAttributes, FileHandle) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_section_ex(
        PHANDLE SectionHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes,
        PLARGE_INTEGER MaximumSize, ULONG SectionPageProtection, ULONG AllocationAttributes,
        HANDLE FileHandle, PVOID ExtendedParameters, ULONG ExtendedParameterCount) {
    if (lt_kb_prot_is_exec(SectionPageProtection) || (AllocationAttributes & SEC_IMAGE) != 0) {
        void *directCaller = __builtin_return_address(0);
        void *realCaller = lt_find_non_wrapper_caller(directCaller);
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            int okParallelLdr = ((AllocationAttributes & SEC_IMAGE) != 0
                    && FileHandle != NULL
                    && lt_is_pure_os_loader_thread_stack(directCaller)
                    && lt_kb_is_trusted_image_file_handle(FileHandle));
            if (!okParallelLdr) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtCreateSectionEx orig = LT_ORIG(orig_nt_create_section_ex);
        return orig ? orig(SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize,
                           SectionPageProtection, AllocationAttributes, FileHandle,
                           ExtendedParameters, ExtendedParameterCount) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_map_view_of_section(
        HANDLE SectionHandle, HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits,
        SIZE_T CommitSize, PLARGE_INTEGER SectionOffset, PSIZE_T ViewSize,
        ULONG InheritDisposition, ULONG AllocationType, ULONG Win32Protect) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (BaseAddress && lt_tguard_readable(BaseAddress, sizeof(PVOID)) && *BaseAddress != NULL) {
            SIZE_T vsz = (ViewSize && lt_tguard_readable(ViewSize, sizeof(SIZE_T)) && *ViewSize > 0) ? *ViewSize : 4096u;
            if (MH_IsProtectedRange(*BaseAddress, vsz) || lt_is_extra_protected_range(*BaseAddress, vsz)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
        if (lt_kb_prot_is_exec(Win32Protect)) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)
                    && !lt_is_pure_os_loader_thread_stack(caller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtMapViewOfSection orig = LT_ORIG(orig_nt_map_view);
        return orig ? orig(SectionHandle, ProcessHandle, BaseAddress, ZeroBits, CommitSize,
                           SectionOffset, ViewSize, InheritDisposition, AllocationType, Win32Protect)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_map_view_of_section_ex(
        HANDLE SectionHandle, HANDLE ProcessHandle, PVOID *BaseAddress, PLARGE_INTEGER SectionOffset,
        PSIZE_T ViewSize, ULONG AllocationType, ULONG PageProtection, PVOID ExtParams, ULONG ExtParamCount) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (BaseAddress && lt_tguard_readable(BaseAddress, sizeof(PVOID)) && *BaseAddress != NULL) {
            SIZE_T vsz = (ViewSize && lt_tguard_readable(ViewSize, sizeof(SIZE_T)) && *ViewSize > 0) ? *ViewSize : 4096u;
            if (MH_IsProtectedRange(*BaseAddress, vsz) || lt_is_extra_protected_range(*BaseAddress, vsz)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
        if (lt_kb_prot_is_exec(PageProtection)) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)
                    && !lt_is_pure_os_loader_thread_stack(caller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtMapViewOfSectionEx orig = LT_ORIG(orig_nt_map_view_ex);
        return orig ? orig(SectionHandle, ProcessHandle, BaseAddress, SectionOffset,
                           ViewSize, AllocationType, PageProtection, ExtParams, ExtParamCount)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_allocate_virtual_memory(
        HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits,
        PSIZE_T RegionSize, ULONG AllocationType, ULONG Protect) {
    if (lt_kb_prot_is_exec(Protect)) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtAllocateVirtualMemory orig = LT_ORIG(orig_nt_alloc_vm);
        return orig ? orig(ProcessHandle, BaseAddress, ZeroBits, RegionSize, AllocationType, Protect)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_allocate_virtual_memory_ex(
        HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize,
        ULONG AllocationType, ULONG PageProtection, PVOID ExtParams, ULONG ExtParamCount) {
    if (lt_kb_prot_is_exec(PageProtection)) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtAllocateVirtualMemoryEx orig = LT_ORIG(orig_nt_alloc_vm_ex);
        return orig ? orig(ProcessHandle, BaseAddress, RegionSize, AllocationType, PageProtection, ExtParams, ExtParamCount)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_unmap_view_of_section_ex(HANDLE ProcessHandle, PVOID BaseAddress, ULONG Flags) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        PVOID spanBase = BaseAddress;
        SIZE_T spanSize = 4096u;
        lt_get_alloc_span(BaseAddress, &spanBase, &spanSize);
        if (lt_is_self_caller(BaseAddress)
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_ntdll))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_kernel32))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_kernelbase))
                || lt_addr_in_module(BaseAddress, LT_MOD(mod_jvm))
                || MH_IsProtectedRange(spanBase, spanSize)
                || lt_is_extra_protected_range(spanBase, spanSize)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtUnmapViewOfSectionEx orig = LT_ORIG(orig_nt_unmap_view_ex);
        return orig ? orig(ProcessHandle, BaseAddress, Flags) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_read_virtual_memory(
        HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T NumberOfBytesToRead, PSIZE_T NumberOfBytesRead) {
    void *caller = __builtin_return_address(0);
    if (BaseAddress != NULL && NumberOfBytesToRead > 0 && !lt_is_self_caller(caller)
            && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        if (lt_is_extra_protected_range(BaseAddress, NumberOfBytesToRead)) {
            if (NumberOfBytesRead && lt_tguard_writable(NumberOfBytesRead, sizeof(SIZE_T))) *NumberOfBytesRead = 0;
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtReadVirtualMemory orig = LT_ORIG(orig_nt_read_vm);
        return orig ? orig(ProcessHandle, BaseAddress, Buffer, NumberOfBytesToRead, NumberOfBytesRead)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_set_information_virtual_memory(
        HANDLE ProcessHandle, ULONG VmInformationClass, ULONG_PTR NumberOfEntries,
        PVOID VirtualAddresses, PVOID VmInformation, ULONG VmInformationLength) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 0, caller)) {
        void *realCaller = lt_find_non_wrapper_caller(caller);
        if (!lt_is_trusted_caller_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtSetInformationVirtualMemory orig = LT_ORIG(orig_nt_set_info_vm);
        return orig ? orig(ProcessHandle, VmInformationClass, NumberOfEntries, VirtualAddresses,
                           VmInformation, VmInformationLength) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_thread(
        PHANDLE ThreadHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, HANDLE ProcessHandle,
        PVOID ClientId, PCONTEXT ThreadContext, PVOID InitialTeb, BOOLEAN CreateSuspended) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, caller)) {
        void *realCaller = lt_find_non_wrapper_caller(caller);
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtCreateThread orig = LT_ORIG(orig_nt_create_thread);
        return orig ? orig(ThreadHandle, DesiredAccess, ObjectAttributes, ProcessHandle,
                           ClientId, ThreadContext, InitialTeb, CreateSuspended) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_alert_thread(HANDLE ThreadHandle) {
    if (ThreadHandle != NULL) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(ThreadHandle, &unknown);
        if ((tid != 0 && lt_is_protected_tid(tid)) || unknown) {
            void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
            if (!lt_is_trusted_caller_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return (LONG)0xC0000022L;
            }
        }
    }
    {
        pfn_NtAlertThread orig = LT_ORIG(orig_nt_alert_thread);
        return orig ? orig(ThreadHandle) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_create_job_object(PHANDLE JobHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_trusted_caller_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateJobObject orig = LT_ORIG(orig_nt_create_job);
        return orig ? orig(JobHandle, DesiredAccess, ObjectAttributes) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_raise_exception(PEXCEPTION_RECORD ExceptionRecord, PCONTEXT ContextRecord, BOOLEAN FirstChance) {
    void *directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)__builtin_return_address(0));



    if (!lt_addr_in_module(directCaller, LT_MOD(mod_ntdll)) && !lt_is_self_caller(directCaller)) {
        void *realCaller = lt_find_non_wrapper_caller(directCaller);
        if (!lt_is_trusted_caller_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            if (!FirstChance && !lt_is_protected_tid(GetCurrentThreadId())) {
                lt_fastfail_park_stub_ex();
            }
            return (LONG)0xC0000022L;
        }
    }
    {
        pfn_NtRaiseException orig = LT_ORIG(orig_nt_raise_exception);
        return orig ? orig(ExceptionRecord, ContextRecord, FirstChance) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_raise_hard_error(
        LONG ErrorStatus, ULONG NumberOfParameters, ULONG UnicodeStringParameterMask,
        PULONG_PTR Parameters, ULONG ValidResponseOptions, PULONG Response) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_trusted_caller_addr(realCaller)) {
        if (Response && lt_tguard_writable(Response, sizeof(ULONG))) *Response = 0;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        pfn_NtRaiseHardError orig = LT_ORIG(orig_nt_raise_hard_error);
        return orig ? orig(ErrorStatus, NumberOfParameters, UnicodeStringParameterMask,
                           Parameters, ValidResponseOptions, Response) : 0;
    }
}

static LONG NTAPI lt_hook_nt_create_debug_object(
        PHANDLE DebugObjectHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, ULONG Flags) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtCreateDebugObject orig = LT_ORIG(orig_nt_create_debug_obj);
        return orig ? orig(DebugObjectHandle, DesiredAccess, ObjectAttributes, Flags) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_debug_active_process(HANDLE ProcessHandle, HANDLE DebugObjectHandle) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && lt_proc_handle_is_self_or_opaque(ProcessHandle, 1, caller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_NtDebugActiveProcess orig = LT_ORIG(orig_nt_debug_active_proc);
        return orig ? orig(ProcessHandle, DebugObjectHandle) : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_rtl_create_process_params_ex(
        PVOID *pProcessParameters, PVOID ImagePathName, PVOID DllPath, PVOID CurrentDirectory,
        PVOID CommandLine, PVOID Environment, PVOID WindowTitle, PVOID DesktopInfo,
        PVOID ShellInfo, PVOID RuntimeData, ULONG Flags) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    {
        pfn_RtlCreateProcessParametersEx orig = LT_ORIG(orig_rtl_create_proc_params_ex);
        return orig ? orig(pProcessParameters, ImagePathName, DllPath, CurrentDirectory, CommandLine,
                           Environment, WindowTitle, DesktopInfo, ShellInfo, RuntimeData, Flags)
                    : (LONG)0xC0000022L;
    }
}

static void NTAPI lt_hook_rtl_report_fatal_failure(PVOID arg) {
    if (!lt_is_self_caller(__builtin_return_address(0))) {
        int isJavaThread = 0;
        (void)lt_should_allow_process_exit(3, &isJavaThread);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    {
        pfn_RtlReportFatalFailure orig = LT_ORIG(orig_rtl_report_fatal_failure);
        if (orig) orig(arg);
    }
}

static int lt_kb_path_is_own_jar(const wchar_t *buf, size_t wlen) {
    if (!buf || wlen < 4) return 0;
    if (g_tg_ro_anchor.s.magic != LT_TG_RO_MAGIC || !g_tg_ro_anchor.s.own_jar_locked) return 0;
    const wchar_t *own = g_tg_ro_anchor.s.own_jar_wpath;
    size_t ownLen = wcslen(own);
    if (ownLen < 4) return 0;
    size_t ownBaseLen = 0;
    const wchar_t *ownBase = lt_kb_wbasename(own, ownLen, &ownBaseLen);
    size_t bLen = 0;
    const wchar_t *b = lt_kb_wbasename(buf, wlen, &bLen);
    if (bLen != ownBaseLen) return 0;
    for (size_t i = 0; i < bLen; ++i) {
        wchar_t a = b[i], c = ownBase[i];
        if (a >= L'A' && a <= L'Z') a = (wchar_t)(a + 32);
        if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
        if (a != c) return 0;
    }
    return 1;
}

static LONG NTAPI lt_hook_nt_set_information_file(
        HANDLE FileHandle, PVOID IoStatusBlock, PVOID FileInformation, ULONG Length, ULONG FileInformationClass) {

    if (FileHandle != NULL
            && (FileInformationClass == 13u || FileInformationClass == 64u
                || FileInformationClass == 10u || FileInformationClass == 65u
                || FileInformationClass == 20u)) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller)) {
            wchar_t pathBuf[512];
            DWORD plen = GetFinalPathNameByHandleW(FileHandle, pathBuf, 510, FILE_NAME_NORMALIZED);
            if (plen > 0 && plen < 510) {
                int isNt = 0;
                if (lt_kb_path_is_own_jar(pathBuf, plen) || lt_wbuf_is_guarded_sysdll(pathBuf, plen, &isNt)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtSetInformationFile orig = LT_ORIG(orig_nt_set_info_file);
        return orig ? orig(FileHandle, IoStatusBlock, FileInformation, Length, FileInformationClass)
                    : (LONG)0xC0000022L;
    }
}

static LONG NTAPI lt_hook_nt_delete_file(PVOID ObjectAttributes) {
    void *caller = __builtin_return_address(0);
    if (lt_nt_oa_should_deny_ext(ObjectAttributes, DELETE, FILE_DELETE_ON_CLOSE, FILE_OPEN, caller)) {
        InterlockedIncrement64(&g_ks_file_blocked_count);
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    if (!lt_is_self_caller(caller) && ObjectAttributes && lt_tguard_readable(ObjectAttributes, sizeof(lt_nt_obj_attr_t))) {
        const lt_nt_obj_attr_t *oa = (const lt_nt_obj_attr_t *)ObjectAttributes;
        if (oa->ObjectName && lt_tguard_readable(oa->ObjectName, sizeof(lt_nt_unicode_str_t))) {
            const lt_nt_unicode_str_t *us = oa->ObjectName;
            if (us->Buffer && us->Length >= 8u && us->Length <= 65534u && (us->Length & 1u) == 0
                    && lt_tguard_readable(us->Buffer, us->Length)) {
                size_t wlen = (size_t)(us->Length / sizeof(wchar_t));
                int isNt = 0;
                if (lt_kb_path_is_own_jar(us->Buffer, wlen) || lt_wbuf_is_guarded_sysdll(us->Buffer, wlen, &isNt)) {
                    InterlockedIncrement64(&g_tguard.blocked_ops);
                    return (LONG)0xC0000022L;
                }
            }
        }
    }
    {
        pfn_NtDeleteFile orig = LT_ORIG(orig_nt_delete_file);
        return orig ? orig(ObjectAttributes) : (LONG)0xC0000022L;
    }
}

static BOOL WINAPI lt_hook_terminate_process(HANDLE hProcess, UINT uExitCode) {
    void *caller = __builtin_return_address(0);
    if (hProcess == NULL || hProcess == (HANDLE)(LONG_PTR)-1
            || lt_proc_handle_is_self_or_opaque(hProcess, 1, caller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_TerminateProcess orig = LT_ORIG(orig_terminate_process);
        return orig ? orig(hProcess, uExitCode) : FALSE;
    }
}

static void WINAPI lt_hook_fatal_exit(int ExitCode) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(ExitCode, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    {
        pfn_FatalExit orig = LT_ORIG(orig_fatal_exit);
        if (orig) orig(ExitCode);
    }
}

static LONG WINAPI lt_hook_unhandled_ex_filter(PEXCEPTION_POINTERS ExceptionInfo) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    {
        pfn_UnhandledExceptionFilter orig = LT_ORIG(orig_unhandled_ex_filter);
        return orig ? orig(ExceptionInfo) : EXCEPTION_CONTINUE_SEARCH;
    }
}

static DWORD WINAPI lt_hook_suspend_thread(HANDLE hThread) {
    int unknown = 0;
    DWORD tid = lt_resolve_thread_tid(hThread, &unknown);
    if ((tid != 0 && lt_is_protected_tid(tid))
            || (unknown && !lt_addr_in_module(lt_find_non_wrapper_caller(__builtin_return_address(0)), LT_MOD(mod_jvm)))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return (DWORD)-1;
    }
    {
        pfn_SuspendThread orig = LT_ORIG(orig_suspend_thread);
        return orig ? orig(hThread) : (DWORD)-1;
    }
}

static BOOL WINAPI lt_hook_terminate_thread(HANDLE hThread, DWORD dwExitCode) {
    if (hThread != NULL && hThread != (HANDLE)(LONG_PTR)-2) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(hThread, &unknown);
        if ((tid != 0 && tid != GetCurrentThreadId() && lt_is_protected_tid(tid))
                || (unknown && !lt_addr_in_module(lt_find_non_wrapper_caller(__builtin_return_address(0)), LT_MOD(mod_jvm)))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_TerminateThread orig = LT_ORIG(orig_terminate_thread);
        return orig ? orig(hThread, dwExitCode) : FALSE;
    }
}

static UINT WINAPI lt_hook_win_exec(LPCSTR lpCmdLine, UINT uCmdShow) {
    if (!lt_is_in_self_spawn() && !lt_is_own_tls()) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 0;
    }
    {
        pfn_WinExec orig = LT_ORIG(orig_win_exec);
        return orig ? orig(lpCmdLine, uCmdShow) : 0;
    }
}

static int lt_kb_hwnd_is_self_proc(HWND hwnd) {
    DWORD wpid = 0;
    if (!hwnd) return 0;
    HWND conHwnd = GetConsoleWindow();
    if (conHwnd && hwnd == conHwnd) return 1;
    GetWindowThreadProcessId(hwnd, &wpid);
    return wpid == GetCurrentProcessId();
}

static int lt_kb_is_hostile_window_msg(UINT msg, WPARAM wParam) {
    if (msg == WM_CLOSE || msg == WM_DESTROY || msg == WM_QUIT || msg == WM_NCDESTROY) return 1;
    if (msg == WM_SYSCOMMAND && ((wParam & 0xFFF0u) == 0xF060u )) return 1;
    return 0;
}

static BOOL WINAPI lt_hook_end_task(HWND hWnd, BOOL fShutDown, BOOL fForce) {
    if (lt_kb_hwnd_is_self_proc(hWnd)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_EndTask orig = LT_ORIG(orig_end_task);
        return orig ? orig(hWnd, fShutDown, fForce) : FALSE;
    }
}

static void WINAPI lt_hook_post_quit_message(int nExitCode) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return;
    }
    {
        pfn_PostQuitMessage orig = LT_ORIG(orig_post_quit_msg);
        if (orig) orig(nExitCode);
    }
}

static BOOL WINAPI lt_hook_destroy_window(HWND hWnd) {
    if (lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_DestroyWindow orig = LT_ORIG(orig_destroy_window);
        return orig ? orig(hWnd) : FALSE;
    }
}

static LRESULT WINAPI lt_hook_send_message_w(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return 0;
        }
    }
    {
        pfn_SendMessageW orig = LT_ORIG(orig_send_msg_w);
        return orig ? orig(hWnd, Msg, wParam, lParam) : 0;
    }
}

static LRESULT WINAPI lt_hook_send_message_a(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return 0;
        }
    }
    {
        pfn_SendMessageA orig = LT_ORIG(orig_send_msg_a);
        return orig ? orig(hWnd, Msg, wParam, lParam) : 0;
    }
}

static BOOL WINAPI lt_hook_post_message_w(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && (hWnd == NULL || lt_kb_hwnd_is_self_proc(hWnd))) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_PostMessageW orig = LT_ORIG(orig_post_msg_w);
        return orig ? orig(hWnd, Msg, wParam, lParam) : FALSE;
    }
}

static BOOL WINAPI lt_hook_post_message_a(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && (hWnd == NULL || lt_kb_hwnd_is_self_proc(hWnd))) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_PostMessageA orig = LT_ORIG(orig_post_msg_a);
        return orig ? orig(hWnd, Msg, wParam, lParam) : FALSE;
    }
}

static BOOL WINAPI lt_hook_post_thread_message_w(DWORD idThread, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_is_self_caller(realCaller)
                && (lt_is_protected_tid(idThread) || !lt_kb_is_trusted_runtime_or_driver_addr(realCaller))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_PostThreadMessageW orig = LT_ORIG(orig_post_thread_msg_w);
        return orig ? orig(idThread, Msg, wParam, lParam) : FALSE;
    }
}

static BOOL WINAPI lt_hook_post_thread_message_a(DWORD idThread, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_is_self_caller(realCaller)
                && (lt_is_protected_tid(idThread) || !lt_kb_is_trusted_runtime_or_driver_addr(realCaller))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_PostThreadMessageA orig = LT_ORIG(orig_post_thread_msg_a);
        return orig ? orig(idThread, Msg, wParam, lParam) : FALSE;
    }
}

static BOOL WINAPI lt_hook_send_notify_message_w(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_SendNotifyMessageW orig = LT_ORIG(orig_send_notify_msg_w);
        return orig ? orig(hWnd, Msg, wParam, lParam) : FALSE;
    }
}

static BOOL WINAPI lt_hook_send_notify_message_a(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_SendNotifyMessageA orig = LT_ORIG(orig_send_notify_msg_a);
        return orig ? orig(hWnd, Msg, wParam, lParam) : FALSE;
    }
}

static LRESULT WINAPI lt_hook_send_message_timeout_w(
        HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam,
        UINT fuFlags, UINT uTimeout, PDWORD_PTR lpdwResult) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            if (lpdwResult) *lpdwResult = 0;
            SetLastError(ERROR_ACCESS_DENIED);
            return 0;
        }
    }
    {
        pfn_SendMessageTimeoutW orig = LT_ORIG(orig_send_msg_timeout_w);
        return orig ? orig(hWnd, Msg, wParam, lParam, fuFlags, uTimeout, lpdwResult) : 0;
    }
}

static LRESULT WINAPI lt_hook_send_message_timeout_a(
        HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam,
        UINT fuFlags, UINT uTimeout, PDWORD_PTR lpdwResult) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            if (lpdwResult) *lpdwResult = 0;
            SetLastError(ERROR_ACCESS_DENIED);
            return 0;
        }
    }
    {
        pfn_SendMessageTimeoutA orig = LT_ORIG(orig_send_msg_timeout_a);
        return orig ? orig(hWnd, Msg, wParam, lParam, fuFlags, uTimeout, lpdwResult) : 0;
    }
}

static BOOL WINAPI lt_hook_send_message_callback_w(
        HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam,
        SENDASYNCPROC lpResultCallBack, ULONG_PTR dwData) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_SendMessageCallbackW orig = LT_ORIG(orig_send_msg_callback_w);
        return orig ? orig(hWnd, Msg, wParam, lParam, lpResultCallBack, dwData) : FALSE;
    }
}

static BOOL WINAPI lt_hook_send_message_callback_a(
        HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam,
        SENDASYNCPROC lpResultCallBack, ULONG_PTR dwData) {
    if (lt_kb_is_hostile_window_msg(Msg, wParam) && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    {
        pfn_SendMessageCallbackA orig = LT_ORIG(orig_send_msg_callback_a);
        return orig ? orig(hWnd, Msg, wParam, lParam, lpResultCallBack, dwData) : FALSE;
    }
}

static HINSTANCE WINAPI lt_hook_shell_exec_w(HWND hwnd, LPCWSTR lpOp, LPCWSTR lpFile, LPCWSTR lpParams, LPCWSTR lpDir, INT nShow) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller) && !lt_is_trusted_caller_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return (HINSTANCE)(uintptr_t)5;
    }
    {
        pfn_ShellExecuteW orig = LT_ORIG(orig_shell_exec_w);
        return orig ? orig(hwnd, lpOp, lpFile, lpParams, lpDir, nShow) : (HINSTANCE)(uintptr_t)5;
    }
}

static HINSTANCE WINAPI lt_hook_shell_exec_a(HWND hwnd, LPCSTR lpOp, LPCSTR lpFile, LPCSTR lpParams, LPCSTR lpDir, INT nShow) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller) && !lt_is_trusted_caller_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return (HINSTANCE)(uintptr_t)5;
    }
    {
        pfn_ShellExecuteA orig = LT_ORIG(orig_shell_exec_a);
        return orig ? orig(hwnd, lpOp, lpFile, lpParams, lpDir, nShow) : (HINSTANCE)(uintptr_t)5;
    }
}

static BOOL WINAPI lt_hook_shell_exec_ex_w(PVOID pExecInfo) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller) && !lt_is_trusted_caller_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_ShellExecuteExW orig = LT_ORIG(orig_shell_exec_ex_w);
        return orig ? orig(pExecInfo) : FALSE;
    }
}

static BOOL WINAPI lt_hook_shell_exec_ex_a(PVOID pExecInfo) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller) && !lt_is_trusted_caller_addr(realCaller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_ShellExecuteExA orig = LT_ORIG(orig_shell_exec_ex_a);
        return orig ? orig(pExecInfo) : FALSE;
    }
}

static BOOL WINAPI lt_hook_create_timer_queue_timer(
        PHANDLE phNewTimer, HANDLE TimerQueue, WAITORTIMERCALLBACK Callback,
        PVOID Parameter, DWORD DueTime, DWORD Period, ULONG Flags) {
    void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
    if (!lt_is_self_caller(realCaller)
            && (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)
                || !lt_kb_is_trusted_runtime_or_driver_addr((void *)(uintptr_t)Callback))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    {
        pfn_CreateTimerQueueTimer orig = LT_ORIG(orig_create_timer_queue_timer);
        return orig ? orig(phNewTimer, TimerQueue, Callback, Parameter, DueTime, Period, Flags) : FALSE;
    }
}

static BOOL WINAPI lt_hook_show_window(HWND hWnd, int nCmdShow) {
    if (nCmdShow == SW_HIDE && lt_kb_hwnd_is_self_proc(hWnd)) {
        void *realCaller = lt_find_non_wrapper_caller(__builtin_return_address(0));
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return FALSE;
        }
    }
    {
        pfn_ShowWindow orig = LT_ORIG(orig_show_window);
        return orig ? orig(hWnd, nCmdShow) : FALSE;
    }
}














static const uint64_t g_lt_empty_sa_sentinel[16] = { 0 };
static void *g_lt_sa_slots[4] = { NULL, NULL, NULL, NULL };
static uintptr_t g_lt_sa_orig_vals[4] = { 0, 0, 0, 0 };

static int lt_blind_hotspot_sa_one(HMODULE jvm, const char *sym_name, int idx) {
    if (!jvm || !sym_name || idx < 0 || idx >= 4) return 0;
    void *sym = lt_pe_get_export(jvm, sym_name);
    if (!sym || !lt_tguard_readable(sym, sizeof(void *))) return 0;
    g_lt_sa_slots[idx] = sym;
    uintptr_t cur = *(uintptr_t volatile *)sym;
    if (cur && cur != (uintptr_t)g_lt_empty_sa_sentinel && !g_lt_sa_orig_vals[idx]) {
        g_lt_sa_orig_vals[idx] = cur;
    }
    if (cur == (uintptr_t)g_lt_empty_sa_sentinel) return 1;
    MEMORY_BASIC_INFORMATION mbi;
    memset(&mbi, 0, sizeof(mbi));
    if (!lt_vm_query(sym, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) return 0;
    DWORD oldp = 0, tmp = 0;
    int needProt = ((mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0);
    if (!needProt || lt_vm_protect(sym, sizeof(void *), PAGE_READWRITE, &oldp)) {
        InterlockedExchangePointer((PVOID volatile *)sym, (PVOID)(uintptr_t)g_lt_empty_sa_sentinel);
        if (needProt) lt_vm_protect(sym, sizeof(void *), oldp, &tmp);
        return 1;
    }
    return 0;
}

static int lt_blind_hotspot_sa(void) {
    HMODULE jvm = LT_MOD(mod_jvm);
    if (!jvm) return 0;
    int blinded = 0;
    blinded += lt_blind_hotspot_sa_one(jvm, "gHotSpotVMStructs", 0);
    blinded += lt_blind_hotspot_sa_one(jvm, "gHotSpotVMTypes", 1);
    blinded += lt_blind_hotspot_sa_one(jvm, "gHotSpotVMIntConstants", 2);
    blinded += lt_blind_hotspot_sa_one(jvm, "gHotSpotVMLongConstants", 3);
    return blinded;
}

static UINT lt_verify_and_reblind_hotspot_sa(void) {
    UINT healed = 0;
    for (int i = 0; i < 4; ++i) {
        void *sym = g_lt_sa_slots[i];
        if (!sym || !lt_tguard_readable(sym, sizeof(void *))) continue;
        if (*(uintptr_t volatile *)sym != (uintptr_t)g_lt_empty_sa_sentinel) {
            MEMORY_BASIC_INFORMATION mbi;
            memset(&mbi, 0, sizeof(mbi));
            if (lt_vm_query(sym, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT) {
                DWORD oldp = 0, tmp = 0;
                int needProt = ((mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0);
                if (!needProt || lt_vm_protect(sym, sizeof(void *), PAGE_READWRITE, &oldp)) {
                    InterlockedExchangePointer((PVOID volatile *)sym, (PVOID)(uintptr_t)g_lt_empty_sa_sentinel);
                    if (needProt) lt_vm_protect(sym, sizeof(void *), oldp, &tmp);
                    healed++;
                }
            }
        }
    }
    return healed;
}


static int lt_is_guarded_sym_module(HMODULE mod) {
    if (!mod) return 0;
    return mod == LT_MOD(mod_jvm)
        || mod == LT_MOD(mod_ntdll)
        || mod == LT_MOD(mod_kernel32)
        || mod == LT_MOD(mod_kernelbase)
        || mod == LT_MOD(mod_java)
        || (g_tguard.mod_user32 && mod == g_tguard.mod_user32)
        || (g_tguard.mod_win32u && mod == g_tguard.mod_win32u)
        || (g_tguard.mod_advapi32 && mod == g_tguard.mod_advapi32);
}

static int lt_is_sensitive_symbol_name(HMODULE mod, const char *name) {
    if (!mod || !name || !name[0]) return 0;
    if (mod == LT_MOD(mod_jvm)) {
        if (name[0] == 'g' && strncmp(name, "gHotSpotVM", 10) == 0) return 2;
        if (name[0] == 'J' && (strncmp(name, "JVM_DefineClass", 15) == 0
                || strcmp(name, "JVM_LookupDefineClass") == 0
                || strcmp(name, "JNI_GetCreatedJavaVMs") == 0
                || strcmp(name, "JNI_CreateJavaVM") == 0
                || strcmp(name, "JVM_Halt") == 0
                || strcmp(name, "JVM_Exit") == 0
                || strcmp(name, "JVM_SuspendThread") == 0
                || strcmp(name, "JVM_StopThread") == 0)) return 1;
        return 0;
    }
    if (mod == LT_MOD(mod_ntdll)) {
        if ((name[0] == 'N' && name[1] == 't') || (name[0] == 'Z' && name[1] == 'w')) {
            const char *s = name + 2;
            if (strcmp(s, "AllocateVirtualMemory") == 0 || strcmp(s, "AllocateVirtualMemoryEx") == 0
                    || strcmp(s, "ProtectVirtualMemory") == 0 || strcmp(s, "WriteVirtualMemory") == 0
                    || strcmp(s, "ReadVirtualMemory") == 0 || strcmp(s, "FreeVirtualMemory") == 0
                    || strcmp(s, "CreateSection") == 0 || strcmp(s, "CreateSectionEx") == 0
                    || strcmp(s, "OpenSection") == 0
                    || strcmp(s, "MapViewOfSection") == 0 || strcmp(s, "MapViewOfSectionEx") == 0
                    || strcmp(s, "UnmapViewOfSection") == 0 || strcmp(s, "UnmapViewOfSectionEx") == 0
                    || strcmp(s, "CreateThreadEx") == 0 || strcmp(s, "CreateThread") == 0
                    || strcmp(s, "OpenThread") == 0
                    || strcmp(s, "QueueApcThread") == 0 || strcmp(s, "QueueApcThreadEx") == 0
                    || strcmp(s, "QueueApcThreadEx2") == 0
                    || strcmp(s, "SetContextThread") == 0 || strcmp(s, "GetContextThread") == 0
                    || strcmp(s, "Continue") == 0 || strcmp(s, "ContinueEx") == 0
                    || strcmp(s, "SuspendThread") == 0 || strcmp(s, "ResumeThread") == 0
                    || strcmp(s, "TerminateThread") == 0
                    || strcmp(s, "SuspendProcess") == 0 || strcmp(s, "TerminateProcess") == 0
                    || strcmp(s, "OpenProcess") == 0
                    || strcmp(s, "CreateUserProcess") == 0 || strcmp(s, "CreateProcessEx") == 0
                    || strcmp(s, "CreateProcess") == 0
                    || strcmp(s, "SetInformationProcess") == 0 || strcmp(s, "SetInformationThread") == 0
                    || strcmp(s, "DuplicateObject") == 0
                    || strcmp(s, "CreateDebugObject") == 0 || strcmp(s, "DebugActiveProcess") == 0
                    || strcmp(s, "RaiseException") == 0 || strcmp(s, "RaiseHardError") == 0
                    || strcmp(s, "OpenFile") == 0 || strcmp(s, "CreateFile") == 0
                    || strcmp(s, "SetInformationFile") == 0 || strcmp(s, "DeleteFile") == 0
                    || strcmp(s, "WriteFile") == 0
                    || strcmp(s, "CreateProcessStateChange") == 0 || strcmp(s, "ChangeProcessState") == 0
                    || strcmp(s, "CreateThreadStateChange") == 0 || strcmp(s, "ChangeThreadState") == 0
                    || strcmp(s, "AlertThread") == 0 || strcmp(s, "AlertResumeThread") == 0
                    || strcmp(s, "AlertThreadByThreadId") == 0 || strcmp(s, "TestAlert") == 0
                    || strcmp(s, "ImpersonateThread") == 0 || strcmp(s, "SetInformationToken") == 0
                    || strcmp(s, "SetInformationObject") == 0 || strcmp(s, "SetSecurityObject") == 0
                    || strcmp(s, "DeviceIoControlFile") == 0 || strcmp(s, "FsControlFile") == 0
                    || strcmp(s, "LoadDriver") == 0 || strcmp(s, "UnloadDriver") == 0
                    || strcmp(s, "SystemDebugControl") == 0 || strcmp(s, "SetSystemInformation") == 0
                    || strcmp(s, "ShutdownSystem") == 0 || strcmp(s, "FlushInstructionCache") == 0
                    || strcmp(s, "AllocateUserPhysicalPages") == 0 || strcmp(s, "MapUserPhysicalPages") == 0
                    || strcmp(s, "MapUserPhysicalPagesScatter") == 0 || strcmp(s, "ExtendSection") == 0
                    || strcmp(s, "CreateEnclave") == 0 || strcmp(s, "LoadEnclaveData") == 0
                    || strcmp(s, "InitializeEnclave") == 0
                    || strcmp(s, "DebugContinue") == 0 || strcmp(s, "RemoveProcessDebug") == 0
                    || strcmp(s, "SetInformationDebugObject") == 0 || strcmp(s, "WaitForDebugEvent") == 0
                    || strcmp(s, "CreateTimer") == 0 || strcmp(s, "CreateTimer2") == 0
                    || strcmp(s, "SetTimer") == 0 || strcmp(s, "SetTimerEx") == 0
                    || strcmp(s, "CreateTransaction") == 0 || strcmp(s, "RollbackTransaction") == 0
                    || strcmp(s, "AdjustPrivilegesToken") == 0 || strcmp(s, "OpenProcessToken") == 0
                    || strcmp(s, "OpenProcessTokenEx") == 0 || strcmp(s, "SetValueKey") == 0
                    || strcmp(s, "CreateKey") == 0 || strcmp(s, "DeleteKey") == 0
                    || strcmp(s, "ResumeProcess") == 0) return 1;
        } else if (name[0] == 'L' && (strcmp(name, "LdrLoadDll") == 0
                || strcmp(name, "LdrUnloadDll") == 0
                || strcmp(name, "LdrAddDllDirectory") == 0
                || strcmp(name, "LdrSetDllDirectory") == 0
                || strcmp(name, "LdrSetDefaultDllDirectories") == 0
                || strcmp(name, "LdrRegisterDllNotification") == 0
                || strncmp(name, "LdrGetDllHandle", 15) == 0
                || strncmp(name, "LdrGetProcedureAddress", 22) == 0)) {
            return 1;
        } else if (name[0] == 'R' && (strcmp(name, "RtlCreateHeap") == 0
                || strcmp(name, "RtlCreateUserThread") == 0
                || strcmp(name, "RtlCreateUserProcess") == 0
                || strcmp(name, "RtlCreateUserProcessEx") == 0
                || strcmp(name, "RtlRestoreContext") == 0
                || strcmp(name, "RtlAddFunctionTable") == 0
                || strcmp(name, "RtlInstallFunctionTableCallback") == 0
                || strcmp(name, "RtlDeleteFunctionTable") == 0
                || strcmp(name, "RtlRegisterWait") == 0
                || strcmp(name, "RtlCreateTimer") == 0
                || strcmp(name, "RtlCreateTimerQueue") == 0
                || strcmp(name, "RtlAdjustPrivilege") == 0
                || strncmp(name, "RtlAddVectored", 14) == 0
                || strncmp(name, "RtlRemoveVectored", 17) == 0
                || strcmp(name, "RtlQueueWorkItem") == 0
                || strcmp(name, "RtlExitUserProcess") == 0
                || strcmp(name, "RtlReportFatalFailure") == 0
                || strcmp(name, "RtlCreateProcessParametersEx") == 0)) {
            return 1;
        } else if (name[0] == 'T' && (strcmp(name, "TpAllocWork") == 0
                || strcmp(name, "TpAllocTimer") == 0
                || strcmp(name, "TpAllocWait") == 0
                || strcmp(name, "TpAllocIoCompletion") == 0
                || strcmp(name, "TpAllocAlpcCompletion") == 0
                || strcmp(name, "TpAllocAlpcCompletionEx") == 0
                || strcmp(name, "TpAllocJobNotification") == 0
                || strcmp(name, "TpSimpleTryPost") == 0)) {
            return 1;
        }
        return 0;
    }
    if (mod == LT_MOD(mod_kernel32) || mod == LT_MOD(mod_kernelbase)) {
        if (name[0] == 'V' && (strncmp(name, "VirtualAlloc", 12) == 0 || strncmp(name, "VirtualProtect", 14) == 0)) return 1;
        if (name[0] == 'W' && (strcmp(name, "WriteProcessMemory") == 0 || strcmp(name, "WinExec") == 0)) return 1;
        if (name[0] == 'R' && (strcmp(name, "ReadProcessMemory") == 0 || strcmp(name, "RaiseFailFastException") == 0
                || strcmp(name, "RemoveVectoredExceptionHandler") == 0)) return 1;
        if (name[0] == 'L' && strncmp(name, "LoadLibrary", 11) == 0) return 1;
        if (name[0] == 'C' && (strcmp(name, "CreateThread") == 0 || strncmp(name, "CreateRemoteThread", 18) == 0
                || strncmp(name, "CreateProcess", 13) == 0)) return 1;
        if (name[0] == 'H' && strcmp(name, "HeapCreate") == 0) return 1;
        if (name[0] == 'M' && strncmp(name, "MapViewOfFile", 13) == 0) return 1;
        if (name[0] == 'E' && strcmp(name, "ExitProcess") == 0) return 1;
        if (name[0] == 'T' && (strcmp(name, "TerminateProcess") == 0 || strcmp(name, "TerminateThread") == 0)) return 1;
        if (name[0] == 'F' && strcmp(name, "FatalExit") == 0) return 1;
        if (name[0] == 'S' && (strcmp(name, "SuspendThread") == 0 || strcmp(name, "SetThreadContext") == 0
                || strncmp(name, "SetDllDirectory", 15) == 0 || strcmp(name, "SetDefaultDllDirectories") == 0)) return 1;
        if (name[0] == 'Q' && strcmp(name, "QueueUserAPC") == 0) return 1;
        if (name[0] == 'O' && strcmp(name, "OpenProcess") == 0) return 1;
        if (name[0] == 'D' && strcmp(name, "DuplicateHandle") == 0) return 1;
        if (name[0] == 'A' && (strcmp(name, "AddDllDirectory") == 0 || strcmp(name, "AddVectoredExceptionHandler") == 0)) return 1;
        if (name[0] == 'G' && strcmp(name, "GetProcAddress") == 0) return 1;
        if (name[0] == 'U' && strcmp(name, "UnhandledExceptionFilter") == 0) return 1;
        return 0;
    }
    if ((g_tguard.mod_user32 && mod == g_tguard.mod_user32)
            || (g_tguard.mod_win32u && mod == g_tguard.mod_win32u)) {
        if (strncmp(name, "SetWindowLong", 13) == 0
                || strcmp(name, "SetParent") == 0
                || strcmp(name, "EndTask") == 0
                || strcmp(name, "DestroyWindow") == 0
                || strcmp(name, "PostQuitMessage") == 0
                || strcmp(name, "NtUserPostThreadMessage") == 0
                || strcmp(name, "NtUserDestroyWindow") == 0) return 1;
        return 0;
    }
    if (g_tguard.mod_advapi32 && mod == g_tguard.mod_advapi32) {
        if (strncmp(name, "CreateProcess", 13) == 0) return 1;
        return 0;
    }
    if (mod == LT_MOD(mod_java)) {
        if (strncmp(name, "Java_java_lang_ClassLoader_defineClass", 38) == 0) return 1;
        return 0;
    }
    return 0;
}

static int lt_sym_gate_should_deny(HMODULE mod, const char *name, int isOrdinal, void *directCaller) {
    if (!lt_is_guarded_sym_module(mod)) return 0;
    if (lt_is_self_caller(directCaller) || lt_is_own_tls() || lt_is_in_self_spawn()) return 0;
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES && TlsGetValue(g_tguard.tls_in_sym_gate) != NULL) return 0;

    int kind = isOrdinal ? 1 : lt_is_sensitive_symbol_name(mod, name);
    if (!kind) return 0;

    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) TlsSetValue(g_tguard.tls_in_sym_gate, (void *)1);
    void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
    int allowed = 0;
    if (kind == 2) {

        allowed = (realCaller && lt_is_self_caller(realCaller)) ? 1 : 0;
    } else {
        allowed = (realCaller && lt_kb_is_trusted_runtime_or_driver_addr(realCaller))
                || (!realCaller && lt_is_pure_os_loader_thread_stack(directCaller));
    }
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) TlsSetValue(g_tguard.tls_in_sym_gate, NULL);
    if (!allowed) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return 1;
    }
    return 0;
}

static FARPROC WINAPI lt_hook_kb_get_proc_address(HMODULE hModule, LPCSTR lpProcName) {
    void *caller = __builtin_return_address(0);
    if (hModule && lpProcName) {
        int isOrd = (((uintptr_t)lpProcName) >> 16) == 0;
        if (lt_sym_gate_should_deny(hModule, isOrd ? NULL : lpProcName, isOrd, caller)) {
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
    }
    void *prev = (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) ? TlsGetValue(g_tguard.tls_in_sym_gate) : NULL;
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES && !prev) TlsSetValue(g_tguard.tls_in_sym_gate, (void *)1);
    pfn_GetProcAddress orig = LT_ORIG(orig_kb_get_proc_address);
    FARPROC res = orig ? orig(hModule, lpProcName) : NULL;
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES && !prev) TlsSetValue(g_tguard.tls_in_sym_gate, NULL);
    return res;
}

static FARPROC WINAPI lt_hook_k32_get_proc_address(HMODULE hModule, LPCSTR lpProcName) {
    void *caller = __builtin_return_address(0);
    if (hModule && lpProcName) {
        int isOrd = (((uintptr_t)lpProcName) >> 16) == 0;
        if (lt_sym_gate_should_deny(hModule, isOrd ? NULL : lpProcName, isOrd, caller)) {
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
    }
    void *prev = (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) ? TlsGetValue(g_tguard.tls_in_sym_gate) : NULL;
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES && !prev) TlsSetValue(g_tguard.tls_in_sym_gate, (void *)1);
    pfn_GetProcAddress orig = LT_ORIG(orig_k32_get_proc_address);
    FARPROC res = orig ? orig(hModule, lpProcName) : NULL;
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES && !prev) TlsSetValue(g_tguard.tls_in_sym_gate, NULL);
    return res;
}

static LONG NTAPI lt_hook_ldr_get_proc_addr_caller(
        PVOID DllHandle, PVOID FunctionName, ULONG Ordinal, PVOID *FunctionAddress, ULONG Flags, PVOID CallerAddress) {
    void *caller = __builtin_return_address(0);
    if (DllHandle && lt_is_guarded_sym_module((HMODULE)DllHandle)) {
        if (FunctionName && lt_tguard_readable(FunctionName, sizeof(lt_nt_ansi_str_t))) {
            const lt_nt_ansi_str_t *as = (const lt_nt_ansi_str_t *)FunctionName;
            if (as->Buffer && as->Length > 0 && as->Length < 128 && lt_tguard_readable(as->Buffer, as->Length)) {
                char buf[128];
                memcpy(buf, as->Buffer, as->Length);
                buf[as->Length] = '\0';
                if (lt_sym_gate_should_deny((HMODULE)DllHandle, buf, 0, caller)) {
                    if (FunctionAddress && lt_tguard_writable(FunctionAddress, sizeof(PVOID))) *FunctionAddress = NULL;
                    return (LONG)0xC0000022L;
                }
            }
        } else if (Ordinal != 0) {
            if (lt_sym_gate_should_deny((HMODULE)DllHandle, NULL, 1, caller)) {
                if (FunctionAddress && lt_tguard_writable(FunctionAddress, sizeof(PVOID))) *FunctionAddress = NULL;
                return (LONG)0xC0000022L;
            }
        }
    }
    pfn_LdrGetProcedureAddressForCaller orig = LT_ORIG(orig_ldr_get_proc_addr_caller);
    return orig ? orig(DllHandle, FunctionName, Ordinal, FunctionAddress, Flags, CallerAddress) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_ldr_get_proc_addr(
        PVOID DllHandle, PVOID FunctionName, ULONG Ordinal, PVOID *FunctionAddress) {
    void *caller = __builtin_return_address(0);
    if (DllHandle && lt_is_guarded_sym_module((HMODULE)DllHandle)) {
        if (FunctionName && lt_tguard_readable(FunctionName, sizeof(lt_nt_ansi_str_t))) {
            const lt_nt_ansi_str_t *as = (const lt_nt_ansi_str_t *)FunctionName;
            if (as->Buffer && as->Length > 0 && as->Length < 128 && lt_tguard_readable(as->Buffer, as->Length)) {
                char buf[128];
                memcpy(buf, as->Buffer, as->Length);
                buf[as->Length] = '\0';
                if (lt_sym_gate_should_deny((HMODULE)DllHandle, buf, 0, caller)) {
                    if (FunctionAddress && lt_tguard_writable(FunctionAddress, sizeof(PVOID))) *FunctionAddress = NULL;
                    return (LONG)0xC0000022L;
                }
            }
        } else if (Ordinal != 0) {
            if (lt_sym_gate_should_deny((HMODULE)DllHandle, NULL, 1, caller)) {
                if (FunctionAddress && lt_tguard_writable(FunctionAddress, sizeof(PVOID))) *FunctionAddress = NULL;
                return (LONG)0xC0000022L;
            }
        }
    }
    pfn_LdrGetProcedureAddress orig = LT_ORIG(orig_ldr_get_proc_addr);
    return orig ? orig(DllHandle, FunctionName, Ordinal, FunctionAddress) : (LONG)0xC0000022L;
}


static int lt_tp_cb_allowed(PVOID cb, void *directCaller) {
    if (lt_is_self_caller(directCaller) || lt_is_own_tls() || lt_is_in_self_spawn()) return 1;
    if (!cb || !lt_kb_is_trusted_runtime_or_driver_addr(cb)) return 0;
    void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
    if (realCaller && lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) return 1;
    if (!realCaller && lt_is_pure_os_loader_thread_stack(directCaller)) return 1;
    return 0;
}

static LONG NTAPI lt_hook_tp_alloc_work(PVOID *Out, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocWork orig = LT_ORIG(orig_tp_alloc_work);
    return orig ? orig(Out, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_timer(PVOID *Out, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocTimer orig = LT_ORIG(orig_tp_alloc_timer);
    return orig ? orig(Out, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_wait(PVOID *Out, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocWait orig = LT_ORIG(orig_tp_alloc_wait);
    return orig ? orig(Out, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_io(PVOID *Out, HANDLE File, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocIoCompletion orig = LT_ORIG(orig_tp_alloc_io);
    return orig ? orig(Out, File, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_queue_work_item(PVOID Function, PVOID Context, ULONG Flags) {
    if (!lt_tp_cb_allowed(Function, __builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlQueueWorkItem orig = LT_ORIG(orig_rtl_queue_work_item);
    return orig ? orig(Function, Context, Flags) : (LONG)0xC0000022L;
}


static PVOID WINAPI lt_hook_kb_virtual_alloc2(
        HANDLE Process, PVOID BaseAddress, SIZE_T Size, ULONG AllocationType,
        ULONG PageProtection, PVOID ExtParams, ULONG ExtParamCount) {
    if (lt_kb_prot_is_exec(PageProtection)) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && !lt_is_own_tls()
                && (!Process || lt_proc_handle_is_self_or_opaque(Process, 0, caller))) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                SetLastError(ERROR_ACCESS_DENIED);
                return NULL;
            }
        }
    }
    pfn_VirtualAlloc2 orig = LT_ORIG(orig_kb_virtual_alloc2);
    return orig ? orig(Process, BaseAddress, Size, AllocationType, PageProtection, ExtParams, ExtParamCount) : NULL;
}

static LPVOID WINAPI lt_hook_kb_map_view_ex(
        HANDLE hFileMappingObject, DWORD dwDesiredAccess, DWORD dwFileOffsetHigh,
        DWORD dwFileOffsetLow, SIZE_T dwNumberOfBytesToMap, LPVOID lpBaseAddress) {
    if ((dwDesiredAccess & FILE_MAP_EXECUTE) != 0) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
            void *realCaller = lt_find_non_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)
                    && !lt_is_pure_os_loader_thread_stack(caller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                SetLastError(ERROR_ACCESS_DENIED);
                return NULL;
            }
        }
    }
    pfn_MapViewOfFileEx orig = LT_ORIG(orig_kb_map_view_ex);
    return orig ? orig(hFileMappingObject, dwDesiredAccess, dwFileOffsetHigh,
                       dwFileOffsetLow, dwNumberOfBytesToMap, lpBaseAddress) : NULL;
}

static HANDLE WINAPI lt_hook_kb_heap_create(DWORD flOptions, SIZE_T dwInitialSize, SIZE_T dwMaximumSize) {
    if ((flOptions & 0x00040000u ) != 0) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
            void *realCaller = lt_find_non_crt_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                SetLastError(ERROR_ACCESS_DENIED);
                return NULL;
            }
        }
    }
    pfn_HeapCreate orig = LT_ORIG(orig_kb_heap_create);
    return orig ? orig(flOptions, dwInitialSize, dwMaximumSize) : NULL;
}

static PVOID NTAPI lt_hook_rtl_create_heap(
        ULONG Flags, PVOID HeapBase, SIZE_T ReserveSize, SIZE_T CommitSize, PVOID Lock, PVOID Parameters) {
    if ((Flags & 0x00040000u ) != 0) {
        void *caller = __builtin_return_address(0);
        if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
            void *realCaller = lt_find_non_crt_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                return NULL;
            }
        }
    }
    pfn_RtlCreateHeap orig = LT_ORIG(orig_rtl_create_heap);
    return orig ? orig(Flags, HeapBase, ReserveSize, CommitSize, Lock, Parameters) : NULL;
}


static void __cdecl lt_hook_ucrt_terminate(void) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_terminate orig = LT_ORIG(orig_ucrt_terminate);
    if (orig) orig();
}

static void __cdecl lt_hook_vcr_std_terminate(void) {
    int isJavaThread = 0;
    if (!lt_should_allow_process_exit(3, &isJavaThread)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!isJavaThread) lt_fastfail_park_stub();
        return;
    }
    pfn_c_terminate orig = LT_ORIG(orig_vcr_std_terminate);
    if (orig) orig();
}


static DWORD lt_win_own_thread(HWND hWnd) {
    DWORD pid = 0;
    if (!hWnd) return 0;
    DWORD tid = GetWindowThreadProcessId(hWnd, &pid);
    return (pid == GetCurrentProcessId()) ? tid : 0;
}

static int lt_win_cross_thread_parent(HWND parent) {
    DWORD tid = lt_win_own_thread(parent);
    return (tid != 0 && tid != GetCurrentThreadId()) ? 1 : 0;
}

static int lt_win_cross_thread_pair(HWND child, HWND parent) {
    DWORD a = lt_win_own_thread(child);
    DWORD b = lt_win_own_thread(parent);
    return (a != 0 && b != 0 && a != b) ? 1 : 0;
}

static int lt_is_win32_or_u32_wrapper(void *addr) {
    return lt_is_win32_or_crt_wrapper_addr(addr)
        || (g_tguard.mod_user32 && lt_addr_in_module(addr, g_tguard.mod_user32))
        || (g_tguard.mod_win32u && lt_addr_in_module(addr, g_tguard.mod_win32u));
}

static void *lt_find_non_u32_wrapper_caller(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (directCaller && !lt_is_win32_or_u32_wrapper(directCaller)) return directCaller;
    void *frames[48];
    USHORT n = lt_capture_stack_backtrace(1, 48, frames);
    int passed = 0;
    for (USHORT i = 0; i < n; ++i) {
        void *f = frames[i];
        if (!f) continue;
        if (!passed && lt_is_self_caller(f)) continue;
        if (lt_is_synthetic_hook_stub_addr(f)) continue;
        if (lt_is_win32_or_u32_wrapper(f)) { passed = 1; continue; }
        return f;
    }
    return passed ? directCaller : NULL;
}

static HWND WINAPI lt_hook_u32_create_window_w(
        DWORD dwExStyle, LPCWSTR lpClassName, LPCWSTR lpWindowName, DWORD dwStyle,
        int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (lt_win_cross_thread_parent(hWndParent)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
        void *realCaller = lt_find_non_u32_wrapper_caller(caller);
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
    }
    pfn_CreateWindowExW orig = LT_ORIG(orig_u32_create_window_w);
    return orig ? orig(dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam) : NULL;
}

static HWND WINAPI lt_hook_u32_create_window_a(
        DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle,
        int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (lt_win_cross_thread_parent(hWndParent)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
        void *realCaller = lt_find_non_u32_wrapper_caller(caller);
        if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
    }
    pfn_CreateWindowExA orig = LT_ORIG(orig_u32_create_window_a);
    return orig ? orig(dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam) : NULL;
}

static HWND WINAPI lt_hook_u32_set_parent(HWND hWndChild, HWND hWndNewParent) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_caller(caller) && !lt_is_own_tls()) {
        if (lt_win_cross_thread_pair(hWndChild, hWndNewParent)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            SetLastError(ERROR_ACCESS_DENIED);
            return NULL;
        }
        if (lt_win_own_thread(hWndChild) != 0 || lt_win_own_thread(hWndNewParent) != 0) {
            void *realCaller = lt_find_non_u32_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) {
                InterlockedIncrement64(&g_tguard.blocked_ops);
                SetLastError(ERROR_ACCESS_DENIED);
                return NULL;
            }
        }
    }
    pfn_SetParent orig = LT_ORIG(orig_u32_set_parent);
    return orig ? orig(hWndChild, hWndNewParent) : NULL;
}

static int lt_win_deny_set_long(HWND hWnd, int nIndex, LONG_PTR dwNewLong, void *caller) {
    if (lt_is_self_caller(caller) || lt_is_own_tls()) return 0;
    if (nIndex == GWLP_HWNDPARENT) {
        if (lt_win_cross_thread_pair(hWnd, (HWND)dwNewLong)) return 1;
        if (lt_win_own_thread(hWnd) != 0) {
            void *realCaller = lt_find_non_u32_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) return 1;
        }
    } else if (nIndex == GWLP_WNDPROC || nIndex == 8 ) {
        if (lt_win_cross_thread_parent(hWnd)) return 1;
        if (lt_win_own_thread(hWnd) != 0) {
            if (dwNewLong != 0 && !lt_kb_is_trusted_runtime_or_driver_addr((void *)(uintptr_t)dwNewLong)) return 1;
            void *realCaller = lt_find_non_u32_wrapper_caller(caller);
            if (!lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) return 1;
        }
    }
    return 0;
}

static LONG_PTR WINAPI lt_hook_u32_set_window_long_ptr_w(HWND hWnd, int nIndex, LONG_PTR dwNewLong) {
    if (lt_win_deny_set_long(hWnd, nIndex, dwNewLong, __builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return 0;
    }
    pfn_SetWindowLongPtrW orig = LT_ORIG(orig_u32_set_window_long_ptr_w);
    return orig ? orig(hWnd, nIndex, dwNewLong) : 0;
}

static LONG_PTR WINAPI lt_hook_u32_set_window_long_ptr_a(HWND hWnd, int nIndex, LONG_PTR dwNewLong) {
    if (lt_win_deny_set_long(hWnd, nIndex, dwNewLong, __builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        SetLastError(ERROR_ACCESS_DENIED);
        return 0;
    }
    pfn_SetWindowLongPtrA orig = LT_ORIG(orig_u32_set_window_long_ptr_a);
    return orig ? orig(hWnd, nIndex, dwNewLong) : 0;
}


typedef BOOL (WINAPI *pfn_NtUserPostThreadMessage_t)(DWORD, UINT, WPARAM, LPARAM);
static volatile LONG g_lt_wg_started = 0;

static int lt_wg_is_exempt_class(const wchar_t *cls) {
    if (!cls || cls[0] == L'\0') return 1;
    if (wcscmp(cls, L"Shell_TrayWnd") == 0
            || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0
            || wcscmp(cls, L"Progman") == 0
            || wcscmp(cls, L"WorkerW") == 0
            || wcscmp(cls, L"CiceroUIWndFrame") == 0
            || wcscmp(cls, L"MSCTFIME UI") == 0
            || wcscmp(cls, L"IME") == 0
            || wcscmp(cls, L"TaskListOverlayWnd") == 0
            || wcscmp(cls, L"NotifyIconOverflowWindow") == 0
            || wcscmp(cls, L"CabinetWClass") == 0
            || wcscmp(cls, L"SysShadow") == 0
            || wcscmp(cls, L"SCENIC_DROPSHADOW_WINDOW_CLASS") == 0
            || wcscmp(cls, L"ForegroundStaging") == 0
            || wcscmp(cls, L"EdgeUiInputTopWndClass") == 0
            || wcscmp(cls, L"MultitaskingViewFrame") == 0) {
        return 1;
    }
    if (wcsncmp(cls, L"Windows.", 8) == 0
            || wcsncmp(cls, L"SoPY", 4) == 0
            || wcsncmp(cls, L"Transcen", 8) == 0
            || wcsncmp(cls, L"transcen", 8) == 0
            || wcsncmp(cls, L"LT_", 3) == 0) {
        return 1;
    }
    return 0;
}

static int lt_wg_rects_overlap(const RECT *a, const RECT *b) {
    if (!a || !b) return 0;
    if (a->right <= a->left || a->bottom <= a->top || b->right <= b->left || b->bottom <= b->top) return 0;
    return !(b->right <= a->left || b->left >= a->right || b->bottom <= a->top || b->top >= a->bottom);
}





typedef struct {
    DWORD       cbStruct;
    LPCWSTR     pcwszFilePath;
    HANDLE      hFile;
    GUID       *pgKnownSubject;
} lt_wintrust_file_info_t;

typedef struct {
    DWORD       cbStruct;
    LPVOID      pPolicyCallbackData;
    LPVOID      pSIPClientData;
    DWORD       dwUIChoice;
    DWORD       fdwRevocationChecks;
    DWORD       dwUnionChoice;
    lt_wintrust_file_info_t *pFile;
    DWORD       dwStateAction;
    HANDLE      hWVTStateData;
    WCHAR      *pwszURLReference;
    DWORD       dwProvFlags;
    DWORD       dwUIContext;
    LPVOID      pSignatureSettings;
} lt_wintrust_data_t;

typedef LONG (WINAPI *pfn_WinVerifyTrust_t)(HWND, GUID *, LPVOID);

typedef struct {
    DWORD     pid;
    ULONGLONG createTime;
    int       allowed;
} lt_wg_rec_cache_t;

static lt_wg_rec_cache_t g_lt_wg_rec_cache[32];
static uint32_t g_lt_wg_rec_cache_next = 0;

static int lt_wg_wstr_eq_ci(const wchar_t *a, size_t alen, const char *b) {
    size_t i = 0;
    if (!a || !b) return 0;
    for (; i < alen && b[i]; ++i) {
        wchar_t ca = a[i];
        wchar_t cb = (wchar_t)(unsigned char)b[i];
        if (ca >= L'A' && ca <= L'Z') ca = (wchar_t)(ca + (L'a' - L'A'));
        if (cb >= L'A' && cb <= L'Z') cb = (wchar_t)(cb + (L'a' - L'A'));
        if (ca != cb) return 0;
    }
    return (i == alen && b[i] == '\0') ? 1 : 0;
}

static int lt_wg_match_recorder_pair(const wchar_t *base, size_t blen, const wchar_t *signer, size_t slen) {
    if (!base || blen < 5u || !signer || slen < 3u) return 0;

    if (lt_wg_wstr_eq_ci(base, blen, "obs64.exe") || lt_wg_wstr_eq_ci(base, blen, "obs32.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "obs project")
            || lt_kb_wbuf_contains_ci(signer, slen, "hugh bailey")
            || lt_kb_wbuf_contains_ci(signer, slen, "open broadcaster")
            || lt_kb_wbuf_contains_ci(signer, slen, "streamlabs")
            || lt_kb_wbuf_contains_ci(signer, slen, "logitech");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "nvidia share.exe")
            || lt_wg_wstr_eq_ci(base, blen, "nvidia overlay.exe")
            || lt_wg_wstr_eq_ci(base, blen, "nvcontainer.exe")
            || lt_wg_wstr_eq_ci(base, blen, "geforce experience.exe")
            || lt_wg_wstr_eq_ci(base, blen, "nvidia app.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "nvidia corporation");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "gamebar.exe")
            || lt_wg_wstr_eq_ci(base, blen, "gamebarftserver.exe")
            || lt_wg_wstr_eq_ci(base, blen, "gamebarpresencewriter.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "microsoft corporation")
            || lt_kb_wbuf_contains_ci(signer, slen, "microsoft windows");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "streamlabs desktop.exe")
            || lt_wg_wstr_eq_ci(base, blen, "streamlabs obs.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "streamlabs")
            || lt_kb_wbuf_contains_ci(signer, slen, "logitech");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "bdcam.exe")
            || lt_wg_wstr_eq_ci(base, blen, "bdcam64.exe")
            || lt_wg_wstr_eq_ci(base, blen, "bdcam_nonadmin.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "bandicam")
            || lt_kb_wbuf_contains_ci(signer, slen, "bandisoft");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "action.exe")
            || lt_wg_wstr_eq_ci(base, blen, "action_x64.exe")
            || lt_wg_wstr_eq_ci(base, blen, "action_svc.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "mirillis");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "radeonsoftware.exe")
            || lt_wg_wstr_eq_ci(base, blen, "amddvr.exe")
            || lt_wg_wstr_eq_ci(base, blen, "amdow.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "advanced micro devices");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "medal.exe")
            || lt_wg_wstr_eq_ci(base, blen, "medalencoder.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "medal");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "livehime.exe")
            || lt_wg_wstr_eq_ci(base, blen, "bililive.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "shanghai hode")
            || lt_kb_wbuf_contains_ci(signer, slen, "bilibili");
    }

    if (lt_wg_wstr_eq_ci(base, blen, "evcapture.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "yiwei");
    }
    if (lt_wg_wstr_eq_ci(base, blen, "fraps.exe")) {
        return lt_kb_wbuf_contains_ci(signer, slen, "beepa");
    }
    return 0;
}

static int lt_wg_is_known_recorder_basename(const wchar_t *base, size_t blen) {
    return lt_wg_wstr_eq_ci(base, blen, "obs64.exe")
        || lt_wg_wstr_eq_ci(base, blen, "obs32.exe")
        || lt_wg_wstr_eq_ci(base, blen, "nvidia share.exe")
        || lt_wg_wstr_eq_ci(base, blen, "nvidia overlay.exe")
        || lt_wg_wstr_eq_ci(base, blen, "nvcontainer.exe")
        || lt_wg_wstr_eq_ci(base, blen, "geforce experience.exe")
        || lt_wg_wstr_eq_ci(base, blen, "nvidia app.exe")
        || lt_wg_wstr_eq_ci(base, blen, "gamebar.exe")
        || lt_wg_wstr_eq_ci(base, blen, "gamebarftserver.exe")
        || lt_wg_wstr_eq_ci(base, blen, "gamebarpresencewriter.exe")
        || lt_wg_wstr_eq_ci(base, blen, "streamlabs desktop.exe")
        || lt_wg_wstr_eq_ci(base, blen, "streamlabs obs.exe")
        || lt_wg_wstr_eq_ci(base, blen, "bdcam.exe")
        || lt_wg_wstr_eq_ci(base, blen, "bdcam64.exe")
        || lt_wg_wstr_eq_ci(base, blen, "bdcam_nonadmin.exe")
        || lt_wg_wstr_eq_ci(base, blen, "action.exe")
        || lt_wg_wstr_eq_ci(base, blen, "action_x64.exe")
        || lt_wg_wstr_eq_ci(base, blen, "action_svc.exe")
        || lt_wg_wstr_eq_ci(base, blen, "radeonsoftware.exe")
        || lt_wg_wstr_eq_ci(base, blen, "amddvr.exe")
        || lt_wg_wstr_eq_ci(base, blen, "amdow.exe")
        || lt_wg_wstr_eq_ci(base, blen, "medal.exe")
        || lt_wg_wstr_eq_ci(base, blen, "medalencoder.exe")
        || lt_wg_wstr_eq_ci(base, blen, "livehime.exe")
        || lt_wg_wstr_eq_ci(base, blen, "bililive.exe")
        || lt_wg_wstr_eq_ci(base, blen, "evcapture.exe")
        || lt_wg_wstr_eq_ci(base, blen, "fraps.exe");
}

static int lt_wg_verify_authenticode_and_extract_signer(
        const wchar_t *exePath, pfn_WinVerifyTrust_t fnWvt, wchar_t *signerOut, size_t signerCap) {
    if (!exePath || !fnWvt || !signerOut || signerCap < 8u) return 0;
    signerOut[0] = L'\0';

    DWORD attrs = GetFileAttributesW(exePath);
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0) {
        return 0;
    }


    GUID actionId = { 0x00AAC56Bu, 0xCD44u, 0x11D0u, { 0x8Cu, 0xC2u, 0x00u, 0xC0u, 0x4Fu, 0xC2u, 0x95u, 0xEEu } };
    lt_wintrust_file_info_t fi;
    lt_wintrust_data_t wtd;
    memset(&fi, 0, sizeof(fi));
    memset(&wtd, 0, sizeof(wtd));
    fi.cbStruct = sizeof(fi);
    fi.pcwszFilePath = exePath;
    wtd.cbStruct = sizeof(wtd);
    wtd.dwUIChoice = 2u;
    wtd.fdwRevocationChecks = 0u;
    wtd.dwUnionChoice = 1u;
    wtd.pFile = &fi;
    wtd.dwStateAction = 1u;
    wtd.dwProvFlags = 0x00000010u
                    | 0x00001000u
                    | 0x00000080u;
    LONG vRes = fnWvt((HWND)INVALID_HANDLE_VALUE, &actionId, &wtd);
    wtd.dwStateAction = 2u;
    fnWvt((HWND)INVALID_HANDLE_VALUE, &actionId, &wtd);
    if (vRes != ERROR_SUCCESS) return 0;


    HCERTSTORE hStore = NULL;
    HCRYPTMSG hMsg = NULL;
    if (!CryptQueryObject(
            CERT_QUERY_OBJECT_FILE, exePath,
            CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED_EMBED,
            CERT_QUERY_FORMAT_FLAG_BINARY,
            0, NULL, NULL, NULL, &hStore, &hMsg, NULL) || !hStore || !hMsg) {
        if (hStore) CertCloseStore(hStore, 0);
        if (hMsg) CryptMsgClose(hMsg);
        return 0;
    }
    int ok = 0;
    DWORD cbSigner = 0;
    if (CryptMsgGetParam(hMsg, CMSG_SIGNER_INFO_PARAM, 0, NULL, &cbSigner) && cbSigner > 0 && cbSigner <= 32768u) {
        CMSG_SIGNER_INFO *si = (CMSG_SIGNER_INFO *)HeapAlloc(GetProcessHeap(), 0, cbSigner);
        if (si) {
            if (CryptMsgGetParam(hMsg, CMSG_SIGNER_INFO_PARAM, 0, si, &cbSigner)) {
                CERT_INFO ci;
                memset(&ci, 0, sizeof(ci));
                ci.Issuer = si->Issuer;
                ci.SerialNumber = si->SerialNumber;
                PCCERT_CONTEXT pCert = CertFindCertificateInStore(
                        hStore, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING,
                        0, CERT_FIND_SUBJECT_CERT, &ci, NULL);
                if (pCert) {
                    DWORD n = CertGetNameStringW(pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, NULL, signerOut, (DWORD)signerCap);
                    if (n > 1u) {
                        ok = 1;
                        size_t used = n - 1u;
                        if (used + 4u < signerCap) {
                            signerOut[used++] = L' ';
                            signerOut[used++] = L'|';
                            signerOut[used++] = L' ';
                            DWORD nOrg = CertGetNameStringW(
                                    pCert, CERT_NAME_ATTR_TYPE, 0, (void *)szOID_ORGANIZATION_NAME,
                                    signerOut + used, (DWORD)(signerCap - used));
                            if (nOrg <= 1u) signerOut[used - 3u] = L'\0';
                        }
                    }
                    CertFreeCertificateContext(pCert);
                }
            }
            HeapFree(GetProcessHeap(), 0, si);
        }
    }
    CertCloseStore(hStore, 0);
    CryptMsgClose(hMsg);
    return ok;
}

static int lt_wg_is_verified_screen_recorder_pid(DWORD wpid, DWORD curPid, pfn_WinVerifyTrust_t fnWvt) {

    if (wpid == 0 || wpid == curPid || !fnWvt) return 0;

    HANDLE hProc = lt_vm_open_process(PROCESS_QUERY_LIMITED_INFORMATION, wpid);
    if (!hProc) return 0;

    FILETIME ftCreate, ftExit, ftKern, ftUser;
    ULONGLONG ctime = 0;
    if (GetProcessTimes(hProc, &ftCreate, &ftExit, &ftKern, &ftUser)) {
        ctime = ((ULONGLONG)ftCreate.dwHighDateTime << 32) | (ULONGLONG)ftCreate.dwLowDateTime;
    }


    if (ctime != 0) {
        for (int i = 0; i < 32; ++i) {
            if (g_lt_wg_rec_cache[i].pid == wpid && g_lt_wg_rec_cache[i].createTime == ctime) {
                int cached = g_lt_wg_rec_cache[i].allowed;
                CloseHandle(hProc);
                return cached;
            }
        }
    }

    int allowed = 0;
    wchar_t pathBuf[520];
    DWORD pathLen = 518;
    if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &pathLen) && pathLen >= 5u && pathLen < 518u) {
        pathBuf[pathLen] = L'\0';

        if (!lt_kb_wbuf_contains_ci(pathBuf, pathLen, "\\mods\\")) {
            size_t blen = 0;
            const wchar_t *base = lt_kb_wbasename(pathBuf, pathLen, &blen);
            if (lt_wg_is_known_recorder_basename(base, blen)) {
                wchar_t signer[256];
                if (lt_wg_verify_authenticode_and_extract_signer(pathBuf, fnWvt, signer, 256)) {
                    size_t slen = wcslen(signer);
                    if (lt_wg_match_recorder_pair(base, blen, signer, slen)) {
                        allowed = 1;
                    }
                }
            }
        }
    }
    CloseHandle(hProc);

    if (ctime != 0) {
        uint32_t slot = (g_lt_wg_rec_cache_next++) & 31u;
        g_lt_wg_rec_cache[slot].pid = wpid;
        g_lt_wg_rec_cache[slot].createTime = ctime;
        g_lt_wg_rec_cache[slot].allowed = allowed;
    }
    return allowed;
}

typedef struct {
    DWORD pid;
    HWND  best;
    LONG  bestArea;
} lt_wg_find_ctx_t;

static BOOL CALLBACK lt_wg_enum_mc_cb(HWND hWnd, LPARAM lp) {
    lt_wg_find_ctx_t *ctx = (lt_wg_find_ctx_t *)lp;
    DWORD pid = 0;
    if (!ctx || !IsWindowVisible(hWnd) || IsIconic(hWnd)) return TRUE;
    GetWindowThreadProcessId(hWnd, &pid);
    if (pid != ctx->pid) return TRUE;
    wchar_t cls[64];
    cls[0] = L'\0';
    GetClassNameW(hWnd, cls, 63);
    cls[63] = L'\0';
    if (wcscmp(cls, L"GLFW30") == 0) {
        RECT r;
        if (GetWindowRect(hWnd, &r)) {
            LONG area = (r.right - r.left) * (r.bottom - r.top);
            if (area > ctx->bestArea) {
                ctx->best = hWnd;
                ctx->bestArea = area;
            }
        }
    }
    return TRUE;
}

static DWORD WINAPI lt_wg_thread_proc(LPVOID unused) {
    (void)unused;
    DWORD curPid = GetCurrentProcessId();
    pfn_EndTask fnEndTask = g_tguard.mod_user32 ? (pfn_EndTask)lt_pe_get_export(g_tguard.mod_user32, "EndTask") : NULL;
    pfn_NtUserPostThreadMessage_t fnNtPost = g_tguard.mod_win32u
            ? (pfn_NtUserPostThreadMessage_t)lt_pe_get_export(g_tguard.mod_win32u, "NtUserPostThreadMessage") : NULL;
    HMODULE hWintrust = LoadLibraryExW(L"wintrust.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    pfn_WinVerifyTrust_t fnWvt = hWintrust ? (pfn_WinVerifyTrust_t)lt_pe_get_export(hWintrust, "WinVerifyTrust") : NULL;

    for (;;) {
        if (InterlockedExchange(&g_ks_need_pe_refresh, 0) != 0) {
            ks_drain_pending_admit_mods_and_peb();
            ks_refresh_trusted_pe_from_peb();
        }
        lt_wg_find_ctx_t fc;
        fc.pid = curPid;
        fc.best = NULL;
        fc.bestArea = 0;
        EnumWindows(lt_wg_enum_mc_cb, (LPARAM)&fc);
        HWND mc = fc.best;
        if (!mc || !IsWindow(mc) || !IsWindowVisible(mc) || IsIconic(mc)) {
            Sleep(120);
            continue;
        }
        RECT mcRect;
        if (!GetWindowRect(mc, &mcRect)) {
            Sleep(80);
            continue;
        }
        int allRet = InterlockedCompareExchange(&g_tguard.all_return_active, 0, 0) != 0;
        int cleared = 0;
        HWND cur = GetWindow(mc, GW_HWNDPREV);
        int limit = 256;
        while (cur != NULL && limit-- > 0) {
            HWND next = GetWindow(cur, GW_HWNDPREV);
            if (cur != mc && IsWindow(cur) && IsWindowVisible(cur) && !IsIconic(cur)) {
                RECT wr;
                if (GetWindowRect(cur, &wr) && lt_wg_rects_overlap(&mcRect, &wr)) {
                    DWORD wpid = 0;
                    DWORD wtid = GetWindowThreadProcessId(cur, &wpid);
                    LONG_PTR exStyle = GetWindowLongPtrW(cur, GWL_EXSTYLE);
                    LONG_PTR style = GetWindowLongPtrW(cur, GWL_STYLE);
                    int isTarget = 0;
                    if (wpid == curPid) {
                        isTarget = 1;
                    } else if (allRet) {
                        isTarget = 1;
                    } else if ((exStyle & WS_EX_TOPMOST) != 0 && (style & WS_CAPTION) == 0) {

                        isTarget = 1;
                    }
                    if (isTarget) {
                        wchar_t cls[260];
                        cls[0] = L'\0';
                        GetClassNameW(cur, cls, 259);
                        cls[259] = L'\0';
                        if (!lt_wg_is_exempt_class(cls)
                                && !lt_wg_is_verified_screen_recorder_pid(wpid, curPid, fnWvt)) {
                            pfn_ShowWindow fnShow = LT_ORIG(orig_show_window);
                            pfn_PostMessageW fnPost = LT_ORIG(orig_post_msg_w);
                            SetWindowPos(cur, HWND_BOTTOM, -32000, -32000, 0, 0,
                                    SWP_NOACTIVATE | SWP_HIDEWINDOW | SWP_NOSENDCHANGING);
                            if (fnShow) fnShow(cur, SW_HIDE); else ShowWindow(cur, SW_HIDE);
                            if (fnPost) fnPost(cur, WM_CLOSE, 0, 0); else PostMessageW(cur, WM_CLOSE, 0, 0);
                            if (wpid != curPid && fnEndTask) {
                                pfn_EndTask origEnd = LT_ORIG(orig_end_task);
                                if (origEnd) origEnd(cur, FALSE, TRUE); else fnEndTask(cur, FALSE, TRUE);
                            }
                            if (wtid != 0) {
                                if (fnNtPost) fnNtPost(wtid, WM_QUIT, 0, 0);
                                else PostThreadMessageW(wtid, WM_QUIT, 0, 0);
                            }
                            cleared = 1;
                        }
                    }
                }
            }
            cur = next;
        }
        if (cleared) {
            SetWindowPos(mc, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        Sleep(allRet ? 25 : 80);
    }
    return 0;
}

static void lt_start_window_guard_thread(void) {
    if (InterlockedCompareExchange(&g_lt_wg_started, 1, 0) != 0) return;
    DWORD wgTid = 0;
    HANDLE h = lt_vm_create_thread(lt_wg_thread_proc, NULL, 0, &wgTid);
    if (h) {
        if (wgTid != 0) lt_protect_tid(wgTid);
        CloseHandle(h);
    } else {
        InterlockedExchange(&g_lt_wg_started, 0);
    }
}


static void lt_patrol_rogue_threads(void) {
    static volatile ULONGLONG s_last_patrol_ms = 0;
    ULONGLONG now = GetTickCount64();
    ULONGLONG prev = s_last_patrol_ms;
    if (now - prev < 100ULL) return;
    s_last_patrol_ms = now;

    DWORD tids[512];
    int n = lt_vm_enum_self_threads(tids, 512);
    if (n <= 0) return;
    DWORD selfTid = GetCurrentThreadId();

    for (int i = 0; i < n; ++i) {
        DWORD tid = tids[i];
        if (tid == 0 || tid == selfTid || lt_is_protected_tid(tid)) continue;
        HANDLE hThr = lt_vm_open_thread(THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, tid);
        if (!hThr) continue;
        void *startAddr = NULL;
        if (lt_vm_query_info_thread(hThr, 9u , &startAddr, sizeof(startAddr), NULL) >= 0
                && startAddr != NULL) {
            if (!lt_kb_is_trusted_runtime_or_driver_addr(startAddr)) {
                ULONG prevCnt = 0;
                if (lt_vm_suspend_thread(hThr, &prevCnt) >= 0) {
                    int keepSuspended = 0;
                    if (prevCnt == 0) {
                        CONTEXT ctx;
                        memset(&ctx, 0, sizeof(ctx));
                        ctx.ContextFlags = CONTEXT_CONTROL;
                        if (GetThreadContext(hThr, &ctx) && ctx.Rip >= 0x10000ULL
                                && !lt_kb_is_trusted_runtime_or_driver_addr((void *)(uintptr_t)ctx.Rip)) {
                            keepSuspended = 1;
                        }
                    } else {
                        keepSuspended = 1;
                    }
                    if (keepSuspended) {
                        InterlockedIncrement64(&g_tguard.blocked_ops);
                    } else {
                        lt_vm_resume_thread(hThr, NULL);
                    }
                }
            }
        }
        CloseHandle(hThr);
    }
}






static int lt_is_trusted_nt_caller(void *directCaller) {
    if (directCaller) directCaller = (void *)MH_TranslateTrampolineIP((LPCVOID)directCaller);
    if (lt_is_self_caller(directCaller) || lt_is_own_tls() || lt_is_in_self_spawn()) return 1;
    void *realCaller = lt_find_non_crt_wrapper_caller(directCaller);
    if (realCaller && lt_kb_is_trusted_runtime_or_driver_addr(realCaller)) return 1;
    if (!realCaller && lt_is_pure_os_wrapper_thread_stack(directCaller)) return 1;
    return 0;
}

static int lt_is_self_only_nt_caller(void *directCaller) {
    return (lt_is_self_caller(directCaller) || lt_is_own_tls() || lt_is_in_self_spawn()) ? 1 : 0;
}

static LONG NTAPI lt_hook_nt_open_thread(PHANDLE ThreadHandle, ACCESS_MASK DesiredAccess, PVOID ObjectAttributes, PVOID ClientId) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (ThreadHandle && lt_tguard_writable(ThreadHandle, sizeof(HANDLE))) *ThreadHandle = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtOpenThread orig = LT_ORIG(orig_nt_open_thread);
    return orig ? orig(ThreadHandle, DesiredAccess, ObjectAttributes, ClientId) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_get_context_thread(HANDLE ThreadHandle, PCONTEXT ThreadContext) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtGetContextThread orig = LT_ORIG(orig_nt_get_context_thread);
    return orig ? orig(ThreadHandle, ThreadContext) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_proc_state_chg(PHANDLE Out, ACCESS_MASK Access, PVOID ObjAttr, HANDLE Proc, ULONG64 Reserved) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)
            && (!lt_is_trusted_nt_caller(caller) || lt_proc_handle_is_self_or_opaque(Proc, 0, caller))) {
        if (Out && lt_tguard_writable(Out, sizeof(HANDLE))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateProcessStateChange orig = LT_ORIG(orig_nt_create_proc_state_chg);
    return orig ? orig(Out, Access, ObjAttr, Proc, Reserved) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_change_proc_state(HANDLE Handle, HANDLE Proc, ULONG Type, PVOID ExtInfo, SIZE_T ExtLen, ULONG64 Reserved) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)
            && (!lt_is_trusted_nt_caller(caller) || lt_proc_handle_is_self_or_opaque(Proc, 0, caller))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtChangeProcessState orig = LT_ORIG(orig_nt_change_proc_state);
    return orig ? orig(Handle, Proc, Type, ExtInfo, ExtLen, Reserved) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_thr_state_chg(PHANDLE Out, ACCESS_MASK Access, PVOID ObjAttr, HANDLE Thr, ULONG64 Reserved) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(Thr, &unknown);
        if (!lt_is_trusted_nt_caller(caller) || (tid != 0 && lt_is_protected_tid(tid)) || unknown) {
            if (Out && lt_tguard_writable(Out, sizeof(HANDLE))) *Out = NULL;
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtCreateThreadStateChange orig = LT_ORIG(orig_nt_create_thr_state_chg);
    return orig ? orig(Out, Access, ObjAttr, Thr, Reserved) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_change_thr_state(HANDLE Handle, HANDLE Thr, ULONG Type, PVOID ExtInfo, SIZE_T ExtLen, ULONG64 Reserved) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        int unknown = 0;
        DWORD tid = lt_resolve_thread_tid(Thr, &unknown);
        if (!lt_is_trusted_nt_caller(caller) || (tid != 0 && lt_is_protected_tid(tid)) || unknown) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtChangeThreadState orig = LT_ORIG(orig_nt_change_thr_state);
    return orig ? orig(Handle, Thr, Type, ExtInfo, ExtLen, Reserved) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_create_user_thread(
        HANDLE Process, PVOID SecurityDescriptor, BOOLEAN CreateSuspended, ULONG StackZeroBits,
        SIZE_T StackReserved, SIZE_T StackCommit, PVOID StartAddress, PVOID StartParameter,
        PHANDLE ThreadHandle, PVOID ClientId) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)
            && (!lt_is_trusted_nt_caller(caller) || !StartAddress || !lt_kb_is_trusted_runtime_or_driver_addr(StartAddress))) {
        if (ThreadHandle && lt_tguard_writable(ThreadHandle, sizeof(HANDLE))) *ThreadHandle = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlCreateUserThread orig = LT_ORIG(orig_rtl_create_user_thread);
    return orig ? orig(Process, SecurityDescriptor, CreateSuspended, StackZeroBits,
                       StackReserved, StackCommit, StartAddress, StartParameter, ThreadHandle, ClientId)
                : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_alert_resume_thread(HANDLE ThreadHandle, PULONG PrevCount) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtAlertResumeThread orig = LT_ORIG(orig_nt_alert_resume_thread);
    return orig ? orig(ThreadHandle, PrevCount) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_alert_thread_by_tid(HANDLE ThreadId) {
    void *caller = (void *)MH_TranslateTrampolineIP((LPCVOID)__builtin_return_address(0));

    if (!lt_addr_in_module(caller, LT_MOD(mod_ntdll)) && !lt_is_trusted_nt_caller(caller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtAlertThreadByThreadId orig = LT_ORIG(orig_nt_alert_thread_by_tid);
    return orig ? orig(ThreadId) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_test_alert(void) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtTestAlert orig = LT_ORIG(orig_nt_test_alert);
    return orig ? orig() : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_impersonate_thread(HANDLE Server, HANDLE Client, PVOID Qos) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtImpersonateThread orig = LT_ORIG(orig_nt_impersonate_thread);
    return orig ? orig(Server, Client, Qos) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_info_token(HANDLE Token, ULONG Class, PVOID Info, ULONG Len) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetInformationToken orig = LT_ORIG(orig_nt_set_info_token);
    return orig ? orig(Token, Class, Info, Len) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_info_object(HANDLE Handle, ULONG Class, PVOID Info, ULONG Len) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetInformationObject orig = LT_ORIG(orig_nt_set_info_object);
    return orig ? orig(Handle, Class, Info, Len) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_security_object(HANDLE Handle, ULONG SecInfo, PVOID SecDesc) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetSecurityObject orig = LT_ORIG(orig_nt_set_security_object);
    return orig ? orig(Handle, SecInfo, SecDesc) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_device_ioctl(
        HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
        PVOID IoStatusBlock, ULONG IoControlCode, PVOID InputBuffer, ULONG InputBufferLength,
        PVOID OutputBuffer, ULONG OutputBufferLength) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        if ((ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine))
                || !lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtDeviceIoControlFile orig = LT_ORIG(orig_nt_device_ioctl);
    return orig ? orig(FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock,
                       IoControlCode, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength)
                : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_fs_ctrl_file(
        HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
        PVOID IoStatusBlock, ULONG FsControlCode, PVOID InputBuffer, ULONG InputBufferLength,
        PVOID OutputBuffer, ULONG OutputBufferLength) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        if ((ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine))
                || !lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtFsControlFile orig = LT_ORIG(orig_nt_fs_ctrl_file);
    return orig ? orig(FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock,
                       FsControlCode, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength)
                : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_load_driver(PVOID DriverServiceName) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtLoadDriver orig = LT_ORIG(orig_nt_load_driver);
    return orig ? orig(DriverServiceName) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_unload_driver(PVOID DriverServiceName) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtUnloadDriver orig = LT_ORIG(orig_nt_unload_driver);
    return orig ? orig(DriverServiceName) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_sys_debug_ctrl(ULONG Cmd, PVOID InBuf, ULONG InLen, PVOID OutBuf, ULONG OutLen, PULONG RetLen) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSystemDebugControl orig = LT_ORIG(orig_nt_sys_debug_ctrl);
    return orig ? orig(Cmd, InBuf, InLen, OutBuf, OutLen, RetLen) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_sys_info(ULONG Class, PVOID Info, ULONG Len) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetSystemInformation orig = LT_ORIG(orig_nt_set_sys_info);
    return orig ? orig(Class, Info, Len) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_shutdown_sys(ULONG Action) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtShutdownSystem orig = LT_ORIG(orig_nt_shutdown_sys);
    return orig ? orig(Action) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_flush_icache(HANDLE Proc, PVOID Base, SIZE_T Len) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtFlushInstructionCache orig = LT_ORIG(orig_nt_flush_icache);
    return orig ? orig(Proc, Base, Len) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_alloc_phys_pages(HANDLE Proc, PULONG_PTR NumPages, PULONG_PTR PfnArr) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtAllocateUserPhysicalPages orig = LT_ORIG(orig_nt_alloc_phys_pages);
    return orig ? orig(Proc, NumPages, PfnArr) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_map_phys_pages(PVOID VirtAddr, ULONG_PTR NumPages, PULONG_PTR PfnArr) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtMapUserPhysicalPages orig = LT_ORIG(orig_nt_map_phys_pages);
    return orig ? orig(VirtAddr, NumPages, PfnArr) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_map_phys_scatter(PVOID *VirtAddrs, ULONG_PTR NumPages, PULONG_PTR PfnArr) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtMapUserPhysicalPagesScatter orig = LT_ORIG(orig_nt_map_phys_scatter);
    return orig ? orig(VirtAddrs, NumPages, PfnArr) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_extend_section(HANDLE Sec, PLARGE_INTEGER NewSize) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtExtendSection orig = LT_ORIG(orig_nt_extend_section);
    return orig ? orig(Sec, NewSize) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_enclave(
        HANDLE Proc, PVOID *Base, ULONG_PTR ZeroBits, SIZE_T Size, SIZE_T InitCommit,
        ULONG Type, PVOID Info, ULONG InfoLen, PULONG Err) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateEnclave orig = LT_ORIG(orig_nt_create_enclave);
    return orig ? orig(Proc, Base, ZeroBits, Size, InitCommit, Type, Info, InfoLen, Err) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_load_enclave_data(
        HANDLE Proc, PVOID Base, PVOID Buf, SIZE_T BufSz, ULONG Prot,
        PVOID PageInfo, ULONG PageInfoLen, PSIZE_T Written, PULONG Err) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtLoadEnclaveData orig = LT_ORIG(orig_nt_load_enclave_data);
    return orig ? orig(Proc, Base, Buf, BufSz, Prot, PageInfo, PageInfoLen, Written, Err) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_init_enclave(HANDLE Proc, PVOID Base, PVOID Info, ULONG InfoLen, PULONG Err) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtInitializeEnclave orig = LT_ORIG(orig_nt_init_enclave);
    return orig ? orig(Proc, Base, Info, InfoLen, Err) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_write_file(
        HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
        PVOID IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        if ((ApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(ApcRoutine))
                || !lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtWriteFile orig = LT_ORIG(orig_nt_write_file);
    return orig ? orig(FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, Buffer, Length, ByteOffset, Key)
                : (LONG)0xC0000022L;
}

static void NTAPI lt_hook_rtl_restore_context(PCONTEXT ContextRecord, PEXCEPTION_RECORD ExceptionRecord) {
    void *caller = (void *)MH_TranslateTrampolineIP((LPCVOID)__builtin_return_address(0));


    if (!lt_addr_in_module(caller, LT_MOD(mod_ntdll)) && !lt_is_trusted_nt_caller(caller)) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        if (!lt_is_protected_tid(GetCurrentThreadId())) {
            lt_fastfail_park_stub();
        }
        return;
    }
    pfn_RtlRestoreContext orig = LT_ORIG(orig_rtl_restore_context);
    if (orig) orig(ContextRecord, ExceptionRecord);
}

static LONG NTAPI lt_hook_ldr_unload_dll(PVOID DllHandle) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        HMODULE m = (HMODULE)DllHandle;
        if (m && (m == LT_MOD(mod_self) || m == LT_MOD(mod_jvm) || m == LT_MOD(mod_ntdll)
                || m == LT_MOD(mod_kernel32) || m == LT_MOD(mod_kernelbase)
                || m == LT_MOD(mod_java)
                || (g_tg_ro_anchor.s.self_base && (uintptr_t)m == g_tg_ro_anchor.s.self_base))) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
        if (!lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_LdrUnloadDll orig = LT_ORIG(orig_ldr_unload_dll);
    return orig ? orig(DllHandle) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_ldr_add_dll_dir(PVOID NewDirectory, PVOID *Cookie) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (Cookie && lt_tguard_writable(Cookie, sizeof(PVOID))) *Cookie = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_LdrAddDllDirectory orig = LT_ORIG(orig_ldr_add_dll_dir);
    return orig ? orig(NewDirectory, Cookie) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_ldr_set_dll_dir(PVOID Directory) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_LdrSetDllDirectory orig = LT_ORIG(orig_ldr_set_dll_dir);
    return orig ? orig(Directory) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_ldr_set_default_dll_dirs(ULONG Flags) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_LdrSetDefaultDllDirectories orig = LT_ORIG(orig_ldr_set_default_dll_dirs);
    return orig ? orig(Flags) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_ldr_reg_dll_notif(ULONG Flags, PVOID NotifFn, PVOID Context, PVOID *Cookie) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)
            && (!NotifFn || !lt_kb_is_trusted_runtime_or_driver_addr(NotifFn) || !lt_is_trusted_nt_caller(caller))) {
        if (Cookie && lt_tguard_writable(Cookie, sizeof(PVOID))) *Cookie = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_LdrRegisterDllNotification orig = LT_ORIG(orig_ldr_reg_dll_notif);
    return orig ? orig(Flags, NotifFn, Context, Cookie) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_create_user_proc(
        PVOID ImagePath, ULONG Attr, PVOID ProcParams, PVOID ProcSD, PVOID ThrSD,
        HANDLE Parent, BOOLEAN Inherit, HANDLE DebugPort, HANDLE Token, PVOID ProcInfo) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlCreateUserProcess orig = LT_ORIG(orig_rtl_create_user_proc);
    return orig ? orig(ImagePath, Attr, ProcParams, ProcSD, ThrSD, Parent, Inherit, DebugPort, Token, ProcInfo)
                : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_create_user_proc_ex(
        PVOID ImagePath, PVOID ProcParams, PVOID ProcSD, PVOID ThrSD,
        HANDLE Parent, ULONG Flags, HANDLE DebugPort, HANDLE Token, PVOID ProcInfo) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlCreateUserProcessEx orig = LT_ORIG(orig_rtl_create_user_proc_ex);
    return orig ? orig(ImagePath, ProcParams, ProcSD, ThrSD, Parent, Flags, DebugPort, Token, ProcInfo)
                : (LONG)0xC0000022L;
}

static BOOLEAN NTAPI lt_hook_rtl_add_func_table(PRUNTIME_FUNCTION Table, ULONG EntryCount, DWORD64 BaseAddress) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return FALSE;
    }
    pfn_RtlAddFunctionTable orig = LT_ORIG(orig_rtl_add_func_table);
    return orig ? orig(Table, EntryCount, BaseAddress) : FALSE;
}

static BOOLEAN NTAPI lt_hook_rtl_install_func_table_cb(
        DWORD64 TableId, DWORD64 BaseAddr, ULONG Length, PVOID Callback, PVOID Context, PCWSTR OutOfProcDll) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)
            && (!Callback || !lt_kb_is_trusted_runtime_or_driver_addr(Callback) || !lt_is_trusted_nt_caller(caller))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return FALSE;
    }
    pfn_RtlInstallFunctionTableCallback orig = LT_ORIG(orig_rtl_install_func_table_cb);
    return orig ? orig(TableId, BaseAddr, Length, Callback, Context, OutOfProcDll) : FALSE;
}

static BOOLEAN NTAPI lt_hook_rtl_delete_func_table(PRUNTIME_FUNCTION Table) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        uintptr_t sb = g_tg_ro_anchor.s.self_base ? g_tg_ro_anchor.s.self_base : g_tguard.self_base;
        DWORD rva = g_tg_ro_anchor.s.self_pdata_rva ? g_tg_ro_anchor.s.self_pdata_rva : g_tguard.self_pdata_rva;
        if ((sb && rva && (uintptr_t)Table == sb + (uintptr_t)rva) || !lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return FALSE;
        }
    }
    pfn_RtlDeleteFunctionTable orig = LT_ORIG(orig_rtl_delete_func_table);
    return orig ? orig(Table) : FALSE;
}

static LONG NTAPI lt_hook_nt_debug_continue(HANDLE DbgObj, PVOID ClientId, LONG ContinueStatus) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtDebugContinue orig = LT_ORIG(orig_nt_debug_continue);
    return orig ? orig(DbgObj, ClientId, ContinueStatus) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_remove_proc_debug(HANDLE Proc, HANDLE DbgObj) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtRemoveProcessDebug orig = LT_ORIG(orig_nt_remove_proc_debug);
    return orig ? orig(Proc, DbgObj) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_info_debug_obj(HANDLE DbgObj, ULONG Class, PVOID Info, ULONG Len, PULONG RetLen) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetInformationDebugObject orig = LT_ORIG(orig_nt_set_info_debug_obj);
    return orig ? orig(DbgObj, Class, Info, Len, RetLen) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_wait_debug_event(HANDLE DbgObj, BOOLEAN Alertable, PLARGE_INTEGER Timeout, PVOID StateChange) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtWaitForDebugEvent orig = LT_ORIG(orig_nt_wait_debug_event);
    return orig ? orig(DbgObj, Alertable, Timeout, StateChange) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_alpc(PVOID *Out, HANDLE AlpcPort, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocAlpcCompletion orig = LT_ORIG(orig_tp_alloc_alpc);
    return orig ? orig(Out, AlpcPort, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_alpc_ex(PVOID *Out, HANDLE AlpcPort, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocAlpcCompletion orig = LT_ORIG(orig_tp_alloc_alpc_ex);
    return orig ? orig(Out, AlpcPort, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_alloc_job_notif(PVOID *Out, HANDLE HJob, PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(PVOID))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpAllocJobNotification orig = LT_ORIG(orig_tp_alloc_job_notif);
    return orig ? orig(Out, HJob, Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_tp_simple_try_post(PVOID Callback, PVOID Context, PVOID Env) {
    if (!lt_tp_cb_allowed(Callback, __builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_TpSimpleTryPost orig = LT_ORIG(orig_tp_simple_try_post);
    return orig ? orig(Callback, Context, Env) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_register_wait(PHANDLE WaitOut, HANDLE Obj, PVOID Fn, PVOID Ctx, ULONG Ms, ULONG Flags) {
    if (!lt_tp_cb_allowed(Fn, __builtin_return_address(0))) {
        if (WaitOut && lt_tguard_writable(WaitOut, sizeof(HANDLE))) *WaitOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlRegisterWait orig = LT_ORIG(orig_rtl_register_wait);
    return orig ? orig(WaitOut, Obj, Fn, Ctx, Ms, Flags) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_create_timer(HANDLE Queue, PHANDLE Out, PVOID Fn, PVOID Ctx, ULONG DueTime, ULONG Period, ULONG Flags) {
    if (!lt_tp_cb_allowed(Fn, __builtin_return_address(0))) {
        if (Out && lt_tguard_writable(Out, sizeof(HANDLE))) *Out = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlCreateTimer orig = LT_ORIG(orig_rtl_create_timer);
    return orig ? orig(Queue, Out, Fn, Ctx, DueTime, Period, Flags) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_create_timer_queue(PHANDLE QueueOut) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (QueueOut && lt_tguard_writable(QueueOut, sizeof(HANDLE))) *QueueOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlCreateTimerQueue orig = LT_ORIG(orig_rtl_create_timer_queue);
    return orig ? orig(QueueOut) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_timer(PHANDLE TimerOut, ACCESS_MASK Access, PVOID ObjAttr, ULONG TimerType) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (TimerOut && lt_tguard_writable(TimerOut, sizeof(HANDLE))) *TimerOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateTimer orig = LT_ORIG(orig_nt_create_timer);
    return orig ? orig(TimerOut, Access, ObjAttr, TimerType) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_timer2(PHANDLE TimerOut, PVOID Res1, PVOID ObjAttr, ULONG Attr, ACCESS_MASK Access) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (TimerOut && lt_tguard_writable(TimerOut, sizeof(HANDLE))) *TimerOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateTimer2 orig = LT_ORIG(orig_nt_create_timer2);
    return orig ? orig(TimerOut, Res1, ObjAttr, Attr, Access) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_timer(
        HANDLE TimerHandle, PLARGE_INTEGER DueTime, PVOID TimerApcRoutine, PVOID TimerContext,
        BOOLEAN ResumeTimer, LONG Period, PBOOLEAN PreviousState) {
    void *caller = __builtin_return_address(0);
    if (!lt_is_self_only_nt_caller(caller)) {
        if ((TimerApcRoutine != NULL && !lt_kb_is_trusted_runtime_or_driver_addr(TimerApcRoutine))
                || !lt_is_trusted_nt_caller(caller)) {
            InterlockedIncrement64(&g_tguard.blocked_ops);
            return (LONG)0xC0000022L;
        }
    }
    pfn_NtSetTimer orig = LT_ORIG(orig_nt_set_timer);
    return orig ? orig(TimerHandle, DueTime, TimerApcRoutine, TimerContext, ResumeTimer, Period, PreviousState)
                : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_timer_ex(HANDLE TimerHandle, ULONG Class, PVOID Info, ULONG Len) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetTimerEx orig = LT_ORIG(orig_nt_set_timer_ex);
    return orig ? orig(TimerHandle, Class, Info, Len) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_tx(
        PHANDLE TxOut, ACCESS_MASK Access, PVOID ObjAttr, PVOID Uow, HANDLE TmHandle,
        ULONG Opts, ULONG IsoLvl, ULONG IsoFlags, PLARGE_INTEGER Timeout, PVOID Desc) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (TxOut && lt_tguard_writable(TxOut, sizeof(HANDLE))) *TxOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateTransaction orig = LT_ORIG(orig_nt_create_tx);
    return orig ? orig(TxOut, Access, ObjAttr, Uow, TmHandle, Opts, IsoLvl, IsoFlags, Timeout, Desc) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_rollback_tx(HANDLE TxHandle, BOOLEAN Wait) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtRollbackTransaction orig = LT_ORIG(orig_nt_rollback_tx);
    return orig ? orig(TxHandle, Wait) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_adjust_priv_token(HANDLE Tok, BOOLEAN DisableAll, PVOID NewState, ULONG BufLen, PVOID PrevState, PULONG RetLen) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtAdjustPrivilegesToken orig = LT_ORIG(orig_nt_adjust_priv_token);
    return orig ? orig(Tok, DisableAll, NewState, BufLen, PrevState, RetLen) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_open_proc_token(HANDLE Proc, ACCESS_MASK Access, PHANDLE TokOut) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (TokOut && lt_tguard_writable(TokOut, sizeof(HANDLE))) *TokOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtOpenProcessToken orig = LT_ORIG(orig_nt_open_proc_token);
    return orig ? orig(Proc, Access, TokOut) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_open_proc_token_ex(HANDLE Proc, ACCESS_MASK Access, ULONG Attr, PHANDLE TokOut) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (TokOut && lt_tguard_writable(TokOut, sizeof(HANDLE))) *TokOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtOpenProcessTokenEx orig = LT_ORIG(orig_nt_open_proc_token_ex);
    return orig ? orig(Proc, Access, Attr, TokOut) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_set_value_key(HANDLE Key, PVOID ValueName, ULONG TitleIdx, ULONG Type, PVOID Data, ULONG DataSz) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtSetValueKey orig = LT_ORIG(orig_nt_set_value_key);
    return orig ? orig(Key, ValueName, TitleIdx, Type, Data, DataSz) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_create_key(PHANDLE KeyOut, ACCESS_MASK Access, PVOID ObjAttr, ULONG TitleIdx, PVOID Class, ULONG Opts, PULONG Disp) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        if (KeyOut && lt_tguard_writable(KeyOut, sizeof(HANDLE))) *KeyOut = NULL;
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtCreateKey orig = LT_ORIG(orig_nt_create_key);
    return orig ? orig(KeyOut, Access, ObjAttr, TitleIdx, Class, Opts, Disp) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_delete_key(HANDLE Key) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtDeleteKey orig = LT_ORIG(orig_nt_delete_key);
    return orig ? orig(Key) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_nt_resume_process(HANDLE Proc) {
    if (!lt_is_trusted_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_NtResumeProcess orig = LT_ORIG(orig_nt_resume_process);
    return orig ? orig(Proc) : (LONG)0xC0000022L;
}

static LONG NTAPI lt_hook_rtl_adjust_privilege(ULONG Priv, BOOLEAN Enable, BOOLEAN Client, PBOOLEAN WasEnabled) {
    if (!lt_is_self_only_nt_caller(__builtin_return_address(0))) {
        InterlockedIncrement64(&g_tguard.blocked_ops);
        return (LONG)0xC0000022L;
    }
    pfn_RtlAdjustPrivilege orig = LT_ORIG(orig_rtl_adjust_privilege);
    return orig ? orig(Priv, Enable, Client, WasEnabled) : (LONG)0xC0000022L;
}



static void *lt_alloc_private_syscall_stub(uint32_t ssn) {
    if (ssn >= 0x2000u) return NULL;
    if (!g_tguard.priv_ssn_slab) {
        uint8_t *slab = (uint8_t *)lt_vm_alloc(NULL, 16384u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!slab) return NULL;
        memset(slab, 0xCC, 16384u);
        g_tguard.priv_ssn_slab = slab;
        g_tguard.priv_ssn_used = 0;
    }
    if (g_tguard.priv_ssn_used >= 1024u) return NULL;
    uint8_t *slot = g_tguard.priv_ssn_slab + ((size_t)g_tguard.priv_ssn_used * 16u);
    g_tguard.priv_ssn_used++;





    slot[0]  = 0x4Cu; slot[1]  = 0x8Bu; slot[2]  = 0xD1u;
    slot[3]  = 0xB8u;
    slot[4]  = (uint8_t)(ssn & 0xFFu);
    slot[5]  = (uint8_t)((ssn >> 8) & 0xFFu);
    slot[6]  = 0x00u; slot[7]  = 0x00u;
    slot[8]  = 0x0Fu; slot[9]  = 0x05u;
    slot[10] = 0xC3u;
    slot[11] = 0xCCu; slot[12] = 0xCCu; slot[13] = 0xCCu; slot[14] = 0xCCu; slot[15] = 0xCCu;
    FlushInstructionCache((HANDLE)(LONG_PTR)-1, slot, 16u);
    return (void *)slot;
}

static void lt_seal_private_syscall_slab(void) {




    if (g_tguard.pending_neut_count > 0) {
        Sleep(2);
        uint32_t cnt = g_tguard.pending_neut_count;
        if (cnt > 1024u) cnt = 1024u;
        for (uint32_t i = 0; i < cnt; ++i) {
            uint8_t *t = (uint8_t *)g_tguard.pending_neut_targets[i];
            if (!t || (((uintptr_t)t) & 7u) != 0) continue;
            uint8_t *qptr = t + 0x10;
            DWORD oldp = 0, tmp = 0;
            if (lt_vm_protect(qptr, 8u, PAGE_EXECUTE_READWRITE, &oldp)) {
                uint64_t oldQ = *(volatile uint64_t *)qptr;
                uint8_t b[8];
                memcpy(b, &oldQ, 8u);
                int changed = 0;
                if (b[2] == 0x0Fu && b[3] == 0x05u) {
                    b[2] = 0xF7u;
                    b[3] = 0xD0u;
                    changed = 1;
                }
                if (b[5] == 0xCDu && b[6] == 0x2Eu) {
                    b[5] = 0xF7u;
                    b[6] = 0xD0u;
                    changed = 1;
                }
                if (changed) {
                    uint64_t newQ = 0;
                    memcpy(&newQ, b, 8u);
                    InterlockedCompareExchange64((volatile LONG64 *)qptr, (LONG64)newQ, (LONG64)oldQ);
                    FlushInstructionCache((HANDLE)(LONG_PTR)-1, qptr, 8u);
                    InterlockedIncrement64(&g_tguard.neutralized_syscalls);
                }
                lt_vm_protect(qptr, 8u, oldp, &tmp);
            }
        }
        g_tguard.pending_neut_count = 0;
    }
    if (!g_tguard.priv_ssn_slab) return;
    DWORD oldp = 0;
    FlushInstructionCache((HANDLE)(LONG_PTR)-1, g_tguard.priv_ssn_slab, 16384u);
    lt_vm_protect(g_tguard.priv_ssn_slab, 16384u, PAGE_EXECUTE_READ, &oldp);
    lt_ks_register_stub_range((uintptr_t)g_tguard.priv_ssn_slab, 16384u);
    lt_tguard_seal_stub_slab((uintptr_t)g_tguard.priv_ssn_slab, 16384u, 0, 0);
}

static int lt_tguard_hook_one(void *target, void *detour, void **orig_out) {
    void *orig = NULL;
    void *priv_stub = NULL;
    int is_ntdll_std_sys = 0;
    if (!target || !detour) return 0;



    if (g_ks_ro.cfg.ntdll_base && (uintptr_t)target >= g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target < g_ks_ro.cfg.ntdll_end
            && lt_tguard_readable(target, 24u)) {
        const uint8_t *p = (const uint8_t *)target;
        if (p[0] == 0x4Cu && p[1] == 0x8Bu && p[2] == 0xD1u && p[3] == 0xB8u
                && p[6] == 0x00u && p[7] == 0x00u
                && p[0x12] == 0x0Fu && p[0x13] == 0x05u && p[0x14] == 0xC3u) {
            uint32_t ssn = (uint32_t)p[4] | ((uint32_t)p[5] << 8);
            priv_stub = lt_alloc_private_syscall_stub(ssn);
            if (priv_stub) {
                is_ntdll_std_sys = 1;
            }
        }
    }

    if (MH_CreateHook(target, detour, &orig) != MH_OK) return 0;


    if (orig_out) *orig_out = is_ntdll_std_sys ? priv_stub : orig;
    MemoryBarrier();
    lt_enter_own();
    if (MH_EnableHook(target) != MH_OK) {
        lt_leave_own();
        if (orig_out) *orig_out = NULL;
        return 0;
    }
    if (g_ks_ro.cfg.ntdll_base && (uintptr_t)target >= g_ks_ro.cfg.ntdll_base
            && (uintptr_t)target < g_ks_ro.cfg.ntdll_end) {
        g_tguard.hooked_ntdll_exact++;

        ks_register_hooked_nt_stub(target);

        if (is_ntdll_std_sys && g_tguard.pending_neut_count < 1024u) {
            g_tguard.pending_neut_targets[g_tguard.pending_neut_count++] = target;
        }
    } else if (!lt_addr_in_module(target, g_tguard.mod_jvm)) {
        g_tguard.hooked_win32_exact++;
    }
    lt_leave_own();
    return 1;
}

static void lt_apply_process_mitigations(void) {
    typedef BOOL (WINAPI *pfn_SetProcessMitigationPolicy)(int, PVOID, SIZE_T);
    if (!g_tguard.mod_kernel32) return;
    pfn_SetProcessMitigationPolicy fn = (pfn_SetProcessMitigationPolicy)
            lt_pe_get_export(g_tguard.mod_kernel32, "SetProcessMitigationPolicy");
    if (!fn) return;

    DWORD extPolicy = 1u;
    fn(6, &extPolicy, sizeof(extPolicy));

    DWORD imgPolicy = 0x3u;
    fn(10, &imgPolicy, sizeof(imgPolicy));
}

static void lt_seal_all_orig_ptrs(void) {
    if (!lt_ro_anchor_begin_write()) return;
    g_tg_ro_anchor.s.orig.orig_nt_suspend_thread = g_tguard.orig_nt_suspend_thread;
    g_tg_ro_anchor.s.orig.orig_nt_suspend_process = g_tguard.orig_nt_suspend_process;
    g_tg_ro_anchor.s.orig.orig_nt_terminate_thread = g_tguard.orig_nt_terminate_thread;
    g_tg_ro_anchor.s.orig.orig_nt_set_context_thread = g_tguard.orig_nt_set_context_thread;
    g_tg_ro_anchor.s.orig.orig_nt_terminate_process = g_tguard.orig_nt_terminate_process;
    g_tg_ro_anchor.s.orig.orig_nt_protect_vm = g_tguard.orig_nt_protect_vm;
    g_tg_ro_anchor.s.orig.orig_nt_write_vm = g_tguard.orig_nt_write_vm;
    g_tg_ro_anchor.s.orig.orig_nt_free_vm = g_tguard.orig_nt_free_vm;
    g_tg_ro_anchor.s.orig.orig_nt_open_section = g_tguard.orig_nt_open_section;
    g_tg_ro_anchor.s.orig.orig_nt_unmap_view = g_tguard.orig_nt_unmap_view;
    g_tg_ro_anchor.s.orig.orig_nt_open_process = g_tguard.orig_nt_open_process;
    g_tg_ro_anchor.s.orig.orig_nt_queue_apc = g_tguard.orig_nt_queue_apc;
    g_tg_ro_anchor.s.orig.orig_nt_queue_apc_ex = g_tguard.orig_nt_queue_apc_ex;
    g_tg_ro_anchor.s.orig.orig_nt_queue_apc_ex2 = g_tguard.orig_nt_queue_apc_ex2;
    g_tg_ro_anchor.s.orig.orig_nt_duplicate_object = g_tguard.orig_nt_duplicate_object;
    g_tg_ro_anchor.s.orig.orig_nt_create_thread_ex = g_tguard.orig_nt_create_thread_ex;
    g_tg_ro_anchor.s.orig.orig_nt_assign_proc_job = g_tguard.orig_nt_assign_proc_job;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_job = g_tguard.orig_nt_set_info_job;
    g_tg_ro_anchor.s.orig.orig_nt_terminate_job = g_tguard.orig_nt_terminate_job;
    g_tg_ro_anchor.s.orig.orig_rtl_add_veh = g_tguard.orig_rtl_add_veh;
    g_tg_ro_anchor.s.orig.orig_rtl_remove_veh = g_tguard.orig_rtl_remove_veh;
    g_tg_ro_anchor.s.orig.orig_rtl_add_vch = g_tguard.orig_rtl_add_vch;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_thread = g_tguard.orig_nt_set_info_thread;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_process = g_tguard.orig_nt_set_info_process;
    g_tg_ro_anchor.s.orig.orig_nt_continue = g_tguard.orig_nt_continue;
    g_tg_ro_anchor.s.orig.orig_nt_continue_ex = g_tguard.orig_nt_continue_ex;
    g_tg_ro_anchor.s.orig.orig_nt_open_file = g_tguard.orig_nt_open_file;
    g_tg_ro_anchor.s.orig.orig_nt_create_file = g_tguard.orig_nt_create_file;
    g_tg_ro_anchor.s.orig.orig_nt_create_user_process = g_tguard.orig_nt_create_user_process;
    g_tg_ro_anchor.s.orig.orig_nt_create_process_ex = g_tguard.orig_nt_create_process_ex;
    g_tg_ro_anchor.s.orig.orig_nt_create_process = g_tguard.orig_nt_create_process;
    g_tg_ro_anchor.s.orig.orig_kb_create_file_w = g_tguard.orig_kb_create_file_w;
    g_tg_ro_anchor.s.orig.orig_k32_create_file_w = g_tguard.orig_k32_create_file_w;
    g_tg_ro_anchor.s.orig.orig_kb_create_process_internal_w = g_tguard.orig_kb_create_process_internal_w;
    g_tg_ro_anchor.s.orig.orig_kb_create_process_w = g_tguard.orig_kb_create_process_w;
    g_tg_ro_anchor.s.orig.orig_kb_create_process_a = g_tguard.orig_kb_create_process_a;
    g_tg_ro_anchor.s.orig.orig_k32_create_process_w = g_tguard.orig_k32_create_process_w;
    g_tg_ro_anchor.s.orig.orig_k32_create_process_a = g_tguard.orig_k32_create_process_a;
    g_tg_ro_anchor.s.orig.orig_adv_cp_as_user_w = g_tguard.orig_adv_cp_as_user_w;
    g_tg_ro_anchor.s.orig.orig_adv_cp_as_user_a = g_tguard.orig_adv_cp_as_user_a;
    g_tg_ro_anchor.s.orig.orig_adv_cp_with_logon_w = g_tguard.orig_adv_cp_with_logon_w;
    g_tg_ro_anchor.s.orig.orig_adv_cp_with_token_w = g_tguard.orig_adv_cp_with_token_w;
    g_tg_ro_anchor.s.orig.orig_k32_exit_process = g_tguard.orig_k32_exit_process;
    g_tg_ro_anchor.s.orig.orig_kb_exit_process = g_tguard.orig_kb_exit_process;
    g_tg_ro_anchor.s.orig.orig_rtl_exit_user_process = g_tguard.orig_rtl_exit_user_process;
    g_tg_ro_anchor.s.orig.orig_raise_fail_fast = g_tguard.orig_raise_fail_fast;
    g_tg_ro_anchor.s.orig.orig_ucrt_exit = g_tguard.orig_ucrt_exit;
    g_tg_ro_anchor.s.orig.orig_ucrt_exit_fn = g_tguard.orig_ucrt_exit_fn;
    g_tg_ro_anchor.s.orig.orig_ucrt_Exit_fn = g_tguard.orig_ucrt_Exit_fn;
    g_tg_ro_anchor.s.orig.orig_ucrt_quick_exit = g_tguard.orig_ucrt_quick_exit;
    g_tg_ro_anchor.s.orig.orig_ucrt_abort = g_tguard.orig_ucrt_abort;
    g_tg_ro_anchor.s.orig.orig_msvcrt_exit = g_tguard.orig_msvcrt_exit;
    g_tg_ro_anchor.s.orig.orig_msvcrt_exit_fn = g_tguard.orig_msvcrt_exit_fn;
    g_tg_ro_anchor.s.orig.orig_msvcrt_abort = g_tguard.orig_msvcrt_abort;
    g_tg_ro_anchor.s.orig.orig_jvm_suspend_thread = g_tguard.orig_jvm_suspend_thread;
    g_tg_ro_anchor.s.orig.orig_jvm_stop_thread = g_tguard.orig_jvm_stop_thread;
    g_tg_ro_anchor.s.orig.orig_jvm_halt = g_tguard.orig_jvm_halt;
    g_tg_ro_anchor.s.orig.orig_jvm_exit = g_tguard.orig_jvm_exit;
    g_tg_ro_anchor.s.orig.orig_ldr_load_dll = g_tguard.orig_ldr_load_dll;
    g_tg_ro_anchor.s.orig.orig_ldr_get_dll_handle = g_tguard.orig_ldr_get_dll_handle;
    g_tg_ro_anchor.s.orig.orig_ldr_get_dll_handle_ex = g_tguard.orig_ldr_get_dll_handle_ex;
    g_tg_ro_anchor.s.orig.orig_set_dll_dir_w = g_tguard.orig_set_dll_dir_w;
    g_tg_ro_anchor.s.orig.orig_set_dll_dir_a = g_tguard.orig_set_dll_dir_a;
    g_tg_ro_anchor.s.orig.orig_add_dll_dir = g_tguard.orig_add_dll_dir;
    g_tg_ro_anchor.s.orig.orig_set_default_dll_dirs = g_tguard.orig_set_default_dll_dirs;
    g_tg_ro_anchor.s.orig.orig_nt_create_section = g_tguard.orig_nt_create_section;
    g_tg_ro_anchor.s.orig.orig_nt_create_section_ex = g_tguard.orig_nt_create_section_ex;
    g_tg_ro_anchor.s.orig.orig_nt_map_view = g_tguard.orig_nt_map_view;
    g_tg_ro_anchor.s.orig.orig_nt_map_view_ex = g_tguard.orig_nt_map_view_ex;
    g_tg_ro_anchor.s.orig.orig_nt_alloc_vm = g_tguard.orig_nt_alloc_vm;
    g_tg_ro_anchor.s.orig.orig_nt_alloc_vm_ex = g_tguard.orig_nt_alloc_vm_ex;
    g_tg_ro_anchor.s.orig.orig_nt_unmap_view_ex = g_tguard.orig_nt_unmap_view_ex;
    g_tg_ro_anchor.s.orig.orig_nt_read_vm = g_tguard.orig_nt_read_vm;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_vm = g_tguard.orig_nt_set_info_vm;
    g_tg_ro_anchor.s.orig.orig_nt_create_thread = g_tguard.orig_nt_create_thread;
    g_tg_ro_anchor.s.orig.orig_nt_alert_thread = g_tguard.orig_nt_alert_thread;
    g_tg_ro_anchor.s.orig.orig_nt_create_job = g_tguard.orig_nt_create_job;
    g_tg_ro_anchor.s.orig.orig_nt_raise_exception = g_tguard.orig_nt_raise_exception;
    g_tg_ro_anchor.s.orig.orig_nt_raise_hard_error = g_tguard.orig_nt_raise_hard_error;
    g_tg_ro_anchor.s.orig.orig_nt_create_debug_obj = g_tguard.orig_nt_create_debug_obj;
    g_tg_ro_anchor.s.orig.orig_nt_debug_active_proc = g_tguard.orig_nt_debug_active_proc;
    g_tg_ro_anchor.s.orig.orig_rtl_create_proc_params_ex = g_tguard.orig_rtl_create_proc_params_ex;
    g_tg_ro_anchor.s.orig.orig_rtl_report_fatal_failure = g_tguard.orig_rtl_report_fatal_failure;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_file = g_tguard.orig_nt_set_info_file;
    g_tg_ro_anchor.s.orig.orig_nt_delete_file = g_tguard.orig_nt_delete_file;
    g_tg_ro_anchor.s.orig.orig_terminate_process = g_tguard.orig_terminate_process;
    g_tg_ro_anchor.s.orig.orig_fatal_exit = g_tguard.orig_fatal_exit;
    g_tg_ro_anchor.s.orig.orig_unhandled_ex_filter = g_tguard.orig_unhandled_ex_filter;
    g_tg_ro_anchor.s.orig.orig_suspend_thread = g_tguard.orig_suspend_thread;
    g_tg_ro_anchor.s.orig.orig_terminate_thread = g_tguard.orig_terminate_thread;
    g_tg_ro_anchor.s.orig.orig_win_exec = g_tguard.orig_win_exec;
    g_tg_ro_anchor.s.orig.orig_end_task = g_tguard.orig_end_task;
    g_tg_ro_anchor.s.orig.orig_post_quit_msg = g_tguard.orig_post_quit_msg;
    g_tg_ro_anchor.s.orig.orig_destroy_window = g_tguard.orig_destroy_window;
    g_tg_ro_anchor.s.orig.orig_send_msg_w = g_tguard.orig_send_msg_w;
    g_tg_ro_anchor.s.orig.orig_send_msg_a = g_tguard.orig_send_msg_a;
    g_tg_ro_anchor.s.orig.orig_post_msg_w = g_tguard.orig_post_msg_w;
    g_tg_ro_anchor.s.orig.orig_post_msg_a = g_tguard.orig_post_msg_a;
    g_tg_ro_anchor.s.orig.orig_post_thread_msg_w = g_tguard.orig_post_thread_msg_w;
    g_tg_ro_anchor.s.orig.orig_post_thread_msg_a = g_tguard.orig_post_thread_msg_a;
    g_tg_ro_anchor.s.orig.orig_send_notify_msg_w = g_tguard.orig_send_notify_msg_w;
    g_tg_ro_anchor.s.orig.orig_send_notify_msg_a = g_tguard.orig_send_notify_msg_a;
    g_tg_ro_anchor.s.orig.orig_send_msg_timeout_w = g_tguard.orig_send_msg_timeout_w;
    g_tg_ro_anchor.s.orig.orig_send_msg_timeout_a = g_tguard.orig_send_msg_timeout_a;
    g_tg_ro_anchor.s.orig.orig_send_msg_callback_w = g_tguard.orig_send_msg_callback_w;
    g_tg_ro_anchor.s.orig.orig_send_msg_callback_a = g_tguard.orig_send_msg_callback_a;
    g_tg_ro_anchor.s.orig.orig_show_window = g_tguard.orig_show_window;
    g_tg_ro_anchor.s.orig.orig_ucrt_invoke_watson = g_tguard.orig_ucrt_invoke_watson;
    g_tg_ro_anchor.s.orig.orig_msvcrt_invoke_watson = g_tguard.orig_msvcrt_invoke_watson;
    g_tg_ro_anchor.s.orig.orig_kb_get_proc_address = g_tguard.orig_kb_get_proc_address;
    g_tg_ro_anchor.s.orig.orig_k32_get_proc_address = g_tguard.orig_k32_get_proc_address;
    g_tg_ro_anchor.s.orig.orig_ldr_get_proc_addr_caller = g_tguard.orig_ldr_get_proc_addr_caller;
    g_tg_ro_anchor.s.orig.orig_ldr_get_proc_addr = g_tguard.orig_ldr_get_proc_addr;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_work = g_tguard.orig_tp_alloc_work;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_timer = g_tguard.orig_tp_alloc_timer;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_wait = g_tguard.orig_tp_alloc_wait;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_io = g_tguard.orig_tp_alloc_io;
    g_tg_ro_anchor.s.orig.orig_rtl_queue_work_item = g_tguard.orig_rtl_queue_work_item;
    g_tg_ro_anchor.s.orig.orig_kb_virtual_alloc2 = g_tguard.orig_kb_virtual_alloc2;
    g_tg_ro_anchor.s.orig.orig_kb_map_view_ex = g_tguard.orig_kb_map_view_ex;
    g_tg_ro_anchor.s.orig.orig_kb_heap_create = g_tguard.orig_kb_heap_create;
    g_tg_ro_anchor.s.orig.orig_rtl_create_heap = g_tguard.orig_rtl_create_heap;
    g_tg_ro_anchor.s.orig.orig_u32_create_window_w = g_tguard.orig_u32_create_window_w;
    g_tg_ro_anchor.s.orig.orig_u32_create_window_a = g_tguard.orig_u32_create_window_a;
    g_tg_ro_anchor.s.orig.orig_u32_set_parent = g_tguard.orig_u32_set_parent;
    g_tg_ro_anchor.s.orig.orig_u32_set_window_long_ptr_w = g_tguard.orig_u32_set_window_long_ptr_w;
    g_tg_ro_anchor.s.orig.orig_u32_set_window_long_ptr_a = g_tguard.orig_u32_set_window_long_ptr_a;
    g_tg_ro_anchor.s.orig.orig_ucrt_terminate = g_tguard.orig_ucrt_terminate;
    g_tg_ro_anchor.s.orig.orig_vcr_std_terminate = g_tguard.orig_vcr_std_terminate;
    g_tg_ro_anchor.s.orig.orig_shell_exec_w = g_tguard.orig_shell_exec_w;
    g_tg_ro_anchor.s.orig.orig_shell_exec_a = g_tguard.orig_shell_exec_a;
    g_tg_ro_anchor.s.orig.orig_shell_exec_ex_w = g_tguard.orig_shell_exec_ex_w;
    g_tg_ro_anchor.s.orig.orig_shell_exec_ex_a = g_tguard.orig_shell_exec_ex_a;
    g_tg_ro_anchor.s.orig.orig_create_timer_queue_timer = g_tguard.orig_create_timer_queue_timer;
    g_tg_ro_anchor.s.orig.orig_nt_open_thread = g_tguard.orig_nt_open_thread;
    g_tg_ro_anchor.s.orig.orig_nt_get_context_thread = g_tguard.orig_nt_get_context_thread;
    g_tg_ro_anchor.s.orig.orig_nt_create_proc_state_chg = g_tguard.orig_nt_create_proc_state_chg;
    g_tg_ro_anchor.s.orig.orig_nt_change_proc_state = g_tguard.orig_nt_change_proc_state;
    g_tg_ro_anchor.s.orig.orig_nt_create_thr_state_chg = g_tguard.orig_nt_create_thr_state_chg;
    g_tg_ro_anchor.s.orig.orig_nt_change_thr_state = g_tguard.orig_nt_change_thr_state;
    g_tg_ro_anchor.s.orig.orig_rtl_create_user_thread = g_tguard.orig_rtl_create_user_thread;
    g_tg_ro_anchor.s.orig.orig_nt_alert_resume_thread = g_tguard.orig_nt_alert_resume_thread;
    g_tg_ro_anchor.s.orig.orig_nt_alert_thread_by_tid = g_tguard.orig_nt_alert_thread_by_tid;
    g_tg_ro_anchor.s.orig.orig_nt_test_alert = g_tguard.orig_nt_test_alert;
    g_tg_ro_anchor.s.orig.orig_nt_impersonate_thread = g_tguard.orig_nt_impersonate_thread;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_token = g_tguard.orig_nt_set_info_token;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_object = g_tguard.orig_nt_set_info_object;
    g_tg_ro_anchor.s.orig.orig_nt_set_security_object = g_tguard.orig_nt_set_security_object;
    g_tg_ro_anchor.s.orig.orig_nt_device_ioctl = g_tguard.orig_nt_device_ioctl;
    g_tg_ro_anchor.s.orig.orig_nt_fs_ctrl_file = g_tguard.orig_nt_fs_ctrl_file;
    g_tg_ro_anchor.s.orig.orig_nt_load_driver = g_tguard.orig_nt_load_driver;
    g_tg_ro_anchor.s.orig.orig_nt_unload_driver = g_tguard.orig_nt_unload_driver;
    g_tg_ro_anchor.s.orig.orig_nt_sys_debug_ctrl = g_tguard.orig_nt_sys_debug_ctrl;
    g_tg_ro_anchor.s.orig.orig_nt_set_sys_info = g_tguard.orig_nt_set_sys_info;
    g_tg_ro_anchor.s.orig.orig_nt_shutdown_sys = g_tguard.orig_nt_shutdown_sys;
    g_tg_ro_anchor.s.orig.orig_nt_flush_icache = g_tguard.orig_nt_flush_icache;
    g_tg_ro_anchor.s.orig.orig_nt_alloc_phys_pages = g_tguard.orig_nt_alloc_phys_pages;
    g_tg_ro_anchor.s.orig.orig_nt_map_phys_pages = g_tguard.orig_nt_map_phys_pages;
    g_tg_ro_anchor.s.orig.orig_nt_map_phys_scatter = g_tguard.orig_nt_map_phys_scatter;
    g_tg_ro_anchor.s.orig.orig_nt_extend_section = g_tguard.orig_nt_extend_section;
    g_tg_ro_anchor.s.orig.orig_nt_create_enclave = g_tguard.orig_nt_create_enclave;
    g_tg_ro_anchor.s.orig.orig_nt_load_enclave_data = g_tguard.orig_nt_load_enclave_data;
    g_tg_ro_anchor.s.orig.orig_nt_init_enclave = g_tguard.orig_nt_init_enclave;
    g_tg_ro_anchor.s.orig.orig_nt_write_file = g_tguard.orig_nt_write_file;
    g_tg_ro_anchor.s.orig.orig_rtl_restore_context = g_tguard.orig_rtl_restore_context;
    g_tg_ro_anchor.s.orig.orig_ldr_unload_dll = g_tguard.orig_ldr_unload_dll;
    g_tg_ro_anchor.s.orig.orig_ldr_add_dll_dir = g_tguard.orig_ldr_add_dll_dir;
    g_tg_ro_anchor.s.orig.orig_ldr_set_dll_dir = g_tguard.orig_ldr_set_dll_dir;
    g_tg_ro_anchor.s.orig.orig_ldr_set_default_dll_dirs = g_tguard.orig_ldr_set_default_dll_dirs;
    g_tg_ro_anchor.s.orig.orig_ldr_reg_dll_notif = g_tguard.orig_ldr_reg_dll_notif;
    g_tg_ro_anchor.s.orig.orig_rtl_create_user_proc = g_tguard.orig_rtl_create_user_proc;
    g_tg_ro_anchor.s.orig.orig_rtl_create_user_proc_ex = g_tguard.orig_rtl_create_user_proc_ex;
    g_tg_ro_anchor.s.orig.orig_rtl_add_func_table = g_tguard.orig_rtl_add_func_table;
    g_tg_ro_anchor.s.orig.orig_rtl_install_func_table_cb = g_tguard.orig_rtl_install_func_table_cb;
    g_tg_ro_anchor.s.orig.orig_rtl_delete_func_table = g_tguard.orig_rtl_delete_func_table;
    g_tg_ro_anchor.s.orig.orig_nt_debug_continue = g_tguard.orig_nt_debug_continue;
    g_tg_ro_anchor.s.orig.orig_nt_remove_proc_debug = g_tguard.orig_nt_remove_proc_debug;
    g_tg_ro_anchor.s.orig.orig_nt_set_info_debug_obj = g_tguard.orig_nt_set_info_debug_obj;
    g_tg_ro_anchor.s.orig.orig_nt_wait_debug_event = g_tguard.orig_nt_wait_debug_event;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_alpc = g_tguard.orig_tp_alloc_alpc;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_alpc_ex = g_tguard.orig_tp_alloc_alpc_ex;
    g_tg_ro_anchor.s.orig.orig_tp_alloc_job_notif = g_tguard.orig_tp_alloc_job_notif;
    g_tg_ro_anchor.s.orig.orig_tp_simple_try_post = g_tguard.orig_tp_simple_try_post;
    g_tg_ro_anchor.s.orig.orig_rtl_register_wait = g_tguard.orig_rtl_register_wait;
    g_tg_ro_anchor.s.orig.orig_rtl_create_timer = g_tguard.orig_rtl_create_timer;
    g_tg_ro_anchor.s.orig.orig_rtl_create_timer_queue = g_tguard.orig_rtl_create_timer_queue;
    g_tg_ro_anchor.s.orig.orig_nt_create_timer = g_tguard.orig_nt_create_timer;
    g_tg_ro_anchor.s.orig.orig_nt_create_timer2 = g_tguard.orig_nt_create_timer2;
    g_tg_ro_anchor.s.orig.orig_nt_set_timer = g_tguard.orig_nt_set_timer;
    g_tg_ro_anchor.s.orig.orig_nt_set_timer_ex = g_tguard.orig_nt_set_timer_ex;
    g_tg_ro_anchor.s.orig.orig_nt_create_tx = g_tguard.orig_nt_create_tx;
    g_tg_ro_anchor.s.orig.orig_nt_rollback_tx = g_tguard.orig_nt_rollback_tx;
    g_tg_ro_anchor.s.orig.orig_nt_adjust_priv_token = g_tguard.orig_nt_adjust_priv_token;
    g_tg_ro_anchor.s.orig.orig_nt_open_proc_token = g_tguard.orig_nt_open_proc_token;
    g_tg_ro_anchor.s.orig.orig_nt_open_proc_token_ex = g_tguard.orig_nt_open_proc_token_ex;
    g_tg_ro_anchor.s.orig.orig_nt_set_value_key = g_tguard.orig_nt_set_value_key;
    g_tg_ro_anchor.s.orig.orig_nt_create_key = g_tguard.orig_nt_create_key;
    g_tg_ro_anchor.s.orig.orig_nt_delete_key = g_tguard.orig_nt_delete_key;
    g_tg_ro_anchor.s.orig.orig_nt_resume_process = g_tguard.orig_nt_resume_process;
    g_tg_ro_anchor.s.orig.orig_rtl_adjust_privilege = g_tguard.orig_rtl_adjust_privilege;
    if (g_tguard.mod_self) g_tg_ro_anchor.s.mod_self = g_tguard.mod_self;
    if (g_tguard.mod_exe) g_tg_ro_anchor.s.mod_exe = g_tguard.mod_exe;
    if (g_tguard.mod_jvm) g_tg_ro_anchor.s.mod_jvm = g_tguard.mod_jvm;
    if (g_tguard.mod_java) g_tg_ro_anchor.s.mod_java = g_tguard.mod_java;
    if (g_tguard.mod_instrument) g_tg_ro_anchor.s.mod_instrument = g_tguard.mod_instrument;
    if (g_tguard.mod_ntdll) g_tg_ro_anchor.s.mod_ntdll = g_tguard.mod_ntdll;
    if (g_tguard.mod_kernel32) g_tg_ro_anchor.s.mod_kernel32 = g_tguard.mod_kernel32;
    if (g_tguard.mod_kernelbase) g_tg_ro_anchor.s.mod_kernelbase = g_tguard.mod_kernelbase;
    if (g_tguard.mod_ucrtbase) g_tg_ro_anchor.s.mod_ucrtbase = g_tguard.mod_ucrtbase;
    if (g_tguard.mod_msvcrt) g_tg_ro_anchor.s.mod_msvcrt = g_tguard.mod_msvcrt;
    if (g_tguard.self_base >= 0x10000ULL && g_tguard.self_size > 0) {
        g_tg_ro_anchor.s.self_base = g_tguard.self_base;
        g_tg_ro_anchor.s.self_size = g_tguard.self_size;
    }
    if (g_tguard.priv_ssn_slab) {
        g_tg_ro_anchor.s.priv_ssn_slab_base = (uintptr_t)g_tguard.priv_ssn_slab;
        g_tg_ro_anchor.s.priv_ssn_slab_size = 16384u;
    }
    lt_ro_anchor_end_write();
}

static void lt_install_thread_guard(void) {
    if (InterlockedCompareExchange(&g_tguard.installed, 1, 0) != 0) {
        lt_protect_tid(GetCurrentThreadId());
        return;
    }

    lt_reap_old_kanade_jvm();
    lt_protect_tid(GetCurrentThreadId());

    lt_vm_init_ssns();
    {
        size_t ssnSz = 0;
        const void *ssnPage = lt_vm_get_ssn_page(&ssnSz);
        if (ssnPage && ssnSz > 0) {
            lt_register_protected_range((uintptr_t)ssnPage, ssnSz, PAGE_READONLY);
        }
    }

    lt_tls_ensure_slot_p1((volatile LONG *)&g_tguard.tls_in_self_spawn);
    g_tguard.mod_exe = GetModuleHandleW(NULL);
    GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)(uintptr_t)&lt_install_thread_guard, &g_tguard.mod_self);
    g_tguard.mod_jvm = GetModuleHandleA("jvm.dll");
    g_tguard.mod_java = GetModuleHandleA("java.dll");
    g_tguard.mod_instrument = NULL;
    g_tguard.mod_ntdll = GetModuleHandleA("ntdll.dll");
    g_tguard.mod_kernel32 = GetModuleHandleA("kernel32.dll");
    g_tguard.mod_kernelbase = GetModuleHandleA("kernelbase.dll");
    g_tguard.mod_ucrtbase = GetModuleHandleA("ucrtbase.dll");
    g_tguard.mod_msvcrt = GetModuleHandleA("msvcrt.dll");
    g_tguard.mod_user32 = GetModuleHandleA("user32.dll");
    g_tguard.mod_win32u = GetModuleHandleA("win32u.dll");
    {
        DWORD sLen = GetSystemDirectoryW(g_tguard.win_sys_dir, 500);
        if (sLen > 0 && sLen < 500) {
            if (g_tguard.win_sys_dir[sLen - 1] != L'\\') g_tguard.win_sys_dir[sLen++] = L'\\';
            g_tguard.win_sys_dir[sLen] = L'\0';
            g_tguard.win_sys_dir_len = (size_t)sLen;
        }
        if (g_tguard.mod_java) {
            DWORD jLen = GetModuleFileNameW(g_tguard.mod_java, g_tguard.jdk_bin_dir, 500);
            if (jLen > 0 && jLen < 500) {
                while (jLen > 0 && g_tguard.jdk_bin_dir[jLen - 1] != L'\\' && g_tguard.jdk_bin_dir[jLen - 1] != L'/') {
                    jLen--;
                }
                g_tguard.jdk_bin_dir[jLen] = L'\0';
                g_tguard.jdk_bin_dir_len = (size_t)jLen;
            }
        } else if (g_tguard.mod_jvm) {

            DWORD jLen = GetModuleFileNameW(g_tguard.mod_jvm, g_tguard.jdk_bin_dir, 500);
            if (jLen > 0 && jLen < 500) {
                while (jLen > 0 && g_tguard.jdk_bin_dir[jLen - 1] != L'\\' && g_tguard.jdk_bin_dir[jLen - 1] != L'/') {
                    jLen--;
                }
                if (jLen > 1) {
                    jLen--;
                    while (jLen > 0 && g_tguard.jdk_bin_dir[jLen - 1] != L'\\' && g_tguard.jdk_bin_dir[jLen - 1] != L'/') {
                        jLen--;
                    }
                }
                g_tguard.jdk_bin_dir[jLen] = L'\0';
                g_tguard.jdk_bin_dir_len = (size_t)jLen;
            }
        }
    }



    if (g_tguard.self_base < 0x10000ULL || g_tguard.self_size < 0x1000u) {
        MEMORY_BASIC_INFORMATION smbi;
        memset(&smbi, 0, sizeof(smbi));
        if (lt_vm_query((LPCVOID)(uintptr_t)&lt_install_thread_guard, &smbi, sizeof(smbi))
                && smbi.AllocationBase != NULL) {
            uintptr_t ab = (uintptr_t)smbi.AllocationBase;
            if (lt_tguard_readable((const void *)ab, sizeof(IMAGE_DOS_HEADER))) {
                const IMAGE_DOS_HEADER *sdos = (const IMAGE_DOS_HEADER *)ab;
                if (sdos->e_magic == IMAGE_DOS_SIGNATURE && sdos->e_lfanew > 0 && sdos->e_lfanew < 0x1000) {
                    const IMAGE_NT_HEADERS64 *snt = (const IMAGE_NT_HEADERS64 *)(ab + (size_t)sdos->e_lfanew);
                    if (lt_tguard_readable(snt, sizeof(*snt)) && snt->Signature == IMAGE_NT_SIGNATURE
                            && snt->OptionalHeader.SizeOfImage >= 0x1000u) {
                        g_tguard.self_base = ab;
                        g_tguard.self_size = (size_t)snt->OptionalHeader.SizeOfImage;
                    }
                }
            }
        }
    }

    lt_tguard_seal_module_handles();


    {
        static volatile LONG s_pdata_reg = 0;
        uintptr_t sb = g_tguard.self_base ? g_tguard.self_base : g_tg_ro_anchor.s.self_base;
        size_t ssz = g_tguard.self_size ? g_tguard.self_size : g_tg_ro_anchor.s.self_size;
        if (sb >= 0x10000ULL && ssz >= 0x1000u && InterlockedCompareExchange(&s_pdata_reg, 1, 0) == 0) {
            if (lt_tguard_readable((const void *)sb, sizeof(IMAGE_DOS_HEADER))) {
                const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)sb;
                if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000) {
                    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(sb + (size_t)dos->e_lfanew);
                    if (lt_tguard_readable(nt, sizeof(*nt)) && nt->Signature == IMAGE_NT_SIGNATURE) {
                        DWORD pdRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress;
                        DWORD pdSz = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;
                        if (pdRva && pdSz >= sizeof(RUNTIME_FUNCTION) && (size_t)pdRva + (size_t)pdSz <= ssz) {
                            DWORD pdCnt = (DWORD)(pdSz / sizeof(RUNTIME_FUNCTION));
                            lt_tguard_seal_self_pdata(pdRva, pdCnt);
                            if (InterlockedCompareExchange(&g_agent_loaded_via_agentpath, 0, 0) == 0) {
                                RtlAddFunctionTable((PRUNTIME_FUNCTION)(sb + (size_t)pdRva), pdCnt, (DWORD64)sb);
                            }
                        }
                    }
                }
            }
        }
    }

    lt_scrub_prehooked_ntdll_exports(g_tguard.mod_ntdll);
    ks_sync_ro_bounds_from_tguard(
            g_tguard.self_base ? g_tguard.self_base : g_tg_ro_anchor.s.self_base,
            g_tguard.self_size ? g_tguard.self_size : g_tg_ro_anchor.s.self_size,
            g_tguard.mod_ntdll, g_tguard.mod_kernel32, g_tguard.mod_kernelbase, g_tguard.mod_jvm);

    lt_apply_process_mitigations();
    lt_build_frozen_dll_snapshot(NULL, g_tguard.jdk_bin_dir, NULL);
    ks_refresh_trusted_pe_from_peb();
    lt_enter_own();

    if (g_tguard.mod_ntdll) {
        void *pSusp = lt_pe_get_export(g_tguard.mod_ntdll, "NtSuspendThread");
        void *pRes  = lt_pe_get_export(g_tguard.mod_ntdll, "NtResumeThread");
        void *pSuspP = lt_pe_get_export(g_tguard.mod_ntdll, "NtSuspendProcess");
        void *pTermT = lt_pe_get_export(g_tguard.mod_ntdll, "NtTerminateThread");
        void *pSetCtx = lt_pe_get_export(g_tguard.mod_ntdll, "NtSetContextThread");
        void *pTermP = lt_pe_get_export(g_tguard.mod_ntdll, "NtTerminateProcess");
        void *pRtlExit = lt_pe_get_export(g_tguard.mod_ntdll, "RtlExitUserProcess");
        void *pProtVm = lt_pe_get_export(g_tguard.mod_ntdll, "NtProtectVirtualMemory");
        void *pWriteVm = lt_pe_get_export(g_tguard.mod_ntdll, "NtWriteVirtualMemory");
        void *pFreeVm = lt_pe_get_export(g_tguard.mod_ntdll, "NtFreeVirtualMemory");
        void *pOpenSec = lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenSection");
        void *pUnmapSec = lt_pe_get_export(g_tguard.mod_ntdll, "NtUnmapViewOfSection");
        void *pOpenProc = lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenProcess");
        void *pDupObj = lt_pe_get_export(g_tguard.mod_ntdll, "NtDuplicateObject");
        void *pCreThrEx = lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateThreadEx");
        void *pAssignJob = lt_pe_get_export(g_tguard.mod_ntdll, "NtAssignProcessToJobObject");
        void *pSetInfoJob = lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationJobObject");
        void *pQueueApc = lt_pe_get_export(g_tguard.mod_ntdll, "NtQueueApcThread");
        void *pQueueApcEx = lt_pe_get_export(g_tguard.mod_ntdll, "NtQueueApcThreadEx");
        void *pQueueApcEx2 = lt_pe_get_export(g_tguard.mod_ntdll, "NtQueueApcThreadEx2");
        void *pTermJob = lt_pe_get_export(g_tguard.mod_ntdll, "NtTerminateJobObject");
        void *pAddVeh = lt_pe_get_export(g_tguard.mod_ntdll, "RtlAddVectoredExceptionHandler");
        void *pRemVeh = lt_pe_get_export(g_tguard.mod_ntdll, "RtlRemoveVectoredExceptionHandler");
        void *pAddVch = lt_pe_get_export(g_tguard.mod_ntdll, "RtlAddVectoredContinueHandler");
        void *pSetInfoT = lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationThread");
        void *pSetInfoP = lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationProcess");
        void *pCont = lt_pe_get_export(g_tguard.mod_ntdll, "NtContinue");
        void *pContEx = lt_pe_get_export(g_tguard.mod_ntdll, "NtContinueEx");
        void *pOpenF = lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenFile");
        void *pCreateF = lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateFile");
        void *pCreateP = lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateUserProcess");
        void *pCreatePEx = lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateProcessEx");
        void *pCreatePLeg = lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateProcess");
        g_tguard.fn_nt_resume_thread = (pfn_NtResumeThread)pRes;

        if (lt_tguard_hook_one(pSusp, (void *)lt_hook_nt_suspend_thread, (void **)&g_tguard.orig_nt_suspend_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pSuspP, (void *)lt_hook_nt_suspend_process, (void **)&g_tguard.orig_nt_suspend_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pTermT, (void *)lt_hook_nt_terminate_thread, (void **)&g_tguard.orig_nt_terminate_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pSetCtx, (void *)lt_hook_nt_set_context_thread, (void **)&g_tguard.orig_nt_set_context_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pTermP, (void *)lt_hook_nt_terminate_process, (void **)&g_tguard.orig_nt_terminate_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pRtlExit, (void *)lt_hook_rtl_exit_user_process, (void **)&g_tguard.orig_rtl_exit_user_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pProtVm, (void *)lt_hook_nt_protect_virtual_memory, (void **)&g_tguard.orig_nt_protect_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pWriteVm, (void *)lt_hook_nt_write_virtual_memory, (void **)&g_tguard.orig_nt_write_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pFreeVm, (void *)lt_hook_nt_free_virtual_memory, (void **)&g_tguard.orig_nt_free_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pOpenSec, (void *)lt_hook_nt_open_section, (void **)&g_tguard.orig_nt_open_section)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pUnmapSec, (void *)lt_hook_nt_unmap_view_of_section, (void **)&g_tguard.orig_nt_unmap_view)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pOpenProc, (void *)lt_hook_nt_open_process, (void **)&g_tguard.orig_nt_open_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pDupObj, (void *)lt_hook_nt_duplicate_object, (void **)&g_tguard.orig_nt_duplicate_object)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCreThrEx, (void *)lt_hook_nt_create_thread_ex, (void **)&g_tguard.orig_nt_create_thread_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pAssignJob, (void *)lt_hook_nt_assign_process_to_job_object, (void **)&g_tguard.orig_nt_assign_proc_job)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pSetInfoJob, (void *)lt_hook_nt_set_information_job_object, (void **)&g_tguard.orig_nt_set_info_job)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pQueueApc, (void *)lt_hook_nt_queue_apc_thread, (void **)&g_tguard.orig_nt_queue_apc)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pQueueApcEx, (void *)lt_hook_nt_queue_apc_thread_ex, (void **)&g_tguard.orig_nt_queue_apc_ex)) g_tguard.hooked_ntdll++;
        if (pQueueApcEx2 && pQueueApcEx2 != pQueueApcEx && lt_tguard_hook_one(pQueueApcEx2, (void *)lt_hook_nt_queue_apc_thread_ex2, (void **)&g_tguard.orig_nt_queue_apc_ex2)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pTermJob, (void *)lt_hook_nt_terminate_job_object, (void **)&g_tguard.orig_nt_terminate_job)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pAddVeh, (void *)lt_hook_rtl_add_veh, (void **)&g_tguard.orig_rtl_add_veh)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pRemVeh, (void *)lt_hook_rtl_remove_veh, (void **)&g_tguard.orig_rtl_remove_veh)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pAddVch, (void *)lt_hook_rtl_add_vch, (void **)&g_tguard.orig_rtl_add_vch)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pSetInfoT, (void *)lt_hook_nt_set_information_thread, (void **)&g_tguard.orig_nt_set_info_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pSetInfoP, (void *)lt_hook_nt_set_information_process, (void **)&g_tguard.orig_nt_set_info_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCont, (void *)lt_hook_nt_continue, (void **)&g_tguard.orig_nt_continue)) g_tguard.hooked_ntdll++;
        if (pContEx && pContEx != pCont && lt_tguard_hook_one(pContEx, (void *)lt_hook_nt_continue_ex, (void **)&g_tguard.orig_nt_continue_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pOpenF, (void *)lt_hook_nt_open_file, (void **)&g_tguard.orig_nt_open_file)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCreateF, (void *)lt_hook_nt_create_file, (void **)&g_tguard.orig_nt_create_file)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCreateP, (void *)lt_hook_nt_create_user_process, (void **)&g_tguard.orig_nt_create_user_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCreatePEx, (void *)lt_hook_nt_create_process_ex, (void **)&g_tguard.orig_nt_create_process_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pCreatePLeg, (void *)lt_hook_nt_create_process, (void **)&g_tguard.orig_nt_create_process)) g_tguard.hooked_ntdll++;


        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrLoadDll"), (void *)lt_hook_ldr_load_dll, (void **)&g_tguard.orig_ldr_load_dll)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrGetDllHandle"), (void *)lt_hook_ldr_get_dll_handle, (void **)&g_tguard.orig_ldr_get_dll_handle)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrGetDllHandleEx"), (void *)lt_hook_ldr_get_dll_handle_ex, (void **)&g_tguard.orig_ldr_get_dll_handle_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateSection"), (void *)lt_hook_nt_create_section, (void **)&g_tguard.orig_nt_create_section)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateSectionEx"), (void *)lt_hook_nt_create_section_ex, (void **)&g_tguard.orig_nt_create_section_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtMapViewOfSection"), (void *)lt_hook_nt_map_view_of_section, (void **)&g_tguard.orig_nt_map_view)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtMapViewOfSectionEx"), (void *)lt_hook_nt_map_view_of_section_ex, (void **)&g_tguard.orig_nt_map_view_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAllocateVirtualMemory"), (void *)lt_hook_nt_allocate_virtual_memory, (void **)&g_tguard.orig_nt_alloc_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAllocateVirtualMemoryEx"), (void *)lt_hook_nt_allocate_virtual_memory_ex, (void **)&g_tguard.orig_nt_alloc_vm_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtUnmapViewOfSectionEx"), (void *)lt_hook_nt_unmap_view_of_section_ex, (void **)&g_tguard.orig_nt_unmap_view_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtReadVirtualMemory"), (void *)lt_hook_nt_read_virtual_memory, (void **)&g_tguard.orig_nt_read_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationVirtualMemory"), (void *)lt_hook_nt_set_information_virtual_memory, (void **)&g_tguard.orig_nt_set_info_vm)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateThread"), (void *)lt_hook_nt_create_thread, (void **)&g_tguard.orig_nt_create_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAlertThread"), (void *)lt_hook_nt_alert_thread, (void **)&g_tguard.orig_nt_alert_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateJobObject"), (void *)lt_hook_nt_create_job_object, (void **)&g_tguard.orig_nt_create_job)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtRaiseException"), (void *)lt_hook_nt_raise_exception, (void **)&g_tguard.orig_nt_raise_exception)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtRaiseHardError"), (void *)lt_hook_nt_raise_hard_error, (void **)&g_tguard.orig_nt_raise_hard_error)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateDebugObject"), (void *)lt_hook_nt_create_debug_object, (void **)&g_tguard.orig_nt_create_debug_obj)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtDebugActiveProcess"), (void *)lt_hook_nt_debug_active_process, (void **)&g_tguard.orig_nt_debug_active_proc)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateProcessParametersEx"), (void *)lt_hook_rtl_create_process_params_ex, (void **)&g_tguard.orig_rtl_create_proc_params_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlReportFatalFailure"), (void *)lt_hook_rtl_report_fatal_failure, (void **)&g_tguard.orig_rtl_report_fatal_failure)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationFile"), (void *)lt_hook_nt_set_information_file, (void **)&g_tguard.orig_nt_set_info_file)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtDeleteFile"), (void *)lt_hook_nt_delete_file, (void **)&g_tguard.orig_nt_delete_file)) g_tguard.hooked_ntdll++;

        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocWork"), (void *)lt_hook_tp_alloc_work, (void **)&g_tguard.orig_tp_alloc_work)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocTimer"), (void *)lt_hook_tp_alloc_timer, (void **)&g_tguard.orig_tp_alloc_timer)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocWait"), (void *)lt_hook_tp_alloc_wait, (void **)&g_tguard.orig_tp_alloc_wait)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocIoCompletion"), (void *)lt_hook_tp_alloc_io, (void **)&g_tguard.orig_tp_alloc_io)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlQueueWorkItem"), (void *)lt_hook_rtl_queue_work_item, (void **)&g_tguard.orig_rtl_queue_work_item)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateHeap"), (void *)lt_hook_rtl_create_heap, (void **)&g_tguard.orig_rtl_create_heap)) g_tguard.hooked_ntdll++;


        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenThread"), (void *)lt_hook_nt_open_thread, (void **)&g_tguard.orig_nt_open_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtGetContextThread"), (void *)lt_hook_nt_get_context_thread, (void **)&g_tguard.orig_nt_get_context_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateProcessStateChange"), (void *)lt_hook_nt_create_proc_state_chg, (void **)&g_tguard.orig_nt_create_proc_state_chg)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtChangeProcessState"), (void *)lt_hook_nt_change_proc_state, (void **)&g_tguard.orig_nt_change_proc_state)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateThreadStateChange"), (void *)lt_hook_nt_create_thr_state_chg, (void **)&g_tguard.orig_nt_create_thr_state_chg)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtChangeThreadState"), (void *)lt_hook_nt_change_thr_state, (void **)&g_tguard.orig_nt_change_thr_state)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateUserThread"), (void *)lt_hook_rtl_create_user_thread, (void **)&g_tguard.orig_rtl_create_user_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAlertResumeThread"), (void *)lt_hook_nt_alert_resume_thread, (void **)&g_tguard.orig_nt_alert_resume_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAlertThreadByThreadId"), (void *)lt_hook_nt_alert_thread_by_tid, (void **)&g_tguard.orig_nt_alert_thread_by_tid)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtTestAlert"), (void *)lt_hook_nt_test_alert, (void **)&g_tguard.orig_nt_test_alert)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtImpersonateThread"), (void *)lt_hook_nt_impersonate_thread, (void **)&g_tguard.orig_nt_impersonate_thread)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationToken"), (void *)lt_hook_nt_set_info_token, (void **)&g_tguard.orig_nt_set_info_token)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationObject"), (void *)lt_hook_nt_set_info_object, (void **)&g_tguard.orig_nt_set_info_object)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetSecurityObject"), (void *)lt_hook_nt_set_security_object, (void **)&g_tguard.orig_nt_set_security_object)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtDeviceIoControlFile"), (void *)lt_hook_nt_device_ioctl, (void **)&g_tguard.orig_nt_device_ioctl)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtFsControlFile"), (void *)lt_hook_nt_fs_ctrl_file, (void **)&g_tguard.orig_nt_fs_ctrl_file)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtLoadDriver"), (void *)lt_hook_nt_load_driver, (void **)&g_tguard.orig_nt_load_driver)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtUnloadDriver"), (void *)lt_hook_nt_unload_driver, (void **)&g_tguard.orig_nt_unload_driver)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSystemDebugControl"), (void *)lt_hook_nt_sys_debug_ctrl, (void **)&g_tguard.orig_nt_sys_debug_ctrl)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetSystemInformation"), (void *)lt_hook_nt_set_sys_info, (void **)&g_tguard.orig_nt_set_sys_info)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtShutdownSystem"), (void *)lt_hook_nt_shutdown_sys, (void **)&g_tguard.orig_nt_shutdown_sys)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtFlushInstructionCache"), (void *)lt_hook_nt_flush_icache, (void **)&g_tguard.orig_nt_flush_icache)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAllocateUserPhysicalPages"), (void *)lt_hook_nt_alloc_phys_pages, (void **)&g_tguard.orig_nt_alloc_phys_pages)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtMapUserPhysicalPages"), (void *)lt_hook_nt_map_phys_pages, (void **)&g_tguard.orig_nt_map_phys_pages)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtMapUserPhysicalPagesScatter"), (void *)lt_hook_nt_map_phys_scatter, (void **)&g_tguard.orig_nt_map_phys_scatter)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtExtendSection"), (void *)lt_hook_nt_extend_section, (void **)&g_tguard.orig_nt_extend_section)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateEnclave"), (void *)lt_hook_nt_create_enclave, (void **)&g_tguard.orig_nt_create_enclave)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtLoadEnclaveData"), (void *)lt_hook_nt_load_enclave_data, (void **)&g_tguard.orig_nt_load_enclave_data)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtInitializeEnclave"), (void *)lt_hook_nt_init_enclave, (void **)&g_tguard.orig_nt_init_enclave)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtWriteFile"), (void *)lt_hook_nt_write_file, (void **)&g_tguard.orig_nt_write_file)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlRestoreContext"), (void *)lt_hook_rtl_restore_context, (void **)&g_tguard.orig_rtl_restore_context)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrUnloadDll"), (void *)lt_hook_ldr_unload_dll, (void **)&g_tguard.orig_ldr_unload_dll)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrAddDllDirectory"), (void *)lt_hook_ldr_add_dll_dir, (void **)&g_tguard.orig_ldr_add_dll_dir)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrSetDllDirectory"), (void *)lt_hook_ldr_set_dll_dir, (void **)&g_tguard.orig_ldr_set_dll_dir)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrSetDefaultDllDirectories"), (void *)lt_hook_ldr_set_default_dll_dirs, (void **)&g_tguard.orig_ldr_set_default_dll_dirs)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "LdrRegisterDllNotification"), (void *)lt_hook_ldr_reg_dll_notif, (void **)&g_tguard.orig_ldr_reg_dll_notif)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateUserProcess"), (void *)lt_hook_rtl_create_user_proc, (void **)&g_tguard.orig_rtl_create_user_proc)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateUserProcessEx"), (void *)lt_hook_rtl_create_user_proc_ex, (void **)&g_tguard.orig_rtl_create_user_proc_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlAddFunctionTable"), (void *)lt_hook_rtl_add_func_table, (void **)&g_tguard.orig_rtl_add_func_table)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlInstallFunctionTableCallback"), (void *)lt_hook_rtl_install_func_table_cb, (void **)&g_tguard.orig_rtl_install_func_table_cb)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlDeleteFunctionTable"), (void *)lt_hook_rtl_delete_func_table, (void **)&g_tguard.orig_rtl_delete_func_table)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtDebugContinue"), (void *)lt_hook_nt_debug_continue, (void **)&g_tguard.orig_nt_debug_continue)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtRemoveProcessDebug"), (void *)lt_hook_nt_remove_proc_debug, (void **)&g_tguard.orig_nt_remove_proc_debug)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetInformationDebugObject"), (void *)lt_hook_nt_set_info_debug_obj, (void **)&g_tguard.orig_nt_set_info_debug_obj)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtWaitForDebugEvent"), (void *)lt_hook_nt_wait_debug_event, (void **)&g_tguard.orig_nt_wait_debug_event)) g_tguard.hooked_ntdll++;
        {
            void *pAlpc = lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocAlpcCompletion");
            void *pAlpcEx = lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocAlpcCompletionEx");
            if (lt_tguard_hook_one(pAlpc, (void *)lt_hook_tp_alloc_alpc, (void **)&g_tguard.orig_tp_alloc_alpc)) g_tguard.hooked_ntdll++;
            if (pAlpcEx && pAlpcEx != pAlpc && lt_tguard_hook_one(pAlpcEx, (void *)lt_hook_tp_alloc_alpc_ex, (void **)&g_tguard.orig_tp_alloc_alpc_ex)) g_tguard.hooked_ntdll++;
        }
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpAllocJobNotification"), (void *)lt_hook_tp_alloc_job_notif, (void **)&g_tguard.orig_tp_alloc_job_notif)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "TpSimpleTryPost"), (void *)lt_hook_tp_simple_try_post, (void **)&g_tguard.orig_tp_simple_try_post)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlRegisterWait"), (void *)lt_hook_rtl_register_wait, (void **)&g_tguard.orig_rtl_register_wait)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateTimer"), (void *)lt_hook_rtl_create_timer, (void **)&g_tguard.orig_rtl_create_timer)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlCreateTimerQueue"), (void *)lt_hook_rtl_create_timer_queue, (void **)&g_tguard.orig_rtl_create_timer_queue)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateTimer"), (void *)lt_hook_nt_create_timer, (void **)&g_tguard.orig_nt_create_timer)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateTimer2"), (void *)lt_hook_nt_create_timer2, (void **)&g_tguard.orig_nt_create_timer2)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetTimer"), (void *)lt_hook_nt_set_timer, (void **)&g_tguard.orig_nt_set_timer)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetTimerEx"), (void *)lt_hook_nt_set_timer_ex, (void **)&g_tguard.orig_nt_set_timer_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateTransaction"), (void *)lt_hook_nt_create_tx, (void **)&g_tguard.orig_nt_create_tx)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtRollbackTransaction"), (void *)lt_hook_nt_rollback_tx, (void **)&g_tguard.orig_nt_rollback_tx)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtAdjustPrivilegesToken"), (void *)lt_hook_nt_adjust_priv_token, (void **)&g_tguard.orig_nt_adjust_priv_token)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenProcessToken"), (void *)lt_hook_nt_open_proc_token, (void **)&g_tguard.orig_nt_open_proc_token)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtOpenProcessTokenEx"), (void *)lt_hook_nt_open_proc_token_ex, (void **)&g_tguard.orig_nt_open_proc_token_ex)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtSetValueKey"), (void *)lt_hook_nt_set_value_key, (void **)&g_tguard.orig_nt_set_value_key)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtCreateKey"), (void *)lt_hook_nt_create_key, (void **)&g_tguard.orig_nt_create_key)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtDeleteKey"), (void *)lt_hook_nt_delete_key, (void **)&g_tguard.orig_nt_delete_key)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "NtResumeProcess"), (void *)lt_hook_nt_resume_process, (void **)&g_tguard.orig_nt_resume_process)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_ntdll, "RtlAdjustPrivilege"), (void *)lt_hook_rtl_adjust_privilege, (void **)&g_tguard.orig_rtl_adjust_privilege)) g_tguard.hooked_ntdll++;
        lt_seal_private_syscall_slab();
    }
    {
        void *pKbCfW = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "CreateFileW") : NULL;
        void *pK32CfW = g_tguard.mod_kernel32 ? lt_pe_get_export(g_tguard.mod_kernel32, "CreateFileW") : NULL;
        void *pKbIntW = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "CreateProcessInternalW") : NULL;
        void *pKbW = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "CreateProcessW") : NULL;
        void *pKbA = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "CreateProcessA") : NULL;
        void *pK32W = g_tguard.mod_kernel32 ? lt_pe_get_export(g_tguard.mod_kernel32, "CreateProcessW") : NULL;
        void *pK32A = g_tguard.mod_kernel32 ? lt_pe_get_export(g_tguard.mod_kernel32, "CreateProcessA") : NULL;
        void *pK32Exit = g_tguard.mod_kernel32 ? lt_pe_get_export(g_tguard.mod_kernel32, "ExitProcess") : NULL;
        void *pKbExit = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "ExitProcess") : NULL;
        void *pKbRff = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "RaiseFailFastException") : NULL;
        if (pK32CfW && pK32CfW != pKbCfW && lt_tguard_hook_one(pK32CfW, (void *)lt_hook_k32_create_file_w, (void **)&g_tguard.orig_k32_create_file_w)) {
            g_tguard.k32_cfw_hooked = 1;
            g_tguard.hooked_ntdll++;
        }
        if (pKbCfW && lt_tguard_hook_one(pKbCfW, (void *)lt_hook_kb_create_file_w, (void **)&g_tguard.orig_kb_create_file_w)) g_tguard.hooked_ntdll++;
        if (pKbIntW && lt_tguard_hook_one(pKbIntW, (void *)lt_hook_kb_create_process_internal_w, (void **)&g_tguard.orig_kb_create_process_internal_w)) g_tguard.hooked_ntdll++;
        if (pKbW && lt_tguard_hook_one(pKbW, (void *)lt_hook_kb_create_process_w, (void **)&g_tguard.orig_kb_create_process_w)) g_tguard.hooked_ntdll++;
        if (pKbA && lt_tguard_hook_one(pKbA, (void *)lt_hook_kb_create_process_a, (void **)&g_tguard.orig_kb_create_process_a)) g_tguard.hooked_ntdll++;
        if (pK32W && pK32W != pKbW && lt_tguard_hook_one(pK32W, (void *)lt_hook_k32_create_process_w, (void **)&g_tguard.orig_k32_create_process_w)) g_tguard.hooked_ntdll++;
        if (pK32A && pK32A != pKbA && lt_tguard_hook_one(pK32A, (void *)lt_hook_k32_create_process_a, (void **)&g_tguard.orig_k32_create_process_a)) g_tguard.hooked_ntdll++;
        if (pK32Exit && lt_tguard_hook_one(pK32Exit, (void *)lt_hook_k32_exit_process, (void **)&g_tguard.orig_k32_exit_process)) g_tguard.hooked_ntdll++;
        if (pKbExit && pKbExit != pK32Exit && lt_tguard_hook_one(pKbExit, (void *)lt_hook_kb_exit_process, (void **)&g_tguard.orig_kb_exit_process)) g_tguard.hooked_ntdll++;
        if (pKbRff && lt_tguard_hook_one(pKbRff, (void *)lt_hook_raise_fail_fast, (void **)&g_tguard.orig_raise_fail_fast)) g_tguard.hooked_ntdll++;


        {
            void *p;
            p = g_tguard.mod_kernel32 ? (void *)GetProcAddress(g_tguard.mod_kernel32, "SetDllDirectoryW") : NULL;
            if (!p && g_tguard.mod_kernelbase) p = (void *)GetProcAddress(g_tguard.mod_kernelbase, "SetDllDirectoryW");
            if (lt_tguard_hook_one(p, (void *)lt_hook_set_dll_dir_w, (void **)&g_tguard.orig_set_dll_dir_w)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernel32 ? (void *)GetProcAddress(g_tguard.mod_kernel32, "SetDllDirectoryA") : NULL;
            if (!p && g_tguard.mod_kernelbase) p = (void *)GetProcAddress(g_tguard.mod_kernelbase, "SetDllDirectoryA");
            if (lt_tguard_hook_one(p, (void *)lt_hook_set_dll_dir_a, (void **)&g_tguard.orig_set_dll_dir_a)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "AddDllDirectory") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "AddDllDirectory");
            if (lt_tguard_hook_one(p, (void *)lt_hook_add_dll_dir, (void **)&g_tguard.orig_add_dll_dir)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "SetDefaultDllDirectories") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "SetDefaultDllDirectories");
            if (lt_tguard_hook_one(p, (void *)lt_hook_set_default_dll_dirs, (void **)&g_tguard.orig_set_default_dll_dirs)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "TerminateProcess") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "TerminateProcess");
            if (lt_tguard_hook_one(p, (void *)lt_hook_terminate_process, (void **)&g_tguard.orig_terminate_process)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "FatalExit") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "FatalExit");
            if (lt_tguard_hook_one(p, (void *)lt_hook_fatal_exit, (void **)&g_tguard.orig_fatal_exit)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "UnhandledExceptionFilter") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "UnhandledExceptionFilter");
            if (lt_tguard_hook_one(p, (void *)lt_hook_unhandled_ex_filter, (void **)&g_tguard.orig_unhandled_ex_filter)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "SuspendThread") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "SuspendThread");
            if (lt_tguard_hook_one(p, (void *)lt_hook_suspend_thread, (void **)&g_tguard.orig_suspend_thread)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? (void *)GetProcAddress(g_tguard.mod_kernelbase, "TerminateThread") : NULL;
            if (!p && g_tguard.mod_kernel32) p = (void *)GetProcAddress(g_tguard.mod_kernel32, "TerminateThread");
            if (lt_tguard_hook_one(p, (void *)lt_hook_terminate_thread, (void **)&g_tguard.orig_terminate_thread)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernel32 ? (void *)GetProcAddress(g_tguard.mod_kernel32, "WinExec") : NULL;
            if (lt_tguard_hook_one(p, (void *)lt_hook_win_exec, (void **)&g_tguard.orig_win_exec)) g_tguard.hooked_ntdll++;

            p = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "CreateTimerQueueTimer") : NULL;
            if (!p && g_tguard.mod_kernel32) p = lt_pe_get_export(g_tguard.mod_kernel32, "CreateTimerQueueTimer");
            if (p && lt_tguard_hook_one(p, (void *)lt_hook_create_timer_queue_timer, (void **)&g_tguard.orig_create_timer_queue_timer)) g_tguard.hooked_ntdll++;

            {
                HMODULE hShell = GetModuleHandleW(L"shell32.dll");
                if (hShell) {
                    void *pSeW = lt_pe_get_export(hShell, "ShellExecuteW");
                    void *pSeA = lt_pe_get_export(hShell, "ShellExecuteA");
                    void *pSeExW = lt_pe_get_export(hShell, "ShellExecuteExW");
                    void *pSeExA = lt_pe_get_export(hShell, "ShellExecuteExA");
                    if (pSeW && lt_tguard_hook_one(pSeW, (void *)lt_hook_shell_exec_w, (void **)&g_tguard.orig_shell_exec_w)) g_tguard.hooked_ntdll++;
                    if (pSeA && lt_tguard_hook_one(pSeA, (void *)lt_hook_shell_exec_a, (void **)&g_tguard.orig_shell_exec_a)) g_tguard.hooked_ntdll++;
                    if (pSeExW && lt_tguard_hook_one(pSeExW, (void *)lt_hook_shell_exec_ex_w, (void **)&g_tguard.orig_shell_exec_ex_w)) g_tguard.hooked_ntdll++;
                    if (pSeExA && lt_tguard_hook_one(pSeExA, (void *)lt_hook_shell_exec_ex_a, (void **)&g_tguard.orig_shell_exec_ex_a)) g_tguard.hooked_ntdll++;
                }
            }

            if (g_tguard.mod_user32) {
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "EndTask"), (void *)lt_hook_end_task, (void **)&g_tguard.orig_end_task)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "PostQuitMessage"), (void *)lt_hook_post_quit_message, (void **)&g_tguard.orig_post_quit_msg)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "DestroyWindow"), (void *)lt_hook_destroy_window, (void **)&g_tguard.orig_destroy_window)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "SendMessageW"), (void *)lt_hook_send_message_w, (void **)&g_tguard.orig_send_msg_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "SendMessageA"), (void *)lt_hook_send_message_a, (void **)&g_tguard.orig_send_msg_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "PostMessageW"), (void *)lt_hook_post_message_w, (void **)&g_tguard.orig_post_msg_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "PostMessageA"), (void *)lt_hook_post_message_a, (void **)&g_tguard.orig_post_msg_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "PostThreadMessageW"), (void *)lt_hook_post_thread_message_w, (void **)&g_tguard.orig_post_thread_msg_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "PostThreadMessageA"), (void *)lt_hook_post_thread_message_a, (void **)&g_tguard.orig_post_thread_msg_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendNotifyMessageW"), (void *)lt_hook_send_notify_message_w, (void **)&g_tguard.orig_send_notify_msg_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendNotifyMessageA"), (void *)lt_hook_send_notify_message_a, (void **)&g_tguard.orig_send_notify_msg_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendMessageTimeoutW"), (void *)lt_hook_send_message_timeout_w, (void **)&g_tguard.orig_send_msg_timeout_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendMessageTimeoutA"), (void *)lt_hook_send_message_timeout_a, (void **)&g_tguard.orig_send_msg_timeout_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendMessageCallbackW"), (void *)lt_hook_send_message_callback_w, (void **)&g_tguard.orig_send_msg_callback_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SendMessageCallbackA"), (void *)lt_hook_send_message_callback_a, (void **)&g_tguard.orig_send_msg_callback_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one((void *)GetProcAddress(g_tguard.mod_user32, "ShowWindow"), (void *)lt_hook_show_window, (void **)&g_tguard.orig_show_window)) g_tguard.hooked_ntdll++;

                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "CreateWindowExW"), (void *)lt_hook_u32_create_window_w, (void **)&g_tguard.orig_u32_create_window_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "CreateWindowExA"), (void *)lt_hook_u32_create_window_a, (void **)&g_tguard.orig_u32_create_window_a)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SetParent"), (void *)lt_hook_u32_set_parent, (void **)&g_tguard.orig_u32_set_parent)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SetWindowLongPtrW"), (void *)lt_hook_u32_set_window_long_ptr_w, (void **)&g_tguard.orig_u32_set_window_long_ptr_w)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(lt_pe_get_export(g_tguard.mod_user32, "SetWindowLongPtrA"), (void *)lt_hook_u32_set_window_long_ptr_a, (void **)&g_tguard.orig_u32_set_window_long_ptr_a)) g_tguard.hooked_ntdll++;
            }

            if (g_tguard.mod_kernelbase) {
                void *pVa2 = lt_pe_get_export(g_tguard.mod_kernelbase, "VirtualAlloc2");
                void *pMvEx = lt_pe_get_export(g_tguard.mod_kernelbase, "MapViewOfFileEx");
                void *pHc = lt_pe_get_export(g_tguard.mod_kernelbase, "HeapCreate");
                if (!pHc && g_tguard.mod_kernel32) pHc = lt_pe_get_export(g_tguard.mod_kernel32, "HeapCreate");
                if (lt_tguard_hook_one(pVa2, (void *)lt_hook_kb_virtual_alloc2, (void **)&g_tguard.orig_kb_virtual_alloc2)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(pMvEx, (void *)lt_hook_kb_map_view_ex, (void **)&g_tguard.orig_kb_map_view_ex)) g_tguard.hooked_ntdll++;
                if (lt_tguard_hook_one(pHc, (void *)lt_hook_kb_heap_create, (void **)&g_tguard.orig_kb_heap_create)) g_tguard.hooked_ntdll++;
            }
        }
    }
    {
        HMODULE hAdv = GetModuleHandleW(L"advapi32.dll");
        g_tguard.mod_advapi32 = hAdv;
        if (hAdv) {
            void *pAsW = lt_pe_get_export(hAdv, "CreateProcessAsUserW");
            void *pAsA = lt_pe_get_export(hAdv, "CreateProcessAsUserA");
            void *pLogW = lt_pe_get_export(hAdv, "CreateProcessWithLogonW");
            void *pTokW = lt_pe_get_export(hAdv, "CreateProcessWithTokenW");
            if (pAsW && lt_tguard_hook_one(pAsW, (void *)lt_hook_adv_cp_as_user_w, (void **)&g_tguard.orig_adv_cp_as_user_w)) g_tguard.hooked_ntdll++;
            if (pAsA && lt_tguard_hook_one(pAsA, (void *)lt_hook_adv_cp_as_user_a, (void **)&g_tguard.orig_adv_cp_as_user_a)) g_tguard.hooked_ntdll++;
            if (pLogW && lt_tguard_hook_one(pLogW, (void *)lt_hook_adv_cp_with_logon_w, (void **)&g_tguard.orig_adv_cp_with_logon_w)) g_tguard.hooked_ntdll++;
            if (pTokW && lt_tguard_hook_one(pTokW, (void *)lt_hook_adv_cp_with_token_w, (void **)&g_tguard.orig_adv_cp_with_token_w)) g_tguard.hooked_ntdll++;
        }
    }
    if (g_tguard.mod_ucrtbase) {
        void *pUE = lt_pe_get_export(g_tguard.mod_ucrtbase, "_exit");
        void *pUExit = lt_pe_get_export(g_tguard.mod_ucrtbase, "exit");
        void *pUExitC = lt_pe_get_export(g_tguard.mod_ucrtbase, "_Exit");
        void *pUQuick = lt_pe_get_export(g_tguard.mod_ucrtbase, "quick_exit");
        void *pUA = lt_pe_get_export(g_tguard.mod_ucrtbase, "abort");
        if (lt_tguard_hook_one(pUE, (void *)lt_hook_ucrt_exit, (void **)&g_tguard.orig_ucrt_exit)) g_tguard.hooked_ntdll++;
        if (pUExit && pUExit != pUE && lt_tguard_hook_one(pUExit, (void *)lt_hook_ucrt_exit_fn, (void **)&g_tguard.orig_ucrt_exit_fn)) g_tguard.hooked_ntdll++;
        if (pUExitC && pUExitC != pUE && pUExitC != pUExit && lt_tguard_hook_one(pUExitC, (void *)lt_hook_ucrt_Exit_fn, (void **)&g_tguard.orig_ucrt_Exit_fn)) g_tguard.hooked_ntdll++;
        if (pUQuick && pUQuick != pUE && pUQuick != pUExit && pUQuick != pUExitC && lt_tguard_hook_one(pUQuick, (void *)lt_hook_ucrt_quick_exit, (void **)&g_tguard.orig_ucrt_quick_exit)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pUA, (void *)lt_hook_ucrt_abort, (void **)&g_tguard.orig_ucrt_abort)) g_tguard.hooked_ntdll++;
        {
            void *pUW = lt_pe_get_export(g_tguard.mod_ucrtbase, "_invoke_watson");
            if (lt_tguard_hook_one(pUW, (void *)lt_hook_crt_invoke_watson, (void **)&g_tguard.orig_ucrt_invoke_watson)) g_tguard.hooked_ntdll++;
            void *pUT = lt_pe_get_export(g_tguard.mod_ucrtbase, "terminate");
            if (lt_tguard_hook_one(pUT, (void *)lt_hook_ucrt_terminate, (void **)&g_tguard.orig_ucrt_terminate)) g_tguard.hooked_ntdll++;
        }
    }
    {
        HMODULE hVcr = GetModuleHandleW(L"vcruntime140.dll");
        g_tguard.mod_vcruntime140 = hVcr;
        if (hVcr) {
            void *pStdTerm = lt_pe_get_export(hVcr, "__std_terminate");
            if (lt_tguard_hook_one(pStdTerm, (void *)lt_hook_vcr_std_terminate, (void **)&g_tguard.orig_vcr_std_terminate)) g_tguard.hooked_ntdll++;
        }
    }
    if (g_tguard.mod_msvcrt) {
        void *pME = lt_pe_get_export(g_tguard.mod_msvcrt, "_exit");
        void *pMExit = lt_pe_get_export(g_tguard.mod_msvcrt, "exit");
        void *pMA = lt_pe_get_export(g_tguard.mod_msvcrt, "abort");
        if (lt_tguard_hook_one(pME, (void *)lt_hook_msvcrt_exit, (void **)&g_tguard.orig_msvcrt_exit)) g_tguard.hooked_ntdll++;
        if (pMExit && pMExit != pME && lt_tguard_hook_one(pMExit, (void *)lt_hook_msvcrt_exit_fn, (void **)&g_tguard.orig_msvcrt_exit_fn)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pMA, (void *)lt_hook_msvcrt_abort, (void **)&g_tguard.orig_msvcrt_abort)) g_tguard.hooked_ntdll++;
        {
            void *pMW = lt_pe_get_export(g_tguard.mod_msvcrt, "_invoke_watson");
            if (lt_tguard_hook_one(pMW, (void *)lt_hook_msvcrt_invoke_watson, (void **)&g_tguard.orig_msvcrt_invoke_watson)) g_tguard.hooked_ntdll++;
        }
    }
    if (g_tguard.mod_jvm) {
        void *pJvmSusp = lt_pe_get_export(g_tguard.mod_jvm, "JVM_SuspendThread");
        void *pJvmStop = lt_pe_get_export(g_tguard.mod_jvm, "JVM_StopThread");
        void *pJvmHalt = lt_pe_get_export(g_tguard.mod_jvm, "JVM_Halt");
        void *pJvmExit = lt_pe_get_export(g_tguard.mod_jvm, "JVM_Exit");
        if (lt_tguard_hook_one(pJvmSusp, (void *)lt_hook_jvm_suspend_thread, (void **)&g_tguard.orig_jvm_suspend_thread)) g_tguard.hooked_jvm++;
        if (lt_tguard_hook_one(pJvmStop, (void *)lt_hook_jvm_stop_thread, (void **)&g_tguard.orig_jvm_stop_thread)) g_tguard.hooked_jvm++;
        if (lt_tguard_hook_one(pJvmHalt, (void *)lt_hook_jvm_halt, (void **)&g_tguard.orig_jvm_halt)) g_tguard.hooked_jvm++;
        if (pJvmExit && pJvmExit != pJvmHalt && lt_tguard_hook_one(pJvmExit, (void *)lt_hook_jvm_exit, (void **)&g_tguard.orig_jvm_exit)) g_tguard.hooked_jvm++;
    }

    lt_blind_hotspot_sa();

    g_tguard.tls_in_sym_gate = TlsAlloc();
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) TlsSetValue(g_tguard.tls_in_sym_gate, (void *)1);
    {
        void *pKbGpa = g_tguard.mod_kernelbase ? lt_pe_get_export(g_tguard.mod_kernelbase, "GetProcAddress") : NULL;
        void *pK32Gpa = g_tguard.mod_kernel32 ? lt_pe_get_export(g_tguard.mod_kernel32, "GetProcAddress") : NULL;
        void *pLdrGpaC = g_tguard.mod_ntdll ? lt_pe_get_export(g_tguard.mod_ntdll, "LdrGetProcedureAddressForCaller") : NULL;
        void *pLdrGpa = g_tguard.mod_ntdll ? lt_pe_get_export(g_tguard.mod_ntdll, "LdrGetProcedureAddress") : NULL;
        if (lt_tguard_hook_one(pKbGpa, (void *)lt_hook_kb_get_proc_address, (void **)&g_tguard.orig_kb_get_proc_address)) g_tguard.hooked_ntdll++;
        if (pK32Gpa && pK32Gpa != pKbGpa && lt_tguard_hook_one(pK32Gpa, (void *)lt_hook_k32_get_proc_address, (void **)&g_tguard.orig_k32_get_proc_address)) g_tguard.hooked_ntdll++;
        if (lt_tguard_hook_one(pLdrGpaC, (void *)lt_hook_ldr_get_proc_addr_caller, (void **)&g_tguard.orig_ldr_get_proc_addr_caller)) g_tguard.hooked_ntdll++;
        if (pLdrGpa && pLdrGpa != pLdrGpaC && lt_tguard_hook_one(pLdrGpa, (void *)lt_hook_ldr_get_proc_addr, (void **)&g_tguard.orig_ldr_get_proc_addr)) g_tguard.hooked_ntdll++;
    }
    if (g_tguard.tls_in_sym_gate != TLS_OUT_OF_INDEXES) TlsSetValue(g_tguard.tls_in_sym_gate, NULL);
    MH_SealAll();
    lt_seal_all_orig_ptrs();
    ks_check_cmdline_old_pid_lockdown();
    lt_patch_all_fastfail();
    ks_install_fastfail_veh();
    lt_build_frozen_dll_snapshot(NULL, g_tguard.jdk_bin_dir, NULL);
    ks_refresh_trusted_pe_from_peb();
    lt_leave_own();
    lt_arm_instrumentation_callback();
    lt_start_window_guard_thread();
}

#endif
