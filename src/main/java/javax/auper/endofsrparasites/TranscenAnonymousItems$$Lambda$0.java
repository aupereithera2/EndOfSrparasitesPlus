package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.util.List;
import java.util.function.Supplier;
import net.minecraft.ChatFormatting;
import net.minecraft.network.chat.Component;
import net.minecraft.network.chat.Style;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.sounds.SoundEvents;
import net.minecraft.sounds.SoundSource;
import net.minecraft.world.InteractionHand;
import net.minecraft.world.InteractionResultHolder;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.EntityType;
import net.minecraft.world.entity.Mob;
import net.minecraft.world.entity.monster.Zombie;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.entity.projectile.ThrownPotion;
import net.minecraft.world.item.BlockItem;
import net.minecraft.world.item.Item;
import net.minecraft.world.item.ItemStack;
import net.minecraft.world.item.Rarity;
import net.minecraft.world.item.SplashPotionItem;
import net.minecraft.world.item.TooltipFlag;
import net.minecraft.world.item.alchemy.PotionUtils;
import net.minecraft.world.level.Level;
import net.minecraft.world.level.block.Block;
import net.minecraftforge.common.ForgeSpawnEggItem;











public final class TranscenAnonymousItems$$Lambda$0
{
    private static final MethodHandles.Lookup LOOKUP = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
    private static final MethodType DISPATCH_TYPE = MethodType.methodType(
            Object.class, Object.class, Object.class, Object.class, Object.class, Object.class);

    static final int ITEM_HANDLER_SLOTS = 16;

    private static final MethodHandle[] HANDLERS = buildHandlers();

    private static volatile Class<?> endOfSrpPlusItemClass;

    private TranscenAnonymousItems$$Lambda$0()
    {}

    private static final MethodHandle[] buildHandlers()
    {
        MethodHandle[] h = new MethodHandle[ITEM_HANDLER_SLOTS];
        try
        {
            h[8] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpName", DISPATCH_TYPE);
            h[9] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpUse", DISPATCH_TYPE);
            h[10] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpOnUseTick", DISPATCH_TYPE);
            h[11] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpReleaseUsing", DISPATCH_TYPE);
            h[12] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpLeftClick", DISPATCH_TYPE);
            h[13] = LOOKUP.findStatic(TranscenAnonymousItems$$Lambda$0.class, "opEndOfSrpInitClient", DISPATCH_TYPE);
        } catch (ReflectiveOperationException failure)
        {
            throw new ExceptionInInitializerError(failure);
        }
        return h;
    }

    public static final boolean isOwnAnonymousItemClass(Class<?> cls)
    {
        if (cls == null) return false;
        return cls == endOfSrpPlusItemClass
                || cls == AnonymousClassLoader$$Lambda$0.itemObjectCoreClass();
    }

    static final Item createEndOfSrpPlus()
    {
        Class<?> cls = ensureEndOfSrpPlusClass();
        try
        {
            MethodHandle ctor = LOOKUP.findConstructor(cls, MethodType.methodType(void.class, Item.Properties.class));
            return (Item) ctor.invoke(new Item.Properties().stacksTo(1).fireResistant().rarity(Rarity.EPIC));
        } catch (Throwable failure)
        {
            throw new IllegalStateException("Cannot instantiate anonymous end_of_srp_plus item", failure);
        }
    }

    private static final Class<?> ensureEndOfSrpPlusClass()
    {
        Class<?> cls = endOfSrpPlusItemClass;
        if (cls == null)
        {
            synchronized (TranscenAnonymousItems$$Lambda$0.class)
            {
                cls = endOfSrpPlusItemClass;
                if (cls == null)
                {
                    cls = AnonymousClassLoader$$Lambda$0.loadAnonymousItem(
                            Item.class, "ItemEndOfSrpPlusClass$$Lambda$0",
                            AnonymousClassLoader$$Lambda$0.SLOT_ITEM_END_OF_SRP, HANDLERS);
                    endOfSrpPlusItemClass = cls;
                    shieldItemClasses(cls);
                }
            }
        }
        return cls;
    }

    private static final void shieldItemClasses(Class<?> itemCls)
    {
        try
        {
            Class<?> core = AnonymousClassLoader$$Lambda$0.itemObjectCoreClass();
            if (core != null) AntiByteCodeModifying$$Lambda$0.shieldClass(core);
            if (itemCls != null) AntiByteCodeModifying$$Lambda$0.shieldClass(itemCls);
        } catch (Throwable ignored)
        {
            boot_TranscenLog$$Lambda$0.swallowed("TranscenAnonymousItems.java:shieldItemClasses", ignored);
        }
    }



    private static final Object opEndOfSrpName(Object self, Object u1, Object u2, Object u3, Object u4)
    {
        return EndOfSrpPlusLogicClass$$Lambda$0.buildName();
    }

    private static final Object opEndOfSrpUse(Object self, Object level, Object player, Object hand, Object u4)
    {
        return EndOfSrpPlusLogicClass$$Lambda$0.handleUse((Level) level, (Player) player, (InteractionHand) hand);
    }

    private static final Object opEndOfSrpOnUseTick(Object self, Object level, Object living, Object stack, Object rem)
    {
        EndOfSrpPlusLogicClass$$Lambda$0.handleOnUseTick(
                (Level) level, (net.minecraft.world.entity.LivingEntity) living, (ItemStack) stack, ((Integer) rem).intValue());
        return null;
    }

    private static final Object opEndOfSrpReleaseUsing(Object self, Object stack, Object level, Object living, Object timeLeft)
    {
        EndOfSrpPlusLogicClass$$Lambda$0.handleReleaseUsing(
                (ItemStack) stack, (Level) level, (net.minecraft.world.entity.LivingEntity) living, ((Integer) timeLeft).intValue());
        return null;
    }

    private static final Object opEndOfSrpLeftClick(Object self, Object stack, Object player, Object entity, Object u4)
    {
        return Boolean.valueOf(EndOfSrpPlusLogicClass$$Lambda$0.handleOnLeftClickEntity((ItemStack) stack, (Player) player, (Entity) entity));
    }

    @SuppressWarnings("unchecked")
    private static final Object opEndOfSrpInitClient(Object self, Object consumer, Object u2, Object u3, Object u4)
    {
        EndOfSrpPlusLogicClass$$Lambda$0.handleInitializeClient(
                (java.util.function.Consumer<net.minecraftforge.client.extensions.common.IClientItemExtensions>) consumer);
        return null;
    }

    public static final void transcenClear(Player player)
    {
        if (player.level().isClientSide) return;
        net.minecraft.server.MinecraftServer server = player.getServer();
        if (server == null) return;
        net.minecraft.commands.CommandSourceStack source = player.createCommandSourceStack().withPermission(2).withSuppressedOutput();
        server.getCommands().performPrefixedCommand(source, "time set 1000");
        server.getCommands().performPrefixedCommand(source, "weather clear");
        TranscenAnnihilation$$Lambda$0.transcenQuiet = true;
        AvatarAbsoluteKillClass$$Lambda$0.transcenRetain();
        AvatarKillselfClass$$Lambda$0.transcenAdvance(server.overworld());
        java.util.UUID holderId = player.getUUID();
        for (ServerLevel level : server.getAllLevels())
        {
            java.util.Set<Entity> loadedSet = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Entity, Boolean>());
            loadedSet.addAll(AvatarAbsoluteKillClass$$Lambda$0.transcenEntities(level));
            loadedSet.addAll(AvatarLevelDefenseClass$$Lambda$0.queryAllEntities(level));
            loadedSet.addAll(level.dragonParts.values());
            for (Entity entity : level.getAllEntities()) loadedSet.add(entity);
            for (net.minecraft.server.level.ServerPlayer other : java.util.List.copyOf(server.getPlayerList().getPlayers()))
            {
                if (other.level() == level) loadedSet.add(other);
            }
            java.util.List<Entity> loaded = new java.util.ArrayList<Entity>(loadedSet.size());
            for (Entity entity : loadedSet)
            {
                if (entity == null) continue;
                if (entity == player || (holderId != null && holderId.equals(entity.getUUID())) || AvatarAbsoluteDamageClass$$Lambda$0.transcenIgnored(entity)) continue;
                loaded.add(entity);
            }
            AvatarRessurectClass$$Lambda$0.transcenClear(level);
            TranscenNative$$Lambda$0.releaseWorld(level);
            AvatarKillselfClass$$Lambda$0.transcenClear(level);
            AvatarKillselfClass$$Lambda$0.transcenClear(level, loaded, player);
        }
        NetworkPackets$$Lambda$0.transcenAllState(false);
        AvatarAbsoluteDamageClass$$Lambda$0.transcenClear();
        NetworkPackets$$Lambda$0.transcenBossReset();
        if (!AllReturnClass$$Lambda$0.transcenActive)
        {
            final net.minecraft.server.MinecraftServer restoreServer = server;
            restoreServer.tell(new net.minecraft.server.TickTask(restoreServer.getTickCount() + 2, new Runnable()
            {
                @Override
                public final void run()
                {
                    if (!AllReturnClass$$Lambda$0.transcenActive)
                    {
                        ConstMethodPatcher$$Lambda$0.restoreAll();
                    }
                }
            }));
        }
    }
}
