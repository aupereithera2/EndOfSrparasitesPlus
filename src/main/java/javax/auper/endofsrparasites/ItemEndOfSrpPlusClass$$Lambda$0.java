package javax.auper.endofsrparasites;

import java.lang.invoke.MethodHandle;
import java.util.function.Consumer;
import net.minecraft.network.chat.Component;
import net.minecraft.world.InteractionHand;
import net.minecraft.world.InteractionResultHolder;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.item.Item;
import net.minecraft.world.item.ItemStack;
import net.minecraft.world.item.UseAnim;
import net.minecraft.world.level.Level;
import net.minecraftforge.client.extensions.common.IClientItemExtensions;
import net.minecraftforge.common.ToolAction;
import net.minecraftforge.common.ToolActions;
import net.minecraftforge.common.extensions.IForgeItem;







public final class ItemEndOfSrpPlusClass$$Lambda$0 extends Item implements IForgeItem
{
    private static final Object rawDispatch()
    {
        return "__LT_ITEM_CORE_DISPATCH__";
    }

    @SuppressWarnings("unchecked")
    private static final <T extends Throwable> RuntimeException sneaky(Throwable t) throws T
    {
        throw (T) t;
    }

    private ItemEndOfSrpPlusClass$$Lambda$0(Item.Properties props)
    {
        super(props);
    }

    @Override
    public final Component getName(ItemStack stack)
    {
        try
        {
            Object res = ((MethodHandle) rawDispatch()).invokeExact(8, (Object) this, (Object) stack, (Object) null, (Object) null, (Object) null);
            return (Component) res;
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final Component getDescription()
    {
        try
        {
            Object res = ((MethodHandle) rawDispatch()).invokeExact(8, (Object) this, (Object) null, (Object) null, (Object) null, (Object) null);
            return (Component) res;
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final Component getHighlightTip(ItemStack item, Component displayName)
    {
        try
        {
            Object res = ((MethodHandle) rawDispatch()).invokeExact(8, (Object) this, (Object) item, (Object) displayName, (Object) null, (Object) null);
            return (Component) res;
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final boolean isFoil(ItemStack stack)
    {
        return false;
    }

    @Override
    public final UseAnim getUseAnimation(ItemStack stack)
    {
        return UseAnim.BLOCK;
    }

    @Override
    public final int getUseDuration(ItemStack stack)
    {
        return 72000;
    }

    @Override
    public final boolean canPerformAction(ItemStack stack, ToolAction toolAction)
    {
        return ToolActions.DEFAULT_SHIELD_ACTIONS.contains(toolAction) || super.canPerformAction(stack, toolAction);
    }

    @Override
    @SuppressWarnings("unchecked")
    public final InteractionResultHolder<ItemStack> use(Level level, Player player, InteractionHand hand)
    {
        try
        {
            Object res = ((MethodHandle) rawDispatch()).invokeExact(9, (Object) this, (Object) level, (Object) player, (Object) hand, (Object) null);
            return (InteractionResultHolder<ItemStack>) res;
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final void onUseTick(Level level, LivingEntity living, ItemStack stack, int remainingUseDuration)
    {
        try
        {
            Object ignored = ((MethodHandle) rawDispatch()).invokeExact(10, (Object) this, (Object) level, (Object) living, (Object) stack, (Object) Integer.valueOf(remainingUseDuration));
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final void releaseUsing(ItemStack stack, Level level, LivingEntity living, int timeLeft)
    {
        try
        {
            Object ignored = ((MethodHandle) rawDispatch()).invokeExact(11, (Object) this, (Object) stack, (Object) level, (Object) living, (Object) Integer.valueOf(timeLeft));
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final boolean onLeftClickEntity(ItemStack stack, Player player, Entity entity)
    {
        try
        {
            Object ignored = ((MethodHandle) rawDispatch()).invokeExact(12, (Object) this, (Object) stack, (Object) player, (Object) entity, (Object) null);
            return true;
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }

    @Override
    public final void initializeClient(final Consumer<IClientItemExtensions> consumer)
    {
        try
        {
            Object ignored = ((MethodHandle) rawDispatch()).invokeExact(13, (Object) this, (Object) consumer, (Object) null, (Object) null, (Object) null);
        } catch (Throwable t)
        {
            throw sneaky(t);
        }
    }
}
