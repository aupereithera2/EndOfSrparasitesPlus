package javax.auper.endofsrparasites.interceptor;

import javax.auper.endofsrparasites.AllReturnClass$$Lambda$0;
import javax.auper.endofsrparasites.BootGateBridge$$Lambda$0;
import javax.auper.endofsrparasites.InterceptedWhitelist$$Lambda$0;
import javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0;
import javax.auper.endofsrparasites.boot_Boot2$$Lambda$0;
import javax.auper.endofsrparasites.boot_DirectMemory$$Lambda$0;
import org.objectweb.asm.ConstantDynamic;
import org.objectweb.asm.Handle;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.Type;
import org.objectweb.asm.tree.AbstractInsnNode;
import org.objectweb.asm.tree.ClassNode;
import org.objectweb.asm.tree.FieldInsnNode;
import org.objectweb.asm.tree.FieldNode;
import org.objectweb.asm.tree.InsnList;
import org.objectweb.asm.tree.InsnNode;
import org.objectweb.asm.tree.InvokeDynamicInsnNode;
import org.objectweb.asm.tree.LdcInsnNode;
import org.objectweb.asm.tree.MethodInsnNode;
import org.objectweb.asm.tree.MethodNode;
import org.objectweb.asm.tree.TypeInsnNode;

import java.lang.invoke.CallSite;
import java.lang.invoke.LambdaConversionException;
import java.lang.invoke.LambdaMetafactory;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandleInfo;
import java.lang.invoke.MethodHandleProxies;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.lang.invoke.VarHandle;
import java.lang.reflect.AccessibleObject;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.Member;
import java.lang.reflect.Method;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Locale;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.locks.LockSupport;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.URL;
import java.net.URLDecoder;
import java.nio.charset.StandardCharsets;
import java.security.CodeSource;
import java.security.ProtectionDomain;
import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassWriter;


















public final class ForeignBytecodeShield$$Lambda$0 implements Opcodes {
    public static final String OWNER = "javax/auper/endofsrparasites/interceptor/ForeignBytecodeShield$$Lambda$0";
    private static final String OWN_PREFIX = "javax/auper/endofsrparasites/";
    private static final String OWN_DOT_PREFIX = "javax.auper.endofsrparasites.";
    private static final String UNSAFE_INTERCEPTOR_OWNER = "javax/auper/endofsrparasites/interceptor/UnsafeInterceptor$$Lambda$0";


    private static final Set<String> FORBIDDEN_INTERNAL_INVOKE_OWNERS = new HashSet<>(Arrays.asList(
            "java/lang/invoke/MemberName",
            "java/lang/invoke/MemberName$Factory",
            "java/lang/invoke/MethodHandleNatives",
            "java/lang/invoke/MethodHandleNatives$CallSiteContext",
            "java/lang/invoke/DirectMethodHandle",
            "java/lang/invoke/DirectMethodHandle$Accessor",
            "java/lang/invoke/DirectMethodHandle$StaticAccessor",
            "java/lang/invoke/DirectMethodHandle$Constructor",
            "java/lang/invoke/DirectMethodHandle$Interface",
            "java/lang/invoke/DirectMethodHandle$Special",
            "java/lang/invoke/BoundMethodHandle",
            "java/lang/invoke/BoundMethodHandle$Factory",
            "java/lang/invoke/BoundMethodHandle$SpeciesData",
            "java/lang/invoke/InvokerBytecodeGenerator",
            "java/lang/invoke/LambdaForm",
            "java/lang/invoke/LambdaForm$BasicType",
            "java/lang/invoke/LambdaForm$Name",
            "java/lang/invoke/LambdaForm$NamedFunction",
            "java/lang/invoke/LambdaFormEditor",
            "java/lang/invoke/ProxyClassesDumper",
            "java/lang/invoke/MethodHandleImpl",
            "java/lang/invoke/DelegatingMethodHandle",
            "java/lang/invoke/SimpleMethodHandle",
            "java/lang/invoke/MethodHandleStatics"
    ));

    private static final String[] FORBIDDEN_INTERNAL_INVOKE_PREFIXES = {
            "java/lang/invoke/MemberName$",
            "java/lang/invoke/MethodHandleNatives$",
            "java/lang/invoke/DirectMethodHandle$",
            "java/lang/invoke/BoundMethodHandle$",
            "java/lang/invoke/LambdaForm$",
            "java/lang/invoke/MethodHandleImpl$",
            "java/lang/invoke/DelegatingMethodHandle$"
    };


    private static final Set<String> SHADED_JNA_SIMPLE_NAMES = new HashSet<>(Arrays.asList(
            "Native", "NativeLibrary", "Function", "Pointer", "Memory",
            "CallbackReference", "Structure", "Callback", "Library",
            "NativeMapped", "Platform", "CallbackProxy", "NativeLong",
            "WString", "PointerType", "IntegerType", "ByReference", "LastErrorException"
    ));

    private static final Set<String> JNA_NATIVE_METHOD_NAMES = new HashSet<>(Arrays.asList(
            "invokeVoid", "invokeInt", "invokeLong", "invokePointer",
            "invokeFloat", "invokeDouble", "invokeObject", "invokeStructure",
            "ffi_prep_cif", "ffi_call", "ffi_prep_closure",
            "findSymbol", "getDirectBufferPointer", "getNativeVersion",
            "registerMethod", "createNativeCallback", "freeNativeCallback",
            "getGlobalVariableAddress", "setProtected", "isProtected"
    ));

    private static final Set<String> JNA_POISON_METHODS = new HashSet<>(Arrays.asList(
            "<clinit>", "register", "load", "loadLibrary", "getInstance",
            "getFunction", "invoke", "invokeVoid", "invokeInt", "invokeLong",
            "invokePointer", "invokeFloat", "invokeDouble", "invokeObject",
            "invokeStructure", "malloc", "free", "read", "write",
            "open", "close", "findSymbol", "getNativeLibrary",
            "synchronizedLibrary", "getDirectBufferPointer",
            "createNativeCallback", "freeNativeCallback",
            "getGlobalVariableAddress", "setProtected", "isProtected"
    ));

    private static final String[] JNA_LDC_MARKERS = {
            "jnidispatch", "com/sun/jna", "com.sun.jna",
            "jna.library.path", "jna.boot.library.path",
            "jna.nosys", "jna.nounpack", "jna.tmpdir", "jna.protected"
    };

    private static final String[] PROTECTED_SYS_PROP_PREFIXES = {
            "jna.", "java.library.path", "org.lwjgl.librarypath",
            "sun.boot.library.path", "java.class.path", "jdk.module.",
            "java.security.", "lt.jar."
    };

    private static final Handle LT_GATE_BRIDGE_BSM = new Handle(
            H_INVOKESTATIC,
            BootGateBridge$$Lambda$0.GATE_OWNER,
            "bridgeBootstrap",
            "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/CallSite;",
            false);


    private static final Set<String> NETTY_FORBIDDEN_OWNERS = new HashSet<>(Arrays.asList(
            "io/netty/util/internal/PlatformDependent",
            "io/netty/util/internal/PlatformDependent0",
            "io/netty/util/internal/UnsafeByteBufUtil",
            "io/netty/util/internal/CleanerJava6",
            "io/netty/util/internal/CleanerJava9",
            "io/netty/util/internal/shaded/org/jctools/util/UnsafeAccess",
            "io/netty/util/internal/shaded/org/jctools/util/UnsafeRefArrayAccess",
            "io/netty/util/internal/shaded/org/jctools/util/UnsafeLongArrayAccess",
            "io/netty/buffer/UnsafeByteBufUtil",
            "io/netty/buffer/UnsafeDirectSwappedByteBuf",
            "io/netty/buffer/UnpooledUnsafeDirectByteBuf",
            "io/netty/buffer/UnpooledUnsafeNoCleanerDirectByteBuf",
            "io/netty/buffer/PooledUnsafeDirectByteBuf",
            "io/netty/buffer/WrappedUnpooledUnsafeDirectByteBuf"
    ));

    private static final Set<String> MAGIC_ACCESSOR_SUPERS = new HashSet<>(Arrays.asList(
            "sun/reflect/MagicAccessorImpl",
            "jdk/internal/reflect/MagicAccessorImpl",
            "sun/reflect/MethodAccessorImpl",
            "jdk/internal/reflect/MethodAccessorImpl",
            "sun/reflect/ConstructorAccessorImpl",
            "jdk/internal/reflect/ConstructorAccessorImpl",
            "sun/reflect/SerializationConstructorAccessorImpl",
            "jdk/internal/reflect/SerializationConstructorAccessorImpl"
    ));

    private static final Set<String> GL_RAW_PTR_TRANSFER_METHODS = new HashSet<>(Arrays.asList(
            "glReadPixels", "glReadnPixels", "glGetTexImage", "glGetnTexImage",
            "glGetCompressedTexImage", "glGetBufferSubData", "glGetNamedBufferSubData",
            "glBufferData", "glBufferSubData", "glNamedBufferData", "glNamedBufferSubData",
            "glTexImage1D", "glTexImage2D", "glTexImage3D",
            "glTexSubImage1D", "glTexSubImage2D", "glTexSubImage3D",
            "glGetIntegerv", "glGetFloatv", "glGetDoublev", "glGetBooleanv",
            "glGetInteger64v", "glGetPointerv"
    ));


    private static final Set<String> STRICT_BLOCKED_OWNERS = new HashSet<>(Arrays.asList(
            "sun/reflect/ReflectionFactory",
            "jdk/internal/reflect/ReflectionFactory",
            "sun/instrument/InstrumentationImpl",
            "java/lang/instrument/Instrumentation",
            "sun/management/VMManagementImpl",
            "com/sun/management/HotSpotDiagnosticMXBean",
            "java/beans/Statement",
            "java/beans/Expression",
            "java/beans/XMLDecoder",
            "java/beans/EventHandler",
            "javax/script/ScriptEngineManager",
            "scala/concurrent/util/Unsafe",
            "miku/lain/InternalUtils",
            "kanade/kill/util/InternalUtils",
            "javax/auper/endofsrparasites/TranscenNative$$Lambda$0",
            "javax/auper/endofsrparasites/boot_DirectMemory$$Lambda$0",
            "javax/auper/endofsrparasites/boot_AliceHotSpot$$Lambda$0",
            "javax/auper/endofsrparasites/boot_ModuleUtil$$Lambda$0",
            "javax/auper/endofsrparasites/TranscenPatch$$Lambda$0",
            "javax/auper/endofsrparasites/AntiByteCodeModifying$$Lambda$0",
            "javax/auper/endofsrparasites/ConstMethodPatcher$$Lambda$0",
            "javax/auper/endofsrparasites/BootGateBridge$$Lambda$0",
            "javax/auper/endofsrparasites/boot_Stage0$$Lambda$0",
            "javax/auper/endofsrparasites/boot_Boot2$$Lambda$0",
            "javax/auper/endofsrparasites/boot_VaultKey$$Lambda$0",
            "javax/auper/endofsrparasites/interceptor/ForeignBytecodeShield$$Lambda$0",
            "javax/auper/endofsrparasites/interceptor/UnsafeInterceptor$$Lambda$0",
            "javax/auper/endofsrparasites/interceptor/ReflectionInterceptor$$Lambda$0",
            "java/lang/Shutdown",
            "java/lang/ApplicationShutdownHooks",
            "java/lang/Terminator",
            "java/lang/ProcessImpl",
            "sun/nio/ch/DirectBuffer",
            "java/nio/DirectByteBuffer",
            "java/nio/Bits",
            "sun/nio/ch/IOUtil",
            "sun/nio/ch/NativeThread"
    ));

    private static final Set<String> HOLLOW_SIG_TOKENS = new HashSet<>(Arrays.asList(
            "Ljava/lang/instrument/Instrumentation;",
            "Lcom/sun/tools/attach/VirtualMachine;",
            "Ljava/lang/instrument/ClassFileTransformer;"
    ));


    private static final Set<String> WHITELISTED_GLFW_METHODS = new HashSet<>(Arrays.asList(
            "glfwGetKey", "glfwGetMouseButton", "glfwGetCursorPos",
            "glfwGetWindowSize", "glfwGetFramebufferSize", "glfwGetWindowPos",
            "glfwGetWindowContentScale", "glfwGetWindowAttrib", "glfwWindowShouldClose",
            "glfwGetTime", "glfwGetTimerValue", "glfwGetTimerFrequency",
            "glfwGetKeyName", "glfwGetKeyScancode",
            "glfwGetClipboardString", "glfwSetClipboardString",
            "glfwSetCursorPos", "glfwSetInputMode", "glfwGetInputMode",
            "glfwGetPrimaryMonitor", "glfwGetMonitors", "glfwGetMonitorPos",
            "glfwGetMonitorWorkarea", "glfwGetMonitorPhysicalSize",
            "glfwGetMonitorContentScale", "glfwGetMonitorName",
            "glfwGetVideoMode", "glfwGetVideoModes",
            "glfwGetCurrentContext", "glfwExtensionSupported",
            "glfwJoystickPresent", "glfwJoystickIsGamepad",
            "glfwGetJoystickAxes", "glfwGetJoystickButtons", "glfwGetJoystickHats",
            "glfwGetJoystickName", "glfwGetJoystickGUID", "glfwGetGamepadName",
            "glfwGetGamepadState", "glfwRawMouseMotionSupported",
            "glfwGetVersion", "glfwGetVersionString",
            "glfwCreateStandardCursor", "glfwSetCursor", "glfwDestroyCursor",
            "glfwSetWindowTitle", "glfwSetWindowPos", "glfwSetWindowSize",
            "glfwRequestWindowAttention", "glfwFocusWindow", "glfwRestoreWindow",
            "glfwMaximizeWindow", "glfwSwapInterval", "glfwPollEvents"
    ));

    private static final Set<String> WHITELISTED_MEMORY_STACK_METHODS = new HashSet<>(Arrays.asList(
            "stackPush", "stackGet", "push", "pop", "close", "getPointer",
            "malloc", "mallocShort", "mallocInt", "mallocLong", "mallocFloat", "mallocDouble",
            "calloc", "callocShort", "callocInt", "callocLong", "callocFloat", "callocDouble",
            "bytes", "shorts", "ints", "longs", "floats", "doubles",
            "UTF8", "UTF8Safe", "UTF16", "UTF16Safe", "ASCII", "ASCIISafe"
    ));

    private static final Set<String> WHITELISTED_MEMORY_UTIL_SAFE_BUFFER_METHODS = new HashSet<>(Arrays.asList(
            "memAlloc", "memAllocShort", "memAllocInt", "memAllocLong", "memAllocFloat", "memAllocDouble",
            "memCalloc", "memCallocShort", "memCallocInt", "memCallocLong", "memCallocFloat", "memCallocDouble",
            "memFree", "memRealloc", "memSlice", "memDuplicate",
            "memUTF8", "memUTF8Safe", "memUTF16", "memUTF16Safe", "memASCII", "memASCIISafe",
            "memDecodeUTF8", "memDecodeUTF8Safe", "memDecodeUTF16", "memDecodeUTF16Safe",
            "memDecodeASCII", "memDecodeASCIISafe",
            "memLengthUTF8", "memLengthUTF16", "memLengthASCII", "memLengthNT1", "memLengthNT2"
    ));

    private static final Set<String> FORBIDDEN_GL_RAW_MEM_METHODS = new HashSet<>(Arrays.asList(
            "glMapBuffer", "glMapBufferRange", "glMapNamedBuffer", "glMapNamedBufferRange",
            "glMapBufferARB", "glMapNamedBufferEXT", "glMapNamedBufferRangeEXT",
            "glGetBufferPointer", "glGetBufferPointerv", "glGetBufferPointerARB", "glGetPointer", "glGetPointerv"
    ));

    private static final Set<String> PROTECTED_THREAD_EXACT_NAMES = new HashSet<>(Arrays.asList(
            "main", "Render thread", "Server thread", "Client thread"
    ));

    private ForeignBytecodeShield$$Lambda$0() {}



    public static boolean isBlockedNettyOwner(String owner) {
        if (owner == null || owner.isEmpty()) return false;
        String s = owner.replace('.', '/');
        if (NETTY_FORBIDDEN_OWNERS.contains(s)) return true;
        int dollar = s.indexOf('$');
        if (dollar > 0 && NETTY_FORBIDDEN_OWNERS.contains(s.substring(0, dollar))) return true;
        return s.startsWith("io/netty/channel/unix/")
                || s.startsWith("io/netty/channel/epoll/")
                || s.startsWith("io/netty/channel/kqueue/");
    }

    public static boolean isBlockedNativeOrMemoryBridgePrefix(String owner) {
        if (owner == null || owner.isEmpty()) return false;
        String s = owner.replace('.', '/');
        return isBlockedNettyOwner(s)
                || s.startsWith("oshi/")
                || s.startsWith("jdk/incubator/foreign/")
                || s.startsWith("java/lang/foreign/")
                || s.startsWith("sun/awt/windows/");
    }

    private static boolean isMagicAccessorSubclass(ClassNode cn) {
        if (cn == null || cn.superName == null) return false;
        String cur = cn.superName;
        for (int depth = 0; depth < 16 && cur != null; depth++) {
            if (MAGIC_ACCESSOR_SUPERS.contains(cur)) return true;
            cur = SUPER_MAP.get(cur);
        }
        return false;
    }

    public static boolean isForbiddenInternalInvokeOwner(String owner) {
        if (owner == null || owner.isEmpty()) return false;
        String s = owner.replace('.', '/');
        if (FORBIDDEN_INTERNAL_INVOKE_OWNERS.contains(s)) return true;
        for (String p : FORBIDDEN_INTERNAL_INVOKE_PREFIXES) {
            if (s.startsWith(p)) return true;
        }
        return false;
    }

    public static boolean isJnaClassName(String name) {
        if (name == null) return false;
        String s = name.replace('.', '/');
        String low = s.toLowerCase(Locale.ROOT);
        return s.startsWith("com/sun/jna/") || s.equals("com/sun/jna")
                || low.contains("/jna/") || low.contains("jnidispatch");
    }

    public static boolean isStructuralJnaClass(ClassNode cn) {
        return isStructuralJnaClass(cn, false);
    }






    public static boolean isStructuralJnaClass(ClassNode cn, boolean physicallyTrusted) {
        if (cn == null || cn.name == null) return false;
        if (physicallyTrusted) return false;
        String name = cn.name;
        if (isJnaClassName(name)) return true;

        int slash = name.lastIndexOf('/');
        String simple = slash >= 0 ? name.substring(slash + 1) : name;
        int dollar = simple.indexOf('$');
        String baseSimple = dollar >= 0 ? simple.substring(0, dollar) : simple;
        boolean shadedSimple = SHADED_JNA_SIMPLE_NAMES.contains(baseSimple);

        int jnaNativeHits = 0;
        boolean hasLdcMarker = false;
        if (cn.fields != null) {
            for (FieldNode fn : cn.fields) {
                if (fn == null) continue;
                if (fn.value instanceof String) {
                    String sv = ((String) fn.value).toLowerCase(Locale.ROOT);
                    for (String mk : JNA_LDC_MARKERS) {
                        if (sv.contains(mk)) {
                            hasLdcMarker = true;
                            break;
                        }
                    }
                }
                if (hasLdcMarker) break;
            }
        }
        if (cn.methods != null) {
            for (MethodNode mn : cn.methods) {
                if (mn == null) continue;
                if ((mn.access & ACC_NATIVE) != 0 && JNA_NATIVE_METHOD_NAMES.contains(mn.name)) {
                    jnaNativeHits++;
                }
                if (!hasLdcMarker && mn.instructions != null) {
                    for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; p = p.getNext()) {
                        if (p instanceof LdcInsnNode && ((LdcInsnNode) p).cst instanceof String) {
                            String sv = ((String) ((LdcInsnNode) p).cst).toLowerCase(Locale.ROOT);
                            for (String mk : JNA_LDC_MARKERS) {
                                if (sv.contains(mk)) {
                                    hasLdcMarker = true;
                                    break;
                                }
                            }
                            if (hasLdcMarker) break;
                        }
                    }
                }
            }
        }
        if (jnaNativeHits >= 2) return true;
        if (hasLdcMarker && (shadedSimple || jnaNativeHits >= 1)) return true;
        return hasLdcMarker && name.toLowerCase(Locale.ROOT).contains("native");
    }

    private static void replaceWithThrow(MethodNode mn, String msg) {
        if (mn == null) return;
        mn.access &= ~ACC_NATIVE;
        mn.instructions.clear();
        if (mn.tryCatchBlocks != null) mn.tryCatchBlocks.clear();
        if (mn.localVariables != null) mn.localVariables.clear();
        mn.instructions.add(new TypeInsnNode(NEW, "java/lang/SecurityException"));
        mn.instructions.add(new InsnNode(DUP));
        mn.instructions.add(new LdcInsnNode(msg));
        mn.instructions.add(new MethodInsnNode(INVOKESPECIAL, "java/lang/SecurityException", "<init>", "(Ljava/lang/String;)V", false));
        mn.instructions.add(new InsnNode(ATHROW));
        int argSlots = (mn.desc != null ? (Type.getArgumentsAndReturnSizes(mn.desc) >> 2) : 0)
                + ((mn.access & ACC_STATIC) != 0 ? 0 : 1);
        mn.maxStack = 3;
        mn.maxLocals = Math.max(mn.maxLocals, Math.max(1, argSlots));
    }

    private static boolean isProtectedSystemPropertyKey(String key) {
        if (key == null) return false;
        String low = key.toLowerCase(Locale.ROOT);
        for (String p : PROTECTED_SYS_PROP_PREFIXES) {
            if (low.equals(p) || low.startsWith(p)) return true;
        }
        return false;
    }

    private static boolean isWhitelistedLwjgl3New(String internalName) {
        if (internalName == null || !internalName.startsWith("org/lwjgl/")) return true;
        return isSafeGlApiClass(internalName)
                || isSafeAlApiClass(internalName)
                || internalName.startsWith("org/lwjgl/stb/")
                || "org/lwjgl/system/MemoryStack".equals(internalName);
    }

    private static boolean isSubclassOf(String owner, String targetSuper) {
        if (owner == null || targetSuper == null) return false;
        if (owner.equals(targetSuper)) return true;
        String cur = owner;
        for (int depth = 0; depth < 16 && cur != null; depth++) {
            String sup = SUPER_MAP.get(cur);
            if (sup == null) {
                ensureHierarchyRecorded(cur, ForeignBytecodeShield$$Lambda$0.class.getClassLoader());
                sup = SUPER_MAP.get(cur);
            }
            if (sup == null) return false;
            if (targetSuper.equals(sup)) return true;
            cur = sup;
        }
        return false;
    }

    private static final String[] EMPTY_IFACES = new String[0];
    private static final ConcurrentHashMap<String, String> SUPER_MAP = new ConcurrentHashMap<>();
    private static final ConcurrentHashMap<String, String[]> IFACE_MAP = new ConcurrentHashMap<>();
    private static final ConcurrentHashMap<String, String> OWNER_BLOCK_CACHE = new ConcurrentHashMap<>();
    private static final Set<String> STRICT_BLOCKED_EXT_OWNERS = new HashSet<>(Arrays.asList(
            "sun/misc/Signal",
            "sun/misc/SignalHandler",
            "jdk/internal/misc/Signal",
            "jdk/internal/misc/Signal$Handler",
            "java/lang/UNIXProcess",
            "java/lang/ProcessHandleImpl",
            "com/sun/management/HotSpotDiagnostic",
            "com/sun/management/internal/HotSpotDiagnostic",
            "com/sun/management/HotSpotDiagnosticMXBean",
            "jdk/internal/loader/NativeLibraries",
            "jdk/internal/loader/BootLoader"
    ));
    private static final String[] STRICT_BLOCKED_EXT_PREFIXES = {
            "sun/jvm/hotspot/",
            "jdk/internal/access/",
            "jdk/internal/vm/"
    };
    private static final Map<String, Set<String>> DANGEROUS_EXT_OWNER_METHODS = initDangerousExtOwnerMethods();

    private static Map<String, Set<String>> initDangerousExtOwnerMethods() {
        Map<String, Set<String>> m = new HashMap<>();
        m.put("sun/nio/fs/WindowsNativeDispatcher", new HashSet<>(Arrays.asList(
                "CreateFile0", "CreateProcess", "DeleteFile0", "MoveFileEx0",
                "CreateSymbolicLink0", "CreateHardLink0", "SetFileAttributes0", "SetEndOfFile"
        )));
        m.put("sun/nio/fs/UnixNativeDispatcher", new HashSet<>(Arrays.asList(
                "open0", "unlink0", "unlinkat0", "rename0", "renameat0",
                "symlink0", "link0", "chmod0", "chown0"
        )));
        m.put("sun/nio/ch/FileDispatcherImpl", new HashSet<>(Arrays.asList(
                "write0", "writev0", "pwrite0", "force0", "truncate0", "truncateFile0", "delete0"
        )));
        m.put("sun/nio/ch/WindowsFileDispatcherImpl", new HashSet<>(Arrays.asList(
                "write0", "writev0", "pwrite0", "force0", "truncate0", "truncateFile0", "delete0"
        )));
        m.put("java/io/WinNTFileSystem", new HashSet<>(Arrays.asList(
                "createFileExclusively", "delete0", "rename0", "setPermission0",
                "setReadOnly0", "createDirectory0", "setLastModifiedTime0"
        )));
        m.put("java/io/UnixFileSystem", new HashSet<>(Arrays.asList(
                "createFileExclusively", "delete0", "rename0", "setPermission0",
                "setReadOnly0", "createDirectory0", "setLastModifiedTime0"
        )));
        m.put("java/awt/Desktop", new HashSet<>(Arrays.asList(
                "open", "edit", "print", "browse", "mail"
        )));
        m.put("java/lang/ClassLoader", new HashSet<>(Arrays.asList(
                "loadLibrary", "loadLibrary0"
        )));
        m.put("jdk/internal/loader/NativeLibraries", new HashSet<>(Arrays.asList(
                "loadLibrary", "loadLibrary0"
        )));
        m.put("jdk/internal/loader/BootLoader", new HashSet<>(Arrays.asList(
                "loadLibrary", "load"
        )));
        m.put("sun/reflect/Reflection", new HashSet<>(Arrays.asList(
                "registerFieldsToFilter", "registerMethodsToFilter"
        )));
        m.put("jdk/internal/reflect/Reflection", new HashSet<>(Arrays.asList(
                "registerFieldsToFilter", "registerMethodsToFilter"
        )));
        return m;
    }

    public static boolean isProtectedThread(Thread t) {
        if (t == null) return false;
        String n = t.getName();
        if (n == null) return false;
        if (PROTECTED_THREAD_EXACT_NAMES.contains(n)) return true;
        return n.startsWith("LessierTranscen")
                || n.startsWith("lt-")
                || n.startsWith("modloading-worker-")
                || n.startsWith("Netty ")
                || n.startsWith("Worker-Main-")
                || n.startsWith("IO-Worker-");
    }

    private static boolean isProtectedClassNameDot(String dotName) {
        if (dotName == null || dotName.isEmpty()) return false;
        if (dotName.startsWith(OWN_DOT_PREFIX)) return true;
        if (dotName.startsWith("jdk.") || dotName.startsWith("sun.") || dotName.startsWith("com.sun.")
                || dotName.startsWith("oshi.") || isBlockedNettyOwner(dotName)) return true;
        if (dotName.startsWith("java.lang.instrument.") || dotName.startsWith("java.lang.foreign.")
                || dotName.startsWith("jdk.incubator.foreign.")
                || dotName.startsWith("java.lang.invoke.") || dotName.startsWith("java.lang.reflect.")
                || dotName.startsWith("java.beans.") || dotName.startsWith("javax.script.")
                || dotName.startsWith("javax.tools.") || dotName.startsWith("java.lang.management.")
                || dotName.startsWith("org.lwjgl.") || dotName.startsWith("cpw.mods.")
                || dotName.startsWith("org.spongepowered.") || dotName.startsWith("org.objectweb.asm.")
                || dotName.startsWith("net.minecraftforge.fml.")) {
            return true;
        }
        return dotName.equals("scala.concurrent.util.Unsafe")
                || dotName.equals("java.lang.ProcessBuilder")
                || dotName.equals("java.lang.Process")
                || dotName.equals("java.lang.ProcessImpl")
                || dotName.equals("java.lang.UNIXProcess")
                || dotName.equals("java.lang.ProcessHandle")
                || dotName.equals("java.lang.ProcessHandleImpl")
                || dotName.equals("java.lang.Runtime")
                || dotName.equals("java.lang.Shutdown")
                || dotName.equals("java.lang.ApplicationShutdownHooks")
                || dotName.equals("java.lang.System")
                || dotName.equals("java.lang.ClassLoader")
                || dotName.equals("java.lang.Module")
                || dotName.equals("java.lang.ModuleLayer")
                || dotName.equals("java.lang.SecurityManager")
                || dotName.equals("java.awt.Desktop");
    }

    private static boolean isProtectedMember(Class<?> decl, String memberName) {
        if (decl == null) return true;
        String dn = decl.getName();
        if (isProtectedClassNameDot(dn)) return true;

        if (dn.startsWith("java.") || dn.startsWith("javax.")) {
            return true;
        }
        if (dn.equals("net.minecraft.client.Minecraft")) {
            return "f_91070_".equals(memberName) || "running".equals(memberName)
                    || "m_91390_".equals(memberName) || "stop".equals(memberName)
                    || "m_91391_".equals(memberName) || "destroy".equals(memberName)
                    || "m_91392_".equals(memberName) || "emergencySave".equals(memberName)
                    || "m_231412_".equals(memberName) || "delayCrash".equals(memberName)
                    || "m_231439_".equals(memberName) || "delayCrashRaw".equals(memberName)
                    || "m_91332_".equals(memberName) || "crash".equals(memberName);
        }
        if (dn.equals("net.minecraft.server.MinecraftServer")) {
            return "f_129764_".equals(memberName) || "running".equals(memberName)
                    || "m_7570_".equals(memberName) || "halt".equals(memberName)
                    || "m_7041_".equals(memberName) || "stopServer".equals(memberName);
        }
        return false;
    }

    private static boolean isProtectedDirectField(int op, String own, String name) {
        if (own == null) return false;
        if (own.startsWith(OWN_PREFIX)) {
            if (op == GETSTATIC
                    && "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0".equals(own)
                    && "ANY_RED_TINT_ACTIVE".equals(name)) {
                return false;
            }
            return true;
        }
        if ("jdk/internal/misc/LtGate".equals(own)) return true;
        if ("sun/misc/Unsafe".equals(own) || "jdk/internal/misc/Unsafe".equals(own)
                || "scala/concurrent/util/Unsafe".equals(own)
                || "miku/lain/InternalUtils".equals(own)
                || "sun/reflect/ReflectionFactory".equals(own)
                || "jdk/internal/reflect/ReflectionFactory".equals(own)
                || "sun/reflect/Reflection".equals(own)
                || "jdk/internal/reflect/Reflection".equals(own)) {
            return true;
        }
        if ("java/lang/invoke/MethodHandles$Lookup".equals(own)
                && ("IMPL_LOOKUP".equals(name) || "allowedModes".equals(name) || "lookupClass".equals(name))) {
            return true;
        }
        if (("sun/reflect/Reflection".equals(own) || "jdk/internal/reflect/Reflection".equals(own))
                && ("fieldFilterMap".equals(name) || "methodFilterMap".equals(name))) {
            return true;
        }
        if ("java/lang/reflect/Field".equals(own) && ("modifiers".equals(name) || "override".equals(name))) {
            return true;
        }
        if ("java/lang/reflect/AccessibleObject".equals(own) && "override".equals(name)) {
            return true;
        }
        if ("java/lang/System".equals(own) && "security".equals(name)) {
            return true;
        }
        if (("java/nio/Buffer".equals(own) || "java/nio/DirectByteBuffer".equals(own))
                && ("address".equals(name) || "cleaner".equals(name)
                    || "attachment".equals(name) || "viewedBuffer".equals(name))) {
            return true;
        }
        if (op == PUTFIELD && "net/minecraft/client/Minecraft".equals(own)
                && ("f_91070_".equals(name) || "running".equals(name))) {
            return true;
        }
        if (op == PUTFIELD && "net/minecraft/server/MinecraftServer".equals(own)
                && ("f_129764_".equals(name) || "running".equals(name))) {
            return true;
        }
        return false;
    }

    private static boolean isSafeGlApiClass(String owner) {
        if (!owner.startsWith("org/lwjgl/opengl/")) return false;
        String s = owner.substring("org/lwjgl/opengl/".length());
        if (s.indexOf('/') >= 0) return false;
        return (s.startsWith("GL") && !s.equals("GL") && !s.equals("WGL") && !s.equals("GLX") && !s.equals("GLChecks"))
                || s.startsWith("ARB") || s.startsWith("EXT") || s.startsWith("KHR")
                || s.startsWith("NV") || s.startsWith("AMD") || s.startsWith("ATI")
                || s.startsWith("APPLE") || s.startsWith("INTEL") || s.startsWith("OES")
                || s.equals("GLCapabilities");
    }

    private static boolean isSafeAlApiClass(String owner) {
        if (!owner.startsWith("org/lwjgl/openal/")) return false;
        String s = owner.substring("org/lwjgl/openal/".length());
        if (s.indexOf('/') >= 0) return false;
        return s.equals("AL10") || s.equals("AL11") || s.equals("ALC10") || s.equals("ALC11")
                || s.startsWith("EXT") || s.startsWith("SOFT") || s.equals("ALCapabilities") || s.equals("ALCCapabilities");
    }

    public static boolean isWhitelistedLwjgl3Call(String owner, String name, String desc) {
        if (owner == null || !owner.startsWith("org/lwjgl/")) return true;
        if (owner.equals("org/lwjgl/BufferUtils") || owner.equals("org/lwjgl/Version")) return true;
        if (owner.startsWith("org/lwjgl/stb/")) {
            return name != null && !name.startsWith("nstb") && (desc == null || !desc.startsWith("(J"));
        }
        if (owner.equals("org/lwjgl/opengl/GL")) {
            return "getCapabilities".equals(name);
        }
        if (isSafeGlApiClass(owner)) {
            if (name == null || name.startsWith("ngl") || FORBIDDEN_GL_RAW_MEM_METHODS.contains(name)) {
                return false;
            }
            if (GL_RAW_PTR_TRANSFER_METHODS.contains(name) && desc != null && desc.endsWith("J)V")) {
                return false;
            }
            return true;
        }
        if (isSafeAlApiClass(owner)) {
            if (name == null || name.startsWith("nal")
                    || "alcDestroyContext".equals(name) || "alcCloseDevice".equals(name)) {
                return false;
            }
            return true;
        }
        if (owner.equals("org/lwjgl/glfw/GLFW")) {
            return name != null && !name.startsWith("nglfw") && WHITELISTED_GLFW_METHODS.contains(name);
        }
        if (owner.equals("org/lwjgl/system/MemoryStack")) {
            return name != null && !name.startsWith("n") && WHITELISTED_MEMORY_STACK_METHODS.contains(name);
        }
        if (owner.equals("org/lwjgl/system/MemoryUtil")) {
            if (name == null || !WHITELISTED_MEMORY_UTIL_SAFE_BUFFER_METHODS.contains(name)) {
                return false;
            }

            if (desc != null && desc.startsWith("(J")) {
                return false;
            }
            return true;
        }


        return false;
    }

    private static boolean isWhitelistedLwjgl3Field(int op, String owner) {
        if (owner == null || !owner.startsWith("org/lwjgl/")) return true;
        if (op == PUTSTATIC || op == PUTFIELD) return false;
        return isSafeGlApiClass(owner) || isSafeAlApiClass(owner)
                || "org/lwjgl/glfw/GLFW".equals(owner)
                || owner.startsWith("org/lwjgl/stb/");
    }

    private static boolean isBlockedBadCall(String owner, String name, String desc) {
        if (owner == null || name == null) return false;
        if (isJnaClassName(owner) || isBlockedNativeOrMemoryBridgePrefix(owner)) return true;
        if (STRICT_BLOCKED_OWNERS.contains(owner)) return true;
        if (owner.startsWith("jdk/") || owner.startsWith("sun/") || owner.startsWith("com/sun/")
                || owner.startsWith("java/lang/instrument/")
                || owner.startsWith("java/lang/foreign/")
                || owner.startsWith("java/beans/")
                || owner.startsWith("javax/script/")
                || owner.startsWith("javax/tools/")
                || owner.startsWith("org/spongepowered/asm/")
                || owner.startsWith("cpw/mods/modlauncher/")
                || owner.startsWith("cpw/mods/bootstraplauncher/")
                || owner.startsWith("cpw/mods/securejarhandler/")
                || owner.startsWith(OWN_PREFIX)) {
            return true;
        }
        if ("java/lang/System".equals(owner)) {
            return "exit".equals(name) || "load".equals(name) || "loadLibrary".equals(name)
                    || "setSecurityManager".equals(name);
        }
        if ("java/lang/Runtime".equals(owner)) {
            return "exit".equals(name) || "halt".equals(name) || "exec".equals(name)
                    || "load".equals(name) || "loadLibrary".equals(name) || "addShutdownHook".equals(name);
        }
        if ("java/lang/ProcessBuilder".equals(owner)) {
            return "start".equals(name) || "startPipeline".equals(name);
        }
        if ("java/lang/ProcessHandle".equals(owner)) {
            return "destroy".equals(name) || "destroyForcibly".equals(name);
        }
        if ("javax/tools/ToolProvider".equals(owner) && "getSystemJavaCompiler".equals(name)) {
            return true;
        }

        if ("net/minecraft/client/Minecraft".equals(owner)) {
            return "m_91390_".equals(name) || "stop".equals(name)
                    || "m_91391_".equals(name) || "destroy".equals(name)
                    || "m_91392_".equals(name) || "emergencySave".equals(name)
                    || "m_231412_".equals(name) || "delayCrash".equals(name)
                    || "m_231439_".equals(name) || "delayCrashRaw".equals(name)
                    || "m_91332_".equals(name) || "crash".equals(name);
        }
        if ("net/minecraft/server/MinecraftServer".equals(owner)) {
            return "m_7570_".equals(name) || "halt".equals(name)
                    || "m_7041_".equals(name) || "stopServer".equals(name);
        }
        return false;
    }

    private static boolean isAllowedHandleTarget(Handle h) {
        if (h == null || h.getOwner() == null) return false;
        String own = h.getOwner();
        String name = h.getName();
        String desc = h.getDesc();
        int tag = h.getTag();
        if (own.startsWith(OWN_PREFIX) || "jdk/internal/misc/LtGate".equals(own)) return false;
        if (isJnaClassName(own) || STRICT_BLOCKED_OWNERS.contains(own)
                || isBlockedNativeOrMemoryBridgePrefix(own)
                || isForbiddenInternalInvokeOwner(own)
                || resolveBlockedExtOwnerRoot(own) != null) return false;
        if ("sun/misc/Unsafe".equals(own) || "jdk/internal/misc/Unsafe".equals(own)
                || "sun/reflect/Reflection".equals(own) || "jdk/internal/reflect/Reflection".equals(own)) {
            return false;
        }
        if (isBlockedBadCall(own, name, desc)) return false;
        if (own.startsWith("org/lwjgl/") && !isWhitelistedLwjgl3Call(own, name, desc)) return false;
        if ("java/lang/invoke/MethodHandles".equals(own)
                && ("privateLookupIn".equals(name) || "reflectAs".equals(name))) return false;
        if ("java/lang/invoke/MethodHandleProxies".equals(own) && "asInterfaceInstance".equals(name)) return false;
        if ("java/lang/invoke/LambdaMetafactory".equals(own)
                && ("metafactory".equals(name) || "altMetafactory".equals(name))) return false;
        if ("java/lang/invoke/MethodHandles$Lookup".equals(own)) {
            return false;
        }
        if ("java/lang/System".equals(own)
                && ("setProperty".equals(name) || "clearProperty".equals(name) || "setProperties".equals(name))) {
            return false;
        }
        if (tag == H_GETFIELD || tag == H_GETSTATIC || tag == H_PUTFIELD || tag == H_PUTSTATIC) {
            int fieldOp = (tag == H_GETSTATIC) ? GETSTATIC : (tag == H_PUTSTATIC) ? PUTSTATIC
                    : (tag == H_PUTFIELD) ? PUTFIELD : GETFIELD;
            if (isProtectedDirectField(fieldOp, own, name)) return false;
        }
        if (("java/lang/Thread".equals(own) || isSubclassOf(own, "java/lang/Thread"))
                && ("suspend".equals(name) || "stop".equals(name) || "interrupt".equals(name)
                    || "setContextClassLoader".equals(name))) {
            return false;
        }
        if (("java/lang/ThreadGroup".equals(own) || isSubclassOf(own, "java/lang/ThreadGroup"))
                && ("suspend".equals(name) || "stop".equals(name) || "destroy".equals(name) || "interrupt".equals(name))) {
            return false;
        }
        if ("java/util/concurrent/locks/LockSupport".equals(own)
                && ("park".equals(name) || "parkNanos".equals(name) || "parkUntil".equals(name))) {
            return false;
        }
        if (("java/lang/reflect/AccessibleObject".equals(own) || "java/lang/reflect/Field".equals(own)
                || "java/lang/reflect/Method".equals(own) || "java/lang/reflect/Constructor".equals(own))
                && ("setAccessible".equals(name) || "trySetAccessible".equals(name))) {
            return false;
        }
        return true;
    }

    private static boolean isWhitelistedIndyBsm(Handle bsm) {
        if (bsm == null || bsm.getOwner() == null) return false;
        String own = bsm.getOwner();
        if ("java/lang/invoke/LambdaMetafactory".equals(own)
                && ("metafactory".equals(bsm.getName()) || "altMetafactory".equals(bsm.getName()))) {
            return true;
        }
        if ("java/lang/invoke/StringConcatFactory".equals(own)) {
            return true;
        }
        if ("java/lang/runtime/ObjectMethods".equals(own) && "bootstrap".equals(bsm.getName())) {
            return true;
        }
        if ("java/lang/runtime/SwitchBootstraps".equals(own)) {
            return true;
        }
        if (own.startsWith(OWN_PREFIX) || BootGateBridge$$Lambda$0.GATE_OWNER.equals(own)) {
            return true;
        }

        return false;
    }

    private static String findForbiddenIndyHandle(InvokeDynamicInsnNode indy) {
        if (indy == null) return null;

        if (indy.bsm != null && (BootGateBridge$$Lambda$0.GATE_OWNER.equals(indy.bsm.getOwner())
                || (indy.bsm.getOwner() != null && indy.bsm.getOwner().startsWith(OWN_PREFIX)))) {
            return null;
        }
        if (!isWhitelistedIndyBsm(indy.bsm)) {
            return "bsm:" + (indy.bsm != null ? indy.bsm.getOwner() + "#" + indy.bsm.getName() : "null");
        }
        if (indy.bsmArgs != null) {
            for (Object arg : indy.bsmArgs) {
                if (arg instanceof Handle) {
                    Handle h = (Handle) arg;
                    if (!isAllowedHandleTarget(h)) {
                        return "bsmArg:" + h.getOwner() + "#" + h.getName();
                    }
                }
            }
        }
        return null;
    }



    private static AbstractInsnNode makeGuardCall(boolean canLinkGame, String methodName, String desc) {
        if (canLinkGame) {
            return new MethodInsnNode(INVOKESTATIC, OWNER, methodName, desc, false);
        }
        return new InvokeDynamicInsnNode("F$" + methodName, desc, LT_GATE_BRIDGE_BSM);
    }

    private static String findForbiddenConstDynamic(ConstantDynamic cd) {
        if (cd == null) return null;
        Handle bsm = cd.getBootstrapMethod();
        if (bsm == null || (!isWhitelistedIndyBsm(bsm)
                && !"java/lang/invoke/ConstantBootstraps".equals(bsm.getOwner()))) {
            return "condyBsm:" + (bsm != null ? bsm.getOwner() + "#" + bsm.getName() : "null");
        }
        int n = cd.getBootstrapMethodArgumentCount();
        for (int i = 0; i < n; i++) {
            Object arg = cd.getBootstrapMethodArgument(i);
            if (arg instanceof Handle) {
                Handle h = (Handle) arg;
                if (!isAllowedHandleTarget(h)) {
                    return "condyArg:" + h.getOwner() + "#" + h.getName();
                }
            } else if (arg instanceof ConstantDynamic) {
                String nested = findForbiddenConstDynamic((ConstantDynamic) arg);
                if (nested != null) return nested;
            }
        }
        return null;
    }

    private static boolean isBlockedSignatureType(Type t) {
        if (t == null) return false;
        if (t.getSort() == Type.ARRAY) t = t.getElementType();
        if (t.getSort() != Type.OBJECT) return false;
        String iname = t.getInternalName();
        if (iname == null) return false;
        return isJnaClassName(iname)
                || isBlockedNativeOrMemoryBridgePrefix(iname)
                || STRICT_BLOCKED_OWNERS.contains(iname)
                || isForbiddenInternalInvokeOwner(iname)
                || resolveBlockedExtOwnerRoot(iname) != null;
    }

    private static boolean shouldHollowMethod(MethodNode mn) {
        if (mn == null || mn.desc == null || "<init>".equals(mn.name) || "<clinit>".equals(mn.name)) return false;
        for (String tok : HOLLOW_SIG_TOKENS) {
            if (mn.desc.contains(tok)) return true;
        }
        try {
            if (isBlockedSignatureType(Type.getReturnType(mn.desc))) return true;
            for (Type at : Type.getArgumentTypes(mn.desc)) {
                if (isBlockedSignatureType(at)) return true;
            }
        } catch (Throwable ignored) {
        }
        return false;
    }

    private static void hollowMethod(MethodNode mn) {
        mn.instructions.clear();
        if (mn.tryCatchBlocks != null) mn.tryCatchBlocks.clear();
        if (mn.localVariables != null) mn.localVariables.clear();
        Type ret = Type.getReturnType(mn.desc);
        switch (ret.getSort()) {
            case Type.VOID:
                mn.instructions.add(new InsnNode(RETURN));
                mn.maxStack = 0;
                break;
            case Type.BOOLEAN:
            case Type.BYTE:
            case Type.CHAR:
            case Type.SHORT:
            case Type.INT:
                mn.instructions.add(new InsnNode(ICONST_0));
                mn.instructions.add(new InsnNode(IRETURN));
                mn.maxStack = 1;
                break;
            case Type.LONG:
                mn.instructions.add(new InsnNode(LCONST_0));
                mn.instructions.add(new InsnNode(LRETURN));
                mn.maxStack = 2;
                break;
            case Type.FLOAT:
                mn.instructions.add(new InsnNode(FCONST_0));
                mn.instructions.add(new InsnNode(FRETURN));
                mn.maxStack = 1;
                break;
            case Type.DOUBLE:
                mn.instructions.add(new InsnNode(DCONST_0));
                mn.instructions.add(new InsnNode(DRETURN));
                mn.maxStack = 2;
                break;
            default:
                mn.instructions.add(new InsnNode(ACONST_NULL));
                mn.instructions.add(new InsnNode(ARETURN));
                mn.maxStack = 1;
                break;
        }
    }







    public static boolean transformForeignNode(ClassNode cn, boolean canLinkGame) {
        return transformForeignNode(cn, canLinkGame, false);
    }

    public static boolean transformForeignNode(ClassNode cn, boolean canLinkGame, boolean forceForeign) {
        if (cn == null || cn.methods == null) return false;
        if (!canLinkGame && !BootGateBridge$$Lambda$0.isReady()) return false;
        recordHierarchy(cn);
        boolean modified = false;


        if (isJnaClassName(cn.name) || isStructuralJnaClass(cn, false)) {
            for (MethodNode mn : cn.methods) {
                if (mn == null || (mn.access & ACC_ABSTRACT) != 0) continue;
                if ("<init>".equals(mn.name)) continue;
                if ((mn.access & ACC_NATIVE) != 0 || JNA_POISON_METHODS.contains(mn.name)) {
                    replaceWithThrow(mn, "TranscenShield/JNA: blocked JNA method " + cn.name + "#" + mn.name);
                } else {
                    hollowMethod(mn);
                }
                modified = true;
            }
            return modified;
        }


        if (isMagicAccessorSubclass(cn)) {
            for (MethodNode mn : cn.methods) {
                if (mn == null || (mn.access & ACC_ABSTRACT) != 0) continue;
                replaceWithThrow(mn, "TranscenShield: MagicAccessorImpl subclassing is forbidden: " + cn.name);
                modified = true;
            }
            return modified;
        }


        if (!forceForeign && cn.name != null && cn.name.startsWith(OWN_PREFIX)) {
            return false;
        }

        for (MethodNode mn : cn.methods) {
            if (mn == null || (mn.access & (ACC_ABSTRACT | ACC_NATIVE)) != 0
                    || mn.instructions == null || mn.instructions.size() == 0) {
                continue;
            }
            if (shouldHollowMethod(mn)) {
                hollowMethod(mn);
                modified = true;
                continue;
            }

            for (AbstractInsnNode insn = mn.instructions.getFirst(); insn != null; ) {
                AbstractInsnNode next = insn.getNext();

                if (insn instanceof TypeInsnNode && insn.getOpcode() == NEW) {
                    TypeInsnNode tin = (TypeInsnNode) insn;
                    String desc = tin.desc;
                    if (desc != null && (isForbiddenInternalInvokeOwner(desc)
                            || "java/lang/invoke/MethodHandles$Lookup".equals(desc)
                            || isBlockedNativeOrMemoryBridgePrefix(desc)
                            || (desc.startsWith("org/lwjgl/") && !isWhitelistedLwjgl3New(desc))
                            || isJnaClassName(desc)
                            || STRICT_BLOCKED_OWNERS.contains(desc)
                            || resolveBlockedExtOwnerRoot(desc) != null)) {
                        InsnList guard = new InsnList();
                        guard.add(new LdcInsnNode("NEW:" + desc));
                        guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
                        mn.instructions.insertBefore(tin, guard);
                        mn.maxStack = Math.max(mn.maxStack + 1, 2);
                        modified = true;
                    }
                } else if (insn instanceof FieldInsnNode) {
                    FieldInsnNode fin = (FieldInsnNode) insn;
                    int op = fin.getOpcode();
                    if (op == GETSTATIC
                            && "java/lang/invoke/MethodHandles$Lookup".equals(fin.owner)
                            && "IMPL_LOOKUP".equals(fin.name)) {
                        mn.instructions.set(fin, makeGuardCall(canLinkGame, "denyTrustedLookup",
                                "()Ljava/lang/invoke/MethodHandles$Lookup;"));
                        mn.maxStack = Math.max(mn.maxStack, 1);
                        modified = true;
                    } else if (op == GETSTATIC
                            && (("sun/misc/Unsafe".equals(fin.owner) && "theUnsafe".equals(fin.name))
                            || ("jdk/internal/misc/Unsafe".equals(fin.owner) && "theUnsafe".equals(fin.name))
                            || ("scala/concurrent/util/Unsafe".equals(fin.owner) && "instance".equals(fin.name))
                            || ("miku/lain/InternalUtils".equals(fin.owner) && "unsafe".equals(fin.name)))) {
                        InsnList rep = new InsnList();
                        rep.add(makeGuardCall(canLinkGame, "denyRawUnsafe", "()Ljava/lang/Object;"));
                        String retInternal = fin.desc != null && fin.desc.startsWith("L") && fin.desc.endsWith(";")
                                ? fin.desc.substring(1, fin.desc.length() - 1) : "sun/misc/Unsafe";
                        rep.add(new TypeInsnNode(CHECKCAST, retInternal));
                        mn.instructions.insertBefore(fin, rep);
                        mn.instructions.remove(fin);
                        mn.maxStack = Math.max(mn.maxStack + 1, 2);
                        modified = true;
                    } else if (isForbiddenInternalInvokeOwner(fin.owner)
                            || isBlockedNativeOrMemoryBridgePrefix(fin.owner)
                            || isProtectedDirectField(op, fin.owner, fin.name)
                            || isJnaClassName(fin.owner)
                            || !isWhitelistedLwjgl3Field(op, fin.owner)) {
                        InsnList guard = new InsnList();
                        guard.add(new LdcInsnNode(fin.owner + "." + fin.name));
                        guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
                        mn.instructions.insertBefore(fin, guard);
                        mn.maxStack = Math.max(mn.maxStack + 1, 2);
                        modified = true;
                    }
                } else if (insn instanceof LdcInsnNode) {
                    Object cst = ((LdcInsnNode) insn).cst;
                    if (cst instanceof Handle && !isAllowedHandleTarget((Handle) cst)) {
                        Handle h = (Handle) cst;
                        InsnList guard = new InsnList();
                        guard.add(new LdcInsnNode("LDC:" + h.getOwner() + "#" + h.getName()));
                        guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
                        mn.instructions.insertBefore(insn, guard);
                        mn.maxStack = Math.max(mn.maxStack + 1, 2);
                        modified = true;
                    } else if (cst instanceof ConstantDynamic) {
                        String badCd = findForbiddenConstDynamic((ConstantDynamic) cst);
                        if (badCd != null) {
                            InsnList guard = new InsnList();
                            guard.add(new LdcInsnNode("CONDY:" + badCd));
                            guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
                            mn.instructions.insertBefore(insn, guard);
                            mn.maxStack = Math.max(mn.maxStack + 1, 2);
                            modified = true;
                        }
                    }
                } else if (insn instanceof InvokeDynamicInsnNode) {
                    String bad = findForbiddenIndyHandle((InvokeDynamicInsnNode) insn);
                    if (bad != null) {
                        InsnList guard = new InsnList();
                        guard.add(new LdcInsnNode("INDY:" + bad));
                        guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
                        mn.instructions.insertBefore(insn, guard);
                        mn.maxStack = Math.max(mn.maxStack + 1, 2);
                        modified = true;
                    }
                } else if (insn instanceof MethodInsnNode) {
                    MethodInsnNode min = (MethodInsnNode) insn;
                    int op = min.getOpcode();
                    String own = min.owner;
                    String mname = min.name;
                    String mdesc = min.desc;

                    if (rewriteForeignUnsafeCall(mn, min, op, own, mname, mdesc, canLinkGame)) {
                        modified = true;
                    } else if (checkExtendedBadCall(mn, min, op, own, mname, mdesc, canLinkGame)) {
                        modified = true;
                    } else if (rewriteMethodCall(mn, min, op, own, mname, mdesc, canLinkGame)) {
                        modified = true;
                    }
                }
                insn = next;
            }
        }
        return modified;
    }

    private static boolean rewriteMethodCall(
            MethodNode mn, MethodInsnNode min, int op, String own, String mname, String mdesc, boolean canLinkGame) {

        if (op == INVOKESTATIC
                && ("sun/misc/Unsafe".equals(own) || "jdk/internal/misc/Unsafe".equals(own))
                && "getUnsafe".equals(mname)) {
            InsnList rep = new InsnList();
            rep.add(makeGuardCall(canLinkGame, "denyRawUnsafe", "()Ljava/lang/Object;"));
            rep.add(new TypeInsnNode(CHECKCAST, own));
            mn.instructions.insertBefore(min, rep);
            mn.instructions.remove(min);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }

        if (isForbiddenInternalInvokeOwner(own)
                || isBlockedBadCall(own, mname, mdesc)
                || (own.startsWith("org/lwjgl/") && !isWhitelistedLwjgl3Call(own, mname, mdesc))) {
            InsnList guard = new InsnList();
            guard.add(new LdcInsnNode(own + "#" + mname + mdesc));
            guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
            mn.instructions.insertBefore(min, guard);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }

        if (op == INVOKESTATIC && "java/lang/System".equals(own)) {
            if ("setProperty".equals(mname) && "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardSystemSetProperty",
                        "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;"));
                return true;
            }
            if ("clearProperty".equals(mname) && "(Ljava/lang/String;)Ljava/lang/String;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardSystemClearProperty",
                        "(Ljava/lang/String;)Ljava/lang/String;"));
                return true;
            }
            if ("setProperties".equals(mname) && "(Ljava/util/Properties;)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardSystemSetProperties",
                        "(Ljava/util/Properties;)V"));
                return true;
            }
        }

        if (op == INVOKEVIRTUAL
                && ("java/lang/reflect/AccessibleObject".equals(own)
                    || "java/lang/reflect/Field".equals(own)
                    || "java/lang/reflect/Method".equals(own)
                    || "java/lang/reflect/Constructor".equals(own))) {
            if ("setAccessible".equals(mname) && "(Z)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardSetAccessible", "(Ljava/lang/reflect/AccessibleObject;Z)V"));
                return true;
            }
            if ("trySetAccessible".equals(mname) && "()Z".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardTrySetAccessible", "(Ljava/lang/reflect/AccessibleObject;)Z"));
                return true;
            }
        }
        if (op == INVOKESTATIC && "java/lang/reflect/AccessibleObject".equals(own)
                && "setAccessible".equals(mname) && "([Ljava/lang/reflect/AccessibleObject;Z)V".equals(mdesc)) {
            mn.instructions.set(min, makeGuardCall(canLinkGame, "guardSetAccessibleArray", "([Ljava/lang/reflect/AccessibleObject;Z)V"));
            return true;
        }

        if (op == INVOKESTATIC && "java/lang/Class".equals(own) && "forName".equals(mname)) {
            if ("(Ljava/lang/String;)Ljava/lang/Class;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardForName1", "(Ljava/lang/String;)Ljava/lang/Class;"));
                return true;
            }
            if ("(Ljava/lang/String;ZLjava/lang/ClassLoader;)Ljava/lang/Class;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardForName3", "(Ljava/lang/String;ZLjava/lang/ClassLoader;)Ljava/lang/Class;"));
                return true;
            }
            if ("(Ljava/lang/Module;Ljava/lang/String;)Ljava/lang/Class;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardForNameModule", "(Ljava/lang/Module;Ljava/lang/String;)Ljava/lang/Class;"));
                return true;
            }
        }
        if (op == INVOKEVIRTUAL && "java/lang/Class".equals(own)
                && "newInstance".equals(mname) && "()Ljava/lang/Object;".equals(mdesc)) {
            mn.instructions.set(min, makeGuardCall(canLinkGame, "guardClassNewInstance", "(Ljava/lang/Class;)Ljava/lang/Object;"));
            return true;
        }
        if (op == INVOKEVIRTUAL && "java/lang/reflect/Constructor".equals(own)
                && "newInstance".equals(mname) && "([Ljava/lang/Object;)Ljava/lang/Object;".equals(mdesc)) {
            mn.instructions.set(min, makeGuardCall(canLinkGame, "guardCtorNewInstance", "(Ljava/lang/reflect/Constructor;[Ljava/lang/Object;)Ljava/lang/Object;"));
            return true;
        }

        if (op == INVOKESTATIC && "java/lang/invoke/MethodHandles".equals(own)) {
            if ("privateLookupIn".equals(mname)
                    && "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandles$Lookup;)Ljava/lang/invoke/MethodHandles$Lookup;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardPrivateLookupIn",
                        "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandles$Lookup;)Ljava/lang/invoke/MethodHandles$Lookup;"));
                return true;
            }
            if ("reflectAs".equals(mname)
                    && "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandle;)Ljava/lang/reflect/Member;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardReflectAs",
                        "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandle;)Ljava/lang/reflect/Member;"));
                return true;
            }
        }
        if (op == INVOKESTATIC && "java/lang/invoke/MethodHandleProxies".equals(own)
                && "asInterfaceInstance".equals(mname)
                && "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandle;)Ljava/lang/Object;".equals(mdesc)) {
            mn.instructions.set(min, makeGuardCall(canLinkGame, "guardAsInterfaceInstance",
                    "(Ljava/lang/Class;Ljava/lang/invoke/MethodHandle;)Ljava/lang/Object;"));
            return true;
        }
        if (op == INVOKESTATIC && "java/lang/invoke/LambdaMetafactory".equals(own)) {
            if ("metafactory".equals(mname)
                    && "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;Ljava/lang/invoke/MethodType;Ljava/lang/invoke/MethodHandle;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/CallSite;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLambdaMetafactory", mdesc));
                return true;
            }
            if ("altMetafactory".equals(mname)
                    && "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;[Ljava/lang/Object;)Ljava/lang/invoke/CallSite;".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLambdaAltMetafactory", mdesc));
                return true;
            }
        }
        if (op == INVOKEVIRTUAL && "java/lang/invoke/MethodHandles$Lookup".equals(own)) {
            String guardName = mapLookupMethodGuard(mname, mdesc);
            if (guardName != null) {
                String guardDesc = "(Ljava/lang/invoke/MethodHandles$Lookup;" + mdesc.substring(1);
                mn.instructions.set(min, makeGuardCall(canLinkGame, guardName, guardDesc));
                return true;
            }
        }

        if (op == INVOKESTATIC && "java/util/concurrent/locks/LockSupport".equals(own)) {
            if ("park".equals(mname) && "()V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportPark", "()V"));
                return true;
            }
            if ("park".equals(mname) && "(Ljava/lang/Object;)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportParkBlocker", "(Ljava/lang/Object;)V"));
                return true;
            }
            if ("parkNanos".equals(mname) && "(J)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportParkNanos", "(J)V"));
                return true;
            }
            if ("parkNanos".equals(mname) && "(Ljava/lang/Object;J)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportParkNanosBlocker", "(Ljava/lang/Object;J)V"));
                return true;
            }
            if ("parkUntil".equals(mname) && "(J)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportParkUntil", "(J)V"));
                return true;
            }
            if ("parkUntil".equals(mname) && "(Ljava/lang/Object;J)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardLockSupportParkUntilBlocker", "(Ljava/lang/Object;J)V"));
                return true;
            }
        }
        if ((op == INVOKEVIRTUAL || op == INVOKESPECIAL)
                && ("java/lang/Thread".equals(own) || isSubclassOf(own, "java/lang/Thread"))) {
            if (("suspend".equals(mname) || "stop".equals(mname) || "interrupt".equals(mname)) && "()V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardThreadOp_" + mname, "(Ljava/lang/Thread;)V"));
                return true;
            }
            if ("setContextClassLoader".equals(mname) && "(Ljava/lang/ClassLoader;)V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardThreadSetCcl", "(Ljava/lang/Thread;Ljava/lang/ClassLoader;)V"));
                return true;
            }
        }
        if ((op == INVOKEVIRTUAL || op == INVOKESPECIAL)
                && ("java/lang/ThreadGroup".equals(own) || isSubclassOf(own, "java/lang/ThreadGroup"))) {
            if (("suspend".equals(mname) || "stop".equals(mname) || "destroy".equals(mname) || "interrupt".equals(mname))
                    && "()V".equals(mdesc)) {
                mn.instructions.set(min, makeGuardCall(canLinkGame, "guardThreadGroupOp_" + mname, "(Ljava/lang/ThreadGroup;)V"));
                return true;
            }
        }
        if ((op == INVOKEVIRTUAL || op == INVOKESPECIAL || op == INVOKESTATIC)
                && ("java/lang/ClassLoader".equals(own) || isSubclassOf(own, "java/lang/ClassLoader"))
                && ("loadLibrary".equals(mname) || "loadLibrary0".equals(mname))) {
            InsnList guard = new InsnList();
            guard.add(new LdcInsnNode(own + "#" + mname + mdesc));
            guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
            mn.instructions.insertBefore(min, guard);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }
        if ((op == INVOKEVIRTUAL || op == INVOKESPECIAL)
                && isSubclassOf(own, "java/lang/ProcessBuilder")
                && ("start".equals(mname) || "startPipeline".equals(mname))) {
            InsnList guard = new InsnList();
            guard.add(new LdcInsnNode(own + "#" + mname + mdesc));
            guard.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
            mn.instructions.insertBefore(min, guard);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }
        return false;
    }

    private static String mapLookupMethodGuard(String mname, String mdesc) {
        if (mname == null || mdesc == null) return null;
        switch (mname) {
            case "findVirtual":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindVirtual" : null;
            case "findStatic":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindStatic" : null;
            case "findSpecial":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindSpecial" : null;
            case "findConstructor":
                return "(Ljava/lang/Class;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindConstructor" : null;
            case "findGetter":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindGetter" : null;
            case "findSetter":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindSetter" : null;
            case "findStaticGetter":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindStaticGetter" : null;
            case "findStaticSetter":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupFindStaticSetter" : null;
            case "findVarHandle":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/VarHandle;".equals(mdesc)
                        ? "guardLookupFindVarHandle" : null;
            case "findStaticVarHandle":
                return "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/VarHandle;".equals(mdesc)
                        ? "guardLookupFindStaticVarHandle" : null;
            case "unreflect":
                return "(Ljava/lang/reflect/Method;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupUnreflect" : null;
            case "unreflectSpecial":
                return "(Ljava/lang/reflect/Method;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupUnreflectSpecial" : null;
            case "unreflectConstructor":
                return "(Ljava/lang/reflect/Constructor;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupUnreflectConstructor" : null;
            case "unreflectGetter":
                return "(Ljava/lang/reflect/Field;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupUnreflectGetter" : null;
            case "unreflectSetter":
                return "(Ljava/lang/reflect/Field;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupUnreflectSetter" : null;
            case "unreflectVarHandle":
                return "(Ljava/lang/reflect/Field;)Ljava/lang/invoke/VarHandle;".equals(mdesc)
                        ? "guardLookupUnreflectVarHandle" : null;
            case "in":
                return "(Ljava/lang/Class;)Ljava/lang/invoke/MethodHandles$Lookup;".equals(mdesc)
                        ? "guardLookupIn" : null;
            case "revealDirect":
                return "(Ljava/lang/invoke/MethodHandle;)Ljava/lang/invoke/MethodHandleInfo;".equals(mdesc)
                        ? "guardLookupRevealDirect" : null;
            case "bind":
                return "(Ljava/lang/Object;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;".equals(mdesc)
                        ? "guardLookupBind" : null;
            case "findClass":
                return "(Ljava/lang/String;)Ljava/lang/Class;".equals(mdesc)
                        ? "guardLookupFindClass" : null;
            case "accessClass":
                return "(Ljava/lang/Class;)Ljava/lang/Class;".equals(mdesc)
                        ? "guardLookupAccessClass" : null;
            case "dropLookupMode":
                return "(I)Ljava/lang/invoke/MethodHandles$Lookup;".equals(mdesc)
                        ? "guardLookupDropLookupMode" : null;
            case "defineClass":
                return "([B)Ljava/lang/Class;".equals(mdesc)
                        ? "guardLookupDefineClass" : null;
            case "defineHiddenClass":
                return "([BZ[Ljava/lang/invoke/MethodHandles$ClassOption;)Ljava/lang/invoke/MethodHandles$Lookup;".equals(mdesc)
                        ? "guardLookupDefineHidden" : null;
            case "defineHiddenClassWithClassData":
                return "([BLjava/lang/Object;Z[Ljava/lang/invoke/MethodHandles$ClassOption;)Ljava/lang/invoke/MethodHandles$Lookup;".equals(mdesc)
                        ? "guardLookupDefineHiddenWithData" : null;
            default:
                return null;
        }
    }



    public static void denyBlockedAccess(String detail) {
        throw new SecurityException("TranscenShield: blocked forbidden access: " + detail);
    }

    public static MethodHandles.Lookup denyTrustedLookup() {
        throw new SecurityException("TranscenShield: MethodHandles.Lookup.IMPL_LOOKUP is forbidden");
    }

    public static Object denyRawUnsafe() {
        throw new SecurityException("TranscenShield: direct raw Unsafe acquisition is forbidden");
    }

    public static void guardSetAccessible(AccessibleObject obj, boolean flag) {
        if (flag && obj instanceof Member) {
            Member m = (Member) obj;
            if (isProtectedMember(m.getDeclaringClass(), m.getName())) {
                throw new SecurityException("TranscenShield: denied setAccessible on "
                        + m.getDeclaringClass().getName() + "#" + m.getName());
            }
        }
        obj.setAccessible(flag);
    }

    public static boolean guardTrySetAccessible(AccessibleObject obj) {
        if (obj instanceof Member) {
            Member m = (Member) obj;
            if (isProtectedMember(m.getDeclaringClass(), m.getName())) {
                throw new SecurityException("TranscenShield: denied trySetAccessible on "
                        + m.getDeclaringClass().getName() + "#" + m.getName());
            }
        }
        return obj.trySetAccessible();
    }

    public static void guardSetAccessibleArray(AccessibleObject[] array, boolean flag) {
        if (array != null && flag) {
            for (AccessibleObject obj : array) {
                if (obj instanceof Member) {
                    Member m = (Member) obj;
                    if (isProtectedMember(m.getDeclaringClass(), m.getName())) {
                        throw new SecurityException("TranscenShield: denied bulk setAccessible on "
                                + m.getDeclaringClass().getName() + "#" + m.getName());
                    }
                }
            }
        }
        AccessibleObject.setAccessible(array, flag);
    }

    public static Class<?> guardForName1(String className) throws ClassNotFoundException {
        if (isProtectedClassNameDot(className)) {
            throw new SecurityException("TranscenShield: denied Class.forName on " + className);
        }
        return Class.forName(className);
    }

    public static Class<?> guardForName3(String className, boolean init, ClassLoader loader) throws ClassNotFoundException {
        if (isProtectedClassNameDot(className)) {
            throw new SecurityException("TranscenShield: denied Class.forName on " + className);
        }
        return Class.forName(className, init, loader);
    }

    public static Class<?> guardForNameModule(Module module, String className) {
        if (isProtectedClassNameDot(className)) {
            throw new SecurityException("TranscenShield: denied Class.forName(Module) on " + className);
        }
        return Class.forName(module, className);
    }

    @SuppressWarnings("deprecation")
    public static Object guardClassNewInstance(Class<?> cls) throws InstantiationException, IllegalAccessException {
        if (cls != null && isProtectedClassNameDot(cls.getName())) {
            throw new SecurityException("TranscenShield: denied Class.newInstance on " + cls.getName());
        }
        return cls.newInstance();
    }

    public static Object guardCtorNewInstance(Constructor<?> ctor, Object[] args) throws Throwable {
        if (ctor != null && isProtectedClassNameDot(ctor.getDeclaringClass().getName())) {
            throw new SecurityException("TranscenShield: denied Constructor.newInstance on "
                    + ctor.getDeclaringClass().getName());
        }
        return ctor.newInstance(args);
    }

    public static String guardSystemSetProperty(String key, String value) {
        if (isProtectedSystemPropertyKey(key)) {
            throw new SecurityException("TranscenShield: denied System.setProperty(" + key + ")");
        }
        return System.setProperty(key, value);
    }

    public static String guardSystemClearProperty(String key) {
        if (isProtectedSystemPropertyKey(key)) {
            throw new SecurityException("TranscenShield: denied System.clearProperty(" + key + ")");
        }
        return System.clearProperty(key);
    }

    public static void guardSystemSetProperties(Properties props) {
        if (props != null) {
            for (String k : props.stringPropertyNames()) {
                if (isProtectedSystemPropertyKey(k)) {
                    throw new SecurityException("TranscenShield: denied System.setProperties containing " + k);
                }
            }
        }
        throw new SecurityException("TranscenShield: System.setProperties is forbidden for foreign mods");
    }


    public static void ensureNotTrustedLookup(MethodHandles.Lookup lookup) {
        if (lookup == null) {
            throw new NullPointerException("lookup");
        }
        int modes = lookup.lookupModes();
        if (modes < 0 || (modes & ~0x7F) != 0) {
            throw new SecurityException("TranscenShield/MethodHandleFucker: TRUSTED/IMPL_LOOKUP is forbidden");
        }
    }

    public static void checkLookupMemberTarget(Class<?> decl, String memberName) {
        if (decl == null) {
            throw new SecurityException("TranscenShield/MethodHandleFucker: null target class");
        }
        if (isProtectedMember(decl, memberName)) {
            throw new SecurityException("TranscenShield/MethodHandleFucker: denied lookup on "
                    + decl.getName() + "#" + memberName);
        }
    }

    public static void checkRevealedMethodHandle(MethodHandles.Lookup caller, MethodHandle mh) {
        if (mh == null) return;
        MethodHandleInfo info = null;
        try {
            if (boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP != null) {
                info = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP.revealDirect(mh);
            } else if (caller != null) {
                info = caller.revealDirect(mh);
            }
        } catch (Throwable ignored) {
        }
        if (info != null) {
            checkLookupMemberTarget(info.getDeclaringClass(), info.getName());
        }
    }

    public static MethodHandles.Lookup guardPrivateLookupIn(Class<?> targetClass, MethodHandles.Lookup lookup)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (targetClass != null) {
            String tn = targetClass.getName();
            if (isProtectedClassNameDot(tn)
                    || tn.startsWith("java.") || tn.startsWith("javax.")
                    || tn.startsWith("jdk.") || tn.startsWith("sun.")
                    || tn.startsWith("org.lwjgl.") || tn.startsWith("cpw.mods.modlauncher.")) {
                throw new SecurityException("TranscenShield: denied MethodHandles.privateLookupIn on " + tn);
            }
        }
        return MethodHandles.privateLookupIn(targetClass, lookup);
    }

    public static MethodHandles.Lookup guardLookupIn(MethodHandles.Lookup lookup, Class<?> requestedLookupClass) {
        ensureNotTrustedLookup(lookup);
        if (requestedLookupClass != null) {
            String tn = requestedLookupClass.getName();
            if (isProtectedClassNameDot(tn) || tn.startsWith("java.") || tn.startsWith("javax.")) {
                throw new SecurityException("TranscenShield/MethodHandleFucker: denied Lookup.in(" + tn + ")");
            }
        }
        return lookup.in(requestedLookupClass);
    }

    public static MethodHandle guardLookupFindVirtual(MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type)
            throws NoSuchMethodException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findVirtual(refc, name, type);
    }

    public static MethodHandle guardLookupFindStatic(MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type)
            throws NoSuchMethodException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findStatic(refc, name, type);
    }

    public static MethodHandle guardLookupFindSpecial(MethodHandles.Lookup lookup, Class<?> refc, String name, MethodType type, Class<?> specialCaller)
            throws NoSuchMethodException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findSpecial(refc, name, type, specialCaller);
    }

    public static MethodHandle guardLookupFindConstructor(MethodHandles.Lookup lookup, Class<?> refc, MethodType type)
            throws NoSuchMethodException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, "<init>");
        return lookup.findConstructor(refc, type);
    }

    public static MethodHandle guardLookupFindGetter(MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findGetter(refc, name, type);
    }

    public static MethodHandle guardLookupFindSetter(MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findSetter(refc, name, type);
    }

    public static MethodHandle guardLookupFindStaticGetter(MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findStaticGetter(refc, name, type);
    }

    public static MethodHandle guardLookupFindStaticSetter(MethodHandles.Lookup lookup, Class<?> refc, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(refc, name);
        return lookup.findStaticSetter(refc, name, type);
    }

    public static VarHandle guardLookupFindVarHandle(MethodHandles.Lookup lookup, Class<?> recv, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(recv, name);
        return lookup.findVarHandle(recv, name, type);
    }

    public static VarHandle guardLookupFindStaticVarHandle(MethodHandles.Lookup lookup, Class<?> decl, String name, Class<?> type)
            throws NoSuchFieldException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        checkLookupMemberTarget(decl, name);
        return lookup.findStaticVarHandle(decl, name, type);
    }

    public static MethodHandle guardLookupUnreflect(MethodHandles.Lookup lookup, Method m)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (m != null) checkLookupMemberTarget(m.getDeclaringClass(), m.getName());
        return lookup.unreflect(m);
    }

    public static MethodHandle guardLookupUnreflectSpecial(MethodHandles.Lookup lookup, Method m, Class<?> specialCaller)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (m != null) checkLookupMemberTarget(m.getDeclaringClass(), m.getName());
        return lookup.unreflectSpecial(m, specialCaller);
    }

    public static MethodHandle guardLookupUnreflectConstructor(MethodHandles.Lookup lookup, Constructor<?> c)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (c != null) checkLookupMemberTarget(c.getDeclaringClass(), "<init>");
        return lookup.unreflectConstructor(c);
    }

    public static MethodHandle guardLookupUnreflectGetter(MethodHandles.Lookup lookup, Field f)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (f != null) checkLookupMemberTarget(f.getDeclaringClass(), f.getName());
        return lookup.unreflectGetter(f);
    }

    public static MethodHandle guardLookupUnreflectSetter(MethodHandles.Lookup lookup, Field f)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (f != null) checkLookupMemberTarget(f.getDeclaringClass(), f.getName());
        return lookup.unreflectSetter(f);
    }

    public static VarHandle guardLookupUnreflectVarHandle(MethodHandles.Lookup lookup, Field f)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (f != null) checkLookupMemberTarget(f.getDeclaringClass(), f.getName());
        return lookup.unreflectVarHandle(f);
    }

    public static MethodHandleInfo guardLookupRevealDirect(MethodHandles.Lookup lookup, MethodHandle target) {
        ensureNotTrustedLookup(lookup);
        MethodHandleInfo info = lookup.revealDirect(target);
        if (info != null) {
            checkLookupMemberTarget(info.getDeclaringClass(), info.getName());
        }
        return info;
    }

    public static MethodHandle guardLookupBind(MethodHandles.Lookup lookup, Object receiver, String name, MethodType type)
            throws NoSuchMethodException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (receiver != null) checkLookupMemberTarget(receiver.getClass(), name);
        return lookup.bind(receiver, name, type);
    }

    public static Class<?> guardLookupFindClass(MethodHandles.Lookup lookup, String targetName)
            throws ClassNotFoundException, IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (isProtectedClassNameDot(targetName)) {
            throw new SecurityException("TranscenShield/MethodHandleFucker: denied Lookup.findClass(" + targetName + ")");
        }
        return lookup.findClass(targetName);
    }

    public static Class<?> guardLookupAccessClass(MethodHandles.Lookup lookup, Class<?> targetClass)
            throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (targetClass != null && isProtectedClassNameDot(targetClass.getName())) {
            throw new SecurityException("TranscenShield/MethodHandleFucker: denied Lookup.accessClass(" + targetClass.getName() + ")");
        }
        return lookup.accessClass(targetClass);
    }

    public static MethodHandles.Lookup guardLookupDropLookupMode(MethodHandles.Lookup lookup, int modeToDrop) {
        ensureNotTrustedLookup(lookup);
        return lookup.dropLookupMode(modeToDrop);
    }

    public static CallSite guardLambdaMetafactory(
            MethodHandles.Lookup caller, String interfaceMethodName, MethodType factoryType,
            MethodType interfaceMethodType, MethodHandle implementation, MethodType dynamicMethodType)
            throws LambdaConversionException {
        ensureNotTrustedLookup(caller);
        checkRevealedMethodHandle(caller, implementation);
        return LambdaMetafactory.metafactory(caller, interfaceMethodName, factoryType,
                interfaceMethodType, implementation, dynamicMethodType);
    }

    public static CallSite guardLambdaAltMetafactory(
            MethodHandles.Lookup caller, String interfaceMethodName, MethodType factoryType, Object... args)
            throws LambdaConversionException {
        ensureNotTrustedLookup(caller);
        if (args != null && args.length >= 2 && args[1] instanceof MethodHandle) {
            checkRevealedMethodHandle(caller, (MethodHandle) args[1]);
        }
        return LambdaMetafactory.altMetafactory(caller, interfaceMethodName, factoryType, args);
    }

    public static <T extends Member> T guardReflectAs(Class<T> expected, MethodHandle target) {
        checkRevealedMethodHandle(null, target);
        return MethodHandles.reflectAs(expected, target);
    }

    public static <T> T guardAsInterfaceInstance(Class<T> intfc, MethodHandle target) {
        checkRevealedMethodHandle(null, target);
        return MethodHandleProxies.asInterfaceInstance(intfc, target);
    }

    public static Class<?> guardLookupDefineClass(MethodHandles.Lookup lookup, byte[] bytes) throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (bytes != null && bytes.length >= 16) {
            String name = new org.objectweb.asm.ClassReader(bytes).getClassName();
            if (name != null && (name.startsWith(OWN_PREFIX) || name.startsWith("java/")
                    || name.startsWith("jdk/") || name.startsWith("sun/"))) {
                throw new SecurityException("TranscenShield: denied Lookup.defineClass in protected package: " + name);
            }
            byte[] sanitized = sanitizeRawForeignBytes(bytes, lookup.lookupClass().getClassLoader(), true);
            if (sanitized != null) bytes = sanitized;
        }
        return lookup.defineClass(bytes);
    }

    public static MethodHandles.Lookup guardLookupDefineHidden(
            MethodHandles.Lookup lookup, byte[] bytes, boolean initialize,
            MethodHandles.Lookup.ClassOption... options) throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (bytes != null && bytes.length >= 16) {
            String name = new org.objectweb.asm.ClassReader(bytes).getClassName();
            if (name != null && (name.startsWith(OWN_PREFIX) || name.startsWith("java/")
                    || name.startsWith("jdk/") || name.startsWith("sun/"))) {
                throw new SecurityException("TranscenShield: denied Lookup.defineHiddenClass in protected package: " + name);
            }
            byte[] sanitized = sanitizeRawForeignBytes(bytes, lookup.lookupClass().getClassLoader(), true);
            if (sanitized != null) bytes = sanitized;
        }
        return lookup.defineHiddenClass(bytes, initialize, options);
    }

    public static MethodHandles.Lookup guardLookupDefineHiddenWithData(
            MethodHandles.Lookup lookup, byte[] bytes, Object classData, boolean initialize,
            MethodHandles.Lookup.ClassOption... options) throws IllegalAccessException {
        ensureNotTrustedLookup(lookup);
        if (bytes != null && bytes.length >= 16) {
            String name = new org.objectweb.asm.ClassReader(bytes).getClassName();
            if (name != null && (name.startsWith(OWN_PREFIX) || name.startsWith("java/")
                    || name.startsWith("jdk/") || name.startsWith("sun/"))) {
                throw new SecurityException("TranscenShield: denied Lookup.defineHiddenClassWithClassData in protected package: " + name);
            }
            byte[] sanitized = sanitizeRawForeignBytes(bytes, lookup.lookupClass().getClassLoader(), true);
            if (sanitized != null) bytes = sanitized;
        }
        return lookup.defineHiddenClassWithClassData(bytes, classData, initialize, options);
    }






    public static byte[] sanitizeRawForeignBytes(byte[] raw, ClassLoader loader) {
        return sanitizeRawForeignBytes(raw, loader, false);
    }

    public static byte[] sanitizeRawForeignBytes(byte[] raw, ClassLoader loader, boolean forceForeign) {
        if (raw == null || raw.length < 16) return raw;
        try {
            ClassReader cr = new ClassReader(raw);
            ClassNode cn = new ClassNode();
            cr.accept(cn, 0);
            boolean canLink = loader != null && AllReturnClass$$Lambda$0.canLinkGameLayer(loader);
            boolean mod = transformForeignNode(cn, canLink, forceForeign);
            if (boot_Boot2$$Lambda$0.wrapAllTryCatchNode(cn)) {
                mod = true;
            }
            boolean brokenMaxs = hasInvalidMaxsLocal(cn);
            if (!mod && !brokenMaxs) return raw;
            if (hasFramelessTryCatchLocal(cn)) {
                for (MethodNode mn : cn.methods) {
                    if (mn != null && (mn.access & (ACC_ABSTRACT | ACC_NATIVE)) == 0
                            && mn.instructions != null && mn.instructions.size() > 0) {
                        int argSlots = (mn.desc != null ? (Type.getArgumentsAndReturnSizes(mn.desc) >> 2) : 0) + 2;
                        mn.maxStack = Math.min(0xFFFF, Math.max(mn.maxStack + 4, 8));
                        if (mn.maxLocals < argSlots || mn.maxLocals >= 0xFFFF) {
                            mn.maxLocals = Math.min(0xFFFF, Math.max(mn.maxLocals, argSlots));
                        }
                    }
                }
                ClassWriter cw = new ClassWriter(cr, 0);
                cn.accept(cw);
                return cw.toByteArray();
            }
            ClassWriter cw = new ClassWriter(cr, ClassWriter.COMPUTE_MAXS);
            cn.accept(cw);
            return cw.toByteArray();
        } catch (Throwable ignored) {
            return raw;
        }
    }

    private static boolean hasInvalidMaxsLocal(ClassNode cn) {
        if (cn == null || cn.methods == null) return false;
        for (MethodNode mn : cn.methods) {
            if (mn == null || mn.instructions == null || mn.instructions.size() == 0
                    || (mn.access & (ACC_ABSTRACT | ACC_NATIVE)) != 0) {
                continue;
            }
            if (mn.maxStack < 0 || mn.maxStack >= 0xFFFF || mn.maxLocals < 0 || mn.maxLocals >= 0xFFFF) {
                return true;
            }
        }
        return false;
    }

    private static boolean hasFramelessTryCatchLocal(ClassNode cn) {
        if (cn == null || cn.methods == null || (cn.version & 0xFFFF) < V1_6) return false;
        for (MethodNode mn : cn.methods) {
            if (mn == null || mn.tryCatchBlocks == null || mn.tryCatchBlocks.isEmpty()
                    || mn.instructions == null || mn.instructions.size() == 0) {
                continue;
            }
            boolean hasFrame = false;
            for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; p = p.getNext()) {
                if (p instanceof org.objectweb.asm.tree.FrameNode) {
                    hasFrame = true;
                    break;
                }
            }
            if (!hasFrame) return true;
        }
        return false;
    }

    public static void recordHierarchy(ClassNode cn) {
        if (cn == null || cn.name == null) return;
        if (cn.superName != null && !cn.superName.isEmpty()) {
            SUPER_MAP.put(cn.name, cn.superName);
        }
        IFACE_MAP.put(cn.name, (cn.interfaces != null && !cn.interfaces.isEmpty())
                ? cn.interfaces.toArray(new String[0]) : EMPTY_IFACES);
    }

    private static boolean ensureHierarchyRecorded(String internalName, ClassLoader loader) {
        if (internalName == null || SUPER_MAP.containsKey(internalName)) return true;
        String res = internalName + ".class";
        try (InputStream in = (loader != null ? loader.getResourceAsStream(res) : ClassLoader.getSystemResourceAsStream(res))) {
            if (in == null) return false;
            ByteArrayOutputStream bos = new ByteArrayOutputStream(2048);
            byte[] buf = new byte[2048];
            int r;
            while ((r = in.read(buf)) != -1) {
                bos.write(buf, 0, r);
            }
            byte[] bytes = bos.toByteArray();
            if (bytes.length < 16) return false;
            ClassReader cr = new ClassReader(bytes);
            if (cr.getSuperName() != null) SUPER_MAP.put(internalName, cr.getSuperName());
            IFACE_MAP.put(internalName, cr.getInterfaces() != null ? cr.getInterfaces() : EMPTY_IFACES);
            return true;
        } catch (Throwable ignored) {
            return false;
        }
    }

    private static String computeBlockedExtRoot(String name, ClassLoader loader, Set<String> visited, int depth) {
        if (name == null || name.isEmpty() || depth > 24 || !visited.add(name)) return null;
        if (STRICT_BLOCKED_EXT_OWNERS.contains(name)) return name;
        for (String p : STRICT_BLOCKED_EXT_PREFIXES) {
            if (name.startsWith(p)) return p + "*";
        }
        if (isJnaClassName(name)) return "jna/*";
        String sup = SUPER_MAP.get(name);
        String[] ifaces = IFACE_MAP.get(name);
        if (sup == null && ifaces == null && ensureHierarchyRecorded(name, loader)) {
            sup = SUPER_MAP.get(name);
            ifaces = IFACE_MAP.get(name);
        }
        if (sup != null) {
            String r = computeBlockedExtRoot(sup, loader, visited, depth + 1);
            if (r != null) return r;
        }
        if (ifaces != null) {
            for (String itf : ifaces) {
                String r = computeBlockedExtRoot(itf, loader, visited, depth + 1);
                if (r != null) return r;
            }
        }
        return null;
    }

    private static String resolveBlockedExtOwnerRoot(String owner) {
        if (owner == null || owner.isEmpty()) return null;
        if (owner.startsWith("[")) return null;
        String cached = OWNER_BLOCK_CACHE.get(owner);
        if (cached != null) return cached.isEmpty() ? null : cached;
        String root = computeBlockedExtRoot(owner, ForeignBytecodeShield$$Lambda$0.class.getClassLoader(), new HashSet<>(), 0);
        OWNER_BLOCK_CACHE.put(owner, root == null ? "" : root);
        return root;
    }

    private static InsnList buildStripInsnList(int opcode, String desc) {
        InsnList list = new InsnList();
        Type[] args = Type.getArgumentTypes(desc);
        for (int i = args.length - 1; i >= 0; i--) {
            list.add(new InsnNode(args[i].getSize() == 2 ? POP2 : POP));
        }
        if (opcode != INVOKESTATIC) {
            list.add(new InsnNode(POP));
        }
        Type ret = Type.getReturnType(desc);
        switch (ret.getSort()) {
            case Type.VOID: break;
            case Type.LONG: list.add(new InsnNode(LCONST_0)); break;
            case Type.DOUBLE: list.add(new InsnNode(DCONST_0)); break;
            case Type.FLOAT: list.add(new InsnNode(FCONST_0)); break;
            case Type.BOOLEAN:
            case Type.CHAR:
            case Type.BYTE:
            case Type.SHORT:
            case Type.INT: list.add(new InsnNode(ICONST_0)); break;
            default: list.add(new InsnNode(ACONST_NULL)); break;
        }
        return list;
    }

    private static boolean checkExtendedBadCall(MethodNode mn, MethodInsnNode min, int op, String own, String mname, String mdesc, boolean canLinkGame) {
        if (own == null || own.startsWith(OWN_PREFIX)) return false;
        Set<String> meths = DANGEROUS_EXT_OWNER_METHODS.get(own);
        boolean hit = meths != null && meths.contains(mname);
        if (!hit) {
            String root = resolveBlockedExtOwnerRoot(own);
            hit = root != null;
        }
        if (!hit) return false;
        if (op == INVOKESPECIAL && "<init>".equals(mname)) {
            InsnList deny = new InsnList();
            deny.add(new LdcInsnNode("ctor:" + own));
            deny.add(makeGuardCall(canLinkGame, "denyBlockedAccess", "(Ljava/lang/String;)V"));
            mn.instructions.insertBefore(min, deny);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }
        InsnList repl = buildStripInsnList(op, mdesc);
        mn.instructions.insertBefore(min, repl);
        mn.instructions.remove(min);
        Type ret = Type.getReturnType(mdesc);
        if (ret.getSize() > 0) {
            mn.maxStack = Math.max(mn.maxStack, ret.getSize());
        }
        return true;
    }

    private static String mapForeignUnsafeMethod(String name, String desc) {
        if (name == null || desc == null) return null;
        switch (name) {
            case "allocateMemory":
                return "(J)J".equals(desc) ? "callAllocateMemory" : null;
            case "reallocateMemory":
                return "(JJ)J".equals(desc) ? "callReallocateMemory" : null;
            case "freeMemory":
                return "(J)V".equals(desc) ? "callFreeMemory" : null;
            case "allocateInstance":
                return "(Ljava/lang/Class;)Ljava/lang/Object;".equals(desc) ? "callAllocateInstance" : null;
            case "defineClass":
                return "(Ljava/lang/String;[BIILjava/lang/ClassLoader;Ljava/security/ProtectionDomain;)Ljava/lang/Class;".equals(desc)
                        ? "callDefineClass" : null;
            case "defineAnonymousClass":
                return "(Ljava/lang/Class;[B[Ljava/lang/Object;)Ljava/lang/Class;".equals(desc)
                        ? "callDefineAnonymousClass" : null;
            case "objectFieldOffset":
                if ("(Ljava/lang/reflect/Field;)J".equals(desc)) return "callObjectFieldOffset";
                if ("(Ljava/lang/Class;Ljava/lang/String;)J".equals(desc)) return "callObjectFieldOffsetByName";
                return null;
            case "staticFieldOffset":
                return "(Ljava/lang/reflect/Field;)J".equals(desc) ? "callStaticFieldOffset" : null;
            case "staticFieldBase":
                if ("(Ljava/lang/reflect/Field;)Ljava/lang/Object;".equals(desc)) return "callStaticFieldBase";
                if ("(Ljava/lang/Class;)Ljava/lang/Object;".equals(desc)) return "callStaticFieldBaseClass";
                return null;
            case "fieldOffset":
                return "(Ljava/lang/reflect/Field;)I".equals(desc) ? "callFieldOffset" : null;
            case "shouldBeInitialized":
                return "(Ljava/lang/Class;)Z".equals(desc) ? "callShouldBeInitialized" : null;
            case "ensureClassInitialized":
                return "(Ljava/lang/Class;)V".equals(desc) ? "callEnsureClassInitialized" : null;
            case "park":
                return "(ZJ)V".equals(desc) ? "callPark" : null;
            case "monitorEnter":
                return "(Ljava/lang/Object;)V".equals(desc) ? "callMonitorEnter" : null;
            case "tryMonitorEnter":
                return "(Ljava/lang/Object;)Z".equals(desc) ? "callTryMonitorEnter" : null;
            case "throwException":
                return "(Ljava/lang/Throwable;)V".equals(desc) ? "callThrowException" : null;
            case "getObject": case "getReference":
                if ("(Ljava/lang/Object;J)Ljava/lang/Object;".equals(desc)
                        || "(Ljava/lang/Object;I)Ljava/lang/Object;".equals(desc)) return "callGetObject";
                return null;
            case "getObjectVolatile": case "getReferenceVolatile":
            case "getObjectAcquire": case "getReferenceAcquire":
            case "getObjectOpaque": case "getReferenceOpaque":
                return "(Ljava/lang/Object;J)Ljava/lang/Object;".equals(desc) ? "callGetObjectVolatile" : null;
            case "getAddress":
                return "(J)J".equals(desc) ? "callForeignGetAddress" : null;
            case "getBoolean":
                return "(Ljava/lang/Object;J)Z".equals(desc) ? "callForeignGetBoolean" : null;
            case "getBooleanVolatile":
                return "(Ljava/lang/Object;J)Z".equals(desc) ? "callForeignGetBooleanVolatile" : null;
            case "getByte":
                if ("(Ljava/lang/Object;J)B".equals(desc)) return "callForeignGetByte";
                if ("(J)B".equals(desc)) return "callForeignGetByteAddr";
                return null;
            case "getByteVolatile":
                return "(Ljava/lang/Object;J)B".equals(desc) ? "callForeignGetByteVolatile" : null;
            case "getShort":
                if ("(Ljava/lang/Object;J)S".equals(desc)) return "callForeignGetShort";
                if ("(J)S".equals(desc)) return "callForeignGetShortAddr";
                return null;
            case "getShortVolatile":
                return "(Ljava/lang/Object;J)S".equals(desc) ? "callForeignGetShortVolatile" : null;
            case "getChar":
                if ("(Ljava/lang/Object;J)C".equals(desc)) return "callForeignGetChar";
                if ("(J)C".equals(desc)) return "callForeignGetCharAddr";
                return null;
            case "getCharVolatile":
                return "(Ljava/lang/Object;J)C".equals(desc) ? "callForeignGetCharVolatile" : null;
            case "getInt":
                if ("(Ljava/lang/Object;J)I".equals(desc)) return "callForeignGetInt";
                if ("(J)I".equals(desc)) return "callForeignGetIntAddr";
                return null;
            case "getIntVolatile":
                return "(Ljava/lang/Object;J)I".equals(desc) ? "callForeignGetIntVolatile" : null;
            case "getLong":
                if ("(Ljava/lang/Object;J)J".equals(desc)) return "callForeignGetLong";
                if ("(J)J".equals(desc)) return "callForeignGetLongAddr";
                return null;
            case "getLongVolatile":
                return "(Ljava/lang/Object;J)J".equals(desc) ? "callForeignGetLongVolatile" : null;
            case "getFloat":
                if ("(Ljava/lang/Object;J)F".equals(desc)) return "callForeignGetFloat";
                if ("(J)F".equals(desc)) return "callForeignGetFloatAddr";
                return null;
            case "getFloatVolatile":
                return "(Ljava/lang/Object;J)F".equals(desc) ? "callForeignGetFloatVolatile" : null;
            case "getDouble":
                if ("(Ljava/lang/Object;J)D".equals(desc)) return "callForeignGetDouble";
                if ("(J)D".equals(desc)) return "callForeignGetDoubleAddr";
                return null;
            case "getDoubleVolatile":
                return "(Ljava/lang/Object;J)D".equals(desc) ? "callForeignGetDoubleVolatile" : null;
            case "putAddress":
                return "(JJ)V".equals(desc) ? "callPutAddress" : null;
            case "putByte":
                if ("(Ljava/lang/Object;JB)V".equals(desc)) return "callPutByte";
                if ("(JB)V".equals(desc)) return "callPutByteAddr";
                return null;
            case "putByteVolatile": case "putByteOpaque": case "putByteRelease":
                return "(Ljava/lang/Object;JB)V".equals(desc) ? "callPutByteVolatile" : null;
            case "putBoolean":
                return "(Ljava/lang/Object;JZ)V".equals(desc) ? "callPutBoolean" : null;
            case "putBooleanVolatile": case "putBooleanOpaque": case "putBooleanRelease":
                return "(Ljava/lang/Object;JZ)V".equals(desc) ? "callPutBooleanVolatile" : null;
            case "putShort":
                if ("(Ljava/lang/Object;JS)V".equals(desc)) return "callPutShort";
                if ("(JS)V".equals(desc)) return "callPutShortAddr";
                return null;
            case "putShortVolatile": case "putShortOpaque": case "putShortRelease":
                return "(Ljava/lang/Object;JS)V".equals(desc) ? "callPutShortVolatile" : null;
            case "putChar":
                if ("(Ljava/lang/Object;JC)V".equals(desc)) return "callPutChar";
                if ("(JC)V".equals(desc)) return "callPutCharAddr";
                return null;
            case "putCharVolatile": case "putCharOpaque": case "putCharRelease":
                return "(Ljava/lang/Object;JC)V".equals(desc) ? "callPutCharVolatile" : null;
            case "putInt":
                if ("(Ljava/lang/Object;JI)V".equals(desc)) return "callPutInt";
                if ("(JI)V".equals(desc)) return "callPutIntAddr";
                return null;
            case "putOrderedInt":
                return "(Ljava/lang/Object;JI)V".equals(desc) ? "callPutOrderedInt" : null;
            case "putIntVolatile": case "putIntOpaque": case "putIntRelease":
                return "(Ljava/lang/Object;JI)V".equals(desc) ? "callPutIntVolatile" : null;
            case "putLong":
                if ("(Ljava/lang/Object;JJ)V".equals(desc)) return "callPutLong";
                if ("(JJ)V".equals(desc)) return "callPutLongAddr";
                return null;
            case "putOrderedLong":
                return "(Ljava/lang/Object;JJ)V".equals(desc) ? "callPutOrderedLong" : null;
            case "putLongVolatile": case "putLongOpaque": case "putLongRelease":
                return "(Ljava/lang/Object;JJ)V".equals(desc) ? "callPutLongVolatile" : null;
            case "putFloat":
                if ("(Ljava/lang/Object;JF)V".equals(desc)) return "callPutFloat";
                if ("(JF)V".equals(desc)) return "callPutFloatAddr";
                return null;
            case "putFloatVolatile": case "putFloatOpaque": case "putFloatRelease":
                return "(Ljava/lang/Object;JF)V".equals(desc) ? "callPutFloatVolatile" : null;
            case "putDouble":
                if ("(Ljava/lang/Object;JD)V".equals(desc)) return "callPutDouble";
                if ("(JD)V".equals(desc)) return "callPutDoubleAddr";
                return null;
            case "putDoubleVolatile": case "putDoubleOpaque": case "putDoubleRelease":
                return "(Ljava/lang/Object;JD)V".equals(desc) ? "callPutDoubleVolatile" : null;
            case "putObject": case "putReference":
                return "(Ljava/lang/Object;JLjava/lang/Object;)V".equals(desc) ? "callPutObject" : null;
            case "putOrderedObject":
                return "(Ljava/lang/Object;JLjava/lang/Object;)V".equals(desc) ? "callPutOrderedObject" : null;
            case "putObjectVolatile": case "putReferenceVolatile":
            case "putObjectRelease": case "putReferenceRelease":
            case "putObjectOpaque": case "putReferenceOpaque":
                return "(Ljava/lang/Object;JLjava/lang/Object;)V".equals(desc) ? "callPutObjectVolatile" : null;
            case "setMemory":
                if ("(JJB)V".equals(desc)) return "callSetMemoryAddr";
                if ("(Ljava/lang/Object;JJB)V".equals(desc)) return "callSetMemoryObj";
                return null;
            case "copyMemory":
                if ("(JJJ)V".equals(desc)) return "callCopyMemoryAddr";
                if ("(Ljava/lang/Object;JLjava/lang/Object;JJ)V".equals(desc)) return "callCopyMemoryObj";
                return null;
            case "compareAndSwapInt": case "compareAndSetInt":
                return "(Ljava/lang/Object;JII)Z".equals(desc) ? "callCompareAndSwapInt" : null;
            case "compareAndSwapLong": case "compareAndSetLong":
                return "(Ljava/lang/Object;JJJ)Z".equals(desc) ? "callCompareAndSwapLong" : null;
            case "compareAndSwapObject": case "compareAndSetObject": case "compareAndSetReference":
                return "(Ljava/lang/Object;JLjava/lang/Object;Ljava/lang/Object;)Z".equals(desc)
                        ? "callCompareAndSwapObject" : null;
            case "getAndSetObject": case "getAndSetReference":
                return "(Ljava/lang/Object;JLjava/lang/Object;)Ljava/lang/Object;".equals(desc)
                        ? "callGetAndSetObject" : null;
            case "getAndSetInt":
                return "(Ljava/lang/Object;JI)I".equals(desc) ? "callGetAndSetInt" : null;
            case "getAndSetLong":
                return "(Ljava/lang/Object;JJ)J".equals(desc) ? "callGetAndSetLong" : null;
            case "getAndAddInt":
                return "(Ljava/lang/Object;JI)I".equals(desc) ? "callGetAndAddInt" : null;
            case "getAndAddLong":
                return "(Ljava/lang/Object;JJ)J".equals(desc) ? "callGetAndAddLong" : null;
            default:
                return null;
        }
    }

    private static boolean rewriteForeignUnsafeCall(
            MethodNode mn, MethodInsnNode min, int op, String own, String mname, String mdesc, boolean canLinkGame) {
        if (!"sun/misc/Unsafe".equals(own)
                && !"jdk/internal/misc/Unsafe".equals(own)
                && !"scala/concurrent/util/Unsafe".equals(own)) {
            return false;
        }
        if (op == INVOKESTATIC && "getUnsafe".equals(mname)) {
            InsnList rep = new InsnList();
            rep.add(makeGuardCall(canLinkGame, "denyRawUnsafe", "()Ljava/lang/Object;"));
            rep.add(new TypeInsnNode(CHECKCAST, own));
            mn.instructions.insertBefore(min, rep);
            mn.instructions.remove(min);
            mn.maxStack = Math.max(mn.maxStack + 1, 2);
            return true;
        }
        if (op != INVOKESTATIC) {
            String target = mapForeignUnsafeMethod(mname, mdesc);
            if (target != null) {
                String hookedDesc = "(Ljava/lang/Object;" + mdesc.substring(1);
                if (canLinkGame) {
                    min.setOpcode(INVOKESTATIC);
                    min.owner = UNSAFE_INTERCEPTOR_OWNER;
                    min.name = target;
                    min.desc = hookedDesc;
                    min.itf = false;
                } else {
                    mn.instructions.set(min, new InvokeDynamicInsnNode("U$" + target, hookedDesc, LT_GATE_BRIDGE_BSM));
                }
                return true;
            }
        }
        return false;
    }







    public static boolean isPhysicallyForeignModPd(ProtectionDomain pd, String className) {
        if (pd == null) return false;
        try {
            CodeSource cs = pd.getCodeSource();
            URL url = cs != null ? cs.getLocation() : null;
            if (url == null) return false;
            return !InterceptedWhitelist$$Lambda$0.isTrustedPhysicalLocation(url.toString());
        } catch (Throwable ignored) {
            return false;
        }
    }

    private static final long PROTECTED_MAX_PARK_NANOS = 2_000_000L;

    public static void guardLockSupportPark() {
        if (isProtectedThread(Thread.currentThread())) {
            LockSupport.parkNanos(PROTECTED_MAX_PARK_NANOS);
            return;
        }
        LockSupport.park();
    }

    public static void guardLockSupportParkBlocker(Object blocker) {
        if (isProtectedThread(Thread.currentThread())) {
            LockSupport.parkNanos(blocker, PROTECTED_MAX_PARK_NANOS);
            return;
        }
        LockSupport.park(blocker);
    }

    public static void guardLockSupportParkNanos(long nanos) {
        if (isProtectedThread(Thread.currentThread())) {
            if (nanos > 0L) {
                LockSupport.parkNanos(Math.min(nanos, PROTECTED_MAX_PARK_NANOS));
            }
            return;
        }
        LockSupport.parkNanos(nanos);
    }

    public static void guardLockSupportParkNanosBlocker(Object blocker, long nanos) {
        if (isProtectedThread(Thread.currentThread())) {
            if (nanos > 0L) {
                LockSupport.parkNanos(blocker, Math.min(nanos, PROTECTED_MAX_PARK_NANOS));
            }
            return;
        }
        LockSupport.parkNanos(blocker, nanos);
    }

    public static void guardLockSupportParkUntil(long deadline) {
        if (isProtectedThread(Thread.currentThread())) {
            long remMs = deadline - System.currentTimeMillis();
            if (remMs > 0L) {
                LockSupport.parkNanos(Math.min(remMs * 1_000_000L, PROTECTED_MAX_PARK_NANOS));
            }
            return;
        }
        LockSupport.parkUntil(deadline);
    }

    public static void guardLockSupportParkUntilBlocker(Object blocker, long deadline) {
        if (isProtectedThread(Thread.currentThread())) {
            long remMs = deadline - System.currentTimeMillis();
            if (remMs > 0L) {
                LockSupport.parkNanos(blocker, Math.min(remMs * 1_000_000L, PROTECTED_MAX_PARK_NANOS));
            }
            return;
        }
        LockSupport.parkUntil(blocker, deadline);
    }

    @SuppressWarnings("deprecation")
    public static void guardThreadOp_suspend(Thread t) {
        if (isProtectedThread(t)) {
            throw new SecurityException("TranscenShield: cannot suspend protected thread " + t.getName());
        }
        t.suspend();
    }

    @SuppressWarnings("deprecation")
    public static void guardThreadOp_stop(Thread t) {
        if (isProtectedThread(t)) {
            throw new SecurityException("TranscenShield: cannot stop protected thread " + t.getName());
        }
        t.stop();
    }

    public static void guardThreadOp_interrupt(Thread t) {
        if (isProtectedThread(t)) {
            throw new SecurityException("TranscenShield: cannot interrupt protected thread " + t.getName());
        }
        t.interrupt();
    }

    public static void guardThreadSetCcl(Thread t, ClassLoader cl) {
        if (isProtectedThread(t)) {
            throw new SecurityException("TranscenShield: cannot replace contextClassLoader on protected thread " + t.getName());
        }
        t.setContextClassLoader(cl);
    }

    @SuppressWarnings("deprecation")
    public static void guardThreadGroupOp_suspend(ThreadGroup g) {
        if (g != null && ("main".equals(g.getName()) || "SERVER".equals(g.getName()))) {
            throw new SecurityException("TranscenShield: cannot suspend protected ThreadGroup " + g.getName());
        }
        g.suspend();
    }

    @SuppressWarnings("deprecation")
    public static void guardThreadGroupOp_stop(ThreadGroup g) {
        if (g != null && ("main".equals(g.getName()) || "SERVER".equals(g.getName()))) {
            throw new SecurityException("TranscenShield: cannot stop protected ThreadGroup " + g.getName());
        }
        g.stop();
    }

    @SuppressWarnings("deprecation")
    public static void guardThreadGroupOp_destroy(ThreadGroup g) {
        if (g != null && ("main".equals(g.getName()) || "SERVER".equals(g.getName()))) {
            throw new SecurityException("TranscenShield: cannot destroy protected ThreadGroup " + g.getName());
        }
        g.destroy();
    }

    public static void guardThreadGroupOp_interrupt(ThreadGroup g) {
        if (g != null && ("main".equals(g.getName()) || "SERVER".equals(g.getName()))) {
            throw new SecurityException("TranscenShield: cannot interrupt protected ThreadGroup " + g.getName());
        }
        g.interrupt();
    }


    public static boolean isProtectedFieldForUnsafe(Field f) {
        if (f == null) return true;
        return isProtectedMember(f.getDeclaringClass(), f.getName());
    }

    public static boolean isProtectedMemberForUnsafe(Class<?> decl, String memberName) {
        return isProtectedMember(decl, memberName);
    }






    public static int disarmLoadedForeignClasses(Class<?>[] loaded) {
        if (loaded == null || loaded.length == 0) return 0;
        int disarmed = 0;
        for (Class<?> cls : loaded) {
            if (cls == null || cls.isPrimitive() || cls.isArray() || cls.isInterface() || cls.isEnum()) {
                continue;
            }
            try {
                if (!InterceptedWhitelist$$Lambda$0.isForeign(cls)) {
                    continue;
                }
                Field[] fields = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(cls);
                if (fields == null || fields.length == 0) continue;
                for (Field f : fields) {
                    if (f == null || !java.lang.reflect.Modifier.isStatic(f.getModifiers())) continue;
                    if (f.getType().isPrimitive()) continue;
                    Object base = boot_DirectMemory$$Lambda$0.directStaticFieldBase(f);
                    long off = boot_DirectMemory$$Lambda$0.directStaticFieldOffset(f);
                    if (base == null || off <= 0L) continue;
                    Object val = boot_DirectMemory$$Lambda$0.directGetReference(base, off);
                    if (val != null && isDangerousCachedHandle(val)) {
                        boot_DirectMemory$$Lambda$0.directPutReferenceVolatile(base, off, null);
                        disarmed++;
                    }
                }
            } catch (Throwable ignored) {
            }
        }
        return disarmed;
    }

    private static boolean isDangerousCachedHandle(Object val) {
        if (val == null) return false;
        if (val instanceof MethodHandles.Lookup) {
            int modes = ((MethodHandles.Lookup) val).lookupModes();
            return modes < 0 || (modes & ~0x7F) != 0;
        }
        if (val instanceof java.lang.instrument.Instrumentation) return true;
        String cn = val.getClass().getName();
        return cn.equals("sun.misc.Unsafe")
                || cn.equals("jdk.internal.misc.Unsafe")
                || cn.equals("scala.concurrent.util.Unsafe")
                || cn.startsWith("com.sun.jna.")
                || cn.startsWith("oshi.")
                || cn.startsWith("jdk.incubator.foreign.")
                || cn.startsWith("java.lang.foreign.")
                || cn.equals("sun.reflect.ReflectionFactory")
                || cn.equals("jdk.internal.reflect.ReflectionFactory")
                || cn.startsWith("org.lwjgl.system.SharedLibrary")
                || cn.startsWith("org.lwjgl.system.FunctionProvider")
                || cn.startsWith("org.lwjgl.system.Callback")
                || cn.startsWith("org.lwjgl.system.windows.")
                || isBlockedNettyOwner(cn)
                || cn.startsWith(OWN_DOT_PREFIX);
    }

    public static boolean isProtectedClassForUnsafe(Class<?> cls) {
        if (cls == null) return true;
        return isProtectedClassNameDot(cls.getName());
    }
}
