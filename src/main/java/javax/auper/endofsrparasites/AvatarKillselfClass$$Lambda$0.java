package javax.auper.endofsrparasites;

import net.minecraft.world.entity.projectile.AbstractArrow;
import net.minecraft.world.entity.projectile.LargeFireball;
import net.minecraft.world.entity.projectile.ThrownPotion;
import it.unimi.dsi.fastutil.ints.*;
import java.util.*;
import net.minecraft.nbt.CompoundTag;
import net.minecraft.network.syncher.*;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.server.level.ServerPlayer;
import net.minecraft.world.entity.*;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.level.Level;
import net.minecraft.world.level.entity.EntityInLevelCallback;
import net.minecraft.world.level.saveddata.SavedData;
import net.minecraftforge.common.MinecraftForge;
import net.minecraftforge.event.entity.EntityJoinLevelEvent;
import net.minecraftforge.event.entity.EntityLeaveLevelEvent;
import net.minecraftforge.event.level.LevelEvent;
import net.minecraftforge.eventbus.api.SubscribeEvent;
import net.minecraftforge.fml.common.Mod;

@Mod.EventBusSubscriber(modid=javax.auper.endofsrparasites.TranscenMod$$Lambda$0.MODID)
public final class AvatarKillselfClass$$Lambda$0 extends SavedData
{


    private long transcenEpoch;
    private static final AvatarKillselfClass$$Lambda$0 transcenData(ServerLevel level)
    {
        return level.getServer().overworld().getDataStorage().computeIfAbsent(new java.util.function.Function<CompoundTag,AvatarKillselfClass$$Lambda$0>()
        {
            @Override public final AvatarKillselfClass$$Lambda$0 apply(CompoundTag tag)
            {AvatarKillselfClass$$Lambda$0 data=new AvatarKillselfClass$$Lambda$0();data.transcenEpoch=tag.getLong("Epoch");return data;}
        },new java.util.function.Supplier<AvatarKillselfClass$$Lambda$0>()
        {
            @Override public final AvatarKillselfClass$$Lambda$0 get()
            {return new AvatarKillselfClass$$Lambda$0();}
        },"lessiertranscen_clear");
    }
    public static final long transcenCurrent(ServerLevel level)
    {return transcenData(level).transcenEpoch;}
    static final void transcenAdvance(ServerLevel level)
    {AvatarKillselfClass$$Lambda$0 data=transcenData(level);data.transcenEpoch++;data.setDirty();}
    public final CompoundTag save(CompoundTag tag)
    {tag.putLong("Epoch",transcenEpoch);return tag;}


    private static final ThreadLocal<Set<Entity>> TRANSCEN_ALLOWED=new ThreadLocal<Set<Entity>>()
    {
        @Override protected final Set<Entity> initialValue()
        {return Collections.newSetFromMap(new IdentityHashMap<Entity,Boolean>());}
    };
static final boolean transcenAllowed(Entity entity)
{return TRANSCEN_ALLOWED.get().contains(entity);}
    static final void transcenClear(ServerLevel world,Collection<Entity> loaded,Player holder)
    {
        Set<Entity> previous=TRANSCEN_ALLOWED.get();Set<Entity> targets=Collections.newSetFromMap(new IdentityHashMap<Entity,Boolean>());
        for(Entity entity:loaded)if(entity!=holder&&entity.level()==world)targets.add(entity);
        TRANSCEN_ALLOWED.set(targets);
        try
        {
            AvatarAbsoluteKillClass$$Lambda$0.transcenPurgeBatch(world,targets);
            for(Entity entity:targets)if(entity instanceof ServerPlayer)((ServerPlayer)entity).connection.disconnect(net.minecraft.network.chat.Component.literal("Entity cleared."));
        }finally
        {TRANSCEN_ALLOWED.set(previous);}
    }


    private static final String TRANSCEN_EPOCH="TranscenSkillClearEpoch";
    private static final Map<Entity,Level> TRANSCEN_SKILLS=new TranscenWeakIdentityMap$$Lambda$0<Entity,Level>();
private static final boolean transcenSkill(Entity entity)
{return false;}
    @SubscribeEvent public static final void transcenJoin(EntityJoinLevelEvent event)
    {
        Entity entity=event.getEntity();if(!transcenSkill(entity))return;
        if(event.getLevel() instanceof ServerLevel)
        {ServerLevel world=(ServerLevel)event.getLevel();CompoundTag data=entity.getPersistentData();long epoch=AvatarKillselfClass$$Lambda$0.transcenCurrent(world);
            if(data.contains(TRANSCEN_EPOCH)&&data.getLong(TRANSCEN_EPOCH)<epoch)
            {event.setCanceled(true);transcenRetireSkill(entity);return;}
            data.putLong(TRANSCEN_EPOCH,epoch);
        }
        TRANSCEN_SKILLS.put(entity,event.getLevel());
    }
    @SubscribeEvent public static final void transcenLeave(EntityLeaveLevelEvent event)
    {TRANSCEN_SKILLS.remove(event.getEntity());}
    @SubscribeEvent public static final void transcenUnload(LevelEvent.Unload event)
    {
        for(Map.Entry<Entity,Level> entry:TRANSCEN_SKILLS.entrySet())
        {
            if(entry.getValue()==event.getLevel())TRANSCEN_SKILLS.remove(entry.getKey(),entry.getValue());
        }
    }
    private static final void transcenRetireSkill(Entity entity)
    {
        transcenHardDetachOwn(entity);
        TRANSCEN_SKILLS.remove(entity);
    }


    public static final void transcenHardDetachOwn(Entity entity)
    {
        if(entity==null||!javax.auper.endofsrparasites.TranscenNative$$Lambda$0.isOwnCaller(AvatarKillselfClass$$Lambda$0.class))return;
        Level level=entity.level();
        if(level instanceof ServerLevel)
        {
            ServerLevel world=(ServerLevel)level;
            int id=entity.getId();
            UUID uuid=entity.getUUID();
            try
            {
                net.minecraft.network.protocol.game.ClientboundRemoveEntitiesPacket pkt=new net.minecraft.network.protocol.game.ClientboundRemoveEntitiesPacket(id);
                for(ServerPlayer viewer:world.players())
                {
                    if(viewer!=null&&viewer.connection!=null)viewer.connection.send(pkt);
                }
            }catch(Throwable ignored){ javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarKillselfClass.java:126", ignored); }
            try
            {
                Int2ObjectMap<net.minecraft.server.level.ChunkMap.TrackedEntity> tracking=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyInts(world.getChunkSource().chunkMap.entityMap);
                tracking.remove(id);
                world.getChunkSource().chunkMap.entityMap=tracking;
            }catch(Throwable ignored){ javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarKillselfClass.java:132", ignored); }
            try
            {
                Int2ObjectMap<Entity> byId=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyInts(world.entityManager.visibleEntityStorage.byId);
                byId.remove(id);
                world.entityManager.visibleEntityStorage.byId=byId;
                Map<UUID,Entity> byUuid=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyMap(world.entityManager.visibleEntityStorage.byUuid);
                byUuid.remove(uuid);
                world.entityManager.visibleEntityStorage.byUuid=byUuid;
                Set<UUID> known=new HashSet<UUID>(world.entityManager.knownUuids);
                known.remove(uuid);
                world.entityManager.knownUuids=known;
            }catch(Throwable ignored){ javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarKillselfClass.java:144", ignored); }
            try
            {
                Int2ObjectMap<Entity> active=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyInts(world.entityTickList.active);
                active.remove(id);
                world.entityTickList.active=active;
                Int2ObjectMap<Entity> passive=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyInts(world.entityTickList.passive);
                passive.remove(id);
                world.entityTickList.passive=passive;
                if(world.entityTickList.iterated!=null)
                {
                    Int2ObjectMap<Entity> iterated=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyInts(world.entityTickList.iterated);
                    iterated.remove(id);
                    world.entityTickList.iterated=iterated;
                }
            }catch(Throwable ignored){ javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarKillselfClass.java:159", ignored); }
            try
            {
                if(entity instanceof Mob)
                {
                    Set<Mob> nav=new HashSet<Mob>(world.navigatingMobs);
                    nav.remove(entity);
                    world.navigatingMobs=nav;
                }
                for(net.minecraft.world.level.entity.EntitySection<Entity> section:new ArrayList<net.minecraft.world.level.entity.EntitySection<Entity>>(world.entityManager.sectionStorage.sections.values()))
                {
                    if(section!=null&&section.storage!=null&&section.storage.allInstances.contains(entity))
                    {
                        List<Entity> remaining=AvatarAbsoluteKillClass$$Lambda$0.transcenCopyList(section.storage.allInstances);
                        remaining.remove(entity);
                        HashMap<Class<?>,List<Entity>> byClass=new HashMap<Class<?>,List<Entity>>();
                        byClass.put(section.storage.baseClass,remaining);
                        section.storage.allInstances=remaining;
                        section.storage.byClass=byClass;
                    }
                }
            }catch(Throwable ignored){ javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("AvatarKillselfClass.java:180", ignored); }
        }else if(level!=null&&level.isClientSide)
        {
            javax.auper.endofsrparasites.AvatarAbsoluteKillRenderClass$$Lambda$0.transcenHardDetachOwnClient(entity);
        }
        entity.removalReason=Entity.RemovalReason.DISCARDED;
        entity.isAddedToWorld=false;
        entity.canUpdate=false;
        entity.levelCallback=EntityInLevelCallback.NULL;
    }
    static final void transcenClear(Level world)
    {
        Set<Entity> entities=Collections.newSetFromMap(new IdentityHashMap<Entity,Boolean>());
        synchronized(TRANSCEN_SKILLS)
        {
            for(Map.Entry<Entity,Level> entry:TRANSCEN_SKILLS.entrySet())if(entry.getValue()==world)entities.add(entry.getKey());
        }
        if(world instanceof ServerLevel)
        {ServerLevel server=(ServerLevel)world;for(Entity entity:AvatarAbsoluteKillClass$$Lambda$0.transcenEntities(server))
        {if(transcenSkill(entity))entities.add(entity);}}
        else for(Entity entity:world.getEntities().getAll())
        {if(transcenSkill(entity))entities.add(entity);}
        for(Entity entity:entities)transcenRetireSkill(entity);
    }
    static final void transcenClearClient()
    {
        Set<Level> worlds=Collections.newSetFromMap(new IdentityHashMap<Level,Boolean>());
        synchronized(TRANSCEN_SKILLS)
        {for(Level world:TRANSCEN_SKILLS.values())if(world.isClientSide)worlds.add(world);}
        for(Level world:worlds)transcenClear(world);
    }


    private static final Map<SynchedEntityData,Int2ObjectMap<SynchedEntityData.DataItem<?>>> TRANSCEN_ARCHIVE=new TranscenWeakIdentityMap$$Lambda$0<>();
    private static final Set<Entity> TRANSCEN_STARTED=Collections.newSetFromMap(new TranscenWeakIdentityMap$$Lambda$0<>());
public static final SynchedEntityData.DataItem<?> transcenItem(Object data,EntityDataAccessor<?> accessor)
{
        Int2ObjectMap<SynchedEntityData.DataItem<?>> archive=TRANSCEN_ARCHIVE.get(data);return archive==null?null:archive.get(accessor.getId());
    }
    static final void transcenRetire(final Entity entity)
    {
        if(AvatarAbsoluteKillClass$$Lambda$0.transcenExempt(entity)||!TRANSCEN_STARTED.add(entity))return;
        UUID root=AvatarAbsoluteKillClass$$Lambda$0.transcenMark(entity);
        try(AvatarAbsoluteKillClass$$Lambda$0.TranscenScope scope=AvatarAbsoluteKillClass$$Lambda$0.transcenEnter(root))
        {
            final EntityInLevelCallback callback=entity.levelCallback;
            if(callback!=null&&callback!=EntityInLevelCallback.NULL)for(final Entity.RemovalReason reason:Entity.RemovalReason.values())transcenAttempt(entity,"callback."+reason,new Runnable()
            {@Override public final void run()
            {callback.onRemove(reason);}});
            for(final Entity.RemovalReason reason:Entity.RemovalReason.values())
            {
                transcenAttempt(entity,"setRemoved."+reason,new Runnable()
                {@Override public final void run()
                {entity.setRemoved(reason);}});
                transcenAttempt(entity,"remove."+reason,new Runnable()
                {@Override public final void run()
                {entity.remove(reason);}});
            }
            transcenAttempt(entity,"discard",new Runnable()
            {@Override public final void run()
            {entity.discard();}});
            transcenAttempt(entity,"forge.remove",new Runnable()
            {@Override public final void run()
            {entity.onRemovedFromWorld();}});
            transcenAttempt(entity,"forge.listeners",new Runnable()
            {@Override public final void run()
            {MinecraftForge.EVENT_BUS.unregister(entity);}});
            transcenAttempt(entity,"persistentData",new Runnable()
            {@Override public final void run()
            {CompoundTag tag=entity.getPersistentData();for(String key:new ArrayList<String>(tag.getAllKeys()))tag.remove(key);}});
            transcenAttempt(entity,"synchedData",new Runnable()
            {@Override public final void run()
            {
                SynchedEntityData data=entity.getEntityData();Int2ObjectOpenHashMap<SynchedEntityData.DataItem<?>> erased=new Int2ObjectOpenHashMap<SynchedEntityData.DataItem<?>>(data.itemsById);
                for(SynchedEntityData.DataItem<?> item:erased.values())transcenEraseItem(item);
                TRANSCEN_ARCHIVE.put(data,erased);data.itemsById=new Int2ObjectOpenHashMap<>();
            }});
        }
    }
    private static final void transcenAttempt(Entity entity,String stage,Runnable action)
    {
        try
        {action.run();}catch(RuntimeException|LinkageError failure)
        {javax.auper.endofsrparasites.AvatarDefense1$$Lambda$0.logToFile("RETIRE_FAIL","stage="+stage+" uuid="+entity.getUUID(),failure);}
    }
    @SuppressWarnings("unchecked") private static final void transcenEraseItem(SynchedEntityData.DataItem item)
    {
        Object value=item.getValue(),erased=value;
        if(value instanceof Byte)erased=(byte)0;else if(value instanceof Short)erased=(short)0;
        else if(value instanceof Integer)erased=0;else if(value instanceof Long)erased=0L;
        else if(value instanceof Float)erased=0F;else if(value instanceof Double)erased=0D;
        else if(value instanceof Boolean)erased=false;else if(value instanceof String)erased="";
        else if(value instanceof Optional<?>)erased=Optional.empty();
        else if(value instanceof net.minecraft.nbt.CompoundTag)erased=new net.minecraft.nbt.CompoundTag();
        else if(value instanceof net.minecraft.nbt.ListTag)erased=new net.minecraft.nbt.ListTag();
        else if(value instanceof net.minecraft.world.item.ItemStack)erased=net.minecraft.world.item.ItemStack.EMPTY;
        else if(value instanceof net.minecraft.network.chat.Component)erased=net.minecraft.network.chat.Component.empty();
        else if(value instanceof net.minecraft.core.BlockPos)erased=net.minecraft.core.BlockPos.ZERO;
        else if(value instanceof net.minecraft.world.phys.Vec3)erased=net.minecraft.world.phys.Vec3.ZERO;
        else if(value instanceof UUID)erased=new UUID(0,0);else if(value instanceof Pose)erased=Pose.STANDING;
        item.setValue(erased);item.setDirty(true);
    }
}
