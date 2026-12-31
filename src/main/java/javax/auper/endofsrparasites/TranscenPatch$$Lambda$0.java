package javax.auper.endofsrparasites;

import javax.auper.endofsrparasites.interceptor.ForeignBytecodeShield$$Lambda$0;
import javax.auper.endofsrparasites.interceptor.ReflectionInterceptor$$Lambda$0;
import javax.auper.endofsrparasites.interceptor.UnsafeInterceptor$$Lambda$0;
import java.util.*;
import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import net.minecraft.world.entity.*;


public final class TranscenPatch$$Lambda$0
{
    private static volatile boolean transcenInstalled;
    private record TranscenClassKey(ClassLoader loader,String name)
    {}
    private static final Set<TranscenClassKey> TRANSCEN_SEEN=java.util.concurrent.ConcurrentHashMap.newKeySet();
    private static final java.util.concurrent.CompletableFuture<Void> TRANSCEN_BOOT=new java.util.concurrent.CompletableFuture<>();
    public static final void transcenAwait()
    {
        try
        {TRANSCEN_BOOT.join();}catch(Throwable failure)
        {AvatarDefense1$$Lambda$0.transcenFatal("await mandatory defense readiness",failure);}
    }
    private static final Set<Class<?>> TRANSCEN_READY=Collections.newSetFromMap(new TranscenWeakIdentityMap$$Lambda$0<>());
    private static final Set<Class<?>> TRANSCEN_SKIP_RETRANSFORM=Collections.newSetFromMap(new TranscenWeakIdentityMap$$Lambda$0<>());
    private static final ThreadLocal<Class<?>> DEOPT_RETRANSFORM_TARGET = new ThreadLocal<Class<?>>();
    private static final ThreadLocal<Class<?>> CLEAN_REDEFINE_TARGET = new ThreadLocal<Class<?>>();
    private static final Map<TranscenClassKey, long[]> EMITTED_FINGERPRINTS = new java.util.concurrent.ConcurrentHashMap<>();

    static final boolean tryRedefineFromCleanResource(Class<?> type) {
        if (type == null || type.isHidden() || type.isArray() || type.isPrimitive() || !transcenInstalled) {
            return false;
        }
        ClassLoader loader = type.getClassLoader();
        String slash = type.getName().replace('.', '/');
        byte[] cleanBytes = InterceptedWhitelist$$Lambda$0.isOwn(type)
                ? boot_Boot2$$Lambda$0.readCleanOwnClassBytes(slash)
                : InterceptedWhitelist$$Lambda$0.readCleanWhitelistedBytes(type, slash);
        if (cleanBytes == null) {
            String res = slash + ".class";
            try (java.io.InputStream in = loader == null
                    ? ClassLoader.getSystemResourceAsStream(res)
                    : loader.getResourceAsStream(res)) {
                if (in != null) {
                    cleanBytes = in.readAllBytes();
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:40", ignored); 
                return false;
            }
        }
        if (cleanBytes == null || cleanBytes.length < 16) {
            return false;
        }
        byte[] rebuilt;
        try {
            byte[] patched = transcenRewriteCore(loader, type, cleanBytes, false);
            rebuilt = patched != null ? patched : cleanBytes;
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:50", ignored); 
            return false;
        }
        Class<?> prev = CLEAN_REDEFINE_TARGET.get();
        CLEAN_REDEFINE_TARGET.set(type);
        try {
            return TranscenNative$$Lambda$0.redefine(type, rebuilt);
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:57", ignored); 
            return false;
        } finally {
            if (prev == null) {
                CLEAN_REDEFINE_TARGET.remove();
            } else {
                CLEAN_REDEFINE_TARGET.set(prev);
            }
        }
    }

    static final boolean retransformDeopt(Class<?> type) {



        if (type == null || type.isHidden() || !transcenInstalled) {
            return false;
        }
        Class<?> prev = DEOPT_RETRANSFORM_TARGET.get();
        DEOPT_RETRANSFORM_TARGET.set(type);
        try {
            return TranscenNative$$Lambda$0.retransformForDeopt(type);
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:79", ignored); 
            return false;
        } finally {
            if (prev == null) {
                DEOPT_RETRANSFORM_TARGET.remove();
            } else {
                DEOPT_RETRANSFORM_TARGET.set(prev);
            }
        }
    }
    private static final Set<String> STORAGE_OWNERS = Set.of(
            "net/minecraft/world/level/entity/EntityLookup",
            "net/minecraft/world/level/entity/EntityTickList",
            "net/minecraft/server/level/ChunkMap",
            "net/minecraft/world/level/entity/PersistentEntitySectionManager",
            "net/minecraft/world/level/entity/EntitySectionStorage",
            "net/minecraft/world/level/entity/EntitySection",
            "net/minecraft/world/level/entity/LevelEntityGetterAdapter",
            "net/minecraft/server/level/ServerLevel",
            "net/minecraft/util/ClassInstanceMultiMap");
    private static final Set<String> STORAGE_FIELDS = Set.of(
            "byId", "f_156807_", "byUuid", "f_156808_", "active", "f_156903_",
            "entityMap", "f_140150_", "knownUuids", "f_157491_", "visibleEntityStorage", "f_157494_",
            "sectionStorage", "f_157495_", "f_156941_", "visibleEntities", "f_156940_",
            "sections", "f_156852_", "sectionIds", "f_156853_", "storage", "f_156827_",
            "entityManager", "f_143244_", "entityTickList", "f_143243_", "navigatingMobs", "f_143246_",
            "allInstances", "f_13529_", "byClass", "f_13527_");
    private static final Set<String> MIXIN_ENTITY_HOSTS = Set.of(
            "net/minecraft/world/entity/Entity",
            "net/minecraft/world/entity/LivingEntity",
            "net/minecraft/world/entity/Mob",
            "net/minecraft/world/entity/monster/Zombie");
    private static final Set<String> MIXIN_CONTAINER_HOSTS = Set.of(
            "net/minecraft/world/level/entity/EntityLookup",
            "net/minecraft/world/level/entity/EntitySection",
            "net/minecraft/world/level/entity/EntitySectionStorage",
            "net/minecraft/world/level/entity/EntityTickList",
            "net/minecraft/world/level/entity/PersistentEntitySectionManager",
            "net/minecraft/world/level/entity/TransientEntitySectionManager",
            "net/minecraft/world/level/entity/LevelEntityGetterAdapter",
            "net/minecraft/world/level/Level",
            "net/minecraft/server/level/ServerLevel",
            "net/minecraft/client/multiplayer/ClientLevel",
            "net/minecraft/commands/arguments/selector/EntitySelector",
            "net/minecraft/server/level/ChunkMap",
            "net/minecraft/util/ClassInstanceMultiMap");

    private static final long[] fingerprintBytes(byte[] bytes) {
        long h1 = 0xcbf29ce484222325L;
        long h2 = 0x84222325cbf29ce4L;
        int len = bytes.length;
        for (int i = 0; i < len; i++) {
            long b = bytes[i] & 0xFFL;
            h1 = (h1 ^ b) * 0x100000001b3L;
            h2 = (h2 ^ (b + i)) * 0x100000001b3L;
        }
        return new long[] {len, h1, h2};
    }

    private static final boolean sameFingerprint(long[] a, long[] b) {
        return a != null && b != null && a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
    }
    private TranscenPatch$$Lambda$0()
    {}
    static final synchronized void transcenStart()
    {
        if(transcenInstalled)return;
        try
        {
        AvatarDefense1$$Lambda$0.transcenOpen();AvatarDefense1$$Lambda$0.transcenPhase("INDEXING");

        new ClassNode();new ClassWriter(0);new InsnList();Class.forName("javax.auper.endofsrparasites.InterceptedWhitelist$$Lambda$0");Class.forName("javax.auper.endofsrparasites.VanillaClassRestorer$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AntiByteCodeModifying$$Lambda$0");Class.forName("javax.auper.endofsrparasites.interceptor.ForeignBytecodeShield$$Lambda$0");Class.forName("javax.auper.endofsrparasites.interceptor.ReflectionInterceptor$$Lambda$0");AllReturnClass$$Lambda$0.transcenPrepare();Class.forName("javax.auper.endofsrparasites.boot_DirectMemory$$Lambda$0");Class.forName("javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.interceptor.UnsafeInterceptor$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AvatarAbsoluteKillClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AvatarKillselfClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AvatarEntityGetterClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AvatarLevelDefenseClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.AvatarEntityDefenseClass$$Lambda$0");Class.forName("javax.auper.endofsrparasites.HealthFieldAnalyser$$Lambda$0");
        TranscenFrameRepair$$Lambda$0.transcenWarm();FirstProtect$$Lambda$0.transcenWarm();getTrustedAtRules();
        BootGateBridge$$Lambda$0.wire();
        if(!TranscenNative$$Lambda$0.install(TranscenPatch$$Lambda$0.class))throw new IllegalStateException("Native class-load health protection unavailable");
        transcenInstalled=true;AvatarDefense1$$Lambda$0.transcenPhase("NATIVE_INSTALLED");transcenRequired(Entity.class);transcenEnsure(net.minecraft.world.entity.monster.Zombie.class);transcenEnsure(LivingEntity.class);transcenRequired(net.minecraft.network.syncher.SynchedEntityData.class);transcenRequired(net.minecraft.world.level.entity.EntityTickList.class);
        HealthClampAgent$$Lambda$0.startJvmtiSweep();
        final Class<?>[] loaded=TranscenNative$$Lambda$0.loadedClasses();
        if(loaded==null)throw new IllegalStateException("JVMTI loaded-class enumeration failed");
        transcenVerifyOwnLoaded(loaded);
        ForeignBytecodeShield$$Lambda$0.disarmLoadedForeignClasses(loaded);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(boot_AliceHotSpot$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(boot_DirectMemory$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(AntiByteCodeModifying$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(TranscenNative$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(TranscenHolderProtect$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(AvatarRessurectClass$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(AvatarEntityDefenseClass$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(UnsafeInterceptor$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(ForeignBytecodeShield$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(ReflectionInterceptor$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.protectClassMetadata(AvatarLevelDefenseClass$$Lambda$0.class);
        javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.neutralizeForeignManagerHooks();
        AvatarDefense1$$Lambda$0.transcenEvent("LOADED_CLASSES","count="+loaded.length);
        for(Class<?> type:loaded) {
            String name=type.getName();
            if(name.equals("net.minecraft.client.Minecraft")
                    ||name.equals("net.minecraft.client.multiplayer.ClientPacketListener")
                    ||name.equals("net.minecraft.server.network.ServerGamePacketListenerImpl")
                    ||name.equals("net.minecraft.server.level.ChunkMap")
                    ||name.equals("net.minecraft.server.level.ChunkMap$TrackedEntity")
                    ||name.equals("net.minecraftforge.client.gui.overlay.VanillaGuiOverlay")
                    ||name.equals("net.minecraft.client.renderer.entity.EntityRenderDispatcher")
                    ||name.equals("net.minecraft.client.renderer.GameRenderer")
                    ||name.equals("net.minecraft.client.gui.components.BossHealthOverlay")
                    ||name.equals("net.minecraft.server.MinecraftServer")
                    ||name.equals("net.minecraft.client.renderer.LevelRenderer")
                    ||name.equals("net.minecraft.world.level.entity.PersistentEntitySectionManager")
                    ||name.equals("net.minecraft.world.level.entity.TransientEntitySectionManager")
                    ||name.equals("net.minecraft.world.level.entity.LevelEntityGetterAdapter")
                    ||name.equals("net.minecraftforge.client.gui.overlay.ForgeGui")
                    ||name.equals("net.minecraft.client.gui.Gui")
                    ||name.equals("net.minecraft.client.gui.GuiGraphics")
                    ||name.equals("net.minecraft.client.renderer.entity.LivingEntityRenderer")
                    ||name.equals("com.mojang.blaze3d.vertex.BufferBuilder")
                    ||name.equals("net.minecraft.world.level.entity.EntityLookup")
                    ||name.equals("net.minecraft.world.level.entity.EntitySection")
                    ||name.equals("net.minecraft.world.level.entity.EntitySectionStorage")
                    ||name.equals("net.minecraft.util.ClassInstanceMultiMap")
                    ||name.equals("net.minecraft.client.multiplayer.ClientLevel")
                    ||name.equals("net.minecraft.client.multiplayer.ClientLevel$EntityCallbacks")
                    ||name.equals("net.minecraft.client.particle.ParticleEngine")
                    ||name.equals("net.minecraft.server.level.ServerLevel")
                    ||name.equals("net.minecraft.server.level.ServerLevel$EntityCallbacks")
                    ||name.equals("net.minecraft.world.level.Level")
                    ||name.equals("net.minecraft.world.level.chunk.LevelChunk")
                    ||name.equals("net.minecraft.world.level.chunk.LevelChunkSection")
                    ||name.equals("net.minecraft.world.BossEvent")
                    ||name.equals("net.minecraft.server.level.ServerBossEvent")
                    ||name.equals("net.minecraft.commands.Commands")
                    ||name.equals("com.mojang.brigadier.tree.CommandNode")
                    ||name.equals("net.minecraftforge.eventbus.ListenerList")
                    ||name.equals("net.minecraft.commands.arguments.selector.EntitySelector")
                    ||name.equals("net.minecraft.commands.arguments.MessageArgument")
                    ||name.equals("net.minecraft.commands.arguments.MessageArgument$Part")
                    ||name.equals("net.minecraft.commands.arguments.EntityArgument")
                    ||name.equals("net.minecraftforge.server.command.EntityCommand")
                    ||name.equals("net.minecraftforge.server.command.EntityCommand$EntityListCommand")
                    ||name.equals("net.minecraft.world.inventory.CraftingMenu")
                    ||name.equals("net.minecraft.world.inventory.ResultSlot")) {
                transcenRequired(type);
            }
        }
        AvatarDefense1$$Lambda$0.transcenPhase("PREPARING_CLASSES");
        transcenRecheck(loaded);
        final Class<?>[] refreshed=TranscenNative$$Lambda$0.loadedClasses();
        VanillaClassRestorer$$Lambda$0.indexLoadedClasses(refreshed);
        ConstMethodPatcher$$Lambda$0.neuterKakikuHotspots(refreshed);
        AvatarAbsoluteKillClass$$Lambda$0.warmupIndex();
        AvatarLevelDefenseClass$$Lambda$0.neuterCommandEventPermanent();
        AntiByteCodeModifying$$Lambda$0.scanLoadedOwnClasses(refreshed);
        boot_KlassptrAvatarClass$$Lambda$0.protectCoreMethodSlots();
        AvatarDefense1$$Lambda$0.transcenPhase("READY");
        TRANSCEN_BOOT.complete(null);
        }catch(Throwable failure)
        {TRANSCEN_BOOT.completeExceptionally(failure);AvatarDefense1$$Lambda$0.transcenFatal("install mandatory native/class guards",failure);}
    }

    private static final byte[] transcenReadCleanOwnBytes(ClassLoader loader, String ownName) {
        byte[] direct = boot_Boot2$$Lambda$0.readCleanOwnClassBytes(ownName);
        if (direct != null) {
            return direct;
        }
        String res = ownName + ".class";
        ClassLoader ownLoader = TranscenPatch$$Lambda$0.class.getClassLoader();
        try (java.io.InputStream stream = ownLoader != null ? ownLoader.getResourceAsStream(res) : null) {
            if (stream != null) {
                return stream.readAllBytes();
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:229", ignored); 
        }
        if (loader != null && loader != ownLoader) {
            try (java.io.InputStream stream = loader.getResourceAsStream(res)) {
                if (stream != null) {
                    return stream.readAllBytes();
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:236", ignored); 
            }
        }
        return null;
    }

    private static final void transcenVerifyOwnLoaded(Class<?>[] loaded) {
        List<Class<?>> ownTypes = new ArrayList<Class<?>>();
        List<byte[]> cleanPayloads = new ArrayList<byte[]>();
        java.util.Map<String, byte[]> dmCleanMap = null;
        try {
            ClassLoader ownLoader = TranscenPatch$$Lambda$0.class.getClassLoader();
            for (int i = 0; i < loaded.length; i++) {
                Class<?> type = loaded[i];
                if (type == null || type.isArray() || type.isPrimitive() || type.isInterface() || type.isHidden()) {
                    continue;
                }
                if (type.getClassLoader() != ownLoader) {
                    continue;
                }
                String name = type.getName();
                if (!InterceptedWhitelist$$Lambda$0.isOwn(type)
                        || name.contains("/0x") || name.contains("+0x")
                        || name.contains("$Proxy")) {
                    continue;
                }
                String internal = name.replace('.', '/');
                byte[] clean;
                if (internal.equals("javax/auper/endofsrparasites/boot_DirectMemory$$Lambda$0")
                        || internal.startsWith("javax/auper/endofsrparasites/boot_DirectMemory$$Lambda$0$")
                        || internal.equals("javax/auper/endofsrparasites/boot_VaultKey$$Lambda$0")
                        || internal.startsWith("javax/auper/endofsrparasites/boot_VaultKey$$Lambda$0$")) {
                    if (dmCleanMap == null) {
                        dmCleanMap = boot_Stage0$$Lambda$0.extractCleanDirectMemoryClasses(TranscenPatch$$Lambda$0.class);
                    }
                    clean = dmCleanMap != null ? dmCleanMap.get(internal) : null;
                    if (clean == null) {
                        clean = transcenReadCleanOwnBytes(type.getClassLoader(), internal);
                    }
                } else {
                    clean = transcenReadCleanOwnBytes(type.getClassLoader(), internal);
                }
                if (clean != null && clean.length >= 16) {
                    ownTypes.add(type);
                    cleanPayloads.add(clean);
                }
            }
            if (!ownTypes.isEmpty()) {
                Class<?>[] typeArr = ownTypes.toArray(new Class<?>[0]);
                byte[][] bytesArr = cleanPayloads.toArray(new byte[0][]);
                boolean batchOk = TranscenNative$$Lambda$0.redefineOwnBatch(typeArr, bytesArr);
                if (!batchOk) {
                    for (int i = 0; i < typeArr.length; i++) {
                        TranscenNative$$Lambda$0.redefineOwn(typeArr[i], bytesArr[i]);
                    }
                }
                boot_DirectMemory$$Lambda$0.verifyStubLocks();
            }
        } finally {
            if (dmCleanMap != null) {
                for (byte[] b : dmCleanMap.values()) {
                    if (b != null) {
                        java.util.Arrays.fill(b, (byte) 0);
                    }
                }
            }
        }
    }
    private static final void transcenRequired(Class<?> type)
    {
        if(TRANSCEN_SKIP_RETRANSFORM.contains(type))return;
        AvatarDefense1$$Lambda$0.transcenEvent("CLASS_BEGIN",AvatarDefense1$$Lambda$0.transcenType(type));
        if(!TranscenFrameRepair$$Lambda$0.transcenSingle(type))
        {
            TRANSCEN_SKIP_RETRANSFORM.add(type);
            AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; "+TranscenNative$$Lambda$0.retransformFailure());
            return;
        }
        AvatarDefense1$$Lambda$0.transcenEvent("CLASS_READY",AvatarDefense1$$Lambda$0.transcenType(type));
    }
    private static final void transcenRecheck(Class<?>[] loaded)
    {
        HealthFieldAnalyser$$Lambda$0.scanLoaded(loaded);
        int protectedClasses=0;List<Class<?>> batch=new ArrayList<>();
        for(Class<?> type:loaded)
        {

            String name=type.getName();
            if(AllReturnClass$$Lambda$0.transcenVisualLibrary(name))
            {
                AvatarDefense1$$Lambda$0.transcenDetail("GECKOLIB_COMPAT_SKIP",name);continue;
            }
            if(TRANSCEN_SEEN.contains(new TranscenClassKey(type.getClassLoader(),name.replace('.','/')))||TRANSCEN_SKIP_RETRANSFORM.contains(type))continue;
            if(type.isArray()||type.isPrimitive()||type.isHidden()||type.getClassLoader()==null||InterceptedWhitelist$$Lambda$0.isNonGameLayerLoader(type.getClassLoader())||name.contains("/0x")||name.contains("+0x")||InterceptedWhitelist$$Lambda$0.isOwn(type)||InterceptedWhitelist$$Lambda$0.isJdkOrLibrary(type)||(InterceptedWhitelist$$Lambda$0.isForge(type)&&!name.startsWith("net.minecraftforge.server.command.")))continue;
            if(!transcenModernType(type))continue;
            if(InterceptedWhitelist$$Lambda$0.isForeign(type))
            {
                try
                {
                    TranscenRecords$$Lambda$0.transcenPrepare(type);
                }catch(LinkageError|RuntimeException failure)
                {
                    TRANSCEN_SKIP_RETRANSFORM.add(type);
                    AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; recordPrepare="+failure);
                    continue;
                }
                batch.add(type);if(batch.size()==64)
                {protectedClasses+=transcenBatch(batch);batch.clear();}continue;
            }
            try {
                String slashName = name.replace('.', '/');
                byte[] inspectBytes = InterceptedWhitelist$$Lambda$0.readCleanWhitelistedBytes(type, slashName);
                if (inspectBytes == null) {
                    try (java.io.InputStream stream = type.getResourceAsStream("/" + slashName + ".class")) {
                        if (stream != null) {
                            inspectBytes = stream.readAllBytes();
                        }
                    }
                }
                if (inspectBytes == null) {
                    AvatarDefense1$$Lambda$0.transcenDetail("INSPECT_NO_RESOURCE", AvatarDefense1$$Lambda$0.transcenType(type));
                    continue;
                }
                ClassNode node = new ClassNode();
                new ClassReader(inspectBytes).accept(node, ClassReader.SKIP_DEBUG | ClassReader.SKIP_FRAMES);
                boolean needsRewrite=false;
                for(MethodNode method:node.methods)
                {
                    for(AbstractInsnNode instruction:method.instructions)
                    {
                        if(instruction instanceof FieldInsnNode)
                        {
                            FieldInsnNode field=(FieldInsnNode)instruction;
                            if(field.getOpcode()==Opcodes.PUTFIELD&&((field.owner.equals("net/minecraft/world/entity/Entity")&&(field.name.equals("position")||field.name.equals("f_19825_")||field.name.equals("deltaMovement")||field.name.equals("f_19827_")||field.name.equals("removalReason")||field.name.equals("f_146795_")||field.name.equals("levelCallback")||field.name.equals("f_146801_")||field.name.equals("canUpdate")||field.name.equals("level")||field.name.equals("f_19853_")||field.name.equals("noPhysics")||field.name.equals("f_19794_")))||(field.desc.equals("D")&&(field.name.equals("f_19854_")||field.name.equals("f_19855_")||field.name.equals("f_19856_")||field.name.equals("f_19790_")||field.name.equals("f_19791_")||field.name.equals("f_19792_")||((field.owner.equals("net/minecraft/world/entity/Entity")||field.owner.equals("net/minecraft/world/entity/LivingEntity"))&&(field.name.equals("xo")||field.name.equals("yo")||field.name.equals("zo")||field.name.equals("xOld")||field.name.equals("yOld")||field.name.equals("zOld")))))||(field.owner.equals("net/minecraft/world/entity/LivingEntity")&&(field.name.equals("hurtTime")||field.name.equals("f_20916_")||field.name.equals("hurtDuration")||field.name.equals("f_20917_")||field.name.equals("deathTime")||field.name.equals("f_20919_")||field.name.equals("dead")||field.name.equals("f_20890_")))))
                            {
                                needsRewrite=true;break;
                            }
                            if(field.getOpcode()==Opcodes.GETFIELD&&field.desc.equals("I")&&((field.owner.equals("net/minecraft/world/entity/LivingEntity")&&(field.name.equals("hurtTime")||field.name.equals("deathTime")))||field.name.equals("f_20916_")||field.name.equals("f_20919_")))
                            {
                                needsRewrite=true;break;
                            }
                        }
                        if(instruction instanceof MethodInsnNode)
                        {
                            MethodInsnNode call=(MethodInsnNode)instruction;
                            if((call.getOpcode()==Opcodes.INVOKEVIRTUAL||call.getOpcode()==Opcodes.INVOKEINTERFACE||call.getOpcode()==Opcodes.INVOKESTATIC)&&HealthClampAgent$$Lambda$0.isWatchedCall(call.owner,call.name,call.desc))
                            {
                                needsRewrite=true;break;
                            }
                        }
                        if(instruction instanceof InvokeDynamicInsnNode)
                        {
                            InvokeDynamicInsnNode indy=(InvokeDynamicInsnNode)instruction;
                            if(indy.bsm!=null&&"java/lang/invoke/LambdaMetafactory".equals(indy.bsm.getOwner())
                                    &&indy.bsmArgs!=null&&indy.bsmArgs.length>=2&&indy.bsmArgs[1] instanceof Handle)
                            {
                                Handle impl=(Handle)indy.bsmArgs[1];
                                if((impl.getTag()==Opcodes.H_INVOKEVIRTUAL||impl.getTag()==Opcodes.H_INVOKEINTERFACE)
                                        &&HealthClampAgent$$Lambda$0.isWatchedCall(impl.getOwner(),impl.getName(),impl.getDesc()))
                                {
                                    needsRewrite=true;break;
                                }
                            }
                        }
                    }
                    if(needsRewrite)break;
                }
                if(needsRewrite)batch.add(type);
            }catch(java.io.IOException|LinkageError|RuntimeException failure)
            {
                TRANSCEN_SKIP_RETRANSFORM.add(type);
                AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; inspect="+failure);
                continue;
            }
            if(batch.contains(type))
            {
                try
                {
                    TranscenRecords$$Lambda$0.transcenPrepare(type);
                }catch(LinkageError|RuntimeException failure)
                {
                    batch.remove(type);
                    TRANSCEN_SKIP_RETRANSFORM.add(type);
                    AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; recordPrepare="+failure);
                    continue;
                }
            }
            if(batch.size()>=64)
            {protectedClasses+=transcenBatch(batch);batch.clear();}
        }
        protectedClasses+=transcenBatch(batch);
        
    }
    private static final boolean isClassUnlinkable(Class<?> type)
    {
        try
        {
            ClassLoader cl = type.getClassLoader();
            long[] methods = boot_AliceHotSpot$$Lambda$0.listMethods(type);
            if (methods != null)
            {
                for (int i = 0; i < methods.length; i++)
                {
                    String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(methods[i]);
                    if (desc != null && !desc.isEmpty())
                    {
                        java.lang.invoke.MethodType.fromMethodDescriptorString(desc, cl);
                    }
                }
            }
            boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(type);
            return false;
        }catch(LinkageError | TypeNotPresentException ignored)
        {
            return true;
        }catch(Throwable ignored)
        {
            return false;
        }
    }
    private static final int transcenBatch(List<Class<?>> batch)
    {
        if(batch.isEmpty())return 0;
        long started=System.nanoTime();
        for(Class<?> type:batch)AvatarDefense1$$Lambda$0.transcenDetail("BATCH_MEMBER",AvatarDefense1$$Lambda$0.transcenType(type));
        if(TranscenFrameRepair$$Lambda$0.transcenBatchQuiet(batch.toArray(new Class<?>[0])))
        {AvatarDefense1$$Lambda$0.transcenEvent("BATCH_READY","count="+batch.size()+" elapsedMs="+(System.nanoTime()-started)/1_000_000L);return batch.size();}
        String batchErr=TranscenNative$$Lambda$0.retransformFailure();
        AvatarDefense1$$Lambda$0.transcenEvent("BATCH_FAILED","count="+batch.size()+" error="+batchErr+"; checking individual classes");
        List<Class<?>> remaining=batch;
        if(batchErr!=null&&batchErr.contains("jvmtiError=21"))
        {
            List<Class<?>> linkable=new ArrayList<>(batch.size());
            int skipped=0;
            for(Class<?> type:batch)
            {
                if(isClassUnlinkable(type))
                {
                    TRANSCEN_SKIP_RETRANSFORM.add(type);
                    AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; unlinkable(jvmtiError=21)");
                    skipped++;
                }else
                {
                    linkable.add(type);
                }
            }
            if(linkable.isEmpty())return 0;
            if(skipped>0&&TranscenFrameRepair$$Lambda$0.transcenBatchQuiet(linkable.toArray(new Class<?>[0])))
            {
                AvatarDefense1$$Lambda$0.transcenEvent("BATCH_READY","count="+linkable.size()+" skipped="+skipped+" elapsedMs="+(System.nanoTime()-started)/1_000_000L);
                return linkable.size();
            }
            remaining=linkable;
        }
        int changed=0;for(Class<?> type:remaining)
        {
            AvatarDefense1$$Lambda$0.transcenEvent("RETRY_CLASS",AvatarDefense1$$Lambda$0.transcenType(type));
            if(TranscenFrameRepair$$Lambda$0.transcenSingle(type))changed++;
            else
            {
                TRANSCEN_SKIP_RETRANSFORM.add(type);
                AvatarDefense1$$Lambda$0.transcenEvent("RETRANSFORM_SKIP",AvatarDefense1$$Lambda$0.transcenType(type)+"; "+TranscenNative$$Lambda$0.retransformFailure());
            }
        }
        return changed;
    }
    static final void transcenEnsure(Class<?> type)
    {
        if(!transcenInstalled)return;
        try
        {for(Class<?> clazz=type;clazz!=null&&LivingEntity.class.isAssignableFrom(clazz);clazz=clazz.getSuperclass())if(!TRANSCEN_READY.contains(clazz))
        {
            if(ConstMethodPatcher$$Lambda$0.isClassNeutered(clazz))
            {TRANSCEN_READY.add(clazz);continue;}
            if(clazz.isHidden()||!TranscenNative$$Lambda$0.isModifiable(clazz))
            {
                String className=clazz.getName();
                boolean trueHidden=className.contains("+0x")||className.contains("/0x");
                if(!InterceptedWhitelist$$Lambda$0.isTrustedOrOwn(clazz))
                {
                    if(!trueHidden&&!TRANSCEN_SKIP_RETRANSFORM.contains(clazz))
                    {
                        if(TranscenFrameRepair$$Lambda$0.transcenSingle(clazz))
                        {
                            TRANSCEN_READY.add(clazz);
                            continue;
                        }
                        TRANSCEN_SKIP_RETRANSFORM.add(clazz);
                    }
                    if(AllReturnClass$$Lambda$0.transcenActive)
                    {
                        ConstMethodPatcher$$Lambda$0.neuterEntityClass(clazz);
                        TRANSCEN_READY.add(clazz);
                    }
                }
                continue;
            }
            if(TRANSCEN_SEEN.contains(new TranscenClassKey(clazz.getClassLoader(),clazz.getName().replace('.','/'))))
            {TRANSCEN_READY.add(clazz);continue;}
            transcenRequired(clazz);TRANSCEN_READY.add(clazz);
        }}catch(Throwable failure)
        {AvatarDefense1$$Lambda$0.transcenFatal("prepare entity health contract: "+AvatarDefense1$$Lambda$0.transcenType(type),failure);}
    }
    static final float transcenReported(Object value,float reported)
    {
        if(AllReturnClass$$Lambda$0.transcenAnnihilateAllMode&&value instanceof LivingEntity&&!AllReturnClass$$Lambda$0.isAllReturnAttacker(value))return 0.0F;
        if(value instanceof LivingEntity)
        {
            LivingEntity living=(LivingEntity)value;
            return EngenderHooks$$Lambda$0.clampHealth(living,AvatarAbsoluteDamageClass$$Lambda$0.transcenClampedHealth(living,reported));
        }
        return AvatarAbsoluteDamageClass$$Lambda$0.transcenHud(value,reported);
    }
    static final boolean transcenDead(Object value,boolean reported)
    {if(AllReturnClass$$Lambda$0.transcenAnnihilateAllMode&&value instanceof LivingEntity&&!AllReturnClass$$Lambda$0.isAllReturnAttacker(value))return true;return EngenderHooks$$Lambda$0.custom_isDeadOrDyingReturn(reported,value)||(value instanceof LivingEntity&&AvatarAbsoluteDamageClass$$Lambda$0.transcenMarked((LivingEntity)value));}
    static final boolean transcenAlive(Object value,boolean reported)
    {if(AllReturnClass$$Lambda$0.transcenAnnihilateAllMode&&value instanceof LivingEntity&&!AllReturnClass$$Lambda$0.isAllReturnAttacker(value))return false;return EngenderHooks$$Lambda$0.custom_isAliveReturn(reported,value)&&!(value instanceof LivingEntity&&AvatarAbsoluteDamageClass$$Lambda$0.transcenMarked((LivingEntity)value));}
    static final boolean transcenTick(Object value)
    {
        if(AvatarAbsoluteKillClass$$Lambda$0.transcenStopped(value))return false;
        if(value instanceof net.minecraft.world.entity.player.Player)
        {
            net.minecraft.world.entity.player.Player player=(net.minecraft.world.entity.player.Player)value;
            if(player instanceof net.minecraft.server.level.ServerPlayer||player.isLocalPlayer())return true;
        }
        if(!(value instanceof Entity))return true;
        Entity entity=(Entity)value;
        return !AvatarAbsoluteDamageClass$$Lambda$0.transcenMarkedEntity(entity)&&!TranscenAnnihilation$$Lambda$0.transcenDoomed(entity);
    }
    private static final boolean transcenModernType(Class<?> type)
    {
        String slash=type.getName().replace('.','/');
        byte[] clean=InterceptedWhitelist$$Lambda$0.isOwn(type)
                ?boot_Boot2$$Lambda$0.readCleanOwnClassBytes(slash)
                :InterceptedWhitelist$$Lambda$0.readCleanWhitelistedBytes(type, slash);
        if(clean!=null&&clean.length>=8)
        {
            return ((((clean[6]&0xFF)<<8)|(clean[7]&0xFF))>=50);
        }
        String resource=slash+".class";
        try(java.io.InputStream stream=type.getClassLoader()==null?ClassLoader.getSystemResourceAsStream(resource):type.getClassLoader().getResourceAsStream(resource))
        {
            if(stream==null)return false;
            byte[] header=stream.readNBytes(8);
            return header.length>=8&&((((header[6]&0xFF)<<8)|(header[7]&0xFF))>=50);
        }catch(Exception ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:444", ignored); return false;}
    }
    private static final boolean isProtectedMcForgeJvmClass(ClassLoader loader, Class<?> type, String name)
    {
        if (name == null || name.isEmpty() || name.contains("/0x") || name.contains("+0x")
                || name.contains("$Proxy") || name.contains("$$Lambda"))
        {
            return false;
        }
        if (!(name.startsWith("net/minecraft/")
                || name.startsWith("net/minecraftforge/")
                || name.startsWith("cpw/mods/")
                || name.startsWith("java/")
                || name.startsWith("javax/")
                || name.startsWith("jdk/")
                || name.startsWith("sun/")
                || name.startsWith("com/sun/")))
        {
            return false;
        }

        java.security.ProtectionDomain activePd = boot_Boot2$$Lambda$0.CURRENT_CFLH_PD.get();
        if (activePd == null && type != null) activePd = type.getProtectionDomain();
        if (activePd != null)
        {
            if (ForeignBytecodeShield$$Lambda$0.isPhysicallyForeignModPd(activePd, name))
            {
                return false;
            }
            try
            {
                java.security.CodeSource cs = activePd.getCodeSource();
                java.net.URL loc = cs != null ? cs.getLocation() : null;
                if (loc != null)
                {
                    String s = loc.toString().toLowerCase(java.util.Locale.ROOT).replace('\\', '/');
                    if (s.contains("/mods/"))
                    {
                        return false;
                    }
                }
            } catch (Throwable ignored)
            {
                return false;
            }
        }
        return true;
    }

    private static final byte[] readCleanSystemBytes(ClassLoader loader, Class<?> type, String name)
    {
        byte[] clean = InterceptedWhitelist$$Lambda$0.readCleanWhitelistedBytes(type, name);
        if (clean != null && clean.length >= 16)
        {
            return clean;
        }
        String res = name + ".class";
        try (java.io.InputStream in = loader == null
                ? ClassLoader.getSystemResourceAsStream(res)
                : loader.getResourceAsStream(res))
        {
            if (in != null)
            {
                byte[] b = in.readAllBytes();
                if (b != null && b.length >= 16) return b;
            }
        } catch (Throwable ignored)
        {
        }
        return null;
    }

    private static final class TrustedAtRule
    {
        final int visFlags;
        final int visRank;
        final int finalOp;
        final String member;

        TrustedAtRule(int visFlags, int visRank, int finalOp, String member)
        {
            this.visFlags = visFlags;
            this.visRank = visRank;
            this.finalOp = finalOp;
            this.member = member;
        }
    }

    private static volatile Map<String, List<TrustedAtRule>> TRUSTED_AT_RULES;

    private static final void parseTrustedAtBytes(byte[] raw, Map<String, List<TrustedAtRule>> out)
    {
        if (raw == null || raw.length == 0)
        {
            return;
        }
        String text = new String(raw, java.nio.charset.StandardCharsets.UTF_8);
        String[] lines = text.split("\\r?\\n");
        for (int i = 0; i < lines.length; i++)
        {
            String line = lines[i];
            int hash = line.indexOf('#');
            if (hash >= 0) line = line.substring(0, hash);
            line = line.trim();
            if (line.isEmpty()) continue;
            String[] parts = line.split("\\s+");
            if (parts.length < 2) continue;
            String mod = parts[0];
            int finalOp = 0;
            if (mod.endsWith("-f"))
            {
                finalOp = -1;
                mod = mod.substring(0, mod.length() - 2);
            } else if (mod.endsWith("+f"))
            {
                finalOp = 1;
                mod = mod.substring(0, mod.length() - 2);
            }
            int visFlags;
            int visRank;
            if ("public".equals(mod)) { visFlags = Opcodes.ACC_PUBLIC; visRank = 3; }
            else if ("protected".equals(mod)) { visFlags = Opcodes.ACC_PROTECTED; visRank = 2; }
            else if ("default".equals(mod)) { visFlags = 0; visRank = 1; }
            else if ("private".equals(mod)) { visFlags = Opcodes.ACC_PRIVATE; visRank = 0; }
            else continue;
            String clsInternal = parts[1].replace('.', '/');
            String member = parts.length >= 3 ? parts[2] : null;
            List<TrustedAtRule> list = out.get(clsInternal);
            if (list == null)
            {
                list = new ArrayList<>();
                out.put(clsInternal, list);
            }
            list.add(new TrustedAtRule(visFlags, visRank, finalOp, member));

            if (member == null)
            {
                int dollar = clsInternal.lastIndexOf('$');
                if (dollar > 0)
                {
                    String outer = clsInternal.substring(0, dollar);
                    List<TrustedAtRule> outerList = out.get(outer);
                    if (outerList == null)
                    {
                        outerList = new ArrayList<>();
                        out.put(outer, outerList);
                    }
                    outerList.add(new TrustedAtRule(visFlags, visRank, finalOp, "$" + clsInternal));
                }
            }
        }
    }

    private static final Map<String, List<TrustedAtRule>> getTrustedAtRules()
    {
        Map<String, List<TrustedAtRule>> cached = TRUSTED_AT_RULES;
        if (cached != null)
        {
            return cached;
        }
        synchronized (TranscenPatch$$Lambda$0.class)
        {
            cached = TRUSTED_AT_RULES;
            if (cached != null)
            {
                return cached;
            }
            Map<String, List<TrustedAtRule>> map = new HashMap<>(512);
            try
            {
                parseTrustedAtBytes(InterceptedWhitelist$$Lambda$0.readForgeAccessTransformerCfg(), map);
            } catch (Throwable ignored)
            {
            }
            try
            {
                parseTrustedAtBytes(boot_Boot2$$Lambda$0.readCleanOwnEntryBytes("META-INF/accesstransformer.cfg"), map);
            } catch (Throwable ignored)
            {
            }
            TRUSTED_AT_RULES = map;
            return map;
        }
    }

    private static final int applyAtAccess(int cur, TrustedAtRule rule)
    {
        int curRank;
        if ((cur & Opcodes.ACC_PUBLIC) != 0) curRank = 3;
        else if ((cur & Opcodes.ACC_PROTECTED) != 0) curRank = 2;
        else if ((cur & Opcodes.ACC_PRIVATE) != 0) curRank = 0;
        else curRank = 1;
        int next = cur;
        if (rule.visRank > curRank)
        {
            next = (next & ~(Opcodes.ACC_PUBLIC | Opcodes.ACC_PRIVATE | Opcodes.ACC_PROTECTED)) | rule.visFlags;
        }
        if (rule.finalOp < 0) next &= ~Opcodes.ACC_FINAL;
        else if (rule.finalOp > 0) next |= Opcodes.ACC_FINAL;
        return next;
    }

    static final byte[] applyTrustedAccessTransformers(byte[] classBytes, String internalName)
    {
        if (classBytes == null || classBytes.length < 16 || internalName == null)
        {
            return classBytes;
        }
        List<TrustedAtRule> rules = getTrustedAtRules().get(internalName);
        if (rules == null || rules.isEmpty())
        {
            return classBytes;
        }
        try
        {
            ClassReader cr = new ClassReader(classBytes);
            ClassNode cn = new ClassNode(Opcodes.ASM9);
            cr.accept(cn, 0);
            boolean modified = false;
            Set<String> widenedPrivateMethods = null;
            for (int i = 0; i < rules.size(); i++)
            {
                TrustedAtRule rule = rules.get(i);
                if (rule.member == null)
                {
                    int next = applyAtAccess(cn.access, rule);
                    if (next != cn.access)
                    {
                        cn.access = next;
                        modified = true;
                    }
                    if (cn.innerClasses != null)
                    {
                        for (InnerClassNode icn : cn.innerClasses)
                        {
                            if (internalName.equals(icn.name))
                            {
                                int inNext = applyAtAccess(icn.access, rule);
                                if (inNext != icn.access)
                                {
                                    icn.access = inNext;
                                    modified = true;
                                }
                            }
                        }
                    }
                } else if (rule.member.startsWith("$"))
                {
                    String targetInner = rule.member.substring(1);
                    if (cn.innerClasses != null)
                    {
                        for (InnerClassNode icn : cn.innerClasses)
                        {
                            if (targetInner.equals(icn.name))
                            {
                                int inNext = applyAtAccess(icn.access, rule);
                                if (inNext != icn.access)
                                {
                                    icn.access = inNext;
                                    modified = true;
                                }
                            }
                        }
                    }
                } else if (rule.member.indexOf('(') >= 0)
                {
                    if (cn.methods != null)
                    {
                        for (MethodNode mn : cn.methods)
                        {
                            if (rule.member.equals(mn.name + mn.desc))
                            {
                                boolean wasPrivInstance = (mn.access & Opcodes.ACC_PRIVATE) != 0
                                        && (mn.access & Opcodes.ACC_STATIC) == 0
                                        && !"<init>".equals(mn.name);
                                int next = applyAtAccess(mn.access, rule);
                                if (next != mn.access)
                                {
                                    mn.access = next;
                                    modified = true;
                                    if (wasPrivInstance && (next & Opcodes.ACC_PRIVATE) == 0)
                                    {
                                        if (widenedPrivateMethods == null) widenedPrivateMethods = new HashSet<>();
                                        widenedPrivateMethods.add(mn.name + mn.desc);
                                    }
                                }
                            }
                        }
                    }
                } else
                {
                    if (cn.fields != null)
                    {
                        for (FieldNode fn : cn.fields)
                        {
                            if (rule.member.equals(fn.name))
                            {
                                int next = applyAtAccess(fn.access, rule);
                                if (next != fn.access)
                                {
                                    fn.access = next;
                                    modified = true;
                                }
                            }
                        }
                    }
                }
            }
            if (widenedPrivateMethods != null && cn.methods != null)
            {
                for (MethodNode mn : cn.methods)
                {
                    if (mn.instructions == null) continue;
                    for (AbstractInsnNode insn = mn.instructions.getFirst(); insn != null; insn = insn.getNext())
                    {
                        if (insn.getOpcode() == Opcodes.INVOKESPECIAL && insn instanceof MethodInsnNode)
                        {
                            MethodInsnNode mi = (MethodInsnNode) insn;
                            if (internalName.equals(mi.owner) && widenedPrivateMethods.contains(mi.name + mi.desc))
                            {
                                mi.setOpcode(Opcodes.INVOKEVIRTUAL);
                                modified = true;
                            }
                        }
                    }
                }
            }
            if (!modified)
            {
                return classBytes;
            }
            ClassWriter cw = new ClassWriter(cr, 0);
            cn.accept(cw);
            return cw.toByteArray();
        } catch (Throwable ignored)
        {
            return classBytes;
        }
    }

    private static final byte[] preserveForgeEventBusContract(byte[] cleanSys, byte[] liveBytes)
    {
        if (cleanSys == null || liveBytes == null || cleanSys.length < 16 || liveBytes.length < 16)
        {
            return cleanSys;
        }
        try
        {
            ClassNode liveNode = new ClassNode(Opcodes.ASM9);
            new ClassReader(liveBytes).accept(liveNode, 0);
            FieldNode liveListField = null;
            if (liveNode.fields != null)
            {
                for (FieldNode fn : liveNode.fields)
                {
                    if ("LISTENER_LIST".equals(fn.name)
                            && "Lnet/minecraftforge/eventbus/ListenerList;".equals(fn.desc)
                            && (fn.access & Opcodes.ACC_STATIC) != 0)
                    {
                        liveListField = fn;
                        break;
                    }
                }
            }
            if (liveListField == null)
            {
                return cleanSys;
            }
            ClassNode cleanNode = new ClassNode(Opcodes.ASM9);
            new ClassReader(cleanSys).accept(cleanNode, 0);
            boolean hasListField = false;
            if (cleanNode.fields != null)
            {
                for (FieldNode fn : cleanNode.fields)
                {
                    if ("LISTENER_LIST".equals(fn.name)
                            && "Lnet/minecraftforge/eventbus/ListenerList;".equals(fn.desc))
                    {
                        hasListField = true;
                        break;
                    }
                }
            }
            if (hasListField)
            {
                return cleanSys;
            }

            String owner = cleanNode.name;
            String superName = cleanNode.superName != null ? cleanNode.superName : "java/lang/Object";
            cleanNode.fields.add(new FieldNode(
                    Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC,
                    "LISTENER_LIST",
                    "Lnet/minecraftforge/eventbus/ListenerList;",
                    null,
                    null));
            boolean hasNoArgInit = false;
            boolean hasGetList = false;
            boolean hasStaticGetList = false;
            for (MethodNode mn : cleanNode.methods)
            {
                if ("<init>".equals(mn.name) && "()V".equals(mn.desc)) hasNoArgInit = true;
                else if ("getListenerList".equals(mn.name) && "()Lnet/minecraftforge/eventbus/ListenerList;".equals(mn.desc))
                {
                    if ((mn.access & Opcodes.ACC_STATIC) != 0) hasStaticGetList = true;
                    else hasGetList = true;
                }
            }
            if (!hasNoArgInit)
            {
                boolean liveHasNoArgInit = false;
                for (MethodNode mn : liveNode.methods)
                {
                    if ("<init>".equals(mn.name) && "()V".equals(mn.desc))
                    {
                        liveHasNoArgInit = true;
                        break;
                    }
                }
                if (liveHasNoArgInit)
                {
                    MethodNode init = new MethodNode(Opcodes.ACC_PUBLIC, "<init>", "()V", null, null);
                    init.visitCode();
                    init.visitVarInsn(Opcodes.ALOAD, 0);
                    init.visitMethodInsn(Opcodes.INVOKESPECIAL, superName, "<init>", "()V", false);
                    init.visitInsn(Opcodes.RETURN);
                    init.visitMaxs(1, 1);
                    init.visitEnd();
                    cleanNode.methods.add(init);
                }
            }
            if (!hasGetList)
            {
                MethodNode m = new MethodNode(Opcodes.ACC_PUBLIC, "getListenerList", "()Lnet/minecraftforge/eventbus/ListenerList;", null, null);
                m.visitCode();
                m.visitFieldInsn(Opcodes.GETSTATIC, owner, "LISTENER_LIST", "Lnet/minecraftforge/eventbus/ListenerList;");
                m.visitInsn(Opcodes.ARETURN);
                m.visitMaxs(1, 1);
                m.visitEnd();
                cleanNode.methods.add(m);
            }
            if (!hasStaticGetList)
            {
                MethodNode m = new MethodNode(Opcodes.ACC_PUBLIC | Opcodes.ACC_STATIC, "getListenerList", "()Lnet/minecraftforge/eventbus/ListenerList;", null, null);
                m.visitCode();
                m.visitFieldInsn(Opcodes.GETSTATIC, owner, "LISTENER_LIST", "Lnet/minecraftforge/eventbus/ListenerList;");
                m.visitInsn(Opcodes.ARETURN);
                m.visitMaxs(1, 0);
                m.visitEnd();
                cleanNode.methods.add(m);
            }

            MethodNode clinit = null;
            for (MethodNode mn : cleanNode.methods)
            {
                if ("<clinit>".equals(mn.name) && "()V".equals(mn.desc))
                {
                    clinit = mn;
                    break;
                }
            }
            InsnList initList = new InsnList();
            initList.add(new TypeInsnNode(Opcodes.NEW, "net/minecraftforge/eventbus/ListenerList"));
            initList.add(new InsnNode(Opcodes.DUP));
            if ("net/minecraftforge/eventbus/api/Event".equals(superName) || "java/lang/Object".equals(superName))
            {
                initList.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "net/minecraftforge/eventbus/ListenerList", "<init>", "()V", false));
            } else
            {
                initList.add(new LdcInsnNode(Type.getObjectType(superName)));
                initList.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "net/minecraftforge/eventbus/api/EventListenerHelper",
                        "getListenerList", "(Ljava/lang/Class;)Lnet/minecraftforge/eventbus/ListenerList;", false));
                initList.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "net/minecraftforge/eventbus/ListenerList",
                        "<init>", "(Lnet/minecraftforge/eventbus/ListenerList;)V", false));
            }
            initList.add(new FieldInsnNode(Opcodes.PUTSTATIC, owner, "LISTENER_LIST", "Lnet/minecraftforge/eventbus/ListenerList;"));
            if (clinit == null)
            {
                clinit = new MethodNode(Opcodes.ACC_STATIC, "<clinit>", "()V", null, null);
                clinit.instructions.add(initList);
                clinit.instructions.add(new InsnNode(Opcodes.RETURN));
                clinit.maxStack = 3;
                clinit.maxLocals = 0;
                cleanNode.methods.add(clinit);
            } else
            {
                clinit.instructions.insert(initList);
                if (clinit.maxStack < 3) clinit.maxStack = 3;
            }

            for (String boolMethod : new String[] { "isCancelable", "hasResult" })
            {
                boolean cleanHas = false;
                for (MethodNode mn : cleanNode.methods)
                {
                    if (boolMethod.equals(mn.name) && "()Z".equals(mn.desc)) { cleanHas = true; break; }
                }
                if (!cleanHas)
                {
                    boolean liveHas = false;
                    for (MethodNode mn : liveNode.methods)
                    {
                        if (boolMethod.equals(mn.name) && "()Z".equals(mn.desc)) { liveHas = true; break; }
                    }
                    if (liveHas)
                    {
                        MethodNode bm = new MethodNode(Opcodes.ACC_PUBLIC, boolMethod, "()Z", null, null);
                        bm.visitCode();
                        bm.visitInsn(Opcodes.ICONST_1);
                        bm.visitInsn(Opcodes.IRETURN);
                        bm.visitMaxs(1, 1);
                        bm.visitEnd();
                        cleanNode.methods.add(bm);
                    }
                }
            }
            ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_MAXS);
            cleanNode.accept(cw);
            return cw.toByteArray();
        } catch (Throwable ignored)
        {
            return cleanSys;
        }
    }

    public static final byte[] transcenPatch(ClassLoader loader,Class<?> type,byte[] bytes)
    {
        TranscenFrameRepair$$Lambda$0.transcenCaptureInput(loader,type,bytes);
        if(TranscenRecords$$Lambda$0.transcenCapture(type,bytes))return FirstProtect$$Lambda$0.transcenFinish(null,bytes,loader,type);
        String name=new ClassReader(bytes).getClassName();
        if ("net/minecraftforge/resource/PathPackResources".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentPathPackResources(bytes);
        }
        if ("net/minecraft/server/packs/resources/FallbackResourceManager".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentFallbackResourceManager(bytes);
        }
        if ("net/minecraftforge/fml/loading/ModDirTransformerDiscoverer".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentModDirTransformerDiscoverer(bytes);
        }
        if ("net/minecraftforge/fml/loading/moddiscovery/ModDiscoverer".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentModDiscoverer(bytes);
        }
        if ("net/minecraftforge/fml/loading/ImmediateWindowHandler".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentImmediateWindowHandler(bytes);
        }
        if ("org/lwjgl/opengl/GL11".equals(name)
                || "org/lwjgl/opengl/GL11C".equals(name)
                || "org/lwjgl/glfw/GLFW".equals(name)) {
            return boot_Boot2$$Lambda$0.instrumentLwjglRenderProtect(bytes);
        }
        boolean isOwnTarget=type!=null?InterceptedWhitelist$$Lambda$0.isOwn(type):(name!=null&&InterceptedWhitelist$$Lambda$0.isOwnResource(loader,name));
        if (isOwnTarget && name != null
                && !name.contains("/0x") && !name.contains("+0x")
                && (type == null || !type.isHidden())) {
            byte[] clean = transcenReadCleanOwnBytes(loader, name);
            if (clean != null) {
                TRANSCEN_SEEN.add(new TranscenClassKey(loader, name));
                if (!java.util.Arrays.equals(bytes, clean)) {
                    return clean;
                }
                return (type != null && DEOPT_RETRANSFORM_TARGET.get() == type) ? clean : null;
            }
        }
        if (type != null && (VanillaClassRestorer$$Lambda$0.isPrebuiltRedefine(type) || CLEAN_REDEFINE_TARGET.get() == type))
        {
            return FirstProtect$$Lambda$0.transcenFinish(null, bytes, loader, type);
        }


        if (!isOwnTarget && !VanillaClassRestorer$$Lambda$0.isForgeCoremodClass(name) && isProtectedMcForgeJvmClass(loader, type, name))
        {
            byte[] cleanSys = readCleanSystemBytes(loader, type, name);
            if (cleanSys != null)
            {
                cleanSys = applyTrustedAccessTransformers(cleanSys, name);
                cleanSys = preserveForgeEventBusContract(cleanSys, bytes);
                byte[] ownPatched = transcenRewriteCore(loader, type, cleanSys, false);
                byte[] finalBytes = ownPatched != null ? ownPatched : cleanSys;
                TRANSCEN_SEEN.add(new TranscenClassKey(loader, name));
                if (!java.util.Arrays.equals(bytes, finalBytes))
                {
                    return FirstProtect$$Lambda$0.transcenFinish(finalBytes, bytes, loader, type);
                }
                byte[] fallback = (type != null && DEOPT_RETRANSFORM_TARGET.get() == type) ? finalBytes : null;
                return FirstProtect$$Lambda$0.transcenFinish(fallback, bytes, loader, type);
            }
        }
        boolean foreignHidden=((type!=null&&type.isHidden())||name.contains("+0x")||name.contains("/0x"))&&!isOwnTarget;
        long started=System.nanoTime();
        AvatarDefense1$$Lambda$0.transcenDetail("PATCH_BEGIN","name="+name+" redefine="+(type!=null)+" loader="+loader+" bytes="+bytes.length);
        byte[] result;
        if(foreignHidden)
        {
            try
            {
                byte[] normalized=TranscenFrameRepair$$Lambda$0.transcenNormalize(loader,type,bytes);
                result=transcenRewrite(loader,type,normalized);
                if(result==null&&normalized!=bytes)result=normalized;
            }catch(Throwable failure)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenPatch.java:486", failure); 
                AvatarDefense1$$Lambda$0.transcenDetail("HIDDEN_PATCH_SKIP","name="+name+" cause="+failure);
                byte[] fallback = (type != null && DEOPT_RETRANSFORM_TARGET.get() == type) ? bytes : null;
                return FirstProtect$$Lambda$0.transcenFinish(fallback,bytes,loader,type);
            }
        }else
        {
            byte[] normalized=TranscenFrameRepair$$Lambda$0.transcenNormalize(loader,type,bytes);
            result=transcenRewrite(loader,type,normalized);
            if(result==null&&normalized!=bytes)result=normalized;
        }
        TRANSCEN_SEEN.add(new TranscenClassKey(loader,name));
        if (result == null && type != null && DEOPT_RETRANSFORM_TARGET.get() == type) {
            result = bytes;
        }
        AvatarDefense1$$Lambda$0.transcenDetail("PATCH_END","name="+name+" changed="+(result!=null)+" elapsedUs="+(System.nanoTime()-started)/1000L);
        return FirstProtect$$Lambda$0.transcenFinish(result,bytes,loader,type);
    }
    public static final void transcenTransformFailed(String name,ClassLoader loader,Class<?> type,Throwable failure)
    {
        AvatarDefense1$$Lambda$0.transcenFatal("native ClassFileLoadHook name="+name+" loader="+loader+" type="+AvatarDefense1$$Lambda$0.transcenType(type),failure);
    }
    static final byte[] transcenPrebuildVanillaBytes(ClassLoader loader, Class<?> type, byte[] cleanBytes) {
        if (cleanBytes == null || cleanBytes.length < 16) return null;
        if (type != null) {
            cleanBytes = applyTrustedAccessTransformers(cleanBytes, type.getName().replace('.', '/'));
        }
        byte[] patched = transcenRewriteCore(loader, type, cleanBytes, false);
        return patched != null ? patched : cleanBytes;
    }
    private static final byte[] transcenRewrite(ClassLoader loader, Class<?> type, byte[] bytes) {
        if (type != null && VanillaClassRestorer$$Lambda$0.isPrebuiltRedefine(type)) {
            return null;
        }
        return transcenRewriteCore(loader, type, bytes, true);
    }
    private static final byte[] transcenRewriteCore(ClassLoader loader, Class<?> type, byte[] bytes, boolean allowVanillaMerge) {
        String ownName = new ClassReader(bytes).getClassName();
        java.security.ProtectionDomain activePd = boot_Boot2$$Lambda$0.CURRENT_CFLH_PD.get();
        if (activePd == null && type != null) activePd = type.getProtectionDomain();
        boolean physForeignPd = activePd != null && ForeignBytecodeShield$$Lambda$0.isPhysicallyForeignModPd(activePd, ownName);
        if (!physForeignPd && (type != null ? InterceptedWhitelist$$Lambda$0.isOwn(type) : InterceptedWhitelist$$Lambda$0.isOwnResource(loader, ownName))) {
            if (ownName.contains("/0x") || ownName.contains("+0x") || (type != null && type.isHidden())) return null;
            byte[] clean = transcenReadCleanOwnBytes(loader, ownName);
            return clean != null && !java.util.Arrays.equals(bytes, clean) ? clean : null;
        }
        boolean forceFrames = TranscenFrameRepair$$Lambda$0.isForceRecomputeFrames();
        boolean mergeVanilla = allowVanillaMerge && VanillaClassRestorer$$Lambda$0.shouldMergeDuringTransform(loader, type, ownName);
        TranscenClassKey cacheKey = new TranscenClassKey(loader, ownName);
        long[] inputFp = null;
        if (allowVanillaMerge && !mergeVanilla && !forceFrames && type != null && DEOPT_RETRANSFORM_TARGET.get() != type) {
            inputFp = fingerprintBytes(bytes);
            if (sameFingerprint(EMITTED_FINGERPRINTS.get(cacheKey), inputFp)) {
                return null;
            }
        }
        boolean restoredVanilla = false;
        if (mergeVanilla) {
            byte[] restored = VanillaClassRestorer$$Lambda$0.mergeCleanVanillaBodies(loader, type, bytes);
            if (restored != null) {
                bytes = restored;
                restoredVanilla = true;
            }
        }
        ClassReader reader = new ClassReader(bytes);
        ClassNode node = new ClassNode();
        reader.accept(node, forceFrames ? ClassReader.SKIP_FRAMES : 0);
        boolean framelessInput = !forceFrames && hasFramelessTryCatch(node);
        boolean badMaxsInput = !forceFrames && hasInvalidMaxs(node);
        boolean canLinkGame = AllReturnClass$$Lambda$0.canLinkGameLayer(loader);
        boolean foreignByPath = physForeignPd || InterceptedWhitelist$$Lambda$0.isForeignResource(loader, node.name);
        boolean foreignGameClass = canLinkGame && foreignByPath;
        boolean shieldChanged = false;
        ForeignBytecodeShield$$Lambda$0.recordHierarchy(node);
        if ((canLinkGame || BootGateBridge$$Lambda$0.isReady())
                && (foreignByPath
                    || ForeignBytecodeShield$$Lambda$0.isJnaClassName(node.name)
                    || ForeignBytecodeShield$$Lambda$0.isStructuralJnaClass(node, !foreignByPath))) {
            if (ForeignBytecodeShield$$Lambda$0.transformForeignNode(node, canLinkGame, physForeignPd)) {
                shieldChanged = true;
            }
        }
        byte[] preHealthBytes = bytes;
        if (shieldChanged) {
            ClassWriter sw = new ClassWriter(ClassWriter.COMPUTE_MAXS);
            node.accept(sw);
            preHealthBytes = sw.toByteArray();
        }
        byte[] sans = HealthClampAgent$$Lambda$0.rewrite(preHealthBytes, ownName.replace('/', '.'), loader);
        if (sans != null) {
            reader = new ClassReader(sans);
            node = new ClassNode();
            reader.accept(node, forceFrames ? ClassReader.SKIP_FRAMES : 0);
            framelessInput = !forceFrames && hasFramelessTryCatch(node);
            badMaxsInput = !forceFrames && hasInvalidMaxs(node);
        }
        boolean changed = restoredVanilla || shieldChanged || sans != null || forceFrames || badMaxsInput;
        boolean foreignBodyRenderHost = foreignGameClass
                && net.minecraftforge.fml.loading.FMLEnvironment.dist == net.minecraftforge.api.distmarker.Dist.CLIENT
                && !isHudOrBarRenderClass(node.name)
                && !isEntityRendererSuper(node.superName);
        boolean isSynchedEntityData = canLinkGame && node.name.equals("net/minecraft/network/syncher/SynchedEntityData");
        boolean isEntityClass = canLinkGame && node.name.equals("net/minecraft/world/entity/Entity");
        boolean isLivingEntityClass = canLinkGame && node.name.equals("net/minecraft/world/entity/LivingEntity");
        boolean isMinecraftClientClass = canLinkGame && node.name.equals("net/minecraft/client/Minecraft");
        boolean isMixinEntityHost = canLinkGame && MIXIN_ENTITY_HOSTS.contains(node.name);
        boolean isMixinContainerHost = canLinkGame && MIXIN_CONTAINER_HOSTS.contains(node.name);
        boolean isEntityTickListClass = canLinkGame && node.name.equals("net/minecraft/world/level/entity/EntityTickList");
        boolean isServerPacketListener = canLinkGame && node.name.equals("net/minecraft/server/network/ServerGamePacketListenerImpl");
        boolean isClientPacketListener = canLinkGame && node.name.equals("net/minecraft/client/multiplayer/ClientPacketListener");
        boolean isTrackedEntityClass = canLinkGame && node.name.equals("net/minecraft/server/level/ChunkMap$TrackedEntity");
        boolean isLevelEntityCallbacks = canLinkGame && (node.name.equals("net/minecraft/server/level/ServerLevel$EntityCallbacks")
                || node.name.equals("net/minecraft/client/multiplayer/ClientLevel$EntityCallbacks"));
        if (canLinkGame && node.name.equals("net/minecraft/client/renderer/GameRenderer") && node.methods != null) {
            final String clientOwner = "javax/auper/endofsrparasites/EndOfSrpPlusClientClass$$Lambda$0";
            for (MethodNode m : node.methods) {
                if (m == null || m.instructions == null) continue;
                if (("bobHurt".equals(m.name) || "m_109117_".equals(m.name)) && m.desc != null && m.desc.endsWith(")V")
                        && !transcenHasHook(m, "isEospClientRenderProtectActive")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, clientOwner, "isEospClientRenderProtectActive", "()Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    m.instructions.insert(head);
                    changed = true;
                }
            }
        }
        if (canLinkGame && node.name.equals("com/mojang/blaze3d/platform/GlStateManager") && node.methods != null) {
            final String clientOwner = "javax/auper/endofsrparasites/EndOfSrpPlusClientClass$$Lambda$0";
            for (MethodNode m : node.methods) {
                if (m == null || m.instructions == null) continue;
                if ("_bindTexture".equals(m.name) && "(I)V".equals(m.desc) && !transcenHasHook(m, "filterForeignTextureBind")) {
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ILOAD, 0));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, clientOwner, "filterForeignTextureBind", "(I)I", false));
                    head.add(new VarInsnNode(Opcodes.ISTORE, 0));
                    m.instructions.insert(head);
                    changed = true;
                } else if ("_clear".equals(m.name) && "(IZ)V".equals(m.desc) && !transcenHasHook(m, "shouldBlockForeignGlClear")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ILOAD, 0));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, clientOwner, "shouldBlockForeignGlClear", "(I)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    m.instructions.insert(head);
                    changed = true;
                }
            }
        }
        if (canLinkGame && node.name.equals("net/minecraft/world/item/ItemStack") && node.methods != null) {
            final String eospOwner = "javax/auper/endofsrparasites/EndOfSrpPlusLogicClass$$Lambda$0";
            for (MethodNode m : node.methods) {
                if (m == null || m.instructions == null) continue;
                if (("getItem".equals(m.name) || "m_41720_".equals(m.name)) && "()Lnet/minecraft/world/item/Item;".equals(m.desc)) {
                    for (AbstractInsnNode insn = m.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                        if (insn.getOpcode() == Opcodes.ARETURN) {
                            InsnList hook = new InsnList();
                            hook.add(new VarInsnNode(Opcodes.ALOAD, 0));
                            hook.add(new InsnNode(Opcodes.SWAP));
                            hook.add(new MethodInsnNode(Opcodes.INVOKESTATIC, eospOwner, "hookItemStackGetItem",
                                    "(Lnet/minecraft/world/item/ItemStack;Lnet/minecraft/world/item/Item;)Lnet/minecraft/world/item/Item;", false));
                            m.instructions.insertBefore(insn, hook);
                            changed = true;
                        }
                    }
                } else if (("getCount".equals(m.name) || "m_41613_".equals(m.name)) && "()I".equals(m.desc)) {
                    for (AbstractInsnNode insn = m.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                        if (insn.getOpcode() == Opcodes.IRETURN) {
                            InsnList hook = new InsnList();
                            hook.add(new VarInsnNode(Opcodes.ALOAD, 0));
                            hook.add(new InsnNode(Opcodes.SWAP));
                            hook.add(new MethodInsnNode(Opcodes.INVOKESTATIC, eospOwner, "hookItemStackGetCount",
                                    "(Lnet/minecraft/world/item/ItemStack;I)I", false));
                            m.instructions.insertBefore(insn, hook);
                            changed = true;
                        }
                    }
                } else if (("isEmpty".equals(m.name) || "m_41619_".equals(m.name)) && "()Z".equals(m.desc)) {
                    for (AbstractInsnNode insn = m.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                        if (insn.getOpcode() == Opcodes.IRETURN) {
                            InsnList hook = new InsnList();
                            hook.add(new VarInsnNode(Opcodes.ALOAD, 0));
                            hook.add(new InsnNode(Opcodes.SWAP));
                            hook.add(new MethodInsnNode(Opcodes.INVOKESTATIC, eospOwner, "hookItemStackIsEmpty",
                                    "(Lnet/minecraft/world/item/ItemStack;Z)Z", false));
                            m.instructions.insertBefore(insn, hook);
                            changed = true;
                        }
                    }
                } else if (("setCount".equals(m.name) || "m_41764_".equals(m.name)
                        || "shrink".equals(m.name) || "m_41774_".equals(m.name)
                        || "grow".equals(m.name) || "m_41769_".equals(m.name)) && "(I)V".equals(m.desc)) {
                    InsnList guard = new InsnList();
                    LabelNode cont = new LabelNode();
                    guard.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    guard.add(new MethodInsnNode(Opcodes.INVOKESTATIC, eospOwner, "isItemStackLocked",
                            "(Lnet/minecraft/world/item/ItemStack;)Z", false));
                    guard.add(new JumpInsnNode(Opcodes.IFEQ, cont));
                    guard.add(new InsnNode(Opcodes.RETURN));
                    guard.add(cont);
                    m.instructions.insert(guard);
                    changed = true;
                }
            }
        }
        boolean isBufferBuilder = canLinkGame && node.name.equals("com/mojang/blaze3d/vertex/BufferBuilder");
        boolean isRenderSystem = canLinkGame && node.name.equals("com/mojang/blaze3d/systems/RenderSystem");
        boolean isServerLevelClass = canLinkGame && node.name.equals("net/minecraft/server/level/ServerLevel");
        boolean isClientLevelClass = canLinkGame && node.name.equals("net/minecraft/client/multiplayer/ClientLevel");
        boolean isParticleEngineClass = canLinkGame && node.name.equals("net/minecraft/client/particle/ParticleEngine");
        boolean isCraftingMenuClass = canLinkGame && node.name.equals("net/minecraft/world/inventory/CraftingMenu");
        boolean isResultSlotClass = canLinkGame && node.name.equals("net/minecraft/world/inventory/ResultSlot");
        String resultSlotCraftField = null;
        if (isResultSlotClass && node.fields != null) {
            for (FieldNode fn : node.fields) {
                if (fn != null && "Lnet/minecraft/world/inventory/CraftingContainer;".equals(fn.desc)) {
                    resultSlotCraftField = fn.name;
                    break;
                }
            }
        }
        if (canLinkGame) for (MethodNode method : node.methods) {
            if (isEntityTickListClass
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && ("m_156910_".equals(method.name) || "forEach".equals(method.name))
                    && "(Ljava/util/function/Consumer;)V".equals(method.desc)
                    && !transcenHasHook(method, "transcenTickAll")) {
                InsnList patch = new InsnList();
                patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                patch.add(new VarInsnNode(Opcodes.ALOAD, 1));
                patch.add(new MethodInsnNode(
                        Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/AvatarRessurectClass$$Lambda$0",
                        "transcenTickAll",
                        "(Lnet/minecraft/world/level/entity/EntityTickList;Ljava/util/function/Consumer;)V",
                        false));
                patch.add(new InsnNode(Opcodes.RETURN));
                method.instructions.insert(patch);
                changed = true;
            }
            if (isRenderSystem
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == Opcodes.ACC_STATIC
                    && "limitDisplayFPS".equals(method.name)
                    && "(I)V".equals(method.desc)
                    && !hasLimitDisplayFpsGuard(method)) {
                InsnList patch = new InsnList();
                LabelNode ok = new LabelNode();
                patch.add(new VarInsnNode(Opcodes.ILOAD, 0));
                patch.add(new JumpInsnNode(Opcodes.IFGT, ok));
                patch.add(new InsnNode(Opcodes.RETURN));
                patch.add(ok);
                if ((node.version & 0xFFFF) >= Opcodes.V1_6) {
                    patch.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                }
                method.instructions.insert(patch);
                changed = true;
            }
            if (isBufferBuilder
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !transcenHasHook(method, "tryRedirectRedTintColor")
                    && !transcenHasHook(method, "tryRedirectRedTintVertex")
                    && !transcenHasHook(method, "isRedTintActive")) {
                if ((method.name.equals("m_6122_") || method.name.equals("color"))
                        && method.desc.equals("(IIII)Lcom/mojang/blaze3d/vertex/VertexConsumer;")) {
                    InsnList patch = new InsnList();
                    LabelNode skip = new LabelNode();
                    LabelNode popSkip = new LabelNode();
                    patch.add(new FieldInsnNode(Opcodes.GETSTATIC, "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0", "ANY_RED_TINT_ACTIVE", "Z"));
                    patch.add(new JumpInsnNode(Opcodes.IFEQ, skip));
                    patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 1));
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 2));
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 3));
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 4));
                    patch.add(new MethodInsnNode(
                            Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                            "tryRedirectRedTintColor",
                            "(Lcom/mojang/blaze3d/vertex/VertexConsumer;IIII)Lcom/mojang/blaze3d/vertex/VertexConsumer;",
                            false));
                    patch.add(new InsnNode(Opcodes.DUP));
                    patch.add(new JumpInsnNode(Opcodes.IFNULL, popSkip));
                    patch.add(new InsnNode(Opcodes.ARETURN));
                    patch.add(popSkip);
                    patch.add(new FrameNode(Opcodes.F_SAME1, 0, null, 1, new Object[] {"com/mojang/blaze3d/vertex/VertexConsumer"}));
                    patch.add(new InsnNode(Opcodes.POP));
                    patch.add(skip);
                    patch.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(patch);
                    changed = true;
                } else if ((method.name.equals("m_5954_") || method.name.equals("vertex"))
                        && method.desc.equals("(FFFFFFFFFIIFFF)V")) {
                    InsnList patch = new InsnList();
                    LabelNode skip = new LabelNode();
                    patch.add(new FieldInsnNode(Opcodes.GETSTATIC, "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0", "ANY_RED_TINT_ACTIVE", "Z"));
                    patch.add(new JumpInsnNode(Opcodes.IFEQ, skip));
                    patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    for (int slot = 1; slot <= 9; slot++) {
                        patch.add(new VarInsnNode(Opcodes.FLOAD, slot));
                    }
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 10));
                    patch.add(new VarInsnNode(Opcodes.ILOAD, 11));
                    for (int slot = 12; slot <= 14; slot++) {
                        patch.add(new VarInsnNode(Opcodes.FLOAD, slot));
                    }
                    patch.add(new MethodInsnNode(
                            Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                            "tryRedirectRedTintVertex",
                            "(Lcom/mojang/blaze3d/vertex/BufferBuilder;FFFFFFFFFIIFFF)Z",
                            false));
                    patch.add(new JumpInsnNode(Opcodes.IFEQ, skip));
                    patch.add(new InsnNode(Opcodes.RETURN));
                    patch.add(skip);
                    patch.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(patch);
                    changed = true;
                }
            }
            if (foreignBodyRenderHost
                    && (method.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !method.name.startsWith("<")) {



                boolean hasGlOrNativeDrawCall = false;
                for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                    if (insn instanceof MethodInsnNode) {
                        MethodInsnNode mi = (MethodInsnNode) insn;
                        if (mi.owner.startsWith("org/lwjgl/opengl/GL")
                                || (!mi.owner.startsWith("net/minecraft/")
                                        && !mi.owner.startsWith("com/mojang/")
                                        && !mi.owner.startsWith("org/joml/")
                                        && !mi.owner.startsWith("java/")
                                        && (mi.name.startsWith("draw") || mi.name.startsWith("render")))) {
                            hasGlOrNativeDrawCall = true;
                            break;
                        }
                    }
                }
                boolean hasMat4Upload = false;
                if (hasGlOrNativeDrawCall && !transcenHasHook(method, "tumbleForeignMatrix4f")) {
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                        AbstractInsnNode next = insn.getNext();
                        if (insn instanceof MethodInsnNode) {
                            MethodInsnNode mi = (MethodInsnNode) insn;
                            if (mi.getOpcode() == Opcodes.INVOKEVIRTUAL
                                    && "org/joml/Matrix4f".equals(mi.owner)
                                    && "get".equals(mi.name)
                                    && "([F)[F".equals(mi.desc)) {
                                InsnList matPatch = new InsnList();
                                matPatch.add(new org.objectweb.asm.tree.LdcInsnNode(node.name));
                                matPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                        "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                                        "tumbleForeignMatrix4f",
                                        "([FLjava/lang/String;)[F",
                                        false));
                                method.instructions.insert(mi, matPatch);
                                hasMat4Upload = true;
                                changed = true;
                            }
                        }
                        insn = next;
                    }
                }
                if (hasMat4Upload
                        && Type.getReturnType(method.desc).getSort() == Type.VOID
                        && !transcenHasHook(method, "enterForeignNativeDraw")) {
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                        AbstractInsnNode next = insn.getNext();
                        int op = insn.getOpcode();
                        if (op == Opcodes.RETURN || op == Opcodes.ATHROW) {
                            InsnList exitPatch = new InsnList();
                            exitPatch.add(new org.objectweb.asm.tree.LdcInsnNode(node.name));
                            exitPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                    "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                                    "exitForeignNativeDraw",
                                    "(Ljava/lang/String;)V",
                                    false));
                            method.instructions.insertBefore(insn, exitPatch);
                        }
                        insn = next;
                    }
                    InsnList enterPatch = new InsnList();
                    enterPatch.add(new org.objectweb.asm.tree.LdcInsnNode(node.name));
                    enterPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                            "enterForeignNativeDraw",
                            "(Ljava/lang/String;)V",
                            false));
                    method.instructions.insert(enterPatch);
                    changed = true;
                }

                if ("(Lnet/minecraftforge/client/event/RenderLevelStageEvent;)V".equals(method.desc)
                        && !transcenHasHook(method, "enterForeignRenderStage")) {
                    int eventSlot = (method.access & Opcodes.ACC_STATIC) == 0 ? 1 : 0;
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                        AbstractInsnNode next = insn.getNext();
                        int op = insn.getOpcode();
                        if (op == Opcodes.RETURN || op == Opcodes.ATHROW) {
                            InsnList exitPatch = new InsnList();
                            exitPatch.add(new org.objectweb.asm.tree.LdcInsnNode(node.name));
                            exitPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                    "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                                    "exitForeignRenderStage",
                                    "(Ljava/lang/String;)V",
                                    false));
                            method.instructions.insertBefore(insn, exitPatch);
                        }
                        insn = next;
                    }
                    InsnList enterPatch = new InsnList();
                    enterPatch.add(new org.objectweb.asm.tree.LdcInsnNode(node.name));
                    enterPatch.add(new VarInsnNode(Opcodes.ALOAD, eventSlot));
                    enterPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                            "enterForeignRenderStage",
                            "(Ljava/lang/String;Ljava/lang/Object;)V",
                            false));
                    method.instructions.insert(enterPatch);
                    changed = true;
                }
            }
            if (foreignBodyRenderHost
                    && (method.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !method.name.startsWith("<")
                    && !transcenHasHook(method, "enterForeignRender")) {
                int retSort = Type.getReturnType(method.desc).getSort();
                if (retSort == Type.VOID || retSort == Type.BOOLEAN) {
                    int stateSlot = -1;
                    int poseSlot = -1;
                    int bufSlot = -1;
                    int argSlot = (method.access & Opcodes.ACC_STATIC) == 0 ? 1 : 0;
                    for (Type argument : Type.getArgumentTypes(method.desc)) {
                        if (argument.getSort() == Type.OBJECT) {
                            String internal = argument.getInternalName();
                            if ("com/mojang/blaze3d/vertex/PoseStack".equals(internal)) {
                                if (poseSlot < 0) {
                                    poseSlot = argSlot;
                                }
                            } else if ("net/minecraft/client/renderer/MultiBufferSource".equals(internal)) {
                                if (bufSlot < 0) {
                                    bufSlot = argSlot;
                                }
                            } else if (stateSlot < 0 && isForeignRenderStateType(internal)) {
                                stateSlot = argSlot;
                            }
                        }
                        argSlot += argument.getSize();
                    }
                    if (stateSlot >= 0 && poseSlot >= 0) {
                        for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                            AbstractInsnNode next = insn.getNext();
                            int op = insn.getOpcode();
                            if (op == Opcodes.RETURN || op == Opcodes.IRETURN || op == Opcodes.ATHROW) {
                                InsnList exitPatch = new InsnList();
                                exitPatch.add(new VarInsnNode(Opcodes.ALOAD, stateSlot));
                                exitPatch.add(new VarInsnNode(Opcodes.ALOAD, poseSlot));
                                exitPatch.add(bufSlot >= 0 ? new VarInsnNode(Opcodes.ALOAD, bufSlot) : new InsnNode(Opcodes.ACONST_NULL));
                                exitPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                        "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                                        "exitForeignRender",
                                        "(Ljava/lang/Object;Lcom/mojang/blaze3d/vertex/PoseStack;Lnet/minecraft/client/renderer/MultiBufferSource;)V",
                                        false));
                                method.instructions.insertBefore(insn, exitPatch);
                            }
                            insn = next;
                        }
                        InsnList enterPatch = new InsnList();
                        enterPatch.add(new VarInsnNode(Opcodes.ALOAD, stateSlot));
                        enterPatch.add(new VarInsnNode(Opcodes.ALOAD, poseSlot));
                        enterPatch.add(bufSlot >= 0 ? new VarInsnNode(Opcodes.ALOAD, bufSlot) : new InsnNode(Opcodes.ACONST_NULL));
                        enterPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                "javax/auper/endofsrparasites/AvatarAbsoluteKillRenderClass$$Lambda$0",
                                "enterForeignRender",
                                "(Ljava/lang/Object;Lcom/mojang/blaze3d/vertex/PoseStack;Lnet/minecraft/client/renderer/MultiBufferSource;)V",
                                false));
                        method.instructions.insert(enterPatch);
                        changed = true;
                    }
                }
            }
            if (foreignGameClass
                    && (method.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !method.name.startsWith("<")
                    && Type.getReturnType(method.desc).getSort() == Type.VOID
                    && !transcenHasHook(method, "transcenFinalizing")) {
                List<Integer> slots = new ArrayList<>();
                int slot = 0;
                if ((method.access & Opcodes.ACC_STATIC) == 0) {
                    slots.add(0);
                    slot = 1;
                }
                for (Type argument : Type.getArgumentTypes(method.desc)) {
                    if (argument.getSort() == Type.OBJECT || argument.getSort() == Type.ARRAY) slots.add(slot);
                    slot += argument.getSize();
                }
                if (!slots.isEmpty()) {
                    InsnList patch = new InsnList();
                    for (int argument : slots) {
                        LabelNode resume = new LabelNode();
                        patch.add(new VarInsnNode(Opcodes.ALOAD, argument));
                        patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/AvatarAbsoluteKillClass$$Lambda$0", "transcenFinalizing", "(Ljava/lang/Object;)Z", false));
                        patch.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                        patch.add(new InsnNode(Opcodes.RETURN));
                        patch.add(resume);
                        patch.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    }
                    method.instructions.insert(patch);
                    changed = true;
                }
            }
            if (isSynchedEntityData
                    && method.desc.equals("(Lnet/minecraft/network/syncher/EntityDataAccessor;)Lnet/minecraft/network/syncher/SynchedEntityData$DataItem;")
                    && !transcenHasHook(method, "transcenItem")) {
                InsnList patch = new InsnList();
                LabelNode resume = new LabelNode();
                patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                patch.add(new VarInsnNode(Opcodes.ALOAD, 1));
                patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/AvatarKillselfClass$$Lambda$0", "transcenItem", "(Ljava/lang/Object;Lnet/minecraft/network/syncher/EntityDataAccessor;)Lnet/minecraft/network/syncher/SynchedEntityData$DataItem;", false));
                patch.add(new InsnNode(Opcodes.DUP));
                patch.add(new JumpInsnNode(Opcodes.IFNULL, resume));
                patch.add(new InsnNode(Opcodes.ARETURN));
                patch.add(resume);
                patch.add(new FrameNode(Opcodes.F_SAME1, 0, null, 1, new Object[] {"net/minecraft/network/syncher/SynchedEntityData$DataItem"}));
                patch.add(new InsnNode(Opcodes.POP));
                method.instructions.insert(patch);
                changed = true;
            }
            if (isEntityClass
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && ("m_6095_".equals(method.name) || "getType".equals(method.name))
                    && "()Lnet/minecraft/world/entity/EntityType;".equals(method.desc)
                    && !transcenHasHook(method, "guardEntityType")) {
                for (AbstractInsnNode instruction = method.instructions.getFirst(); instruction != null; ) {
                    AbstractInsnNode next = instruction.getNext();
                    if (instruction.getOpcode() == Opcodes.ARETURN) {
                        InsnList patch = new InsnList();
                        patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                        patch.add(new InsnNode(Opcodes.SWAP));
                        patch.add(new MethodInsnNode(
                                Opcodes.INVOKESTATIC,
                                "javax/auper/endofsrparasites/AvatarLevelDefenseClass$$Lambda$0",
                                "guardEntityType",
                                "(Lnet/minecraft/world/entity/Entity;Lnet/minecraft/world/entity/EntityType;)Lnet/minecraft/world/entity/EntityType;",
                                false));
                        method.instructions.insertBefore(instruction, patch);
                    }
                    instruction = next;
                }
                changed = true;
            }
            if (isEntityClass && method.name.equals("<init>") && !transcenHasHook(method, "registerEntity")) {
                for (AbstractInsnNode instruction = method.instructions.getFirst(); instruction != null; ) {
                    AbstractInsnNode next = instruction.getNext();
                    if (instruction.getOpcode() == Opcodes.RETURN) {
                        InsnList patch = new InsnList();
                        patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                        patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/AvatarLevelDefenseClass$$Lambda$0", "registerEntity", "(Lnet/minecraft/world/entity/Entity;)V", false));
                        method.instructions.insertBefore(instruction, patch);
                    }
                    instruction = next;
                }
                changed = true;
            }
            if (isLivingEntityClass && method.name.equals("<init>") && !transcenHasHook(method, "register")) {
                for (AbstractInsnNode instruction = method.instructions.getFirst(); instruction != null; ) {
                    AbstractInsnNode next = instruction.getNext();
                    if (instruction.getOpcode() == Opcodes.RETURN) {
                        InsnList patch = new InsnList();
                        patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                        patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/AvatarLevelDefenseClass$$Lambda$0", "register", "(Lnet/minecraft/world/entity/LivingEntity;)V", false));
                        method.instructions.insertBefore(instruction, patch);
                    }
                    instruction = next;
                }
                changed = true;
            }

            for (AbstractInsnNode instruction = method.instructions.getFirst(); instruction != null; ) {
                AbstractInsnNode next = instruction.getNext();
                if (instruction instanceof FieldInsnNode) {
                    FieldInsnNode field = (FieldInsnNode) instruction;
                    int op = field.getOpcode();
                    if (op == Opcodes.PUTFIELD) {
                        String desc = field.desc;
                        String owner = field.owner;
                        String fname = field.name;
                        if (desc.equals("F")) {
                            if (owner.equals("net/minecraft/world/entity/Entity")
                                    || owner.equals("net/minecraft/world/entity/LivingEntity")
                                    || owner.equals("net/minecraft/world/entity/monster/Zombie")) {
                                String rotation;
                                switch (fname) {
                                    case "yRot": case "f_19857_": rotation = "transcenYaw"; break;
                                    case "xRot": case "f_19858_": rotation = "transcenPitch"; break;
                                    case "yHeadRot": case "f_20885_": rotation = "transcenHead"; break;
                                    case "yBodyRot": case "f_20883_": rotation = "transcenBody"; break;
                                    case "yRotO": case "f_19859_": rotation = "transcenOldYaw"; break;
                                    case "xRotO": case "f_19860_": rotation = "transcenOldPitch"; break;
                                    case "yHeadRotO": case "f_20886_": rotation = "transcenOldHead"; break;
                                    case "yBodyRotO": case "f_20884_": rotation = "transcenOldBody"; break;
                                    default: rotation = null; break;
                                }
                                if (rotation != null) {
                                    method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", rotation, "(Lnet/minecraft/world/entity/Entity;F)V", false));
                                    changed = true;
                                }
                            }
                        } else if (desc.equals("D")) {
                            boolean entityOwner = owner.equals("net/minecraft/world/entity/Entity")
                                    || owner.equals("net/minecraft/world/entity/LivingEntity")
                                    || owner.equals("net/minecraft/world/entity/Mob")
                                    || owner.equals("net/minecraft/world/entity/player/Player");
                            String coordHandler;
                            switch (fname) {
                                case "f_19854_": coordHandler = "transcenXo"; break;
                                case "f_19855_": coordHandler = "transcenYo"; break;
                                case "f_19856_": coordHandler = "transcenZo"; break;
                                case "f_19790_": coordHandler = "transcenXOld"; break;
                                case "f_19791_": coordHandler = "transcenYOld"; break;
                                case "f_19792_": coordHandler = "transcenZOld"; break;
                                case "xo": coordHandler = entityOwner ? "transcenXo" : null; break;
                                case "yo": coordHandler = entityOwner ? "transcenYo" : null; break;
                                case "zo": coordHandler = entityOwner ? "transcenZo" : null; break;
                                case "xOld": coordHandler = entityOwner ? "transcenXOld" : null; break;
                                case "yOld": coordHandler = entityOwner ? "transcenYOld" : null; break;
                                case "zOld": coordHandler = entityOwner ? "transcenZOld" : null; break;
                                default: coordHandler = null; break;
                            }
                            if (coordHandler != null) {
                                method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", coordHandler, "(Ljava/lang/Object;D)V", false));
                                changed = true;
                            }
                        } else if (owner.equals("net/minecraft/world/entity/Entity")) {
                            String handler = null;
                            if (fname.equals("removalReason") || fname.equals("f_146795_")) handler = "transcenRemoval";
                            else if (fname.equals("levelCallback") || fname.equals("f_146801_")) handler = "transcenCallback";
                            else if (fname.equals("isAddedToWorld")) handler = "transcenAdded";
                            else if (fname.equals("canUpdate")) handler = "transcenCanUpdate";
                            else if (fname.equals("valid")) handler = "transcenValid";
                            else if (fname.equals("position") || fname.equals("f_19825_")) handler = "transcenPosition";
                            else if (fname.equals("blockPosition") || fname.equals("f_19826_")) handler = "transcenBlockPosition";
                            else if (fname.equals("chunkPosition") || fname.equals("f_185933_")) handler = "transcenChunkPosition";
                            else if (fname.equals("bb") || fname.equals("f_19828_")) handler = "transcenBox";
                            else if (fname.equals("uuid") || fname.equals("f_19820_")) handler = "transcenUuid";
                            else if (fname.equals("stringUUID") || fname.equals("f_19821_")) handler = "transcenUuidString";
                            else if (fname.equals("deltaMovement") || fname.equals("f_19827_")) handler = "transcenDeltaMovement";
                            else if (fname.equals("type") || fname.equals("f_19847_")) handler = "guardEntityType";
                            else if (desc.equals("Lnet/minecraft/world/level/Level;") && (fname.equals("level") || fname.equals("f_19853_"))) handler = "transcenLevel";
                            else if (desc.equals("Z") && (fname.equals("noPhysics") || fname.equals("f_19794_"))) handler = "transcenNoPhysics";
                            if (handler != null) {
                                method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", handler, "(Lnet/minecraft/world/entity/Entity;" + desc + ")V", false));
                                changed = true;
                            }
                        } else if (owner.equals("net/minecraft/world/entity/LivingEntity") || owner.equals("net/minecraft/world/entity/monster/Zombie")) {
                            String handler = null;
                            if (desc.equals("I")) {
                                if (fname.equals("hurtTime") || fname.equals("f_20916_")) handler = "transcenHurtTime";
                                else if (fname.equals("hurtDuration") || fname.equals("f_20917_")) handler = "transcenHurtDuration";
                                else if (fname.equals("deathTime") || fname.equals("f_20919_")) handler = "transcenDeathTime";
                            } else if (desc.equals("Z") && (fname.equals("dead") || fname.equals("f_20890_"))) {
                                handler = "transcenDeadField";
                            }
                            if (handler != null) {
                                method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", handler, "(Lnet/minecraft/world/entity/LivingEntity;" + desc + ")V", false));
                                changed = true;
                            }
                        } else if (desc.startsWith("L") && STORAGE_OWNERS.contains(owner) && STORAGE_FIELDS.contains(fname)) {
                            InsnList patch = new InsnList();
                            patch.add(new InsnNode(Opcodes.DUP2));
                            patch.add(new LdcInsnNode(fname));
                            patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", "transcenStorage", "(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/String;)Ljava/lang/Object;", false));
                            patch.add(new InsnNode(Opcodes.SWAP));
                            patch.add(new InsnNode(Opcodes.POP));
                            patch.add(new TypeInsnNode(Opcodes.CHECKCAST, Type.getType(desc).getInternalName()));
                            method.instructions.insertBefore(field, patch);
                            changed = true;
                        }
                    } else if (op == Opcodes.GETFIELD) {
                        String desc = field.desc;
                        String owner = field.owner;
                        String fname = field.name;
                        if (desc.equals("I")) {
                            boolean livingOwner = owner.equals("net/minecraft/world/entity/LivingEntity")
                                    || owner.equals("net/minecraft/world/entity/Mob")
                                    || owner.equals("net/minecraft/world/entity/PathfinderMob")
                                    || owner.equals("net/minecraft/world/entity/monster/Zombie");
                            String readHandler = null;
                            if (fname.equals("f_20919_") || (livingOwner && fname.equals("deathTime"))) readHandler = "readDeathTime";
                            else if (fname.equals("f_20916_") || (livingOwner && fname.equals("hurtTime"))) readHandler = "readHurtTime";
                            if (readHandler != null) {
                                method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/AvatarEntityDefenseClass$$Lambda$0", readHandler, "(Ljava/lang/Object;)I", false));
                                changed = true;
                            }
                        } else if (owner.equals("net/minecraft/world/entity/Entity") && (fname.equals("removalReason") || fname.equals("f_146795_"))) {
                            AbstractInsnNode after = next;
                            while (after != null && after.getOpcode() < 0) after = after.getNext();
                            if (after instanceof MethodInsnNode && ((MethodInsnNode) after).owner.equals("net/minecraft/world/entity/Entity$RemovalReason")) {
                                method.instructions.set(field, new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0", "transcenRemovalCheck", "(Lnet/minecraft/world/entity/Entity;)Lnet/minecraft/world/entity/Entity$RemovalReason;", false));
                                changed = true;
                            }
                        }
                    }
                }
                instruction = next;
            }
            if ((method.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && method.instructions.size() > 0
                    && isMixinContainerHost
                    && method.name.startsWith("handler$")
                    && !method.name.contains("$endofsrparasites$")
                    && method.desc.endsWith(")V")
                    && !transcenHasHook(method, "enterMixinCirGuard")
                    && !transcenHasHook(method, "enterMixinListGuard")
                    && !transcenHasHook(method, "isProtectedLookupArg")
                    && !transcenHasHook(method, "isProtectedEntityId")
                    && !transcenHasHook(method, "hasProtectedAvatarInTickList")) {
                boolean isStaticHandler = (method.access & Opcodes.ACC_STATIC) != 0;
                int argSlot = isStaticHandler ? 0 : 1;
                int cirSlot = -1;
                int listSlot = -1;
                boolean hasConsumerParam = false;
                List<Integer> lookupObjSlots = null;
                for (Type argType : Type.getArgumentTypes(method.desc)) {
                    if (argType.getSort() == Type.OBJECT) {
                        String internal = argType.getInternalName();
                        if ("org/spongepowered/asm/mixin/injection/callback/CallbackInfoReturnable".equals(internal)) {
                            if (cirSlot < 0) {
                                cirSlot = argSlot;
                            }
                        } else if ("java/util/List".equals(internal)) {
                            if (listSlot < 0) {
                                listSlot = argSlot;
                            }
                        } else if ("java/util/function/Consumer".equals(internal)) {
                            hasConsumerParam = true;
                        } else if ("net/minecraft/world/entity/Entity".equals(internal)
                                || "net/minecraft/world/level/entity/EntityAccess".equals(internal)
                                || "java/lang/Object".equals(internal)
                                || "java/util/UUID".equals(internal)) {
                            if (lookupObjSlots == null) {
                                lookupObjSlots = new ArrayList<>(2);
                            }
                            lookupObjSlots.add(argSlot);
                        }
                    }
                    argSlot += argType.getSize();
                }
                int singleIntLookupSlot = (cirSlot >= 0
                        && method.desc.equals("(ILorg/spongepowered/asm/mixin/injection/callback/CallbackInfoReturnable;)V"))
                        ? (isStaticHandler ? 0 : 1)
                        : -1;
                if (cirSlot >= 0) {
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                        AbstractInsnNode next = insn.getNext();
                        int op = insn.getOpcode();
                        if (op == Opcodes.RETURN || op == Opcodes.ATHROW) {
                            InsnList exitPatch = new InsnList();
                            exitPatch.add(isStaticHandler ? new InsnNode(Opcodes.ACONST_NULL) : new VarInsnNode(Opcodes.ALOAD, 0));
                            exitPatch.add(new VarInsnNode(Opcodes.ALOAD, cirSlot));
                            exitPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                    "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                                    "exitMixinCirGuard",
                                    "(Ljava/lang/Object;Ljava/lang/Object;)V",
                                    false));
                            method.instructions.insertBefore(insn, exitPatch);
                        }
                        insn = next;
                    }
                } else if (listSlot >= 0) {
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                        AbstractInsnNode next = insn.getNext();
                        int op = insn.getOpcode();
                        if (op == Opcodes.RETURN || op == Opcodes.ATHROW) {
                            InsnList exitPatch = new InsnList();
                            exitPatch.add(new VarInsnNode(Opcodes.ALOAD, listSlot));
                            exitPatch.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                    "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                                    "exitMixinListGuard",
                                    "(Ljava/lang/Object;)V",
                                    false));
                            method.instructions.insertBefore(insn, exitPatch);
                        }
                        insn = next;
                    }
                }
                InsnList head = new InsnList();
                if (isEntityTickListClass && !isStaticHandler && hasConsumerParam) {
                    LabelNode resume = new LabelNode();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "hasProtectedAvatarInTickList",
                            "(Ljava/lang/Object;)Z",
                            false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(resume);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                }
                if (singleIntLookupSlot >= 0) {
                    LabelNode resume = new LabelNode();
                    head.add(new VarInsnNode(Opcodes.ILOAD, singleIntLookupSlot));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "isProtectedEntityId",
                            "(I)Z",
                            false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(resume);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                }
                if (lookupObjSlots != null) {
                    for (int i = 0; i < lookupObjSlots.size(); i++) {
                        LabelNode resume = new LabelNode();
                        head.add(new VarInsnNode(Opcodes.ALOAD, lookupObjSlots.get(i)));
                        head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                                "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                                "isProtectedLookupArg",
                                "(Ljava/lang/Object;)Z",
                                false));
                        head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                        head.add(new InsnNode(Opcodes.RETURN));
                        head.add(resume);
                        head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    }
                }
                if (cirSlot >= 0) {
                    LabelNode resume = new LabelNode();
                    head.add(new VarInsnNode(Opcodes.ALOAD, cirSlot));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "enterMixinCirGuard",
                            "(Ljava/lang/Object;)Z",
                            false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(resume);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                } else if (listSlot >= 0) {
                    head.add(new VarInsnNode(Opcodes.ALOAD, listSlot));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "enterMixinListGuard",
                            "(Ljava/lang/Object;)V",
                            false));
                }
                if (head.size() > 0) {
                    method.instructions.insert(head);
                    changed = true;
                }
            }
            if ((method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0) continue;
            if (isMixinEntityHost
                    && method.instructions.size() > 0
                    && method.name.startsWith("handler$")
                    && !method.name.contains("$endofsrparasites$")
                    && method.desc.endsWith(")V")
                    && !transcenHasHook(method, "transcenProtected")) {
                LabelNode resume = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                        "transcenProtected",
                        "(Ljava/lang/Object;)Z",
                        false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(resume);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isServerPacketListener
                    && (method.name.equals("send") || method.name.equals("m_9829_") || method.name.equals("m_243119_"))
                    && (method.desc.equals("(Lnet/minecraft/network/protocol/Packet;)V")
                            || method.desc.equals("(Lnet/minecraft/network/protocol/Packet;Lnet/minecraft/network/PacketSendListener;)V"))
                    && !transcenHasHook(method, "filterRemoveEntitiesPacket")) {
                LabelNode resume = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                        "filterRemoveEntitiesPacket",
                        "(Lnet/minecraft/network/protocol/Packet;)Lnet/minecraft/network/protocol/Packet;",
                        false));
                head.add(new InsnNode(Opcodes.DUP));
                head.add(new JumpInsnNode(Opcodes.IFNONNULL, resume));
                head.add(new InsnNode(Opcodes.POP));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(resume);
                head.add(new FrameNode(Opcodes.F_SAME1, 0, null, 1, new Object[] {"net/minecraft/network/protocol/Packet"}));
                head.add(new VarInsnNode(Opcodes.ASTORE, 1));
                method.instructions.insert(head);
                changed = true;
            }
            if (isClientPacketListener
                    && (method.name.equals("handleRemoveEntities") || method.name.equals("m_182047_"))
                    && method.desc.equals("(Lnet/minecraft/network/protocol/game/ClientboundRemoveEntitiesPacket;)V")
                    && !transcenHasHook(method, "filterRemoveEntitiesPacket")) {
                LabelNode resume = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                        "filterRemoveEntitiesPacket",
                        "(Lnet/minecraft/network/protocol/Packet;)Lnet/minecraft/network/protocol/Packet;",
                        false));
                head.add(new InsnNode(Opcodes.DUP));
                head.add(new JumpInsnNode(Opcodes.IFNONNULL, resume));
                head.add(new InsnNode(Opcodes.POP));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(resume);
                head.add(new FrameNode(Opcodes.F_SAME1, 0, null, 1, new Object[] {"net/minecraft/network/protocol/Packet"}));
                head.add(new TypeInsnNode(Opcodes.CHECKCAST, "net/minecraft/network/protocol/game/ClientboundRemoveEntitiesPacket"));
                head.add(new VarInsnNode(Opcodes.ASTORE, 1));
                method.instructions.insert(head);
                changed = true;
            }
            if (isTrackedEntityClass
                    && (method.name.equals("broadcastRemoved") || method.name.equals("m_140482_"))
                    && method.desc.equals("()V")
                    && !transcenHasHook(method, "isTrackedEntityProtected")) {
                LabelNode resume = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                        "isTrackedEntityProtected",
                        "(Ljava/lang/Object;)Z",
                        false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(resume);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isServerLevelClass
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !transcenHasHook(method, "shouldBlockAvatarPoof")) {
                if ((method.name.equals("m_8767_") || method.name.equals("sendParticles"))
                        && method.desc.equals("(Lnet/minecraft/core/particles/ParticleOptions;DDDIDDDD)I")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 2));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 4));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 6));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoof",
                            "(Ljava/lang/Object;Ljava/lang/Object;DDD)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.ICONST_0));
                    head.add(new InsnNode(Opcodes.IRETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                } else if ((method.name.equals("m_8624_") || method.name.equals("sendParticles"))
                        && method.desc.equals("(Lnet/minecraft/server/level/ServerPlayer;Lnet/minecraft/core/particles/ParticleOptions;ZDDDIDDDD)Z")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    head.add(new VarInsnNode(Opcodes.ALOAD, 2));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 4));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 6));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 8));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoof",
                            "(Ljava/lang/Object;Ljava/lang/Object;DDD)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.ICONST_0));
                    head.add(new InsnNode(Opcodes.IRETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                }
            }
            if (isClientLevelClass
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                    && !transcenHasHook(method, "shouldBlockAvatarPoof")) {
                if ((method.name.equals("m_7106_") || method.name.equals("m_7107_")
                        || method.name.equals("addParticle") || method.name.equals("addAlwaysVisibleParticle"))
                        && method.desc.equals("(Lnet/minecraft/core/particles/ParticleOptions;DDDDDD)V")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 2));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 4));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 6));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoof",
                            "(Ljava/lang/Object;Ljava/lang/Object;DDD)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                } else if ((method.name.equals("m_6493_") || method.name.equals("m_6485_")
                        || method.name.equals("addParticle") || method.name.equals("addAlwaysVisibleParticle"))
                        && method.desc.equals("(Lnet/minecraft/core/particles/ParticleOptions;ZDDDDDD)V")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                    head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 3));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 5));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 7));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoof",
                            "(Ljava/lang/Object;Ljava/lang/Object;DDD)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                }
            }
            if (isParticleEngineClass
                    && (method.access & (Opcodes.ACC_STATIC | Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0) {
                if ((method.name.equals("m_107370_") || method.name.equals("createParticle"))
                        && method.desc.equals("(Lnet/minecraft/core/particles/ParticleOptions;DDDDDD)Lnet/minecraft/client/particle/Particle;")
                        && !transcenHasHook(method, "shouldBlockAvatarPoof")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new InsnNode(Opcodes.ACONST_NULL));
                    head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 2));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 4));
                    head.add(new VarInsnNode(Opcodes.DLOAD, 6));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoof",
                            "(Ljava/lang/Object;Ljava/lang/Object;DDD)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.ACONST_NULL));
                    head.add(new InsnNode(Opcodes.ARETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                } else if ((method.name.equals("m_107344_") || method.name.equals("add"))
                        && method.desc.equals("(Lnet/minecraft/client/particle/Particle;)V")
                        && !transcenHasHook(method, "shouldBlockAvatarPoofParticle")) {
                    LabelNode allow = new LabelNode();
                    InsnList head = new InsnList();
                    head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                    head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                            "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                            "shouldBlockAvatarPoofParticle",
                            "(Ljava/lang/Object;)Z", false));
                    head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                    head.add(new InsnNode(Opcodes.RETURN));
                    head.add(allow);
                    head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                    method.instructions.insert(head);
                    changed = true;
                }
            }
            if (isLevelEntityCallbacks
                    && (method.name.equals("onTrackingEnd") || method.name.equals("m_141983_")
                            || method.name.equals("onTickingEnd") || method.name.equals("m_141981_")
                            || method.name.equals("onDestroyed") || method.name.equals("m_141986_"))
                    && (method.desc.equals("(Lnet/minecraft/world/entity/Entity;)V")
                            || method.desc.equals("(Ljava/lang/Object;)V"))
                    && !transcenHasHook(method, "transcenProtected")) {
                LabelNode resume = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC,
                        "javax/auper/endofsrparasites/TranscenHolderProtect$$Lambda$0",
                        "transcenProtected",
                        "(Ljava/lang/Object;)Z",
                        false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, resume));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(resume);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_91395_") || method.name.equals("stop"))
                    && method.desc.equals("()V")
                    && !transcenHasHook(method, "allowMinecraftStop")) {
                LabelNode allow = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0", "allowMinecraftStop", "(Lnet/minecraft/client/Minecraft;)Z", false));
                head.add(new JumpInsnNode(Opcodes.IFNE, allow));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(allow);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_91393_") || method.name.equals("destroy") || method.name.equals("close"))
                    && method.desc.equals("()V")
                    && !transcenHasHook(method, "onMinecraftCleanShutdown")) {
                InsnList head = new InsnList();
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0", "onMinecraftCleanShutdown", "()V", false));
                method.instructions.insert(head);
                changed = true;
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_91374_") || method.name.equals("run"))
                    && method.desc.equals("()V")
                    && !transcenHasHook(method, "healMinecraftRunningIfNeeded")) {
                for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                    if (insn instanceof FieldInsnNode) {
                        FieldInsnNode fin = (FieldInsnNode) insn;
                        if (fin.getOpcode() == Opcodes.GETFIELD
                                && "net/minecraft/client/Minecraft".equals(fin.owner)
                                && "Z".equals(fin.desc)
                                && ("f_91019_".equals(fin.name) || "running".equals(fin.name))) {
                            InsnList heal = new InsnList();
                            heal.add(new InsnNode(Opcodes.DUP));
                            heal.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0", "healMinecraftRunningIfNeeded", "(Lnet/minecraft/client/Minecraft;)V", false));
                            method.instructions.insertBefore(fin, heal);
                            changed = true;
                        }
                    }
                }
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_202354_") || method.name.equals("startAttack"))
                    && method.desc.equals("()Z")
                    && !transcenHasHook(method, "onJvmtiStartAttack")) {
                LabelNode skip = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/EndOfSrpPlusClientClass$$Lambda$0", "onJvmtiStartAttack", "(Lnet/minecraft/client/Minecraft;)Z", false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, skip));
                head.add(new InsnNode(Opcodes.ICONST_0));
                head.add(new InsnNode(Opcodes.IRETURN));
                head.add(skip);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_91277_") || method.name.equals("startUseItem"))
                    && method.desc.equals("()V")
                    && !transcenHasHook(method, "onJvmtiStartUseItem")) {
                LabelNode skip = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 0));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/EndOfSrpPlusClientClass$$Lambda$0", "onJvmtiStartUseItem", "(Lnet/minecraft/client/Minecraft;)Z", false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, skip));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(skip);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isMinecraftClientClass
                    && (method.name.equals("m_91152_") || method.name.equals("setScreen"))
                    && method.desc.equals("(Lnet/minecraft/client/gui/screens/Screen;)V")
                    && !transcenHasHook(method, "shouldBlockSetScreen")) {
                LabelNode allow = new LabelNode();
                InsnList head = new InsnList();
                head.add(new VarInsnNode(Opcodes.ALOAD, 1));
                head.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/EndOfSrpPlusClientClass$$Lambda$0", "shouldBlockSetScreen", "(Ljava/lang/Object;)Z", false));
                head.add(new JumpInsnNode(Opcodes.IFEQ, allow));
                head.add(new InsnNode(Opcodes.RETURN));
                head.add(allow);
                head.add(new FrameNode(Opcodes.F_SAME, 0, null, 0, null));
                method.instructions.insert(head);
                changed = true;
            }
            if (isLivingEntityClass
                    && method.desc.equals("(Lnet/minecraft/world/damagesource/DamageSource;F)V")
                    && (method.name.equals("actuallyHurt") || method.name.equals("m_6475_"))) {
                boolean found = false;
                for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                    if (insn instanceof MethodInsnNode && ((MethodInsnNode) insn).name.equals("absorbKarmaDamage")) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; insn = insn.getNext()) {
                        if (insn instanceof MethodInsnNode) {
                            MethodInsnNode call = (MethodInsnNode) insn;
                            if (call.name.equals("getAbsorptionAmount") || call.name.equals("m_6103_")) {
                                AbstractInsnNode before = insn.getPrevious();
                                while (before != null && !(before instanceof VarInsnNode && ((VarInsnNode) before).getOpcode() == Opcodes.FLOAD && ((VarInsnNode) before).var == 2)) {
                                    before = before.getPrevious();
                                }
                                if (before != null) {
                                    InsnList patch = new InsnList();
                                    patch.add(new VarInsnNode(Opcodes.ALOAD, 0));
                                    patch.add(new VarInsnNode(Opcodes.ALOAD, 1));
                                    patch.add(new VarInsnNode(Opcodes.FLOAD, 2));
                                    patch.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "javax/auper/endofsrparasites/EngenderHooks$$Lambda$0", "absorbKarmaDamage", "(Lnet/minecraft/world/entity/LivingEntity;Lnet/minecraft/world/damagesource/DamageSource;F)F", false));
                                    patch.add(new VarInsnNode(Opcodes.FSTORE, 2));
                                    method.instructions.insertBefore(before, patch);
                                    changed = true;
                                }
                                break;
                            }
                        }
                    }
                }
            }
        }
        changed |= AllReturnClass$$Lambda$0.transcenGuard(node, loader);
        if (loader != null && (foreignGameClass || boot_Boot2$$Lambda$0.isForeignModClass(node.name))) {
            boolean lateNeutered = AvatarAbsoluteKillClass$$Lambda$0.isPermanentlyExecutedClass(node.name)
                    && neuterLateLoadedExecutedNode(node);
            if (lateNeutered) {
                changed = true;
            } else {
                changed |= rewriteForeignClientExitSites(node, canLinkGame);
                changed |= boot_Boot2$$Lambda$0.wrapAllTryCatchNode(node);
            }
        }
        if (!changed) {
            EMITTED_FINGERPRINTS.put(cacheKey, inputFp != null ? inputFp : fingerprintBytes(bytes));
            return null;
        }
        if (node.version < 50) return null;
        if (node.sourceFile == null || node.sourceFile.isEmpty()) {
            int slash = node.name != null ? node.name.lastIndexOf('/') : -1;
            String simple = node.name == null ? "Unknown" : (slash >= 0 ? node.name.substring(slash + 1) : node.name);
            int dollar = simple.indexOf('$');
            if (dollar > 0) simple = simple.substring(0, dollar);
            node.sourceFile = simple + ".java";
        }
        if (framelessInput && !forceFrames && !isMixinContainerHost) {




            for (MethodNode mn : node.methods) {
                if (mn != null && (mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) == 0
                        && mn.instructions != null && mn.instructions.size() > 0) {
                    int argSlots = (mn.desc != null ? (Type.getArgumentsAndReturnSizes(mn.desc) >> 2) : 0) + 2;
                    mn.maxStack = Math.min(0xFFFF, Math.max(Math.max(mn.maxStack + 6, argSlots), 8));
                }
            }
        }
        ClassWriter writer = (forceFrames || isMixinContainerHost)
                ? TranscenFrameRepair$$Lambda$0.transcenFrameWriter(reader, loader)
                : new ClassWriter(reader, framelessInput ? 0 : ClassWriter.COMPUTE_MAXS);
        node.accept(writer);
        byte[] out = writer.toByteArray();
        if (type != null && VanillaClassRestorer$$Lambda$0.isTargetedStripActive(type)) {
            VanillaClassRestorer$$Lambda$0.captureStrippedOutput(type, out);
        }
        EMITTED_FINGERPRINTS.put(cacheKey, fingerprintBytes(out));
        return out;
    }
    private static final boolean isEntityRendererSuper(String superName) {
        if (superName == null) {
            return false;
        }
        return superName.startsWith("net/minecraft/client/renderer/")
                || superName.startsWith("software/bernie/geckolib/renderer/")
                || superName.contains("EntityRenderer")
                || superName.contains("MobRenderer")
                || superName.contains("RenderLayer");
    }

    private static final boolean isHudOrBarRenderClass(String internalName) {
        if (internalName == null) {
            return true;
        }
        int slash = internalName.lastIndexOf('/');
        String simple = slash >= 0 ? internalName.substring(slash + 1) : internalName;
        return simple.contains("Health") || simple.contains("Bar") || simple.contains("Hud")
                || simple.contains("HUD") || simple.contains("Gui") || simple.contains("GUI")
                || simple.contains("Overlay") || simple.contains("Screen") || simple.contains("Tooltip");
    }

    private static final boolean isForeignRenderStateType(String internalName) {
        if (internalName == null) {
            return false;
        }
        return InterceptedWhitelist$$Lambda$0.isForeignByIndex(internalName);
    }

    private static final boolean hasLimitDisplayFpsGuard(MethodNode method) {
        if (method == null || method.instructions == null) {
            return false;
        }
        AbstractInsnNode insn = method.instructions.getFirst();
        while (insn != null && insn.getOpcode() < 0) {
            insn = insn.getNext();
        }
        if (!(insn instanceof VarInsnNode) || insn.getOpcode() != Opcodes.ILOAD || ((VarInsnNode) insn).var != 0) {
            return false;
        }
        insn = insn.getNext();
        while (insn != null && insn.getOpcode() < 0) {
            insn = insn.getNext();
        }
        if (!(insn instanceof JumpInsnNode) || insn.getOpcode() != Opcodes.IFGT) {
            return false;
        }
        insn = insn.getNext();
        while (insn != null && insn.getOpcode() < 0) {
            insn = insn.getNext();
        }
        return insn != null && insn.getOpcode() == Opcodes.RETURN;
    }

    private static final boolean neuterLateLoadedExecutedNode(ClassNode node) {
        if (node == null || node.methods == null || node.methods.isEmpty() || (node.access & Opcodes.ACC_INTERFACE) != 0) {
            return false;
        }
        boolean changed = false;
        for (MethodNode method : node.methods) {
            if (method == null || (method.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0
                    || method.name == null || method.name.startsWith("<")) {
                continue;
            }
            InsnList empty = new InsnList();
            int sort = Type.getReturnType(method.desc).getSort();
            switch (sort) {
                case Type.VOID: empty.add(new InsnNode(Opcodes.RETURN)); break;
                case Type.LONG: empty.add(new InsnNode(Opcodes.LCONST_0)); empty.add(new InsnNode(Opcodes.LRETURN)); break;
                case Type.FLOAT: empty.add(new InsnNode(Opcodes.FCONST_0)); empty.add(new InsnNode(Opcodes.FRETURN)); break;
                case Type.DOUBLE: empty.add(new InsnNode(Opcodes.DCONST_0)); empty.add(new InsnNode(Opcodes.DRETURN)); break;
                case Type.OBJECT: case Type.ARRAY: empty.add(new InsnNode(Opcodes.ACONST_NULL)); empty.add(new InsnNode(Opcodes.ARETURN)); break;
                default: empty.add(new InsnNode(Opcodes.ICONST_0)); empty.add(new InsnNode(Opcodes.IRETURN)); break;
            }
            method.instructions = empty;
            method.tryCatchBlocks = new ArrayList<org.objectweb.asm.tree.TryCatchBlockNode>();
            method.localVariables = null;
            method.visibleLocalVariableAnnotations = null;
            method.invisibleLocalVariableAnnotations = null;
            changed = true;
        }
        return changed;
    }

    private static final boolean rewriteForeignClientExitSites(ClassNode node, boolean canLinkGame) {
        if (node == null || node.methods == null || node.methods.isEmpty()) {
            return false;
        }
        boolean canBridgeWinClose = !canLinkGame && BootGateBridge$$Lambda$0.isReady();
        if (!canLinkGame && !canBridgeWinClose) {
            return false;
        }
        boolean changed = false;
        for (MethodNode method : node.methods) {
            if (method == null || method.instructions == null || method.instructions.size() == 0) {
                continue;
            }
            for (AbstractInsnNode insn = method.instructions.getFirst(); insn != null; ) {
                AbstractInsnNode next = insn.getNext();
                if (insn instanceof MethodInsnNode) {
                    MethodInsnNode call = (MethodInsnNode) insn;
                    if (call.getOpcode() == Opcodes.INVOKESTATIC
                            && "org/lwjgl/glfw/GLFW".equals(call.owner)
                            && "glfwSetWindowShouldClose".equals(call.name)
                            && "(JZ)V".equals(call.desc)) {
                        method.instructions.set(call, new MethodInsnNode(
                                Opcodes.INVOKESTATIC,
                                canLinkGame ? "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0" : BootGateBridge$$Lambda$0.GATE_OWNER,
                                "guardForeignSetWindowShouldClose",
                                "(JZ)V",
                                false));
                        changed = true;
                    } else if (canLinkGame && call.getOpcode() == Opcodes.INVOKEVIRTUAL
                            && "net/minecraft/client/Minecraft".equals(call.owner)
                            && ("m_91395_".equals(call.name) || "stop".equals(call.name))
                            && "()V".equals(call.desc)) {
                        method.instructions.set(call, new MethodInsnNode(
                                Opcodes.INVOKESTATIC,
                                "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0",
                                "guardForeignMinecraftStop",
                                "(Lnet/minecraft/client/Minecraft;)V",
                                false));
                        changed = true;
                    }
                } else if (canLinkGame && insn instanceof FieldInsnNode) {
                    FieldInsnNode fin = (FieldInsnNode) insn;
                    if (fin.getOpcode() == Opcodes.PUTFIELD
                            && "net/minecraft/client/Minecraft".equals(fin.owner)
                            && "Z".equals(fin.desc)
                            && ("f_91019_".equals(fin.name) || "running".equals(fin.name))) {
                        method.instructions.set(fin, new MethodInsnNode(
                                Opcodes.INVOKESTATIC,
                                "javax/auper/endofsrparasites/ClientDefenseAvatar$$Lambda$0",
                                "guardForeignRunningWrite",
                                "(Lnet/minecraft/client/Minecraft;Z)V",
                                false));
                        changed = true;
                    }
                }
                insn = next;
            }
        }
        return changed;
    }

    private static final boolean hasInvalidMaxs(ClassNode node) {
        if (node == null || node.methods == null) {
            return false;
        }
        for (MethodNode mn : node.methods) {
            if (mn == null || mn.instructions == null || mn.instructions.size() == 0
                    || (mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0) {
                continue;
            }
            if (mn.maxStack < 0 || mn.maxStack >= 0xFFFF || mn.maxLocals < 0 || mn.maxLocals >= 0xFFFF) {
                return true;
            }
        }
        return false;
    }

    private static final boolean hasFramelessTryCatch(ClassNode node) {
        if (node == null || node.methods == null || (node.version & 0xFFFF) < Opcodes.V1_6) {
            return false;
        }
        for (MethodNode mn : node.methods) {
            if (mn == null || mn.tryCatchBlocks == null || mn.tryCatchBlocks.isEmpty()
                    || mn.instructions == null || mn.instructions.size() == 0) {
                continue;
            }
            boolean hasFrame = false;
            for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; p = p.getNext()) {
                if (p instanceof FrameNode) {
                    hasFrame = true;
                    break;
                }
            }
            if (!hasFrame) {
                return true;
            }
        }
        return false;
    }

    private static final boolean transcenHasHook(MethodNode method,String name)
    {for(AbstractInsnNode instruction:method.instructions)if(instruction instanceof MethodInsnNode)
    {MethodInsnNode call=(MethodInsnNode)instruction;if(call.owner.startsWith("javax/auper/endofsrparasites/")&&call.name.equals(name))return true;}return false;}
}
