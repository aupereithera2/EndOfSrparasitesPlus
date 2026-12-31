package javax.auper.endofsrparasites;

import java.lang.reflect.Modifier;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;










public final class ConstMethodPatcher$$Lambda$0
{
    private static final long AUTO_RESTORE_DELAY_MS = 1000L;

    private record MethodPatchRecord(
            long method,
            long constMethod,
            long bcAddr,
            byte[] origBytecode,
            int origAccessFlags,
            long uepAddr,
            byte[] origUepBytes,
            long vepAddr,
            byte[] origVepBytes,
            long origI2iEntry,
            long origFromInterpEntry,
            long origFromCompiledEntry)
            {}

    private record NativePatchRecord(long method, long origNativePtr)
    {}

    private record VtablePatchRecord(long slotAddr, long origMethod, String name, String desc)
    {}

    private record EntryHookRecord(long method, long i2iStub, long interpStub, long compiledStub)
    {}

    private static final class ClassPatchRecord
    {
        final List<MethodPatchRecord> methods = new ArrayList<>();
        final List<NativePatchRecord> natives = new ArrayList<>();
        final List<VtablePatchRecord> vtableSlots = new ArrayList<>();
        volatile long lastNeuteredAtMs;
        volatile boolean fromAllReturn;
        volatile boolean permanent;
    }

    private static final Map<Class<?>, ClassPatchRecord> PATCHED_CLASSES = new ConcurrentHashMap<>();
    private static final Set<Class<?>> RETRANSFORMED_DEOPT_ONCE = ConcurrentHashMap.newKeySet();
    private static final Object RETRANSFORM_LOCK = new Object();
    private static final Set<String> BANNED_ENTITY_TYPE_IDS = ConcurrentHashMap.newKeySet();
    private static final Set<Long> PATCHED_CONST_METHODS = ConcurrentHashMap.newKeySet();
    private static final Set<Long> PATCHED_VTABLE_SLOTS = ConcurrentHashMap.newKeySet();
    private static final Map<Long, Long> ORIGINAL_NATIVE_POINTERS = new ConcurrentHashMap<>();

    static final long getOriginalNativePointer(long method) {
        if (method == 0L) return 0L;
        Long orig = ORIGINAL_NATIVE_POINTERS.get(method);
        return orig != null ? orig.longValue() : 0L;
    }
    private static final Set<Long> HOOKED_ENTRY_METHODS = ConcurrentHashMap.newKeySet();
    private static final Set<Long> REVERSIBLE_HOOKED_ENTRIES = ConcurrentHashMap.newKeySet();
    private static final java.util.concurrent.CopyOnWriteArrayList<EntryHookRecord> HOOKED_ALLRETURN_ENTRIES =
            new java.util.concurrent.CopyOnWriteArrayList<>();

    private static final Set<Class<?>> HOOKED_ENTRY_CLASSES = java.util.Collections.synchronizedSet(
            java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>()));
    private static final java.util.concurrent.atomic.AtomicBoolean ENTRY_RESTAMP_DAEMON_STARTED =
            new java.util.concurrent.atomic.AtomicBoolean();

    static {
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(PATCHED_CLASSES);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(ORIGINAL_NATIVE_POINTERS);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(BANNED_ENTITY_TYPE_IDS);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(PATCHED_CONST_METHODS);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(PATCHED_VTABLE_SLOTS);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(HOOKED_ENTRY_METHODS);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(REVERSIBLE_HOOKED_ENTRIES);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(HOOKED_ALLRETURN_ENTRIES);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(HOOKED_ENTRY_CLASSES);
    }
    private static volatile int pendingFastRestampTicks;
    private static volatile int pendingOnStackDrainTicks;
    private static volatile long lastAutoRestoreCheckMs;

    private static final class ActiveStackSnapshot {
        private final java.util.HashMap<String, Object> framesByClass;

        ActiveStackSnapshot(java.util.HashMap<String, Object> framesByClass) {
            this.framesByClass = framesByClass;
        }

        boolean isEmpty() {
            return framesByClass == null || framesByClass.isEmpty();
        }

        boolean hasClass(String clsName) {
            if (clsName == null || framesByClass == null || framesByClass.isEmpty()) {
                return false;
            }
            if (framesByClass.containsKey(clsName)) {
                return true;
            }
            int slash = clsName.indexOf('/');
            return slash > 0 && framesByClass.containsKey(clsName.substring(0, slash));
        }

        boolean hasFrame(String clsName, String methodName) {
            if (clsName == null || framesByClass == null || framesByClass.isEmpty()) {
                return false;
            }
            if (matchesEntry(framesByClass.get(clsName), methodName)) {
                return true;
            }
            int slash = clsName.indexOf('/');
            if (slash > 0 && matchesEntry(framesByClass.get(clsName.substring(0, slash)), methodName)) {
                return true;
            }
            return false;
        }

        @SuppressWarnings("unchecked")
        private static boolean matchesEntry(Object entry, String methodName) {
            if (entry == null) {
                return false;
            }
            if (methodName == null || methodName.isEmpty()) {
                return true;
            }
            if (entry instanceof String) {
                return methodName.equals(entry);
            }
            return ((java.util.HashSet<String>) entry).contains(methodName);
        }
    }

    private static final class DeferredOnStackBci {
        final Class<?> cls;
        final String clsName;
        final ClassPatchRecord rec;
        final long method;
        final String methodName;
        final String desc;
        final int origAccessFlags;
        final boolean returnTrueBool;
        final int passThroughSlot;
        final Object[] liveFallback;
        final long[] reversibleOrigEntries;
        final boolean restoreCompilableOnCommit;
        final byte[] customPatch;
        final long customConstMethod;
        final long customBcAddr;
        volatile boolean cancelled;

        DeferredOnStackBci(
                Class<?> cls,
                String clsName,
                ClassPatchRecord rec,
                long method,
                String methodName,
                String desc,
                int origAccessFlags,
                boolean returnTrueBool,
                int passThroughSlot,
                Object[] liveFallback,
                long[] reversibleOrigEntries,
                boolean restoreCompilableOnCommit,
                byte[] customPatch,
                long customConstMethod,
                long customBcAddr) {
            this.cls = cls;
            this.clsName = clsName;
            this.rec = rec;
            this.method = method;
            this.methodName = methodName;
            this.desc = desc;
            this.origAccessFlags = origAccessFlags;
            this.returnTrueBool = returnTrueBool;
            this.passThroughSlot = passThroughSlot;
            this.liveFallback = liveFallback;
            this.reversibleOrigEntries = reversibleOrigEntries;
            this.restoreCompilableOnCommit = restoreCompilableOnCommit;
            this.customPatch = customPatch;
            this.customConstMethod = customConstMethod;
            this.customBcAddr = customBcAddr;
        }
    }

    private static final java.util.concurrent.ConcurrentLinkedQueue<DeferredOnStackBci> DEFERRED_ONSTACK_BCIS =
            new java.util.concurrent.ConcurrentLinkedQueue<DeferredOnStackBci>();
    private static final Set<Long> DEFERRED_ONSTACK_METHODS = ConcurrentHashMap.newKeySet();

    @SuppressWarnings("unchecked")
    private static final void addSnapshotFrame(
            java.util.HashMap<String, Object> map, String clsName, String methodName) {
        if (clsName == null || clsName.isEmpty() || methodName == null || methodName.isEmpty()) {
            return;
        }
        Object prev = map.get(clsName);
        if (prev == null) {
            map.put(clsName, methodName);
        } else if (prev instanceof String) {
            if (!methodName.equals(prev)) {
                java.util.HashSet<String> set = new java.util.HashSet<String>(4);
                set.add((String) prev);
                set.add(methodName);
                map.put(clsName, set);
            }
        } else {
            ((java.util.HashSet<String>) prev).add(methodName);
        }
    }






    private static final ActiveStackSnapshot snapshotActiveStackFrames() {
        java.util.HashMap<String, Object> map = new java.util.HashMap<String, Object>(64);
        try {
            for (Thread t : TranscenNative$$Lambda$0.allLiveThreads()) {
                if (t == null) {
                    continue;
                }
                Thread.State st = t.getState();
                if (st == Thread.State.NEW || st == Thread.State.TERMINATED) {
                    continue;
                }
                StackTraceElement[] frames = t.getStackTrace();
                if (frames == null) {
                    continue;
                }
                for (int i = 0; i < frames.length; i++) {
                    StackTraceElement ste = frames[i];
                    if (ste == null) {
                        continue;
                    }
                    String cn = ste.getClassName();
                    String mn = ste.getMethodName();
                    if (cn == null || mn == null) {
                        continue;
                    }
                    addSnapshotFrame(map, cn, mn);
                    int slash = cn.indexOf('/');
                    if (slash > 0) {
                        addSnapshotFrame(map, cn.substring(0, slash), mn);
                    }
                    int plus = cn.indexOf('+');
                    if (plus > 0) {
                        addSnapshotFrame(map, cn.substring(0, plus), mn);
                    }
                }
            }
        } catch (Throwable ignored) {
        }
        return new ActiveStackSnapshot(map);
    }

    private static final void enqueueDeferredOnStackBci(DeferredOnStackBci item) {
        if (item == null || item.method == 0L) {
            return;
        }
        if (DEFERRED_ONSTACK_METHODS.add(item.method)) {
            DEFERRED_ONSTACK_BCIS.add(item);
        }
        pendingOnStackDrainTicks = 20;
        ensureEntryRestampSweeper();
    }

    private static final void restoreReversibleEntriesDirect(long method, long[] reversibleOrigEntries) {
        if (method == 0L || reversibleOrigEntries == null || reversibleOrigEntries.length != 3) {
            return;
        }
        if (HOOKED_ENTRY_METHODS.contains(method) || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) {
            return;
        }
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset, reversibleOrigEntries[0]);
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset, reversibleOrigEntries[1]);
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset, reversibleOrigEntries[2]);
        boot_DirectMemory$$Lambda$0.directFullFence();
        REVERSIBLE_HOOKED_ENTRIES.remove(method);
    }

    private static final void cancelDeferredOnStackForRecord(ClassPatchRecord rec) {
        if (rec == null || DEFERRED_ONSTACK_BCIS.isEmpty()) {
            return;
        }
        for (DeferredOnStackBci item : DEFERRED_ONSTACK_BCIS) {
            if (item != null && item.rec == rec && !item.cancelled) {
                item.cancelled = true;
                restoreReversibleEntriesDirect(item.method, item.reversibleOrigEntries);
            }
        }
    }






    private static final void drainDeferredOnStackBcis() {
        if (DEFERRED_ONSTACK_BCIS.isEmpty() || !SUPPORTED) {
            return;
        }
        List<DeferredOnStackBci> batch = new ArrayList<DeferredOnStackBci>(8);
        DeferredOnStackBci polled;
        while ((polled = DEFERRED_ONSTACK_BCIS.poll()) != null) {
            batch.add(polled);
        }
        if (batch.isEmpty()) {
            return;
        }
        ActiveStackSnapshot snap = snapshotActiveStackFrames();
        for (int i = 0; i < batch.size(); i++) {
            DeferredOnStackBci item = batch.get(i);
            try {
                if (item.cancelled) {
                    restoreReversibleEntriesDirect(item.method, item.reversibleOrigEntries);
                    DEFERRED_ONSTACK_METHODS.remove(item.method);
                    continue;
                }
                if (item.rec != null && !item.rec.permanent && !item.rec.fromAllReturn
                        && PATCHED_CLASSES.get(item.cls) != item.rec) {
                    restoreReversibleEntriesDirect(item.method, item.reversibleOrigEntries);
                    DEFERRED_ONSTACK_METHODS.remove(item.method);
                    continue;
                }
                if (snap.hasFrame(item.clsName, item.methodName) || MethodDecompiler$$Lambda$0.hasCompiledCode(item.method)) {
                    DEFERRED_ONSTACK_BCIS.add(item);
                    continue;
                }
                if (item.rec == null) {

                    patchMixinVoidBytecodeDirect(item.method);
                } else {
                    synchronized (item.rec) {
                        if (item.cancelled
                                || (!item.rec.permanent && !item.rec.fromAllReturn
                                && PATCHED_CLASSES.get(item.cls) != item.rec)) {
                            restoreReversibleEntriesDirect(item.method, item.reversibleOrigEntries);
                            DEFERRED_ONSTACK_METHODS.remove(item.method);
                            continue;
                        }
                        if (item.customPatch != null) {
                            if (item.customConstMethod > 0x10000L
                                    && !PATCHED_CONST_METHODS.contains(item.customConstMethod)) {
                                int codeSize = boot_AliceHotSpot$$Lambda$0.getCodeSize(item.customConstMethod);
                                if (codeSize >= item.customPatch.length && item.customBcAddr != 0L) {
                                    byte[] aligned = alignedPatchBytes(item.customBcAddr, codeSize, item.customPatch);
                                    boot_AliceHotSpot$$Lambda$0.putBytes(item.customBcAddr, aligned);
                                    boot_DirectMemory$$Lambda$0.directFullFence();
                                    PATCHED_CONST_METHODS.add(item.customConstMethod);
                                }
                            }
                            if (item.restoreCompilableOnCommit && !HOOKED_ENTRY_METHODS.contains(item.method)) {
                                boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(item.method, item.origAccessFlags);
                            }
                        } else {
                            boolean ok = neuterMethodPtr(
                                    item.rec, item.method, item.desc, item.origAccessFlags,
                                    item.returnTrueBool, item.passThroughSlot,
                                    item.liveFallback, item.reversibleOrigEntries);
                            if (!ok && item.reversibleOrigEntries != null) {
                                restoreReversibleEntriesDirect(item.method, item.reversibleOrigEntries);
                            }
                            if (item.restoreCompilableOnCommit && !HOOKED_ENTRY_METHODS.contains(item.method)) {
                                boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(item.method, item.origAccessFlags);
                            }
                        }
                    }
                }
                DEFERRED_ONSTACK_METHODS.remove(item.method);
            } catch (Throwable ignored) {
                DEFERRED_ONSTACK_METHODS.remove(item.method);
            }
        }
    }

    private static final void ensureEntryRestampSweeper() {
        if (!ENTRY_RESTAMP_DAEMON_STARTED.compareAndSet(false, true)) {
            return;
        }
        boot_AliceHotSpot$$Lambda$0.spawnNativeDaemon("lt-entry-restamp", new Runnable() {
            @Override
            public final void run() {
                while (true) {
                    try {
                        int fast = pendingFastRestampTicks;
                        int onStackBurst = !DEFERRED_ONSTACK_BCIS.isEmpty() ? pendingOnStackDrainTicks : 0;
                        if (fast > 0 || onStackBurst > 0) {
                            if (fast > 0) {
                                pendingFastRestampTicks = fast - 1;
                            }
                            if (onStackBurst > 0) {
                                pendingOnStackDrainTicks = onStackBurst - 1;
                            }
                            Thread.sleep(50L);
                        } else {
                            Thread.sleep(2000L);
                        }
                        if (!DEFERRED_ONSTACK_BCIS.isEmpty()) {
                            drainDeferredOnStackBcis();
                        }
                        restampAllReturnEntries();
                    } catch (InterruptedException interrupted) {
                        Thread.interrupted();
                    } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:98", ignored); 
                    }
                }
            }
        }, Thread.NORM_PRIORITY);
    }

    static final void triggerEntryRestampBurst() {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED
                || (HOOKED_ALLRETURN_ENTRIES.isEmpty() && !InterpreterDispatchHook$$Lambda$0.isActive())) {
            return;
        }
        pendingFastRestampTicks = 15;
        ensureEntryRestampSweeper();
    }

    private static final boolean hookThreeEntriesCustom(
            Class<?> cls, Class<?> extraRefCls, long method, long i2iStub, long interpStub, long compStub) {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || method == 0L
                || i2iStub == 0L || interpStub == 0L || compStub == 0L) {
            return false;
        }
        boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset, i2iStub);
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset, interpStub);
        boot_DirectMemory$$Lambda$0.directPutLong(method + boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset, compStub);
        boot_DirectMemory$$Lambda$0.directFullFence();
        REVERSIBLE_HOOKED_ENTRIES.remove(method);
        if (cls != null) {
            HOOKED_ENTRY_CLASSES.add(cls);
        }
        if (extraRefCls != null) {
            HOOKED_ENTRY_CLASSES.add(extraRefCls);
        }
        if (HOOKED_ENTRY_METHODS.add(method)) {
            HOOKED_ALLRETURN_ENTRIES.add(new EntryHookRecord(method, i2iStub, interpStub, compStub));
            ensureEntryRestampSweeper();
            return true;
        }
        return false;
    }

    private static final boolean hookThreeEntries(Class<?> cls, long method, char ret, boolean returnTrueBool) {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || method == 0L) {
            return false;
        }
        long[] stubs = boot_AliceHotSpot$$Lambda$0.entryHookStubsFor(ret, returnTrueBool);
        if (stubs == null || stubs.length < 3) {
            return false;
        }
        return hookThreeEntriesCustom(cls, null, method, stubs[0], stubs[1], stubs[2]);
    }






    private static final long[] tryHookThreeEntriesReversible(long method, char ret, boolean returnTrueBool) {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || method == 0L) {
            return null;
        }
        if (HOOKED_ENTRY_METHODS.contains(method) || REVERSIBLE_HOOKED_ENTRIES.contains(method)) {
            return null;
        }
        if (MethodDecompiler$$Lambda$0.hasCompiledCode(method)) {
            return null;
        }
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        long origI2i = boot_DirectMemory$$Lambda$0.directGetLong(method + i2iOff);
        long origInterp = boot_DirectMemory$$Lambda$0.directGetLong(method + interpOff);
        long origComp = boot_DirectMemory$$Lambda$0.directGetLong(method + compOff);
        if (origI2i <= 0x10000L || origComp <= 0x10000L || origInterp != origI2i) {
            return null;
        }
        if (MethodDecompiler$$Lambda$0.hasCompiledCode(method)) {
            return null;
        }
        long[] stubs = boot_AliceHotSpot$$Lambda$0.entryHookStubsFor(ret, returnTrueBool);
        if (stubs == null || stubs.length < 3 || stubs[0] == 0L || stubs[1] == 0L || stubs[2] == 0L) {
            return null;
        }
        if (origI2i == stubs[0] || origComp == stubs[2]) {
            return null;
        }
        boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
        boot_DirectMemory$$Lambda$0.directPutLong(method + i2iOff, stubs[0]);
        boot_DirectMemory$$Lambda$0.directPutLong(method + interpOff, stubs[1]);
        boot_DirectMemory$$Lambda$0.directPutLong(method + compOff, stubs[2]);
        boot_DirectMemory$$Lambda$0.directFullFence();
        REVERSIBLE_HOOKED_ENTRIES.add(method);
        return new long[]{origI2i, origInterp, origComp};
    }

    static final void restampAllReturnEntries() {
        InterpreterDispatchHook$$Lambda$0.restamp();
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || HOOKED_ALLRETURN_ENTRIES.isEmpty()) {
            return;
        }
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        boolean touched = false;
        for (int i = 0, n = HOOKED_ALLRETURN_ENTRIES.size(); i < n; i++) {
            EntryHookRecord hr = HOOKED_ALLRETURN_ENTRIES.get(i);
            long m = hr.method;
            if (!boot_AliceHotSpot$$Lambda$0.isValidMethodPtr(m)) {
                continue;
            }
            if (boot_DirectMemory$$Lambda$0.directGetLong(m + i2iOff) != hr.i2iStub
                    || boot_DirectMemory$$Lambda$0.directGetLong(m + interpOff) != hr.interpStub
                    || boot_DirectMemory$$Lambda$0.directGetLong(m + compOff) != hr.compiledStub) {
                boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                boot_DirectMemory$$Lambda$0.directPutLong(m + i2iOff, hr.i2iStub);
                boot_DirectMemory$$Lambda$0.directPutLong(m + interpOff, hr.interpStub);
                boot_DirectMemory$$Lambda$0.directPutLong(m + compOff, hr.compiledStub);
                touched = true;
            }
        }
        if (touched) {
            boot_DirectMemory$$Lambda$0.directFullFence();
        }
    }

    private static final String normalizeCodeLocation(java.net.URL url) {
        if (url == null) return null;
        String raw;
        try {
            java.nio.file.Path p = java.nio.file.Paths.get(url.toURI()).toAbsolutePath().normalize();
            return p.toString().replace('\\', '/').toLowerCase(java.util.Locale.ROOT);
        } catch (Throwable ignored) {
            raw = url.toString();
        }
        if (raw == null || raw.isEmpty()) return null;
        String s = raw.replace('\\', '/');
        while (s.startsWith("union:") || s.startsWith("jar:") || s.startsWith("file:")) {
            if (s.startsWith("union:")) s = s.substring(6);
            else if (s.startsWith("jar:")) s = s.substring(4);
            else if (s.startsWith("file:")) s = s.substring(5);
        }
        int bang = s.indexOf("!/");
        if (bang >= 0) {
            s = s.substring(0, bang);
        }
        int encHash = s.lastIndexOf("%23");
        if (encHash >= 0) {
            String tail = s.substring(encHash + 3);
            if (!tail.isEmpty() && tail.chars().allMatch(Character::isDigit)) {
                s = s.substring(0, encHash);
            }
        }
        int hash = s.lastIndexOf('#');
        if (hash >= 0) {
            String tail = s.substring(hash + 1);
            if (!tail.isEmpty() && tail.chars().allMatch(Character::isDigit)) {
                s = s.substring(0, hash);
            }
        }
        try {
            s = java.net.URLDecoder.decode(s, java.nio.charset.StandardCharsets.UTF_8);
        } catch (Throwable ignored) {
        }
        while (s.length() >= 3 && s.charAt(0) == '/' && s.charAt(2) == ':') {
            s = s.substring(1);
        }
        while (s.startsWith("//")) {
            s = s.substring(1);
        }
        if (s.length() >= 3 && s.charAt(0) == '/' && s.charAt(2) == ':') {
            s = s.substring(1);
        }
        return s.replace('\\', '/').toLowerCase(java.util.Locale.ROOT);
    }

    private static final boolean isProtectedModId(String lower) {
        return lower == null || lower.length() < 2
                || "minecraft".equals(lower)
                || "forge".equals(lower)
                || "endofsrparasites".equals(lower)
                || "geckolib".equals(lower)
                || "entryhookmod".equals(lower);
    }

    private static final Set<String> resolveTargetModIds(java.util.Collection<Class<?>> victimClasses) {
        Set<String> modIds = new java.util.HashSet<>();
        if (victimClasses == null || victimClasses.isEmpty()) {
            return modIds;
        }
        Set<String> victimLocations = new java.util.HashSet<>();
        Set<String> victimModules = new java.util.HashSet<>();
        for (Class<?> cls : victimClasses) {
            if (cls == null || isProtectedOrVanilla(cls)) continue;
            try {
                Module mod = cls.getModule();
                if (mod != null && mod.isNamed()) {
                    String mn = mod.getName();
                    if (mn != null && !mn.isEmpty()) {
                        victimModules.add(mn.toLowerCase(java.util.Locale.ROOT));
                    }
                }
            } catch (Throwable ignored) {
            }
            try {
                java.security.ProtectionDomain pd = cls.getProtectionDomain();
                java.security.CodeSource cs = pd == null ? null : pd.getCodeSource();
                String loc = normalizeCodeLocation(cs == null ? null : cs.getLocation());
                if (loc != null && !loc.isEmpty()) {
                    victimLocations.add(loc);
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:244", ignored); 
            }
        }
        if (victimLocations.isEmpty() && victimModules.isEmpty()) {
            return modIds;
        }
        try {
            net.minecraftforge.fml.ModList modList = net.minecraftforge.fml.ModList.get();
            if (modList != null) {
                for (net.minecraftforge.forgespi.language.IModFileInfo fileInfo : modList.getModFiles()) {
                    if (fileInfo == null || fileInfo.getFile() == null || fileInfo.getFile().getFilePath() == null) {
                        continue;
                    }
                    String modPath = fileInfo.getFile().getFilePath().toAbsolutePath().normalize()
                            .toString().replace('\\', '/').toLowerCase(java.util.Locale.ROOT);
                    boolean matched = false;
                    for (String vLoc : victimLocations) {
                        if (vLoc.equals(modPath) || vLoc.endsWith("/" + modPath) || modPath.endsWith("/" + vLoc)) {
                            matched = true;
                            break;
                        }
                    }
                    if (!matched && !victimModules.isEmpty()) {
                        for (net.minecraftforge.forgespi.language.IModInfo modInfo : fileInfo.getMods()) {
                            if (modInfo != null && modInfo.getModId() != null
                                    && victimModules.contains(modInfo.getModId().toLowerCase(java.util.Locale.ROOT))) {
                                matched = true;
                                break;
                            }
                        }
                    }
                    if (!matched) continue;
                    for (net.minecraftforge.forgespi.language.IModInfo modInfo : fileInfo.getMods()) {
                        if (modInfo == null) continue;
                        String id = modInfo.getModId();
                        if (id == null) continue;
                        String lower = id.toLowerCase(java.util.Locale.ROOT);
                        if (!isProtectedModId(lower)) {
                            modIds.add(lower);
                        }
                    }
                }
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:283", ignored); 
        }
        if (modIds.isEmpty() && !victimModules.isEmpty()) {
            for (String m : victimModules) {
                if (!isProtectedModId(m) && !m.startsWith("java.") && !m.startsWith("jdk.")) {
                    modIds.add(m);
                }
            }
        }
        return modIds;
    }

    private static final int nextJvmTypeEnd(String desc, int start, int limit) {
        int i = start;
        while (i < limit && desc.charAt(i) == '[') i++;
        if (i >= limit) return -1;
        if (desc.charAt(i) == 'L') {
            int semi = desc.indexOf(';', i + 1);
            return (semi > i && semi < limit) ? (semi + 1) : -1;
        }
        return i + 1;
    }








    private static final int[] findIdentityPassThroughSpec(String desc, boolean isStatic) {
        if (desc == null) return null;
        int close = desc.indexOf(')');
        if (close <= 1 || close + 1 >= desc.length()) return null;
        char rc = desc.charAt(close + 1);
        if (rc != 'L' && rc != '[') return null;
        String retDesc = desc.substring(close + 1);

        if ("Ljava/lang/Object;".equals(retDesc)) return null;

        int slot = isStatic ? 0 : 1;
        int intOrd = isStatic ? 0 : 1;
        int matchedSlot = -1;
        int matchedIntOrd = -1;
        int matchCount = 0;
        int pos = 1;
        while (pos < close) {
            char c = desc.charAt(pos);
            int end = nextJvmTypeEnd(desc, pos, close);
            if (end <= pos || end > close) return null;
            if ((end - pos) == retDesc.length()
                    && desc.regionMatches(pos, retDesc, 0, retDesc.length())) {
                if (++matchCount > 1) {
                    return null;
                }
                matchedSlot = slot;
                matchedIntOrd = intOrd;
            }
            slot += (c == 'J' || c == 'D') ? 2 : 1;
            if (c != 'F' && c != 'D') {
                intOrd++;
            }
            pos = end;
        }
        if (matchCount != 1 || matchedSlot < 0 || matchedSlot > 255 || matchedIntOrd < 0 || matchedIntOrd > 5 || slot <= 0) {
            return null;
        }
        return new int[]{ matchedSlot, slot, matchedIntOrd };
    }

    private static final byte[] identityPassThroughBytecodes(int paramSlot) {
        if (paramSlot < 0 || paramSlot > 255) return null;
        switch (paramSlot) {
            case 0: return new byte[]{ (byte) 0x2A, (byte) 0xB0 };
            case 1: return new byte[]{ (byte) 0x2B, (byte) 0xB0 };
            case 2: return new byte[]{ (byte) 0x2C, (byte) 0xB0 };
            case 3: return new byte[]{ (byte) 0x2D, (byte) 0xB0 };
            default: return new byte[]{ (byte) 0x19, (byte) paramSlot, (byte) 0xB0 };
        }
    }

    private static final boolean hasMcOrForgeSuperclass(Class<?> cls) {
        if (cls == null) return false;
        for (Class<?> cur = cls.getSuperclass(); cur != null && cur != Object.class; cur = cur.getSuperclass()) {
            if (InterceptedWhitelist$$Lambda$0.isMinecraft(cur) || InterceptedWhitelist$$Lambda$0.isForge(cur)) {
                return true;
            }
        }
        return false;
    }

    private static final long[] tryBuildMixinPassThroughStub(String name, String desc, boolean isStatic) {
        if (!(name.startsWith("localvar$") || name.startsWith("modify$")
                || name.startsWith("modifyReturnValue$") || name.startsWith("constant$"))) {
            return null;
        }
        int close = desc.indexOf(')');
        if (close <= 1 || close + 1 >= desc.length()) return null;
        String retDesc = desc.substring(close + 1);
        if ("V".equals(retDesc)) return null;
        int pos = 1;
        int firstEnd = nextJvmTypeEnd(desc, pos, close);
        if (firstEnd <= pos || firstEnd > close) return null;
        if (!desc.regionMatches(pos, retDesc, 0, retDesc.length()) || (firstEnd - pos) != retDesc.length()) {
            return null;
        }
        int totalSlots = isStatic ? 0 : 1;
        while (pos < close) {
            char c = desc.charAt(pos);
            int end = nextJvmTypeEnd(desc, pos, close);
            if (end <= pos || end > close) return null;
            totalSlots += (c == 'J' || c == 'D') ? 2 : 1;
            pos = end;
        }
        char rc = retDesc.charAt(0);
        int retKind = rc == 'F' ? 1 : (rc == 'D' ? 2 : (rc == 'J' ? 3 : 0));
        return boot_AliceHotSpot$$Lambda$0.getOrCreatePassThroughStub(isStatic, retKind, totalSlots);
    }

    private static final boolean matchesTargetModMixin(String methodName, Set<String> targetModIds) {
        String lower = methodName.toLowerCase(java.util.Locale.ROOT);
        if (lower.contains("$endofsrparasites$") || lower.contains("$forge$") || lower.contains("$minecraft$")) {
            return false;
        }
        for (String modId : targetModIds) {
            if (lower.contains("$" + modId + "$")) {
                return true;
            }
        }
        return false;
    }





    static final int disarmTargetModMixinsPermanent(
            java.util.Collection<Class<?>> victimClasses, Set<Class<?>> modifiedHostsOut) {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) {
            return 0;
        }
        Set<String> targetModIds = resolveTargetModIds(victimClasses);
        if (targetModIds.isEmpty()) {
            return 0;
        }
        Class<?>[] loaded = TranscenNative$$Lambda$0.loadedClasses();
        if (loaded == null || loaded.length == 0) {
            return 0;
        }
        long[] voidStubs = boot_AliceHotSpot$$Lambda$0.entryHookStubsFor('V', false);
        if (voidStubs == null || voidStubs.length < 3) {
            return 0;
        }
        int disarmed = 0;
        ActiveStackSnapshot stackSnap = null;
        for (int i = 0; i < loaded.length; i++) {
            Class<?> host = loaded[i];
            if (host == null || host.isInterface() || host.isPrimitive() || host.isArray()) continue;
            if (!(InterceptedWhitelist$$Lambda$0.isMinecraft(host) || InterceptedWhitelist$$Lambda$0.isForge(host))
                    || InterceptedWhitelist$$Lambda$0.isOwn(host)) {
                continue;
            }
            try {
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(host);
                boolean hostTouched = false;
                for (int m = 0; m < methods.length; m++) {
                    long methodPtr = methods[m];
                    if (methodPtr == 0L || HOOKED_ENTRY_METHODS.contains(methodPtr)) continue;
                    int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(methodPtr);
                    if ((acc & Modifier.ABSTRACT) != 0) continue;
                    String name = boot_AliceHotSpot$$Lambda$0.getMethodName(methodPtr);
                    if (name.isEmpty()) continue;
                    boolean isHandler = name.startsWith("handler$");
                    boolean isModifier = !isHandler && (name.startsWith("localvar$")
                            || name.startsWith("modify$")
                            || name.startsWith("modifyReturnValue$")
                            || name.startsWith("constant$"));
                    if (!isHandler && !isModifier) continue;
                    if (!matchesTargetModMixin(name, targetModIds)) continue;
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(methodPtr);
                    if (desc.isEmpty()) continue;
                    if (isHandler
                            && desc.endsWith(")V")
                            && desc.contains("Lorg/spongepowered/asm/mixin/injection/callback/CallbackInfo")) {
                        InterpreterDispatchHook$$Lambda$0.registerMethod(methodPtr, 'V', false);
                        boolean hooked = hookThreeEntriesCustom(host, null, methodPtr, voidStubs[0], voidStubs[1], voidStubs[2]);
                        if (stackSnap == null) {
                            stackSnap = snapshotActiveStackFrames();
                        }
                        boolean bcPatched;
                        if (MethodDecompiler$$Lambda$0.hasCompiledCode(methodPtr) || stackSnap.hasFrame(host.getName(), name)) {
                            enqueueDeferredOnStackBci(new DeferredOnStackBci(
                                    host, host.getName(), null, methodPtr, name, desc, acc,
                                    false, -1, null, null, false, null, 0L, 0L));
                            bcPatched = false;
                        } else {
                            bcPatched = patchMixinVoidBytecodeDirect(methodPtr);
                        }
                        if (hooked || bcPatched) {
                            disarmed++;
                            hostTouched = true;
                        }
                    } else if (isModifier) {
                        boolean isStatic = (acc & Modifier.STATIC) != 0;
                        long[] pt = tryBuildMixinPassThroughStub(name, desc, isStatic);
                        if (pt != null && hookThreeEntriesCustom(host, null, methodPtr, pt[0], pt[1], pt[2])) {
                            disarmed++;
                            hostTouched = true;
                        }
                    }
                }
                if (hostTouched && modifiedHostsOut != null) {
                    modifiedHostsOut.add(host);
                }
            } catch (Throwable ignored) {
            }
        }
        return disarmed;
    }

    private static final boolean patchMixinVoidBytecodeDirect(long methodPtr) {
        if (methodPtr == 0L || !SUPPORTED) return false;
        try {
            long constMethod = boot_DirectMemory$$Lambda$0.directGetAddress(methodPtr + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
            if (constMethod == 0L || PATCHED_CONST_METHODS.contains(constMethod)) return false;
            long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(constMethod);
            int codeSize = boot_AliceHotSpot$$Lambda$0.getCodeSize(constMethod);
            if (bcAddr == 0L || codeSize <= 0) return false;
            byte[] aligned = alignedPatchBytes(bcAddr, codeSize, new byte[]{(byte) 0xB1});
            boot_AliceHotSpot$$Lambda$0.putBytes(bcAddr, aligned);
            boot_DirectMemory$$Lambda$0.directFullFence();
            PATCHED_CONST_METHODS.add(constMethod);
            return true;
        } catch (Throwable ignored) {
            return false;
        }
    }





    static final void flushReinforcedDeoptAndRestamp(java.util.Collection<Class<?>> newlyPatched) {
        Class<?>[] loaded = TranscenNative$$Lambda$0.loadedClasses();
        Set<Class<?>> modified = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        if (newlyPatched != null) {
            for (Class<?> c : newlyPatched) {
                if (c != null) modified.add(c);
            }
        }
        Set<Class<?>> callers = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        if (loaded != null) {
            for (int i = 0; i < loaded.length; i++) {
                Class<?> c = loaded[i];
                if (c != null && !c.isPrimitive() && !c.isArray() && c.getClassLoader() != null
                        && c != MethodDecompiler$$Lambda$0.class
                        && c != boot_AliceHotSpot$$Lambda$0.class
                        && !InterceptedWhitelist$$Lambda$0.isOwn(c)
                        && !modified.contains(c)) {
                    callers.add(c);
                }
            }
        }
        if (!modified.isEmpty() || !callers.isEmpty()) {
            MethodDecompiler$$Lambda$0.tryDecompileClassesBatch(modified, callers);
        }
        InterpreterDispatchHook$$Lambda$0.activateIfNeeded();
        restampAllReturnEntries();
        triggerEntryRestampBurst();
    }

    private static volatile boolean deathStubsResolved;
    private static volatile long deathStubFalse;
    private static volatile long deathStubTrue;
    private static volatile long deathStubZeroFloat;
    private static volatile long deathStubVoid;


    private static final class DeathVtableStubs
    {
        public boolean alwaysFalse() { return false; }
        public boolean alwaysTrue() { return true; }
        public float alwaysZeroFloat() { return 0.0F; }
        public void noopVoid() {}
    }

    private static final boolean ensureDeathVtableStubs()
    {
        if (deathStubsResolved)
        {
            return deathStubFalse != 0L && deathStubTrue != 0L;
        }
        synchronized (DeathVtableStubs.class)
        {
            if (deathStubsResolved)
            {
                return deathStubFalse != 0L && deathStubTrue != 0L;
            }
            try
            {

                DeathVtableStubs warmup = new DeathVtableStubs();
                if (warmup.alwaysFalse() || !warmup.alwaysTrue() || warmup.alwaysZeroFloat() != 0.0F)
                {
                    return false;
                }
                warmup.noopVoid();
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(DeathVtableStubs.class);
                for (long m : methods)
                {
                    if (m == 0L) continue;
                    String name = boot_AliceHotSpot$$Lambda$0.getMethodName(m);
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(m);
                    if ("alwaysFalse".equals(name) && "()Z".equals(desc))
                    {
                        boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                        deathStubFalse = m;
                    } else if ("alwaysTrue".equals(name) && "()Z".equals(desc))
                    {
                        boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                        deathStubTrue = m;
                    } else if ("alwaysZeroFloat".equals(name) && "()F".equals(desc))
                    {
                        boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                        deathStubZeroFloat = m;
                    } else if ("noopVoid".equals(name) && "()V".equals(desc))
                    {
                        boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                        deathStubVoid = m;
                    }
                }
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:506", ignored); 
            }
            deathStubsResolved = true;
            return deathStubFalse != 0L && deathStubTrue != 0L;
        }
    }


    private static final Set<String> SAFE_ENTITY_GETTERS = Set.of(
            "getUUID", "m_20148_",
            "getStringUUID", "m_20149_",
            "getId", "m_19879_",
            "getType", "m_6095_",
            "level", "m_9236_",
            "getCommandSenderWorld", "m_20193_",
            "getServer", "m_20194_",
            "position", "m_20182_",
            "getX", "m_20185_",
            "getY", "m_20186_",
            "getZ", "m_20189_",
            "getRandomX", "m_20208_",
            "getRandomY", "m_20187_",
            "getRandomZ", "m_20262_",
            "m_20165_", "m_20227_", "m_20246_",
            "getBbWidth", "m_20205_",
            "getBbHeight", "m_20206_",
            "getYRot", "m_146908_",
            "getXRot", "m_146909_",
            "getDeltaMovement", "m_20184_",
            "getBoundingBox", "m_20191_",
            "getBoundingBoxForCulling", "m_6921_",
            "shouldRender", "m_6000_",
            "shouldRenderAtSqrDistance", "m_6783_",
            "getDimensions", "m_6972_",
            "getPose", "m_20089_",
            "getEyeHeight", "m_20192_",
            "getEyePosition", "m_146892_",
            "blockPosition", "m_20183_",
            "getOnPos", "m_20099_",
            "chunkPosition", "m_146902_",
            "getName", "m_7755_",
            "getDisplayName", "m_5446_",
            "getCustomName", "m_7770_",
            "hasCustomName", "m_8077_",
            "getTypeName", "m_5677_",
            "getEntityData", "m_20088_",
            "getAttributes", "m_21204_",
            "getAttribute", "m_21051_",
            "getMaxHealth", "m_21233_",
            "getCombatTracker", "m_21231_",
            "getPersistentData",
            "defineSynchedData", "m_8097_",
            "getAgeProperty", "m_7959_",
            "getShapeProperty", "m_7978_",
            "getStateDefinition", "m_49965_",
            "getShape", "m_5940_",
            "getCollisionShape", "m_5939_",
            "getOcclusionShape", "m_7952_",
            "getBlockSupportShape", "m_7947_",
            "getInteractionShape", "m_6079_",
            "getVisualShape", "m_5909_",
            "getFluidState", "m_5888_",
            "getBlock", "m_40614_", "getBlockRaw",
            "getFluid",
            "getDefaultType", "m_43228_",
            "toString", "hashCode", "equals", "getClass"
    );

    static final boolean isSafeEntityGetter(String name)
    {
        return name != null && SAFE_ENTITY_GETTERS.contains(name);
    }

    private static final Set<String> TRUE_DEATH_METHODS = Set.of(
            "isDeadOrDying", "m_21224_",
            "isRemoved", "m_213877_"
    );


    private static final Set<String> CORE_VANILLA_HOSTS = Set.of(
            "net.minecraft.client.Minecraft",
            "net.minecraft.client.renderer.GameRenderer",
            "net.minecraft.client.renderer.LevelRenderer",
            "net.minecraft.client.renderer.ItemInHandRenderer",
            "net.minecraft.client.renderer.entity.EntityRenderDispatcher",
            "net.minecraft.client.renderer.entity.ItemRenderer",
            "net.minecraft.client.renderer.block.BlockRenderDispatcher",
            "net.minecraft.client.gui.Gui",
            "net.minecraftforge.client.gui.overlay.ForgeGui",
            "net.minecraft.client.gui.GuiGraphics",
            "net.minecraft.client.gui.screens.Screen",
            "net.minecraft.client.MouseHandler",
            "net.minecraft.client.KeyboardHandler",
            "net.minecraft.client.multiplayer.MultiPlayerGameMode",
            "net.minecraft.client.multiplayer.ClientLevel",
            "net.minecraft.client.multiplayer.ClientPacketListener",
            "net.minecraft.client.player.LocalPlayer",
            "net.minecraft.client.particle.ParticleEngine",
            "net.minecraft.client.sounds.SoundManager",
            "net.minecraft.client.sounds.SoundEngine",
            "com.mojang.blaze3d.platform.Window",
            "com.mojang.blaze3d.pipeline.RenderTarget",
            "com.mojang.blaze3d.pipeline.MainTarget",
            "com.mojang.blaze3d.vertex.BufferBuilder",
            "net.minecraft.server.MinecraftServer",
            "net.minecraft.server.dedicated.DedicatedServer",
            "net.minecraft.client.server.IntegratedServer",
            "net.minecraft.server.players.PlayerList",
            "net.minecraft.client.server.IntegratedPlayerList",
            "net.minecraft.server.level.ServerLevel",
            "net.minecraft.server.level.ServerPlayer",
            "net.minecraft.server.level.ServerPlayerGameMode",
            "net.minecraft.server.level.ServerChunkCache",
            "net.minecraft.server.level.ChunkMap",
            "net.minecraft.server.network.ServerGamePacketListenerImpl",
            "net.minecraft.world.level.Level",
            "net.minecraft.world.level.entity.PersistentEntitySectionManager",
            "net.minecraft.world.level.entity.TransientEntitySectionManager",
            "net.minecraft.world.level.entity.EntityLookup",
            "net.minecraft.world.level.entity.EntitySectionStorage",
            "net.minecraft.world.level.entity.EntityTickList",
            "net.minecraft.world.level.entity.LevelEntityGetterAdapter"
    );

    private static final boolean isCoreVanillaHost(Class<?> cls) {
        return cls != null && CORE_VANILLA_HOSTS.contains(cls.getName());
    }

    private static final boolean IS_X64 = detectX64();

    private static final boolean detectX64() {
        String arch = System.getProperty("os.arch", "").toLowerCase(java.util.Locale.ROOT);
        return arch.contains("amd64") || arch.contains("x86_64");
    }

    private static final boolean hasAnyCompiledMethod(List<long[]> items) {
        for (int i = 0; i < items.size(); i++) {
            if (MethodDecompiler$$Lambda$0.hasCompiledCode(items.get(i)[0])) {
                return true;
            }
        }
        return false;
    }

    private static final void drainCompiledMethods(Class<?> cls, Class<?> safeSuper, List<long[]> items, boolean hadVtable) {
        boolean flushed;
        if (hadVtable) {
            flushed = MethodDecompiler$$Lambda$0.tryDecompileHierarchy(cls, safeSuper, false);
        } else {
            flushed = MethodDecompiler$$Lambda$0.tryDecompile(cls);
        }
        if (!flushed || !hasAnyCompiledMethod(items)) {
            return;
        }
        Thread.yield();
        if (hasAnyCompiledMethod(items)) {
            MethodDecompiler$$Lambda$0.tryDecompile(cls);
        }
    }

    private static final byte[] earlyReturnVepStub(String desc, boolean returnTrueBool) {
        if (desc == null) {
            return null;
        }
        int close = desc.indexOf(')');
        if (close < 0 || close + 1 >= desc.length()) {
            return null;
        }
        char ret = desc.charAt(close + 1);
        switch (ret) {
            case 'V':
                return new byte[]{(byte) 0xC3};
            case 'Z':
                if (returnTrueBool) {
                    return new byte[]{(byte) 0xB8, 0x01, 0x00, 0x00, 0x00, (byte) 0xC3};
                }
                return new byte[]{0x31, (byte) 0xC0, (byte) 0xC3};
            case 'B':
            case 'C':
            case 'S':
            case 'I':
            case 'J':
            case 'L':
            case '[':
                return new byte[]{0x31, (byte) 0xC0, (byte) 0xC3};
            case 'F':
                return new byte[]{0x0F, 0x57, (byte) 0xC0, (byte) 0xC3};
            case 'D':
                return new byte[]{0x66, 0x0F, 0x57, (byte) 0xC0, (byte) 0xC3};
            default:
                return null;
        }
    }

    private static final Object[] patchLiveNMethodFallback(long method, String desc, boolean returnTrueBool) {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.isValidMethodPtr(method) || boot_AliceHotSpot$$Lambda$0.Method_code_offset <= 0L) {
            return null;
        }
        long nmethod = boot_DirectMemory$$Lambda$0.directGetLong(method + boot_AliceHotSpot$$Lambda$0.Method_code_offset);
        if (!boot_AliceHotSpot$$Lambda$0.isValidLiveNMethod(nmethod, method)) {
            return null;
        }
        byte[] stub = earlyReturnVepStub(desc, returnTrueBool);
        if (stub == null || stub.length == 0) {
            return null;
        }
        long uep = boot_AliceHotSpot$$Lambda$0.nmethod_entry_point_offset > 0L
                ? boot_DirectMemory$$Lambda$0.directGetLong(nmethod + boot_AliceHotSpot$$Lambda$0.nmethod_entry_point_offset) : 0L;
        byte[] origUep = null;
        if (uep > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(uep)) {
            origUep = boot_AliceHotSpot$$Lambda$0.readBytes(uep, stub.length);
            boot_AliceHotSpot$$Lambda$0.putBytes(uep, stub);
        } else {
            uep = 0L;
        }
        long vep = boot_AliceHotSpot$$Lambda$0.nmethod_verified_entry_point_offset > 0L
                ? boot_DirectMemory$$Lambda$0.directGetLong(nmethod + boot_AliceHotSpot$$Lambda$0.nmethod_verified_entry_point_offset) : 0L;
        byte[] origVep = null;
        if (vep > 0x10000L && vep != uep && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(vep)) {
            origVep = boot_AliceHotSpot$$Lambda$0.readBytes(vep, stub.length);
            boot_AliceHotSpot$$Lambda$0.putBytes(vep, stub);
        } else {
            vep = 0L;
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        if (uep == 0L && vep == 0L) {
            return null;
        }
        return new Object[]{Long.valueOf(uep), origUep, Long.valueOf(vep), origVep};
    }

    private static final void restoreLiveNMethodEntry(MethodPatchRecord methodPatch) {
        if (!IS_X64 || methodPatch == null || boot_AliceHotSpot$$Lambda$0.Method_code_offset <= 0L
                || !boot_AliceHotSpot$$Lambda$0.isValidMethodPtr(methodPatch.method)) {
            return;
        }
        long uepAddr = methodPatch.uepAddr;
        byte[] origUep = methodPatch.origUepBytes;
        long vepAddr = methodPatch.vepAddr;
        byte[] origVep = methodPatch.origVepBytes;
        if ((uepAddr == 0L || origUep == null) && (vepAddr == 0L || origVep == null)) {
            return;
        }
        long nmethod = boot_DirectMemory$$Lambda$0.directGetLong(methodPatch.method + boot_AliceHotSpot$$Lambda$0.Method_code_offset);
        if (!boot_AliceHotSpot$$Lambda$0.isValidLiveNMethod(nmethod, methodPatch.method)) {
            return;
        }
        boolean restoredAny = false;
        if (uepAddr != 0L && origUep != null && boot_AliceHotSpot$$Lambda$0.nmethod_entry_point_offset > 0L) {
            long curUep = boot_DirectMemory$$Lambda$0.directGetLong(nmethod + boot_AliceHotSpot$$Lambda$0.nmethod_entry_point_offset);
            if (curUep == uepAddr && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(uepAddr)) {
                boot_AliceHotSpot$$Lambda$0.putBytes(uepAddr, origUep);
                restoredAny = true;
            }
        }
        if (vepAddr != 0L && origVep != null && boot_AliceHotSpot$$Lambda$0.nmethod_verified_entry_point_offset > 0L) {
            long curVep = boot_DirectMemory$$Lambda$0.directGetLong(nmethod + boot_AliceHotSpot$$Lambda$0.nmethod_verified_entry_point_offset);
            if (curVep == vepAddr && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(vepAddr)) {
                boot_AliceHotSpot$$Lambda$0.putBytes(vepAddr, origVep);
                restoredAny = true;
            }
        }
        if (restoredAny) {
            boot_DirectMemory$$Lambda$0.directFullFence();
        }
    }

    public static final boolean SUPPORTED = boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset > 0
            && boot_AliceHotSpot$$Lambda$0.ConstMethod_SIZE > 0
            && boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset > 0;


    static final boolean neuterSpecificMethod(Class<?> cls, String methodName, String desc, byte[] patch) {
        if (cls == null || methodName == null || patch == null || !SUPPORTED) {
            return false;
        }
        return neuterSpecificMethodsBatch(
                cls,
                java.util.Collections.singletonList(methodName),
                java.util.Collections.singletonList(desc),
                java.util.Collections.singletonList(patch)) > 0;
    }







    static final int neuterSpecificMethodsBatch(
            Class<?> cls,
            List<String> methodNames,
            List<String> descs,
            List<byte[]> patches) {
        if (cls == null || methodNames == null || patches == null || methodNames.isEmpty()
                || methodNames.size() != patches.size() || !SUPPORTED) {
            return 0;
        }
        try {
            int reqCount = methodNames.size();
            boolean needsPatch = false;
            long[] probeMethods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
            for (int m = 0; m < probeMethods.length && !needsPatch; m++) {
                long methodPtr = probeMethods[m];
                if (methodPtr == 0L) {
                    continue;
                }
                String curName = boot_AliceHotSpot$$Lambda$0.getMethodName(methodPtr);
                if (curName.isEmpty()) {
                    continue;
                }
                String curDesc = null;
                for (int r = 0; r < reqCount; r++) {
                    String wantedName = methodNames.get(r);
                    byte[] wantedPatch = patches.get(r);
                    if (wantedName == null || wantedPatch == null || !wantedName.equals(curName)) {
                        continue;
                    }
                    String wantedDesc = (descs != null && r < descs.size()) ? descs.get(r) : null;
                    if (wantedDesc != null) {
                        if (curDesc == null) {
                            curDesc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(methodPtr);
                        }
                        if (!wantedDesc.equals(curDesc)) {
                            continue;
                        }
                    }
                    long cm = boot_DirectMemory$$Lambda$0.directGetAddress(methodPtr + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                    if (cm > 0x10000L && !PATCHED_CONST_METHODS.contains(cm)) {
                        needsPatch = true;
                        break;
                    }
                }
            }
            if (!needsPatch) {
                return 0;
            }
            boolean retransformed = false;
            if (!RETRANSFORMED_DEOPT_ONCE.contains(cls)) {
                synchronized (RETRANSFORM_LOCK) {
                    if (!RETRANSFORMED_DEOPT_ONCE.contains(cls)) {
                        retransformed = TranscenPatch$$Lambda$0.retransformDeopt(cls);
                        if (retransformed) {
                            RETRANSFORMED_DEOPT_ONCE.add(cls);
                        }
                    }
                }
            }
            ClassPatchRecord rec = getOrCreatePatchRecord(cls);
            rec.lastNeuteredAtMs = System.currentTimeMillis();
            rec.permanent = true;
            List<long[]> targets = new ArrayList<long[]>(reqCount);
            List<String> targetNames = new ArrayList<String>(reqCount);
            List<String> targetDescs = new ArrayList<String>(reqCount);
            List<byte[]> targetPatches = new ArrayList<byte[]>(reqCount);
            synchronized (rec) {
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
                for (int m = 0; m < methods.length; m++) {
                    long methodPtr = methods[m];
                    if (methodPtr == 0L) {
                        continue;
                    }
                    String curName = boot_AliceHotSpot$$Lambda$0.getMethodName(methodPtr);
                    if (curName.isEmpty()) {
                        continue;
                    }
                    String curDesc = null;
                    byte[] matchedPatch = null;
                    for (int r = 0; r < reqCount; r++) {
                        String wantedName = methodNames.get(r);
                        byte[] wantedPatch = patches.get(r);
                        if (wantedName == null || wantedPatch == null || !wantedName.equals(curName)) {
                            continue;
                        }
                        String wantedDesc = (descs != null && r < descs.size()) ? descs.get(r) : null;
                        if (curDesc == null) {
                            curDesc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(methodPtr);
                        }
                        if (wantedDesc != null && !wantedDesc.equals(curDesc)) {
                            continue;
                        }
                        matchedPatch = wantedPatch;
                        break;
                    }
                    if (matchedPatch == null) {
                        continue;
                    }
                    long constMethod = boot_DirectMemory$$Lambda$0.directGetAddress(methodPtr + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                    if (constMethod <= 0x10000L || PATCHED_CONST_METHODS.contains(constMethod)) {
                        continue;
                    }
                    long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(constMethod);
                    int codeSize = boot_AliceHotSpot$$Lambda$0.getCodeSize(constMethod);
                    if (bcAddr == 0L || codeSize < matchedPatch.length) {
                        continue;
                    }
                    int origAcc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(methodPtr);
                    boot_AliceHotSpot$$Lambda$0.antiOptimization(methodPtr);
                    targets.add(new long[]{methodPtr, constMethod, bcAddr, origAcc});
                    targetNames.add(curName);
                    targetDescs.add(curDesc != null ? curDesc : "");
                    targetPatches.add(matchedPatch);
                }
            }
            if (targets.isEmpty()) {
                return 0;
            }
            if (!retransformed || hasAnyCompiledMethod(targets)) {
                drainCompiledMethods(cls, null, targets, false);
            }
            ActiveStackSnapshot stackSnap = snapshotActiveStackFrames();
            String clsName = cls.getName();
            boolean clsOnStack = stackSnap.hasClass(clsName);
            int patchedCount = 0;
            boolean needPostDeopt = false;
            synchronized (rec) {
                boolean patchedLiveFallback = false;
                for (int i = 0; i < targets.size(); i++) {
                    long[] target = targets.get(i);
                    if (MethodDecompiler$$Lambda$0.hasCompiledCode(target[0])) {
                        patchLiveNMethodFallback(target[0], targetDescs.get(i), false);
                        patchedLiveFallback = true;
                    }
                }
                if (patchedLiveFallback) {
                    boot_DirectMemory$$Lambda$0.directFullFence();
                    Thread.yield();
                }
                for (int i = 0; i < targets.size(); i++) {
                    long[] target = targets.get(i);
                    boolean stillCompiled = MethodDecompiler$$Lambda$0.hasCompiledCode(target[0]);
                    if (stillCompiled || (clsOnStack && stackSnap.hasFrame(clsName, targetNames.get(i)))) {
                        enqueueDeferredOnStackBci(new DeferredOnStackBci(
                                cls, clsName, rec, target[0], targetNames.get(i), targetDescs.get(i),
                                (int) target[3], false, -1, null, null, true,
                                targetPatches.get(i), target[1], target[2]));
                        if (stillCompiled) {
                            needPostDeopt = true;
                        }
                        continue;
                    }
                    byte[] aligned = alignedPatchBytes(target[2], boot_AliceHotSpot$$Lambda$0.getCodeSize(target[1]), targetPatches.get(i));
                    boot_AliceHotSpot$$Lambda$0.putBytes(target[2], aligned);
                    boot_DirectMemory$$Lambda$0.directFullFence();
                    PATCHED_CONST_METHODS.add(target[1]);
                    patchedCount++;
                    boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(target[0], (int) target[3]);
                }
            }
            if (needPostDeopt) {
                MethodDecompiler$$Lambda$0.tryDecompile(cls);
            }
            return patchedCount;
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:911", ignored); 
            return 0;
        }
    }

    static final void neuterKakikuHotspots(Class<?>[] loaded)
    {
        if (!SUPPORTED || loaded == null) return;
        for (Class<?> loadedClass : loaded)
        {
            if (loadedClass != null && "kakiku.pig2mod.MyHelper".equals(loadedClass.getName()))
            {
                neuterSpecificMethod(loadedClass, "onEntityJoinWorld", null, new byte[]{(byte) 0xB1});
                return;
            }
        }
    }

    static final void neuterKakikuHotspots(ClassLoader loader)
    {
        if (!SUPPORTED) return;
        for (ClassLoader currentLoader = loader != null ? loader : ConstMethodPatcher$$Lambda$0.class.getClassLoader(); currentLoader != null; currentLoader = currentLoader.getParent())
        {
            Class<?> helper = boot_AliceHotSpot$$Lambda$0.findLoadedClass(currentLoader, "kakiku.pig2mod.MyHelper");
            if (helper != null)
            {
                neuterSpecificMethod(helper, "onEntityJoinWorld", null, new byte[]{(byte) 0xB1});
                return;
            }
        }
    }

    public static final boolean VTABLE_SUPPORTED = boot_AliceHotSpot$$Lambda$0.InstanceKlass_SIZE > 0
            && boot_AliceHotSpot$$Lambda$0.Klass_vtable_len_offset > 0
            && boot_AliceHotSpot$$Lambda$0.vtableEntry_SIZE > 0;

    private ConstMethodPatcher$$Lambda$0()
    {}

    static final boolean isClassNeutered(Class<?> cls)
    {
        if (cls == null || PATCHED_CLASSES.isEmpty()) return false;
        for (Class<?> cur = cls; cur != null && !isProtectedOrVanilla(cur); cur = cur.getSuperclass())
        {
            if (PATCHED_CLASSES.containsKey(cur)) return true;
        }
        return false;
    }

    private static final boolean isClassPermanentlyNeutered(Class<?> cls)
    {
        if (cls == null || PATCHED_CLASSES.isEmpty()) return false;
        for (Class<?> cur = cls; cur != null && !isProtectedOrVanilla(cur); cur = cur.getSuperclass())
        {
            ClassPatchRecord rec = PATCHED_CLASSES.get(cur);
            if (rec != null && rec.permanent) return true;
        }
        return false;
    }

    static final String entityTypeKeyOf(net.minecraft.world.entity.Entity entity)
    {
        if (entity == null) return null;
        try
        {
            net.minecraft.world.entity.EntityType<?> type = entity.getType();
            if (type == null) return null;
            net.minecraft.resources.ResourceLocation key = net.minecraftforge.registries.ForgeRegistries.ENTITY_TYPES.getKey(type);
            if (key != null) return key.toString();
            return type.toString();
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:981", ignored); 
            return null;
        }
    }

    static final void banEntityTypeIdsPermanent(java.util.Collection<String> typeIds)
    {
        if (typeIds == null || typeIds.isEmpty()) return;
        for (String key : typeIds)
        {
            if (key != null && !key.isEmpty() && !"minecraft:player".equals(key) && !key.startsWith("endofsrparasites:"))
            {
                BANNED_ENTITY_TYPE_IDS.add(key);
            }
        }
    }

    static final boolean hasPermanentBans()
    {
        return !BANNED_ENTITY_TYPE_IDS.isEmpty() || !PATCHED_CLASSES.isEmpty();
    }

    static final boolean isEntityPermanentlyBanned(Object candidate)
    {
        if (PATCHED_CLASSES.isEmpty() && BANNED_ENTITY_TYPE_IDS.isEmpty()) return false;
        if (!(candidate instanceof net.minecraft.world.entity.Entity)) return false;
        net.minecraft.world.entity.Entity entity = (net.minecraft.world.entity.Entity) candidate;
        if (AvatarAbsoluteDamageClass$$Lambda$0.transcenIgnored(entity)
                || InterceptedWhitelist$$Lambda$0.isOwn(entity.getClass()))
        {
            return false;
        }
        if (isClassPermanentlyNeutered(entity.getClass())) return true;
        if (!BANNED_ENTITY_TYPE_IDS.isEmpty())
        {
            String key = entityTypeKeyOf(entity);
            if (key != null && BANNED_ENTITY_TYPE_IDS.contains(key)) return true;
        }
        return false;
    }

    private static final List<Class<?>> collectForeignHierarchyTopDown(Class<?> cls) {
        List<Class<?>> chain = new ArrayList<>(4);
        for (Class<?> cur = cls; cur != null && !isProtectedOrVanilla(cur); cur = cur.getSuperclass()) {
            chain.add(cur);
        }
        java.util.Collections.reverse(chain);
        return chain;
    }





    static final int neuterEntityClass(Class<?> cls) {
        if (cls == null || !SUPPORTED) {
            return 0;
        }
        int total = 0;
        List<Class<?>> chain = collectForeignHierarchyTopDown(cls);
        for (int i = 0; i < chain.size(); i++) {
            total += neuterSingleClassInternal(chain.get(i), true, false, false, false);
        }
        return total;
    }






    static final int neuterEntityClassPermanent(Class<?> cls) {
        return neuterEntityClassPermanent(cls, false);
    }

    static final int neuterEntityClassPermanent(Class<?> cls, boolean disarmNatives) {
        return neuterEntityClassPermanentDeferred(cls, disarmNatives, null, null);
    }

    static final int neuterEntityClassPermanentDeferred(
            Class<?> cls,
            boolean disarmNatives,
            Set<Class<?>> batchDeoptTargets,
            List<DeferredBytecodeBatch> deferredBytecodes) {
        if (cls == null || !SUPPORTED) {
            return 0;
        }
        int total = 0;
        List<Class<?>> chain = collectForeignHierarchyTopDown(cls);
        for (int i = 0; i < chain.size(); i++) {
            total += neuterSingleClassInternal(chain.get(i), true, disarmNatives, false, true, batchDeoptTargets, deferredBytecodes);
        }
        return total;
    }

    static final void neuterLoadedClassesByNamePermanent(List<String> classNames) {
        if (!SUPPORTED || classNames == null || classNames.isEmpty()) {
            return;
        }
        java.util.HashSet<String> wanted = new java.util.HashSet<String>(classNames);
        java.util.HashSet<String> wantedHiddenBases = null;
        for (int i = 0; i < classNames.size(); i++) {
            String n = classNames.get(i);
            int slash = n == null ? -1 : n.indexOf('/');
            if (slash > 0) {
                if (wantedHiddenBases == null) wantedHiddenBases = new java.util.HashSet<String>(4);
                wantedHiddenBases.add(n.substring(0, slash));
            }
        }
        Class<?>[] loaded = TranscenNative$$Lambda$0.loadedClasses();
        if (loaded == null) {
            return;
        }
        List<Class<?>> matched = new ArrayList<>();
        Set<Class<?>> modified = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        List<DeferredBytecodeBatch> deferred = new ArrayList<DeferredBytecodeBatch>();
        for (int i = 0; i < loaded.length; i++) {
            Class<?> c = loaded[i];
            if (c == null) continue;
            String cn = c.getName();
            boolean hit = wanted.contains(cn);
            if (!hit && wantedHiddenBases != null) {
                int slash = cn.indexOf('/');
                if (slash > 0 && wantedHiddenBases.contains(cn.substring(0, slash))) {
                    hit = true;
                }
            }
            if (hit && !AvatarAbsoluteKillClass$$Lambda$0.isVanillaPlayerOrUiHookClass(c)) {
                neuterEntityClassPermanentDeferred(c, true, modified, deferred);
                matched.add(c);
                modified.add(c);
            }
        }
        if (!matched.isEmpty()) {
            disarmTargetModMixinsPermanent(matched, modified);
            flushReinforcedDeoptAndRestamp(modified);
            commitDeferredBytecodes(deferred, true);
        }
    }





    static final class DeferredBytecodeBatch {
        final ClassPatchRecord rec;
        final Class<?> cls;
        final List<long[]> pendingBytecodes;
        final List<String> pendingDescs;

        DeferredBytecodeBatch(
                ClassPatchRecord rec,
                Class<?> cls,
                List<long[]> pendingBytecodes,
                List<String> pendingDescs) {
            this.rec = rec;
            this.cls = cls;
            this.pendingBytecodes = pendingBytecodes;
            this.pendingDescs = pendingDescs;
        }
    }

    static final int neuterForeignClass(Class<?> cls) {
        return neuterForeignClass(cls, null);
    }

    static final int neuterForeignClass(Class<?> cls, Set<Class<?>> batchDeoptTargets) {
        return neuterForeignClassDeferred(cls, batchDeoptTargets, null);
    }

    static final int neuterForeignClassDeferred(
            Class<?> cls,
            Set<Class<?>> batchDeoptTargets,
            List<DeferredBytecodeBatch> deferredBytecodes) {
        if (cls == null || !SUPPORTED) {
            return 0;
        }
        if (isProtectedOrVanilla(cls)) {
            return 0;
        }
        int total = 0;
        boolean disarmNatives = true;
        List<Class<?>> chain = collectForeignHierarchyTopDown(cls);
        for (int i = 0; i < chain.size(); i++) {
            total += neuterSingleClassInternal(chain.get(i), true, disarmNatives, true, true, batchDeoptTargets, deferredBytecodes);
        }
        return total;
    }








    static final int commitDeferredBytecodes(List<DeferredBytecodeBatch> batches, boolean deoptFlushed) {
        if (batches == null || batches.isEmpty() || !SUPPORTED) {
            return 0;
        }

        ActiveStackSnapshot stackSnap = deoptFlushed ? snapshotActiveStackFrames() : null;
        int patched = 0;
        for (int b = 0; b < batches.size(); b++) {
            DeferredBytecodeBatch batch = batches.get(b);
            if (batch == null || batch.rec == null || batch.pendingBytecodes == null || batch.pendingBytecodes.isEmpty()) {
                continue;
            }
            String clsName = batch.cls != null ? batch.cls.getName() : null;
            boolean clsOnStack = stackSnap != null && clsName != null && stackSnap.hasClass(clsName);
            synchronized (batch.rec) {
                try {
                    for (int i = 0; i < batch.pendingBytecodes.size(); i++) {
                        long[] item = batch.pendingBytecodes.get(i);
                        String desc = batch.pendingDescs.get(i);
                        boolean returnTrue = item[2] != 0L;
                        int ptSlot = item.length >= 4 ? (int) item[3] : -1;
                        if (!deoptFlushed || MethodDecompiler$$Lambda$0.hasCompiledCode(item[0])) {
                            if (ptSlot < 0 && MethodDecompiler$$Lambda$0.hasCompiledCode(item[0])
                                    && patchLiveNMethodFallback(item[0], desc, returnTrue) != null) {
                                patched++;
                            }
                            continue;
                        }
                        if (clsOnStack) {
                            String mName = boot_AliceHotSpot$$Lambda$0.getMethodName(item[0]);
                            if (stackSnap.hasFrame(clsName, mName)) {


                                enqueueDeferredOnStackBci(new DeferredOnStackBci(
                                        batch.cls, clsName, batch.rec, item[0], mName, desc,
                                        (int) item[1], returnTrue, ptSlot, null, null, false, null, 0L, 0L));
                                continue;
                            }
                        }
                        if (neuterMethodPtr(batch.rec, item[0], desc, (int) item[1], returnTrue, ptSlot, null, null)) {
                            patched++;
                        }
                    }
                } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:commitDeferredBytecodes", ignored);
                }
            }
        }
        return patched;
    }







    private static final ClassPatchRecord getOrCreatePatchRecord(Class<?> cls)
    {
        ClassPatchRecord existing = PATCHED_CLASSES.get(cls);
        if (existing != null) return existing;
        ClassPatchRecord created = new ClassPatchRecord();
        ClassPatchRecord raced = PATCHED_CLASSES.putIfAbsent(cls, created);
        return raced != null ? raced : created;
    }


    static final int restoreClass(Class<?> cls)
    {
        if (cls == null || PATCHED_CLASSES.isEmpty()) return 0;
        int restored = 0;
        for (Class<?> cur = cls; cur != null && !isProtectedOrVanilla(cur); cur = cur.getSuperclass())
        {
            restored += restoreSingleClass(cur, false);
        }
        return restored;
    }


    static final void restoreAll() {
        List<Class<?>> vtableRestored = new ArrayList<>();
        for (Map.Entry<Class<?>, ClassPatchRecord> entry : new ArrayList<>(PATCHED_CLASSES.entrySet())) {
            ClassPatchRecord rec = entry.getValue();
            if (rec.permanent || rec.fromAllReturn) {
                continue;
            }
            boolean hadVtable = !rec.vtableSlots.isEmpty() || !rec.methods.isEmpty();
            int restoredCount = restoreSingleClass(entry.getKey(), true);
            if (restoredCount > 0 && hadVtable) {
                vtableRestored.add(entry.getKey());
            }
        }
        if (!vtableRestored.isEmpty()) {
            MethodDecompiler$$Lambda$0.tryDecompileClassesBatch(vtableRestored, true);
            for (Class<?> restoredClass : vtableRestored) {
                MethodDecompiler$$Lambda$0.resetClass(restoredClass);
            }
        }
        restoreDanglingNativePointers();
    }





    static final void tickAutoRestore() {
        if (PATCHED_CLASSES.isEmpty()) {
            return;
        }
        long now = System.currentTimeMillis();
        if (now - lastAutoRestoreCheckMs < 400L) {
            return;
        }
        lastAutoRestoreCheckMs = now;
        for (Map.Entry<Class<?>, ClassPatchRecord> entry : new ArrayList<>(PATCHED_CLASSES.entrySet())) {
            Class<?> cls = entry.getKey();
            ClassPatchRecord rec = entry.getValue();
            if (rec.permanent || rec.fromAllReturn) {
                continue;
            }
            if (now - rec.lastNeuteredAtMs < AUTO_RESTORE_DELAY_MS) {
                continue;
            }
            if (TranscenAnnihilation$$Lambda$0.hasPendingOfClass(cls) || AvatarAbsoluteDamageClass$$Lambda$0.hasPendingOfClass(cls)) {
                rec.lastNeuteredAtMs = now;
                continue;
            }
            restoreSingleClass(cls, false);
        }
    }

    private static final int restoreSingleClass(Class<?> cls, boolean deferDeopt)
    {
        ClassPatchRecord existing = PATCHED_CLASSES.get(cls);
        if (existing != null && existing.permanent) return 0;
        ClassPatchRecord rec = PATCHED_CLASSES.remove(cls);
        if (rec == null) return 0;
        if (rec.permanent)
        {
            PATCHED_CLASSES.putIfAbsent(cls, rec);
            return 0;
        }
        int restored = 0;
        boolean needHierarchyDeopt = false;
        Class<?> safeSuper = null;
        synchronized (rec) {
            cancelDeferredOnStackForRecord(rec);
            boolean hadMethods = !rec.methods.isEmpty();
            for (MethodPatchRecord methodPatch : rec.methods) {
                try {
                    boot_AliceHotSpot$$Lambda$0.putBytes(methodPatch.bcAddr, methodPatch.origBytecode);
                    boot_DirectMemory$$Lambda$0.directFullFence();
                    if (methodPatch.origI2iEntry != 0L
                            && methodPatch.origFromInterpEntry != 0L
                            && methodPatch.origFromCompiledEntry != 0L
                            && !HOOKED_ENTRY_METHODS.contains(methodPatch.method)
                            && boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) {
                        boot_DirectMemory$$Lambda$0.directPutLong(methodPatch.method + boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset, methodPatch.origI2iEntry);
                        boot_DirectMemory$$Lambda$0.directPutLong(methodPatch.method + boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset, methodPatch.origFromInterpEntry);
                        boot_DirectMemory$$Lambda$0.directPutLong(methodPatch.method + boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset, methodPatch.origFromCompiledEntry);
                        boot_DirectMemory$$Lambda$0.directFullFence();
                        REVERSIBLE_HOOKED_ENTRIES.remove(methodPatch.method);
                    }
                    boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(methodPatch.method, methodPatch.origAccessFlags);
                    restoreLiveNMethodEntry(methodPatch);
                    PATCHED_CONST_METHODS.remove(methodPatch.constMethod);
                    restored++;
                } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1278", ignored); 
                }
            }
            rec.methods.clear();
            for (NativePatchRecord nativePatch : rec.natives) {
                try {
                    if (nativePatch.method != 0L && nativePatch.origNativePtr != 0L) {
                        if (boot_AliceHotSpot$$Lambda$0.Method_SIZE > 0) {
                            boot_KlassptrAvatarClass$$Lambda$0.unprotectMethodSlot(nativePatch.method + boot_AliceHotSpot$$Lambda$0.Method_SIZE);
                        }
                        boot_AliceHotSpot$$Lambda$0.setNativePointer(nativePatch.method, nativePatch.origNativePtr);
                    }
                    ORIGINAL_NATIVE_POINTERS.remove(nativePatch.method);
                    restored++;
                } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1289", ignored); 
                }
            }
            rec.natives.clear();
            boolean hadVtable = !rec.vtableSlots.isEmpty();
            for (VtablePatchRecord vtablePatch : rec.vtableSlots) {
                try {
                    if (vtablePatch.slotAddr != 0L) {
                        long liveMethod = findCurrentVirtualMethod(cls, vtablePatch.name, vtablePatch.desc);
                        long restoreTarget = liveMethod != 0L ? liveMethod : vtablePatch.origMethod;
                        if (restoreTarget != 0L) {
                            boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(vtablePatch.slotAddr, restoreTarget);
                        }
                    }
                    PATCHED_VTABLE_SLOTS.remove(vtablePatch.slotAddr);
                    restored++;
                } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1305", ignored); 
                }
            }
            rec.vtableSlots.clear();
            MethodDecompiler$$Lambda$0.resetClass(cls);
            if (!deferDeopt && (hadMethods || hadVtable)) {
                safeSuper = findNearestSafeSuperclass(cls);
                needHierarchyDeopt = true;
            }
        }
        if (needHierarchyDeopt) {
            MethodDecompiler$$Lambda$0.tryDecompileHierarchy(cls, safeSuper, true);
            resetHierarchy(cls, safeSuper);
        }
        return restored;
    }

    private static final void restoreDanglingNativePointers()
    {
        if (ORIGINAL_NATIVE_POINTERS.isEmpty()) return;
        for (java.util.Iterator<Map.Entry<Long, Long>> iterator = ORIGINAL_NATIVE_POINTERS.entrySet().iterator(); iterator.hasNext(); )
        {
            Map.Entry<Long, Long> entry = iterator.next();
            long method = entry.getKey();
            long original = entry.getValue();
            if (method != 0L && original != 0L)
            {
                if (boot_AliceHotSpot$$Lambda$0.Method_SIZE > 0)
                {
                    boot_KlassptrAvatarClass$$Lambda$0.unprotectMethodSlot(method + boot_AliceHotSpot$$Lambda$0.Method_SIZE);
                }
                boot_AliceHotSpot$$Lambda$0.setNativePointer(method, original);
            }
            iterator.remove();
        }
    }

    private static final boolean isProtectedOrVanilla(Class<?> cls)
    {
        if (cls == null) return true;
        return InterceptedWhitelist$$Lambda$0.isTrustedOrOwn(cls) || AllReturnClass$$Lambda$0.transcenVisualLibrary(cls.getName());
    }

    private static final int neuterSingleClassInternal(
            Class<?> cls,
            boolean entitySafeMode,
            boolean disarmNativeMethods,
            boolean markAllReturn,
            boolean permanent) {
        return neuterSingleClassInternal(cls, entitySafeMode, disarmNativeMethods, markAllReturn, permanent, null);
    }

    private static final int neuterSingleClassInternal(
            Class<?> cls,
            boolean entitySafeMode,
            boolean disarmNativeMethods,
            boolean markAllReturn,
            boolean permanent,
            Set<Class<?>> batchDeoptTargets) {
        return neuterSingleClassInternal(
                cls, entitySafeMode, disarmNativeMethods, markAllReturn, permanent, batchDeoptTargets, null);
    }

    private static final int neuterSingleClassInternal(
            Class<?> cls,
            boolean entitySafeMode,
            boolean disarmNativeMethods,
            boolean markAllReturn,
            boolean permanent,
            Set<Class<?>> batchDeoptTargets,
            List<DeferredBytecodeBatch> deferredBytecodes) {
        ClassPatchRecord rec = getOrCreatePatchRecord(cls);
        rec.lastNeuteredAtMs = System.currentTimeMillis();
        if (markAllReturn) {
            rec.fromAllReturn = true;
        }
        boolean upgradedToPermanent = false;
        if (permanent && !rec.permanent) {
            rec.permanent = true;
            upgradedToPermanent = true;
        }
        int patched = 0;
        boolean usePermanentEntryHook = markAllReturn || permanent;
        List<long[]> pendingBytecodes = new ArrayList<>();
        List<String> pendingDescs = new ArrayList<>();
        List<long[]> pendingEntryHooks = usePermanentEntryHook ? new ArrayList<>() : null;
        List<long[]> pendingCustomEntryHooks = usePermanentEntryHook ? new ArrayList<>() : null;
        boolean clsHasMcOrForgeSuper = markAllReturn && hasMcOrForgeSuperclass(cls);
        Class<?> safeSuper = null;
        int vtablePatched = 0;
        boolean retransformed = false;




        boolean hierarchyPatched = false;
        for (Class<?> cur = cls; cur != null && cur != Object.class; cur = cur.getSuperclass()) {
            if (PATCHED_CLASSES.containsKey(cur) && cur != cls) {
                hierarchyPatched = true;
                break;
            }
        }
        boolean shouldDeopt = !markAllReturn
                && !hierarchyPatched
                && rec.methods.isEmpty()
                && permanent
                && !RETRANSFORMED_DEOPT_ONCE.contains(cls)
                && hasUnpatchedBytecodeTarget(cls, entitySafeMode);
        if (shouldDeopt) {
            synchronized (RETRANSFORM_LOCK) {
                boolean stillNeedsDeopt = rec.methods.isEmpty()
                        && !RETRANSFORMED_DEOPT_ONCE.contains(cls)
                        && hasUnpatchedBytecodeTarget(cls, entitySafeMode);
                if (stillNeedsDeopt) {
                    retransformed = TranscenPatch$$Lambda$0.retransformDeopt(cls);
                    if (retransformed) {
                        RETRANSFORMED_DEOPT_ONCE.add(cls);
                    }
                }
            }
        }
        boolean hasRetainedCompiled = false;
        synchronized (rec) {
            try {
                if (upgradedToPermanent && !usePermanentEntryHook) {

                    for (int m = 0; m < rec.methods.size(); m++) {
                        MethodPatchRecord existingPatch = rec.methods.get(m);
                        boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(existingPatch.method, existingPatch.origAccessFlags);
                    }
                    MethodDecompiler$$Lambda$0.resetClass(cls);
                }
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
                if (pendingEntryHooks != null) {


                    for (long method : methods) {
                        if (method == 0L) {
                            continue;
                        }
                        int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(method);
                        if ((acc & (Modifier.ABSTRACT | Modifier.NATIVE)) != 0) {
                            continue;
                        }
                        String name = boot_AliceHotSpot$$Lambda$0.getMethodName(method);
                        if (name.isEmpty() || "<init>".equals(name) || "<clinit>".equals(name)) {
                            continue;
                        }
                        if (entitySafeMode && SAFE_ENTITY_GETTERS.contains(name)) {
                            continue;
                        }
                        String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(method);
                        int close = desc.indexOf(')');
                        if (close < 0 || close + 1 >= desc.length()) {
                            continue;
                        }
                        char ret = desc.charAt(close + 1);
                        if (entitySafeMode && (ret == 'L' || ret == '[')) {
                            continue;
                        }
                        boolean returnTrue = entitySafeMode && TRUE_DEATH_METHODS.contains(name) && ret == 'Z';
                        InterpreterDispatchHook$$Lambda$0.registerMethod(method, ret, returnTrue);
                    }
                }
                for (long method : methods) {
                    if (method == 0) {
                        continue;
                    }
                    int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(method);
                    if ((acc & Modifier.ABSTRACT) != 0) {
                        continue;
                    }
                    String name = boot_AliceHotSpot$$Lambda$0.getMethodName(method);
                    if (name.isEmpty() || "<init>".equals(name) || "<clinit>".equals(name)) {
                        continue;
                    }
                    if (entitySafeMode && SAFE_ENTITY_GETTERS.contains(name)) {
                        continue;
                    }
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(method);
                    if (desc.isEmpty()) {
                        continue;
                    }

                    int close = desc.indexOf(')');
                    if (close < 0 || close + 1 >= desc.length()) {
                        continue;
                    }
                    char ret = desc.charAt(close + 1);
                    if (entitySafeMode && (ret == 'L' || ret == '[')) {




                        boolean isStatic = (acc & Modifier.STATIC) != 0;
                        if (markAllReturn && (acc & Modifier.NATIVE) == 0 && (isStatic || !clsHasMcOrForgeSuper)) {
                            int[] ptSpec = findIdentityPassThroughSpec(desc, isStatic);
                            if (ptSpec != null) {
                                long[] ptStubs = boot_AliceHotSpot$$Lambda$0.getOrCreatePassThroughStubAt(
                                        isStatic, 0, ptSpec[0], ptSpec[1], ptSpec[2]);
                                if (ptStubs != null && ptStubs.length >= 3) {
                                    boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                                    if (!hasRetainedCompiled && MethodDecompiler$$Lambda$0.hasCompiledCode(method)) {
                                        hasRetainedCompiled = true;
                                    }
                                    if (pendingCustomEntryHooks != null && !HOOKED_ENTRY_METHODS.contains(method)) {
                                        pendingCustomEntryHooks.add(new long[]{method, ptStubs[0], ptStubs[1], ptStubs[2]});
                                    }
                                    long ptConstMethod = boot_DirectMemory$$Lambda$0.directGetAddress(method + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                                    if (ptConstMethod != 0L && !PATCHED_CONST_METHODS.contains(ptConstMethod)) {
                                        pendingBytecodes.add(new long[]{method, acc, 0L, ptSpec[0]});
                                        pendingDescs.add(desc);
                                    }
                                    continue;
                                }
                            }
                        }



                        if (markAllReturn) {
                            boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                            if (!hasRetainedCompiled && MethodDecompiler$$Lambda$0.hasCompiledCode(method)) {
                                hasRetainedCompiled = true;
                            }
                        }
                        continue;
                    }

                    boolean returnTrue = entitySafeMode && TRUE_DEATH_METHODS.contains(name) && ret == 'Z';

                    if ((acc & Modifier.NATIVE) != 0) {
                        if (disarmNativeMethods && disarmNativeMethodPtr(rec, method, ret)) {
                            patched++;
                        }
                        if (pendingEntryHooks != null && !HOOKED_ENTRY_METHODS.contains(method)) {
                            boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                            pendingEntryHooks.add(new long[]{method, (long) ret, returnTrue ? 1L : 0L});
                        }
                        continue;
                    }

                    if (pendingEntryHooks != null && !HOOKED_ENTRY_METHODS.contains(method)) {
                        boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                        pendingEntryHooks.add(new long[]{method, (long) ret, returnTrue ? 1L : 0L});
                    }

                    long constMethod = boot_DirectMemory$$Lambda$0.directGetAddress(method + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                    if (constMethod == 0 || PATCHED_CONST_METHODS.contains(constMethod)) {
                        continue;
                    }



                    boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                    pendingBytecodes.add(new long[]{method, acc, returnTrue ? 1L : 0L, -1L});
                    pendingDescs.add(desc);
                }
                safeSuper = (VTABLE_SUPPORTED && !cls.isInterface() && !cls.isPrimitive() && !cls.isArray())
                        ? findNearestSafeSuperclass(cls) : null;
                if (safeSuper != null) {
                    vtablePatched = neuterVtableObjectOverridesInternal(rec, cls, safeSuper, entitySafeMode);
                    patched += vtablePatched;
                }
                if (rec.permanent && entitySafeMode && VTABLE_SUPPORTED
                        && !cls.isInterface() && !cls.isPrimitive() && !cls.isArray() && !isProtectedOrVanilla(cls)) {
                    int deathStubs = neuterVtableDeathStubsInternal(rec, cls);
                    vtablePatched += deathStubs;
                    patched += deathStubs;
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1489", ignored); 
            }
        }
        boolean hasPendingEntries = pendingEntryHooks != null && !pendingEntryHooks.isEmpty();
        boolean hasPendingCustomEntries = pendingCustomEntryHooks != null && !pendingCustomEntryHooks.isEmpty();
        boolean hasCompiled = hasRetainedCompiled
                || hasAnyCompiledMethod(pendingBytecodes)
                || (hasPendingEntries && hasAnyCompiledMethod(pendingEntryHooks))
                || (hasPendingCustomEntries && hasAnyCompiledMethod(pendingCustomEntryHooks))
                || hasOsrNMethod(cls);
        boolean needsHierarchyMark = (!retransformed && (!pendingBytecodes.isEmpty() || hasPendingEntries || hasPendingCustomEntries)) || vtablePatched > 0;
        boolean deferBytecodeWrites = deferredBytecodes != null;
        if (deferBytecodeWrites) {
            if (batchDeoptTargets != null && (hasCompiled || needsHierarchyMark)) {
                batchDeoptTargets.add(cls);
                if (vtablePatched > 0 && safeSuper != null && safeSuper != Object.class) {
                    batchDeoptTargets.add(safeSuper);
                }
            }
        } else if (hasCompiled || (batchDeoptTargets == null && needsHierarchyMark)) {
            drainCompiledMethods(cls, safeSuper, pendingBytecodes, vtablePatched > 0);
        } else if (batchDeoptTargets != null && needsHierarchyMark) {
            batchDeoptTargets.add(cls);
            if (vtablePatched > 0 && safeSuper != null && safeSuper != Object.class) {
                batchDeoptTargets.add(safeSuper);
            }
        }
        boolean needPostDeopt = false;
        boolean deferredAnyOnStack = false;
        ActiveStackSnapshot directStackSnap = (!deferBytecodeWrites && !pendingBytecodes.isEmpty())
                ? snapshotActiveStackFrames() : null;
        String directClsName = directStackSnap != null ? cls.getName() : null;
        boolean directClsOnStack = directStackSnap != null && directStackSnap.hasClass(directClsName);
        synchronized (rec) {
            try {
                if (deferBytecodeWrites) {
                    if (!pendingBytecodes.isEmpty()) {
                        deferredBytecodes.add(new DeferredBytecodeBatch(rec, cls, pendingBytecodes, pendingDescs));
                    }
                } else {
                    boolean patchedLiveFallback = false;
                    Object[][] liveFallbacks = new Object[pendingBytecodes.size()][];
                    for (int i = 0; i < pendingBytecodes.size(); i++) {
                        long[] item = pendingBytecodes.get(i);
                        if (MethodDecompiler$$Lambda$0.hasCompiledCode(item[0])) {
                            liveFallbacks[i] = patchLiveNMethodFallback(item[0], pendingDescs.get(i), item[2] != 0L);
                            patchedLiveFallback = true;
                        }
                    }
                    if (patchedLiveFallback) {
                        boot_DirectMemory$$Lambda$0.directFullFence();
                        Thread.yield();
                    }
                    for (int i = 0; i < pendingBytecodes.size(); i++) {
                        long[] item = pendingBytecodes.get(i);
                        boolean stillCompiled = MethodDecompiler$$Lambda$0.hasCompiledCode(item[0]);
                        long[] reversibleOrigEntries = null;
                        if (!usePermanentEntryHook && !stillCompiled) {
                            String pDesc = pendingDescs.get(i);
                            int pClose = pDesc != null ? pDesc.indexOf(')') : -1;
                            if (pClose >= 0 && pClose + 1 < pDesc.length()) {
                                reversibleOrigEntries = tryHookThreeEntriesReversible(
                                        item[0], pDesc.charAt(pClose + 1), item[2] != 0L);
                            }
                        }
                        if (stillCompiled) {



                            if (liveFallbacks[i] != null) {
                                patched++;
                            }
                            needPostDeopt = true;
                            continue;
                        }
                        if (directClsOnStack) {
                            String mName = boot_AliceHotSpot$$Lambda$0.getMethodName(item[0]);
                            if (directStackSnap.hasFrame(directClsName, mName)) {
                                enqueueDeferredOnStackBci(new DeferredOnStackBci(
                                        cls, directClsName, rec, item[0], mName, pendingDescs.get(i),
                                        (int) item[1], item[2] != 0L, item.length >= 4 ? (int) item[3] : -1,
                                        liveFallbacks[i], reversibleOrigEntries,
                                        rec.permanent && !usePermanentEntryHook, null, 0L, 0L));
                                deferredAnyOnStack = true;
                                continue;
                            }
                        }
                        if (neuterMethodPtr(rec, item[0], pendingDescs.get(i), (int) item[1], item[2] != 0L,
                                item.length >= 4 ? (int) item[3] : -1, liveFallbacks[i], reversibleOrigEntries)) {
                            patched++;
                            if (rec.permanent && !usePermanentEntryHook) {


                                boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(item[0], (int) item[1]);
                            }
                        } else {
                            if (reversibleOrigEntries != null) {
                                boot_DirectMemory$$Lambda$0.directPutLong(item[0] + boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset, reversibleOrigEntries[0]);
                                boot_DirectMemory$$Lambda$0.directPutLong(item[0] + boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset, reversibleOrigEntries[1]);
                                boot_DirectMemory$$Lambda$0.directPutLong(item[0] + boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset, reversibleOrigEntries[2]);
                                boot_DirectMemory$$Lambda$0.directFullFence();
                                REVERSIBLE_HOOKED_ENTRIES.remove(item[0]);
                            }
                            if (rec.permanent && !usePermanentEntryHook && !stillCompiled) {
                                boot_AliceHotSpot$$Lambda$0.restoreMethodCompilable(item[0], (int) item[1]);
                            }
                        }
                    }
                }
                if (hasPendingEntries) {
                    for (int i = 0; i < pendingEntryHooks.size(); i++) {
                        long[] entryItem = pendingEntryHooks.get(i);
                        if (hookThreeEntries(cls, entryItem[0], (char) entryItem[1], entryItem[2] != 0L)) {
                            patched++;
                        }
                    }
                }
                if (hasPendingCustomEntries) {
                    for (int i = 0; i < pendingCustomEntryHooks.size(); i++) {
                        long[] cItem = pendingCustomEntryHooks.get(i);
                        if (hookThreeEntriesCustom(cls, null, cItem[0], cItem[1], cItem[2], cItem[3])) {
                            patched++;
                        }
                    }
                }
                if (patched == 0 && !deferredAnyOnStack && rec.methods.isEmpty() && rec.natives.isEmpty() && rec.vtableSlots.isEmpty()
                        && (!deferBytecodeWrites || pendingBytecodes.isEmpty())) {
                    PATCHED_CLASSES.remove(cls, rec);
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1566", ignored); 
            }
        }
        if (needPostDeopt) {
            MethodDecompiler$$Lambda$0.tryDecompile(cls);
        }
        if (hasPendingEntries) {
            for (int i = 0; i < pendingEntryHooks.size(); i++) {
                long[] entryItem = pendingEntryHooks.get(i);
                hookThreeEntries(cls, entryItem[0], (char) entryItem[1], entryItem[2] != 0L);
            }
        }
        if (hasPendingCustomEntries) {
            for (int i = 0; i < pendingCustomEntryHooks.size(); i++) {
                long[] cItem = pendingCustomEntryHooks.get(i);
                hookThreeEntriesCustom(cls, null, cItem[0], cItem[1], cItem[2], cItem[3]);
            }
        }
        if (batchDeoptTargets == null && usePermanentEntryHook) {
            InterpreterDispatchHook$$Lambda$0.activateIfNeeded();
        }
        return patched;
    }

    private static final void resetHierarchy(Class<?> cls, Class<?> safeSuper)
    {
        MethodDecompiler$$Lambda$0.resetClass(cls);
        if (safeSuper != null && safeSuper != Object.class)
        {
            MethodDecompiler$$Lambda$0.resetClass(safeSuper);
        }
        for (Class<?> cur = cls; cur != null && cur != Object.class; cur = cur.getSuperclass())
        {
            for (Class<?> iface : cur.getInterfaces())
            {
                MethodDecompiler$$Lambda$0.resetClass(iface);
            }
            if (cur == safeSuper) break;
        }
    }

    private static final Class<?> findNearestSafeSuperclass(Class<?> cls)
    {
        if (cls == null) return null;
        for (Class<?> cur = cls.getSuperclass(); cur != null && cur != Object.class; cur = cur.getSuperclass())
        {
            if (isProtectedOrVanilla(cur))
            {
                return cur;
            }
        }
        return null;
    }

    private static final int neuterVtableObjectOverridesInternal(
            ClassPatchRecord rec, Class<?> cls, Class<?> safeSuper, boolean entitySafeMode) {
        if (safeSuper != null && Modifier.isAbstract(safeSuper.getModifiers())) {
            String sn = safeSuper.getName();
            if (sn.startsWith("it.unimi.dsi.fastutil.")
                    || sn.startsWith("java.util.")
                    || sn.startsWith("com.google.common.")) {
                return 0;
            }
        }
        long subIk = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
        long superIk = boot_AliceHotSpot$$Lambda$0.getKlass(safeSuper);
        if (subIk == 0L || superIk == 0L) {
            return 0;
        }
        int subVlen = boot_AliceHotSpot$$Lambda$0.getVtableLength(subIk);
        int superVlen = boot_AliceHotSpot$$Lambda$0.getVtableLength(superIk);
        int limit = Math.min(subVlen, superVlen);
        if (limit <= 0) {
            return 0;
        }
        boolean coreHost = isCoreVanillaHost(safeSuper);
        int patched = 0;
        for (int i = 0; i < limit; i++) {
            long subSlot = boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(subIk, i);
            long superSlot = boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(superIk, i);
            long subMethod = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(subSlot);
            long superMethod = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(superSlot);
            if (subMethod == 0L || superMethod == 0L || subMethod == superMethod) {
                continue;
            }
            if (PATCHED_VTABLE_SLOTS.contains(subSlot)) {
                continue;
            }

            int superAcc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(superMethod);
            if ((superAcc & (Modifier.ABSTRACT | Modifier.PRIVATE | Modifier.STATIC | 0x1000)) != 0) {
                continue;
            }
            if ((superAcc & Modifier.NATIVE) == 0 && boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset >= 0L) {
                long superCm = boot_DirectMemory$$Lambda$0.directGetAddress(superMethod + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                if (superCm == 0L || boot_AliceHotSpot$$Lambda$0.getCodeSize(superCm) <= 0) {
                    continue;
                }
            }

            String subName = boot_AliceHotSpot$$Lambda$0.getMethodName(subMethod);
            if (subName.isEmpty() || "<init>".equals(subName) || "<clinit>".equals(subName)) {
                continue;
            }
            if ("defineSynchedData".equals(subName) || "m_8097_".equals(subName)) {
                continue;
            }
            if (!coreHost && entitySafeMode && SAFE_ENTITY_GETTERS.contains(subName)) {
                continue;
            }

            String subDesc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(subMethod);
            int close = subDesc.indexOf(')');
            if (close < 0 || close + 1 >= subDesc.length()) {
                continue;
            }
            char ret = subDesc.charAt(close + 1);
            if (!coreHost && ret != 'L' && ret != '[') {
                continue;
            }

            if (!subName.equals(boot_AliceHotSpot$$Lambda$0.getMethodName(superMethod))
                    || !subDesc.equals(boot_AliceHotSpot$$Lambda$0.getMethodDesc(superMethod))) {
                continue;
            }

            boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(subSlot, superMethod);
            PATCHED_VTABLE_SLOTS.add(subSlot);
            rec.vtableSlots.add(new VtablePatchRecord(subSlot, subMethod, subName, subDesc));
            patched++;

            long[] itSlots = boot_AliceHotSpot$$Lambda$0.findItableSlotsForMethod(subIk, subMethod);
            for (long itSlot : itSlots) {
                if (PATCHED_VTABLE_SLOTS.add(itSlot)) {
                    boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(itSlot, superMethod);
                    rec.vtableSlots.add(new VtablePatchRecord(itSlot, subMethod, subName, subDesc));
                    patched++;
                }
            }

            if (rec.permanent && IS_X64 && boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED && !HOOKED_ENTRY_METHODS.contains(subMethod)) {
                int subAcc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(subMethod);
                int forbidMask = Modifier.ABSTRACT | Modifier.PRIVATE | Modifier.STATIC | 0x0040 | 0x1000;


                boolean declaredOnCls = false;
                long[] ownMethods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
                for (int om = 0; om < ownMethods.length; om++) {
                    if (ownMethods[om] == subMethod) {
                        declaredOnCls = true;
                        break;
                    }
                }
                if (declaredOnCls && (subAcc & forbidMask) == 0 && (superAcc & forbidMask) == 0) {
                    long[] triple = boot_AliceHotSpot$$Lambda$0.getOrCreateSuperTrampoline(superMethod);
                    if (triple != null) {
                        hookThreeEntriesCustom(cls, safeSuper, subMethod, triple[0], triple[1], triple[2]);
                    }
                }
            }
        }
        return patched;
    }







    private static final int neuterVtableDeathStubsInternal(ClassPatchRecord rec, Class<?> cls)
    {
        if (!ensureDeathVtableStubs()) return 0;
        long subIk = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
        if (subIk == 0L) return 0;
        int subVlen = boot_AliceHotSpot$$Lambda$0.getVtableLength(subIk);
        if (subVlen <= 0) return 0;
        int patched = 0;
        for (int i = 0; i < subVlen; i++)
        {
            long subSlot = boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(subIk, i);
            if (PATCHED_VTABLE_SLOTS.contains(subSlot)) continue;
            long curMethod = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(subSlot);
            if (curMethod == 0L) continue;
            String name = boot_AliceHotSpot$$Lambda$0.getMethodName(curMethod);
            String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(curMethod);
            long stub = 0L;
            if ("()Z".equals(desc))
            {
                if ("isAlive".equals(name) || "m_6084_".equals(name))
                {
                    stub = deathStubFalse;
                } else if ("isDeadOrDying".equals(name) || "m_21224_".equals(name))
                {
                    stub = deathStubTrue;
                }
            } else if ("()F".equals(desc))
            {
                if ("getHealth".equals(name) || "m_21223_".equals(name))
                {
                    stub = deathStubZeroFloat;
                }
            } else if ("()V".equals(desc))
            {
                if ("tick".equals(name) || "m_8119_".equals(name)
                        || "aiStep".equals(name) || "m_8107_".equals(name)
                        || "baseTick".equals(name) || "m_6075_".equals(name))
                {
                    stub = deathStubVoid;
                }
            }
            if (stub == 0L || curMethod == stub) continue;
            boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(subSlot, stub);
            PATCHED_VTABLE_SLOTS.add(subSlot);
            rec.vtableSlots.add(new VtablePatchRecord(subSlot, curMethod, name, desc));
            patched++;
            long[] itSlots = boot_AliceHotSpot$$Lambda$0.findItableSlotsForMethod(subIk, curMethod);
            for (long itSlot : itSlots)
            {
                if (PATCHED_VTABLE_SLOTS.add(itSlot))
                {
                    boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(itSlot, stub);
                    rec.vtableSlots.add(new VtablePatchRecord(itSlot, curMethod, name, desc));
                    patched++;
                }
            }
        }
        return patched;
    }







    static final int disarmAllForeignNativeMethodsImmediate() {
        if (!SUPPORTED || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) {
            return 0;
        }
        Class<?>[] loaded = TranscenNative$$Lambda$0.loadedClasses();
        if (loaded == null || loaded.length == 0) {
            return 0;
        }
        int disarmed = 0;
        Set<Class<?>> touched = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        for (int i = 0; i < loaded.length; i++) {
            Class<?> cls = loaded[i];
            if (cls == null || cls.isInterface() || cls.isPrimitive() || cls.isArray()) continue;
            if (InterceptedWhitelist$$Lambda$0.isTrustedOrOwn(cls) || InterceptedWhitelist$$Lambda$0.isTransformPipelineClass(cls)) {
                continue;
            }
            try {
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
                if (methods == null || methods.length == 0) continue;
                ClassPatchRecord rec = null;
                for (int m = 0; m < methods.length; m++) {
                    long method = methods[m];
                    if (method == 0L) continue;
                    int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(method);
                    if ((acc & Modifier.NATIVE) == 0 || (acc & Modifier.ABSTRACT) != 0) continue;
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(method);
                    int close = desc.indexOf(')');
                    if (close < 0 || close + 1 >= desc.length()) continue;
                    char ret = desc.charAt(close + 1);
                    if (ret == 'L' || ret == '[') continue;
                    if (rec == null) {
                        rec = getOrCreatePatchRecord(cls);
                    }
                    synchronized (rec) {
                        boolean didNative = disarmNativeMethodPtr(rec, method, ret);
                        boolean didEntries = hookThreeEntries(cls, method, ret, false);
                        if (didNative || didEntries) {
                            disarmed++;
                            touched.add(cls);
                        }
                    }
                }
            } catch (Throwable ignored) {
            }
        }
        if (disarmed > 0) {
            boot_DirectMemory$$Lambda$0.directFullFence();
            if (!touched.isEmpty()) {
                MethodDecompiler$$Lambda$0.tryDecompileClassesBatch(touched, null);
            }
            restampAllReturnEntries();
            boot_AliceHotSpot$$Lambda$0.lockActiveTrampolinePage();
        }
        return disarmed;
    }








    static final int neuterForeignByteArrayTransformersFirst(Class<?>[] loaded) {
        return neuterForeignByteArrayTransformersFirst(loaded, true);
    }

    static final int neuterForeignByteArrayTransformersFirst(Class<?>[] loaded, boolean fullCallerDeopt) {
        if (!SUPPORTED || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || loaded == null || loaded.length == 0) {
            return 0;
        }
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        Set<Class<?>> touched = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        List<long[]> hookedMethods = new ArrayList<long[]>();
        List<Class<?>> hookedClasses = new ArrayList<Class<?>>();
        List<String> hookedDescs = new ArrayList<String>();
        for (int i = 0; i < loaded.length; i++) {
            Class<?> cls = loaded[i];
            if (cls == null || cls.isInterface() || cls.isPrimitive() || cls.isArray()) continue;
            if (InterceptedWhitelist$$Lambda$0.isTrustedOrOwn(cls)
                    || InterceptedWhitelist$$Lambda$0.isTransformPipelineClass(cls)
                    || AllReturnClass$$Lambda$0.transcenVisualLibrary(cls.getName())) {
                continue;
            }
            boolean clsHasMcOrForgeSuper = hasMcOrForgeSuperclass(cls);
            try {
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
                if (methods == null || methods.length == 0) continue;
                for (int m = 0; m < methods.length; m++) {
                    long method = methods[m];
                    if (method == 0L) continue;
                    int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(method);
                    if ((acc & (Modifier.ABSTRACT | Modifier.NATIVE)) != 0) continue;
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(method);
                    if (desc == null || !desc.endsWith(")[B")) continue;
                    boolean isStatic = (acc & Modifier.STATIC) != 0;
                    if (!isStatic && clsHasMcOrForgeSuper) continue;
                    int[] ptSpec = findIdentityPassThroughSpec(desc, isStatic);
                    if (ptSpec == null) continue;
                    long[] ptStubs = boot_AliceHotSpot$$Lambda$0.getOrCreatePassThroughStubAt(
                            isStatic, 0, ptSpec[0], ptSpec[1], ptSpec[2]);
                    if (ptStubs == null || ptStubs.length < 3) continue;
                    if (HOOKED_ENTRY_METHODS.contains(method)) {
                        if (boot_DirectMemory$$Lambda$0.directGetLong(method + i2iOff) != ptStubs[0]
                                || boot_DirectMemory$$Lambda$0.directGetLong(method + interpOff) != ptStubs[1]
                                || boot_DirectMemory$$Lambda$0.directGetLong(method + compOff) != ptStubs[2]) {
                            hookThreeEntriesCustom(cls, null, method, ptStubs[0], ptStubs[1], ptStubs[2]);
                        }
                        continue;
                    }
                    boot_AliceHotSpot$$Lambda$0.antiOptimization(method);
                    touched.add(cls);
                    hookedMethods.add(new long[]{method, acc, ptSpec[0], ptStubs[0], ptStubs[1], ptStubs[2]});
                    hookedClasses.add(cls);
                    hookedDescs.add(desc);
                }
            } catch (Throwable ignored) {
            }
        }
        if (hookedMethods.isEmpty()) {
            return 0;
        }
        Set<Class<?>> callerClasses = null;
        if (fullCallerDeopt) {
            callerClasses = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
            for (int i = 0; i < loaded.length; i++) {
                Class<?> c = loaded[i];
                if (c != null && !c.isPrimitive() && !c.isArray()
                        && (c.getClassLoader() != null || !InterceptedWhitelist$$Lambda$0.isTrustedOrOwn(c))
                        && c != MethodDecompiler$$Lambda$0.class
                        && c != boot_AliceHotSpot$$Lambda$0.class
                        && c != boot_DirectMemory$$Lambda$0.class
                        && c != ConstMethodPatcher$$Lambda$0.class
                        && c != AllReturnClass$$Lambda$0.class
                        && !touched.contains(c)) {
                    callerClasses.add(c);
                }
            }
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        boolean deopted = MethodDecompiler$$Lambda$0.tryDecompileClassesBatch(touched, callerClasses);
        ActiveStackSnapshot ptStackSnap = deopted ? snapshotActiveStackFrames() : null;
        for (int i = 0; i < hookedMethods.size(); i++) {
            long[] item = hookedMethods.get(i);
            Class<?> cls = hookedClasses.get(i);
            String clsName = cls.getName();
            ClassPatchRecord rec = getOrCreatePatchRecord(cls);
            synchronized (rec) {
                rec.fromAllReturn = true;
                rec.permanent = true;
                if (deopted && !MethodDecompiler$$Lambda$0.hasCompiledCode(item[0])) {
                    boolean onStack = false;
                    if (ptStackSnap != null && ptStackSnap.hasClass(clsName)) {
                        String mName = boot_AliceHotSpot$$Lambda$0.getMethodName(item[0]);
                        if (ptStackSnap.hasFrame(clsName, mName)) {
                            onStack = true;
                            enqueueDeferredOnStackBci(new DeferredOnStackBci(
                                    cls, clsName, rec, item[0], mName, hookedDescs.get(i),
                                    (int) item[1], false, (int) item[2], null, null, false, null, 0L, 0L));
                        }
                    }
                    if (!onStack) {
                        neuterMethodPtr(rec, item[0], hookedDescs.get(i), (int) item[1], false, (int) item[2], null, null);
                    }
                }
                hookThreeEntriesCustom(cls, null, item[0], item[3], item[4], item[5]);
            }
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        return hookedMethods.size();
    }

    private static final boolean disarmNativeMethodPtr(ClassPatchRecord rec, long method, char ret)
    {
        if (method == 0L || ORIGINAL_NATIVE_POINTERS.containsKey(method)) return false;
        long current = boot_AliceHotSpot$$Lambda$0.getNativePointer(method);
        if (current == 0L) return false;
        long stub = boot_AliceHotSpot$$Lambda$0.nativeEarlyReturnStubAddress(ret);
        if (stub == 0L || current == stub) return false;
        ORIGINAL_NATIVE_POINTERS.putIfAbsent(method, current);
        rec.natives.add(new NativePatchRecord(method, current));
        boot_AliceHotSpot$$Lambda$0.setNativePointer(method, stub);
        if (boot_AliceHotSpot$$Lambda$0.Method_SIZE > 0)
        {
            boot_KlassptrAvatarClass$$Lambda$0.protectDisarmedNativeSlot(method + boot_AliceHotSpot$$Lambda$0.Method_SIZE, stub);
        }
        return true;
    }

    private static final boolean neuterMethodPtr(
            ClassPatchRecord rec, long method, String desc, int origAccessFlags, boolean returnTrueBool, int passThroughSlot, Object[] liveFallback, long[] reversibleOrigEntries)
            {
        if (method == 0 || desc == null || !SUPPORTED) return false;
        long constMethod = boot_DirectMemory$$Lambda$0.directGetAddress(method + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
        if (constMethod == 0) return false;
        if (PATCHED_CONST_METHODS.contains(constMethod)) return false;

        long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(constMethod);
        int codeSize = boot_AliceHotSpot$$Lambda$0.getCodeSize(constMethod);
        if (bcAddr == 0 || codeSize <= 0) return false;

        byte[] patch = passThroughSlot >= 0
                ? identityPassThroughBytecodes(passThroughSlot)
                : (returnTrueBool ? new byte[]{(byte) 0x04, (byte) 0xAC} : earlyReturnBytecodes(desc));
        if (patch == null || codeSize < patch.length) {
            return false;
        }

        byte[] aligned = alignedPatchBytes(bcAddr, codeSize, patch);
        byte[] origHeader = boot_AliceHotSpot$$Lambda$0.readBytes(bcAddr, aligned.length);
        boot_AliceHotSpot$$Lambda$0.putBytes(bcAddr, aligned);
        boot_DirectMemory$$Lambda$0.directFullFence();

        long uepAddr = 0L;
        byte[] origUep = null;
        long vepAddr = 0L;
        byte[] origVep = null;
        if (liveFallback != null && liveFallback.length == 4) {
            uepAddr = ((Long) liveFallback[0]).longValue();
            origUep = (byte[]) liveFallback[1];
            vepAddr = ((Long) liveFallback[2]).longValue();
            origVep = (byte[]) liveFallback[3];
        }
        long origI2i = (reversibleOrigEntries != null && reversibleOrigEntries.length == 3) ? reversibleOrigEntries[0] : 0L;
        long origInterp = (reversibleOrigEntries != null && reversibleOrigEntries.length == 3) ? reversibleOrigEntries[1] : 0L;
        long origComp = (reversibleOrigEntries != null && reversibleOrigEntries.length == 3) ? reversibleOrigEntries[2] : 0L;

        PATCHED_CONST_METHODS.add(constMethod);
        rec.methods.add(new MethodPatchRecord(
                method, constMethod, bcAddr, origHeader, origAccessFlags,
                uepAddr, origUep, vepAddr, origVep,
                origI2i, origInterp, origComp));
        return true;
    }


    private static final long findCurrentVirtualMethod(Class<?> cls, String name, String desc) {
        if (cls == null || name == null || desc == null) {
            return 0L;
        }
        for (Class<?> cur = cls; cur != null; cur = cur.getSuperclass()) {
            try {
                long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cur);
                for (int i = 0; i < methods.length; i++) {
                    long m = methods[i];
                    if (m == 0L) {
                        continue;
                    }
                    int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(m);
                    if ((acc & (Modifier.PRIVATE | Modifier.STATIC)) != 0) {
                        continue;
                    }
                    if (name.equals(boot_AliceHotSpot$$Lambda$0.getMethodName(m))
                            && desc.equals(boot_AliceHotSpot$$Lambda$0.getMethodDesc(m))) {
                        return m;
                    }
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1844", ignored); 
            }
        }
        return 0L;
    }

    private static final boolean hasOsrNMethod(Class<?> cls) {
        if (cls == null || cls.isPrimitive() || cls.isArray()
                || boot_AliceHotSpot$$Lambda$0.InstanceKlass_osr_nmethods_head_offset <= 0L) {
            return false;
        }
        try {
            long ik = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
            if (!boot_AliceHotSpot$$Lambda$0.isInstanceKlassLinked(ik)) {
                return false;
            }
            long osrNm = boot_DirectMemory$$Lambda$0.directGetLong(ik + boot_AliceHotSpot$$Lambda$0.InstanceKlass_osr_nmethods_head_offset);
            return boot_AliceHotSpot$$Lambda$0.isValidLiveNMethod(osrNm, 0L);
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1857", ignored); 
            return false;
        }
    }

    private static final boolean hasUnpatchedBytecodeTarget(Class<?> cls, boolean entitySafeMode) {
        try {
            long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(cls);
            for (int i = 0; i < methods.length; i++) {
                long method = methods[i];
                if (method == 0L) {
                    continue;
                }
                int acc = boot_AliceHotSpot$$Lambda$0.getMethodAccessFlags(method);
                if ((acc & (Modifier.ABSTRACT | Modifier.NATIVE)) != 0) {
                    continue;
                }
                String name = boot_AliceHotSpot$$Lambda$0.getMethodName(method);
                if (name.isEmpty() || "<init>".equals(name) || "<clinit>".equals(name)) {
                    continue;
                }
                if (entitySafeMode && SAFE_ENTITY_GETTERS.contains(name)) {
                    continue;
                }
                String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(method);
                int close = desc.indexOf(')');
                if (close < 0 || close + 1 >= desc.length()) {
                    continue;
                }
                char ret = desc.charAt(close + 1);
                if (entitySafeMode && (ret == 'L' || ret == '[')) {
                    continue;
                }
                long cm = boot_DirectMemory$$Lambda$0.directGetAddress(method + boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset);
                if (cm != 0L && !PATCHED_CONST_METHODS.contains(cm)) {
                    return true;
                }
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ConstMethodPatcher.java:1936", ignored); 
        }
        return false;
    }





    private static final byte[] alignedPatchBytes(long bcAddr, int codeSize, byte[] patch) {
        int boundary = 0;
        while (boundary < patch.length) {
            int len = bytecodeInsnLength(bcAddr, codeSize, boundary);
            if (len <= 0 || boundary + len > codeSize) {
                return patch;
            }
            boundary += len;
        }
        if (boundary == patch.length) {
            return patch;
        }
        byte[] padded = new byte[boundary];
        System.arraycopy(patch, 0, padded, 0, patch.length);
        return padded;
    }

    private static final int bytecodeInsnLength(long bcAddr, int codeSize, int pos) {
        if (pos < 0 || pos >= codeSize) {
            return -1;
        }
        int op = boot_DirectMemory$$Lambda$0.directGetByte(bcAddr + pos) & 0xFF;
        if (op <= 15 || (op >= 26 && op <= 53) || (op >= 59 && op <= 131)
                || (op >= 133 && op <= 152) || (op >= 172 && op <= 177)
                || op == 190 || op == 191 || op == 194 || op == 195) {
            return 1;
        }
        if (op == 16 || op == 18 || (op >= 21 && op <= 25) || (op >= 54 && op <= 58)
                || op == 169 || op == 188) {
            return 2;
        }
        if (op == 17 || op == 19 || op == 20 || op == 132
                || (op >= 153 && op <= 168) || (op >= 178 && op <= 184)
                || op == 187 || op == 189 || op == 192 || op == 193
                || op == 198 || op == 199) {
            return 3;
        }
        if (op == 197) {
            return 4;
        }
        if (op == 185 || op == 186 || op == 200 || op == 201) {
            return 5;
        }
        return -1;
    }

    private static final byte[] earlyReturnBytecodes(String desc)
    {
        int close = desc.indexOf(')');
        if (close < 0 || close + 1 >= desc.length()) return null;
        char ret = desc.charAt(close + 1);
        switch (ret)
        {
            case 'V':
                return new byte[]{(byte) 0xB1};
            case 'Z':
            case 'B':
            case 'C':
            case 'S':
            case 'I':
                return new byte[]{(byte) 0x03, (byte) 0xAC};
            case 'J':
                return new byte[]{(byte) 0x09, (byte) 0xAD};
            case 'F':
                return new byte[]{(byte) 0x0B, (byte) 0xAE};
            case 'D':
                return new byte[]{(byte) 0x0E, (byte) 0xAF};
            case 'L':
            case '[':
                return new byte[]{(byte) 0x01, (byte) 0xB0};
            default:
                return null;
        }
    }
}
