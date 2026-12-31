



























#include <windows.h>
#include "../../lt_vm_sys.h"
#include <tlhelp32.h>
#include <limits.h>

#include "../include/MinHook.h"
#include "buffer.h"
#include "trampoline.h"

#ifndef ARRAYSIZE
    #define ARRAYSIZE(A) (sizeof(A)/sizeof((A)[0]))
#endif


#define INITIAL_HOOK_CAPACITY   32


#define INITIAL_THREAD_CAPACITY 128


#define INVALID_HOOK_POS UINT_MAX
#define ALL_HOOKS_POS    UINT_MAX


#define ACTION_DISABLE      0
#define ACTION_ENABLE       1
#define ACTION_APPLY_QUEUED 2


#define THREAD_ACCESS \
    (THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SET_CONTEXT)


typedef struct _HOOK_ENTRY
{
    LPVOID pTarget;
    LPVOID pDetour;
    LPVOID pRealDetour;
    LPVOID pTrampoline;
    UINT8  backup[8];
    UINT8  expectedPatch[8];
    UINT8  expectedSlot[MEMORY_SLOT_SIZE];
    UINT8  expectedDetourHead[16];
    UINT8  patchSize;
    UINT8  detourHeadLen;

    UINT8  patchAbove  : 1;
    UINT8  isEnabled   : 1;
    UINT8  queueEnable : 1;

    UINT   nIP : 4;
    UINT8  oldIPs[8];
    UINT8  newIPs[8];
} HOOK_ENTRY, *PHOOK_ENTRY;


typedef struct _FROZEN_THREADS
{
    LPDWORD pItems;
    HANDLE *pHandles;
    UINT    capacity;
    UINT    size;
} FROZEN_THREADS, *PFROZEN_THREADS;






static volatile LONG g_isLocked = 0;
static volatile LONG g_lockDepth = 0;

static volatile LONG g_mhShardActive = 0;

static volatile LONG g_mhVaultSeq = 0;


static HANDLE g_hHeap = NULL;


static struct
{
    PHOOK_ENTRY pItems;
    UINT        capacity;
    UINT        size;
} g_hooks;


#define MAX_PROTECTED_PAGES 8192
static volatile ULONG_PTR g_protPages[MAX_PROTECTED_PAGES];
static volatile LONG      g_protPageCount = 0;




#define MH_SEALED_MAGIC     0x4D48534Cu
#define MH_MAX_SEALED_HOOKS 4096
#define MH_MAX_SEALED_BLKS  1024
typedef struct _MH_SEALED_VAULT
{
    DWORD      magic;
    UINT       hookCount;
    LONG       protPageCount;
    UINT       blockCount;
    BOOL       truncated;
    ULONG_PTR  blockBases[MH_MAX_SEALED_BLKS];
    ULONG_PTR  protPages[MAX_PROTECTED_PAGES];
    HOOK_ENTRY hooks[MH_MAX_SEALED_HOOKS];
} MH_SEALED_VAULT;

typedef union _MH_RO_ANCHOR_PAGE
{
    struct
    {
        DWORD            magic;
        MH_SEALED_VAULT *vault;
        SIZE_T           vaultSize;
    } s;
    UINT8 pad[4096];
} MH_RO_ANCHOR_PAGE;

static MH_RO_ANCHOR_PAGE g_mhRoAnchor __attribute__((aligned(4096)));

static MH_SEALED_VAULT *MH_GetSealedVault(SIZE_T *outSize)
{
    if (g_mhRoAnchor.s.magic != MH_SEALED_MAGIC || g_mhRoAnchor.s.vault == NULL)
        return NULL;
    if (outSize != NULL)
        *outSize = g_mhRoAnchor.s.vaultSize;
    return g_mhRoAnchor.s.vault;
}

static VOID RegisterProtectedPage(LPCVOID addr)
{
    ULONG_PTR page;
    LONG cnt, i;
    if (addr == NULL)
        return;
    page = (ULONG_PTR)addr & ~(ULONG_PTR)0xFFFu;
    if (page == 0)
        return;
    cnt = InterlockedCompareExchange(&g_protPageCount, 0, 0);
    if (cnt < 0)
        cnt = 0;
    if (cnt > MAX_PROTECTED_PAGES)
        cnt = MAX_PROTECTED_PAGES;
    for (i = 0; i < cnt; ++i)
    {
        if (g_protPages[i] == page)
            return;
    }
    if (cnt < MAX_PROTECTED_PAGES)
    {
        g_protPages[cnt] = page;
        MemoryBarrier();
        InterlockedExchange(&g_protPageCount, cnt + 1);
    }
}

static DWORD ClampCodeProtect(DWORD prot)
{
    DWORD baseProt = prot & 0xFFu;
    if (baseProt == PAGE_EXECUTE_READWRITE
        || baseProt == PAGE_EXECUTE_WRITECOPY
        || baseProt == PAGE_READWRITE
        || baseProt == PAGE_WRITECOPY
        || baseProt == 0)
    {
        return PAGE_EXECUTE_READ;
    }
    return prot;
}

static BOOL IsWritableProtect(DWORD prot)
{
    DWORD baseProt = prot & 0xFFu;
    return baseProt == PAGE_EXECUTE_READWRITE
        || baseProt == PAGE_EXECUTE_WRITECOPY
        || baseProt == PAGE_READWRITE
        || baseProt == PAGE_WRITECOPY;
}


static VOID AtomicWritePatch(LPBYTE dst, const UINT8 *src, SIZE_T len)
{
    if (len == 0)
        return;
    if (len <= 8 && (((ULONG_PTR)dst & 0xFFFu) <= (0x1000u - 8u)))
    {
        volatile LONG64 *slot = (volatile LONG64 *)dst;
        for (;;)
        {
            LONG64 cur = *slot;
            LONG64 next = cur;
            memcpy(&next, src, len);
            if (next == cur || InterlockedCompareExchange64(slot, next, cur) == cur)
                return;
        }
    }
    {
        SIZE_T off = 0;
        while (off < len)
        {
            SIZE_T chunk = len - off;
            SIZE_T pageRem = 0x1000u - (((ULONG_PTR)(dst + off)) & 0xFFFu);
            if (chunk > 8) chunk = 8;
            if (pageRem >= 8)
            {
                volatile LONG64 *slot = (volatile LONG64 *)(dst + off);
                for (;;)
                {
                    LONG64 cur = *slot;
                    LONG64 next = cur;
                    memcpy(&next, src + off, chunk);
                    if (next == cur || InterlockedCompareExchange64(slot, next, cur) == cur)
                        break;
                }
            }
            else
            {
                if (chunk > pageRem) chunk = pageRem;
                memcpy(dst + off, src + off, chunk);
            }
            off += chunk;
        }
    }
}

static BOOL IsSpanCommittedReadable(LPCVOID addr, SIZE_T len)
{
    ULONG_PTR cur = (ULONG_PTR)addr;
    SIZE_T rem = len;
    if (!addr || len == 0)
        return FALSE;
    while (rem > 0)
    {
        MEMORY_BASIC_INFORMATION mbi;
        SIZE_T avail;
        if (!lt_vm_query((LPCVOID)cur, &mbi, sizeof(mbi)))
            return FALSE;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
            return FALSE;
        avail = mbi.RegionSize - (cur - (ULONG_PTR)mbi.BaseAddress);
        if (avail == 0)
            return FALSE;
        if (avail >= rem)
            return TRUE;
        cur += avail;
        rem -= avail;
    }
    return TRUE;
}


static VOID AtomicWriteRange(LPBYTE dst, const UINT8 *src, SIZE_T len)
{
    SIZE_T off = 0;
    while (off < len)
    {
        if (dst[off] == src[off])
        {
            off++;
            continue;
        }
        SIZE_T chunkStart = off & ~(SIZE_T)7u;
        SIZE_T chunkLen = len - chunkStart;
        if (chunkLen > 8u)
            chunkLen = 8u;
        SIZE_T toPageEnd = 0x1000u - (((ULONG_PTR)(dst + chunkStart)) & 0xFFFu);
        if (chunkLen > toPageEnd)
            chunkLen = toPageEnd;
        AtomicWritePatch(dst + chunkStart, src + chunkStart, chunkLen);
        off = chunkStart + chunkLen;
    }
}

static UINT8 CaptureSafePrefix(LPCVOID addr, UINT8 *out, UINT8 maxLen)
{
    MEMORY_BASIC_INFORMATION mbi;
    SIZE_T avail;
    UINT8 take;
    if (addr == NULL || out == NULL || maxLen == 0)
        return 0;
    if (!lt_vm_query(addr, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
        return 0;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))
        return 0;
    avail = mbi.RegionSize - ((ULONG_PTR)addr - (ULONG_PTR)mbi.BaseAddress);
    take = (avail < (SIZE_T)maxLen) ? (UINT8)avail : maxLen;
    memcpy(out, addr, take);
    return take;
}



static UINT FindHookEntry(LPVOID pTarget)
{
    UINT i;
    for (i = 0; i < g_hooks.size; ++i)
    {
        if ((ULONG_PTR)pTarget == (ULONG_PTR)g_hooks.pItems[i].pTarget)
            return i;
    }

    return INVALID_HOOK_POS;
}


static PHOOK_ENTRY AddHookEntry()
{
    if (g_hooks.pItems == NULL)
    {
        g_hooks.capacity = INITIAL_HOOK_CAPACITY;
        g_hooks.pItems = (PHOOK_ENTRY)HeapAlloc(
            g_hHeap, 0, g_hooks.capacity * sizeof(HOOK_ENTRY));
        if (g_hooks.pItems == NULL)
            return NULL;
    }
    else if (g_hooks.size >= g_hooks.capacity)
    {
        PHOOK_ENTRY p = (PHOOK_ENTRY)HeapReAlloc(
            g_hHeap, 0, g_hooks.pItems, (g_hooks.capacity * 2) * sizeof(HOOK_ENTRY));
        if (p == NULL)
            return NULL;

        g_hooks.capacity *= 2;
        g_hooks.pItems = p;
    }

    return &g_hooks.pItems[g_hooks.size++];
}


static VOID DeleteHookEntry(UINT pos)
{
    if (pos < g_hooks.size - 1)
        g_hooks.pItems[pos] = g_hooks.pItems[g_hooks.size - 1];

    g_hooks.size--;

    if (g_hooks.capacity / 2 >= INITIAL_HOOK_CAPACITY && g_hooks.capacity / 2 >= g_hooks.size)
    {
        PHOOK_ENTRY p = (PHOOK_ENTRY)HeapReAlloc(
            g_hHeap, 0, g_hooks.pItems, (g_hooks.capacity / 2) * sizeof(HOOK_ENTRY));
        if (p == NULL)
            return;

        g_hooks.capacity /= 2;
        g_hooks.pItems = p;
    }
}


static DWORD_PTR FindOldIP(PHOOK_ENTRY pHook, DWORD_PTR ip)
{
    UINT i;

    if (pHook->patchAbove && ip == ((DWORD_PTR)pHook->pTarget - sizeof(JMP_REL)))
        return (DWORD_PTR)pHook->pTarget;

    for (i = 0; i < pHook->nIP; ++i)
    {
        if (ip == ((DWORD_PTR)pHook->pTrampoline + pHook->newIPs[i]))
            return (DWORD_PTR)pHook->pTarget + pHook->oldIPs[i];
    }

#if defined(_M_X64) || defined(__x86_64__)

    if (ip == (DWORD_PTR)pHook->pDetour)
        return (DWORD_PTR)pHook->pTarget;
#endif

    return 0;
}


static DWORD_PTR FindNewIP(PHOOK_ENTRY pHook, DWORD_PTR ip)
{
    UINT i;
    for (i = 0; i < pHook->nIP; ++i)
    {
        if (ip == ((DWORD_PTR)pHook->pTarget + pHook->oldIPs[i]))
            return (DWORD_PTR)pHook->pTrampoline + pHook->newIPs[i];
    }

    return 0;
}


static VOID ProcessThreadIPs(HANDLE hThread, UINT pos, UINT action)
{



    CONTEXT c;
#if defined(_M_X64) || defined(__x86_64__)
    DWORD64 *pIP = &c.Rip;
#else
    DWORD   *pIP = &c.Eip;
#endif
    UINT count;

    c.ContextFlags = CONTEXT_CONTROL;
    if (!GetThreadContext(hThread, &c))
        return;

    if (pos == ALL_HOOKS_POS)
    {
        pos = 0;
        count = g_hooks.size;
    }
    else
    {
        count = pos + 1;
    }

    for (; pos < count; ++pos)
    {
        PHOOK_ENTRY pHook = &g_hooks.pItems[pos];
        BOOL        enable;
        DWORD_PTR   ip;

        switch (action)
        {
        case ACTION_DISABLE:
            enable = FALSE;
            break;

        case ACTION_ENABLE:
            enable = TRUE;
            break;

        default:
            enable = pHook->queueEnable;
            break;
        }
        if (pHook->isEnabled == enable)
            continue;

        if (enable)
            ip = FindNewIP(pHook, *pIP);
        else
            ip = FindOldIP(pHook, *pIP);

        if (ip != 0)
        {
            *pIP = ip;
            SetThreadContext(hThread, &c);
        }
    }
}


static BOOL EnumerateThreads(PFROZEN_THREADS pThreads)
{
    DWORD tids[2048];
    DWORD selfTid = GetCurrentThreadId();
    int n = lt_vm_enum_self_threads(tids, 2048);
    if (n < 0)
        return FALSE;

    if (n > 0)
    {
        UINT cap = (UINT)n;
        pThreads->pItems = (LPDWORD)HeapAlloc(g_hHeap, 0, cap * sizeof(DWORD));
        if (pThreads->pItems == NULL)
            return FALSE;
        pThreads->capacity = cap;
        pThreads->size = 0;
        for (int i = 0; i < n; ++i)
        {
            if (tids[i] != 0 && tids[i] != selfTid)
            {
                pThreads->pItems[pThreads->size++] = tids[i];
            }
        }
    }
    return TRUE;
}


static MH_STATUS Freeze(PFROZEN_THREADS pThreads, UINT pos, UINT action)
{
    MH_STATUS status = MH_OK;

    pThreads->pItems   = NULL;
    pThreads->pHandles = NULL;
    pThreads->capacity = 0;
    pThreads->size     = 0;
    if (!EnumerateThreads(pThreads))
    {
        status = MH_ERROR_MEMORY_ALLOC;
    }
    else if (pThreads->pItems != NULL)
    {
        UINT i;
        pThreads->pHandles = (HANDLE *)HeapAlloc(g_hHeap, HEAP_ZERO_MEMORY, pThreads->size * sizeof(HANDLE));
        if (pThreads->pHandles == NULL)
        {
            HeapFree(g_hHeap, 0, pThreads->pItems);
            pThreads->pItems = NULL;
            pThreads->size = 0;
            return MH_ERROR_MEMORY_ALLOC;
        }
        for (i = 0; i < pThreads->size; ++i)
        {
            HANDLE hThread = lt_vm_open_thread(THREAD_ACCESS, pThreads->pItems[i]);
            if (hThread != NULL)
            {
                if (lt_vm_suspend_thread(hThread, NULL) >= 0)
                {
                    ProcessThreadIPs(hThread, pos, action);


                    pThreads->pHandles[i] = hThread;
                }
                else
                {
                    CloseHandle(hThread);
                }
            }
        }
    }

    return status;
}


static VOID Unfreeze(PFROZEN_THREADS pThreads)
{
    if (pThreads->pHandles != NULL)
    {
        UINT i;
        for (i = 0; i < pThreads->size; ++i)
        {
            HANDLE hThread = pThreads->pHandles[i];
            if (hThread != NULL)
            {
                lt_vm_resume_thread(hThread, NULL);
                CloseHandle(hThread);
            }
        }
        HeapFree(g_hHeap, 0, pThreads->pHandles);
        pThreads->pHandles = NULL;
    }
    if (pThreads->pItems != NULL)
    {
        HeapFree(g_hHeap, 0, pThreads->pItems);
        pThreads->pItems = NULL;
    }
}


static MH_STATUS EnableHookLL(UINT pos, BOOL enable)
{
    PHOOK_ENTRY pHook = &g_hooks.pItems[pos];
    DWORD  oldProtect = 0, tmpProtect = 0;
    SIZE_T patchSize    = sizeof(JMP_REL);
    LPBYTE pPatchTarget = (LPBYTE)pHook->pTarget;
    UINT8  patchBytes[8];

    if (pHook->patchAbove)
    {
        pPatchTarget -= sizeof(JMP_REL);
        patchSize    += sizeof(JMP_REL_SHORT);
    }

    if (enable)
    {
        PJMP_REL pJmp = (PJMP_REL)patchBytes;
        pJmp->opcode = 0xE9;
        pJmp->operand = (INT32)((LPBYTE)pHook->pDetour - (pPatchTarget + sizeof(JMP_REL)));

        if (pHook->patchAbove)
        {
            PJMP_REL_SHORT pShortJmp = (PJMP_REL_SHORT)(patchBytes + sizeof(JMP_REL));
            pShortJmp->opcode = 0xEB;
            pShortJmp->operand = (INT8)(0 - (sizeof(JMP_REL_SHORT) + sizeof(JMP_REL)));
        }

        memcpy(pHook->expectedPatch, patchBytes, patchSize);
        pHook->patchSize = (UINT8)patchSize;
    }

    if (!lt_vm_protect(pPatchTarget, patchSize, PAGE_EXECUTE_READWRITE, &oldProtect))
        return MH_ERROR_MEMORY_PROTECT;

    if (enable)
    {
        AtomicWritePatch(pPatchTarget, patchBytes, patchSize);
    }
    else
    {
        AtomicWritePatch(pPatchTarget, pHook->backup, patchSize);
    }


    lt_vm_protect(pPatchTarget, patchSize, ClampCodeProtect(oldProtect), &tmpProtect);


    FlushInstructionCache(GetCurrentProcess(), pPatchTarget, patchSize);

    if (enable)
    {
        RegisterProtectedPage(pPatchTarget);
        RegisterProtectedPage(pPatchTarget + patchSize - 1);
        RegisterProtectedPage(pHook->pTrampoline);
        if (pHook->pRealDetour)
            RegisterProtectedPage(pHook->pRealDetour);
    }

    pHook->isEnabled   = enable;
    pHook->queueEnable = enable;

    return MH_OK;
}


static MH_STATUS EnableAllHooksLL(BOOL enable)
{
    MH_STATUS status = MH_OK;
    UINT i, first = INVALID_HOOK_POS;

    for (i = 0; i < g_hooks.size; ++i)
    {
        if (g_hooks.pItems[i].isEnabled != enable)
        {
            first = i;
            break;
        }
    }

    if (first != INVALID_HOOK_POS)
    {
        FROZEN_THREADS threads;
        status = Freeze(&threads, ALL_HOOKS_POS, enable ? ACTION_ENABLE : ACTION_DISABLE);
        if (status == MH_OK)
        {
            for (i = first; i < g_hooks.size; ++i)
            {
                if (g_hooks.pItems[i].isEnabled != enable)
                {
                    status = EnableHookLL(i, enable);
                    if (status != MH_OK)
                        break;
                }
            }

            Unfreeze(&threads);
        }
    }

    return status;
}

static VOID WaitForShardsDrain(VOID)
{
    SIZE_T spins = 0;
    while (InterlockedCompareExchange(&g_mhShardActive, 0, 0) > 0)
    {
        if (spins < 128)
            YieldProcessor();
        else if (spins < 512)
            Sleep(0);
        else
            Sleep(1);
        spins++;
    }
}


static VOID EnterSpinLock(VOID)
{
    SIZE_T spinCount = 0;
    ULONGLONG startMs = 0;
    LONG myTid = (LONG)GetCurrentThreadId();
    if (myTid == 0) myTid = 4;

    if (InterlockedCompareExchange(&g_isLocked, 0, 0) == myTid)
    {
        InterlockedIncrement(&g_lockDepth);
        return;
    }

    while (InterlockedCompareExchange(&g_isLocked, myTid, 0) != 0)
    {
        LONG cur = InterlockedCompareExchange(&g_isLocked, 0, 0);
        if (cur == myTid)
        {
            InterlockedIncrement(&g_lockDepth);
            return;
        }

        if (spinCount < 32)
            Sleep(0);
        else
        {
            if (startMs == 0)
                startMs = GetTickCount64();
            Sleep(1);

            if ((cur & 3) != 0 && (GetTickCount64() - startMs) >= 20ULL)
            {
                if (InterlockedCompareExchange(&g_isLocked, myTid, cur) == cur)
                {
                    InterlockedExchange(&g_lockDepth, 1);
                    WaitForShardsDrain();
                    return;
                }
            }
        }

        spinCount++;
    }
    InterlockedExchange(&g_lockDepth, 1);
    WaitForShardsDrain();
}


static VOID LeaveSpinLock(VOID)
{
    LONG myTid = (LONG)GetCurrentThreadId();
    if (myTid == 0) myTid = 4;
    if (InterlockedCompareExchange(&g_isLocked, 0, 0) != myTid)
        return;
    if (InterlockedDecrement(&g_lockDepth) <= 0)
    {
        InterlockedExchange(&g_lockDepth, 0);
        InterlockedCompareExchange(&g_isLocked, 0, myTid);
    }
}

static BOOL TryEnterSpinLock(VOID)
{
    LONG myTid = (LONG)GetCurrentThreadId();
    LONG cur;
    if (myTid == 0) myTid = 4;
    if (InterlockedCompareExchange(&g_isLocked, 0, 0) == myTid)
    {
        InterlockedIncrement(&g_lockDepth);
        return TRUE;
    }
    if (InterlockedCompareExchange(&g_isLocked, myTid, 0) == 0)
    {
        InterlockedExchange(&g_lockDepth, 1);
        WaitForShardsDrain();
        return TRUE;
    }
    cur = InterlockedCompareExchange(&g_isLocked, 0, 0);
    if ((cur & 3) != 0 && InterlockedCompareExchange(&g_isLocked, myTid, cur) == cur)
    {
        InterlockedExchange(&g_lockDepth, 1);
        WaitForShardsDrain();
        return TRUE;
    }
    return FALSE;
}

static VOID MH_SyncSealedVaultLocked(BOOL createIfMissing);


MH_STATUS WINAPI MH_Initialize(VOID)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap == NULL)
    {
        g_hHeap = HeapCreate(0, 0, 0);
        if (g_hHeap != NULL)
        {

            InitializeBuffer();
        }
        else
        {
            status = MH_ERROR_MEMORY_ALLOC;
        }
    }
    else
    {
        status = MH_ERROR_ALREADY_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_Uninitialize(VOID)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        status = EnableAllHooksLL(FALSE);
        if (status == MH_OK)
        {





            {
                SIZE_T vSz = 0;
                MH_SEALED_VAULT *oldVault = MH_GetSealedVault(&vSz);
                DWORD aOld = 0, aTmp = 0;
                InterlockedIncrement(&g_mhVaultSeq);
                MemoryBarrier();
                if (lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READWRITE, &aOld))
                {
                    g_mhRoAnchor.s.magic = 0;
                    g_mhRoAnchor.s.vault = NULL;
                    g_mhRoAnchor.s.vaultSize = 0;
                    MemoryBarrier();
                    lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READONLY, &aTmp);
                }
                MemoryBarrier();
                InterlockedIncrement(&g_mhVaultSeq);
                if (oldVault != NULL)
                    lt_vm_free(oldVault, 0, MEM_RELEASE);
                InterlockedExchange(&g_protPageCount, 0);
            }

            UninitializeBuffer();

            HeapFree(g_hHeap, 0, g_hooks.pItems);
            HeapDestroy(g_hHeap);

            g_hHeap = NULL;

            g_hooks.pItems   = NULL;
            g_hooks.capacity = 0;
            g_hooks.size     = 0;
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_CreateHook(LPVOID pTarget, LPVOID pDetour, LPVOID *ppOriginal)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        if (IsExecutableAddress(pTarget) && IsExecutableAddress(pDetour))
        {
            UINT pos = FindHookEntry(pTarget);
            if (pos == INVALID_HOOK_POS)
            {
                LPVOID pBuffer = AllocateBuffer(pTarget);
                if (pBuffer != NULL)
                {
                    TRAMPOLINE ct;

                    ct.pTarget     = pTarget;
                    ct.pDetour     = pDetour;
                    ct.pTrampoline = pBuffer;
                    if (CreateTrampolineFunction(&ct))
                    {
                        PHOOK_ENTRY pHook = AddHookEntry();
                        if (pHook != NULL)
                        {
                            memset(pHook, 0, sizeof(*pHook));
                            pHook->pTarget     = ct.pTarget;
#if defined(_M_X64) || defined(__x86_64__)
                            pHook->pDetour     = ct.pRelay;
#else
                            pHook->pDetour     = ct.pDetour;
#endif
                            pHook->pRealDetour = ct.pDetour;
                            pHook->pTrampoline = ct.pTrampoline;
                            pHook->patchAbove  = ct.patchAbove;
                            pHook->isEnabled   = FALSE;
                            pHook->queueEnable = FALSE;
                            pHook->nIP         = ct.nIP;
                            memcpy(pHook->oldIPs, ct.oldIPs, ARRAYSIZE(ct.oldIPs));
                            memcpy(pHook->newIPs, ct.newIPs, ARRAYSIZE(ct.newIPs));



                            memcpy(pHook->expectedSlot, ct.pTrampoline, MEMORY_SLOT_SIZE);
                            pHook->detourHeadLen = CaptureSafePrefix(
                                ct.pDetour, pHook->expectedDetourHead, (UINT8)sizeof(pHook->expectedDetourHead));



                            if (ct.patchAbove)
                            {
                                memcpy(
                                    pHook->backup,
                                    (LPBYTE)pTarget - sizeof(JMP_REL),
                                    sizeof(JMP_REL) + sizeof(JMP_REL_SHORT));
                            }
                            else
                            {
                                memcpy(pHook->backup, pTarget, sizeof(JMP_REL));
                            }


                            if (!SealBufferBlock(pBuffer))
                            {
                                DeleteHookEntry(g_hooks.size - 1);
                                status = MH_ERROR_MEMORY_PROTECT;
                            }
                            else
                            {
                                RegisterProtectedPage(pBuffer);
                                if (pHook->pRealDetour)
                                    RegisterProtectedPage(pHook->pRealDetour);

                                if (ppOriginal != NULL)
                                    *ppOriginal = pHook->pTrampoline;
                            }
                        }
                        else
                        {
                            status = MH_ERROR_MEMORY_ALLOC;
                        }
                    }
                    else
                    {
                        status = MH_ERROR_UNSUPPORTED_FUNCTION;
                    }

                    if (status != MH_OK)
                    {
                        FreeBuffer(pBuffer);
                    }
                }
                else
                {
                    status = MH_ERROR_MEMORY_ALLOC;
                }
            }
            else
            {
                status = MH_ERROR_ALREADY_CREATED;
            }
        }
        else
        {
            status = MH_ERROR_NOT_EXECUTABLE;
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_RemoveHook(LPVOID pTarget)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        UINT pos = FindHookEntry(pTarget);
        if (pos != INVALID_HOOK_POS)
        {
            if (g_hooks.pItems[pos].isEnabled)
            {
                FROZEN_THREADS threads;
                status = Freeze(&threads, pos, ACTION_DISABLE);
                if (status == MH_OK)
                {
                    status = EnableHookLL(pos, FALSE);

                    Unfreeze(&threads);
                }
            }

            if (status == MH_OK)
            {
                FreeBuffer(g_hooks.pItems[pos].pTrampoline);
                DeleteHookEntry(pos);
                MH_SyncSealedVaultLocked(FALSE);
            }
        }
        else
        {
            status = MH_ERROR_NOT_CREATED;
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


static MH_STATUS EnableHook(LPVOID pTarget, BOOL enable)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        if (pTarget == MH_ALL_HOOKS)
        {
            status = EnableAllHooksLL(enable);
            if (status == MH_OK)
                MH_SyncSealedVaultLocked(FALSE);
        }
        else
        {
            UINT pos = FindHookEntry(pTarget);
            if (pos != INVALID_HOOK_POS)
            {
                if (g_hooks.pItems[pos].isEnabled != enable)
                {
                    FROZEN_THREADS threads;
                    status = Freeze(&threads, pos, enable ? ACTION_ENABLE : ACTION_DISABLE);
                    if (status == MH_OK)
                    {
                        status = EnableHookLL(pos, enable);
                        if (status == MH_OK)
                            MH_SyncSealedVaultLocked(FALSE);

                        Unfreeze(&threads);
                    }
                }
                else
                {
                    status = enable ? MH_ERROR_ENABLED : MH_ERROR_DISABLED;
                }
            }
            else
            {
                status = MH_ERROR_NOT_CREATED;
            }
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_EnableHook(LPVOID pTarget)
{
    return EnableHook(pTarget, TRUE);
}


MH_STATUS WINAPI MH_DisableHook(LPVOID pTarget)
{
    return EnableHook(pTarget, FALSE);
}


static MH_STATUS QueueHook(LPVOID pTarget, BOOL queueEnable)
{
    MH_STATUS status = MH_OK;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        if (pTarget == MH_ALL_HOOKS)
        {
            UINT i;
            for (i = 0; i < g_hooks.size; ++i)
                g_hooks.pItems[i].queueEnable = queueEnable;
        }
        else
        {
            UINT pos = FindHookEntry(pTarget);
            if (pos != INVALID_HOOK_POS)
            {
                g_hooks.pItems[pos].queueEnable = queueEnable;
            }
            else
            {
                status = MH_ERROR_NOT_CREATED;
            }
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_QueueEnableHook(LPVOID pTarget)
{
    return QueueHook(pTarget, TRUE);
}


MH_STATUS WINAPI MH_QueueDisableHook(LPVOID pTarget)
{
    return QueueHook(pTarget, FALSE);
}


MH_STATUS WINAPI MH_ApplyQueued(VOID)
{
    MH_STATUS status = MH_OK;
    UINT i, first = INVALID_HOOK_POS;

    EnterSpinLock();

    if (g_hHeap != NULL)
    {
        for (i = 0; i < g_hooks.size; ++i)
        {
            if (g_hooks.pItems[i].isEnabled != g_hooks.pItems[i].queueEnable)
            {
                first = i;
                break;
            }
        }

        if (first != INVALID_HOOK_POS)
        {
            FROZEN_THREADS threads;
            status = Freeze(&threads, ALL_HOOKS_POS, ACTION_APPLY_QUEUED);
            if (status == MH_OK)
            {
                for (i = first; i < g_hooks.size; ++i)
                {
                    PHOOK_ENTRY pHook = &g_hooks.pItems[i];
                    if (pHook->isEnabled != pHook->queueEnable)
                    {
                        status = EnableHookLL(i, pHook->queueEnable);
                        if (status != MH_OK)
                            break;
                    }
                }
                if (status == MH_OK)
                    MH_SyncSealedVaultLocked(FALSE);

                Unfreeze(&threads);
            }
        }
    }
    else
    {
        status = MH_ERROR_NOT_INITIALIZED;
    }

    LeaveSpinLock();

    return status;
}


MH_STATUS WINAPI MH_CreateHookApiEx(
    LPCWSTR pszModule, LPCSTR pszProcName, LPVOID pDetour,
    LPVOID *ppOriginal, LPVOID *ppTarget)
{
    HMODULE hModule;
    LPVOID  pTarget;

    hModule = GetModuleHandleW(pszModule);
    if (hModule == NULL)
        return MH_ERROR_MODULE_NOT_FOUND;

    pTarget = (LPVOID)lt_pe_get_export(hModule, pszProcName);
    if (pTarget == NULL)
        return MH_ERROR_FUNCTION_NOT_FOUND;

    if (ppTarget != NULL)
        *ppTarget = pTarget;

    return MH_CreateHook(pTarget, pDetour, ppOriginal);
}


MH_STATUS WINAPI MH_CreateHookApi(
    LPCWSTR pszModule, LPCSTR pszProcName, LPVOID pDetour, LPVOID *ppOriginal)
{
    return MH_CreateHookApiEx(pszModule, pszProcName, pDetour, ppOriginal, NULL);
}


const char *WINAPI MH_StatusToString(MH_STATUS status)
{
#define MH_ST2STR(x)    \
    case x:             \
        return #x;

    switch (status) {
        MH_ST2STR(MH_UNKNOWN)
        MH_ST2STR(MH_OK)
        MH_ST2STR(MH_ERROR_ALREADY_INITIALIZED)
        MH_ST2STR(MH_ERROR_NOT_INITIALIZED)
        MH_ST2STR(MH_ERROR_ALREADY_CREATED)
        MH_ST2STR(MH_ERROR_NOT_CREATED)
        MH_ST2STR(MH_ERROR_ENABLED)
        MH_ST2STR(MH_ERROR_DISABLED)
        MH_ST2STR(MH_ERROR_NOT_EXECUTABLE)
        MH_ST2STR(MH_ERROR_UNSUPPORTED_FUNCTION)
        MH_ST2STR(MH_ERROR_MEMORY_ALLOC)
        MH_ST2STR(MH_ERROR_MEMORY_PROTECT)
        MH_ST2STR(MH_ERROR_MODULE_NOT_FOUND)
        MH_ST2STR(MH_ERROR_FUNCTION_NOT_FOUND)
    }

#undef MH_ST2STR

    return "(unknown)";
}


static VOID MH_SyncSealedVaultLocked(BOOL createIfMissing)
{
    SIZE_T needSz = (sizeof(MH_SEALED_VAULT) + 0xFFFu) & ~(SIZE_T)0xFFFu;
    DWORD oldp = 0, tmp = 0;
    MH_SEALED_VAULT *vault = g_mhRoAnchor.s.vault;
    SIZE_T vaultSize = g_mhRoAnchor.s.vaultSize;
    UINT i;

    if (vault == NULL)
    {
        if (!createIfMissing)
            return;
        MH_SEALED_VAULT *v = (MH_SEALED_VAULT *)lt_vm_alloc(
            NULL, needSz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (v != NULL)
        {
            DWORD aOld = 0, aTmp = 0;
            if (lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READWRITE, &aOld))
            {
                g_mhRoAnchor.s.vault = v;
                g_mhRoAnchor.s.vaultSize = needSz;
                MemoryBarrier();
                g_mhRoAnchor.s.magic = MH_SEALED_MAGIC;
                MemoryBarrier();
                lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READONLY, &aTmp);
                vault = v;
                vaultSize = needSz;
            }
            else
            {
                lt_vm_free(v, 0, MEM_RELEASE);
            }
        }
    }
    else
    {
        MEMORY_BASIC_INFORMATION ambi;
        if (lt_vm_query(&g_mhRoAnchor, &ambi, sizeof(ambi)) && ambi.State == MEM_COMMIT
            && ((ambi.Protect & 0xFFu) != PAGE_READONLY || (ambi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0))
        {
            DWORD aTmp = 0;
            lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READONLY, &aTmp);
        }
    }
    if (vault != NULL && vaultSize >= sizeof(MH_SEALED_VAULT)
        && lt_vm_protect(vault, vaultSize, PAGE_READWRITE, &oldp))
    {
        LONG pcnt = InterlockedCompareExchange(&g_protPageCount, 0, 0);
        UINT hcnt = 0;
        BOOL trunc = FALSE;
        if (pcnt < 0) pcnt = 0;
        if (pcnt > MAX_PROTECTED_PAGES) { pcnt = MAX_PROTECTED_PAGES; trunc = TRUE; }
        InterlockedIncrement(&g_mhVaultSeq);
        MemoryBarrier();
        vault->magic = 0;
        vault->protPageCount = pcnt;
        vault->blockCount = GetMinHookBlockSnapshot(vault->blockBases, MH_MAX_SEALED_BLKS);
        for (UINT bi = 1; bi < vault->blockCount; ++bi)
        {
            ULONG_PTR key = vault->blockBases[bi];
            UINT bj = bi;
            while (bj > 0 && vault->blockBases[bj - 1] > key)
            {
                vault->blockBases[bj] = vault->blockBases[bj - 1];
                --bj;
            }
            vault->blockBases[bj] = key;
        }
        for (LONG p = 0; p < pcnt; ++p)
        {
            vault->protPages[p] = g_protPages[p];
        }
        for (i = 0; i < g_hooks.size; ++i)
        {
            if (g_hooks.pItems[i].isEnabled)
            {
                if (hcnt < MH_MAX_SEALED_HOOKS)
                    vault->hooks[hcnt++] = g_hooks.pItems[i];
                else
                    trunc = TRUE;
            }
        }
        vault->hookCount = hcnt;
        vault->truncated = trunc;
        MemoryBarrier();
        vault->magic = MH_SEALED_MAGIC;
        MemoryBarrier();
        lt_vm_protect(vault, vaultSize, PAGE_READONLY, &tmp);
        InterlockedIncrement(&g_mhVaultSeq);
    }
}


VOID WINAPI MH_SealAll(VOID)
{
    UINT i;
    EnterSpinLock();
    if (g_hHeap != NULL)
    {
        SealAllBuffers();
        for (i = 0; i < g_hooks.size; ++i)
        {
            PHOOK_ENTRY pHook = &g_hooks.pItems[i];
            MEMORY_BASIC_INFORMATION mbi;
            DWORD tmp = 0;
            if (!pHook->isEnabled)
                continue;
            {
                LPBYTE pPatch = (LPBYTE)pHook->pTarget - (pHook->patchAbove ? sizeof(JMP_REL) : 0);
                if (lt_vm_query(pPatch, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT && IsWritableProtect(mbi.Protect))
                {
                    lt_vm_protect(pPatch, pHook->patchSize ? pHook->patchSize : sizeof(JMP_REL), PAGE_EXECUTE_READ, &tmp);
                }
            }
            if (pHook->pRealDetour && pHook->detourHeadLen > 0
                && lt_vm_query(pHook->pRealDetour, &mbi, sizeof(mbi))
                && mbi.State == MEM_COMMIT && IsWritableProtect(mbi.Protect))
            {
                lt_vm_protect(pHook->pRealDetour, pHook->detourHeadLen, PAGE_EXECUTE_READ, &tmp);
            }
        }
        MH_SyncSealedVaultLocked(TRUE);
    }
    LeaveSpinLock();
}


static UINT VerifyOneHookEntry(const HOOK_ENTRY *pHook, BOOL checkProtPages)
{
    UINT healed = 0;
    MEMORY_BASIC_INFORMATION mbi;
    DWORD oldProt = 0, tmpProt = 0;
    LPBYTE pPatchTarget;
    SIZE_T pSize;

    if (pHook == NULL || !pHook->isEnabled || pHook->pTarget == NULL)
        return 0;

    pPatchTarget = (LPBYTE)pHook->pTarget - (pHook->patchAbove ? sizeof(JMP_REL) : 0);
    pSize = pHook->patchSize ? pHook->patchSize : sizeof(JMP_REL);


    if (memcmp(pPatchTarget, pHook->expectedPatch, pSize) != 0)
    {
        if (IsSpanCommittedReadable(pPatchTarget, pSize)
            && lt_vm_query(pPatchTarget, &mbi, sizeof(mbi))
            && lt_vm_protect(pPatchTarget, pSize, PAGE_EXECUTE_READWRITE, &oldProt))
        {
            AtomicWritePatch(pPatchTarget, pHook->expectedPatch, pSize);
            lt_vm_protect(pPatchTarget, pSize, PAGE_EXECUTE_READ, &tmpProt);
            FlushInstructionCache(GetCurrentProcess(), pPatchTarget, pSize);
            healed++;
        }
    }
    else if (checkProtPages)
    {
        if (IsSpanCommittedReadable(pPatchTarget, pSize)
            && lt_vm_query(pPatchTarget, &mbi, sizeof(mbi))
            && IsWritableProtect(mbi.Protect))
        {
            if (lt_vm_protect(pPatchTarget, pSize, PAGE_EXECUTE_READ, &tmpProt))
                healed++;
        }
    }


    if (pHook->pTrampoline != NULL
        && IsSpanCommittedReadable(pHook->pTrampoline, MEMORY_SLOT_SIZE)
        && memcmp(pHook->pTrampoline, pHook->expectedSlot, MEMORY_SLOT_SIZE) != 0)
    {
        if (UnsealBufferBlock(pHook->pTrampoline))
        {
            AtomicWriteRange((LPBYTE)pHook->pTrampoline, pHook->expectedSlot, MEMORY_SLOT_SIZE);
            SealBufferBlock(pHook->pTrampoline);
            healed++;
        }
    }


    if (pHook->pRealDetour != NULL && pHook->detourHeadLen > 0)
    {
        if (memcmp(pHook->pRealDetour, pHook->expectedDetourHead, pHook->detourHeadLen) != 0)
        {
            if (IsSpanCommittedReadable(pHook->pRealDetour, pHook->detourHeadLen)
                && lt_vm_query(pHook->pRealDetour, &mbi, sizeof(mbi))
                && lt_vm_protect(pHook->pRealDetour, pHook->detourHeadLen, PAGE_EXECUTE_READWRITE, &oldProt))
            {
                AtomicWriteRange((LPBYTE)pHook->pRealDetour, pHook->expectedDetourHead, pHook->detourHeadLen);
                lt_vm_protect(pHook->pRealDetour, pHook->detourHeadLen, PAGE_EXECUTE_READ, &tmpProt);
                FlushInstructionCache(GetCurrentProcess(), pHook->pRealDetour, pHook->detourHeadLen);
                healed++;
            }
        }
        else if (checkProtPages)
        {
            if (IsSpanCommittedReadable(pHook->pRealDetour, pHook->detourHeadLen)
                && lt_vm_query(pHook->pRealDetour, &mbi, sizeof(mbi))
                && IsWritableProtect(mbi.Protect))
            {
                if (lt_vm_protect(pHook->pRealDetour, pHook->detourHeadLen, PAGE_EXECUTE_READ, &tmpProt))
                    healed++;
            }
        }
    }
    return healed;
}


UINT WINAPI MH_VerifyAndHealEx(BOOL checkProtPages)
{
    UINT healed = 0;
    UINT i;
    if (!TryEnterSpinLock())
        return 0;
    if (g_hHeap == NULL)
    {
        LeaveSpinLock();
        return 0;
    }


    if (checkProtPages)
        healed += SealAllBuffers();

    {
        SIZE_T vaultSize = 0;
        MH_SEALED_VAULT *vault = NULL;
        if (checkProtPages)
        {
            MEMORY_BASIC_INFORMATION ambi;
            DWORD aTmp = 0;
            if (lt_vm_query(&g_mhRoAnchor, &ambi, sizeof(ambi)) && ambi.State == MEM_COMMIT
                && ((ambi.Protect & 0xFFu) != PAGE_READONLY || (ambi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0))
            {
                if (lt_vm_protect(&g_mhRoAnchor, sizeof(g_mhRoAnchor), PAGE_READONLY, &aTmp))
                    healed++;
            }
        }

        if (IsSpanCommittedReadable(&g_mhRoAnchor, sizeof(g_mhRoAnchor.s)))
            vault = MH_GetSealedVault(&vaultSize);

        if (vault != NULL && vaultSize >= sizeof(MH_SEALED_VAULT))
        {
            BOOL vaultReadable = TRUE;
            if (checkProtPages)
            {
                ULONG_PTR vCur = (ULONG_PTR)vault;
                ULONG_PTR vEnd = vCur + vaultSize;
                while (vCur < vEnd)
                {
                    MEMORY_BASIC_INFORMATION vmbi;
                    SIZE_T step;
                    if (!lt_vm_query((LPCVOID)vCur, &vmbi, sizeof(vmbi)) || vmbi.State != MEM_COMMIT)
                    {
                        vaultReadable = FALSE;
                        break;
                    }
                    step = vmbi.RegionSize - (vCur - (ULONG_PTR)vmbi.BaseAddress);
                    if (step == 0) { vaultReadable = FALSE; break; }
                    if (vCur + step > vEnd) step = vEnd - vCur;
                    if ((vmbi.Protect & 0xFFu) != PAGE_READONLY || (vmbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                    {
                        DWORD tmpProt = 0;
                        if (lt_vm_protect((LPVOID)vCur, step, PAGE_READONLY, &tmpProt))
                            healed++;
                        else if ((vmbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                        {
                            vaultReadable = FALSE;
                            break;
                        }
                    }
                    vCur += step;
                }
            }

            if (vaultReadable && vault->magic == MH_SEALED_MAGIC)
            {
                if (checkProtPages)
                {

                    for (i = 0; i < vault->blockCount && i < MH_MAX_SEALED_BLKS; ++i)
                    {
                        ULONG_PTR bLo = vault->blockBases[i];
                        MEMORY_BASIC_INFORMATION bmbi;
                        if (bLo != 0 && lt_vm_query((LPCVOID)bLo, &bmbi, sizeof(bmbi)) && bmbi.State == MEM_COMMIT
                            && (bmbi.Protect & 0xFFu) != PAGE_EXECUTE_READ)
                        {
                            DWORD bTmp = 0;
                            if (lt_vm_protect((LPVOID)bLo, 0x1000u, PAGE_EXECUTE_READ, &bTmp))
                                healed++;
                        }
                    }

                    {
                        LONG scnt = vault->protPageCount;
                        if (scnt < 0) scnt = 0;
                        if (scnt > MAX_PROTECTED_PAGES) scnt = MAX_PROTECTED_PAGES;
                        for (LONG p = 0; p < scnt; ++p)
                        {
                            ULONG_PTR pg = vault->protPages[p];
                            MEMORY_BASIC_INFORMATION pmbi;
                            if (pg != 0 && lt_vm_query((LPCVOID)pg, &pmbi, sizeof(pmbi)) && pmbi.State == MEM_COMMIT
                                && !(pmbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) && IsWritableProtect(pmbi.Protect))
                            {
                                DWORD pTmp = 0;
                                if (lt_vm_protect((LPVOID)pg, 0x1000u, PAGE_EXECUTE_READ, &pTmp))
                                    healed++;
                            }
                        }
                    }
                }


                {
                    LONG scnt = vault->protPageCount;
                    if (scnt > 0 && scnt <= MAX_PROTECTED_PAGES)
                    {
                        LONG curCnt = InterlockedCompareExchange(&g_protPageCount, 0, 0);
                        if (curCnt < scnt)
                        {
                            for (LONG p = 0; p < scnt; ++p)
                                g_protPages[p] = vault->protPages[p];
                            MemoryBarrier();
                            InterlockedExchange(&g_protPageCount, scnt);
                            healed++;
                        }
                        else
                        {
                            for (LONG p = 0; p < scnt; ++p)
                            {
                                if (g_protPages[p] != vault->protPages[p])
                                {
                                    g_protPages[p] = vault->protPages[p];
                                    healed++;
                                }
                            }
                        }
                    }
                }


                for (i = 0; i < vault->hookCount && i < MH_MAX_SEALED_HOOKS; ++i)
                {
                    healed += VerifyOneHookEntry(&vault->hooks[i], FALSE);
                }
                LeaveSpinLock();
                return healed;
            }
        }
    }


    if (g_hooks.pItems != NULL)
    {
        for (i = 0; i < g_hooks.size; ++i)
        {
            healed += VerifyOneHookEntry(&g_hooks.pItems[i], checkProtPages);
        }
    }
    LeaveSpinLock();
    return healed;
}


UINT WINAPI MH_VerifyAndHealAll(VOID)
{
    return MH_VerifyAndHealEx(TRUE);
}




UINT WINAPI MH_VerifyAndHealShard(UINT shardIdx, UINT shardCount, BOOL checkProtPages)
{
    UINT healed = 0;
    if (shardCount == 0) shardCount = 1;
    shardIdx %= shardCount;

    if (InterlockedCompareExchange(&g_isLocked, 0, 0) != 0)
        return 0;

    InterlockedIncrement(&g_mhShardActive);
    if (InterlockedCompareExchange(&g_isLocked, 0, 0) != 0)
    {
        InterlockedDecrement(&g_mhShardActive);
        return 0;
    }

    LONG seq1 = InterlockedCompareExchange(&g_mhVaultSeq, 0, 0);
    if ((seq1 & 1) != 0)
        goto shard_out;

    SIZE_T vaultSize = 0;
    MH_SEALED_VAULT *vault = MH_GetSealedVault(&vaultSize);
    if (vault == NULL || vaultSize < sizeof(MH_SEALED_VAULT) || vault->magic != MH_SEALED_MAGIC)
        goto shard_out;

    UINT hcnt = vault->hookCount;
    if (hcnt > MH_MAX_SEALED_HOOKS) hcnt = MH_MAX_SEALED_HOOKS;
    for (UINT i = shardIdx; i < hcnt; i += shardCount)
    {
        if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) != seq1
            || InterlockedCompareExchange(&g_isLocked, 0, 0) != 0)
            goto shard_out;
        healed += VerifyOneHookEntry(&vault->hooks[i], FALSE);
    }

    if (checkProtPages)
    {
        LONG scnt = vault->protPageCount;
        if (scnt < 0) scnt = 0;
        if (scnt > MAX_PROTECTED_PAGES) scnt = MAX_PROTECTED_PAGES;
        for (LONG p = (LONG)shardIdx; p < scnt; p += (LONG)shardCount)
        {
            if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) != seq1
                || InterlockedCompareExchange(&g_isLocked, 0, 0) != 0)
                goto shard_out;
            ULONG_PTR pg = vault->protPages[p];
            MEMORY_BASIC_INFORMATION pmbi;
            if (pg != 0 && lt_vm_query((LPCVOID)pg, &pmbi, sizeof(pmbi)) && pmbi.State == MEM_COMMIT
                && !(pmbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) && IsWritableProtect(pmbi.Protect))
            {
                DWORD pTmp = 0;
                if (lt_vm_protect((LPVOID)pg, 0x1000u, PAGE_EXECUTE_READ, &pTmp))
                    healed++;
            }
        }
        UINT bcnt = vault->blockCount;
        if (bcnt > MH_MAX_SEALED_BLKS) bcnt = MH_MAX_SEALED_BLKS;
        for (UINT b = shardIdx; b < bcnt; b += shardCount)
        {
            if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) != seq1
                || InterlockedCompareExchange(&g_isLocked, 0, 0) != 0)
                goto shard_out;
            ULONG_PTR bLo = vault->blockBases[b];
            MEMORY_BASIC_INFORMATION bmbi;
            if (bLo != 0 && lt_vm_query((LPCVOID)bLo, &bmbi, sizeof(bmbi)) && bmbi.State == MEM_COMMIT
                && (bmbi.Protect & 0xFFu) != PAGE_EXECUTE_READ)
            {
                DWORD bTmp = 0;
                if (lt_vm_protect((LPVOID)bLo, 0x1000u, PAGE_EXECUTE_READ, &bTmp))
                    healed++;
            }
        }
    }

shard_out:
    InterlockedDecrement(&g_mhShardActive);
    return healed;
}


BOOL WINAPI MH_WasVaultTruncated(VOID)
{
    MH_SEALED_VAULT *vault = MH_GetSealedVault(NULL);
    return (vault != NULL && vault->magic == MH_SEALED_MAGIC) ? vault->truncated : FALSE;
}


BOOL WINAPI MH_IsProtectedRange(LPCVOID addr, SIZE_T size)
{
    ULONG_PTR lo, hi;
    LONG cnt, i;
    if (addr == NULL)
        return FALSE;
    lo = (ULONG_PTR)addr;
    hi = lo + (size > 0 ? size : 1);
    if (hi < lo) hi = ~(ULONG_PTR)0;

    {
        ULONG_PTR aLo = (ULONG_PTR)&g_mhRoAnchor;
        ULONG_PTR aHi = aLo + sizeof(g_mhRoAnchor);
        if (lo < aHi && hi > aLo)
            return TRUE;
    }

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        LONG seq1 = InterlockedCompareExchange(&g_mhVaultSeq, 0, 0);
        if ((seq1 & 1) != 0)
        {
            YieldProcessor();
            continue;
        }
        SIZE_T vaultSize = 0;
        MH_SEALED_VAULT *vault = MH_GetSealedVault(&vaultSize);
        BOOL hit = FALSE;
        if (vault != NULL && vaultSize > 0)
        {
            ULONG_PTR vLo = (ULONG_PTR)vault;
            ULONG_PTR vHi = vLo + vaultSize;
            if (lo < vHi && hi > vLo)
                return TRUE;
            if (vault->magic == MH_SEALED_MAGIC)
            {
                LONG scnt = vault->protPageCount;
                if (scnt < 0) scnt = 0;
                if (scnt > MAX_PROTECTED_PAGES) scnt = MAX_PROTECTED_PAGES;
                for (i = 0; i < scnt; ++i)
                {
                    ULONG_PTR pLo = vault->protPages[i];
                    ULONG_PTR pHi = pLo + 0x1000u;
                    if (lo < pHi && hi > pLo)
                    {
                        hit = TRUE;
                        break;
                    }
                }
                if (!hit)
                {
                    for (UINT b = 0; b < vault->blockCount && b < MH_MAX_SEALED_BLKS; ++b)
                    {
                        ULONG_PTR bLo = vault->blockBases[b];
                        if (bLo != 0 && lo < (bLo + 0x1000u) && hi > bLo)
                        {
                            hit = TRUE;
                            break;
                        }
                    }
                }
            }
        }
        MemoryBarrier();
        if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) == seq1)
        {
            if (hit) return TRUE;
            break;
        }
    }

    cnt = InterlockedCompareExchange(&g_protPageCount, 0, 0);
    if (cnt < 0) cnt = 0;
    if (cnt > MAX_PROTECTED_PAGES) cnt = MAX_PROTECTED_PAGES;
    for (i = 0; i < cnt; ++i)
    {
        ULONG_PTR pLo = g_protPages[i];
        ULONG_PTR pHi = pLo + 0x1000u;
        if (lo < pHi && hi > pLo)
            return TRUE;
    }
    return IsInMinHookBuffers(addr, size);
}


BOOL WINAPI MH_IsOwnHookTarget(LPCVOID addr, SIZE_T size)
{
    ULONG_PTR lo, hi;
    UINT i;
    BOOL hit = FALSE;
    if (addr == NULL)
        return FALSE;
    lo = (ULONG_PTR)addr;
    hi = lo + (size > 0 ? size : 1);
    if (hi < lo) hi = ~(ULONG_PTR)0;

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        LONG seq1 = InterlockedCompareExchange(&g_mhVaultSeq, 0, 0);
        if ((seq1 & 1) != 0)
        {
            YieldProcessor();
            continue;
        }
        MH_SEALED_VAULT *vault = MH_GetSealedVault(NULL);
        BOOL vhit = FALSE;
        if (vault != NULL && vault->magic == MH_SEALED_MAGIC)
        {
            UINT hcnt = vault->hookCount;
            if (hcnt > MH_MAX_SEALED_HOOKS) hcnt = MH_MAX_SEALED_HOOKS;
            for (i = 0; i < hcnt; ++i)
            {
                const HOOK_ENTRY *pHook = &vault->hooks[i];
                ULONG_PTR hLo, hHi;
                if (!pHook->isEnabled || pHook->pTarget == NULL)
                    continue;
                hLo = (ULONG_PTR)pHook->pTarget - (pHook->patchAbove ? sizeof(JMP_REL) : 0);
                hHi = (ULONG_PTR)pHook->pTarget + (pHook->patchSize > 24 ? pHook->patchSize : 24);
                if (lo < hHi && hi > hLo)
                {
                    vhit = TRUE;
                    break;
                }
            }
        }
        MemoryBarrier();
        if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) == seq1)
        {
            if (vhit) return TRUE;
            break;
        }
    }

    EnterSpinLock();
    if (g_hHeap != NULL && g_hooks.pItems != NULL)
    {
        for (i = 0; i < g_hooks.size; ++i)
        {
            PHOOK_ENTRY pHook = &g_hooks.pItems[i];
            ULONG_PTR hLo, hHi;
            if (!pHook->isEnabled || pHook->pTarget == NULL)
                continue;
            hLo = (ULONG_PTR)pHook->pTarget - (pHook->patchAbove ? sizeof(JMP_REL) : 0);
            hHi = (ULONG_PTR)pHook->pTarget + (pHook->patchSize > 24 ? pHook->patchSize : 24);
            if (lo < hHi && hi > hLo)
            {
                hit = TRUE;
                break;
            }
        }
    }
    LeaveSpinLock();
    return hit;
}


BOOL WINAPI MH_IsTrampolineAddress(LPCVOID addr)
{
    ULONG_PTR ip = (ULONG_PTR)addr;
    if (addr == NULL)
        return FALSE;

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        LONG seq1 = __atomic_load_n(&g_mhVaultSeq, __ATOMIC_ACQUIRE);
        if ((seq1 & 1) != 0)
        {
            YieldProcessor();
            continue;
        }
        MH_SEALED_VAULT *vault = MH_GetSealedVault(NULL);
        BOOL hit = FALSE;
        BOOL authoritative = FALSE;
        if (vault != NULL && vault->magic == MH_SEALED_MAGIC)
        {
            UINT bcnt = vault->blockCount;
            if (bcnt > MH_MAX_SEALED_BLKS) bcnt = MH_MAX_SEALED_BLKS;
            authoritative = (!vault->truncated && bcnt < MH_MAX_SEALED_BLKS);
            if (bcnt > 0)
            {
                ULONG_PTR loBound = vault->blockBases[0];
                ULONG_PTR hiBound = vault->blockBases[bcnt - 1] + 0x1000u;
                if (ip >= loBound && ip < hiBound)
                {
                    UINT lo = 0, hi = bcnt;
                    while (lo < hi)
                    {
                        UINT mid = lo + ((hi - lo) >> 1);
                        ULONG_PTR bLo = vault->blockBases[mid];
                        if (ip < bLo)
                            hi = mid;
                        else if (ip >= (bLo + 0x1000u))
                            lo = mid + 1;
                        else
                        {
                            hit = TRUE;
                            break;
                        }
                    }
                }
            }
        }
        if (__atomic_load_n(&g_mhVaultSeq, __ATOMIC_ACQUIRE) == seq1)
        {
            if (hit || authoritative)
                return hit;
            break;
        }
    }
    return IsInMinHookBuffers(addr, 1);
}


BOOL WINAPI MH_IsOwnDetourFunction(LPCVOID fnEntry)
{
    UINT i;
    if (fnEntry == NULL)
        return FALSE;

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        LONG seq1 = InterlockedCompareExchange(&g_mhVaultSeq, 0, 0);
        if ((seq1 & 1) != 0)
        {
            YieldProcessor();
            continue;
        }
        MH_SEALED_VAULT *vault = MH_GetSealedVault(NULL);
        BOOL vhit = FALSE;
        BOOL authoritative = FALSE;
        if (vault != NULL && vault->magic == MH_SEALED_MAGIC)
        {
            UINT hcnt = vault->hookCount;
            authoritative = !vault->truncated;
            if (hcnt > MH_MAX_SEALED_HOOKS) hcnt = MH_MAX_SEALED_HOOKS;
            for (i = 0; i < hcnt; ++i)
            {
                if (vault->hooks[i].pRealDetour == fnEntry)
                {
                    vhit = TRUE;
                    break;
                }
            }
        }
        MemoryBarrier();
        if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) == seq1)
        {
            if (vhit || authoritative)
                return vhit;
            break;
        }
    }

    for (int sp = 0; sp < 64; ++sp)
    {
        if (TryEnterSpinLock())
        {
            BOOL hit = FALSE;
            if (g_hHeap != NULL && g_hooks.pItems != NULL)
            {
                for (i = 0; i < g_hooks.size; ++i)
                {
                    if (g_hooks.pItems[i].pRealDetour == fnEntry)
                    {
                        hit = TRUE;
                        break;
                    }
                }
            }
            LeaveSpinLock();
            return hit;
        }
        YieldProcessor();
    }
    return FALSE;
}


static ULONG_PTR TranslateHookTrampolineIP(const HOOK_ENTRY *pHook, ULONG_PTR ip)
{
    ULONG_PTR tBase, off, trampEnd;
    UINT n, k;
    if (pHook == NULL || pHook->pTarget == NULL || pHook->pTrampoline == NULL)
        return 0;
    tBase = (ULONG_PTR)pHook->pTrampoline;
    if (ip < tBase || (ip - tBase) >= MEMORY_SLOT_SIZE)
        return 0;

#if defined(_M_X64) || defined(__x86_64__)
    if (pHook->pDetour != NULL)
    {
        ULONG_PTR rBase = (ULONG_PTR)pHook->pDetour;
        if (rBase >= tBase && rBase < (tBase + MEMORY_SLOT_SIZE)
            && ip >= rBase && (ip - rBase) < sizeof(JMP_ABS))
        {
            return (ULONG_PTR)pHook->pTarget;
        }
    }
#endif

    off = ip - tBase;
    trampEnd = MEMORY_SLOT_SIZE;
#if defined(_M_X64) || defined(__x86_64__)
    if (pHook->pDetour != NULL)
    {
        ULONG_PTR rBase = (ULONG_PTR)pHook->pDetour;
        if (rBase > tBase && (rBase - tBase) <= MEMORY_SLOT_SIZE)
            trampEnd = rBase - tBase;
    }
#endif
    if (off >= trampEnd)
        return (ULONG_PTR)pHook->pTarget;

    n = pHook->nIP;
    if (n == 0)
        return (ULONG_PTR)pHook->pTarget;
    if (n > ARRAYSIZE(pHook->newIPs))
        n = ARRAYSIZE(pHook->newIPs);

    for (k = 0; k < n; ++k)
    {
        ULONG_PTR curNew = pHook->newIPs[k];
        ULONG_PTR nextNew = (k + 1u < n) ? (ULONG_PTR)pHook->newIPs[k + 1u] : trampEnd;
        ULONG_PTR curOld = pHook->oldIPs[k];
        if (nextNew <= curNew)
            continue;
        if (off >= curNew && off < nextNew)
        {
            ULONG_PTR instLen = nextNew - curNew;
#if defined(_M_X64) || defined(__x86_64__)



            if (instLen == sizeof(CALL_ABS)
                && (curNew + 8u) <= MEMORY_SLOT_SIZE
                && pHook->expectedSlot[curNew + 0u] == 0xFFu
                && pHook->expectedSlot[curNew + 1u] == 0x15u
                && pHook->expectedSlot[curNew + 6u] == 0xEBu
                && pHook->expectedSlot[curNew + 7u] == 0x08u)
            {
                if (off >= curNew + 6u)
                {
                    ULONG_PTR postCallOld = (k + 1u < n)
                        ? (ULONG_PTR)pHook->oldIPs[k + 1u]
                        : (curOld + sizeof(CALL_REL));
                    return (ULONG_PTR)pHook->pTarget + postCallOld;
                }
                return (ULONG_PTR)pHook->pTarget + curOld;
            }
#endif
            if (k + 1u < n)
            {
                ULONG_PTR nextOld = pHook->oldIPs[k + 1u];
                if (nextOld > curOld && (nextOld - curOld) == instLen)
                    return (ULONG_PTR)pHook->pTarget + curOld + (off - curNew);
            }
            return (ULONG_PTR)pHook->pTarget + curOld;
        }
    }
    return (ULONG_PTR)pHook->pTarget;
}


LPCVOID WINAPI MH_TranslateTrampolineIP(LPCVOID addr)
{
    ULONG_PTR ip = (ULONG_PTR)addr;
    UINT i;
    if (addr == NULL || !MH_IsTrampolineAddress(addr))
        return addr;

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        LONG seq1 = InterlockedCompareExchange(&g_mhVaultSeq, 0, 0);
        if ((seq1 & 1) != 0)
        {
            YieldProcessor();
            continue;
        }
        MH_SEALED_VAULT *vault = MH_GetSealedVault(NULL);
        ULONG_PTR mapped = 0;
        if (vault != NULL && vault->magic == MH_SEALED_MAGIC)
        {
            UINT hcnt = vault->hookCount;
            if (hcnt > MH_MAX_SEALED_HOOKS) hcnt = MH_MAX_SEALED_HOOKS;
            for (i = 0; i < hcnt; ++i)
            {
                const HOOK_ENTRY *pHook = &vault->hooks[i];
                ULONG_PTR tBase = (ULONG_PTR)pHook->pTrampoline;
                if (tBase != 0 && ip >= tBase && (ip - tBase) < MEMORY_SLOT_SIZE)
                {
                    mapped = TranslateHookTrampolineIP(pHook, ip);
                    break;
                }
            }
        }
        MemoryBarrier();
        if (InterlockedCompareExchange(&g_mhVaultSeq, 0, 0) == seq1)
        {
            if (mapped != 0)
                return (LPCVOID)mapped;
            break;
        }
    }

    for (int sp = 0; sp < 64; ++sp)
    {
        if (TryEnterSpinLock())
        {
            ULONG_PTR mapped = 0;
            if (g_hHeap != NULL && g_hooks.pItems != NULL)
            {
                for (i = 0; i < g_hooks.size; ++i)
                {
                    const HOOK_ENTRY *pHook = &g_hooks.pItems[i];
                    ULONG_PTR tBase = (ULONG_PTR)pHook->pTrampoline;
                    if (tBase != 0 && ip >= tBase && (ip - tBase) < MEMORY_SLOT_SIZE)
                    {
                        mapped = TranslateHookTrampolineIP(pHook, ip);
                        break;
                    }
                }
            }
            LeaveSpinLock();
            return mapped != 0 ? (LPCVOID)mapped : addr;
        }
        YieldProcessor();
    }
    return addr;
}
