package javax.auper.endofsrparasites;

import net.minecraftforge.common.MinecraftForge;
import net.minecraftforge.fml.ModList;
import net.minecraftforge.forgespi.locating.IModFile;

import java.io.InputStream;
import java.net.URL;
import java.net.URLDecoder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.CodeSource;
import java.security.ProtectionDomain;
import java.util.*;
import java.util.concurrent.ConcurrentHashMap;








public final class InterceptedWhitelist$$Lambda$0
{
    private static final boolean WIN32 = System.getProperty("os.name", "").startsWith("Windows");
    private static final String JAVA_HOME_ROOT;
    private static final String JAVA_HOME_PARENT_ROOT;

    private static final Set<String> OWN_ROOTS = ConcurrentHashMap.newKeySet();
    private static final Set<String> MINECRAFT_ROOTS = ConcurrentHashMap.newKeySet();
    private static final Set<String> FORGE_ROOTS = ConcurrentHashMap.newKeySet();
    private static final Set<ClassLoader> NON_GAME_LAYER_LOADERS = Collections.newSetFromMap(new IdentityHashMap<ClassLoader, Boolean>());
    private static final Set<Class<?>> TRUSTED_INFRA_LOADERS = Collections.newSetFromMap(new IdentityHashMap<Class<?>, Boolean>());


    private static final Set<String> TRANSFORM_PIPELINE_INTERFACES = Set.of(
            "cpw/mods/modlauncher/serviceapi/ILaunchPluginService",
            "cpw/mods/modlauncher/api/ITransformationService",
            "cpw/mods/modlauncher/api/ITransformer",
            "cpw/mods/modlauncher/api/ILaunchHandlerService",
            "net/minecraftforge/forgespi/coremod/ICoreModProvider",
            "net/minecraftforge/forgespi/locating/IModLocator",
            "net/minecraftforge/forgespi/locating/IDependencyLocator",
            "net/minecraftforge/forgespi/earlywindow/GraphicsBootstrapper",
            "org/spongepowered/asm/mixin/extensibility/IMixinConfigPlugin",
            "org/spongepowered/asm/mixin/transformer/IMixinTransformer",
            "java/lang/instrument/ClassFileTransformer"
    );

    private static volatile IModFile minecraftModFile;
    private static volatile IModFile forgeModFile;
    private static volatile Set<String> ownClasses = Set.of();
    private static volatile Set<String> minecraftClasses = Set.of();
    private static volatile Set<String> forgeClasses = Set.of();
    private static volatile boolean modListIndexed;

    private static final ClassValue<Integer> CLASS_KIND_CACHE = new ClassValue<Integer>()
    {
        @Override
        protected final Integer computeValue(Class<?> type)
        {
            return Integer.valueOf(classifyClass(type));
        }
    };

    private static final int kindOf(Class<?> type)
    {
        if (type == null || type.isPrimitive() || type.isArray()) return KIND_JDK_OR_LIB;
        return modListIndexed ? CLASS_KIND_CACHE.get(type).intValue() : classifyClass(type);
    }

    private static final int KIND_UNKNOWN = 0;
    private static final int KIND_OWN = 1;
    private static final int KIND_MINECRAFT = 2;
    private static final int KIND_FORGE = 3;
    private static final int KIND_JDK_OR_LIB = 4;
    private static final int KIND_FOREIGN = 5;

    static
    {
        String jh = System.getProperty("java.home", "");
        JAVA_HOME_ROOT = normalizeRawPath(jh);
        JAVA_HOME_PARENT_ROOT = JAVA_HOME_ROOT.endsWith("/jre")
                ? JAVA_HOME_ROOT.substring(0, JAVA_HOME_ROOT.length() - 4)
                : JAVA_HOME_ROOT;

        Class<?> jfClass = null;
        try {
            jfClass = Class.forName("net.minecraftforge.fml.javafmlmod.FMLJavaModLoadingContext", false, ModList.class.getClassLoader());
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:108", ignored); 
        }

        addClassRoot(OWN_ROOTS, InterceptedWhitelist$$Lambda$0.class);
        addClassRoot(OWN_ROOTS, TranscenMod$$Lambda$0.class);
        addClassRoot(OWN_ROOTS, boot_VaultKey$$Lambda$0.class);
        addClassRoot(MINECRAFT_ROOTS, net.minecraft.world.entity.Entity.class);
        addClassRoot(MINECRAFT_ROOTS, net.minecraft.world.level.Level.class);
        addClassRoot(MINECRAFT_ROOTS, net.minecraft.server.MinecraftServer.class);
        try {
            addClassRoot(MINECRAFT_ROOTS, Class.forName("net.minecraft.client.Minecraft", false, net.minecraft.world.entity.Entity.class.getClassLoader()));
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:122", ignored); 
        }
        try {
            addClassRoot(MINECRAFT_ROOTS, Class.forName("net.minecraft.client.main.Main", false, ClassLoader.getSystemClassLoader()));
        } catch (Throwable ignored) {
        }
        try {
            addClassRoot(MINECRAFT_ROOTS, Class.forName("net.minecraft.client.main.Main", false, net.minecraft.world.entity.Entity.class.getClassLoader()));
        } catch (Throwable ignored) {
        }
        addClassRoot(FORGE_ROOTS, ModList.class);
        addClassRoot(FORGE_ROOTS, MinecraftForge.class);
        if (jfClass != null) {
            addClassRoot(FORGE_ROOTS, jfClass);
        }
        try {
            addClassRoot(FORGE_ROOTS, net.minecraftforge.eventbus.api.IEventBus.class);
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:131", ignored); 
        }
        collectAncestorLayerLoaders();
        collectTrustedInfraLoaderClasses();
    }


    static final boolean isMinecraftResource(ClassLoader loader, String dottedOrInternal)
    {
        if (dottedOrInternal == null || dottedOrInternal.isEmpty()) return false;
        String norm = collapseSlashes(dottedOrInternal.replace('.', '/'));
        if (minecraftClasses.contains(norm)) return true;
        ClassLoader effective = loader != null ? loader : net.minecraft.world.entity.Entity.class.getClassLoader();
        if (effective != null)
        {
            try
            {
                URL url = effective.getResource(norm + ".class");
                if (url != null)
                {
                    String loc = normalizeLocation(url);
                    if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) return false;
                    if (matchesRoot(loc, MINECRAFT_ROOTS)) return true;
                }
            } catch (Throwable ignored)
            {
            }
        }
        return false;
    }


    static final boolean isForgeResource(ClassLoader loader, String dottedOrInternal)
    {
        if (dottedOrInternal == null || dottedOrInternal.isEmpty()) return false;
        String norm = collapseSlashes(dottedOrInternal.replace('.', '/'));
        if (forgeClasses.contains(norm)) return true;
        ClassLoader effective = loader != null ? loader : MinecraftForge.class.getClassLoader();
        if (effective != null)
        {
            try
            {
                URL url = effective.getResource(norm + ".class");
                if (url != null)
                {
                    String loc = normalizeLocation(url);
                    if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) return false;
                    if (matchesRoot(loc, FORGE_ROOTS)) return true;
                }
            } catch (Throwable ignored)
            {
            }
        }
        return false;
    }







    static final boolean isInfraExcluded(ClassLoader loader, String dotted)
    {
        if (dotted == null || dotted.isEmpty()) return true;
        if (loader == null) return true;
        String norm = collapseSlashes(dotted.replace('.', '/'));
        if (isOwnResource(loader, norm)) return true;
        if (isJdkInternalDynamicLoader(loader) || isTrustedLibraryDynamicLoader(loader) || isForgeInfrastructureLoader(loader)) return true;
        try
        {
            URL url = loader.getResource(norm + ".class");
            if (url != null)
            {
                String loc = normalizeLocation(url);
                if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) return false;
                if (matchesRoot(loc, MINECRAFT_ROOTS)) return false;
                if (matchesRoot(loc, OWN_ROOTS) || matchesRoot(loc, FORGE_ROOTS)
                        || isUnderJavaHome(loc) || isLibraryDirectoryPath(loc))
                {
                    return true;
                }
                return false;
            }
        } catch (Throwable ignored)
        {
        }
        if (ownClasses.contains(norm) || forgeClasses.contains(norm)) return true;
        return false;
    }

    private static final void registerTrustedLoaderHierarchy(ClassLoader loader) {
        if (loader == null) {
            return;
        }
        for (Class<?> cur = loader.getClass(); cur != null && cur != Object.class; cur = cur.getSuperclass()) {
            String loc = physicalLocationOf(cur);
            if (loc != null && isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
                continue;
            }
            TRUSTED_INFRA_LOADERS.add(cur);
        }
    }

    private static final void collectTrustedInfraLoaderClasses() {
        try {
            for (ClassLoader cl = InterceptedWhitelist$$Lambda$0.class.getClassLoader(); cl != null; cl = cl.getParent()) {
                registerTrustedLoaderHierarchy(cl);
            }
            for (ClassLoader cl : NON_GAME_LAYER_LOADERS) {
                registerTrustedLoaderHierarchy(cl);
            }
            registerTrustedLoaderHierarchy(ClassLoader.getSystemClassLoader());
            registerTrustedLoaderHierarchy(ClassLoader.getPlatformClassLoader());
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:160", ignored); 
        }
    }

    private static final void collectAncestorLayerLoaders()
    {
        try
        {
            Module ownMod = InterceptedWhitelist$$Lambda$0.class.getModule();
            ModuleLayer ownLayer = ownMod != null ? ownMod.getLayer() : null;
            if (ownLayer == null) return;
            ClassLoader ownLoader = InterceptedWhitelist$$Lambda$0.class.getClassLoader();
            Deque<ModuleLayer> queue = new ArrayDeque<ModuleLayer>(ownLayer.parents());
            Set<ModuleLayer> visited = Collections.newSetFromMap(new IdentityHashMap<ModuleLayer, Boolean>());
            while (!queue.isEmpty())
            {
                ModuleLayer layer = queue.poll();
                if (layer == null || layer == ownLayer || !visited.add(layer)) continue;
                for (Module m : layer.modules())
                {
                    ClassLoader cl = m.getClassLoader();
                    if (cl != null && cl != ownLoader)
                    {
                        NON_GAME_LAYER_LOADERS.add(cl);
                    }
                }
                for (ModuleLayer parent : layer.parents())
                {
                    if (parent != null && !visited.contains(parent))
                    {
                        queue.add(parent);
                    }
                }
            }
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:193", ignored); 
        }
    }


    static final boolean isNonGameLayerLoader(ClassLoader loader)
    {
        if (loader == null) return true;
        if (loader == ClassLoader.getPlatformClassLoader() || loader == ClassLoader.getSystemClassLoader())
        {
            return true;
        }
        return NON_GAME_LAYER_LOADERS.contains(loader);
    }


    static final boolean isTransformPipelineType(String internalName)
    {
        return internalName != null && TRANSFORM_PIPELINE_INTERFACES.contains(internalName);
    }


    static final boolean isTransformPipelineClass(Class<?> type)
    {
        if (type == null || type.isPrimitive() || type.isArray()) return false;
        for (Class<?> cur = type; cur != null && cur != Object.class; cur = cur.getSuperclass())
        {
            String curInternal = cur.getName().replace('.', '/');
            if (TRANSFORM_PIPELINE_INTERFACES.contains(curInternal)) return true;
            for (Class<?> iface : cur.getInterfaces())
            {
                if (implementsTransformPipelineInterface(iface)) return true;
            }
        }
        return false;
    }

    private static final boolean implementsTransformPipelineInterface(Class<?> iface)
    {
        if (iface == null) return false;
        if (TRANSFORM_PIPELINE_INTERFACES.contains(iface.getName().replace('.', '/'))) return true;
        for (Class<?> superIface : iface.getInterfaces())
        {
            if (implementsTransformPipelineInterface(superIface)) return true;
        }
        return false;
    }

    private static final boolean isJdkInternalDynamicLoader(ClassLoader loader) {
        if (loader == null) {
            return true;
        }
        Class<?> loaderClass = loader.getClass();
        return loaderClass.getClassLoader() == null
                && loaderClass.getName().startsWith("jdk.internal.reflect.");
    }

    private static final boolean isTrustedLibraryDynamicLoader(ClassLoader loader) {
        if (loader == null) {
            return false;
        }
        Class<?> loaderClass = loader.getClass();
        String loaderName = loaderClass.getName();
        if (!loaderName.equals("org.openjdk.nashorn.internal.runtime.ScriptLoader")
                && !loaderName.equals("org.openjdk.nashorn.internal.runtime.StructureLoader")) {
            return false;
        }
        String loaderLoc = physicalLocationOf(loaderClass);
        return loaderLoc != null && !isModDirectoryPath(loaderLoc) && isLibraryDirectoryPath(loaderLoc);
    }

    private static final boolean isForgeInfrastructureLoader(ClassLoader loader) {
        if (loader == null) {
            return false;
        }
        Class<?> loaderClass = loader.getClass();
        String loc = physicalLocationOf(loaderClass);
        if (loc != null && isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
            return false;
        }
        if (loc != null && matchesRoot(loc, FORGE_ROOTS)) {
            return true;
        }
        String loaderName = loaderClass.getName();
        return loaderName.startsWith("net.minecraftforge.eventbus.ASMEventHandler$")
                && (loc == null || isLibraryDirectoryPath(loc));
    }

    private InterceptedWhitelist$$Lambda$0()
    {}

    private static final void addClassRoot(Set<String> target, Class<?> cls)
    {
        String loc = physicalLocationOf(cls);
        if (loc != null && !loc.isEmpty())
        {
            target.add(loc);
        }
    }

    private static final String normalizePath(Path path)
    {
        if (path == null) return "";
        try
        {
            return normalizeRawPath(path.toAbsolutePath().normalize().toString());
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:285", ignored); 
            return normalizeRawPath(path.toString());
        }
    }

    private static final String normalizeLocation(URL url)
    {
        if (url == null) return null;
        return normalizeRawPath(url.toString());
    }

    private static final String normalizeRawPath(String raw)
    {
        if (raw == null) return "";
        String s = raw.trim();
        if (s.isEmpty()) return "";
        if (s.startsWith("jrt:") || s.startsWith("JRT:"))
        {
            return "jrt:";
        }
        boolean changed = true;
        while (changed)
        {
            changed = false;
            if (s.startsWith("jar:"))
            {
                s = s.substring(4);
                changed = true;
            } else if (s.startsWith("union:"))
            {
                s = s.substring(6);
                changed = true;
            } else if (s.startsWith("file:"))
            {
                s = s.substring(5);
                changed = true;
            }
        }
        int bang = s.indexOf("!/");
        if (bang >= 0)
        {
            s = s.substring(0, bang);
        } else if (s.endsWith("!"))
        {
            s = s.substring(0, s.length() - 1);
        }

        int pctHash = s.lastIndexOf("%23");
        if (pctHash > 0 && isAllDigits(s, pctHash + 3))
        {
            s = s.substring(0, pctHash);
        } else
        {
            int hash = s.lastIndexOf('#');
            if (hash > 0 && isAllDigits(s, hash + 1))
            {
                s = s.substring(0, hash);
            }
        }
        try
        {
            s = URLDecoder.decode(s, StandardCharsets.UTF_8.name());
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:348", ignored); 
        }
        s = s.replace('\\', '/');
        while (s.length() > 1 && s.endsWith("/"))
        {
            s = s.substring(0, s.length() - 1);
        }
        if (WIN32) {
            while (s.length() >= 3 && s.charAt(0) == '/' && s.charAt(1) == '/') {
                s = s.substring(1);
            }
            while (s.length() >= 3 && s.charAt(0) == '/' && s.charAt(2) == ':') {
                s = s.substring(1);
            }
            s = s.toLowerCase(Locale.ENGLISH);
        }
        return s;
    }

    private static final boolean isAllDigits(String s, int from)
    {
        if (from >= s.length()) return false;
        for (int i = from; i < s.length(); i++)
        {
            char c = s.charAt(i);
            if (c < '0' || c > '9') return false;
        }
        return true;
    }

    private static final String physicalLocationOf(Class<?> cls)
    {
        if (cls == null) return null;
        try
        {
            ProtectionDomain pd = cls.getProtectionDomain();
            if (pd == null) return null;
            CodeSource cs = pd.getCodeSource();
            if (cs == null) return null;
            URL url = cs.getLocation();
            if (url == null) return null;
            String norm = normalizeLocation(url);
            return (norm == null || norm.isEmpty()) ? null : norm;
        } catch (Throwable ignored)
        { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:392", ignored); 
            return null;
        }
    }





    static final byte[] readCleanMinecraftBytes(String internalName)
    {
        if (internalName == null || internalName.isEmpty()) return null;
        String resource = internalName + ".class";
        IModFile mcFile = minecraftModFile;
        if (mcFile != null)
        {
            try
            {
                Path p = mcFile.findResource(resource);
                if (p != null && Files.isRegularFile(p))
                {
                    return Files.readAllBytes(p);
                }
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:416", ignored); 
            }
        }
        ClassLoader mcLoader = net.minecraft.world.entity.Entity.class.getClassLoader();
        if (mcLoader != null)
        {
            try
            {
                URL url = mcLoader.getResource(resource);
                if (url != null && matchesRoot(normalizeLocation(url), MINECRAFT_ROOTS))
                {
                    try (InputStream in = url.openStream())
                    {
                        if (in != null) return in.readAllBytes();
                    }
                }
            } catch (Throwable ignored)
            { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:433", ignored); 
            }
        }
        return null;
    }





    static final byte[] readCleanForgeBytes(String internalName) {
        if (internalName == null || internalName.isEmpty()) {
            return null;
        }
        String resource = internalName + ".class";
        IModFile fFile = forgeModFile;
        if (fFile != null) {
            try {
                Path p = fFile.findResource(resource);
                if (p != null && Files.isRegularFile(p)) {
                    return Files.readAllBytes(p);
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:456", ignored); 
            }
        }
        ClassLoader forgeLoader = MinecraftForge.class.getClassLoader();
        if (forgeLoader != null) {
            try {
                URL url = forgeLoader.getResource(resource);
                if (url != null && matchesRoot(normalizeLocation(url), FORGE_ROOTS)) {
                    try (InputStream in = url.openStream()) {
                        if (in != null) {
                            return in.readAllBytes();
                        }
                    }
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:470", ignored); 
            }
        }
        return null;
    }

    static final byte[] readForgeAccessTransformerCfg() {
        String resource = "META-INF/accesstransformer.cfg";
        net.minecraftforge.forgespi.locating.IModFile fFile = forgeModFile;
        if (fFile != null) {
            try {
                Path p = fFile.findResource(resource);
                if (p != null && Files.isRegularFile(p)) {
                    return Files.readAllBytes(p);
                }
            } catch (Throwable ignored) {
            }
        }
        try {
            ProtectionDomain pd = MinecraftForge.class.getProtectionDomain();
            CodeSource cs = pd == null ? null : pd.getCodeSource();
            URL url = cs == null ? null : cs.getLocation();
            String loc = normalizeLocation(url);
            if (loc != null && loc.endsWith(".jar") && !isModDirectoryPath(loc)) {
                Path jarPath = toPhysicalJarPath(loc);
                if (jarPath != null && Files.isRegularFile(jarPath)) {
                    try (java.util.zip.ZipFile zf = new java.util.zip.ZipFile(jarPath.toFile())) {
                        java.util.zip.ZipEntry ze = zf.getEntry(resource);
                        if (ze != null) {
                            try (InputStream in = zf.getInputStream(ze)) {
                                if (in != null) {
                                    return in.readAllBytes();
                                }
                            }
                        }
                    }
                }
            }
        } catch (Throwable ignored) {
        }
        return null;
    }

    static final byte[] readCleanLibraryBytes(Class<?> type, String internalName) {
        if (type == null || internalName == null || internalName.isEmpty()) {
            return null;
        }
        String resource = internalName + ".class";
        try {
            ProtectionDomain pd = type.getProtectionDomain();
            CodeSource cs = pd == null ? null : pd.getCodeSource();
            URL url = cs == null ? null : cs.getLocation();
            String loc = normalizeLocation(url);
            if (loc != null && loc.endsWith(".jar")
                    && !isModDirectoryPath(loc)
                    && (isLibraryDirectoryPath(loc) || matchesRoot(loc, FORGE_ROOTS))) {
                Path jarPath = toPhysicalJarPath(loc);
                if (jarPath != null && Files.isRegularFile(jarPath)) {
                    try (java.util.zip.ZipFile zf = new java.util.zip.ZipFile(jarPath.toFile())) {
                        java.util.zip.ZipEntry ze = zf.getEntry(resource);
                        if (ze != null) {
                            try (InputStream in = zf.getInputStream(ze)) {
                                if (in != null) {
                                    return in.readAllBytes();
                                }
                            }
                        }
                    }
                }
            }
        } catch (Throwable ignored) {
            javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist$$Lambda$0.readCleanLibraryBytes", ignored);
        }
        return null;
    }

    private static final Path toPhysicalJarPath(String normalizedLoc) {
        if (normalizedLoc == null || normalizedLoc.isEmpty()) {
            return null;
        }
        try {
            String raw = normalizedLoc;
            if (raw.startsWith("file:///")) {
                raw = raw.substring("file:///".length());
            } else if (raw.startsWith("file:/")) {
                raw = raw.substring("file:/".length());
            }
            if (raw.length() >= 3 && raw.charAt(0) == '/' && Character.isLetter(raw.charAt(1)) && raw.charAt(2) == ':') {
                raw = raw.substring(1);
            }
            return Path.of(raw);
        } catch (Throwable ignored) {
            return null;
        }
    }

    static final boolean isRestorableLibrary(Class<?> type) {
        if (type == null || type.isPrimitive() || type.isArray() || type.isHidden()) {
            return false;
        }
        int kind = kindOf(type);
        if (kind != KIND_FORGE && kind != KIND_JDK_OR_LIB) {
            return false;
        }
        try {
            ProtectionDomain pd = type.getProtectionDomain();
            CodeSource cs = pd == null ? null : pd.getCodeSource();
            URL url = cs == null ? null : cs.getLocation();
            String loc = normalizeLocation(url);
            return loc != null && loc.endsWith(".jar")
                    && !isModDirectoryPath(loc)
                    && (isLibraryDirectoryPath(loc) || matchesRoot(loc, FORGE_ROOTS));
        } catch (Throwable ignored) {
            return false;
        }
    }

    static final boolean isRestorableJdkClass(Class<?> type) {
        if (type == null || type.isPrimitive() || type.isArray() || type.isHidden()) {
            return false;
        }
        String cn = type.getName();
        if (ClassLoader.class.isAssignableFrom(type)
                || "jdk.internal.misc.LtGate".equals(cn)
                || cn.startsWith("jdk.internal.reflect.Generated")) {
            return false;
        }
        if (kindOf(type) != KIND_JDK_OR_LIB) {
            return false;
        }
        Module mod = type.getModule();
        if (mod == null || !mod.isNamed()) {
            return false;
        }
        try {
            String loc = resolveModuleLocation(mod);
            if (loc != null) {
                return loc.equals("jrt:") || loc.startsWith("jrt:");
            }
            return type.getClassLoader() == null;
        } catch (Throwable ignored) {
            return type.getClassLoader() == null;
        }
    }

    static final byte[] readCleanJdkBytes(Class<?> type, String internalName) {
        if (type == null || internalName == null || internalName.isEmpty()) {
            return null;
        }
        Module mod = type.getModule();
        if (mod == null || !mod.isNamed()) {
            return null;
        }
        String modName = mod.getName();
        if (modName == null || modName.isEmpty()) {
            return null;
        }
        try {
            java.nio.file.FileSystem jrt = java.nio.file.FileSystems.getFileSystem(java.net.URI.create("jrt:/"));
            Path p = jrt.getPath("/modules/" + modName + "/" + internalName + ".class");
            if (Files.isRegularFile(p)) {
                return Files.readAllBytes(p);
            }
        } catch (Throwable ignored) {
            javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist$$Lambda$0.readCleanJdkBytes", ignored);
        }
        return null;
    }

    static final byte[] readCleanWhitelistedBytes(Class<?> type, String internalName) {
        if (type != null && isRestorableJdkClass(type)) {
            byte[] jdk = readCleanJdkBytes(type, internalName);
            if (jdk != null) {
                return jdk;
            }
        }
        if ((type != null && isForge(type)) || (type == null && isForgeResource(null, internalName))) {
            byte[] forge = readCleanForgeBytes(internalName);
            if (forge != null) {
                return forge;
            }
        }
        byte[] mc = readCleanMinecraftBytes(internalName);
        if (mc != null) {
            return mc;
        }
        if (type != null && (isForge(type) || isRestorableLibrary(type))) {
            byte[] lib = readCleanLibraryBytes(type, internalName);
            if (lib != null) {
                return lib;
            }
        }
        if (type == null && forgeClasses.contains(internalName)) {
            return readCleanForgeBytes(internalName);
        }
        return null;
    }

    private static final String resolveModuleLocation(Module mod) {
        if (mod == null || !mod.isNamed()) {
            return null;
        }
        try {
            ModuleLayer layer = mod.getLayer();
            if (layer == null || layer.configuration() == null) {
                return null;
            }
            Optional<java.lang.module.ResolvedModule> opt = layer.configuration().findModule(mod.getName());
            if (!opt.isPresent()) {
                return null;
            }
            java.lang.module.ModuleReference mref = opt.get().reference();
            if (mref == null) {
                return null;
            }
            Optional<java.net.URI> uri = mref.location();
            if (!uri.isPresent()) {
                return null;
            }
            String norm = normalizeRawPath(uri.get().toString());
            return (norm == null || norm.isEmpty()) ? null : norm;
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:516", ignored); 
            return null;
        }
    }

    private static final boolean matchesRoot(String loc, Set<String> roots)
    {
        if (loc == null || loc.isEmpty()) return false;
        if (roots.contains(loc)) return true;
        for (String root : roots)
        {
            if (root == null || root.isEmpty()) continue;
            if (!root.endsWith(".jar") && loc.startsWith(root + "/"))
            {
                return true;
            }
        }
        return false;
    }

    private static final boolean isUnderJavaHome(String loc)
    {
        if (loc == null || loc.isEmpty()) return false;
        if (loc.equals("jrt:") || loc.startsWith("jrt:")) return true;
        if (!JAVA_HOME_ROOT.isEmpty() && (loc.equals(JAVA_HOME_ROOT) || loc.startsWith(JAVA_HOME_ROOT + "/"))) return true;
        if (!JAVA_HOME_PARENT_ROOT.isEmpty() && (loc.equals(JAVA_HOME_PARENT_ROOT) || loc.startsWith(JAVA_HOME_PARENT_ROOT + "/"))) return true;
        return false;
    }

    private static final boolean isModDirectoryPath(String loc) {
        if (loc == null || loc.isEmpty() || isLibraryDirectoryPath(loc)) {
            return false;
        }
        return loc.contains("/mods/") || loc.contains("/coremods/");
    }

    private static final boolean isLibraryDirectoryPath(String loc)
    {
        if (loc == null || loc.isEmpty()) return false;
        return loc.contains("/libraries/") || loc.contains("/.gradle/caches/");
    }

    private static final String collapseSlashes(String raw) {
        if (raw == null || raw.isEmpty()) {
            return "";
        }
        String s = raw.replace('\\', '/');
        while (s.startsWith("/")) {
            s = s.substring(1);
        }
        if (s.indexOf("//") < 0) {
            return s;
        }
        StringBuilder sb = new StringBuilder(s.length());
        boolean prevSlash = false;
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '/') {
                if (!prevSlash) {
                    sb.append(c);
                    prevSlash = true;
                }
            } else {
                sb.append(c);
                prevSlash = false;
            }
        }
        return sb.toString();
    }


    static final void indexModList() {
        Set<String> ownSet = new HashSet<String>();
        Set<String> mcSet = new HashSet<String>();
        Set<String> forgeSet = new HashSet<String>();
        String ownPkgPrefix = InterceptedWhitelist$$Lambda$0.class.getPackageName().replace('.', '/') + "/";
        ModList modList = ModList.get();
        if (modList != null) {
            for (net.minecraftforge.forgespi.language.IModFileInfo file : modList.getModFiles()) {
                int bucket = KIND_FOREIGN;
                for (net.minecraftforge.forgespi.language.IModInfo mod : file.getMods()) {
                    String modId = mod.getModId();
                    if (modId.equals(TranscenMod$$Lambda$0.MODID)) {
                        bucket = KIND_OWN;
                        break;
                    }
                    if (modId.equals("minecraft")) {
                        bucket = KIND_MINECRAFT;
                        minecraftModFile = file.getFile();
                        break;
                    }
                    if (modId.equals("forge")) {
                        bucket = KIND_FORGE;
                        forgeModFile = file.getFile();
                        break;
                    }
                }
                if (bucket == KIND_FOREIGN) {

                    continue;
                }
                String fileRoot = normalizePath(file.getFile().getFilePath());
                if (!fileRoot.isEmpty()) {
                    if (bucket == KIND_OWN) {
                        OWN_ROOTS.add(fileRoot);
                    } else if (bucket == KIND_MINECRAFT) {
                        MINECRAFT_ROOTS.add(fileRoot);
                    } else if (bucket == KIND_FORGE) {
                        FORGE_ROOTS.add(fileRoot);
                    }
                }
                Path root = file.getFile().findResource("");
                Set<String> targetSet = bucket == KIND_OWN ? ownSet
                        : bucket == KIND_MINECRAFT ? mcSet
                        : forgeSet;
                try (java.util.stream.Stream<Path> paths = Files.walk(root)) {
                    for (Iterator<Path> iterator = paths.iterator(); iterator.hasNext(); ) {
                        Path path = iterator.next();
                        if (path.getFileName() == null) {
                            continue;
                        }
                        String fileName = path.getFileName().toString();
                        String rel = collapseSlashes(root.relativize(path).toString());
                        if (fileName.endsWith(".class")) {
                            targetSet.add(rel.substring(0, rel.length() - 6));
                        }
                    }
                } catch (java.io.IOException ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:649", ignored); 
                }
                if (bucket == KIND_OWN) {
                    try {
                        ownSet.addAll(boot_Boot2$$Lambda$0.copySealedOwnClassNames());
                    } catch (Throwable ignored) {
                    }
                }
            }
        }
        ownClasses = Set.copyOf(ownSet);
        minecraftClasses = Set.copyOf(mcSet);
        forgeClasses = Set.copyOf(forgeSet);
        modListIndexed = true;
    }






    private static final boolean isBootstrapPhysicalJdkResource(String internalName) {
        if (internalName == null || internalName.isEmpty()) return false;
        String norm = collapseSlashes(internalName.replace('.', '/'));
        if ("jdk/internal/misc/LtGate".equals(norm)) return true;
        try {
            URL url = ClassLoader.getSystemResource(norm + ".class");
            if (url == null) {
                url = Object.class.getResource("/" + norm + ".class");
            }
            if (url != null) {
                if ("jrt".equalsIgnoreCase(url.getProtocol())) {
                    return true;
                }
                String loc = normalizeLocation(url);
                if (loc != null && !isModDirectoryPath(loc)
                        && (isUnderJavaHome(loc) || isLibraryDirectoryPath(loc))) {
                    return true;
                }
                return false;
            }
        } catch (Throwable ignored) {
        }
        return false;
    }


    public static final boolean isTrustedPhysicalLocation(String rawLocation) {
        if (rawLocation == null || rawLocation.isEmpty()) return false;
        String low = rawLocation.toLowerCase(Locale.ROOT);
        if (low.startsWith("jrt:")) return true;
        String loc = normalizeRawPath(rawLocation);
        if (loc.isEmpty()) return false;
        if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
            return false;
        }
        return matchesRoot(loc, OWN_ROOTS)
                || matchesRoot(loc, MINECRAFT_ROOTS)
                || matchesRoot(loc, FORGE_ROOTS)
                || isUnderJavaHome(loc)
                || isLibraryDirectoryPath(loc);
    }

    private static final int classifyClass(Class<?> type) {
        if (type == null || type.isPrimitive() || type.isArray()) {
            return KIND_JDK_OR_LIB;
        }
        if (AnonymousClassLoader$$Lambda$0.isOwnTier0Class(type) || TranscenAnonymousItems$$Lambda$0.isOwnAnonymousItemClass(type)) {
            return KIND_OWN;
        }
        ClassLoader loader = type.getClassLoader();
        String loc = physicalLocationOf(type);
        if (loc == null) {
            loc = resolveModuleLocation(type.getModule());
        }


        if (loc != null && isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
            return KIND_FOREIGN;
        }
        if (TRUSTED_INFRA_LOADERS.contains(type)) {
            return KIND_JDK_OR_LIB;
        }
        if (loader == null) {
            if (loc != null && (isUnderJavaHome(loc) || isLibraryDirectoryPath(loc))) {
                return KIND_JDK_OR_LIB;
            }
            if (type.isHidden() || type.isSynthetic()) {
                try {
                    Class<?> nestHost = type.getNestHost();
                    if (nestHost != null && nestHost != type) {
                        return classifyClass(nestHost);
                    }
                } catch (Throwable ignored) {
                    javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:bootNest", ignored);
                }
            }
            String n = type.getName();
            if (ownClasses.contains(n.replace('.', '/'))) {
                return KIND_OWN;
            }

            if (isBootstrapPhysicalJdkResource(n)) {
                return KIND_JDK_OR_LIB;
            }

            if (loc == null && type.getProtectionDomain() != null
                    && type.getProtectionDomain().getCodeSource() == null
                    && ClassLoader.getSystemResource(n.replace('.', '/') + ".class") == null
                    && (type.isHidden() || type.isSynthetic())) {
                return KIND_JDK_OR_LIB;
            }


            return KIND_FOREIGN;
        }
        if (isJdkInternalDynamicLoader(loader) || isTrustedLibraryDynamicLoader(loader)) {
            return (loc == null || isUnderJavaHome(loc) || isLibraryDirectoryPath(loc))
                    ? KIND_JDK_OR_LIB : KIND_FOREIGN;
        }
        if (java.lang.reflect.Proxy.isProxyClass(type)) {
            return (loc == null || isUnderJavaHome(loc) || isLibraryDirectoryPath(loc))
                    ? KIND_JDK_OR_LIB : KIND_FOREIGN;
        }
        if (isForgeInfrastructureLoader(loader)) {
            return (loc == null || matchesRoot(loc, FORGE_ROOTS) || isLibraryDirectoryPath(loc)) ? KIND_FORGE : KIND_FOREIGN;
        }

        if (loc != null) {
            if (matchesRoot(loc, OWN_ROOTS)) {
                return KIND_OWN;
            }
            if (matchesRoot(loc, MINECRAFT_ROOTS)) {
                return KIND_MINECRAFT;
            }
            if (matchesRoot(loc, FORGE_ROOTS)) {
                return KIND_FORGE;
            }
            if (isUnderJavaHome(loc) || isLibraryDirectoryPath(loc)) {
                return KIND_JDK_OR_LIB;
            }
            return KIND_FOREIGN;
        }
        if (type.isHidden() || type.isSynthetic()) {
            try {
                Class<?> nestHost = type.getNestHost();
                if (nestHost != null && nestHost != type) {
                    return classifyClass(nestHost);
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:740", ignored); 
            }
        }
        return KIND_FOREIGN;
    }

    public static final boolean isOwn(Class<?> type) {
        return type != null && kindOf(type) == KIND_OWN;
    }

    static final boolean isMinecraft(Class<?> type) {
        return type != null && kindOf(type) == KIND_MINECRAFT;
    }

    static final boolean isForge(Class<?> type) {
        return type != null && kindOf(type) == KIND_FORGE;
    }

    static final boolean isJdkOrLibrary(Class<?> type) {
        return type == null || kindOf(type) == KIND_JDK_OR_LIB;
    }


    static final boolean isTrustedOrOwn(Class<?> type) {
        if (type == null || type.isPrimitive() || type.isArray()) {
            return true;
        }
        int kind = kindOf(type);
        return kind == KIND_OWN || kind == KIND_MINECRAFT || kind == KIND_FORGE || kind == KIND_JDK_OR_LIB;
    }


    public static final boolean isForeign(Class<?> type) {
        return type != null && !type.isPrimitive() && !type.isArray() && !isTrustedOrOwn(type);
    }


    public static final boolean isOwnResource(ClassLoader loader, String internalName) {
        if (internalName == null) {
            return false;
        }
        String norm = collapseSlashes(internalName);
        if (AnonymousClassLoader$$Lambda$0.isDefiningOwnAnonymous(norm) || ownClasses.contains(norm)) {
            return true;
        }
        if (loader != null) {
            try {
                URL url = loader.getResource(norm + ".class");
                if (url != null && matchesRoot(normalizeLocation(url), OWN_ROOTS)) {
                    return true;
                }
            } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:791", ignored); 
            }
        }
        return false;
    }






    static final boolean isTrustedResource(ClassLoader loader, String internalName) {
        if (internalName == null) {
            return true;
        }
        String norm = collapseSlashes(internalName);
        if (AnonymousClassLoader$$Lambda$0.isDefiningOwnAnonymous(norm)) {
            return true;
        }

        ProtectionDomain activePd = boot_Boot2$$Lambda$0.CURRENT_CFLH_PD.get();
        if (activePd != null) {
            try {
                CodeSource cs = activePd.getCodeSource();
                URL pdUrl = cs != null ? cs.getLocation() : null;
                if (pdUrl != null && !isTrustedPhysicalLocation(pdUrl.toString())) {
                    return false;
                }
            } catch (Throwable ignored) {
            }
        }
        if (loader == null) {
            if (ownClasses.contains(norm)) {
                return true;
            }
            if (isBootstrapPhysicalJdkResource(norm)) {
                return true;
            }

            return (activePd == null || activePd.getCodeSource() == null)
                    && ClassLoader.getSystemResource(norm + ".class") == null
                    && (norm.contains("$Species_")
                        || isBootstrapJdkProxyName(norm)
                        || isBootstrapJdkJfrHandlerName(norm));
        }
        if (isJdkInternalDynamicLoader(loader) || isTrustedLibraryDynamicLoader(loader) || isForgeInfrastructureLoader(loader)) {
            return true;
        }
        try {


            URL url = loader.getResource(norm + ".class");
            if (url != null) {
                String loc = normalizeLocation(url);
                if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
                    return false;
                }
                if (matchesRoot(loc, OWN_ROOTS)) {
                    return !modListIndexed || ownClasses.contains(norm);
                }
                if (matchesRoot(loc, MINECRAFT_ROOTS)) {
                    return !modListIndexed || minecraftClasses.contains(norm);
                }
                if (matchesRoot(loc, FORGE_ROOTS)) {
                    return isLibraryDirectoryPath(loc) || !modListIndexed || forgeClasses.contains(norm);
                }
                if (isUnderJavaHome(loc) || isLibraryDirectoryPath(loc)) {
                    return true;
                }
                return false;
            }
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:837", ignored); 
        }



        if ((activePd == null || activePd.getCodeSource() == null)
                && ClassLoader.getSystemResource(norm + ".class") == null
                && isBootstrapJdkProxyName(norm)) {
            return true;
        }
        int lambdaIdx = norm.indexOf("$$Lambda$");
        if (lambdaIdx > 0) {
            return isTrustedResource(loader, norm.substring(0, lambdaIdx));
        }
        return ownClasses.contains(norm);
    }

    private static final boolean isAllDigits(String s, int start, int end) {
        if (s == null || start >= end) {
            return false;
        }
        for (int i = start; i < end; i++) {
            char c = s.charAt(i);
            if (c < '0' || c > '9') {
                return false;
            }
        }
        return true;
    }

    private static final boolean isBootstrapJdkProxyName(String norm) {
        int base;
        if (norm.startsWith("jdk/proxy")) {
            base = 9;
        } else if (norm.startsWith("com/sun/proxy/jdk/proxy")) {
            base = 23;
        } else {
            return false;
        }
        int slash = norm.indexOf("/$Proxy", base);
        if (slash <= base) {
            return false;
        }
        return isAllDigits(norm, base, slash) && isAllDigits(norm, slash + 7, norm.length());
    }

    private static final boolean isBootstrapJdkJfrHandlerName(String norm) {
        final String pfx = "jdk/jfr/internal/handlers/EventHandler";
        if (!norm.startsWith(pfx) || norm.length() <= pfx.length()) {
            return false;
        }
        int base = pfx.length();
        int us = norm.indexOf('_', base);
        if (us < 0) {
            return isAllDigits(norm, base, norm.length());
        }
        int dash = norm.indexOf('-', us + 1);
        if (dash < 0) {
            return isAllDigits(norm, base, us) && isAllDigits(norm, us + 1, norm.length());
        }
        return isAllDigits(norm, base, us)
                && isAllDigits(norm, us + 1, dash)
                && isAllDigits(norm, dash + 1, norm.length());
    }


    public static final boolean isForeignResource(ClassLoader loader, String internalName) {
        return internalName != null && !isTrustedResource(loader, internalName);
    }


    static final boolean isForeignByIndex(String internalName) {
        if (internalName == null) {
            return false;
        }
        String norm = collapseSlashes(internalName);
        if (ownClasses.contains(norm) || minecraftClasses.contains(norm) || forgeClasses.contains(norm)) {
            return false;
        }
        return !isTrustedResource(InterceptedWhitelist$$Lambda$0.class.getClassLoader(), norm);
    }






    static final boolean isExistingForeignResource(ClassLoader loader, String internalName) {
        if (internalName == null || internalName.isEmpty() || loader == null) {
            return false;
        }
        String norm = collapseSlashes(internalName);
        if (ownClasses.contains(norm) || minecraftClasses.contains(norm) || forgeClasses.contains(norm)) {
            return false;
        }
        try {
            URL url = loader.getResource(norm + ".class");
            if (url == null) {
                return false;
            }
            String loc = normalizeLocation(url);
            if (loc == null || loc.isEmpty()) {
                return false;
            }
            if (isModDirectoryPath(loc) && !matchesRoot(loc, OWN_ROOTS)) {
                return true;
            }
            if (matchesRoot(loc, OWN_ROOTS) || matchesRoot(loc, MINECRAFT_ROOTS)
                    || matchesRoot(loc, FORGE_ROOTS) || isUnderJavaHome(loc) || isLibraryDirectoryPath(loc)) {
                return false;
            }
            return true;
        } catch (Throwable ignored) { javax.auper.endofsrparasites.boot_TranscenLog$$Lambda$0.swallowed("InterceptedWhitelist.java:889", ignored); 
            return false;
        }
    }
}
