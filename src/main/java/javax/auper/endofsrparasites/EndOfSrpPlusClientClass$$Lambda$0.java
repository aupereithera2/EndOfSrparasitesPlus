package javax.auper.endofsrparasites;

import com.mojang.blaze3d.systems.RenderSystem;
import com.mojang.blaze3d.vertex.DefaultVertexFormat;
import com.mojang.blaze3d.vertex.PoseStack;
import com.mojang.logging.LogUtils;
import com.mojang.math.Axis;
import java.io.IOException;
import java.lang.reflect.Field;
import java.lang.reflect.Modifier;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.Font;
import net.minecraft.client.gui.Gui;
import net.minecraft.client.gui.GuiGraphics;
import net.minecraft.client.gui.screens.inventory.tooltip.ClientTextTooltip;
import net.minecraft.client.gui.screens.inventory.tooltip.ClientTooltipComponent;
import net.minecraft.client.model.HumanoidModel;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.client.renderer.BlockEntityWithoutLevelRenderer;
import net.minecraft.client.renderer.MultiBufferSource;
import net.minecraft.client.renderer.ShaderInstance;
import net.minecraft.network.chat.Component;
import net.minecraft.network.chat.Style;
import net.minecraft.resources.ResourceLocation;
import net.minecraft.util.FormattedCharSequence;
import net.minecraft.util.FormattedCharSink;
import net.minecraft.util.Mth;
import net.minecraft.world.InteractionHand;
import net.minecraft.world.entity.HumanoidArm;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.item.ItemStack;
import net.minecraftforge.api.distmarker.Dist;
import net.minecraftforge.client.event.RegisterShadersEvent;
import net.minecraftforge.client.extensions.common.IClientItemExtensions;
import net.minecraftforge.event.entity.player.PlayerInteractEvent;
import net.minecraftforge.eventbus.api.SubscribeEvent;
import net.minecraftforge.fml.common.Mod;
import org.joml.Matrix4f;
import org.joml.Quaternionf;
import org.slf4j.Logger;





public final class EndOfSrpPlusClientClass$$Lambda$0
{
    private static final Logger LOGGER = LogUtils.getLogger();
    private static final long INVALID_FIELD_OFFSET = -1L;
    private static final int COLOR_GLITCH_CYAN = 0x8800E8FF;
    private static final int COLOR_GLITCH_RED = 0xBBFF1010;
    private static final int COLOR_CURSE_YELLOW = 0xCCE2E260;
    private static final int COLOR_CURSE_BLOOD = 0xAA9E1818;
    private static final float GLITCH_NAME_SCALE = 2.0F;

    static volatile ShaderInstance swordShader;
    private static boolean drawingGlitch;

    private static final long GUI_LAST_HIGHLIGHT_OFFSET = findFieldOffset(Gui.class, ItemStack.class, "f_92994_", "lastToolHighlight");
    private static final long GUI_HIGHLIGHT_TIMER_OFFSET = findFieldOffset(Gui.class, int.class, "f_92993_", "toolHighlightTimer");
    private static final long GUIGRAPHICS_TOOLTIP_STACK_OFFSET = findFieldOffset(GuiGraphics.class, ItemStack.class, "tooltipStack", "tooltipStack");
    private static final long CLIENT_TEXT_TOOLTIP_TEXT_OFFSET = findFieldOffset(ClientTextTooltip.class, FormattedCharSequence.class, "f_169936_", "text");








    public static final String PROP_GL_BIND = "lt.eosp.gl.bind";
    public static final String PROP_GL_CLEAR = "lt.eosp.gl.clear";
    public static final String PROP_GL_SWAP = "lt.eosp.gl.swap";
    private static volatile boolean eospClientRenderProtectActive;
    private static volatile int whiteTextureId;
    private static volatile long nativeWinSwapFn;
    private static volatile boolean nativeWinSwapProbed;
    private static final StackWalker RENDER_CALLER_WALKER = StackWalker.getInstance(
            java.util.EnumSet.of(StackWalker.Option.RETAIN_CLASS_REFERENCE, StackWalker.Option.SHOW_HIDDEN_FRAMES));

    private static final java.util.function.IntUnaryOperator GL_BIND_HOOK = new java.util.function.IntUnaryOperator()
    {
        @Override
        public final int applyAsInt(int textureId)
        {
            return filterForeignTextureBind(textureId);
        }
    };

    private static final java.util.function.IntPredicate GL_CLEAR_HOOK = new java.util.function.IntPredicate()
    {
        @Override
        public final boolean test(int mask)
        {
            return shouldBlockForeignGlClear(mask);
        }
    };

    private static final java.util.function.LongPredicate GL_SWAP_HOOK = new java.util.function.LongPredicate()
    {
        @Override
        public final boolean test(long window)
        {
            return shouldBlockForeignSwapBuffers(window);
        }
    };

    static final void updateEospClientRenderProtect(boolean holdingEosp, net.minecraft.world.entity.player.Player player)
    {
        boolean prev = eospClientRenderProtectActive;
        eospClientRenderProtectActive = holdingEosp;
        if (holdingEosp && !prev)
        {
            java.util.Properties props = System.getProperties();
            props.put(PROP_GL_BIND, GL_BIND_HOOK);
            props.put(PROP_GL_CLEAR, GL_CLEAR_HOOK);
            props.put(PROP_GL_SWAP, GL_SWAP_HOOK);
        } else if (!holdingEosp && prev)
        {
            java.util.Properties props = System.getProperties();
            props.remove(PROP_GL_BIND);
            props.remove(PROP_GL_CLEAR);
            props.remove(PROP_GL_SWAP);
        }
        if (holdingEosp)
        {
            guardClientRenderState(player);
        }
    }

    public static final boolean isEospClientRenderProtectActive()
    {
        return eospClientRenderProtectActive;
    }

    private static final boolean isPhysicallyForeignModClass(Class<?> cls)
    {
        if (cls == null) return false;
        if (InterceptedWhitelist$$Lambda$0.isOwn(cls)) return false;
        try
        {
            java.security.ProtectionDomain pd = cls.getProtectionDomain();
            if (pd == null) return false;
            String internal = cls.getName() != null ? cls.getName().replace('.', '/') : "";
            if (javax.auper.endofsrparasites.interceptor.ForeignBytecodeShield$$Lambda$0.isPhysicallyForeignModPd(pd, internal))
            {
                return true;
            }
            java.security.CodeSource cs = pd.getCodeSource();
            java.net.URL loc = cs != null ? cs.getLocation() : null;
            if (loc != null)
            {
                String s = loc.toString().toLowerCase(java.util.Locale.ROOT).replace('\\', '/');
                if (s.contains("/mods/"))
                {
                    return true;
                }
            }
        } catch (Throwable ignored)
        {
        }
        return false;
    }

    private static final boolean isForeignRenderCallerOnStack()
    {
        try
        {
            return RENDER_CALLER_WALKER.walk(new java.util.function.Function<java.util.stream.Stream<StackWalker.StackFrame>, Boolean>()
            {
                @Override
                public final Boolean apply(java.util.stream.Stream<StackWalker.StackFrame> stream)
                {
                    java.util.Iterator<StackWalker.StackFrame> it = stream.iterator();
                    int checked = 0;
                    while (it.hasNext() && checked < 24)
                    {
                        Class<?> c = it.next().getDeclaringClass();
                        checked++;
                        if (c == null) continue;
                        if (InterceptedWhitelist$$Lambda$0.isOwn(c)) continue;
                        String cn = c.getName();
                        if (cn == null) continue;
                        if (cn.startsWith("org.lwjgl.")
                                || cn.startsWith("com.mojang.blaze3d.")
                                || cn.startsWith("java.")
                                || cn.startsWith("jdk.")
                                || cn.startsWith("sun."))
                        {
                            continue;
                        }
                        return Boolean.valueOf(isPhysicallyForeignModClass(c));
                    }
                    return Boolean.FALSE;
                }
            }).booleanValue();
        } catch (Throwable ignored)
        {
            return false;
        }
    }

    private static final int ensureWhiteTextureId()
    {
        int id = whiteTextureId;
        if (id > 0)
        {
            return id;
        }
        try
        {
            int tex = org.lwjgl.opengl.GL11.glGenTextures();
            if (tex > 0)
            {
                java.nio.ByteBuffer px = org.lwjgl.BufferUtils.createByteBuffer(4);
                px.put((byte) 0xFF).put((byte) 0xFF).put((byte) 0xFF).put((byte) 0xFF).flip();
                int prev = org.lwjgl.opengl.GL11.glGetInteger(org.lwjgl.opengl.GL11.GL_TEXTURE_BINDING_2D);
                org.lwjgl.opengl.GL11.glBindTexture(org.lwjgl.opengl.GL11.GL_TEXTURE_2D, tex);
                org.lwjgl.opengl.GL11.glTexParameteri(org.lwjgl.opengl.GL11.GL_TEXTURE_2D, org.lwjgl.opengl.GL11.GL_TEXTURE_MIN_FILTER, org.lwjgl.opengl.GL11.GL_NEAREST);
                org.lwjgl.opengl.GL11.glTexParameteri(org.lwjgl.opengl.GL11.GL_TEXTURE_2D, org.lwjgl.opengl.GL11.GL_TEXTURE_MAG_FILTER, org.lwjgl.opengl.GL11.GL_NEAREST);
                org.lwjgl.opengl.GL11.glTexImage2D(org.lwjgl.opengl.GL11.GL_TEXTURE_2D, 0, org.lwjgl.opengl.GL11.GL_RGBA, 1, 1, 0,
                        org.lwjgl.opengl.GL11.GL_RGBA, org.lwjgl.opengl.GL11.GL_UNSIGNED_BYTE, px);
                if (prev > 0)
                {
                    org.lwjgl.opengl.GL11.glBindTexture(org.lwjgl.opengl.GL11.GL_TEXTURE_2D, prev);
                }
                whiteTextureId = tex;
                return tex;
            }
        } catch (Throwable ignored)
        {
        }
        return 0;
    }


    public static final int filterForeignTextureBind(int textureId)
    {
        if (!eospClientRenderProtectActive)
        {
            return textureId;
        }
        int white = whiteTextureId;
        if (white > 0 && textureId == white)
        {
            return textureId;
        }
        if (isForeignRenderCallerOnStack())
        {
            int w = ensureWhiteTextureId();
            return w > 0 ? w : textureId;
        }
        return textureId;
    }


    public static final boolean shouldBlockForeignGlClear(int mask)
    {
        return eospClientRenderProtectActive && isForeignRenderCallerOnStack();
    }


    public static final boolean shouldBlockForeignSwapBuffers(long window)
    {
        return eospClientRenderProtectActive && isForeignRenderCallerOnStack();
    }


    public static final long resolveWindowsSwapBuffersExport()
    {
        if (nativeWinSwapProbed)
        {
            return nativeWinSwapFn;
        }
        nativeWinSwapProbed = true;
        if (java.io.File.separatorChar != '\\')
        {
            return 0L;
        }
        try
        {
            long base = boot_AliceHotSpot$$Lambda$0.findModuleBase("opengl32.dll");
            if (base != 0L)
            {
                long fn = boot_AliceHotSpot$$Lambda$0.exportAddress(base, "DrvSwapBuffers");
                if (fn == 0L)
                {
                    fn = boot_AliceHotSpot$$Lambda$0.exportAddress(base, "wglSwapBuffers");
                }
                nativeWinSwapFn = fn;
                return fn;
            }
        } catch (Throwable ignored)
        {
        }
        return 0L;
    }


    public static final boolean shouldBlockSetScreen(Object screenObj)
    {
        if (!eospClientRenderProtectActive)
        {
            return false;
        }
        if (screenObj == null)
        {
            return false;
        }
        if (screenObj instanceof net.minecraft.client.gui.screens.DeathScreen)
        {
            return true;
        }
        Class<?> cls = screenObj.getClass();
        String cn = cls.getName();
        if (cn == null || !cn.startsWith("net.minecraft.client.gui.screens."))
        {
            return true;
        }

        if (isPhysicallyForeignModClass(cls))
        {
            return true;
        }
        return false;
    }

    private static final void guardClientRenderState(net.minecraft.world.entity.player.Player player)
    {
        try
        {
            Minecraft mc = Minecraft.getInstance();
            if (mc == null) return;
            if (mc.cameraEntity == null && mc.player != null)
            {
                mc.setCameraEntity(mc.player);
            }
            if (mc.screen != null && shouldBlockSetScreen(mc.screen))
            {
                mc.setScreen(null);
            }
            resolveWindowsSwapBuffersExport();
        } catch (Throwable ignored)
        {
        }
    }

    private EndOfSrpPlusClientClass$$Lambda$0()
    {}

    static final void registerShaders(RegisterShadersEvent event)
    {
        try
        {
            ShaderInstance sword = new ShaderInstance(
                    event.getResourceProvider(),
                    new ResourceLocation(TranscenMod$$Lambda$0.MODID, "end_of_srparasites"),
                    DefaultVertexFormat.POSITION_TEX_COLOR);
            event.registerShader(sword, new Consumer<ShaderInstance>()
            {
                @Override
                public final void accept(ShaderInstance loaded)
                {
                    swordShader = loaded;
                }
            });
        } catch (IOException ex)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EndOfSrpPlusClientClass.java:86", ex); 
            LOGGER.error("[end_of_srp_plus] Failed to load sword core shader", ex);
        }
    }


    public static final boolean onJvmtiStartAttack(Minecraft mc)
    {
        if (mc == null || mc.player == null || mc.level == null || mc.screen != null)
        {
            return false;
        }
        LocalPlayer player = mc.player;
        if (EndOfSrpPlusLogicClass$$Lambda$0.isHoldingMainHand(player))
        {
            player.swing(InteractionHand.MAIN_HAND);
            NetworkPackets$$Lambda$0.transcenSrpLiteLeftClick();
            return true;
        }
        return false;
    }


    public static final boolean onJvmtiStartUseItem(Minecraft mc)
    {
        if (mc == null || mc.player == null || mc.level == null || mc.gameMode == null || mc.screen != null)
        {
            return false;
        }
        LocalPlayer player = mc.player;
        if (player.isHandsBusy() || player.isUsingItem() || !EndOfSrpPlusLogicClass$$Lambda$0.isHoldingMainHand(player))
        {
            return false;
        }
        mc.gameMode.useItem(player, InteractionHand.MAIN_HAND);
        return true;
    }

    static final void acceptExtensions(Consumer<IClientItemExtensions> consumer)
    {
        consumer.accept(new ItemExtensions());
    }






    static final boolean onVanillaRenderSelectedItemName(Gui vanillaGui, GuiGraphics gui, int yShift)
    {
        if (gui == null)
        {
            return false;
        }
        Minecraft mc = Minecraft.getInstance();
        ItemStack currentSelected = (mc != null && mc.player != null)
                ? mc.player.getInventory().getSelected()
                : ItemStack.EMPTY;
        boolean holdingNow = EndOfSrpPlusLogicClass$$Lambda$0.isSrpLiteStack(currentSelected);
        int timer = readGuiHighlightTimer(vanillaGui);
        if (!holdingNow)
        {
            ItemStack lastStack = readGuiLastHighlight(vanillaGui);
            if (!EndOfSrpPlusLogicClass$$Lambda$0.isSrpLiteStack(lastStack) || timer <= 0)
            {
                return false;
            }
        } else if (timer < 40)
        {
            writeGuiHighlightTimer(vanillaGui, 40);
            timer = 40;
        }

        int alpha = holdingNow ? 255 : Math.min(255, (int) ((float) timer * 256.0F / 10.0F));
        if (alpha <= 4)
        {
            return true;
        }
        Font font = vanillaGui != null ? vanillaGui.getFont() : (mc != null ? mc.font : null);
        if (font == null)
        {
            return false;
        }

        int sw = gui.guiWidth();
        int sh = gui.guiHeight();
        int yBase = sh - Math.max(yShift, 59);
        if (mc != null && mc.gameMode != null && !mc.gameMode.canHurtPlayer())
        {
            yBase += 14;
        }
        float xCenter = sw * 0.5F;
        float yPos = yBase + 4.0F;

        double t = EndOfSrpPlusNameClass$$Lambda$0.globalSeconds();
        EndOfSrpPlusNameClass$$Lambda$0.Frame frame = EndOfSrpPlusNameClass$$Lambda$0.getLiveNameFrame();

        if (mc != null && mc.options != null)
        {
            int bgColor = mc.options.getBackgroundColor(0);
            if (((bgColor >>> 24) & 0xFF) > 0)
            {
                int textW = font.width(new String(frame.chars));
                int x0 = (sw - textW) / 2 - 2;
                int x1 = x0 + Math.round(textW * GLITCH_NAME_SCALE) + 4;
                int textBottom = yBase + font.lineHeight;
                int textTop = textBottom - Math.round(font.lineHeight * GLITCH_NAME_SCALE);
                gui.fill(x0, textTop - 2, x1, textBottom + 2, bgColor);
            }
        }

        drawGlitchFrame(gui, font, frame, t, xCenter, yPos, 0.0F, GLITCH_NAME_SCALE, true, alpha);
        return true;
    }





    static final List<ClientTooltipComponent> onVanillaPrepareTooltip(
            GuiGraphics gui, List<ClientTooltipComponent> components)
    {
        if (gui == null || components == null || components.isEmpty())
        {
            return components;
        }
        ClientTooltipComponent first = components.get(0);
        if (first instanceof GlitchNameTooltipComponent)
        {
            return components;
        }
        ItemStack stack = readTooltipStack(gui);
        boolean match = EndOfSrpPlusLogicClass$$Lambda$0.isSrpLiteStack(stack);
        if (!match && first instanceof ClientTextTooltip)
        {
            FormattedCharSequence seq = readClientTextTooltipSeq((ClientTextTooltip) first);
            match = containsGlitchMarker(seq);
        }
        if (!match)
        {
            return components;
        }
        List<ClientTooltipComponent> copy = new ArrayList<ClientTooltipComponent>(components.size());
        copy.add(GlitchNameTooltipComponent.INSTANCE);
        for (int i = 1; i < components.size(); i++)
        {
            copy.add(components.get(i));
        }
        return copy;
    }

    private static final ResourceLocation EOSP_TOOLTIP_BACKGROUND =
            new ResourceLocation("endofsrparasites", "textures/gui/eosp_tooltip.png");
    private static final String EOSP_TOOLTIP_DESCRIPTION =
            "创造天地的来历，在邪狱龙 神造天地的日子，乃是这样，\n"
            + "野地还没有草木，田间的菜蔬还没有长起来。\n"
            + "因为邪狱龙 神还没有降雨在地上，也没有人耕地，\n"
            + "但有雾气从地上腾，滋润遍地。\n"
            + "邪狱龙 神用地上的尘土造虫，将生气吹在他鼻孔里，\n"
            + "他就成了有灵的活虫，名叫踏虚体";

    static final boolean renderEospTooltip(GuiGraphics gui, Font font,
            List<ClientTooltipComponent> components, int mouseX, int mouseY,
            net.minecraft.client.gui.screens.inventory.tooltip.ClientTooltipPositioner positioner)
    {
        if (components == null || components.isEmpty()
                || !(components.get(0) instanceof GlitchNameTooltipComponent))
        {
            return false;
        }

        float imageScale = Math.min(520.0F / 2986.0F,
                Math.min((gui.guiWidth() - 8.0F) / 2986.0F, (gui.guiHeight() - 8.0F) / 1280.0F));
        if (imageScale <= 0.0F)
        {
            throw new IllegalStateException("EOSP tooltip has no available GUI space");
        }
        int width = Math.max(1, (int) (2986 * imageScale));
        int height = Math.max(1, (int) (1280 * imageScale));
        int padding = Math.min(10, Math.min(width, height) / 8);
        Component description = Component.literal(EOSP_TOOLTIP_DESCRIPTION)
                .withStyle(Style.EMPTY.withColor(0x000000).withBold(true).withItalic(true));
        float textScale = 1.0F;
        List<FormattedCharSequence> lines = null;
        int contentHeight = 0;
        boolean fits = false;
        for (int attempt = 0; attempt < 64; attempt++)
        {
            int textWidth = Math.max(1, (int) ((width - padding * 2) / textScale));
            lines = font.split(description, textWidth);
            contentHeight = 2 + lines.size() * font.lineHeight + 4;
            int contentWidth = 0;
            for (ClientTooltipComponent component : components)
            {
                contentHeight += component.getHeight();
                contentWidth = Math.max(contentWidth, component.getWidth(font));
            }
            if (contentHeight * textScale <= height - padding * 2 && contentWidth <= textWidth)
            {
                fits = true;
                break;
            }
            textScale *= 0.9F;
        }
        if (!fits)
        {
            throw new IllegalStateException("Cannot fit EOSP tooltip contents inside image background");
        }
        org.joml.Vector2ic position = positioner.positionTooltip(
                gui.guiWidth(), gui.guiHeight(), mouseX, mouseY, width, height);
        int x = Math.max(4, Math.min(position.x(), gui.guiWidth() - width - 4));
        int y = Math.max(4, Math.min(position.y(), gui.guiHeight() - height - 4));
        gui.flush();
        gui.pose().pushPose();
        try
        {
            gui.pose().translate(x, y, 400.0F);
            gui.pose().pushPose();
            try
            {
                gui.pose().scale(width / 2986.0F, height / 1280.0F, 1.0F);
                gui.blit(EOSP_TOOLTIP_BACKGROUND, 0, 0, 0.0F, 0.0F, 2986, 1280, 2986, 1280);
            }
            finally
            {
                gui.pose().popPose();
            }
            gui.pose().translate(padding, padding, 1.0F);
            gui.pose().scale(textScale, textScale, 1.0F);
            int textY = components.get(0).getHeight() + 2;
            components.get(0).renderImage(font, 0, 0, gui);
            for (FormattedCharSequence line : lines)
            {
                gui.drawString(font, line, 0, textY, 0xFF000000, false);
                textY += font.lineHeight;
            }
            textY += 4;
            for (int i = 1; i < components.size(); i++)
            {
                ClientTooltipComponent component = components.get(i);
                component.renderText(font, 0, textY, gui.pose().last().pose(), gui.bufferSource());
                component.renderImage(font, 0, textY, gui);
                textY += component.getHeight();
            }
            gui.flush();
        }
        finally
        {
            gui.pose().popPose();
        }
        return true;
    }




    static final int onVanillaDrawComponent(
            GuiGraphics gui, Font font, Component component, int x, int y, int color, boolean dropShadow)
    {
        if (drawingGlitch || gui == null || font == null || component == null)
        {
            return -1;
        }
        String raw;
        try
        {
            raw = component.getString();
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EndOfSrpPlusClientClass.java:258", ignored); 
            return -1;
        }
        if (raw == null || raw.indexOf('\u200D') < 0 || !raw.contains(EndOfSrpPlusNameClass$$Lambda$0.GLITCH_MARKER))
        {
            return -1;
        }
        int alpha = extractSafeAlpha(color);
        double t = EndOfSrpPlusNameClass$$Lambda$0.globalSeconds();
        EndOfSrpPlusNameClass$$Lambda$0.Frame frame = EndOfSrpPlusNameClass$$Lambda$0.getLiveNameFrame();
        int width = drawGlitchFrame(gui, font, frame, t, (float) x, (float) y + 4.0F, 0.0F, GLITCH_NAME_SCALE, false, alpha);
        return x + width;
    }




    static final int onVanillaDrawSequence(
            GuiGraphics gui, Font font, FormattedCharSequence seq, int x, int y, int color, boolean dropShadow)
    {
        if (drawingGlitch || gui == null || font == null || seq == null || !containsGlitchMarker(seq))
        {
            return -1;
        }
        int alpha = extractSafeAlpha(color);
        double t = EndOfSrpPlusNameClass$$Lambda$0.globalSeconds();
        EndOfSrpPlusNameClass$$Lambda$0.Frame frame = EndOfSrpPlusNameClass$$Lambda$0.getLiveNameFrame();
        int width = drawGlitchFrame(gui, font, frame, t, (float) x, (float) y + 4.0F, 0.0F, GLITCH_NAME_SCALE, false, alpha);
        return x + width;
    }

    private static final int extractSafeAlpha(int color)
    {
        int alpha = (color >>> 24) & 0xFF;

        if (alpha <= 3)
        {
            return 255;
        }
        return alpha;
    }

    private static final int applyAlpha(int argb, int alpha)
    {
        int baseA = (argb >>> 24) & 0xFF;
        if (baseA == 0 || alpha <= 0)
        {
            return argb & 0x00FFFFFF;
        }
        int outA = (baseA * alpha) / 255;


        if (outA < 4)
        {
            outA = 4;
        } else if (outA > 255)
        {
            outA = 255;
        }
        return (outA << 24) | (argb & 0x00FFFFFF);
    }

    private static final int drawGlitchFrame(
            GuiGraphics gui,
            Font font,
            EndOfSrpPlusNameClass$$Lambda$0.Frame frame,
            double t,
            float anchorX,
            float anchorY,
            float zOffset,
            float scale,
            boolean centered,
            int alpha)
    {
        if (font == null || frame == null)
        {
            return 0;
        }
        String fullStr = new String(frame.chars);
        int totalW = font.width(fullStr);

        float shakeScale = (scale > 1.5F) ? 1.0F : 0.45F;
        float jx = (float) (Math.sin(t * 97.1D) * Math.cos(t * 53.7D)) * frame.shakeAmp * shakeScale;
        float jy = (float) (Math.cos(t * 89.3D) * Math.sin(t * 71.9D)) * frame.shakeAmp * shakeScale;

        drawingGlitch = true;
        try
        {
            gui.flush();
            RenderSystem.disableDepthTest();
            RenderSystem.enableBlend();
            RenderSystem.defaultBlendFunc();
            RenderSystem.setShaderColor(1.0F, 1.0F, 1.0F, 1.0F);

            PoseStack pose = gui.pose();
            pose.pushPose();

            int startX = centered ? (-totalW / 2) : 0;
            int drawX = startX;
            int drawY = -4;
            float bottomY = drawY + font.lineHeight;

            pose.translate(anchorX + jx + startX, anchorY + jy + bottomY, zOffset);
            pose.scale(scale, scale, 1.0F);
            pose.translate(-startX, -bottomY, 0.0F);
            boolean anyGarbled = frame.globalGlitchBurst;

            for (int i = 0; i < frame.chars.length; i++)
            {
                String s = String.valueOf(frame.chars[i]);
                int cw = font.width(s);

                if (frame.isGarbled[i])
                {
                    anyGarbled = true;
                    float gx = (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(frame.jitterStep * 29L + i * 31L) - 0.5F) * 2.2F;
                    float gy = (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(frame.jitterStep * 37L + i * 17L) - 0.5F) * 2.0F;
                    float rgbSplit = 1.1F + EndOfSrpPlusNameClass$$Lambda$0.hashFloat(frame.jitterStep * 43L + i) * 1.4F;

                    pose.pushPose();
                    pose.translate(gx - rgbSplit, gy + 0.4F, 0.0F);
                    drawGlyphImmediate(gui, font, s, drawX, drawY, applyAlpha(COLOR_GLITCH_CYAN, alpha));
                    pose.popPose();

                    pose.pushPose();
                    pose.translate(gx + rgbSplit, gy - 0.4F, 0.0F);
                    drawGlyphImmediate(gui, font, s, drawX, drawY, applyAlpha(COLOR_GLITCH_RED, alpha));
                    pose.popPose();

                    pose.pushPose();
                    pose.translate(gx, gy, 0.0F);
                    drawGlyphImmediate(gui, font, s, drawX, drawY, applyAlpha(frame.colors[i], alpha));
                    pose.popPose();
                } else
                {
                    drawGlyphImmediate(gui, font, s, drawX, drawY, applyAlpha(frame.colors[i], alpha));

                    if (frame.isChineseCursed[i])
                    {
                        long curseTick = (long) (t * 6.0D);
                        float charCenterX = drawX + cw * 0.5F;
                        float[] dyOffsets = {-5.2F, -9.0F, -12.6F, 5.8F, 9.2F};
                        for (int m = 0; m < dyOffsets.length; m++)
                        {
                            long seed = i * 97L + m * 31L + (m == 2 || m == 4 ? curseTick * 13L : 0L);
                            String mark = String.valueOf(EndOfSrpPlusNameClass$$Lambda$0.tibetanChar(seed));
                            int mw = font.width(mark);
                            float ox = (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(seed + 7L) - 0.5F) * 2.4F;
                            float mScale = (m == 2 || m == 4) ? 0.44F : 0.54F;
                            int mCol = applyAlpha((m == 2 || m == 4) ? COLOR_CURSE_BLOOD : COLOR_CURSE_YELLOW, alpha);

                            pose.pushPose();
                            pose.translate(charCenterX + ox, drawY + dyOffsets[m], 0.0F);
                            pose.scale(mScale, mScale, 1.0F);
                            drawGlyphImmediate(gui, font, mark, -mw / 2, 0, mCol);
                            pose.popPose();
                        }
                    }
                }
                drawX += cw;
            }

            if (anyGarbled)
            {
                int bars = frame.globalGlitchBurst ? 4 : 2;
                for (int b = 0; b < bars; b++)
                {
                    long bs = frame.jitterStep * 61L + b * 23L;
                    int bx1 = startX - 4 + (int) (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 1L) * (totalW * 0.55F));
                    int bw = 8 + (int) (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 2L) * (totalW * 0.55F));
                    int by = drawY - 3 + (int) (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 3L) * 14.0F);
                    int bh = 1 + (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 4L) > 0.7F ? 1 : 0);
                    int rawCol = (EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 5L) > 0.55F) ? 0xBBFF1818
                            : ((EndOfSrpPlusNameClass$$Lambda$0.hashFloat(bs + 6L) > 0.5F) ? 0xCC000000 : 0x88FFFFFF);
                    gui.fill(bx1, by, bx1 + bw, by + bh, applyAlpha(rawCol, alpha));
                }
            }

            pose.popPose();
            RenderSystem.disableDepthTest();
            gui.bufferSource().endBatch();
            RenderSystem.setShaderColor(1.0F, 1.0F, 1.0F, 1.0F);
        } finally
        {
            drawingGlitch = false;
        }
        return Math.round(totalW * scale);
    }





    private static final void drawGlyphImmediate(GuiGraphics gui, Font font, String text, int x, int y, int argb)
    {
        font.drawInBatch(
                text,
                (float) x,
                (float) y,
                argb,
                true,
                gui.pose().last().pose(),
                gui.bufferSource(),
                Font.DisplayMode.NORMAL,
                0,
                15728880,
                font.isBidirectional());
    }

    private static final boolean containsGlitchMarker(FormattedCharSequence seq)
    {
        if (seq == null)
        {
            return false;
        }
        MarkerDetector detector = new MarkerDetector();
        seq.accept(detector);
        return detector.matched;
    }

    private static final class MarkerDetector implements FormattedCharSink
    {
        private boolean sawZeroWidthSpace;
        boolean matched;

        @Override
        public final boolean accept(int positionInCurrentSequence, Style style, int codePoint)
        {
            if (codePoint == 0x200B)
            {
                this.sawZeroWidthSpace = true;
                return true;
            }
            if (this.sawZeroWidthSpace && codePoint == 0x200D)
            {
                this.matched = true;
                return false;
            }
            this.sawZeroWidthSpace = false;
            return true;
        }
    }

    private static final class GlitchNameTooltipComponent implements ClientTooltipComponent
    {
        static final GlitchNameTooltipComponent INSTANCE = new GlitchNameTooltipComponent();

        @Override
        public final int getHeight()
        {
            return 26;
        }

        @Override
        public final int getWidth(Font font)
        {
            if (font == null)
            {
                return 198;
            }
            EndOfSrpPlusNameClass$$Lambda$0.Frame frame = EndOfSrpPlusNameClass$$Lambda$0.getLiveNameFrame();
            int liveW = font.width(new String(frame.chars));
            int enW = font.width(EndOfSrpPlusNameClass$$Lambda$0.EN_TITLE);
            int cnW = font.width(EndOfSrpPlusNameClass$$Lambda$0.CN_TITLE);
            return Math.round(Math.max(liveW, Math.max(enW, cnW)) * GLITCH_NAME_SCALE) + 6;
        }

        @Override
        public final void renderText(Font font, int mouseX, int mouseY, Matrix4f matrix, MultiBufferSource.BufferSource bufferSource)
        {

        }

        @Override
        public final void renderImage(Font font, int x, int y, GuiGraphics gui)
        {
            double t = EndOfSrpPlusNameClass$$Lambda$0.globalSeconds();
            EndOfSrpPlusNameClass$$Lambda$0.Frame frame = EndOfSrpPlusNameClass$$Lambda$0.getLiveNameFrame();
            drawGlitchFrame(gui, font, frame, t, (float) x + 2.0F, (float) y + 8.0F + font.lineHeight,
                    0.0F, GLITCH_NAME_SCALE, false, 255);
        }
    }

    private static final long findFieldOffset(Class<?> owner, Class<?> type, String srg, String mcp)
    {
        String[] names = srg.equals(mcp) ? new String[]{srg} : new String[]{srg, mcp};
        for (Class<?> c = owner; c != null && c != Object.class; c = c.getSuperclass())
        {
            Field[] declared = boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(c);
            for (String name : names)
            {
                Field field = null;
                for (Field candidate : declared)
                {
                    if (name.equals(candidate.getName()))
                    {
                        field = candidate;
                        break;
                    }
                }
                if (field == null)
                {
                    continue;
                }
                int modifiers = field.getModifiers();
                if (field.getType() != type || Modifier.isStatic(modifiers) || Modifier.isVolatile(modifiers)
                        || (type == int.class && Modifier.isFinal(modifiers)))
                {
                    throw new IllegalStateException("Unexpected GUI field layout: " + field);
                }
                return boot_DirectMemory$$Lambda$0.directObjectFieldOffset(field);
            }
        }
        LOGGER.error("[end_of_srp_plus] Missing GUI field {}.{} ({})", owner.getName(), srg, mcp);
        return INVALID_FIELD_OFFSET;
    }

    private static final ItemStack readGuiLastHighlight(Gui gui)
    {
        if (gui == null || GUI_LAST_HIGHLIGHT_OFFSET == INVALID_FIELD_OFFSET)
        {
            return ItemStack.EMPTY;
        }
        Object val = boot_DirectMemory$$Lambda$0.directGetReference(gui, GUI_LAST_HIGHLIGHT_OFFSET);
        return val instanceof ItemStack ? (ItemStack) val : ItemStack.EMPTY;
    }

    private static final int readGuiHighlightTimer(Gui gui)
    {
        if (gui == null || GUI_HIGHLIGHT_TIMER_OFFSET == INVALID_FIELD_OFFSET)
        {
            return 0;
        }
        return boot_DirectMemory$$Lambda$0.directGetObjInt(gui, GUI_HIGHLIGHT_TIMER_OFFSET);
    }

    private static final void writeGuiHighlightTimer(Gui gui, int value)
    {
        if (gui == null || GUI_HIGHLIGHT_TIMER_OFFSET == INVALID_FIELD_OFFSET)
        {
            return;
        }
        boot_DirectMemory$$Lambda$0.directPutObjInt(gui, GUI_HIGHLIGHT_TIMER_OFFSET, value);
    }

    private static final ItemStack readTooltipStack(GuiGraphics gui)
    {
        if (gui == null || GUIGRAPHICS_TOOLTIP_STACK_OFFSET == INVALID_FIELD_OFFSET)
        {
            return ItemStack.EMPTY;
        }
        Object val = boot_DirectMemory$$Lambda$0.directGetReference(gui, GUIGRAPHICS_TOOLTIP_STACK_OFFSET);
        return val instanceof ItemStack ? (ItemStack) val : ItemStack.EMPTY;
    }

    private static final FormattedCharSequence readClientTextTooltipSeq(ClientTextTooltip tip)
    {
        if (tip == null || CLIENT_TEXT_TOOLTIP_TEXT_OFFSET == INVALID_FIELD_OFFSET)
        {
            return null;
        }

        Object val = boot_DirectMemory$$Lambda$0.directGetReferenceVolatile(tip, CLIENT_TEXT_TOOLTIP_TEXT_OFFSET);
        return val instanceof FormattedCharSequence ? (FormattedCharSequence) val : null;
    }

    public static final class ItemExtensions implements IClientItemExtensions
    {
        private LocalPlayer animationPlayer;
        private GuardMotion rightMotion = new GuardMotion();
        private GuardMotion leftMotion = new GuardMotion();
        private RendererEndOfSrpPlusClass$$Lambda$0 renderer;

        @Override
        public final BlockEntityWithoutLevelRenderer getCustomRenderer()
        {
            if (this.renderer == null)
            {
                this.renderer = new RendererEndOfSrpPlusClass$$Lambda$0();
            }
            return this.renderer;
        }

        @Override
        public final HumanoidModel.ArmPose getArmPose(LivingEntity entity, InteractionHand hand, ItemStack stack)
        {
            if (!entity.isUsingItem() || entity.getUsedItemHand() != hand)
            {
                return null;
            }
            return entity.getTicksUsingItem() >= 0 ? HumanoidModel.ArmPose.BLOCK : HumanoidModel.ArmPose.ITEM;
        }

        @Override
        public final boolean applyForgeHandTransform(
                PoseStack poseStack,
                LocalPlayer player,
                HumanoidArm arm,
                ItemStack itemInHand,
                float partialTick,
                float equipProcess,
                float swingProcess)
        {
            if (this.animationPlayer != player)
            {
                this.animationPlayer = player;
                this.rightMotion = new GuardMotion();
                this.leftMotion = new GuardMotion();
            }
            boolean usingThis = player.isUsingItem() && player.getUseItem() == itemInHand;
            boolean blocking = usingThis && player.getTicksUsingItem() >= 0;
            GuardMotion motion = arm == HumanoidArm.RIGHT ? this.rightMotion : this.leftMotion;
            float guard = GuardMotion.update(motion, (double) player.tickCount + (double) partialTick, blocking);
            if (!blocking && guard <= 0.001F)
            {
                return false;
            }

            int side = arm == HumanoidArm.RIGHT ? 1 : -1;
            float swing = usingThis ? 0.0F : swingProcess * (1.0F - guard);
            float swingSin = Mth.sin(Mth.sqrt(swing) * (float) Math.PI);

            poseStack.translate(
                    (float) side * -0.4F * swingSin,
                    0.2F * Mth.sin(Mth.sqrt(swing) * (float) Math.PI * 2.0F),
                    -0.2F * Mth.sin(swing * (float) Math.PI));

            float arc = 0.16F * Mth.sin(guard * (float) Math.PI);
            poseStack.translate(0.0F, 0.3F * guard + arc, -0.15F * guard);

            float lowered = equipProcess + (1.0F - equipProcess) * guard;
            poseStack.translate((float) side * 0.56F, -0.52F - lowered * 0.6F, -0.72F);
            Quaternionf targetRot = new Quaternionf().rotationXYZ(
                    4.6F, (float) side * 0.26000002F, (float) side * -4.9199996F);
            poseStack.mulPose(new Quaternionf().slerp(targetRot, guard));
            double shiftX = side > 0 ? -0.2599999994039536D : 0.15999999940395354D;
            poseStack.translate(
                    shiftX * (double) guard,
                    0.23000000059604647D * (double) guard,
                    0.6000000238418579D * (double) guard);

            poseStack.mulPose(Axis.YP.rotationDegrees(
                    (float) side * (45.0F - 20.0F * Mth.sin(swing * swing * (float) Math.PI))));
            poseStack.mulPose(Axis.ZP.rotationDegrees((float) side * swingSin * -20.0F));
            poseStack.mulPose(Axis.XP.rotationDegrees(swingSin * -80.0F));
            poseStack.mulPose(Axis.YP.rotationDegrees((float) (side * -45)));
            return true;
        }
    }

    private static final class GuardMotion
    {
        private double lastTime = Double.NaN;
        private double amount;

        private static final float update(GuardMotion self, double time, boolean blocking)
        {
            if (Double.isNaN(self.lastTime) || time < self.lastTime || time - self.lastTime > 10.0D)
            {
                self.amount = 0.0D;
                self.lastTime = time;
            }
            double dt = time - self.lastTime;
            self.lastTime = time;
            double target = blocking ? 1.0D : 0.0D;
            self.amount = target + (self.amount - target) * Math.exp(-dt / (blocking ? 1.4D : 1.8D));
            if (!blocking && self.amount < 0.001D)
            {
                self.amount = 0.0D;
            }
            return (float) self.amount;
        }
    }
}
