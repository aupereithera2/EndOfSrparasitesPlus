package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodType;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;






public final class boot_ModuleUtil$$Lambda$0
{
    private static final MethodHandle IMPL_ADD_OPENS_TO_ALL_UNNAMED;
    public static final Map<Module, Set<String>> LetMeAccessYouIdiot = new HashMap<>();

    static
    {
        MethodHandle handle = null;
        try
        {
            handle = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP.findVirtual(
                    Module.class,
                    "implAddOpensToAllUnnamed",
                    MethodType.methodType(void.class, String.class));
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("boot_ModuleUtil.java:29", ignored); 
        }
        IMPL_ADD_OPENS_TO_ALL_UNNAMED = handle;
    }

    private boot_ModuleUtil$$Lambda$0()
    {}

    public static int constProbe() {
        int v = 0x22222222;
        return v ^ 0x13579BDF;
    }

    public static long redefProbe() {
        return 0x1111111122222222L;
    }

    private static final void open(Module target)
    {
        if (target == null || IMPL_ADD_OPENS_TO_ALL_UNNAMED == null) return;
        try
        {
            Set<String> opened = LetMeAccessYouIdiot.get(target);
            if (opened == null)
            {
                opened = new HashSet<>();
                LetMeAccessYouIdiot.put(target, opened);
            }
            for (String pkg : target.getPackages())
            {
                IMPL_ADD_OPENS_TO_ALL_UNNAMED.invokeExact(target, pkg);
                opened.add(pkg);
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("boot_ModuleUtil.java:63", ignored); 
        }
    }

    static final void openAll()
    {
        try
        {
            for (Module module : ModuleLayer.boot().modules())
            {
                open(module);
            }
            open(Object.class.getModule());
            open(boot_ModuleUtil$$Lambda$0.class.getModule());
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("boot_ModuleUtil.java:78", ignored); 
        }
    }
}
