package javax.auper.endofsrparasites;

import java.lang.invoke.*;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.*;


public final class HUDSuperVanillaClass$$Lambda$0
{
    private static MethodHandle transcenRender;
    private static boolean transcenResolved;

    private HUDSuperVanillaClass$$Lambda$0()
    {}

    static final synchronized void transcenPrepare()
    {
        if (!transcenResolved)
        {
            transcenResolved = true;
            try
            {
                MethodHandles.Lookup lookup = boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
                MethodType mt = MethodType.methodType(void.class, GuiGraphics.class, float.class);
                MethodHandle mh = null;
                try
                {
                    mh = lookup.findSpecial(Gui.class, "m_280421_", mt, Gui.class);
                } catch (Throwable ignored)
                { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("HUDSuperVanillaClass.java:29", ignored); 
                    mh = lookup.findSpecial(Gui.class, "render", mt, Gui.class);
                }
                transcenRender = mh;
            } catch (Throwable failure)
            {
                javax.auper.endofsrparasites.AvatarDefense1$$Lambda$0.transcenFatal("prepare mandatory vanilla HUD route", failure);
            }
        }
        if (transcenRender == null)
        {
            javax.auper.endofsrparasites.AvatarDefense1$$Lambda$0.transcenFatal("mandatory vanilla HUD route missing", new IllegalStateException("HUD MethodHandle missing"));
        }
    }

    static final boolean transcenRender(Gui gui, GuiGraphics graphics, float partialTick)
    {
        if (Minecraft.getInstance().level == null || !AllReturnClass$$Lambda$0.transcenActive) return false;
        transcenPrepare();
        try
        {
            transcenRender.invoke(gui, graphics, partialTick);
            return true;
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("HUDSuperVanillaClass.java:53", ignored); 
            return true;
        }
    }
}
