package com.terracore.reactor;

import com.google.android.filament.Engine;
import com.google.android.filament.TransformManager;
import com.google.android.filament.gltfio.AssetLoader;
import com.google.android.filament.gltfio.FilamentAsset;
import com.google.android.filament.gltfio.ResourceLoader;
import com.google.android.filament.gltfio.UbershaderProvider;
import com.google.android.filament.gltfio.Animator;
import com.google.android.filament.EntityManager;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

/**
 * Retargets a VRMC_vrm_animation (.vrma) glTF clip onto an already-loaded VRM
 * Filament asset. Animation and target transforms are sampled on the render thread.
 */
final class VRMAPlaybackRuntime {
    private static final float EPS = 1.0e-6f;
    private final Engine engine;
    private final TransformManager tm;
    private final AssetLoader loader;
    private final UbershaderProvider materials;
    private final ResourceLoader resources;
    private final FilamentAsset animationAsset;
    private final Animator animator;
    private final int[] sourceInstances;
    private final int[] targetInstances;
    private final JSONArray sourceNodes;
    private final JSONArray targetNodes;
    private final Map<String, Integer> sourceBones = new HashMap<>();
    private final Map<String, Integer> targetBones = new HashMap<>();
    private final Map<String, float[]> sourceRestWorld = new HashMap<>();
    private final Map<String, float[]> targetRestWorld = new HashMap<>();
    private final Map<String, float[]> targetRestLocal = new HashMap<>();
    private final List<String> orderedHumanoidBones = new ArrayList<>();
    private final float translationScale;
    private final float duration;
    private boolean destroyed;

    VRMAPlaybackRuntime(Engine engine, FilamentAsset targetAsset, byte[] targetGlb, byte[] vrmaGlb) throws Exception {
        this.engine = engine;
        this.tm = engine.getTransformManager();
        JSONObject targetRoot = new JSONObject(readJsonChunk(targetGlb));
        JSONObject sourceRoot = new JSONObject(readJsonChunk(vrmaGlb));
        targetNodes = targetRoot.optJSONArray("nodes");
        sourceNodes = sourceRoot.optJSONArray("nodes");
        if (targetNodes == null || sourceNodes == null) throw new IllegalArgumentException("VRM/VRMA 缺少 nodes");

        JSONObject sourceExtension = sourceRoot.optJSONObject("extensions");
        JSONObject vrma = sourceExtension == null ? null : sourceExtension.optJSONObject("VRMC_vrm_animation");
        if (vrma == null) throw new IllegalArgumentException("文件缺少 VRMC_vrm_animation 扩展");
        JSONObject humanoid = vrma.optJSONObject("humanoid");
        JSONObject sourceHumanBones = humanoid == null ? null : humanoid.optJSONObject("humanBones");
        if (sourceHumanBones == null) throw new IllegalArgumentException("VRMA 缺少 humanoid.humanBones");
        JSONObject targetExtension = targetRoot.optJSONObject("extensions");
        parseTargetBones(targetExtension);

        materials = new UbershaderProvider(engine);
        loader = new AssetLoader(engine, materials, EntityManager.get());
        resources = new ResourceLoader(engine, true);
        FilamentAsset loadedAsset = null;
        try {
            loadedAsset = loader.createAsset(ByteBuffer.wrap(vrmaGlb));
            if (loadedAsset == null) throw new IllegalArgumentException("Filament 无法加载 VRMA 动画资源");
            animationAsset = loadedAsset;
            resources.loadResources(animationAsset);
            animationAsset.releaseSourceData();
            animator = animationAsset.getInstance().getAnimator();
            if (animator == null || animator.getAnimationCount() == 0) throw new IllegalArgumentException("VRMA 中没有可播放的 glTF 动画");
            duration = animator.getAnimationDuration(0);
            if (!(duration > 0f)) throw new IllegalArgumentException("VRMA 动画时长无效");
        } catch (Exception failure) {
            if (loadedAsset != null) try { loader.destroyAsset(loadedAsset); } catch (Throwable ignored) {}
            try { resources.destroy(); } catch (Throwable ignored) {}
            try { loader.destroy(); } catch (Throwable ignored) {}
            try { materials.destroyMaterials(); } catch (Throwable ignored) {}
            try { materials.destroy(); } catch (Throwable ignored) {}
            throw failure;
        }

        try {
            sourceInstances = mapNodes(animationAsset, sourceNodes);
            targetInstances = mapNodes(targetAsset, targetNodes);
            sourceRestLocals = new float[sourceInstances.length][];
            for (int i = 0; i < sourceInstances.length; i++) if (sourceInstances[i] != 0) sourceRestLocals[i] = tm.getTransform(sourceInstances[i], new float[16]);
            JSONArray sourceBoneNames = sourceHumanBones.names();
            if (sourceBoneNames != null) for (int boneIndex = 0; boneIndex < sourceBoneNames.length(); boneIndex++) {
                String bone = sourceBoneNames.optString(boneIndex, "");
                JSONObject entry = sourceHumanBones.optJSONObject(bone);
                int sourceNode = entry == null ? -1 : entry.optInt("node", -1);
                Integer targetNode = targetBones.get(bone);
                if (sourceNode < 0 || sourceNode >= sourceInstances.length || targetNode == null ||
                        targetNode < 0 || targetNode >= targetInstances.length ||
                        sourceInstances[sourceNode] == 0 || targetInstances[targetNode] == 0) continue;
                sourceBones.put(bone, sourceNode);
                sourceRestWorld.put(bone, quatFromMatrix(tm.getWorldTransform(sourceInstances[sourceNode], new float[16])));
                targetRestWorld.put(bone, quatFromMatrix(tm.getWorldTransform(targetInstances[targetNode], new float[16])));
                targetRestLocal.put(bone, tm.getTransform(targetInstances[targetNode], new float[16]));
            }
            if (sourceBones.isEmpty()) throw new IllegalArgumentException("VRMA 与当前 VRM 没有可匹配的 Humanoid 骨骼");
            orderedHumanoidBones.addAll(sourceBones.keySet());
            // Retarget parents before children. HashMap iteration order is undefined,
            // and reading a child parent matrix before updating its animated ancestor
            // produces incorrect local rotations and visible skeleton twisting.
            orderedHumanoidBones.sort((a, b) ->
                    Integer.compare(nodeDepth(targetBones.get(a)), nodeDepth(targetBones.get(b))));
            translationScale = calculateHeightScale();
        } catch (Exception failure) {
            try { loader.destroyAsset(animationAsset); } catch (Throwable ignored) {}
            try { resources.destroy(); } catch (Throwable ignored) {}
            try { loader.destroy(); } catch (Throwable ignored) {}
            try { materials.destroyMaterials(); } catch (Throwable ignored) {}
            try { materials.destroy(); } catch (Throwable ignored) {}
            throw failure;
        }
    }

    float getDuration() { return duration; }
    int getMappedBoneCount() { return sourceBones.size(); }
    String getAnimationName() { return animator.getAnimationName(0); }

    void update(float elapsedSeconds, boolean loop) {
        if (destroyed) return;
        float time = loop ? elapsedSeconds % duration : Math.min(duration, Math.max(0f, elapsedSeconds));
        animator.applyAnimation(0, Math.max(0f, time));
        animator.updateBoneMatrices();

        // Restore all mapped target bones before retargeting this sample. This avoids
        // accumulating last-frame transforms when a channel is absent in a later sample.
        for (Map.Entry<String, Integer> entry : targetBones.entrySet()) {
            int node = entry.getValue();
            if (node >= 0 && node < targetInstances.length && targetInstances[node] != 0) {
                float[] rest = targetRestLocal.get(entry.getKey());
                if (rest != null) tm.setTransform(targetInstances[node], rest);
            }
        }

        for (String bone : orderedHumanoidBones) {
            int sourceNode = sourceBones.get(bone);
            Integer targetNodeValue = targetBones.get(bone);
            if (targetNodeValue == null) continue;
            int targetNode = targetNodeValue;
            int sourceInstance = sourceInstances[sourceNode];
            int targetInstance = targetInstances[targetNode];
            if (sourceInstance == 0 || targetInstance == 0) continue;

            float[] sourceAnimatedWorld = quatFromMatrix(tm.getWorldTransform(sourceInstance, new float[16]));
            float[] sourceRest = sourceRestWorld.get(bone);
            float[] targetRest = targetRestWorld.get(bone);
            float[] delta = multiplyQ(inverseQ(sourceRest), sourceAnimatedWorld);
            float[] desiredWorld = multiplyQ(targetRest, delta);

            int parent = tm.getParent(targetInstance);
            float[] parentWorld = parent != 0 ? tm.getWorldTransform(parent, new float[16]) : identity();
            float[] desiredLocal = multiplyQ(inverseQ(quatFromMatrix(parentWorld)), desiredWorld);
            float[] local = tm.getTransform(targetInstance, new float[16]);
            tm.setTransform(targetInstance, compose(local, desiredLocal));

            if ("hips".equals(bone)) {
                float[] sourceLocal = tm.getTransform(sourceInstance, new float[16]);
                float[] sourceRestLocal = sourceRestLocal(sourceNode);
                float[] targetBase = targetRestLocal.get("hips");
                if (sourceRestLocal != null && targetBase != null) {
                    // Preserve the retargeted hips rotation/scale. Replacing the
                    // whole matrix with targetBase here silently discarded the
                    // animated hips rotation after it had just been applied.
                    float[] moved = tm.getTransform(targetInstance, new float[16]);
                    for (int k = 0; k < 3; k++) {
                        moved[12 + k] = targetBase[12 + k] +
                                (sourceLocal[12 + k] - sourceRestLocal[12 + k]) * translationScale;
                    }
                    tm.setTransform(targetInstance, moved);
                }
            }
        }
    }

    private float[] sourceRestLocal(int node) {
        // VRMA nodes are authored in the T-pose; this immutable local transform is
        // captured from the source asset before the first animation sample.
        if (node < 0 || node >= sourceInstances.length || sourceInstances[node] == 0) return null;
        return sourceRestLocals[node];
    }

    private float[][] sourceRestLocals;

    private int nodeDepth(int node) {
        int depth = 0;
        int current = node;
        boolean[] seen = new boolean[targetNodes.length()];
        while (current >= 0 && current < targetNodes.length() && !seen[current]) {
            seen[current] = true;
            int parent = -1;
            for (int i = 0; i < targetNodes.length() && parent < 0; i++) {
                JSONObject candidate = targetNodes.optJSONObject(i);
                JSONArray children = candidate == null ? null : candidate.optJSONArray("children");
                if (children == null) continue;
                for (int j = 0; j < children.length(); j++) {
                    if (children.optInt(j, -1) == current) { parent = i; break; }
                }
            }
            if (parent < 0) break;
            depth++;
            current = parent;
        }
        return depth;
    }

    private float calculateHeightScale() {
        float sourceHeight = boneHeight(sourceBones, sourceInstances, sourceRestWorld, "hips", "head");
        float targetHeight = boneHeight(targetBones, targetInstances, targetRestWorld, "hips", "head");
        return sourceHeight > EPS && targetHeight > EPS ? Math.max(0.1f, Math.min(10f, targetHeight / sourceHeight)) : 1f;
    }

    private float boneHeight(Map<String, Integer> bones, int[] instances, Map<String, float[]> unused, String low, String high) {
        Integer a = bones.get(low), b = bones.get(high);
        if (a == null || b == null || instances[a] == 0 || instances[b] == 0) return 0f;
        float[] pa = tm.getWorldTransform(instances[a], new float[16]);
        float[] pb = tm.getWorldTransform(instances[b], new float[16]);
        return Math.abs(pb[13] - pa[13]);
    }

    private void parseTargetBones(JSONObject extensions) {
        if (extensions == null) return;
        JSONObject vrm1 = extensions.optJSONObject("VRMC_vrm");
        if (vrm1 != null) {
            JSONObject humanoid = vrm1.optJSONObject("humanoid");
            JSONObject bones = humanoid == null ? null : humanoid.optJSONObject("humanBones");
            if (bones != null) {
                JSONArray names = bones.names();
                if (names != null) for (int i = 0; i < names.length(); i++) {
                    String name = names.optString(i, "");
                    JSONObject value = bones.optJSONObject(name);
                    if (value != null) targetBones.put(name, value.optInt("node", -1));
                }
            }
            return;
        }
        JSONObject vrm0 = extensions.optJSONObject("VRM");
        JSONObject humanoid = vrm0 == null ? null : vrm0.optJSONObject("humanoid");
        JSONArray bones = humanoid == null ? null : humanoid.optJSONArray("humanBones");
        if (bones != null) for (int i = 0; i < bones.length(); i++) {
            JSONObject value = bones.optJSONObject(i);
            if (value != null) {
                String name = value.optString("bone", "");
                if (!name.isEmpty()) targetBones.put(name, value.optInt("node", -1));
            }
        }
    }

    private int[] mapNodes(FilamentAsset asset, JSONArray gltfNodes) {
        int[] result = new int[gltfNodes.length()];
        int[] all = asset.getEntities();
        Map<String, Integer> used = new HashMap<>();
        for (int i = 0; i < result.length; i++) {
            result[i] = 0;
            JSONObject node = gltfNodes.optJSONObject(i);
            String name = node == null ? "" : node.optString("name", "");
            // FilamentAsset stores one entity per glTF node. Prefer the indexed
            // entity when its preserved node name confirms the mapping.
            if (i < all.length && tm.hasComponent(all[i])) {
                String indexedName = asset.getName(all[i]);
                if (name.isEmpty() || name.equals(indexedName)) {
                    result[i] = tm.getInstance(all[i]);
                    continue;
                }
            }
            if (!name.isEmpty()) {
                int[] matches = asset.getEntitiesByName(name);
                int offset = used.containsKey(name) ? used.get(name) : 0;
                while (offset < matches.length && !tm.hasComponent(matches[offset])) offset++;
                if (offset < matches.length) {
                    result[i] = tm.getInstance(matches[offset]);
                    used.put(name, offset + 1);
                }
            }
            if (result[i] == 0 && i < all.length && tm.hasComponent(all[i])) result[i] = tm.getInstance(all[i]);
        }
        return result;
    }

    void destroy() {
        if (destroyed) return;
        destroyed = true;
        try { loader.destroyAsset(animationAsset); } catch (Throwable ignored) {}
        try { resources.destroy(); } catch (Throwable ignored) {}
        try { loader.destroy(); } catch (Throwable ignored) {}
        try { materials.destroyMaterials(); } catch (Throwable ignored) {}
        try { materials.destroy(); } catch (Throwable ignored) {}
    }

    private static String readJsonChunk(byte[] bytes) {
        ByteBuffer b = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
        if (bytes.length < 20 || b.getInt(0) != 0x46546c67 || b.getInt(4) != 2) throw new IllegalArgumentException("无效 GLB");
        int declared = b.getInt(8), offset = 12;
        while (offset + 8 <= Math.min(declared, bytes.length)) {
            int length = b.getInt(offset), type = b.getInt(offset + 4);
            offset += 8;
            if (length < 0 || offset + length > bytes.length) throw new IllegalArgumentException("GLB chunk 长度错误");
            if (type == 0x4e4f534a) return new String(bytes, offset, length, StandardCharsets.UTF_8).trim();
            offset += length;
        }
        throw new IllegalArgumentException("GLB 中没有 JSON chunk");
    }

    private static float[] identity() { return new float[]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; }
    private static float[] compose(float[] original, float[] q) {
        float[] m = identity(); float x=q[0],y=q[1],z=q[2],w=q[3];
        float[] r={1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,0,0,0,1};
        for(int c=0;c<3;c++){float s=(float)Math.sqrt(original[c*4]*original[c*4]+original[c*4+1]*original[c*4+1]+original[c*4+2]*original[c*4+2]);for(int a=0;a<3;a++)m[c*4+a]=r[c*4+a]*s;}
        m[12]=original[12];m[13]=original[13];m[14]=original[14];return m;
    }
    private static float[] quatFromMatrix(float[] m) {
        float sx=(float)Math.sqrt(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]),sy=(float)Math.sqrt(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]),sz=(float)Math.sqrt(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);
        float a=m[0]/Math.max(sx,EPS),b=m[4]/Math.max(sy,EPS),c=m[8]/Math.max(sz,EPS),d=m[1]/Math.max(sx,EPS),e=m[5]/Math.max(sy,EPS),f=m[9]/Math.max(sz,EPS),g=m[2]/Math.max(sx,EPS),h=m[6]/Math.max(sy,EPS),i=m[10]/Math.max(sz,EPS);
        float t=a+e+i,x,y,z,w;
        if(t>0){float s=(float)Math.sqrt(t+1)*2;w=.25f*s;x=(h-f)/s;y=(c-g)/s;z=(d-b)/s;}
        else if(a>e&&a>i){float s=(float)Math.sqrt(1+a-e-i)*2;w=(h-f)/s;x=.25f*s;y=(b+d)/s;z=(c+g)/s;}
        else if(e>i){float s=(float)Math.sqrt(1+e-a-i)*2;w=(c-g)/s;x=(b+d)/s;y=.25f*s;z=(f+h)/s;}
        else{float s=(float)Math.sqrt(1+i-a-e)*2;w=(d-b)/s;x=(c+g)/s;y=(f+h)/s;z=.25f*s;}
        return normalizeQ(new float[]{x,y,z,w});
    }
    private static float[] inverseQ(float[] q){return new float[]{-q[0],-q[1],-q[2],q[3]};}
    private static float[] multiplyQ(float[] a,float[] b){return normalizeQ(new float[]{a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]});}
    private static float[] normalizeQ(float[] q){float n=(float)Math.sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);if(n<EPS)return new float[]{0,0,0,1};for(int i=0;i<4;i++)q[i]/=n;return q;}
}
