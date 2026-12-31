package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodType;
import java.util.*;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicReference;
import net.minecraft.network.syncher.EntityDataAccessor;
import net.minecraft.network.syncher.SynchedEntityData;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.world.damagesource.DamageSource;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.entity.monster.Zombie;
import net.minecraft.world.level.Level;
import net.minecraftforge.event.level.LevelEvent;
import net.minecraftforge.eventbus.api.SubscribeEvent;
import net.minecraftforge.fml.common.Mod;

@Mod.EventBusSubscriber(modid = TranscenMod$$Lambda$0.MODID)
public final class AvatarEntityDefenseClass$$Lambda$0
{
    private AvatarEntityDefenseClass$$Lambda$0()
    {}


    public static final AtomicReference<Zombie> TRANSCEN_SERVER = new AtomicReference<>();
    public static final AtomicReference<Zombie> TRANSCEN_CLIENT = new AtomicReference<>();
    private static final StackWalker UNLOAD_WALKER = StackWalker.getInstance(
            java.util.EnumSet.of(StackWalker.Option.RETAIN_CLASS_REFERENCE, StackWalker.Option.SHOW_HIDDEN_FRAMES));

    private static final AtomicReference<Zombie> transcenSlot(Level level)
    {
        return (level != null && level.isClientSide) ? TRANSCEN_CLIENT : TRANSCEN_SERVER;
    }

    public static final void transcenEnroll(Zombie avatar)
    {
        if (avatar == null) return;
        Level lvl = avatar.level();
        boot_KlassptrAvatarClass$$Lambda$0.registerAvatar(avatar);
        if (lvl == null) return;
        boot_KlassptrAvatarClass$$Lambda$0.registerLevel(lvl);
        TranscenHolderProtect$$Lambda$0.registerWorldStores(lvl);
        if (lvl instanceof ServerLevel) {
            boot_KlassptrAvatarClass$$Lambda$0.restoreServerSingletons(((ServerLevel) lvl).getServer());
        }
        transcenSlot(lvl).compareAndSet(null, avatar);
    }

    private static volatile long lastNativeRetainedServerNs;
    private static volatile long lastNativeRetainedClientNs;
    private static volatile boolean lastNativeProbeMissingServer;
    private static volatile boolean lastNativeProbeMissingClient;

    static final List<Zombie> transcenAll(Level level)
    {
        if (level == null) return List.of();
        List<Zombie> result = new ArrayList<Zombie>(AvatarRessurectClass$$Lambda$0.transcenRetained(level));
        Zombie first = transcenSlot(level).get();
        if (first != null)
        {
            boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(first);
            TranscenHolderProtect$$Lambda$0.ensureAvatarLevel(first, level);
        }
        if (first != null && first.level() == level
                && !TranscenNative$$Lambda$0.isDismissed(first)
                && TranscenNative$$Lambda$0.read(first) > 0
                && !result.contains(first))
                {
            result.add(first);
        }





        int nativeAnchored = TranscenNative$$Lambda$0.activeAnchoredCount();
        if (nativeAnchored > 0)
        {
            long nowNs = System.nanoTime();
            boolean isClient = level.isClientSide;
            long lastNs = isClient ? lastNativeRetainedClientNs : lastNativeRetainedServerNs;
            boolean missingInJava = AvatarRessurectClass$$Lambda$0.totalTrackedCount() < nativeAnchored;
            boolean prevMissing = isClient ? lastNativeProbeMissingClient : lastNativeProbeMissingServer;
            long minIntervalNs = missingInJava ? 50_000_000L : 250_000_000L;
            if ((missingInJava && !prevMissing) || (nowNs - lastNs) >= minIntervalNs)
            {
                if (isClient)
                {
                    lastNativeRetainedClientNs = nowNs;
                    lastNativeProbeMissingClient = missingInJava;
                } else
                {
                    lastNativeRetainedServerNs = nowNs;
                    lastNativeProbeMissingServer = missingInJava;
                }
                Object[] nativeHeld = TranscenNative$$Lambda$0.retained(level);
                if (nativeHeld != null)
                {
                    for (Object obj : nativeHeld)
                    {
                        if (obj == null) continue;
                        boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(obj);
                        if (false)
                        {
                            Zombie avatar = (Zombie) obj;
                            if (!TranscenNative$$Lambda$0.isDismissed(avatar) && TranscenNative$$Lambda$0.read(avatar) > 0)
                            {
                                TranscenHolderProtect$$Lambda$0.ensureAvatarLevel(avatar, level);
                                if (!result.contains(avatar))
                                {
                                    transcenEnroll(avatar);
                                    AvatarRessurectClass$$Lambda$0.transcenEnsureCaptured(avatar);
                                    result.add(avatar);
                                }
                            }
                        }
                    }
                }
                if (missingInJava && AvatarRessurectClass$$Lambda$0.totalTrackedCount() >= nativeAnchored)
                {
                    if (isClient) lastNativeProbeMissingClient = false;
                    else lastNativeProbeMissingServer = false;
                }
            }
        } else if (lastNativeProbeMissingClient || lastNativeProbeMissingServer)
        {
            lastNativeProbeMissingClient = false;
            lastNativeProbeMissingServer = false;
        }
        for (int i = 0; i < result.size(); i++) {
            TranscenHolderProtect$$Lambda$0.ensureAvatarLevel(result.get(i), level);
            TranscenHolderProtect$$Lambda$0.ensureAvatarEntityType(result.get(i));
        }
        return result.isEmpty() ? List.of() : List.copyOf(result);
    }

    public static final void transcenRelease(Zombie avatar)
    {
        if (avatar == null) return;
        Level lvl = avatar.level();
        TranscenNative$$Lambda$0.releaseEntity(avatar);
        boot_KlassptrAvatarClass$$Lambda$0.unregisterAvatar(avatar);
        AvatarRessurectClass$$Lambda$0.transcenForget(avatar);
        if (lvl != null)
        {
            transcenSlot(lvl).compareAndSet(avatar, null);
        } else
        {
            TRANSCEN_SERVER.compareAndSet(avatar, null);
            TRANSCEN_CLIENT.compareAndSet(avatar, null);
        }
    }

    private static final boolean isGenuineUnload(Level level)
    {
        if (level instanceof ServerLevel)
        {
            ServerLevel serverLevel = (ServerLevel) level;
            net.minecraft.server.MinecraftServer server = serverLevel.getServer();
            boolean serverStopping = AvatarLevelDefenseClass$$Lambda$0.isServerStopping(server);
            boolean removedFromServer = true;
            if (!serverStopping)
            {
                for (ServerLevel active : server.getAllLevels())
                {
                    if (active == serverLevel)
                    {
                        removedFromServer = false;
                        break;
                    }
                }
            }
            if (!serverStopping && !removedFromServer)
            {
                return false;
            }
            return UNLOAD_WALKER.walk(new java.util.function.Function<java.util.stream.Stream<StackWalker.StackFrame>, Boolean>()
            {
                @Override
                public final Boolean apply(java.util.stream.Stream<StackWalker.StackFrame> frames)
                {
                    boolean sawGenuineUnloadFrame = false;
                    Iterator<StackWalker.StackFrame> iterator = frames.iterator();
                    while (iterator.hasNext())
                    {
                        StackWalker.StackFrame frame = iterator.next();
                        Class<?> decl = frame.getDeclaringClass();
                        if (decl == null || InterceptedWhitelist$$Lambda$0.isForeign(decl))
                        {
                            return Boolean.FALSE;
                        }
                        String className = frame.getClassName();
                        if (decl == java.lang.reflect.Method.class || className.startsWith("jdk.internal.reflect."))
                        {
                            return Boolean.FALSE;
                        }
                        if (!sawGenuineUnloadFrame)
                        {
                            String mName = frame.getMethodName();
                            if (InterceptedWhitelist$$Lambda$0.isMinecraft(decl)
                                    && className.startsWith("net.minecraft.server.")
                                    && ("stopServer".equals(mName) || "m_7041_".equals(mName)
                                            || "close".equals(mName) || "runServer".equals(mName) || "m_130011_".equals(mName)))
                            {
                                sawGenuineUnloadFrame = true;
                            } else if (InterceptedWhitelist$$Lambda$0.isForge(decl)
                                    && className.startsWith("net.minecraftforge.server.")
                                    && (mName.contains("Stop") || mName.contains("Unload")))
                            {
                                sawGenuineUnloadFrame = true;
                            }
                        }
                    }
                    return Boolean.valueOf(sawGenuineUnloadFrame);
                }
            });
        }
        return UNLOAD_WALKER.walk(new java.util.function.Function<java.util.stream.Stream<StackWalker.StackFrame>, Boolean>()
        {
            @Override
            public final Boolean apply(java.util.stream.Stream<StackWalker.StackFrame> frames)
            {
                boolean sawGenuineClientUnload = false;
                Iterator<StackWalker.StackFrame> iterator = frames.iterator();
                while (iterator.hasNext())
                {
                    StackWalker.StackFrame frame = iterator.next();
                    Class<?> decl = frame.getDeclaringClass();
                    if (decl == null || InterceptedWhitelist$$Lambda$0.isForeign(decl))
                    {
                        return Boolean.FALSE;
                    }
                    String className = frame.getClassName();
                    if (decl == java.lang.reflect.Method.class || className.startsWith("jdk.internal.reflect."))
                    {
                        return Boolean.FALSE;
                    }
                    if (!sawGenuineClientUnload
                            && InterceptedWhitelist$$Lambda$0.isMinecraft(decl)
                            && className.startsWith("net.minecraft.client.Minecraft"))
                    {
                        String mName = frame.getMethodName();
                        if ("clearLevel".equals(mName) || "m_91320_".equals(mName)
                                || "setLevel".equals(mName) || "m_91156_".equals(mName)
                                || "destroy".equals(mName) || "m_91393_".equals(mName)
                                || "close".equals(mName))
                        {
                            sawGenuineClientUnload = true;
                        }
                    }
                }
                return Boolean.valueOf(sawGenuineClientUnload);
            }
        });
    }

    @SubscribeEvent
    public static final void transcenWorldLoad(LevelEvent.Load event)
    {
        if (event.getLevel() instanceof ServerLevel)
        {
            AllReturnClass$$Lambda$0.restoreClassesOnWorldJoin();
        }
    }

    @SubscribeEvent
    public static final void transcenPlayerTickEosp(net.minecraftforge.event.TickEvent.PlayerTickEvent event)
    {
        if (event != null && event.phase == net.minecraftforge.event.TickEvent.Phase.START && event.player != null)
        {
            EndOfSrpPlusLogicClass$$Lambda$0.tickEospPlayerMetadataProtect(event.player);
        }
    }

    @SubscribeEvent
    public static final void transcenUnload(LevelEvent.Unload event)
    {
        if (event.getLevel() instanceof Level)
        {
            Level level = (Level) event.getLevel();
            if (!isGenuineUnload(level))
            {
                return;
            }
            if (level instanceof ServerLevel)
            {
                AllReturnClass$$Lambda$0.resetWorldJoinRestore();
            }
            Zombie avatar = transcenSlot(level).get();
            if (avatar != null && avatar.level() == level) transcenRelease(avatar);
            AvatarLevelDefenseClass$$Lambda$0.purgeWorld(level);
            TranscenNative$$Lambda$0.releaseWorld(level);
            boot_KlassptrAvatarClass$$Lambda$0.unregisterLevel(level);
            AvatarEntityGetterClass$$Lambda$0.transcenClear(level);
            AvatarRessurectClass$$Lambda$0.transcenClear(level);
        }
    }


    private static final MethodHandle NO_HANDLE;
    static
    {
        try
        {
            NO_HANDLE = java.lang.invoke.MethodHandles.constant(Object.class, null);
        } catch (Throwable failure)
        {
            throw new ExceptionInInitializerError(failure);
        }
    }

    private static final Map<Class<?>, MethodHandle> SET_HEALTH_FALLBACK = new TranscenWeakIdentityMap$$Lambda$0<>();
    private static final ThreadLocal<LivingEntity> ACTIVE_TUMBLE = new ThreadLocal<>();
static final LivingEntity enterTumble(LivingEntity subject)
{
        LivingEntity prev = ACTIVE_TUMBLE.get();
        ACTIVE_TUMBLE.set(subject);
        return prev;
    }

    static final void exitTumble(LivingEntity prev)
    {
        if (prev == null) ACTIVE_TUMBLE.remove();
        else ACTIVE_TUMBLE.set(prev);
    }

    static final boolean isActivelyTumbling()
    {
        return ACTIVE_TUMBLE.get() != null;
    }

    static final boolean isTumbling(LivingEntity entity)
    {
        if (entity == null) return false;
        if (ACTIVE_TUMBLE.get() == entity) return true;
        return entity.level() != null && entity.level().isClientSide
                && (AvatarAbsoluteDamageClass$$Lambda$0.TRANSCEN_CLIENT_TICKS.getOrDefault(entity, 0) > 0
                || (!AvatarAbsoluteDamageClass$$Lambda$0.TRANSCEN_CLIENT_UUID_START.isEmpty()
                && AvatarAbsoluteDamageClass$$Lambda$0.TRANSCEN_CLIENT_UUID_START.containsKey(entity.getUUID())));
    }


    public static final int readDeathTime(Object self)
    {
        if (!(self instanceof LivingEntity)) return 0;
        LivingEntity living = (LivingEntity) self;
        if (protectedAvatar(living)) return 0;
        if (isTumbling(living)) return 0;
        return living.deathTime;
    }


    public static final int readHurtTime(Object self)
    {
        if (!(self instanceof LivingEntity)) return 0;
        LivingEntity living = (LivingEntity) self;
        if (isTumbling(living)) return 20;
        return living.hurtTime;
    }

    private static final boolean protectedAvatar(Object self)
    {
        return TranscenHolderProtect$$Lambda$0.transcenProtected(self);
    }


    public static final boolean isRemoved(Object self)
    {
        if (protectedAvatar(self)) return false;
        if (self instanceof Entity) return ((Entity) self).isRemoved();
        return false;
    }


    public static final Entity.RemovalReason getRemovalReason(Object self)
    {
        if (protectedAvatar(self)) return null;
        if (self instanceof Entity) return ((Entity) self).getRemovalReason();
        return null;
    }


    public static final float getMaxHealth(Object self)
    {
        if (self instanceof LivingEntity) return ((LivingEntity) self).getMaxHealth();
        return 0.0F;
    }


    public static final boolean isInvisible(Object self)
    {
        if (protectedAvatar(self)) return false;
        if (self instanceof Entity) return ((Entity) self).isInvisible();
        return false;
    }


    public static final boolean isPickable(Object self)
    {
        if (protectedAvatar(self)) return true;
        if (self instanceof Entity) return ((Entity) self).isPickable();
        return false;
    }


    public static final boolean isAddedToWorld(Object self)
    {
        if (protectedAvatar(self)) return true;
        if (self instanceof Entity) return ((Entity) self).isAddedToWorld();
        return false;
    }


    public static final net.minecraft.world.phys.AABB getBoundingBox(Object self)
    {
        if (self instanceof Entity)
        {
            Entity entity = (Entity) self;
            net.minecraft.world.phys.AABB box = entity.getBoundingBox();
            if (protectedAvatar(entity))
            {
                boolean valid = box != null
                        && Double.isFinite(box.minX) && Double.isFinite(box.minY) && Double.isFinite(box.minZ)
                        && Double.isFinite(box.maxX) && Double.isFinite(box.maxY) && Double.isFinite(box.maxZ)
                        && box.getXsize() >= 0.05D && box.getYsize() >= 0.05D && box.getZsize() >= 0.05D;
                if (!valid)
                {
                    net.minecraft.world.phys.Vec3 pos = entity.position();
                    if (pos != null && Double.isFinite(pos.x) && Double.isFinite(pos.y) && Double.isFinite(pos.z))
                    {
                        box = entity.getDimensions(entity.getPose()).makeBoundingBox(pos);
                        entity.bb = box;
                    }
                }
            }
            return box;
        }
        if (self instanceof net.minecraft.world.level.entity.EntityAccess)
        {
            return ((net.minecraft.world.level.entity.EntityAccess) self).getBoundingBox();
        }
        return null;
    }


    public static final net.minecraft.world.entity.EntityType getType(Object self)
    {
        if (self instanceof Entity) return ((Entity) self).getType();
        return null;
    }

    private static final boolean blockRemoval(Object self)
    {
        return false;
    }


    public static final void remove(Object self, Entity.RemovalReason reason)
    {
        if (blockRemoval(self)) return;
        if (self instanceof Entity) ((Entity) self).remove(reason);
    }


    public static final void setRemoved(Object self, Entity.RemovalReason reason)
    {
        if (blockRemoval(self)) return;
        if (self instanceof Entity) ((Entity) self).setRemoved(reason);
    }


    public static final void discard(Object self)
    {
        if (blockRemoval(self)) return;
        if (self instanceof Entity) ((Entity) self).discard();
    }


    public static final void kill(Object self)
    {
        if (blockRemoval(self)) return;
        if (self instanceof Entity) ((Entity) self).kill();
    }


    public static final boolean canUpdate(Object self)
    {
        if (protectedAvatar(self))
        {
            if (self instanceof Entity) ((Entity) self).canUpdate = true;
            return true;
        }
        if (self instanceof Entity) return ((Entity) self).canUpdate();
        return true;
    }


    public static final void setCanUpdate(Object self, boolean value)
    {
        if (protectedAvatar(self))
        {
            if (self instanceof Entity) ((Entity) self).canUpdate = true;
            return;
        }
        if (self instanceof Entity) ((Entity) self).canUpdate(value);
    }


    public static final void tick(Object self)
    {
        if (protectedAvatar(self))
        {
            if (self instanceof Entity) ((Entity) self).canUpdate = true;
        }
        if (self instanceof Entity)
        {
            Entity entity = (Entity) self;
            if (!TranscenPatch$$Lambda$0.transcenTick(entity)) return;
            entity.tick();
        }
    }


    public static final void die(Object self, DamageSource source)
    {
        if (protectedAvatar(self)) return;
        if (self instanceof LivingEntity) ((LivingEntity) self).die(source);
    }


    public static final void setHealth(Object self, float value)
    {
        if (protectedAvatar(self)) return;
        if (AllReturnClass$$Lambda$0.transcenAnnihilateAllMode
                && self instanceof LivingEntity
                && !AllReturnClass$$Lambda$0.isAllReturnAttacker(self)
                && value > 0.0F)
        {
            return;
        }
        if (self instanceof LivingEntity)
        {
            ((LivingEntity) self).setHealth(value);
            return;
        }
        if (self == null) return;
        Class<?> targetClass = self.getClass();
        MethodHandle handle = SET_HEALTH_FALLBACK.get(targetClass);
        if (handle == null)
        {
            java.lang.invoke.MethodHandles.Lookup lookup = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
            MethodType methodType = MethodType.methodType(void.class, float.class);
            MethodHandle resolved = NO_HANDLE;
            try
            { resolved = lookup.findVirtual(targetClass, "setHealth", methodType); } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarEntityDefenseClass.java:400", ignored); }
            if (resolved == NO_HANDLE)
            {
                try
                { resolved = lookup.findVirtual(targetClass, "m_21153_", methodType); } catch (Throwable ignored)
                { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarEntityDefenseClass.java:405", ignored); }
            }
            MethodHandle existing = SET_HEALTH_FALLBACK.putIfAbsent(targetClass, resolved);
            handle = existing != null ? existing : resolved;
        }
        if (handle != NO_HANDLE)
        {
            try
            { handle.invoke(self, value); } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarEntityDefenseClass.java:414", ignored); }
        }
    }


    public static final void heal(Object self, float amount)
    {
        if (AllReturnClass$$Lambda$0.transcenAnnihilateAllMode
                && self instanceof LivingEntity
                && !AllReturnClass$$Lambda$0.isAllReturnAttacker(self))
        {
            return;
        }
        if (self instanceof LivingEntity)
        {
            ((LivingEntity) self).heal(amount);
        }
    }


    @SuppressWarnings("unchecked")
    public static final Object synchedGet(SynchedEntityData data, EntityDataAccessor accessor)
    {
        if (data == null) return null;
        if (accessor == LivingEntity.DATA_HEALTH_ID)
        {
            Entity owner = data.entity;
            if (protectedAvatar(owner)) return Float.valueOf((float) TranscenNative$$Lambda$0.read(owner));
            if (owner instanceof LivingEntity && AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero((LivingEntity) owner)) return Float.valueOf(0.0F);
        }
        return data.get(accessor);
    }


    @SuppressWarnings("unchecked")
    public static final void synchedSet(SynchedEntityData data, EntityDataAccessor accessor, Object value)
    {
        if (data == null) return;
        if (accessor == LivingEntity.DATA_HEALTH_ID)
        {
            Entity owner = data.entity;
            if (protectedAvatar(owner)) return;
            if (owner instanceof LivingEntity && AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero((LivingEntity) owner)) return;
        }
        data.set(accessor, value);
    }


    @SuppressWarnings("unchecked")
    public static final void synchedSetForce(SynchedEntityData data, EntityDataAccessor accessor, Object value, boolean force)
    {
        if (data == null) return;
        if (accessor == LivingEntity.DATA_HEALTH_ID)
        {
            Entity owner = data.entity;
            if (protectedAvatar(owner)) return;
            if (owner instanceof LivingEntity && AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero((LivingEntity) owner)) return;
        }
        data.set(accessor, value, force);
    }


    @SuppressWarnings("unchecked")
    public static final SynchedEntityData.DataItem synchedGetItem(SynchedEntityData data, EntityDataAccessor accessor)
    {
        if (data == null) return null;
        SynchedEntityData.DataItem<?> archived = AvatarKillselfClass$$Lambda$0.transcenItem(data, accessor);
        if (archived != null) return archived;
        if (accessor == LivingEntity.DATA_HEALTH_ID)
        {
            Entity owner = data.entity;
            if (protectedAvatar(owner))
            {
                return new SynchedEntityData.DataItem<>(LivingEntity.DATA_HEALTH_ID, (float) TranscenNative$$Lambda$0.read(owner));
            }
            if (owner instanceof LivingEntity && AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero((LivingEntity) owner))
            {
                return new SynchedEntityData.DataItem<>(LivingEntity.DATA_HEALTH_ID, 0.0F);
            }
        }
        return data.itemsById.get(accessor.getId());
    }
}
