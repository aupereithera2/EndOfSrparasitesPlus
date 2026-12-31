package javax.auper.endofsrparasites.interceptor;

import jdk.internal.misc.Unsafe;
import javax.auper.endofsrparasites.AvatarDefense1$$Lambda$0;
import javax.auper.endofsrparasites.InterceptedWhitelist$$Lambda$0;
import javax.auper.endofsrparasites.TranscenHolderProtect$$Lambda$0;
import javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0;
import javax.auper.endofsrparasites.boot_DirectMemory$$Lambda$0;
import javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0;







public final class UnsafeInterceptor$$Lambda$0
{
    private static final Unsafe UNSAFE = boot_AliceHotSpot$$Lambda$0.UNSAFE;
    private static volatile Unsafe FALLBACK_UNSAFE;
    private static final long REF_WIDTH = resolveRefWidth();
    private static final long REF_ARRAY_BASE = resolveRefArrayBase();
    private static final long MAX_FOREIGN_ALLOC_BYTES = 256L * 1024L * 1024L;
    private static final long MAX_AGGREGATE_ALLOC_BYTES = 512L * 1024L * 1024L;
    private static final int MAX_TRACKED_ALLOCS = 65536;
    private static final java.util.concurrent.ConcurrentSkipListMap<Long, Long> ALLOCATED_RANGES =
            new java.util.concurrent.ConcurrentSkipListMap<>();
    private static final java.util.concurrent.atomic.AtomicLong TOTAL_TRACKED_ALLOC_BYTES =
            new java.util.concurrent.atomic.AtomicLong(0L);
    private static final long ADDRESS_SIZE = UNSAFE != null ? UNSAFE.addressSize() : 8L;

    private static final class HeaderProbe {
        @SuppressWarnings("unused")
        int firstField;
    }

    private static final long MIN_OBJECT_FIELD_OFFSET = initMinObjectFieldOffset();

    private static final long initMinObjectFieldOffset() {
        try {
            java.lang.reflect.Field f = HeaderProbe.class.getDeclaredField("firstField");
            long off = UNSAFE != null ? UNSAFE.objectFieldOffset(f) : boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
            return off >= 12L ? off : 12L;
        } catch (Throwable ignored) {
            return 12L;
        }
    }

    private static final int fieldByteWidth(Class<?> type) {
        if (type == byte.class || type == boolean.class) return 1;
        if (type == short.class || type == char.class) return 2;
        if (type == int.class || type == float.class) return 4;
        if (type == long.class || type == double.class) return 8;
        return 8;
    }

    private static final ClassValue<Long> MAX_INSTANCE_OFFSET_CACHE = new ClassValue<>() {
        @Override
        protected Long computeValue(Class<?> type) {
            if (type == null || type.isPrimitive() || type.isArray() || type.isInterface()) {
                return -1L;
            }
            long max = 0L;
            try {
                for (Class<?> c = type; c != null && c != Object.class; c = c.getSuperclass()) {
                    java.lang.reflect.Field[] fields = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c);
                    if (fields == null) continue;
                    for (java.lang.reflect.Field f : fields) {
                        if (java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                        long off = UNSAFE != null ? UNSAFE.objectFieldOffset(f) : boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        long end = off + fieldByteWidth(f.getType());
                        if (end > max) max = end;
                    }
                }
            } catch (Throwable ignored) {
            }
            return max;
        }
    };

    private static final ClassValue<Long> MAX_STATIC_OFFSET_CACHE = new ClassValue<>() {
        @Override
        protected Long computeValue(Class<?> type) {
            if (type == null || type.isPrimitive() || type.isArray()) {
                return -1L;
            }
            long max = 0L;
            try {
                java.lang.reflect.Field[] fields = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(type);
                if (fields != null) {
                    for (java.lang.reflect.Field f : fields) {
                        if (!java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                        long off = UNSAFE != null ? UNSAFE.staticFieldOffset(f) : boot_DirectMemory$$Lambda$0.directStaticFieldOffset(f);
                        long end = off + fieldByteWidth(f.getType());
                        if (end > max) max = end;
                    }
                }
            } catch (Throwable ignored) {
            }
            return max;
        }
    };

    private static final long[] EMPTY_OFFSETS = new long[0];

    private static final ClassValue<long[]> INSTANCE_REF_OFFSETS = new ClassValue<>() {
        @Override
        protected long[] computeValue(Class<?> type) {
            if (type == null || type.isPrimitive() || type.isArray() || type.isInterface()) {
                return EMPTY_OFFSETS;
            }
            try {
                long[] tmp = new long[32];
                int count = 0;
                for (Class<?> c = type; c != null && c != Object.class; c = c.getSuperclass()) {
                    java.lang.reflect.Field[] fields = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c);
                    if (fields == null) continue;
                    for (java.lang.reflect.Field f : fields) {
                        if (java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                        if (f.getType().isPrimitive()) continue;
                        long off = UNSAFE != null ? UNSAFE.objectFieldOffset(f) : boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        if (off >= 12L) {
                            if (count == tmp.length) {
                                tmp = java.util.Arrays.copyOf(tmp, tmp.length * 2);
                            }
                            tmp[count++] = off;
                        }
                    }
                }
                if (count == 0) return EMPTY_OFFSETS;
                long[] res = java.util.Arrays.copyOf(tmp, count);
                java.util.Arrays.sort(res);
                return res;
            } catch (Throwable ignored) {
                return EMPTY_OFFSETS;
            }
        }
    };

    private static final ClassValue<long[]> STATIC_REF_OFFSETS = new ClassValue<>() {
        @Override
        protected long[] computeValue(Class<?> type) {
            if (type == null || type.isPrimitive() || type.isArray()) {
                return EMPTY_OFFSETS;
            }
            try {
                java.lang.reflect.Field[] fields = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(type);
                if (fields == null || fields.length == 0) return EMPTY_OFFSETS;
                long[] tmp = new long[16];
                int count = 0;
                for (java.lang.reflect.Field f : fields) {
                    if (!java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                    if (f.getType().isPrimitive()) continue;
                    long off = UNSAFE != null ? UNSAFE.staticFieldOffset(f) : boot_DirectMemory$$Lambda$0.directStaticFieldOffset(f);
                    if (off >= 12L) {
                        if (count == tmp.length) {
                            tmp = java.util.Arrays.copyOf(tmp, tmp.length * 2);
                        }
                        tmp[count++] = off;
                    }
                }
                if (count == 0) return EMPTY_OFFSETS;
                long[] res = java.util.Arrays.copyOf(tmp, count);
                java.util.Arrays.sort(res);
                return res;
            } catch (Throwable ignored) {
                return EMPTY_OFFSETS;
            }
        }
    };

    private static final Unsafe resolveUnsafe(Object unsafe) {
        if (UNSAFE != null) return UNSAFE;
        if (unsafe instanceof Unsafe) return (Unsafe) unsafe;
        Unsafe cached = FALLBACK_UNSAFE;
        if (cached != null) return cached;
        if (unsafe != null) {
            try {
                java.lang.reflect.Field f = unsafe.getClass().getDeclaredField("theInternalUnsafe");
                Object inner = boot_DirectMemory$$Lambda$0.directGetFieldReference(unsafe, f);
                if (inner instanceof Unsafe) {
                    FALLBACK_UNSAFE = (Unsafe) inner;
                    return (Unsafe) inner;
                }
            } catch (Throwable ignored) {
            }
        }
        return null;
    }

    private static final long resolveRefWidth() {
        int scale = UNSAFE != null
                ? UNSAFE.arrayIndexScale(Object[].class)
                : boot_DirectMemory$$Lambda$0.directArrayIndexScale(Object[].class);
        return scale > 0 ? scale : 8L;
    }

    private static final long resolveRefArrayBase() {
        int base = UNSAFE != null
                ? UNSAFE.arrayBaseOffset(Object[].class)
                : boot_DirectMemory$$Lambda$0.directArrayBaseOffset(Object[].class);
        return base > 0 ? base : 16L;
    }
    public static final long narrow_klass_offset = boot_AliceHotSpot$$Lambda$0.oopDesc_compressed_klass_offset;

    private UnsafeInterceptor$$Lambda$0()
    {}

    public static final boolean checkPutIntTarget(Object o, long offset, int x) {
        if (!checkWriteTarget(o, offset, 4L)) {
            return false;
        }
        if (o != null && offset == narrow_klass_offset && x == 0) {
            return false;
        }
        return true;
    }

    public static final boolean checkWriteTarget(Object o, long offset) {
        return checkWriteTarget(o, offset, 8L);
    }

    public static final boolean checkWriteTarget(Object o, long offset, long bytes) {
        if (o == null) {
            return checkNativeWrite(offset, bytes > 0L ? bytes : 8L);
        }
        if (TranscenHolderProtect$$Lambda$0.isProtectedStoreWrite(o, offset, bytes)) {
            AvatarDefense1$$Lambda$0.transcenDetail("BLOCK_STORAGE_UNSAFE", "owner=" + o.getClass().getName() + " offset=" + offset + " bytes=" + bytes);
            return false;
        }
        if (o.getClass().isArray() && TranscenHolderProtect$$Lambda$0.isProtectedArrayRangeWrite(o, offset, bytes)) {
            return false;
        }
        if (TranscenHolderProtect$$Lambda$0.isProtectedContainerInternalWrite(o)) {
            return false;
        }
        if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                || TranscenHolderProtect$$Lambda$0.transcenProtected(o)) {
            boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(o);
            return false;
        }
        if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset)) {
            if (o instanceof Class<?>) {
                return false;
            }
            if (boot_KlassptrAvatarClass$$Lambda$0.isProtectedTarget(o)) {
                boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(o);
                boot_KlassptrAvatarClass$$Lambda$0.ensureLevelKlass(o);
                return false;
            }
        }
        if (o instanceof Class<?> && offset == boot_AliceHotSpot$$Lambda$0.klass_offset) {
            Class<?> targetClass = (Class<?>) o;
            if (javax.auper.endofsrparasites.InterceptedWhitelist$$Lambda$0.isOwn(targetClass)) {
                return false;
            }
        }
        if (isProtectedJdkInstanceWriteTarget(o)) {
            return false;
        }
        long width = bytes > 0L ? bytes : 8L;
        if (!isSafeHeapRange(o, offset, width)) {
            return false;
        }
        return true;
    }

    static final boolean isProtectedJdkInstanceWriteTarget(Object o) {
        if (o == null) return true;
        if (o instanceof Class<?>) {
            String tn = ((Class<?>) o).getName();
            return ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe((Class<?>) o)
                    || tn.startsWith("java.") || tn.startsWith("javax.")
                    || tn.startsWith("jdk.") || tn.startsWith("sun.") || tn.startsWith("com.sun.")
                    || tn.startsWith("org.lwjgl.") || tn.startsWith("cpw.mods.")
                    || tn.startsWith("org.spongepowered.") || tn.startsWith("org.objectweb.asm.")
                    || tn.startsWith("net.minecraftforge.fml.") || tn.startsWith("javax.auper.endofsrparasites.");
        }
        if (o instanceof ClassLoader || o instanceof Thread || o instanceof ThreadGroup
                || o instanceof java.lang.Process || o instanceof java.lang.ProcessHandle
                || o instanceof java.nio.Buffer) {
            return true;
        }
        Class<?> cls = o.getClass();
        if (cls.isArray()) {
            if (o instanceof Object[]) {
                Class<?> comp = cls.getComponentType();
                if (comp != null && (ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(comp)
                        || comp == Class.class || comp == ClassLoader.class || comp == Thread.class)) {
                    return true;
                }
            }
            return false;
        }
        String cn = cls.getName();
        return "java.lang.Class".equals(cn) || "java.lang.ClassLoader".equals(cn)
                || "java.lang.Thread".equals(cn) || "java.lang.ThreadGroup".equals(cn)
                || "java.lang.System".equals(cn) || "java.lang.Runtime".equals(cn)
                || "java.lang.Process".equals(cn) || "java.lang.ProcessImpl".equals(cn)
                || "java.lang.Package".equals(cn) || "java.lang.String".equals(cn)
                || cn.startsWith("java.lang.reflect.") || cn.startsWith("java.lang.invoke.")
                || cn.startsWith("java.security.") || cn.startsWith("java.nio.");
    }

    static final boolean isProtectedReadTarget(Object o) {
        if (o == null) return true;
        if (TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(o)) {
            return true;
        }
        if (o instanceof Class<?>) {
            Class<?> cls = (Class<?>) o;
            if (ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(cls)
                || ForeignBytecodeShield$$Lambda$0.isBlockedNativeOrMemoryBridgePrefix(cls.getName())) return true;
            String tn = cls.getName();
            return tn.startsWith("java.") || tn.startsWith("javax.")
                    || tn.startsWith("jdk.") || tn.startsWith("sun.") || tn.startsWith("com.sun.")
                    || tn.startsWith("org.lwjgl.") || tn.startsWith("cpw.mods.")
                    || tn.startsWith("org.spongepowered.") || tn.startsWith("org.objectweb.asm.")
                    || tn.startsWith("net.minecraftforge.fml.") || tn.startsWith("javax.auper.endofsrparasites.");
        }
        if (o instanceof ClassLoader || o instanceof Thread || o instanceof ThreadGroup || o instanceof java.lang.Process || o instanceof java.lang.ProcessHandle) {
            return true;
        }
        String cn = o.getClass().getName();
        return ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(o.getClass())
                || cn.startsWith("java.lang.invoke.") || cn.startsWith("java.lang.reflect.")
                || cn.startsWith("java.security.") || cn.startsWith("java.nio.")
                || cn.startsWith("jdk.") || cn.startsWith("sun.") || cn.startsWith("com.sun.")
                || cn.startsWith("org.lwjgl.") || cn.startsWith("cpw.mods.")
                || cn.startsWith("org.spongepowered.") || cn.startsWith("net.minecraftforge.fml.")
                || cn.startsWith("javax.auper.endofsrparasites.");
    }

    static final boolean isSafeHeapRange(Object o, long offset, long bytes) {
        if (o == null || offset < 0L || bytes <= 0L) return false;
        if (Long.MAX_VALUE - offset < bytes) return false;
        long end = offset + bytes;
        Class<?> cls = o.getClass();
        if (cls.isArray()) {
            long base = UNSAFE != null ? UNSAFE.arrayBaseOffset(cls) : boot_DirectMemory$$Lambda$0.directArrayBaseOffset(cls);
            long scale = UNSAFE != null ? UNSAFE.arrayIndexScale(cls) : boot_DirectMemory$$Lambda$0.directArrayIndexScale(cls);
            if (base < 12L) base = 12L;
            if (scale <= 0L) return false;
            int len = java.lang.reflect.Array.getLength(o);
            long limit = base + (long) len * scale;
            return offset >= base && end <= limit;
        }
        if (o instanceof Class<?>) {
            if (offset < MIN_OBJECT_FIELD_OFFSET) return false;
            long staticMax = MAX_STATIC_OFFSET_CACHE.get((Class<?>) o);
            long clsMax = MAX_INSTANCE_OFFSET_CACHE.get(Class.class);
            long max = Math.max(staticMax, clsMax > 0L ? clsMax + 64L : 0L);
            return max > 0L && end <= max;
        }
        if (offset < MIN_OBJECT_FIELD_OFFSET) return false;
        long instMax = MAX_INSTANCE_OFFSET_CACHE.get(cls);
        return instMax > 0L && end <= instMax;
    }

    static final boolean isTrackedOffHeapRange(long addr, long bytes) {
        if (addr == 0L || bytes <= 0L) return false;
        if (boot_KlassptrAvatarClass$$Lambda$0.isProtectedNativeAddress(addr, bytes)) return false;
        if (Long.MAX_VALUE - addr < bytes) return false;
        java.util.Map.Entry<Long, Long> entry = ALLOCATED_RANGES.floorEntry(addr);
        if (entry == null) return false;
        long base = entry.getKey();
        long size = entry.getValue();
        if (size <= 0L || Long.MAX_VALUE - base < size) return false;
        return addr >= base && (addr + bytes) <= (base + size);
    }

    private static final void recordTrackedAlloc(long addr, long bytes) {
        if (addr == 0L || bytes <= 0L) return;
        Long prev = ALLOCATED_RANGES.put(addr, bytes);
        if (prev != null) {
            TOTAL_TRACKED_ALLOC_BYTES.addAndGet(bytes - prev);
        } else {
            TOTAL_TRACKED_ALLOC_BYTES.addAndGet(bytes);
        }
    }

    private static final long freeTrackedAlloc(long addr) {
        if (addr == 0L) return 0L;
        Long removed = ALLOCATED_RANGES.remove(addr);
        if (removed != null && removed > 0L) {
            TOTAL_TRACKED_ALLOC_BYTES.addAndGet(-removed);
            return removed;
        }
        return 0L;
    }

    private static final boolean isBlockedAllocateInstanceClass(Class<?> cls) {
        if (cls == null || cls.isPrimitive() || cls.isInterface() || cls.isArray()) return true;
        if (ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(cls)
                || ForeignBytecodeShield$$Lambda$0.isBlockedNativeOrMemoryBridgePrefix(cls.getName())) return true;
        if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(cls)) return true;
        String cn = cls.getName();
        return cn.startsWith("java.") || cn.startsWith("javax.")
                || cn.startsWith("jdk.") || cn.startsWith("sun.") || cn.startsWith("com.sun.")
                || cn.startsWith("org.lwjgl.") || cn.startsWith("cpw.mods.")
                || cn.startsWith("org.spongepowered.") || cn.startsWith("org.objectweb.asm.")
                || cn.startsWith("net.minecraftforge.fml.") || cn.startsWith("javax.auper.endofsrparasites.")
                || cn.equals("scala.concurrent.util.Unsafe")
                || ClassLoader.class.isAssignableFrom(cls)
                || java.lang.invoke.MethodHandles.Lookup.class.isAssignableFrom(cls)
                || java.lang.invoke.MethodHandle.class.isAssignableFrom(cls)
                || java.lang.invoke.VarHandle.class.isAssignableFrom(cls)
                || java.lang.Process.class.isAssignableFrom(cls)
                || ProcessBuilder.class.isAssignableFrom(cls)
                || Thread.class.isAssignableFrom(cls)
                || ThreadGroup.class.isAssignableFrom(cls)
                || java.lang.reflect.AccessibleObject.class.isAssignableFrom(cls)
                || java.lang.instrument.Instrumentation.class.isAssignableFrom(cls);
    }

    public static final boolean checkNativeWrite(long address, long bytes)
    {
        return isTrackedOffHeapRange(address, bytes);
    }

    public static final void putInt(Object o, long offset, int x)
    {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(null);
        if (u != null) u.putInt(o, offset, x);
        else if (o == null) boot_DirectMemory$$Lambda$0.directPutInt(offset, x);
    }

    public static final void putIntVolatile(Object o, long offset, int x)
    {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(null);
        if (u != null) u.putIntVolatile(o, offset, x);
        else if (o == null) { boot_DirectMemory$$Lambda$0.directPutInt(offset, x); boot_DirectMemory$$Lambda$0.directFullFence(); }
    }

    public static final void callPutBoolean(Object unsafe, Object o, long offset, boolean x) {
        if (!checkWriteTarget(o, offset, 1L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putBoolean(o, offset, x);
    }

    public static final void callPutBooleanVolatile(Object unsafe, Object o, long offset, boolean x) {
        if (!checkWriteTarget(o, offset, 1L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putBooleanVolatile(o, offset, x);
    }

    public static final void callPutByte(Object unsafe, Object o, long offset, byte x) {
        if (!checkWriteTarget(o, offset, 1L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putByte(o, offset, x);
    }

    public static final void callPutByteVolatile(Object unsafe, Object o, long offset, byte x) {
        if (!checkWriteTarget(o, offset, 1L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putByteVolatile(o, offset, x);
    }

    public static final void callPutShort(Object unsafe, Object o, long offset, short x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putShort(o, offset, x);
    }

    public static final void callPutShortVolatile(Object unsafe, Object o, long offset, short x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putShortVolatile(o, offset, x);
    }

    public static final void callPutChar(Object unsafe, Object o, long offset, char x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putChar(o, offset, x);
    }

    public static final void callPutCharVolatile(Object unsafe, Object o, long offset, char x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putCharVolatile(o, offset, x);
    }

    public static final void callPutInt(Object unsafe, Object o, long offset, int x) {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putInt(o, offset, x);
    }

    public static final void callPutIntVolatile(Object unsafe, Object o, long offset, int x) {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putIntVolatile(o, offset, x);
    }

    public static final void callPutOrderedInt(Object unsafe, Object o, long offset, int x) {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putIntRelease(o, offset, x);
    }

    public static final void callPutLong(Object unsafe, Object o, long offset, long x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLong(o, offset, x);
    }

    public static final void callPutLongVolatile(Object unsafe, Object o, long offset, long x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLongVolatile(o, offset, x);
    }

    public static final void callPutOrderedLong(Object unsafe, Object o, long offset, long x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLongRelease(o, offset, x);
    }

    public static final void callPutFloat(Object unsafe, Object o, long offset, float x) {
        if (!checkWriteTarget(o, offset, 4L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putFloat(o, offset, x);
    }

    public static final void callPutFloatVolatile(Object unsafe, Object o, long offset, float x) {
        if (!checkWriteTarget(o, offset, 4L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putFloatVolatile(o, offset, x);
    }

    public static final void callPutDouble(Object unsafe, Object o, long offset, double x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putDouble(o, offset, x);
    }

    public static final void callPutDoubleVolatile(Object unsafe, Object o, long offset, double x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putDoubleVolatile(o, offset, x);
    }

    private static final Object filterReadResult(Object val) {
        return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(val) ? null : val;
    }

    private static final boolean isKnownReferenceSlot(Object o, long offset) {
        if (o == null || offset < 12L) {
            return false;
        }
        if (o instanceof Object[]) {
            if (offset < REF_ARRAY_BASE) return false;
            long rel = offset - REF_ARRAY_BASE;
            if ((rel % REF_WIDTH) != 0L) return false;
            long idx = rel / REF_WIDTH;
            return idx >= 0L && idx < ((Object[]) o).length;
        }
        Class<?> cls = o.getClass();
        if (cls.isArray()) {
            return false;
        }
        if (o instanceof Class<?>) {
            long[] staticOffs = STATIC_REF_OFFSETS.get((Class<?>) o);
            if (staticOffs.length > 0 && java.util.Arrays.binarySearch(staticOffs, offset) >= 0) {
                return true;
            }
            long[] clsInstOffs = INSTANCE_REF_OFFSETS.get(Class.class);
            return clsInstOffs.length > 0 && java.util.Arrays.binarySearch(clsInstOffs, offset) >= 0;
        }
        long[] instOffs = INSTANCE_REF_OFFSETS.get(cls);
        return instOffs.length > 0 && java.util.Arrays.binarySearch(instOffs, offset) >= 0;
    }

    private static final long readRawRefBits(Unsafe u, Object o, long offset, boolean isVolatile) {
        if (REF_WIDTH == 4L) {
            int bits;
            if (u != null) {
                bits = isVolatile ? u.getIntVolatile(o, offset) : u.getInt(o, offset);
            } else if (o == null) {
                bits = boot_DirectMemory$$Lambda$0.directGetInt(offset);
            } else {
                bits = isVolatile ? boot_DirectMemory$$Lambda$0.directGetObjIntVolatile(o, offset) : boot_DirectMemory$$Lambda$0.directGetObjInt(o, offset);
            }
            return Integer.toUnsignedLong(bits);
        }
        if (u != null) {
            return isVolatile ? u.getLongVolatile(o, offset) : u.getLong(o, offset);
        }
        if (o == null) {
            return boot_DirectMemory$$Lambda$0.directGetLong(offset);
        }
        return isVolatile ? boot_DirectMemory$$Lambda$0.directGetObjLongVolatile(o, offset) : boot_DirectMemory$$Lambda$0.directGetObjLong(o, offset);
    }

    private static final Object readRefDirect(Unsafe u, Object o, long offset, boolean isVolatile) {
        if (u != null) {
            return isVolatile ? u.getReferenceVolatile(o, offset) : u.getReference(o, offset);
        }
        return isVolatile ? boot_DirectMemory$$Lambda$0.directGetReferenceVolatile(o, offset) : boot_DirectMemory$$Lambda$0.directGetReference(o, offset);
    }

    private static final long decodeRawOop(long raw) {
        if (raw == 0L) return 0L;
        if (REF_WIDTH == 4L) {
            return boot_AliceHotSpot$$Lambda$0.CompressedOops_base + (raw << boot_AliceHotSpot$$Lambda$0.CompressedOops_shift);
        }
        return raw;
    }

    private static final Object materializeVerifiedOop(Unsafe u, long raw) {
        Object[] box = new Object[1];
        if (REF_WIDTH == 4L) {
            if (u != null) u.putInt(box, REF_ARRAY_BASE, (int) raw);
            else boot_DirectMemory$$Lambda$0.directPutObjInt(box, REF_ARRAY_BASE, (int) raw);
        } else {
            if (u != null) u.putLong(box, REF_ARRAY_BASE, raw);
            else boot_DirectMemory$$Lambda$0.directPutObjLong(box, REF_ARRAY_BASE, raw);
        }
        Object val = box[0];
        box[0] = null;
        return val;
    }






    private static final Object readReferenceSafe(Unsafe u, Object o, long offset, boolean isVolatile) {
        if (isKnownReferenceSlot(o, offset)) {
            return filterReadResult(readRefDirect(u, o, offset, isVolatile));
        }
        if (o == null && !boot_AliceHotSpot$$Lambda$0.isReadableCommittedAddress(offset, (int) REF_WIDTH)) {
            return readRefDirect(u, null, offset, isVolatile);
        }
        long lastValidRaw = 0L;
        Object lastVal = null;
        for (int attempt = 0; attempt < 8; attempt++) {
            long raw1 = readRawRefBits(u, o, offset, isVolatile);
            if (raw1 == 0L) {
                return null;
            }
            boolean valid1 = boot_AliceHotSpot$$Lambda$0.isCommittedJavaOop(decodeRawOop(raw1));
            if (valid1) {
                lastValidRaw = raw1;
            }
            Object val = readRefDirect(u, o, offset, isVolatile);
            lastVal = val;
            long raw2 = readRawRefBits(u, o, offset, isVolatile);
            if (raw2 == raw1) {
                return valid1 ? filterReadResult(val) : val;
            }
        }
        if (lastValidRaw != 0L && boot_AliceHotSpot$$Lambda$0.isCommittedJavaOop(decodeRawOop(lastValidRaw))) {
            return filterReadResult(materializeVerifiedOop(u, lastValidRaw));
        }
        return lastVal;
    }

    public static final Object callGetObject(Object unsafe, Object o, long offset) {
        if (o != null && (offset < MIN_OBJECT_FIELD_OFFSET || isProtectedReadTarget(o) || !isSafeHeapRange(o, offset, REF_WIDTH))) return null;
        Unsafe u = resolveUnsafe(unsafe);
        return readReferenceSafe(u, o, offset, false);
    }

    public static final Object callGetObject(Object unsafe, Object o, int offset) {
        return callGetObject(unsafe, o, (long) offset);
    }

    public static final Object callGetObjectVolatile(Object unsafe, Object o, long offset) {
        if (o != null && (offset < MIN_OBJECT_FIELD_OFFSET || isProtectedReadTarget(o) || !isSafeHeapRange(o, offset, REF_WIDTH))) return null;
        Unsafe u = resolveUnsafe(unsafe);
        return readReferenceSafe(u, o, offset, true);
    }

    public static final void callPutObject(Object unsafe, Object o, long offset, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return;
            }
            if (u != null) u.putReference(o, offset, x);
            else boot_DirectMemory$$Lambda$0.directPutReference(o, offset, x);
            return;
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            Object v = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x);
            if (u != null) u.putReference(o, offset, v);
            else boot_DirectMemory$$Lambda$0.directPutReference(o, offset, v);
            return;
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) return;
        if (u != null) u.putReference(o, offset, x);
        else boot_DirectMemory$$Lambda$0.directPutReference(o, offset, x);
    }

    public static final void callPutObjectVolatile(Object unsafe, Object o, long offset, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return;
            }
            if (u != null) u.putReferenceVolatile(o, offset, x);
            else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, x);
            return;
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            Object v = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x);
            if (u != null) u.putReferenceVolatile(o, offset, v);
            else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, v);
            return;
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) return;
        if (u != null) u.putReferenceVolatile(o, offset, x);
        else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, x);
    }

    public static final void callPutOrderedObject(Object unsafe, Object o, long offset, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return;
            }
            if (u != null) u.putReferenceRelease(o, offset, x);
            else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, x);
            return;
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            Object v = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x);
            if (u != null) u.putReferenceRelease(o, offset, v);
            else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, v);
            return;
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) return;
        if (u != null) u.putReferenceRelease(o, offset, x);
        else boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(o, offset, x);
    }

    public static final boolean callCompareAndSwapInt(Object unsafe, Object o, long offset, int expected, int x) {
        if (!checkPutIntTarget(o, offset, x)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetInt(o, offset, expected, x);
    }

    public static final boolean callCompareAndSwapLong(Object unsafe, Object o, long offset, long expected, long x) {
        if (!checkWriteTarget(o, offset, 8L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetLong(o, offset, expected, x);
    }

    public static final boolean callCompareAndSwapObject(Object unsafe, Object o, long offset, Object expected, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return false;
            }
            return u != null ? u.compareAndSetReference(o, offset, expected, x) : boot_DirectMemory$$Lambda$0.directCasReference(o, offset, expected, x);
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            Object v = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x);
            return u != null ? u.compareAndSetReference(o, offset, expected, v) : boot_DirectMemory$$Lambda$0.directCasReference(o, offset, expected, v);
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) return false;
        return u != null ? u.compareAndSetReference(o, offset, expected, x) : boot_DirectMemory$$Lambda$0.directCasReference(o, offset, expected, x);
    }

    public static final int callGetAndSetInt(Object unsafe, Object o, long offset, int x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkPutIntTarget(o, offset, x)) return u.getIntVolatile(o, offset);
        return u.getAndSetInt(o, offset, x);
    }

    public static final long callGetAndSetLong(Object unsafe, Object o, long offset, long x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.getAndSetLong(o, offset, x);
    }

    public static final Object callGetAndSetObject(Object unsafe, Object o, long offset, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(o) ? null : readReferenceSafe(u, o, offset, true);
            }
            return u != null ? u.getAndSetReference(o, offset, x) : null;
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            return u != null ? u.getAndSetReference(o, offset, TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x)) : null;
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) {
            return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(o) ? null : readReferenceSafe(u, o, offset, true);
        }
        return u != null ? u.getAndSetReference(o, offset, x) : null;
    }

    public static final boolean callCompareAndSetBoolean(Object unsafe, Object o, long offset, boolean expected, boolean x) {
        if (!checkWriteTarget(o, offset, 1L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetBoolean(o, offset, expected, x);
    }

    public static final boolean callCompareAndSetByte(Object unsafe, Object o, long offset, byte expected, byte x) {
        if (!checkWriteTarget(o, offset, 1L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetByte(o, offset, expected, x);
    }

    public static final boolean callCompareAndSetShort(Object unsafe, Object o, long offset, short expected, short x) {
        if (!checkWriteTarget(o, offset, 2L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetShort(o, offset, expected, x);
    }

    public static final boolean callCompareAndSetChar(Object unsafe, Object o, long offset, char expected, char x) {
        if (!checkWriteTarget(o, offset, 2L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetChar(o, offset, expected, x);
    }

    public static final boolean callCompareAndSetFloat(Object unsafe, Object o, long offset, float expected, float x) {
        if (!checkWriteTarget(o, offset, 4L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetFloat(o, offset, expected, x);
    }

    public static final boolean callCompareAndSetDouble(Object unsafe, Object o, long offset, double expected, double x) {
        if (!checkWriteTarget(o, offset, 8L)) return false;
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.compareAndSetDouble(o, offset, expected, x);
    }

    public static final boolean callCompareAndExchangeBoolean(Object unsafe, Object o, long offset, boolean expected, boolean x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return false;
        if (!checkWriteTarget(o, offset, 1L)) return u.getBooleanVolatile(o, offset);
        return u.compareAndExchangeBoolean(o, offset, expected, x);
    }

    public static final byte callCompareAndExchangeByte(Object unsafe, Object o, long offset, byte expected, byte x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.compareAndExchangeByte(o, offset, expected, x);
    }

    public static final short callCompareAndExchangeShort(Object unsafe, Object o, long offset, short expected, short x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.compareAndExchangeShort(o, offset, expected, x);
    }

    public static final char callCompareAndExchangeChar(Object unsafe, Object o, long offset, char expected, char x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getCharVolatile(o, offset);
        return u.compareAndExchangeChar(o, offset, expected, x);
    }

    public static final int callCompareAndExchangeInt(Object unsafe, Object o, long offset, int expected, int x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkPutIntTarget(o, offset, x)) return u.getIntVolatile(o, offset);
        return u.compareAndExchangeInt(o, offset, expected, x);
    }

    public static final long callCompareAndExchangeLong(Object unsafe, Object o, long offset, long expected, long x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.compareAndExchangeLong(o, offset, expected, x);
    }

    public static final float callCompareAndExchangeFloat(Object unsafe, Object o, long offset, float expected, float x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0f;
        if (!checkWriteTarget(o, offset, 4L)) return u.getFloatVolatile(o, offset);
        return u.compareAndExchangeFloat(o, offset, expected, x);
    }

    public static final double callCompareAndExchangeDouble(Object unsafe, Object o, long offset, double expected, double x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0d;
        if (!checkWriteTarget(o, offset, 8L)) return u.getDoubleVolatile(o, offset);
        return u.compareAndExchangeDouble(o, offset, expected, x);
    }

    public static final Object callCompareAndExchangeObject(Object unsafe, Object o, long offset, Object expected, Object x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (o != null && o.getClass().isArray()) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isHeaderOffset(offset) || TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(o, offset, x)) {
                return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(o) ? null : readReferenceSafe(u, o, offset, true);
            }
            return u != null ? u.compareAndExchangeReference(o, offset, expected, x) : null;
        }
        if (o != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(o)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(o, offset)) {
            return u != null ? u.compareAndExchangeReference(o, offset, expected, TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(o, offset, x)) : null;
        }
        if (!checkWriteTarget(o, offset, REF_WIDTH)) {
            return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(o) ? null : readReferenceSafe(u, o, offset, true);
        }
        return u != null ? u.compareAndExchangeReference(o, offset, expected, x) : null;
    }

    public static final boolean callGetAndSetBoolean(Object unsafe, Object o, long offset, boolean x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return false;
        if (!checkWriteTarget(o, offset, 1L)) return u.getBooleanVolatile(o, offset);
        return u.getAndSetBoolean(o, offset, x);
    }

    public static final byte callGetAndSetByte(Object unsafe, Object o, long offset, byte x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.getAndSetByte(o, offset, x);
    }

    public static final short callGetAndSetShort(Object unsafe, Object o, long offset, short x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.getAndSetShort(o, offset, x);
    }

    public static final char callGetAndSetChar(Object unsafe, Object o, long offset, char x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getCharVolatile(o, offset);
        return u.getAndSetChar(o, offset, x);
    }

    public static final float callGetAndSetFloat(Object unsafe, Object o, long offset, float x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0f;
        if (!checkWriteTarget(o, offset, 4L)) return u.getFloatVolatile(o, offset);
        return u.getAndSetFloat(o, offset, x);
    }

    public static final double callGetAndSetDouble(Object unsafe, Object o, long offset, double x) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0d;
        if (!checkWriteTarget(o, offset, 8L)) return u.getDoubleVolatile(o, offset);
        return u.getAndSetDouble(o, offset, x);
    }

    public static final byte callGetAndAddByte(Object unsafe, Object o, long offset, byte delta) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.getAndAddByte(o, offset, delta);
    }

    public static final short callGetAndAddShort(Object unsafe, Object o, long offset, short delta) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.getAndAddShort(o, offset, delta);
    }

    public static final int callGetAndAddInt(Object unsafe, Object o, long offset, int delta) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 4L)) return u.getIntVolatile(o, offset);
        return u.getAndAddInt(o, offset, delta);
    }

    public static final long callGetAndAddLong(Object unsafe, Object o, long offset, long delta) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.getAndAddLong(o, offset, delta);
    }

    public static final byte callGetAndBitwiseOrByte(Object unsafe, Object o, long offset, byte mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.getAndBitwiseOrByte(o, offset, mask);
    }

    public static final short callGetAndBitwiseOrShort(Object unsafe, Object o, long offset, short mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.getAndBitwiseOrShort(o, offset, mask);
    }

    public static final int callGetAndBitwiseOrInt(Object unsafe, Object o, long offset, int mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 4L)) return u.getIntVolatile(o, offset);
        return u.getAndBitwiseOrInt(o, offset, mask);
    }

    public static final long callGetAndBitwiseOrLong(Object unsafe, Object o, long offset, long mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.getAndBitwiseOrLong(o, offset, mask);
    }

    public static final byte callGetAndBitwiseAndByte(Object unsafe, Object o, long offset, byte mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.getAndBitwiseAndByte(o, offset, mask);
    }

    public static final short callGetAndBitwiseAndShort(Object unsafe, Object o, long offset, short mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.getAndBitwiseAndShort(o, offset, mask);
    }

    public static final int callGetAndBitwiseAndInt(Object unsafe, Object o, long offset, int mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 4L)) return u.getIntVolatile(o, offset);
        return u.getAndBitwiseAndInt(o, offset, mask);
    }

    public static final long callGetAndBitwiseAndLong(Object unsafe, Object o, long offset, long mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.getAndBitwiseAndLong(o, offset, mask);
    }

    public static final byte callGetAndBitwiseXorByte(Object unsafe, Object o, long offset, byte mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 1L)) return u.getByteVolatile(o, offset);
        return u.getAndBitwiseXorByte(o, offset, mask);
    }

    public static final short callGetAndBitwiseXorShort(Object unsafe, Object o, long offset, short mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 2L)) return u.getShortVolatile(o, offset);
        return u.getAndBitwiseXorShort(o, offset, mask);
    }

    public static final int callGetAndBitwiseXorInt(Object unsafe, Object o, long offset, int mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0;
        if (!checkWriteTarget(o, offset, 4L)) return u.getIntVolatile(o, offset);
        return u.getAndBitwiseXorInt(o, offset, mask);
    }

    public static final long callGetAndBitwiseXorLong(Object unsafe, Object o, long offset, long mask) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return 0L;
        if (!checkWriteTarget(o, offset, 8L)) return u.getLongVolatile(o, offset);
        return u.getAndBitwiseXorLong(o, offset, mask);
    }

    public static final void callPutShortUnaligned(Object unsafe, Object o, long offset, short x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putShortUnaligned(o, offset, x);
    }

    public static final void callPutShortUnalignedBE(Object unsafe, Object o, long offset, short x, boolean bigEndian) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putShortUnaligned(o, offset, x, bigEndian);
    }

    public static final void callPutCharUnaligned(Object unsafe, Object o, long offset, char x) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putCharUnaligned(o, offset, x);
    }

    public static final void callPutCharUnalignedBE(Object unsafe, Object o, long offset, char x, boolean bigEndian) {
        if (!checkWriteTarget(o, offset, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putCharUnaligned(o, offset, x, bigEndian);
    }

    public static final void callPutIntUnaligned(Object unsafe, Object o, long offset, int x) {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putIntUnaligned(o, offset, x);
    }

    public static final void callPutIntUnalignedBE(Object unsafe, Object o, long offset, int x, boolean bigEndian) {
        if (!checkPutIntTarget(o, offset, x)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putIntUnaligned(o, offset, x, bigEndian);
    }

    public static final void callPutLongUnaligned(Object unsafe, Object o, long offset, long x) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLongUnaligned(o, offset, x);
    }

    public static final void callPutLongUnalignedBE(Object unsafe, Object o, long offset, long x, boolean bigEndian) {
        if (!checkWriteTarget(o, offset, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLongUnaligned(o, offset, x, bigEndian);
    }

    public static final void callCopySwapMemory(Object unsafe, Object srcBase, long srcOffset, Object destBase, long destOffset, long bytes, long elemSize) {
        if (bytes <= 0L) return;
        if (srcBase == null) {
            if (!isTrackedOffHeapRange(srcOffset, bytes)) return;
        } else {
            if (!allowForeignHeapRead(srcBase, srcOffset, bytes)) return;
        }
        if (destBase == null) {
            if (!checkNativeWrite(destOffset, bytes)) return;
        } else {
            if (!checkWriteTarget(destBase, destOffset, bytes)) return;
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.copySwapMemory(srcBase, srcOffset, destBase, destOffset, bytes, elemSize);
    }

    public static final void callSetMemoryObj(Object unsafe, Object o, long offset, long bytes, byte value) {
        if (!checkWriteTarget(o, offset, bytes)) return;
        if (o == null && !checkNativeWrite(offset, bytes)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.setMemory(o, offset, bytes, value);
        else if (o == null) boot_DirectMemory$$Lambda$0.directSetMemory(offset, bytes, value);
    }

    public static final void callCopyMemoryObj(Object unsafe, Object srcBase, long srcOffset, Object destBase, long destOffset, long bytes) {
        if (bytes <= 0L) return;
        if (srcBase == null) {
            if (!isTrackedOffHeapRange(srcOffset, bytes)) return;
        } else {
            if (!allowForeignHeapRead(srcBase, srcOffset, bytes)) return;
        }
        if (destBase == null) {
            if (!checkNativeWrite(destOffset, bytes)) return;
        } else {
            if (!checkWriteTarget(destBase, destOffset, bytes)) return;
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.copyMemory(srcBase, srcOffset, destBase, destOffset, bytes);
        else if (srcBase == null && destBase == null) boot_DirectMemory$$Lambda$0.directCopyMemory(null, srcOffset, null, destOffset, bytes);
    }

    public static final void callPutByteAddr(Object unsafe, long addr, byte x)
    {
        if (!checkNativeWrite(addr, 1L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putByte(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutByte(addr, x);
    }

    public static final void callPutShortAddr(Object unsafe, long addr, short x)
    {
        if (!checkNativeWrite(addr, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putShort(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutShort(addr, x);
    }

    public static final void callPutCharAddr(Object unsafe, long addr, char x)
    {
        if (!checkNativeWrite(addr, 2L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putChar(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutShort(addr, (short) x);
    }

    public static final void callPutIntAddr(Object unsafe, long addr, int x)
    {
        if (!checkNativeWrite(addr, 4L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putInt(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutInt(addr, x);
    }

    public static final void callPutLongAddr(Object unsafe, long addr, long x)
    {
        if (!checkNativeWrite(addr, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putLong(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutLong(addr, x);
    }

    public static final void callPutFloatAddr(Object unsafe, long addr, float x)
    {
        if (!checkNativeWrite(addr, 4L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putFloat(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutInt(addr, Float.floatToRawIntBits(x));
    }

    public static final void callPutDoubleAddr(Object unsafe, long addr, double x)
    {
        if (!checkNativeWrite(addr, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putDouble(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutLong(addr, Double.doubleToRawLongBits(x));
    }

    public static final void callPutAddress(Object unsafe, long addr, long x)
    {
        if (!checkNativeWrite(addr, 8L)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.putAddress(addr, x);
        else boot_DirectMemory$$Lambda$0.directPutLong(addr, x);
    }

    public static final void callSetMemoryAddr(Object unsafe, long addr, long bytes, byte value)
    {
        if (!checkNativeWrite(addr, bytes)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.setMemory(addr, bytes, value);
        else boot_DirectMemory$$Lambda$0.directSetMemory(addr, bytes, value);
    }

    public static final void callCopyMemoryAddr(Object unsafe, long src, long dest, long bytes)
    {
        if (bytes <= 0L || !isTrackedOffHeapRange(src, bytes) || !checkNativeWrite(dest, bytes)) return;
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.copyMemory(src, dest, bytes);
        else boot_DirectMemory$$Lambda$0.directCopyMemory(null, src, null, dest, bytes);
    }



    public static final long callObjectFieldOffset(Object unsafe, java.lang.reflect.Field f) {
        if (ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(f)) {
            throw new SecurityException("TranscenShield/Unsafe: denied objectFieldOffset on "
                    + (f != null ? f.getDeclaringClass().getName() + "#" + f.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.objectFieldOffset(f) : boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
    }

    public static final long callObjectFieldOffsetByName(Object unsafe, Class<?> c, String name) {
        if (c == null || ForeignBytecodeShield$$Lambda$0.isProtectedMemberForUnsafe(c, name)) {
            throw new SecurityException("TranscenShield/Unsafe: denied objectFieldOffset on "
                    + (c != null ? c.getName() : "null") + "#" + name);
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.objectFieldOffset(c, name) : -1L;
    }

    public static final long callStaticFieldOffset(Object unsafe, java.lang.reflect.Field f) {
        if (ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(f)) {
            throw new SecurityException("TranscenShield/Unsafe: denied staticFieldOffset on "
                    + (f != null ? f.getDeclaringClass().getName() + "#" + f.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.staticFieldOffset(f) : boot_DirectMemory$$Lambda$0.directStaticFieldOffset(f);
    }

    public static final Object callStaticFieldBase(Object unsafe, java.lang.reflect.Field f) {
        if (ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(f)) {
            throw new SecurityException("TranscenShield/Unsafe: denied staticFieldBase on "
                    + (f != null ? f.getDeclaringClass().getName() + "#" + f.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.staticFieldBase(f) : boot_DirectMemory$$Lambda$0.directStaticFieldBase(f);
    }

    public static final Object callStaticFieldBaseClass(Object unsafe, Class<?> c) {
        if (c == null || isBlockedAllocateInstanceClass(c) || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(c)) {
            throw new SecurityException("TranscenShield/Unsafe: denied staticFieldBase(Class) on "
                    + (c != null ? c.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) {
            try {
                java.lang.reflect.Method m = u.getClass().getMethod("staticFieldBase", Class.class);
                return m.invoke(u, c);
            } catch (Throwable ignored) {
            }
        }
        return c;
    }

    public static final int callFieldOffset(Object unsafe, java.lang.reflect.Field f) {
        if (ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(f)) {
            throw new SecurityException("TranscenShield/Unsafe: denied fieldOffset on "
                    + (f != null ? f.getDeclaringClass().getName() + "#" + f.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        long off = u != null ? u.objectFieldOffset(f) : boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
        return (int) off;
    }

    public static final boolean callShouldBeInitialized(Object unsafe, Class<?> c) {
        if (c == null || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(c)) {
            return false;
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && u.shouldBeInitialized(c);
    }

    public static final void callEnsureClassInitialized(Object unsafe, Class<?> c) {
        if (c == null || isBlockedAllocateInstanceClass(c) || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(c)) {
            throw new SecurityException("TranscenShield/Unsafe: denied ensureClassInitialized on "
                    + (c != null ? c.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.ensureClassInitialized(c);
    }

    public static final long callAllocateMemory(Object unsafe, long bytes) {
        if (bytes < 0L || bytes > MAX_FOREIGN_ALLOC_BYTES
                || ALLOCATED_RANGES.size() >= MAX_TRACKED_ALLOCS
                || (TOTAL_TRACKED_ALLOC_BYTES.get() + bytes) > MAX_AGGREGATE_ALLOC_BYTES) {
            throw new SecurityException("TranscenShield/Unsafe: denied allocateMemory(" + bytes + ")");
        }
        Unsafe u = resolveUnsafe(unsafe);
        long addr = u != null ? u.allocateMemory(bytes) : boot_DirectMemory$$Lambda$0.directAllocateMemory(bytes);
        recordTrackedAlloc(addr, bytes);
        return addr;
    }

    public static final long callReallocateMemory(Object unsafe, long address, long bytes) {
        if (bytes < 0L || bytes > MAX_FOREIGN_ALLOC_BYTES
                || (address != 0L && (!ALLOCATED_RANGES.containsKey(address) || boot_KlassptrAvatarClass$$Lambda$0.isProtectedNativeAddress(address, 16L)))) {
            throw new SecurityException("TranscenShield/Unsafe: denied reallocateMemory");
        }
        if (address == 0L) {
            return callAllocateMemory(unsafe, bytes);
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (bytes == 0L) {
            freeTrackedAlloc(address);
            if (u != null) u.freeMemory(address);
            else boot_DirectMemory$$Lambda$0.directFreeMemory(address);
            return 0L;
        }
        Long oldSize = ALLOCATED_RANGES.get(address);
        long prev = oldSize != null ? oldSize : 0L;
        if ((TOTAL_TRACKED_ALLOC_BYTES.get() - prev + bytes) > MAX_AGGREGATE_ALLOC_BYTES) {
            throw new SecurityException("TranscenShield/Unsafe: aggregate allocation cap exceeded in reallocateMemory");
        }
        long newAddr = u != null ? u.reallocateMemory(address, bytes) : 0L;
        if (newAddr != 0L) {
            if (newAddr != address) {
                freeTrackedAlloc(address);
            }
            recordTrackedAlloc(newAddr, bytes);
        }
        return newAddr;
    }

    public static final void callFreeMemory(Object unsafe, long address) {
        if (address == 0L || !ALLOCATED_RANGES.containsKey(address) || boot_KlassptrAvatarClass$$Lambda$0.isProtectedNativeAddress(address, 16L)) return;
        freeTrackedAlloc(address);
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null) u.freeMemory(address);
        else boot_DirectMemory$$Lambda$0.directFreeMemory(address);
    }

    public static final Object callAllocateInstance(Object unsafe, Class<?> cls) throws InstantiationException {
        if (isBlockedAllocateInstanceClass(cls)) {
            throw new SecurityException("TranscenShield/Unsafe: denied allocateInstance on " + (cls != null ? cls.getName() : "null"));
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.allocateInstance(cls) : null;
    }

    public static final Class<?> callDefineClass(
            Object unsafe, String name, byte[] b, int off, int len,
            ClassLoader loader, java.security.ProtectionDomain pd) {
        if (name != null) {
            String s = name.replace('.', '/');
            if (s.startsWith("javax/auper/endofsrparasites/")
                    || s.startsWith("java/") || s.startsWith("jdk/") || s.startsWith("sun/")) {
                throw new SecurityException("TranscenShield/Unsafe: denied defineClass in protected package: " + name);
            }
        }
        if (b != null && len >= 16 && off >= 0 && off + len <= b.length) {
            byte[] slice = (off == 0 && len == b.length) ? b : java.util.Arrays.copyOfRange(b, off, off + len);
            byte[] sanitized = ForeignBytecodeShield$$Lambda$0.sanitizeRawForeignBytes(slice, loader, true);
            if (sanitized != null && sanitized != slice) {
                b = sanitized;
                off = 0;
                len = sanitized.length;
            }
        }
        Unsafe u = resolveUnsafe(unsafe);
        return u != null ? u.defineClass(name, b, off, len, loader, pd) : null;
    }

    public static final Class<?> callDefineAnonymousClass(
            Object unsafe, Class<?> hostClass, byte[] data, Object[] cpPatches) {
        if (hostClass != null && ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(hostClass)) {
            throw new SecurityException("TranscenShield/Unsafe: denied defineAnonymousClass on host " + hostClass.getName());
        }
        if (cpPatches != null) {
            for (Object patch : cpPatches) {
                if (patch == null) continue;
                if (patch instanceof Class<?>) {
                    if (isBlockedAllocateInstanceClass((Class<?>) patch) || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe((Class<?>) patch)) {
                        throw new SecurityException("TranscenShield/Unsafe: denied cpPatch class " + ((Class<?>) patch).getName());
                    }
                } else if (isProtectedJdkInstanceWriteTarget(patch) || isProtectedReadTarget(patch) || boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(patch)) {
                    throw new SecurityException("TranscenShield/Unsafe: denied cpPatch object " + patch.getClass().getName());
                }
            }
        }
        if (data != null && data.length >= 16) {
            byte[] sanitized = ForeignBytecodeShield$$Lambda$0.sanitizeRawForeignBytes(data,
                    hostClass != null ? hostClass.getClassLoader() : null, true);
            if (sanitized != null) data = sanitized;
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return null;
        try {
            java.lang.reflect.Method m = u.getClass().getMethod("defineAnonymousClass", Class.class, byte[].class, Object[].class);
            return (Class<?>) m.invoke(u, hostClass, data, cpPatches);
        } catch (Throwable ignored) {
            throw new SecurityException("TranscenShield/Unsafe: defineAnonymousClass unavailable/denied");
        }
    }

    public static final void callPark(Object unsafe, boolean isAbsolute, long time) {
        Unsafe u = resolveUnsafe(unsafe);
        if (u == null) return;
        if (ForeignBytecodeShield$$Lambda$0.isProtectedThread(Thread.currentThread())) {
            long capped = 2_000_000L;
            if (!isAbsolute && time > 0L && time < capped) {
                capped = time;
            } else if (isAbsolute) {
                long remMs = time - System.currentTimeMillis();
                if (remMs <= 0L) return;
                long remNs = remMs * 1_000_000L;
                if (remNs < capped) capped = remNs;
            }
            u.park(false, capped);
            return;
        }
        u.park(isAbsolute, time);
    }

    public static final void callMonitorEnter(Object unsafe, Object o) {
        if (o != null && (o == UnsafeInterceptor$$Lambda$0.class
                || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(o instanceof Class<?> ? (Class<?>) o : o.getClass())
                || boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o))) {
            throw new SecurityException("TranscenShield/Unsafe: denied monitorEnter on protected target");
        }
        throw new SecurityException("TranscenShield/Unsafe: monitorEnter is forbidden");
    }

    public static final boolean callTryMonitorEnter(Object unsafe, Object o) {
        if (o != null && (o == UnsafeInterceptor$$Lambda$0.class
                || ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(o instanceof Class<?> ? (Class<?>) o : o.getClass())
                || boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(o))) {
            return false;
        }
        return false;
    }

    public static final void callThrowException(Object unsafe, Throwable ee) {
        if (ForeignBytecodeShield$$Lambda$0.isProtectedThread(Thread.currentThread())
                && (ee instanceof Error || ee instanceof SecurityException)) {
            throw new SecurityException("TranscenShield/Unsafe: blocked sneaky throwException on protected thread");
        }
        Unsafe u = resolveUnsafe(unsafe);
        if (u != null && ee != null) u.throwException(ee);
    }



    private static final boolean allowForeignHeapRead(Object o, long offset, long bytes) {
        return o != null && !isProtectedReadTarget(o) && isSafeHeapRange(o, offset, bytes);
    }

    public static final boolean callForeignGetBoolean(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && allowForeignHeapRead(o, offset, 1L) && u.getBoolean(o, offset);
    }

    public static final byte callForeignGetByte(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 1L)) ? u.getByte(o, offset) : 0;
    }

    public static final short callForeignGetShort(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 2L)) ? u.getShort(o, offset) : 0;
    }

    public static final char callForeignGetChar(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 2L)) ? u.getChar(o, offset) : 0;
    }

    public static final int callForeignGetInt(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 4L)) ? u.getInt(o, offset) : 0;
    }

    public static final long callForeignGetLong(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 8L)) ? u.getLong(o, offset) : 0L;
    }

    public static final float callForeignGetFloat(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 4L)) ? u.getFloat(o, offset) : 0.0f;
    }

    public static final double callForeignGetDouble(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 8L)) ? u.getDouble(o, offset) : 0.0d;
    }

    public static final boolean callForeignGetBooleanVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return u != null && allowForeignHeapRead(o, offset, 1L) && u.getBooleanVolatile(o, offset);
    }

    public static final byte callForeignGetByteVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 1L)) ? u.getByteVolatile(o, offset) : 0;
    }

    public static final short callForeignGetShortVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 2L)) ? u.getShortVolatile(o, offset) : 0;
    }

    public static final char callForeignGetCharVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 2L)) ? u.getCharVolatile(o, offset) : 0;
    }

    public static final int callForeignGetIntVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 4L)) ? u.getIntVolatile(o, offset) : 0;
    }

    public static final long callForeignGetLongVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 8L)) ? u.getLongVolatile(o, offset) : 0L;
    }

    public static final float callForeignGetFloatVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 4L)) ? u.getFloatVolatile(o, offset) : 0.0f;
    }

    public static final double callForeignGetDoubleVolatile(Object unsafe, Object o, long offset) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && allowForeignHeapRead(o, offset, 8L)) ? u.getDoubleVolatile(o, offset) : 0.0d;
    }

    public static final byte callForeignGetByteAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 1L)) ? u.getByte(addr) : 0;
    }

    public static final short callForeignGetShortAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 2L)) ? u.getShort(addr) : 0;
    }

    public static final char callForeignGetCharAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 2L)) ? u.getChar(addr) : 0;
    }

    public static final int callForeignGetIntAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 4L)) ? u.getInt(addr) : 0;
    }

    public static final long callForeignGetLongAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 8L)) ? u.getLong(addr) : 0L;
    }

    public static final float callForeignGetFloatAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 4L)) ? u.getFloat(addr) : 0.0f;
    }

    public static final double callForeignGetDoubleAddr(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, 8L)) ? u.getDouble(addr) : 0.0d;
    }

    public static final long callForeignGetAddress(Object unsafe, long addr) {
        Unsafe u = resolveUnsafe(unsafe);
        return (u != null && isTrackedOffHeapRange(addr, ADDRESS_SIZE)) ? u.getAddress(addr) : 0L;
    }
}
