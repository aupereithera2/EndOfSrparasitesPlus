package javax.auper.endofsrparasites;

import net.minecraft.world.entity.LivingEntity;


public final class TranscenHealthProtect$$Lambda$0
{
    private TranscenHealthProtect$$Lambda$0()
    {}

    static final float transcenRead(Object entity)
    {
        if (entity instanceof LivingEntity)
        {
            return ((LivingEntity) entity).getHealth();
        }
        return 0;
    }

    private static final boolean transcenAlive(Object entity)
    {
        return false;
    }
}
