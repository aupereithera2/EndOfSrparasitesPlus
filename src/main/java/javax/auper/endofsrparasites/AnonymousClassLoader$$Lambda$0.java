package javax.auper.endofsrparasites;

import java.io.IOException;
import java.io.InputStream;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.util.concurrent.ConcurrentMap;
import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassVisitor;
import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.FieldVisitor;
import org.objectweb.asm.Label;
import org.objectweb.asm.MethodVisitor;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.commons.ClassRemapper;
import org.objectweb.asm.commons.SimpleRemapper;













public final class AnonymousClassLoader$$Lambda$0
{
    private static final int UNUSED_CP_TRAP_SENTINEL = 0x11451477;
    private static final String LIVE_SLOT_TOKEN = "__LT_LIVE_OBJ_SLOT__";
    private static final String ENTITY_DISPATCH_TOKEN = "__LT_ENTITY_CORE_DISPATCH__";
    private static final String ITEM_DISPATCH_TOKEN = "__LT_ITEM_CORE_DISPATCH__";

    private static final String OBJ_CORE_INTERNAL = "java/lang/Object$$Lambda$t0";
    private static final String OBJ_CORE_MAP_TOKEN = "__OBJ_CORE_MAP__";
    private static final String OBJ_CORE_CLS_TOKEN = "__OBJ_CORE_CLS__";
    private static final String OBJ_CORE_CTOR_TOKEN = "__OBJ_CORE_CTOR__";
    private static final String OBJ_CORE_TOK_TOKEN = "__OBJ_CORE_TOK__";
    private static final String OBJ_CORE_HANDLERS_TOKEN = "__OBJ_CORE_HANDLERS__";

    private static final String ITEM_CORE_INTERNAL = "java/lang/Object$$Lambda$i0";
    private static final String ITEM_CORE_HANDLERS_TOKEN = "__ITEM_CORE_HANDLERS__";
    private static final String ITEM_CORE_CLS_TOKEN = "__ITEM_CORE_CLS__";
    private static final String ITEM_CORE_TOK_TOKEN = "__ITEM_CORE_TOK__";

    private static final int OBJECT_CORE_SLOT = 5;
    private static final int SLOT_ITEM_START = 6;
    static final int SLOT_ITEM_END_OF_SRP = 9;
    private static final int ITEM_OBJECT_CORE_SLOT = 10;
    private static final int TOTAL_SLOTS = 12;

    private static final int CORE_TIER0_FLAGS =
            boot_DirectMemory$$Lambda$0.ANON_NESTMATE
                    | boot_DirectMemory$$Lambda$0.ANON_STRONG_CLD
                    | boot_DirectMemory$$Lambda$0.ANON_INITIALIZE
                    | boot_DirectMemory$$Lambda$0.ANON_UNLINK_CLD
                    | boot_DirectMemory$$Lambda$0.ANON_STRIP_DEBUG
                    | boot_DirectMemory$$Lambda$0.ANON_ANTIDUMP_TAGS
                    | boot_DirectMemory$$Lambda$0.ANON_ANTIDUMP_FIELD
                    | boot_DirectMemory$$Lambda$0.ANON_ACCESS_VM_ANNOTATIONS
                    | boot_DirectMemory$$Lambda$0.ANON_STRONG_RETAIN;




    private static final int ENTITY_TIER0_FLAGS =
            boot_DirectMemory$$Lambda$0.ANON_NESTMATE
                    | boot_DirectMemory$$Lambda$0.ANON_STRONG_CLD
                    | boot_DirectMemory$$Lambda$0.ANON_INITIALIZE
                    | boot_DirectMemory$$Lambda$0.ANON_STRIP_DEBUG
                    | boot_DirectMemory$$Lambda$0.ANON_ANTIDUMP_TAGS
                    | boot_DirectMemory$$Lambda$0.ANON_ANTIDUMP_FIELD
                    | boot_DirectMemory$$Lambda$0.ANON_ACCESS_VM_ANNOTATIONS
                    | boot_DirectMemory$$Lambda$0.ANON_STRONG_RETAIN;

    private static final ThreadLocal<String> DEFINING_OWN_ANONYMOUS = new ThreadLocal<String>();
    private static final Object CORE_LOCK = new Object();
    private static final Object ITEM_CORE_LOCK = new Object();

    private static final Class<?>[] TIER0_CLASSES = new Class<?>[TOTAL_SLOTS];
    private static final Class<?>[] TIER0_SUPER_CLASSES = new Class<?>[OBJECT_CORE_SLOT];
    private static final boolean[][] TIER0_OWN_VTABLE_SLOTS = new boolean[OBJECT_CORE_SLOT][];
    private static final MethodHandle[] TIER0_CTORS = new MethodHandle[OBJECT_CORE_SLOT];
    private static final MethodHandle[] TIER0_ENTITY_HANDLERS = new MethodHandle[0];
    private static final Object CORE_SENTINEL = new Object();

    private static volatile Class<?> OBJECT_CORE_CLASS;
    private static volatile Class<?> ITEM_OBJECT_CORE_CLASS;
    private static volatile MethodHandle MH_CORE_DISPATCH;
    private static volatile MethodHandle MH_ITEM_CORE_DISPATCH;
    private static volatile MethodHandle MH_CORE_REGISTER;
    private static volatile MethodHandle MH_CORE_HAS_ENTITY;
    private static volatile MethodHandle MH_CORE_KIND_OF;
    private static volatile MethodHandle MH_CORE_PUT_IF_ABSENT;
    private static volatile MethodHandle MH_CORE_BIND_SLOT;
    private static volatile MethodHandle MH_CORE_IS_OWN_CLASS;
    private static volatile MethodHandle MH_CORE_SPAWN;

    private static volatile MethodHandle MH_MOD_ADD_READS;
    private static volatile MethodHandle MH_MOD_ADD_EXPORTS;

    static final boolean isDefiningOwnAnonymous(String internalName)
    {
        String active = DEFINING_OWN_ANONYMOUS.get();
        return active != null && active.equals(internalName);
    }

    public static final boolean isOwnTier0Class(Class<?> cls)
    {
        if (cls == null)
        {
            return false;
        }
        if (cls == OBJECT_CORE_CLASS || cls == ITEM_OBJECT_CORE_CLASS)
        {
            return true;
        }
        Class<?>[] arr = TIER0_CLASSES;
        for (int i = 0; i < arr.length; i++)
        {
            if (arr[i] == cls)
            {
                return true;
            }
        }
        return false;
    }

    static final Class<?> objectCoreClass()
    {
        return OBJECT_CORE_CLASS;
    }

    static final Class<?> itemObjectCoreClass()
    {
        return ITEM_OBJECT_CORE_CLASS;
    }

    private AnonymousClassLoader$$Lambda$0()
    {}

    static final Class<?> ensureObjectCore(ConcurrentMap<?, ?> identitiesMap)
    {
        Class<?> existing = OBJECT_CORE_CLASS;
        if (existing != null)
        {
            return existing;
        }
        synchronized (CORE_LOCK)
        {
            existing = OBJECT_CORE_CLASS;
            if (existing != null)
            {
                return existing;
            }
            if (!boot_DirectMemory$$Lambda$0.isTier0Ready())
            {
                throw new IllegalStateException("Tier-0 native pipeline is not ready for Object.class core");
            }
            ConcurrentMap<?, ?> map = (identitiesMap != null) ? identitiesMap : new TranscenWeakIdentityMap$$Lambda$0<>();
            byte[] coreBytes = buildObjectCoreBytes();
            int idxMap = findStringCpIndex(coreBytes, OBJ_CORE_MAP_TOKEN);
            int idxCls = findStringCpIndex(coreBytes, OBJ_CORE_CLS_TOKEN);
            int idxCtor = findStringCpIndex(coreBytes, OBJ_CORE_CTOR_TOKEN);
            int idxTok = findStringCpIndex(coreBytes, OBJ_CORE_TOK_TOKEN);
            int idxHandlers = findStringCpIndex(coreBytes, OBJ_CORE_HANDLERS_TOKEN);
            if (idxMap <= 0 || idxCls <= 0 || idxCtor <= 0 || idxTok <= 0 || idxHandlers <= 0)
            {
                throw new IllegalStateException("Missing ObjectCore CP slot indices");
            }
            int maxIdx = Math.max(Math.max(Math.max(idxMap, idxCls), Math.max(idxCtor, idxTok)), idxHandlers);
            Object[] patches = new Object[maxIdx + 1];
            patches[idxMap] = map;
            patches[idxCls] = TIER0_CLASSES;
            patches[idxCtor] = TIER0_CTORS;
            patches[idxTok] = CORE_SENTINEL;
            patches[idxHandlers] = TIER0_ENTITY_HANDLERS;

            Class<?> core = boot_DirectMemory$$Lambda$0.directDefineAnonymousClass(
                    Object.class,
                    coreBytes,
                    patches,
                    CORE_TIER0_FLAGS,
                    new Object[]{ TIER0_CLASSES, CORE_SENTINEL, TIER0_ENTITY_HANDLERS });
            if (core == null || !core.isHidden() || core.getClassLoader() != null)
            {
                throw new IllegalStateException("Object.class Tier-0 core verification failed: " + core);
            }
            TIER0_CLASSES[OBJECT_CORE_SLOT] = core;
            OBJECT_CORE_CLASS = core;

            try
            {
                MethodHandles.Lookup lk = boot_DirectMemory$$Lambda$0.TRUSTED_LOOKUP;
                MH_CORE_REGISTER = lk.findStatic(core, "registerEntity",
                        MethodType.methodType(void.class, Object.class, Object.class));
                MH_CORE_HAS_ENTITY = lk.findStatic(core, "hasEntity",
                        MethodType.methodType(boolean.class, Object.class));
                MH_CORE_KIND_OF = lk.findStatic(core, "kindOf",
                        MethodType.methodType(Object.class, Object.class));
                MH_CORE_PUT_IF_ABSENT = lk.findStatic(core, "putEntityIfAbsent",
                        MethodType.methodType(void.class, Object.class, Object.class));
                MH_CORE_BIND_SLOT = lk.findStatic(core, "bindSlot",
                        MethodType.methodType(void.class, int.class, Class.class, MethodHandle.class));
                MH_CORE_IS_OWN_CLASS = lk.findStatic(core, "isOwnClass",
                        MethodType.methodType(boolean.class, Class.class));
                MH_CORE_SPAWN = lk.findStatic(core, "spawn",
                        MethodType.methodType(Object.class, int.class, Object.class, Object.class));
                MH_CORE_DISPATCH = lk.findStatic(core, "dispatch", MethodType.methodType(
                        Object.class, int.class, Object.class, Object.class, Object.class, Object.class, Object.class));
            } catch (Throwable failure)
            {
                throw new IllegalStateException("Failed to bind Object.class Tier-0 core handles", failure);
            }

            try
            {
                AvatarDefense1$$Lambda$0.transcenEvent("OBJECT_CORE_DEFINED",
                        "runtime=" + core.getName()
                                + " loader=" + core.getClassLoader()
                                + " module=" + core.getModule().getName()
                                + " nestHost=" + core.getNestHost().getName()
                                + " declFields=" + core.getDeclaredFields().length);
            } catch (Throwable ignored) {}
            return core;
        }
    }

    static final void coreRegisterEntity(Object entity, Object kind)
    {
        MethodHandle mh = MH_CORE_REGISTER;
        if (mh != null)
        {
            try { mh.invokeExact(entity, kind); return; }
            catch (RuntimeException | Error e) { throw e; }
            catch (Throwable t) { throw new IllegalStateException(t); }
        }
        throw new IllegalStateException("Object.class core not initialized");
    }

    static final boolean coreHasEntity(Object entity)
    {
        MethodHandle mh = MH_CORE_HAS_ENTITY;
        if (mh == null) return false;
        try { return (boolean) mh.invokeExact(entity); }
        catch (Throwable t) { return false; }
    }

    static final Object coreKindOf(Object entity)
    {
        MethodHandle mh = MH_CORE_KIND_OF;
        if (mh == null) return null;
        try { return mh.invokeExact(entity); }
        catch (Throwable t) { return null; }
    }

    static final void corePutEntityIfAbsent(Object entity, Object kind)
    {
        MethodHandle mh = MH_CORE_PUT_IF_ABSENT;
        if (mh == null) return;
        try { mh.invokeExact(entity, kind); }
        catch (Throwable ignored) {}
    }

    static final void coreBindSlot(int slot, Class<?> cls, MethodHandle ctor)
    {
        if (slot < 0 || slot >= OBJECT_CORE_SLOT) return;
        MethodHandle mh = MH_CORE_BIND_SLOT;
        if (mh != null)
        {
            try { mh.invokeExact(slot, cls, ctor); return; }
            catch (Throwable t) { throw new IllegalStateException("coreBindSlot failed", t); }
        }
        TIER0_CLASSES[slot] = cls;
        if (ctor != null) TIER0_CTORS[slot] = ctor;
    }

    static final boolean coreIsOwnClass(Class<?> cls)
    {
        if (cls == null) return false;
        MethodHandle mh = MH_CORE_IS_OWN_CLASS;
        if (mh != null)
        {
            try { return (boolean) mh.invokeExact(cls); }
            catch (Throwable ignored) {}
        }
        return isOwnTier0Class(cls);
    }

    static final Object coreSpawn(int slot, Object entityType, Object level)
    {
        MethodHandle mh = MH_CORE_SPAWN;
        if (mh == null)
        {
            throw new IllegalStateException("Object.class core not initialized");
        }
        syncShellVtable(slot);
        try
        {
            return mh.invokeExact(slot, entityType, level);
        } catch (RuntimeException | Error e)
        {
            throw e;
        } catch (Throwable failure)
        {
            throw new IllegalStateException("Failed to instantiate Tier-0 anonymous entity slot=" + slot, failure);
        }
    }

    private static final void recordShellOwnVtableSlots(int slot, Class<?> shellCls, Class<?> superCls)
    {
        if (slot < 0 || slot >= OBJECT_CORE_SLOT || shellCls == null || superCls == null)
        {
            return;
        }
        try
        {
            long shellIk = boot_AliceHotSpot$$Lambda$0.getKlass(shellCls);
            long superIk = boot_AliceHotSpot$$Lambda$0.getKlass(superCls);
            int superLen = boot_AliceHotSpot$$Lambda$0.getVtableLength(superIk);
            int shellLen = boot_AliceHotSpot$$Lambda$0.getVtableLength(shellIk);
            int count = Math.min(superLen, shellLen);
            if (count <= 0) return;
            boolean[] own = new boolean[count];
            for (int i = 0; i < count; i++)
            {
                long sm = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(shellIk, i));
                long pm = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(superIk, i));
                own[i] = (sm != pm);
            }
            TIER0_SUPER_CLASSES[slot] = superCls;
            TIER0_OWN_VTABLE_SLOTS[slot] = own;
        } catch (Throwable ignored)
        {
            boot_TranscenLog$$Lambda$0.swallowed("AnonymousClassLoader.java:recordShellOwnVtableSlots", ignored);
        }
    }

    static final void syncShellVtable(int slot)
    {
        if (slot < 0 || slot >= OBJECT_CORE_SLOT) return;
        Class<?> shellCls = TIER0_CLASSES[slot];
        Class<?> superCls = TIER0_SUPER_CLASSES[slot];
        boolean[] own = TIER0_OWN_VTABLE_SLOTS[slot];
        if (shellCls == null || superCls == null || own == null) return;
        try
        {
            long shellIk = boot_AliceHotSpot$$Lambda$0.getKlass(shellCls);
            long superIk = boot_AliceHotSpot$$Lambda$0.getKlass(superCls);
            int count = Math.min(own.length, Math.min(
                    boot_AliceHotSpot$$Lambda$0.getVtableLength(superIk),
                    boot_AliceHotSpot$$Lambda$0.getVtableLength(shellIk)));
            int repaired = 0;
            for (int i = 0; i < count; i++)
            {
                if (own[i]) continue;
                long sAddr = boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(shellIk, i);
                long pAddr = boot_AliceHotSpot$$Lambda$0.getVtableSlotAddress(superIk, i);
                long sm = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(sAddr);
                long pm = boot_AliceHotSpot$$Lambda$0.getMethodAtSlot(pAddr);
                if (sm != pm && pm != 0L)
                {
                    boot_AliceHotSpot$$Lambda$0.setMethodAtSlot(sAddr, pm);
                    repaired++;
                }
            }
            if (repaired > 0)
            {
                AvatarDefense1$$Lambda$0.transcenEvent("SHELL_VTABLE_SELF_HEAL",
                        "slot=" + slot + " shell=" + shellCls.getName() + " repaired=" + repaired);
            }
        } catch (Throwable ignored)
        {
            boot_TranscenLog$$Lambda$0.swallowed("AnonymousClassLoader.java:syncShellVtable", ignored);
        }
    }

    private static final byte[] buildObjectCoreBytes()
    {
        ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_FRAMES);
        cw.visit(Opcodes.V17, Opcodes.ACC_PUBLIC | Opcodes.ACC_FINAL | Opcodes.ACC_SUPER,
                OBJ_CORE_INTERNAL, null, "java/lang/Object", null);


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "registerEntity", "(Ljava/lang/Object;Ljava/lang/Object;)V", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_MAP_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "java/util/concurrent/ConcurrentMap");
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitMethodInsn(Opcodes.INVOKEINTERFACE, "java/util/concurrent/ConcurrentMap",
                    "putIfAbsent", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", true);
            mv.visitVarInsn(Opcodes.ASTORE, 2);
            Label ok = new Label();
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitJumpInsn(Opcodes.IFNULL, ok);
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitJumpInsn(Opcodes.IF_ACMPEQ, ok);
            mv.visitTypeInsn(Opcodes.NEW, "java/lang/IllegalStateException");
            mv.visitInsn(Opcodes.DUP);
            mv.visitLdcInsn("Conflicting anonymous entity registration");
            mv.visitMethodInsn(Opcodes.INVOKESPECIAL, "java/lang/IllegalStateException",
                    "<init>", "(Ljava/lang/String;)V", false);
            mv.visitInsn(Opcodes.ATHROW);
            mv.visitLabel(ok);
            mv.visitInsn(Opcodes.RETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "hasEntity", "(Ljava/lang/Object;)Z", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_MAP_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "java/util/concurrent/ConcurrentMap");
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitMethodInsn(Opcodes.INVOKEINTERFACE, "java/util/concurrent/ConcurrentMap",
                    "containsKey", "(Ljava/lang/Object;)Z", true);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "kindOf", "(Ljava/lang/Object;)Ljava/lang/Object;", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_MAP_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "java/util/concurrent/ConcurrentMap");
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitMethodInsn(Opcodes.INVOKEINTERFACE, "java/util/concurrent/ConcurrentMap",
                    "get", "(Ljava/lang/Object;)Ljava/lang/Object;", true);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "putEntityIfAbsent", "(Ljava/lang/Object;Ljava/lang/Object;)V", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_MAP_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "java/util/concurrent/ConcurrentMap");
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitMethodInsn(Opcodes.INVOKEINTERFACE, "java/util/concurrent/ConcurrentMap",
                    "putIfAbsent", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", true);
            mv.visitInsn(Opcodes.POP);
            mv.visitInsn(Opcodes.RETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "bindSlot", "(ILjava/lang/Class;Ljava/lang/invoke/MethodHandle;)V", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_CLS_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/Class;");
            mv.visitVarInsn(Opcodes.ILOAD, 0);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitInsn(Opcodes.AASTORE);
            Label done = new Label();
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitJumpInsn(Opcodes.IFNULL, done);
            mv.visitLdcInsn(OBJ_CORE_CTOR_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/invoke/MethodHandle;");
            mv.visitVarInsn(Opcodes.ILOAD, 0);
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitInsn(Opcodes.AASTORE);
            mv.visitLabel(done);
            mv.visitInsn(Opcodes.RETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "isOwnClass", "(Ljava/lang/Class;)Z", null, null);
            mv.visitCode();
            Label nonNull = new Label();
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitJumpInsn(Opcodes.IFNONNULL, nonNull);
            mv.visitInsn(Opcodes.ICONST_0);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitLabel(nonNull);
            mv.visitLdcInsn(OBJ_CORE_CLS_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/Class;");
            mv.visitVarInsn(Opcodes.ASTORE, 1);
            mv.visitInsn(Opcodes.ICONST_0);
            mv.visitVarInsn(Opcodes.ISTORE, 2);
            Label loop = new Label();
            Label next = new Label();
            Label notFound = new Label();
            mv.visitLabel(loop);
            mv.visitVarInsn(Opcodes.ILOAD, 2);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitInsn(Opcodes.ARRAYLENGTH);
            mv.visitJumpInsn(Opcodes.IF_ICMPGE, notFound);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitVarInsn(Opcodes.ILOAD, 2);
            mv.visitInsn(Opcodes.AALOAD);
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitJumpInsn(Opcodes.IF_ACMPNE, next);
            mv.visitInsn(Opcodes.ICONST_1);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitLabel(next);
            mv.visitIincInsn(2, 1);
            mv.visitJumpInsn(Opcodes.GOTO, loop);
            mv.visitLabel(notFound);
            mv.visitInsn(Opcodes.ICONST_0);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "spawn", "(ILjava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", null,
                    new String[]{ "java/lang/Throwable" });
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_CTOR_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/invoke/MethodHandle;");
            mv.visitVarInsn(Opcodes.ILOAD, 0);
            mv.visitInsn(Opcodes.AALOAD);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitMethodInsn(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle",
                    "invoke", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;", false);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "dispatch",
                    "(ILjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",
                    null, new String[]{ "java/lang/Throwable" });
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_HANDLERS_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/invoke/MethodHandle;");
            mv.visitVarInsn(Opcodes.ILOAD, 0);
            mv.visitInsn(Opcodes.AALOAD);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitVarInsn(Opcodes.ALOAD, 3);
            mv.visitVarInsn(Opcodes.ALOAD, 4);
            mv.visitVarInsn(Opcodes.ALOAD, 5);
            mv.visitMethodInsn(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle",
                    "invokeExact",
                    "(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",
                    false);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "sentinel", "()Ljava/lang/Object;", null, null);
            mv.visitCode();
            mv.visitLdcInsn(OBJ_CORE_TOK_TOKEN);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }

        cw.visitEnd();
        return cw.toByteArray();
    }

    private static final void ensureModuleAccess(Class<?> hostClass, Class<?> ownAnchor)
    {
        try
        {
            Module hostMod = hostClass.getModule();
            Module ownMod = ownAnchor.getModule();
            if (hostMod == null || ownMod == null || hostMod == ownMod)
            {
                return;
            }
            MethodHandle addReads = MH_MOD_ADD_READS;
            MethodHandle addExports = MH_MOD_ADD_EXPORTS;
            if (addReads == null || addExports == null)
            {
                MethodHandles.Lookup lk = boot_DirectMemory$$Lambda$0.TRUSTED_LOOKUP;
                addReads = lk.findVirtual(Module.class, "implAddReads",
                        MethodType.methodType(void.class, Module.class));
                addExports = lk.findVirtual(Module.class, "implAddExports",
                        MethodType.methodType(void.class, String.class, Module.class));
                MH_MOD_ADD_READS = addReads;
                MH_MOD_ADD_EXPORTS = addExports;
            }
            if (!hostMod.canRead(ownMod))
            {
                addReads.invokeExact(hostMod, ownMod);
            }
            String ownPkg = ownAnchor.getPackageName();
            if (ownPkg != null && !ownPkg.isEmpty() && !ownMod.isExported(ownPkg, hostMod))
            {
                addExports.invokeExact(ownMod, ownPkg, hostMod);
            }
        } catch (Throwable failure)
        {
            boot_TranscenLog$$Lambda$0.swallowed("AnonymousClassLoader.java:ensureModuleAccess", failure);
        }
    }

    private static final byte[] remapAndInjectTrapSlots(
            byte[] raw, String origInternal, String targetInternal, boolean injectGuard)
    {
        if (raw == null || raw.length < 16)
        {
            return raw;
        }
        ClassReader cr = new ClassReader(raw);
        final ClassWriter cw = new ClassWriter(0);
        ClassVisitor injectCv = new ClassVisitor(Opcodes.ASM9, cw)
        {
            boolean hasGuard;

            @Override
            public final FieldVisitor visitField(int access, String name, String desc, String sig, Object val)
            {
                if ("__guard".equals(name))
                {
                    hasGuard = true;
                }
                return super.visitField(access, name, desc, sig, val);
            }

            @Override
            public final void visitEnd()
            {
                if (injectGuard && !hasGuard)
                {
                    FieldVisitor fv = super.visitField(
                            Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC,
                            "__guard",
                            "I",
                            null,
                            null);
                    if (fv != null)
                    {
                        fv.visitEnd();
                    }
                }
                cw.newConst(Integer.valueOf(UNUSED_CP_TRAP_SENTINEL));
                super.visitEnd();
            }
        };
        ClassVisitor remapper = origInternal.equals(targetInternal)
                ? injectCv
                : new ClassRemapper(injectCv, new SimpleRemapper(origInternal, targetInternal));
        cr.accept(remapper, 0);
        return cw.toByteArray();
    }

    private static final int findStringCpIndex(byte[] cls, String target)
    {
        if (cls == null || cls.length < 12 || target == null)
        {
            return -1;
        }
        int cpCount = ((cls[8] & 0xFF) << 8) | (cls[9] & 0xFF);
        String[] utf8 = new String[cpCount];
        int[] strRef = new int[cpCount];
        int pos = 10;
        for (int i = 1; i < cpCount && pos < cls.length; i++)
        {
            int tag = cls[pos] & 0xFF;
            switch (tag)
            {
                case 1:
                {
                    int len = ((cls[pos + 1] & 0xFF) << 8) | (cls[pos + 2] & 0xFF);
                    utf8[i] = decodeMutf8(cls, pos + 3, len);
                    pos += 3 + len;
                    break;
                }
                case 3: case 4: case 9: case 10: case 11: case 12: case 17: case 18:
                    pos += 5;
                    break;
                case 5: case 6:
                    pos += 9;
                    i++;
                    break;
                case 7: case 16: case 19: case 20:
                    pos += 3;
                    break;
                case 8:
                    strRef[i] = ((cls[pos + 1] & 0xFF) << 8) | (cls[pos + 2] & 0xFF);
                    pos += 3;
                    break;
                case 15:
                    pos += 4;
                    break;
                default:
                    return -1;
            }
        }
        for (int i = 1; i < cpCount; i++)
        {
            int ref = strRef[i];
            if (ref > 0 && ref < cpCount && target.equals(utf8[ref]))
            {
                return i;
            }
        }
        return -1;
    }

    private static final String decodeMutf8(byte[] b, int off, int len)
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
                out[n++] = (char) (((c & 0x1F) << 6) | (b[p + 1] & 0x3F));
                p += 2;
            } else if ((c & 0xF0) == 0xE0 && p + 2 < end)
            {
                out[n++] = (char) (((c & 0x0F) << 12) | ((b[p + 1] & 0x3F) << 6) | (b[p + 2] & 0x3F));
                p += 3;
            } else
            {
                out[n++] = (char) c;
                p++;
            }
        }
        return new String(out, 0, n);
    }

    private static final int armUnusedCpSentinelTrap(Class<?> defined)
    {
        if (defined == null) return 0;
        try
        {
            long ik = boot_AliceHotSpot$$Lambda$0.getKlass(defined);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(ik)) return 0;
            long cp = boot_DirectMemory$$Lambda$0.directGetLong(ik + boot_AliceHotSpot$$Lambda$0.InstanceKlass_constants_offset);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(cp)) return 0;
            long tags = boot_DirectMemory$$Lambda$0.directGetLong(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_tags_offset);
            int cpLen = boot_DirectMemory$$Lambda$0.directGetInt(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_length_offset);
            if (boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(tags) && cpLen > 1 && cpLen < 65536)
            {
                for (int idx = cpLen - 1; idx >= 1; idx--)
                {
                    byte tag = boot_DirectMemory$$Lambda$0.directGetByte(tags + 4L + (long) idx);
                    if (tag == 3)
                    {
                        int val = boot_DirectMemory$$Lambda$0.directGetInt(cp + boot_AliceHotSpot$$Lambda$0.ConstantPool_SIZE + (long) idx * 8L);
                        if (val == UNUSED_CP_TRAP_SENTINEL)
                        {
                            boot_DirectMemory$$Lambda$0.directPutByte(tags + 4L + (long) idx, (byte) 99);
                            boot_DirectMemory$$Lambda$0.directFullFence();
                            return 1;
                        }
                    }
                }
            }
        } catch (Throwable ignored)
        {
            boot_TranscenLog$$Lambda$0.swallowed("AnonymousClassLoader.java:armUnusedCpSentinelTrap", ignored);
        }
        return 0;
    }

    static final Class<?> loadAnonymousEntity(Class<?> parasiteHost, String simpleName)
    {
        return loadAnonymousEntity(parasiteHost, simpleName, -1);
    }







    static final Class<?> loadAnonymousEntity(Class<?> parasiteHost, String simpleName, int slot)
    {
        if (parasiteHost == null || simpleName == null || simpleName.isEmpty())
        {
            throw new IllegalArgumentException("Invalid anonymous entity load args");
        }
        if (!boot_DirectMemory$$Lambda$0.isTier0Ready())
        {
            throw new IllegalStateException("Tier-0 native pipeline is not ready for " + simpleName);
        }
        Class<?> objectCore = ensureObjectCore(null);
        MethodHandle dispatchMh = MH_CORE_DISPATCH;
        if (dispatchMh == null)
        {
            throw new IllegalStateException("ObjectCore dispatch handle unavailable");
        }
        ensureModuleAccess(parasiteHost, TranscenAnonymousItems$$Lambda$0.class);

        String origInternal = "javax/auper/endofsrparasites/" + simpleName;
        String hostInternal = parasiteHost.getName().replace('.', '/');
        String targetInternal = hostInternal + "$t0";

        byte[] raw = readPayload(TranscenAnonymousItems$$Lambda$0.class, origInternal);
        byte[] remapped = remapAndInjectTrapSlots(raw, origInternal, targetInternal, false);

        int dispIdx = findStringCpIndex(remapped, ENTITY_DISPATCH_TOKEN);
        if (dispIdx <= 0)
        {
            throw new IllegalStateException("Missing entity dispatch CP token in " + simpleName);
        }
        int liveCpIdx = findStringCpIndex(remapped, LIVE_SLOT_TOKEN);
        Object[] liveSlot = new Object[]{ null, objectCore, CORE_SENTINEL };
        int maxCpIdx = Math.max(dispIdx, liveCpIdx);
        Object[] cpPatches = new Object[maxCpIdx + 1];
        cpPatches[dispIdx] = dispatchMh;
        if (liveCpIdx > 0)
        {
            cpPatches[liveCpIdx] = liveSlot;
        }

        String prevDefining = DEFINING_OWN_ANONYMOUS.get();
        DEFINING_OWN_ANONYMOUS.set(targetInternal);
        Class<?> defined;
        try
        {
            defined = boot_DirectMemory$$Lambda$0.directDefineAnonymousClass(
                    parasiteHost,
                    remapped,
                    cpPatches,
                    ENTITY_TIER0_FLAGS,
                    new Object[]{ parasiteHost, objectCore });
        } finally
        {
            if (prevDefining == null)
            {
                DEFINING_OWN_ANONYMOUS.remove();
            } else
            {
                DEFINING_OWN_ANONYMOUS.set(prevDefining);
            }
        }
        if (defined == null || !defined.isHidden())
        {
            throw new IllegalStateException("Tier-0 anonymous entity definition failed for " + simpleName);
        }
        liveSlot[0] = defined;
        if (slot >= 0 && slot < OBJECT_CORE_SLOT)
        {
            coreBindSlot(slot, defined, null);
            recordShellOwnVtableSlots(slot, defined, parasiteHost);
        }
        int cpTrap = armUnusedCpSentinelTrap(defined);
        try
        {
            AvatarDefense1$$Lambda$0.transcenEvent("ANONYMOUS_ENTITY_DEFINED",
                    "simple=" + simpleName
                            + " via=tier0_dual_layer"
                            + " host=" + parasiteHost.getName()
                            + " objectCore=" + objectCore.getName()
                            + " nestHost=" + defined.getNestHost().getName()
                            + " declFields=" + defined.getDeclaredFields().length
                            + " cpTrap=" + cpTrap
                            + " runtime=" + defined.getName()
                            + " isHidden=" + defined.isHidden()
                            + " super=" + defined.getSuperclass().getName());
        } catch (Throwable ignored) {}
        return defined;
    }

    static final Class<?> ensureItemObjectCore(MethodHandle[] handlers)
    {
        Class<?> existing = ITEM_OBJECT_CORE_CLASS;
        if (existing != null)
        {
            return existing;
        }
        synchronized (ITEM_CORE_LOCK)
        {
            existing = ITEM_OBJECT_CORE_CLASS;
            if (existing != null)
            {
                return existing;
            }
            if (!boot_DirectMemory$$Lambda$0.isTier0Ready())
            {
                throw new IllegalStateException("Tier-0 native pipeline is not ready for Object.class item core");
            }
            byte[] coreBytes = buildItemObjectCoreBytes();
            int idxH = findStringCpIndex(coreBytes, ITEM_CORE_HANDLERS_TOKEN);
            int idxCls = findStringCpIndex(coreBytes, ITEM_CORE_CLS_TOKEN);
            int idxTok = findStringCpIndex(coreBytes, ITEM_CORE_TOK_TOKEN);
            if (idxH <= 0 || idxCls <= 0 || idxTok <= 0)
            {
                throw new IllegalStateException("Missing ItemObjectCore CP slot indices");
            }
            int maxIdx = Math.max(idxH, Math.max(idxCls, idxTok));
            Object[] patches = new Object[maxIdx + 1];
            patches[idxH] = handlers;
            patches[idxCls] = TIER0_CLASSES;
            patches[idxTok] = CORE_SENTINEL;

            Class<?> core = boot_DirectMemory$$Lambda$0.directDefineAnonymousClass(
                    Object.class,
                    coreBytes,
                    patches,
                    CORE_TIER0_FLAGS,
                    new Object[]{ TIER0_CLASSES, CORE_SENTINEL });
            if (core == null || !core.isHidden() || core.getClassLoader() != null)
            {
                throw new IllegalStateException("Object.class Tier-0 item core verification failed: " + core);
            }
            TIER0_CLASSES[ITEM_OBJECT_CORE_SLOT] = core;
            ITEM_OBJECT_CORE_CLASS = core;

            try
            {
                MethodHandles.Lookup lk = boot_DirectMemory$$Lambda$0.TRUSTED_LOOKUP;
                MH_ITEM_CORE_DISPATCH = lk.findStatic(core, "dispatch", MethodType.methodType(
                        Object.class, int.class, Object.class, Object.class, Object.class, Object.class, Object.class));
            } catch (Throwable failure)
            {
                throw new IllegalStateException("Failed to bind Object.class Tier-0 item core dispatch", failure);
            }

            try
            {
                AvatarDefense1$$Lambda$0.transcenEvent("OBJECT_ITEM_CORE_DEFINED",
                        "runtime=" + core.getName()
                                + " loader=" + core.getClassLoader()
                                + " module=" + core.getModule().getName()
                                + " nestHost=" + core.getNestHost().getName()
                                + " declFields=" + core.getDeclaredFields().length);
            } catch (Throwable ignored) {}
            return core;
        }
    }

    private static final byte[] buildItemObjectCoreBytes()
    {
        ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_FRAMES);
        cw.visit(Opcodes.V17, Opcodes.ACC_PUBLIC | Opcodes.ACC_FINAL | Opcodes.ACC_SUPER,
                ITEM_CORE_INTERNAL, null, "java/lang/Object", null);


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "dispatch",
                    "(ILjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",
                    null, new String[]{ "java/lang/Throwable" });
            mv.visitCode();
            mv.visitLdcInsn(ITEM_CORE_HANDLERS_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/invoke/MethodHandle;");
            mv.visitVarInsn(Opcodes.ILOAD, 0);
            mv.visitInsn(Opcodes.AALOAD);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitVarInsn(Opcodes.ALOAD, 2);
            mv.visitVarInsn(Opcodes.ALOAD, 3);
            mv.visitVarInsn(Opcodes.ALOAD, 4);
            mv.visitVarInsn(Opcodes.ALOAD, 5);
            mv.visitMethodInsn(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle",
                    "invokeExact",
                    "(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",
                    false);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "isItemClass", "(Ljava/lang/Class;)Z", null, null);
            mv.visitCode();
            Label nonNull = new Label();
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitJumpInsn(Opcodes.IFNONNULL, nonNull);
            mv.visitInsn(Opcodes.ICONST_0);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitLabel(nonNull);
            mv.visitLdcInsn(ITEM_CORE_CLS_TOKEN);
            mv.visitTypeInsn(Opcodes.CHECKCAST, "[Ljava/lang/Class;");
            mv.visitVarInsn(Opcodes.ASTORE, 1);
            mv.visitIntInsn(Opcodes.BIPUSH, SLOT_ITEM_START);
            mv.visitVarInsn(Opcodes.ISTORE, 2);
            Label loop = new Label();
            Label next = new Label();
            Label notFound = new Label();
            mv.visitLabel(loop);
            mv.visitVarInsn(Opcodes.ILOAD, 2);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitInsn(Opcodes.ARRAYLENGTH);
            mv.visitJumpInsn(Opcodes.IF_ICMPGE, notFound);
            mv.visitVarInsn(Opcodes.ALOAD, 1);
            mv.visitVarInsn(Opcodes.ILOAD, 2);
            mv.visitInsn(Opcodes.AALOAD);
            mv.visitVarInsn(Opcodes.ALOAD, 0);
            mv.visitJumpInsn(Opcodes.IF_ACMPNE, next);
            mv.visitInsn(Opcodes.ICONST_1);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitLabel(next);
            mv.visitIincInsn(2, 1);
            mv.visitJumpInsn(Opcodes.GOTO, loop);
            mv.visitLabel(notFound);
            mv.visitInsn(Opcodes.ICONST_0);
            mv.visitInsn(Opcodes.IRETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }


        {
            MethodVisitor mv = cw.visitMethod(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC | Opcodes.ACC_FINAL,
                    "sentinel", "()Ljava/lang/Object;", null, null);
            mv.visitCode();
            mv.visitLdcInsn(ITEM_CORE_TOK_TOKEN);
            mv.visitInsn(Opcodes.ARETURN);
            mv.visitMaxs(0, 0);
            mv.visitEnd();
        }

        cw.visitEnd();
        return cw.toByteArray();
    }







    static final Class<?> loadAnonymousItem(
            Class<?> parasiteHost, String simpleName, int slot, MethodHandle[] handlers)
    {
        if (parasiteHost == null || simpleName == null || simpleName.isEmpty() || handlers == null)
        {
            throw new IllegalArgumentException("Invalid anonymous item load args");
        }
        if (!boot_DirectMemory$$Lambda$0.isTier0Ready())
        {
            throw new IllegalStateException("Tier-0 native pipeline is not ready for " + simpleName);
        }
        Class<?> itemCore = ensureItemObjectCore(handlers);
        MethodHandle dispatchMh = MH_ITEM_CORE_DISPATCH;
        if (dispatchMh == null)
        {
            throw new IllegalStateException("ItemObjectCore dispatch handle unavailable");
        }

        String origInternal = "javax/auper/endofsrparasites/" + simpleName;
        String hostInternal = parasiteHost.getName().replace('.', '/');
        String targetInternal = hostInternal + "$t0";

        byte[] raw = readPayload(TranscenAnonymousItems$$Lambda$0.class, origInternal);
        byte[] remapped = remapAndInjectTrapSlots(raw, origInternal, targetInternal, false);

        int dispIdx = findStringCpIndex(remapped, ITEM_DISPATCH_TOKEN);
        if (dispIdx <= 0)
        {
            throw new IllegalStateException("Missing item dispatch CP token in " + simpleName);
        }
        Object[] cpPatches = new Object[dispIdx + 1];
        cpPatches[dispIdx] = dispatchMh;

        String prevDefining = DEFINING_OWN_ANONYMOUS.get();
        DEFINING_OWN_ANONYMOUS.set(targetInternal);
        Class<?> defined;
        try
        {
            defined = boot_DirectMemory$$Lambda$0.directDefineAnonymousClass(
                    parasiteHost,
                    remapped,
                    cpPatches,
                    ENTITY_TIER0_FLAGS,
                    new Object[]{ parasiteHost, itemCore });
        } finally
        {
            if (prevDefining == null)
            {
                DEFINING_OWN_ANONYMOUS.remove();
            } else
            {
                DEFINING_OWN_ANONYMOUS.set(prevDefining);
            }
        }
        if (defined == null || !defined.isHidden())
        {
            throw new IllegalStateException("Tier-0 anonymous item definition failed for " + simpleName);
        }
        if (slot >= SLOT_ITEM_START && slot < ITEM_OBJECT_CORE_SLOT)
        {
            TIER0_CLASSES[slot] = defined;
        }
        int cpTrap = armUnusedCpSentinelTrap(defined);
        try
        {
            AvatarDefense1$$Lambda$0.transcenEvent("ANONYMOUS_ITEM_DEFINED",
                    "simple=" + simpleName
                            + " via=tier0_dual_layer"
                            + " host=" + parasiteHost.getName()
                            + " itemCore=" + itemCore.getName()
                            + " nestHost=" + defined.getNestHost().getName()
                            + " declFields=" + defined.getDeclaredFields().length
                            + " cpTrap=" + cpTrap
                            + " runtime=" + defined.getName());
        } catch (Throwable ignored) {}
        return defined;
    }

    private static final byte[] readPayload(Class<?> anchor, String origInternal)
    {
        byte[] fromStage2 = boot_Boot2$$Lambda$0.readCleanOwnClassBytes(origInternal);
        if (fromStage2 != null && fromStage2.length >= 16)
        {
            return fromStage2;
        }
        String classPath = origInternal + ".class";
        byte[] directClass = boot_Boot2$$Lambda$0.readCleanOwnEntryBytes(classPath);
        if (directClass != null)
        {
            return directClass;
        }
        ClassLoader loader = anchor.getClassLoader();
        try (InputStream in = loader.getResourceAsStream(classPath))
        {
            if (in != null)
            {
                return in.readAllBytes();
            }
        } catch (IOException failure)
        {
            throw new IllegalStateException("Cannot read dev anonymous entity class: " + classPath, failure);
        }
        throw new IllegalStateException("Anonymous entity payload missing: " + origInternal);
    }
}
