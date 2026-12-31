package javax.auper.endofsrparasites;

import java.io.ByteArrayOutputStream;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.locks.LockSupport;












final class InterpreterDispatchHook$$Lambda$0
{
    private static final boolean IS_X64 = "amd64".equals(System.getProperty("os.arch"))
            || "x86_64".equals(System.getProperty("os.arch"));


    private static final int NUM_STATES = 10;
    private static final int NUM_OPCODES = 256;
    private static final int TOTAL_SLOTS = NUM_STATES * NUM_OPCODES;
    private static final int TABLE_BYTES = TOTAL_SLOTS * 8;
    private static final int ITOS = 4;
    private static final int LTOS = 5;
    private static final int FTOS = 6;
    private static final int DTOS = 7;
    private static final int VTOS = 9;


    static final int RET_VOID = 0;
    static final int RET_ZERO_INT = 1;
    static final int RET_TRUE_BOOL = 2;
    static final int RET_ZERO_LONG = 3;
    static final int RET_ZERO_FLOAT = 4;
    static final int RET_ZERO_DOUBLE = 5;
    static final int RET_FLOAT_20 = 6;
    static final int RET_PASSTHROUGH = 7;


    private static final int HASH_SLOTS = 1 << 16;
    private static final int HASH_MASK = HASH_SLOTS - 1;
    private static final int HASH_SLOT_BYTES = 16;
    private static final int HASH_TABLE_BYTES = HASH_SLOTS * HASH_SLOT_BYTES;
    private static final int MAX_PROBE = 32;


    private static final int[] HOOK_OPCODES = new int[]{

            0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E,
            0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6,

            0xA7, 0xAA, 0xAB,

            0xB3,

            0xB6, 0xB7, 0xB8, 0xB9, 0xBA,

            0xBF,

            0xC6, 0xC7, 0xC8
    };

    private static final int INSTALL_OK = 1;
    private static final int INSTALL_RETRYABLE = 0;
    private static final int INSTALL_FATAL = -1;

    private static final Object LOCK = new Object();

    private static volatile boolean active;
    private static volatile boolean initFailed;
    private static int transientFailures;
    private static volatile int registeredCount;
    private static volatile long hashTableBase;
    private static volatile long stubPage;
    private static volatile long activeTableBase;
    private static volatile long normalTableBase;
    private static volatile int[] patchedSlotIndices;
    private static volatile long[] patchedOrigHandlers;
    private static volatile long[] patchedStubHandlers;
    private static volatile long retHandlerVoid;
    private static volatile long retHandlerInt;
    private static volatile long retHandlerLong;
    private static volatile long retHandlerFloat;
    private static volatile long retHandlerDouble;
    private static volatile int methodFrameOffset;

    private InterpreterDispatchHook$$Lambda$0()
    {
    }


    private static int sampleZeroLocalsMethod(int x)
    {
        return x + 1;
    }

    static final boolean isActive()
    {
        return active;
    }

    private static final int retKindFor(char returnTypeChar, boolean returnTrueBool)
    {
        switch (returnTypeChar)
        {
            case 'V':
                return RET_VOID;
            case 'Z':
                return returnTrueBool ? RET_TRUE_BOOL : RET_ZERO_INT;
            case 'B':
            case 'C':
            case 'S':
            case 'I':
                return RET_ZERO_INT;
            case 'J':
                return RET_ZERO_LONG;
            case 'F':
                return RET_ZERO_FLOAT;
            case 'D':
                return RET_ZERO_DOUBLE;
            default:
                return -1;
        }
    }





    static final boolean registerMethod(long methodPtr, char returnTypeChar, boolean returnTrueBool)
    {
        int retKind = retKindFor(returnTypeChar, returnTrueBool);
        if (retKind < 0)
        {
            return false;
        }
        return registerMethodWithKind(methodPtr, retKind);
    }

    static final boolean registerMethodWithKind(long methodPtr, int retKind)
    {
        if (!IS_X64 || initFailed || methodPtr <= 0x10000L || (methodPtr & 7L) != 0L || retKind < 0 || retKind > RET_PASSTHROUGH)
        {
            return false;
        }
        synchronized (LOCK)
        {
            if (initFailed)
            {
                return false;
            }
            long table = hashTableBase;
            if (table == 0L)
            {
                long allocated = boot_DirectMemory$$Lambda$0.directAllocateMemory(HASH_TABLE_BYTES);
                if (allocated == 0L)
                {
                    initFailed = true;
                    return false;
                }
                boot_DirectMemory$$Lambda$0.directSetMemory(allocated, HASH_TABLE_BYTES, (byte) 0);
                boot_DirectMemory$$Lambda$0.directFullFence();
                hashTableBase = allocated;
                table = allocated;
            }
            int idx = hashSlot(methodPtr);
            for (int probe = 0; probe < MAX_PROBE; probe++)
            {
                long slotAddr = table + (long) idx * HASH_SLOT_BYTES;
                long cur = boot_DirectMemory$$Lambda$0.directGetLong(slotAddr);
                if (cur == methodPtr)
                {
                    if ((int) boot_DirectMemory$$Lambda$0.directGetLong(slotAddr + 8L) != retKind)
                    {
                        boot_DirectMemory$$Lambda$0.directPutLongVolatile(slotAddr + 8L, retKind);
                    }
                    return true;
                }
                if (cur == 0L)
                {
                    boot_DirectMemory$$Lambda$0.directPutLong(slotAddr + 8L, retKind);
                    boot_DirectMemory$$Lambda$0.directPutLongVolatile(slotAddr, methodPtr);
                    registeredCount++;
                    return true;
                }
                idx = (idx + 1) & HASH_MASK;
            }
            return false;
        }
    }

    static final void unregisterMethod(long methodPtr)
    {
        if (!IS_X64 || hashTableBase == 0L || methodPtr <= 0x10000L || (methodPtr & 7L) != 0L)
        {
            return;
        }
        synchronized (LOCK)
        {
            long table = hashTableBase;
            if (table == 0L) return;
            int idx = hashSlot(methodPtr);
            for (int probe = 0; probe < MAX_PROBE; probe++)
            {
                long slotAddr = table + (long) idx * HASH_SLOT_BYTES;
                long cur = boot_DirectMemory$$Lambda$0.directGetLong(slotAddr);
                if (cur == methodPtr)
                {
                    boot_DirectMemory$$Lambda$0.directPutLongVolatile(slotAddr + 8L, RET_PASSTHROUGH);
                    return;
                }
                if (cur == 0L) return;
                idx = (idx + 1) & HASH_MASK;
            }
        }
    }

    private static final int hashSlot(long methodPtr)
    {
        return (int) (((methodPtr >>> 4) ^ (methodPtr >>> 16)) & HASH_MASK);
    }


    static final boolean activateIfNeeded()
    {
        if (active)
        {
            return true;
        }
        if (!IS_X64 || initFailed || hashTableBase == 0L || registeredCount <= 0)
        {
            return false;
        }
        synchronized (LOCK)
        {
            if (active)
            {
                return true;
            }
            if (initFailed || hashTableBase == 0L || registeredCount <= 0)
            {
                return false;
            }
            try
            {
                int res = installDispatchHooksLocked();
                if (res == INSTALL_OK)
                {
                    active = true;
                    return true;
                }
                if (res == INSTALL_FATAL || ++transientFailures >= 5)
                {
                    initFailed = true;
                }
                return false;
            } catch (Throwable failure)
            {
                initFailed = true;
                javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterpreterDispatchHook$$Lambda$0.activate", failure);
                return false;
            }
        }
    }


    static final void restamp()
    {
        if (!active)
        {
            return;
        }
        long norm = normalTableBase;
        long act = activeTableBase;
        int[] indices = patchedSlotIndices;
        long[] origs = patchedOrigHandlers;
        long[] stubs = patchedStubHandlers;
        if (norm == 0L || act == 0L || indices == null || origs == null || stubs == null)
        {
            return;
        }
        boolean touched = false;
        for (int i = 0; i < indices.length; i++)
        {
            long off = (long) indices[i] * 8L;
            long stub = stubs[i];
            if (boot_DirectMemory$$Lambda$0.directGetLongVolatile(norm + off) != stub)
            {
                boot_DirectMemory$$Lambda$0.directPutLongVolatile(norm + off, stub);
                touched = true;
            }
            long curAct = boot_DirectMemory$$Lambda$0.directGetLongVolatile(act + off);
            if (curAct == origs[i])
            {
                boot_DirectMemory$$Lambda$0.directPutLongVolatile(act + off, stub);
                touched = true;
            }
        }
        if (touched)
        {
            boot_DirectMemory$$Lambda$0.directFullFence();
        }
    }

    private static final int installDispatchHooksLocked()
    {
        long jvmBase = boot_AliceHotSpot$$Lambda$0.findModuleBase("jvm.dll");
        if (jvmBase == 0L)
        {
            return INSTALL_FATAL;
        }
        long jvmSize = readPeImageSize(jvmBase);
        if (jvmSize < 0x10000L)
        {
            return INSTALL_FATAL;
        }
        long sampleMethod = findSampleMethodPtr();
        if (sampleMethod == 0L || boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset <= 0L)
        {
            return INSTALL_FATAL;
        }
        long i2iEntry = boot_DirectMemory$$Lambda$0.directGetLong(sampleMethod + boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset);
        if (i2iEntry <= 0x10000L || !boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(i2iEntry))
        {
            return INSTALL_FATAL;
        }
        int[] foundFrameOff = new int[]{0};
        long activeVtos = scanEntryForActiveVtos(i2iEntry, jvmBase, jvmSize, foundFrameOff);
        if (activeVtos == 0L || foundFrameOff[0] >= 0 || foundFrameOff[0] < -0x40)
        {
            return INSTALL_FATAL;
        }
        long actBase = activeVtos - (long) VTOS * NUM_OPCODES * 8L;
        if (!isInsideRange(actBase, TABLE_BYTES, jvmBase, jvmSize))
        {
            return INSTALL_FATAL;
        }
        if (!validateDispatchTable(actBase))
        {
            return INSTALL_FATAL;
        }
        long normBase = 0L;
        for (int attempt = 0; attempt < 15 && normBase == 0L; attempt++)
        {
            normBase = findMatchingNormalTable(jvmBase, actBase);
            if (normBase == 0L)
            {
                LockSupport.parkNanos(1_000_000L);
            }
        }
        if (normBase == 0L)
        {
            return INSTALL_RETRYABLE;
        }
        long rawVoid = boot_DirectMemory$$Lambda$0.directGetLong(normBase + ((long) VTOS * NUM_OPCODES + 0xB1) * 8L);
        long rawInt = boot_DirectMemory$$Lambda$0.directGetLong(normBase + ((long) ITOS * NUM_OPCODES + 0xAC) * 8L);
        long rawLong = boot_DirectMemory$$Lambda$0.directGetLong(normBase + ((long) LTOS * NUM_OPCODES + 0xAD) * 8L);
        long rawFloat = boot_DirectMemory$$Lambda$0.directGetLong(normBase + ((long) FTOS * NUM_OPCODES + 0xAE) * 8L);
        long rawDouble = boot_DirectMemory$$Lambda$0.directGetLong(normBase + ((long) DTOS * NUM_OPCODES + 0xAF) * 8L);
        if (!isValidHandler(rawVoid) || !isValidHandler(rawInt) || !isValidHandler(rawLong)
                || !isValidHandler(rawFloat) || !isValidHandler(rawDouble) || rawVoid == rawInt)
        {
            return INSTALL_FATAL;
        }



        long rVoid = resolvePostSafepointReturn(rawVoid);
        long rInt = resolvePostSafepointReturn(rawInt);
        long rLong = resolvePostSafepointReturn(rawLong);
        long rFloat = resolvePostSafepointReturn(rawFloat);
        long rDouble = resolvePostSafepointReturn(rawDouble);

        int frameOff = foundFrameOff[0];
        final int slabBytes = 65536;
        long page = boot_AliceHotSpot$$Lambda$0.allocateExecutable(slabBytes);
        if (page == 0L)
        {
            return INSTALL_FATAL;
        }
        for (int i = 0; i < slabBytes; i++)
        {
            boot_DirectMemory$$Lambda$0.directPutByte(page + i, (byte) 0xCC);
        }


        Map<Long, Long> handlerToStub = new HashMap<>(128);
        int maxSlots = NUM_STATES * HOOK_OPCODES.length;
        int[] tmpIdx = new int[maxSlots];
        long[] tmpOrig = new long[maxSlots];
        long[] tmpStub = new long[maxSlots];
        int count = 0;
        long cursor = page;
        long pageEnd = page + slabBytes;

        for (int s = 0; s < NUM_STATES; s++)
        {
            for (int oi = 0; oi < HOOK_OPCODES.length; oi++)
            {
                int op = HOOK_OPCODES[oi];
                int slotIdx = s * NUM_OPCODES + op;
                long orig = boot_DirectMemory$$Lambda$0.directGetLong(normBase + (long) slotIdx * 8L);
                if (!isValidHandler(orig))
                {
                    continue;
                }
                Long existing = handlerToStub.get(orig);
                long stub;
                if (existing != null)
                {
                    stub = existing.longValue();
                } else
                {
                    byte[] code = emitTrampoline(frameOff, hashTableBase, orig, rVoid, rInt, rLong, rFloat, rDouble);
                    if (code == null || cursor + ((code.length + 15) & ~15) > pageEnd)
                    {
                        return INSTALL_FATAL;
                    }
                    for (int b = 0; b < code.length; b++)
                    {
                        boot_DirectMemory$$Lambda$0.directPutByte(cursor + b, code[b]);
                    }
                    stub = cursor;
                    cursor += (code.length + 15L) & ~15L;
                    handlerToStub.put(orig, stub);
                }
                tmpIdx[count] = slotIdx;
                tmpOrig[count] = orig;
                tmpStub[count] = stub;
                count++;
            }
        }
        if (count == 0)
        {
            return INSTALL_FATAL;
        }

        int[] finalIdx = java.util.Arrays.copyOf(tmpIdx, count);
        long[] finalOrig = java.util.Arrays.copyOf(tmpOrig, count);
        long[] finalStub = java.util.Arrays.copyOf(tmpStub, count);

        boot_AliceHotSpot$$Lambda$0.recordOwnStubRange(page, slabBytes);
        methodFrameOffset = frameOff;
        stubPage = page;
        retHandlerVoid = rVoid;
        retHandlerInt = rInt;
        retHandlerLong = rLong;
        retHandlerFloat = rFloat;
        retHandlerDouble = rDouble;
        normalTableBase = normBase;
        activeTableBase = actBase;
        patchedSlotIndices = finalIdx;
        patchedOrigHandlers = finalOrig;
        patchedStubHandlers = finalStub;

        boot_DirectMemory$$Lambda$0.directFullFence();
        boot_AliceHotSpot$$Lambda$0.protectMemory(page, slabBytes, boot_AliceHotSpot$$Lambda$0.PAGE_EXECUTE_READ);
        boot_AliceHotSpot$$Lambda$0.registerNativeProtectedRange(page, slabBytes, boot_AliceHotSpot$$Lambda$0.PAGE_EXECUTE_READ);

        for (int i = 0; i < count; i++)
        {
            boot_DirectMemory$$Lambda$0.directPutLongVolatile(normBase + (long) finalIdx[i] * 8L, finalStub[i]);
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        for (int i = 0; i < count; i++)
        {
            long addr = actBase + (long) finalIdx[i] * 8L;
            boot_DirectMemory$$Lambda$0.directCasLong(addr, finalOrig[i], finalStub[i]);
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        AvatarDefense1$$Lambda$0.transcenEvent("DISPATCH_HOOK_ACTIVE",
                "slots=" + count + " uniqueStubs=" + handlerToStub.size()
                        + " frameOff=" + frameOff
                        + " postSp=" + (rInt != rawInt)
                        + " norm=0x" + Long.toHexString(normBase)
                        + " act=0x" + Long.toHexString(actBase));
        return INSTALL_OK;
    }





    private static final long resolvePostSafepointReturn(long handler)
    {
        if (!isValidHandler(handler))
        {
            return handler;
        }
        int b0 = boot_DirectMemory$$Lambda$0.directGetByte(handler) & 0xFF;
        int b1 = boot_DirectMemory$$Lambda$0.directGetByte(handler + 1L) & 0xFF;
        int b2 = boot_DirectMemory$$Lambda$0.directGetByte(handler + 2L) & 0xFF;
        int b7 = boot_DirectMemory$$Lambda$0.directGetByte(handler + 7L) & 0xFF;
        int b8 = boot_DirectMemory$$Lambda$0.directGetByte(handler + 8L) & 0xFF;
        int b9 = boot_DirectMemory$$Lambda$0.directGetByte(handler + 9L) & 0xFF;
        if (b0 == 0x41 && b1 == 0xF6 && b2 == 0x87 && b7 == 0x01 && b8 == 0x0F && b9 == 0x84)
        {
            int rel = boot_DirectMemory$$Lambda$0.directGetInt(handler + 10L);
            if (rel > 0 && rel < 0x200)
            {
                long target = handler + 14L + rel;
                if (isValidHandler(target))
                {
                    return target;
                }
            }
        }
        return handler;
    }

    private static final long findSampleMethodPtr()
    {
        try
        {
            long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(InterpreterDispatchHook$$Lambda$0.class);
            for (int i = 0; i < methods.length; i++)
            {
                long m = methods[i];
                if (m != 0L && "sampleZeroLocalsMethod".equals(boot_AliceHotSpot$$Lambda$0.getMethodName(m)))
                {
                    return m;
                }
            }
        } catch (Throwable ignored)
        {
        }
        return 0L;
    }

    private static final long scanEntryForActiveVtos(long entry, long jvmBase, long jvmSize, int[] frameOffOut)
    {

        final int scanLen = 1024;
        byte[] buf = new byte[scanLen];
        for (int i = 0; i < scanLen; i++)
        {
            buf[i] = boot_DirectMemory$$Lambda$0.directGetByte(entry + i);
        }
        int frameOff = 0;
        boolean sawFramePrologue = false;
        int pushesAfterRbp = 0;
        for (int i = 0; i + 4 < scanLen; i++)
        {
            int b0 = buf[i] & 0xFF;
            int b1 = buf[i + 1] & 0xFF;
            int b2 = buf[i + 2] & 0xFF;
            if (!sawFramePrologue && b0 == 0x48 && b1 == 0x8B && b2 == 0xEC)
            {
                sawFramePrologue = true;
                i += 2;
                continue;
            }
            if (!sawFramePrologue || frameOff != 0)
            {
                continue;
            }
            if (b0 == 0x48 && b1 == 0x89 && b2 == 0x5D)
            {

                int disp = buf[i + 3];
                if (disp <= -8 && disp >= -0x40)
                {
                    frameOff = disp;
                }
            } else if (b0 == 0x41 && b1 >= 0x50 && b1 <= 0x57)
            {

                pushesAfterRbp++;
                i += 1;
            } else if (b0 == 0x6A)
            {

                pushesAfterRbp++;
                i += 1;
            } else if (b0 == 0x68)
            {

                pushesAfterRbp++;
                i += 4;
            } else if (b0 == 0x53 && pushesAfterRbp >= 1 && pushesAfterRbp <= 6)
            {

                frameOff = -8 * (pushesAfterRbp + 1);
            } else if (b0 >= 0x50 && b0 <= 0x57)
            {
                pushesAfterRbp++;
            } else if (b0 == 0x48 && b1 == 0x83 && b2 == 0xEC)
            {

                int imm = buf[i + 3] & 0xFF;
                if ((imm & 7) == 0 && imm <= 0x40)
                {
                    pushesAfterRbp += imm / 8;
                }
                i += 3;
            } else if ((b0 == 0x48 || b0 == 0x4C || b0 == 0x4D) && (b1 == 0x8B || b1 == 0x8D)
                    && (b2 >= 0x40 && b2 <= 0x7F))
            {

                i += 3;
            }
        }

        if (frameOff == 0 && sawFramePrologue)
        {
            frameOff = -0x18;
        }
        frameOffOut[0] = frameOff;

        for (int i = 0; i + 14 <= scanLen; i++)
        {
            if ((buf[i] & 0xFF) == 0x49 && (buf[i + 1] & 0xFF) == 0xBA)
            {
                for (int gap = 0; gap <= 8 && i + 10 + gap + 4 <= scanLen; gap++)
                {
                    int j = i + 10 + gap;
                    if ((buf[j] & 0xFF) == 0x41 && (buf[j + 1] & 0xFF) == 0xFF
                            && (buf[j + 2] & 0xFF) == 0x24 && (buf[j + 3] & 0xFF) == 0xDA)
                    {
                        long imm = 0L;
                        for (int k = 0; k < 8; k++)
                        {
                            imm |= ((long) (buf[i + 2 + k] & 0xFF)) << (k * 8);
                        }
                        if ((imm & 7L) == 0L && isInsideRange(imm, NUM_OPCODES * 8L, jvmBase, jvmSize))
                        {
                            return imm;
                        }
                    }
                }
            }
        }
        return 0L;
    }

    private static final boolean validateDispatchTable(long base)
    {
        int[] checkOps = new int[]{0x00, 0xA7, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA};
        for (int s = 0; s < NUM_STATES; s++)
        {
            for (int k = 0; k < checkOps.length; k++)
            {
                long p = boot_DirectMemory$$Lambda$0.directGetLong(base + ((long) s * NUM_OPCODES + checkOps[k]) * 8L);
                if (!isValidHandler(p))
                {
                    return false;
                }
            }
        }
        return true;
    }

    private static final long findMatchingNormalTable(long jvmBase, long activeBase)
    {
        int e_lfanew = boot_DirectMemory$$Lambda$0.directGetInt(jvmBase + 0x3CL);
        if (e_lfanew <= 0 || e_lfanew > 0x1000)
        {
            return 0L;
        }
        long pe = jvmBase + e_lfanew;
        if (boot_DirectMemory$$Lambda$0.directGetInt(pe) != 0x00004550)
        {
            return 0L;
        }
        int numSections = boot_DirectMemory$$Lambda$0.directGetShort(pe + 6L) & 0xFFFF;
        int optSize = boot_DirectMemory$$Lambda$0.directGetShort(pe + 20L) & 0xFFFF;
        long secTable = pe + 24L + optSize;

        long probe0 = boot_DirectMemory$$Lambda$0.directGetLong(activeBase);
        long probeGoto = boot_DirectMemory$$Lambda$0.directGetLong(activeBase + ((long) VTOS * NUM_OPCODES + 0xA7) * 8L);
        long probeRet = boot_DirectMemory$$Lambda$0.directGetLong(activeBase + ((long) VTOS * NUM_OPCODES + 0xB1) * 8L);
        long probeInv = boot_DirectMemory$$Lambda$0.directGetLong(activeBase + ((long) VTOS * NUM_OPCODES + 0xB6) * 8L);

        for (int i = 0; i < numSections; i++)
        {
            long sh = secTable + (long) i * 40L;
            int chars = boot_DirectMemory$$Lambda$0.directGetInt(sh + 36L);

            if ((chars & 0xC0000000) != 0xC0000000 || (chars & 0x20000000) != 0 || (chars & 0x02000000) != 0)
            {
                continue;
            }
            long virtSize = boot_DirectMemory$$Lambda$0.directGetInt(sh + 8L) & 0xFFFFFFFFL;
            long virtAddr = boot_DirectMemory$$Lambda$0.directGetInt(sh + 12L) & 0xFFFFFFFFL;
            long secStart = jvmBase + virtAddr;
            long secEnd = secStart + virtSize;
            for (long cand = secStart; cand + TABLE_BYTES <= secEnd; cand += 8L)
            {
                if (cand >= activeBase - TABLE_BYTES + 8L && cand < activeBase + TABLE_BYTES)
                {
                    continue;
                }
                if (boot_DirectMemory$$Lambda$0.directGetLong(cand) != probe0)
                {
                    continue;
                }
                if (boot_DirectMemory$$Lambda$0.directGetLong(cand + ((long) VTOS * NUM_OPCODES + 0xA7) * 8L) != probeGoto
                        || boot_DirectMemory$$Lambda$0.directGetLong(cand + ((long) VTOS * NUM_OPCODES + 0xB1) * 8L) != probeRet
                        || boot_DirectMemory$$Lambda$0.directGetLong(cand + ((long) VTOS * NUM_OPCODES + 0xB6) * 8L) != probeInv)
                {
                    continue;
                }
                boolean exact = true;
                for (int slot = 0; slot < TOTAL_SLOTS; slot++)
                {
                    if (boot_DirectMemory$$Lambda$0.directGetLong(cand + (long) slot * 8L) != boot_DirectMemory$$Lambda$0.directGetLong(activeBase + (long) slot * 8L))
                    {
                        exact = false;
                        break;
                    }
                }
                if (exact)
                {
                    return cand;
                }
            }
        }
        return 0L;
    }

    private static final long readPeImageSize(long base)
    {
        int e_lfanew = boot_DirectMemory$$Lambda$0.directGetInt(base + 0x3CL);
        if (e_lfanew <= 0 || e_lfanew > 0x1000)
        {
            return 0L;
        }
        long pe = base + e_lfanew;
        if (boot_DirectMemory$$Lambda$0.directGetInt(pe) != 0x00004550)
        {
            return 0L;
        }
        return boot_DirectMemory$$Lambda$0.directGetInt(pe + 24L + 56L) & 0xFFFFFFFFL;
    }

    private static final boolean isInsideRange(long addr, long len, long base, long size)
    {
        return addr >= base && len > 0L && addr <= base + size - len;
    }

    private static final boolean isValidHandler(long addr)
    {
        return addr > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(addr);
    }








    private static final byte[] emitTrampoline(
            int frameOff,
            long tableBase,
            long origHandler,
            long rVoid,
            long rInt,
            long rLong,
            long rFloat,
            long rDouble)
    {
        CodeEmit c = new CodeEmit();
        long tableEnd = tableBase + HASH_TABLE_BYTES;


        c.b(0x4C, 0x8B, 0x55, frameOff & 0xFF);

        c.b(0x51);

        c.b(0x4C, 0x89, 0xD1);

        c.b(0x48, 0xC1, 0xE9, 0x04);

        c.b(0x4D, 0x89, 0xD3);

        c.b(0x49, 0xC1, 0xEB, 0x10);

        c.b(0x4C, 0x31, 0xD9);

        c.b(0x81, 0xE1);
        c.i32(HASH_MASK);

        c.b(0xC1, 0xE1, 0x04);

        c.b(0x49, 0xBB);
        c.i64(tableBase);

        c.b(0x49, 0x01, 0xCB);

        c.b(0x4D, 0x39, 0x13);

        int jeHit1 = c.jccRel8(0x74);

        c.b(0x49, 0x83, 0x3B, 0x00);

        int jneProbe = c.jccRel8(0x75);

        int missPos = c.pos();

        c.b(0x59);

        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(origHandler);

        int probePos = c.pos();
        if (!c.patchRel8(jneProbe, probePos)) return null;

        c.b(0xB9);
        c.i32(MAX_PROBE - 1);
        int probeLoop = c.pos();

        c.b(0x49, 0x83, 0xC3, 0x10);

        c.b(0x49, 0xBA);
        c.i64(tableEnd);

        c.b(0x4D, 0x39, 0xD3);

        int jbNoWrap = c.jccRel8(0x72);

        c.b(0x49, 0xBB);
        c.i64(tableBase);
        int noWrapPos = c.pos();
        if (!c.patchRel8(jbNoWrap, noWrapPos)) return null;

        c.b(0x4C, 0x8B, 0x55, frameOff & 0xFF);

        c.b(0x4D, 0x39, 0x13);

        int jeHit2 = c.jccRel8(0x74);

        c.b(0x49, 0x83, 0x3B, 0x00);

        int jeMiss = c.jccRel8(0x74);

        c.b(0xFF, 0xC9);

        int jnzLoop = c.jccRel8(0x75);

        int jmpMiss = c.jccRel8(0xEB);
        if (!c.patchRel8(jeMiss, missPos) || !c.patchRel8(jnzLoop, probeLoop) || !c.patchRel8(jmpMiss, missPos))
        {
            return null;
        }

        int hitPos = c.pos();
        if (!c.patchRel8(jeHit1, hitPos) || !c.patchRel8(jeHit2, hitPos)) return null;

        c.b(0x59);

        c.b(0x45, 0x8B, 0x53, 0x08);

        c.b(0x41, 0x83, 0xFA, RET_PASSTHROUGH);
        int jPass = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_VOID);
        int jVoid = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_ZERO_INT);
        int jInt = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_TRUE_BOOL);
        int jTrue = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_ZERO_LONG);
        int jLong = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_ZERO_FLOAT);
        int jFloat = c.jccRel8(0x74);

        c.b(0x41, 0x83, 0xFA, RET_FLOAT_20);
        int jFloat20 = c.jccRel8(0x74);

        c.b(0x0F, 0x57, 0xC0);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rDouble);

        int passPos = c.pos();
        if (!c.patchRel8(jPass, passPos)) return null;
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(origHandler);

        int voidPos = c.pos();
        if (!c.patchRel8(jVoid, voidPos)) return null;
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rVoid);

        int intPos = c.pos();
        if (!c.patchRel8(jInt, intPos)) return null;
        c.b(0x31, 0xC0);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rInt);

        int truePos = c.pos();
        if (!c.patchRel8(jTrue, truePos)) return null;
        c.b(0xB8, 0x01, 0x00, 0x00, 0x00);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rInt);

        int longPos = c.pos();
        if (!c.patchRel8(jLong, longPos)) return null;
        c.b(0x31, 0xC0);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rLong);

        int floatPos = c.pos();
        if (!c.patchRel8(jFloat, floatPos)) return null;
        c.b(0x0F, 0x57, 0xC0);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rFloat);

        int float20Pos = c.pos();
        if (!c.patchRel8(jFloat20, float20Pos)) return null;
        c.b(0xB8, 0x00, 0x00, 0xA0, 0x41);
        c.b(0x66, 0x0F, 0x6E, 0xC0);
        c.b(0xFF, 0x25, 0x00, 0x00, 0x00, 0x00);
        c.i64(rFloat);

        return c.toByteArray();
    }

    private static final class CodeEmit
    {
        private final ByteArrayOutputStream out = new ByteArrayOutputStream(256);

        void b(int... bytes)
        {
            for (int v : bytes)
            {
                out.write(v & 0xFF);
            }
        }

        void i32(int v)
        {
            out.write(v & 0xFF);
            out.write((v >>> 8) & 0xFF);
            out.write((v >>> 16) & 0xFF);
            out.write((v >>> 24) & 0xFF);
        }

        void i64(long v)
        {
            i32((int) v);
            i32((int) (v >>> 32));
        }

        int pos()
        {
            return out.size();
        }

        int jccRel8(int opcode)
        {
            out.write(opcode & 0xFF);
            int dispPos = out.size();
            out.write(0);
            return dispPos;
        }

        boolean patchRel8(int dispPos, int targetPos)
        {
            int rel = targetPos - (dispPos + 1);
            if (rel < -128 || rel > 127)
            {
                return false;
            }
            byte[] buf = out.toByteArray();
            buf[dispPos] = (byte) rel;
            out.reset();
            out.write(buf, 0, buf.length);
            return true;
        }

        byte[] toByteArray()
        {
            return out.toByteArray();
        }
    }
}
