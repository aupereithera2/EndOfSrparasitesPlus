package javax.auper.endofsrparasites;
import net.minecraft.world.entity.monster.Zombie;
import net.minecraft.network.syncher.*;
import net.minecraft.world.entity.*;

public final class AvatarCoreModDefenseClass$$Lambda$0
{
    private AvatarCoreModDefenseClass$$Lambda$0()
    {}
    public static final boolean transcenProtected(Object entity)
    {return javax.auper.endofsrparasites.TranscenHolderProtect$$Lambda$0.transcenProtected(entity);}
    public static final boolean transcenHurtBlocked(Object entity)
    {return transcenProtected(entity);}
    public static final float transcenMaximum(Object entity)
    {return 300F;}
    public static final float transcenHealth(Object entity)
    {return javax.auper.endofsrparasites.TranscenHealthProtect$$Lambda$0.transcenRead(entity);}
    public static final Object transcenData(Object original,SynchedEntityData data,EntityDataAccessor<?> accessor)
    {
        return original;
    }
}
