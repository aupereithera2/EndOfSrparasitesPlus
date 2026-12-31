package javax.auper.endofsrparasites;

import java.lang.reflect.Modifier;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Set;
import java.util.concurrent.atomic.AtomicLong;

















public final class AntiByteCodeModifying$$Lambda$0
{
    private static final boolean IS_X64;

    static
    {
        String arch = System.getProperty("os.arch", "").toLowerCase();
        IS_X64 = arch.contains("64") && (arch.contains("amd") || arch.contains("x86"));
    }

    private static final long CM_OFF = boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset;
    private static final long ACC_OFF = boot_AliceHotSpot$$Lambda$0.Method_access_flags_offset;
    private static final long FLAGS_OFF = boot_AliceHotSpot$$Lambda$0.Method_flags_offset;
    private static final long I2I_OFF = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
    private static final long COMP_OFF = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
    private static final long INTERP_OFF = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
    private static final long CODE_OFF = boot_AliceHotSpot$$Lambda$0.Method_code_offset;
    private static final long CODE_SIZE_OFF = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
    private static final long CM_CONST_OFF = boot_AliceHotSpot$$Lambda$0.ConstMethod_constants_offset;
    private static final long NM_VEP_OFF = boot_AliceHotSpot$$Lambda$0.nmethod_verified_entry_point_offset;
    private static final long NM_STATE_OFF = boot_AliceHotSpot$$Lambda$0.nmethod_state_offset;
    private static final int NM_IN_USE = boot_AliceHotSpot$$Lambda$0.nmethod_in_use_state;
    private static final long CM_METHOD_OFF = boot_AliceHotSpot$$Lambda$0.CompiledMethod_method_offset;
    private static final long IK_METHODS_OFF = boot_AliceHotSpot$$Lambda$0.InstanceKlass_methods_offset;



    private static final int JVM_ACC_REDEF_STALE_MASK = 0x00038000;
    private static final long IK_INIT_STATE_OFF = boot_AliceHotSpot$$Lambda$0.InstanceKlass_init_state_offset;
    private static final int IK_LINKED_STATE = boot_AliceHotSpot$$Lambda$0.InstanceKlass_linked_state;

    private static final int STD_ACC_MASK = 0xFFFF;
    private static final int ACC_SYNCHRONIZED = Modifier.SYNCHRONIZED;
    private static final int ACC_NATIVE = Modifier.NATIVE;
    private static final int ACC_ABSTRACT = Modifier.ABSTRACT;
    private static final int QUICKENED_OPCODE_START = 0xCB;

    private static final int CONST_TAG_INTEGER = 3;
    private static final int CONST_TAG_FLOAT = 4;

    private static final class ConstantLockRecord
    {
        final long method;
        final long origConstMethod;
        final long bcAddr;
        final int origCodeSize;
        final byte[] origBytecode;
        final long i2iStub;
        final long interpStub;
        final long compStub;

        ConstantLockRecord(
                long method,
                long origConstMethod,
                long bcAddr,
                int origCodeSize,
                byte[] origBytecode,
                long i2iStub,
                long interpStub,
                long compStub)
        {
            this.method = method;
            this.origConstMethod = origConstMethod;
            this.bcAddr = bcAddr;
            this.origCodeSize = origCodeSize;
            this.origBytecode = origBytecode;
            this.i2iStub = i2iStub;
            this.interpStub = interpStub;
            this.compStub = compStub;
        }
    }

    private static final class ComplexGuardRecord
    {
        final long instanceKlass;
        final long method;
        final long origConstMethod;
        final long bcAddr;
        final int origCodeSize;
        final int headLen;
        final int origStdAccessFlags;
        final int origNoJitBits;
        final boolean isClinit;
        final boolean keepDontInline;
        final long origI2iEntry;
        volatile long headWord;
        volatile boolean headSnapshotLinked;
        volatile int noJitHealCount;
        volatile long knownC2iEntry;
        volatile long knownI2cEntry;
        volatile long goodCodePtr;
        volatile long goodCompiledEntry;
        volatile long goodVepWord0;
        volatile long goodVepWord1;
        volatile boolean hasVepSnapshot;

        ComplexGuardRecord(
                long instanceKlass,
                long method,
                long origConstMethod,
                long bcAddr,
                int origCodeSize,
                int headLen,
                long headWord,
                boolean headSnapshotLinked,
                int origStdAccessFlags,
                int origNoJitBits,
                boolean isClinit,
                boolean keepDontInline,
                long origI2iEntry,
                long knownC2iEntry,
                long knownI2cEntry)
        {
            this.instanceKlass = instanceKlass;
            this.method = method;
            this.origConstMethod = origConstMethod;
            this.bcAddr = bcAddr;
            this.origCodeSize = origCodeSize;
            this.headLen = headLen;
            this.headWord = headWord;
            this.headSnapshotLinked = headSnapshotLinked;
            this.origStdAccessFlags = origStdAccessFlags;
            this.origNoJitBits = origNoJitBits;
            this.isClinit = isClinit;
            this.keepDontInline = keepDontInline;
            this.origI2iEntry = origI2iEntry;
            this.knownC2iEntry = knownC2iEntry;
            this.knownI2cEntry = knownI2cEntry;
        }
    }

    private static final class ClassGuardRecord
    {
        final long instanceKlass;
        final long origMethodsArr;
        final long[] origMethods;

        ClassGuardRecord(long instanceKlass, long origMethodsArr, long[] origMethods)
        {
            this.instanceKlass = instanceKlass;
            this.origMethodsArr = origMethodsArr;
            this.origMethods = origMethods;
        }
    }

    private static final Object SHIELD_LOCK = new Object();
    private static final java.util.concurrent.atomic.AtomicInteger OWN_REDEFINE_DEPTH = new java.util.concurrent.atomic.AtomicInteger();
    private static final java.util.concurrent.atomic.AtomicInteger HEAL_ACTIVE = new java.util.concurrent.atomic.AtomicInteger();
    static volatile int GUARDS_REV = 2;

    private static final Set<Class<?>> SHIELDED_CLASSES = Collections.synchronizedSet(
            Collections.newSetFromMap(new IdentityHashMap<Class<?>, Boolean>()));
    private static final Set<Long> SHIELDED_METHOD_PTRS = Collections.newSetFromMap(
            new java.util.concurrent.ConcurrentHashMap<Long, Boolean>());

    static final Set<Long> EOSP_MUTATED_METHODS = Collections.newSetFromMap(
            new java.util.concurrent.ConcurrentHashMap<Long, Boolean>());

    static
    {
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(SHIELDED_CLASSES);
        TranscenHolderProtect$$Lambda$0.registerProtectedContainer(SHIELDED_METHOD_PTRS);
    }

    private static volatile ConstantLockRecord[] CONSTANT_LOCKS = new ConstantLockRecord[0];
    private static volatile ComplexGuardRecord[] COMPLEX_GUARDS = new ComplexGuardRecord[0];
    private static volatile ClassGuardRecord[] CLASS_GUARDS = new ClassGuardRecord[0];
    private static volatile ComplexGuardRecord[] CORE_COMPLEX_GUARDS = new ComplexGuardRecord[0];
    private static volatile ClassGuardRecord[] CORE_CLASS_GUARDS = new ClassGuardRecord[0];

    private static final boolean isIntentionalDontInline(Class<?> cls, String methodName)
    {
        if (cls == null || methodName == null)
        {
            return false;
        }
        if ("javax.auper.endofsrparasites.TranscenHolderProtect$$Lambda$0".equals(cls.getName()))
        {
            return "guardedArrayStore".equals(methodName)
                    || "guardedArrayCopy".equals(methodName)
                    || "guardedArraysFill".equals(methodName)
                    || "guardedArraysFillRange".equals(methodName);
        }
        if ("javax.auper.endofsrparasites.AvatarAbsoluteKillRenderClass$$Lambda$0".equals(cls.getName()))
        {
            return "tryRedirectRedTintColor".equals(methodName)
                    || "tryRedirectRedTintVertex".equals(methodName);
        }
        return false;
    }

    private static final boolean isCoreDefenseClass(Class<?> cls)
    {
        if (cls == null) return false;
        if (cls.isHidden()) return true;
        String name = cls.getName();
        if (name == null) return false;
        int dot = name.lastIndexOf('.');
        String simple = dot >= 0 ? name.substring(dot + 1) : name;
        int innerSep = simple.indexOf("$$Lambda$0$");
        String base = innerSep >= 0 ? simple.substring(0, innerSep + 10) : simple;
        return base.equals("TranscenHolderProtect$$Lambda$0")
                || base.equals("AvatarRessurectClass$$Lambda$0")
                || base.equals("AvatarEntityDefenseClass$$Lambda$0")
                || base.equals("AvatarLevelDefenseClass$$Lambda$0")
                || base.equals("AvatarEntityGetterClass$$Lambda$0")
                || base.equals("ClientDefenseAvatar$$Lambda$0")
                || base.equals("boot_KlassptrAvatarClass$$Lambda$0")
                || base.equals("UnsafeInterceptor$$Lambda$0")
                || base.equals("boot_Boot2$$Lambda$0")
                || base.equals("boot_Stage0$$Lambda$0")
                || base.equals("boot_VaultKey$$Lambda$0")
                || base.equals("boot_DirectMemory$$Lambda$0")
                || base.equals("boot_AliceHotSpot$$Lambda$0")
                || base.equals("boot_TranscenLog$$Lambda$0")
                || base.equals("TranscenMod$$Lambda$0")
                || base.equals("AntiByteCodeModifying$$Lambda$0")
                || base.equals("ReflectionInterceptor$$Lambda$0")
                || base.equals("TranscenNative$$Lambda$0")
                || base.equals("EngenderHooks$$Lambda$0")
                || base.equals("HealthClampAgent$$Lambda$0")
                || base.equals("InterceptedWhitelist$$Lambda$0")
                || base.equals("TranscenAnonymousItems$$Lambda$0")
                || base.equals("EndOfSrpPlusLogicClass$$Lambda$0")
                || base.equals("AvatarDefense1$$Lambda$0")
                || base.equals("AllReturnClass$$Lambda$0")
                || base.equals("ConstMethodPatcher$$Lambda$0")
                || base.equals("ForeignBytecodeShield$$Lambda$0");
    }

    private static final AtomicLong TOTAL_HEALS = new AtomicLong();
    private static volatile long lastScanMs;
    private static volatile long lastHealLogMs;

    private AntiByteCodeModifying$$Lambda$0()
    {}

    static final boolean isProtectedSystemClass(Class<?> cls)
    {
        if (cls == null || cls.isPrimitive() || cls.isArray() || cls.isInterface()
                || cls.isEnum() || cls.isAnnotation() || cls.isHidden())
        {
            return false;
        }
        String name = cls.getName();
        if (name == null || name.contains("$Proxy") || name.contains("$$Lambda"))
        {
            return false;
        }

        try
        {
            java.security.ProtectionDomain pd = cls.getProtectionDomain();
            if (pd != null)
            {
                if (javax.auper.endofsrparasites.interceptor.ForeignBytecodeShield$$Lambda$0.isPhysicallyForeignModPd(pd, name.replace('.', '/')))
                {
                    return false;
                }
                java.security.CodeSource cs = pd.getCodeSource();
                java.net.URL loc = cs != null ? cs.getLocation() : null;
                if (loc != null)
                {
                    String s = loc.toString().toLowerCase(java.util.Locale.ROOT).replace('\\', '/');
                    if (s.contains("/mods/"))
                    {
                        return false;
                    }
                }
            }
        } catch (Throwable ignored)
        {
            return false;
        }
        return name.startsWith("net.minecraft.")
                || name.startsWith("net.minecraftforge.")
                || name.startsWith("cpw.mods.")
                || name.startsWith("java.")
                || name.startsWith("javax.")
                || name.startsWith("jdk.")
                || name.startsWith("sun.")
                || name.startsWith("com.sun.");
    }

    private static final boolean isExcludedOwnClass(Class<?> cls)
    {
        if (cls == null || cls.isPrimitive() || cls.isArray() || cls.isInterface()
                || cls.isEnum() || cls.isAnnotation())
        {
            return true;
        }
        String name = cls.getName();
        if (name == null)
        {
            return true;
        }
        if (InterceptedWhitelist$$Lambda$0.isOwn(cls))
        {
            return cls.isHidden() || name.contains("$Proxy");
        }
        return !isProtectedSystemClass(cls);
    }

    private static final char returnTypeChar(String desc)
    {
        if (desc == null) return 0;
        int close = desc.lastIndexOf(')');
        if (close < 0 || close + 1 >= desc.length()) return 0;
        return desc.charAt(close + 1);
    }





    private static final long[] detectConstantReturn(long constMethod, long bcAddr, int codeSize, char retChar)
    {
        if (codeSize <= 0 || codeSize > 4 || retChar == 0)
        {
            return null;
        }
        int b0 = boot_DirectMemory$$Lambda$0.directGetByte(bcAddr) & 0xFF;
        if (codeSize == 1)
        {
            if (b0 == 0xB1 && retChar == 'V')
            {
                return new long[]{ 1L, 0L };
            }
            return null;
        }
        int b1 = boot_DirectMemory$$Lambda$0.directGetByte(bcAddr + 1L) & 0xFF;
        if (codeSize == 2)
        {
            if (b0 == 0x01 && b1 == 0xB0 && (retChar == 'L' || retChar == '['))
            {
                return new long[]{ 1L, 0L };
            }
            if (b0 >= 0x02 && b0 <= 0x08 && b1 == 0xAC
                    && (retChar == 'Z' || retChar == 'B' || retChar == 'C' || retChar == 'S' || retChar == 'I'))
            {
                int val = b0 - 0x03;
                return new long[]{ 1L, val & 0xFFFFFFFFL };
            }
            if ((b0 == 0x09 || b0 == 0x0A) && b1 == 0xAD && retChar == 'J')
            {
                return new long[]{ 1L, b0 == 0x0A ? 1L : 0L };
            }
            if ((b0 == 0x0B || b0 == 0x0C || b0 == 0x0D) && b1 == 0xAE && retChar == 'F')
            {
                float fv = (b0 == 0x0B) ? 0.0F : ((b0 == 0x0C) ? 1.0F : 2.0F);
                return new long[]{ 1L, Float.floatToRawIntBits(fv) & 0xFFFFFFFFL };
            }
            if ((b0 == 0x0E || b0 == 0x0F) && b1 == 0xAF && retChar == 'D')
            {
                double dv = (b0 == 0x0E) ? 0.0D : 1.0D;
                return new long[]{ 1L, Double.doubleToRawLongBits(dv) };
            }
            return null;
        }
        int b2 = boot_DirectMemory$$Lambda$0.directGetByte(bcAddr + 2L) & 0xFF;
        if (codeSize == 3)
        {
            if (b0 == 0x10 && b2 == 0xAC
                    && (retChar == 'Z' || retChar == 'B' || retChar == 'C' || retChar == 'S' || retChar == 'I'))
            {
                int val = (byte) b1;
                return new long[]{ 1L, val & 0xFFFFFFFFL };
            }
            if (b0 == 0x12 && (b2 == 0xAC || b2 == 0xAE))
            {
                return readConstantPoolPrimitive32(constMethod, b1, b2, retChar);
            }
            return null;
        }
        int b3 = boot_DirectMemory$$Lambda$0.directGetByte(bcAddr + 3L) & 0xFF;
        if (codeSize == 4)
        {
            if (b0 == 0x11 && b3 == 0xAC
                    && (retChar == 'Z' || retChar == 'B' || retChar == 'C' || retChar == 'S' || retChar == 'I'))
            {
                int val = (short) ((b1 << 8) | b2);
                return new long[]{ 1L, val & 0xFFFFFFFFL };
            }
            if (b0 == 0x13 && (b3 == 0xAC || b3 == 0xAE))
            {
                int idx = (b1 << 8) | b2;
                return readConstantPoolPrimitive32(constMethod, idx, b3, retChar);
            }
        }
        return null;
    }

    private static final long[] readConstantPoolPrimitive32(long constMethod, int cpIdx, int retOp, char retChar)
    {
        if (cpIdx <= 0) return null;
        boolean wantInt = (retOp == 0xAC)
                && (retChar == 'Z' || retChar == 'B' || retChar == 'C' || retChar == 'S' || retChar == 'I');
        boolean wantFloat = (retOp == 0xAE) && (retChar == 'F');
        if (!wantInt && !wantFloat) return null;

        long cp = boot_DirectMemory$$Lambda$0.directGetLong(constMethod + CM_CONST_OFF);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(cp)) return null;
        int cpLen = boot_DirectMemory$$Lambda$0.directGetInt(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_length_offset);
        if (cpLen <= 0 || cpIdx >= cpLen) return null;
        long tagsArr = boot_DirectMemory$$Lambda$0.directGetLong(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_tags_offset);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(tagsArr)) return null;
        int tagsLen = boot_DirectMemory$$Lambda$0.directGetInt(tagsArr);
        if (tagsLen != cpLen) return null;
        int tag = boot_DirectMemory$$Lambda$0.directGetByte(tagsArr + 4L + (long) cpIdx) & 0xFF;
        if (wantInt && tag != CONST_TAG_INTEGER) return null;
        if (wantFloat && tag != CONST_TAG_FLOAT) return null;

        int raw32 = boot_DirectMemory$$Lambda$0.directGetInt(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_SIZE + (long) cpIdx * 8L);
        return new long[]{ 1L, raw32 & 0xFFFFFFFFL };
    }

    private static final boolean isInstanceKlassLinked(long ik)
    {
        if (IK_INIT_STATE_OFF <= 0L)
        {
            return true;
        }
        return (boot_DirectMemory$$Lambda$0.directGetByte(ik + IK_INIT_STATE_OFF) & 0xFF) >= IK_LINKED_STATE;
    }

    private static final long packHeadBytes(long bcAddr, int len)
    {
        long w = 0L;
        for (int i = 0; i < len; i++)
        {
            w |= (boot_DirectMemory$$Lambda$0.directGetByte(bcAddr + i) & 0xFFL) << (i * 8);
        }
        return w;
    }





    private static final boolean isEarlyReturnTamperOpcode(int op)
    {
        return (op >= 0x00 && op <= 0x11)
                || (op >= 0xAC && op <= 0xB1)
                || op == 0xBF;
    }






    private static final boolean isForeignRetPrologue(long w0)
    {
        int b0 = (int) (w0 & 0xFFL);
        int b1 = (int) ((w0 >>> 8) & 0xFFL);
        int b2 = (int) ((w0 >>> 16) & 0xFFL);
        int b3 = (int) ((w0 >>> 24) & 0xFFL);
        int b4 = (int) ((w0 >>> 32) & 0xFFL);
        int b5 = (int) ((w0 >>> 40) & 0xFFL);
        if (b0 == 0xC3) return true;
        if ((b0 == 0x31 || b0 == 0x33) && b1 == 0xC0 && b2 == 0xC3) return true;
        if (b0 == 0x48 && (b1 == 0x31 || b1 == 0x33) && b2 == 0xC0 && b3 == 0xC3) return true;
        if (b0 == 0xB8 && b5 == 0xC3) return true;
        if (b0 == 0x0F && b1 == 0x57 && b2 == 0xC0 && b3 == 0xC3) return true;
        if (b0 == 0x66 && b1 == 0x0F && b2 == 0x57 && b3 == 0xC0 && b4 == 0xC3) return true;
        return false;
    }

    private static final boolean isNmethodLiveFor(long nmethod, long method)
    {
        return boot_AliceHotSpot$$Lambda$0.isValidLiveNMethod(nmethod, method);
    }





    static final void shieldClass(Class<?> cls)
    {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED || isExcludedOwnClass(cls))
        {
            return;
        }
        if (SHIELDED_CLASSES.contains(cls))
        {
            return;
        }
        synchronized (SHIELD_LOCK)
        {
            if (SHIELDED_CLASSES.contains(cls))
            {
                return;
            }
            long ik = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(ik))
            {
                return;
            }
            long methodsArr = boot_DirectMemory$$Lambda$0.directGetLong(ik + IK_METHODS_OFF);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(methodsArr))
            {
                return;
            }
            int len = boot_DirectMemory$$Lambda$0.directGetInt(methodsArr);
            if (len <= 0 || len > 65535)
            {
                SHIELDED_CLASSES.add(cls);
                return;
            }

            long[] methodPtrs = new long[len];
            List<ConstantLockRecord> newConsts = new ArrayList<>();
            List<ComplexGuardRecord> newComplex = new ArrayList<>();

            for (int i = 0; i < len; i++)
            {
                long m = boot_DirectMemory$$Lambda$0.directGetLong(methodsArr + 8L + (long) i * 8L);
                methodPtrs[i] = m;
                if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(m))
                {
                    continue;
                }
                if (!SHIELDED_METHOD_PTRS.add(m))
                {
                    continue;
                }
                int acc = boot_DirectMemory$$Lambda$0.directGetInt(m + ACC_OFF);
                if ((acc & (ACC_NATIVE | ACC_ABSTRACT)) != 0)
                {
                    continue;
                }
                long cm = boot_DirectMemory$$Lambda$0.directGetLong(m + CM_OFF);
                if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(cm))
                {
                    continue;
                }
                int codeSize = boot_AliceHotSpot$$Lambda$0.getCodeSize(cm);
                if (codeSize <= 0 || codeSize > 65535)
                {
                    continue;
                }
                long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(cm);
                String name = boot_AliceHotSpot$$Lambda$0.getMethodName(m);
                String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(m);
                boolean isCtor = "<init>".equals(name) || "<clinit>".equals(name);
                boolean isSync = (acc & ACC_SYNCHRONIZED) != 0;

                long curI2i = boot_DirectMemory$$Lambda$0.directGetLong(m + I2I_OFF);
                if (curI2i <= 0x10000L
                        || boot_AliceHotSpot$$Lambda$0.isOwnStubAddress(curI2i)
                        || boot_DirectMemory$$Lambda$0.isOwnStubAddress(curI2i))
                {
                    continue;
                }


                if (InterceptedWhitelist$$Lambda$0.isOwn(cls) && !isCtor && !isSync && codeSize <= 4)
                {
                    char retChar = returnTypeChar(desc);
                    long[] constMatch = detectConstantReturn(cm, bcAddr, codeSize, retChar);
                    if (constMatch != null)
                    {
                        long[] stubs = boot_AliceHotSpot$$Lambda$0.entryHookConstantStubs(retChar, constMatch[1]);
                        if (stubs != null && stubs.length >= 3
                                && stubs[0] != 0L && stubs[1] != 0L && stubs[2] != 0L)
                        {
                            byte[] origBc = boot_AliceHotSpot$$Lambda$0.readBytes(bcAddr, codeSize);
                            boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                            boot_DirectMemory$$Lambda$0.directPutLong(m + I2I_OFF, stubs[0]);
                            boot_DirectMemory$$Lambda$0.directPutLong(m + INTERP_OFF, stubs[1]);
                            boot_DirectMemory$$Lambda$0.directPutLong(m + COMP_OFF, stubs[2]);
                            boot_DirectMemory$$Lambda$0.directFullFence();
                            newConsts.add(new ConstantLockRecord(
                                    m, cm, bcAddr, codeSize, origBc, stubs[0], stubs[1], stubs[2]));
                            continue;
                        }
                    }
                }


                long curCode = boot_DirectMemory$$Lambda$0.directGetLong(m + CODE_OFF);
                long curInterp = boot_DirectMemory$$Lambda$0.directGetLong(m + INTERP_OFF);
                long curComp = boot_DirectMemory$$Lambda$0.directGetLong(m + COMP_OFF);

                long adapterC2i = boot_AliceHotSpot$$Lambda$0.getAdapterC2iEntry(cm);
                long adapterI2c = boot_AliceHotSpot$$Lambda$0.getAdapterI2cEntry(cm);
                long knownC2i = adapterC2i;
                long knownI2c = adapterI2c;
                if (curCode == 0L && curInterp == curI2i && knownC2i == 0L
                        && curComp > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curComp))
                {
                    knownC2i = curComp;
                }
                if (curCode != 0L && knownI2c == 0L && curInterp != curI2i
                        && curInterp > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curInterp))
                {
                    knownI2c = curInterp;
                }

                int headLen = Math.min(codeSize, 4);
                boolean linkedNow = isInstanceKlassLinked(ik);
                long headWord = linkedNow ? packHeadBytes(bcAddr, headLen) : 0L;
                boolean isClinit = "<clinit>".equals(name);
                boolean keepDontInline = isIntentionalDontInline(cls, name);
                if (keepDontInline)
                {
                    boot_AliceHotSpot$$Lambda$0.markMethodDontInline(m);
                }
                ComplexGuardRecord rec = new ComplexGuardRecord(
                        ik, m, cm, bcAddr, codeSize, headLen, headWord, linkedNow,
                        acc & STD_ACC_MASK, acc & boot_AliceHotSpot$$Lambda$0.JVM_ACC_NO_JIT_MASK,
                        isClinit, keepDontInline, curI2i, knownC2i, knownI2c);

                if (curCode != 0L && isNmethodLiveFor(curCode, m))
                {
                    long vep = boot_DirectMemory$$Lambda$0.directGetLong(curCode + NM_VEP_OFF);
                    if (vep > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(vep))
                    {
                        rec.goodCodePtr = curCode;
                        rec.goodCompiledEntry = vep;
                        captureVepSnapshot(rec, vep);
                    }
                }
                newComplex.add(rec);
            }

            int seq = GUARDS_REV;
            GUARDS_REV = seq + 1;
            TranscenNative$$Lambda$0.markAntiByteCodeActive();
            if (!newConsts.isEmpty())
            {
                ConstantLockRecord[] prev = CONSTANT_LOCKS;
                ConstantLockRecord[] next = Arrays.copyOf(prev, prev.length + newConsts.size());
                for (int i = 0; i < newConsts.size(); i++)
                {
                    next[prev.length + i] = newConsts.get(i);
                }
                CONSTANT_LOCKS = next;
            }
            if (!newComplex.isEmpty())
            {
                ComplexGuardRecord[] prev = COMPLEX_GUARDS;
                ComplexGuardRecord[] next = Arrays.copyOf(prev, prev.length + newComplex.size());
                for (int i = 0; i < newComplex.size(); i++)
                {
                    next[prev.length + i] = newComplex.get(i);
                }
                COMPLEX_GUARDS = next;
                if (isCoreDefenseClass(cls))
                {
                    ComplexGuardRecord[] prevCore = CORE_COMPLEX_GUARDS;
                    ComplexGuardRecord[] nextCore = Arrays.copyOf(prevCore, prevCore.length + newComplex.size());
                    for (int i = 0; i < newComplex.size(); i++)
                    {
                        nextCore[prevCore.length + i] = newComplex.get(i);
                    }
                    CORE_COMPLEX_GUARDS = nextCore;
                }
            }

            TranscenHolderProtect$$Lambda$0.registerProtectedArray(methodPtrs);
            ClassGuardRecord newClsRec = new ClassGuardRecord(ik, methodsArr, methodPtrs);
            ClassGuardRecord[] prevCls = CLASS_GUARDS;
            ClassGuardRecord[] nextCls = Arrays.copyOf(prevCls, prevCls.length + 1);
            nextCls[prevCls.length] = newClsRec;
            CLASS_GUARDS = nextCls;
            if (isCoreDefenseClass(cls))
            {
                ClassGuardRecord[] prevCoreCls = CORE_CLASS_GUARDS;
                ClassGuardRecord[] nextCoreCls = Arrays.copyOf(prevCoreCls, prevCoreCls.length + 1);
                nextCoreCls[prevCoreCls.length] = newClsRec;
                CORE_CLASS_GUARDS = nextCoreCls;
            }
            GUARDS_REV = seq + 2;

            SHIELDED_CLASSES.add(cls);

            boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(cls);
            if (cls.isHidden())
            {
                AvatarDefense1$$Lambda$0.logToFile(
                        "ANTI_BYTECODE_MODIFYING_ANONYMOUS",
                        "class=" + cls.getName()
                                + " constLocked=" + newConsts.size()
                                + " complexGuarded=" + newComplex.size(),
                        null);
            }
        }
    }

    private static final void captureVepSnapshot(ComplexGuardRecord rec, long vep)
    {
        long w0 = boot_DirectMemory$$Lambda$0.directGetLong(vep);
        int first = (int) (w0 & 0xFFL);

        if (first == 0xE9 || isForeignRetPrologue(w0))
        {
            return;
        }
        rec.goodVepWord0 = w0;
        rec.goodVepWord1 = boot_DirectMemory$$Lambda$0.directGetLong(vep + 8L);
        rec.hasVepSnapshot = true;
    }

    private static final java.util.Set<Class<?>> SEEN_SCAN_CLASSES =
            java.util.Collections.newSetFromMap(new TranscenWeakIdentityMap$$Lambda$0<Class<?>, Boolean>());


    static final void scanLoadedOwnClasses(Class<?>[] loadedHint)
    {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED)
        {
            return;
        }
        int beforeConst = CONSTANT_LOCKS.length;
        int beforeComplex = COMPLEX_GUARDS.length;
        int beforeClasses = CLASS_GUARDS.length;

        java.util.List<Class<?>> incremental = null;
        Class<?>[] loaded = loadedHint;
        if (loaded == null)
        {
            incremental = boot_AliceHotSpot$$Lambda$0.collectNewLoadedClassesDirect(SEEN_SCAN_CLASSES);
            if (incremental == null)
            {
                try
                {
                    loaded = TranscenNative$$Lambda$0.loadedClasses();
                } catch (Throwable ignored)
                {
                    javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AntiByteCodeModifying.java:scan", ignored);
                }
            }
        }
        if (incremental != null)
        {
            for (int i = 0, n = incremental.size(); i < n; i++)
            {
                Class<?> cls = incremental.get(i);
                if (cls == null) continue;
                SEEN_SCAN_CLASSES.add(cls);
                if (!SHIELDED_CLASSES.contains(cls) && !isExcludedOwnClass(cls))
                {
                    try
                    {
                        shieldClass(cls);
                    } catch (Throwable ignored)
                    {
                        javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AntiByteCodeModifying.java:shieldClass", ignored);
                    }
                }
            }
        } else if (loaded != null)
        {
            for (int i = 0; i < loaded.length; i++)
            {
                Class<?> cls = loaded[i];
                if (cls == null) continue;
                SEEN_SCAN_CLASSES.add(cls);
                if (!SHIELDED_CLASSES.contains(cls) && !isExcludedOwnClass(cls))
                {
                    try
                    {
                        shieldClass(cls);
                    } catch (Throwable ignored)
                    {
                        javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AntiByteCodeModifying.java:shieldClass", ignored);
                    }
                }
            }
        }
        lastScanMs = System.currentTimeMillis();

        int addedCls = CLASS_GUARDS.length - beforeClasses;
        int addedConst = CONSTANT_LOCKS.length - beforeConst;
        int addedComplex = COMPLEX_GUARDS.length - beforeComplex;
        if (addedCls > 0)
        {
            AvatarDefense1$$Lambda$0.logToFile(
                    "ANTI_BYTECODE_MODIFYING",
                    "classes=+" + addedCls + " (total=" + CLASS_GUARDS.length + ")"
                            + " constLocked=+" + addedConst + " (total=" + CONSTANT_LOCKS.length + ")"
                            + " complexGuarded=+" + addedComplex + " (total=" + COMPLEX_GUARDS.length + ")"
                            + " codeCacheKnown=" + boot_AliceHotSpot$$Lambda$0.hasKnownCodeCacheRanges()
                            + " directStubs=" + boot_DirectMemory$$Lambda$0.isX64StubsInstalled(),
                    null);
        }
    }

    static final void scanLoadedOwnClassesThrottled(long minIntervalMs)
    {
        long now = System.currentTimeMillis();
        if (now - lastScanMs < minIntervalMs)
        {
            return;
        }
        lastScanMs = now;
        scanLoadedOwnClasses(null);
    }

    private static int incrementalSliceCursor;








    static final void beginOwnRedefine()
    {
        OWN_REDEFINE_DEPTH.incrementAndGet();
        int spins = 0;
        while (HEAL_ACTIVE.get() > 0)
        {
            if (spins < 128)
            {
                Thread.onSpinWait();
            } else if (spins < 512)
            {
                Thread.yield();
            } else
            {
                java.util.concurrent.locks.LockSupport.parkNanos(200_000L);
            }
            spins++;
        }
    }


    static final void endOwnRedefineAndRefresh(Class<?>[] redefinedTypes)
    {
        try
        {
            if (redefinedTypes != null && redefinedTypes.length > 0 && IS_X64 && boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED)
            {
                List<Class<?>> toRefresh = new ArrayList<>();
                Set<Long> dropKlasses = new java.util.HashSet<>();
                for (int i = 0; i < redefinedTypes.length; i++)
                {
                    Class<?> cls = redefinedTypes[i];
                    if (cls == null || !SHIELDED_CLASSES.contains(cls))
                    {
                        continue;
                    }
                    long ik = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
                    if (boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(ik))
                    {
                        dropKlasses.add(ik);
                        toRefresh.add(cls);
                    }
                }
                if (!toRefresh.isEmpty())
                {
                    synchronized (SHIELD_LOCK)
                    {
                        Set<Long> dropMethods = new java.util.HashSet<>();
                        int seq = GUARDS_REV;
                        GUARDS_REV = seq + 1;

                        ClassGuardRecord[] prevCls = CLASS_GUARDS;
                        List<ClassGuardRecord> keptCls = new ArrayList<>(prevCls.length);
                        for (int i = 0; i < prevCls.length; i++)
                        {
                            ClassGuardRecord r = prevCls[i];
                            if (r == null) continue;
                            if (dropKlasses.contains(r.instanceKlass))
                            {
                                if (r.origMethods != null)
                                {
                                    for (int j = 0; j < r.origMethods.length; j++)
                                    {
                                        long mp = r.origMethods[j];
                                        if (mp != 0L)
                                        {
                                            dropMethods.add(mp);
                                            SHIELDED_METHOD_PTRS.remove(mp);
                                        }
                                    }
                                }
                            } else
                            {
                                keptCls.add(r);
                            }
                        }
                        CLASS_GUARDS = keptCls.toArray(new ClassGuardRecord[0]);

                        ClassGuardRecord[] prevCoreCls = CORE_CLASS_GUARDS;
                        if (prevCoreCls.length > 0)
                        {
                            List<ClassGuardRecord> keptCoreCls = new ArrayList<>(prevCoreCls.length);
                            for (int i = 0; i < prevCoreCls.length; i++)
                            {
                                ClassGuardRecord r = prevCoreCls[i];
                                if (r != null && !dropKlasses.contains(r.instanceKlass))
                                {
                                    keptCoreCls.add(r);
                                }
                            }
                            CORE_CLASS_GUARDS = keptCoreCls.toArray(new ClassGuardRecord[0]);
                        }

                        ComplexGuardRecord[] prevComplex = COMPLEX_GUARDS;
                        List<ComplexGuardRecord> keptComplex = new ArrayList<>(prevComplex.length);
                        for (int i = 0; i < prevComplex.length; i++)
                        {
                            ComplexGuardRecord r = prevComplex[i];
                            if (r == null) continue;
                            if (dropKlasses.contains(r.instanceKlass))
                            {
                                dropMethods.add(r.method);
                                SHIELDED_METHOD_PTRS.remove(r.method);
                            } else
                            {
                                keptComplex.add(r);
                            }
                        }
                        COMPLEX_GUARDS = keptComplex.toArray(new ComplexGuardRecord[0]);

                        ComplexGuardRecord[] prevCoreComplex = CORE_COMPLEX_GUARDS;
                        if (prevCoreComplex.length > 0)
                        {
                            List<ComplexGuardRecord> keptCoreComplex = new ArrayList<>(prevCoreComplex.length);
                            for (int i = 0; i < prevCoreComplex.length; i++)
                            {
                                ComplexGuardRecord r = prevCoreComplex[i];
                                if (r != null && !dropKlasses.contains(r.instanceKlass))
                                {
                                    keptCoreComplex.add(r);
                                }
                            }
                            CORE_COMPLEX_GUARDS = keptCoreComplex.toArray(new ComplexGuardRecord[0]);
                        }

                        if (!dropMethods.isEmpty())
                        {
                            ConstantLockRecord[] prevConst = CONSTANT_LOCKS;
                            if (prevConst.length > 0)
                            {
                                List<ConstantLockRecord> keptConst = new ArrayList<>(prevConst.length);
                                for (int i = 0; i < prevConst.length; i++)
                                {
                                    ConstantLockRecord r = prevConst[i];
                                    if (r != null && !dropMethods.contains(r.method))
                                    {
                                        keptConst.add(r);
                                    }
                                }
                                CONSTANT_LOCKS = keptConst.toArray(new ConstantLockRecord[0]);
                            }
                        }

                        for (int i = 0; i < toRefresh.size(); i++)
                        {
                            SHIELDED_CLASSES.remove(toRefresh.get(i));
                        }
                        GUARDS_REV = seq + 2;

                        for (int i = 0; i < toRefresh.size(); i++)
                        {
                            try
                            {
                                shieldClass(toRefresh.get(i));
                            } catch (Throwable ignored)
                            {
                            }
                        }
                    }
                }
            }
        } finally
        {
            OWN_REDEFINE_DEPTH.decrementAndGet();
        }
    }

    static final int verifyAndHealIncremental(int slices)
    {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED)
        {
            return 0;
        }
        if (OWN_REDEFINE_DEPTH.get() > 0)
        {
            return 0;
        }
        HEAL_ACTIVE.incrementAndGet();
        if (OWN_REDEFINE_DEPTH.get() > 0)
        {
            HEAL_ACTIVE.decrementAndGet();
            return 0;
        }
        try
        {
        int nSlices = slices > 1 ? slices : 1;
        int slice = incrementalSliceCursor;
        incrementalSliceCursor = (slice + 1 >= nSlices) ? 0 : (slice + 1);
        ClassGuardRecord[] coreClasses = CORE_CLASS_GUARDS;
        ComplexGuardRecord[] coreComplex = CORE_COMPLEX_GUARDS;
        int heals = 0;
        if (coreClasses.length > 0 || coreComplex.length > 0)
        {
            heals += verifyAndHealRange(coreClasses, 0, coreClasses.length, coreComplex, 0, coreComplex.length, false);
        }
        ClassGuardRecord[] classes = CLASS_GUARDS;
        ComplexGuardRecord[] complex = COMPLEX_GUARDS;
        int cLen = classes.length;
        int mLen = complex.length;
        int cStart = (cLen * slice) / nSlices;
        int cEnd = (slice == nSlices - 1) ? cLen : (cLen * (slice + 1)) / nSlices;
        int mStart = (mLen * slice) / nSlices;
        int mEnd = (slice == nSlices - 1) ? mLen : (mLen * (slice + 1)) / nSlices;
        heals += verifyAndHealRange(classes, cStart, cEnd, complex, mStart, mEnd, true);
        if (heals > 0 && nSlices > 1 && OWN_REDEFINE_DEPTH.get() == 0)
        {
            heals += verifyAndHealRange(classes, 0, classes.length, complex, 0, complex.length, true);
        }
        return heals;
        } finally
        {
            HEAL_ACTIVE.decrementAndGet();
        }
    }










    static final int verifyAndHeal()
    {
        if (!IS_X64 || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED)
        {
            return 0;
        }
        if (OWN_REDEFINE_DEPTH.get() > 0)
        {
            return 0;
        }
        HEAL_ACTIVE.incrementAndGet();
        if (OWN_REDEFINE_DEPTH.get() > 0)
        {
            HEAL_ACTIVE.decrementAndGet();
            return 0;
        }
        try
        {
            ClassGuardRecord[] classes = CLASS_GUARDS;
            ComplexGuardRecord[] complex = COMPLEX_GUARDS;
            return verifyAndHealRange(classes, 0, classes.length, complex, 0, complex.length, true);
        } finally
        {
            HEAL_ACTIVE.decrementAndGet();
        }
    }

    private static final int verifyAndHealRange(
            ClassGuardRecord[] classes, int cStart, int cEnd,
            ComplexGuardRecord[] complex, int mStart, int mEnd,
            boolean includeConstsAndDirect)
    {
        int directHeals = includeConstsAndDirect ? (boot_DirectMemory$$Lambda$0.verifyStubLocks() + boot_AliceHotSpot$$Lambda$0.verifyNativeHooks()) : 0;
        int classHeals = 0;
        int constHeals = 0;
        int guardAHeals = 0;
        int guardBHeals = 0;
        int guardCHeals = 0;


        for (int i = cStart; i < cEnd; i++)
        {
            ClassGuardRecord cg = classes[i];
            if (cg == null) continue;
            long ik = cg.instanceKlass;
            long expectedArr = cg.origMethodsArr;
            long[] expectedMethods = cg.origMethods;
            boolean clearedStaleAcc = false;
            if (expectedMethods != null)
            {
                for (int j = 0; j < expectedMethods.length; j++)
                {
                    long exp = expectedMethods[j];
                    if (exp == 0L) continue;
                    int acc = boot_DirectMemory$$Lambda$0.directGetInt(exp + ACC_OFF);
                    if ((acc & JVM_ACC_REDEF_STALE_MASK) != 0)
                    {
                        boot_DirectMemory$$Lambda$0.directPutInt(exp + ACC_OFF, acc & ~JVM_ACC_REDEF_STALE_MASK);
                        clearedStaleAcc = true;
                        classHeals++;
                    }
                    long slot = expectedArr + 8L + (long) j * 8L;
                    if (boot_DirectMemory$$Lambda$0.directGetLong(slot) != exp)
                    {
                        boot_DirectMemory$$Lambda$0.directPutLong(slot, exp);
                        classHeals++;
                    }
                }
            }
            if (boot_DirectMemory$$Lambda$0.directGetLong(ik + IK_METHODS_OFF) != expectedArr)
            {
                if (clearedStaleAcc)
                {
                    boot_DirectMemory$$Lambda$0.directFullFence();
                }
                boot_DirectMemory$$Lambda$0.directPutLong(ik + IK_METHODS_OFF, expectedArr);
                classHeals++;
            }
        }


        ConstantLockRecord[] consts = CONSTANT_LOCKS;
        if (includeConstsAndDirect)
        {
        for (int i = 0; i < consts.length; i++)
        {
            ConstantLockRecord c = consts[i];
            if (c == null) continue;
            long m = c.method;
            boolean dirty = false;
            if (boot_DirectMemory$$Lambda$0.directGetLong(m + CM_OFF) != c.origConstMethod)
            {
                boot_DirectMemory$$Lambda$0.directPutLong(m + CM_OFF, c.origConstMethod);
                dirty = true;
            }
            if ((boot_DirectMemory$$Lambda$0.directGetShort(c.origConstMethod + CODE_SIZE_OFF) & 0xFFFF) != c.origCodeSize)
            {
                boot_DirectMemory$$Lambda$0.directPutShort(c.origConstMethod + CODE_SIZE_OFF, (short) c.origCodeSize);
                dirty = true;
            }
            byte[] obc = c.origBytecode;
            if (obc != null)
            {
                for (int b = 0; b < obc.length; b++)
                {
                    if (boot_DirectMemory$$Lambda$0.directGetByte(c.bcAddr + b) != obc[b])
                    {
                        for (int k = 0; k < obc.length; k++)
                        {
                            boot_DirectMemory$$Lambda$0.directPutByte(c.bcAddr + k, obc[k]);
                        }
                        dirty = true;
                        break;
                    }
                }
            }
            if (boot_DirectMemory$$Lambda$0.directGetLong(m + I2I_OFF) != c.i2iStub
                    || boot_DirectMemory$$Lambda$0.directGetLong(m + INTERP_OFF) != c.interpStub
                    || boot_DirectMemory$$Lambda$0.directGetLong(m + COMP_OFF) != c.compStub)
            {
                boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
                boot_DirectMemory$$Lambda$0.directPutLong(m + I2I_OFF, c.i2iStub);
                boot_DirectMemory$$Lambda$0.directPutLong(m + INTERP_OFF, c.interpStub);
                boot_DirectMemory$$Lambda$0.directPutLong(m + COMP_OFF, c.compStub);
                dirty = true;
            }
            if (dirty)
            {
                constHeals++;
            }
        }
        }


        for (int i = mStart; i < mEnd; i++)
        {
            ComplexGuardRecord r = complex[i];
            if (r == null) continue;
            long m = r.method;
            if (!EOSP_MUTATED_METHODS.isEmpty() && EOSP_MUTATED_METHODS.contains(Long.valueOf(m)))
            {
                continue;
            }
            boolean dirtyA = false;
            boolean dirtyB = false;
            boolean dirtyC = false;



            if (boot_DirectMemory$$Lambda$0.directGetLong(m + CM_OFF) != r.origConstMethod)
            {
                boot_DirectMemory$$Lambda$0.directPutLong(m + CM_OFF, r.origConstMethod);
                dirtyA = true;
            }
            if ((boot_DirectMemory$$Lambda$0.directGetShort(r.origConstMethod + CODE_SIZE_OFF) & 0xFFFF) != r.origCodeSize)
            {
                boot_DirectMemory$$Lambda$0.directPutShort(r.origConstMethod + CODE_SIZE_OFF, (short) r.origCodeSize);
                dirtyA = true;
            }
            if (!r.headSnapshotLinked)
            {
                if (isInstanceKlassLinked(r.instanceKlass))
                {
                    r.headWord = packHeadBytes(r.bcAddr, r.headLen);
                    r.headSnapshotLinked = true;
                }
            } else if (r.headLen > 0)
            {
                int cur0 = boot_DirectMemory$$Lambda$0.directGetByte(r.bcAddr) & 0xFF;
                int exp0 = (int) (r.headWord & 0xFFL);
                if (cur0 != exp0
                        && cur0 < QUICKENED_OPCODE_START
                        && exp0 < QUICKENED_OPCODE_START
                        && isEarlyReturnTamperOpcode(cur0))
                {
                    long hw = r.headWord;
                    for (int b = 0; b < r.headLen; b++)
                    {
                        boot_DirectMemory$$Lambda$0.directPutByte(r.bcAddr + b, (byte) ((hw >>> (b * 8)) & 0xFFL));
                    }
                    dirtyA = true;
                }
            }


            int curAcc = boot_DirectMemory$$Lambda$0.directGetInt(m + ACC_OFF);
            boolean redefStale = (curAcc & JVM_ACC_REDEF_STALE_MASK) != 0;
            boolean stdMismatch = (curAcc & STD_ACC_MASK) != r.origStdAccessFlags;
            int forbiddenNoJit = r.isClinit ? 0 : (boot_AliceHotSpot$$Lambda$0.JVM_ACC_NO_JIT_MASK & ~r.origNoJitBits);
            boolean noJitMismatch = forbiddenNoJit != 0
                    && (curAcc & forbiddenNoJit) != 0
                    && (r.noJitHealCount < 4 || dirtyA);
            if (redefStale || stdMismatch || noJitMismatch)
            {
                int healedAcc = ((curAcc & ~STD_ACC_MASK) | r.origStdAccessFlags) & ~JVM_ACC_REDEF_STALE_MASK;
                if (noJitMismatch)
                {
                    healedAcc &= ~forbiddenNoJit;
                    r.noJitHealCount++;
                    if (FLAGS_OFF > 0L && boot_AliceHotSpot$$Lambda$0.Method_dont_inline != 0)
                    {
                        byte fl = boot_DirectMemory$$Lambda$0.directGetByte(m + FLAGS_OFF);
                        if (!r.keepDontInline && (fl & boot_AliceHotSpot$$Lambda$0.Method_dont_inline) != 0)
                        {
                            boot_DirectMemory$$Lambda$0.directPutByte(m + FLAGS_OFF, (byte) (fl & ~boot_AliceHotSpot$$Lambda$0.Method_dont_inline));
                        }
                        else if (r.keepDontInline && (fl & boot_AliceHotSpot$$Lambda$0.Method_dont_inline) == 0)
                        {
                            boot_AliceHotSpot$$Lambda$0.markMethodDontInline(m);
                        }
                    }
                }
                boot_DirectMemory$$Lambda$0.directPutInt(m + ACC_OFF, healedAcc);
                dirtyB = true;
            }


            if (boot_DirectMemory$$Lambda$0.directGetLong(m + I2I_OFF) != r.origI2iEntry)
            {
                boot_DirectMemory$$Lambda$0.directPutLong(m + I2I_OFF, r.origI2iEntry);
                dirtyC = true;
            }

            long curCode = boot_DirectMemory$$Lambda$0.directGetLong(m + CODE_OFF);
            long curInterp = boot_DirectMemory$$Lambda$0.directGetLong(m + INTERP_OFF);
            long curComp = boot_DirectMemory$$Lambda$0.directGetLong(m + COMP_OFF);

            if (curCode != 0L && isNmethodLiveFor(curCode, m))
            {
                long vep = boot_DirectMemory$$Lambda$0.directGetLong(curCode + NM_VEP_OFF);
                if (vep > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(vep))
                {
                    if (curCode != r.goodCodePtr)
                    {
                        r.goodCodePtr = curCode;
                        r.goodCompiledEntry = vep;
                        r.hasVepSnapshot = false;
                        captureVepSnapshot(r, vep);
                        if (r.knownI2cEntry == 0L && curInterp != r.origI2iEntry
                                && curInterp > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curInterp))
                        {
                            r.knownI2cEntry = curInterp;
                        }
                    } else if (r.hasVepSnapshot)
                    {
                        long w0 = boot_DirectMemory$$Lambda$0.directGetLong(vep);
                        if (w0 != r.goodVepWord0 && isForeignRetPrologue(w0))
                        {

                            if (boot_DirectMemory$$Lambda$0.directGetLong(m + CODE_OFF) == curCode
                                    && isNmethodLiveFor(curCode, m))
                            {
                                boot_DirectMemory$$Lambda$0.directPutLong(vep, r.goodVepWord0);
                                boot_DirectMemory$$Lambda$0.directPutLong(vep + 8L, r.goodVepWord1);
                                dirtyC = true;
                            }
                        }
                    }
                }
            } else if (curCode == 0L && curInterp == r.origI2iEntry && r.knownC2iEntry == 0L
                    && curComp > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curComp))
            {
                r.knownC2iEntry = curComp;
            }



            if (boot_AliceHotSpot$$Lambda$0.hasKnownCodeCacheRanges())
            {
                if (curInterp != r.origI2iEntry && !boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curInterp))
                {
                    boot_DirectMemory$$Lambda$0.directPutLong(m + INTERP_OFF, r.origI2iEntry);
                    dirtyC = true;
                }
                if (!boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(curComp))
                {
                    long restoreComp = r.knownC2iEntry;
                    if (curCode != 0L && isNmethodLiveFor(curCode, m))
                    {
                        long vep = boot_DirectMemory$$Lambda$0.directGetLong(curCode + NM_VEP_OFF);
                        if (vep > 0x10000L && boot_AliceHotSpot$$Lambda$0.isInsideCodeCache(vep)
                                && boot_DirectMemory$$Lambda$0.directGetLong(m + CODE_OFF) == curCode)
                        {
                            restoreComp = vep;
                        }
                    }
                    if (restoreComp != 0L && restoreComp != curComp)
                    {
                        boot_DirectMemory$$Lambda$0.directPutLong(m + COMP_OFF, restoreComp);
                        dirtyC = true;
                    }
                }
            }

            if (dirtyA) guardAHeals++;
            if (dirtyB) guardBHeals++;
            if (dirtyC) guardCHeals++;
        }

        int heals = directHeals + classHeals + constHeals + guardAHeals + guardBHeals + guardCHeals;
        if (heals > 0)
        {
            boot_DirectMemory$$Lambda$0.directFullFence();
            long total = TOTAL_HEALS.addAndGet(heals);
            long now = System.currentTimeMillis();
            if (now - lastHealLogMs >= 2000L)
            {
                lastHealLogMs = now;
                AvatarDefense1$$Lambda$0.logToFile(
                        "ANTI_BYTECODE_MODIFYING_HEAL",
                        "healed=" + heals + " totalHeals=" + total
                                + " (direct=" + directHeals
                                + " cls=" + classHeals
                                + " const=" + constHeals
                                + " gA=" + guardAHeals
                                + " gB=" + guardBHeals
                                + " gC=" + guardCHeals + ")"
                                + " constLocked=" + consts.length
                                + " complexGuarded=" + complex.length,
                        null);
            }
        }
        return heals;
    }
}
