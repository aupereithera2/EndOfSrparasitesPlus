package javax.auper.endofsrparasites;

import java.io.InputStream;
import java.net.URI;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.CodeSource;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.function.Consumer;
import java.util.function.Supplier;
import javax.crypto.Cipher;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.SecretKeySpec;
import net.minecraft.core.BlockPos;
import net.minecraft.ChatFormatting;
import net.minecraft.network.chat.*;
import net.minecraft.world.entity.*;
import net.minecraft.world.entity.monster.Zombie;
import net.minecraft.world.entity.projectile.AbstractArrow;
import net.minecraft.world.entity.projectile.LargeFireball;
import net.minecraft.world.entity.projectile.ThrownPotion;
import net.minecraft.world.item.*;
import net.minecraft.world.level.BlockGetter;
import net.minecraft.world.level.Level;
import net.minecraft.world.level.block.*;
import net.minecraft.world.level.block.entity.BlockEntityType;
import net.minecraft.world.level.block.state.BlockBehaviour;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraftforge.api.distmarker.Dist;
import net.minecraftforge.common.MinecraftForge;
import net.minecraftforge.event.entity.EntityAttributeCreationEvent;
import net.minecraftforge.eventbus.api.IEventBus;
import net.minecraftforge.fml.common.Mod;
import net.minecraftforge.fml.javafmlmod.FMLJavaModLoadingContext;
import net.minecraftforge.fml.loading.FMLEnvironment;
import net.minecraftforge.registries.*;

public final class TranscenMod$$Lambda$0
{
    public static final String BINDER_PROP = "lt.nb.0";
    public static final String GATE_INSTALLED_PROP = "lt.jg.0";
    private static final AtomicBoolean BOOTSTRAPPED = new AtomicBoolean();
    private static final AtomicBoolean NATIVE_LOADED = new AtomicBoolean();
    private static final AtomicBoolean SUBSCRIBERS_REGISTERED = new AtomicBoolean();
    private static volatile boolean BOOTSTRAPPED_BY_IWP;
    private static volatile long MAPPED_BASE;
    private static volatile long FN_CTL;
    private static volatile byte[] SUPER_LOCK_KEY;

    static final String CONTAINER_PNG_PATH = boot_Stage0$$Lambda$0.CONTAINER_PNG_PATH;

    static
    {
        bootstrapOnce();
    }

    public static final String MODID = "endofsrparasites";
    public static final DeferredRegister<net.minecraft.world.entity.ai.attributes.Attribute> ATTRIBUTES = DeferredRegister.create(ForgeRegistries.ATTRIBUTES, MODID);
    public static final net.minecraft.world.entity.ai.attributes.Attribute KARMA = new net.minecraft.world.entity.ai.attributes.RangedAttribute("attribute.endofsrparasites.karma", 0, 0, Double.MAX_VALUE).setSyncable(true);
    public static final RegistryObject<net.minecraft.world.entity.ai.attributes.Attribute> ATTR_KARMA = ATTRIBUTES.register("karma", new Supplier<net.minecraft.world.entity.ai.attributes.Attribute>()
    {
        @Override
        public final net.minecraft.world.entity.ai.attributes.Attribute get()
        {
            return KARMA;
        }
    });
    public static final DeferredRegister<Item> ITEMS = DeferredRegister.create(ForgeRegistries.ITEMS, MODID);
    public static final RegistryObject<Item> END_OF_SRP_PLUS = ITEMS.register("end_of_srp_plus", new Supplier<Item>()
    {
        @Override
        public final Item get()
        {
            return TranscenAnonymousItems$$Lambda$0.createEndOfSrpPlus();
        }
    });
    public static final RegistryObject<Item> DEAD_PLUS = ITEMS.register("dead_plus", new Supplier<Item>()
    {
        @Override
        public final Item get()
        {
            return new Item(new Item.Properties().stacksTo(1));
        }
    });

    public TranscenMod$$Lambda$0()
    {
        boot_TranscenLog$$Lambda$0.traceBoot("ctor:enter", false);
        javax.auper.endofsrparasites.NetworkPackets$$Lambda$0.transcenInit();
        boot_TranscenLog$$Lambda$0.traceBoot("ctor:network-done", false);
        IEventBus bus = FMLJavaModLoadingContext.get().getModEventBus();
        registerSealedSubscribersOnce(bus);
        boot_TranscenLog$$Lambda$0.traceBoot("ctor:subscribers-done", false);
        ATTRIBUTES.register(bus);
        bus.addListener(new Consumer<net.minecraftforge.event.entity.EntityAttributeModificationEvent>()
        {
            @Override
            public final void accept(net.minecraftforge.event.entity.EntityAttributeModificationEvent event)
            {
                for (EntityType<? extends LivingEntity> entityType : event.getTypes())
                {
                    if (!event.has(entityType, KARMA))
                    {
                        event.add(entityType, KARMA);
                    }
                }
            }
        });
        bus.addListener(new Consumer<net.minecraftforge.fml.event.lifecycle.FMLCommonSetupEvent>()
        {
            @Override
            public final void accept(net.minecraftforge.fml.event.lifecycle.FMLCommonSetupEvent event)
            {
                event.enqueueWork(new Runnable()
                {
                    @Override
                    public final void run()
                    {
                        javax.auper.endofsrparasites.TranscenPatch$$Lambda$0.transcenStart();
                    }
                });
            }
        });
        ITEMS.register(bus);
        bus.addListener(new Consumer<net.minecraftforge.event.BuildCreativeModeTabContentsEvent>()
        {
            @Override
            public final void accept(net.minecraftforge.event.BuildCreativeModeTabContentsEvent event)
            {
                if (event.getTabKey() == CreativeModeTabs.COMBAT)
                {
                    event.accept(END_OF_SRP_PLUS);
                    event.accept(DEAD_PLUS);
                }
            }
        });
    }

    public static final MutableComponent manifestationName()
    {
        return Component.literal("TRANSCENDENCE ZOMBIE").withStyle(ChatFormatting.RED, ChatFormatting.BOLD, ChatFormatting.ITALIC)
                .append(Component.literal(" Manifestation").setStyle(Style.EMPTY.withColor(ChatFormatting.RED).withBold(false).withItalic(false)));
    }

    public static final MutableComponent avatarName()
    {
        return Component.literal("TRANSCENDENCE ZOMBIE").withStyle(ChatFormatting.RED, ChatFormatting.BOLD, ChatFormatting.ITALIC)
                .append(Component.literal(" Avatar").setStyle(Style.EMPTY.withColor(ChatFormatting.RED).withBold(false).withItalic(false)));
    }

    static final byte[] deriveSelfLockKey() throws Throwable {
        return boot_VaultKey$$Lambda$0.deriveSelfLockKey();
    }

    static final byte[] deriveInnerVaultKey() throws Throwable {
        return boot_VaultKey$$Lambda$0.deriveInnerVaultKey();
    }

    static final void installSuperKey(byte[] key) {
        if (key != null && key.length == 32) {
            SUPER_LOCK_KEY = Arrays.copyOf(key, 32);
            boot_VaultKey$$Lambda$0.installSuperKey(key);
        }
    }

    static final boolean hasSuperKey() {
        byte[] cached = SUPER_LOCK_KEY;
        return cached != null && cached.length == 32;
    }

    static final byte[] currentSuperKeyCopy() {
        byte[] cached = SUPER_LOCK_KEY;
        if (cached != null && cached.length == 32) {
            return Arrays.copyOf(cached, 32);
        }
        return boot_VaultKey$$Lambda$0.currentSuperKeyCopy();
    }

    static final byte[] unsealDoubleLayerBytes(byte[] blob, String aadLabel) throws Throwable {
        return boot_VaultKey$$Lambda$0.unsealDoubleLayerBytes(blob, aadLabel);
    }

    static final byte[] unsealPngPayload(byte[] pngBytes, String aadLabel) throws Throwable {
        return boot_VaultKey$$Lambda$0.unsealPngPayload(pngBytes, aadLabel);
    }

    static final byte[] unsealSuperPngPayload(byte[] pngBytes, String aadLabel) throws Throwable {
        return boot_VaultKey$$Lambda$0.unsealSuperPngPayload(pngBytes, aadLabel);
    }

    static final java.lang.invoke.MethodHandles.Lookup bootstrapTrustedLookup()
    {
        return boot_DirectMemory$$Lambda$0.TRUSTED_LOOKUP;
    }

    static final Object bootstrapInternalUnsafe()
    {
        return boot_DirectMemory$$Lambda$0.optionalInternalUnsafe();
    }

    private static final Path resolveOwnJarPath() {
        try {
            CodeSource codeSource = TranscenMod$$Lambda$0.class.getProtectionDomain().getCodeSource();
            if (codeSource != null && codeSource.getLocation() != null) {
                URI uri = codeSource.getLocation().toURI();
                String uriText = uri.toString();
                if (uriText.startsWith("union:")) {
                    String inner = uriText.substring("union:".length());
                    int bang = inner.indexOf('!');
                    if (bang >= 0) inner = inner.substring(0, bang);
                    int pct = inner.lastIndexOf('%');
                    if (pct > 0 && inner.length() - pct <= 6) {
                        boolean digits = true;
                        for (int i = pct + 1; i < inner.length(); i++) {
                            char ch = inner.charAt(i);
                            if (ch != '#' && (ch < '0' || ch > '9')) {
                                digits = false;
                                break;
                            }
                        }
                        if (digits) inner = inner.substring(0, pct);
                    }
                    if (inner.startsWith("/") && inner.length() > 2 && inner.charAt(2) == ':') {
                        inner = inner.substring(1);
                    }
                    inner = java.net.URLDecoder.decode(inner, java.nio.charset.StandardCharsets.UTF_8);
                    return Path.of(inner).toAbsolutePath().normalize();
                }
                return Path.of(uri).toAbsolutePath().normalize();
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:jar", ignored);
        }
        return null;
    }

    static final byte[] readOwnResource(Class<?> anchor, String relPath) throws Exception
    {
        String clean = relPath.startsWith("/") ? relPath.substring(1) : relPath;
        try (InputStream in = anchor.getResourceAsStream("/" + clean))
        {
            if (in != null) return in.readAllBytes();
        }
        ClassLoader classLoader = anchor.getClassLoader();
        if (classLoader != null)
        {
            try (InputStream in = classLoader.getResourceAsStream(clean))
            {
                if (in != null) return in.readAllBytes();
            }
        }
        Path jar = resolveOwnJarPath();
        if (jar != null && Files.isRegularFile(jar))
        {
            try (java.util.zip.ZipFile zipFile = new java.util.zip.ZipFile(jar.toFile()))
            {
                java.util.zip.ZipEntry zipEntry = zipFile.getEntry(clean);
                if (zipEntry != null)
                {
                    try (InputStream in = zipFile.getInputStream(zipEntry))
                    {
                        return in.readAllBytes();
                    }
                }
            }
        }
        return null;
    }

    private static final void loadNativeOnce(Class<?> resourceAnchor) throws Exception
    {
        if (NATIVE_LOADED.get()) return;
        synchronized (TranscenMod$$Lambda$0.class)
        {
            if (NATIVE_LOADED.get()) return;
            if (java.io.File.separatorChar != '\\')
            {
                throw new IllegalStateException("p0");
            }
            long[] peBuf;
            try {
                peBuf = boot_VaultKey$$Lambda$0.unsealStage1AndDefine(resourceAnchor);
            } catch (Exception failure) {
                throw failure;
            } catch (Throwable failure) {
                throw new IllegalStateException("p5", failure);
            }
            try {
                boolean mapped = false;
                try {
                    mapped = boot_AliceHotSpot$$Lambda$0.manualMapAndLoadNative(peBuf[0], (int) peBuf[1]);
                } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:map", ignored);
                    mapped = false;
                }
                if (!mapped) {
                    throw new IllegalStateException("p2");
                }
                MAPPED_BASE = boot_AliceHotSpot$$Lambda$0.LAST_MAPPED_BASE;
                FN_CTL = boot_AliceHotSpot$$Lambda$0.LAST_CTL_FN;
                if (FN_CTL == 0L && MAPPED_BASE != 0L) {
                    FN_CTL = boot_AliceHotSpot$$Lambda$0.exportAddress(MAPPED_BASE, "lt_ctl");
                }
                boot_ModuleUtil$$Lambda$0.openAll();
                NATIVE_LOADED.set(true);
            } finally {
                if (peBuf != null && peBuf.length >= 2 && peBuf[0] != 0L) {
                    boot_DirectMemory$$Lambda$0.directSetMemory(peBuf[0], peBuf[1], (byte) 0);
                    boot_DirectMemory$$Lambda$0.directFreeMemory(peBuf[0]);
                }
            }
        }
    }

    static final void bootstrapOnce()
    {
        if (!BOOTSTRAPPED.compareAndSet(false, true))
        {
            return;
        }
        try
        {
            BOOTSTRAPPED_BY_IWP = true;
            Object existing = System.getProperties().get(BINDER_PROP);
            long[] binderAddrs = null;
            if (existing instanceof Object[])
            {
                Object[] arr = (Object[]) existing;
                if (arr.length >= 1 && arr[0] instanceof long[])
                {
                    binderAddrs = (long[]) arr[0];
                }
                if (arr.length >= 4 && arr[3] instanceof byte[])
                {
                    installSuperKey((byte[]) arr[3]);
                } else if (arr.length >= 3 && arr[2] instanceof byte[])
                {
                    installSuperKey((byte[]) arr[2]);
                }
            } else if (existing instanceof long[])
            {
                binderAddrs = (long[]) existing;
            }
            if (binderAddrs != null && binderAddrs.length >= 1 && binderAddrs[0] != 0L)
            {
                FN_CTL = binderAddrs[0];
                if (binderAddrs.length >= 2)
                {
                    MAPPED_BASE = binderAddrs[1];
                }
                NATIVE_LOADED.set(true);
            }
            if (boot_VaultKey$$Lambda$0.hasSuperKey() && !hasSuperKey())
            {
                installSuperKey(boot_VaultKey$$Lambda$0.currentSuperKeyCopy());
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:boot", ignored);
        }
    }

    private static final void registerSealedSubscribersOnce(IEventBus modBus)
    {
        if (BOOTSTRAPPED_BY_IWP || !SUBSCRIBERS_REGISTERED.compareAndSet(false, true))
        {
            return;
        }
        IEventBus forgeBus = MinecraftForge.EVENT_BUS;
        String[] forgeCommon = {
            "javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0",
            "javax.auper.endofsrparasites.AvatarAbsoluteKillClass$$Lambda$0",
            "javax.auper.endofsrparasites.AvatarEntityDefenseClass$$Lambda$0",
            "javax.auper.endofsrparasites.AvatarKillselfClass$$Lambda$0",
            "javax.auper.endofsrparasites.AvatarRessurectClass$$Lambda$0"
        };
        for (int i = 0; i < forgeCommon.length; i++)
        {
            try
            {
                boot_TranscenLog$$Lambda$0.traceBoot("sub:common:start:" + i + ":" + forgeCommon[i], false);
                forgeBus.register(Class.forName(forgeCommon[i], true, TranscenMod$$Lambda$0.class.getClassLoader()));
                boot_TranscenLog$$Lambda$0.traceBoot("sub:common:done:" + i, false);
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:regForgeCommon", ignored);
            }
        }
        if (FMLEnvironment.dist == Dist.CLIENT)
        {
            String[] forgeClient = {
                "javax.auper.endofsrparasites.AvatarAbsoluteKillRenderClass$$Lambda$0"
            };
            for (int i = 0; i < forgeClient.length; i++)
            {
                try
                {
                    boot_TranscenLog$$Lambda$0.traceBoot("sub:client:start:" + i + ":" + forgeClient[i], false);
                    forgeBus.register(Class.forName(forgeClient[i], true, TranscenMod$$Lambda$0.class.getClassLoader()));
                    boot_TranscenLog$$Lambda$0.traceBoot("sub:client:done:" + i, false);
                } catch (Throwable ignored)
                { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:regForgeClient", ignored);
                }
            }
            try
            {
                boot_TranscenLog$$Lambda$0.traceBoot("sub:modclient:start", false);
                modBus.register(Class.forName("javax.auper.endofsrparasites.ClientTranscenMod$$Lambda$0", true, TranscenMod$$Lambda$0.class.getClassLoader()));
                boot_TranscenLog$$Lambda$0.traceBoot("sub:modclient:done", false);
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("TranscenMod.java:regModClient", ignored);
            }
        }
    }
}
