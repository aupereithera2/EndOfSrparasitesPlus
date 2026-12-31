package javax.auper.endofsrparasites;

import java.lang.instrument.ClassDefinition;
import java.lang.instrument.Instrumentation;
import java.lang.invoke.CallSite;
import java.lang.invoke.ConstantCallSite;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.HashMap;
import java.util.Map;
import javax.auper.endofsrparasites.interceptor.ForeignBytecodeShield$$Lambda$0;
import javax.auper.endofsrparasites.interceptor.ReflectionInterceptor$$Lambda$0;
import javax.auper.endofsrparasites.interceptor.UnsafeInterceptor$$Lambda$0;






public final class BootGateBridge$$Lambda$0 {
    public static final String GATE_OWNER = "jdk/internal/misc/LtGate";
    private static volatile boolean READY;

    private BootGateBridge$$Lambda$0() {}

    public static final boolean isReady() {
        return READY;
    }

    static final synchronized boolean wire() {
        if (READY) {
            return true;
        }
        try {
            boot_Boot2$$Lambda$0.exportBootGatePackageToAll();
            Class<?> gateClass = Class.forName("jdk.internal.misc.LtGate", false, null);
            Map<String, Field> fields = new HashMap<String, Field>();
            for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(gateClass)) {
                fields.put(f.getName(), f);
            }
            MethodHandles.Lookup trusted = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
            boolean ok = true;
            ok &= bind(fields, "invokeInterceptedMh", trusted.findStatic(
                    EngenderHooks$$Lambda$0.class, "invokeIntercepted",
                    MethodType.methodType(Object.class, Method.class, Object.class, Object[].class)));
            ok &= bind(fields, "defineHiddenMh", trusted.findStatic(
                    EngenderHooks$$Lambda$0.class, "defineHiddenLookupIntercepted",
                    MethodType.methodType(MethodHandles.Lookup.class, Object.class, byte[].class, boolean.class, Object[].class)));
            ok &= bind(fields, "instRetransformMh", trusted.findStatic(
                    BootGateBridge$$Lambda$0.class, "instRetransformObj",
                    MethodType.methodType(void.class, Object.class, Class[].class)));
            ok &= bind(fields, "instRedefineMh", trusted.findStatic(
                    BootGateBridge$$Lambda$0.class, "instRedefineObj",
                    MethodType.methodType(void.class, Object.class, Object[].class)));
            ok &= bind(fields, "instGetAllLoadedMh", trusted.findStatic(
                    BootGateBridge$$Lambda$0.class, "instGetAllLoadedObj",
                    MethodType.methodType(Class[].class, Object.class)));
            ok &= bind(fields, "arrayStoreMh", trusted.findStatic(
                    TranscenHolderProtect$$Lambda$0.class, "guardedArrayStore",
                    MethodType.methodType(void.class, Object[].class, int.class, Object.class)));
            ok &= bind(fields, "arrayCopyMh", trusted.findStatic(
                    TranscenHolderProtect$$Lambda$0.class, "guardedArrayCopy",
                    MethodType.methodType(void.class, Object.class, int.class, Object.class, int.class, int.class)));
            ok &= bind(fields, "arraysFillMh", trusted.findStatic(
                    TranscenHolderProtect$$Lambda$0.class, "guardedArraysFill",
                    MethodType.methodType(void.class, Object[].class, Object.class)));
            ok &= bind(fields, "arraysFillRangeMh", trusted.findStatic(
                    TranscenHolderProtect$$Lambda$0.class, "guardedArraysFillRange",
                    MethodType.methodType(void.class, Object[].class, int.class, int.class, Object.class)));
            ok &= bind(fields, "threadSetPriorityMh", trusted.findStatic(
                    ReflectionInterceptor$$Lambda$0.class, "threadSetPriority",
                    MethodType.methodType(void.class, Thread.class, int.class)));
            ok &= bind(fields, "customGetHealthMh", trusted.findStatic(
                    EngenderHooks$$Lambda$0.class, "custom_getHealth",
                    MethodType.methodType(float.class, Object.class)));
            ok &= bind(fields, "customIsAliveMh", trusted.findStatic(
                    EngenderHooks$$Lambda$0.class, "custom_isAlive",
                    MethodType.methodType(boolean.class, Object.class)));
            ok &= bind(fields, "customIsDeadOrDyingMh", trusted.findStatic(
                    EngenderHooks$$Lambda$0.class, "custom_isDeadOrDying",
                    MethodType.methodType(boolean.class, Object.class)));
            ok &= bind(fields, "mhBootstrapMh", trusted.findStatic(
                    ReflectionInterceptor$$Lambda$0.class, "bootstrap",
                    MethodType.methodType(CallSite.class, MethodHandles.Lookup.class, String.class, MethodType.class)));
            ok &= bind(fields, "vhBootstrapMh", trusted.findStatic(
                    ReflectionInterceptor$$Lambda$0.class, "varHandleBootstrap",
                    MethodType.methodType(CallSite.class, MethodHandles.Lookup.class, String.class, MethodType.class)));
            ok &= bind(fields, "bridgeBootstrapMh", trusted.findStatic(
                    BootGateBridge$$Lambda$0.class, "resolveBridgeCallSite",
                    MethodType.methodType(CallSite.class, MethodHandles.Lookup.class, String.class, MethodType.class)));
            if (net.minecraftforge.fml.loading.FMLEnvironment.dist == net.minecraftforge.api.distmarker.Dist.CLIENT) {
                try {
                    bind(fields, "foreignWinCloseMh", trusted.findStatic(
                            ClientDefenseAvatar$$Lambda$0.class, "guardForeignSetWindowShouldClose",
                            MethodType.methodType(void.class, long.class, boolean.class)));
                } catch (Throwable ignored) {
                    boot_TranscenLog$$Lambda$0.swallowed("BootGateBridge.java:winClose", ignored);
                }
            }
            READY = ok;
            return ok;
        } catch (Throwable failure) {
            boot_TranscenLog$$Lambda$0.swallowed("BootGateBridge.java:wire", failure);
            return false;
        }
    }

    private static final boolean bind(Map<String, Field> fields, String fieldName, MethodHandle handle) {
        Field f = fields.get(fieldName);
        if (f == null || handle == null) {
            return false;
        }
        boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(
                boot_DirectMemory$$Lambda$0.directStaticFieldBase(f),
                boot_DirectMemory$$Lambda$0.directStaticFieldOffset(f),
                handle);
        return true;
    }

    public static final void instRetransformObj(Object inst, Class<?>[] classes) throws Throwable {
        if (inst instanceof Instrumentation) {
            ReflectionInterceptor$$Lambda$0.instRetransform((Instrumentation) inst, classes);
        }
    }

    public static final void instRedefineObj(Object inst, Object[] defs) throws Throwable {
        if (inst instanceof Instrumentation) {
            ClassDefinition[] typed;
            if (defs == null) {
                typed = null;
            } else if (defs instanceof ClassDefinition[]) {
                typed = (ClassDefinition[]) defs;
            } else {
                typed = new ClassDefinition[defs.length];
                for (int i = 0; i < defs.length; i++) {
                    typed[i] = (ClassDefinition) defs[i];
                }
            }
            ReflectionInterceptor$$Lambda$0.instRedefine((Instrumentation) inst, typed);
        }
    }

    public static final Class<?>[] instGetAllLoadedObj(Object inst) {
        if (inst instanceof Instrumentation) {
            return ReflectionInterceptor$$Lambda$0.instGetAllLoadedClasses((Instrumentation) inst);
        }
        return new Class<?>[0];
    }

    public static final CallSite resolveBridgeCallSite(
            MethodHandles.Lookup caller,
            String encodedName,
            MethodType callType) throws Throwable {
        if (encodedName == null || encodedName.length() < 3) {
            throw new NoSuchMethodError("Invalid LtGate bridge target: " + encodedName);
        }
        char tag = encodedName.charAt(0);
        if (encodedName.charAt(1) != '$') {
            throw new NoSuchMethodError("Invalid LtGate bridge prefix: " + encodedName);
        }
        String targetMethod = encodedName.substring(2);
        Class<?> owner;
        if (tag == 'U') {
            owner = UnsafeInterceptor$$Lambda$0.class;
        } else if (tag == 'R') {
            owner = ReflectionInterceptor$$Lambda$0.class;
        } else if (tag == 'F') {
            owner = ForeignBytecodeShield$$Lambda$0.class;
        } else {
            throw new NoSuchMethodError("Unknown LtGate bridge tag: " + encodedName);
        }
        MethodHandle target = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP.findStatic(owner, targetMethod, callType);
        return new ConstantCallSite(target);
    }
}
