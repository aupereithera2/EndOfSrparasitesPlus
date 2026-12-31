



























#pragma once


#if defined(_M_X64) || defined(__x86_64__)
    #define MEMORY_SLOT_SIZE 64
#else
    #define MEMORY_SLOT_SIZE 32
#endif

VOID   InitializeBuffer(VOID);
VOID   UninitializeBuffer(VOID);
LPVOID AllocateBuffer(LPVOID pOrigin);
VOID   FreeBuffer(LPVOID pBuffer);
BOOL   IsExecutableAddress(LPVOID pAddress);
BOOL   UnsealBufferBlock(LPVOID pBuffer);
BOOL   SealBufferBlock(LPVOID pBuffer);
UINT   SealAllBuffers(VOID);
BOOL   IsInMinHookBuffers(LPCVOID pAddress, SIZE_T size);
UINT   GetMinHookBlockSnapshot(ULONG_PTR *outBases, UINT maxCount);
