package javax.auper.endofsrparasites;

import javax.auper.endofsrparasites.interceptor.ReflectionInterceptor$$Lambda$0;

import java.lang.reflect.Field;
import java.util.Iterator;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;
import net.minecraft.util.Mth;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.LivingEntity;
import net.minecraft.world.level.entity.EntityInLevelCallback;
import net.minecraft.world.entity.ai.attributes.AttributeInstance;










public final class EngenderHooks$$Lambda$0
{
   private EngenderHooks$$Lambda$0()
   {
   }


   private static final Map<UUID, Long> LAST_KARMA_TICK = new ConcurrentHashMap<>();






   private static final Map<UUID, Float> KARMA_REFERENCE = new ConcurrentHashMap<>();
   private static final Map<UUID, Float> KARMA_FALLBACK = new ConcurrentHashMap<>();




   private static final float referenceOf(LivingEntity entity)
   {
      Float historical = KARMA_REFERENCE.get(entity.getUUID());
      return historical == null ? entity.getMaxHealth()
            : Math.max(historical.floatValue(), entity.getMaxHealth());
   }


   private static final void bumpReference(LivingEntity entity)
   {
      float trueHp=AvatarAbsoluteDamageClass$$Lambda$0.get(entity),reported=entity.getHealth();
      float observed = Math.max(entity.getMaxHealth(),trueHp>0?Math.min(trueHp,reported):reported);
      KARMA_REFERENCE.merge(entity.getUUID(), Float.valueOf(observed),
            new java.util.function.BiFunction<Float, Float, Float>()
            {
               @Override
               public final Float apply(Float existing, Float incoming)
               {
                  return Float.valueOf(Math.max(existing.floatValue(), incoming.floatValue()));
               }
            });
   }

   static final void syncKarma(LivingEntity entity,float amount,float reference)
   {
      setKarmaPollution(entity,amount);
      KARMA_REFERENCE.put(entity.getUUID(),reference);
      if(entity!=null&&amount>0.0F)
      {
         float capped=Math.max(0.0F,karmaCappedHealth(entity,reference));
         HealthFieldAnalyser$$Lambda$0.writeHealth(entity,capped);
      }
   }
   static final float referenceValue(LivingEntity entity)
   {return referenceOf(entity);}
   static final float getKarmaPollution(LivingEntity entity)
   {
      float fallback = 0.0F;
      try
      {
         UUID id = entity.getUUID();
         if (id != null) fallback = KARMA_FALLBACK.getOrDefault(id, 0.0F);
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:86", ignored); }
      try
      {
         AttributeInstance instance = entity.getAttribute(TranscenMod$$Lambda$0.KARMA);
         return instance == null ? fallback : Math.max((float) instance.getBaseValue(), fallback);
      } catch (RuntimeException stillConstructing)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:92", stillConstructing); 

         return fallback;
      }
   }

   private static final java.util.Set<Class<?>> KARMA_MISSING = java.util.concurrent.ConcurrentHashMap.newKeySet();


   private static final void warnMissingKarma(LivingEntity entity)
   {
      if (KARMA_MISSING.add(entity.getClass()))
      {
      }
   }

   private static final void setKarmaPollution(LivingEntity entity, float value)
   {
      float clamped = Math.max(0.0F, value);
      try
      {
         UUID id = entity.getUUID();
         if (id != null)
         {
            if (clamped <= 0.0F) KARMA_FALLBACK.remove(id);
            else KARMA_FALLBACK.put(id, clamped);
         }
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:120", ignored); }
      try
      {
         AttributeInstance instance = entity.getAttribute(TranscenMod$$Lambda$0.KARMA);
         if (instance != null)
         {
            instance.setBaseValue(clamped);
         }
      } catch (RuntimeException ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:129", ignored); 

      }
   }



   private static final void applyKarmaHit(LivingEntity entity)
   {applyKarmaHit(entity,Math.max(Math.max(entity.getMaxHealth(),custom_getHealthOf(entity))/99F,1F));}

   static final void applyKarmaHit(LivingEntity entity,float suppliedAmount)
   {
      if (entity == null)
      {
         return;
      }
      float karmaBefore = getKarmaPollution(entity);
      float beforeHp = custom_getHealthOf(entity);
      if (Float.isNaN(beforeHp) || (beforeHp <= 0.0F && karmaBefore <= 0.0F && !isForcedDead(entity)))
      {
         float reported = entity.getHealth();
         if (!Float.isNaN(reported) && reported > 0.0F) beforeHp = reported;
      }
      if (karmaBefore <= 0.0F && AvatarAbsoluteDamageClass$$Lambda$0.get(entity) <= 0.0F && !isForcedDead(entity))
      {
         if (beforeHp > 0.0F && entity.isAlive()) AvatarAbsoluteDamageClass$$Lambda$0.set(entity, beforeHp);
      }
      bumpReference(entity);
      verifyClassIdentity(entity);
      float amount = suppliedAmount;
      float budget = Math.max(entity.getMaxHealth(), referenceOf(entity));
      float targetHp = Math.max(0.0F, beforeHp - amount);

      float neededKarma = Math.max(karmaBefore + amount, budget - targetHp);
      setKarmaPollution(entity, neededKarma);
      diag("KARMA", entity.getClass().getName() + " uuid=" + entity.getUUID()
            + " karma=" + karmaBefore + " to " + getKarmaPollution(entity)
            + " amount=" + amount + " ref=" + referenceOf(entity)
            + " hp=" + entity.getHealth() + " trueHp=" + AvatarAbsoluteDamageClass$$Lambda$0.get(entity)
            + " hidden=" + entity.getClass().isHidden() + " removed=" + entity.isRemoved());
      LAST_KARMA_TICK.put(entity.getUUID(), entity.level().getGameTime());

      AvatarAbsoluteDamageClass$$Lambda$0.set(entity, targetHp);
      if (entity instanceof net.minecraft.server.level.ServerPlayer)
      {
         net.minecraft.server.level.ServerPlayer serverPlayer = (net.minecraft.server.level.ServerPlayer) entity;
         AttributeInstance instance = entity.getAttribute(TranscenMod$$Lambda$0.KARMA);
         if (instance != null)
         {
            serverPlayer.connection.send(
                  new net.minecraft.network.protocol.game.ClientboundUpdateAttributesPacket(
                        entity.getId(), java.util.List.of(instance)));
         }
      }
   }


   private static final void decayKarmaPollution(LivingEntity entity)
   {

   }






   private static final long karmaIdleTicks(LivingEntity entity, float pollution)
   {
      float ratio = entity.getMaxHealth() <= 0.0F ? 0.0F : pollution / entity.getMaxHealth();
      if (ratio < 0.2F)
      {
         return 6L;
      }
      if (ratio < 0.4F)
      {
         return 20L;
      }
      if (ratio < 0.6F)
      {
         return 60L;
      }
      if (ratio < 0.8F)
      {
         return 200L;
      }
      return 400L;
   }

   private static final float karmaCappedHealth(LivingEntity entity, float health)
   {
      if (entity == null)
      {
         return health;
      }
      float budget = Math.max(entity.getMaxHealth(), referenceOf(entity));
      float cap = budget - getKarmaPollution(entity);


      return Math.min(health, cap);
   }


   static final float clampHealth(LivingEntity entity, float health)
   {
      if(AllReturnClass$$Lambda$0.transcenAnnihilateAllMode&&entity!=null&&!AllReturnClass$$Lambda$0.isAllReturnAttacker(entity))return 0.0F;
      if(getKarmaPollution(entity)<=0&&!isForcedDead(entity)&&!javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.transcenMarked(entity))return health;
      try
      {




         float effective = (health < 0.0F && !isForcedDead(entity))
               ? Math.max(entity.getMaxHealth(), referenceOf(entity))
               : health;
         return javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.transcenClampedHealth(entity, karmaCappedHealth(entity, effective));
      } catch (RuntimeException stillConstructing)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:253", stillConstructing); 
         return health;
      }
   }





   private static final Map<UUID, Long> FORCED_DEAD = new ConcurrentHashMap<>();

   private static final long FORCED_DEAD_GRACE_TICKS = 60L;

   static
   {
      TranscenHolderProtect$$Lambda$0.registerProtectedContainer(FORCED_DEAD);
      TranscenHolderProtect$$Lambda$0.registerProtectedContainer(KARMA_REFERENCE);
      TranscenHolderProtect$$Lambda$0.registerProtectedContainer(KARMA_FALLBACK);
      TranscenHolderProtect$$Lambda$0.registerProtectedContainer(LAST_KARMA_TICK);
   }








   private static final boolean ENGENDER_DEBUG = Boolean.getBoolean("lessiertranscen.debug");


   private static final void forcedLog(String message)
   {
      if (!ENGENDER_DEBUG) return;
      try
      {
         java.nio.file.Files.writeString(
               new java.io.File(System.getProperty("user.dir", "."), "engendersans-forced.log").toPath(),
               message + System.lineSeparator(), java.nio.charset.StandardCharsets.UTF_8,
               java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:286", ignored); 

      }
   }

   private static final String snapshot(LivingEntity entity)
   {
      return "health=" + entity.getHealth()
            + " maxHealth=" + entity.getMaxHealth()
            + " trueSlot=" + AvatarAbsoluteDamageClass$$Lambda$0.get(entity)
            + " isDeadOrDying=" + entity.isDeadOrDying()
            + " isAlive=" + entity.isAlive()
            + " isRemoved=" + entity.isRemoved()
            + " karma=" + getKarmaPollution(entity)
            + " reference=" + referenceOf(entity);
   }

   static final void forceDeath(LivingEntity entity)
   {
      if (entity == null || entity.level() == null)
      {
         return;
      }
      Long registered = FORCED_DEAD.putIfAbsent(entity.getUUID(),
            Long.valueOf(entity.level().getGameTime() + FORCED_DEAD_GRACE_TICKS));
      if (registered == null)
      {
         forcedLog("REGISTER " + entity.getClass().getSimpleName() + " " + snapshot(entity)
               + " grace=" + FORCED_DEAD_GRACE_TICKS + " tick=" + entity.level().getGameTime());
      }
   }



   private static final ThreadLocal<Object> CURRENT_ENTITY = new ThreadLocal<>();

   public static final void enterRewritten(Object self)
   {
      CURRENT_ENTITY.set(self);
   }

   public static final float clampCurrent(float reported)
   {
      Object self = CURRENT_ENTITY.get();
      return self instanceof LivingEntity ? clampHealth((LivingEntity) self, reported) : javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.transcenHud(self,reported);
   }

   public static final boolean deadCurrent(boolean reported)
   {
      Object self = CURRENT_ENTITY.get();
      if (AllReturnClass$$Lambda$0.transcenAnnihilateAllMode && self instanceof LivingEntity && !AllReturnClass$$Lambda$0.isAllReturnAttacker(self))
      {
         return true;
      }
      return reported || (self instanceof LivingEntity && isForcedDead((LivingEntity) self));
   }



   private static final java.util.Map<java.util.UUID, Class<?>> ORIGINAL_CLASS =
         new java.util.concurrent.ConcurrentHashMap<>();
   private static final java.util.Map<java.util.UUID, Long> HIDDEN_LOG_TICK =
         new java.util.concurrent.ConcurrentHashMap<>();

   private static final void hiddenLog(String message)
   {
      if (!ENGENDER_DEBUG) return;
      try
      {
         java.io.File dir = new java.io.File(System.getProperty("user.dir", "."));
         java.nio.file.Files.writeString(new java.io.File(dir, "engendersans-hidden.log").toPath(),
               message + System.lineSeparator(), java.nio.charset.StandardCharsets.UTF_8,
               java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:360", ignored); 

      }
   }

   private static final java.util.Map<String, Long> DIAG_LAST = new java.util.concurrent.ConcurrentHashMap<>();


   private static final void diag(String key, String message)
   {
      if (!ENGENDER_DEBUG) return;
      try
      {
         long now = System.currentTimeMillis();
         Long last = DIAG_LAST.get(key);
         if (last != null && now - last.longValue() < 500L)
         {
            return;
         }
         DIAG_LAST.put(key, Long.valueOf(now));
         java.nio.file.Files.writeString(
               new java.io.File(System.getProperty("user.dir", "."), "engendersans-diag.log").toPath(),
               key + " | " + message + System.lineSeparator(),
               java.nio.charset.StandardCharsets.UTF_8,
               java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:386", ignored); 
      }
   }


   private static final Class<?> effectiveClass(Object self)
   {
      if (self == null)
      {
         return null;
      }
      Class<?> type = self.getClass();
      while (type != null && type.isHidden())
      {
         type = type.getSuperclass();
      }
      return type;
   }





   private static final void verifyClassIdentity(LivingEntity entity)
   {
      if (entity == null)
      {
         return;
      }
      Class<?> now = entity.getClass();
      if (!now.isHidden())
      {
         ORIGINAL_CLASS.putIfAbsent(entity.getUUID(), now);
      }
      Class<?> before = ORIGINAL_CLASS.putIfAbsent(entity.getUUID(), now);
      boolean swapped = now.isHidden() || (before != null && before != now);
      if (!swapped)
      {
         return;
      }
      long gameTime = entity.level() == null ? 0L : entity.level().getGameTime();
      Long last = HIDDEN_LOG_TICK.get(entity.getUUID());
      if (last == null || gameTime - last.longValue() > 40L)
      {
         HIDDEN_LOG_TICK.put(entity.getUUID(), Long.valueOf(gameTime));
         hiddenLog("SWAP " + entity.getUUID() + " before=" + (before == null ? "?" : before.getName())
               + " after=" + now.getName() + " hidden=" + now.isHidden()
               + " base=" + (effectiveClass(entity) == null ? "?" : effectiveClass(entity).getName()));
      }


      if (now.isHidden())
      {
         restoreClassPointer(entity);
      }



   }






   public static final java.lang.invoke.MethodHandles.Lookup defineHiddenLookupIntercepted(Object receiver,byte[] bytes,boolean nestmate,Object[] options)
   {
      try
      {
         java.lang.invoke.MethodHandles.Lookup lookup=(java.lang.invoke.MethodHandles.Lookup)receiver;
         Class<?> base=Class.forName(superNameOf(bytes).replace('/','.'),false,lookup.lookupClass().getClassLoader());
         if(LivingEntity.class.isAssignableFrom(base))return java.lang.invoke.MethodHandles.privateLookupIn(base,lookup);
         java.lang.invoke.MethodHandles.Lookup.ClassOption[] typed=java.util.Arrays.copyOf(options,options.length,java.lang.invoke.MethodHandles.Lookup.ClassOption[].class);
         return lookup.defineHiddenClass(bytes,nestmate,typed);
      }catch(IllegalAccessException|ClassNotFoundException failure)
      {throw new IllegalStateException(failure);}
   }
   public static final Object invokeIntercepted(java.lang.reflect.Method method,Object target,Object[] arguments) throws java.lang.IllegalAccessException,java.lang.reflect.InvocationTargetException
   {
      return ReflectionInterceptor$$Lambda$0.invoke(method,target,arguments);
   }
   public static final float absorbKarmaDamage(LivingEntity entity,net.minecraft.world.damagesource.DamageSource source,float amount)
   {
      if(source.is(javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.SUPER_DAMAGE))return amount;
      float absorbed=Math.min(getKarmaPollution(entity),Math.max(0,amount));if(absorbed>0)setKarmaPollution(entity,getKarmaPollution(entity)-absorbed);return amount-absorbed;
   }
   private static final Class<?> defineHiddenIntercepted(Object lookup, byte[] bytes, boolean nestmate, Object[] options)
   {
      try
      {
         String base = superNameOf(bytes);
         String dumpName = "hidden-" + System.currentTimeMillis() + "-" + base.replace('/', '.') + ".class";
         java.io.File dir = new java.io.File(System.getProperty("user.dir", "."),
               "engendersans-hidden-classes");
         dir.mkdirs();
         java.nio.file.Files.write(new java.io.File(dir, dumpName).toPath(), bytes);
         hiddenLog("INTERCEPTED defineHiddenClass base=" + base + " bytes=" + bytes.length + " dump=" + dumpName);
         ClassLoader loader = lookup instanceof java.lang.invoke.MethodHandles.Lookup
               ? ((java.lang.invoke.MethodHandles.Lookup) lookup).lookupClass().getClassLoader()
               : Thread.currentThread().getContextClassLoader();
         return Class.forName(base.replace('/', '.'), false, loader);
      } catch (Throwable failure)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:488", failure); 
         hiddenLog("INTERCEPTED defineHiddenClass failed: " + failure);
         throw new IllegalStateException("hidden class definition denied", failure);
      }
   }








   private static final boolean restoreClassPointer(Object self)
   {
      if (self == null)
      {
         return false;
      }
      Class<?> now = self.getClass();
      Class<?> base = effectiveClass(self);
      if (base == null || base == now)
      {
         return false;
      }
      try
      {
         com.sun.management.HotSpotDiagnosticMXBean bean=java.lang.management.ManagementFactory.getPlatformMXBean(com.sun.management.HotSpotDiagnosticMXBean.class);
         if(!Boolean.parseBoolean(bean.getVMOption("UseCompressedClassPointers").getValue()))return false;
         for(Field field:javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0.getDeclaredFieldsBypass(now))if(!java.lang.reflect.Modifier.isStatic(field.getModifiers()))return false;
         Object sample = baseSample(base, self);
         if (sample == null)
         {
            hiddenLog("RESTORE sample-null base=" + base.getName() + " self=" + now.getName());
            return false;
         }
         int baseKlass = boot_DirectMemory$$Lambda$0.directGetObjInt(sample, javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0.oopDesc_compressed_klass_offset);
         boot_DirectMemory$$Lambda$0.directPutObjInt(self, javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0.oopDesc_compressed_klass_offset, baseKlass);
         boolean ok = self.getClass() == base;
         hiddenLog("RESTORE " + self.getClass().getName() + " to " + base.getName() + " ok=" + ok);
         return ok;
      } catch (Throwable failure)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:530", failure); 
         hiddenLog("RESTORE failed: " + failure);
         return false;
      }
   }


   private static final Object baseSample(Class<?> base, Object self)
   {
      if (self instanceof LivingEntity)
      {
         LivingEntity living = (LivingEntity) self;
         if (living.level() instanceof net.minecraft.server.level.ServerLevel)
         {
            net.minecraft.server.level.ServerLevel serverLevel = (net.minecraft.server.level.ServerLevel) living.level();
            try
            {
               for (net.minecraft.world.entity.Entity candidate : serverLevel.getAllEntities())
               {
                  if (candidate.getClass() == base)
                  {
                     return candidate;
                  }
               }
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:555", ignored); 
            }
         }
      }
      try
      {
         return boot_DirectMemory$$Lambda$0.directAllocateInstance(base);
      } catch (Throwable failure)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:563", failure); 
         hiddenLog("RESTORE sample-failed base=" + base.getName() + " cause=" + failure);
         return null;
      }
   }


   private static final String superNameOf(byte[] bytes)
   {
      int at = 8;
      int count = ((bytes[at] & 0xFF) << 8) | (bytes[at + 1] & 0xFF);
      at += 2;
      String[] utf8 = new String[count];
      int[] classNameIndex = new int[count];
      for (int i = 1; i < count; i++)
      {
         int tag = bytes[at] & 0xFF;
         at++;
         switch (tag)
         {
            case 1: {
               int length = ((bytes[at] & 0xFF) << 8) | (bytes[at + 1] & 0xFF);
               at += 2;
               utf8[i] = new String(bytes, at, length, java.nio.charset.StandardCharsets.UTF_8);
               at += length;
               break;
            }
            case 7: {
               classNameIndex[i] = ((bytes[at] & 0xFF) << 8) | (bytes[at + 1] & 0xFF);
               at += 2;
               break;
            }
            case 8:
            case 16:
            case 19:
            case 20:
               at += 2;
               break;
            case 15:
               at += 3;
               break;
            case 3:
            case 4:
            case 9:
            case 10:
            case 11:
            case 12:
            case 17:
            case 18:
               at += 4;
               break;
            case 5:
            case 6:
               at += 8;
               i++;
               break;
            default:
               throw new IllegalStateException("unknown constant pool tag " + tag);
         }
      }
      int superIndex = ((bytes[at + 4] & 0xFF) << 8) | (bytes[at + 5] & 0xFF);
      int nameIndex = classNameIndex[superIndex];
      return utf8[nameIndex];
   }






   public static final void onEntityTick(Object self)
   {
      if (!(self instanceof LivingEntity))
      {
         return;
      }
      LivingEntity living = (LivingEntity) self;
      if (living.getClass().isHidden())
      {
         verifyClassIdentity(living);
      }




   }




   private static final float custom_getHealthReturn(float reported, Object self)
   {
      return self instanceof LivingEntity ? clampHealth((LivingEntity) self, reported) : reported;
   }

   static final boolean custom_isDeadOrDyingReturn(boolean reported, Object self)
   {
      return reported || (self instanceof LivingEntity && isDeadNow((LivingEntity) self));
   }

   static final boolean custom_isAliveReturn(boolean reported, Object self)
   {
      return reported && !(self instanceof LivingEntity && isDeadNow((LivingEntity) self));
   }

   private static final java.lang.invoke.MethodHandle NO_HANDLE;
   static
   {
      try
      {
         NO_HANDLE = java.lang.invoke.MethodHandles.constant(Object.class, null);
      } catch (Throwable failure)
      {
         throw new ExceptionInInitializerError(failure);
      }
   }
   private static final java.util.Map<Class<?>, java.lang.invoke.MethodHandle> GET_HEALTH_HANDLES = new TranscenWeakIdentityMap$$Lambda$0<>();
   private static final java.util.Map<Class<?>, java.lang.invoke.MethodHandle> DEAD_HANDLES = new TranscenWeakIdentityMap$$Lambda$0<>();
   private static final java.util.Map<Class<?>, java.lang.invoke.MethodHandle> ALIVE_HANDLES = new TranscenWeakIdentityMap$$Lambda$0<>();

   private static final java.lang.invoke.MethodHandle resolveHandle(
         java.util.Map<Class<?>, java.lang.invoke.MethodHandle> cache,
         Class<?> type, String official, String srg, Class<?> retType)
         {
      java.lang.invoke.MethodHandle handle = cache.computeIfAbsent(type,
            new java.util.function.Function<Class<?>, java.lang.invoke.MethodHandle>()
            {
               @Override
               public final java.lang.invoke.MethodHandle apply(Class<?> targetType)
               {
                  java.lang.invoke.MethodHandles.Lookup lookup = javax.auper.endofsrparasites.boot_AliceHotSpot$$Lambda$0.TRUSTED_LOOKUP;
                  java.lang.invoke.MethodType methodType = java.lang.invoke.MethodType.methodType(retType);
                  try
                  {
                     return lookup.findVirtual(targetType, srg, methodType);
                  } catch (Throwable ignored)
                  {
                     try
                     {
                        return lookup.findVirtual(targetType, official, methodType);
                     } catch (Throwable alsoIgnored)
                     { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:704", alsoIgnored); 
                        return NO_HANDLE;
                     }
                  }
               }
            });
      return handle == NO_HANDLE ? null : handle;
   }

   public static final float custom_getHealth(Object self)
   {
      if (self instanceof LivingEntity)
      {
         return custom_getHealthOf((LivingEntity) self);
      }
      if (self == null)
      {
         return 0.0F;
      }
      java.lang.invoke.MethodHandle handle = resolveHandle(GET_HEALTH_HANDLES, self.getClass(), "getHealth", "m_21223_", float.class);
      if (handle == null)
      {
         return 0.0F;
      }
      try
      {
         return javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.transcenHud(self, (float) handle.invoke(self));
      } catch (Throwable ignored)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:732", ignored); 
         return 0.0F;
      }
   }

   public static final boolean custom_isDeadOrDying(Object self) {
      if (self instanceof LivingEntity) {
         return custom_isDeadOrDyingOf((LivingEntity) self);
      }
      if (AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero(self)) {
         return true;
      }
      return TranscenPatch$$Lambda$0.transcenDead(self, originalBoolean(self, DEAD_HANDLES, "isDeadOrDying", "m_21224_", false));
   }

   public static final boolean custom_isAlive(Object self) {
      if (self instanceof LivingEntity) {
         return custom_isAliveOf((LivingEntity) self);
      }
      if (AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero(self)) {
         return false;
      }
      return TranscenPatch$$Lambda$0.transcenAlive(self, originalBoolean(self, ALIVE_HANDLES, "isAlive", "m_6084_", self != null));
   }

   private static final boolean originalBoolean(
         Object self, java.util.Map<Class<?>, java.lang.invoke.MethodHandle> cache,
         String official, String srg, boolean fallback)
         {
      if (self == null) return false;
      java.lang.invoke.MethodHandle handle = resolveHandle(cache, self.getClass(), official, srg, boolean.class);
      if (handle == null) return fallback;
      try
      {
         return (boolean) handle.invoke(self);
      } catch (Throwable failure)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:768", failure); 
         return fallback;
      }
   }
   private static final ThreadLocal<java.util.Set<LivingEntity>> TRANSCEN_READING=ThreadLocal.withInitial(new java.util.function.Supplier<java.util.Set<LivingEntity>>()
   {
      @Override
      public final java.util.Set<LivingEntity> get()
      {
         return java.util.Collections.newSetFromMap(new java.util.IdentityHashMap<LivingEntity, Boolean>());
      }
   });
   static final float custom_getHealthOf(LivingEntity entity)
   {
      if (AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero(entity)) {
         return 0.0F;
      }
      if(entity instanceof net.minecraft.server.level.ServerPlayer && ((net.minecraft.server.level.ServerPlayer) entity).gameMode==null)return AvatarAbsoluteDamageClass$$Lambda$0.get(entity);
      Float sansHealth = sansHealthOrNull(entity);
      if (sansHealth != null)
      {
         return sansHealth.floatValue();
      }
      if(getKarmaPollution(entity)<=0&&!isForcedDead(entity)&&!javax.auper.endofsrparasites.AvatarAbsoluteDamageClass$$Lambda$0.transcenMarked(entity))
      {
         java.util.Set<LivingEntity> reading=TRANSCEN_READING.get();if(!reading.add(entity))return AvatarAbsoluteDamageClass$$Lambda$0.get(entity);
         try
         {return TranscenPatch$$Lambda$0.transcenReported(entity, entity.getHealth());}finally
         {reading.remove(entity);}
      }
      float trueHp = AvatarAbsoluteDamageClass$$Lambda$0.get(entity);
      if (trueHp <= 0.0F && !isForcedDead(entity))
      {

         float slot = entity.getHealth();
         if (slot > 0.0F)
         {
            return TranscenPatch$$Lambda$0.transcenReported(entity, clampHealth(entity, slot));
         }
      }
      return TranscenPatch$$Lambda$0.transcenReported(entity, clampHealth(entity, trueHp));
   }

   static final boolean custom_isDeadOrDyingOf(LivingEntity entity)
   {
      javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(entity);
      if (AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero(entity)) {
         return true;
      }
      return TranscenPatch$$Lambda$0.transcenDead(entity, isDeadNow(entity) || entity.isDeadOrDying());
   }

   static final boolean custom_isAliveOf(LivingEntity entity)
   {
      javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(entity);
      if (AvatarAbsoluteDamageClass$$Lambda$0.transcenForcedZero(entity)) {
         return false;
      }
      return TranscenPatch$$Lambda$0.transcenAlive(entity, !isDeadNow(entity) && entity.isAlive());
   }





   private static final Float sansHealthOrNull(LivingEntity entity)
   {
      javax.auper.endofsrparasites.boot_KlassptrAvatarClass$$Lambda$0.ensureAvatarKlass(entity);
      return null;
   }

   private static final boolean isDeadNow(LivingEntity entity)
   {
      if (AllReturnClass$$Lambda$0.transcenAnnihilateAllMode && entity != null && !AllReturnClass$$Lambda$0.isAllReturnAttacker(entity))
      {
         return true;
      }
      if (isForcedDead(entity))
      {
         return true;
      }
      Float sansHealth = sansHealthOrNull(entity);
      if (sansHealth != null)
      {
         return sansHealth.floatValue() <= 0.0F;
      }
      return getKarmaPollution(entity)>0&&AvatarAbsoluteDamageClass$$Lambda$0.get(entity)<=0.0F;
   }

   private static final boolean isForcedDead(LivingEntity entity)
   {
      return entity != null && FORCED_DEAD.containsKey(entity.getUUID());
   }


   static final void tickForcedDeaths(ServerLevel level)
   {
      if (FORCED_DEAD.isEmpty())
      {
         return;
      }
      long now = level.getGameTime();
      for (Iterator<Map.Entry<UUID, Long>> iterator = FORCED_DEAD.entrySet().iterator(); iterator.hasNext(); )
      {
         Map.Entry<UUID, Long> entry = iterator.next();
         if (now <= entry.getValue().longValue())
         {
            if (now % 5 == 0L)
            {
               Entity pending = level.getEntity(entry.getKey());
               forcedLog("TICK " + entry.getKey() + " leftTicks=" + (entry.getValue().longValue() - now)
                     + (pending instanceof LivingEntity ? " " + snapshot((LivingEntity) pending) : " not-found"));
            }
            continue;
         }
         Entity found = level.getEntity(entry.getKey());
         if (found == null)
         {
            if (now > entry.getValue().longValue() + 20L)
            {
               iterator.remove();
            }
            continue;
         }
         forcedLog("EXPIRE " + entry.getKey() + " found=true"
               + (found instanceof LivingEntity ? " " + snapshot((LivingEntity) found) : ""));
         if (found instanceof LivingEntity)
         {
            LivingEntity living = (LivingEntity) found;
            if (!living.isRemoved())
            {
               forceRemove(living);
               forcedLog("AFTER forceRemove " + entry.getKey() + " " + snapshot(living));
            }
         }
         iterator.remove();
      }
   }






   private static final void forceRemove(LivingEntity entity)
   {



      try
      {
         AvatarAbsoluteKillClass$$Lambda$0.transcenErase(entity);
      } catch (Throwable failure)
      { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("EngenderHooks.java:926", failure); 
         forcedLog("ERASE failed " + entity.getClass().getName() + " " + failure);
      }
   }

   static final void clearForcedDead(UUID id) {
      if (id != null) {
         FORCED_DEAD.remove(id);
      }
   }


   private static final void clearKarma(UUID id)
   {
      if (id == null)
      {
         return;
      }
      LAST_KARMA_TICK.remove(id);
      FORCED_DEAD.remove(id);
      KARMA_REFERENCE.remove(id);
      KARMA_FALLBACK.remove(id);
   }
}
