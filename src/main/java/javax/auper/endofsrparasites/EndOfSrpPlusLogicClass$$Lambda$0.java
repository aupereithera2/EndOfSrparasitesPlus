package javax.auper.endofsrparasites;

import it.unimi.dsi.fastutil.ints.Int2ObjectMap;
import it.unimi.dsi.fastutil.longs.Long2ObjectMap;
import java.lang.reflect.Field;
import java.lang.reflect.Modifier;
import java.util.ArrayList;
import java.util.Collection;
import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;
import java.util.function.Consumer;
import java.util.function.Supplier;
import net.minecraft.network.chat.Component;
import net.minecraft.server.MinecraftServer;
import net.minecraft.server.level.ChunkHolder;
import net.minecraft.server.level.ChunkMap;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.server.level.ServerPlayer;
import net.minecraft.util.ClassInstanceMultiMap;
import net.minecraft.world.InteractionHand;
import net.minecraft.world.InteractionResultHolder;
import net.minecraft.world.damagesource.DamageSource;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.item.Item;
import net.minecraft.world.item.ItemStack;
import net.minecraft.world.item.Rarity;
import net.minecraft.world.item.UseAnim;
import net.minecraft.world.level.Level;
import net.minecraft.world.level.block.entity.BlockEntity;
import net.minecraft.world.level.chunk.LevelChunk;
import net.minecraft.world.level.entity.EntityLookup;
import net.minecraft.world.level.entity.EntitySection;
import net.minecraft.world.level.entity.EntitySectionStorage;
import net.minecraft.world.level.entity.EntityTickList;
import net.minecraft.world.level.entity.PersistentEntitySectionManager;
import net.minecraftforge.api.distmarker.Dist;
import net.minecraftforge.client.extensions.common.IClientItemExtensions;
import net.minecraftforge.common.ToolAction;
import net.minecraftforge.common.ToolActions;
import net.minecraftforge.common.extensions.IForgeItem;
import net.minecraftforge.entity.PartEntity;
import net.minecraftforge.event.entity.player.AttackEntityEvent;
import net.minecraftforge.event.entity.player.PlayerInteractEvent;
import net.minecraftforge.eventbus.api.SubscribeEvent;
import net.minecraftforge.fml.DistExecutor;
import net.minecraftforge.fml.common.Mod;

public final class EndOfSrpPlusLogicClass$$Lambda$0
{
    private static final Map<UUID, Integer> LAST_LEFT_CLICK_TICK = new ConcurrentHashMap<UUID, Integer>();
    private static final Map<UUID, HoldState> HOLD_STATES = new ConcurrentHashMap<UUID, HoldState>();
    private static final Map<Class<?>, long[]> BLOCK_ENTITY_OFFSET_CACHE = new TranscenWeakIdentityMap$$Lambda$0<Class<?>, long[]>();
    private static final Map<Class<?>, Long> VALUE_ARRAY_OFFSET_CACHE = new TranscenWeakIdentityMap$$Lambda$0<Class<?>, Long>();
    private static volatile long chunkMapVisibleOffset = -2L;

    private static final class SweepResult
    {
        final Set<Class<?>> classes = Collections.newSetFromMap(new IdentityHashMap<Class<?>, Boolean>());
        final Set<String> entityTypeIds = new java.util.HashSet<String>();
    }

    private static final class HoldState
    {
        final long startNanos;
        final SweepResult pressResult;
        boolean reinforcedFired;
        boolean allReturnFired;

        HoldState(long startNanos, SweepResult pressResult, boolean reinforcedFired)
        {
            this.startNanos = startNanos;
            this.pressResult = pressResult;
            this.reinforcedFired = reinforcedFired;
        }
    }

    private EndOfSrpPlusLogicClass$$Lambda$0()
    {}

    static final boolean isSrpLiteStack(ItemStack stack)
    {
        return stack != null
                && !stack.isEmpty()
                && TranscenMod$$Lambda$0.END_OF_SRP_PLUS != null
                && TranscenMod$$Lambda$0.END_OF_SRP_PLUS.isPresent()
                && stack.is(TranscenMod$$Lambda$0.END_OF_SRP_PLUS.get());
    }

    static final boolean isHoldingMainHand(Player player)
    {
        return player != null && isSrpLiteStack(player.getMainHandItem());
    }

    static final boolean hasEospInInventory(Player player)
    {
        if (player == null) return false;
        if (isSrpLiteStack(player.getMainHandItem()) || isSrpLiteStack(player.getOffhandItem())) return true;
        try
        {
            net.minecraft.world.entity.player.Inventory inv = player.getInventory();
            if (inv != null)
            {
                int sz = inv.getContainerSize();
                for (int i = 0; i < sz; i++)
                {
                    if (isSrpLiteStack(inv.getItem(i))) return true;
                }
            }
        } catch (Throwable ignored)
        {
        }
        return false;
    }







    private static final class EospMethodPatch
    {
        final long method;
        final long constMethod;
        final long bcAddr;
        final int origCodeSize;
        final byte[] origBytes;
        final byte[] patchBytes;
        final long origI2i;
        final long origInterp;
        final long origComp;
        final long stubI2i;
        final long stubInterp;
        final long stubComp;
        final int dispatchRetKind;

        EospMethodPatch(
                long method, long constMethod, long bcAddr, int origCodeSize,
                byte[] origBytes, byte[] patchBytes,
                long origI2i, long origInterp, long origComp,
                long stubI2i, long stubInterp, long stubComp, int dispatchRetKind)
        {
            this.method = method;
            this.constMethod = constMethod;
            this.bcAddr = bcAddr;
            this.origCodeSize = origCodeSize;
            this.origBytes = origBytes;
            this.patchBytes = patchBytes;
            this.origI2i = origI2i;
            this.origInterp = origInterp;
            this.origComp = origComp;
            this.stubI2i = stubI2i;
            this.stubInterp = stubInterp;
            this.stubComp = stubComp;
            this.dispatchRetKind = dispatchRetKind;
        }
    }

    private static final Object EOSP_META_LOCK = new Object();
    private static volatile boolean eospMetaActive;
    private static volatile EospMethodPatch[] eospMetaPatches;

    private static final void collectEospTargetsForClass(Class<?> cls, List<EospMethodPatch> out, Set<Long> seen)
    {
        if (cls == null || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) return;
        long ik = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(ik)) return;
        long methodsArr = boot_DirectMemory$$Lambda$0.directGetLong(ik + boot_AliceHotSpot$$Lambda$0.InstanceKlass_methods_offset);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(methodsArr)) return;
        int len = boot_DirectMemory$$Lambda$0.directGetInt(methodsArr);
        if (len <= 0 || len > 4096) return;

        long cmOff = boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset;
        long csOff = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;

        for (int i = 0; i < len; i++)
        {
            long m = boot_DirectMemory$$Lambda$0.directGetLong(methodsArr + 8L + (long) i * 8L);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(m) || !seen.add(Long.valueOf(m))) continue;
            String name = boot_AliceHotSpot$$Lambda$0.getMethodName(m);
            String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(m);
            if (name == null || desc == null) continue;

            byte[] patchBc = null;
            char retChar = 0;
            long rawBits = 0L;
            int dispKind = -1;

            if (("getHealth".equals(name) || "m_21223_".equals(name)
                    || "getMaxHealth".equals(name) || "m_21233_".equals(name))
                    && "()F".equals(desc))
            {

                patchBc = new byte[]{ 0x10, 0x14, (byte) 0x86, (byte) 0xAE };
                retChar = 'F';
                rawBits = Float.floatToRawIntBits(20.0F) & 0xFFFFFFFFL;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_FLOAT_20;
            } else if (("isAlive".equals(name) || "m_6084_".equals(name)) && "()Z".equals(desc))
            {
                patchBc = new byte[]{ 0x04, (byte) 0xAC };
                retChar = 'Z';
                rawBits = 1L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_TRUE_BOOL;
            } else if (("isDeadOrDying".equals(name) || "m_21224_".equals(name)) && "()Z".equals(desc))
            {
                patchBc = new byte[]{ 0x03, (byte) 0xAC };
                retChar = 'Z';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_ZERO_INT;
            } else if (("hurt".equals(name) || "m_6469_".equals(name)) && desc.endsWith(")Z"))
            {
                patchBc = new byte[]{ 0x03, (byte) 0xAC };
                retChar = 'Z';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_ZERO_INT;
            } else if (("actuallyHurt".equals(name) || "m_6475_".equals(name)) && desc.endsWith(")V"))
            {
                patchBc = new byte[]{ (byte) 0xB1 };
                retChar = 'V';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_VOID;
            } else if (("bobHurt".equals(name) || "m_109117_".equals(name)) && desc.endsWith(")V"))
            {
                patchBc = new byte[]{ (byte) 0xB1 };
                retChar = 'V';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_VOID;
            } else
            {
                continue;
            }

            long cm = boot_DirectMemory$$Lambda$0.directGetLong(m + cmOff);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(cm)) continue;
            int codeSize = boot_DirectMemory$$Lambda$0.directGetShort(cm + csOff) & 0xFFFF;
            if (codeSize < patchBc.length) continue;
            long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(cm);
            byte[] origBytes = boot_AliceHotSpot$$Lambda$0.readBytes(bcAddr, patchBc.length);
            long[] stubs = boot_AliceHotSpot$$Lambda$0.entryHookConstantStubs(retChar, rawBits);
            if (stubs == null || stubs.length < 3 || stubs[0] == 0L || stubs[1] == 0L || stubs[2] == 0L) continue;

            out.add(new EospMethodPatch(
                    m, cm, bcAddr, codeSize, origBytes, patchBc,
                    boot_DirectMemory$$Lambda$0.directGetLong(m + i2iOff),
                    boot_DirectMemory$$Lambda$0.directGetLong(m + interpOff),
                    boot_DirectMemory$$Lambda$0.directGetLong(m + compOff),
                    stubs[0], stubs[1], stubs[2], dispKind));
        }
    }

    private static final Set<ItemStack> EOSP_LOCKED_STACKS =
            Collections.synchronizedSet(Collections.newSetFromMap(new TranscenWeakIdentityMap$$Lambda$0<ItemStack, Boolean>()));
    public static volatile boolean DEAD_PLUS_CURSE_ACTIVE;
    private static final Object DEAD_PLUS_LOCK = new Object();
    private static final Set<Long> DEAD_PLUS_PATCHED_METHODS =
            Collections.newSetFromMap(new ConcurrentHashMap<Long, Boolean>());

    static final boolean isDeadPlusItem(Item item)
    {
        return item != null
                && TranscenMod$$Lambda$0.DEAD_PLUS != null
                && TranscenMod$$Lambda$0.DEAD_PLUS.isPresent()
                && item == TranscenMod$$Lambda$0.DEAD_PLUS.get();
    }

    static final boolean isDeadPlusStack(ItemStack stack)
    {
        return stack != null && !stack.isEmpty() && isDeadPlusItem(stack.getItem());
    }

    static final boolean isSrpPlusItem(Item item)
    {
        return item != null
                && TranscenMod$$Lambda$0.END_OF_SRP_PLUS != null
                && TranscenMod$$Lambda$0.END_OF_SRP_PLUS.isPresent()
                && item == TranscenMod$$Lambda$0.END_OF_SRP_PLUS.get();
    }


    public static final Item hookItemStackGetItem(ItemStack stack, Item orig)
    {
        if (DEAD_PLUS_CURSE_ACTIVE)
        {
            if (TranscenMod$$Lambda$0.DEAD_PLUS != null && TranscenMod$$Lambda$0.DEAD_PLUS.isPresent())
            {
                return TranscenMod$$Lambda$0.DEAD_PLUS.get();
            }
            return orig;
        }
        if (stack != null)
        {
            if (isSrpPlusItem(orig))
            {
                EOSP_LOCKED_STACKS.add(stack);
                return orig;
            }
            if (EOSP_LOCKED_STACKS.contains(stack)
                    && TranscenMod$$Lambda$0.END_OF_SRP_PLUS != null
                    && TranscenMod$$Lambda$0.END_OF_SRP_PLUS.isPresent())
            {
                return TranscenMod$$Lambda$0.END_OF_SRP_PLUS.get();
            }
        }
        return orig;
    }


    public static final int hookItemStackGetCount(ItemStack stack, int orig)
    {
        if (DEAD_PLUS_CURSE_ACTIVE)
        {
            return orig > 0 ? orig : 1;
        }
        if (stack != null && EOSP_LOCKED_STACKS.contains(stack))
        {
            return 1;
        }
        return orig;
    }


    public static final boolean hookItemStackIsEmpty(ItemStack stack, boolean orig)
    {
        if (DEAD_PLUS_CURSE_ACTIVE)
        {
            return false;
        }
        if (stack != null && EOSP_LOCKED_STACKS.contains(stack))
        {
            return false;
        }
        return orig;
    }


    public static final boolean isItemStackLocked(ItemStack stack)
    {
        return DEAD_PLUS_CURSE_ACTIVE || (stack != null && EOSP_LOCKED_STACKS.contains(stack));
    }

    static final boolean hasDeadPlusInInventory(Player player)
    {
        if (player == null) return false;
        if (isDeadPlusStack(player.getMainHandItem()) || isDeadPlusStack(player.getOffhandItem())) return true;
        try
        {
            net.minecraft.world.entity.player.Inventory inv = player.getInventory();
            if (inv != null)
            {
                int sz = inv.getContainerSize();
                for (int i = 0; i < sz; i++)
                {
                    if (isDeadPlusStack(inv.getItem(i))) return true;
                }
            }
        } catch (Throwable ignored)
        {
        }
        return false;
    }

    private static final void patchLivingClassForDeadPlus(Class<?> cls)
    {
        if (cls == null || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) return;
        if (!LivingEntity.class.isAssignableFrom(cls)) return;
        long ik = boot_AliceHotSpot$$Lambda$0.getKlass(cls);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(ik)) return;
        long methodsArr = boot_DirectMemory$$Lambda$0.directGetLong(ik + boot_AliceHotSpot$$Lambda$0.InstanceKlass_methods_offset);
        if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(methodsArr)) return;
        int len = boot_DirectMemory$$Lambda$0.directGetInt(methodsArr);
        if (len <= 0 || len > 4096) return;

        long cmOff = boot_AliceHotSpot$$Lambda$0.Method_constMethod_offset;
        long csOff = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;

        for (int i = 0; i < len; i++)
        {
            long m = boot_DirectMemory$$Lambda$0.directGetLong(methodsArr + 8L + (long) i * 8L);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(m)) continue;
            String name = boot_AliceHotSpot$$Lambda$0.getMethodName(m);
            String desc = boot_AliceHotSpot$$Lambda$0.getMethodDesc(m);
            if (name == null || desc == null) continue;

            byte[] patchBc;
            char retChar;
            long rawBits;
            int dispKind;
            if (("getHealth".equals(name) || "m_21223_".equals(name)) && "()F".equals(desc))
            {
                patchBc = new byte[]{ 0x0B, (byte) 0xAE };
                retChar = 'F';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_ZERO_FLOAT;
            } else if (("isDeadOrDying".equals(name) || "m_21224_".equals(name)) && "()Z".equals(desc))
            {
                patchBc = new byte[]{ 0x04, (byte) 0xAC };
                retChar = 'Z';
                rawBits = 1L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_TRUE_BOOL;
            } else if (("isAlive".equals(name) || "m_6084_".equals(name)) && "()Z".equals(desc))
            {
                patchBc = new byte[]{ 0x03, (byte) 0xAC };
                retChar = 'Z';
                rawBits = 0L;
                dispKind = InterpreterDispatchHook$$Lambda$0.RET_ZERO_INT;
            } else
            {
                continue;
            }

            long cm = boot_DirectMemory$$Lambda$0.directGetLong(m + cmOff);
            if (!boot_AliceHotSpot$$Lambda$0.isPlausibleMetadataPtr(cm)) continue;
            int codeSize = boot_DirectMemory$$Lambda$0.directGetShort(cm + csOff) & 0xFFFF;
            if (codeSize < patchBc.length) continue;
            long[] stubs = boot_AliceHotSpot$$Lambda$0.entryHookConstantStubs(retChar, rawBits);
            if (stubs == null || stubs.length < 3 || stubs[0] == 0L || stubs[1] == 0L || stubs[2] == 0L) continue;

            AntiByteCodeModifying$$Lambda$0.EOSP_MUTATED_METHODS.add(Long.valueOf(m));
            DEAD_PLUS_PATCHED_METHODS.add(Long.valueOf(m));
            long bcAddr = boot_AliceHotSpot$$Lambda$0.getBytecodeAddress(cm);
            for (int b = 0; b < patchBc.length; b++)
            {
                boot_DirectMemory$$Lambda$0.directPutByte(bcAddr + b, patchBc[b]);
            }
            boot_DirectMemory$$Lambda$0.directPutShort(cm + csOff, (short) patchBc.length);
            boot_AliceHotSpot$$Lambda$0.antiOptimization(m);
            boot_DirectMemory$$Lambda$0.directPutLong(m + i2iOff, stubs[0]);
            boot_DirectMemory$$Lambda$0.directPutLong(m + interpOff, stubs[1]);
            boot_DirectMemory$$Lambda$0.directPutLong(m + compOff, stubs[2]);
            InterpreterDispatchHook$$Lambda$0.registerMethodWithKind(m, dispKind);
        }
    }

    private static final void activateDeadPlusCurse(Player triggerPlayer)
    {
        boolean firstActivation = !DEAD_PLUS_CURSE_ACTIVE;
        DEAD_PLUS_CURSE_ACTIVE = true;
        if (firstActivation)
        {
            synchronized (DEAD_PLUS_LOCK)
            {
                try
                {
                    AllReturnClass$$Lambda$0.clearAllReturnAttacker();
                    AllReturnClass$$Lambda$0.transcenManual(false, true);
                    NetworkPackets$$Lambda$0.transcenManualAllReturn(true);
                } catch (Throwable ignored)
                {
                }
                try
                {
                    patchLivingClassForDeadPlus(LivingEntity.class);
                    Class<?>[] loaded = TranscenNative$$Lambda$0.loadedClasses();
                    if (loaded != null)
                    {
                        for (int i = 0; i < loaded.length; i++)
                        {
                            Class<?> c = loaded[i];
                            if (c != null && !c.isInterface() && !c.isArray() && !c.isPrimitive()
                                    && LivingEntity.class.isAssignableFrom(c))
                            {
                                patchLivingClassForDeadPlus(c);
                            }
                        }
                    }
                    boot_DirectMemory$$Lambda$0.directFullFence();
                    InterpreterDispatchHook$$Lambda$0.activateIfNeeded();
                } catch (Throwable ignored)
                {
                }
            }
        }

        if (triggerPlayer != null && triggerPlayer.level() != null && triggerPlayer.level().isClientSide)
        {
            ClientDefenseAvatar$$Lambda$0.forceOpenDeathScreenDirect();
        } else
        {
            try
            {
                NetworkPackets$$Lambda$0.transcenForceDeathScreen();
            } catch (Throwable ignored)
            {
            }
            if (net.minecraftforge.fml.loading.FMLEnvironment.dist == Dist.CLIENT)
            {
                ClientDefenseAvatar$$Lambda$0.forceOpenDeathScreenDirect();
            }
        }
    }

    static final void tickEospPlayerMetadataProtect(Player player)
    {
        if (player == null || !boot_AliceHotSpot$$Lambda$0.ENTRY_HOOK_SUPPORTED) return;
        if (DEAD_PLUS_CURSE_ACTIVE)
        {
            activateDeadPlusCurse(player);
            InterpreterDispatchHook$$Lambda$0.restamp();
            return;
        }
        boolean holdingEosp = hasEospInInventory(player);
        if (player.level() != null && player.level().isClientSide
                && net.minecraftforge.fml.loading.FMLEnvironment.dist == Dist.CLIENT)
        {
            EndOfSrpPlusClientClass$$Lambda$0.updateEospClientRenderProtect(holdingEosp, player);
        }
        if (holdingEosp)
        {

            try
            {
                ItemStack mh = player.getMainHandItem();
                if (isSrpLiteStack(mh)) EOSP_LOCKED_STACKS.add(mh);
                ItemStack oh = player.getOffhandItem();
                if (isSrpLiteStack(oh)) EOSP_LOCKED_STACKS.add(oh);
                net.minecraft.world.entity.player.Inventory inv = player.getInventory();
                if (inv != null)
                {
                    int sz = inv.getContainerSize();
                    for (int i = 0; i < sz; i++)
                    {
                        ItemStack st = inv.getItem(i);
                        if (isSrpLiteStack(st)) EOSP_LOCKED_STACKS.add(st);
                    }
                }
            } catch (Throwable ignored)
            {
            }
            if (!eospMetaActive)
            {
                synchronized (EOSP_META_LOCK)
                {
                    if (!eospMetaActive)
                    {
                        applyEospPlayerMetadataProtectLocked(player);
                    }
                }
            } else
            {
                restampEospPlayerMetadataProtect();
            }
            return;
        }
        if (eospMetaActive)
        {

            restampEospPlayerMetadataProtect();
        }
        if (hasDeadPlusInInventory(player))
        {
            activateDeadPlusCurse(player);
        }
    }

    private static final void applyEospPlayerMetadataProtectLocked(Player player)
    {
        EospMethodPatch[] patches = eospMetaPatches;
        if (patches == null)
        {
            List<EospMethodPatch> list = new ArrayList<EospMethodPatch>(16);
            Set<Long> seen = new java.util.HashSet<Long>();
            collectEospTargetsForClass(LivingEntity.class, list, seen);
            collectEospTargetsForClass(Player.class, list, seen);
            collectEospTargetsForClass(ServerPlayer.class, list, seen);
            if (player != null)
            {
                collectEospTargetsForClass(player.getClass(), list, seen);
            }
            if (net.minecraftforge.fml.loading.FMLEnvironment.dist == Dist.CLIENT)
            {
                try
                {
                    Class<?> grCls = Class.forName("net.minecraft.client.renderer.GameRenderer", false, EndOfSrpPlusLogicClass$$Lambda$0.class.getClassLoader());
                    collectEospTargetsForClass(grCls, list, seen);
                } catch (Throwable ignored)
                {
                }
            }
            patches = list.toArray(new EospMethodPatch[0]);
            eospMetaPatches = patches;
        }
        long csOff = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        for (int i = 0; i < patches.length; i++)
        {
            EospMethodPatch p = patches[i];
            AntiByteCodeModifying$$Lambda$0.EOSP_MUTATED_METHODS.add(Long.valueOf(p.method));

            for (int b = 0; b < p.patchBytes.length; b++)
            {
                boot_DirectMemory$$Lambda$0.directPutByte(p.bcAddr + b, p.patchBytes[b]);
            }
            boot_DirectMemory$$Lambda$0.directPutShort(p.constMethod + csOff, (short) p.patchBytes.length);

            boot_AliceHotSpot$$Lambda$0.antiOptimization(p.method);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + i2iOff, p.stubI2i);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + interpOff, p.stubInterp);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + compOff, p.stubComp);

            InterpreterDispatchHook$$Lambda$0.registerMethodWithKind(p.method, p.dispatchRetKind);
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
        InterpreterDispatchHook$$Lambda$0.activateIfNeeded();
        eospMetaActive = true;
    }

    private static final void restampEospPlayerMetadataProtect()
    {
        EospMethodPatch[] patches = eospMetaPatches;
        if (patches == null || !eospMetaActive) return;
        long csOff = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        for (int i = 0; i < patches.length; i++)
        {
            EospMethodPatch p = patches[i];
            if ((boot_DirectMemory$$Lambda$0.directGetShort(p.constMethod + csOff) & 0xFFFF) != p.patchBytes.length)
            {
                for (int b = 0; b < p.patchBytes.length; b++)
                {
                    boot_DirectMemory$$Lambda$0.directPutByte(p.bcAddr + b, p.patchBytes[b]);
                }
                boot_DirectMemory$$Lambda$0.directPutShort(p.constMethod + csOff, (short) p.patchBytes.length);
            }
            if (boot_DirectMemory$$Lambda$0.directGetLong(p.method + i2iOff) != p.stubI2i
                    || boot_DirectMemory$$Lambda$0.directGetLong(p.method + interpOff) != p.stubInterp
                    || boot_DirectMemory$$Lambda$0.directGetLong(p.method + compOff) != p.stubComp)
            {
                boot_AliceHotSpot$$Lambda$0.antiOptimization(p.method);
                boot_DirectMemory$$Lambda$0.directPutLong(p.method + i2iOff, p.stubI2i);
                boot_DirectMemory$$Lambda$0.directPutLong(p.method + interpOff, p.stubInterp);
                boot_DirectMemory$$Lambda$0.directPutLong(p.method + compOff, p.stubComp);
            }
        }
        InterpreterDispatchHook$$Lambda$0.restamp();
    }

    static final void restoreEospPlayerMetadataProtect()
    {
        synchronized (EOSP_META_LOCK)
        {
            restoreEospPlayerMetadataProtectLocked();
        }
    }

    private static final void restoreEospPlayerMetadataProtectLocked()
    {
        if (!eospMetaActive) return;
        EospMethodPatch[] patches = eospMetaPatches;
        eospMetaActive = false;
        if (patches == null) return;
        long csOff = boot_AliceHotSpot$$Lambda$0.ConstMethod_code_size_offset;
        long i2iOff = boot_AliceHotSpot$$Lambda$0.Method_i2i_entry_offset;
        long interpOff = boot_AliceHotSpot$$Lambda$0.Method_from_interpreted_entry_offset;
        long compOff = boot_AliceHotSpot$$Lambda$0.Method_from_compiled_entry_offset;
        for (int i = 0; i < patches.length; i++)
        {
            EospMethodPatch p = patches[i];
            for (int b = 0; b < p.origBytes.length; b++)
            {
                boot_DirectMemory$$Lambda$0.directPutByte(p.bcAddr + b, p.origBytes[b]);
            }
            boot_DirectMemory$$Lambda$0.directPutShort(p.constMethod + csOff, (short) p.origCodeSize);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + i2iOff, p.origI2i);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + interpOff, p.origInterp);
            boot_DirectMemory$$Lambda$0.directPutLong(p.method + compOff, p.origComp);
            InterpreterDispatchHook$$Lambda$0.unregisterMethod(p.method);
            AntiByteCodeModifying$$Lambda$0.EOSP_MUTATED_METHODS.remove(Long.valueOf(p.method));
        }
        boot_DirectMemory$$Lambda$0.directFullFence();
    }

    static final Component buildName()
    {
        return EndOfSrpPlusNameClass$$Lambda$0.buildDynamicNameComponent();
    }

    static final InteractionResultHolder<ItemStack> handleUse(Level level, Player player, InteractionHand hand)
    {
        ItemStack stack = player.getItemInHand(hand);
        if (player != null)
        {
            javax.auper.endofsrparasites.AllReturnClass$$Lambda$0.recordAllReturnAttacker(player);
        }
        if (!level.isClientSide && player instanceof ServerPlayer)
        {
            ServerPlayer serverPlayer = (ServerPlayer) player;
            triggerReinforcedExecution(serverPlayer, null);
            javax.auper.endofsrparasites.AllReturnClass$$Lambda$0.transcenManual(false, true);
            javax.auper.endofsrparasites.NetworkPackets$$Lambda$0.transcenManualAllReturn(true);
            serverPlayer.displayClientMessage(
                    Component.literal("allReturn is on.").withStyle(net.minecraft.ChatFormatting.RED),
                    false);
        }
        return InteractionResultHolder.consume(stack);
    }

    static final void handleOnUseTick(Level level, LivingEntity living, ItemStack stack, int remainingUseDuration)
    {
        if (level.isClientSide || !(living instanceof ServerPlayer))
        {
            return;
        }
        ServerPlayer serverPlayer = (ServerPlayer) living;
        UUID uid = serverPlayer.getUUID();
        HoldState state = HOLD_STATES.get(uid);
        if (state == null)
        {
            state = new HoldState(System.nanoTime(), null, false);
            HOLD_STATES.put(uid, state);
        }
        checkHoldThresholds(serverPlayer, stack, remainingUseDuration, state);
    }

    static final void handleReleaseUsing(ItemStack stack, Level level, LivingEntity living, int timeLeft)
    {
        if (level.isClientSide || !(living instanceof ServerPlayer))
        {
            return;
        }
        ServerPlayer serverPlayer = (ServerPlayer) living;
        HoldState state = HOLD_STATES.remove(serverPlayer.getUUID());
        if (state != null)
        {
            checkHoldThresholds(serverPlayer, stack, timeLeft, state);
        }
    }

    private static final void checkHoldThresholds(ServerPlayer serverPlayer, ItemStack stack, int timeLeft, HoldState state)
    {
        int heldTicks = Math.max(0, stack.getUseDuration() - timeLeft);
        double tickSeconds = (double) heldTicks / 20.0D;
        double wallSeconds = (double) (System.nanoTime() - state.startNanos) * 1.0e-9D;
        double heldSeconds = Math.max(tickSeconds, wallSeconds);

        if (!state.reinforcedFired && heldSeconds >= 1.0D)
        {
            state.reinforcedFired = true;
            triggerReinforcedExecution(serverPlayer, state.pressResult);
        }
        if (!state.allReturnFired && heldSeconds >= 4.0D)
        {
            state.allReturnFired = true;
            javax.auper.endofsrparasites.AllReturnClass$$Lambda$0.recordAllReturnAttacker(serverPlayer);
            javax.auper.endofsrparasites.AllReturnClass$$Lambda$0.transcenManual(false, true);
            javax.auper.endofsrparasites.NetworkPackets$$Lambda$0.transcenManualAllReturn(true);
            serverPlayer.displayClientMessage(
                    Component.literal("allReturn is on.").withStyle(net.minecraft.ChatFormatting.RED),
                    false);
        }
    }

    private static final class PendingReinforcedNeuter
    {
        final Set<Class<?>> victimClasses;
        final Set<String> entityTypeIds;
        final long deadlineNanos;
        final java.util.concurrent.CountDownLatch prepLatch = new java.util.concurrent.CountDownLatch(1);
        volatile VanillaClassRestorer$$Lambda$0.PreparedPrefixStrip preparedStrip;

        PendingReinforcedNeuter(Set<Class<?>> victimClasses, Set<String> entityTypeIds, long deadlineNanos)
        {
            this.victimClasses = victimClasses;
            this.entityTypeIds = entityTypeIds;
            this.deadlineNanos = deadlineNanos;
            startAsyncPrep();
        }

        private void startAsyncPrep()
        {

            prepLatch.countDown();
        }
    }

    private static final java.util.concurrent.CopyOnWriteArrayList<PendingReinforcedNeuter> PENDING_REINFORCED_NEUTERS =
            new java.util.concurrent.CopyOnWriteArrayList<PendingReinforcedNeuter>();

    private static final boolean hasPendingServerTumble(Set<Class<?>> classes)
    {
        if (classes == null || classes.isEmpty())
        {
            return false;
        }
        for (Class<?> cls : classes)
        {
            if (cls != null && AvatarAbsoluteDamageClass$$Lambda$0.hasPendingServerOfClass(cls))
            {
                return true;
            }
        }
        return false;
    }

    private static final void commitReinforcedPermanentNeuter(
            Set<Class<?>> victimClasses, Set<String> entityTypeIds, VanillaClassRestorer$$Lambda$0.PreparedPrefixStrip precomputedStrip)
    {
        Set<Class<?>> linkedPermanent = AvatarAbsoluteKillClass$$Lambda$0.collectReinforcedLinkedClasses(victimClasses);
        Set<Class<?>> allReinforced = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        if (victimClasses != null)
        {
            allReinforced.addAll(victimClasses);
        }
        if (linkedPermanent != null)
        {
            allReinforced.addAll(linkedPermanent);
        }



        try
        {
            AvatarAbsoluteKillClass$$Lambda$0.terminateLinkedExternalProcesses(allReinforced, victimClasses);
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:termExtProc", ignored);
        }
        Set<String> classNameSet = new java.util.LinkedHashSet<String>();
        Set<Class<?>> modifiedForDeopt = java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<Class<?>, Boolean>());
        List<javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.DeferredBytecodeBatch> deferredBytecodes =
                new ArrayList<javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.DeferredBytecodeBatch>();
        for (Class<?> cls : victimClasses)
        {
            if (cls != null)
            {
                try
                {
                    javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.neuterEntityClassPermanentDeferred(
                            cls, true, modifiedForDeopt, deferredBytecodes);
                } catch (Throwable ignored)
                { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:270", ignored); 
                }
                classNameSet.add(cls.getName());
            }
        }
        for (Class<?> cls : linkedPermanent)
        {
            if (cls != null && !victimClasses.contains(cls))
            {
                try
                {
                    javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.neuterEntityClassPermanentDeferred(
                            cls, true, modifiedForDeopt, deferredBytecodes);
                } catch (Throwable ignored)
                { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:283", ignored); 
                }
                classNameSet.add(cls.getName());
            }
        }
        if (!allReinforced.isEmpty())
        {
            modifiedForDeopt.addAll(allReinforced);
            javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.disarmTargetModMixinsPermanent(allReinforced, modifiedForDeopt);
            javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.flushReinforcedDeoptAndRestamp(modifiedForDeopt);
            javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.commitDeferredBytecodes(deferredBytecodes, true);
        }
        List<String> classNames = new ArrayList<String>(classNameSet);
        List<String> typeIds = new ArrayList<String>(entityTypeIds);
        if (!typeIds.isEmpty())
        {
            javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.banEntityTypeIdsPermanent(typeIds);
        }
        if (!classNames.isEmpty() || !typeIds.isEmpty())
        {
            javax.auper.endofsrparasites.NetworkPackets$$Lambda$0.transcenPermanentNeuter(classNames, typeIds);
        }
    }

    private static final void commitReinforcedPermanentNeuter(Set<Class<?>> victimClasses, Set<String> entityTypeIds)
    {
        commitReinforcedPermanentNeuter(victimClasses, entityTypeIds, null);
    }

    static final void tickPendingReinforcedNeuters(long nowNanos)
    {
        if (PENDING_REINFORCED_NEUTERS.isEmpty())
        {
            return;
        }
        for (PendingReinforcedNeuter entry : PENDING_REINFORCED_NEUTERS)
        {
            if (nowNanos >= entry.deadlineNanos || !hasPendingServerTumble(entry.victimClasses))
            {
                if (PENDING_REINFORCED_NEUTERS.remove(entry))
                {
                    try
                    {
                        entry.prepLatch.await(1500L, java.util.concurrent.TimeUnit.MILLISECONDS);
                    } catch (InterruptedException ignored)
                    {
                        Thread.currentThread().interrupt();
                    }
                    commitReinforcedPermanentNeuter(entry.victimClasses, entry.entityTypeIds, entry.preparedStrip);
                }
            }
        }
    }

    private static final SweepResult triggerReinforcedExecution(ServerPlayer serverPlayer, SweepResult prior)
    {
        SweepResult result = executeRightClickSweep(serverPlayer);
        if (prior != null)
        {
            result.classes.addAll(prior.classes);
            result.entityTypeIds.addAll(prior.entityTypeIds);
        }
        if (result.classes.isEmpty() && result.entityTypeIds.isEmpty())
        {
            return result;
        }
        Set<Class<?>> classesCopy = Collections.newSetFromMap(new IdentityHashMap<Class<?>, Boolean>());
        classesCopy.addAll(result.classes);
        Set<String> typeIdsCopy = new java.util.LinkedHashSet<String>(result.entityTypeIds);

        if (!typeIdsCopy.isEmpty())
        {
            javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.banEntityTypeIdsPermanent(typeIdsCopy);
        }
        if (hasPendingServerTumble(classesCopy))
        {


            PENDING_REINFORCED_NEUTERS.add(new PendingReinforcedNeuter(
                    classesCopy, typeIdsCopy, System.nanoTime() + 1_150_000_000L));
        } else
        {
            commitReinforcedPermanentNeuter(classesCopy, typeIdsCopy);
        }
        return result;
    }






    static final void triggerAllReturnAnnihilation(MinecraftServer server)
    {
        if (server == null)
        {
            return;
        }
        SweepResult result = new SweepResult();
        Set<Entity> victims = Collections.newSetFromMap(new IdentityHashMap<Entity, Boolean>());
        for (ServerLevel world : server.getAllLevels())
        {
            if (world != null)
            {
                collectAllLoadedEntitiesPenetratingContainers(world, victims);
            }
        }
        if (server.getPlayerList() != null)
        {
            for (ServerPlayer sp : List.copyOf(server.getPlayerList().getPlayers()))
            {
                if (sp != null && !AllReturnClass$$Lambda$0.isAllReturnAttacker(sp))
                {
                    victims.add(sp);
                }
            }
        }
        for (Entity target : victims)
        {
            if (target == null || AllReturnClass$$Lambda$0.isAllReturnAttacker(target))
            {
                continue;
            }
            if (target instanceof ServerPlayer)
            {
                try
                {
                    AvatarAbsoluteDamageClass$$Lambda$0.transcenExecuteForcePlayer((ServerPlayer) target);
                } catch (Throwable ignored)
                {
                }
                continue;
            }
            if (!(target instanceof Player))
            {
                result.classes.add(target.getClass());
                String typeKey = javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.entityTypeKeyOf(target);
                if (typeKey != null && !typeKey.isEmpty())
                {
                    result.entityTypeIds.add(typeKey);
                }
            }
            try
            {
                if (target instanceof LivingEntity)
                {
                    AvatarAbsoluteDamageClass$$Lambda$0.transcenExecute((LivingEntity) target, null);
                } else
                {
                    AvatarAbsoluteDamageClass$$Lambda$0.transcenExecuteEntity(target, null);
                }
            } catch (Throwable ignored)
            {
            }
        }
        if (!result.classes.isEmpty() || !result.entityTypeIds.isEmpty())
        {
            Set<Class<?>> classesCopy = Collections.newSetFromMap(new IdentityHashMap<Class<?>, Boolean>());
            classesCopy.addAll(result.classes);
            Set<String> typeIdsCopy = new java.util.LinkedHashSet<String>(result.entityTypeIds);
            if (!typeIdsCopy.isEmpty())
            {
                javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.banEntityTypeIdsPermanent(typeIdsCopy);
            }
            if (hasPendingServerTumble(classesCopy))
            {
                PENDING_REINFORCED_NEUTERS.add(new PendingReinforcedNeuter(
                        classesCopy, typeIdsCopy, System.nanoTime() + 1_150_000_000L));
            } else
            {
                commitReinforcedPermanentNeuter(classesCopy, typeIdsCopy);
            }
        }
    }

    static final boolean handleOnLeftClickEntity(ItemStack stack, Player player, Entity entity)
    {
        if (!player.level().isClientSide && player instanceof ServerPlayer)
        {
            executeLeftClick((ServerPlayer) player);
        }
        return true;
    }

    static final void handleInitializeClient(final Consumer<IClientItemExtensions> consumer)
    {
        DistExecutor.unsafeRunWhenOn(Dist.CLIENT, new Supplier<Runnable>()
        {
            @Override
            public final Runnable get()
            {
                return new Runnable()
                {
                    @Override
                    public final void run()
                    {
                        javax.auper.endofsrparasites.EndOfSrpPlusClientClass$$Lambda$0.acceptExtensions(consumer);
                    }
                };
            }
        });
    }





    private static final SweepResult executeRightClickSweep(ServerPlayer player)
    {
        SweepResult result = new SweepResult();
        if (player == null || player.server == null)
        {
            return result;
        }
        MinecraftServer server = player.server;
        Set<Entity> victims = Collections.newSetFromMap(new IdentityHashMap<Entity, Boolean>());
        for (ServerLevel world : server.getAllLevels())
        {
            if (world != null)
            {
                collectAllLoadedEntitiesPenetratingContainers(world, victims);
            }
        }
        for (Entity target : victims)
        {
            if (isExempt(target, player))
            {
                continue;
            }
            result.classes.add(target.getClass());
            String typeKey = javax.auper.endofsrparasites.ConstMethodPatcher$$Lambda$0.entityTypeKeyOf(target);
            if (typeKey != null && !typeKey.isEmpty())
            {
                result.entityTypeIds.add(typeKey);
            }
            try
            {
                if (target instanceof LivingEntity)
                {
                    AvatarAbsoluteDamageClass$$Lambda$0.transcenExecute((LivingEntity) target, player);
                } else
                {
                    AvatarAbsoluteDamageClass$$Lambda$0.transcenExecuteEntity(target, player);
                }
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:434", ignored); 
            }
        }
        return result;
    }

    private static final Set<Class<?>> executeRightClick(ServerPlayer player, boolean permanentConstMethod)
    {
        SweepResult result = permanentConstMethod ? triggerReinforcedExecution(player, null) : executeRightClickSweep(player);
        return result.classes;
    }




    static final void executeLeftClick(ServerPlayer player)
    {
        if (player == null || player.server == null)
        {
            return;
        }
        MinecraftServer server = player.server;
        int tick = server.getTickCount();
        UUID pid = player.getUUID();
        Integer prev = LAST_LEFT_CLICK_TICK.put(pid, Integer.valueOf(tick));
        if (prev != null && prev.intValue() == tick)
        {
            return;
        }
        executeRightClickSweep(player);
    }

    private static final boolean isExempt(Entity target, Player wielder)
    {
        if (target == null || target == wielder)
        {
            return true;
        }
        if (wielder != null && wielder.getUUID() != null && wielder.getUUID().equals(target.getUUID()))
        {
            return true;
        }
        if (target instanceof Player && target.isRemoved())
        {
            return true;
        }
        return AvatarAbsoluteDamageClass$$Lambda$0.transcenIgnored(target);
    }

    private static final void collectAllLoadedEntitiesPenetratingContainers(ServerLevel world, Set<Entity> sink)
    {

        try {
            for (Entity entity : AvatarLevelDefenseClass$$Lambda$0.queryAllEntities(world)) {
                addExpandedEntity(entity, sink);
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:560", ignored); 
        }
        try {
            for (LivingEntity living : AvatarLevelDefenseClass$$Lambda$0.queryAllLiving(world)) {
                addExpandedEntity(living, sink);
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:566", ignored); 
        }


        try {
            for (Entity entity : world.getAllEntities()) {
                addExpandedEntity(entity, sink);
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:574", ignored); 
        }

        try {
            PersistentEntitySectionManager<Entity> mgr = world.entityManager;
            if (mgr != null) {
                EntityLookup<Entity> lookup = mgr.visibleEntityStorage;
                if (lookup != null) {
                    extractFromFastutilIntMap(lookup.byId, sink);
                    extractFromMapValues(lookup.byUuid, sink);
                }
                EntitySectionStorage<Entity> sectionStorage = mgr.sectionStorage;
                if (sectionStorage != null) {
                    extractFromSectionStorage(sectionStorage.sections, sink);
                }
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:590", ignored); 
        }

        try {
            EntityTickList tickList = world.entityTickList;
            if (tickList != null) {
                extractFromFastutilIntMap(tickList.active, sink);
                extractFromFastutilIntMap(tickList.passive, sink);
                extractFromFastutilIntMap(tickList.iterated, sink);
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:600", ignored); 
        }

        try {
            for (Entity mob : world.navigatingMobs) {
                addExpandedEntity(mob, sink);
            }
            extractFromFastutilIntMap(world.dragonParts, sink);
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:608", ignored); 
        }

        try {
            ChunkMap chunkMap = world.getChunkSource().chunkMap;
            if (chunkMap != null) {
                extractFromFastutilIntMap(chunkMap.entityMap, sink);

                Object rawVisible = readVisibleChunkMapRaw(chunkMap);
                if (rawVisible instanceof Long2ObjectMap<?>) {
                    for (Object val : ((Long2ObjectMap<?>) rawVisible).values()) {
                        if (!(val instanceof ChunkHolder)) {
                            continue;
                        }
                        LevelChunk chunk = ((ChunkHolder) val).getTickingChunk();
                        if (chunk == null || chunk.getBlockEntities().isEmpty()) {
                            continue;
                        }
                        for (BlockEntity be : chunk.getBlockEntities().values()) {
                            extractEntitiesFromBlockEntity(be, world, sink);
                        }
                    }
                }
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:632", ignored); 
        }
    }

    private static final void addExpandedEntity(Entity entity, Set<Entity> sink)
    {
        if (entity == null || !sink.add(entity))
        {
            return;
        }
        try
        {
            if (entity instanceof PartEntity<?>)
            {
                Entity parent = ((PartEntity<?>) entity).getParent();
                if (parent != null)
                {
                    addExpandedEntity(parent, sink);
                }
            }
            if (entity.isMultipartEntity())
            {
                PartEntity<?>[] parts = entity.getParts();
                if (parts != null)
                {
                    for (PartEntity<?> part : parts)
                    {
                        if (part != null)
                        {
                            addExpandedEntity(part, sink);
                        }
                    }
                }
            }
            Entity vehicle = entity.getVehicle();
            if (vehicle != null)
            {
                addExpandedEntity(vehicle, sink);
            }
            Entity rootVehicle = entity.getRootVehicle();
            if (rootVehicle != null)
            {
                addExpandedEntity(rootVehicle, sink);
            }
            for (Entity passenger : entity.getPassengers())
            {
                addExpandedEntity(passenger, sink);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:680", ignored); 
        }
    }

    private static final void extractFromFastutilIntMap(Int2ObjectMap<?> map, Set<Entity> sink)
    {
        if (map == null)
        {
            return;
        }
        extractBackingValueArray(map, sink);
        try
        {
            for (Object val : map.values())
            {
                unwrapContainerEntry(val, sink);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:698", ignored); 
        }
    }

    private static final void extractFromSectionStorage(Long2ObjectMap<EntitySection<Entity>> sections, Set<Entity> sink)
    {
        if (sections == null)
        {
            return;
        }
        Object rawArray = readBackingValueArray(sections);
        if (rawArray instanceof Object[])
        {
            Object[] arr = (Object[]) rawArray;
            for (int i = 0; i < arr.length; i++)
            {
                if (arr[i] instanceof EntitySection<?>)
                {
                    extractFromEntitySection((EntitySection<?>) arr[i], sink);
                }
            }
        }
        try
        {
            for (EntitySection<Entity> section : new ArrayList<EntitySection<Entity>>(sections.values()))
            {
                extractFromEntitySection(section, sink);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:727", ignored); 
        }
    }

    private static final void extractFromEntitySection(EntitySection<?> section, Set<Entity> sink)
    {
        if (section == null || section.storage == null)
        {
            return;
        }
        ClassInstanceMultiMap<?> multiMap = section.storage;
        try
        {
            for (Object item : new ArrayList<Object>(multiMap.allInstances))
            {
                unwrapContainerEntry(item, sink);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:745", ignored); 
        }
        try
        {
            for (List<?> bucket : multiMap.byClass.values())
            {
                if (bucket != null)
                {
                    for (Object item : new ArrayList<Object>(bucket))
                    {
                        unwrapContainerEntry(item, sink);
                    }
                }
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:760", ignored); 
        }
    }

    private static final void extractFromMapValues(Map<?, ?> map, Set<Entity> sink)
    {
        if (map == null)
        {
            return;
        }
        extractBackingValueArray(map, sink);
        try
        {
            for (Object val : new ArrayList<Object>(map.values()))
            {
                unwrapContainerEntry(val, sink);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:778", ignored); 
        }
    }

    private static final void extractBackingValueArray(Object mapObj, Set<Entity> sink)
    {
        Object rawArray = readBackingValueArray(mapObj);
        if (rawArray instanceof Object[])
        {
            Object[] arr = (Object[]) rawArray;
            for (int i = 0; i < arr.length; i++)
            {
                unwrapContainerEntry(arr[i], sink);
            }
        }
    }

    private static final void unwrapContainerEntry(Object entry, Set<Entity> sink)
    {
        if (entry == null)
        {
            return;
        }
        if (entry instanceof Entity)
        {
            addExpandedEntity((Entity) entry, sink);
            return;
        }
        if (entry instanceof PartEntity<?>)
        {
            addExpandedEntity(((PartEntity<?>) entry).getParent(), sink);
            return;
        }
        if (entry instanceof ChunkMap.TrackedEntity)
        {
            addExpandedEntity(((ChunkMap.TrackedEntity) entry).entity, sink);
        }
    }

    private static final Object readBackingValueArray(Object mapObj) {
        if (mapObj == null) {
            return null;
        }
        Class<?> cls = mapObj.getClass();
        Long cached = VALUE_ARRAY_OFFSET_CACHE.get(cls);
        if (cached == null) {
            long found = -1L;
            for (Class<?> c = cls; c != null && c != Object.class; c = c.getSuperclass()) {
                for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c)) {
                    if (!Modifier.isStatic(f.getModifiers()) && "value".equals(f.getName()) && f.getType() == Object[].class) {
                        try {
                            found = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:831", ignored); 
                        }
                        break;
                    }
                }
                if (found >= 0L) {
                    break;
                }
            }
            cached = Long.valueOf(found);
            VALUE_ARRAY_OFFSET_CACHE.putIfAbsent(cls, cached);
        }
        long off = cached.longValue();
        return off >= 0L ? boot_DirectMemory$$Lambda$0.directGetReference(mapObj, off) : null;
    }

    private static final Object readVisibleChunkMapRaw(ChunkMap chunkMap) {
        if (chunkMap == null) {
            return null;
        }
        long off = chunkMapVisibleOffset;
        if (off == -2L) {
            long resolved = -1L;
            long typedFallback = -1L;
            for (Class<?> c = chunkMap.getClass(); c != null && c != Object.class; c = c.getSuperclass()) {
                for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c)) {
                    if (Modifier.isStatic(f.getModifiers())) {
                        continue;
                    }
                    String fn = f.getName();
                    if ("f_140130_".equals(fn) || "visibleChunkMap".equals(fn)) {
                        try {
                            resolved = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:864", ignored); 
                        }
                        break;
                    }
                    if (typedFallback < 0L && Long2ObjectMap.class.isAssignableFrom(f.getType())) {
                        try {
                            typedFallback = boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f);
                        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:871", ignored); 
                        }
                    }
                }
                if (resolved >= 0L) {
                    break;
                }
            }
            off = resolved >= 0L ? resolved : typedFallback;
            chunkMapVisibleOffset = off;
        }
        return off >= 0L ? boot_DirectMemory$$Lambda$0.directGetReference(chunkMap, off) : null;
    }

    private static final void extractEntitiesFromBlockEntity(BlockEntity be, ServerLevel world, Set<Entity> sink) {
        if (be == null) {
            return;
        }
        Class<?> beCls = be.getClass();
        if (InterceptedWhitelist$$Lambda$0.isMinecraft(beCls)) {
            return;
        }
        long[] offsets = BLOCK_ENTITY_OFFSET_CACHE.get(beCls);
        if (offsets == null) {
            List<Long> interesting = new ArrayList<Long>();
            for (Class<?> c = beCls; c != null && c != BlockEntity.class && c != Object.class; c = c.getSuperclass()) {
                for (Field f : boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c)) {
                    if (Modifier.isStatic(f.getModifiers()) || f.getType().isPrimitive()) {
                        continue;
                    }
                    Class<?> ft = f.getType();
                    if (Entity.class.isAssignableFrom(ft)
                            || Entity[].class.isAssignableFrom(ft)
                            || Collection.class.isAssignableFrom(ft)
                            || Map.class.isAssignableFrom(ft)
                            || ft == Object.class) {
                        try {
                            interesting.add(Long.valueOf(boot_DirectMemory$$Lambda$0.directObjectFieldOffset(f)));
                        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:909", ignored); 
                        }
                    }
                }
            }
            offsets = new long[interesting.size()];
            for (int i = 0; i < offsets.length; i++) {
                offsets[i] = interesting.get(i).longValue();
            }
            BLOCK_ENTITY_OFFSET_CACHE.putIfAbsent(beCls, offsets);
        }
        for (int i = 0; i < offsets.length; i++) {
            try {
                Object val = boot_DirectMemory$$Lambda$0.directGetReference(be, offsets[i]);
                harvestBlockEntityFieldValue(val, world, sink);
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("ItemEndOfSrpPlusClass.java:924", ignored); 
            }
        }
    }

    private static final void harvestBlockEntityFieldValue(Object val, ServerLevel world, Set<Entity> sink)
    {
        if (val == null)
        {
            return;
        }
        if (val instanceof Entity)
        {
            Entity e = (Entity) val;
            if (e.level() == world)
            {
                addExpandedEntity(e, sink);
            }
            return;
        }
        if (val instanceof Entity[])
        {
            Entity[] arr = (Entity[]) val;
            for (int i = 0; i < arr.length; i++)
            {
                if (arr[i] != null && arr[i].level() == world)
                {
                    addExpandedEntity(arr[i], sink);
                }
            }
            return;
        }
        if (val instanceof Collection<?>)
        {
            for (Object item : (Collection<?>) val)
            {
                if (item instanceof Entity && ((Entity) item).level() == world)
                {
                    addExpandedEntity((Entity) item, sink);
                }
            }
            return;
        }
        if (val instanceof Map<?, ?>)
        {
            for (Object item : ((Map<?, ?>) val).values())
            {
                if (item instanceof Entity && ((Entity) item).level() == world)
                {
                    addExpandedEntity((Entity) item, sink);
                }
            }
        }
    }
}
