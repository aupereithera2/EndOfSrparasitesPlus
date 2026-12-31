



























#include <windows.h>
#include "../../lt_vm_sys.h"
#include "buffer.h"


#define MEMORY_BLOCK_SIZE 0x1000


#define MAX_MEMORY_RANGE 0x40000000


#define PAGE_EXECUTE_FLAGS \
    (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)

#define PAGE_WRITE_FLAGS \
    (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)


typedef struct _MEMORY_SLOT
{
    union
    {
        struct _MEMORY_SLOT *pNext;
        UINT8 buffer[MEMORY_SLOT_SIZE];
    };
} MEMORY_SLOT, *PMEMORY_SLOT;


typedef struct _MEMORY_BLOCK
{
    struct _MEMORY_BLOCK *pNext;
    PMEMORY_SLOT pFree;
    UINT usedCount;
} MEMORY_BLOCK, *PMEMORY_BLOCK;






static PMEMORY_BLOCK g_pMemoryBlocks;



#define MAX_BLOCK_SNAPSHOTS 256
static volatile ULONG_PTR g_blockBases[MAX_BLOCK_SNAPSHOTS];

static VOID TrackBlockBase(ULONG_PTR base)
{
    UINT i;
    if (base == 0) return;
    for (i = 0; i < MAX_BLOCK_SNAPSHOTS; ++i)
    {
        if (InterlockedCompareExchangePointer((PVOID volatile *)&g_blockBases[i], (PVOID)base, NULL) == NULL)
            return;
    }
}

static VOID UntrackBlockBase(ULONG_PTR base)
{
    UINT i;
    if (base == 0) return;
    for (i = 0; i < MAX_BLOCK_SNAPSHOTS; ++i)
    {
        if ((ULONG_PTR)g_blockBases[i] == base)
            InterlockedExchangePointer((PVOID volatile *)&g_blockBases[i], NULL);
    }
}


VOID InitializeBuffer(VOID)
{

}


VOID UninitializeBuffer(VOID)
{
    PMEMORY_BLOCK pBlock = g_pMemoryBlocks;
    g_pMemoryBlocks = NULL;

    for (UINT i = 0; i < MAX_BLOCK_SNAPSHOTS; ++i)
    {
        InterlockedExchangePointer((PVOID volatile *)&g_blockBases[i], NULL);
    }

    while (pBlock)
    {
        PMEMORY_BLOCK pNext = pBlock->pNext;
        lt_vm_free(pBlock, 0, MEM_RELEASE);
        pBlock = pNext;
    }
}


#if defined(_M_X64) || defined(__x86_64__)
static LPVOID FindPrevFreeRegion(LPVOID pAddress, LPVOID pMinAddr, DWORD dwAllocationGranularity)
{
    ULONG_PTR tryAddr = (ULONG_PTR)pAddress;


    tryAddr -= tryAddr % dwAllocationGranularity;


    tryAddr -= dwAllocationGranularity;

    while (tryAddr >= (ULONG_PTR)pMinAddr)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (lt_vm_query((LPVOID)tryAddr, &mbi, sizeof(mbi)) == 0)
            break;

        if (mbi.State == MEM_FREE)
            return (LPVOID)tryAddr;

        if ((ULONG_PTR)mbi.AllocationBase < dwAllocationGranularity)
            break;

        tryAddr = (ULONG_PTR)mbi.AllocationBase - dwAllocationGranularity;
    }

    return NULL;
}
#endif


#if defined(_M_X64) || defined(__x86_64__)
static LPVOID FindNextFreeRegion(LPVOID pAddress, LPVOID pMaxAddr, DWORD dwAllocationGranularity)
{
    ULONG_PTR tryAddr = (ULONG_PTR)pAddress;


    tryAddr -= tryAddr % dwAllocationGranularity;


    tryAddr += dwAllocationGranularity;

    while (tryAddr <= (ULONG_PTR)pMaxAddr)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (lt_vm_query((LPVOID)tryAddr, &mbi, sizeof(mbi)) == 0)
            break;

        if (mbi.State == MEM_FREE)
            return (LPVOID)tryAddr;

        tryAddr = (ULONG_PTR)mbi.BaseAddress + mbi.RegionSize;


        tryAddr += dwAllocationGranularity - 1;
        tryAddr -= tryAddr % dwAllocationGranularity;
    }

    return NULL;
}
#endif


static PMEMORY_BLOCK GetMemoryBlock(LPVOID pOrigin)
{
    PMEMORY_BLOCK pBlock;
#if defined(_M_X64) || defined(__x86_64__)
    ULONG_PTR minAddr;
    ULONG_PTR maxAddr;

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    minAddr = (ULONG_PTR)si.lpMinimumApplicationAddress;
    maxAddr = (ULONG_PTR)si.lpMaximumApplicationAddress;


    if ((ULONG_PTR)pOrigin > MAX_MEMORY_RANGE && minAddr < (ULONG_PTR)pOrigin - MAX_MEMORY_RANGE)
        minAddr = (ULONG_PTR)pOrigin - MAX_MEMORY_RANGE;

    if (maxAddr > (ULONG_PTR)pOrigin + MAX_MEMORY_RANGE)
        maxAddr = (ULONG_PTR)pOrigin + MAX_MEMORY_RANGE;


    maxAddr -= MEMORY_BLOCK_SIZE - 1;
#endif


    for (pBlock = g_pMemoryBlocks; pBlock != NULL; pBlock = pBlock->pNext)
    {
#if defined(_M_X64) || defined(__x86_64__)

        if ((ULONG_PTR)pBlock < minAddr || (ULONG_PTR)pBlock >= maxAddr)
            continue;
#endif

        if (pBlock->pFree != NULL)
        {


            if (!UnsealBufferBlock(pBlock))
                continue;
            return pBlock;
        }
    }

#if defined(_M_X64) || defined(__x86_64__)

    {
        LPVOID pAlloc = pOrigin;
        while ((ULONG_PTR)pAlloc >= minAddr)
        {
            pAlloc = FindPrevFreeRegion(pAlloc, (LPVOID)minAddr, si.dwAllocationGranularity);
            if (pAlloc == NULL)
                break;

            pBlock = (PMEMORY_BLOCK)lt_vm_alloc(
                pAlloc, MEMORY_BLOCK_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (pBlock != NULL)
                break;
        }
    }


    if (pBlock == NULL)
    {
        LPVOID pAlloc = pOrigin;
        while ((ULONG_PTR)pAlloc <= maxAddr)
        {
            pAlloc = FindNextFreeRegion(pAlloc, (LPVOID)maxAddr, si.dwAllocationGranularity);
            if (pAlloc == NULL)
                break;

            pBlock = (PMEMORY_BLOCK)lt_vm_alloc(
                pAlloc, MEMORY_BLOCK_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (pBlock != NULL)
                break;
        }
    }
#else

    pBlock = (PMEMORY_BLOCK)lt_vm_alloc(
        NULL, MEMORY_BLOCK_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#endif

    if (pBlock != NULL)
    {

        PMEMORY_SLOT pSlot = (PMEMORY_SLOT)pBlock + 1;
        pBlock->pFree = NULL;
        pBlock->usedCount = 0;
        do
        {
            pSlot->pNext = pBlock->pFree;
            pBlock->pFree = pSlot;
            pSlot++;
        } while ((ULONG_PTR)pSlot - (ULONG_PTR)pBlock <= MEMORY_BLOCK_SIZE - MEMORY_SLOT_SIZE);

        pBlock->pNext = g_pMemoryBlocks;
        g_pMemoryBlocks = pBlock;
        TrackBlockBase((ULONG_PTR)pBlock);
    }

    return pBlock;
}


LPVOID AllocateBuffer(LPVOID pOrigin)
{
    PMEMORY_SLOT  pSlot;
    PMEMORY_BLOCK pBlock = GetMemoryBlock(pOrigin);
    if (pBlock == NULL)
        return NULL;


    pSlot = pBlock->pFree;
    pBlock->pFree = pSlot->pNext;
    pBlock->usedCount++;
#ifdef _DEBUG

    memset(pSlot, 0xCC, sizeof(MEMORY_SLOT));
#endif
    return pSlot;
}


VOID FreeBuffer(LPVOID pBuffer)
{
    PMEMORY_BLOCK pBlock = g_pMemoryBlocks;
    PMEMORY_BLOCK pPrev = NULL;
    ULONG_PTR pTargetBlock = ((ULONG_PTR)pBuffer / MEMORY_BLOCK_SIZE) * MEMORY_BLOCK_SIZE;

    while (pBlock != NULL)
    {
        if ((ULONG_PTR)pBlock == pTargetBlock)
        {
            PMEMORY_SLOT pSlot = (PMEMORY_SLOT)pBuffer;
            if (!UnsealBufferBlock(pBlock))
                break;
#ifdef _DEBUG

            memset(pSlot, 0x00, sizeof(MEMORY_SLOT));
#endif

            pSlot->pNext = pBlock->pFree;
            pBlock->pFree = pSlot;
            pBlock->usedCount--;


            if (pBlock->usedCount == 0)
            {
                if (pPrev)
                {
                    if (!UnsealBufferBlock(pPrev))
                    {
                        SealBufferBlock(pBlock);
                        break;
                    }
                    pPrev->pNext = pBlock->pNext;
                    SealBufferBlock(pPrev);
                }
                else
                    g_pMemoryBlocks = pBlock->pNext;

                UntrackBlockBase((ULONG_PTR)pBlock);
                lt_vm_free(pBlock, 0, MEM_RELEASE);
            }
            else
            {
                SealBufferBlock(pBlock);
            }

            break;
        }

        pPrev = pBlock;
        pBlock = pBlock->pNext;
    }
}


BOOL IsExecutableAddress(LPVOID pAddress)
{
    MEMORY_BASIC_INFORMATION mi;
    return lt_vm_query(pAddress, &mi, sizeof(mi)) && mi.State == MEM_COMMIT &&
           (mi.Protect & PAGE_EXECUTE_FLAGS) && !(mi.Protect & (PAGE_NOACCESS | PAGE_GUARD));
}


BOOL UnsealBufferBlock(LPVOID pBuffer)
{
    DWORD oldProtect = 0;
    ULONG_PTR pBlockBase;
    if (pBuffer == NULL)
        return FALSE;
    pBlockBase = ((ULONG_PTR)pBuffer / MEMORY_BLOCK_SIZE) * MEMORY_BLOCK_SIZE;
    return lt_vm_protect((LPVOID)pBlockBase, MEMORY_BLOCK_SIZE, PAGE_EXECUTE_READWRITE, &oldProtect);
}


BOOL SealBufferBlock(LPVOID pBuffer)
{
    DWORD oldProtect = 0;
    ULONG_PTR pBlockBase;
    if (pBuffer == NULL)
        return FALSE;
    pBlockBase = ((ULONG_PTR)pBuffer / MEMORY_BLOCK_SIZE) * MEMORY_BLOCK_SIZE;
    if (!lt_vm_protect((LPVOID)pBlockBase, MEMORY_BLOCK_SIZE, PAGE_EXECUTE_READ, &oldProtect))
        return FALSE;
    FlushInstructionCache(GetCurrentProcess(), (LPCVOID)pBlockBase, MEMORY_BLOCK_SIZE);
    return TRUE;
}


UINT SealAllBuffers(VOID)
{
    UINT healed = 0;
    PMEMORY_BLOCK pBlock = g_pMemoryBlocks;
    while (pBlock != NULL)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (!lt_vm_query(pBlock, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
            break;
        {
            DWORD baseProt = mbi.Protect & 0xFFu;
            int unreadable = (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0;
            if (baseProt != PAGE_EXECUTE_READ || unreadable)
            {
                DWORD oldProtect = 0;
                if (lt_vm_protect(pBlock, MEMORY_BLOCK_SIZE, PAGE_EXECUTE_READ, &oldProtect))
                {
                    FlushInstructionCache(GetCurrentProcess(), pBlock, MEMORY_BLOCK_SIZE);
                    healed++;
                }
                else if (unreadable)
                {
                    break;
                }
            }
        }
        pBlock = pBlock->pNext;
    }
    return healed;
}


BOOL IsInMinHookBuffers(LPCVOID pAddress, SIZE_T size)
{
    ULONG_PTR lo, hi;
    UINT i;
    if (pAddress == NULL)
        return FALSE;
    lo = (ULONG_PTR)pAddress;
    hi = lo + (size > 0 ? size : 1);
    if (hi < lo) hi = ~(ULONG_PTR)0;
    for (i = 0; i < MAX_BLOCK_SNAPSHOTS; ++i)
    {
        ULONG_PTR bLo = (ULONG_PTR)g_blockBases[i];
        if (bLo == 0)
            continue;
        if (lo < (bLo + MEMORY_BLOCK_SIZE) && hi > bLo)
            return TRUE;
    }
    return FALSE;
}


UINT GetMinHookBlockSnapshot(ULONG_PTR *outBases, UINT maxCount)
{
    UINT cnt = 0;
    UINT i;
    if (outBases == NULL || maxCount == 0)
        return 0;
    for (i = 0; i < MAX_BLOCK_SNAPSHOTS && cnt < maxCount; ++i)
    {
        ULONG_PTR b = (ULONG_PTR)g_blockBases[i];
        if (b != 0)
            outBases[cnt++] = b;
    }
    return cnt;
}
