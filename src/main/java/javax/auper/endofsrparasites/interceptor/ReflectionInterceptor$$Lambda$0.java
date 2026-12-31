package javax.auper.endofsrparasites.interceptor;

import javax.auper.endofsrparasites.AllReturnClass$$Lambda$0;
import javax.auper.endofsrparasites.AnonymousClassLoader$$Lambda$0;
import javax.auper.endofsrparasites.AvatarDefense1$$Lambda$0;
import javax.auper.endofsrparasites.AvatarEntityDefenseClass$$Lambda$0;
import javax.auper.endofsrparasites.AvatarLevelDefenseClass$$Lambda$0;
import javax.auper.endofsrparasites.EngenderHooks$$Lambda$0;
import javax.auper.endofsrparasites.InterceptedWhitelist$$Lambda$0;
import javax.auper.endofsrparasites.TranscenAnonymousItems$$Lambda$0;
import javax.auper.endofsrparasites.TranscenHolderProtect$$Lambda$0;
import javax.auper.endofsrparasites.TranscenWeakIdentityMap$$Lambda$0;
import javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0;
import javax.auper.endofsrparasites.boot_DirectMemory$$Lambda$0;
import javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0;

import net.minecraft.world.damagesource.DamageSource;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.LivingEntity;
import jdk.internal.misc.Unsafe;

import java.lang.invoke.CallSite;
import java.lang.invoke.ConstantCallSite;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandleInfo;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.invoke.VarHandle;
import java.lang.reflect.Field;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.util.ArrayList;
import java.util.List;









public final class ReflectionInterceptor$$Lambda$0
{
    private static final MethodHandles.Lookup LOOKUP = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
    private static final Unsafe UNSAFE = boot_AliceHotSpot$$Lambda$0.UNSAFE;
    private static final Object[] EMPTY_ARGS = new Object[0];
    private static final MethodHandle DISPATCH_MH;
    private static final MethodHandle DISPATCH0_MH;
    private static final MethodHandle DISPATCH1_MH;
    private static final MethodHandle DISPATCH2_MH;
    private static final MethodHandle DISPATCH3_MH;
    private static final MethodHandle VARHANDLE_DISPATCH_MH;
    private static final Class<?> NATIVE_METHOD_ACCESSOR_CLASS;
    private static final long NATIVE_ACCESSOR_METHOD_OFFSET;
    private static final Class<?> DIRECT_MH_CLASS;
    private static final MethodType ARRAY_INVOKER_TYPE = MethodType.methodType(Object.class, Object[].class);
    private static final MethodType INVOKE0_TYPE = MethodType.methodType(Object.class);
    private static final MethodType INVOKE1_TYPE = MethodType.methodType(Object.class, Object.class);
    private static final MethodType INVOKE2_TYPE = MethodType.methodType(Object.class, Object.class, Object.class);
    private static final MethodType INVOKE3_TYPE = MethodType.methodType(Object.class, Object.class, Object.class, Object.class);
    private static final int UNSAFE_NONE = 0;
    private static final int UNSAFE_REF_READ = 1;
    private static final int UNSAFE_OBJ_WRITE = 2;
    private static final int UNSAFE_PUT_INT = 3;
    private static final int UNSAFE_OTHER = 4;
    private static final java.util.Set<String> ENTITY_INTERCEPT_NAMES = java.util.Set.of(
            "getHealth", "m_21223_",
            "isDeadOrDying", "m_21224_",
            "isAlive", "m_6084_",
            "remove", "m_142687_",
            "setRemoved", "m_142467_",
            "discard", "m_146870_",
            "kill", "m_6074_",
            "die", "m_6667_",
            "setHealth", "m_21153_",
            "isRemoved", "m_213877_",
            "getRemovalReason", "m_146911_");
    private record CachedHandle(
            MethodHandle target,
            MethodHandleInfo info,
            Class<?> owner,
            String name,
            MethodType targetType,
            Object[] boundArgs,
            MethodHandle invoke0,
            MethodHandle invoke1,
            MethodHandle invoke2,
            MethodHandle invoke3,
            MethodHandle arrayInvoker,
            int paramCount,
            int unsafeKind,
            boolean unsafeBoundReceiver,
            boolean isForeignOwner,
            boolean hasSpecialCheck) {}
    private static final int FAST_MH_MASK = 1023;
    private static final CachedHandle[] FAST_MH_CACHE = new CachedHandle[FAST_MH_MASK + 1];
    private static final java.util.concurrent.ConcurrentMap<MethodHandle, CachedHandle> REVEALED_CACHE =
            new TranscenWeakIdentityMap$$Lambda$0<>();

    private static final long FOREIGN_RETRANSFORM_DEBOUNCE_NS = 5_000_000_000L;
    private static final long LOADED_CLASSES_CACHE_NS = 2_000_000_000L;
    private static final java.util.concurrent.ConcurrentMap<Class<?>, Long> LAST_FOREIGN_RETRANSFORM_NS =
            new TranscenWeakIdentityMap$$Lambda$0<>();
    private static volatile Class<?>[] CACHED_LOADED_CLASSES;
    private static volatile long CACHED_LOADED_AT_NS;
    private static volatile long CACHED_TOTAL_LOADED_COUNT;






    public static final void instRetransform(java.lang.instrument.Instrumentation inst, Class<?>[] classes)
            throws java.lang.instrument.UnmodifiableClassException
    {
        if (inst == null || classes == null || classes.length == 0) return;
        long now = System.nanoTime();
        List<Class<?>> kept = null;
        for (int i = 0; i < classes.length; i++)
        {
            Class<?> c = classes[i];
            boolean skip = (c == null)
                    || InterceptedWhitelist$$Lambda$0.isOwn(c)
                    || AnonymousClassLoader$$Lambda$0.isOwnTier0Class(c)
                    || TranscenAnonymousItems$$Lambda$0.isOwnAnonymousItemClass(c);
            if (!skip)
            {
                Long prev = LAST_FOREIGN_RETRANSFORM_NS.get(c);
                if (prev != null && (now - prev.longValue()) < FOREIGN_RETRANSFORM_DEBOUNCE_NS)
                {
                    skip = true;
                }
            }
            if (skip)
            {
                if (kept == null)
                {
                    kept = new ArrayList<>(classes.length);
                    for (int j = 0; j < i; j++) kept.add(classes[j]);
                }
            } else
            {
                LAST_FOREIGN_RETRANSFORM_NS.put(c, Long.valueOf(now));
                if (kept != null) kept.add(c);
            }
        }
        if (kept == null)
        {
            inst.retransformClasses(classes);
        } else if (!kept.isEmpty())
        {
            inst.retransformClasses(kept.toArray(new Class<?>[0]));
        }
    }





    public static final void instRedefine(java.lang.instrument.Instrumentation inst, java.lang.instrument.ClassDefinition[] defs)
            throws ClassNotFoundException, java.lang.instrument.UnmodifiableClassException
    {
        if (inst == null || defs == null || defs.length == 0) return;
        List<java.lang.instrument.ClassDefinition> kept = null;
        for (int i = 0; i < defs.length; i++)
        {
            java.lang.instrument.ClassDefinition def = defs[i];
            Class<?> c = def == null ? null : def.getDefinitionClass();
            boolean skip = (def == null)
                    || InterceptedWhitelist$$Lambda$0.isOwn(c)
                    || AnonymousClassLoader$$Lambda$0.isOwnTier0Class(c)
                    || TranscenAnonymousItems$$Lambda$0.isOwnAnonymousItemClass(c);
            if (skip)
            {
                if (kept == null)
                {
                    kept = new ArrayList<>(defs.length);
                    for (int j = 0; j < i; j++) kept.add(defs[j]);
                }
            } else if (kept != null)
            {
                kept.add(def);
            }
        }
        if (kept == null)
        {
            inst.redefineClasses(defs);
        } else if (!kept.isEmpty())
        {
            inst.redefineClasses(kept.toArray(new java.lang.instrument.ClassDefinition[0]));
        }
    }





    public static final Class<?>[] instGetAllLoadedClasses(java.lang.instrument.Instrumentation inst)
    {
        if (inst == null) return new Class<?>[0];
        long now = System.nanoTime();
        long loadedCount = java.lang.management.ManagementFactory.getClassLoadingMXBean().getTotalLoadedClassCount();
        Class<?>[] cached = CACHED_LOADED_CLASSES;
        if (cached != null
                && (now - CACHED_LOADED_AT_NS) < LOADED_CLASSES_CACHE_NS
                && Math.abs(loadedCount - CACHED_TOTAL_LOADED_COUNT) <= 16L)
        {
            return cached.clone();
        }
        Class<?>[] fresh = inst.getAllLoadedClasses();
        if (fresh != null)
        {
            CACHED_LOADED_CLASSES = fresh;
            CACHED_LOADED_AT_NS = now;
            CACHED_TOTAL_LOADED_COUNT = loadedCount;
            return fresh.clone();
        }
        return new Class<?>[0];
    }


    public static final boolean isProtectedPriorityThread(Thread t)
    {
        if (t == null) return false;
        String name = t.getName();
        if (name == null) return false;
        if ("Render thread".equals(name) || "Server thread".equals(name) || "Sound engine".equals(name))
        {
            return true;
        }
        if (name.startsWith("Netty"))
        {
            return true;
        }
        if (name.startsWith("lt-") && !"lt-log-writer".equals(name))
        {
            return true;
        }
        return false;
    }


    public static final void threadSetPriority(Thread target, int newPriority)
    {
        if (target == null)
        {
            throw new NullPointerException();
        }
        if (newPriority < Thread.NORM_PRIORITY && isProtectedPriorityThread(target))
        {
            return;
        }
        target.setPriority(newPriority);
    }
    private static final ClassValue<long[]> MH_REF_OFFSETS = new ClassValue<>()
    {
        @Override
        protected final long[] computeValue(Class<?> cls)
        {
            List<Long> offsets = new ArrayList<>(6);
            for (Class<?> current = cls; current != null && current != Object.class; current = current.getSuperclass())
            {
                for (Field field : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(current))
                {
                    if (Modifier.isStatic(field.getModifiers()) || field.getType().isPrimitive()) continue;
                    String fieldName = field.getName();
                    if (fieldName.equals("type") || fieldName.equals("form") || fieldName.equals("asTypeCache")) continue;
                    try
                    {
                        offsets.add(boot_DirectMemory$$Lambda$0.directObjectFieldOffset(field));
                    } catch (Throwable ignored)
                    { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ReflectionInterceptor.java:55", ignored); }
                }
            }
            long[] arr = new long[offsets.size()];
            for (int i = 0; i < arr.length; i++) arr[i] = offsets.get(i);
            return arr;
        }
    };

    static
    {
        try
        {
            DISPATCH_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatch",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            MethodType.class,
                            boolean.class,
                            MethodHandle.class,
                            Object[].class));
            DISPATCH0_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatch0",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            MethodType.class,
                            boolean.class,
                            MethodHandle.class));
            DISPATCH1_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatch1",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            MethodType.class,
                            boolean.class,
                            MethodHandle.class,
                            Object.class));
            DISPATCH2_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatch2",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            MethodType.class,
                            boolean.class,
                            MethodHandle.class,
                            Object.class,
                            Object.class));
            DISPATCH3_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatch3",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            MethodType.class,
                            boolean.class,
                            MethodHandle.class,
                            Object.class,
                            Object.class,
                            Object.class));
            VARHANDLE_DISPATCH_MH = LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "dispatchVarHandle",
                    MethodType.methodType(
                            Object.class,
                            Class.class,
                            String.class,
                            VarHandle.class,
                            Object[].class));
        } catch (ReflectiveOperationException e)
        {
            throw new IllegalStateException("Cannot bind ReflectionInterceptor$$Lambda$0.dispatch", e);
        }

        Class<?> accessorCls = null;
        long methodOff = -1L;
        try
        {
            accessorCls = Class.forName("jdk.internal.reflect.NativeMethodAccessorImpl");
            for (Field field : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(accessorCls))
            {
                if ("method".equals(field.getName()))
                {
                    methodOff = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(field);
                    break;
                }
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ReflectionInterceptor.java:106", ignored); 
            accessorCls = null;
            methodOff = -1L;
        }
        NATIVE_METHOD_ACCESSOR_CLASS = accessorCls;
        NATIVE_ACCESSOR_METHOD_OFFSET = methodOff;
        Class<?> dmhCls = null;
        try
        {
            dmhCls = Class.forName("java.lang.invoke.DirectMethodHandle");
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ReflectionInterceptor.java:dmh", ignored);
        }
        DIRECT_MH_CLASS = dmhCls;
    }

    private ReflectionInterceptor$$Lambda$0()
    {}





    public static final CallSite bootstrap(MethodHandles.Lookup caller, String name, MethodType callType)
    {
        int argCount = callType.parameterCount() - 1;
        Class<?> retType = callType.returnType();
        MethodType expectedTargetType = callType.dropParameterTypes(0, 1);
        boolean exact = "invokeExact".equals(name);
        if (argCount == 0)
        {
            MethodHandle bound = MethodHandles.insertArguments(DISPATCH0_MH, 0, retType, expectedTargetType, exact);
            return new ConstantCallSite(bound.asType(callType));
        }
        if (argCount == 1)
        {
            MethodHandle bound = MethodHandles.insertArguments(DISPATCH1_MH, 0, retType, expectedTargetType, exact);
            return new ConstantCallSite(bound.asType(callType));
        }
        if (argCount == 2)
        {
            MethodHandle bound = MethodHandles.insertArguments(DISPATCH2_MH, 0, retType, expectedTargetType, exact);
            return new ConstantCallSite(bound.asType(callType));
        }
        if (argCount == 3)
        {
            MethodHandle bound = MethodHandles.insertArguments(DISPATCH3_MH, 0, retType, expectedTargetType, exact);
            return new ConstantCallSite(bound.asType(callType));
        }
        MethodHandle bound = MethodHandles.insertArguments(DISPATCH_MH, 0, retType, expectedTargetType, exact);
        MethodHandle adapted = bound.asCollector(1, Object[].class, argCount).asType(callType);
        return new ConstantCallSite(adapted);
    }

    private static final Object dispatch0(
            Class<?> retType, MethodType expectedType, boolean exact, MethodHandle target) throws Throwable
    {
        if (target == null) throw new NullPointerException("MethodHandle target is null");
        CachedHandle cached = revealCached(target);
        if (!cached.hasSpecialCheck
                && (!cached.isForeignOwner || !AllReturnClass$$Lambda$0.transcenActive)
                && cached.invoke0 != null)
        {
            return cached.invoke0.invokeExact();
        }
        return dispatch(retType, expectedType, exact, target, EMPTY_ARGS);
    }

    private static final Object dispatch1(
            Class<?> retType, MethodType expectedType, boolean exact, MethodHandle target, Object a0) throws Throwable
    {
        if (target == null) throw new NullPointerException("MethodHandle target is null");
        CachedHandle cached = revealCached(target);
        if (!cached.hasSpecialCheck
                && (!cached.isForeignOwner || !AllReturnClass$$Lambda$0.transcenActive)
                && cached.invoke1 != null)
        {
            return cached.invoke1.invokeExact(a0);
        }
        return dispatch(retType, expectedType, exact, target, new Object[]{ a0 });
    }

    private static final Object dispatch2(
            Class<?> retType, MethodType expectedType, boolean exact, MethodHandle target, Object a0, Object a1) throws Throwable
    {
        if (target == null) throw new NullPointerException("MethodHandle target is null");
        CachedHandle cached = revealCached(target);
        if (cached.invoke2 != null)
        {
            if (!cached.hasSpecialCheck)
            {
                if (!cached.isForeignOwner || !AllReturnClass$$Lambda$0.transcenActive)
                {
                    return cached.invoke2.invokeExact(a0, a1);
                }
            } else if (cached.unsafeKind == UNSAFE_REF_READ && cached.unsafeBoundReceiver)
            {
                if (a1 instanceof Number)
                {
                    Object uObj = cached.boundArgs.length > 0 ? cached.boundArgs[0] : null;
                    long off = ((Number) a1).longValue();
                    boolean isVol = !"getObject".equals(cached.name) && !"getReference".equals(cached.name);
                    return isVol
                            ? UnsafeInterceptor$$Lambda$0.callGetObjectVolatile(uObj, a0, off)
                            : UnsafeInterceptor$$Lambda$0.callGetObject(uObj, a0, off);
                }
                if (a0 != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(a0))
                {
                    return defaultReturnValue(retType);
                }
                Object res = cached.invoke2.invokeExact(a0, a1);
                return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(res) ? defaultReturnValue(retType) : res;
            }
        }
        return dispatch(retType, expectedType, exact, target, new Object[]{ a0, a1 });
    }

    private static final Object dispatch3(
            Class<?> retType, MethodType expectedType, boolean exact, MethodHandle target, Object a0, Object a1, Object a2) throws Throwable
    {
        if (target == null) throw new NullPointerException("MethodHandle target is null");
        CachedHandle cached = revealCached(target);
        if (cached.invoke3 != null)
        {
            if (!cached.hasSpecialCheck)
            {
                if (!cached.isForeignOwner || !AllReturnClass$$Lambda$0.transcenActive)
                {
                    return cached.invoke3.invokeExact(a0, a1, a2);
                }
            } else if (cached.unsafeKind == UNSAFE_REF_READ && !cached.unsafeBoundReceiver)
            {
                if (a2 instanceof Number)
                {
                    long off = ((Number) a2).longValue();
                    boolean isVol = !"getObject".equals(cached.name) && !"getReference".equals(cached.name);
                    return isVol
                            ? UnsafeInterceptor$$Lambda$0.callGetObjectVolatile(a0, a1, off)
                            : UnsafeInterceptor$$Lambda$0.callGetObject(a0, a1, off);
                }
                if (a1 != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(a1))
                {
                    return defaultReturnValue(retType);
                }
                Object res = cached.invoke3.invokeExact(a0, a1, a2);
                return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(res) ? defaultReturnValue(retType) : res;
            } else if ((cached.unsafeKind == UNSAFE_OBJ_WRITE || cached.unsafeKind == UNSAFE_PUT_INT)
                    && cached.unsafeBoundReceiver
                    && a1 instanceof Number)
            {
                long offset = ((Number) a1).longValue();
                if (a0 == null)
                {
                    if (!UnsafeInterceptor$$Lambda$0.checkNativeWrite(offset, 8L))
                    {
                        return defaultReturnValue(retType);
                    }
                } else
                {
                    if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(a0)
                            || TranscenHolderProtect$$Lambda$0.transcenProtected(a0))
                    {
                        return defaultReturnValue(retType);
                    }
                    if (cached.unsafeKind == UNSAFE_OBJ_WRITE
                            && a0.getClass().isArray()
                            && TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(a0, offset, a2))
                    {
                        return defaultReturnValue(retType);
                    }
                    if (cached.unsafeKind == UNSAFE_OBJ_WRITE
                            && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(a0, offset))
                    {
                        Object composed = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(a0, offset, a2);
                        return cached.invoke3.invokeExact(a0, a1, composed);
                    }
                    if (cached.unsafeKind == UNSAFE_PUT_INT && a2 instanceof Number)
                    {
                        if (!UnsafeInterceptor$$Lambda$0.checkPutIntTarget(a0, offset, ((Number) a2).intValue()))
                        {
                            return defaultReturnValue(retType);
                        }
                    } else if (!UnsafeInterceptor$$Lambda$0.checkWriteTarget(a0, offset))
                    {
                        return defaultReturnValue(retType);
                    }
                }
                return cached.invoke3.invokeExact(a0, a1, a2);
            }
        }
        return dispatch(retType, expectedType, exact, target, new Object[]{ a0, a1, a2 });
    }


    public static final Object invokeWithArguments(MethodHandle target, Object[] args) throws Throwable
    {
        if (target == null)
        {
            throw new NullPointerException("MethodHandle target is null");
        }
        Object[] effective = args == null ? EMPTY_ARGS : args;
        return dispatch(Object.class, target.type(), false, target, effective);
    }


    public static final Object invokeWithArgumentsList(MethodHandle target, List<?> args) throws Throwable
    {
        if (target == null)
        {
            throw new NullPointerException("MethodHandle target is null");
        }
        Object[] effective = args == null ? EMPTY_ARGS : args.toArray();
        return dispatch(Object.class, target.type(), false, target, effective);
    }





    public static final CallSite varHandleBootstrap(MethodHandles.Lookup caller, String name, MethodType callType)
    {
        int argCount = callType.parameterCount() - 1;
        Class<?> retType = callType.returnType();
        MethodHandle bound = MethodHandles.insertArguments(VARHANDLE_DISPATCH_MH, 0, retType, name);
        MethodHandle adapted = bound.asCollector(1, Object[].class, argCount).asType(callType);
        return new ConstantCallSite(adapted);
    }

    private record VarHandleLayout(long directTargetOff, long baseOff, long fieldOff, long receiverTypeOff) {}

    private static final ClassValue<VarHandleLayout> VH_LAYOUT = new ClassValue<>()
    {
        @Override
        protected final VarHandleLayout computeValue(Class<?> cls)
        {
            long dtOff = -1L;
            long bOff = -1L;
            long fOff = -1L;
            long rOff = -1L;
            for (Class<?> cur = cls; cur != null && cur != Object.class; cur = cur.getSuperclass())
            {
                for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(cur))
                {
                    if (java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                    String fn = f.getName();
                    try
                    {
                        if (dtOff < 0L && ("directTarget".equals(fn) || "target".equals(fn)) && VarHandle.class.isAssignableFrom(f.getType()))
                        {
                            dtOff = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } else if (bOff < 0L && "base".equals(fn) && !f.getType().isPrimitive())
                        {
                            bOff = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } else if (fOff < 0L && "fieldOffset".equals(fn) && f.getType() == long.class)
                        {
                            fOff = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } else if (rOff < 0L && "receiverType".equals(fn) && f.getType() == Class.class)
                        {
                            rOff = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        }
                    } catch (Throwable ignored)
                    {
                    }
                }
            }
            return new VarHandleLayout(dtOff, bOff, fOff, rOff);
        }
    };

    private static final boolean isVarHandleOwner(Class<?> cls)
    {
        if (cls == null) return false;
        if (VarHandle.class.isAssignableFrom(cls)) return true;
        String name = cls.getName();
        return name != null && name.startsWith("java.lang.invoke.VarHandle");
    }

    private static final boolean isBlockedOwnInvokeClass(Class<?> cls)
    {
        if (cls == null) return false;
        if (ForeignBytecodeShield$$Lambda$0.isProtectedClassForUnsafe(cls)) return true;
        return InterceptedWhitelist$$Lambda$0.isOwn(cls)
                && !Entity.class.isAssignableFrom(cls)
                && !net.minecraft.world.item.Item.class.isAssignableFrom(cls)
                && !net.minecraft.world.level.block.Block.class.isAssignableFrom(cls)
                && !net.minecraft.world.level.block.entity.BlockEntity.class.isAssignableFrom(cls);
    }

    private static final boolean isVarHandleWriteOp(String name)
    {
        return name != null && ("set".equals(name) || "setVolatile".equals(name) || "setOpaque".equals(name)
                || "setRelease".equals(name) || "compareAndSet".equals(name)
                || name.startsWith("compareAndExchange") || name.startsWith("weakCompareAndSet")
                || name.startsWith("getAndSet") || name.startsWith("getAndAdd")
                || name.startsWith("getAndBitwise"));
    }

    private static final boolean isVarHandleReadOp(String name)
    {
        return name != null && ("get".equals(name) || "getVolatile".equals(name)
                || "getAcquire".equals(name) || "getOpaque".equals(name));
    }

    private static final boolean isBlockedVarHandleRead(VarHandle vh, Object[] args)
    {
        if (vh == null) return false;
        VarHandle cur = vh;
        VarHandleLayout layout = VH_LAYOUT.get(cur.getClass());
        for (int hops = 0; hops < 8 && layout.directTargetOff >= 0L; hops++)
        {
            Object next = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.directTargetOff);
            if (!(next instanceof VarHandle) || next == cur) break;
            cur = (VarHandle) next;
            layout = VH_LAYOUT.get(cur.getClass());
        }
        if (layout.baseOff >= 0L)
        {
            Object staticBase = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.baseOff);
            if (TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(staticBase))
            {
                return true;
            }
            return false;
        }
        if (layout.receiverTypeOff >= 0L)
        {
            Object rt = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.receiverTypeOff);
            if (rt instanceof Class<?> && isBlockedOwnInvokeClass((Class<?>) rt))
            {
                return true;
            }
        }
        if (args != null && args.length >= 1 && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(args[0]))
        {
            return true;
        }
        return false;
    }








    private static final boolean isBlockedVarHandleWrite(VarHandle vh, Object[] args, boolean mutateComposable)
    {
        if (vh == null) return false;
        VarHandle cur = vh;
        VarHandleLayout layout = VH_LAYOUT.get(cur.getClass());
        for (int hops = 0; hops < 8 && layout.directTargetOff >= 0L; hops++)
        {
            Object next = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.directTargetOff);
            if (!(next instanceof VarHandle) || next == cur) break;
            cur = (VarHandle) next;
            layout = VH_LAYOUT.get(cur.getClass());
        }

        if (layout.baseOff >= 0L)
        {
            Object staticBase = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.baseOff);
            long off = layout.fieldOff >= 0L ? boot_DirectMemory$$Lambda$0.directGetObjLong(cur, layout.fieldOff) : 0L;
            if (staticBase != null && !UnsafeInterceptor$$Lambda$0.checkWriteTarget(staticBase, off, 8L))
            {
                return true;
            }
            return false;
        }

        if (layout.fieldOff >= 0L)
        {
            long off = boot_DirectMemory$$Lambda$0.directGetObjLong(cur, layout.fieldOff);
            if (layout.receiverTypeOff >= 0L)
            {
                Object rt = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.receiverTypeOff);
                if (rt instanceof Class<?> && InterceptedWhitelist$$Lambda$0.isOwn((Class<?>) rt))
                {
                    return true;
                }
            }
            if (args != null && args.length >= 1 && args[0] != null)
            {
                Object target = args[0];
                if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(target)
                        || TranscenHolderProtect$$Lambda$0.transcenProtected(target))
                {
                    return true;
                }
                if (TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(target, off))
                {
                    if (mutateComposable && args.length >= 2)
                    {
                        args[args.length - 1] = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(target, off, args[args.length - 1]);
                        return false;
                    }
                    return true;
                }
                if (!UnsafeInterceptor$$Lambda$0.checkWriteTarget(target, off, 8L))
                {
                    return true;
                }
            } else if (layout.receiverTypeOff >= 0L && boot_KlassptrAvatarClass$$Lambda$0.hasActiveAvatar())
            {


                Object rt = boot_DirectMemory$$Lambda$0.directGetReference(cur, layout.receiverTypeOff);
                if (rt instanceof Class<?>)
                {
                    Class<?> recvCls = (Class<?>) rt;
                    if (Entity.class.isAssignableFrom(recvCls)
                            || net.minecraft.world.level.Level.class.isAssignableFrom(recvCls)
                            || net.minecraft.world.level.entity.EntityLookup.class.isAssignableFrom(recvCls)
                            || net.minecraft.world.level.entity.EntitySectionStorage.class.isAssignableFrom(recvCls)
                            || net.minecraft.world.level.entity.PersistentEntitySectionManager.class.isAssignableFrom(recvCls)
                            || net.minecraft.world.level.entity.EntityTickList.class.isAssignableFrom(recvCls)
                            || net.minecraft.util.ClassInstanceMultiMap.class.isAssignableFrom(recvCls))
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        if (args != null && args.length >= 1 && args[0] != null)
        {
            if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(args[0])
                    || TranscenHolderProtect$$Lambda$0.transcenProtected(args[0]))
            {
                return true;
            }
            if (args[0].getClass().isArray() && args.length >= 2 && args[1] instanceof Number)
            {
                Object newVal = args.length >= 3 ? args[args.length - 1] : null;
                if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(args[0], ((Number) args[1]).intValue(), newVal))
                {
                    return true;
                }
            }
        }
        return false;
    }


    public static final MethodHandle varHandleToMethodHandle(VarHandle vh, VarHandle.AccessMode mode)
    {
        if (vh == null || mode == null)
        {
            return vh.toMethodHandle(mode);
        }
        MethodHandle mh = vh.toMethodHandle(mode);
        String opName = mode.methodName();
        if (!isVarHandleWriteOp(opName) && !isVarHandleReadOp(opName))
        {
            return mh;
        }
        try
        {
            MethodType origType = mh.type();
            int argCount = origType.parameterCount();
            MethodHandle bound = MethodHandles.insertArguments(VARHANDLE_DISPATCH_MH, 0, origType.returnType(), opName, vh);
            return bound.asCollector(0, Object[].class, argCount).asType(origType);
        } catch (Throwable ignored)
        {
            return mh;
        }
    }

    private static final Object dispatchVarHandle(
            Class<?> retType,
            String opName,
            VarHandle vh,
            Object[] args) throws Throwable
            {
        if (vh == null) throw new NullPointerException("VarHandle target is null");
        boolean isRead = isVarHandleReadOp(opName);
        if (isRead)
        {
            if (isBlockedVarHandleRead(vh, args))
            {
                return defaultReturnValue(retType);
            }
        } else if (isBlockedVarHandleWrite(vh, args, true))
        {
            return defaultReturnValue(retType);
        }
        VarHandle.AccessMode mode = VarHandle.AccessMode.valueFromMethodName(opName);
        MethodHandle invoker = MethodHandles.varHandleExactInvoker(mode, vh.accessModeType(mode));
        Object[] full = new Object[args.length + 1];
        full[0] = vh;
        System.arraycopy(args, 0, full, 1, args.length);
        Object res = invoker.asFixedArity().invokeWithArguments(full);
        if (isRead && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(res))
        {
            return defaultReturnValue(retType);
        }
        return res;
    }

    private static final boolean isProtectedFieldTarget(Field field, Object obj) {
        if (field != null && ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(field)) {
            return true;
        }
        if (field != null) {
            Class<?> dc = field.getDeclaringClass();
            String fn = field.getName();
            if ((dc == Field.class && ("modifiers".equals(fn) || "override".equals(fn)))
                    || (dc == java.lang.reflect.AccessibleObject.class && "override".equals(fn))
                    || (("sun.reflect.Reflection".equals(dc.getName()) || "jdk.internal.reflect.Reflection".equals(dc.getName()))
                            && ("fieldFilterMap".equals(fn) || "methodFilterMap".equals(fn)))) {
                return true;
            }
        }
        if (field != null && Modifier.isStatic(field.getModifiers())
                && InterceptedWhitelist$$Lambda$0.isOwn(field.getDeclaringClass())) {
            return true;
        }
        if (obj != null) {
            if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(obj)
                    || TranscenHolderProtect$$Lambda$0.transcenProtected(obj)
                    || TranscenHolderProtect$$Lambda$0.isProtectedStoreField(obj, field)
                    || TranscenHolderProtect$$Lambda$0.isProtectedContainerInternalWrite(obj)) {
                return true;
            }
        } else if (field != null && InterceptedWhitelist$$Lambda$0.isOwn(field.getDeclaringClass())) {
            return true;
        }
        return false;
    }

    public static final Object fieldGet(Field field, Object obj) throws IllegalAccessException
    {
        if (field == null)
        {
            throw new NullPointerException();
        }
        if (ForeignBytecodeShield$$Lambda$0.isProtectedFieldForUnsafe(field))
        {
            return null;
        }
        if (Modifier.isStatic(field.getModifiers()) && InterceptedWhitelist$$Lambda$0.isOwn(field.getDeclaringClass()))
        {
            return null;
        }
        if (obj != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(obj))
        {
            return null;
        }
        Object val = field.get(obj);
        return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(val) ? null : val;
    }

    public static final void fieldSet(Field field, Object obj, Object val) throws IllegalAccessException
    {
        if (obj != null
                && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(obj)
                && !TranscenHolderProtect$$Lambda$0.transcenProtected(obj)
                && TranscenHolderProtect$$Lambda$0.isComposableStoreField(obj, field)) {
            Object composed = TranscenHolderProtect$$Lambda$0.composeStoreFieldWrite(obj, field, val);
            field.set(obj, composed);
            return;
        }
        if (isProtectedFieldTarget(field, obj)) return;
        field.set(obj, val);
    }

    public static final void fieldSetBoolean(Field field, Object obj, boolean val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setBoolean(obj, val);
    }

    public static final void fieldSetByte(Field field, Object obj, byte val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setByte(obj, val);
    }

    public static final void fieldSetShort(Field field, Object obj, short val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setShort(obj, val);
    }

    public static final void fieldSetChar(Field field, Object obj, char val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setChar(obj, val);
    }

    public static final void fieldSetInt(Field field, Object obj, int val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setInt(obj, val);
    }

    public static final void fieldSetLong(Field field, Object obj, long val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setLong(obj, val);
    }

    public static final void fieldSetFloat(Field field, Object obj, float val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setFloat(obj, val);
    }

    public static final void fieldSetDouble(Field field, Object obj, double val) throws IllegalAccessException
    {
        if (isProtectedFieldTarget(field, obj)) return;
        field.setDouble(obj, val);
    }

    public static final void arraySet(Object array, int index, Object value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, value)) return;
        java.lang.reflect.Array.set(array, index, value);
    }

    public static final void arraySetBoolean(Object array, int index, boolean value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Boolean.valueOf(value))) return;
        java.lang.reflect.Array.setBoolean(array, index, value);
    }

    public static final void arraySetByte(Object array, int index, byte value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Byte.valueOf(value))) return;
        java.lang.reflect.Array.setByte(array, index, value);
    }

    public static final void arraySetShort(Object array, int index, short value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Short.valueOf(value))) return;
        java.lang.reflect.Array.setShort(array, index, value);
    }

    public static final void arraySetChar(Object array, int index, char value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Character.valueOf(value))) return;
        java.lang.reflect.Array.setChar(array, index, value);
    }

    public static final void arraySetInt(Object array, int index, int value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Integer.valueOf(value))) return;
        java.lang.reflect.Array.setInt(array, index, value);
    }

    public static final void arraySetLong(Object array, int index, long value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Long.valueOf(value))) return;
        java.lang.reflect.Array.setLong(array, index, value);
    }

    public static final void arraySetFloat(Object array, int index, float value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Float.valueOf(value))) return;
        java.lang.reflect.Array.setFloat(array, index, value);
    }

    public static final void arraySetDouble(Object array, int index, double value)
    {
        if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(array, index, Double.valueOf(value))) return;
        java.lang.reflect.Array.setDouble(array, index, value);
    }





    private static final MethodHandleInfo revealSafe(MethodHandle handle)
    {
        return revealDeep(handle, 0, null);
    }

    private static final MethodHandleInfo revealDeep(MethodHandle handle, int depth, List<Object> boundOut)
    {
        if (handle == null || depth > 5) return null;
        if (DIRECT_MH_CLASS == null || DIRECT_MH_CLASS.isInstance(handle))
        {
            try
            {
                return LOOKUP.revealDirect(handle);
            } catch (IllegalArgumentException ignored)
            {
            }
        }
        long[] offs = MH_REF_OFFSETS.get(handle.getClass());
        MethodHandleInfo found = null;
        for (long off : offs)
        {
            Object val = boot_DirectMemory$$Lambda$0.directGetReference(handle, off);
            if (val == null || val == handle) continue;
            if (val instanceof MethodHandle)
            {
                MethodHandle nested = (MethodHandle) val;
                MethodHandleInfo nestedInfo = revealDeep(nested, depth + 1, boundOut);
                if (nestedInfo != null && found == null)
                {
                    found = nestedInfo;
                }
            } else if (boundOut != null)
            {
                boundOut.add(val);
            }
        }
        return found;
    }

    private static final CachedHandle revealCached(MethodHandle target)
    {
        int slot = System.identityHashCode(target) & FAST_MH_MASK;
        CachedHandle fast = FAST_MH_CACHE[slot];
        if (fast != null && fast.target == target) return fast;
        CachedHandle cached = REVEALED_CACHE.get(target);
        if (cached != null)
        {
            FAST_MH_CACHE[slot] = cached;
            return cached;
        }
        List<Object> boundList = new ArrayList<>(4);
        MethodHandleInfo info = revealDeep(target, 0, boundList);
        Object[] boundArr = boundList.isEmpty() ? EMPTY_ARGS : boundList.toArray();
        Class<?> owner = info != null ? info.getDeclaringClass() : null;
        String name = info != null ? info.getName() : null;
        MethodType targetType = info != null ? info.getMethodType() : null;
        boolean foreignOwner = owner != null && InterceptedWhitelist$$Lambda$0.isForeign(owner);
        int paramCount = target.type().parameterCount();
        int unsafeKind = UNSAFE_NONE;
        boolean unsafeBoundReceiver = false;
        boolean special = false;
        if (info != null && !isOwnGuardTrampoline(owner, name))
        {
            int refKind = info.getReferenceKind();
            if (refKind == MethodHandleInfo.REF_putField || refKind == MethodHandleInfo.REF_putStatic
                    || refKind == MethodHandleInfo.REF_getField || refKind == MethodHandleInfo.REF_getStatic
                    || isBlockedOwnInvokeClass(owner))
            {
                special = true;
            } else if (isUnsafeClass(owner))
            {
                unsafeKind = classifyUnsafeMethod(name, targetType);
                unsafeBoundReceiver = targetType != null && paramCount == targetType.parameterCount();
                if (unsafeKind != UNSAFE_NONE)
                {
                    special = true;
                }
            } else if (isVarHandleOwner(owner) && (isVarHandleWriteOp(name) || isVarHandleReadOp(name)))
            {
                special = true;
            } else if (ENTITY_INTERCEPT_NAMES.contains(name)
                    || (owner == MethodHandles.Lookup.class && "defineHiddenClass".equals(name))
                    || (owner == Method.class && "invoke".equals(name))
                    || (owner == Field.class && (name.startsWith("set") || "get".equals(name)))
                    || (owner == Thread.class && "setPriority".equals(name))
                    || ((owner == Runtime.class || owner == System.class || "java.lang.Shutdown".equals(owner.getName()))
                            && ("exit".equals(name) || "halt".equals(name)))
                    || (java.lang.instrument.Instrumentation.class.isAssignableFrom(owner)
                            && ("retransformClasses".equals(name) || "redefineClasses".equals(name) || "getAllLoadedClasses".equals(name))))
            {
                special = true;
            }
        }
        MethodHandle invoke0 = null;
        MethodHandle invoke1 = null;
        MethodHandle invoke2 = null;
        MethodHandle invoke3 = null;
        MethodHandle arrayInvoker = null;
        try
        {
            MethodHandle fixed = target.isVarargsCollector() ? target.asFixedArity() : target;
            if (paramCount == 0) invoke0 = fixed.asType(INVOKE0_TYPE);
            else if (paramCount == 1) invoke1 = fixed.asType(INVOKE1_TYPE);
            else if (paramCount == 2) invoke2 = fixed.asType(INVOKE2_TYPE);
            else if (paramCount == 3) invoke3 = fixed.asType(INVOKE3_TYPE);
            arrayInvoker = fixed.asSpreader(Object[].class, paramCount).asType(ARRAY_INVOKER_TYPE);
        } catch (Throwable ignored)
        {
        }
        CachedHandle created = new CachedHandle(
                target, info, owner, name, targetType, boundArr,
                invoke0, invoke1, invoke2, invoke3, arrayInvoker,
                paramCount, unsafeKind, unsafeBoundReceiver, foreignOwner, special);
        CachedHandle existing = REVEALED_CACHE.putIfAbsent(target, created);
        CachedHandle chosen = existing != null ? existing : created;
        FAST_MH_CACHE[slot] = chosen;
        return chosen;
    }







    private static final boolean isOwnGuardTrampoline(Class<?> owner, String name)
    {
        if (owner == ReflectionInterceptor$$Lambda$0.class)
        {
            return "invokeGuardedGetter".equals(name)
                    || "invokeGuardedSetter".equals(name)
                    || "dispatchVarHandle".equals(name);
        }
        if (owner == UnsafeInterceptor$$Lambda$0.class)
        {
            return name != null && name.startsWith("call");
        }
        return false;
    }

    private static final int classifyUnsafeMethod(String name, MethodType targetType)
    {
        if (name == null) return UNSAFE_NONE;
        if ("getObject".equals(name) || "getReference".equals(name)
                || "getObjectVolatile".equals(name) || "getReferenceVolatile".equals(name)
                || "getObjectAcquire".equals(name) || "getReferenceAcquire".equals(name)
                || "getObjectOpaque".equals(name) || "getReferenceOpaque".equals(name))
        {
            if (targetType != null && targetType.parameterCount() == 2
                    && targetType.parameterType(0) == Object.class
                    && targetType.parameterType(1) == long.class)
            {
                return UNSAFE_REF_READ;
            }
            return UNSAFE_OTHER;
        }
        if (name.startsWith("put") || name.startsWith("compareAnd") || name.startsWith("weakCompareAnd")
                || name.startsWith("getAndSet") || name.startsWith("getAndAdd") || name.startsWith("getAndBitwise")
                || "setMemory".equals(name) || "copyMemory".equals(name) || "copySwapMemory".equals(name))
        {
            if (targetType != null && targetType.parameterCount() == 3
                    && targetType.parameterType(0) == Object.class
                    && targetType.parameterType(1) == long.class
                    && !"setMemory".equals(name) && !"copyMemory".equals(name) && !"copySwapMemory".equals(name)
                    && !name.startsWith("compareAnd") && !name.startsWith("weakCompareAnd")
                    && !name.startsWith("getAndAdd") && !name.startsWith("getAndBitwise"))
            {
                if ("putInt".equals(name) || "putIntVolatile".equals(name) || "putOrderedInt".equals(name)
                        || "putIntOpaque".equals(name) || "putIntRelease".equals(name) || "putIntUnaligned".equals(name))
                {
                    return UNSAFE_PUT_INT;
                }
                return UNSAFE_OBJ_WRITE;
            }
            return UNSAFE_OTHER;
        }
        return UNSAFE_NONE;
    }

    private static final boolean isUnsafeClass(Class<?> cls)
    {
        if (cls == null) return false;
        if (cls == Unsafe.class) return true;
        String name = cls.getName();
        return "sun.misc.Unsafe".equals(name) || "jdk.internal.misc.Unsafe".equals(name);
    }

    private static final MethodHandle resolveSafeUnsafeHandle(String name, MethodType origType)
    {
        if (name == null || origType == null || origType.parameterCount() < 2) return null;
        String desc = origType.dropParameterTypes(0, 1).toMethodDescriptorString();
        String targetMethod = null;
        switch (desc)
        {
            case "(Ljava/lang/Object;J)Ljava/lang/Object;":
                if ("getObject".equals(name) || "getReference".equals(name)) targetMethod = "callGetObject";
                else if ("getObjectVolatile".equals(name) || "getReferenceVolatile".equals(name)
                        || "getObjectAcquire".equals(name) || "getReferenceAcquire".equals(name)
                        || "getObjectOpaque".equals(name) || "getReferenceOpaque".equals(name)) targetMethod = "callGetObjectVolatile";
                break;
            case "(Ljava/lang/Object;JZ)V":
                if ("putBoolean".equals(name)) targetMethod = "callPutBoolean";
                else if ("putBooleanVolatile".equals(name) || "putBooleanOpaque".equals(name) || "putBooleanRelease".equals(name)) targetMethod = "callPutBooleanVolatile";
                break;
            case "(Ljava/lang/Object;JB)V":
                if ("putByte".equals(name)) targetMethod = "callPutByte";
                else if ("putByteVolatile".equals(name) || "putByteOpaque".equals(name) || "putByteRelease".equals(name)) targetMethod = "callPutByteVolatile";
                break;
            case "(Ljava/lang/Object;JS)V":
                if ("putShort".equals(name)) targetMethod = "callPutShort";
                else if ("putShortUnaligned".equals(name)) targetMethod = "callPutShortUnaligned";
                else if ("putShortVolatile".equals(name) || "putShortOpaque".equals(name) || "putShortRelease".equals(name)) targetMethod = "callPutShortVolatile";
                break;
            case "(Ljava/lang/Object;JSZ)V":
                if ("putShortUnaligned".equals(name)) targetMethod = "callPutShortUnalignedBE";
                break;
            case "(Ljava/lang/Object;JC)V":
                if ("putChar".equals(name)) targetMethod = "callPutChar";
                else if ("putCharUnaligned".equals(name)) targetMethod = "callPutCharUnaligned";
                else if ("putCharVolatile".equals(name) || "putCharOpaque".equals(name) || "putCharRelease".equals(name)) targetMethod = "callPutCharVolatile";
                break;
            case "(Ljava/lang/Object;JCZ)V":
                if ("putCharUnaligned".equals(name)) targetMethod = "callPutCharUnalignedBE";
                break;
            case "(Ljava/lang/Object;JI)V":
                if ("putInt".equals(name)) targetMethod = "callPutInt";
                else if ("putIntUnaligned".equals(name)) targetMethod = "callPutIntUnaligned";
                else if ("putOrderedInt".equals(name)) targetMethod = "callPutOrderedInt";
                else if ("putIntVolatile".equals(name) || "putIntOpaque".equals(name) || "putIntRelease".equals(name)) targetMethod = "callPutIntVolatile";
                break;
            case "(Ljava/lang/Object;JIZ)V":
                if ("putIntUnaligned".equals(name)) targetMethod = "callPutIntUnalignedBE";
                break;
            case "(Ljava/lang/Object;JJ)V":
                if ("putLong".equals(name)) targetMethod = "callPutLong";
                else if ("putLongUnaligned".equals(name)) targetMethod = "callPutLongUnaligned";
                else if ("putOrderedLong".equals(name)) targetMethod = "callPutOrderedLong";
                else if ("putLongVolatile".equals(name) || "putLongOpaque".equals(name) || "putLongRelease".equals(name)) targetMethod = "callPutLongVolatile";
                break;
            case "(Ljava/lang/Object;JJZ)V":
                if ("putLongUnaligned".equals(name)) targetMethod = "callPutLongUnalignedBE";
                break;
            case "(Ljava/lang/Object;JF)V":
                if ("putFloat".equals(name)) targetMethod = "callPutFloat";
                else if ("putFloatVolatile".equals(name) || "putFloatOpaque".equals(name) || "putFloatRelease".equals(name)) targetMethod = "callPutFloatVolatile";
                break;
            case "(Ljava/lang/Object;JD)V":
                if ("putDouble".equals(name)) targetMethod = "callPutDouble";
                else if ("putDoubleVolatile".equals(name) || "putDoubleOpaque".equals(name) || "putDoubleRelease".equals(name)) targetMethod = "callPutDoubleVolatile";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;)V":
                if ("putObject".equals(name) || "putReference".equals(name)) targetMethod = "callPutObject";
                else if ("putOrderedObject".equals(name)) targetMethod = "callPutOrderedObject";
                else if ("putObjectVolatile".equals(name) || "putReferenceVolatile".equals(name)
                        || "putObjectRelease".equals(name) || "putReferenceRelease".equals(name)
                        || "putObjectOpaque".equals(name) || "putReferenceOpaque".equals(name)) targetMethod = "callPutObjectVolatile";
                break;
            case "(Ljava/lang/Object;JZZ)Z":
                if (name.startsWith("compareAndSetBoolean") || name.startsWith("weakCompareAndSetBoolean")) targetMethod = "callCompareAndSetBoolean";
                else if (name.startsWith("compareAndExchangeBoolean")) targetMethod = "callCompareAndExchangeBoolean";
                break;
            case "(Ljava/lang/Object;JBB)Z":
                if (name.startsWith("compareAndSetByte") || name.startsWith("weakCompareAndSetByte")) targetMethod = "callCompareAndSetByte";
                break;
            case "(Ljava/lang/Object;JBB)B":
                if (name.startsWith("compareAndExchangeByte")) targetMethod = "callCompareAndExchangeByte";
                break;
            case "(Ljava/lang/Object;JSS)Z":
                if (name.startsWith("compareAndSetShort") || name.startsWith("weakCompareAndSetShort")) targetMethod = "callCompareAndSetShort";
                break;
            case "(Ljava/lang/Object;JSS)S":
                if (name.startsWith("compareAndExchangeShort")) targetMethod = "callCompareAndExchangeShort";
                break;
            case "(Ljava/lang/Object;JCC)Z":
                if (name.startsWith("compareAndSetChar") || name.startsWith("weakCompareAndSetChar")) targetMethod = "callCompareAndSetChar";
                break;
            case "(Ljava/lang/Object;JCC)C":
                if (name.startsWith("compareAndExchangeChar")) targetMethod = "callCompareAndExchangeChar";
                break;
            case "(Ljava/lang/Object;JII)Z":
                if ("compareAndSwapInt".equals(name) || "compareAndSetInt".equals(name) || name.startsWith("weakCompareAndSetInt")) targetMethod = "callCompareAndSwapInt";
                break;
            case "(Ljava/lang/Object;JII)I":
                if (name.startsWith("compareAndExchangeInt")) targetMethod = "callCompareAndExchangeInt";
                break;
            case "(Ljava/lang/Object;JJJ)Z":
                if ("compareAndSwapLong".equals(name) || "compareAndSetLong".equals(name) || name.startsWith("weakCompareAndSetLong")) targetMethod = "callCompareAndSwapLong";
                break;
            case "(Ljava/lang/Object;JJJ)J":
                if (name.startsWith("compareAndExchangeLong")) targetMethod = "callCompareAndExchangeLong";
                break;
            case "(Ljava/lang/Object;JFF)Z":
                if (name.startsWith("compareAndSetFloat") || name.startsWith("weakCompareAndSetFloat")) targetMethod = "callCompareAndSetFloat";
                break;
            case "(Ljava/lang/Object;JFF)F":
                if (name.startsWith("compareAndExchangeFloat")) targetMethod = "callCompareAndExchangeFloat";
                break;
            case "(Ljava/lang/Object;JDD)Z":
                if (name.startsWith("compareAndSetDouble") || name.startsWith("weakCompareAndSetDouble")) targetMethod = "callCompareAndSetDouble";
                break;
            case "(Ljava/lang/Object;JDD)D":
                if (name.startsWith("compareAndExchangeDouble")) targetMethod = "callCompareAndExchangeDouble";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;Ljava/lang/Object;)Z":
                if ("compareAndSwapObject".equals(name) || "compareAndSetObject".equals(name) || "compareAndSetReference".equals(name)
                        || name.startsWith("weakCompareAndSetReference") || name.startsWith("weakCompareAndSetObject")) targetMethod = "callCompareAndSwapObject";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;":
                if (name.startsWith("compareAndExchangeReference") || name.startsWith("compareAndExchangeObject")) targetMethod = "callCompareAndExchangeObject";
                break;
            case "(Ljava/lang/Object;JZ)Z":
                if (name.startsWith("getAndSetBoolean")) targetMethod = "callGetAndSetBoolean";
                break;
            case "(Ljava/lang/Object;JB)B":
                if (name.startsWith("getAndSetByte")) targetMethod = "callGetAndSetByte";
                else if (name.startsWith("getAndAddByte")) targetMethod = "callGetAndAddByte";
                else if (name.startsWith("getAndBitwiseOrByte")) targetMethod = "callGetAndBitwiseOrByte";
                else if (name.startsWith("getAndBitwiseAndByte")) targetMethod = "callGetAndBitwiseAndByte";
                else if (name.startsWith("getAndBitwiseXorByte")) targetMethod = "callGetAndBitwiseXorByte";
                break;
            case "(Ljava/lang/Object;JS)S":
                if (name.startsWith("getAndSetShort")) targetMethod = "callGetAndSetShort";
                else if (name.startsWith("getAndAddShort")) targetMethod = "callGetAndAddShort";
                else if (name.startsWith("getAndBitwiseOrShort")) targetMethod = "callGetAndBitwiseOrShort";
                else if (name.startsWith("getAndBitwiseAndShort")) targetMethod = "callGetAndBitwiseAndShort";
                else if (name.startsWith("getAndBitwiseXorShort")) targetMethod = "callGetAndBitwiseXorShort";
                break;
            case "(Ljava/lang/Object;JC)C":
                if (name.startsWith("getAndSetChar")) targetMethod = "callGetAndSetChar";
                break;
            case "(Ljava/lang/Object;JI)I":
                if (name.startsWith("getAndSetInt")) targetMethod = "callGetAndSetInt";
                else if (name.startsWith("getAndAddInt")) targetMethod = "callGetAndAddInt";
                else if (name.startsWith("getAndBitwiseOrInt")) targetMethod = "callGetAndBitwiseOrInt";
                else if (name.startsWith("getAndBitwiseAndInt")) targetMethod = "callGetAndBitwiseAndInt";
                else if (name.startsWith("getAndBitwiseXorInt")) targetMethod = "callGetAndBitwiseXorInt";
                break;
            case "(Ljava/lang/Object;JJ)J":
                if (name.startsWith("getAndSetLong")) targetMethod = "callGetAndSetLong";
                else if (name.startsWith("getAndAddLong")) targetMethod = "callGetAndAddLong";
                else if (name.startsWith("getAndBitwiseOrLong")) targetMethod = "callGetAndBitwiseOrLong";
                else if (name.startsWith("getAndBitwiseAndLong")) targetMethod = "callGetAndBitwiseAndLong";
                else if (name.startsWith("getAndBitwiseXorLong")) targetMethod = "callGetAndBitwiseXorLong";
                break;
            case "(Ljava/lang/Object;JF)F":
                if (name.startsWith("getAndSetFloat")) targetMethod = "callGetAndSetFloat";
                break;
            case "(Ljava/lang/Object;JD)D":
                if (name.startsWith("getAndSetDouble")) targetMethod = "callGetAndSetDouble";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;)Ljava/lang/Object;":
                if (name.startsWith("getAndSetObject") || name.startsWith("getAndSetReference")) targetMethod = "callGetAndSetObject";
                break;
            case "(Ljava/lang/Object;JJB)V":
                if ("setMemory".equals(name)) targetMethod = "callSetMemoryObj";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;JJ)V":
                if ("copyMemory".equals(name)) targetMethod = "callCopyMemoryObj";
                break;
            case "(Ljava/lang/Object;JLjava/lang/Object;JJJ)V":
                if ("copySwapMemory".equals(name)) targetMethod = "callCopySwapMemory";
                break;
            case "(JB)V":
                if ("putByte".equals(name)) targetMethod = "callPutByteAddr";
                break;
            case "(JS)V":
                if ("putShort".equals(name)) targetMethod = "callPutShortAddr";
                break;
            case "(JC)V":
                if ("putChar".equals(name)) targetMethod = "callPutCharAddr";
                break;
            case "(JI)V":
                if ("putInt".equals(name)) targetMethod = "callPutIntAddr";
                break;
            case "(JJ)V":
                if ("putLong".equals(name)) targetMethod = "callPutLongAddr";
                else if ("putAddress".equals(name)) targetMethod = "callPutAddress";
                break;
            case "(JF)V":
                if ("putFloat".equals(name)) targetMethod = "callPutFloatAddr";
                break;
            case "(JD)V":
                if ("putDouble".equals(name)) targetMethod = "callPutDoubleAddr";
                break;
            case "(JJB)V":
                if ("setMemory".equals(name)) targetMethod = "callSetMemoryAddr";
                break;
            case "(JJJ)V":
                if ("copyMemory".equals(name)) targetMethod = "callCopyMemoryAddr";
                break;
            default:
                return null;
        }
        if (targetMethod == null) return null;
        try
        {
            MethodType safeType = origType.changeParameterType(0, Object.class);
            MethodHandle safeMh = LOOKUP.findStatic(UnsafeInterceptor$$Lambda$0.class, targetMethod, safeType);
            return safeMh.asType(origType);
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ReflectionInterceptor.java:408", ignored); 
            return null;
        }
    }

    public static final MethodHandle lookupFindStatic(
            MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type)
            throws NoSuchMethodException, IllegalAccessException
    {
        MethodHandle mh = lookup.findStatic(refc, name, type);
        if (isBlockedOwnInvokeClass(refc))
        {
            return MethodHandles.empty(mh.type());
        }
        return mh;
    }

    public static final MethodHandle lookupFindVirtual(
            MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type)
            throws NoSuchMethodException, IllegalAccessException
    {
        MethodHandle mh = lookup.findVirtual(refc, name, type);
        if (isBlockedOwnInvokeClass(refc))
        {
            return MethodHandles.empty(mh.type());
        }
        if (isUnsafeClass(refc))
        {
            MethodHandle wrapped = resolveSafeUnsafeHandle(name, mh.type());
            if (wrapped != null) return wrapped;
        }
        return mh;
    }

    public static final MethodHandle lookupFindSpecial(
            MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type, Class<?> specialCaller)
            throws NoSuchMethodException, IllegalAccessException
    {
        MethodHandle mh = lookup.findSpecial(refc, name, type, specialCaller);
        if (isBlockedOwnInvokeClass(refc))
        {
            return MethodHandles.empty(mh.type());
        }
        if (isUnsafeClass(refc))
        {
            MethodHandle wrapped = resolveSafeUnsafeHandle(name, mh.type());
            if (wrapped != null) return wrapped;
        }
        return mh;
    }

    private static final MethodHandle GUARDED_SETTER_MH = resolveGuardedSetterMh();
    private static final MethodHandle GUARDED_GETTER_MH = resolveGuardedGetterMh();

    private static final MethodHandle resolveGuardedGetterMh()
    {
        try
        {
            return LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "invokeGuardedGetter",
                    MethodType.methodType(Object.class, MethodHandle.class, Object.class));
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final Object invokeGuardedGetter(MethodHandle delegate, Object target) throws Throwable
    {
        if (target != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(target))
        {
            return null;
        }
        Object val = delegate.invokeExact(target);
        return TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(val) ? null : val;
    }

    private static final MethodHandle wrapInstanceGetterHandle(MethodHandle mh, Class<?> owner, boolean isRef)
    {
        if (isBlockedOwnInvokeClass(owner))
        {
            return MethodHandles.empty(mh.type());
        }
        if (!isRef)
        {
            return mh;
        }
        MethodHandle guard = GUARDED_GETTER_MH;
        if (guard == null || mh.type().parameterCount() != 1)
        {
            return mh;
        }
        try
        {
            MethodHandle erased = mh.asType(MethodType.methodType(Object.class, Object.class));
            MethodHandle bound = MethodHandles.insertArguments(guard, 0, erased);
            return bound.asType(mh.type());
        } catch (Throwable ignored)
        {
            return mh;
        }
    }

    public static final MethodHandle lookupFindStaticGetter(
            MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException
    {
        MethodHandle mh = lookup.findStaticGetter(refc, name, type);
        if (refc != null && InterceptedWhitelist$$Lambda$0.isOwn(refc))
        {
            return MethodHandles.empty(mh.type());
        }
        return mh;
    }

    public static final MethodHandle lookupFindGetter(
            MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException
    {
        MethodHandle mh = lookup.findGetter(refc, name, type);
        return wrapInstanceGetterHandle(mh, refc, type != null && !type.isPrimitive());
    }

    public static final MethodHandle lookupUnreflectGetter(
            MethodHandles.Lookup lookup, Field field)
            throws IllegalAccessException
    {
        MethodHandle mh = lookup.unreflectGetter(field);
        if (field == null) return mh;
        Class<?> decl = field.getDeclaringClass();
        if (java.lang.reflect.Modifier.isStatic(field.getModifiers()))
        {
            return InterceptedWhitelist$$Lambda$0.isOwn(decl) ? MethodHandles.empty(mh.type()) : mh;
        }
        return wrapInstanceGetterHandle(mh, decl, !field.getType().isPrimitive());
    }

    private static final MethodHandle resolveGuardedSetterMh()
    {
        try
        {
            return LOOKUP.findStatic(
                    ReflectionInterceptor$$Lambda$0.class,
                    "invokeGuardedSetter",
                    MethodType.methodType(void.class, MethodHandle.class, long.class, boolean.class, Object.class, Object.class));
        } catch (Throwable ignored)
        {
            return null;
        }
    }

    private static final void invokeGuardedSetter(
            MethodHandle delegate, long fieldOffset, boolean isRef, Object target, Object val) throws Throwable
    {
        if (target != null)
        {
            if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(target)
                    || TranscenHolderProtect$$Lambda$0.transcenProtected(target))
            {
                return;
            }
            if (fieldOffset >= 0L)
            {
                if (isRef && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(target, fieldOffset))
                {
                    Object composed = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(target, fieldOffset, val);
                    delegate.invokeExact(target, composed);
                    return;
                }
                if (!UnsafeInterceptor$$Lambda$0.checkWriteTarget(target, fieldOffset, 8L))
                {
                    return;
                }
            }
        }
        delegate.invokeExact(target, val);
    }

    private static final long resolveInstanceFieldOffset(Class<?> owner, String fieldName)
    {
        if (owner == null || fieldName == null) return -1L;
        for (Class<?> cur = owner; cur != null && cur != Object.class; cur = cur.getSuperclass())
        {
            for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(cur))
            {
                if (!java.lang.reflect.Modifier.isStatic(f.getModifiers()) && fieldName.equals(f.getName()))
                {
                    try { return boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f); } catch (Throwable ignored) {}
                }
            }
        }
        return -1L;
    }

    private static final MethodHandle wrapInstanceSetterHandle(MethodHandle mh, Class<?> owner, long fieldOffset, boolean isRef)
    {
        if (owner != null && InterceptedWhitelist$$Lambda$0.isOwn(owner))
        {
            return MethodHandles.empty(mh.type());
        }
        MethodHandle guard = GUARDED_SETTER_MH;
        if (guard == null || mh.type().parameterCount() != 2)
        {
            return mh;
        }
        try
        {
            MethodHandle erased = mh.asType(MethodType.methodType(void.class, Object.class, Object.class));
            MethodHandle bound = MethodHandles.insertArguments(guard, 0, erased, fieldOffset, isRef);
            return bound.asType(mh.type());
        } catch (Throwable ignored)
        {
            return mh;
        }
    }

    public static final MethodHandle lookupFindStaticSetter(
            MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException
    {
        MethodHandle mh = lookup.findStaticSetter(refc, name, type);
        if (refc != null && InterceptedWhitelist$$Lambda$0.isOwn(refc))
        {
            return MethodHandles.empty(mh.type());
        }
        return mh;
    }

    public static final MethodHandle lookupFindSetter(
            MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException
    {
        MethodHandle mh = lookup.findSetter(refc, name, type);
        long off = resolveInstanceFieldOffset(refc, name);
        return wrapInstanceSetterHandle(mh, refc, off, type != null && !type.isPrimitive());
    }

    public static final MethodHandle lookupUnreflectSetter(
            MethodHandles.Lookup lookup, Field field)
            throws IllegalAccessException
    {
        MethodHandle mh = lookup.unreflectSetter(field);
        if (field == null) return mh;
        Class<?> decl = field.getDeclaringClass();
        if (java.lang.reflect.Modifier.isStatic(field.getModifiers()))
        {
            return InterceptedWhitelist$$Lambda$0.isOwn(decl) ? MethodHandles.empty(mh.type()) : mh;
        }
        long off = -1L;
        try { off = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(field); } catch (Throwable ignored) {}
        return wrapInstanceSetterHandle(mh, decl, off, !field.getType().isPrimitive());
    }

    public static final MethodHandle lookupUnreflect(
            MethodHandles.Lookup lookup, Method method)
            throws IllegalAccessException
    {
        MethodHandle mh = lookup.unreflect(method);
        if (method != null && isBlockedOwnInvokeClass(method.getDeclaringClass()))
        {
            return MethodHandles.empty(mh.type());
        }
        if (method != null && isUnsafeClass(method.getDeclaringClass()))
        {
            MethodHandle wrapped = resolveSafeUnsafeHandle(method.getName(), mh.type());
            if (wrapped != null) return wrapped;
        }
        return mh;
    }

    private static final boolean isBlockedUnsafeHeaderRead(String name, Object[] args, int firstParamIndex)
    {
        if (!("getObject".equals(name) || "getReference".equals(name)
                || "getObjectVolatile".equals(name) || "getReferenceVolatile".equals(name)
                || "getObjectAcquire".equals(name) || "getReferenceAcquire".equals(name)
                || "getObjectOpaque".equals(name) || "getReferenceOpaque".equals(name)))
        {
            return false;
        }
        if (args.length < firstParamIndex + 2) return false;
        Object targetObj = args[firstParamIndex];
        Object offsetObj = args[firstParamIndex + 1];
        return targetObj != null && ((offsetObj instanceof Number && ((Number) offsetObj).longValue() < 12L)
                || TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(targetObj));
    }

    private static final boolean checkMethodHandle(MethodHandle handle)
    {
        if (handle == null) return false;
        MethodHandleInfo info = revealSafe(handle);
        if (info == null) return false;
        Class<?> declaring = info.getDeclaringClass();
        if (isUnsafeClass(declaring))
        {
            String name = info.getName();
            return name.startsWith("put") || name.startsWith("compareAnd") || name.startsWith("getAndSet");
        }
        return declaring == MethodHandle.class || declaring == Method.class || declaring == Field.class;
    }

    private static final Object dispatch(
            Class<?> retType,
            MethodType expectedType,
            boolean exact,
            MethodHandle target,
            Object[] args) throws Throwable
            {
        if (target == null)
        {
            throw new NullPointerException("MethodHandle target is null");
        }
        CachedHandle cached = revealCached(target);
        if (cached.info != null)
        {
            if (cached.hasSpecialCheck)
            {
                Class<?> owner = cached.owner;
                String name = cached.name;
                MethodType targetType = cached.targetType;
                Object[] combined = cached.boundArgs.length == 0 ? args : combineArgsArray(cached.boundArgs, args);


                if (isBlockedOwnInvokeClass(owner) && !isOwnGuardTrampoline(owner, name))
                {
                    return defaultReturnValue(retType);
                }


                if (combined.length >= 1 && combined[0] instanceof Entity)
                {
                    if (combined[0] instanceof LivingEntity && LivingEntity.class.isAssignableFrom(owner) && targetType.parameterCount() == 0)
                    {
                        if (targetType.returnType() == float.class && ("getHealth".equals(name) || "m_21223_".equals(name)))
                        {
                            return EngenderHooks$$Lambda$0.custom_getHealth(combined[0]);
                        }
                        if (targetType.returnType() == boolean.class && ("isDeadOrDying".equals(name) || "m_21224_".equals(name)))
                        {
                            return EngenderHooks$$Lambda$0.custom_isDeadOrDying(combined[0]);
                        }
                        if (targetType.returnType() == boolean.class && ("isAlive".equals(name) || "m_6084_".equals(name)))
                        {
                            return EngenderHooks$$Lambda$0.custom_isAlive(combined[0]);
                        }
                    }
                    if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(combined[0]) || TranscenHolderProtect$$Lambda$0.transcenProtected(combined[0]))
                    {
                        if ("remove".equals(name) || "m_142687_".equals(name)
                                || "setRemoved".equals(name) || "m_142467_".equals(name)
                                || "discard".equals(name) || "m_146870_".equals(name)
                                || "kill".equals(name) || "m_6074_".equals(name)
                                || "die".equals(name) || "m_6667_".equals(name)
                                || "setHealth".equals(name) || "m_21153_".equals(name))
                                {
                            return defaultReturnValue(retType);
                        }
                        if ("isRemoved".equals(name) || "m_213877_".equals(name)) return Boolean.FALSE;
                        if ("getRemovalReason".equals(name) || "m_146911_".equals(name)) return null;
                    }
                }


                if (isUnsafeClass(owner))
                {
                    if (cached.unsafeKind == UNSAFE_REF_READ
                            && combined.length >= 3
                            && combined[2] instanceof Number)
                    {
                        long off = ((Number) combined[2]).longValue();
                        boolean isVol = !"getObject".equals(name) && !"getReference".equals(name);
                        return isVol
                                ? UnsafeInterceptor$$Lambda$0.callGetObjectVolatile(combined[0], combined[1], off)
                                : UnsafeInterceptor$$Lambda$0.callGetObject(combined[0], combined[1], off);
                    }
                    if (isBlockedUnsafeCall(name, combined, 1) || isBlockedUnsafeCall(name, args, 0)
                            || isBlockedUnsafeHeaderRead(name, combined, 1) || isBlockedUnsafeHeaderRead(name, args, 0))
                    {
                        return defaultReturnValue(retType);
                    }
                }


                if (isVarHandleOwner(owner) && combined.length >= 1 && combined[0] instanceof VarHandle)
                {
                    if (isVarHandleWriteOp(name))
                    {
                        Object[] vhArgs = new Object[combined.length - 1];
                        System.arraycopy(combined, 1, vhArgs, 0, vhArgs.length);
                        if (isBlockedVarHandleWrite((VarHandle) combined[0], vhArgs, false))
                        {
                            return defaultReturnValue(retType);
                        }
                    } else if (isVarHandleReadOp(name))
                    {
                        Object[] vhArgs = new Object[combined.length - 1];
                        System.arraycopy(combined, 1, vhArgs, 0, vhArgs.length);
                        if (isBlockedVarHandleRead((VarHandle) combined[0], vhArgs))
                        {
                            return defaultReturnValue(retType);
                        }
                    }
                }


                int refKind = cached.info.getReferenceKind();
                if (refKind == MethodHandleInfo.REF_putStatic || refKind == MethodHandleInfo.REF_getStatic)
                {
                    if (InterceptedWhitelist$$Lambda$0.isOwn(owner))
                    {
                        return defaultReturnValue(retType);
                    }
                } else if (refKind == MethodHandleInfo.REF_getField)
                {
                    if (isBlockedOwnInvokeClass(owner))
                    {
                        return defaultReturnValue(retType);
                    }
                    if (combined.length >= 1 && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(combined[0]))
                    {
                        return defaultReturnValue(retType);
                    }
                } else if (refKind == MethodHandleInfo.REF_putField)
                {
                    if (InterceptedWhitelist$$Lambda$0.isOwn(owner))
                    {
                        return defaultReturnValue(retType);
                    }
                    if (combined.length >= 1 && combined[0] != null)
                    {
                        Object fieldTarget = combined[0];
                        if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(fieldTarget)
                                || TranscenHolderProtect$$Lambda$0.transcenProtected(fieldTarget))
                        {
                            return defaultReturnValue(retType);
                        }
                        long fOff = resolveInstanceFieldOffset(owner, name);
                        if (fOff >= 0L && !UnsafeInterceptor$$Lambda$0.checkWriteTarget(fieldTarget, fOff, 8L))
                        {
                            return defaultReturnValue(retType);
                        }
                    }
                }


                if (owner == MethodHandles.Lookup.class && combined.length >= 1 && combined[0] instanceof MethodHandles.Lookup)
                {
                    ForeignBytecodeShield$$Lambda$0.ensureNotTrustedLookup((MethodHandles.Lookup) combined[0]);
                    if ("defineHiddenClass".equals(name)
                            && combined.length >= 4
                            && combined[1] instanceof byte[]
                            && combined[2] instanceof Boolean
                            && combined[3] instanceof Object[])
                    {
                        byte[] bytes = (byte[]) combined[1];
                        Boolean nestmate = (Boolean) combined[2];
                        Object[] options = (Object[]) combined[3];
                        return EngenderHooks$$Lambda$0.defineHiddenLookupIntercepted(combined[0], bytes, nestmate, options);
                    }
                    if ("defineHiddenClassWithClassData".equals(name)
                            && combined.length >= 5
                            && combined[1] instanceof byte[]
                            && combined[3] instanceof Boolean
                            && combined[4] instanceof MethodHandles.Lookup.ClassOption[])
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardLookupDefineHiddenWithData(
                                (MethodHandles.Lookup) combined[0], (byte[]) combined[1],
                                combined[2], (Boolean) combined[3],
                                (MethodHandles.Lookup.ClassOption[]) combined[4]);
                    }
                    if ("defineClass".equals(name)
                            && combined.length >= 2
                            && combined[1] instanceof byte[])
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardLookupDefineClass((MethodHandles.Lookup) combined[0], (byte[]) combined[1]);
                    }
                    if ("in".equals(name) && combined.length >= 2 && combined[1] instanceof Class<?>)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardLookupIn((MethodHandles.Lookup) combined[0], (Class<?>) combined[1]);
                    }
                    if (("findVirtual".equals(name) || "findStatic".equals(name) || "findSpecial".equals(name)
                            || "findGetter".equals(name) || "findSetter".equals(name)
                            || "findStaticGetter".equals(name) || "findStaticSetter".equals(name)
                            || "findVarHandle".equals(name) || "findStaticVarHandle".equals(name))
                            && combined.length >= 3 && combined[1] instanceof Class<?> && combined[2] instanceof String)
                    {
                        ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget((Class<?>) combined[1], (String) combined[2]);
                    }
                    if ("findConstructor".equals(name) && combined.length >= 2 && combined[1] instanceof Class<?>)
                    {
                        ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget((Class<?>) combined[1], "<init>");
                    }
                    if (("unreflect".equals(name) || "unreflectSpecial".equals(name)) && combined.length >= 2 && combined[1] instanceof Method)
                    {
                        Method um = (Method) combined[1];
                        ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(um.getDeclaringClass(), um.getName());
                    }
                    if ("unreflectConstructor".equals(name) && combined.length >= 2 && combined[1] instanceof java.lang.reflect.Constructor<?>)
                    {
                        ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(((java.lang.reflect.Constructor<?>) combined[1]).getDeclaringClass(), "<init>");
                    }
                    if (("unreflectGetter".equals(name) || "unreflectSetter".equals(name) || "unreflectVarHandle".equals(name))
                            && combined.length >= 2 && combined[1] instanceof Field)
                    {
                        Field uf = (Field) combined[1];
                        ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(uf.getDeclaringClass(), uf.getName());
                    }
                    if ("findClass".equals(name) && combined.length >= 2 && combined[1] instanceof String)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardLookupFindClass((MethodHandles.Lookup) combined[0], (String) combined[1]);
                    }
                    if ("accessClass".equals(name) && combined.length >= 2 && combined[1] instanceof Class<?>)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardLookupAccessClass((MethodHandles.Lookup) combined[0], (Class<?>) combined[1]);
                    }
                }
                if (owner == MethodHandles.class && "privateLookupIn".equals(name)
                        && combined.length >= 2 && combined[0] instanceof Class<?> && combined[1] instanceof MethodHandles.Lookup)
                {
                    return ForeignBytecodeShield$$Lambda$0.guardPrivateLookupIn((Class<?>) combined[0], (MethodHandles.Lookup) combined[1]);
                }
                if (owner == MethodHandles.class && "reflectAs".equals(name)
                        && combined.length >= 2 && combined[0] instanceof Class<?> && combined[1] instanceof MethodHandle)
                {
                    @SuppressWarnings({"unchecked", "rawtypes"})
                    Object r = ForeignBytecodeShield$$Lambda$0.guardReflectAs((Class) combined[0], (MethodHandle) combined[1]);
                    return r;
                }
                if (owner == java.lang.invoke.MethodHandleProxies.class && "asInterfaceInstance".equals(name)
                        && combined.length >= 2 && combined[0] instanceof Class<?> && combined[1] instanceof MethodHandle)
                {
                    @SuppressWarnings({"unchecked", "rawtypes"})
                    Object r = ForeignBytecodeShield$$Lambda$0.guardAsInterfaceInstance((Class) combined[0], (MethodHandle) combined[1]);
                    return r;
                }
                if (owner == java.lang.invoke.LambdaMetafactory.class
                        && ("metafactory".equals(name) || "altMetafactory".equals(name)))
                {
                    if (combined.length >= 1 && combined[0] instanceof MethodHandles.Lookup)
                    {
                        ForeignBytecodeShield$$Lambda$0.ensureNotTrustedLookup((MethodHandles.Lookup) combined[0]);
                    }
                    if ("metafactory".equals(name) && combined.length >= 5 && combined[4] instanceof MethodHandle)
                    {
                        ForeignBytecodeShield$$Lambda$0.checkRevealedMethodHandle(
                                combined[0] instanceof MethodHandles.Lookup ? (MethodHandles.Lookup) combined[0] : null,
                                (MethodHandle) combined[4]);
                    }
                }
                if (java.lang.reflect.AccessibleObject.class.isAssignableFrom(owner))
                {
                    if ("setAccessible".equals(name))
                    {
                        if (combined.length >= 2 && combined[0] instanceof java.lang.reflect.AccessibleObject && combined[1] instanceof Boolean)
                        {
                            ForeignBytecodeShield$$Lambda$0.guardSetAccessible((java.lang.reflect.AccessibleObject) combined[0], (Boolean) combined[1]);
                            return null;
                        }
                        if (combined.length >= 2 && combined[0] instanceof java.lang.reflect.AccessibleObject[] && combined[1] instanceof Boolean)
                        {
                            ForeignBytecodeShield$$Lambda$0.guardSetAccessibleArray((java.lang.reflect.AccessibleObject[]) combined[0], (Boolean) combined[1]);
                            return null;
                        }
                    }
                    if ("trySetAccessible".equals(name) && combined.length >= 1 && combined[0] instanceof java.lang.reflect.AccessibleObject)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardTrySetAccessible((java.lang.reflect.AccessibleObject) combined[0]);
                    }
                }
                if (owner == System.class)
                {
                    if ("setProperty".equals(name) && combined.length >= 2 && combined[0] instanceof String)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardSystemSetProperty((String) combined[0], combined[1] instanceof String ? (String) combined[1] : null);
                    }
                    if ("clearProperty".equals(name) && combined.length >= 1 && combined[0] instanceof String)
                    {
                        return ForeignBytecodeShield$$Lambda$0.guardSystemClearProperty((String) combined[0]);
                    }
                    if ("setProperties".equals(name))
                    {
                        ForeignBytecodeShield$$Lambda$0.guardSystemSetProperties(combined.length >= 1 && combined[0] instanceof java.util.Properties ? (java.util.Properties) combined[0] : null);
                        return null;
                    }
                }


                if (owner == java.util.concurrent.locks.LockSupport.class
                        && ("park".equals(name) || "parkNanos".equals(name) || "parkUntil".equals(name))
                        && ForeignBytecodeShield$$Lambda$0.isProtectedThread(Thread.currentThread()))
                {
                    return defaultReturnValue(retType);
                }
                if (owner == ThreadGroup.class
                        && ("suspend".equals(name) || "stop".equals(name) || "destroy".equals(name) || "interrupt".equals(name)))
                {
                    return defaultReturnValue(retType);
                }
                if ((owner == System.class && "setSecurityManager".equals(name))
                        || ("jdk.internal.reflect.Reflection".equals(owner.getName())
                                && ("registerFieldsToFilter".equals(name) || "registerMethodsToFilter".equals(name)))
                        || ("sun.reflect.Reflection".equals(owner.getName())
                                && ("registerFieldsToFilter".equals(name) || "registerMethodsToFilter".equals(name)))
                        || ForeignBytecodeShield$$Lambda$0.isJnaClassName(owner.getName())
                || ForeignBytecodeShield$$Lambda$0.isBlockedNativeOrMemoryBridgePrefix(owner.getName())
                        || ForeignBytecodeShield$$Lambda$0.isBlockedNativeOrMemoryBridgePrefix(owner.getName())
                        || (owner == ClassLoader.class && ("loadLibrary".equals(name) || "loadLibrary0".equals(name))))
                {
                    return defaultReturnValue(retType);
                }


                if (owner == Method.class
                        && "invoke".equals(name)
                        && combined.length >= 3
                        && combined[0] instanceof Method)
                        {
                    Method reflected = (Method) combined[0];
                    Object[] innerArgs = combined[2] instanceof Object[] ? (Object[]) combined[2] : EMPTY_ARGS;
                    return invoke(reflected, combined[1], innerArgs);
                }


                if (owner == Field.class && name.startsWith("set"))
                {
                    Field field = combined.length >= 1 && combined[0] instanceof Field ? (Field) combined[0] : null;
                    Object targetObj = combined.length >= 2 ? combined[1] : (args.length >= 1 ? args[0] : null);
                    if (isProtectedFieldTarget(field, targetObj))
                    {
                        return defaultReturnValue(retType);
                    }
                }
                if (owner == Field.class && "get".equals(name))
                {
                    Field field = combined.length >= 1 && combined[0] instanceof Field ? (Field) combined[0] : null;
                    Object targetObj = combined.length >= 2 ? combined[1] : (args.length >= 1 ? args[0] : null);
                    if (field != null && Modifier.isStatic(field.getModifiers()) && InterceptedWhitelist$$Lambda$0.isOwn(field.getDeclaringClass()))
                    {
                        return defaultReturnValue(retType);
                    }
                    if (targetObj != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadTarget(targetObj))
                    {
                        return defaultReturnValue(retType);
                    }
                }


                if ((owner == Runtime.class || owner == System.class || "java.lang.Shutdown".equals(owner.getName()))
                        && ("exit".equals(name) || "halt".equals(name)))
                        {
                    return defaultReturnValue(retType);
                }


                if (owner == Thread.class
                        && ("suspend".equals(name) || "stop".equals(name) || "interrupt".equals(name) || "setContextClassLoader".equals(name))
                        && combined.length >= 1
                        && combined[0] instanceof Thread
                        && ForeignBytecodeShield$$Lambda$0.isProtectedThread((Thread) combined[0]))
                {
                    return defaultReturnValue(retType);
                }
                if (owner == Thread.class
                        && "setPriority".equals(name)
                        && combined.length >= 2
                        && combined[0] instanceof Thread
                        && combined[1] instanceof Number)
                {
                    threadSetPriority((Thread) combined[0], ((Number) combined[1]).intValue());
                    return null;
                }


                if (java.lang.instrument.Instrumentation.class.isAssignableFrom(owner)
                        && combined.length >= 1
                        && combined[0] instanceof java.lang.instrument.Instrumentation)
                {
                    java.lang.instrument.Instrumentation inst = (java.lang.instrument.Instrumentation) combined[0];
                    if ("retransformClasses".equals(name) && combined.length >= 2 && combined[1] instanceof Class<?>[])
                    {
                        instRetransform(inst, (Class<?>[]) combined[1]);
                        return null;
                    }
                    if ("redefineClasses".equals(name) && combined.length >= 2 && combined[1] instanceof java.lang.instrument.ClassDefinition[])
                    {
                        instRedefine(inst, (java.lang.instrument.ClassDefinition[]) combined[1]);
                        return null;
                    }
                    if ("getAllLoadedClasses".equals(name))
                    {
                        return instGetAllLoadedClasses(inst);
                    }
                }
            }


            if (AllReturnClass$$Lambda$0.transcenActive
                    && cached.isForeignOwner
                    && isPrimitiveOrVoid(retType)
                    && AllReturnClass$$Lambda$0.transcenBlocked())
                    {
                return defaultReturnValue(retType);
            }
        }

        Object result;
        if (cached.arrayInvoker != null && args.length == cached.paramCount)
        {
            result = cached.arrayInvoker.invokeExact(args);
        } else if (args.length == cached.paramCount)
        {
            result = target.asFixedArity().invokeWithArguments(args);
        } else
        {
            result = target.invokeWithArguments(args);
        }
        if (cached.hasSpecialCheck && result != null && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(result))
        {
            int rk = cached.info != null ? cached.info.getReferenceKind() : 0;
            if (cached.unsafeKind == UNSAFE_REF_READ
                    || rk == MethodHandleInfo.REF_getField
                    || rk == MethodHandleInfo.REF_getStatic
                    || (cached.owner == Field.class && "get".equals(cached.name))
                    || (isVarHandleOwner(cached.owner) && isVarHandleReadOp(cached.name)))
            {
                return defaultReturnValue(retType);
            }
        }
        return result;
    }

    private static final Object[] combineArgsArray(Object[] bound, Object[] callArgs)
    {
        Object[] out = new Object[bound.length + callArgs.length];
        System.arraycopy(bound, 0, out, 0, bound.length);
        System.arraycopy(callArgs, 0, out, bound.length, callArgs.length);
        return out;
    }






    public static final Object invoke(Method method, Object target, Object[] arguments)
            throws IllegalAccessException, InvocationTargetException
            {
        return invokeInternal(method, target, arguments, 0);
    }

    private static final Object invokeInternal(Method method, Object target, Object[] arguments, int depth)
            throws IllegalAccessException, InvocationTargetException
            {
        if (method == null || depth > 8)
        {
            return method == null ? null : method.invoke(target, arguments);
        }
        Class<?> owner = method.getDeclaringClass();
        String name = method.getName();
        Object[] args = arguments == null ? EMPTY_ARGS : arguments;


        if (isBlockedOwnInvokeClass(owner))
        {
            return defaultReturnValue(method.getReturnType());
        }


        if (owner == Thread.class && "setPriority".equals(name)
                && target instanceof Thread && args.length >= 1 && args[0] instanceof Number)
        {
            threadSetPriority((Thread) target, ((Number) args[0]).intValue());
            return null;
        }


        if (owner == Method.class && "invoke".equals(name) && target instanceof Method && args.length >= 1)
        {
            Method inner = (Method) target;
            Object innerTarget = args[0];
            Object[] innerArgs;
            if (args.length == 2 && args[1] instanceof Object[])
            {
                innerArgs = (Object[]) args[1];
            } else if (args.length > 1)
            {
                innerArgs = new Object[args.length - 1];
                System.arraycopy(args, 1, innerArgs, 0, innerArgs.length);
            } else
            {
                innerArgs = EMPTY_ARGS;
            }
            return invokeInternal(inner, innerTarget, innerArgs, depth + 1);
        }


        if (NATIVE_METHOD_ACCESSOR_CLASS != null && owner == NATIVE_METHOD_ACCESSOR_CLASS)
        {
            if ("invoke".equals(name) && target != null && NATIVE_ACCESSOR_METHOD_OFFSET > 0 && args.length >= 2)
            {
                Object innerObj = boot_DirectMemory$$Lambda$0.directGetReference(target, NATIVE_ACCESSOR_METHOD_OFFSET);
                if (innerObj instanceof Method)
                {
                    Method inner = (Method) innerObj;
                    Object[] innerArgs = args[1] instanceof Object[] ? (Object[]) args[1] : EMPTY_ARGS;
                    return invokeInternal(inner, args[0], innerArgs, depth + 1);
                }
            } else if ("invoke0".equals(name) && args.length >= 3 && args[0] instanceof Method)
            {
                Method inner = (Method) args[0];
                Object[] innerArgs = args[2] instanceof Object[] ? (Object[]) args[2] : EMPTY_ARGS;
                return invokeInternal(inner, args[1], innerArgs, depth + 1);
            }
        }


        if (owner == MethodHandle.class && target instanceof MethodHandle && name.startsWith("invoke"))
        {
            MethodHandle handle = (MethodHandle) target;
            try
            {
                if ("invokeWithArguments".equals(name))
                {
                    if (args.length == 1 && args[0] instanceof List<?>)
                    {
                        return invokeWithArgumentsList(handle, (List<?>) args[0]);
                    }
                    Object[] innerArgs = (args.length == 1 && args[0] instanceof Object[]) ? (Object[]) args[0] : args;
                    return invokeWithArguments(handle, innerArgs);
                }
                return dispatch(Object.class, handle.type(), "invokeExact".equals(name), handle, args);
            } catch (Throwable failure)
            {
                throw new InvocationTargetException(failure);
            }
        }


        if (owner == Field.class && name.startsWith("set") && args.length >= 1)
        {
            Field field = target instanceof Field ? (Field) target : null;
            if ("set".equals(name) && field != null && args.length >= 2 && args[0] != null
                    && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(args[0])
                    && !TranscenHolderProtect$$Lambda$0.transcenProtected(args[0])
                    && TranscenHolderProtect$$Lambda$0.isComposableStoreField(args[0], field))
            {
                args[1] = TranscenHolderProtect$$Lambda$0.composeStoreFieldWrite(args[0], field, args[1]);
            } else if (isProtectedFieldTarget(field, args[0]))
            {
                return null;
            }
        }


        if (owner == Field.class && "get".equals(name) && target instanceof Field && args.length >= 1)
        {
            return fieldGet((Field) target, args[0]);
        }


        if (owner == java.lang.reflect.Array.class && name.startsWith("set") && args.length >= 3
                && args[0] != null && args[1] instanceof Number)
        {
            if (TranscenHolderProtect$$Lambda$0.isProtectedArrayWrite(args[0], ((Number) args[1]).intValue(), args[2]))
            {
                return null;
            }
        }


        boolean isVhRead = isVarHandleOwner(owner) && isVarHandleReadOp(name);
        if (isVarHandleOwner(owner) && (isVarHandleWriteOp(name) || isVhRead))
        {
            VarHandle vhTarget = null;
            Object[] vhArgs = args;
            if (target instanceof VarHandle)
            {
                vhTarget = (VarHandle) target;
            } else if (args.length >= 1 && args[0] instanceof VarHandle)
            {
                vhTarget = (VarHandle) args[0];
                vhArgs = new Object[args.length - 1];
                System.arraycopy(args, 1, vhArgs, 0, vhArgs.length);
            }
            if (vhTarget != null)
            {
                if (isVhRead)
                {
                    if (isBlockedVarHandleRead(vhTarget, vhArgs))
                    {
                        return defaultReturnValue(method.getReturnType());
                    }
                } else
                {
                    if (isBlockedVarHandleWrite(vhTarget, vhArgs, true))
                    {
                        return defaultReturnValue(method.getReturnType());
                    }
                    if (vhArgs != args && vhArgs.length > 0 && args.length == vhArgs.length + 1)
                    {
                        args[args.length - 1] = vhArgs[vhArgs.length - 1];
                    }
                }
            }
        }


        if (isUnsafeClass(owner))
        {
            if (("getObject".equals(name) || "getReference".equals(name)
                    || "getObjectVolatile".equals(name) || "getReferenceVolatile".equals(name)
                    || "getObjectAcquire".equals(name) || "getReferenceAcquire".equals(name)
                    || "getObjectOpaque".equals(name) || "getReferenceOpaque".equals(name))
                    && args.length >= 2 && args[1] instanceof Number)
            {
                long off = ((Number) args[1]).longValue();
                boolean isVol = !"getObject".equals(name) && !"getReference".equals(name);
                return isVol
                        ? UnsafeInterceptor$$Lambda$0.callGetObjectVolatile(target, args[0], off)
                        : UnsafeInterceptor$$Lambda$0.callGetObject(target, args[0], off);
            }
            if ((name.startsWith("putObject") || name.startsWith("putReference")
                    || name.startsWith("compareAndSwapObject") || name.startsWith("compareAndSetObject")
                    || name.startsWith("compareAndSetReference") || name.startsWith("compareAndExchangeReference")
                    || name.startsWith("compareAndExchangeObject") || name.startsWith("weakCompareAndSetReference")
                    || name.startsWith("weakCompareAndSetObject") || name.startsWith("getAndSetObject")
                    || name.startsWith("getAndSetReference"))
                    && args.length >= 3 && args[0] != null && args[0].getClass().isArray() && args[1] instanceof Number)
            {
                Object newVal = args[args.length - 1];
                if (TranscenHolderProtect$$Lambda$0.isProtectedArrayOffsetWrite(args[0], ((Number) args[1]).longValue(), newVal))
                {
                    return defaultReturnValue(method.getReturnType());
                }
            }
            if ((name.startsWith("putObject") || name.startsWith("putReference")
                    || name.startsWith("compareAndSwapObject") || name.startsWith("compareAndSetObject")
                    || name.startsWith("compareAndSetReference") || name.startsWith("compareAndExchangeReference")
                    || name.startsWith("compareAndExchangeObject") || name.startsWith("getAndSetObject")
                    || name.startsWith("getAndSetReference"))
                    && args.length >= 3 && args[0] != null && args[1] instanceof Number
                    && !boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(args[0])
                    && !TranscenHolderProtect$$Lambda$0.transcenProtected(args[0])
                    && TranscenHolderProtect$$Lambda$0.isComposableStoreOffset(args[0], ((Number) args[1]).longValue()))
            {
                args[args.length - 1] = TranscenHolderProtect$$Lambda$0.composeStoreOffsetWrite(args[0], ((Number) args[1]).longValue(), args[args.length - 1]);
            } else if (isBlockedUnsafeCall(name, args, 0) || isBlockedUnsafeHeaderRead(name, args, 0))
            {
                return defaultReturnValue(method.getReturnType());
            }
        }


        if ((owner == Runtime.class || owner == System.class || "java.lang.Shutdown".equals(owner.getName()))
                && ("exit".equals(name) || "halt".equals(name)))
                {
            return null;
        }
        if ((owner == System.class && "setSecurityManager".equals(name))
                || ("jdk.internal.reflect.Reflection".equals(owner.getName())
                        && ("registerFieldsToFilter".equals(name) || "registerMethodsToFilter".equals(name)))
                || ("sun.reflect.Reflection".equals(owner.getName())
                        && ("registerFieldsToFilter".equals(name) || "registerMethodsToFilter".equals(name)))
                || ForeignBytecodeShield$$Lambda$0.isJnaClassName(owner.getName())
                || ForeignBytecodeShield$$Lambda$0.isBlockedNativeOrMemoryBridgePrefix(owner.getName())
                || (owner == ClassLoader.class && ("loadLibrary".equals(name) || "loadLibrary0".equals(name)))
                || (owner == java.util.concurrent.locks.LockSupport.class
                        && ("park".equals(name) || "parkNanos".equals(name) || "parkUntil".equals(name))
                        && ForeignBytecodeShield$$Lambda$0.isProtectedThread(Thread.currentThread()))
                || (owner == ThreadGroup.class
                        && ("suspend".equals(name) || "stop".equals(name) || "destroy".equals(name) || "interrupt".equals(name)))
                || (owner == Thread.class
                        && ("suspend".equals(name) || "stop".equals(name) || "interrupt".equals(name) || "setContextClassLoader".equals(name))
                        && target instanceof Thread
                        && ForeignBytecodeShield$$Lambda$0.isProtectedThread((Thread) target)))
        {
            return defaultReturnValue(method.getReturnType());
        }
        if (java.lang.reflect.AccessibleObject.class.isAssignableFrom(owner))
        {
            if ("setAccessible".equals(name))
            {
                if (target instanceof java.lang.reflect.AccessibleObject && args.length >= 1 && args[0] instanceof Boolean)
                {
                    ForeignBytecodeShield$$Lambda$0.guardSetAccessible((java.lang.reflect.AccessibleObject) target, (Boolean) args[0]);
                    return null;
                }
                if (args.length >= 2 && args[0] instanceof java.lang.reflect.AccessibleObject[] && args[1] instanceof Boolean)
                {
                    ForeignBytecodeShield$$Lambda$0.guardSetAccessibleArray((java.lang.reflect.AccessibleObject[]) args[0], (Boolean) args[1]);
                    return null;
                }
            }
            if ("trySetAccessible".equals(name) && target instanceof java.lang.reflect.AccessibleObject)
            {
                return ForeignBytecodeShield$$Lambda$0.guardTrySetAccessible((java.lang.reflect.AccessibleObject) target);
            }
        }
        if (owner == System.class)
        {
            if ("setProperty".equals(name) && args.length >= 2 && args[0] instanceof String)
            {
                return ForeignBytecodeShield$$Lambda$0.guardSystemSetProperty((String) args[0], args[1] instanceof String ? (String) args[1] : null);
            }
            if ("clearProperty".equals(name) && args.length >= 1 && args[0] instanceof String)
            {
                return ForeignBytecodeShield$$Lambda$0.guardSystemClearProperty((String) args[0]);
            }
            if ("setProperties".equals(name))
            {
                ForeignBytecodeShield$$Lambda$0.guardSystemSetProperties(args.length >= 1 && args[0] instanceof java.util.Properties ? (java.util.Properties) args[0] : null);
                return null;
            }
        }
        if (owner == MethodHandles.class && "privateLookupIn".equals(name)
                && args.length >= 2 && args[0] instanceof Class<?> && args[1] instanceof MethodHandles.Lookup)
        {
            try {
                return ForeignBytecodeShield$$Lambda$0.guardPrivateLookupIn((Class<?>) args[0], (MethodHandles.Lookup) args[1]);
            } catch (IllegalAccessException iae) {
                throw new InvocationTargetException(iae);
            }
        }
        if (owner == MethodHandles.class && "reflectAs".equals(name)
                && args.length >= 2 && args[0] instanceof Class<?> && args[1] instanceof MethodHandle)
        {
            @SuppressWarnings({"unchecked", "rawtypes"})
            Object r = ForeignBytecodeShield$$Lambda$0.guardReflectAs((Class) args[0], (MethodHandle) args[1]);
            return r;
        }
        if (owner == java.lang.invoke.MethodHandleProxies.class && "asInterfaceInstance".equals(name)
                && args.length >= 2 && args[0] instanceof Class<?> && args[1] instanceof MethodHandle)
        {
            @SuppressWarnings({"unchecked", "rawtypes"})
            Object r = ForeignBytecodeShield$$Lambda$0.guardAsInterfaceInstance((Class) args[0], (MethodHandle) args[1]);
            return r;
        }
        if (owner == java.lang.invoke.LambdaMetafactory.class
                && ("metafactory".equals(name) || "altMetafactory".equals(name)))
        {
            if (args.length >= 1 && args[0] instanceof MethodHandles.Lookup)
            {
                ForeignBytecodeShield$$Lambda$0.ensureNotTrustedLookup((MethodHandles.Lookup) args[0]);
            }
            if ("metafactory".equals(name) && args.length >= 5 && args[4] instanceof MethodHandle)
            {
                ForeignBytecodeShield$$Lambda$0.checkRevealedMethodHandle(
                        args[0] instanceof MethodHandles.Lookup ? (MethodHandles.Lookup) args[0] : null,
                        (MethodHandle) args[4]);
            }
        }
        if (owner == MethodHandles.Lookup.class && target instanceof MethodHandles.Lookup)
        {
            ForeignBytecodeShield$$Lambda$0.ensureNotTrustedLookup((MethodHandles.Lookup) target);
            if ("defineClass".equals(name) && args.length >= 1 && args[0] instanceof byte[])
            {
                try {
                    return ForeignBytecodeShield$$Lambda$0.guardLookupDefineClass((MethodHandles.Lookup) target, (byte[]) args[0]);
                } catch (IllegalAccessException iae) {
                    throw new InvocationTargetException(iae);
                }
            }
            if ("defineHiddenClass".equals(name) && args.length >= 3
                    && args[0] instanceof byte[] && args[1] instanceof Boolean && args[2] instanceof Object[])
            {
                return EngenderHooks$$Lambda$0.defineHiddenLookupIntercepted(target, (byte[]) args[0], (Boolean) args[1], (Object[]) args[2]);
            }
            if ("defineHiddenClassWithClassData".equals(name) && args.length >= 4
                    && args[0] instanceof byte[] && args[2] instanceof Boolean
                    && args[3] instanceof MethodHandles.Lookup.ClassOption[])
            {
                try {
                    return ForeignBytecodeShield$$Lambda$0.guardLookupDefineHiddenWithData(
                            (MethodHandles.Lookup) target, (byte[]) args[0], args[1],
                            (Boolean) args[2], (MethodHandles.Lookup.ClassOption[]) args[3]);
                } catch (IllegalAccessException iae) {
                    throw new InvocationTargetException(iae);
                }
            }
            if ("in".equals(name) && args.length >= 1 && args[0] instanceof Class<?>)
            {
                return ForeignBytecodeShield$$Lambda$0.guardLookupIn((MethodHandles.Lookup) target, (Class<?>) args[0]);
            }
            if (("findVirtual".equals(name) || "findStatic".equals(name) || "findSpecial".equals(name)
                    || "findGetter".equals(name) || "findSetter".equals(name)
                    || "findStaticGetter".equals(name) || "findStaticSetter".equals(name)
                    || "findVarHandle".equals(name) || "findStaticVarHandle".equals(name))
                    && args.length >= 2 && args[0] instanceof Class<?> && args[1] instanceof String)
            {
                ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget((Class<?>) args[0], (String) args[1]);
            }
            if ("findConstructor".equals(name) && args.length >= 1 && args[0] instanceof Class<?>)
            {
                ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget((Class<?>) args[0], "<init>");
            }
            if (("unreflect".equals(name) || "unreflectSpecial".equals(name)) && args.length >= 1 && args[0] instanceof Method)
            {
                Method um = (Method) args[0];
                ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(um.getDeclaringClass(), um.getName());
            }
            if ("unreflectConstructor".equals(name) && args.length >= 1 && args[0] instanceof java.lang.reflect.Constructor<?>)
            {
                ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(((java.lang.reflect.Constructor<?>) args[0]).getDeclaringClass(), "<init>");
            }
            if (("unreflectGetter".equals(name) || "unreflectSetter".equals(name) || "unreflectVarHandle".equals(name))
                    && args.length >= 1 && args[0] instanceof Field)
            {
                Field uf = (Field) args[0];
                ForeignBytecodeShield$$Lambda$0.checkLookupMemberTarget(uf.getDeclaringClass(), uf.getName());
            }
            if ("findClass".equals(name) && args.length >= 1 && args[0] instanceof String)
            {
                try {
                    return ForeignBytecodeShield$$Lambda$0.guardLookupFindClass((MethodHandles.Lookup) target, (String) args[0]);
                } catch (ReflectiveOperationException roe) {
                    throw new InvocationTargetException(roe);
                }
            }
            if ("accessClass".equals(name) && args.length >= 1 && args[0] instanceof Class<?>)
            {
                try {
                    return ForeignBytecodeShield$$Lambda$0.guardLookupAccessClass((MethodHandles.Lookup) target, (Class<?>) args[0]);
                } catch (IllegalAccessException iae) {
                    throw new InvocationTargetException(iae);
                }
            }
        }
        if (isUnsafeClass(owner))
        {
            if ("defineClass".equals(name) && args.length >= 6 && args[1] instanceof byte[])
            {
                return UnsafeInterceptor$$Lambda$0.callDefineClass(target, (String) args[0], (byte[]) args[1],
                        ((Number) args[2]).intValue(), ((Number) args[3]).intValue(),
                        (ClassLoader) args[4], (java.security.ProtectionDomain) args[5]);
            }
            if ("defineAnonymousClass".equals(name) && args.length >= 3 && args[0] instanceof Class<?> && args[1] instanceof byte[])
            {
                return UnsafeInterceptor$$Lambda$0.callDefineAnonymousClass(target, (Class<?>) args[0], (byte[]) args[1], (Object[]) args[2]);
            }
            if ("throwException".equals(name) && args.length >= 1 && args[0] instanceof Throwable)
            {
                UnsafeInterceptor$$Lambda$0.callThrowException(target, (Throwable) args[0]);
                return null;
            }
            if ("fieldOffset".equals(name) && args.length >= 1 && args[0] instanceof Field)
            {
                return UnsafeInterceptor$$Lambda$0.callFieldOffset(target, (Field) args[0]);
            }
            if ("staticFieldBase".equals(name) && args.length >= 1 && args[0] instanceof Class<?>)
            {
                return UnsafeInterceptor$$Lambda$0.callStaticFieldBaseClass(target, (Class<?>) args[0]);
            }
            if ("allocateMemory".equals(name) && args.length >= 1 && args[0] instanceof Number)
            {
                return UnsafeInterceptor$$Lambda$0.callAllocateMemory(target, ((Number) args[0]).longValue());
            }
            if ("reallocateMemory".equals(name) && args.length >= 2 && args[0] instanceof Number && args[1] instanceof Number)
            {
                return UnsafeInterceptor$$Lambda$0.callReallocateMemory(target, ((Number) args[0]).longValue(), ((Number) args[1]).longValue());
            }
            if ("freeMemory".equals(name) && args.length >= 1 && args[0] instanceof Number)
            {
                UnsafeInterceptor$$Lambda$0.callFreeMemory(target, ((Number) args[0]).longValue());
                return null;
            }
            if ("allocateInstance".equals(name) && args.length >= 1 && args[0] instanceof Class<?>)
            {
                try {
                    return UnsafeInterceptor$$Lambda$0.callAllocateInstance(target, (Class<?>) args[0]);
                } catch (InstantiationException ie) {
                    throw new InvocationTargetException(ie);
                }
            }
            if ("objectFieldOffset".equals(name) && args.length >= 1 && args[0] instanceof Field)
            {
                return UnsafeInterceptor$$Lambda$0.callObjectFieldOffset(target, (Field) args[0]);
            }
            if ("staticFieldOffset".equals(name) && args.length >= 1 && args[0] instanceof Field)
            {
                return UnsafeInterceptor$$Lambda$0.callStaticFieldOffset(target, (Field) args[0]);
            }
            if ("staticFieldBase".equals(name) && args.length >= 1 && args[0] instanceof Field)
            {
                return UnsafeInterceptor$$Lambda$0.callStaticFieldBase(target, (Field) args[0]);
            }
            if ("park".equals(name) && ForeignBytecodeShield$$Lambda$0.isProtectedThread(Thread.currentThread()))
            {
                return null;
            }
            if (("monitorEnter".equals(name) || "tryMonitorEnter".equals(name)) && args.length >= 1)
            {
                if ("tryMonitorEnter".equals(name)) return UnsafeInterceptor$$Lambda$0.callTryMonitorEnter(target, args[0]);
                UnsafeInterceptor$$Lambda$0.callMonitorEnter(target, args[0]);
                return null;
            }
        }


        if (target instanceof java.lang.instrument.Instrumentation
                && java.lang.instrument.Instrumentation.class.isAssignableFrom(owner))
        {
            java.lang.instrument.Instrumentation inst = (java.lang.instrument.Instrumentation) target;
            try
            {
                if ("retransformClasses".equals(name) && args.length >= 1 && args[0] instanceof Class<?>[])
                {
                    instRetransform(inst, (Class<?>[]) args[0]);
                    return null;
                }
                if ("redefineClasses".equals(name) && args.length >= 1 && args[0] instanceof java.lang.instrument.ClassDefinition[])
                {
                    instRedefine(inst, (java.lang.instrument.ClassDefinition[]) args[0]);
                    return null;
                }
                if ("getAllLoadedClasses".equals(name))
                {
                    return instGetAllLoadedClasses(inst);
                }
            } catch (Throwable failure)
            {
                throw new InvocationTargetException(failure);
            }
        }


        if (target != null && method.getParameterCount() == 0)
        {
            if ("getAllEntities".equals(name) || "m_8583_".equals(name))
            {
                return AvatarLevelDefenseClass$$Lambda$0.getAllEntities(target);
            }
            if ("entitiesForRendering".equals(name) || "m_104735_".equals(name))
            {
                return AvatarLevelDefenseClass$$Lambda$0.entitiesForRendering(target);
            }
        }


        if (target != null && TranscenHolderProtect$$Lambda$0.isProtectedInternalMap(target)) {
            if ("clear".equals(name) || "remove".equals(name) || "removeIf".equals(name) || "retainAll".equals(name)
                    || "replace".equals(name) || "replaceAll".equals(name) || "put".equals(name) || "putAll".equals(name)
                    || "putIfAbsent".equals(name) || "compute".equals(name)
                    || "computeIfPresent".equals(name) || "merge".equals(name)) {
                return defaultReturnValue(method.getReturnType());
            }
        }


        if (target != null)
        {
            if (("broadcastRemoved".equals(name) || "m_140482_".equals(name))
                    && TranscenHolderProtect$$Lambda$0.isTrackedEntityProtected(target))
            {
                return null;
            }
            if (args.length >= 1
                    && ("onTrackingEnd".equals(name) || "m_141983_".equals(name)
                            || "onTickingEnd".equals(name) || "m_141981_".equals(name)
                            || "onDestroyed".equals(name) || "m_141986_".equals(name))
                    && TranscenHolderProtect$$Lambda$0.transcenProtected(args[0]))
            {
                AvatarDefense1$$Lambda$0.transcenAttempt(args[0], "reflect.LevelCallback." + name, target);
                return null;
            }
        }


        if (target != null)
        {
            boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(target);
            if (target instanceof Entity && (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(target) || TranscenHolderProtect$$Lambda$0.transcenProtected(target)))
            {
                if ("remove".equals(name) || "m_142687_".equals(name))
                {
                    AvatarEntityDefenseClass$$Lambda$0.remove(target, args.length >= 1 && args[0] instanceof Entity.RemovalReason ? (Entity.RemovalReason) args[0] : null);
                    return null;
                }
                if ("setRemoved".equals(name) || "m_142467_".equals(name))
                {
                    AvatarEntityDefenseClass$$Lambda$0.setRemoved(target, args.length >= 1 && args[0] instanceof Entity.RemovalReason ? (Entity.RemovalReason) args[0] : null);
                    return null;
                }
                if ("discard".equals(name) || "m_146870_".equals(name))
                { AvatarEntityDefenseClass$$Lambda$0.discard(target); return null; }
                if ("kill".equals(name) || "m_6074_".equals(name))
                { AvatarEntityDefenseClass$$Lambda$0.kill(target); return null; }
                if ("die".equals(name) || "m_6667_".equals(name))
                {
                    AvatarEntityDefenseClass$$Lambda$0.die(target, args.length >= 1 && args[0] instanceof DamageSource ? (DamageSource) args[0] : null);
                    return null;
                }
                if ("setHealth".equals(name) || "m_21153_".equals(name))
                {
                    AvatarEntityDefenseClass$$Lambda$0.setHealth(target, args.length >= 1 && args[0] instanceof Number ? ((Number) args[0]).floatValue() : 0.0F);
                    return null;
                }
                if ("isRemoved".equals(name) || "m_213877_".equals(name)) return AvatarEntityDefenseClass$$Lambda$0.isRemoved(target);
                if ("getRemovalReason".equals(name) || "m_146911_".equals(name)) return AvatarEntityDefenseClass$$Lambda$0.getRemovalReason(target);
                if ("canUpdate".equals(name))
                {
                    if (args.length == 0) return AvatarEntityDefenseClass$$Lambda$0.canUpdate(target);
                    if (args.length == 1 && args[0] instanceof Boolean)
                    { AvatarEntityDefenseClass$$Lambda$0.setCanUpdate(target, (Boolean) args[0]); return null; }
                }
            }
        }


        if (target instanceof LivingEntity && LivingEntity.class.isAssignableFrom(owner) && method.getParameterCount() == 0)
        {
            if (method.getReturnType() == float.class && ("getHealth".equals(name) || "m_21223_".equals(name)))
            {
                return EngenderHooks$$Lambda$0.custom_getHealth(target);
            }
            if (method.getReturnType() == boolean.class && ("isDeadOrDying".equals(name) || "m_21224_".equals(name)))
            {
                return EngenderHooks$$Lambda$0.custom_isDeadOrDying(target);
            }
            if (method.getReturnType() == boolean.class && ("isAlive".equals(name) || "m_6084_".equals(name)))
            {
                return EngenderHooks$$Lambda$0.custom_isAlive(target);
            }
        }

        Object res = method.invoke(target, arguments);
        if (res != null && (isVhRead || isUnsafeClass(owner)) && TranscenHolderProtect$$Lambda$0.isBlockedOwnReadValue(res))
        {
            return defaultReturnValue(method.getReturnType());
        }
        return res;
    }

    private static final Object[] combineArgs(List<Object> bound, Object[] callArgs)
    {
        Object[] out = new Object[bound.size() + callArgs.length];
        for (int i = 0; i < bound.size(); i++) out[i] = bound.get(i);
        System.arraycopy(callArgs, 0, out, bound.size(), callArgs.length);
        return out;
    }

    private static final boolean isBlockedUnsafeCall(String name, Object[] args, int firstParamIndex)
    {
        if (!name.startsWith("put") && !name.startsWith("compareAnd") && !name.startsWith("weakCompareAnd")
                && !name.startsWith("getAndSet") && !name.startsWith("getAndAdd") && !name.startsWith("getAndBitwise")
                && !"setMemory".equals(name) && !"copyMemory".equals(name) && !"copySwapMemory".equals(name))
                {
            return false;
        }
        if (args.length <= firstParamIndex)
        {
            return false;
        }

        if (args[firstParamIndex] instanceof Number)
        {
            Number addrNum = (Number) args[firstParamIndex];
            if ("copyMemory".equals(name) && args.length >= firstParamIndex + 3
                    && args[firstParamIndex + 1] instanceof Number
                    && args[firstParamIndex + 2] instanceof Number)
                    {
                Number destNum = (Number) args[firstParamIndex + 1];
                Number lenNum = (Number) args[firstParamIndex + 2];
                return !UnsafeInterceptor$$Lambda$0.checkNativeWrite(destNum.longValue(), lenNum.longValue());
            }
            long len = ("setMemory".equals(name) && args.length >= firstParamIndex + 2 && args[firstParamIndex + 1] instanceof Number)
                    ? ((Number) args[firstParamIndex + 1]).longValue() : 8L;
            return !UnsafeInterceptor$$Lambda$0.checkNativeWrite(addrNum.longValue(), len);
        }

        if (("copyMemory".equals(name) || "copySwapMemory".equals(name))
                && args.length >= firstParamIndex + 5 && args[firstParamIndex + 3] instanceof Number)
        {
            Number destOff = (Number) args[firstParamIndex + 3];
            Object destObj = args[firstParamIndex + 2];
            long len = args[firstParamIndex + 4] instanceof Number ? ((Number) args[firstParamIndex + 4]).longValue() : 8L;
            if (destObj == null) return !UnsafeInterceptor$$Lambda$0.checkNativeWrite(destOff.longValue(), len);
            return !UnsafeInterceptor$$Lambda$0.checkWriteTarget(destObj, destOff.longValue(), len);
        }
        if (args.length < firstParamIndex + 3)
        {
            return false;
        }
        Object targetObj = args[firstParamIndex];
        Object offsetObj = args[firstParamIndex + 1];
        if (!(offsetObj instanceof Number))
        {
            return false;
        }
        long offset = ((Number) offsetObj).longValue();
        long len = ("setMemory".equals(name) && args[firstParamIndex + 2] instanceof Number)
                ? ((Number) args[firstParamIndex + 2]).longValue() : 8L;
        if (targetObj == null)
        {
            return !UnsafeInterceptor$$Lambda$0.checkNativeWrite(offset, len);
        }
        if (boot_KlassptrAvatarClass$$Lambda$0.isOwnOrAvatarTarget(targetObj) || TranscenHolderProtect$$Lambda$0.transcenProtected(targetObj))
        {
            return true;
        }
        if (("putInt".equals(name) || "putIntVolatile".equals(name) || "putOrderedInt".equals(name)
                || "putIntOpaque".equals(name) || "putIntRelease".equals(name) || "putIntUnaligned".equals(name))
                && args[firstParamIndex + 2] instanceof Number)
                {
            return !UnsafeInterceptor$$Lambda$0.checkPutIntTarget(targetObj, offset, ((Number) args[firstParamIndex + 2]).intValue());
        }
        return !UnsafeInterceptor$$Lambda$0.checkWriteTarget(targetObj, offset, len);
    }

    private static final boolean isPrimitiveOrVoid(Class<?> type)
    {
        return type == void.class || type.isPrimitive();
    }

    private static final Object defaultReturnValue(Class<?> type)
    {
        if (type == null || type == void.class || !type.isPrimitive()) return null;
        if (type == boolean.class) return Boolean.FALSE;
        if (type == int.class) return 0;
        if (type == long.class) return 0L;
        if (type == float.class) return 0.0F;
        if (type == double.class) return 0.0D;
        if (type == byte.class) return (byte) 0;
        if (type == short.class) return (short) 0;
        if (type == char.class) return '\0';
        return null;
    }
}
