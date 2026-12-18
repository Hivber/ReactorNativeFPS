package com.terracore.reactor;

import com.google.android.filament.Engine;
import com.google.android.filament.TransformManager;
import com.google.android.filament.gltfio.FilamentAsset;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.HashSet;
import java.util.Set;

/**
 * VRM 0.x / 1.0 secondary-motion runtime for the isolated Filament preview.
 * Animation is evaluated first; this runtime then adds spring motion to the
 * animated pose. The immutable rest pose is never recaptured from simulated
 * transforms, preventing frame-to-frame pose drift.
 */
final class VRMSpringBoneRuntime {
    private static final float EPS = 1.0e-6f;
    private static final float FIXED_STEP = 1.0f / 60.0f;

    private static final class Joint {
        int node;
        boolean virtualTail;
        final float[] virtualTailOffset = new float[3];
        float stiffness = 1.0f, gravityPower, drag = 0.4f, hitRadius;
        float gx, gy = -1.0f, gz;
        final float[] current = new float[3], previous = new float[3];
        final float[] lastOrigin = new float[3], lastWorldRotation = {0, 0, 0, 1};
        boolean initialized;
    }
    private static final class Collider {
        int node;
        boolean capsule;
        float radius;
        final float[] offset = new float[3], tail = new float[3];
    }
    private static final class Chain {
        final List<Joint> joints = new ArrayList<>();
        final List<Integer> colliderGroups = new ArrayList<>();
    }
    private static final class ColliderGroup {
        final List<Integer> colliders = new ArrayList<>();
    }

    private final TransformManager tm;
    private final int[] instances;
    private final JSONArray nodes;
    private final List<Chain> chains = new ArrayList<>();
    private final List<Collider> colliders = new ArrayList<>();
    private final List<ColliderGroup> colliderGroups = new ArrayList<>();
    private final float[][] restPose;
    private boolean enabled = true;
    private int jointCount;

    VRMSpringBoneRuntime(Engine engine, FilamentAsset asset, byte[] glb) throws Exception {
        tm = engine.getTransformManager();
        JSONObject root = new JSONObject(readJsonChunk(glb));
        nodes = root.optJSONArray("nodes");
        if (nodes == null) throw new IllegalArgumentException("GLB 缺少 nodes");
        instances = mapNodes(asset, nodes);
        restPose = new float[nodes.length()][];
        for (int i = 0; i < restPose.length; i++) {
            if (validNode(i)) restPose[i] = tm.getTransform(instances[i], new float[16]);
        }
        JSONObject extensions = root.optJSONObject("extensions");
        if (extensions == null) return;
        JSONObject springV1 = extensions.optJSONObject("VRMC_springBone");
        if (springV1 != null) parseV1(springV1);
        else {
            JSONObject vrmV0 = extensions.optJSONObject("VRM");
            if (vrmV0 != null) parseV0(vrmV0);
        }
    }

    int getJointCount() { return jointCount; }
    int getChainCount() { return chains.size(); }
    boolean isEnabled() { return enabled; }

    void setEnabled(boolean value) {
        enabled = value;
        reset();
        if (!value) restorePose();
    }

    /** Restore only simulated nodes to the immutable imported pose, before animation sampling. */
    void restorePose() {
        for (Chain chain : chains) {
            for (int i = 0; i + 1 < chain.joints.size(); i++) {
                int node = chain.joints.get(i).node;
                if (validNode(node) && restPose[node] != null) {
                    tm.setTransform(instances[node], restPose[node]);
                }
            }
        }
    }

    void reset() {
        for (Chain chain : chains) for (Joint joint : chain.joints) joint.initialized = false;
    }

    private static String readJsonChunk(byte[] bytes) {
        ByteBuffer b = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
        if (bytes.length < 20 || b.getInt(0) != 0x46546c67 || b.getInt(4) != 2) {
            throw new IllegalArgumentException("无效 GLB");
        }
        int declared = b.getInt(8), off = 12;
        while (off + 8 <= Math.min(declared, bytes.length)) {
            int len = b.getInt(off), type = b.getInt(off + 4);
            off += 8;
            if (len < 0 || off + len > bytes.length) throw new IllegalArgumentException("GLB chunk 长度错误");
            if (type == 0x4e4f534a) return new String(bytes, off, len, StandardCharsets.UTF_8).trim();
            off += len;
        }
        throw new IllegalArgumentException("GLB 中没有 JSON chunk");
    }

    private void appendVirtualTail(Chain chain) {
        if (chain.joints.isEmpty()) return;
        int terminalNode = chain.joints.get(chain.joints.size() - 1).node;
        if (!validNode(terminalNode)) return;

        Joint virtualTail = new Joint();
        virtualTail.node = terminalNode;
        virtualTail.virtualTail = true;
        float[] terminalWorld = tm.getWorldTransform(instances[terminalNode], new float[16]);
        float[] terminalPosition = {terminalWorld[12], terminalWorld[13], terminalWorld[14]};
        float[] directionWorld = new float[3];
        if (chain.joints.size() >= 2) {
            int previousNode = chain.joints.get(chain.joints.size() - 2).node;
            float[] previousWorld = tm.getWorldTransform(instances[previousNode], new float[16]);
            directionWorld = normalize(new float[]{
                    terminalPosition[0] - previousWorld[12],
                    terminalPosition[1] - previousWorld[13],
                    terminalPosition[2] - previousWorld[14]});
        }
        if (length(directionWorld) < EPS) {
            directionWorld = normalize(new float[]{terminalWorld[4], terminalWorld[5], terminalWorld[6]});
            if (length(directionWorld) < EPS) directionWorld = new float[]{0f, 1f, 0f};
        }
        float[] inverseTerminal = inverseMatrix(terminalWorld);
        float[] virtualEndLocal = transformPoint(inverseTerminal, new float[]{
                terminalPosition[0] + directionWorld[0] * 0.07f,
                terminalPosition[1] + directionWorld[1] * 0.07f,
                terminalPosition[2] + directionWorld[2] * 0.07f});
        System.arraycopy(virtualEndLocal, 0, virtualTail.virtualTailOffset, 0, 3);
        chain.joints.add(virtualTail);
    }

    private void parseV1(JSONObject ext) {
        JSONArray rawColliders = ext.optJSONArray("colliders");
        if (rawColliders != null) {
            for (int i = 0; i < rawColliders.length(); i++) {
                JSONObject raw = rawColliders.optJSONObject(i);
                Collider c = new Collider();
                if (raw != null) {
                    JSONObject shape = raw.optJSONObject("shape");
                    JSONObject sphere = shape == null ? null : shape.optJSONObject("sphere");
                    JSONObject capsule = shape == null ? null : shape.optJSONObject("capsule");
                    JSONObject data = sphere != null ? sphere : capsule;
                    if (data != null) {
                        c.node = raw.optInt("node", -1);
                        c.capsule = capsule != null;
                        c.radius = (float) data.optDouble("radius", 0.0);
                        readVec3(data.optJSONArray("offset"), c.offset);
                        readVec3(data.optJSONArray("tail"), c.tail);
                    }
                }
                // Keep one slot per source collider so colliderGroups retain their glTF indices.
                colliders.add(c);
            }
        }
        JSONArray rawGroups = ext.optJSONArray("colliderGroups");
        if (rawGroups != null) {
            for (int i = 0; i < rawGroups.length(); i++) {
                JSONObject raw = rawGroups.optJSONObject(i);
                ColliderGroup group = new ColliderGroup();
                JSONArray refs = raw == null ? null : raw.optJSONArray("colliders");
                if (refs != null) for (int k = 0; k < refs.length(); k++) {
                    int index = refs.optInt(k, -1);
                    if (index >= 0 && index < colliders.size()) group.colliders.add(index);
                }
                colliderGroups.add(group);
            }
        }
        JSONArray springs = ext.optJSONArray("springs");
        if (springs == null) return;
        for (int i = 0; i < springs.length(); i++) {
            JSONObject raw = springs.optJSONObject(i);
            if (raw == null) continue;
            Chain chain = new Chain();
            JSONArray joints = raw.optJSONArray("joints");
            if (joints != null) for (int k = 0; k < joints.length(); k++) {
                JSONObject value = joints.optJSONObject(k);
                if (value == null) continue;
                Joint j = new Joint();
                j.node = value.optInt("node", -1);
                j.stiffness = Math.max(0f, (float) value.optDouble("stiffness", 1.0));
                j.gravityPower = Math.max(0f, (float) value.optDouble("gravityPower", 0.0));
                j.drag = clamp((float) value.optDouble("dragForce", 0.4), 0f, 1f);
                j.hitRadius = Math.max(0f, (float) value.optDouble("hitRadius", 0.0));
                JSONArray gravity = value.optJSONArray("gravityDir");
                if (gravity != null && gravity.length() >= 3) {
                    j.gx = (float) gravity.optDouble(0, 0);
                    j.gy = (float) gravity.optDouble(1, -1);
                    j.gz = (float) gravity.optDouble(2, 0);
                }
                if (validNode(j.node)) { chain.joints.add(j); jointCount++; }
            }
            JSONArray groups = raw.optJSONArray("colliderGroups");
            if (groups != null) for (int k = 0; k < groups.length(); k++) {
                int index = groups.optInt(k, -1);
                if (index >= 0 && index < colliderGroups.size()) chain.colliderGroups.add(index);
            }
            if (!chain.joints.isEmpty()) {
                appendVirtualTail(chain);
                chains.add(chain);
            }
        }
    }

    private void parseV0(JSONObject ext) {
        JSONObject secondary = ext.optJSONObject("secondaryAnimation");
        if (secondary == null) return;
        JSONArray rawGroups = secondary.optJSONArray("colliderGroups");
        if (rawGroups != null) {
            for (int i = 0; i < rawGroups.length(); i++) {
                JSONObject raw = rawGroups.optJSONObject(i);
                int node = raw == null ? -1 : raw.optInt("node", -1);
                ColliderGroup group = new ColliderGroup();
                JSONArray entries = raw == null ? null : raw.optJSONArray("colliders");
                if (entries != null) for (int k = 0; k < entries.length(); k++) {
                    JSONObject entry = entries.optJSONObject(k);
                    if (entry == null) continue;
                    Collider c = new Collider();
                    c.node = node;
                    c.radius = Math.max(0f, (float) entry.optDouble("radius", 0));
                    readVec3(entry.optJSONArray("offset"), c.offset);
                    if (validNode(node) && c.radius > 0) {
                        group.colliders.add(colliders.size());
                        colliders.add(c);
                    }
                }
                // Keep empty groups: VRM 0.x boneGroups reference their original indices.
                colliderGroups.add(group);
            }
        }
        JSONArray groups = secondary.optJSONArray("boneGroups");
        if (groups == null) return;
        for (int i = 0; i < groups.length(); i++) {
            JSONObject raw = groups.optJSONObject(i);
            if (raw == null) continue;
            float stiffness = Math.max(0f, (float) raw.optDouble("stiffiness", 1.0));
            float gravityPower = Math.max(0f, (float) raw.optDouble("gravityPower", 0.0));
            float drag = clamp((float) raw.optDouble("dragForce", 0.4), 0f, 1f);
            float hitRadius = Math.max(0f, (float) raw.optDouble("hitRadius", 0.02));
            float gx = (float) raw.optDouble("gravityDirX", 0.0);
            float gy = (float) raw.optDouble("gravityDirY", -1.0);
            float gz = (float) raw.optDouble("gravityDirZ", 0.0);
            JSONArray gravity = raw.optJSONArray("gravityDir");
            if (gravity != null && gravity.length() >= 3) {
                gx = (float) gravity.optDouble(0, gx);
                gy = (float) gravity.optDouble(1, gy);
                gz = (float) gravity.optDouble(2, gz);
            }
            List<Integer> colliderRefs = new ArrayList<>();
            JSONArray refs = raw.optJSONArray("colliderGroups");
            if (refs != null) for (int k = 0; k < refs.length(); k++) {
                int index = refs.optInt(k, -1);
                if (index >= 0 && index < colliderGroups.size()) colliderRefs.add(index);
            }
            JSONArray roots = raw.optJSONArray("bones");
            if (roots == null) continue;
            for (int k = 0; k < roots.length(); k++) {
                int root = roots.optInt(k, -1);
                if (!validNode(root)) continue;
                List<List<Integer>> paths = new ArrayList<>();
                appendLegacySpringPaths(root, new ArrayList<>(), new HashSet<>(), paths);
                for (List<Integer> path : paths) {
                    if (path.isEmpty()) continue;
                    Chain chain = new Chain();
                    chain.colliderGroups.addAll(colliderRefs);
                    for (int node : path) {
                        Joint joint = new Joint();
                        joint.node = node;
                        joint.stiffness = stiffness;
                        joint.gravityPower = gravityPower;
                        joint.drag = drag;
                        joint.hitRadius = hitRadius;
                        joint.gx = gx;
                        joint.gy = gy;
                        joint.gz = gz;
                        chain.joints.add(joint);
                    }
                    // VRM 0.x has no explicit terminal tail node. Append the
                    // reference 7 cm virtual tail so the final real bone also sways.
                    Joint virtualTail = new Joint();
                    virtualTail.node = path.get(path.size() - 1);
                    virtualTail.virtualTail = true;
                    float[] terminalWorld = tm.getWorldTransform(instances[virtualTail.node], new float[16]);
                    float[] terminalPosition = {terminalWorld[12], terminalWorld[13], terminalWorld[14]};
                    float[] directionWorld = new float[3];
                    if (path.size() >= 2) {
                        int previousNode = path.get(path.size() - 2);
                        float[] previousWorld = tm.getWorldTransform(instances[previousNode], new float[16]);
                        directionWorld = normalize(new float[]{
                                terminalPosition[0] - previousWorld[12],
                                terminalPosition[1] - previousWorld[13],
                                terminalPosition[2] - previousWorld[14]});
                    }
                    if (length(directionWorld) < EPS) {
                        directionWorld = normalize(new float[]{terminalWorld[4], terminalWorld[5], terminalWorld[6]});
                        if (length(directionWorld) < EPS) directionWorld = new float[]{0f, 1f, 0f};
                    }
                    float[] inverseTerminal = inverseMatrix(terminalWorld);
                    float[] virtualEndLocal = transformPoint(inverseTerminal, new float[]{
                            terminalPosition[0] + directionWorld[0] * 0.07f,
                            terminalPosition[1] + directionWorld[1] * 0.07f,
                            terminalPosition[2] + directionWorld[2] * 0.07f});
                    System.arraycopy(virtualEndLocal, 0, virtualTail.virtualTailOffset, 0, 3);
                    chain.joints.add(virtualTail);
                    jointCount += path.size();
                    chains.add(chain);
                }
            }
        }
    }

    /** VRM 0.x lists spring roots; the actual chains are their descendant bone paths. */
    private void appendLegacySpringPaths(int node, List<Integer> path, Set<Integer> stack,
                                         List<List<Integer>> output) {
        if (!validNode(node) || !stack.add(node)) return;
        path.add(node);
        JSONObject value = nodes.optJSONObject(node);
        JSONArray children = value == null ? null : value.optJSONArray("children");
        boolean extended = false;
        if (children != null) for (int i = 0; i < children.length(); i++) {
            int child = children.optInt(i, -1);
            if (!validNode(child)) continue;
            extended = true;
            appendLegacySpringPaths(child, path, stack, output);
        }
        if (!extended && !path.isEmpty()) output.add(new ArrayList<>(path));
        path.remove(path.size() - 1);
        stack.remove(node);
    }

    void update(float frameDt) {
        if (!enabled || chains.isEmpty()) return;
        float dt = clamp(frameDt, 0f, 0.1f);
        if (dt <= 0f) return;
        int steps = Math.max(1, Math.min(6, (int) Math.ceil(dt / FIXED_STEP)));
        float subDt = dt / steps;

        for (Chain chain : chains) {
            // The last entry is the tail node; it has no SpringBone parameters.
            for (int ji = 0; ji + 1 < chain.joints.size(); ji++) {
                Joint joint = chain.joints.get(ji);
                Joint tailJoint = chain.joints.get(ji + 1);
                int tailNode = tailJoint.node;
                if (!validNode(joint.node) || (!tailJoint.virtualTail && !validNode(tailNode))) continue;

                float[] jointWorld = tm.getWorldTransform(instances[joint.node], new float[16]);
                float[] tailWorld = tailJoint.virtualTail
                        ? virtualTailWorld(jointWorld, tailJoint.virtualTailOffset)
                        : tm.getWorldTransform(instances[tailNode], new float[16]);
                float[] origin = {jointWorld[12], jointWorld[13], jointWorld[14]};
                float[] restVector = {tailWorld[12] - origin[0], tailWorld[13] - origin[1], tailWorld[14] - origin[2]};
                float boneLength = length(restVector);
                if (boneLength < EPS) continue;
                restVector = normalize(restVector);

                float[] jointWorldQ = quatFromMatrix(jointWorld);
                if (!joint.initialized) {
                    System.arraycopy(tailWorld, 12, joint.current, 0, 3);
                    System.arraycopy(tailWorld, 12, joint.previous, 0, 3);
                    System.arraycopy(origin, 0, joint.lastOrigin, 0, 3);
                    System.arraycopy(jointWorldQ, 0, joint.lastWorldRotation, 0, 4);
                    joint.initialized = true;
                } else {
                    // Rebase the Verlet state by the animated joint's translation and rotation.
                    float[] deltaQ = multiplyQ(jointWorldQ, inverseQ(joint.lastWorldRotation));
                    float[] currentOffset = rotate(deltaQ, subtract(joint.current, joint.lastOrigin));
                    float[] previousOffset = rotate(deltaQ, subtract(joint.previous, joint.lastOrigin));
                    for (int k = 0; k < 3; k++) {
                        joint.current[k] = origin[k] + currentOffset[k];
                        joint.previous[k] = origin[k] + previousOffset[k];
                    }
                    System.arraycopy(origin, 0, joint.lastOrigin, 0, 3);
                    System.arraycopy(jointWorldQ, 0, joint.lastWorldRotation, 0, 4);
                }

                for (int step = 0; step < steps; step++) {
                    float[] next = new float[3];
                    float drag = clamp(joint.drag, 0f, 1f);
                    float[] gravity = {joint.gx, joint.gy, joint.gz};
                    gravity = normalize(gravity);
                    // VRMC_springBone reference integration: stiffness and gravity
                    // are velocity-like offsets scaled once by deltaTime.
                    // Exponential damping makes the per-frame drag stable at variable FPS.
                    float damping = (float) Math.pow(1f - drag, subDt * 60f);
                    for (int k = 0; k < 3; k++) {
                        float inertia = (joint.current[k] - joint.previous[k]) * damping;
                        float stiffness = restVector[k] * joint.stiffness * subDt;
                        float external = gravity[k] * joint.gravityPower * subDt;
                        next[k] = joint.current[k] + inertia + stiffness + external;
                    }
                    constrainLength(next, origin, boneLength);
                    resolveCollisions(chain, joint, next, origin, boneLength);
                    System.arraycopy(joint.current, 0, joint.previous, 0, 3);
                    System.arraycopy(next, 0, joint.current, 0, 3);
                }
                applyJointRotation(joint.node, jointWorld, tailWorld, origin, joint.current);
            }
        }
    }

    private void resolveCollisions(Chain chain, Joint joint, float[] tail, float[] origin, float boneLength) {
        for (int pass = 0; pass < 3; pass++) {
        for (int groupIndex : chain.colliderGroups) {
            if (groupIndex < 0 || groupIndex >= colliderGroups.size()) continue;
            for (int colliderIndex : colliderGroups.get(groupIndex).colliders) {
                if (colliderIndex < 0 || colliderIndex >= colliders.size()) continue;
                Collider collider = colliders.get(colliderIndex);
                if (!validNode(collider.node) || collider.radius <= 0f) continue;
                float[] world = tm.getWorldTransform(instances[collider.node], new float[16]);
                float[] center = transformPoint(world, collider.offset);
                float[] closest = center;
                if (collider.capsule) {
                    float[] end = transformPoint(world, collider.tail);
                    float[] axis = subtract(end, center);
                    float denom = dot(axis, axis);
                    float t = denom > EPS ? clamp(dot(subtract(tail, center), axis) / denom, 0f, 1f) : 0f;
                    closest = new float[]{center[0] + axis[0] * t, center[1] + axis[1] * t, center[2] + axis[2] * t};
                }
                float[] delta = subtract(tail, closest);
                float distance = length(delta);
                float colliderScale = Math.max(length(new float[]{world[0], world[1], world[2]}),
                        Math.max(length(new float[]{world[4], world[5], world[6]}), length(new float[]{world[8], world[9], world[10]})));
                float[] jointWorld = tm.getWorldTransform(instances[joint.node], new float[16]);
                float jointScale = Math.max(length(new float[]{jointWorld[0], jointWorld[1], jointWorld[2]}),
                        Math.max(length(new float[]{jointWorld[4], jointWorld[5], jointWorld[6]}), length(new float[]{jointWorld[8], jointWorld[9], jointWorld[10]})));
                float minimum = collider.radius * colliderScale + joint.hitRadius * jointScale;
                if (distance < minimum) {
                    float[] direction;
                    if (distance < EPS) {
                        // A coincident tail/center has no usable separation vector.
                        // Prefer the bone's radial direction instead of an arbitrary
                        // world-up impulse that can visibly snap hair sideways.
                        direction = normalize(subtract(tail, origin));
                        if (length(direction) < EPS) direction = new float[]{0f, 0f, 1f};
                    } else {
                        direction = new float[]{delta[0] / distance, delta[1] / distance, delta[2] / distance};
                    }
                    float penetration = minimum - distance;
                    for (int k = 0; k < 3; k++) tail[k] += direction[k] * penetration;
                    constrainLength(tail, origin, boneLength);
                }
            }
        }
        }
    }

    private static float[] virtualTailWorld(float[] jointWorld, float[] localOffset) {
        float[] point = transformPoint(jointWorld, localOffset);
        float[] result = identity();
        result[12] = point[0];
        result[13] = point[1];
        result[14] = point[2];
        return result;
    }

    private void applyJointRotation(int node, float[] jointWorld, float[] tailWorld,
                                    float[] origin, float[] targetPosition) {
        int parentInstance = tm.getParent(instances[node]);
        float[] parentWorld = parentInstance != 0 ? tm.getWorldTransform(parentInstance, new float[16]) : identity();
        float[] parentQ = quatFromMatrix(parentWorld);
        float[] desiredWorld = normalize(subtract(targetPosition, origin));
        float[] desiredParent = rotate(inverseQ(parentQ), desiredWorld);

        float[] inverseJoint = inverseMatrix(jointWorld);
        float[] tailLocal = transformPoint(inverseJoint,
                new float[]{tailWorld[12], tailWorld[13], tailWorld[14]});
        float[] local = tm.getTransform(instances[node], new float[16]);
        float[] baseQ = quatFromMatrix(local);
        float[] baseDirection = normalize(rotate(baseQ, tailLocal));
        float[] delta = fromTo(baseDirection, desiredParent);
        float[] updatedQ = multiplyQ(delta, baseQ);
        tm.setTransform(instances[node], compose(local, updatedQ));
    }


    private int[] mapNodes(FilamentAsset asset, JSONArray gltfNodes) {
        int[] result = new int[gltfNodes.length()];
        int[] all = asset.getEntities();
        java.util.Map<String, Integer> used = new java.util.HashMap<>();
        for (int i = 0; i < result.length; i++) {
            result[i] = 0;
            JSONObject node = gltfNodes.optJSONObject(i);
            String name = node == null ? "" : node.optString("name", "");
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

    private boolean validNode(int node) {
        return node >= 0 && node < nodes.length() && node < instances.length && instances[node] != 0;
    }

    private static void readVec3(JSONArray src, float[] dst) {
        if (src != null && src.length() >= 3) for (int i = 0; i < 3; i++) dst[i] = (float) src.optDouble(i, dst[i]);
    }
    private static float[] identity() {
        return new float[]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    }
    private static float[] transformPoint(float[] m, float[] p) {
        return new float[]{m[0]*p[0]+m[4]*p[1]+m[8]*p[2]+m[12],
                m[1]*p[0]+m[5]*p[1]+m[9]*p[2]+m[13],
                m[2]*p[0]+m[6]*p[1]+m[10]*p[2]+m[14]};
    }
    private static float[] inverseMatrix(float[] m) {
        float[] inv = new float[16];
        inv[0] = m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
        inv[4] = -m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
        inv[8] = m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
        inv[12] = -m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
        inv[1] = -m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
        inv[5] = m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
        inv[9] = -m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
        inv[13] = m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
        inv[2] = m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
        inv[6] = -m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
        inv[10] = m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
        inv[14] = -m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
        inv[3] = -m[1]*m[6]*m[10]+m[1]*m[7]*m[9]+m[5]*m[2]*m[10]-m[5]*m[3]*m[9]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
        inv[7] = m[0]*m[6]*m[10]-m[0]*m[7]*m[9]-m[4]*m[2]*m[10]+m[4]*m[3]*m[9]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
        inv[11] = -m[0]*m[5]*m[10]+m[0]*m[6]*m[9]+m[4]*m[1]*m[10]-m[4]*m[2]*m[9]-m[8]*m[1]*m[6]+m[8]*m[2]*m[5];
        inv[15] = m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
        float det = m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12];
        if (Math.abs(det) < 1.0e-8f) return identity();
        for (int i=0;i<16;i++) inv[i] /= det;
        return inv;
    }
    private static float[] compose(float[] original, float[] q) {
        float[] m = identity();
        float x=q[0], y=q[1], z=q[2], w=q[3];
        float[] r={1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,
                2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,
                2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,0,0,0,1};
        for(int c=0;c<3;c++){
            float scale=(float)Math.sqrt(original[c*4]*original[c*4]+original[c*4+1]*original[c*4+1]+original[c*4+2]*original[c*4+2]);
            for(int a=0;a<3;a++) m[c*4+a]=r[c*4+a]*scale;
        }
        m[12]=original[12]; m[13]=original[13]; m[14]=original[14];
        return m;
    }
    private static float[] quatFromMatrix(float[] m) {
        float sx=(float)Math.sqrt(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]);
        float sy=(float)Math.sqrt(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]);
        float sz=(float)Math.sqrt(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);
        float a=m[0]/Math.max(sx,EPS), b=m[4]/Math.max(sy,EPS), c=m[8]/Math.max(sz,EPS);
        float d=m[1]/Math.max(sx,EPS), e=m[5]/Math.max(sy,EPS), f=m[9]/Math.max(sz,EPS);
        float g=m[2]/Math.max(sx,EPS), h=m[6]/Math.max(sy,EPS), i=m[10]/Math.max(sz,EPS);
        float trace=a+e+i, x,y,z,w;
        if(trace>0){float s=(float)Math.sqrt(trace+1)*2;w=.25f*s;x=(h-f)/s;y=(c-g)/s;z=(d-b)/s;}
        else if(a>e&&a>i){float s=(float)Math.sqrt(1+a-e-i)*2;w=(h-f)/s;x=.25f*s;y=(b+d)/s;z=(c+g)/s;}
        else if(e>i){float s=(float)Math.sqrt(1+e-a-i)*2;w=(c-g)/s;x=(b+d)/s;y=.25f*s;z=(f+h)/s;}
        else{float s=(float)Math.sqrt(1+i-a-e)*2;w=(d-b)/s;x=(c+g)/s;y=(f+h)/s;z=.25f*s;}
        return normalizeQ(new float[]{x,y,z,w});
    }
    private static float[] fromTo(float[] a,float[] b) {
        float d=clamp(dot(a,b),-1f,1f);
        if(d<-.9999f){float[] axis=Math.abs(a[0])<.8f?new float[]{0,-a[2],a[1]}:new float[]{-a[1],a[0],0};return normalizeQ(new float[]{axis[0],axis[1],axis[2],0});}
        float[] c={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
        return normalizeQ(new float[]{c[0],c[1],c[2],1f+d});
    }
    private static float[] rotate(float[] q,float[] v) {
        float[] u={q[0],q[1],q[2]};
        float uv=dot(u,v), uu=dot(u,u);
        float[] cross={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
        return new float[]{2*uv*u[0]+(q[3]*q[3]-uu)*v[0]+2*q[3]*cross[0],
                2*uv*u[1]+(q[3]*q[3]-uu)*v[1]+2*q[3]*cross[1],
                2*uv*u[2]+(q[3]*q[3]-uu)*v[2]+2*q[3]*cross[2]};
    }
    private static float[] multiplyQ(float[] a,float[] b) {
        return normalizeQ(new float[]{a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
                a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],
                a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],
                a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]});
    }
    private static float[] inverseQ(float[] q) { return new float[]{-q[0],-q[1],-q[2],q[3]}; }
    private static float[] normalizeQ(float[] q) {
        float n=(float)Math.sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
        if(n<EPS)return new float[]{0,0,0,1};
        for(int i=0;i<4;i++)q[i]/=n;
        return q;
    }
    private static float[] subtract(float[] a,float[] b) { return new float[]{a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    private static float[] normalize(float[] v) { float[] o=v.clone();float n=length(o);if(n>EPS)for(int i=0;i<3;i++)o[i]/=n;return o; }
    private static float dot(float[] a,float[] b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
    private static float length(float[] v) { return (float)Math.sqrt(dot(v,v)); }
    private static void normalizeInPlace(float[] v) { float n=length(v);if(n>EPS)for(int i=0;i<3;i++)v[i]/=n; }
    private static void constrainLength(float[] tail,float[] origin,float length) {
        float[] delta=subtract(tail,origin);float n=length(delta);if(n>EPS)for(int k=0;k<3;k++)tail[k]=origin[k]+delta[k]*(length/n);
    }
    private static float clamp(float v,float lo,float hi) { return Math.max(lo,Math.min(hi,v)); }
}
