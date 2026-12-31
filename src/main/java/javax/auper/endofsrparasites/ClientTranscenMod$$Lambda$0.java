package javax.auper.endofsrparasites;
import net.minecraftforge.api.distmarker.Dist;
import net.minecraftforge.eventbus.api.SubscribeEvent;
import net.minecraftforge.fml.common.Mod;
@Mod.EventBusSubscriber(modid=TranscenMod$$Lambda$0.MODID,bus=Mod.EventBusSubscriber.Bus.MOD,value=Dist.CLIENT)
public final class ClientTranscenMod$$Lambda$0
{
    @SubscribeEvent public static final void transcenSetup(net.minecraftforge.fml.event.lifecycle.FMLClientSetupEvent event)
    {
        event.enqueueWork(new Runnable()
        {
            @Override
            public final void run()
            {
                HUDSuperVanillaClass$$Lambda$0.transcenPrepare();
            }
        });
    }
    @SubscribeEvent public static final void registerShaders(net.minecraftforge.client.event.RegisterShadersEvent event)
    {
        EndOfSrpPlusClientClass$$Lambda$0.registerShaders(event);
    }
}
