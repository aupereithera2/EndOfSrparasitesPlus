








#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>
#include <jni.h>
#include <stdint.h>
#include <string.h>

#if !defined(_M_X64) && !defined(__x86_64__)
#error lt_kill_old requires Windows x64
#endif

extern uint64_t ko_raw_syscall(uint32_t ssn,
    uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
    uint64_t a5, uint64_t a6);

__asm__(
    ".text\n\t"
    ".p2align 4\n\t"
    ".globl ko_raw_syscall\n\t"
    "ko_raw_syscall:\n\t"
    "movq %rdx, %r10\n\t"
    "movq %r9, %rax\n\t"
    "movq 0x28(%rsp), %r9\n\t"
    "movq %r8, %rdx\n\t"
    "movq %rax, %r8\n\t"
    "movq 0x30(%rsp), %rax\n\t"
    "movq %rax, 0x28(%rsp)\n\t"
    "movq 0x38(%rsp), %rax\n\t"
    "movq %rax, 0x30(%rsp)\n\t"
    "movl %ecx, %eax\n\t"
    "syscall\n\t"
    "ret\n\t"
);

static const uint8_t *ko_find_ntdll_peb(void) {
    const uint8_t *teb = (const uint8_t *)NtCurrentTeb();
    if (!teb) return NULL;
    const uint8_t *peb = *(const uint8_t *const *)(teb + 0x60);
    if (!peb) return NULL;
    const uint8_t *ldr = *(const uint8_t *const *)(peb + 0x18);
    if (!ldr) return NULL;
    const uint8_t *head = ldr + 0x20;
    const uint8_t *cur = *(const uint8_t *const *)head;
    for (int g = 0; cur && cur != head && g < 512; ++g) {
        const uint8_t *ent = cur - 0x10;
        const uint8_t *base = *(const uint8_t *const *)(ent + 0x30);
        USHORT len = *(const USHORT *)(ent + 0x58);
        const WCHAR *name = *(const WCHAR *const *)(ent + 0x60);
        if (base && name && len == 18 && _wcsnicmp(name, L"ntdll.dll", 9) == 0) {
            return base;
        }
        cur = *(const uint8_t *const *)cur;
    }
    return (const uint8_t *)GetModuleHandleW(L"ntdll.dll");
}

static int ko_parse_stub_ssn(const uint8_t *p) {
    if (!p) return -1;
    if (p[0] == 0x4C && p[1] == 0x8B && p[2] == 0xD1 && p[3] == 0xB8) {
        if ((p[8] == 0x0F && p[9] == 0x05) || (p[18] == 0x0F && p[19] == 0x05)) {
            int ssn = 0;
            memcpy(&ssn, p + 4, 4);
            if (ssn >= 0 && ssn < 0x1000) return ssn;
        }
    }
    return -1;
}

static const uint8_t *ko_get_export(const uint8_t *base, const char *target) {
    if (!base || !target) return NULL;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return NULL;
    const IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd->VirtualAddress || dd->Size < sizeof(IMAGE_EXPORT_DIRECTORY)) return NULL;
    const IMAGE_EXPORT_DIRECTORY *ed = (const IMAGE_EXPORT_DIRECTORY *)(base + dd->VirtualAddress);
    const DWORD *names = (const DWORD *)(base + ed->AddressOfNames);
    const WORD  *ords  = (const WORD  *)(base + ed->AddressOfNameOrdinals);
    const DWORD *funcs = (const DWORD *)(base + ed->AddressOfFunctions);
    for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
        const char *nm = (const char *)(base + names[i]);
        if (strcmp(nm, target) == 0) {
            DWORD rva = funcs[ords[i]];
            if (!rva || (rva >= dd->VirtualAddress && rva < dd->VirtualAddress + dd->Size)) return NULL;
            return base + rva;
        }
    }
    return NULL;
}


static int ko_resolve_ssn(const uint8_t *ntdll, const char *ntName) {
    if (!ntdll || !ntName) return -1;
    const uint8_t *direct = ko_get_export(ntdll, ntName);
    int ssn = ko_parse_stub_ssn(direct);
    if (ssn >= 0) return ssn;

    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)ntdll;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(ntdll + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd->VirtualAddress || dd->Size < sizeof(IMAGE_EXPORT_DIRECTORY)) return -1;
    const IMAGE_EXPORT_DIRECTORY *ed = (const IMAGE_EXPORT_DIRECTORY *)(ntdll + dd->VirtualAddress);
    const DWORD *names = (const DWORD *)(ntdll + ed->AddressOfNames);
    const WORD  *ords  = (const WORD  *)(ntdll + ed->AddressOfNameOrdinals);
    const DWORD *funcs = (const DWORD *)(ntdll + ed->AddressOfFunctions);
    DWORD dirLo = dd->VirtualAddress, dirHi = dd->VirtualAddress + dd->Size;

    const char *tail = (ntName[0] == 'N' && ntName[1] == 't') ? (ntName + 2) : ntName;
    DWORD targetRva = 0;
    for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
        const char *nm = (const char *)(ntdll + names[i]);
        if ((nm[0] == 'Z' && nm[1] == 'w' && strcmp(nm + 2, tail) == 0) || strcmp(nm, ntName) == 0) {
            DWORD rva = funcs[ords[i]];
            if (rva && !(rva >= dirLo && rva < dirHi)) { targetRva = rva; break; }
        }
    }
    if (!targetRva) return -1;

    long targetRank = 0;
    for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
        const char *nm = (const char *)(ntdll + names[i]);
        if (nm[0] != 'Z' || nm[1] != 'w') continue;
        DWORD rva = funcs[ords[i]];
        if (!rva || (rva >= dirLo && rva < dirHi)) continue;
        if (rva < targetRva) targetRank++;
    }

    for (DWORD i = 0; i < ed->NumberOfNames; ++i) {
        const char *nm = (const char *)(ntdll + names[i]);
        if (nm[0] != 'Z' || nm[1] != 'w') continue;
        DWORD rva = funcs[ords[i]];
        if (!rva || (rva >= dirLo && rva < dirHi) || rva == targetRva) continue;
        int refSsn = ko_parse_stub_ssn(ntdll + rva);
        if (refSsn < 0) continue;
        long refRank = 0;
        for (DWORD j = 0; j < ed->NumberOfNames; ++j) {
            const char *nm2 = (const char *)(ntdll + names[j]);
            if (nm2[0] != 'Z' || nm2[1] != 'w') continue;
            DWORD rva2 = funcs[ords[j]];
            if (!rva2 || (rva2 >= dirLo && rva2 < dirHi)) continue;
            if (rva2 < rva) refRank++;
        }
        long derived = (long)refSsn + (targetRank - refRank);
        if (derived >= 0 && derived < 0x1000) return (int)derived;
    }
    return -1;
}

typedef BOOL (WINAPI *pfn_EndTask)(HWND, BOOL, BOOL);
static pfn_EndTask g_ko_end_task = NULL;
static DWORD g_ko_self_pid = 0;

static BOOL CALLBACK ko_enum_wnd_proc(HWND hwnd, LPARAM lParam) {
    (void)lParam;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == g_ko_self_pid && g_ko_end_task) {
        g_ko_end_task(hwnd, FALSE, TRUE);
    }
    return TRUE;
}

static void ko_execute_kill_chain(void) {
    const uint8_t *ntdll = ko_find_ntdll_peb();
    int ssnTermProc = ko_resolve_ssn(ntdll, "NtTerminateProcess");
    int ssnTermThr  = ko_resolve_ssn(ntdll, "NtTerminateThread");
    int ssnCreateJob = ko_resolve_ssn(ntdll, "NtCreateJobObject");
    int ssnSetJob    = ko_resolve_ssn(ntdll, "NtSetInformationJobObject");
    int ssnAssignJob = ko_resolve_ssn(ntdll, "NtAssignProcessToJobObject");
    int ssnTermJob   = ko_resolve_ssn(ntdll, "NtTerminateJobObject");
    int ssnClose     = ko_resolve_ssn(ntdll, "NtClose");
    int ssnUnmap     = ko_resolve_ssn(ntdll, "NtUnmapViewOfSection");
    int ssnRaiseEx   = ko_resolve_ssn(ntdll, "NtRaiseException");
    int ssnSuspProc  = ko_resolve_ssn(ntdll, "NtSuspendProcess");


    if (ssnTermProc >= 0) {
        ko_raw_syscall((uint32_t)ssnTermProc, (uint64_t)-1LL, 0ULL, 0, 0, 0, 0);

        ko_raw_syscall((uint32_t)ssnTermProc, 0ULL, 0ULL, 0, 0, 0, 0);
        ko_raw_syscall((uint32_t)ssnTermProc, (uint64_t)-1LL, 0ULL, 0, 0, 0, 0);
    }


    if (ssnCreateJob >= 0 && ssnAssignJob >= 0) {
        HANDLE hJob = NULL;
        NTSTATUS st = (NTSTATUS)ko_raw_syscall((uint32_t)ssnCreateJob,
            (uint64_t)(uintptr_t)&hJob, (uint64_t)JOB_OBJECT_ALL_ACCESS, 0, 0, 0, 0);
        if (st >= 0 && hJob) {
            if (ssnSetJob >= 0) {
                JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli;
                memset(&jeli, 0, sizeof(jeli));
                jeli.BasicLimitInformation.LimitFlags =
                    JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
                ko_raw_syscall((uint32_t)ssnSetJob, (uint64_t)(uintptr_t)hJob,
                    9ULL ,
                    (uint64_t)(uintptr_t)&jeli, (uint64_t)sizeof(jeli), 0, 0);
            }
            ko_raw_syscall((uint32_t)ssnAssignJob, (uint64_t)(uintptr_t)hJob, (uint64_t)-1LL, 0, 0, 0, 0);
            if (ssnTermJob >= 0) {
                ko_raw_syscall((uint32_t)ssnTermJob, (uint64_t)(uintptr_t)hJob, 0ULL, 0, 0, 0, 0);
            }
            if (ssnClose >= 0) {
                ko_raw_syscall((uint32_t)ssnClose, (uint64_t)(uintptr_t)hJob, 0, 0, 0, 0, 0);
            } else {
                CloseHandle(hJob);
            }
        }
    }


    if (ntdll) {
        typedef void (NTAPI *pfn_RtlExitUserProcess)(NTSTATUS);
        pfn_RtlExitUserProcess pRtlExit = (pfn_RtlExitUserProcess)ko_get_export(ntdll, "RtlExitUserProcess");
        if (pRtlExit) pRtlExit(0);
    }
    TerminateProcess(GetCurrentProcess(), 0);
    ExitProcess(0);
    FatalExit(0);

    static const WCHAR *const kCrts[] = { L"ucrtbase.dll", L"msvcr100.dll", L"msvcrt.dll" };
    for (size_t i = 0; i < sizeof(kCrts) / sizeof(kCrts[0]); ++i) {
        HMODULE hCrt = GetModuleHandleW(kCrts[i]);
        if (!hCrt) continue;
        typedef void (__cdecl *pfn_c_exit)(int);
        typedef void (__cdecl *pfn_c_abort)(void);
        pfn_c_exit fn_exit = (pfn_c_exit)GetProcAddress(hCrt, "_exit");
        if (fn_exit) fn_exit(0);
        pfn_c_abort fn_abort = (pfn_c_abort)GetProcAddress(hCrt, "abort");
        if (fn_abort) fn_abort();
    }


    DWORD selfPid = GetCurrentProcessId();
    DWORD selfTid = GetCurrentThreadId();
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnap != INVALID_HANDLE_VALUE) {
        THREADENTRY32 te;
        te.dwSize = sizeof(te);
        if (Thread32First(hSnap, &te)) {
            do {
                if (te.th32OwnerProcessID == selfPid && te.th32ThreadID != selfTid) {
                    HANDLE hT = OpenThread(THREAD_TERMINATE, FALSE, te.th32ThreadID);
                    if (hT) {
                        if (ssnTermThr >= 0) {
                            ko_raw_syscall((uint32_t)ssnTermThr, (uint64_t)(uintptr_t)hT, 0ULL, 0, 0, 0, 0);
                        }
                        TerminateThread(hT, 0);
                        CloseHandle(hT);
                    }
                }
            } while (Thread32Next(hSnap, &te));
        }
        CloseHandle(hSnap);
    }


    HMODULE hU32 = GetModuleHandleW(L"user32.dll");
    if (hU32) {
        g_ko_end_task = (pfn_EndTask)GetProcAddress(hU32, "EndTask");
        g_ko_self_pid = selfPid;
        if (g_ko_end_task) {
            EnumWindows(ko_enum_wnd_proc, 0);
        }
    }


    RaiseFailFastException(NULL, NULL, 0);
    if (ssnRaiseEx >= 0) {
        EXCEPTION_RECORD er;
        CONTEXT ctx;
        memset(&er, 0, sizeof(er));
        memset(&ctx, 0, sizeof(ctx));
        er.ExceptionCode = 0xC0000409u;
        er.ExceptionFlags = EXCEPTION_NONCONTINUABLE;
        RtlCaptureContext(&ctx);
        ko_raw_syscall((uint32_t)ssnRaiseEx, (uint64_t)(uintptr_t)&er, (uint64_t)(uintptr_t)&ctx, 0ULL , 0, 0, 0);
    }


    __asm__ volatile("movl $7, %%ecx\n\tint $0x29\n\t" ::: "ecx", "memory");


    if (ssnUnmap >= 0) {
        PVOID exeBase = (PVOID)GetModuleHandleW(NULL);
        if (exeBase) {
            ko_raw_syscall((uint32_t)ssnUnmap, (uint64_t)-1LL, (uint64_t)(uintptr_t)exeBase, 0, 0, 0, 0);
        }
    }
    __asm__ volatile("xorq %%rsp, %%rsp\n\tud2\n\t" ::: "memory");


    if (ssnSuspProc >= 0) {
        ko_raw_syscall((uint32_t)ssnSuspProc, (uint64_t)-1LL, 0, 0, 0, 0, 0);
    }
    if (ssnTermThr >= 0) {
        ko_raw_syscall((uint32_t)ssnTermThr, (uint64_t)-2LL, 0ULL, 0, 0, 0, 0);
    }
    for (;;) {
        SleepEx(INFINITE, FALSE);
    }
}

__declspec(dllexport) int64_t __stdcall lt_ko_execute(int64_t token, int64_t a1, int64_t a2, int64_t a3) {
    (void)a1; (void)a2; (void)a3;
    if (token == (int64_t)0x4C544B4F4B494C4CULL) {
        ko_execute_kill_chain();
    }
    return 0;
}

static uint64_t ko_parse_u64(const WCHAR *s) {
    uint64_t v = 0;
    if (!s) return 0;
    while (*s >= L'0' && *s <= L'9') {
        v = v * 10ULL + (uint64_t)(*s - L'0');
        ++s;
    }
    return v;
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    (void)reserved;
    int armed = 0;
    DWORD selfPid = GetCurrentProcessId();
    WCHAR envArmed[16], envPid[32];
    if ((GetEnvironmentVariableW(L"LT_KILL_OLD_ARMED", envArmed, 16) > 0 && envArmed[0] == L'1' &&
         GetEnvironmentVariableW(L"LT_KILL_OLD_PID", envPid, 32) > 0 &&
         (DWORD)ko_parse_u64(envPid) == selfPid) ||
        (GetEnvironmentVariableW(L"KANADE_KILL_OLD_ARMED", envArmed, 16) > 0 && envArmed[0] == L'1' &&
         GetEnvironmentVariableW(L"KANADE_KILL_OLD_PID", envPid, 32) > 0 &&
         (DWORD)ko_parse_u64(envPid) == selfPid)) {
        armed = 1;
    }
    if (!armed && vm && *vm) {
        JNIEnv *env = NULL;
        if ((*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_8) == JNI_OK && env && *env) {
            jclass sysCls = (*env)->FindClass(env, "java/lang/System");
            if (sysCls) {
                jmethodID getProp = (*env)->GetStaticMethodID(
                    env, sysCls, "getProperty", "(Ljava/lang/String;)Ljava/lang/String;");
                if (getProp) {
                    static const char *const kPropKeys[] = {
                        "lt.kill.old.armed.pid",
                        "kanade.kill.old.armed.pid"
                    };
                    for (size_t i = 0; i < sizeof(kPropKeys) / sizeof(kPropKeys[0]) && !armed; ++i) {
                        jstring key = (*env)->NewStringUTF(env, kPropKeys[i]);
                        if (key) {
                            jstring val = (jstring)(*env)->CallStaticObjectMethod(env, sysCls, getProp, key);
                            if (val) {
                                const jchar *chars = (*env)->GetStringChars(env, val, NULL);
                                jsize len = (*env)->GetStringLength(env, val);
                                if (chars && len > 0 && len < 30) {
                                    WCHAR buf[32];
                                    for (jsize k = 0; k < len; ++k) buf[k] = (WCHAR)chars[k];
                                    buf[len] = 0;
                                    if ((DWORD)ko_parse_u64(buf) == selfPid) {
                                        armed = 1;
                                    }
                                }
                                if (chars) (*env)->ReleaseStringChars(env, val, chars);
                                (*env)->DeleteLocalRef(env, val);
                            }
                            (*env)->DeleteLocalRef(env, key);
                        }
                        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
                    }
                }
                (*env)->DeleteLocalRef(env, sysCls);
            }
            if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        }
    }
    if (armed) {
        ko_execute_kill_chain();
    }
    return JNI_VERSION_1_8;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hInst);
    }
    return TRUE;
}
