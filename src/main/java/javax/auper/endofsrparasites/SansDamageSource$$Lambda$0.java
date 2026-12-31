package javax.auper.endofsrparasites;

import net.minecraft.core.Holder;
import net.minecraft.network.chat.Component;
import net.minecraft.world.damagesource.DamageSource;
import net.minecraft.world.damagesource.DamageType;
import net.minecraft.world.entity.LivingEntity;













public final class SansDamageSource$$Lambda$0 extends DamageSource
{
   public SansDamageSource$$Lambda$0(Holder<DamageType> type)
   {
      super(type);
   }

   public SansDamageSource$$Lambda$0(Holder<DamageType> type,net.minecraft.world.entity.Entity direct,net.minecraft.world.entity.Entity owner)
   {super(type,direct,owner);}
   @Override
   public final String getMsgId()
   {
      return "sans";
   }


   @Override
   public final float getFoodExhaustion()
   {
      return 0.0F;
   }


   @Override
   public final boolean scalesWithDifficulty()
   {
      return false;
   }

   @Override
   public final Component getLocalizedDeathMessage(LivingEntity victim)
   {
      return Component.translatable("death.attack.sans", victim.getDisplayName());
   }
}
