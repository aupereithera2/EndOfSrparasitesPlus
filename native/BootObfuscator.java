import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.IdentityHashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.Set;
import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.Handle;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.Type;
import org.objectweb.asm.commons.ClassRemapper;
import org.objectweb.asm.commons.SimpleRemapper;
import org.objectweb.asm.tree.AbstractInsnNode;
import org.objectweb.asm.tree.ClassNode;
import org.objectweb.asm.tree.FieldInsnNode;
import org.objectweb.asm.tree.FieldNode;
import org.objectweb.asm.tree.FrameNode;
import org.objectweb.asm.tree.IincInsnNode;
import org.objectweb.asm.tree.InsnList;
import org.objectweb.asm.tree.InsnNode;
import org.objectweb.asm.tree.IntInsnNode;
import org.objectweb.asm.tree.InvokeDynamicInsnNode;
import org.objectweb.asm.tree.JumpInsnNode;
import org.objectweb.asm.tree.LabelNode;
import org.objectweb.asm.tree.LdcInsnNode;
import org.objectweb.asm.tree.LookupSwitchInsnNode;
import org.objectweb.asm.tree.MethodInsnNode;
import org.objectweb.asm.tree.MethodNode;
import org.objectweb.asm.tree.TableSwitchInsnNode;
import org.objectweb.asm.tree.TryCatchBlockNode;
import org.objectweb.asm.tree.TypeInsnNode;
import org.objectweb.asm.tree.VarInsnNode;
import org.objectweb.asm.tree.analysis.Analyzer;
import org.objectweb.asm.tree.analysis.BasicInterpreter;
import org.objectweb.asm.tree.analysis.BasicValue;
import org.objectweb.asm.tree.analysis.Frame;
import org.objectweb.asm.tree.analysis.SimpleVerifier;





















public final class BootObfuscator {
    private static final String NAME_PREFIX = "jishengchongwudi";

    private static final Set<String> PRESERVED_METHODS = Set.of(
            "<init>",
            "<clinit>",
            "name",
            "initialize",
            "updateFramebufferSize",
            "setupMinecraftWindow",
            "positionWindow",
            "loadingOverlay",
            "updateModuleReads",
            "periodicTick",
            "getGLVersion",
            "handOff",
            "crash",
            "close",
            "run",
            "get",
            "toString",
            "equals",
            "hashCode"
    );

    private static final String[] DECOY_STRINGS = {
            "srp.hypervisor.ring0.boot",
            "net.minecraftforge.srparasites.KernelDriver",
            "com.sun.jna.NativeLibrary",
            "jdk.internal.misc.Unsafe.allocateInstance",
            "SRP-INVINCIBLE-V9999-KERNEL-LOCK",
            "assets/srparasites/models/entity/assim_enderman.json",
            "javax.crypto.spec.ChaCha20ParameterSpec",
            "org.spongepowered.asm.mixin.transformer.Proxy",
            "cpw.mods.modlauncher.TransformingClassLoader",
            "net.minecraft.server.MinecraftServer.tickServer",
            "srparasites:invincible_hypervisor_block",
            "java.lang.instrument.Instrumentation.retransformClasses",
            "META-INF/services/net.minecraftforge.fml.loading.ImmediateWindowProvider",
            "Windows\\System32\\drivers\\srp_ring0.sys",
            "SHA-512/256",
            "PBKDF2WithHmacSHA512",
            "AES/CBC/PKCS5Padding",
            "HmacSHA512",
            "lt.fake.decoy.key.0",
            "lt.fake.decoy.vault.1",
            "net/minecraftforge/srparasites/DecoyStageZero.class",
            "0.0000001% power of srp",
            "EntityAssimilatedHypervisor",
            "dispatchRingZeroSyscall"
    };

    private static final int RING_LEN = 128;
    private static final int POOL_CHUNK_LIMIT = 180;

    private BootObfuscator() {}

    public static final class ObfStats {
        public int vmMethods;
        public int vmRealInsns;
        public int vmDecoyInsns;
        public int vmCallTargets;
        public int indyCallsErased;
        public int strTableEntries;
        public int stringsDecA;
        public int stringsDecB;
        public int stringsDecC;
        public int constValueFieldsCleared;
        public int decoyStringsInjected;
        public int mbaConstsObfuscated;
        public int cffMethods;
        public int cffRealStates;
        public int cffBridgeStates;
        public int cffDecoyStates;
        public int cffTwoLevelDispatchers;
    }

    public static Map<String, String> buildMemberRemap(Map<String, byte[]> plaintextBootClasses, int[] nextCounterOut) {
        Map<String, String> remap = new LinkedHashMap<>();
        int counter = 1;
        List<String> sortedOwners = new ArrayList<>(plaintextBootClasses.keySet());
        Collections.sort(sortedOwners);
        for (String owner : sortedOwners) {
            byte[] raw = plaintextBootClasses.get(owner);
            ClassNode cn = new ClassNode();
            new ClassReader(raw).accept(cn, ClassReader.SKIP_DEBUG);
            for (FieldNode fn : cn.fields) {
                remap.put(owner + "." + fn.name, NAME_PREFIX + (counter++));
            }
            for (MethodNode mn : cn.methods) {
                if (PRESERVED_METHODS.contains(mn.name)) {
                    continue;
                }
                if (mn.name.startsWith("lambda$") || (mn.access & Opcodes.ACC_BRIDGE) != 0) {
                    continue;
                }
                remap.put(owner + "." + mn.name + mn.desc, NAME_PREFIX + (counter++));
            }
        }
        if (nextCounterOut != null && nextCounterOut.length > 0) {
            nextCounterOut[0] = counter;
        }
        return remap;
    }

    public static byte[] remapClassBytes(byte[] raw, SimpleRemapper remapper) {
        ClassReader cr = new ClassReader(raw);
        ClassWriter cw = new ClassWriter(0);
        cr.accept(new ClassRemapper(cw, remapper), ClassReader.SKIP_DEBUG);
        return cw.toByteArray();
    }

    private static final class ClassCryptoCtx implements BootMiniVm.StringVault {
        final String owner;
        final String ownerDot;
        final int ownerNameHash;
        final Random rng;
        final int[] nameCounter;

        final String ringField;
        final String sboxField;
        final String poolAField;
        final String poolBField;
        final String poolCField;
        final String strTabWordsField;
        final String strTabMetaField;

        final String initRingMethod;
        final String initSboxMethod;
        final String initStrTabMethod;
        final String decStrTabMethod;
        final String indyApiBsmMethod;
        final String decAMethod;
        final String decBMethod;
        final String decCMethod;


        final long ringSeed0;
        final long ringAddC;
        final long ringMul1;
        final long ringMul2;
        final int ringSh1;
        final int ringSh2;
        final int ringSh3;
        final int ringMix0;
        final int sboxSeedIdx;
        final int sboxSalt;
        final int strTabMul;
        final int strTabSalt;

        final int[] ringVals;
        final int[] sboxVals;

        final List<Long> poolA = new ArrayList<>();
        final List<Long> poolB = new ArrayList<>();
        final List<Long> poolC = new ArrayList<>();
        final List<String> poolInitMethods = new ArrayList<>();


        final List<Integer> strTabWords = new ArrayList<>();
        final List<Integer> strTabMeta = new ArrayList<>();
        final Map<String, Integer> strTabDedupe = new HashMap<>();


        final ClassLoader verifyLoader;
        final Map<String, String[]> csTrampolineMap = new LinkedHashMap<>();
        final List<MethodNode> csTrampolineMethods = new ArrayList<>();
        final Set<String> csTrampolineNames = new HashSet<>();

        ClassCryptoCtx(String owner, int[] nameCounter, ClassLoader verifyLoader) {
            this.owner = owner;
            this.ownerDot = owner.replace('/', '.');
            this.ownerNameHash = this.ownerDot.hashCode();
            this.nameCounter = nameCounter;
            this.verifyLoader = verifyLoader;
            long seed = ((long) owner.hashCode() << 32) ^ 0x7A41D92B63E8C51FL ^ System.nanoTime();
            this.rng = new Random(seed);

            this.ringField = freshName();
            this.sboxField = freshName();
            this.poolAField = freshName();
            this.poolBField = freshName();
            this.poolCField = freshName();
            this.strTabWordsField = freshName();
            this.strTabMetaField = freshName();

            this.initRingMethod = freshName();
            this.initSboxMethod = freshName();
            this.initStrTabMethod = freshName();
            this.decStrTabMethod = freshName();
            this.indyApiBsmMethod = freshName();
            this.decAMethod = freshName();
            this.decBMethod = freshName();
            this.decCMethod = freshName();

            this.ringSeed0 = rng.nextLong() | 1L;
            this.ringAddC = rng.nextLong() | 1L;
            this.ringMul1 = rng.nextLong() | 1L;
            this.ringMul2 = rng.nextLong() | 1L;
            this.ringSh1 = 23 + rng.nextInt(11);
            this.ringSh2 = 21 + rng.nextInt(11);
            this.ringSh3 = 25 + rng.nextInt(11);
            this.ringMix0 = (rng.nextInt() | 1);
            this.sboxSeedIdx = rng.nextInt(RING_LEN);
            this.sboxSalt = rng.nextInt();
            this.strTabMul = rng.nextInt() | 1;
            this.strTabSalt = rng.nextInt();

            this.ringVals = computeRingValues(ringSeed0 ^ (long) ownerNameHash, ringAddC, ringMul1, ringMul2, ringSh1, ringSh2, ringSh3, ringMix0);
            this.sboxVals = computeSboxValues(ringVals, sboxSeedIdx, sboxSalt);
        }

        @Override public String owner() { return owner; }
        @Override public String freshName() { return NAME_PREFIX + (nameCounter[0]++); }
        @Override public Random rng() { return rng; }
        @Override public int[] ringVals() { return ringVals; }
        @Override public int[] sboxVals() { return sboxVals; }
        @Override public String ringField() { return ringField; }
        @Override public String sboxField() { return sboxField; }

        @Override
        public int addEncryptedTableString(String plain) {
            Integer existing = strTabDedupe.get(plain);
            if (existing != null) return existing.intValue();
            int idx = strTabMeta.size() / 3;
            byte[] utf8 = plain.getBytes(java.nio.charset.StandardCharsets.UTF_8);
            int salt = rng.nextInt();
            int wordOff = strTabWords.size();
            int byteLen = utf8.length;

            int st = (idx * strTabMul) ^ salt ^ strTabSalt ^ ownerNameHash ^ ringVals[idx & 127];
            byte[] enc = new byte[byteLen];
            for (int i = 0; i < byteLen; i++) {
                st = ((st * 0x27D4EB2D) ^ ringVals[(i + salt) & 127]) + sboxVals[st & 255];
                int k = (st ^ (st >>> 13) ^ sboxVals[(st >>> 8) & 255]) & 0xFF;
                enc[i] = (byte) (utf8[i] ^ k);
                st = Integer.rotateLeft(st ^ (enc[i] & 0xFF), 7) + ringVals[(i ^ idx) & 127];
            }

            int nWords = (byteLen + 3) / 4;
            for (int w = 0; w < nWords; w++) {
                int b0 = (w * 4 < byteLen) ? (enc[w * 4] & 0xFF) : (rng.nextInt(256));
                int b1 = (w * 4 + 1 < byteLen) ? (enc[w * 4 + 1] & 0xFF) : (rng.nextInt(256));
                int b2 = (w * 4 + 2 < byteLen) ? (enc[w * 4 + 2] & 0xFF) : (rng.nextInt(256));
                int b3 = (w * 4 + 3 < byteLen) ? (enc[w * 4 + 3] & 0xFF) : (rng.nextInt(256));
                int packed = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                int wordIdx = strTabWords.size();
                strTabWords.add(Integer.valueOf(packed ^ ringVals[wordIdx & 127]));
            }

            String check = decryptTableStringRef(idx, wordOff, byteLen, salt);
            if (!plain.equals(check)) {
                throw new IllegalStateException("Compact string table round-trip mismatch");
            }
            strTabMeta.add(Integer.valueOf(wordOff));
            strTabMeta.add(Integer.valueOf(byteLen));
            strTabMeta.add(Integer.valueOf(salt));
            strTabDedupe.put(plain, Integer.valueOf(idx));
            return idx;
        }

        String decryptTableStringRef(int idx, int wordOff, int byteLen, int salt) {
            byte[] out = new byte[byteLen];
            int st = (idx * strTabMul) ^ salt ^ strTabSalt ^ ownerNameHash ^ ringVals[idx & 127];
            for (int i = 0; i < byteLen; i++) {
                int wIdx = wordOff + (i >>> 2);
                int packed = strTabWords.get(wIdx).intValue() ^ ringVals[wIdx & 127];
                int encByte = (packed >>> (24 - ((i & 3) << 3))) & 0xFF;
                st = ((st * 0x27D4EB2D) ^ ringVals[(i + salt) & 127]) + sboxVals[st & 255];
                int k = (st ^ (st >>> 13) ^ sboxVals[(st >>> 8) & 255]) & 0xFF;
                out[i] = (byte) (encByte ^ k);
                st = Integer.rotateLeft(st ^ encByte, 7) + ringVals[(i ^ idx) & 127];
            }
            return new String(out, java.nio.charset.StandardCharsets.UTF_8);
        }

        @Override
        public void emitDecryptTableStringCall(InsnList il) {
            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, owner, decStrTabMethod, "(I)Ljava/lang/String;", false));
        }

        @Override
        public void emitObfInt(InsnList il, int target) {
            BootObfuscator.emitObfInt(this, il, target);
        }

        @Override
        public void pushRawInt(InsnList il, int v) {
            BootObfuscator.pushRawInt(il, v);
        }

        @Override
        public boolean isCallerSensitive(String ownerInternal, String name, String desc) {
            return BootObfuscator.isCallerSensitiveMethod(ownerInternal, name, desc, verifyLoader);
        }

        @Override
        public String[] getOrCreateCsTrampoline(int opcode, String targetOwner, String targetName, String targetDesc, boolean isInterface) {
            String key = opcode + "|" + targetOwner + "|" + targetName + "|" + targetDesc + "|" + isInterface;
            String[] existing = csTrampolineMap.get(key);
            if (existing != null) return existing;

            String trName = freshName();
            Type[] origArgs = Type.getArgumentTypes(targetDesc);
            Type origRet = Type.getReturnType(targetDesc);
            Type[] trArgs;
            Type trRet;
            if (opcode == Opcodes.INVOKESPECIAL && "<init>".equals(targetName)) {
                trArgs = origArgs;
                trRet = Type.getObjectType(targetOwner);
            } else if (opcode == Opcodes.INVOKESTATIC) {
                trArgs = origArgs;
                trRet = origRet;
            } else {
                trArgs = new Type[origArgs.length + 1];
                trArgs[0] = Type.getObjectType(targetOwner);
                System.arraycopy(origArgs, 0, trArgs, 1, origArgs.length);
                trRet = origRet;
            }
            String trDesc = Type.getMethodDescriptor(trRet, trArgs);

            MethodNode mn = new MethodNode(
                    Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC,
                    trName,
                    trDesc,
                    null,
                    new String[] { "java/lang/Throwable" });
            InsnList il = mn.instructions;
            int slot = 0;
            if (opcode == Opcodes.INVOKESPECIAL && "<init>".equals(targetName)) {
                il.add(new TypeInsnNode(Opcodes.NEW, targetOwner));
                il.add(new InsnNode(Opcodes.DUP));
                for (Type arg : origArgs) {
                    il.add(new VarInsnNode(arg.getOpcode(Opcodes.ILOAD), slot));
                    slot += arg.getSize();
                }
                il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, targetOwner, "<init>", targetDesc, false));
                il.add(new InsnNode(Opcodes.ARETURN));
            } else {
                for (Type arg : trArgs) {
                    il.add(new VarInsnNode(arg.getOpcode(Opcodes.ILOAD), slot));
                    slot += arg.getSize();
                }
                il.add(new MethodInsnNode(opcode, targetOwner, targetName, targetDesc, isInterface));
                if (trRet.getSort() == Type.VOID) {
                    il.add(new InsnNode(Opcodes.RETURN));
                } else {
                    il.add(new InsnNode(trRet.getOpcode(Opcodes.IRETURN)));
                }
            }
            mn.maxLocals = Math.max(slot, 1);
            mn.maxStack = Math.max(slot + 4, 6);

            String[] pair = new String[] { trName, trDesc };
            csTrampolineMap.put(key, pair);
            csTrampolineMethods.add(mn);
            csTrampolineNames.add(trName);
            return pair;
        }
    }

    private static final Map<String, Boolean> CS_METHOD_CACHE = new HashMap<>();
    private static final Map<String, ClassNode> CS_CLASS_CACHE = new HashMap<>();

    private static ClassNode loadHeaderClassNode(String ownerInternal, ClassLoader verifyLoader) {
        if (CS_CLASS_CACHE.containsKey(ownerInternal)) {
            return CS_CLASS_CACHE.get(ownerInternal);
        }
        ClassNode cn = null;
        String res = ownerInternal + ".class";
        java.io.InputStream rawStream = ClassLoader.getSystemResourceAsStream(res);
        if (rawStream == null && verifyLoader != null) {
            rawStream = verifyLoader.getResourceAsStream(res);
        }
        if (rawStream != null) {
            try (java.io.InputStream in = rawStream) {
                byte[] bytes = in.readAllBytes();
                ClassNode parsed = new ClassNode();
                new ClassReader(bytes).accept(parsed, ClassReader.SKIP_CODE | ClassReader.SKIP_DEBUG | ClassReader.SKIP_FRAMES);
                cn = parsed;
            } catch (Throwable ignored) {
            }
        }
        CS_CLASS_CACHE.put(ownerInternal, cn);
        return cn;
    }

    private static boolean hasCallerSensitiveAnnotation(MethodNode mn) {
        if (mn.visibleAnnotations != null) {
            for (org.objectweb.asm.tree.AnnotationNode an : mn.visibleAnnotations) {
                if ("Ljdk/internal/reflect/CallerSensitive;".equals(an.desc)) return true;
            }
        }
        if (mn.invisibleAnnotations != null) {
            for (org.objectweb.asm.tree.AnnotationNode an : mn.invisibleAnnotations) {
                if ("Ljdk/internal/reflect/CallerSensitive;".equals(an.desc)) return true;
            }
        }
        return false;
    }

    static boolean isCallerSensitiveMethod(String ownerInternal, String name, String desc, ClassLoader verifyLoader) {
        if (ownerInternal == null || name == null || desc == null) return false;
        if (isSensitiveInternalName(ownerInternal) || containsSensitiveTypeDesc(desc)) return false;
        String key = ownerInternal + "." + name + desc;
        Boolean cached = CS_METHOD_CACHE.get(key);
        if (cached != null) return cached.booleanValue();
        boolean result = false;
        ArrayDeque<String> queue = new ArrayDeque<>();
        Set<String> visited = new HashSet<>();
        queue.add(ownerInternal);
        while (!queue.isEmpty() && !result) {
            String cur = queue.removeFirst();
            if (cur == null || !visited.add(cur)) continue;
            ClassNode parsed = loadHeaderClassNode(cur, verifyLoader);
            if (parsed == null) continue;
            if (parsed.methods != null) {
                for (MethodNode mn : parsed.methods) {
                    if (name.equals(mn.name) && desc.equals(mn.desc) && hasCallerSensitiveAnnotation(mn)) {
                        result = true;
                        break;
                    }
                }
            }
            if (!result) {
                if (parsed.superName != null) queue.add(parsed.superName);
                if (parsed.interfaces != null) queue.addAll(parsed.interfaces);
            }
        }
        CS_METHOD_CACHE.put(key, Boolean.valueOf(result));
        return result;
    }

    private static int[] computeRingValues(long seed0, long addC, long mul1, long mul2, int sh1, int sh2, int sh3, int mix0) {
        int[] ring = new int[RING_LEN];
        long s = seed0;
        for (int i = 0; i < RING_LEN; i++) {
            s += addC;
            long z = s;
            z = (z ^ (z >>> sh1)) * mul1;
            z = (z ^ (z >>> sh2)) * mul2;
            z = z ^ (z >>> sh3);
            ring[i] = ((int) (z ^ (z >>> 32))) ^ (i * mix0);
        }
        return ring;
    }

    private static int[] computeSboxValues(int[] ring, int seedIdx, int salt) {
        int[] sb = new int[256];
        for (int i = 0; i < 256; i++) sb[i] = i;
        int st = ring[seedIdx] ^ salt;
        for (int pass = 0; pass < 2; pass++) {
            for (int i = 255; i > 0; i--) {
                st = (st * 0x2C9277B5 + 0xAC564B05) ^ ring[(i + pass * 37) & 127];
                st ^= (st >>> 15);
                int j = (st & 0x7FFFFFFF) % (i + 1);
                int tmp = sb[i];
                sb[i] = sb[j];
                sb[j] = tmp;
            }
        }
        return sb;
    }

    private static long computePairHash(String a, String b) {
        long h = 0xCBF29CE484222325L;
        for (int i = 0; i < a.length(); i++) {
            h ^= a.charAt(i);
            h *= 0x100000001B3L;
        }
        h ^= 0x9E3779B97F4A7C15L;
        for (int i = 0; i < b.length(); i++) {
            h ^= b.charAt(i);
            h *= 0x100000001B3L;
        }
        return h;
    }



    private static long[] encryptA(String plain, long callerHash, long s1, int s2, int[] ring, int[] sbox, Random rng) {
        int len = plain.length();
        long[] out = new long[len];
        long state = callerHash ^ s1 ^ (((long) s2) * 0x9E3779B97F4A7C15L)
                ^ (((long) ring[s2 & 127]) << 32) ^ (ring[(s2 >>> 7) & 127] & 0xFFFFFFFFL);
        for (int i = 0; i < len; i++) {
            long k = state;
            for (int r = 0; r < 6; r++) {
                k += 0x9E3779B97F4A7C15L;
                k ^= (k >>> 29);
                k *= 0xBF58476D1CE4E5B9L;
                int sbv = sbox[(int) (k & 255L)];
                k = Long.rotateLeft(k, (sbv & 31) + 7) ^ (((long) ring[(sbv + r) & 127]) << 17) ^ (long) sbv;
            }
            long hi48 = rng.nextLong() & ~0xFFFFL;
            long mask16 = (k ^ ((hi48 >>> 24) * 31L) ^ (k >>> 33)) & 0xFFFFL;
            long low16 = ((long) plain.charAt(i)) ^ mask16;
            long ct = hi48 | (low16 & 0xFFFFL);
            out[i] = ct;
            state = Long.rotateLeft(state ^ ct, 19) + k + (long) ring[(i + s2) & 127];
        }
        String check = decryptARef(out, 0, len, callerHash, s1, s2, ring, sbox);
        if (!plain.equals(check)) {
            throw new IllegalStateException("DecA round-trip failed");
        }
        return out;
    }

    private static String decryptARef(long[] pool, int off, int len, long callerHash, long s1, int s2, int[] ring, int[] sbox) {
        char[] out = new char[len];
        long state = callerHash ^ s1 ^ (((long) s2) * 0x9E3779B97F4A7C15L)
                ^ (((long) ring[s2 & 127]) << 32) ^ (ring[(s2 >>> 7) & 127] & 0xFFFFFFFFL);
        for (int i = 0; i < len; i++) {
            long ct = pool[off + i];
            long k = state;
            for (int r = 0; r < 6; r++) {
                k += 0x9E3779B97F4A7C15L;
                k ^= (k >>> 29);
                k *= 0xBF58476D1CE4E5B9L;
                int sbv = sbox[(int) (k & 255L)];
                k = Long.rotateLeft(k, (sbv & 31) + 7) ^ (((long) ring[(sbv + r) & 127]) << 17) ^ (long) sbv;
            }
            out[i] = (char) (((ct & 0xFFFFL) ^ k ^ ((ct >>> 24) * 31L) ^ (k >>> 33)) & 0xFFFFL);
            state = Long.rotateLeft(state ^ ct, 19) + k + (long) ring[(i + s2) & 127];
        }
        return new String(out);
    }

    private static long[] encryptB(String plain, long callerHash, long s1, int s2, int[] ring, int[] sbox, Random rng) {
        int len = plain.length();
        long[] out = new long[len];
        long state = callerHash ^ Long.rotateLeft(s1, 13) ^ (((long) s2) * 0xBF58476D1CE4E5B9L)
                ^ (((long) ring[(s2 ^ 53) & 127]) << 24);
        for (int i = 0; i < len; i++) {
            int hi32 = rng.nextInt();
            int L = rng.nextInt() & 0xFFFF;
            int R = plain.charAt(i) & 0xFFFF;
            for (int r = 0; r < 4; r++) {
                long tmp = state + (((long) hi32) << 16) + (((long) r) * 0x9E3779B97F4A7C15L);
                tmp = (tmp ^ (tmp >>> 27)) * 0x94D049BB133111EBL;
                int fOut = (sbox[(R ^ (int) tmp) & 255] << 8)
                        ^ sbox[((R >>> 8) ^ (int) (tmp >>> 8)) & 255]
                        ^ (ring[(r + (int) (tmp >>> 16)) & 127] & 0xFFFF)
                        ^ ((int) (tmp >>> 32) & 0xFFFF);
                int nextL = R;
                int nextR = (L ^ fOut) & 0xFFFF;
                L = nextL;
                R = nextR;
            }
            long ct = (((long) hi32) << 32) | (((long) (L & 0xFFFF)) << 16) | (R & 0xFFFFL);
            out[i] = ct;
            state = ((state ^ ct) * 0xBF58476D1CE4E5B9L) + (long) ring[(i ^ s2) & 127];
        }
        String check = decryptBRef(out, 0, len, callerHash, s1, s2, ring, sbox);
        if (!plain.equals(check)) {
            throw new IllegalStateException("DecB round-trip failed");
        }
        return out;
    }

    private static String decryptBRef(long[] pool, int off, int len, long callerHash, long s1, int s2, int[] ring, int[] sbox) {
        char[] out = new char[len];
        long state = callerHash ^ Long.rotateLeft(s1, 13) ^ (((long) s2) * 0xBF58476D1CE4E5B9L)
                ^ (((long) ring[(s2 ^ 53) & 127]) << 24);
        for (int i = 0; i < len; i++) {
            long ct = pool[off + i];
            int hi32 = (int) (ct >>> 32);
            int L = (int) ((ct >>> 16) & 0xFFFFL);
            int R = (int) (ct & 0xFFFFL);
            for (int r = 3; r >= 0; r--) {
                long tmp = state + (((long) hi32) << 16) + (((long) r) * 0x9E3779B97F4A7C15L);
                tmp = (tmp ^ (tmp >>> 27)) * 0x94D049BB133111EBL;
                int prevR = L;
                int fOut = (sbox[(prevR ^ (int) tmp) & 255] << 8)
                        ^ sbox[((prevR >>> 8) ^ (int) (tmp >>> 8)) & 255]
                        ^ (ring[(r + (int) (tmp >>> 16)) & 127] & 0xFFFF)
                        ^ ((int) (tmp >>> 32) & 0xFFFF);
                int prevL = (R ^ fOut) & 0xFFFF;
                L = prevL;
                R = prevR;
            }
            out[i] = (char) (R & 0xFFFF);
            state = ((state ^ ct) * 0xBF58476D1CE4E5B9L) + (long) ring[(i ^ s2) & 127];
        }
        return new String(out);
    }

    private static long[] encryptC(String plain, long callerHash, long s1, int s2, int[] ring, int[] sbox, Random rng) {
        int len = plain.length();
        long[] out = new long[len];
        long state = callerHash ^ Long.rotateRight(s1, 17) ^ (((long) s2) * 0x94D049BB133111EBL)
                ^ (((long) ring[(s2 + 19) & 127]) << 29) ^ (ring[(s2 ^ 91) & 127] & 0xFFFFFFFFL);
        for (int i = 0; i < len; i++) {
            long k = state;
            for (int r = 0; r < 6; r++) {
                k ^= 0x517CC1B727220A95L;
                k += (k << 13);
                k *= 0x94D049BB133111EBL;
                int sbv = sbox[(int) ((k >>> 8) & 255L)];
                k = Long.rotateRight(k, (sbv & 31) + 5) ^ (((long) ring[(sbv ^ r) & 127]) << 11) ^ (long) (sbv * 131);
            }
            long hi48 = rng.nextLong() & ~0xFFFFL;
            long mask16 = (k ^ ((hi48 >>> 20) * 17L) ^ (k >>> 29)) & 0xFFFFL;
            long low16 = ((long) plain.charAt(i)) ^ mask16;
            long ct = hi48 | (low16 & 0xFFFFL);
            out[i] = ct;
            state = Long.rotateRight(state + ct, 23) ^ k ^ (long) ring[(i * 3 + s2) & 127];
        }
        String check = decryptCRef(out, 0, len, callerHash, s1, s2, ring, sbox);
        if (!plain.equals(check)) {
            throw new IllegalStateException("DecC round-trip failed");
        }
        return out;
    }

    private static String decryptCRef(long[] pool, int off, int len, long callerHash, long s1, int s2, int[] ring, int[] sbox) {
        char[] out = new char[len];
        long state = callerHash ^ Long.rotateRight(s1, 17) ^ (((long) s2) * 0x94D049BB133111EBL)
                ^ (((long) ring[(s2 + 19) & 127]) << 29) ^ (ring[(s2 ^ 91) & 127] & 0xFFFFFFFFL);
        for (int i = 0; i < len; i++) {
            long ct = pool[off + i];
            long k = state;
            for (int r = 0; r < 6; r++) {
                k ^= 0x517CC1B727220A95L;
                k += (k << 13);
                k *= 0x94D049BB133111EBL;
                int sbv = sbox[(int) ((k >>> 8) & 255L)];
                k = Long.rotateRight(k, (sbv & 31) + 5) ^ (((long) ring[(sbv ^ r) & 127]) << 11) ^ (long) (sbv * 131);
            }
            out[i] = (char) (((ct & 0xFFFFL) ^ k ^ ((ct >>> 20) * 17L) ^ (k >>> 29)) & 0xFFFFL);
            state = Long.rotateRight(state + ct, 23) ^ k ^ (long) ring[(i * 3 + s2) & 127];
        }
        return new String(out);
    }



    public static byte[] superObfuscateAndVerify(
            byte[] raw,
            ClassLoader verifyLoader,
            int[] nameCounter,
            ObfStats stats) {
        ClassNode cn = new ClassNode();
        new ClassReader(raw).accept(cn, ClassReader.SKIP_DEBUG);
        ClassCryptoCtx ctx = new ClassCryptoCtx(cn.name, nameCounter, verifyLoader);


        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.ringField, "[I", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.sboxField, "[I", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.poolAField, "[J", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.poolBField, "[J", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.poolCField, "[J", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.strTabWordsField, "[I", null, null));
        cn.fields.add(new FieldNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC | Opcodes.ACC_VOLATILE, ctx.strTabMetaField, "[I", null, null));


        List<String[]> clearedStringFields = new ArrayList<>();
        for (FieldNode fn : cn.fields) {
            if ((fn.access & Opcodes.ACC_STATIC) != 0) {
                fn.access &= ~Opcodes.ACC_FINAL;
            }
            if ("Ljava/lang/String;".equals(fn.desc) && fn.value instanceof String
                    && (fn.access & Opcodes.ACC_STATIC) != 0) {
                clearedStringFields.add(new String[] { fn.name, (String) fn.value });
                fn.value = null;
                if (stats != null) stats.constValueFieldsCleared++;
            }
        }


        for (int di = 0; di < 8; di++) {
            ctx.addEncryptedTableString(DECOY_STRINGS[ctx.rng.nextInt(DECOY_STRINGS.length)]);
        }


        BootMiniVm.VmContext vmCtx = new BootMiniVm.VmContext(ctx);
        for (MethodNode mn : cn.methods) {
            BootMiniVm.tryVirtualizeMethod(vmCtx, cn, mn);
        }
        List<MethodNode> vmRuntimeMethods = new ArrayList<>();
        if (vmCtx.virtualizedMethods > 0) {
            vmRuntimeMethods = BootMiniVm.emitVmRuntime(vmCtx, cn);
            if (stats != null) {
                stats.vmMethods += vmCtx.virtualizedMethods;
                stats.vmRealInsns += vmCtx.realVmInsns;
                stats.vmDecoyInsns += vmCtx.decoyVmInsns;
                stats.vmCallTargets += vmCtx.vmCallTargets;
            }
        }


        injectDecoysIntoPools(ctx, 4, stats);


        int methodChoiceCounter = 0;
        for (MethodNode mn : cn.methods) {
            if ((mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0 || mn.instructions == null) {
                continue;
            }
            for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; ) {
                AbstractInsnNode next = p.getNext();
                if (p instanceof LdcInsnNode && ((LdcInsnNode) p).cst instanceof String) {
                    String plain = (String) ((LdcInsnNode) p).cst;
                    InsnList rep = buildEncryptedStringCall(ctx, mn.name, plain, methodChoiceCounter++, stats);
                    mn.instructions.insertBefore(p, rep);
                    mn.instructions.remove(p);
                    mn.maxStack = Math.max(mn.maxStack, 16);
                }
                p = next;
            }
        }


        MethodNode clinit = null;
        for (MethodNode mn : cn.methods) {
            if ("<clinit>".equals(mn.name) && "()V".equals(mn.desc)) {
                clinit = mn;
                break;
            }
        }
        if (clinit == null) {
            clinit = new MethodNode(Opcodes.ACC_STATIC, "<clinit>", "()V", null, null);
            clinit.instructions.add(new InsnNode(Opcodes.RETURN));
            cn.methods.add(clinit);
        }

        InsnList clearedFieldInits = new InsnList();
        for (String[] pair : clearedStringFields) {
            clearedFieldInits.add(buildEncryptedStringCall(ctx, "<clinit>", pair[1], methodChoiceCounter++, stats));
            clearedFieldInits.add(new FieldInsnNode(Opcodes.PUTSTATIC, cn.name, pair[0], "Ljava/lang/String;"));
        }


        cn.methods.addAll(vmRuntimeMethods);


        Set<String> skipIndyMethods = new HashSet<>();
        skipIndyMethods.add(ctx.initRingMethod);
        skipIndyMethods.add(ctx.initSboxMethod);
        skipIndyMethods.add(ctx.initStrTabMethod);
        skipIndyMethods.add(ctx.decStrTabMethod);
        skipIndyMethods.add(ctx.indyApiBsmMethod);
        skipIndyMethods.add(ctx.decAMethod);
        skipIndyMethods.add(ctx.decBMethod);
        skipIndyMethods.add(ctx.decCMethod);
        if (vmCtx.virtualizedMethods > 0) {
            for (MethodNode vrm : vmRuntimeMethods) {
                if (!vmCtx.vmExecMethod.equals(vrm.name)
                        && !vmCtx.vmResolveMhMethod.equals(vrm.name)
                        && !vmCtx.vmCoerceArgMethod.equals(vrm.name)
                        && !vmCtx.vmNormRetMethod.equals(vrm.name)) {
                    skipIndyMethods.add(vrm.name);
                }
            }
        }
        for (MethodNode mn : cn.methods) {
            if ((mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0 || mn.instructions == null) continue;
            if (skipIndyMethods.contains(mn.name)) continue;
            int erased = eraseApisWithIndy(ctx, cn, mn, verifyLoader);
            if (stats != null) stats.indyCallsErased += erased;
        }


        for (int di = 0; di < 6; di++) {
            ctx.addEncryptedTableString(DECOY_STRINGS[ctx.rng.nextInt(DECOY_STRINGS.length)]);
        }
        injectDecoysIntoPools(ctx, 4, stats);
        if (stats != null) stats.strTableEntries += ctx.strTabMeta.size() / 3;


        MethodNode mInitRing = buildInitRingMethod(ctx);
        MethodNode mInitSbox = buildInitSboxMethod(ctx);
        List<MethodNode> strTabInits = buildInitStrTabMethods(ctx);
        MethodNode mDecStrTab = buildDecStrTabMethod(ctx);
        MethodNode mIndyApiBsm = buildIndyApiBsmMethod(ctx);
        List<MethodNode> poolMethods = new ArrayList<>();
        poolMethods.addAll(buildChunkedPoolInitMethods(ctx, ctx.poolAField, ctx.poolA));
        poolMethods.addAll(buildChunkedPoolInitMethods(ctx, ctx.poolBField, ctx.poolB));
        poolMethods.addAll(buildChunkedPoolInitMethods(ctx, ctx.poolCField, ctx.poolC));
        MethodNode mDecA = buildDecAMethod(ctx);
        MethodNode mDecB = buildDecBMethod(ctx);
        MethodNode mDecC = buildDecCMethod(ctx);


        InsnList clinitPrologue = new InsnList();
        clinitPrologue.add(new MethodInsnNode(Opcodes.INVOKESTATIC, cn.name, ctx.initRingMethod, "()V", false));
        clinitPrologue.add(new MethodInsnNode(Opcodes.INVOKESTATIC, cn.name, ctx.initSboxMethod, "()V", false));
        clinitPrologue.add(new MethodInsnNode(Opcodes.INVOKESTATIC, cn.name, ctx.initStrTabMethod, "()V", false));
        for (String pm : ctx.poolInitMethods) {
            clinitPrologue.add(new MethodInsnNode(Opcodes.INVOKESTATIC, cn.name, pm, "()V", false));
        }
        if (vmCtx.virtualizedMethods > 0) {
            clinitPrologue.add(new MethodInsnNode(Opcodes.INVOKESTATIC, cn.name, vmCtx.vmInitMethod, "()V", false));
        }
        clinitPrologue.add(clearedFieldInits);
        clinit.instructions.insert(clinitPrologue);


        cn.methods.addAll(ctx.csTrampolineMethods);
        cn.methods.add(mInitRing);
        cn.methods.add(mInitSbox);
        cn.methods.addAll(strTabInits);
        cn.methods.add(mDecStrTab);
        cn.methods.add(mIndyApiBsm);
        cn.methods.addAll(poolMethods);
        cn.methods.add(mDecA);
        cn.methods.add(mDecB);
        cn.methods.add(mDecC);


        Set<String> skipMbaMethods = new HashSet<>();
        skipMbaMethods.add(ctx.initRingMethod);
        skipMbaMethods.addAll(ctx.csTrampolineNames);
        for (MethodNode pm : poolMethods) skipMbaMethods.add(pm.name);
        for (MethodNode sm : strTabInits) skipMbaMethods.add(sm.name);
        if (vmCtx.virtualizedMethods > 0) {
            for (MethodNode vrm : vmRuntimeMethods) {
                if (!vmCtx.vmExecMethod.equals(vrm.name)
                        && !vmCtx.vmResolveMhMethod.equals(vrm.name)
                        && !vmCtx.vmCoerceArgMethod.equals(vrm.name)
                        && !vmCtx.vmNormRetMethod.equals(vrm.name)) {
                    skipMbaMethods.add(vrm.name);
                }
            }
        }
        for (MethodNode mn : cn.methods) {
            if ((mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0 || mn.instructions == null) continue;
            if (skipMbaMethods.contains(mn.name)) continue;
            obfuscateConstantsInMethod(ctx, mn, stats);
        }


        for (int mi = 0; mi < cn.methods.size(); mi++) {
            MethodNode mn = cn.methods.get(mi);
            if ((mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0
                    || mn.instructions == null
                    || mn.instructions.size() < 4) {
                continue;
            }
            if (skipMbaMethods.contains(mn.name)) {
                continue;
            }
            MethodNode backup = cloneMethodNode(mn);
            boolean ok = false;
            for (int tier = 0; tier < 3 && !ok; tier++) {
                MethodNode candidate = cloneMethodNode(backup);
                CffResult res = trySuperFlattenMethod(ctx, candidate, tier);
                if (res != null && res.realStates >= 2
                        && checkAllBlocksReachable(candidate)
                        && verifyMethod(cn, candidate, verifyLoader)
                        && estimateEncodedSize(cn, candidate, verifyLoader) < 54000) {
                    cn.methods.set(mi, candidate);
                    if (stats != null) {
                        stats.cffMethods++;
                        stats.cffRealStates += res.realStates;
                        stats.cffBridgeStates += res.bridgeStates;
                        stats.cffDecoyStates += res.decoyStates;
                        if (res.twoLevel) stats.cffTwoLevelDispatchers++;
                    }
                    ok = true;
                }
            }
            if (!ok) {
                cn.methods.set(mi, backup);
            }
        }

        byte[] out = writeClassBytes(cn, verifyLoader);
        verifyEntireClass(out, verifyLoader);
        auditZeroPlaintextStrings(out);
        auditZeroLeakedApiSymbols(out);
        return out;
    }

    private static void injectDecoysIntoPools(ClassCryptoCtx ctx, int countPerPool, ObfStats stats) {
        for (int i = 0; i < countPerPool; i++) {
            String fake = DECOY_STRINGS[ctx.rng.nextInt(DECOY_STRINGS.length)];
            long fakeHash = ctx.rng.nextLong();
            long s1 = ctx.rng.nextLong();
            int s2 = ctx.rng.nextInt();
            appendWithGap(ctx.poolA, encryptA(fake, fakeHash, s1, s2, ctx.ringVals, ctx.sboxVals, ctx.rng), ctx.rng);
            appendWithGap(ctx.poolB, encryptB(fake, fakeHash ^ 1L, s1 ^ 3L, s2 ^ 7, ctx.ringVals, ctx.sboxVals, ctx.rng), ctx.rng);
            appendWithGap(ctx.poolC, encryptC(fake, fakeHash ^ 5L, s1 ^ 9L, s2 ^ 11, ctx.ringVals, ctx.sboxVals, ctx.rng), ctx.rng);
            if (stats != null) stats.decoyStringsInjected += 3;
        }
    }

    private static int appendWithGap(List<Long> pool, long[] slice, Random rng) {
        int preGap = 1 + rng.nextInt(3);
        for (int g = 0; g < preGap; g++) pool.add(Long.valueOf(rng.nextLong()));
        int off = pool.size();
        for (long v : slice) pool.add(Long.valueOf(v));
        int postGap = rng.nextInt(3);
        for (int g = 0; g < postGap; g++) pool.add(Long.valueOf(rng.nextLong()));
        return off;
    }

    private static InsnList buildEncryptedStringCall(
            ClassCryptoCtx ctx,
            String callerMethodName,
            String plain,
            int seq,
            ObfStats stats) {
        InsnList il = new InsnList();
        int kind = (seq + ctx.rng.nextInt(3)) % 3;
        long s1 = ctx.rng.nextLong();
        int s2 = ctx.rng.nextInt();
        int len = plain.length();

        if (kind == 0) {
            long callerHash = computePairHash(ctx.ownerDot, callerMethodName);
            long[] enc = encryptA(plain, callerHash, s1, s2, ctx.ringVals, ctx.sboxVals, ctx.rng);
            int off = appendWithGap(ctx.poolA, enc, ctx.rng);
            emitObfLong(ctx, il, s1);
            emitObfInt(ctx, il, s2);
            emitObfInt(ctx, il, off);
            emitObfInt(ctx, il, len);
            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, ctx.owner, ctx.decAMethod, "(JIII)Ljava/lang/String;", false));
            if (stats != null) stats.stringsDecA++;
        } else if (kind == 1) {
            long callerHash = computePairHash(ctx.ownerDot, callerMethodName);
            long[] enc = encryptB(plain, callerHash, s1, s2, ctx.ringVals, ctx.sboxVals, ctx.rng);
            int off = appendWithGap(ctx.poolB, enc, ctx.rng);
            emitObfInt(ctx, il, off);
            emitObfLong(ctx, il, s1);
            emitObfInt(ctx, il, len);
            emitObfInt(ctx, il, s2);
            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, ctx.owner, ctx.decBMethod, "(IJII)Ljava/lang/String;", false));
            if (stats != null) stats.stringsDecB++;
        } else {
            String indyToken = ctx.freshName();
            long callerHash = computePairHash(ctx.ownerDot, indyToken);
            long[] enc = encryptC(plain, callerHash, s1, s2, ctx.ringVals, ctx.sboxVals, ctx.rng);
            int off = appendWithGap(ctx.poolC, enc, ctx.rng);
            Handle bsm = new Handle(
                    Opcodes.H_INVOKESTATIC,
                    ctx.owner,
                    ctx.decCMethod,
                    "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;JIII)Ljava/lang/invoke/CallSite;",
                    false);
            il.add(new InvokeDynamicInsnNode(
                    indyToken,
                    "()Ljava/lang/String;",
                    bsm,
                    Long.valueOf(s1),
                    Integer.valueOf(s2),
                    Integer.valueOf(off),
                    Integer.valueOf(len)));
            if (stats != null) stats.stringsDecC++;
        }
        return il;
    }



    private static void emitObfInt(ClassCryptoCtx ctx, InsnList il, int target) {
        int style = ctx.rng.nextInt(4);
        int i1 = ctx.rng.nextInt(RING_LEN);
        int i2 = ctx.rng.nextInt(RING_LEN);
        int v1 = ctx.ringVals[i1];
        int v2 = ctx.ringVals[i2];
        if (style == 0) {

            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i1);
            il.add(new InsnNode(Opcodes.IALOAD));
            pushRawInt(il, target ^ v1);
            il.add(new InsnNode(Opcodes.IXOR));
        } else if (style == 1) {

            int k1 = ctx.rng.nextInt();
            int delta = target - ((v1 + k1) ^ v2);
            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i1);
            il.add(new InsnNode(Opcodes.IALOAD));
            pushRawInt(il, k1);
            il.add(new InsnNode(Opcodes.IADD));
            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i2);
            il.add(new InsnNode(Opcodes.IALOAD));
            il.add(new InsnNode(Opcodes.IXOR));
            pushRawInt(il, delta);
            il.add(new InsnNode(Opcodes.IADD));
        } else if (style == 2) {

            int oddM = ctx.rng.nextInt() | 1;
            int delta = (target ^ v2) - (v1 * oddM);
            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i1);
            il.add(new InsnNode(Opcodes.IALOAD));
            pushRawInt(il, oddM);
            il.add(new InsnNode(Opcodes.IMUL));
            pushRawInt(il, delta);
            il.add(new InsnNode(Opcodes.IADD));
            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i2);
            il.add(new InsnNode(Opcodes.IALOAD));
            il.add(new InsnNode(Opcodes.IXOR));
        } else {


            int k1 = ctx.rng.nextInt();
            int k2 = ctx.rng.nextInt();
            int x = v1 ^ k1;
            int y = v2 ^ k2;
            int delta = target - (x + y);

            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i1);
            il.add(new InsnNode(Opcodes.IALOAD));
            pushRawInt(il, k1);
            il.add(new InsnNode(Opcodes.IXOR));

            il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(il, i2);
            il.add(new InsnNode(Opcodes.IALOAD));
            pushRawInt(il, k2);
            il.add(new InsnNode(Opcodes.IXOR));

            il.add(new InsnNode(Opcodes.DUP2));
            il.add(new InsnNode(Opcodes.IOR));
            il.add(new InsnNode(Opcodes.DUP_X2));
            il.add(new InsnNode(Opcodes.POP));
            il.add(new InsnNode(Opcodes.IAND));
            il.add(new InsnNode(Opcodes.IADD));
            pushRawInt(il, delta);
            il.add(new InsnNode(Opcodes.IADD));
        }
    }

    private static void emitObfLong(ClassCryptoCtx ctx, InsnList il, long target) {
        int i1 = ctx.rng.nextInt(RING_LEN);
        int i2 = ctx.rng.nextInt(RING_LEN);
        long mask = (((long) ctx.ringVals[i1]) << 32) | (ctx.ringVals[i2] & 0xFFFFFFFFL);
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(il, i1);
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new IntInsnNode(Opcodes.BIPUSH, 32));
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(il, i2);
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.LOR));
        il.add(new LdcInsnNode(Long.valueOf(target ^ mask)));
        il.add(new InsnNode(Opcodes.LXOR));
    }

    private static void pushRawInt(InsnList il, int v) {
        if (v >= -1 && v <= 5) {
            il.add(new InsnNode(Opcodes.ICONST_0 + v));
        } else if (v >= Byte.MIN_VALUE && v <= Byte.MAX_VALUE) {
            il.add(new IntInsnNode(Opcodes.BIPUSH, v));
        } else if (v >= Short.MIN_VALUE && v <= Short.MAX_VALUE) {
            il.add(new IntInsnNode(Opcodes.SIPUSH, v));
        } else {
            il.add(new LdcInsnNode(Integer.valueOf(v)));
        }
    }

    private static void obfuscateConstantsInMethod(ClassCryptoCtx ctx, MethodNode mn, ObfStats stats) {

        boolean isClinit = "<clinit>".equals(mn.name);
        boolean passedInitRing = !isClinit;
        int budget = 90;
        for (AbstractInsnNode p = mn.instructions.getFirst(); p != null && budget > 0; ) {
            AbstractInsnNode next = p.getNext();
            if (!passedInitRing) {
                if (p instanceof MethodInsnNode && ctx.initRingMethod.equals(((MethodInsnNode) p).name)) {
                    passedInitRing = true;
                }
                p = next;
                continue;
            }
            if (p instanceof IntInsnNode && (p.getOpcode() == Opcodes.BIPUSH || p.getOpcode() == Opcodes.SIPUSH)) {
                int val = ((IntInsnNode) p).operand;
                InsnList rep = new InsnList();
                emitObfInt(ctx, rep, val);
                mn.instructions.insertBefore(p, rep);
                mn.instructions.remove(p);
                budget--;
                if (stats != null) stats.mbaConstsObfuscated++;
            } else if (p instanceof LdcInsnNode) {
                Object cst = ((LdcInsnNode) p).cst;
                if (cst instanceof Integer) {
                    InsnList rep = new InsnList();
                    emitObfInt(ctx, rep, ((Integer) cst).intValue());
                    mn.instructions.insertBefore(p, rep);
                    mn.instructions.remove(p);
                    budget--;
                    if (stats != null) stats.mbaConstsObfuscated++;
                } else if (cst instanceof Long) {
                    InsnList rep = new InsnList();
                    emitObfLong(ctx, rep, ((Long) cst).longValue());
                    mn.instructions.insertBefore(p, rep);
                    mn.instructions.remove(p);
                    budget--;
                    if (stats != null) stats.mbaConstsObfuscated++;
                }
            }
            p = next;
        }
    }



    private static final int INDY_CONST_CLS = 11;
    private static final int INDY_BOUND_CLASS_METHOD = 12;
    private static final int INDY_ANEWARRAY = 13;
    private static final int COMPACT_POOL_CHUNK = 500;
    private static final int COMPACT_STR_CHUNK = 700;

    private static MethodNode buildInitRingMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.initRingMethod, "()V", null, null);
        InsnList il = mn.instructions;
        LabelNode lAlt = new LabelNode();
        LabelNode lStoreS = new LabelNode();
        LabelNode lLoop = new LabelNode();
        LabelNode lDone = new LabelNode();

        pushRawInt(il, RING_LEN);
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_INT));
        il.add(new VarInsnNode(Opcodes.ASTORE, 0));


        il.add(new LdcInsnNode(Type.getObjectType(ctx.owner)));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Class", "getName", "()Ljava/lang/String;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "hashCode", "()I", false));
        il.add(new VarInsnNode(Opcodes.ISTORE, 6));


        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        pushRawInt(il, ctx.ringMix0);
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new InsnNode(Opcodes.ICONST_1));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new InsnNode(Opcodes.ICONST_1));
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new JumpInsnNode(Opcodes.IFNE, lAlt));

        il.add(new LdcInsnNode(Long.valueOf(ctx.ringSeed0)));
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new JumpInsnNode(Opcodes.GOTO, lStoreS));

        il.add(lAlt);
        il.add(new LdcInsnNode(Long.valueOf(ctx.ringSeed0 ^ 0x55AA55AA55AA55AAL)));
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));

        il.add(lStoreS);
        il.add(new VarInsnNode(Opcodes.LSTORE, 1));

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 3));
        il.add(lLoop);
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        pushRawInt(il, RING_LEN);
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lDone));


        il.add(new VarInsnNode(Opcodes.LLOAD, 1));
        il.add(new LdcInsnNode(Long.valueOf(ctx.ringAddC)));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new InsnNode(Opcodes.DUP2));
        il.add(new VarInsnNode(Opcodes.LSTORE, 1));
        il.add(new VarInsnNode(Opcodes.LSTORE, 4));


        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        pushRawInt(il, ctx.ringSh1);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(ctx.ringMul1)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, 4));


        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        pushRawInt(il, ctx.ringSh2);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(ctx.ringMul2)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, 4));


        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        pushRawInt(il, ctx.ringSh3);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 4));


        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        il.add(new VarInsnNode(Opcodes.LLOAD, 4));
        pushRawInt(il, 32);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        pushRawInt(il, ctx.ringMix0);
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new InsnNode(Opcodes.IASTORE));

        il.add(new IincInsnNode(3, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lLoop));

        il.add(lDone);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new FieldInsnNode(Opcodes.PUTSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new InsnNode(Opcodes.RETURN));
        mn.maxLocals = 7;
        mn.maxStack = 8;
        return mn;
    }

    private static MethodNode buildInitSboxMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.initSboxMethod, "()V", null, null);
        InsnList il = mn.instructions;
        LabelNode lInit = new LabelNode();
        LabelNode lInitDone = new LabelNode();
        LabelNode lPass = new LabelNode();
        LabelNode lFy = new LabelNode();
        LabelNode lNextPass = new LabelNode();
        LabelNode lDone = new LabelNode();

        pushRawInt(il, 256);
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_INT));
        il.add(new VarInsnNode(Opcodes.ASTORE, 0));

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 2));
        il.add(lInit);
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(il, 256);
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lInitDone));
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new InsnNode(Opcodes.IASTORE));
        il.add(new IincInsnNode(2, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lInit));

        il.add(lInitDone);
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 1));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        pushRawInt(il, ctx.sboxSeedIdx);
        il.add(new InsnNode(Opcodes.IALOAD));
        pushRawInt(il, ctx.sboxSalt);
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 3));

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 4));
        il.add(lPass);
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new InsnNode(Opcodes.ICONST_2));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lDone));

        pushRawInt(il, 255);
        il.add(new VarInsnNode(Opcodes.ISTORE, 2));
        il.add(lFy);
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new JumpInsnNode(Opcodes.IFLE, lNextPass));


        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        pushRawInt(il, 0x2C9277B5);
        il.add(new InsnNode(Opcodes.IMUL));
        pushRawInt(il, 0xAC564B05);
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        pushRawInt(il, 37);
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 3));


        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        pushRawInt(il, 15);
        il.add(new InsnNode(Opcodes.IUSHR));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 3));


        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        pushRawInt(il, 0x7FFFFFFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new InsnNode(Opcodes.ICONST_1));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.IREM));
        il.add(new VarInsnNode(Opcodes.ISTORE, 5));


        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 6));
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IASTORE));
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new InsnNode(Opcodes.IASTORE));

        il.add(new IincInsnNode(2, -1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFy));

        il.add(lNextPass);
        il.add(new IincInsnNode(4, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lPass));

        il.add(lDone);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new FieldInsnNode(Opcodes.PUTSTATIC, ctx.owner, ctx.sboxField, "[I"));
        il.add(new InsnNode(Opcodes.RETURN));
        mn.maxLocals = 7;
        mn.maxStack = 6;
        return mn;
    }

    private static List<MethodNode> buildChunkedPoolInitMethods(ClassCryptoCtx ctx, String poolField, List<Long> data) {
        List<MethodNode> out = new ArrayList<>();
        String allocName = ctx.freshName();
        ctx.poolInitMethods.add(allocName);
        int total = data.size();
        int salt = ctx.rng.nextInt(128);

        MethodNode mAlloc = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, allocName, "()V", null, null);
        InsnList ail = mAlloc.instructions;
        pushRawInt(ail, total);
        ail.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_LONG));
        ail.add(new VarInsnNode(Opcodes.ASTORE, 0));
        ail.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        ail.add(new VarInsnNode(Opcodes.ASTORE, 1));

        for (int start = 0; start < total; start += COMPACT_POOL_CHUNK) {
            int end = Math.min(total, start + COMPACT_POOL_CHUNK);
            String chunkName = ctx.freshName();
            MethodNode cm = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, chunkName, "([J)V", null, null);
            InsnList cil = cm.instructions;
            for (int k = start; k < end; k++) {
                int r1 = k & 127;
                int r2 = (k * 7 + salt) & 127;
                long mask = (((long) ctx.ringVals[r1]) << 32) | (ctx.ringVals[r2] & 0xFFFFFFFFL);
                long enc = data.get(k).longValue() ^ mask;
                cil.add(new VarInsnNode(Opcodes.ALOAD, 0));
                pushRawInt(cil, k);
                cil.add(new LdcInsnNode(Long.valueOf(enc)));
                cil.add(new InsnNode(Opcodes.LASTORE));
            }
            cil.add(new InsnNode(Opcodes.RETURN));
            cm.maxLocals = 1;
            cm.maxStack = 4;
            out.add(cm);

            ail.add(new VarInsnNode(Opcodes.ALOAD, 0));
            ail.add(new MethodInsnNode(Opcodes.INVOKESTATIC, ctx.owner, chunkName, "([J)V", false));
        }


        LabelNode lLoop = new LabelNode();
        LabelNode lDone = new LabelNode();
        ail.add(new InsnNode(Opcodes.ICONST_0));
        ail.add(new VarInsnNode(Opcodes.ISTORE, 2));
        ail.add(lLoop);
        ail.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(ail, total);
        ail.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lDone));
        ail.add(new VarInsnNode(Opcodes.ALOAD, 0));
        ail.add(new VarInsnNode(Opcodes.ILOAD, 2));
        ail.add(new InsnNode(Opcodes.DUP2));
        ail.add(new InsnNode(Opcodes.LALOAD));
        ail.add(new VarInsnNode(Opcodes.ALOAD, 1));
        ail.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(ail, 127);
        ail.add(new InsnNode(Opcodes.IAND));
        ail.add(new InsnNode(Opcodes.IALOAD));
        ail.add(new InsnNode(Opcodes.I2L));
        pushRawInt(ail, 32);
        ail.add(new InsnNode(Opcodes.LSHL));
        ail.add(new VarInsnNode(Opcodes.ALOAD, 1));
        ail.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(ail, 7);
        ail.add(new InsnNode(Opcodes.IMUL));
        pushRawInt(ail, salt);
        ail.add(new InsnNode(Opcodes.IADD));
        pushRawInt(ail, 127);
        ail.add(new InsnNode(Opcodes.IAND));
        ail.add(new InsnNode(Opcodes.IALOAD));
        ail.add(new InsnNode(Opcodes.I2L));
        ail.add(new LdcInsnNode(Long.valueOf(0xFFFFFFFFL)));
        ail.add(new InsnNode(Opcodes.LAND));
        ail.add(new InsnNode(Opcodes.LOR));
        ail.add(new InsnNode(Opcodes.LXOR));
        ail.add(new InsnNode(Opcodes.LASTORE));
        ail.add(new IincInsnNode(2, 1));
        ail.add(new JumpInsnNode(Opcodes.GOTO, lLoop));

        ail.add(lDone);
        ail.add(new VarInsnNode(Opcodes.ALOAD, 0));
        ail.add(new FieldInsnNode(Opcodes.PUTSTATIC, ctx.owner, poolField, "[J"));
        ail.add(new InsnNode(Opcodes.RETURN));
        mAlloc.maxLocals = 3;
        mAlloc.maxStack = 10;
        out.add(mAlloc);
        return out;
    }

    private static List<MethodNode> buildInitStrTabMethods(ClassCryptoCtx ctx) {
        List<MethodNode> out = new ArrayList<>();
        MethodNode mInit = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.initStrTabMethod, "()V", null, null);
        InsnList il = mInit.instructions;


        int wordsLen = ctx.strTabWords.size();
        pushRawInt(il, wordsLen);
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_INT));
        il.add(new VarInsnNode(Opcodes.ASTORE, 0));
        for (int start = 0; start < wordsLen; start += COMPACT_STR_CHUNK) {
            int end = Math.min(wordsLen, start + COMPACT_STR_CHUNK);
            String chunkName = ctx.freshName();
            MethodNode cm = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, chunkName, "([I)V", null, null);
            InsnList cil = cm.instructions;
            for (int k = start; k < end; k++) {
                cil.add(new VarInsnNode(Opcodes.ALOAD, 0));
                pushRawInt(cil, k);
                pushRawInt(cil, ctx.strTabWords.get(k).intValue());
                cil.add(new InsnNode(Opcodes.IASTORE));
            }
            cil.add(new InsnNode(Opcodes.RETURN));
            cm.maxLocals = 1;
            cm.maxStack = 3;
            out.add(cm);

            il.add(new VarInsnNode(Opcodes.ALOAD, 0));
            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, ctx.owner, chunkName, "([I)V", false));
        }
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new FieldInsnNode(Opcodes.PUTSTATIC, ctx.owner, ctx.strTabWordsField, "[I"));


        int metaLen = ctx.strTabMeta.size();
        pushRawInt(il, metaLen);
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_INT));
        il.add(new VarInsnNode(Opcodes.ASTORE, 0));
        for (int start = 0; start < metaLen; start += COMPACT_STR_CHUNK) {
            int end = Math.min(metaLen, start + COMPACT_STR_CHUNK);
            String chunkName = ctx.freshName();
            MethodNode cm = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, chunkName, "([I)V", null, null);
            InsnList cil = cm.instructions;
            for (int k = start; k < end; k++) {
                cil.add(new VarInsnNode(Opcodes.ALOAD, 0));
                pushRawInt(cil, k);
                pushRawInt(cil, ctx.strTabMeta.get(k).intValue() ^ ctx.ringVals[k & 127]);
                cil.add(new InsnNode(Opcodes.IASTORE));
            }
            cil.add(new InsnNode(Opcodes.RETURN));
            cm.maxLocals = 1;
            cm.maxStack = 3;
            out.add(cm);

            il.add(new VarInsnNode(Opcodes.ALOAD, 0));
            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, ctx.owner, chunkName, "([I)V", false));
        }
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new FieldInsnNode(Opcodes.PUTSTATIC, ctx.owner, ctx.strTabMetaField, "[I"));
        il.add(new InsnNode(Opcodes.RETURN));
        mInit.maxLocals = 1;
        mInit.maxStack = 2;
        out.add(mInit);
        return out;
    }

    private static MethodNode buildDecStrTabMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.decStrTabMethod, "(I)Ljava/lang/String;", null, null);
        InsnList il = mn.instructions;


        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 1));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.sboxField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 2));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.strTabWordsField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 3));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.strTabMetaField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 4));


        il.add(new VarInsnNode(Opcodes.ILOAD, 0));
        il.add(new InsnNode(Opcodes.ICONST_3));
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new VarInsnNode(Opcodes.ISTORE, 5));


        il.add(new VarInsnNode(Opcodes.ALOAD, 4));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 6));


        il.add(new VarInsnNode(Opcodes.ALOAD, 4));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.ICONST_1));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.ICONST_1));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 7));


        il.add(new VarInsnNode(Opcodes.ALOAD, 4));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.ICONST_2));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.ICONST_2));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 8));


        il.add(new VarInsnNode(Opcodes.ILOAD, 7));
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_BYTE));
        il.add(new VarInsnNode(Opcodes.ASTORE, 9));


        il.add(new VarInsnNode(Opcodes.ILOAD, 0));
        pushRawInt(il, ctx.strTabMul);
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new VarInsnNode(Opcodes.ILOAD, 8));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, ctx.strTabSalt);
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new LdcInsnNode(Type.getObjectType(ctx.owner)));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Class", "getName", "()Ljava/lang/String;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "hashCode", "()I", false));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 0));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 10));


        LabelNode lLoop = new LabelNode();
        LabelNode lDone = new LabelNode();
        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 11));
        il.add(lLoop);
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 7));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lDone));


        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new InsnNode(Opcodes.ICONST_2));
        il.add(new InsnNode(Opcodes.IUSHR));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 13));


        il.add(new VarInsnNode(Opcodes.ALOAD, 3));
        il.add(new VarInsnNode(Opcodes.ILOAD, 13));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 13));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 24);
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new InsnNode(Opcodes.ICONST_3));
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.ICONST_3));
        il.add(new InsnNode(Opcodes.ISHL));
        il.add(new InsnNode(Opcodes.ISUB));
        il.add(new InsnNode(Opcodes.IUSHR));
        pushRawInt(il, 0xFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new VarInsnNode(Opcodes.ISTORE, 12));


        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        pushRawInt(il, 0x27D4EB2D);
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 8));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 2));
        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        pushRawInt(il, 255);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 10));


        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        pushRawInt(il, 13);
        il.add(new InsnNode(Opcodes.IUSHR));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 2));
        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        pushRawInt(il, 8);
        il.add(new InsnNode(Opcodes.IUSHR));
        pushRawInt(il, 255);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 0xFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new VarInsnNode(Opcodes.ISTORE, 13));


        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 13));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new InsnNode(Opcodes.I2B));
        il.add(new InsnNode(Opcodes.BASTORE));


        il.add(new VarInsnNode(Opcodes.ILOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 12));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 7);
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Integer", "rotateLeft", "(II)I", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 1));
        il.add(new VarInsnNode(Opcodes.ILOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 0));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 10));

        il.add(new IincInsnNode(11, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lLoop));

        il.add(lDone);
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/String"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, "java/nio/charset/StandardCharsets", "UTF_8", "Ljava/nio/charset/Charset;"));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/String", "<init>", "([BLjava/nio/charset/Charset;)V", false));
        il.add(new InsnNode(Opcodes.ARETURN));
        mn.maxLocals = 14;
        mn.maxStack = 8;
        return mn;
    }

    private static MethodNode buildIndyApiBsmMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(
                Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC,
                ctx.indyApiBsmMethod,
                "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;IIII)Ljava/lang/invoke/CallSite;",
                null,
                new String[] { "java/lang/Throwable" });
        InsnList il = mn.instructions;



        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "lookupClass", "()Ljava/lang/Class;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Class", "getClassLoader", "()Ljava/lang/ClassLoader;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 7));

        il.add(new InsnNode(Opcodes.ACONST_NULL));
        il.add(new VarInsnNode(Opcodes.ASTORE, 8));
        il.add(new InsnNode(Opcodes.ACONST_NULL));
        il.add(new VarInsnNode(Opcodes.ASTORE, 9));
        il.add(new InsnNode(Opcodes.ACONST_NULL));
        il.add(new VarInsnNode(Opcodes.ASTORE, 10));

        LabelNode lSkipOwner = new LabelNode();
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new JumpInsnNode(Opcodes.IFLT, lSkipOwner));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        ctx.emitDecryptTableStringCall(il);
        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ALOAD, 7));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Class", "forName", "(Ljava/lang/String;ZLjava/lang/ClassLoader;)Ljava/lang/Class;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 8));
        il.add(lSkipOwner);

        LabelNode lSkipName = new LabelNode();
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new JumpInsnNode(Opcodes.IFLT, lSkipName));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        ctx.emitDecryptTableStringCall(il);
        il.add(new VarInsnNode(Opcodes.ASTORE, 9));
        il.add(lSkipName);

        LabelNode lSkipDesc = new LabelNode();
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new JumpInsnNode(Opcodes.IFLT, lSkipDesc));
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        ctx.emitDecryptTableStringCall(il);
        il.add(new VarInsnNode(Opcodes.ALOAD, 7));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/invoke/MethodType", "fromMethodDescriptorString", "(Ljava/lang/String;Ljava/lang/ClassLoader;)Ljava/lang/invoke/MethodType;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 10));
        il.add(lSkipDesc);

        LabelNode lStatic = new LabelNode();
        LabelNode lVirtual = new LabelNode();
        LabelNode lNew = new LabelNode();
        LabelNode lGetStatic = new LabelNode();
        LabelNode lLookup = new LabelNode();
        LabelNode lConstCls = new LabelNode();
        LabelNode lBoundClsMethod = new LabelNode();
        LabelNode lANewArray = new LabelNode();
        LabelNode lDefault = new LabelNode();
        LabelNode lFinish = new LabelNode();

        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new LookupSwitchInsnNode(
                lDefault,
                new int[] {
                        BootMiniVm.CALL_STATIC,
                        BootMiniVm.CALL_VIRTUAL,
                        BootMiniVm.CALL_NEW,
                        BootMiniVm.CALL_GETSTATIC,
                        BootMiniVm.CALL_LOOKUP,
                        INDY_CONST_CLS,
                        INDY_BOUND_CLASS_METHOD,
                        INDY_ANEWARRAY
                },
                new LabelNode[] { lStatic, lVirtual, lNew, lGetStatic, lLookup, lConstCls, lBoundClsMethod, lANewArray }));

        il.add(lStatic);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findStatic",
                "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lVirtual);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findVirtual",
                "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lNew);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findConstructor",
                "(Ljava/lang/Class;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lGetStatic);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodType", "returnType", "()Ljava/lang/Class;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findStaticGetter",
                "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lLookup);
        il.add(new LdcInsnNode(Type.getObjectType("java/lang/invoke/MethodHandles$Lookup")));
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/invoke/MethodHandles", "constant",
                "(Ljava/lang/Class;Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lConstCls);
        il.add(new LdcInsnNode(Type.getObjectType("java/lang/Class")));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/invoke/MethodHandles", "constant",
                "(Ljava/lang/Class;Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lBoundClsMethod);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new LdcInsnNode(Type.getObjectType("java/lang/Class")));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findVirtual",
                "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle", "bindTo",
                "(Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lANewArray);
        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new LdcInsnNode(Type.getObjectType("java/lang/reflect/Array")));
        il.add(new VarInsnNode(Opcodes.ALOAD, 9));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "findStatic",
                "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 8));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle", "bindTo",
                "(Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new JumpInsnNode(Opcodes.GOTO, lFinish));

        il.add(lDefault);
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/IllegalStateException"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/IllegalStateException", "<init>", "()V", false));
        il.add(new InsnNode(Opcodes.ATHROW));

        il.add(lFinish);
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/invoke/ConstantCallSite"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new VarInsnNode(Opcodes.ALOAD, 11));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle", "asFixedArity", "()Ljava/lang/invoke/MethodHandle;", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 2));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandle", "asType",
                "(Ljava/lang/invoke/MethodType;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/invoke/ConstantCallSite", "<init>", "(Ljava/lang/invoke/MethodHandle;)V", false));
        il.add(new InsnNode(Opcodes.ARETURN));

        mn.maxLocals = 12;
        mn.maxStack = 6;
        return mn;
    }

    private static boolean isSensitiveInternalName(String internalName) {
        if (internalName == null) return false;
        return internalName.startsWith("javax/crypto/")
                || internalName.equals("java/security/MessageDigest")
                || internalName.equals("java/security/CodeSource")
                || internalName.equals("java/security/ProtectionDomain")
                || internalName.startsWith("java/util/zip/")
                || internalName.startsWith("java/nio/file/")
                || internalName.equals("sun/misc/Unsafe")
                || internalName.equals("jdk/internal/misc/Unsafe")
                || internalName.startsWith("java/lang/module/")
                || internalName.equals("java/lang/ModuleLayer")
                || internalName.startsWith("cpw/mods/modlauncher/")
                || internalName.equals("net/minecraftforge/fml/loading/moddiscovery/ModDirTransformerDiscoverer")
                || internalName.equals("java/net/URLDecoder")
                || internalName.equals("java/net/URI");
    }

    private static boolean isThrowableType(Type t) {
        if (t.getSort() != Type.OBJECT) return false;
        String n = t.getInternalName();
        return n.equals("java/lang/Throwable")
                || n.endsWith("Exception")
                || n.endsWith("Error");
    }

    private static boolean isGenericSafeType(Type t) {
        if (t.getSort() != Type.OBJECT) return true;
        String n = t.getInternalName();
        return n.equals("java/lang/Object")
                || n.equals("java/lang/String")
                || n.equals("java/lang/Class")
                || n.equals("java/lang/ClassLoader")
                || n.equals("java/lang/Throwable")
                || n.equals("java/lang/Runnable")
                || n.equals("java/util/Optional")
                || n.equals("java/lang/invoke/MethodHandle")
                || n.equals("java/lang/invoke/MethodType")
                || n.equals("java/lang/invoke/MethodHandles$Lookup")
                || n.equals("java/util/function/Supplier")
                || n.equals("java/util/function/Consumer")
                || n.equals("java/util/function/IntSupplier")
                || n.equals("java/util/function/LongSupplier")
                || n.equals("java/util/function/BooleanSupplier")
                || n.equals("java/util/function/IntConsumer");
    }

    private static Type eraseIndyType(Type t, boolean keepGenericSafe) {
        int sort = t.getSort();
        if (sort != Type.OBJECT && sort != Type.ARRAY) {
            return t;
        }
        if (sort == Type.ARRAY) {
            Type elem = t.getElementType();
            if (elem.getSort() != Type.OBJECT) {
                return t;
            }
            if (!isSensitiveInternalName(elem.getInternalName())
                    && (keepGenericSafe || "java/lang/Object".equals(elem.getInternalName()))) {
                return t;
            }
            return Type.getType("[Ljava/lang/Object;");
        }
        if (isThrowableType(t)) {
            return Type.getObjectType("java/lang/Throwable");
        }
        if (keepGenericSafe && !isSensitiveInternalName(t.getInternalName())) {
            return t;
        }
        return Type.getObjectType("java/lang/Object");
    }

    private static int eraseApisWithIndy(ClassCryptoCtx ctx, ClassNode cn, MethodNode mn, ClassLoader verifyLoader) {
        MethodNode backup = cloneMethodNode(mn);

        MethodNode cand1 = cloneMethodNode(backup);
        cand1.maxStack = Math.max(cand1.maxStack + 16, 32);
        int count1 = rewriteMethodApisWithIndy(ctx, cn, cand1, false);
        if (count1 == 0) return 0;
        if (verifyMethod(cn, cand1, verifyLoader)) {
            mn.instructions = cand1.instructions;
            mn.tryCatchBlocks = cand1.tryCatchBlocks;
            mn.maxStack = Math.max(mn.maxStack, cand1.maxStack);
            mn.maxLocals = Math.max(mn.maxLocals, cand1.maxLocals);
            return count1;
        }

        MethodNode cand2 = cloneMethodNode(backup);
        cand2.maxStack = Math.max(cand2.maxStack + 16, 32);
        int count2 = rewriteMethodApisWithIndy(ctx, cn, cand2, true);
        if (count2 > 0 && verifyMethod(cn, cand2, verifyLoader)) {
            mn.instructions = cand2.instructions;
            mn.tryCatchBlocks = cand2.tryCatchBlocks;
            mn.maxStack = Math.max(mn.maxStack, cand2.maxStack);
            mn.maxLocals = Math.max(mn.maxLocals, cand2.maxLocals);
            return count2;
        }
        return 0;
    }

    private static int rewriteMethodApisWithIndy(ClassCryptoCtx ctx, ClassNode cn, MethodNode mn, boolean keepGenericSafe) {
        for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; ) {
            AbstractInsnNode next = p.getNext();
            if (p instanceof FrameNode) mn.instructions.remove(p);
            p = next;
        }
        Handle bsm = new Handle(
                Opcodes.H_INVOKESTATIC,
                ctx.owner,
                ctx.indyApiBsmMethod,
                "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;IIII)Ljava/lang/invoke/CallSite;",
                false);
        int erased = 0;


        for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; ) {
            AbstractInsnNode next = p.getNext();
            if (p instanceof TypeInsnNode && p.getOpcode() == Opcodes.NEW) {
                TypeInsnNode newInsn = (TypeInsnNode) p;
                String targetOwner = newInsn.desc;
                if (!targetOwner.equals(cn.name)
                        && !targetOwner.startsWith("javax/auper/endofsrparasites/")
                        && next != null && next.getOpcode() == Opcodes.DUP) {
                    MethodInsnNode matchingInit = findFlatMatchingConstructor(next.getNext(), targetOwner);
                    if (matchingInit != null) {
                        Type[] origArgs = Type.getArgumentTypes(matchingInit.desc);
                        Type[] erasedArgs = new Type[origArgs.length];
                        for (int i = 0; i < origArgs.length; i++) {
                            erasedArgs[i] = eraseIndyType(origArgs[i], keepGenericSafe);
                        }
                        Type retType = eraseIndyType(Type.getObjectType(targetOwner), keepGenericSafe);
                        String csDesc = Type.getMethodDescriptor(retType, erasedArgs);
                        AbstractInsnNode afterInit = matchingInit.getNext();
                        mn.instructions.remove(newInsn);
                        mn.instructions.remove(next);
                        if (ctx.isCallerSensitive(targetOwner, "<init>", matchingInit.desc)) {
                            String[] tr = ctx.getOrCreateCsTrampoline(Opcodes.INVOKESPECIAL, targetOwner, "<init>", matchingInit.desc, false);
                            int ownerId = ctx.addEncryptedTableString(cn.name.replace('/', '.'));
                            int nameId = ctx.addEncryptedTableString(tr[0]);
                            int descId = ctx.addEncryptedTableString(tr[1]);
                            mn.instructions.insertBefore(matchingInit,
                                    new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                            BootMiniVm.CALL_STATIC, ownerId, nameId, descId));
                        } else {
                            int ownerId = ctx.addEncryptedTableString(targetOwner.replace('/', '.'));
                            int descId = ctx.addEncryptedTableString(matchingInit.desc);
                            mn.instructions.insertBefore(matchingInit,
                                    new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                            BootMiniVm.CALL_NEW, ownerId, -1, descId));
                        }
                        mn.instructions.remove(matchingInit);
                        erased++;
                        p = afterInit;
                        continue;
                    }
                }
            }
            p = next;
        }


        Type methodRetType = Type.getReturnType(mn.desc);
        for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; ) {
            AbstractInsnNode next = p.getNext();
            if (p instanceof MethodInsnNode) {
                MethodInsnNode mi = (MethodInsnNode) p;
                int op = mi.getOpcode();
                if ((op == Opcodes.INVOKESTATIC || op == Opcodes.INVOKEVIRTUAL || op == Opcodes.INVOKEINTERFACE)
                        && !mi.owner.equals(cn.name)
                        && !mi.owner.startsWith("[")
                        && !mi.owner.equals("java/lang/invoke/VarHandle")
                        && !(mi.owner.equals("java/lang/invoke/MethodHandle") && ("invoke".equals(mi.name) || "invokeExact".equals(mi.name)))
                        && !(mi.owner.equals("java/lang/Object") && "clone".equals(mi.name))) {
                    if (op == Opcodes.INVOKESTATIC
                            && "java/lang/invoke/MethodHandles".equals(mi.owner)
                            && "lookup".equals(mi.name)
                            && "()Ljava/lang/invoke/MethodHandles$Lookup;".equals(mi.desc)) {
                        Type retType = eraseIndyType(Type.getReturnType(mi.desc), keepGenericSafe);
                        String csDesc = Type.getMethodDescriptor(retType);
                        mn.instructions.insertBefore(mi,
                                new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                        BootMiniVm.CALL_LOOKUP, -1, -1, -1));
                        mn.instructions.remove(mi);
                        erased++;
                    } else {
                        int kind = (op == Opcodes.INVOKESTATIC) ? BootMiniVm.CALL_STATIC : BootMiniVm.CALL_VIRTUAL;
                        Type[] origArgs = Type.getArgumentTypes(mi.desc);
                        Type origRet = Type.getReturnType(mi.desc);
                        Type[] csArgs;
                        if (op == Opcodes.INVOKESTATIC) {
                            csArgs = new Type[origArgs.length];
                            for (int i = 0; i < origArgs.length; i++) {
                                csArgs[i] = eraseIndyType(origArgs[i], keepGenericSafe);
                            }
                        } else {
                            csArgs = new Type[origArgs.length + 1];
                            csArgs[0] = Type.getObjectType("java/lang/Object");
                            for (int i = 0; i < origArgs.length; i++) {
                                csArgs[i + 1] = eraseIndyType(origArgs[i], keepGenericSafe);
                            }
                        }
                        Type csRet = eraseIndyType(origRet, keepGenericSafe);
                        String csDesc = Type.getMethodDescriptor(csRet, csArgs);
                        if (ctx.isCallerSensitive(mi.owner, mi.name, mi.desc)) {
                            String[] tr = ctx.getOrCreateCsTrampoline(op, mi.owner, mi.name, mi.desc, mi.itf);
                            int ownerId = ctx.addEncryptedTableString(cn.name.replace('/', '.'));
                            int nameId = ctx.addEncryptedTableString(tr[0]);
                            int descId = ctx.addEncryptedTableString(tr[1]);
                            mn.instructions.insertBefore(mi,
                                    new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                            BootMiniVm.CALL_STATIC, ownerId, nameId, descId));
                        } else {
                            int ownerId = ctx.addEncryptedTableString(mi.owner.replace('/', '.'));
                            int nameId = ctx.addEncryptedTableString(mi.name);
                            int descId = ctx.addEncryptedTableString(mi.desc);
                            mn.instructions.insertBefore(mi,
                                    new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                            kind, ownerId, nameId, descId));
                        }
                        mn.instructions.remove(mi);
                        erased++;
                    }
                }
            } else if (p instanceof FieldInsnNode && p.getOpcode() == Opcodes.GETSTATIC) {
                FieldInsnNode fi = (FieldInsnNode) p;
                if (!fi.owner.equals(cn.name) && !fi.owner.startsWith("[")) {
                    Type fType = Type.getType(fi.desc);
                    Type csRet = eraseIndyType(fType, keepGenericSafe);
                    String csDesc = Type.getMethodDescriptor(csRet);
                    int ownerId = ctx.addEncryptedTableString(fi.owner.replace('/', '.'));
                    int nameId = ctx.addEncryptedTableString(fi.name);
                    int descId = ctx.addEncryptedTableString("()" + fi.desc);
                    mn.instructions.insertBefore(fi,
                            new InvokeDynamicInsnNode(ctx.freshName(), csDesc, bsm,
                                    BootMiniVm.CALL_GETSTATIC, ownerId, nameId, descId));
                    mn.instructions.remove(fi);
                    erased++;
                }
            } else if (p instanceof TypeInsnNode) {
                TypeInsnNode ti = (TypeInsnNode) p;
                int op = ti.getOpcode();
                String targetName = ti.desc;
                boolean sensitive = isSensitiveInternalName(targetName) || containsSensitiveTypeDesc(targetName);
                if (sensitive && (op == Opcodes.CHECKCAST || op == Opcodes.INSTANCEOF)) {
                    String clsName = targetName.startsWith("[") ? targetName.replace('/', '.') : targetName.replace('/', '.');
                    int ownerId = ctx.addEncryptedTableString(clsName);
                    int nameId = ctx.addEncryptedTableString(op == Opcodes.CHECKCAST ? "cast" : "isInstance");
                    String mDesc = (op == Opcodes.CHECKCAST) ? "(Ljava/lang/Object;)Ljava/lang/Object;" : "(Ljava/lang/Object;)Z";
                    int descId = ctx.addEncryptedTableString(mDesc);
                    mn.instructions.insertBefore(ti,
                            new InvokeDynamicInsnNode(ctx.freshName(), mDesc, bsm,
                                    INDY_BOUND_CLASS_METHOD, ownerId, nameId, descId));
                    mn.instructions.remove(ti);
                    erased++;
                } else if (sensitive && op == Opcodes.ANEWARRAY) {
                    String clsName = targetName.startsWith("[") ? targetName.replace('/', '.') : targetName.replace('/', '.');
                    int ownerId = ctx.addEncryptedTableString(clsName);
                    int nameId = ctx.addEncryptedTableString("newInstance");
                    int descId = ctx.addEncryptedTableString("(Ljava/lang/Class;I)Ljava/lang/Object;");
                    mn.instructions.insertBefore(ti,
                            new InvokeDynamicInsnNode(ctx.freshName(), "(I)[Ljava/lang/Object;", bsm,
                                    INDY_ANEWARRAY, ownerId, nameId, descId));
                    mn.instructions.remove(ti);
                    erased++;
                }
            } else if (p instanceof LdcInsnNode && ((LdcInsnNode) p).cst instanceof Type) {
                Type t = (Type) ((LdcInsnNode) p).cst;
                if ((t.getSort() == Type.OBJECT || t.getSort() == Type.ARRAY)
                        && !t.getInternalName().equals(cn.name)) {
                    String clsName = (t.getSort() == Type.ARRAY)
                            ? t.getDescriptor().replace('/', '.')
                            : t.getInternalName().replace('/', '.');
                    int ownerId = ctx.addEncryptedTableString(clsName);
                    Type csRet = keepGenericSafe ? Type.getObjectType("java/lang/Class") : Type.getObjectType("java/lang/Object");
                    mn.instructions.insertBefore(p,
                            new InvokeDynamicInsnNode(ctx.freshName(), Type.getMethodDescriptor(csRet), bsm,
                                    INDY_CONST_CLS, ownerId, -1, -1));
                    mn.instructions.remove(p);
                    erased++;
                }
            } else if (p.getOpcode() == Opcodes.ARETURN
                    && (methodRetType.getSort() == Type.OBJECT || methodRetType.getSort() == Type.ARRAY)
                    && !"java/lang/Object".equals(methodRetType.getInternalName())
                    && !isSensitiveInternalName(methodRetType.getInternalName())) {
                mn.instructions.insertBefore(p, new TypeInsnNode(Opcodes.CHECKCAST, methodRetType.getInternalName()));
            } else if (p instanceof FieldInsnNode
                    && (p.getOpcode() == Opcodes.PUTSTATIC || p.getOpcode() == Opcodes.PUTFIELD)) {
                FieldInsnNode fi = (FieldInsnNode) p;
                Type ft = Type.getType(fi.desc);
                if ((ft.getSort() == Type.OBJECT || ft.getSort() == Type.ARRAY)
                        && !"java/lang/Object".equals(ft.getInternalName())
                        && !isSensitiveInternalName(ft.getInternalName())) {
                    mn.instructions.insertBefore(p, new TypeInsnNode(Opcodes.CHECKCAST, ft.getInternalName()));
                }
            }
            p = next;
        }
        return erased;
    }





    private static MethodInsnNode findFlatMatchingConstructor(AbstractInsnNode start, String targetOwner) {
        int relDepth = 0;
        for (AbstractInsnNode cur = start; cur != null; cur = cur.getNext()) {
            int op = cur.getOpcode();
            if (cur instanceof LabelNode || cur instanceof JumpInsnNode
                    || cur instanceof TableSwitchInsnNode || cur instanceof LookupSwitchInsnNode
                    || isTerminatorOp(op)) {
                return null;
            }
            if (cur instanceof MethodInsnNode) {
                MethodInsnNode mi = (MethodInsnNode) cur;
                if (op == Opcodes.INVOKESPECIAL && "<init>".equals(mi.name) && targetOwner.equals(mi.owner)) {
                    int argSlots = 0;
                    for (Type t : Type.getArgumentTypes(mi.desc)) argSlots += t.getSize();
                    if (relDepth == argSlots) {
                        return mi;
                    }
                    return null;
                }
            }
            int delta = simpleStackDelta(cur);
            if (delta == Integer.MIN_VALUE) return null;
            relDepth += delta;
            if (relDepth < 0) return null;
        }
        return null;
    }

    private static int simpleStackDelta(AbstractInsnNode insn) {
        int op = insn.getOpcode();
        if (op < 0) return 0;
        switch (op) {
            case Opcodes.ACONST_NULL:
            case Opcodes.ICONST_M1: case Opcodes.ICONST_0: case Opcodes.ICONST_1:
            case Opcodes.ICONST_2: case Opcodes.ICONST_3: case Opcodes.ICONST_4: case Opcodes.ICONST_5:
            case Opcodes.FCONST_0: case Opcodes.FCONST_1: case Opcodes.FCONST_2:
            case Opcodes.BIPUSH: case Opcodes.SIPUSH:
            case Opcodes.ILOAD: case Opcodes.FLOAD: case Opcodes.ALOAD:
            case Opcodes.DUP:
                return 1;
            case Opcodes.LCONST_0: case Opcodes.LCONST_1:
            case Opcodes.DCONST_0: case Opcodes.DCONST_1:
            case Opcodes.LLOAD: case Opcodes.DLOAD:
            case Opcodes.DUP2:
                return 2;
            case Opcodes.LDC: {
                Object c = ((LdcInsnNode) insn).cst;
                return (c instanceof Long || c instanceof Double) ? 2 : 1;
            }
            case Opcodes.IALOAD: case Opcodes.FALOAD: case Opcodes.AALOAD:
            case Opcodes.BALOAD: case Opcodes.CALOAD: case Opcodes.SALOAD:
            case Opcodes.POP:
            case Opcodes.IADD: case Opcodes.ISUB: case Opcodes.IMUL: case Opcodes.IDIV: case Opcodes.IREM:
            case Opcodes.ISHL: case Opcodes.ISHR: case Opcodes.IUSHR: case Opcodes.IAND: case Opcodes.IOR: case Opcodes.IXOR:
            case Opcodes.FADD: case Opcodes.FSUB: case Opcodes.FMUL: case Opcodes.FDIV: case Opcodes.FREM:
            case Opcodes.L2I: case Opcodes.L2F: case Opcodes.D2I: case Opcodes.D2F:
            case Opcodes.LSHL: case Opcodes.LSHR: case Opcodes.LUSHR:
                return -1;
            case Opcodes.LALOAD: case Opcodes.DALOAD:
            case Opcodes.INEG: case Opcodes.LNEG: case Opcodes.FNEG: case Opcodes.DNEG:
            case Opcodes.I2F: case Opcodes.F2I: case Opcodes.L2D: case Opcodes.D2L:
            case Opcodes.I2B: case Opcodes.I2C: case Opcodes.I2S:
            case Opcodes.ARRAYLENGTH: case Opcodes.NEWARRAY: case Opcodes.ANEWARRAY:
            case Opcodes.CHECKCAST: case Opcodes.INSTANCEOF: case Opcodes.SWAP:
            case Opcodes.IINC:
                return 0;
            case Opcodes.I2L: case Opcodes.I2D: case Opcodes.F2L: case Opcodes.F2D:
                return 1;
            case Opcodes.LADD: case Opcodes.LSUB: case Opcodes.LMUL: case Opcodes.LDIV: case Opcodes.LREM:
            case Opcodes.LAND: case Opcodes.LOR: case Opcodes.LXOR:
            case Opcodes.DADD: case Opcodes.DSUB: case Opcodes.DMUL: case Opcodes.DDIV: case Opcodes.DREM:
            case Opcodes.POP2:
                return -2;
            case Opcodes.IASTORE: case Opcodes.FASTORE: case Opcodes.AASTORE:
            case Opcodes.BASTORE: case Opcodes.CASTORE: case Opcodes.SASTORE:
                return -3;
            case Opcodes.LASTORE: case Opcodes.DASTORE:
                return -4;
            case Opcodes.GETSTATIC:
                return Type.getType(((FieldInsnNode) insn).desc).getSize();
            case Opcodes.GETFIELD:
                return Type.getType(((FieldInsnNode) insn).desc).getSize() - 1;
            case Opcodes.INVOKESTATIC:
            case Opcodes.INVOKEVIRTUAL:
            case Opcodes.INVOKEINTERFACE:
            case Opcodes.INVOKESPECIAL: {
                MethodInsnNode mi = (MethodInsnNode) insn;
                int d = Type.getReturnType(mi.desc).getSize();
                for (Type t : Type.getArgumentTypes(mi.desc)) d -= t.getSize();
                if (op != Opcodes.INVOKESTATIC) d -= 1;
                return d;
            }
            case Opcodes.INVOKEDYNAMIC: {
                InvokeDynamicInsnNode idi = (InvokeDynamicInsnNode) insn;
                int d = Type.getReturnType(idi.desc).getSize();
                for (Type t : Type.getArgumentTypes(idi.desc)) d -= t.getSize();
                return d;
            }
            default:
                return Integer.MIN_VALUE;
        }
    }

    private static void emitPairHashBytecode(InsnList il, int strSlot, int idxSlot, int hashSlot, boolean fromStackTrace, int frameSlot, int secondStrSlot) {
        if (fromStackTrace) {

            il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/Throwable"));
            il.add(new InsnNode(Opcodes.DUP));
            il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/Throwable", "<init>", "()V", false));
            il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Throwable", "getStackTrace", "()[Ljava/lang/StackTraceElement;", false));
            il.add(new InsnNode(Opcodes.ICONST_1));
            il.add(new InsnNode(Opcodes.AALOAD));
            il.add(new VarInsnNode(Opcodes.ASTORE, frameSlot));
            il.add(new VarInsnNode(Opcodes.ALOAD, frameSlot));
            il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/StackTraceElement", "getClassName", "()Ljava/lang/String;", false));
            il.add(new VarInsnNode(Opcodes.ASTORE, strSlot));
        }

        il.add(new LdcInsnNode(Long.valueOf(0xCBF29CE484222325L)));
        il.add(new VarInsnNode(Opcodes.LSTORE, hashSlot));

        LabelNode l1 = new LabelNode();
        LabelNode l1Done = new LabelNode();
        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, idxSlot));
        il.add(l1);
        il.add(new VarInsnNode(Opcodes.ILOAD, idxSlot));
        il.add(new VarInsnNode(Opcodes.ALOAD, strSlot));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "length", "()I", false));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, l1Done));
        il.add(new VarInsnNode(Opcodes.LLOAD, hashSlot));
        il.add(new VarInsnNode(Opcodes.ALOAD, strSlot));
        il.add(new VarInsnNode(Opcodes.ILOAD, idxSlot));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "charAt", "(I)C", false));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0x100000001B3L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, hashSlot));
        il.add(new IincInsnNode(idxSlot, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, l1));

        il.add(l1Done);
        il.add(new VarInsnNode(Opcodes.LLOAD, hashSlot));
        il.add(new LdcInsnNode(Long.valueOf(0x9E3779B97F4A7C15L)));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, hashSlot));

        if (fromStackTrace) {
            il.add(new VarInsnNode(Opcodes.ALOAD, frameSlot));
            il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/StackTraceElement", "getMethodName", "()Ljava/lang/String;", false));
            il.add(new VarInsnNode(Opcodes.ASTORE, strSlot));
        } else {
            il.add(new VarInsnNode(Opcodes.ALOAD, secondStrSlot));
            il.add(new VarInsnNode(Opcodes.ASTORE, strSlot));
        }

        LabelNode l2 = new LabelNode();
        LabelNode l2Done = new LabelNode();
        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, idxSlot));
        il.add(l2);
        il.add(new VarInsnNode(Opcodes.ILOAD, idxSlot));
        il.add(new VarInsnNode(Opcodes.ALOAD, strSlot));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "length", "()I", false));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, l2Done));
        il.add(new VarInsnNode(Opcodes.LLOAD, hashSlot));
        il.add(new VarInsnNode(Opcodes.ALOAD, strSlot));
        il.add(new VarInsnNode(Opcodes.ILOAD, idxSlot));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "charAt", "(I)C", false));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0x100000001B3L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, hashSlot));
        il.add(new IincInsnNode(idxSlot, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, l2));
        il.add(l2Done);
    }

    private static MethodNode buildDecAMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.decAMethod, "(JIII)Ljava/lang/String;", null, null);
        InsnList il = mn.instructions;


        emitPairHashBytecode(il, 6, 7, 8, true, 5, -1);

        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 10));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.sboxField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.poolAField, "[J"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 12));


        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.LLOAD, 0));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0x9E3779B97F4A7C15L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 32);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        pushRawInt(il, 7);
        il.add(new InsnNode(Opcodes.IUSHR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 8));

        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_CHAR));
        il.add(new VarInsnNode(Opcodes.ASTORE, 13));

        LabelNode lOuter = new LabelNode();
        LabelNode lOuterDone = new LabelNode();
        LabelNode lRound = new LabelNode();
        LabelNode lRoundDone = new LabelNode();

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 14));
        il.add(lOuter);
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lOuterDone));


        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.LALOAD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 15));
        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.LSTORE, 17));

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 19));
        il.add(lRound);
        il.add(new VarInsnNode(Opcodes.ILOAD, 19));
        pushRawInt(il, 6);
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lRoundDone));


        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new LdcInsnNode(Long.valueOf(0x9E3779B97F4A7C15L)));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 17));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        pushRawInt(il, 29);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0xBF58476D1CE4E5B9L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, 17));


        il.add(new VarInsnNode(Opcodes.ALOAD, 11));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new LdcInsnNode(Long.valueOf(255L)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 20));


        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        pushRawInt(il, 31);
        il.add(new InsnNode(Opcodes.IAND));
        pushRawInt(il, 7);
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateLeft", "(JI)J", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        il.add(new VarInsnNode(Opcodes.ILOAD, 19));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 17);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 17));

        il.add(new IincInsnNode(19, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lRound));

        il.add(lRoundDone);

        il.add(new VarInsnNode(Opcodes.ALOAD, 13));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        pushRawInt(il, 24);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new LdcInsnNode(Long.valueOf(31L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        pushRawInt(il, 33);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.I2C));
        il.add(new InsnNode(Opcodes.CASTORE));


        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        il.add(new InsnNode(Opcodes.LXOR));
        pushRawInt(il, 19);
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateLeft", "(JI)J", false));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 2));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 8));

        il.add(new IincInsnNode(14, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lOuter));

        il.add(lOuterDone);
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/String"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new VarInsnNode(Opcodes.ALOAD, 13));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/String", "<init>", "([C)V", false));
        il.add(new InsnNode(Opcodes.ARETURN));
        mn.maxLocals = 21;
        mn.maxStack = 10;
        return mn;
    }

    private static MethodNode buildDecBMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC, ctx.decBMethod, "(IJII)Ljava/lang/String;", null, null);
        InsnList il = mn.instructions;



        emitPairHashBytecode(il, 6, 7, 8, true, 5, -1);

        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 10));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.sboxField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 11));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.poolBField, "[J"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 12));


        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.LLOAD, 1));
        pushRawInt(il, 13);
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateLeft", "(JI)J", false));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0xBF58476D1CE4E5B9L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        pushRawInt(il, 53);
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 24);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 8));

        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_CHAR));
        il.add(new VarInsnNode(Opcodes.ASTORE, 13));

        LabelNode lOuter = new LabelNode();
        LabelNode lOuterDone = new LabelNode();
        LabelNode lRound = new LabelNode();
        LabelNode lRoundDone = new LabelNode();

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 14));
        il.add(lOuter);
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 3));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lOuterDone));


        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 0));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.LALOAD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 15));


        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        pushRawInt(il, 32);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new VarInsnNode(Opcodes.ISTORE, 17));

        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        pushRawInt(il, 16);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new VarInsnNode(Opcodes.ISTORE, 18));

        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new VarInsnNode(Opcodes.ISTORE, 19));


        il.add(new InsnNode(Opcodes.ICONST_3));
        il.add(new VarInsnNode(Opcodes.ISTORE, 20));
        il.add(lRound);
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        il.add(new JumpInsnNode(Opcodes.IFLT, lRoundDone));


        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.ILOAD, 17));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 16);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0x9E3779B97F4A7C15L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 21));


        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        pushRawInt(il, 27);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0x94D049BB133111EBL)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, 21));



        il.add(new VarInsnNode(Opcodes.ALOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 18));
        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 255);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        pushRawInt(il, 8);
        il.add(new InsnNode(Opcodes.ISHL));

        il.add(new VarInsnNode(Opcodes.ALOAD, 11));
        il.add(new VarInsnNode(Opcodes.ILOAD, 18));
        pushRawInt(il, 8);
        il.add(new InsnNode(Opcodes.IUSHR));
        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        pushRawInt(il, 8);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 255);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.IXOR));

        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 20));
        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        pushRawInt(il, 16);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        pushRawInt(il, 0xFFFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IXOR));

        il.add(new VarInsnNode(Opcodes.LLOAD, 21));
        pushRawInt(il, 32);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.L2I));
        pushRawInt(il, 0xFFFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IXOR));
        il.add(new VarInsnNode(Opcodes.ISTORE, 23));


        il.add(new VarInsnNode(Opcodes.ILOAD, 19));
        il.add(new VarInsnNode(Opcodes.ILOAD, 23));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 0xFFFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new VarInsnNode(Opcodes.ISTORE, 24));
        il.add(new VarInsnNode(Opcodes.ILOAD, 18));
        il.add(new VarInsnNode(Opcodes.ISTORE, 19));
        il.add(new VarInsnNode(Opcodes.ILOAD, 24));
        il.add(new VarInsnNode(Opcodes.ISTORE, 18));

        il.add(new IincInsnNode(20, -1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lRound));

        il.add(lRoundDone);
        il.add(new VarInsnNode(Opcodes.ALOAD, 13));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 19));
        pushRawInt(il, 0xFFFF);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.I2C));
        il.add(new InsnNode(Opcodes.CASTORE));


        il.add(new VarInsnNode(Opcodes.LLOAD, 8));
        il.add(new VarInsnNode(Opcodes.LLOAD, 15));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0xBF58476D1CE4E5B9L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.ALOAD, 10));
        il.add(new VarInsnNode(Opcodes.ILOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 4));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 8));

        il.add(new IincInsnNode(14, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lOuter));

        il.add(lOuterDone);
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/String"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new VarInsnNode(Opcodes.ALOAD, 13));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/String", "<init>", "([C)V", false));
        il.add(new InsnNode(Opcodes.ARETURN));
        mn.maxLocals = 25;
        mn.maxStack = 10;
        return mn;
    }

    private static MethodNode buildDecCMethod(ClassCryptoCtx ctx) {
        MethodNode mn = new MethodNode(
                Opcodes.ACC_PRIVATE | Opcodes.ACC_STATIC,
                ctx.decCMethod,
                "(Ljava/lang/invoke/MethodHandles$Lookup;Ljava/lang/String;Ljava/lang/invoke/MethodType;JIII)Ljava/lang/invoke/CallSite;",
                null,
                null);
        InsnList il = mn.instructions;


        il.add(new VarInsnNode(Opcodes.ALOAD, 0));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/invoke/MethodHandles$Lookup", "lookupClass", "()Ljava/lang/Class;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Class", "getName", "()Ljava/lang/String;", false));
        il.add(new VarInsnNode(Opcodes.ASTORE, 8));
        emitPairHashBytecode(il, 8, 9, 10, false, -1, 1);

        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 12));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.sboxField, "[I"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 13));
        il.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.poolCField, "[J"));
        il.add(new VarInsnNode(Opcodes.ASTORE, 14));



        il.add(new VarInsnNode(Opcodes.LLOAD, 10));
        il.add(new VarInsnNode(Opcodes.LLOAD, 3));
        pushRawInt(il, 17);
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateRight", "(JI)J", false));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0x94D049BB133111EBL)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        pushRawInt(il, 19);
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 29);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        pushRawInt(il, 91);
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 10));

        il.add(new VarInsnNode(Opcodes.ILOAD, 7));
        il.add(new IntInsnNode(Opcodes.NEWARRAY, Opcodes.T_CHAR));
        il.add(new VarInsnNode(Opcodes.ASTORE, 15));

        LabelNode lOuter = new LabelNode();
        LabelNode lOuterDone = new LabelNode();
        LabelNode lRound = new LabelNode();
        LabelNode lRoundDone = new LabelNode();

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 16));
        il.add(lOuter);
        il.add(new VarInsnNode(Opcodes.ILOAD, 16));
        il.add(new VarInsnNode(Opcodes.ILOAD, 7));
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lOuterDone));

        il.add(new VarInsnNode(Opcodes.ALOAD, 14));
        il.add(new VarInsnNode(Opcodes.ILOAD, 6));
        il.add(new VarInsnNode(Opcodes.ILOAD, 16));
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new InsnNode(Opcodes.LALOAD));
        il.add(new VarInsnNode(Opcodes.LSTORE, 17));
        il.add(new VarInsnNode(Opcodes.LLOAD, 10));
        il.add(new VarInsnNode(Opcodes.LSTORE, 19));

        il.add(new InsnNode(Opcodes.ICONST_0));
        il.add(new VarInsnNode(Opcodes.ISTORE, 21));
        il.add(lRound);
        il.add(new VarInsnNode(Opcodes.ILOAD, 21));
        pushRawInt(il, 6);
        il.add(new JumpInsnNode(Opcodes.IF_ICMPGE, lRoundDone));


        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        il.add(new LdcInsnNode(Long.valueOf(0x517CC1B727220A95L)));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 19));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        pushRawInt(il, 13);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LADD));
        il.add(new LdcInsnNode(Long.valueOf(0x94D049BB133111EBL)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new VarInsnNode(Opcodes.LSTORE, 19));


        il.add(new VarInsnNode(Opcodes.ALOAD, 13));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        pushRawInt(il, 8);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new LdcInsnNode(Long.valueOf(255L)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new VarInsnNode(Opcodes.ISTORE, 22));


        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        il.add(new VarInsnNode(Opcodes.ILOAD, 22));
        pushRawInt(il, 31);
        il.add(new InsnNode(Opcodes.IAND));
        pushRawInt(il, 5);
        il.add(new InsnNode(Opcodes.IADD));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateRight", "(JI)J", false));
        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 22));
        il.add(new VarInsnNode(Opcodes.ILOAD, 21));
        il.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        pushRawInt(il, 11);
        il.add(new InsnNode(Opcodes.LSHL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ILOAD, 22));
        pushRawInt(il, 131);
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 19));

        il.add(new IincInsnNode(21, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lRound));

        il.add(lRoundDone);

        il.add(new VarInsnNode(Opcodes.ALOAD, 15));
        il.add(new VarInsnNode(Opcodes.ILOAD, 16));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        pushRawInt(il, 20);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new LdcInsnNode(Long.valueOf(17L)));
        il.add(new InsnNode(Opcodes.LMUL));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        pushRawInt(il, 29);
        il.add(new InsnNode(Opcodes.LUSHR));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new LdcInsnNode(Long.valueOf(0xFFFFL)));
        il.add(new InsnNode(Opcodes.LAND));
        il.add(new InsnNode(Opcodes.L2I));
        il.add(new InsnNode(Opcodes.I2C));
        il.add(new InsnNode(Opcodes.CASTORE));


        il.add(new VarInsnNode(Opcodes.LLOAD, 10));
        il.add(new VarInsnNode(Opcodes.LLOAD, 17));
        il.add(new InsnNode(Opcodes.LADD));
        pushRawInt(il, 23);
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/Long", "rotateRight", "(JI)J", false));
        il.add(new VarInsnNode(Opcodes.LLOAD, 19));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.ALOAD, 12));
        il.add(new VarInsnNode(Opcodes.ILOAD, 16));
        il.add(new InsnNode(Opcodes.ICONST_3));
        il.add(new InsnNode(Opcodes.IMUL));
        il.add(new VarInsnNode(Opcodes.ILOAD, 5));
        il.add(new InsnNode(Opcodes.IADD));
        pushRawInt(il, 127);
        il.add(new InsnNode(Opcodes.IAND));
        il.add(new InsnNode(Opcodes.IALOAD));
        il.add(new InsnNode(Opcodes.I2L));
        il.add(new InsnNode(Opcodes.LXOR));
        il.add(new VarInsnNode(Opcodes.LSTORE, 10));

        il.add(new IincInsnNode(16, 1));
        il.add(new JumpInsnNode(Opcodes.GOTO, lOuter));

        il.add(lOuterDone);

        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/invoke/ConstantCallSite"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new LdcInsnNode(Type.getType("Ljava/lang/String;")));
        il.add(new TypeInsnNode(Opcodes.NEW, "java/lang/String"));
        il.add(new InsnNode(Opcodes.DUP));
        il.add(new VarInsnNode(Opcodes.ALOAD, 15));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/String", "<init>", "([C)V", false));
        il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "java/lang/invoke/MethodHandles", "constant",
                "(Ljava/lang/Class;Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;", false));
        il.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/invoke/ConstantCallSite", "<init>",
                "(Ljava/lang/invoke/MethodHandle;)V", false));
        il.add(new InsnNode(Opcodes.ARETURN));
        mn.maxLocals = 23;
        mn.maxStack = 10;
        return mn;
    }



    private static final class CffResult {
        final int realStates;
        final int bridgeStates;
        final int decoyStates;
        final boolean twoLevel;

        CffResult(int realStates, int bridgeStates, int decoyStates, boolean twoLevel) {
            this.realStates = realStates;
            this.bridgeStates = bridgeStates;
            this.decoyStates = decoyStates;
            this.twoLevel = twoLevel;
        }
    }

    private static class StateNode {
        int inA;
        int inB;
        int hash;
        int bucket;
        int innerCaseKey;
        LabelNode bodyLabel;
    }

    private static final class Block extends StateNode {
        final int id;
        final int startIdx;
        final int endIdx;
        final List<TryCatchBlockNode> cover;
        boolean flatten;
        LabelNode endLabel;
        final List<LabelNode> entryLabels = new ArrayList<>();

        Block(int id, int startIdx, int endIdx, List<TryCatchBlockNode> cover) {
            this.id = id;
            this.startIdx = startIdx;
            this.endIdx = endIdx;
            this.cover = cover;
        }
    }

    private static final class BridgeState extends StateNode {
        final Block target;
        final int decoyIdx;

        BridgeState(Block target, int decoyIdx) {
            this.target = target;
            this.decoyIdx = decoyIdx;
            this.bodyLabel = new LabelNode();
        }
    }

    private static final class DecoyState extends StateNode {
        final int idx;
        DecoyState(int idx) {
            this.idx = idx;
            this.bodyLabel = new LabelNode();
        }
    }

    private static int computeDispatchHash(int sA, int sB, int m1, int m2, int ringD0) {
        return ((sA * m1) ^ (sB * m2)) ^ ringD0 ^ ((sA >>> 16) + (sB >>> 13));
    }

    private static void emitCoupledTransition(
            ClassCryptoCtx ctx,
            InsnList out,
            int curA,
            int curB,
            int tgtA,
            int tgtB,
            int varA,
            int varB,
            LabelNode dispatchLabel,
            Random rng) {


        int r1 = rng.nextInt(RING_LEN);
        int r2 = rng.nextInt(RING_LEN);
        int v1 = ctx.ringVals[r1];
        int v2 = ctx.ringVals[r2];
        int k1 = rng.nextInt();
        int oddMul = rng.nextInt() | 1;
        int k2 = (tgtA ^ (curB * oddMul) ^ v1) - (curA ^ k1);
        int k3 = rng.nextInt();
        int k4 = tgtB ^ (((curB + k3) ^ tgtA) ^ v2);


        int checkA = (((curA ^ k1) + k2) ^ (curB * oddMul)) ^ v1;
        int checkB = (((curB + k3) ^ checkA) ^ v2) ^ k4;
        if (checkA != tgtA || checkB != tgtB) {
            throw new IllegalStateException("Coupled transition math mismatch");
        }


        out.add(new VarInsnNode(Opcodes.ILOAD, varA));
        pushRawInt(out, k1);
        out.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(out, k2);
        out.add(new InsnNode(Opcodes.IADD));
        out.add(new VarInsnNode(Opcodes.ILOAD, varB));
        pushRawInt(out, oddMul);
        out.add(new InsnNode(Opcodes.IMUL));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(out, r1);
        out.add(new InsnNode(Opcodes.IALOAD));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new VarInsnNode(Opcodes.ISTORE, varA));


        out.add(new VarInsnNode(Opcodes.ILOAD, varB));
        pushRawInt(out, k3);
        out.add(new InsnNode(Opcodes.IADD));
        out.add(new VarInsnNode(Opcodes.ILOAD, varA));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(out, r2);
        out.add(new InsnNode(Opcodes.IALOAD));
        out.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(out, k4);
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new VarInsnNode(Opcodes.ISTORE, varB));

        out.add(new JumpInsnNode(Opcodes.GOTO, dispatchLabel));
    }

    private static void emitAbsoluteStateSet(
            ClassCryptoCtx ctx,
            InsnList out,
            int tgtA,
            int tgtB,
            int varA,
            int varB,
            LabelNode dispatchLabel) {
        emitObfInt(ctx, out, tgtA);
        out.add(new VarInsnNode(Opcodes.ISTORE, varA));
        emitObfInt(ctx, out, tgtB);
        out.add(new VarInsnNode(Opcodes.ISTORE, varB));
        out.add(new JumpInsnNode(Opcodes.GOTO, dispatchLabel));
    }






    private static void emitOpaqueDecoyBranch(
            ClassCryptoCtx ctx,
            InsnList out,
            int curA,
            int curB,
            DecoyState decoy,
            int varA,
            int varB,
            LabelNode dispatchLabel,
            Random rng) {
        int family = rng.nextInt(4);
        int ri = rng.nextInt(RING_LEN);
        int rj = rng.nextInt(RING_LEN);
        int vi = ctx.ringVals[ri];
        int vj = ctx.ringVals[rj];
        int oddM = rng.nextInt() | 1;
        LabelNode lContinue = new LabelNode();

        if (family == 0) {

            int lhsExpected = (curA ^ vi) + vj;
            int delta = lhsExpected - (curB * oddM);
            out.add(new VarInsnNode(Opcodes.ILOAD, varA));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, ri);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, rj);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IADD));

            out.add(new VarInsnNode(Opcodes.ILOAD, varB));
            pushRawInt(out, oddM);
            out.add(new InsnNode(Opcodes.IMUL));
            pushRawInt(out, delta);
            out.add(new InsnNode(Opcodes.IADD));
            out.add(new JumpInsnNode(Opcodes.IF_ICMPEQ, lContinue));
        } else if (family == 1) {

            out.add(new VarInsnNode(Opcodes.ILOAD, varA));
            pushRawInt(out, oddM);
            out.add(new InsnNode(Opcodes.IMUL));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, ri);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new VarInsnNode(Opcodes.ILOAD, varB));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new InsnNode(Opcodes.DUP));
            out.add(new InsnNode(Opcodes.ICONST_1));
            out.add(new InsnNode(Opcodes.IADD));
            out.add(new InsnNode(Opcodes.IMUL));
            out.add(new InsnNode(Opcodes.ICONST_1));
            out.add(new InsnNode(Opcodes.IAND));
            out.add(new JumpInsnNode(Opcodes.IFEQ, lContinue));
        } else if (family == 2) {

            out.add(new VarInsnNode(Opcodes.ILOAD, varB));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, rj);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new InsnNode(Opcodes.DUP));
            out.add(new InsnNode(Opcodes.IMUL));
            pushRawInt(out, 7);
            out.add(new InsnNode(Opcodes.IMUL));
            out.add(new InsnNode(Opcodes.ICONST_1));
            out.add(new InsnNode(Opcodes.ISUB));

            out.add(new VarInsnNode(Opcodes.ILOAD, varA));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, ri);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new InsnNode(Opcodes.DUP));
            out.add(new InsnNode(Opcodes.IMUL));
            out.add(new JumpInsnNode(Opcodes.IF_ICMPNE, lContinue));
        } else {

            int kB = rng.nextInt();
            int kDelta = ((ctx.ownerNameHash ^ curA) + vi) - (curB ^ kB);
            out.add(new LdcInsnNode(Type.getObjectType(ctx.owner)));
            out.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/Class", "getName", "()Ljava/lang/String;", false));
            out.add(new MethodInsnNode(Opcodes.INVOKEVIRTUAL, "java/lang/String", "hashCode", "()I", false));
            out.add(new VarInsnNode(Opcodes.ILOAD, varA));
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, ri);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IADD));

            out.add(new VarInsnNode(Opcodes.ILOAD, varB));
            pushRawInt(out, kB);
            out.add(new InsnNode(Opcodes.IXOR));
            pushRawInt(out, kDelta);
            out.add(new InsnNode(Opcodes.IADD));
            out.add(new JumpInsnNode(Opcodes.IF_ICMPEQ, lContinue));
        }


        emitCoupledTransition(ctx, out, curA, curB, decoy.inA, decoy.inB, varA, varB, dispatchLabel, rng);
        out.add(lContinue);
    }

    private static CffResult trySuperFlattenMethod(ClassCryptoCtx ctx, MethodNode mn, int tier) {

        for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; ) {
            AbstractInsnNode next = p.getNext();
            if (p instanceof FrameNode) mn.instructions.remove(p);
            p = next;
        }

        AbstractInsnNode[] insns = mn.instructions.toArray();
        int n = insns.length;
        if (n < 4) return null;

        for (AbstractInsnNode insn : insns) {
            int op = insn.getOpcode();
            if (op == Opcodes.MONITORENTER || op == Opcodes.MONITOREXIT) return null;
        }

        Frame<BasicValue>[] frames;
        try {
            Analyzer<BasicValue> analyzer = new Analyzer<>(new BasicInterpreter());
            frames = analyzer.analyze(ctx.owner, mn);
        } catch (Throwable t) {
            return null;
        }
        if (frames == null || frames.length != n) return null;


        int protectedEndIdx = 0;
        if ("<init>".equals(mn.name)) {
            int superIdx = -1;
            for (int i = 0; i < n; i++) {
                if (insns[i] instanceof MethodInsnNode
                        && insns[i].getOpcode() == Opcodes.INVOKESPECIAL
                        && "<init>".equals(((MethodInsnNode) insns[i]).name)) {
                    superIdx = i;
                    break;
                }
            }
            if (superIdx < 0 || superIdx + 1 >= n) return null;
            protectedEndIdx = superIdx + 1;
        } else if ("<clinit>".equals(mn.name)) {
            int ringCallIdx = -1;
            for (int i = 0; i < n; i++) {
                if (insns[i] instanceof MethodInsnNode
                        && ctx.initRingMethod.equals(((MethodInsnNode) insns[i]).name)) {
                    ringCallIdx = i;
                    break;
                }
            }
            if (ringCallIdx < 0 || ringCallIdx + 1 >= n) return null;
            protectedEndIdx = ringCallIdx + 1;
        }

        Map<LabelNode, Integer> labelIdx = new IdentityHashMap<>();
        for (int i = 0; i < n; i++) {
            if (insns[i] instanceof LabelNode) labelIdx.put((LabelNode) insns[i], i);
        }

        List<TryCatchBlockNode> tcbs = mn.tryCatchBlocks != null ? mn.tryCatchBlocks : Collections.emptyList();
        int[][] tcbRanges = new int[tcbs.size()][2];
        Set<Integer> handlerIndices = new HashSet<>();
        for (int t = 0; t < tcbs.size(); t++) {
            TryCatchBlockNode tcb = tcbs.get(t);
            Integer s = labelIdx.get(tcb.start);
            Integer e = labelIdx.get(tcb.end);
            Integer h = labelIdx.get(tcb.handler);
            tcbRanges[t][0] = s != null ? s : -1;
            tcbRanges[t][1] = e != null ? e : -1;
            if (h != null) handlerIndices.add(h);
        }

        boolean[] isLeader = new boolean[n];
        isLeader[0] = true;
        if (protectedEndIdx > 0 && protectedEndIdx < n) isLeader[protectedEndIdx] = true;
        for (int t = 0; t < tcbs.size(); t++) {
            if (tcbRanges[t][0] >= 0) isLeader[tcbRanges[t][0]] = true;
            if (tcbRanges[t][1] >= 0 && tcbRanges[t][1] < n) isLeader[tcbRanges[t][1]] = true;
            Integer h = labelIdx.get(tcbs.get(t).handler);
            if (h != null) {
                isLeader[h] = true;


                for (int k = h + 1; k < n && k <= h + 4; k++) {
                    if (frames[k] != null && frames[k].getStackSize() == 0 && insns[k].getOpcode() >= 0) {
                        isLeader[k] = true;
                        break;
                    }
                }
            }
        }
        for (int i = 0; i < n; i++) {
            AbstractInsnNode insn = insns[i];
            if (insn instanceof JumpInsnNode) {
                Integer target = labelIdx.get(((JumpInsnNode) insn).label);
                if (target != null) isLeader[target] = true;
                if (i + 1 < n) isLeader[i + 1] = true;
            } else if (insn instanceof TableSwitchInsnNode) {
                TableSwitchInsnNode ts = (TableSwitchInsnNode) insn;
                Integer dflt = labelIdx.get(ts.dflt);
                if (dflt != null) isLeader[dflt] = true;
                for (LabelNode l : ts.labels) {
                    Integer ti = labelIdx.get(l);
                    if (ti != null) isLeader[ti] = true;
                }
                if (i + 1 < n) isLeader[i + 1] = true;
            } else if (insn instanceof LookupSwitchInsnNode) {
                LookupSwitchInsnNode ls = (LookupSwitchInsnNode) insn;
                Integer dflt = labelIdx.get(ls.dflt);
                if (dflt != null) isLeader[dflt] = true;
                for (LabelNode l : ls.labels) {
                    Integer ti = labelIdx.get(l);
                    if (ti != null) isLeader[ti] = true;
                }
                if (i + 1 < n) isLeader[i + 1] = true;
            } else if (isTerminatorOp(insn.getOpcode())) {
                if (i + 1 < n) isLeader[i + 1] = true;
            }
        }


        int splitStep = (tier == 0) ? 3 : (tier == 1 ? 6 : 12);
        int sinceSplit = 0;
        for (int i = protectedEndIdx; i < n; i++) {
            if (isLeader[i]) {
                sinceSplit = 0;
                continue;
            }
            if (insns[i].getOpcode() >= 0) {
                sinceSplit++;
                if (sinceSplit >= splitStep && frames[i] != null && frames[i].getStackSize() == 0
                        && !handlerIndices.contains(i)) {
                    isLeader[i] = true;
                    sinceSplit = 0;
                }
            }
        }

        List<Block> blocks = new ArrayList<>();
        int idx = 0;
        while (idx < n) {
            int start = idx;
            List<TryCatchBlockNode> cov = coverageAt(start, tcbs, tcbRanges);
            boolean hasRealSoFar = insns[idx].getOpcode() >= 0;
            idx++;
            while (idx < n && sameCover(cov, coverageAt(idx, tcbs, tcbRanges))) {
                if (isLeader[idx] && hasRealSoFar) {
                    break;
                }
                if (insns[idx].getOpcode() >= 0) {
                    hasRealSoFar = true;
                }
                idx++;
            }
            Block blk = new Block(blocks.size(), start, idx, cov);
            for (int k = start; k < idx; k++) {
                if (insns[k] instanceof LabelNode) {
                    blk.entryLabels.add((LabelNode) insns[k]);
                } else if (insns[k].getOpcode() >= 0) {
                    break;
                }
            }
            blocks.add(blk);
        }
        if (blocks.size() < 2) return null;

        Map<LabelNode, Block> labelToBlock = new IdentityHashMap<>();
        for (Block b : blocks) {
            for (LabelNode l : b.entryLabels) labelToBlock.put(l, b);
        }

        int paramSlots = (mn.access & Opcodes.ACC_STATIC) != 0 ? 0 : 1;
        for (Type arg : Type.getArgumentTypes(mn.desc)) paramSlots += arg.getSize();

        BasicValue[] canonicalLocals = new BasicValue[mn.maxLocals];
        List<Block> flatBlocks = new ArrayList<>();
        for (Block b : blocks) {
            if (b.startIdx < protectedEndIdx) continue;
            Frame<BasicValue> f = frames[b.startIdx];
            if (f == null || f.getStackSize() != 0 || handlerIndices.contains(b.startIdx)) continue;
            boolean hasReal = false;
            boolean hasSwitch = false;
            for (int k = b.startIdx; k < b.endIdx; k++) {
                if (insns[k].getOpcode() >= 0) hasReal = true;
                if (insns[k] instanceof TableSwitchInsnNode || insns[k] instanceof LookupSwitchInsnNode) {
                    hasSwitch = true;
                }
            }
            if (!hasReal || hasSwitch) continue;

            boolean localsOk = true;
            for (int s = 0; s < mn.maxLocals && s < f.getLocals(); s++) {
                BasicValue v = f.getLocal(s);
                if (v == null || v == BasicValue.UNINITIALIZED_VALUE) continue;
                if (v == BasicValue.RETURNADDRESS_VALUE) {
                    localsOk = false;
                    break;
                }
                if (canonicalLocals[s] != null && !canonicalLocals[s].equals(v)) {
                    localsOk = false;
                    break;
                }
            }
            if (!localsOk) continue;
            for (int s = 0; s < mn.maxLocals && s < f.getLocals(); s++) {
                BasicValue v = f.getLocal(s);
                if (v != null && v != BasicValue.UNINITIALIZED_VALUE && canonicalLocals[s] == null) {
                    canonicalLocals[s] = v;
                }
            }
            b.flatten = true;
            b.bodyLabel = new LabelNode();
            b.endLabel = new LabelNode();
            flatBlocks.add(b);
        }

        if (flatBlocks.size() < 2) return null;
        if (protectedEndIdx == 0 && !blocks.get(0).flatten) return null;


        for (Block b : blocks) {
            if (!b.flatten) {
                b.bodyLabel = new LabelNode();
            }
        }


        Block entryFlat = null;
        for (Block b : blocks) {
            if (b.startIdx >= protectedEndIdx) {
                if (b.flatten) entryFlat = b;
                break;
            }
        }
        if (entryFlat == null) return null;

        long seed = ((long) ctx.owner.hashCode() << 32)
                ^ ((long) (mn.name + mn.desc).hashCode() & 0xFFFFFFFFL)
                ^ (0x51A7C3E9B24D80F1L + tier * 0x9E3779B97F4A7C15L);
        Random rng = new Random(seed);

        int m1 = rng.nextInt() | 1;
        int m2 = rng.nextInt() | 1;
        int d0Idx = rng.nextInt(RING_LEN);
        int d1Idx = rng.nextInt(RING_LEN);
        int ringD0 = ctx.ringVals[d0Idx];
        int ringD1 = ctx.ringVals[d1Idx];


        int maxDecoys = (tier == 0) ? 14 : (tier == 1 ? 6 : 3);
        int numDecoys = Math.min(maxDecoys, Math.max(3, flatBlocks.size() / 2));
        List<DecoyState> decoys = new ArrayList<>(numDecoys);
        for (int d = 0; d < numDecoys; d++) decoys.add(new DecoyState(d));


        Map<Block, BridgeState> bridgeByTarget = new IdentityHashMap<>();
        List<BridgeState> bridges = new ArrayList<>();
        if (tier <= 1 && flatBlocks.size() >= 4) {
            int maxBridges = (tier == 0) ? Math.min(18, flatBlocks.size() / 2) : Math.min(6, flatBlocks.size() / 4);
            for (int i = 0; i < flatBlocks.size() && bridges.size() < maxBridges; i++) {
                Block tgt = flatBlocks.get(i);
                if (tgt == entryFlat) continue;
                if (rng.nextInt(100) < (tier == 0 ? 40 : 20)) {
                    BridgeState br = new BridgeState(tgt, bridges.size() % decoys.size());
                    bridgeByTarget.put(tgt, br);
                    bridges.add(br);
                }
            }
        }


        List<StateNode> allStates = new ArrayList<>(flatBlocks.size() + bridges.size() + decoys.size());
        allStates.addAll(flatBlocks);
        allStates.addAll(bridges);
        allStates.addAll(decoys);

        int numBuckets = (allStates.size() >= 10 && tier <= 1) ? 4 : 1;
        boolean twoLevel = (numBuckets > 1);
        int outerXor = rng.nextInt();
        int[] innerXor = new int[numBuckets];
        int[] innerAdd = new int[numBuckets];
        int[] innerRingIdx = new int[numBuckets];
        for (int b = 0; b < numBuckets; b++) {
            innerXor[b] = rng.nextInt();
            innerAdd[b] = rng.nextInt();
            innerRingIdx[b] = rng.nextInt(RING_LEN);
        }

        Set<Integer> usedHashes = new HashSet<>();
        @SuppressWarnings("unchecked")
        Set<Integer>[] usedBucketKeys = new Set[numBuckets];
        for (int b = 0; b < numBuckets; b++) usedBucketKeys[b] = new HashSet<>();

        for (StateNode sn : allStates) {
            for (;;) {
                int a = rng.nextInt();
                int b = rng.nextInt();
                int h = computeDispatchHash(a, b, m1, m2, ringD0);
                if (!usedHashes.add(h)) continue;
                int bkt = twoLevel ? (((h ^ ringD1) >>> 24) & (numBuckets - 1)) : 0;
                int ck = ((h ^ innerXor[bkt]) + innerAdd[bkt]) ^ ctx.ringVals[innerRingIdx[bkt]];
                if (!usedBucketKeys[bkt].add(ck)) continue;
                sn.inA = a;
                sn.inB = b;
                sn.hash = h;
                sn.bucket = bkt;
                sn.innerCaseKey = ck;
                break;
            }
        }


        Map<Block, LabelNode> trampolines = new IdentityHashMap<>();
        Set<Block> usedTrampolines = Collections.newSetFromMap(new IdentityHashMap<>());
        for (Block b : flatBlocks) trampolines.put(b, new LabelNode());

        int varA = mn.maxLocals;
        int varB = mn.maxLocals + 1;
        int varH = mn.maxLocals + 2;
        LabelNode dispatchLabel = new LabelNode();
        LabelNode deadLabel = new LabelNode();

        InsnList out = new InsnList();
        List<TryCatchBlockNode> newTcbs = new ArrayList<>();


        if (protectedEndIdx > 0) {
            for (Block b : blocks) {
                if (b.startIdx >= protectedEndIdx) break;
                LabelNode uStart = new LabelNode();
                LabelNode uEnd = new LabelNode();
                out.add(uStart);
                emitUnflattenedBlock(ctx, b, blocks, insns, labelToBlock, trampolines, usedTrampolines, varA, varB, dispatchLabel, out, false);
                out.add(uEnd);
                for (TryCatchBlockNode tcb : b.cover) {
                    newTcbs.add(new TryCatchBlockNode(uStart, uEnd, tcb.handler, tcb.type));
                }
            }
        }


        for (int s = paramSlots; s < mn.maxLocals; s++) {
            BasicValue v = canonicalLocals[s];
            if (v == null || v == BasicValue.UNINITIALIZED_VALUE) continue;
            if (protectedEndIdx > 0) {

                Frame<BasicValue> pf = frames[protectedEndIdx];
                if (pf != null && s < pf.getLocals() && pf.getLocal(s) != BasicValue.UNINITIALIZED_VALUE) {
                    continue;
                }
            }
            if (v == BasicValue.INT_VALUE) {
                out.add(new InsnNode(Opcodes.ICONST_0));
                out.add(new VarInsnNode(Opcodes.ISTORE, s));
            } else if (v == BasicValue.LONG_VALUE) {
                out.add(new InsnNode(Opcodes.LCONST_0));
                out.add(new VarInsnNode(Opcodes.LSTORE, s));
            } else if (v == BasicValue.FLOAT_VALUE) {
                out.add(new InsnNode(Opcodes.FCONST_0));
                out.add(new VarInsnNode(Opcodes.FSTORE, s));
            } else if (v == BasicValue.DOUBLE_VALUE) {
                out.add(new InsnNode(Opcodes.DCONST_0));
                out.add(new VarInsnNode(Opcodes.DSTORE, s));
            } else {
                out.add(new InsnNode(Opcodes.ACONST_NULL));
                out.add(new VarInsnNode(Opcodes.ASTORE, s));
            }
        }


        emitAbsoluteStateSet(ctx, out, entryFlat.inA, entryFlat.inB, varA, varB, dispatchLabel);


        out.add(dispatchLabel);

        out.add(new VarInsnNode(Opcodes.ILOAD, varA));
        pushRawInt(out, m1);
        out.add(new InsnNode(Opcodes.IMUL));
        out.add(new VarInsnNode(Opcodes.ILOAD, varB));
        pushRawInt(out, m2);
        out.add(new InsnNode(Opcodes.IMUL));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(out, d0Idx);
        out.add(new InsnNode(Opcodes.IALOAD));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new VarInsnNode(Opcodes.ILOAD, varA));
        pushRawInt(out, 16);
        out.add(new InsnNode(Opcodes.IUSHR));
        out.add(new VarInsnNode(Opcodes.ILOAD, varB));
        pushRawInt(out, 13);
        out.add(new InsnNode(Opcodes.IUSHR));
        out.add(new InsnNode(Opcodes.IADD));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new VarInsnNode(Opcodes.ISTORE, varH));

        @SuppressWarnings("unchecked")
        List<StateNode>[] bucketStates = new List[numBuckets];
        for (int b = 0; b < numBuckets; b++) bucketStates[b] = new ArrayList<>();
        for (StateNode sn : allStates) bucketStates[sn.bucket].add(sn);

        if (twoLevel) {

            List<Integer> nonEmptyBuckets = new ArrayList<>();
            LabelNode[] bucketLabels = new LabelNode[numBuckets];
            for (int b = 0; b < numBuckets; b++) {
                if (!bucketStates[b].isEmpty()) {
                    nonEmptyBuckets.add(Integer.valueOf(b));
                    bucketLabels[b] = new LabelNode();
                }
            }
            int[] oKeys = new int[nonEmptyBuckets.size()];
            LabelNode[] oTargets = new LabelNode[nonEmptyBuckets.size()];
            for (int i = 0; i < nonEmptyBuckets.size(); i++) {
                int b = nonEmptyBuckets.get(i).intValue();
                oKeys[i] = b ^ outerXor;
                oTargets[i] = bucketLabels[b];
            }
            sortSwitchPairs(oKeys, oTargets);

            out.add(new VarInsnNode(Opcodes.ILOAD, varH));
            out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
            pushRawInt(out, d1Idx);
            out.add(new InsnNode(Opcodes.IALOAD));
            out.add(new InsnNode(Opcodes.IXOR));
            pushRawInt(out, 24);
            out.add(new InsnNode(Opcodes.IUSHR));
            pushRawInt(out, numBuckets - 1);
            out.add(new InsnNode(Opcodes.IAND));
            pushRawInt(out, outerXor);
            out.add(new InsnNode(Opcodes.IXOR));
            out.add(new LookupSwitchInsnNode(deadLabel, oKeys, oTargets));


            Collections.shuffle(nonEmptyBuckets, rng);
            for (Integer bObj : nonEmptyBuckets) {
                int b = bObj.intValue();
                out.add(bucketLabels[b]);
                emitInnerLookupSwitch(ctx, out, varH, innerXor[b], innerAdd[b], innerRingIdx[b], bucketStates[b], deadLabel);
            }
        } else {
            emitInnerLookupSwitch(ctx, out, varH, innerXor[0], innerAdd[0], innerRingIdx[0], bucketStates[0], deadLabel);
        }


        Map<Block, List<DecoyState>> blockDecoys = new IdentityHashMap<>();
        for (int d = 0; d < decoys.size(); d++) {
            Block host = flatBlocks.get(d % flatBlocks.size());
            blockDecoys.computeIfAbsent(host, k -> new ArrayList<>()).add(decoys.get(d));
        }


        List<StateNode> emissionOrder = new ArrayList<>(allStates);
        Collections.shuffle(emissionOrder, rng);

        for (StateNode sn : emissionOrder) {
            if (sn instanceof Block) {
                Block b = (Block) sn;
                out.add(b.bodyLabel);
                List<DecoyState> attached = blockDecoys.get(b);
                if (attached != null) {
                    for (DecoyState ds : attached) {
                        emitOpaqueDecoyBranch(ctx, out, b.inA, b.inB, ds, varA, varB, dispatchLabel, rng);
                    }
                }
                emitBlockBody(ctx, b, blocks, insns, labelToBlock, bridgeByTarget, varA, varB, dispatchLabel, out, rng);
                out.add(b.endLabel);
                for (TryCatchBlockNode tcb : b.cover) {
                    newTcbs.add(new TryCatchBlockNode(b.bodyLabel, b.endLabel, tcb.handler, tcb.type));
                }
            } else if (sn instanceof BridgeState) {
                BridgeState br = (BridgeState) sn;
                out.add(br.bodyLabel);
                DecoyState ds = decoys.get(br.decoyIdx);
                emitOpaqueDecoyBranch(ctx, out, br.inA, br.inB, ds, varA, varB, dispatchLabel, rng);
                emitCoupledTransition(ctx, out, br.inA, br.inB, br.target.inA, br.target.inB, varA, varB, dispatchLabel, rng);
            } else if (sn instanceof DecoyState) {
                DecoyState ds = (DecoyState) sn;
                out.add(ds.bodyLabel);

                DecoyState nextDecoy = decoys.get((ds.idx + 1) % decoys.size());
                Block fakeReal = flatBlocks.get((ds.idx * 7 + 1) % flatBlocks.size());
                int ri = rng.nextInt(RING_LEN);
                LabelNode lAlt = new LabelNode();
                out.add(new VarInsnNode(Opcodes.ILOAD, varA));
                out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
                pushRawInt(out, ri);
                out.add(new InsnNode(Opcodes.IALOAD));
                out.add(new InsnNode(Opcodes.IXOR));
                out.add(new VarInsnNode(Opcodes.ILOAD, varB));
                out.add(new InsnNode(Opcodes.IADD));
                out.add(new InsnNode(Opcodes.ICONST_1));
                out.add(new InsnNode(Opcodes.IAND));
                out.add(new JumpInsnNode(Opcodes.IFEQ, lAlt));
                emitCoupledTransition(ctx, out, ds.inA, ds.inB, nextDecoy.inA, nextDecoy.inB, varA, varB, dispatchLabel, rng);
                out.add(lAlt);
                emitCoupledTransition(ctx, out, ds.inA, ds.inB, fakeReal.inA, fakeReal.inB, varA, varB, dispatchLabel, rng);
            }
        }


        for (Block b : blocks) {
            if (b.flatten || b.startIdx < protectedEndIdx) continue;
            LabelNode uStart = b.bodyLabel != null ? b.bodyLabel : new LabelNode();
            LabelNode uEnd = new LabelNode();
            out.add(uStart);
            emitUnflattenedBlock(ctx, b, blocks, insns, labelToBlock, trampolines, usedTrampolines, varA, varB, dispatchLabel, out, true);
            out.add(uEnd);
            for (TryCatchBlockNode tcb : b.cover) {
                newTcbs.add(new TryCatchBlockNode(uStart, uEnd, tcb.handler, tcb.type));
            }
        }


        for (Block b : flatBlocks) {
            if (!usedTrampolines.contains(b)) continue;
            out.add(trampolines.get(b));
            emitAbsoluteStateSet(ctx, out, b.inA, b.inB, varA, varB, dispatchLabel);
        }


        out.add(deadLabel);
        out.add(new TypeInsnNode(Opcodes.NEW, "java/lang/IllegalStateException"));
        out.add(new InsnNode(Opcodes.DUP));
        out.add(new MethodInsnNode(Opcodes.INVOKESPECIAL, "java/lang/IllegalStateException", "<init>", "()V", false));
        out.add(new InsnNode(Opcodes.ATHROW));

        mn.instructions.clear();
        mn.instructions.add(out);
        mn.tryCatchBlocks = newTcbs;
        mn.maxLocals = Math.max(mn.maxLocals + 3, varH + 1);
        mn.maxStack = Math.max(mn.maxStack + 4, 10);
        return new CffResult(flatBlocks.size(), bridges.size(), decoys.size(), twoLevel);
    }

    private static void emitInnerLookupSwitch(
            ClassCryptoCtx ctx,
            InsnList out,
            int varH,
            int xorK,
            int addK,
            int ringIdx,
            List<StateNode> states,
            LabelNode deadLabel) {
        int cnt = states.size();
        int[] keys = new int[cnt];
        LabelNode[] targets = new LabelNode[cnt];
        for (int i = 0; i < cnt; i++) {
            keys[i] = states.get(i).innerCaseKey;
            targets[i] = states.get(i).bodyLabel;
        }
        sortSwitchPairs(keys, targets);

        out.add(new VarInsnNode(Opcodes.ILOAD, varH));
        pushRawInt(out, xorK);
        out.add(new InsnNode(Opcodes.IXOR));
        pushRawInt(out, addK);
        out.add(new InsnNode(Opcodes.IADD));
        out.add(new FieldInsnNode(Opcodes.GETSTATIC, ctx.owner, ctx.ringField, "[I"));
        pushRawInt(out, ringIdx);
        out.add(new InsnNode(Opcodes.IALOAD));
        out.add(new InsnNode(Opcodes.IXOR));
        out.add(new LookupSwitchInsnNode(deadLabel, keys, targets));
    }

    private static void sortSwitchPairs(int[] keys, LabelNode[] targets) {
        for (int i = 1; i < keys.length; i++) {
            int tk = keys[i];
            LabelNode tl = targets[i];
            int j = i - 1;
            while (j >= 0 && keys[j] > tk) {
                keys[j + 1] = keys[j];
                targets[j + 1] = targets[j];
                j--;
            }
            keys[j + 1] = tk;
            targets[j + 1] = tl;
        }
    }

    private static StateNode resolveTargetOrBridge(Block target, Map<Block, BridgeState> bridges) {
        BridgeState br = bridges.get(target);
        return br != null ? br : target;
    }

    private static void emitBlockBody(
            ClassCryptoCtx ctx,
            Block b,
            List<Block> allBlocks,
            AbstractInsnNode[] insns,
            Map<LabelNode, Block> labelToBlock,
            Map<Block, BridgeState> bridges,
            int varA,
            int varB,
            LabelNode dispatchLabel,
            InsnList out,
            Random rng) {
        int lastReal = -1;
        for (int k = b.endIdx - 1; k >= b.startIdx; k--) {
            if (insns[k].getOpcode() >= 0) {
                lastReal = k;
                break;
            }
        }
        for (int k = b.startIdx; k < b.endIdx; k++) {
            AbstractInsnNode insn = insns[k];
            if (insn instanceof LabelNode) {
                if (b.entryLabels.contains(insn)) continue;
                out.add(insn);
                continue;
            }
            if (k == lastReal && insn instanceof JumpInsnNode) {
                JumpInsnNode j = (JumpInsnNode) insn;
                Block tgtBlk = labelToBlock.get(j.label);
                if (j.getOpcode() == Opcodes.GOTO) {
                    if (tgtBlk != null && tgtBlk.flatten) {
                        StateNode hop = resolveTargetOrBridge(tgtBlk, bridges);
                        emitCoupledTransition(ctx, out, b.inA, b.inB, hop.inA, hop.inB, varA, varB, dispatchLabel, rng);
                    } else {
                        out.add(j);
                    }
                    return;
                } else {
                    Block fallBlk = (b.id + 1 < allBlocks.size()) ? allBlocks.get(b.id + 1) : null;
                    LabelNode trueTarget = (tgtBlk != null && tgtBlk.flatten) ? new LabelNode() : j.label;
                    out.add(new JumpInsnNode(j.getOpcode(), trueTarget));
                    if (fallBlk != null && fallBlk.flatten) {
                        StateNode hop = resolveTargetOrBridge(fallBlk, bridges);
                        emitCoupledTransition(ctx, out, b.inA, b.inB, hop.inA, hop.inB, varA, varB, dispatchLabel, rng);
                    } else if (fallBlk != null) {
                        LabelNode fallLbl = firstLabelOf(fallBlk, insns);
                        if (fallLbl == null) fallLbl = fallBlk.bodyLabel;
                        if (fallLbl != null) out.add(new JumpInsnNode(Opcodes.GOTO, fallLbl));
                    }
                    if (tgtBlk != null && tgtBlk.flatten) {
                        out.add(trueTarget);
                        StateNode hop = resolveTargetOrBridge(tgtBlk, bridges);
                        emitCoupledTransition(ctx, out, b.inA, b.inB, hop.inA, hop.inB, varA, varB, dispatchLabel, rng);
                    }
                    return;
                }
            }
            out.add(insn);
        }
        if (lastReal >= 0 && !isTerminatorOp(insns[lastReal].getOpcode())) {
            Block nextBlk = (b.id + 1 < allBlocks.size()) ? allBlocks.get(b.id + 1) : null;
            if (nextBlk != null) {
                if (nextBlk.flatten) {
                    StateNode hop = resolveTargetOrBridge(nextBlk, bridges);
                    emitCoupledTransition(ctx, out, b.inA, b.inB, hop.inA, hop.inB, varA, varB, dispatchLabel, rng);
                } else {
                    LabelNode nl = firstLabelOf(nextBlk, insns);
                    if (nl == null) nl = nextBlk.bodyLabel;
                    if (nl != null) out.add(new JumpInsnNode(Opcodes.GOTO, nl));
                }
            }
        }
    }

    private static void emitUnflattenedBlock(
            ClassCryptoCtx ctx,
            Block b,
            List<Block> allBlocks,
            AbstractInsnNode[] insns,
            Map<LabelNode, Block> labelToBlock,
            Map<Block, LabelNode> trampolines,
            Set<Block> usedTrampolines,
            int varA,
            int varB,
            LabelNode dispatchLabel,
            InsnList out,
            boolean emitFallthroughToFlat) {
        int lastReal = -1;
        for (int k = b.endIdx - 1; k >= b.startIdx; k--) {
            if (insns[k].getOpcode() >= 0) {
                lastReal = k;
                break;
            }
        }
        for (int k = b.startIdx; k < b.endIdx; k++) {
            AbstractInsnNode insn = insns[k];
            if (insn instanceof JumpInsnNode) {
                JumpInsnNode j = (JumpInsnNode) insn;
                Block tgt = labelToBlock.get(j.label);
                if (tgt != null && tgt.flatten) {
                    usedTrampolines.add(tgt);
                    j.label = trampolines.get(tgt);
                }
                out.add(j);
            } else if (insn instanceof TableSwitchInsnNode) {
                TableSwitchInsnNode ts = (TableSwitchInsnNode) insn;
                Block d = labelToBlock.get(ts.dflt);
                if (d != null && d.flatten) {
                    usedTrampolines.add(d);
                    ts.dflt = trampolines.get(d);
                }
                for (int i = 0; i < ts.labels.size(); i++) {
                    Block t = labelToBlock.get(ts.labels.get(i));
                    if (t != null && t.flatten) {
                        usedTrampolines.add(t);
                        ts.labels.set(i, trampolines.get(t));
                    }
                }
                out.add(ts);
            } else if (insn instanceof LookupSwitchInsnNode) {
                LookupSwitchInsnNode ls = (LookupSwitchInsnNode) insn;
                Block d = labelToBlock.get(ls.dflt);
                if (d != null && d.flatten) {
                    usedTrampolines.add(d);
                    ls.dflt = trampolines.get(d);
                }
                for (int i = 0; i < ls.labels.size(); i++) {
                    Block t = labelToBlock.get(ls.labels.get(i));
                    if (t != null && t.flatten) {
                        usedTrampolines.add(t);
                        ls.labels.set(i, trampolines.get(t));
                    }
                }
                out.add(ls);
            } else {
                out.add(insn);
            }
        }
        if (emitFallthroughToFlat && (lastReal < 0 || !isTerminatorOp(insns[lastReal].getOpcode()))) {
            Block nextBlk = (b.id + 1 < allBlocks.size()) ? allBlocks.get(b.id + 1) : null;
            if (nextBlk != null) {
                if (nextBlk.flatten) {
                    emitAbsoluteStateSet(ctx, out, nextBlk.inA, nextBlk.inB, varA, varB, dispatchLabel);
                } else if (nextBlk.bodyLabel != null) {
                    out.add(new JumpInsnNode(Opcodes.GOTO, nextBlk.bodyLabel));
                }
            }
        }
    }







    private static boolean checkAllBlocksReachable(MethodNode mn) {
        AbstractInsnNode[] insns = mn.instructions.toArray();
        int n = insns.length;
        if (n == 0) return true;
        Map<LabelNode, Integer> lblIdx = new IdentityHashMap<>();
        for (int i = 0; i < n; i++) {
            if (insns[i] instanceof LabelNode) lblIdx.put((LabelNode) insns[i], i);
        }
        boolean[] vis = new boolean[n];
        ArrayDeque<Integer> q = new ArrayDeque<>();
        vis[0] = true;
        q.add(0);
        if (mn.tryCatchBlocks != null) {
            for (TryCatchBlockNode tcb : mn.tryCatchBlocks) {
                Integer h = lblIdx.get(tcb.handler);
                if (h != null && !vis[h]) {
                    vis[h] = true;
                    q.add(h);
                }
            }
        }
        while (!q.isEmpty()) {
            int cur = q.poll();
            AbstractInsnNode in = insns[cur];
            int op = in.getOpcode();
            if (in instanceof JumpInsnNode) {
                Integer t = lblIdx.get(((JumpInsnNode) in).label);
                if (t != null && !vis[t]) {
                    vis[t] = true;
                    q.add(t);
                }
                if (op != Opcodes.GOTO && cur + 1 < n && !vis[cur + 1]) {
                    vis[cur + 1] = true;
                    q.add(cur + 1);
                }
            } else if (in instanceof LookupSwitchInsnNode) {
                LookupSwitchInsnNode ls = (LookupSwitchInsnNode) in;
                Integer d = lblIdx.get(ls.dflt);
                if (d != null && !vis[d]) { vis[d] = true; q.add(d); }
                for (LabelNode l : ls.labels) {
                    Integer t = lblIdx.get(l);
                    if (t != null && !vis[t]) { vis[t] = true; q.add(t); }
                }
            } else if (in instanceof TableSwitchInsnNode) {
                TableSwitchInsnNode ts = (TableSwitchInsnNode) in;
                Integer d = lblIdx.get(ts.dflt);
                if (d != null && !vis[d]) { vis[d] = true; q.add(d); }
                for (LabelNode l : ts.labels) {
                    Integer t = lblIdx.get(l);
                    if (t != null && !vis[t]) { vis[t] = true; q.add(t); }
                }
            } else if (!isTerminatorOp(op)) {
                if (cur + 1 < n && !vis[cur + 1]) {
                    vis[cur + 1] = true;
                    q.add(cur + 1);
                }
            }
        }
        for (int i = 0; i < n; i++) {
            if (insns[i].getOpcode() >= 0 && !vis[i]) {
                return false;
            }
        }
        return true;
    }

    private static int estimateEncodedSize(ClassNode ownerCn, MethodNode candidate, ClassLoader verifyLoader) {
        try {
            ClassNode probe = new ClassNode();
            probe.version = ownerCn.version;
            probe.access = ownerCn.access;
            probe.name = ownerCn.name;
            probe.superName = ownerCn.superName;
            probe.interfaces = ownerCn.interfaces;
            probe.methods.add(cloneMethodNode(candidate));
            byte[] bytes = writeClassBytes(probe, verifyLoader);
            return bytes.length;
        } catch (Throwable t) {
            return Integer.MAX_VALUE;
        }
    }

    private static void auditZeroPlaintextStrings(byte[] classBytes) {
        ClassNode cn = new ClassNode();
        new ClassReader(classBytes).accept(cn, 0);
        for (FieldNode fn : cn.fields) {
            if (fn.value instanceof String) {
                throw new IllegalStateException("Plaintext ConstantValue String leaked in " + cn.name + "." + fn.name);
            }
        }
        for (MethodNode mn : cn.methods) {
            if (mn.instructions == null) continue;
            for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; p = p.getNext()) {
                if (p instanceof LdcInsnNode && ((LdcInsnNode) p).cst instanceof String) {
                    throw new IllegalStateException("Plaintext String LDC leaked in " + cn.name + "." + mn.name + ": " + ((LdcInsnNode) p).cst);
                }
            }
        }
    }

    private static void auditZeroLeakedApiSymbols(byte[] classBytes) {
        ClassNode cn = new ClassNode();
        new ClassReader(classBytes).accept(cn, 0);
        for (FieldNode fn : cn.fields) {
            if (containsSensitiveTypeDesc(fn.desc)) {
                throw new IllegalStateException("Sensitive API type leaked in field " + cn.name + "." + fn.name + " : " + fn.desc);
            }
        }
        for (MethodNode mn : cn.methods) {
            if (!PRESERVED_METHODS.contains(mn.name) && containsSensitiveTypeDesc(mn.desc)) {
                throw new IllegalStateException("Sensitive API type leaked in method descriptor " + cn.name + "." + mn.name + mn.desc);
            }
            if (mn.instructions == null) continue;
            for (AbstractInsnNode p = mn.instructions.getFirst(); p != null; p = p.getNext()) {
                if (p instanceof MethodInsnNode) {
                    MethodInsnNode mi = (MethodInsnNode) p;
                    if (isSensitiveInternalName(mi.owner) || containsSensitiveTypeDesc(mi.desc)) {
                        throw new IllegalStateException("Sensitive API call leaked in " + cn.name + "." + mn.name
                                + ": " + mi.owner + "." + mi.name + mi.desc);
                    }
                } else if (p instanceof FieldInsnNode) {
                    FieldInsnNode fi = (FieldInsnNode) p;
                    if (isSensitiveInternalName(fi.owner) || containsSensitiveTypeDesc(fi.desc)) {
                        throw new IllegalStateException("Sensitive API field leaked in " + cn.name + "." + mn.name
                                + ": " + fi.owner + "." + fi.name + " " + fi.desc);
                    }
                } else if (p instanceof TypeInsnNode) {
                    TypeInsnNode ti = (TypeInsnNode) p;
                    if (isSensitiveInternalName(ti.desc)) {
                        throw new IllegalStateException("Sensitive API type insn leaked in " + cn.name + "." + mn.name
                                + ": " + ti.desc);
                    }
                } else if (p instanceof LdcInsnNode && ((LdcInsnNode) p).cst instanceof Type) {
                    Type t = (Type) ((LdcInsnNode) p).cst;
                    String check = t.getSort() == Type.ARRAY ? t.getElementType().getInternalName() : t.getInternalName();
                    if (isSensitiveInternalName(check)) {
                        throw new IllegalStateException("Sensitive API class literal leaked in " + cn.name + "." + mn.name
                                + ": " + t.getDescriptor());
                    }
                }
            }
        }
    }

    private static boolean containsSensitiveTypeDesc(String desc) {
        if (desc == null) return false;
        return desc.contains("javax/crypto/")
                || desc.contains("java/security/MessageDigest")
                || desc.contains("java/security/CodeSource")
                || desc.contains("java/security/ProtectionDomain")
                || desc.contains("java/util/zip/")
                || desc.contains("java/nio/file/")
                || desc.contains("sun/misc/Unsafe")
                || desc.contains("jdk/internal/misc/Unsafe")
                || desc.contains("java/lang/module/")
                || desc.contains("java/lang/ModuleLayer")
                || desc.contains("cpw/mods/modlauncher/")
                || desc.contains("ModDirTransformerDiscoverer")
                || desc.contains("java/net/URLDecoder")
                || desc.contains("java/net/URI");
    }

    private static byte[] writeClassBytes(ClassNode cn, ClassLoader verifyLoader) {
        ClassWriter cw = new ClassWriter(ClassWriter.COMPUTE_FRAMES) {
            @Override
            protected String getCommonSuperClass(String type1, String type2) {
                try {
                    Class<?> c1 = Class.forName(type1.replace('/', '.'), false, verifyLoader);
                    Class<?> c2 = Class.forName(type2.replace('/', '.'), false, verifyLoader);
                    if (c1.isAssignableFrom(c2)) return type1;
                    if (c2.isAssignableFrom(c1)) return type2;
                    if (c1.isInterface() || c2.isInterface()) return "java/lang/Object";
                    do {
                        c1 = c1.getSuperclass();
                    } while (c1 != null && !c1.isAssignableFrom(c2));
                    return c1 == null ? "java/lang/Object" : c1.getName().replace('.', '/');
                } catch (Throwable ignored) {
                    return "java/lang/Object";
                }
            }
        };
        cn.accept(cw);
        return cw.toByteArray();
    }

    private static MethodNode cloneMethodNode(MethodNode mn) {
        MethodNode copy = new MethodNode(
                mn.access, mn.name, mn.desc, mn.signature,
                mn.exceptions == null ? null : mn.exceptions.toArray(new String[0]));
        mn.accept(copy);
        return copy;
    }

    private static LabelNode firstLabelOf(Block b, AbstractInsnNode[] insns) {
        if (!b.entryLabels.isEmpty()) return b.entryLabels.get(0);
        for (int k = b.startIdx; k < b.endIdx; k++) {
            if (insns[k] instanceof LabelNode) return (LabelNode) insns[k];
        }
        return null;
    }

    private static List<TryCatchBlockNode> coverageAt(int idx, List<TryCatchBlockNode> tcbs, int[][] ranges) {
        List<TryCatchBlockNode> out = new ArrayList<>(2);
        for (int t = 0; t < tcbs.size(); t++) {
            if (ranges[t][0] >= 0 && ranges[t][1] > ranges[t][0] && idx >= ranges[t][0] && idx < ranges[t][1]) {
                out.add(tcbs.get(t));
            }
        }
        return out;
    }

    private static boolean sameCover(List<TryCatchBlockNode> a, List<TryCatchBlockNode> b) {
        if (a.size() != b.size()) return false;
        for (int i = 0; i < a.size(); i++) {
            if (a.get(i) != b.get(i)) return false;
        }
        return true;
    }

    private static boolean isTerminatorOp(int op) {
        return op == Opcodes.RETURN
                || op == Opcodes.IRETURN
                || op == Opcodes.LRETURN
                || op == Opcodes.FRETURN
                || op == Opcodes.DRETURN
                || op == Opcodes.ARETURN
                || op == Opcodes.ATHROW
                || op == Opcodes.GOTO
                || op == Opcodes.TABLESWITCH
                || op == Opcodes.LOOKUPSWITCH;
    }

    private static boolean verifyMethod(ClassNode cn, MethodNode mn, ClassLoader loader) {
        try {
            Type cur = Type.getObjectType(cn.name);
            Type sup = cn.superName != null ? Type.getObjectType(cn.superName) : null;
            List<Type> ifaces = new ArrayList<>();
            if (cn.interfaces != null) {
                for (String itf : cn.interfaces) ifaces.add(Type.getObjectType(itf));
            }
            SimpleVerifier sv = new SimpleVerifier(Opcodes.ASM9, cur, sup, ifaces, (cn.access & Opcodes.ACC_INTERFACE) != 0) {};
            sv.setClassLoader(loader);
            new Analyzer<>(sv).analyze(cn.name, mn);
            return true;
        } catch (Throwable ignored) {
            return false;
        }
    }

    private static void verifyEntireClass(byte[] classBytes, ClassLoader loader) {
        ClassNode cn = new ClassNode();
        new ClassReader(classBytes).accept(cn, 0);
        Type cur = Type.getObjectType(cn.name);
        Type sup = cn.superName != null ? Type.getObjectType(cn.superName) : null;
        List<Type> ifaces = new ArrayList<>();
        if (cn.interfaces != null) {
            for (String itf : cn.interfaces) ifaces.add(Type.getObjectType(itf));
        }
        for (MethodNode mn : cn.methods) {
            if ((mn.access & (Opcodes.ACC_ABSTRACT | Opcodes.ACC_NATIVE)) != 0) continue;
            SimpleVerifier sv = new SimpleVerifier(Opcodes.ASM9, cur, sup, ifaces, (cn.access & Opcodes.ACC_INTERFACE) != 0) {};
            sv.setClassLoader(loader);
            try {
                new Analyzer<>(sv).analyze(cn.name, mn);
            } catch (Throwable t) {
                throw new IllegalStateException("Bytecode verification failed on " + cn.name + "." + mn.name + mn.desc, t);
            }
        }
    }
}
