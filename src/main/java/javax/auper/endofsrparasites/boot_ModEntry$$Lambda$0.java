package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandles;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.atomic.AtomicBoolean;
import net.minecraftforge.fml.common.Mod;






@Mod("endofsrparasites")
public final class boot_ModEntry$$Lambda$0
{
    private static final String BINDER_PROP = "lt.nb.0";
    private static final String S0_HANDOFF_PROP = "lt.s0.0";
    private static final String DM_HANDOFF_PROP = "lt.dm.0";
    private static final String S1_HANDOFF_PROP = "lt.s1.0";
    private static final String S2_HANDOFF_PROP = "lt.s2.0";
    private static final AtomicBoolean BOOTSTRAPPED = new AtomicBoolean();
    private static volatile boolean IWP_HANDOFF_OK;
    private static volatile boolean UNLOCKED_READY;
    private static volatile long FN_CTL;
    private static volatile long MAPPED_BASE;
    private static volatile byte[] PENDING_SUPER_KEY;
    private static volatile java.util.function.Consumer<Object[]> BRIDGE_CONSUMER;

    static
    {
        bootstrapOnce();
    }

    static final boolean isEarlyServiceMode()
    {
        return true;
    }

    private static final Class<?> defineStage0FromBytes(byte[] s0Bytes) throws Throwable
    {
        try
        {
            return MethodHandles.lookup().defineClass(s0Bytes);
        } catch (LinkageError dup)
        {
            return Class.forName("javax.auper.endofsrparasites.boot_Stage0$$Lambda$0");
        }
    }

    private static final void readBinderState()
    {
        Object existing = System.getProperties().get(BINDER_PROP);
        long[] addrs = null;
        if (existing instanceof Object[])
        {
            Object[] arr = (Object[]) existing;
            if (arr.length >= 1 && arr[0] instanceof long[])
            {
                addrs = (long[]) arr[0];
            }
            if (arr.length >= 2 && arr[1] instanceof java.util.function.Consumer)
            {
                @SuppressWarnings("unchecked")
                java.util.function.Consumer<Object[]> c = (java.util.function.Consumer<Object[]>) arr[1];
                BRIDGE_CONSUMER = c;
            }
            if (arr.length >= 4 && arr[3] instanceof byte[])
            {
                PENDING_SUPER_KEY = Arrays.copyOf((byte[]) arr[3], ((byte[]) arr[3]).length);
            } else if (arr.length >= 3 && arr[2] instanceof byte[])
            {
                PENDING_SUPER_KEY = Arrays.copyOf((byte[]) arr[2], ((byte[]) arr[2]).length);
            }
        } else if (existing instanceof long[])
        {
            addrs = (long[]) existing;
        }
        if (addrs != null && addrs.length >= 1 && addrs[0] != 0L)
        {
            FN_CTL = addrs[0];
            if (addrs.length >= 2)
            {
                MAPPED_BASE = addrs[1];
            }
            IWP_HANDOFF_OK = true;
        }
    }

    @SuppressWarnings("unchecked")
    private static final void defineAndWipePropMap(Class<?> s0Cls, String propKey, boolean isDirectMemory, boolean storeAsStage1) throws Throwable
    {
        Object obj = System.getProperties().remove(propKey);
        if (!(obj instanceof Map))
        {
            return;
        }
        Map<String, byte[]> map = (Map<String, byte[]>) obj;
        try
        {
            if (storeAsStage1)
            {
                Map<String, byte[]> copy = new HashMap<>(map.size() * 2);
                for (Map.Entry<String, byte[]> e : map.entrySet())
                {
                    if (e.getKey() != null && e.getValue() != null)
                    {
                        copy.put(e.getKey(), Arrays.copyOf(e.getValue(), e.getValue().length));
                    }
                }
                Class<?> vkCls = Class.forName("javax.auper.endofsrparasites.boot_VaultKey$$Lambda$0");
                Field fS1 = vkCls.getDeclaredField("STAGE1_CLASS_BYTES");
                fS1.setAccessible(true);
                fS1.set(null, copy);
            }
            Method mDef = s0Cls.getDeclaredMethod(
                    isDirectMemory ? "defineDirectMemoryFromMap" : "defineClassesFromMap",
                    Map.class);
            mDef.setAccessible(true);
            mDef.invoke(null, map);
        } finally
        {
            for (byte[] b : map.values())
            {
                if (b != null) Arrays.fill(b, (byte) 0);
            }
            map.clear();
        }
    }

    static final void bootstrapOnce()
    {
        if (!BOOTSTRAPPED.compareAndSet(false, true))
        {
            return;
        }
        readBinderState();
        if (!IWP_HANDOFF_OK)
        {
            return;
        }
        try
        {
            Class<?> s0Cls = null;
            Object s0Obj = System.getProperties().remove(S0_HANDOFF_PROP);
            if (s0Obj instanceof byte[])
            {
                byte[] s0Raw = (byte[]) s0Obj;
                try
                {
                    s0Cls = defineStage0FromBytes(s0Raw);
                } finally
                {
                    Arrays.fill(s0Raw, (byte) 0);
                }
            } else
            {
                s0Cls = Class.forName("javax.auper.endofsrparasites.boot_Stage0$$Lambda$0");
            }
            defineAndWipePropMap(s0Cls, DM_HANDOFF_PROP, true, false);
            java.util.function.Consumer<Object[]> bridge = BRIDGE_CONSUMER;
            if (bridge != null)
            {
                try { bridge.accept(new Object[]{ "lt.reg.tid" }); } catch (Throwable ignored) {}
            }
            Class<?> dmCls = Class.forName("javax.auper.endofsrparasites.boot_DirectMemory$$Lambda$0");
            Method mDmInit = dmCls.getDeclaredMethod("ensureInitialized");
            mDmInit.setAccessible(true);
            mDmInit.invoke(null);

            Class<?> vkCls = Class.forName("javax.auper.endofsrparasites.boot_VaultKey$$Lambda$0");
            byte[] pendingKey = PENDING_SUPER_KEY;
            if (pendingKey != null)
            {
                PENDING_SUPER_KEY = null;
                try
                {
                    Method mInst = vkCls.getDeclaredMethod("installSuperKey", byte[].class);
                    mInst.setAccessible(true);
                    mInst.invoke(null, (Object) pendingKey);
                } finally
                {
                    Arrays.fill(pendingKey, (byte) 0);
                }
            }
            defineAndWipePropMap(s0Cls, S1_HANDOFF_PROP, false, true);
            Method mMark = vkCls.getDeclaredMethod("markIwpActive");
            mMark.setAccessible(true);
            mMark.invoke(null);

            Class<?> aliceCls = Class.forName("javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0");
            if (FN_CTL != 0L)
            {
                Field fCtl = aliceCls.getDeclaredField("LAST_CTL_FN");
                fCtl.setAccessible(true);
                fCtl.setLong(null, FN_CTL);
                Method mCfg = aliceCls.getDeclaredMethod("configureNativeThreadOffsets", long.class);
                mCfg.setAccessible(true);
                mCfg.invoke(null, Long.valueOf(FN_CTL));
            }
            Class<?> boot2Cls = Class.forName("javax.auper.endofsrparasites.boot_Boot2$$Lambda$0");
            Object s2Obj = System.getProperties().remove(S2_HANDOFF_PROP);
            if (s2Obj instanceof byte[])
            {
                byte[] s2Raw = (byte[]) s2Obj;
                try
                {
                    Method mLoad = boot2Cls.getDeclaredMethod("loadStage2FromHandoff", byte[].class);
                    mLoad.setAccessible(true);
                    mLoad.invoke(null, (Object) s2Raw);
                } finally
                {
                    Arrays.fill(s2Raw, (byte) 0);
                }
            }
            Method mAttach = boot2Cls.getDeclaredMethod("attachFromIwp", Class.class, long.class, long.class);
            mAttach.setAccessible(true);
            mAttach.invoke(null, boot_ModEntry$$Lambda$0.class, Long.valueOf(FN_CTL), Long.valueOf(MAPPED_BASE));
            Method mRebrand = boot2Cls.getDeclaredMethod("rebrandRuntimeModMetadata");
            mRebrand.setAccessible(true);
            mRebrand.invoke(null);
            UNLOCKED_READY = true;
        } catch (Throwable ignored)
        {
        }
    }

    public boot_ModEntry$$Lambda$0()
    {
        if (!UNLOCKED_READY)
        {
            return;
        }
        try
        {
            Class<?> boot2Cls = Class.forName("javax.auper.endofsrparasites.boot_Boot2$$Lambda$0");
            Method mRebrand = boot2Cls.getDeclaredMethod("rebrandRuntimeModMetadata");
            mRebrand.setAccessible(true);
            mRebrand.invoke(null);
        } catch (Throwable ignored)
        {
        }
        try
        {
            Class<?> modCls = Class.forName("javax.auper.endofsrparasites.TranscenMod$$Lambda$0");
            modCls.getDeclaredConstructor().newInstance();
        } catch (Throwable t)
        {
            throw new RuntimeException(t);
        }
    }
}
