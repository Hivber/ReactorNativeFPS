package com.terracore.reactor;

import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.view.Choreographer;
import android.view.Surface;
import android.view.SurfaceView;
import android.util.Log;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;

import com.google.android.filament.Box;
import com.google.android.filament.Camera;
import com.google.android.filament.ColorGrading;
import com.google.android.filament.ToneMapper;
import com.google.android.filament.Engine;
import com.google.android.filament.EntityManager;
import com.google.android.filament.LightManager;
import com.google.android.filament.IndirectLight;
import com.google.android.filament.Texture;
import com.google.android.filament.TextureSampler;
import com.google.android.filament.Material;
import com.google.android.filament.IndexBuffer;
import com.google.android.filament.VertexBuffer;
import com.google.android.filament.Renderer;
import com.google.android.filament.RenderableManager;
import com.google.android.filament.MaterialInstance;
import com.google.android.filament.Scene;
import com.google.android.filament.Skybox;
import com.google.android.filament.SwapChain;
import com.google.android.filament.Viewport;
import com.google.android.filament.View;
import com.google.android.filament.android.UiHelper;
import com.google.android.filament.gltfio.AssetLoader;
import com.google.android.filament.gltfio.Animator;
import com.google.android.filament.gltfio.FilamentAsset;
import com.google.android.filament.gltfio.FilamentInstance;
import com.google.android.filament.gltfio.MaterialProvider;
import com.google.android.filament.gltfio.ResourceLoader;
import com.google.android.filament.gltfio.UbershaderProvider;
import com.google.android.filament.utils.Utils;
import com.google.android.filament.utils.KTX1Loader;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.ArrayDeque;
import java.util.Arrays;
import java.util.List;
import java.util.HashMap;
import java.util.IdentityHashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Map;
import java.util.Locale;
import org.json.JSONObject;
import java.util.concurrent.CountDownLatch;

/**
 * Main game renderer. Filament owns the primary Android surface; native code supplies
 * simulation state and the exact pre-existing terrain mesh data.
 */
final class FilamentGameView extends SurfaceView implements UiHelper.RendererCallback {
    private static final String TAG = "ReactorFilament";
    private static final int MAX_ASSET_BYTES = 64 * 1024 * 1024;
    // Imported GLB/glTF world and equipment models are intentionally disabled.
    // Procedural terrain/buildings and all texture/material loading remain enabled.
    private static final boolean ENABLE_IMPORTED_GLTF_MODELS = false;
    private static final boolean ENABLE_SHADOWS = true;
    private static final boolean ENABLE_POST_PROCESSING = true;
    private static final boolean ENABLE_DYNAMIC_RESOLUTION = false;
    private static final int SHADOW_MAP_SIZE = 2048;
    private static final int SHADOW_CASCADES = 2;
    private static final float SHADOW_DISTANCE = 75.0f;
    private static final String[] PROP_NAMES = {
            "barrel", "ammo_box", "treasure_chest", "stone", "iron_ore", "coal_burlap",
            "wooden_box", "wooden_storage_box", "bonfire", "cliff_shrub", "dry_grass",
            "reserved_legacy_11", "reserved_legacy_12", "sakura_tree", "removed_monument_building", "box",
            "bazooka_rocket_launcher_low_poly", "cc0_free_low_poly_military_crate",
            "openable_crate__loot_box___chest", "quiver_tree", "coconut_palm", "peach_tree"
    };
    private static final String[] PROP_FILES = {
            "models/barrel.glb", "models/ammo_box.glb", "models/treasure_chest.glb",
            "models/stone.glb", "models/iron_ore_free.glb", "models/coal_burlap.glb",
            "models/wooden_box.glb", "models/wooden_storage_box.glb", "models/lowpoly_bonfire.glb",
            "models/cliff_shrub_for_terrain.glb", "models/dry_grass.glb",
            null, null, "models/sakura_tree_01_-_low_poly_model.glb", null, "models/box.glb",
            "models/bazooka_rocket_launcher_low_poly.glb",
            "models/cc0_free_low_poly_military_crate.glb",
            "models/openable_crate__loot_box___chest.glb",
            "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf",
            "models/vegetation/coconut_palm/coconut_palm.glb", null
    };
    private static boolean isTreePropIndex(int index) {
        return index == 13 || index == 19 || index == 20 || index == 21;
    }
    private static final String[] ANIMAL_NAMES = {"chicken","pigeon","coyote","polarbear"};
    private static final String[] ANIMAL_FILES = {
            "models/chicken.glb","models/pigeon.glb","models/coyote.glb","models/polarbear.glb"
    };
    private static final String DROP_FILE = "models/apple.glb";

    // Spatial cells are only a broad phase; every world model shares the same 100 m limit.
    private static final float TREE_CULL_CELL_SIZE = 24.0f;
    private static final float WORLD_MODEL_DRAW_DISTANCE = 100.0f;
    private static final float WORLD_MODEL_DRAW_DISTANCE_SQUARED = 10000.0f;
    private static final class TreeCullCell {
        final ArrayList<Integer> propIds = new ArrayList<>();
        final ArrayList<int[]> entitySets = new ArrayList<>();
        final ArrayList<float[]> propBounds = new ArrayList<>();
        final ArrayList<Boolean> propVisible = new ArrayList<>();
        float minX = Float.POSITIVE_INFINITY, maxX = Float.NEGATIVE_INFINITY;
        float minZ = Float.POSITIVE_INFINITY, maxZ = Float.NEGATIVE_INFINITY;
        float maxPropRadius;
        int[] entities = new int[0];
        float[] bounds;
        boolean visible = true;
        void add(int id, int[] set, float x, float z, float radius) {
            propIds.add(id); entitySets.add(set);
            propBounds.add(new float[]{x, z, radius, WORLD_MODEL_DRAW_DISTANCE});
            propVisible.add(true);
            minX = Math.min(minX, x); maxX = Math.max(maxX, x);
            minZ = Math.min(minZ, z); maxZ = Math.max(maxZ, z);
            maxPropRadius = Math.max(maxPropRadius, radius);
        }
        void finishBuild() {
            int total = 0;
            for (int[] set : entitySets) total += set.length;
            entities = new int[total];
            int offset = 0;
            for (int[] set : entitySets) {
                System.arraycopy(set, 0, entities, offset, set.length);
                offset += set.length;
            }
            float cx = (minX + maxX) * 0.5f, cz = (minZ + maxZ) * 0.5f;
            float hx = (maxX - minX) * 0.5f, hz = (maxZ - minZ) * 0.5f;
            bounds = new float[]{cx, cz, (float) Math.sqrt(hx * hx + hz * hz) + maxPropRadius,
                    WORLD_MODEL_DRAW_DISTANCE};
        }
        void remove(int id) {
            for (int i = 0; i < propIds.size(); i++) {
                if (propIds.get(i) == id) {
                    propIds.remove(i); entitySets.remove(i);
                    propBounds.remove(i); propVisible.remove(i);
                    break;
                }
            }
            if (!propIds.isEmpty()) finishBuild();
        }
        boolean isEmpty() { return propIds.isEmpty(); }
    }
    private static long treeCellKey(float x, float z) {
        int cx = (int) Math.floor(x / TREE_CULL_CELL_SIZE);
        int cz = (int) Math.floor(z / TREE_CULL_CELL_SIZE);
        return (((long) cx) << 32) ^ (cz & 0xffffffffL);
    }

    private final MainActivity activity;
    private final UiHelper uiHelper;
    private final HandlerThread renderThread;
    private final Handler renderHandler;
    private final HandlerThread buildingPlacementThread;
    private final Handler buildingPlacementHandler;
    private volatile boolean buildingPlacementPending;
    private volatile boolean shuttingDown;
    private Choreographer renderChoreographer;
    private Engine engine;
    private Renderer renderer;
    private Scene scene;
    private View filamentView;
    private ColorGrading colorGrading;
    private Camera camera;
    private int cameraEntity;
    private int sunLightEntity;
    private SwapChain swapChain;
    private AssetLoader assetLoader;
    private ResourceLoader resourceLoader;
    private MaterialProvider materialProvider;
    private Skybox skybox;
    private IndirectLight indirectLight;
    private Texture iblCubemap;
    private Texture skyboxCubemap;
    private final List<FilamentAsset> ownedAssets = new ArrayList<>();
    private final Map<FilamentAsset, float[][]> assetBoundsCache = new IdentityHashMap<>();
    private final HashSet<Integer> activeAnimalIds = new HashSet<>();
    private final HashSet<Integer> activeAnimalDropIds = new HashSet<>();
    private final HashSet<Integer> activeCheatDropIds = new HashSet<>();
    private final List<int[]> ownedEntitySets = new ArrayList<>();
    private final List<FilamentAsset> pendingResourceAssets = new ArrayList<>();
    private final Map<Integer, int[]> worldPropEntities = new HashMap<>();
    private final FilamentAsset[] animalAssets = new FilamentAsset[ANIMAL_FILES.length];
    private FilamentAsset animalDropAsset;
    private final Map<Integer, FilamentInstance> animalInstances = new HashMap<>();
    @SuppressWarnings("unchecked")
    private final ArrayDeque<FilamentInstance>[] animalInstancePools = new ArrayDeque[ANIMAL_FILES.length];
    private final Map<Integer, Animator> animalAnimators = new HashMap<>();
    private final Map<Integer, Float> animalAnimationTimes = new HashMap<>();
    private final Map<Integer, FilamentInstance> animalDropInstances = new HashMap<>();
    // Reuse dropped-item instances instead of allocating new Filament entities after every pickup.
    private final ArrayDeque<FilamentInstance> animalDropInstancePool = new ArrayDeque<>();
    private final int[] animalInstanceCounts = new int[ANIMAL_FILES.length];
    private int animalDropInstanceCount;
    // Keep per-object culling data only for non-tree props. Trees are represented by cells.
    private final Map<Integer, int[]> nonTreeWorldPropEntities = new HashMap<>();
    // World-space X/Z, conservative horizontal bounding radius, and draw distance.
    private final Map<Integer, float[]> worldPropCullData = new HashMap<>();
    private final Map<Integer, Boolean> worldPropVisible = new HashMap<>();
    private final Map<Long, TreeCullCell> treeCullCells = new HashMap<>();
    private final Map<Integer, Long> treePropCellKeys = new HashMap<>();
    private int lastPickupEvent;
    private final List<List<int[]>> pendingEntitySets = new ArrayList<>();
    private int nextResourceAssetIndex;
    private FilamentInstance weaponInstance;
    private FilamentInstance rifleInstance;
    private FilamentAsset rifleAsset;
    private static final int CHEAT_DROP_MODEL_COUNT = 9;
    private final FilamentAsset[] cheatDropAssets = new FilamentAsset[CHEAT_DROP_MODEL_COUNT];
    @SuppressWarnings("unchecked")
    private final ArrayDeque<FilamentInstance>[] cheatDropPools = new ArrayDeque[CHEAT_DROP_MODEL_COUNT];
    private final Map<Integer, FilamentInstance> cheatDropInstances = new HashMap<>();
    private final Map<Integer, Integer> cheatDropModelById = new HashMap<>();
    private final FilamentInstance[] stoneToolInstances = new FilamentInstance[2];
    private int selectedStoneTool = -1;
    private boolean sceneLoaded;
    private boolean resourcesReady;
    private boolean resumed;
    private boolean weaponVisible = true;
    private int muzzleLightEntity;
    private final float[] muzzleLightTransform = new float[16];
    private int lastShotEvent;
    private int lastBulletMarkRevision = -1;
    private Material bulletDecalMaterial;
    private MaterialInstance bulletDecalMaterialInstance;
    private Texture bulletDecalTexture;
    private final List<BulletDecal> bulletDecals = new ArrayList<>();
    private static final class BuildingRender {
        final int entity; final VertexBuffer vertices; final IndexBuffer indices;
        final float x, y, z, radius;
        boolean visible = true;
        BuildingRender(int entity, VertexBuffer vertices, IndexBuffer indices,
                float x, float y, float z, float radius) {
            this.entity = entity; this.vertices = vertices; this.indices = indices;
            this.x = x; this.y = y; this.z = z; this.radius = radius;
        }
    }
    private final Map<Integer, BuildingRender> buildingRenders = new HashMap<>();
    private int[] lastBuildingState;
    private long lastBuildingPollNanos;
    private Material stoneBuildingMaterial;
    private MaterialInstance stoneBuildingMaterialInstance;
    private Texture stoneBaseColorTexture, stoneNormalTexture, stoneRoughnessTexture, stoneArmTexture, stoneAoTexture;
    private Material buildingPreviewMaterial;
    private MaterialInstance buildingPreviewMaterialInstance;
    private Texture buildingPreviewBlueTexture, buildingPreviewRedTexture;
    private int previewMaterialValidity = -1;
    private BuildingRender previewBuildingRender;
    private int previewGeometryType = -1;
    private volatile int buildingPreviewType = -1;
    private final float[] buildingPreviewTransform = new float[16];

    private static final class BulletDecal {
        final int entity;
        final VertexBuffer vertices;
        final IndexBuffer indices;
        BulletDecal(int entity, VertexBuffer vertices, IndexBuffer indices) {
            this.entity = entity;
            this.vertices = vertices;
            this.indices = indices;
        }
    }
    private float muzzleFlashRemaining;
    private long lastSimulationFrameNanos;
    private long lastSuccessfulRenderFrameNanos;
    private long lastTargetPollNanos;
    private int frameStatsCallbacks;
    private float[] animalStateBuffer = new float[9 * 16];
    private float[] animalDropStateBuffer = new float[5 * 16];
    private float[] cheatDropStateBuffer = new float[7 * 32];
    private boolean firstFramePublished;
    private boolean asyncResourceLoadInFlight;
    private boolean frameFailureLatched;
    private long startupAssetBytesRead;
    private int startupAssetCount;
    private int terrainVertexCountForLog;
    private int terrainTriangleCountForLog;
    private final ArrayList<String> pendingResourceLabels = new ArrayList<>();
    private long lastRenderedFrameNanos;
    private double lastProjectionFov = Double.NaN;
    private double lastProjectionAspect = Double.NaN;
    private long frameStatsWindowStartNanos;
    private int frameStatsFrames;
    private int skippedVsyncCallbacks;
    private volatile int configuredFrameRateTarget;
    private long frameCpuNanosTotal;
    private long frameCpuNanosMax;
    private long worldSyncNanosTotal;
    private long worldSyncNanosMax;
    private long worldPropsSyncNanosTotal, worldPropsSyncNanosMax;
    private long buildingSyncNanosTotal, buildingSyncNanosMax;
    private long animalSyncNanosTotal, animalSyncNanosMax;
    private long playerSyncNanosTotal, playerSyncNanosMax;
    private long submittedIntervalNanosTotal;
    private long submittedIntervalNanosMax;
    private long lastSubmittedFrameTimeNanos;
    private int submittedIntervalSamples;
    private long treeCullNanosTotal;
    private long treeCullNanosMax;
    private long treeCullTransitionsTotal;
    private int lastVisibleTreeCount;
    private int lastTotalTreeCount;
    private int lastTreeCullTransitions;
    private long lastSimulationPhaseNanos,lastWorldSyncPhaseNanos,lastTreeCullFrameNanos,lastRenderSubmitPhaseNanos;
    private final float[] cameraStateBuffer = new float[11];
    private final float[] weaponTransformBuffer = new float[16];
    private final float[][] stoneToolBaseTransforms = {new float[16], new float[16]};
    private final float[] stoneToolAnimatedTransform = new float[16];
    private final float[] stoneToolRotationX = new float[16];
    private final float[] stoneToolRotationZ = new float[16];
    private final float[] stoneToolDeltaTransform = new float[16];
    private int lastToolSwingEventCount = -1;
    private long toolSwingStartNanos = 0L;
    private Renderer.FrameInfo[] gpuFrameInfoHistory;
    private int gpuTimingSampleFrames;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (shuttingDown || !resumed || swapChain == null || frameFailureLatched) return;
            lastRenderedFrameNanos = frameTimeNanos;
            long callbackStartNanos = System.nanoTime();
            try {
                boolean frameRendered = renderFrame(frameTimeNanos);
                long callbackCpuNanos = System.nanoTime() - callbackStartNanos;
                PerformanceMonitor.recordFrame(frameTimeNanos, callbackCpuNanos, lastSimulationPhaseNanos, lastWorldSyncPhaseNanos, lastTreeCullFrameNanos, lastRenderSubmitPhaseNanos, frameRendered);
                frameCpuNanosTotal += callbackCpuNanos;
                frameCpuNanosMax = Math.max(frameCpuNanosMax, callbackCpuNanos);
                frameStatsCallbacks++;
                if (frameRendered) {
                    frameStatsFrames++;
                    if (lastSubmittedFrameTimeNanos != 0L && frameTimeNanos > lastSubmittedFrameTimeNanos) {
                        long submittedInterval = frameTimeNanos - lastSubmittedFrameTimeNanos;
                        submittedIntervalNanosTotal += submittedInterval;
                        submittedIntervalNanosMax = Math.max(submittedIntervalNanosMax, submittedInterval);
                        submittedIntervalSamples++;
                    }
                    lastSubmittedFrameTimeNanos = frameTimeNanos;
                    worldSyncNanosTotal += lastWorldSyncPhaseNanos;
                    worldSyncNanosMax = Math.max(worldSyncNanosMax, lastWorldSyncPhaseNanos);
                } else {
                    skippedVsyncCallbacks++;
                    if (skippedVsyncCallbacks == 1 || skippedVsyncCallbacks % 30 == 0) {
                        Log.w(TAG, "Filament beginFrame rejected vsync callback; rejected=" + skippedVsyncCallbacks);
                    }
                }
                if (frameStatsWindowStartNanos == 0L) frameStatsWindowStartNanos = frameTimeNanos;
                if (frameTimeNanos - frameStatsWindowStartNanos >= 5_000_000_000L) {
                    double measuredFps = frameStatsFrames * 1_000_000_000.0
                            / (frameTimeNanos - frameStatsWindowStartNanos);
                    double averageCpuMs = frameStatsCallbacks > 0
                            ? frameCpuNanosTotal / (double) frameStatsCallbacks / 1_000_000.0 : 0.0;
                    double averageTreeCullMs = frameStatsFrames > 0
                            ? treeCullNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    double averageWorldSyncMs = frameStatsFrames > 0
                            ? worldSyncNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    double averageSubmittedIntervalMs = submittedIntervalSamples > 0
                            ? submittedIntervalNanosTotal / (double) submittedIntervalSamples / 1_000_000.0 : 0.0;
                    double averagePropsSyncMs = frameStatsFrames > 0 ? worldPropsSyncNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    double averageBuildingSyncMs = frameStatsFrames > 0 ? buildingSyncNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    double averageAnimalSyncMs = frameStatsFrames > 0 ? animalSyncNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    double averagePlayerSyncMs = frameStatsFrames > 0 ? playerSyncNanosTotal / (double) frameStatsFrames / 1_000_000.0 : 0.0;
                    Log.i(TAG, String.format(Locale.US,
                            "Frame pacing: %.1f FPS, submitted_interval avg/max=%.2f/%.2f ms, "
                                    + "world_sync avg/max=%.3f/%.3f ms, CPU callback avg/max=%.2f/%.2f ms, "
                                    + "sync phases props=%.3f/%.3f building=%.3f/%.3f animals=%.3f/%.3f player=%.3f/%.3f ms, "
                                    + "tree cull avg/max=%.3f/%.3f ms, trees visible=%d/%d, "
                                    + "scene visibility transitions=%d, skipped vsync=%d",
                            measuredFps, averageSubmittedIntervalMs, submittedIntervalNanosMax / 1_000_000.0,
                            averageWorldSyncMs, worldSyncNanosMax / 1_000_000.0,
                            averageCpuMs, frameCpuNanosMax / 1_000_000.0,
                            averagePropsSyncMs, worldPropsSyncNanosMax / 1_000_000.0,
                            averageBuildingSyncMs, buildingSyncNanosMax / 1_000_000.0,
                            averageAnimalSyncMs, animalSyncNanosMax / 1_000_000.0,
                            averagePlayerSyncMs, playerSyncNanosMax / 1_000_000.0,
                            averageTreeCullMs, treeCullNanosMax / 1_000_000.0,
                            lastVisibleTreeCount, lastTotalTreeCount, treeCullTransitionsTotal,
                            skippedVsyncCallbacks));
                    frameStatsWindowStartNanos = frameTimeNanos;
                    frameStatsFrames = 0;
                    frameStatsCallbacks = 0;
                    skippedVsyncCallbacks = 0;
                    frameCpuNanosTotal = 0L;
                    frameCpuNanosMax = 0L;
                    worldSyncNanosTotal = 0L;
                    worldSyncNanosMax = 0L;
                    worldPropsSyncNanosTotal = worldPropsSyncNanosMax = 0L;
                    buildingSyncNanosTotal = buildingSyncNanosMax = 0L;
                    animalSyncNanosTotal = animalSyncNanosMax = 0L;
                    playerSyncNanosTotal = playerSyncNanosMax = 0L;
                    submittedIntervalNanosTotal = 0L;
                    submittedIntervalNanosMax = 0L;
                    submittedIntervalSamples = 0;
                    treeCullNanosTotal = 0L;
                    treeCullNanosMax = 0L;
                    treeCullTransitionsTotal = 0L;
                }
            } catch (Throwable error) {
                frameFailureLatched = true;
                resumed = false;
                Log.e(TAG, "Main Filament frame failed; render loop stopped to prevent repeated invalid-state access", error);
                String detail = error.getMessage();
                activity.publishFilamentLoading(100, "渲染帧异常：" + error.getClass().getSimpleName()
                        + (detail == null || detail.isEmpty() ? "" : "：" + detail));
            }
            if (resumed && swapChain != null && !frameFailureLatched) {
                renderChoreographer.postFrameCallback(this);
            }
        }
    };

    FilamentGameView(MainActivity activity) {
        super(activity);
        this.activity = activity;
        setFocusable(true);
        setFocusableInTouchMode(true);
        Utils.init();
        uiHelper = new UiHelper(UiHelper.ContextErrorPolicy.DONT_CHECK);
        uiHelper.setRenderCallback(this);
        renderThread = new HandlerThread("ReactorFilamentRender");
        renderThread.start();
        renderHandler = new Handler(renderThread.getLooper());
        buildingPlacementThread = new HandlerThread("ReactorBuildingPlacement");
        buildingPlacementThread.start();
        buildingPlacementHandler = new Handler(buildingPlacementThread.getLooper());
        renderHandler.post(() -> {
            renderChoreographer = Choreographer.getInstance();
            try {
                initializeEngine();
            } catch (Throwable error) {
                frameFailureLatched = true;
                Log.e(TAG, "Filament engine initialization failed on render thread", error);
                activity.publishFilamentLoading(100, "渲染初始化失败：" + error.getClass().getSimpleName());
            }
        });
        uiHelper.attachTo(this);
    }

    private float getActualDisplayRefreshRate() {
        float rate = 0.0f;
        if (Build.VERSION.SDK_INT >= 17 && getDisplay() != null) rate = getDisplay().getRefreshRate();
        if (rate <= 0.0f) rate = activity.getWindowManager().getDefaultDisplay().getRefreshRate();
        return rate > 0.0f ? rate : 60.0f;
    }

    void applyGraphicsSettings(boolean shadows, boolean ambientOcclusion, boolean bloomEnabled,
            boolean fxaa, int targetFps) {
        if (shuttingDown) return;
        renderHandler.post(() -> {
            if (shuttingDown || engine == null || renderer == null || filamentView == null) return;
            try {
                filamentView.setShadowingEnabled(shadows);
                filamentView.setShadowType(shadows ? View.ShadowType.PCSS : View.ShadowType.PCF);
                View.SoftShadowOptions soft = new View.SoftShadowOptions();
                soft.penumbraScale = 1.0f;
                soft.penumbraRatioScale = 1.12f;
                soft.maxPenumbraRatio = 4.0f;
                soft.maxSearchRadius = 0.65f;
                filamentView.setSoftShadowOptions(soft);
                View.AmbientOcclusionOptions ao = new View.AmbientOcclusionOptions();
                ao.enabled = ambientOcclusion;
                ao.aoType = View.AmbientOcclusionOptions.AmbientOcclusionType.GTAO;
                ao.radius = 0.42f;
                ao.power = 1.12f;
                ao.bias = 0.0007f;
                ao.resolution = 0.5f;
                ao.intensity = 1.0f;
                ao.quality = ambientOcclusion ? View.QualityLevel.MEDIUM : View.QualityLevel.LOW;
                ao.lowPassFilter = View.QualityLevel.HIGH;
                ao.upsampling = View.QualityLevel.HIGH;
                ao.bentNormals = ambientOcclusion;
                filamentView.setAmbientOcclusionOptions(ao);
                View.BloomOptions bloom = new View.BloomOptions();
                bloom.enabled = bloomEnabled;
                bloom.strength = 0.10f;
                bloom.resolution = 256;
                bloom.levels = 5;
                bloom.threshold = true;
                bloom.highlight = 1000.0f;
                bloom.lensFlare = false;
                bloom.starburst = false;
                bloom.ghostCount = 0;
                bloom.ghostSpacing = 0.6f;
                bloom.ghostThreshold = 10.0f;
                bloom.haloThickness = 0.08f;
                bloom.haloRadius = 0.30f;
                bloom.haloThreshold = 10.0f;
                filamentView.setBloomOptions(bloom);
                filamentView.setAntiAliasing(fxaa ? View.AntiAliasing.FXAA : View.AntiAliasing.NONE);
                float refreshRate = getActualDisplayRefreshRate();
                Renderer.DisplayInfo displayInfo = new Renderer.DisplayInfo();
                displayInfo.refreshRate = refreshRate;
                renderer.setDisplayInfo(displayInfo);
                float interval = targetFps <= 0 ? 1.0f
                        : Math.max(1.0f, refreshRate / Math.min((float) targetFps, refreshRate));
                Renderer.FrameRateOptions options = new Renderer.FrameRateOptions();
                options.interval = interval;
                renderer.setFrameRateOptions(options);
                configuredFrameRateTarget = targetFps;
                Log.i(TAG, "Graphics settings applied: shadows=" + shadows
                        + " ao=" + ambientOcclusion + " bloom=" + bloomEnabled
                        + " fxaa=" + fxaa + " targetFps=" + targetFps
                        + " frameInterval=" + interval);
            } catch (Throwable error) {
                Log.e(TAG, "Unable to apply graphics settings", error);
            }
        });
    }

    private void initializeEngine() {
        engine = Engine.create(Engine.Backend.OPENGL);
        // The default is disabled. Enable Filament's automatic GPU instancing so
        // identical foliage primitives can share draw submissions.
        engine.setAutomaticInstancingEnabled(true);
        Log.i(TAG, "Filament automatic instancing enabled=" + engine.isAutomaticInstancingEnabled());
        renderer = engine.createRenderer();
        // Keep Filament's frame pacer synchronized with the actual Android display mode.
        // Renderer.DisplayInfo defaults to 60 Hz; leaving that default while Choreographer
        // delivers 120 Hz callbacks causes the two pacing clocks to disagree.
        float actualRefreshRate = getActualDisplayRefreshRate();
        Renderer.DisplayInfo displayInfo = new Renderer.DisplayInfo();
        displayInfo.refreshRate = actualRefreshRate;
        renderer.setDisplayInfo(displayInfo);
        Renderer.FrameRateOptions frameRateOptions = new Renderer.FrameRateOptions();
        frameRateOptions.interval = 1.0f;
        renderer.setFrameRateOptions(frameRateOptions);
        int gpuHistorySize = Math.max(1, renderer.getMaxFrameHistorySize());
        gpuFrameInfoHistory = new Renderer.FrameInfo[gpuHistorySize];
        for (int i = 0; i < gpuHistorySize; i++) {
            gpuFrameInfoHistory[i] = new Renderer.FrameInfo();
        }
        Log.i(TAG, String.format(Locale.US,
                "Filament display pacing configured: %.1f Hz, target interval=%.2f",
                actualRefreshRate, frameRateOptions.interval));
        scene = engine.createScene();
        filamentView = engine.createView();
        filamentView.setScene(scene);
        cameraEntity = EntityManager.get().create();
        camera = engine.createCamera(cameraEntity);
        filamentView.setCamera(camera);
        filamentView.setPostProcessingEnabled(ENABLE_POST_PROCESSING);
        // Vivid-realistic grading: neutral white balance, stronger natural colors,
        // and restrained contrast without darkening exposure or changing scene lighting.
        colorGrading = new ColorGrading.Builder()
                .quality(ColorGrading.QualityLevel.HIGH)
                .toneMapper(new ToneMapper.ACES())
                .exposure(0.0f)
                .whiteBalance(0.0f, 0.0f)
                .contrast(1.04f)
                .vibrance(1.18f)
                .saturation(1.12f)
                .build(engine);
        filamentView.setColorGrading(colorGrading);
        Log.i(TAG, "ACES cinematic color grading enabled");
        View.BloomOptions bloom = new View.BloomOptions();
        bloom.enabled = true;
        bloom.strength = 0.10f;
        bloom.resolution = 256;
        bloom.levels = 5;
        bloom.threshold = true;
        bloom.highlight = 1000.0f;
        bloom.lensFlare = false;
        bloom.starburst = false;
        bloom.ghostCount = 0;
        bloom.ghostSpacing = 0.6f;
        bloom.ghostThreshold = 10.0f;
        bloom.haloThickness = 0.08f;
        bloom.haloRadius = 0.30f;
        bloom.haloThreshold = 10.0f;
        filamentView.setBloomOptions(bloom);
        filamentView.setAntiAliasing(View.AntiAliasing.FXAA);
        View.DynamicResolutionOptions dynamicResolution = new View.DynamicResolutionOptions();
        dynamicResolution.enabled = ENABLE_DYNAMIC_RESOLUTION;
        dynamicResolution.minScale = 1.0f;
        dynamicResolution.maxScale = 1.0f;
        dynamicResolution.quality = View.QualityLevel.LOW;
        dynamicResolution.sharpness = 0.75f;
        dynamicResolution.homogeneousScaling = true;
        filamentView.setDynamicResolutionOptions(dynamicResolution);
        View.AmbientOcclusionOptions ambientOcclusion = new View.AmbientOcclusionOptions();
        ambientOcclusion.enabled = true;
        ambientOcclusion.aoType = View.AmbientOcclusionOptions.AmbientOcclusionType.GTAO;
        ambientOcclusion.radius = 0.42f;
        ambientOcclusion.power = 1.12f;
        ambientOcclusion.bias = 0.0007f;
        ambientOcclusion.resolution = 0.5f;
        ambientOcclusion.intensity = 1.0f;
        ambientOcclusion.quality = View.QualityLevel.MEDIUM;
        ambientOcclusion.lowPassFilter = View.QualityLevel.HIGH;
        ambientOcclusion.upsampling = View.QualityLevel.HIGH;
        ambientOcclusion.bentNormals = true;
        filamentView.setAmbientOcclusionOptions(ambientOcclusion);
        filamentView.setShadowingEnabled(ENABLE_SHADOWS);
        filamentView.setShadowType(View.ShadowType.PCSS);
        View.SoftShadowOptions softShadows = new View.SoftShadowOptions();
        softShadows.penumbraScale = 1.0f;
        softShadows.penumbraRatioScale = 1.12f;
        softShadows.maxPenumbraRatio = 4.0f;
        softShadows.maxSearchRadius = 0.65f;
        filamentView.setSoftShadowOptions(softShadows);
        View.FogOptions worldFog = new View.FogOptions();
        worldFog.enabled = true;
        worldFog.distance = 24.0f;
        worldFog.cutOffDistance = 650.0f;
        worldFog.maximumOpacity = 0.68f;
        worldFog.height = 0.0f;
        worldFog.heightFalloff = 0.035f;
        worldFog.color = new float[]{0.66f, 0.73f, 0.76f};
        worldFog.density = 0.012f;
        worldFog.inScatteringStart = 28.0f;
        worldFog.inScatteringSize = 65.0f;
        worldFog.fogColorFromIbl = true;
        filamentView.setFogOptions(worldFog);
        activity.publishFilamentLoading(1, "正在预热着色器");
        materialProvider = new UbershaderProvider(engine);
        assetLoader = new AssetLoader(engine, materialProvider, EntityManager.get());
        resourceLoader = new ResourceLoader(engine, true);
        initializeBulletDecalResources();
        initializeStoneBuildingMaterial();
        initializeBuildingPreviewMaterial();

        sunLightEntity = EntityManager.get().create();
        LightManager.ShadowOptions sunShadows = new LightManager.ShadowOptions();
        sunShadows.mapSize = SHADOW_MAP_SIZE;
        sunShadows.shadowCascades = SHADOW_CASCADES;
        sunShadows.cascadeSplitPositions = new float[]{0.18f};
        sunShadows.shadowFar = SHADOW_DISTANCE;
        sunShadows.shadowFarHint = SHADOW_DISTANCE;
        new LightManager.Builder(LightManager.Type.SUN)
                .color(1.0f, 0.97f, 0.91f)
                .intensity(110000.0f)
                .direction(-0.42f, -0.82f, 0.31f)
                .sunAngularRadius(1.1f)
                .shadowOptions(sunShadows)
                .castShadows(true)
                .build(engine, sunLightEntity);
        scene.addEntity(sunLightEntity);
        muzzleLightEntity = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.POINT)
                .color(1.0f, 0.68f, 0.32f)
                .intensity(0.0f)
                .falloff(1.8f)
                .build(engine, muzzleLightEntity);
        scene.addEntity(muzzleLightEntity);
        skybox = new Skybox.Builder().color(0.12f, 0.15f, 0.16f, 1.0f).build(engine);
        scene.setSkybox(skybox);
    }

    @Override public void onNativeWindowChanged(Surface surface) {
        if (surface == null || shuttingDown) return;
        renderHandler.post(() -> handleNativeWindowChanged(surface));
    }

    private synchronized void handleNativeWindowChanged(Surface surface) {
        if (shuttingDown || engine == null || surface == null || !surface.isValid()) return;
        if (Build.VERSION.SDK_INT >= 30) {
            // Request the highest refresh mode supported at the current physical resolution.
            // Android may still apply user, power, and thermal policy limits.
            float requestedRate = activity.getRequestedDisplayRefreshRate();
            surface.setFrameRate(requestedRate > 0.0f ? requestedRate : 0.0f,
                    Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
        }
        if (swapChain != null) {
            engine.destroySwapChain(swapChain);
            engine.flushAndWait();
        }
        swapChain = engine.createSwapChain(surface);
        if (!sceneLoaded) {
            try {
                loadGameScene();
                sceneLoaded = true;
            } catch (Throwable error) {
                frameFailureLatched = true;
                Log.e(TAG, "Filament scene initialization failed", error);
                activity.publishFilamentLoading(100, "渲染初始化失败：" + error.getClass().getSimpleName()
                        + (error.getMessage() == null ? "" : "：" + error.getMessage()));
            }
        }
        if (resumed && !frameFailureLatched && renderChoreographer != null) {
            renderChoreographer.removeFrameCallback(frameCallback);
            renderChoreographer.postFrameCallback(frameCallback);
        }
    }

    @Override public void onDetachedFromSurface() {
        if (shuttingDown) return;
        renderHandler.post(this::handleDetachedFromSurface);
    }

    private synchronized void handleDetachedFromSurface() {
        if (renderChoreographer != null) renderChoreographer.removeFrameCallback(frameCallback);
        if (swapChain != null && engine != null) {
            engine.destroySwapChain(swapChain);
            engine.flushAndWait();
            swapChain = null;
        }
    }

    @Override public void onResized(int width, int height) {
        if (width <= 0 || height <= 0 || shuttingDown) return;
        renderHandler.post(() -> {
            if (shuttingDown || filamentView == null) return;
            filamentView.setViewport(new Viewport(0, 0, width, height));
            MainActivity.filamentSetRenderSize(width, height);
            updateCameraProjection();
        });
    }


    private byte[] readAsset(String path) throws Exception {
        byte[] bytes = LocalAssetSource.read(activity, path, MAX_ASSET_BYTES);
        startupAssetBytesRead += bytes.length;
        startupAssetCount++;
        return bytes;
    }

    private void recordStartupStage(String stage) {
        PerformanceMonitor.recordStartupStage(activity, stage, startupAssetBytesRead,
                startupAssetCount, pendingResourceAssets.size());
    }

    private byte[] buildGeometryScanGlb(byte[] gltfJson, byte[] binary) throws Exception {
        JSONObject document = new JSONObject(new String(gltfJson, StandardCharsets.UTF_8));
        JSONObject sourceBuffer = document.getJSONArray("buffers").getJSONObject(0);
        int requiredBytes = sourceBuffer.getInt("byteLength");
        if (binary == null || binary.length < requiredBytes) {
            throw new IllegalStateException("Quiver Tree geometry buffer is truncated: required="
                    + requiredBytes + " actual=" + (binary == null ? 0 : binary.length));
        }
        // The CPU-only geometry scanner accepts GLB. Wrap the original glTF JSON
        // and its exact binary buffer as a minimal GLB; images are not needed for
        // geometry / ground-anchor analysis and remain external for Filament.
        sourceBuffer.remove("uri");
        sourceBuffer.put("byteLength", binary.length);
        byte[] json = document.toString().getBytes(StandardCharsets.UTF_8);
        int jsonLength = (json.length + 3) & ~3;
        int binaryLength = (binary.length + 3) & ~3;
        int totalLength = 12 + 8 + jsonLength + 8 + binaryLength;
        ByteBuffer glb = ByteBuffer.allocate(totalLength).order(ByteOrder.LITTLE_ENDIAN);
        glb.put("glTF".getBytes(StandardCharsets.US_ASCII));
        glb.putInt(2);
        glb.putInt(totalLength);
        glb.putInt(jsonLength);
        glb.putInt(0x4E4F534A);
        glb.put(json);
        while (glb.position() < 20 + jsonLength) glb.put((byte) 0x20);
        glb.putInt(binaryLength);
        glb.putInt(0x004E4942);
        glb.put(binary);
        while (glb.position() < totalLength) glb.put((byte) 0);
        return glb.array();
    }

    private void initializeBulletDecalResources() {
        try {
            byte[] materialBytes = readAsset("filament/materials/bullet_hole.filamat");
            bulletDecalMaterial = new Material.Builder()
                    .payload(ByteBuffer.wrap(materialBytes), materialBytes.length)
                    .build(engine);
            bulletDecalMaterialInstance = bulletDecalMaterial.createInstance();

            byte[] png = readAsset("vfx/bullet_hole.png");
            Bitmap bitmap = BitmapFactory.decodeByteArray(png, 0, png.length);
            if (bitmap == null) throw new IllegalStateException("bullet_hole.png decode failed");
            int width = bitmap.getWidth(), height = bitmap.getHeight();
            int[] argb = new int[width * height];
            bitmap.getPixels(argb, 0, width, 0, 0, width, height);
            ByteBuffer rgba = ByteBuffer.allocateDirect(width * height * 4).order(ByteOrder.nativeOrder());
            for (int color : argb) {
                rgba.put((byte) ((color >> 16) & 0xff));
                rgba.put((byte) ((color >> 8) & 0xff));
                rgba.put((byte) (color & 0xff));
                rgba.put((byte) ((color >>> 24) & 0xff));
            }
            rgba.flip();
            bulletDecalTexture = new Texture.Builder()
                    .width(width).height(height).levels(1)
                    .sampler(Texture.Sampler.SAMPLER_2D)
                    .format(Texture.InternalFormat.SRGB8_A8)
                    .build(engine);
            bulletDecalTexture.setImage(engine, 0,
                    new Texture.PixelBufferDescriptor(rgba, Texture.Format.RGBA, Texture.Type.UBYTE));
            bitmap.recycle();
            bulletDecalMaterialInstance.setParameter("decalTexture", bulletDecalTexture, new TextureSampler());
            Log.i(TAG, "World-space bullet decal material and texture ready");
        } catch (Throwable error) {
            Log.e(TAG, "World-space bullet decal initialization failed", error);
            if (bulletDecalTexture != null) { engine.destroyTexture(bulletDecalTexture); bulletDecalTexture = null; }
            if (bulletDecalMaterialInstance != null) {
                engine.destroyMaterialInstance(bulletDecalMaterialInstance);
                bulletDecalMaterialInstance = null;
            }
            if (bulletDecalMaterial != null) { engine.destroyMaterial(bulletDecalMaterial); bulletDecalMaterial = null; }
        }
    }

    private Texture loadStoneTexture(String path, boolean srgb) throws Exception {
        byte[] bytes = readAsset(path);
        BitmapFactory.Options bounds = new BitmapFactory.Options();
        bounds.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(bytes, 0, bytes.length, bounds);
        BitmapFactory.Options options = new BitmapFactory.Options();
        options.inPreferredConfig = Bitmap.Config.ARGB_8888;
        int largest = Math.max(bounds.outWidth, bounds.outHeight);
        options.inSampleSize = largest > 4096 ? 4 : (largest > 2048 ? 2 : 1);
        Bitmap bitmap = BitmapFactory.decodeByteArray(bytes, 0, bytes.length, options);
        if (bitmap == null) throw new IllegalStateException("石材贴图解码失败：" + path);
        int width = bitmap.getWidth(), height = bitmap.getHeight();
        int[] pixels = new int[width * height];
        bitmap.getPixels(pixels, 0, width, 0, 0, width, height);
        ByteBuffer rgba = ByteBuffer.allocateDirect(width * height * 4).order(ByteOrder.nativeOrder());
        for (int color : pixels) {
            rgba.put((byte)((color >> 16) & 255));
            rgba.put((byte)((color >> 8) & 255));
            rgba.put((byte)(color & 255));
            rgba.put((byte)((color >>> 24) & 255));
        }
        rgba.flip();
        Texture texture = new Texture.Builder().width(width).height(height).levels(1)
                .sampler(Texture.Sampler.SAMPLER_2D)
                .format(srgb ? Texture.InternalFormat.SRGB8_A8 : Texture.InternalFormat.RGBA8)
                .build(engine);
        texture.setImage(engine, 0, new Texture.PixelBufferDescriptor(
                rgba, Texture.Format.RGBA, Texture.Type.UBYTE));
        bitmap.recycle();
        return texture;
    }

    private void initializeStoneBuildingMaterial() {
        try {
            byte[] bytes = readAsset("filament/materials/stone_building.filamat");
            stoneBuildingMaterial = new Material.Builder()
                    .payload(ByteBuffer.wrap(bytes), bytes.length).build(engine);
            stoneBuildingMaterialInstance = stoneBuildingMaterial.createInstance();
            stoneBaseColorTexture = loadStoneTexture("textures/building/stone/stone_basecolor.png", true);
            stoneNormalTexture = loadStoneTexture("textures/building/stone/stone_normal_gl.png", false);
            stoneRoughnessTexture = loadStoneTexture("textures/building/stone/stone_roughness.png", false);
            stoneArmTexture = loadStoneTexture("textures/building/stone/stone_arm.png", false);
            stoneAoTexture = loadStoneTexture("textures/building/stone/stone_ao.png", false);
            stoneBuildingMaterialInstance.setParameter("baseColorMap", stoneBaseColorTexture, new TextureSampler());
            stoneBuildingMaterialInstance.setParameter("normalMap", stoneNormalTexture, new TextureSampler());
            stoneBuildingMaterialInstance.setParameter("roughnessMap", stoneRoughnessTexture, new TextureSampler());
            stoneBuildingMaterialInstance.setParameter("armMap", stoneArmTexture, new TextureSampler());
            stoneBuildingMaterialInstance.setParameter("aoMap", stoneAoTexture, new TextureSampler());
            Log.i(TAG, "Stone building PBR material loaded from uploaded base color / ARM / AO maps");
        } catch (Throwable error) {
            Log.e(TAG, "Stone building material initialization failed", error);
            if (stoneBuildingMaterialInstance != null) engine.destroyMaterialInstance(stoneBuildingMaterialInstance);
            if (stoneBuildingMaterial != null) engine.destroyMaterial(stoneBuildingMaterial);
            if (stoneBaseColorTexture != null) engine.destroyTexture(stoneBaseColorTexture);
            if (stoneNormalTexture != null) engine.destroyTexture(stoneNormalTexture);
            if (stoneRoughnessTexture != null) engine.destroyTexture(stoneRoughnessTexture);
            if (stoneArmTexture != null) engine.destroyTexture(stoneArmTexture);
            if (stoneAoTexture != null) engine.destroyTexture(stoneAoTexture);
            stoneBuildingMaterialInstance = null; stoneBuildingMaterial = null;
            stoneBaseColorTexture = null; stoneNormalTexture = null; stoneRoughnessTexture = null; stoneArmTexture = null; stoneAoTexture = null;
        }
    }

    private void initializeBuildingPreviewMaterial() {
        try {
            byte[] bytes = readAsset("filament/materials/building_preview.filamat");
            buildingPreviewMaterial = new Material.Builder()
                    .payload(ByteBuffer.wrap(bytes), bytes.length).build(engine);
            buildingPreviewMaterialInstance = buildingPreviewMaterial.createInstance();
            buildingPreviewBlueTexture = createBuildingPreviewColorTexture(34, 132, 255, 166);
            buildingPreviewRedTexture = createBuildingPreviewColorTexture(255, 30, 24, 174);
            if (buildingPreviewBlueTexture == null || buildingPreviewRedTexture == null) {
                throw new IllegalStateException("Building preview color textures could not be created");
            }
            buildingPreviewMaterialInstance.setParameter("previewColorMap", buildingPreviewBlueTexture, new TextureSampler());
            Log.i(TAG, "Blue/red world-space building preview material ready");
        } catch (Throwable error) {
            Log.e(TAG, "Building preview material unavailable", error);
            if (buildingPreviewMaterialInstance != null) {
                engine.destroyMaterialInstance(buildingPreviewMaterialInstance);
                buildingPreviewMaterialInstance = null;
            }
            if (buildingPreviewMaterial != null) {
                engine.destroyMaterial(buildingPreviewMaterial);
                buildingPreviewMaterial = null;
            }
        }
    }

    private Texture createBuildingPreviewColorTexture(int red, int green, int blue, int alpha) {
        ByteBuffer rgba = ByteBuffer.allocateDirect(4).order(ByteOrder.nativeOrder());
        rgba.put((byte) red).put((byte) green).put((byte) blue).put((byte) alpha).flip();
        Texture texture = new Texture.Builder().width(1).height(1).levels(1)
                .sampler(Texture.Sampler.SAMPLER_2D)
                .format(Texture.InternalFormat.RGBA8).build(engine);
        texture.setImage(engine, 0, new Texture.PixelBufferDescriptor(
                rgba, Texture.Format.RGBA, Texture.Type.UBYTE));
        return texture;
    }

    private void destroyBuildingPreview() {
        if (previewBuildingRender != null && engine != null) {
            BuildingRender render = previewBuildingRender;
            try { scene.removeEntity(render.entity); } catch (Throwable ignored) { }
            try { engine.destroyEntity(render.entity); } catch (Throwable ignored) { }
            try { EntityManager.get().destroy(render.entity); } catch (Throwable ignored) { }
            try { engine.destroyVertexBuffer(render.vertices); } catch (Throwable ignored) { }
            try { engine.destroyIndexBuffer(render.indices); } catch (Throwable ignored) { }
        }
        previewBuildingRender = null;
        previewGeometryType = -1;
    }

    private void updateBuildingPreview() {
        final int type = buildingPreviewType;
        if (type < 0 || type > 1 || buildingPreviewMaterialInstance == null) {
            if (previewBuildingRender != null) destroyBuildingPreview();
            return;
        }
        int[] state = MainActivity.filamentBuildingPreview(type);
        if (state == null || state.length != 9 || state[0] != 0x52425031 || state[2] != type) return;
        float x = Float.intBitsToFloat(state[4]), z = Float.intBitsToFloat(state[5]);
        float yaw = Float.intBitsToFloat(state[6]), baseY = Float.intBitsToFloat(state[7]);
        if (!Float.isFinite(x) || !Float.isFinite(z) || !Float.isFinite(yaw) || !Float.isFinite(baseY)) return;
        if (previewBuildingRender == null || previewGeometryType != type) {
            destroyBuildingPreview();
            createStoneBuildingRender(-1, type, 0.0f, 0.0f, 0.0f, 0.0f,
                    buildingPreviewMaterialInstance, false, true);
            previewGeometryType = previewBuildingRender == null ? -1 : type;
        }
        if (previewBuildingRender == null) return;
        int validity = state[1] != 0 ? 1 : 0;
        if (validity != previewMaterialValidity) {
            Texture colorTexture = validity != 0 ? buildingPreviewBlueTexture : buildingPreviewRedTexture;
            buildingPreviewMaterialInstance.setParameter("previewColorMap", colorTexture, new TextureSampler());
            previewMaterialValidity = validity;
        }
        float c = (float) Math.cos(yaw), sn = (float) Math.sin(yaw);
        float[] m = buildingPreviewTransform;
        m[0]=c; m[1]=0; m[2]=sn; m[3]=0;
        m[4]=0; m[5]=1; m[6]=0; m[7]=0;
        m[8]=-sn; m[9]=0; m[10]=c; m[11]=0;
        m[12]=x; m[13]=baseY; m[14]=z; m[15]=1;
        int instance = engine.getTransformManager().getInstance(previewBuildingRender.entity);
        if (instance != 0) engine.getTransformManager().setTransform(instance, m);
    }

    private void destroyBuildingRender(int id) {
        BuildingRender render = buildingRenders.remove(id);
        if (render == null) return;
        try { scene.removeEntity(render.entity); } catch (Throwable ignored) { }
        try { engine.destroyEntity(render.entity); } catch (Throwable ignored) { }
        try { EntityManager.get().destroy(render.entity); } catch (Throwable ignored) { }
        try { engine.destroyVertexBuffer(render.vertices); } catch (Throwable ignored) { }
        try { engine.destroyIndexBuffer(render.indices); } catch (Throwable ignored) { }
    }

    private void destroyBuildingRenders() {
        for (Integer id : new ArrayList<>(buildingRenders.keySet())) {
            destroyBuildingRender(id);
        }
    }

    private void syncBuildingEntities(long frameTimeNanos) {
        if (frameTimeNanos - lastBuildingPollNanos < 250_000_000L) return;
        lastBuildingPollNanos = frameTimeNanos;
        int[] state = MainActivity.filamentBuildingState();
        if (state == null || state.length < 3 || state[0] != 0x52425531
                || state[1] != 4 || state[2] < 0 || state.length != 3 + state[2] * 13) return;
        // A state snapshot is not considered rendered merely because it was read.
        // If material setup or a transient Filament buffer upload failed, retry the
        // missing entity on the next poll instead of caching an invisible building.
        if (lastBuildingState != null && Arrays.equals(lastBuildingState, state)) {
            boolean allEntitiesPresent = true;
            for (int i = 0, at = 3; i < state[2]; i++, at += 13) {
                if (state[at] > 0 && !buildingRenders.containsKey(state[at])) {
                    allEntitiesPresent = false;
                    break;
                }
            }
            if (allEntitiesPresent) return;
        }

        // Reconcile by stable piece ID. Placing one new foundation must not tear down
        // and re-upload every existing building mesh on the Filament render thread.
        HashSet<Integer> presentIds = new HashSet<>(Math.max(16, state[2] * 2));
        for (int i = 0, at = 3; i < state[2]; i++, at += 13) {
            int id = state[at];
            if (id > 0) presentIds.add(id);
        }
        for (Integer existingId : new ArrayList<>(buildingRenders.keySet())) {
            if (!presentIds.contains(existingId)) destroyBuildingRender(existingId);
        }

        if (stoneBuildingMaterialInstance == null) {
            Log.e(TAG, "Stone building geometry is retained but material is unavailable; retrying on next poll");
            return;
        }
        for (int i = 0, at = 3; i < state[2]; i++, at += 13) {
            int id = state[at], type = state[at + 1];
            float x = Float.intBitsToFloat(state[at + 2]);
            float z = Float.intBitsToFloat(state[at + 3]);
            float yaw = Float.intBitsToFloat(state[at + 4]);
            float baseY = Float.intBitsToFloat(state[at + 5]);
            if (id <= 0 || type < 0 || type > 1 || !Float.isFinite(x)
                    || !Float.isFinite(z) || !Float.isFinite(yaw) || !Float.isFinite(baseY)) continue;
            if (!buildingRenders.containsKey(id)) {
                createStoneBuildingRender(id, type, x, z, yaw, baseY);
            }
        }
        // Cache only after attempting all currently missing building entities.
        // Failed mesh creation remains detectable because its ID is absent above.
        lastBuildingState = state.clone();
    }

    private long lastBuildingCullNanos;
    private float lastBuildingCullCameraX = Float.NaN;
    private float lastBuildingCullCameraY = Float.NaN;
    private float lastBuildingCullCameraZ = Float.NaN;
    private float lastBuildingCullForwardX = Float.NaN;
    private float lastBuildingCullForwardY = Float.NaN;
    private float lastBuildingCullForwardZ = Float.NaN;

    private void updateBuildingVisibility(float[] cameraState, long frameTimeNanos) {
        if (cameraState == null || cameraState.length < 11 || buildingRenders.isEmpty()) return;
        float eyeX = cameraState[0], eyeY = cameraState[1], eyeZ = cameraState[2];
        float fx = cameraState[3] - eyeX, fy = cameraState[4] - eyeY, fz = cameraState[5] - eyeZ;
        float fl = (float) Math.sqrt(fx * fx + fy * fy + fz * fz);
        if (fl < 1.0e-5f) return;
        fx /= fl; fy /= fl; fz /= fl;
        if (frameTimeNanos - lastBuildingCullNanos < 80_000_000L
                && Math.abs(eyeX-lastBuildingCullCameraX)<0.35f
                && Math.abs(eyeY-lastBuildingCullCameraY)<0.35f
                && Math.abs(eyeZ-lastBuildingCullCameraZ)<0.35f
                && fx*lastBuildingCullForwardX+fy*lastBuildingCullForwardY+fz*lastBuildingCullForwardZ>0.9995f) return;
        lastBuildingCullNanos = frameTimeNanos;
        lastBuildingCullCameraX=eyeX; lastBuildingCullCameraY=eyeY; lastBuildingCullCameraZ=eyeZ;
        lastBuildingCullForwardX=fx; lastBuildingCullForwardY=fy; lastBuildingCullForwardZ=fz;
        float ux=cameraState[8], uy=cameraState[9], uz=cameraState[10];
        float rx=fy*uz-fz*uy, ry=fz*ux-fx*uz, rz=fx*uy-fy*ux;
        float rl=(float)Math.sqrt(rx*rx+ry*ry+rz*rz);
        if(rl<1.0e-5f){rx=1.0f;ry=0.0f;rz=0.0f;}else{rx/=rl;ry/=rl;rz/=rl;}
        float vx=ry*fz-rz*fy, vy=rz*fx-rx*fz, vz=rx*fy-ry*fx;
        double halfVertical=Math.toRadians(Math.max(20.0,Math.min(100.0,Math.toDegrees(cameraState[6]))))*0.5;
        double tanV=Math.tan(halfVertical);
        double aspect=(double)Math.max(1,getWidth())/Math.max(1,getHeight());
        double tanH=tanV*aspect;
        final float maxDistance=150.0f;
        for(BuildingRender render:buildingRenders.values()){
            float dx=render.x-eyeX,dy=render.y-eyeY,dz=render.z-eyeZ;
            float distance2=dx*dx+dy*dy+dz*dz;
            boolean visible=distance2<=(maxDistance+render.radius)*(maxDistance+render.radius);
            if(visible){
                float forward=dx*fx+dy*fy+dz*fz;
                float side=Math.abs(dx*rx+dy*ry+dz*rz);
                float vertical=Math.abs(dx*vx+dy*vy+dz*vz);
                visible=forward>=-render.radius
                        && side<=Math.max(0.0f,forward)*tanH+render.radius
                        && vertical<=Math.max(0.0f,forward)*tanV+render.radius;
            }
            if(visible!=render.visible){
                if(visible)scene.addEntity(render.entity);else scene.removeEntity(render.entity);
                render.visible=visible;
            }
        }
    }

    private void createStoneBuildingRender(int id, int type, float x, float z, float yaw, float baseY) {
        createStoneBuildingRender(id, type, x, z, yaw, baseY, stoneBuildingMaterialInstance, true, false);
    }

    private void createStoneBuildingRender(int id, int type, float x, float z, float yaw, float baseY,
            MaterialInstance materialInstance, boolean persistent, boolean localSpace) {
        final float hx = 1.5f, hy = type == 0 ? 0.25f : 1.5f, hz = type == 0 ? 1.5f : 0.15f;
        final float c = (float)Math.cos(yaw), sn = (float)Math.sin(yaw);
        final float[][] normals = {{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
        final float[][][] corners = {
            {{-hx,-hy,hz},{hx,-hy,hz},{hx,hy,hz},{-hx,hy,hz}},
            {{hx,-hy,-hz},{-hx,-hy,-hz},{-hx,hy,-hz},{hx,hy,-hz}},
            {{hx,-hy,hz},{hx,-hy,-hz},{hx,hy,-hz},{hx,hy,hz}},
            {{-hx,-hy,-hz},{-hx,-hy,hz},{-hx,hy,hz},{-hx,hy,-hz}},
            {{-hx,hy,hz},{hx,hy,hz},{hx,hy,-hz},{-hx,hy,-hz}},
            {{-hx,-hy,-hz},{hx,-hy,-hz},{hx,-hy,hz},{-hx,-hy,hz}}
        };
        final float[] uv = {0,0, 3,0, 3,3, 0,3};
        ByteBuffer vertices = ByteBuffer.allocateDirect(24 * 9 * 4).order(ByteOrder.nativeOrder());
        ByteBuffer indices = ByteBuffer.allocateDirect(36 * 2).order(ByteOrder.nativeOrder());
        for (int face = 0; face < 6; face++) {
            float nx = normals[face][0], ny = normals[face][1], nz = normals[face][2];
            for (int v = 0; v < 4; v++) {
                float lx = corners[face][v][0], ly = corners[face][v][1], lz = corners[face][v][2];
                float wx = localSpace ? lx : x + lx * c - lz * sn;
                float wz = localSpace ? lz : z + lx * sn + lz * c;
                float wnX = localSpace ? nx : nx * c - nz * sn;
                float wnZ = localSpace ? nz : nx * sn + nz * c;
                float tx = corners[face][1][0] - corners[face][0][0];
                float tz = corners[face][1][2] - corners[face][0][2];
                float tl = (float)Math.sqrt(tx * tx + tz * tz);
                tx /= Math.max(1.0e-6f, tl); tz /= Math.max(1.0e-6f, tl);
                float wtX = localSpace ? tx : tx * c - tz * sn;
                float wtZ = localSpace ? tz : tx * sn + tz * c;
                float bx = corners[face][3][0] - corners[face][0][0];
                float bz = corners[face][3][2] - corners[face][0][2];
                float bl = (float)Math.sqrt(bx * bx + bz * bz);
                bx /= Math.max(1.0e-6f, bl); bz /= Math.max(1.0e-6f, bl);
                float wbX = localSpace ? bx : bx * c - bz * sn;
                float wbZ = localSpace ? bz : bx * sn + bz * c;
                float crossX = ny * wtZ - wnZ * 0.0f;
                float crossY = wnZ * wtX - wnX * wtZ;
                float crossZ = wnX * 0.0f - ny * wtX;
                float handedness = (crossX * 0.0f + crossY * 0.0f + crossZ * 0.0f);
                handedness = (crossX * wbX + crossY * 0.0f + crossZ * wbZ) >= 0.0f ? 1.0f : -1.0f;
                float bX = crossX * handedness, bY = crossY * handedness, bZ = crossZ * handedness;
                float m00=wtX,m01=bX,m02=wnX,m10=0.0f,m11=bY,m12=ny,m20=wtZ,m21=bZ,m22=wnZ;
                float qx,qy,qz,qw,trace=m00+m11+m22;
                if(trace>0.0f){float q= (float)Math.sqrt(trace+1.0f)*2.0f;qw=.25f*q;qx=(m21-m12)/q;qy=(m02-m20)/q;qz=(m10-m01)/q;}
                else if(m00>m11&&m00>m22){float q=(float)Math.sqrt(1.0f+m00-m11-m22)*2.0f;qw=(m21-m12)/q;qx=.25f*q;qy=(m01+m10)/q;qz=(m02+m20)/q;}
                else if(m11>m22){float q=(float)Math.sqrt(1.0f+m11-m00-m22)*2.0f;qw=(m02-m20)/q;qx=(m01+m10)/q;qy=.25f*q;qz=(m12+m21)/q;}
                else{float q=(float)Math.sqrt(1.0f+m22-m00-m11)*2.0f;qw=(m10-m01)/q;qx=(m02+m20)/q;qy=(m12+m21)/q;qz=.25f*q;}
                vertices.putFloat(wx).putFloat((localSpace ? 0.0f : baseY) + hy + ly).putFloat(wz);
                vertices.putFloat(qx).putFloat(qy).putFloat(qz).putFloat(qw);
                vertices.putFloat(uv[v * 2]).putFloat(uv[v * 2 + 1]);
            }
            int base = face * 4;
            indices.putShort((short)base).putShort((short)(base + 1)).putShort((short)(base + 2));
            indices.putShort((short)base).putShort((short)(base + 2)).putShort((short)(base + 3));
        }
        vertices.flip(); indices.flip();
        VertexBuffer vb = null; IndexBuffer ib = null; int entity = 0;
        try {
            vb = new VertexBuffer.Builder().vertexCount(24).bufferCount(1)
                    .attribute(VertexBuffer.VertexAttribute.POSITION, 0, VertexBuffer.AttributeType.FLOAT3, 0, 36)
                    .attribute(VertexBuffer.VertexAttribute.TANGENTS, 0, VertexBuffer.AttributeType.FLOAT4, 12, 36)
                    .attribute(VertexBuffer.VertexAttribute.UV0, 0, VertexBuffer.AttributeType.FLOAT2, 28, 36)
                    .build(engine);
            vb.setBufferAt(engine, 0, vertices);
            ib = new IndexBuffer.Builder().indexCount(36)
                    .bufferType(IndexBuffer.Builder.IndexType.USHORT).build(engine);
            ib.setBuffer(engine, indices);
            entity = EntityManager.get().create();
            if (localSpace) engine.getTransformManager().create(entity);
            new RenderableManager.Builder(1)
                    .boundingBox(localSpace ? new Box(0.0f, hy, 0.0f, hx, hy, hz)
                            : new Box(x, baseY + hy, z, hx + hz, hy, hx + hz))
                    .material(0, materialInstance)
                    .geometry(0, RenderableManager.PrimitiveType.TRIANGLES, vb, ib, 0, 36)
                    .castShadows(!localSpace).receiveShadows(!localSpace)
                    .build(engine, entity);
            scene.addEntity(entity);
            BuildingRender created = new BuildingRender(entity, vb, ib, localSpace ? 0.0f : x, localSpace ? 0.0f : baseY + hy, localSpace ? 0.0f : z, localSpace ? 0.0f : 2.2f);
            if (persistent) buildingRenders.put(id, created);
            else previewBuildingRender = created;
        } catch (Throwable error) {
            Log.e(TAG, "Stone building mesh creation failed id=" + id, error);
            if (entity != 0) { try { engine.destroyEntity(entity); } catch (Throwable ignored) { } try { EntityManager.get().destroy(entity); } catch (Throwable ignored) { } }
            if (vb != null) try { engine.destroyVertexBuffer(vb); } catch (Throwable ignored) { }
            if (ib != null) try { engine.destroyIndexBuffer(ib); } catch (Throwable ignored) { }
        }
    }

    private static float[] cross3(float ax, float ay, float az, float bx, float by, float bz) {
        return new float[]{ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
    }

    private static float[] normalize3(float x, float y, float z) {
        float length = (float) Math.sqrt(x * x + y * y + z * z);
        if (length < 1.0e-6f) return new float[]{0.0f, 1.0f, 0.0f};
        return new float[]{x / length, y / length, z / length};
    }

    private void clearBulletDecals() {
        for (BulletDecal decal : bulletDecals) {
            try { scene.removeEntity(decal.entity); } catch (Throwable ignored) { }
            try { engine.destroyEntity(decal.entity); } catch (Throwable ignored) { }
            try { EntityManager.get().destroy(decal.entity); } catch (Throwable ignored) { }
            try { engine.destroyVertexBuffer(decal.vertices); } catch (Throwable ignored) { }
            try { engine.destroyIndexBuffer(decal.indices); } catch (Throwable ignored) { }
        }
        bulletDecals.clear();
    }

    private void syncBulletDecals() {
        int revision = MainActivity.filamentBulletMarkRevision();
        if (revision == lastBulletMarkRevision) return;
        if (bulletDecalMaterialInstance == null || bulletDecalTexture == null) return;
        float[] marks = MainActivity.filamentBulletMarks();
        int previousRevision = lastBulletMarkRevision;
        lastBulletMarkRevision = revision;
        if (marks == null) {
            clearBulletDecals();
            return;
        }
        int count = Math.min(64, marks.length / 7);
        int existingCount = bulletDecals.size();
        int appendedCount = count - existingCount;
        long revisionDelta = previousRevision < 0 ? -1L : (long) revision - previousRevision;
        // A pure append leaves the existing Filament renderables untouched. If the
        // native ring evicted marks, was cleared, or reset, the revision delta differs
        // from the count growth and the full list is reconciled below.
        if (appendedCount > 0 && revisionDelta == appendedCount) {
            for (int i = existingCount; i < count; i++) {
                int at = i * 7;
                createBulletDecal(marks[at], marks[at + 1], marks[at + 2],
                        marks[at + 3], marks[at + 4], marks[at + 5], marks[at + 6]);
            }
            return;
        }
        clearBulletDecals();
        for (int i = 0; i < count; i++) {
            int at = i * 7;
            createBulletDecal(marks[at], marks[at + 1], marks[at + 2],
                    marks[at + 3], marks[at + 4], marks[at + 5], marks[at + 6]);
        }
    }

    private void createBulletDecal(float px, float py, float pz,
            float nx, float ny, float nz, float spin) {
        if (!Float.isFinite(px) || !Float.isFinite(py) || !Float.isFinite(pz)
                || !Float.isFinite(nx) || !Float.isFinite(ny) || !Float.isFinite(nz)
                || !Float.isFinite(spin)) return;
        float[] normal = normalize3(nx, ny, nz);
        float rx = Math.abs(normal[1]) < 0.9f ? 0.0f : 1.0f;
        float ry = Math.abs(normal[1]) < 0.9f ? 1.0f : 0.0f;
        float[] tangent = normalize3(
                ry * normal[2] - 0.0f * normal[1],
                0.0f * rx - rx * normal[2],
                rx * normal[1] - ry * normal[0]);
        float[] bitangent = cross3(normal[0], normal[1], normal[2],
                tangent[0], tangent[1], tangent[2]);
        float cs = (float) Math.cos(spin), sn = (float) Math.sin(spin);
        float tx = tangent[0] * cs + bitangent[0] * sn;
        float ty = tangent[1] * cs + bitangent[1] * sn;
        float tz = tangent[2] * cs + bitangent[2] * sn;
        float bx = bitangent[0] * cs - tangent[0] * sn;
        float by = bitangent[1] * cs - tangent[1] * sn;
        float bz = bitangent[2] * cs - tangent[2] * sn;

        final float halfSize = 0.055f;
        final float offset = 0.004f;
        float cx = px + normal[0] * offset, cy = py + normal[1] * offset, cz = pz + normal[2] * offset;
        float[][] corners = {
                {-1.0f, -1.0f, 0.0f, 1.0f},
                { 1.0f, -1.0f, 1.0f, 1.0f},
                { 1.0f,  1.0f, 1.0f, 0.0f},
                {-1.0f,  1.0f, 0.0f, 0.0f}
        };
        ByteBuffer vertexData = ByteBuffer.allocateDirect(4 * 5 * 4).order(ByteOrder.nativeOrder());
        float minX = Float.POSITIVE_INFINITY, minY = Float.POSITIVE_INFINITY, minZ = Float.POSITIVE_INFINITY;
        float maxX = Float.NEGATIVE_INFINITY, maxY = Float.NEGATIVE_INFINITY, maxZ = Float.NEGATIVE_INFINITY;
        for (float[] corner : corners) {
            float x = cx + (tx * corner[0] + bx * corner[1]) * halfSize;
            float y = cy + (ty * corner[0] + by * corner[1]) * halfSize;
            float z = cz + (tz * corner[0] + bz * corner[1]) * halfSize;
            vertexData.putFloat(x).putFloat(y).putFloat(z).putFloat(corner[2]).putFloat(corner[3]);
            minX = Math.min(minX, x); minY = Math.min(minY, y); minZ = Math.min(minZ, z);
            maxX = Math.max(maxX, x); maxY = Math.max(maxY, y); maxZ = Math.max(maxZ, z);
        }
        vertexData.flip();
        VertexBuffer vertexBuffer = null;
        IndexBuffer indexBuffer = null;
        int entity = 0;
        try {
            vertexBuffer = new VertexBuffer.Builder()
                    .vertexCount(4).bufferCount(1)
                    .attribute(VertexBuffer.VertexAttribute.POSITION, 0,
                            VertexBuffer.AttributeType.FLOAT3, 0, 20)
                    .attribute(VertexBuffer.VertexAttribute.UV0, 0,
                            VertexBuffer.AttributeType.FLOAT2, 12, 20)
                    .build(engine);
            vertexBuffer.setBufferAt(engine, 0, vertexData);
            ByteBuffer indexData = ByteBuffer.allocateDirect(12).order(ByteOrder.nativeOrder());
            indexData.putShort((short) 0).putShort((short) 1).putShort((short) 2)
                    .putShort((short) 0).putShort((short) 2).putShort((short) 3).flip();
            indexBuffer = new IndexBuffer.Builder().indexCount(6)
                    .bufferType(IndexBuffer.Builder.IndexType.USHORT).build(engine);
            indexBuffer.setBuffer(engine, indexData);
            entity = EntityManager.get().create();
            new RenderableManager.Builder(1)
                    .boundingBox(new Box((minX + maxX) * 0.5f, (minY + maxY) * 0.5f,
                            (minZ + maxZ) * 0.5f,
                            Math.max(0.01f, (maxX - minX) * 0.5f),
                            Math.max(0.01f, (maxY - minY) * 0.5f),
                            Math.max(0.01f, (maxZ - minZ) * 0.5f)))
                    .material(0, bulletDecalMaterialInstance)
                    .geometry(0, RenderableManager.PrimitiveType.TRIANGLES, vertexBuffer, indexBuffer, 0, 6)
                    .culling(false).castShadows(false).receiveShadows(false)
                    .build(engine, entity);
            scene.addEntity(entity);
            bulletDecals.add(new BulletDecal(entity, vertexBuffer, indexBuffer));
        } catch (Throwable error) {
            Log.w(TAG, "Unable to create one world-space bullet decal", error);
            if (entity != 0) {
                try { engine.destroyEntity(entity); } catch (Throwable ignored) { }
                try { EntityManager.get().destroy(entity); } catch (Throwable ignored) { }
            }
            if (vertexBuffer != null) try { engine.destroyVertexBuffer(vertexBuffer); } catch (Throwable ignored) { }
            if (indexBuffer != null) try { engine.destroyIndexBuffer(indexBuffer); } catch (Throwable ignored) { }
        }
    }

    private void loadGameScene() throws Exception {
        startupAssetBytesRead = 0L;
        startupAssetCount = 0;
        pendingResourceLabels.clear();
        recordStartupStage("scene_begin");
        // The unified host no longer creates the legacy GLSurfaceView renderer.
        // Initialize simulation/save state explicitly before terrain and world setup.
        activity.initializeNativeGameState();
        recordStartupStage("native_game_state_initialized");
        MainActivity.filamentPrepareTerrain();
        recordStartupStage("terrain_and_physics_prepared");
        activity.publishFilamentLoading(3, "正在初始化世界地形");
        FilamentAsset[] modelAssets = new FilamentAsset[PROP_FILES.length];
        // Scan source geometry for all world props before native world generation.
        // preparePropModels() consumes these CPU bounds / ground anchors; actual
        // Filament assets are created only after the generated world identifies active models.
        for (int i = 0; i < PROP_FILES.length; i++) {
            if (!ENABLE_IMPORTED_GLTF_MODELS || PROP_FILES[i] == null) continue;
            recordStartupStage("prop_scan_begin_" + i + "_" + PROP_NAMES[i]);
            Log.i(TAG, "World model scan begin [" + i + "]: " + PROP_FILES[i]);
            byte[] bytes = readAsset(PROP_FILES[i]);
            Log.i(TAG, "World model bytes read [" + i + "]: " + PROP_FILES[i]
                    + " (" + bytes.length + " bytes)");
            byte[] geometryScanBytes = bytes;
            final String quiverBase = "models/vegetation/quiver_tree/";
            if (i == 19) {
                byte[] quiverGeometryBuffer = readAsset(quiverBase + "quiver_tree_02.bin");
                geometryScanBytes = buildGeometryScanGlb(bytes, quiverGeometryBuffer);
            }
            recordStartupStage("prop_scan_parse_begin_" + i + "_" + PROP_NAMES[i]);
            boolean scanned = MainActivity.filamentScanModelGeometry(PROP_NAMES[i], geometryScanBytes);
            recordStartupStage("prop_scan_complete_" + i + "_" + PROP_NAMES[i]);
            Log.i(TAG, "World model scan " + (scanned ? "complete" : "failed")
                    + " [" + i + "]: " + PROP_FILES[i]
                    + " scanBytes=" + geometryScanBytes.length);
            if (!scanned) {
                if (isTreePropIndex(i)) {
                    throw new IllegalStateException("CPU-only tree geometry scan failed: " + PROP_FILES[i]);
                }
                // Non-tree fallback preserves the old Filament-bounds path for an unusual asset.
                FilamentAsset fallbackAsset = assetLoader.createAsset(ByteBuffer.wrap(bytes));
                if (fallbackAsset == null) {
                    throw new IllegalStateException("GLB geometry scan and Filament parse both failed: " + PROP_FILES[i]);
                }
                modelAssets[i] = fallbackAsset;
                ownedAssets.add(fallbackAsset);
                float[][] bounds = cachedAssetBounds(fallbackAsset);
                float[] center = bounds[0], half = bounds[1];
                MainActivity.filamentSetModelBounds(PROP_NAMES[i],
                        center[0] - half[0], center[1] - half[1], center[2] - half[2],
                        center[0] + half[0], center[1] + half[1], center[2] + half[2]);
                Log.w(TAG, "Using Filament parse fallback for CPU geometry scan: " + PROP_FILES[i]);
            }
        }
        recordStartupStage("all_prop_geometry_scanned");

        long seed = activity.getSharedPreferences("reactor_world", Context.MODE_PRIVATE).getLong("seed", 0L);
        if (seed == 0L) {
            seed = new java.security.SecureRandom().nextLong();
            if (seed == 0L) seed = 1L;
            activity.getSharedPreferences("reactor_world", Context.MODE_PRIVATE).edit().putLong("seed", seed).apply();
        }
        MainActivity.filamentSetWorldSeed(seed);
        activity.restorePersistentWorldState();
        float[] props = MainActivity.filamentWorldProps();
        int[] counts = new int[PROP_FILES.length];
        if (props != null) {
            for (int i = 0; i + 9 < props.length; i += 10) {
                int model = Math.round(props[i + 1]);
                if (model >= 0 && model < counts.length) counts[model]++;
            }
        }
        recordStartupStage("world_seed_and_save_restored");

        // Materialize only models that are actually present in this world.
        // Model 15 remains resident as the generic dropped-item fallback.
        final String quiverBase = "models/vegetation/quiver_tree/";
        for (int i = 0; i < PROP_FILES.length; i++) {
            if (!ENABLE_IMPORTED_GLTF_MODELS || PROP_FILES[i] == null) continue;
            if (counts[i] == 0 && i != 15) {
                FilamentAsset unused = modelAssets[i];
                if (unused != null) {
                    unused.releaseSourceData();
                    assetLoader.destroyAsset(unused);
                    ownedAssets.remove(unused);
                    modelAssets[i] = null;
                }
                Log.i(TAG, "Skipping unused world model before Filament asset creation: " + PROP_FILES[i]);
                continue;
            }
            FilamentAsset asset = modelAssets[i];
            if (asset == null) {
                byte[] bytes = readAsset(PROP_FILES[i]);
                asset = assetLoader.createAsset(ByteBuffer.wrap(bytes));
                if (asset == null) throw new IllegalStateException("Filament 无法解析模型：" + PROP_FILES[i]);
                modelAssets[i] = asset;
                ownedAssets.add(asset);
            }
            if (i == 19) {
                for (String uri : asset.getResourceUris()) {
                    byte[] resourceBytes = readAsset(quiverBase + uri);
                    if (resourceBytes == null) throw new IllegalStateException("Quiver Tree resource missing: " + uri);
                    resourceLoader.addResourceData(uri, ByteBuffer.wrap(resourceBytes));
                    Log.i(TAG, "Registered active Quiver Tree resource: " + uri
                            + " (" + resourceBytes.length + " bytes)");
                }
            }
            float[][] assetBounds = cachedAssetBounds(asset);
            float[] center = assetBounds[0], half = assetBounds[1];
            boolean boundsRegistered = MainActivity.filamentSetModelBounds(PROP_NAMES[i],
                    center[0] - half[0], center[1] - half[1], center[2] - half[2],
                    center[0] + half[0], center[1] + half[1], center[2] + half[2]);
            if (isTreePropIndex(i) && !boundsRegistered) {
                throw new IllegalStateException("Tree geometry metadata registration failed: " + PROP_FILES[i]);
            }
        }
        recordStartupStage("active_prop_models_materialized");
        // The first native world build used CPU-scanned bounds. Rebuild static
        // colliders now that active models have supplied their final Filament bounds.
        MainActivity.filamentRebuildWorldPhysics();
        recordStartupStage("world_colliders_rebuilt_with_final_bounds");
        if (ENABLE_IMPORTED_GLTF_MODELS) {
        for (int i = 0; i < ANIMAL_FILES.length; i++) {
            animalInstancePools[i] = new ArrayDeque<>();
            byte[] bytes = readAsset(ANIMAL_FILES[i]);
            FilamentAsset asset = assetLoader.createAsset(ByteBuffer.wrap(bytes));
            if (asset == null) throw new IllegalStateException("Filament 无法解析动物模型：" + ANIMAL_FILES[i]);
            animalAssets[i] = asset;
            ownedAssets.add(asset);
            queueResource(asset, java.util.Collections.emptyList(), "animal:" + ANIMAL_FILES[i]);
            float[] half = cachedAssetBounds(asset)[1];
            if (half == null || half.length < 3 || !(half[1] > 0.001f) || !Float.isFinite(half[1])) {
                throw new IllegalStateException("动物模型包围盒无效：" + ANIMAL_FILES[i]);
            }
        }
        recordStartupStage("animal_models_parsed");
        byte[] dropBytes = readAsset(DROP_FILE);
        animalDropAsset = assetLoader.createAsset(ByteBuffer.wrap(dropBytes));
        if (animalDropAsset == null) throw new IllegalStateException("Filament 无法解析动物掉落占位模型：" + DROP_FILE);
        ownedAssets.add(animalDropAsset);
        // Meat drops use the same gltfio lifetime rule: pre-create their reusable
        // instances before the resource loader releases the source hierarchy.
        FilamentInstance firstDropInstance = animalDropAsset.getInstance();
        if (firstDropInstance == null) throw new IllegalStateException("动物掉落实例不存在：" + DROP_FILE);
        animalDropInstancePool.addLast(firstDropInstance);
        ownedEntitySets.add(firstDropInstance.getEntities());
        disableShadowsForEntities(firstDropInstance.getEntities());
        for (int n = 1; n < 7; n++) {
            FilamentInstance extraDropInstance = assetLoader.createInstance(animalDropAsset);
            if (extraDropInstance == null) throw new IllegalStateException("动物掉落实例预分配失败：" + DROP_FILE + "，已分配=" + n);
            animalDropInstancePool.addLast(extraDropInstance);
            ownedEntitySets.add(extraDropInstance.getEntities());
            disableShadowsForEntities(extraDropInstance.getEntities());
        }
        queueResource(animalDropAsset, java.util.Collections.emptyList(), "animal_drop:" + DROP_FILE);

        // The native world currently spawns seven fixed animals (2 chickens, 2 pigeons,
        // 2 coyotes, 1 polar bear). Allocate every FilamentInstance BEFORE the async
        // ResourceLoader finishes: releaseSourceData() makes later createInstance()
        // calls invalid according to Filament's AssetLoader contract.
        int[] initialAnimalCounts = new int[ANIMAL_FILES.length];
        int initialAnimalCount = MainActivity.filamentAnimalStatesInto(animalStateBuffer);
        if (initialAnimalCount < 0) {
            animalStateBuffer = Arrays.copyOf(animalStateBuffer,
                    Math.max(-initialAnimalCount, animalStateBuffer.length / 9) * 9);
            initialAnimalCount = MainActivity.filamentAnimalStatesInto(animalStateBuffer);
        }
        if (initialAnimalCount > 0) {
            for (int i = 0; i < initialAnimalCount * 9; i += 9) {
                int species = Math.round(animalStateBuffer[i + 1]);
                if (species >= 0 && species < initialAnimalCounts.length) initialAnimalCounts[species]++;
            }
        }
        for (int species = 0; species < animalAssets.length; species++) {
            FilamentAsset asset = animalAssets[species];
            int requested = initialAnimalCounts[species];
            if (requested <= 0) continue;
            FilamentInstance primary = asset.getInstance();
            if (primary == null) {
                throw new IllegalStateException("Filament 动物主实例不存在：" + ANIMAL_FILES[species]
                        + "，entities=" + asset.getEntities().length);
            }
            animalInstancePools[species].addLast(primary);
            for (int n = 1; n < requested; n++) {
                FilamentInstance extra = assetLoader.createInstance(asset);
                if (extra == null) {
                    throw new IllegalStateException("Filament 动物预分配实例失败：" + ANIMAL_FILES[species]
                            + "，已分配=" + n + "，需要=" + requested);
                }
                animalInstancePools[species].addLast(extra);
            }
            Log.i(TAG, "Preallocated animal instances before source release: "
                    + ANIMAL_FILES[species] + " count=" + animalInstancePools[species].size());
        }

        recordStartupStage("animal_instances_preallocated");
        } else {
            Log.i(TAG, "Imported GLB/glTF animal and drop models disabled; simulation state retained without model rendering");
        }
        activity.publishFilamentLoading(10, "正在迁移原有地形");
        float[] terrainVertices = MainActivity.filamentTerrainVertices();
        int[] terrainIndices = MainActivity.filamentTerrainIndices();
        if (terrainVertices == null || terrainIndices == null || terrainVertices.length == 0 || terrainIndices.length == 0) {
            throw new IllegalStateException("原有地形数据不可用");
        }
        terrainVertexCountForLog = terrainVertices.length / 6;
        terrainTriangleCountForLog = terrainIndices.length / 3;
        byte[] terrainGlb = buildTerrainGlb(terrainVertices, terrainIndices);
        recordStartupStage("terrain_glb_built_" + terrainGlb.length + "_bytes");
        FilamentAsset terrain = assetLoader.createAsset(ByteBuffer.wrap(terrainGlb));
        if (terrain == null) throw new IllegalStateException("Filament 无法解析现有地形数据");
        terrainGlb = null;
        terrainVertices = null;
        terrainIndices = null;
        recordStartupStage("terrain_asset_parsed");
        int[] terrainEntities = terrain.getEntities();
        queueResource(terrain, java.util.Collections.singletonList(terrainEntities), "terrain:generated_world");
        ownedAssets.add(terrain);

        int total = PROP_FILES.length + 1;
        for (int model = 0; model < PROP_FILES.length; model++) {
            if (!ENABLE_IMPORTED_GLTF_MODELS) continue;
            FilamentAsset asset = modelAssets[model];
            if (asset == null) continue; // Reserved legacy model index; no asset is loaded.
            if (counts[model] == 0) {
                // Keep the generic dropped-item fallback model resident even before the drop system creates instances.
                if (model == 15) {
                    queueResource(asset, java.util.Collections.emptyList(), "world_prop_fallback:" + PROP_FILES[model]);
                } else {
                    // This model has no instances in the current world. Destroy its
                    // default Filament instance and GPU resources instead of retaining
                    // an unused asset for the entire game session.
                    asset.releaseSourceData();
                    assetLoader.destroyAsset(asset);
                    ownedAssets.remove(asset);
                    modelAssets[model] = null;
                }
                continue;
            }
            float[] modelHalf = cachedAssetBounds(asset)[1];
            ArrayList<FilamentInstance> instances = new ArrayList<>(counts[model]);
            instances.add(asset.getInstance());
            for (int i = 1; i < counts[model]; i++) {
                FilamentInstance instance = assetLoader.createInstance(asset);
                if (instance == null) break;
                instances.add(instance);
            }
            ArrayList<int[]> instanceEntitySets = new ArrayList<>();
            int instanceIndex = 0;
            for (int i = 0; i + 9 < props.length; i += 10) {
                if (Math.round(props[i + 1]) != model || instanceIndex >= instances.size()) continue;
                FilamentInstance instance = instances.get(instanceIndex++);
                setWorldTransform(instance.getRoot(), props[i + 2], props[i + 3], props[i + 4],
                        props[i + 5], props[i + 6], props[i + 7], props[i + 8], props[i + 9]);
                int[] instanceEntities = instance.getEntities();
                if (model == 9 || model == 10) {
                    disableShadowsForEntities(instanceEntities);
                }
                instanceEntitySets.add(instanceEntities);
                int propId = Math.round(props[i]);
                worldPropEntities.put(propId, instanceEntities);
                float radius = (float) Math.sqrt(modelHalf[0] * modelHalf[0] + modelHalf[2] * modelHalf[2]) * props[i + 6];
                final float maxDistance = 100.0f;
                worldPropCullData.put(propId, new float[]{props[i + 2], props[i + 4], radius, maxDistance});
                worldPropVisible.put(propId, true);
                if (isTreePropIndex(model)) {
                    // Trees share a conservative 24 m broad-phase cell, then retain
                    // the exact per-tree 100 m distance test in updateWorldPropVisibility.
                    long cellKey = treeCellKey(props[i + 2], props[i + 4]);
                    TreeCullCell cell = treeCullCells.computeIfAbsent(cellKey, key -> new TreeCullCell());
                    cell.add(propId, instanceEntities, props[i + 2], props[i + 4], radius);
                    treePropCellKeys.put(propId, cellKey);
                } else {
                    nonTreeWorldPropEntities.put(propId, instanceEntities);
                }
            }
            if (!instanceEntitySets.isEmpty()) {
                queueResource(asset, instanceEntitySets, "world_prop:" + PROP_FILES[model]);
            }
            activity.publishFilamentLoading(15 + (model + 1) * 6, "正在接入世界模型  " + (model + 1) + " / " + total);
        }

        for (TreeCullCell cell : treeCullCells.values()) cell.finishBuild();

        if (ENABLE_IMPORTED_GLTF_MODELS) {
        // Give each view model its own bounds-derived transform. The axe and pickaxe
        // have different authored origins and dimensions; sharing the pickaxe matrix
        // can place the axe outside the camera-space view.
        final String[] toolFiles = {"models/stone_pickaxe.glb", "models/stone_axe.glb"};
        final int cameraTransform = engine.getTransformManager().getInstance(cameraEntity);
        for (int tool = 0; tool < toolFiles.length; tool++) {
            byte[] toolBytes = readAsset(toolFiles[tool]);
            FilamentAsset toolAsset = assetLoader.createAsset(ByteBuffer.wrap(toolBytes));
            if (toolAsset == null) throw new IllegalStateException("Filament 无法解析初始工具模型：" + toolFiles[tool]);
            ownedAssets.add(toolAsset);
            FilamentInstance instance = toolAsset.getInstance();
            if (instance == null) throw new IllegalStateException("初始工具实例创建失败：" + toolFiles[tool]);
            stoneToolInstances[tool] = instance;
            int root = engine.getTransformManager().getInstance(instance.getRoot());
            engine.getTransformManager().setParent(root, cameraTransform);
            float[][] toolBounds = cachedAssetBounds(toolAsset);
            float[] center = toolBounds[0], half = toolBounds[1];
            float maxDimension = Math.max(half[0] * 2.0f,
                    Math.max(half[1] * 2.0f, half[2] * 2.0f));
            if (!(maxDimension > 0.001f) || !Float.isFinite(maxDimension)) {
                throw new IllegalStateException("初始工具模型包围盒无效：" + toolFiles[tool]);
            }
            float scale = 0.72f / maxDimension;
            float[] toolTransform;
            if (tool == 1) {
                // The authored axe is laid over on its side. Keep the existing
                // local-axis correction, then flip the complete axe 180 degrees
                // around the camera-space forward axis (screen-space upside down).
                // Translation is recomputed so the rotated model remains centered.
                toolTransform = new float[] {
                        -scale,0,0,0,
                        0,0,scale,0,
                        0,scale,0,0,
                        0.22f+center[0]*scale,-0.27f-center[2]*scale,
                        -0.54f-center[1]*scale,1
                };
            } else {
                toolTransform = new float[] {
                        scale,0,0,0,
                        0,scale,0,0,
                        0,0,scale,0,
                        0.22f-center[0]*scale,-0.27f-center[1]*scale,-0.54f-center[2]*scale,1
                };
            }
            if (tool == 1) {
                // After the 180-degree flip, rotate the axe 45 degrees to the right around its local up axis.
                android.opengl.Matrix.rotateM(toolTransform, 0, 45.0f, 0.0f, 1.0f, 0.0f);
            }
            engine.getTransformManager().setTransform(root, toolTransform);
            System.arraycopy(toolTransform, 0, stoneToolBaseTransforms[tool], 0, 16);
            disableShadowsForEntities(instance.getEntities());
            queueResource(toolAsset, java.util.Collections.singletonList(instance.getEntities()), "tool:" + toolFiles[tool]);
            Log.i(TAG, "Starting stone tool loaded: " + toolFiles[tool]
                    + " scale=" + scale + " center=" + Arrays.toString(center)
                    + " half=" + Arrays.toString(half));
        }

        byte[] rifleBytes = readAsset("models/ak47.glb");
        rifleAsset = assetLoader.createAsset(ByteBuffer.wrap(rifleBytes));
        if (rifleAsset == null) throw new IllegalStateException("Filament 无法解析 AK-47：models/ak47.glb");
        ownedAssets.add(rifleAsset);
        rifleInstance = rifleAsset.getInstance();
        if (rifleInstance == null) throw new IllegalStateException("AK-47 Filament 实例创建失败");
        int rifleRoot = engine.getTransformManager().getInstance(rifleInstance.getRoot());
        engine.getTransformManager().setParent(rifleRoot, cameraTransform);
        disableShadowsForEntities(rifleInstance.getEntities());
        queueResource(rifleAsset, java.util.Collections.singletonList(rifleInstance.getEntities()), "weapon:models/ak47.glb");
        cheatDropAssets[0]=modelAssets[0];cheatDropAssets[1]=modelAssets[1];cheatDropAssets[2]=modelAssets[2];cheatDropAssets[3]=animalDropAsset;cheatDropAssets[4]=animalAssets[0];cheatDropAssets[5]=animalAssets[2];cheatDropAssets[6]=animalAssets[1];cheatDropAssets[7]=animalAssets[3];cheatDropAssets[8]=rifleAsset;
        for(int model=0;model<CHEAT_DROP_MODEL_COUNT;model++){cheatDropPools[model]=new ArrayDeque<>();FilamentAsset dropAsset=cheatDropAssets[model];if(dropAsset==null)continue;for(int n=0;n<4;n++){FilamentInstance extra=assetLoader.createInstance(dropAsset);if(extra==null)throw new IllegalStateException("单机刷物品实例预分配失败：model="+model+" count="+n);cheatDropPools[model].addLast(extra);disableShadowsForEntities(extra.getEntities());}}
        Log.i(TAG, "AK-47 Filament view model loaded: models/ak47.glb");

        } else {
            Log.i(TAG, "Imported GLB/glTF equipment and cheat-drop models disabled; inventory and combat state remain active");
        }

        loadFilamentEnvironment();
        updateCameraProjection();
        recordStartupStage("all_scene_assets_prepared");
        activity.publishFilamentLoading(92, "正在上传地形与材质资源");
        nextResourceAssetIndex = 0;
        beginNextResourceLoad();
        recordStartupStage("resource_upload_started");
        Log.i(TAG, "Filament scene prepared: terrain vertices=" + terrainVertexCountForLog
                + ", terrain triangles=" + terrainTriangleCountForLog
                + ", world props=" + (props == null ? 0 : props.length / 10)
                + ", queued resources=" + pendingResourceAssets.size());
    }

    private void setWorldTransform(int root, float x, float y, float z, float yaw, float scale,
                                   float centerX, float minY, float centerZ) {
        float c = (float) Math.cos(yaw), s = (float) Math.sin(yaw);
        float tx = x - scale * (c * centerX + s * centerZ);
        float ty = y - scale * minY;
        float tz = z - scale * (-s * centerX + c * centerZ);
        float[] matrix = {
                c * scale, 0, -s * scale, 0,
                0, scale, 0, 0,
                s * scale, 0, c * scale, 0,
                tx, ty, tz, 1
        };
        engine.getTransformManager().setTransform(engine.getTransformManager().getInstance(root), matrix);
    }

    // gltfio creates a unique MaterialInstance for each FilamentInstance. Filament's
    // automatic instancing only batches identical geometry that also shares the exact
    // same MaterialInstance, so reuse the first tree's immutable material bindings.
    // Entity ordering is stable for instances created from the same GLB hierarchy.
    private int shareTreeMaterialInstances(List<FilamentInstance> instances) {
        if (instances == null || instances.size() < 2) return 0;
        RenderableManager renderables = engine.getRenderableManager();
        int[] templateEntities = instances.get(0).getEntities();
        MaterialInstance[][] templateMaterials = new MaterialInstance[templateEntities.length][];
        for (int i = 0; i < templateEntities.length; i++) {
            int entity = templateEntities[i];
            if (!renderables.hasComponent(entity)) continue;
            int renderable = renderables.getInstance(entity);
            int primitiveCount = renderables.getPrimitiveCount(renderable);
            MaterialInstance[] materials = new MaterialInstance[primitiveCount];
            for (int p = 0; p < primitiveCount; p++) {
                materials[p] = renderables.getMaterialInstanceAt(renderable, p);
            }
            templateMaterials[i] = materials;
        }

        int sharedBindings = 0;
        for (int instanceIndex = 1; instanceIndex < instances.size(); instanceIndex++) {
            int[] entities = instances.get(instanceIndex).getEntities();
            if (entities.length != templateEntities.length) {
                Log.w(TAG, "Tree instance hierarchy mismatch; skipping material sharing for instance " + instanceIndex);
                continue;
            }
            for (int i = 0; i < entities.length; i++) {
                MaterialInstance[] materials = templateMaterials[i];
                if (materials == null || !renderables.hasComponent(entities[i])) continue;
                int renderable = renderables.getInstance(entities[i]);
                if (renderables.getPrimitiveCount(renderable) != materials.length) continue;
                for (int p = 0; p < materials.length; p++) {
                    if (materials[p] != null) {
                        renderables.setMaterialInstanceAt(renderable, p, materials[p]);
                        sharedBindings++;
                    }
                }
            }
        }
        return sharedBindings;
    }

    private void disableShadowsForEntities(int[] entities) {
        RenderableManager renderables = engine.getRenderableManager();
        for (int entity : entities) {
            if (renderables.hasComponent(entity)) {
                renderables.setCastShadows(renderables.getInstance(entity), false);
            }
        }
    }

    private void syncSelectedStoneTool() {
        if (!resourcesReady || stoneToolInstances[0] == null || stoneToolInstances[1] == null || rifleInstance == null) return;
        int desired = Math.max(0, Math.min(2, MainActivity.filamentSelectedTool()));
        if (desired == selectedStoneTool) return;
        FilamentInstance next = desired == 2 ? rifleInstance : stoneToolInstances[desired];
        if (selectedStoneTool < 0) {
            // All three view models were attached by the resource loader.
            for (FilamentInstance tool : stoneToolInstances) scene.removeEntities(tool.getEntities());
            scene.removeEntities(rifleInstance.getEntities());
        } else if (weaponInstance != null) {
            scene.removeEntities(weaponInstance.getEntities());
        }
        selectedStoneTool = desired;
        weaponInstance = next;
        if (weaponVisible) scene.addEntities(next.getEntities());
        if (desired == 2) setWeaponTransform(0.0f);
        Log.i(TAG, "Selected equipment: " + (desired == 0 ? "stone pickaxe" : desired == 1 ? "stone axe" : "AK-47"));
    }

    private void updateStoneToolSwingAnimation(long frameTimeNanos) {
        if (!resourcesReady || weaponInstance == null || selectedStoneTool < 0 || selectedStoneTool > 1) return;
        int eventCount = MainActivity.filamentToolSwingEventCount();
        if (lastToolSwingEventCount < 0) {
            lastToolSwingEventCount = eventCount;
            return;
        }
        if (eventCount != lastToolSwingEventCount) {
            lastToolSwingEventCount = eventCount;
            toolSwingStartNanos = frameTimeNanos;
        }
        if (toolSwingStartNanos == 0L) return;
        float phase = Math.max(0.0f, Math.min(1.0f,
                (frameTimeNanos - toolSwingStartNanos) / 400_000_000.0f));
        float arc = (float) Math.sin(Math.PI * phase);
        float angle = arc * 1.08f;
        float roll = arc * 0.32f;
        float cx = (float) Math.cos(angle), sx = (float) Math.sin(angle);
        float cz = (float) Math.cos(roll), sz = (float) Math.sin(roll);
        float[] rotationX = stoneToolRotationX;
        rotationX[0]=1;rotationX[1]=0;rotationX[2]=0;rotationX[3]=0;
        rotationX[4]=0;rotationX[5]=cx;rotationX[6]=sx;rotationX[7]=0;
        rotationX[8]=0;rotationX[9]=-sx;rotationX[10]=cx;rotationX[11]=0;
        rotationX[12]=0;rotationX[13]=0;rotationX[14]=0;rotationX[15]=1;
        float[] rotationZ = stoneToolRotationZ;
        rotationZ[0]=cz;rotationZ[1]=sz;rotationZ[2]=0;rotationZ[3]=0;
        rotationZ[4]=-sz;rotationZ[5]=cz;rotationZ[6]=0;rotationZ[7]=0;
        rotationZ[8]=0;rotationZ[9]=0;rotationZ[10]=1;rotationZ[11]=0;
        rotationZ[12]=0;rotationZ[13]=0;rotationZ[14]=0;rotationZ[15]=1;
        multiplyTransforms(stoneToolDeltaTransform, rotationX, rotationZ);
        multiplyTransforms(stoneToolAnimatedTransform, stoneToolBaseTransforms[Math.max(0, Math.min(1, selectedStoneTool))], stoneToolDeltaTransform);
        engine.getTransformManager().setTransform(
                engine.getTransformManager().getInstance(weaponInstance.getRoot()),
                stoneToolAnimatedTransform);
        if (phase >= 1.0f) {
            toolSwingStartNanos = 0L;
            engine.getTransformManager().setTransform(
                    engine.getTransformManager().getInstance(weaponInstance.getRoot()),
                    stoneToolBaseTransforms[Math.max(0, Math.min(1, selectedStoneTool))]);
        }
    }

    private static void multiplyTransforms(float[] result, float[] left, float[] right) {
        for (int column = 0; column < 4; column++) {
            for (int row = 0; row < 4; row++) {
                float value = 0.0f;
                for (int k = 0; k < 4; k++) {
                    value += left[k * 4 + row] * right[column * 4 + k];
                }
                result[column * 4 + row] = value;
            }
        }
    }

        private void updateMuzzleLightTransform() {
        if (rifleInstance == null || muzzleLightEntity == 0) return;
        MainActivity.filamentWeaponTransformInto(weaponTransformBuffer);
        if (weaponTransformBuffer.length != 16) return;
        final float mx = .683f, my = .594f, mz = .002f;
        float[] m = weaponTransformBuffer;
        float x = m[0] * mx + m[4] * my + m[8] * mz + m[12];
        float y = m[1] * mx + m[5] * my + m[9] * mz + m[13];
        float z = m[2] * mx + m[6] * my + m[10] * mz + m[14];
        for (int i = 0; i < 16; i++) muzzleLightTransform[i] = 0.0f;
        muzzleLightTransform[0] = muzzleLightTransform[5] = muzzleLightTransform[10] = muzzleLightTransform[15] = 1.0f;
        muzzleLightTransform[12] = x; muzzleLightTransform[13] = y; muzzleLightTransform[14] = z;
        int transform = engine.getTransformManager().getInstance(muzzleLightEntity);
        if (transform != 0) engine.getTransformManager().setTransform(transform, muzzleLightTransform);
    }

    private void setWeaponTransform(float ignoredRecoil) {
        if (weaponInstance == null) return;
        MainActivity.filamentWeaponTransformInto(weaponTransformBuffer);
        float[] matrix = weaponTransformBuffer;
        if (matrix.length == 16) {
            engine.getTransformManager().setTransform(
                    engine.getTransformManager().getInstance(weaponInstance.getRoot()), matrix);
        }
    }


    private byte[] rgbaToPng(byte[] rgba) throws Exception {
        final int width = 512, height = 512;
        if (rgba == null || rgba.length != width * height * 4) {
            throw new IllegalStateException("原有地形贴图数据缺失");
        }
        int[] pixels = new int[width * height];
        for (int i = 0, p = 0; i < pixels.length; i++, p += 4) {
            pixels[i] = Color.argb(rgba[p + 3] & 255, rgba[p] & 255, rgba[p + 1] & 255, rgba[p + 2] & 255);
        }
        Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        bitmap.setPixels(pixels, 0, width, 0, 0, width, height);
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        bitmap.compress(Bitmap.CompressFormat.PNG, 100, output);
        bitmap.recycle();
        return output.toByteArray();
    }

    private static float terrainHash(float x, float z) {
        double value = Math.sin(x * 127.1 + z * 311.7) * 43758.5453;
        return (float) (value - Math.floor(value));
    }

    private static float terrainNoise(float x, float z) {
        float ix = (float) Math.floor(x), iz = (float) Math.floor(z);
        float fx = x - ix, fz = z - iz;
        fx = fx * fx * (3.0f - 2.0f * fx);
        fz = fz * fz * (3.0f - 2.0f * fz);
        float a = terrainHash(ix, iz), b = terrainHash(ix + 1.0f, iz);
        float d = terrainHash(ix, iz + 1.0f), e = terrainHash(ix + 1.0f, iz + 1.0f);
        return (a + (b - a) * fx) * (1.0f - fz)
                + (d + (e - d) * fx) * fz;
    }

    // Decode terrain maps directly from the APK at a bounded 1K working resolution.
    // This avoids retaining 25 MB+ source PNG byte arrays and embedding multi-4K images
    // in a temporary GLB, which previously caused a single ~75 MiB allocation at startup.
    private byte[] readTerrainTexture(String path) throws Exception {
        byte[] source = readAsset(path);
        BitmapFactory.Options bounds = new BitmapFactory.Options();
        bounds.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(source, 0, source.length, bounds);
        if (bounds.outWidth <= 0 || bounds.outHeight <= 0) {
            throw new IllegalStateException("地表贴图无法读取尺寸：" + path);
        }
        int sample = 1;
        while (Math.max(bounds.outWidth / sample, bounds.outHeight / sample) > 1024) sample <<= 1;
        BitmapFactory.Options options = new BitmapFactory.Options();
        options.inSampleSize = sample;
        options.inPreferredConfig = Bitmap.Config.ARGB_8888;
        Bitmap bitmap = BitmapFactory.decodeByteArray(source, 0, source.length, options);
        if (bitmap == null) throw new IllegalStateException("地表贴图解码失败：" + path);
        try (ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (!bitmap.compress(Bitmap.CompressFormat.PNG, 100, output)) {
                throw new IllegalStateException("地表贴图压缩失败：" + path);
            }
            return output.toByteArray();
        } finally {
            bitmap.recycle();
        }
    }

    private byte[] buildTerrainGlb(float[] vertices, int[] indices) throws Exception {
        if (vertices.length % 6 != 0) throw new IllegalArgumentException("地形顶点数据长度错误");
        int vertexCount = vertices.length / 6;
        long vertexBytesLong = (long) vertexCount * 48L, indexBytesLong = (long) indices.length * 4L;
        if (vertexBytesLong > Integer.MAX_VALUE || indexBytesLong > Integer.MAX_VALUE) throw new IllegalArgumentException("地形网格超出 GLB 单块缓冲区上限");
        int vertexBytes = (int) vertexBytesLong, indexBytes = (int) indexBytesLong;
        float minX = Float.MAX_VALUE, minY = Float.MAX_VALUE, minZ = Float.MAX_VALUE;
        float maxX = -Float.MAX_VALUE, maxY = -Float.MAX_VALUE, maxZ = -Float.MAX_VALUE;
        for (int i = 0; i < vertices.length; i += 6) {
            minX = Math.min(minX, vertices[i]); maxX = Math.max(maxX, vertices[i]);
            minY = Math.min(minY, vertices[i + 1]); maxY = Math.max(maxY, vertices[i + 1]);
            minZ = Math.min(minZ, vertices[i + 2]); maxZ = Math.max(maxZ, vertices[i + 2]);
        }
        byte[][] images = new byte[3][];
        images[0] = readTerrainTexture("environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png");
        images[1] = readTerrainTexture("environment/terrain/rocky_terrain_02/rocky_terrain_02_nor_gl_2k.png");
        images[2] = readTerrainTexture("environment/terrain/rocky_terrain_02/rocky_terrain_02_arm_2k.png");
        for (int i = 0; i < images.length; i++) {
            if (images[i] == null || images[i].length < 24 || (images[i][0] & 255) != 0x89
                    || images[i][1] != 0x50 || images[i][2] != 0x4e || images[i][3] != 0x47) {
                throw new IllegalStateException("默认地表 PBR 贴图缺失或 PNG 无效，索引：" + i);
            }
        }
        int[] imageOffsets = new int[images.length];
        long binLengthLong = (long) vertexBytes + indexBytes;
        for (int i = 0; i < images.length; i++) {
            binLengthLong = (binLengthLong + 3L) & ~3L;
            if (binLengthLong > Integer.MAX_VALUE) throw new IllegalArgumentException("地形 GLB 数据过大");
            imageOffsets[i] = (int) binLengthLong;
            binLengthLong += images[i].length;
        }
        // glTF buffer.byteLength excludes the GLB BIN chunk's final 4-byte padding.
        if (binLengthLong > Integer.MAX_VALUE) throw new IllegalArgumentException("地形 GLB 数据过大");
        int binLength = (int) binLengthLong;

        StringBuilder views = new StringBuilder();
        views.append("{\"buffer\":0,\"byteOffset\":0,\"byteLength\":").append(vertexBytes)
                .append(",\"byteStride\":48,\"target\":34962},")
                .append("{\"buffer\":0,\"byteOffset\":").append(vertexBytes)
                .append(",\"byteLength\":").append(indexBytes).append(",\"target\":34963}");
        for (int i = 0; i < images.length; i++) views.append(",{\"buffer\":0,\"byteOffset\":")
                .append(imageOffsets[i]).append(",\"byteLength\":").append(images[i].length).append("}");
        StringBuilder imageJson = new StringBuilder(), textures = new StringBuilder();
        for (int i = 0; i < images.length; i++) {
            if (i > 0) { imageJson.append(','); textures.append(','); }
            imageJson.append("{\"bufferView\":").append(i + 2).append(",\"mimeType\":\"image/png\"}");
            textures.append("{\"sampler\":0,\"source\":").append(i).append("}");
        }
        String json = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"ReactorNativeFPS terrain migration\"},"
                + "\"buffers\":[{\"byteLength\":" + binLength + "}],"
                + "\"bufferViews\":[" + views + "],"
                + "\"accessors\":["
                + "{\"bufferView\":0,\"byteOffset\":0,\"componentType\":5126,\"count\":" + vertexCount
                + ",\"type\":\"VEC3\",\"min\":[" + minX + "," + minY + "," + minZ + "],\"max\":[" + maxX + "," + maxY + "," + maxZ + "]},"
                + "{\"bufferView\":0,\"byteOffset\":12,\"componentType\":5126,\"count\":" + vertexCount + ",\"type\":\"VEC3\"},"
                + "{\"bufferView\":0,\"byteOffset\":24,\"componentType\":5126,\"count\":" + vertexCount + ",\"type\":\"VEC2\"},"
                + "{\"bufferView\":0,\"byteOffset\":32,\"componentType\":5126,\"count\":" + vertexCount + ",\"type\":\"VEC4\"},"
                + "{\"bufferView\":1,\"componentType\":5125,\"count\":" + indices.length + ",\"type\":\"SCALAR\"}],"
                + "\"images\":[" + imageJson + "],"
                + "\"samplers\":[{\"magFilter\":9729,\"minFilter\":9987,\"wrapS\":10497,\"wrapT\":10497}],"
                + "\"textures\":[" + textures + "],"
                + "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0},\"metallicRoughnessTexture\":{\"index\":2},\"metallicFactor\":0.0,\"roughnessFactor\":1.0},\"normalTexture\":{\"index\":1},\"occlusionTexture\":{\"index\":2}}],"
                + "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2,\"COLOR_0\":3},\"indices\":4,\"material\":0}]}],"
                + "\"nodes\":[{\"mesh\":0}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
        byte[] jsonBytes = json.getBytes(StandardCharsets.UTF_8);
        long jsonPaddedLong = ((long) jsonBytes.length + 3L) & ~3L, binPaddedLong = ((long) binLength + 3L) & ~3L;
        long totalLong = 12L + 8L + jsonPaddedLong + 8L + binPaddedLong;
        if (totalLong > Integer.MAX_VALUE) throw new IllegalArgumentException("地形 GLB 超出 Java ByteBuffer 上限");
        int jsonPadded = (int) jsonPaddedLong, binPadded = (int) binPaddedLong, total = (int) totalLong;
        // Single final GLB allocation avoids temporary vertex/index buffers, binary
        // ByteArrayOutputStream, toByteArray copy, and a separate BIN byte array.
        ByteBuffer glb = ByteBuffer.allocate(total).order(ByteOrder.LITTLE_ENDIAN);
        glb.putInt(0x46546C67).putInt(2).putInt(total);
        glb.putInt(jsonPadded).putInt(0x4E4F534A).put(jsonBytes);
        while (glb.position() < 20 + jsonPadded) glb.put((byte) 0x20);
        glb.putInt(binPadded).putInt(0x004E4942);
        int binStart = glb.position();
        for (int i = 0; i < vertices.length; i += 6) {
            glb.putFloat(vertices[i]).putFloat(vertices[i + 1]).putFloat(vertices[i + 2]);
            glb.putFloat(vertices[i + 3]).putFloat(vertices[i + 4]).putFloat(vertices[i + 5]);
            glb.putFloat(vertices[i] * 0.28f).putFloat(vertices[i + 2] * 0.28f);
            float broad = terrainNoise(vertices[i] * 0.065f + 17.0f, vertices[i + 2] * 0.065f - 9.0f);
            float patch = terrainNoise(vertices[i] * 0.19f - 31.0f, vertices[i + 2] * 0.19f + 23.0f);
            float tint = 0.94f + broad * 0.09f + patch * 0.025f;
            glb.putFloat(tint * 1.01f).putFloat(tint).putFloat(tint * 0.98f).putFloat(1.0f);
        }
        for (int value : indices) glb.putInt(value);
        for (int i = 0; i < images.length; i++) {
            while (((glb.position() - binStart) & 3) != 0) glb.put((byte) 0);
            if (glb.position() - binStart != imageOffsets[i]) throw new IllegalStateException("地形 GLB 图像偏移计算不一致：" + i);
            glb.put(images[i]); images[i] = null;
        }
        while (glb.position() - binStart < binPadded) glb.put((byte) 0);
        if (glb.position() != total) throw new IllegalStateException("地形 GLB 最终长度不一致");
        return glb.array();
    }

    private void loadFilamentEnvironment() {
        try {
            byte[] iblBytes = readAsset("filament/ibl/ibl_ibl.ktx");
            byte[] skyBytes = readAsset("filament/ibl/ibl_skybox.ktx");
            KTX1Loader.IndirectLightBundle ibl = KTX1Loader.INSTANCE.createIndirectLight(
                    engine, ByteBuffer.wrap(iblBytes), new KTX1Loader.Options());
            KTX1Loader.SkyboxBundle sky = KTX1Loader.INSTANCE.createSkybox(
                    engine, ByteBuffer.wrap(skyBytes), new KTX1Loader.Options());
            if (ibl.getIndirectLight() == null || sky.getSkybox() == null) {
                throw new IllegalStateException("Filament KTX 环境资源无效");
            }
            if (skybox != null) engine.destroySkybox(skybox);
            indirectLight = ibl.getIndirectLight();
            // The loaded IBL intensity also drives the environment skybox in Filament.
            // Restore a brighter ambient fill while keeping the authored HDRI and sun intact.
            indirectLight.setIntensity(45000.0f);
            iblCubemap = ibl.getCubemap();
            skybox = sky.getSkybox();
            skyboxCubemap = sky.getCubemap();
            scene.setIndirectLight(indirectLight);
            scene.setSkybox(skybox);
            Log.i(TAG, "Kloofendal HDRI IBL and skybox loaded through Filament KTX1Loader");
        } catch (Throwable error) {
            Log.e(TAG, "Filament HDRI IBL loading failed; keeping neutral skybox", error);
        }
    }

    private void updateCameraProjection() {
        if (camera == null || getWidth() <= 0 || getHeight() <= 0) return;
        MainActivity.filamentCameraStateInto(cameraStateBuffer);
        double fov = Math.toDegrees(cameraStateBuffer[6]);
        double projectionAspect = (double) getWidth() / getHeight();
        camera.setProjection(fov, projectionAspect, 0.08, 700.0, Camera.Fov.VERTICAL);
        lastProjectionFov = fov;
        lastProjectionAspect = projectionAspect;
    }


    private void queueResource(FilamentAsset asset, List<int[]> entities, String label) {
        if (asset == null) throw new IllegalArgumentException("Cannot queue a null Filament asset: " + label);
        pendingResourceAssets.add(asset);
        pendingEntitySets.add(entities);
        pendingResourceLabels.add(label);
    }

    private void beginNextResourceLoad() {
        if (nextResourceAssetIndex >= pendingResourceAssets.size()) {
            if (resourceLoader != null) resourceLoader.evictResourceData();
            resourcesReady = true;
            recordStartupStage("all_resources_uploaded");
            Log.i(TAG, "All critical Filament resources uploaded: "
                    + nextResourceAssetIndex + "/" + pendingResourceAssets.size());
            activity.publishFilamentLoading(100, "Filament 主场景已加载");
            return;
        }
        FilamentAsset asset = pendingResourceAssets.get(nextResourceAssetIndex);
        String label = pendingResourceLabels.get(nextResourceAssetIndex);
        if (!resourceLoader.asyncBeginLoad(asset)) {
            throw new IllegalStateException("关键 Filament 资源异步加载无法启动："
                    + label + " (index " + nextResourceAssetIndex + ")");
        }
        asyncResourceLoadInFlight = true;
        Log.i(TAG, "Started critical Filament resource load "
                + (nextResourceAssetIndex + 1) + "/" + pendingResourceAssets.size()
                + ": " + label);
        recordStartupStage("resource_begin_" + nextResourceAssetIndex + "_" + label);
    }

    private void forgetOwnedEntitySet(int[] entities) {
        if (entities == null) return;
        Iterator<int[]> iterator = ownedEntitySets.iterator();
        while (iterator.hasNext()) {
            if (Arrays.equals(iterator.next(), entities)) iterator.remove();
        }
    }

    private void syncCollectedWorldProps() {
        int pickupEvents = MainActivity.filamentPickupEventCount();
        if (pickupEvents == lastPickupEvent || !resourcesReady) return;
        lastPickupEvent = pickupEvents;
        float[] remaining = MainActivity.filamentWorldProps();
        HashSet<Integer> activeIds = new HashSet<>();
        if (remaining != null) {
            for (int i = 0; i + 9 < remaining.length; i += 10) {
                activeIds.add(Math.round(remaining[i]));
            }
        }
        Iterator<Map.Entry<Integer, int[]>> iterator = worldPropEntities.entrySet().iterator();
        while (iterator.hasNext()) {
            Map.Entry<Integer, int[]> entry = iterator.next();
            if (!activeIds.contains(entry.getKey())) {
                scene.removeEntities(entry.getValue());
                forgetOwnedEntitySet(entry.getValue());
                worldPropCullData.remove(entry.getKey());
                worldPropVisible.remove(entry.getKey());
                nonTreeWorldPropEntities.remove(entry.getKey());
                Long cellKey = treePropCellKeys.remove(entry.getKey());
                if (cellKey != null) {
                    TreeCullCell cell = treeCullCells.get(cellKey);
                    if (cell != null) {
                        cell.remove(entry.getKey());
                        if (cell.isEmpty()) treeCullCells.remove(cellKey);
                    }
                }
                iterator.remove();
            }
        }
    }

    private float[][] cachedAssetBounds(FilamentAsset asset) {
        float[][] bounds = assetBoundsCache.get(asset);
        if (bounds == null) {
            Box box = asset.getBoundingBox();
            bounds = new float[][]{box.getCenter(), box.getHalfExtent()};
            assetBoundsCache.put(asset, bounds);
        }
        return bounds;
    }

    private final Map<Integer, Integer> animalSpeciesById = new HashMap<>();

    private void syncAnimalEntities(float deltaSeconds) {
        if (!ENABLE_IMPORTED_GLTF_MODELS || !resourcesReady || animalAssets[0] == null) return;
        int animalCount = MainActivity.filamentAnimalStatesInto(animalStateBuffer);
        if (animalCount < 0) {
            animalStateBuffer = Arrays.copyOf(animalStateBuffer, Math.max(-animalCount, animalStateBuffer.length / 9) * 9);
            animalCount = MainActivity.filamentAnimalStatesInto(animalStateBuffer);
        }
        HashSet<Integer> activeAnimals = activeAnimalIds; activeAnimals.clear();
        if (animalCount > 0) {
            for (int i = 0; i < animalCount * 9; i += 9) {
                int id = Math.round(animalStateBuffer[i]), species = Math.round(animalStateBuffer[i + 1]);
                if (species < 0 || species >= animalAssets.length) continue;
                activeAnimals.add(id);
                animalSpeciesById.put(id, species);
                FilamentInstance instance = animalInstances.get(id);
                if (instance == null) {
                    // Reuse an instance allocated while the source hierarchy was still
                    // available; createInstance() is forbidden after releaseSourceData().
                    instance = animalInstancePools[species].pollFirst();
                    if (instance == null) {
                        Log.e(TAG, "No preallocated animal instance available: " + ANIMAL_FILES[species]
                                + " active=" + animalInstances.size() + " pool=" + animalInstancePools[species].size());
                        continue;
                    }
                    animalInstances.put(id, instance);
                    int[] entities = instance.getEntities();
                    scene.addEntities(entities);
                    ownedEntitySets.add(entities);
                    disableShadowsForEntities(entities);
                    Animator animator = instance.getAnimator();
                    if (animator != null && animator.getAnimationCount() > 0) {
                        animalAnimators.put(id, animator);
                        animalAnimationTimes.put(id, 0.0f);
                        Log.i(TAG, "Animal GLB animation enabled: " + ANIMAL_FILES[species]
                                + " clips=" + animator.getAnimationCount()
                                + " duration=" + animator.getAnimationDuration(0));
                    } else {
                        Log.w(TAG, "Animal GLB has no playable animation clip: " + ANIMAL_FILES[species]);
                    }
                }
                Animator animator = animalAnimators.get(id);
                if (animator != null) {
                    float duration = animator.getAnimationDuration(0);
                    float speed = Math.max(0.1f, Math.min(3.0f, animalStateBuffer[i + 8]));
                    float time = animalAnimationTimes.getOrDefault(id, 0.0f) + deltaSeconds * speed;
                    if (duration > 0.0f) time %= duration;
                    animator.applyAnimation(0, time);
                    animator.updateBoneMatrices();
                    animalAnimationTimes.put(id, time);
                }
                float[][] animalBounds = cachedAssetBounds(animalAssets[species]);
                float[] center = animalBounds[0], half = animalBounds[1];
                float targetHeight = species == 0 ? 0.72f : (species == 1 ? 0.42f : (species == 2 ? 1.05f : 1.65f));
                float scale = targetHeight / Math.max(0.001f, half[1] * 2.0f);
                setWorldTransform(instance.getRoot(), animalStateBuffer[i + 2], animalStateBuffer[i + 3], animalStateBuffer[i + 4],
                        animalStateBuffer[i + 5], scale, center[0], center[1] - half[1], center[2]);
            }
        }
        Iterator<Map.Entry<Integer, FilamentInstance>> animalIterator = animalInstances.entrySet().iterator();
        while (animalIterator.hasNext()) {
            Map.Entry<Integer, FilamentInstance> entry = animalIterator.next();
            if (!activeAnimals.contains(entry.getKey())) {
                int[] entities = entry.getValue().getEntities();
                scene.removeEntities(entities);
                forgetOwnedEntitySet(entities);
                animalAnimators.remove(entry.getKey());
                animalAnimationTimes.remove(entry.getKey());
                int species = animalSpeciesById.getOrDefault(entry.getKey(), -1);
                if (species >= 0 && species < animalInstancePools.length) {
                    animalInstancePools[species].addLast(entry.getValue());
                }
                animalSpeciesById.remove(entry.getKey());
                animalIterator.remove();
            }
        }
        int dropCount = MainActivity.filamentAnimalDropStatesInto(animalDropStateBuffer);
        if (dropCount < 0) {
            animalDropStateBuffer = Arrays.copyOf(animalDropStateBuffer, Math.max(-dropCount, animalDropStateBuffer.length / 5) * 5);
            dropCount = MainActivity.filamentAnimalDropStatesInto(animalDropStateBuffer);
        }
        HashSet<Integer> activeDrops = activeAnimalDropIds; activeDrops.clear();
        if (dropCount > 0) {
            for (int i = 0; i < dropCount * 5; i += 5) {
                int id = Math.round(animalDropStateBuffer[i]);
                activeDrops.add(id);
                FilamentInstance instance = animalDropInstances.get(id);
                if (instance == null) {
                    instance = animalDropInstancePool.pollFirst();
                    if (instance == null) {
                        Log.e(TAG, "No preallocated meat-drop instance available; active drops=" + animalDropInstances.size());
                        continue;
                    }
                    animalDropInstances.put(id, instance);
                    scene.addEntities(instance.getEntities());
                }
                float[][] dropBounds = cachedAssetBounds(animalDropAsset);
                float[] center = dropBounds[0], half = dropBounds[1];
                float scale = 0.24f / Math.max(0.001f, Math.max(half[0] * 2f, Math.max(half[1] * 2f, half[2] * 2f)));
                setWorldTransform(instance.getRoot(), animalDropStateBuffer[i + 1], animalDropStateBuffer[i + 2] + 0.06f, animalDropStateBuffer[i + 3],
                        0f, scale, center[0], center[1] - half[1], center[2]);
            }
        }
        Iterator<Map.Entry<Integer, FilamentInstance>> dropIterator = animalDropInstances.entrySet().iterator();
        while (dropIterator.hasNext()) {
            Map.Entry<Integer, FilamentInstance> entry = dropIterator.next();
            if (!activeDrops.contains(entry.getKey())) {
                scene.removeEntities(entry.getValue().getEntities());
                animalDropInstancePool.addLast(entry.getValue());
                dropIterator.remove();
            }
        }
        int cheatDropCount = MainActivity.filamentCheatDropStatesInto(cheatDropStateBuffer);
        if (cheatDropCount < 0) {
            cheatDropStateBuffer = Arrays.copyOf(cheatDropStateBuffer, Math.max(-cheatDropCount, cheatDropStateBuffer.length / 7) * 7);
            cheatDropCount = MainActivity.filamentCheatDropStatesInto(cheatDropStateBuffer);
        }
        HashSet<Integer> activeCheatDrops = activeCheatDropIds; activeCheatDrops.clear();
        if (cheatDropCount > 0) {
            for (int i = 0; i < cheatDropCount * 7; i += 7) {
                int id = Math.round(cheatDropStateBuffer[i]), model = Math.round(cheatDropStateBuffer[i + 1]);
                if (model < 0 || model >= CHEAT_DROP_MODEL_COUNT || cheatDropAssets[model] == null) continue;
                activeCheatDrops.add(id);
                FilamentInstance instance = cheatDropInstances.get(id);
                if (instance == null) {
                    instance = cheatDropPools[model].pollFirst();
                    if (instance == null) { Log.e(TAG, "刷出物品实例池已满：model=" + model); continue; }
                    cheatDropInstances.put(id, instance);cheatDropModelById.put(id, model);
                    scene.addEntities(instance.getEntities());ownedEntitySets.add(instance.getEntities());
                }
                float[][] cheatDropBounds = cachedAssetBounds(cheatDropAssets[model]);
                float[] center = cheatDropBounds[0], half = cheatDropBounds[1];
                float targetHeight = model==0?0.92f:model==1?0.52f:model==2?0.68f:model==3?0.24f:model==4?0.72f:model==5?1.05f:model==6?0.42f:model==7?1.65f:0.28f;
                float scale = targetHeight / Math.max(0.001f, half[1] * 2.0f);
                setWorldTransform(instance.getRoot(), cheatDropStateBuffer[i + 2], cheatDropStateBuffer[i + 3], cheatDropStateBuffer[i + 4],
                        cheatDropStateBuffer[i + 5], scale, center[0], center[1] - half[1], center[2]);
            }
        }
        Iterator<Map.Entry<Integer, FilamentInstance>> cheatDropIterator = cheatDropInstances.entrySet().iterator();
        while (cheatDropIterator.hasNext()) {
            Map.Entry<Integer, FilamentInstance> entry = cheatDropIterator.next();
            if (!activeCheatDrops.contains(entry.getKey())) {
                scene.removeEntities(entry.getValue().getEntities());forgetOwnedEntitySet(entry.getValue().getEntities());
                Integer model=cheatDropModelById.remove(entry.getKey());if(model!=null)cheatDropPools[model].addLast(entry.getValue());
                cheatDropIterator.remove();
            }
        }
    }

    private boolean isWorldPropBoundsVisible(float[] bounds, float eyeX, float eyeZ) {
        final float dx = bounds[0] - eyeX, dz = bounds[1] - eyeZ;
        // The culling boundary is the model origin at exactly 100 m for every
        // world prop; object size and camera direction do not extend or shrink it.
        return dx * dx + dz * dz <= WORLD_MODEL_DRAW_DISTANCE_SQUARED;
    }

    // Tree visibility is distance-only: never remove foliage just because it is
    // outside the camera frustum. Cells are only a conservative distance broad phase.
    // Each tree then uses an exact 100 m horizontal center-distance test.
    private void updateWorldPropVisibility(float[] cameraState) {
        if (!resourcesReady || cameraState == null || cameraState.length < 7 || worldPropEntities.isEmpty()) return;
        final long cullStartNanos = System.nanoTime();
        int visibleTrees = 0;
        int totalTrees = 0;
        int sceneTransitions = 0;
        final float eyeX = cameraState[0], eyeZ = cameraState[2];

        for (TreeCullCell cell : treeCullCells.values()) {
            if (cell.bounds == null || cell.entities.length == 0) continue;
            final float cellDx = cell.bounds[0] - eyeX;
            final float cellDz = cell.bounds[1] - eyeZ;
            final float cellReach = WORLD_MODEL_DRAW_DISTANCE + cell.bounds[2];
            final boolean cellWithinDistance =
                    cellDx * cellDx + cellDz * cellDz <= cellReach * cellReach;
            if (!cellWithinDistance) {
                if (cell.visible) {
                    scene.removeEntities(cell.entities);
                    sceneTransitions++;
                    // A newly hidden cell must publish the per-tree hidden state
                    // once. Rewriting boxed Boolean entries every frame creates
                    // avoidable work and garbage for every distant foliage cell.
                    for (int i = 0; i < cell.propVisible.size(); i++) {
                        cell.propVisible.set(i, false);
                    }
                }
                cell.visible = false;
                totalTrees += cell.propVisible.size();
                continue;
            }
            cell.visible = true;
            for (int i = 0; i < cell.entitySets.size(); i++) {
                float[] treeBounds = cell.propBounds.get(i);
                float treeDx = treeBounds[0] - eyeX;
                float treeDz = treeBounds[1] - eyeZ;
                final float maxDistance = WORLD_MODEL_DRAW_DISTANCE;
                boolean visible = treeDx * treeDx + treeDz * treeDz <= WORLD_MODEL_DRAW_DISTANCE_SQUARED;
                boolean wasVisible = cell.propVisible.get(i);
                totalTrees++;
                if (visible) visibleTrees++;
                if (visible != wasVisible) {
                    if (visible) scene.addEntities(cell.entitySets.get(i));
                    else scene.removeEntities(cell.entitySets.get(i));
                    cell.propVisible.set(i, visible);
                    sceneTransitions++;
                }
            }
        }

        // Every world model uses the same 100 m horizontal distance rule.
        // Do not frustum-cull objects inside this radius: off-screen and edge-of-screen
        // objects remain resident until they pass the distance boundary.
        for (Map.Entry<Integer, int[]> entry : nonTreeWorldPropEntities.entrySet()) {
            float[] bounds = worldPropCullData.get(entry.getKey());
            if (bounds == null) continue;
            boolean visible = isWorldPropBoundsVisible(bounds, eyeX, eyeZ);
            boolean wasVisible = Boolean.TRUE.equals(worldPropVisible.get(entry.getKey()));
            if (visible != wasVisible) {
                if (visible) scene.addEntities(entry.getValue());
                else scene.removeEntities(entry.getValue());
                worldPropVisible.put(entry.getKey(), visible);
            }
        }
        lastVisibleTreeCount = visibleTrees;
        lastTotalTreeCount = totalTrees;
        lastTreeCullTransitions = sceneTransitions;
        treeCullTransitionsTotal += sceneTransitions;
        long cullElapsedNanos = System.nanoTime() - cullStartNanos;
        lastTreeCullFrameNanos = cullElapsedNanos;
        treeCullNanosTotal += cullElapsedNanos;
        treeCullNanosMax = Math.max(treeCullNanosMax, cullElapsedNanos);
    }

    // Serialize frame work with surface teardown and Activity shutdown. Removing a
    // Choreographer callback does not wait for a callback that is already executing.
    private synchronized boolean renderFrame(long frameTimeNanos) {
        if (swapChain == null || renderer == null || filamentView == null) return false;
        // Choreographer is the actual frame scheduler and follows the display's vsync.
        // This does not force 120 FPS: the delivered rate depends on the device/display.
        if (!resourcesReady && resourceLoader != null && nextResourceAssetIndex < pendingResourceAssets.size()) {
            resourceLoader.asyncUpdateLoad();
            float progress = resourceLoader.asyncGetLoadProgress();
            if (!Float.isFinite(progress) || progress < 0.0f || progress > 1.0001f) {
                throw new IllegalStateException("Filament resource progress invalid for "
                        + pendingResourceLabels.get(nextResourceAssetIndex) + ": " + progress);
            }
            if (progress >= 1.0f) {
                // Source glTF data must remain alive until ResourceLoader finishes all
                // async decoding / upload work. Releasing it immediately after
                // asyncBeginLoad can invalidate data still consumed by the loader.
                String completedLabel = pendingResourceLabels.get(nextResourceAssetIndex);
                pendingResourceAssets.get(nextResourceAssetIndex).releaseSourceData();
                asyncResourceLoadInFlight = false;
                Log.i(TAG, "Completed critical Filament resource "
                        + (nextResourceAssetIndex + 1) + "/" + pendingResourceAssets.size()
                        + ": " + completedLabel);
                recordStartupStage("resource_complete_" + nextResourceAssetIndex + "_" + completedLabel);
                List<int[]> readySets = pendingEntitySets.get(nextResourceAssetIndex);
                for (int[] entities : readySets) {
                    boolean shouldAttach = true;
                    for (FilamentInstance toolInstance : stoneToolInstances) {
                        if (toolInstance != null && Arrays.equals(entities, toolInstance.getEntities())) {
                            shouldAttach = weaponVisible;
                            break;
                        }
                    }
                    if (shouldAttach) scene.addEntities(entities);
                    ownedEntitySets.add(entities);
                }
                nextResourceAssetIndex++;
                beginNextResourceLoad();
            } else {
                float overall = (nextResourceAssetIndex + Math.max(0.0f, progress))
                        / Math.max(1, pendingResourceAssets.size());
                activity.publishFilamentLoading(92 + (int) (overall * 8.0f),
                        "正在上传模型和材质资源  " + (nextResourceAssetIndex + 1) + " / " + pendingResourceAssets.size());
            }
        }
        float deltaSeconds = lastSimulationFrameNanos == 0L ? (1.0f / 60.0f)
                : Math.max(0.0f, Math.min(0.10f, (frameTimeNanos - lastSimulationFrameNanos) / 1_000_000_000.0f));
        lastSimulationFrameNanos = frameTimeNanos;
        lastSimulationPhaseNanos=lastWorldSyncPhaseNanos=lastTreeCullFrameNanos=lastRenderSubmitPhaseNanos=0L;
        long simulationStartNanos=System.nanoTime();
        long audioEventState = MainActivity.filamentSimulationTick(deltaSeconds);
        activity.savePersistentStateIfDue();
        lastSimulationPhaseNanos=System.nanoTime()-simulationStartNanos;
        activity.pollFilamentAudio(audioEventState);
        long renderSubmitStartNanos=System.nanoTime();
        boolean frameStarted = renderer.beginFrame(swapChain, frameTimeNanos);
        if (!frameStarted) {
            lastWorldSyncPhaseNanos = 0L;
            lastTreeCullFrameNanos = 0L;
            lastRenderSubmitPhaseNanos = 0L;
            activity.pollAudio(audioEventState);
            return false;
        }
        float renderDeltaSeconds = lastSuccessfulRenderFrameNanos == 0L ? deltaSeconds
                : Math.max(0.0f, Math.min(0.10f,
                (frameTimeNanos - lastSuccessfulRenderFrameNanos) / 1_000_000_000.0f));
        lastSuccessfulRenderFrameNanos = frameTimeNanos;
        long worldSyncStartNanos=System.nanoTime();
        long phaseStartNanos = worldSyncStartNanos;
        syncBulletDecals();
        syncCollectedWorldProps();
        long propsPhaseNanos = System.nanoTime() - phaseStartNanos;
        phaseStartNanos = System.nanoTime();
        syncBuildingEntities(frameTimeNanos);
        updateBuildingPreview();
        long buildingPhaseNanos = System.nanoTime() - phaseStartNanos;
        phaseStartNanos = System.nanoTime();
        syncAnimalEntities(renderDeltaSeconds);
        long animalPhaseNanos = System.nanoTime() - phaseStartNanos;
        phaseStartNanos = System.nanoTime();
        syncSelectedStoneTool();
        if (selectedStoneTool == 2) {
            setWeaponTransform(0.0f);
            updateMuzzleLightTransform();
        }
        updateStoneToolSwingAnimation(frameTimeNanos);
        if (lastTargetPollNanos == 0L || frameTimeNanos - lastTargetPollNanos >= 100_000_000L) {
            lastTargetPollNanos = frameTimeNanos;
            activity.publishFilamentTargetProp(MainActivity.filamentTargetProp());
        }
        MainActivity.filamentCameraStateInto(cameraStateBuffer);
        float[] state = cameraStateBuffer;
        activity.publishRenderedCameraState(state);
        if (state.length >= 7) {
            if (state.length >= 8) {
                boolean showFirstPersonViewModel = state[7] < 0.5f;
                if (showFirstPersonViewModel != weaponVisible) {
                    if (weaponInstance != null) {
                        if (showFirstPersonViewModel) scene.addEntities(weaponInstance.getEntities());
                        else scene.removeEntities(weaponInstance.getEntities());
                    }
                    weaponVisible = showFirstPersonViewModel;
                }
            }
            camera.lookAt(state[0], state[1], state[2], state[3], state[4], state[5], state[8], state[9], state[10]);
            double fov = Math.toDegrees(state[6]);
            double projectionAspect = (double) Math.max(1, getWidth()) / Math.max(1, getHeight());
            if (Math.abs(fov - lastProjectionFov) > 0.01
                    || Math.abs(projectionAspect - lastProjectionAspect) > 0.0001) {
                camera.setProjection(fov, projectionAspect, 0.08, 700.0, Camera.Fov.VERTICAL);
                lastProjectionFov = fov;
                lastProjectionAspect = projectionAspect;
            }
        }
        long playerPhaseNanos = System.nanoTime() - phaseStartNanos;
        lastWorldSyncPhaseNanos = System.nanoTime() - worldSyncStartNanos;
        worldPropsSyncNanosTotal += propsPhaseNanos;
        worldPropsSyncNanosMax = Math.max(worldPropsSyncNanosMax, propsPhaseNanos);
        buildingSyncNanosTotal += buildingPhaseNanos;
        buildingSyncNanosMax = Math.max(buildingSyncNanosMax, buildingPhaseNanos);
        animalSyncNanosTotal += animalPhaseNanos;
        animalSyncNanosMax = Math.max(animalSyncNanosMax, animalPhaseNanos);
        playerSyncNanosTotal += playerPhaseNanos;
        playerSyncNanosMax = Math.max(playerSyncNanosMax, playerPhaseNanos);
        long visibilityStartNanos = System.nanoTime();
        updateWorldPropVisibility(state);
        updateBuildingVisibility(state, frameTimeNanos);
        lastTreeCullFrameNanos = System.nanoTime() - visibilityStartNanos;
        // Do not call AssetLoader.gc() while the scene is alive.
        // Filament's asset GC can invalidate Animator handles that are still reachable
        // through retained FilamentInstance objects; renderFrame() must never query
        // an Animator after its owning asset has been collected. All assets are retained
        // in ownedAssets and explicitly destroyed during destroyFilament().
        int shotEvents = (int) audioEventState;
        if (shotEvents != lastShotEvent) {
            lastShotEvent = shotEvents;
            if (weaponVisible) {
                muzzleFlashRemaining = 0.055f;
                engine.getLightManager().setIntensity(engine.getLightManager().getInstance(muzzleLightEntity), 9000.0f);
            }
        }
        if (muzzleFlashRemaining > 0.0f) {
            muzzleFlashRemaining -= renderDeltaSeconds;
            if (muzzleFlashRemaining <= 0.0f) {
                engine.getLightManager().setIntensity(engine.getLightManager().getInstance(muzzleLightEntity), 0.0f);
            }
        }
        // Do not query Filament Animator handles from world-prop instances here.
        // Some imported assets can lose their owning Asset during resource teardown /
        // reload; even getAnimator() then throws "Using Animator on destroyed asset".
        // World props are intentionally rendered in their authored static pose until
        // animation ownership is managed by a dedicated, lifetime-safe runtime.
        renderSubmitStartNanos = System.nanoTime();
        renderer.render(filamentView);
        // The C++ cheat UI is rendered by CheatOverlayView on its own transparent GLES surface.
        renderer.endFrame();
        if (!firstFramePublished) {
            firstFramePublished = true;
            recordStartupStage("first_game_frame_rendered");
            activity.runOnUiThread(() -> activity.publishFilamentFirstFrame());
            Log.i(TAG, "First Filament frame presented");
        }
        lastRenderSubmitPhaseNanos=System.nanoTime()-renderSubmitStartNanos;
            // GPU timing is asynchronous; sample the preallocated history periodically
            // instead of querying it on every frame or blocking for GPU completion.
            if (++gpuTimingSampleFrames >= 60 && gpuFrameInfoHistory != null) {
                gpuTimingSampleFrames = 0;
                int historyCount = renderer.getFrameInfoHistory(gpuFrameInfoHistory);
                long gpuTotalNanos = 0L;
                long gpuMaxNanos = 0L;
                int gpuValidFrames = 0;
                int gpuPendingFrames = 0;
                for (int i = 0; i < historyCount; i++) {
                    long gpuNanos = gpuFrameInfoHistory[i].denoisedGpuFrameDuration;
                    if (gpuNanos == Renderer.FrameInfo.PENDING) {
                        gpuPendingFrames++;
                    } else if (gpuNanos > 0L) {
                        gpuTotalNanos += gpuNanos;
                        gpuMaxNanos = Math.max(gpuMaxNanos, gpuNanos);
                        gpuValidFrames++;
                    }
                }
                Log.i(TAG, String.format(Locale.US,
                        "GPU timing: valid=%d pending=%d avg=%.2fms max=%.2fms gpuBehind=%s",
                        gpuValidFrames, gpuPendingFrames,
                        gpuValidFrames > 0 ? gpuTotalNanos / (double) gpuValidFrames / 1.0e6 : 0.0,
                        gpuMaxNanos / 1.0e6, renderer.hasGpuFallenBehind()));
            }
        activity.pollAudio(audioEventState);
        return frameStarted;
    }

    void touch(int id, int action, float x, float y, int width, int height) {
        if (shuttingDown) return;
        int safeWidth = Math.max(1, width), safeHeight = Math.max(1, height);
        renderHandler.post(() -> {
            if (!shuttingDown) MainActivity.filamentTouch(id, action, x, y, safeWidth, safeHeight);
        });
    }
    void touchExternal(int id, int action, float x, float y) {
        touch(id, action, x, y, getWidth(), getHeight());
    }
    void setBuildingPreviewType(int type) {
        if (shuttingDown) return;
        final int safeType = type >= 0 && type <= 1 ? type : -1;
        renderHandler.post(() -> {
            if (shuttingDown) return;
            buildingPreviewType = safeType;
            if (safeType < 0) destroyBuildingPreview();
        });
    }

    void rotateBuilding() {
        if (shuttingDown) return;
        renderHandler.post(() -> { if (!shuttingDown) MainActivity.filamentRotateBuilding(); });
    }

    void placeBuilding(int type) {
        if (shuttingDown || type < 0 || type > 1 || buildingPlacementPending) return;
        buildingPlacementPending = true;
        // Capture the exact visible preview on the render thread. The worker never
        // reads camera/player state while simulation is advancing.
        if (!renderHandler.post(() -> {
            if (shuttingDown) { buildingPlacementPending = false; return; }
            int[] preview = MainActivity.filamentBuildingPreview(type);
            if (preview == null || preview.length != 9 || preview[0] != 0x52425031
                    || preview[1] == 0 || preview[2] != type) {
                buildingPlacementPending = false;
                activity.runOnUiThread(() -> android.widget.Toast.makeText(activity,
                        "无法放置：地形、支撑或占地条件不满足",
                        android.widget.Toast.LENGTH_SHORT).show());
                return;
            }
            final float x = Float.intBitsToFloat(preview[4]);
            final float z = Float.intBitsToFloat(preview[5]);
            final float yaw = Float.intBitsToFloat(preview[6]);
            final float baseY = Float.intBitsToFloat(preview[7]);
            final int supportId = preview[8];
            buildingPlacementHandler.post(() -> {
                boolean placed = false;
                try {
                    placed = MainActivity.filamentCommitBuildingPlacement(
                            type, x, z, yaw, baseY, supportId);
                } catch (Throwable error) {
                    Log.e(TAG, "Asynchronous building placement failed", error);
                }
                final boolean result = placed;
                renderHandler.post(() -> {
                    buildingPlacementPending = false;
                    if (shuttingDown) return;
                    activity.runOnUiThread(() -> android.widget.Toast.makeText(activity,
                            result ? (type == 0 ? "石地基已放置" : "石墙已放置")
                                    : "放置失败：支撑状态已变化或碰撞体创建失败",
                            android.widget.Toast.LENGTH_SHORT).show());
                });
            });
        })) {
            buildingPlacementPending = false;
        }
    }

    void control(int id, boolean down) {
        if (shuttingDown) return;
        renderHandler.post(() -> { if (!shuttingDown) MainActivity.filamentControl(id, down); });
    }
    int[] hudStats() { return MainActivity.filamentHudStats(); }
    void hudStatsInto(int[] out) { MainActivity.filamentHudStatsInto(out); }
    int shotEventCount() { return MainActivity.filamentShotEventCount(); }
    void releaseTouches() {
        if (shuttingDown) return;
        renderHandler.post(() -> { if (!shuttingDown) MainActivity.filamentReleaseTouches(); });
    }
    void onPause() {
        if (shuttingDown) return;
        renderHandler.post(() -> {
            resumed = false;
            lastRenderedFrameNanos = 0L;
            lastSimulationFrameNanos = 0L;
            lastSuccessfulRenderFrameNanos = 0L;
            PerformanceMonitor.resetFrameClock();
            if (renderChoreographer != null) renderChoreographer.removeFrameCallback(frameCallback);
            MainActivity.filamentReleaseTouches();
        });
    }

    void savePersistentState(boolean durable) {
        if (shuttingDown) return;
        CountDownLatch saved = new CountDownLatch(1);
        if (!renderHandler.post(() -> {
            try { activity.savePersistentStateNow(durable); }
            finally { saved.countDown(); }
        })) return;
        boolean interrupted = false;
        try {
            if (!saved.await(2, java.util.concurrent.TimeUnit.SECONDS))
                Log.e(TAG, "Timed out waiting for render-thread save snapshot");
        } catch (InterruptedException error) {
            interrupted = true;
            Log.w(TAG, "Interrupted while waiting for render-thread save snapshot", error);
        }
        if (interrupted) Thread.currentThread().interrupt();
    }

    void onResume() {
        if (shuttingDown) return;
        renderHandler.post(() -> {
            if (shuttingDown || resumed) return;
            resumed = true;
            lastRenderedFrameNanos = 0L;
            lastSimulationFrameNanos = 0L;
            lastSuccessfulRenderFrameNanos = 0L;
            PerformanceMonitor.resetFrameClock();
            if (swapChain != null && !frameFailureLatched && renderChoreographer != null) {
                renderChoreographer.postFrameCallback(frameCallback);
            }
        });
    }

    void shutdown() {
        if (shuttingDown) return;
        shuttingDown = true;
        buildingPlacementThread.quitSafely();
        if (uiHelper != null) uiHelper.detach();
        CountDownLatch destroyed = new CountDownLatch(1);
        if (!renderHandler.post(() -> {
            try {
                destroyFilament();
            } finally {
                destroyed.countDown();
                renderThread.quitSafely();
            }
        })) {
            renderThread.quitSafely();
            return;
        }
        boolean interrupted = false;
        while (true) {
            try {
                destroyed.await();
                break;
            } catch (InterruptedException ignored) {
                interrupted = true;
            }
        }
        if (interrupted) Thread.currentThread().interrupt();
    }

    // Surface events, frame submission, and Filament destruction are serialized on this render thread.
    private synchronized void destroyFilament() {
        resumed = false;
        if (renderChoreographer != null) renderChoreographer.removeFrameCallback(frameCallback);
        if (engine == null) return;
        try {
            if (engine != null) {
                // Stop asynchronous decoder jobs before destroying any asset they may
                // still reference. The old order destroyed assets first and cancelled
                // the loader afterward, leaving a teardown race on surface detachment.
                if (resourceLoader != null && asyncResourceLoadInFlight) {
                    String cancelledLabel = nextResourceAssetIndex < pendingResourceLabels.size()
                            ? pendingResourceLabels.get(nextResourceAssetIndex) : "unknown";
                    Log.i(TAG, "Cancelling in-flight Filament resource before asset teardown: "
                            + cancelledLabel);
                    // Filament 1.75.0 asyncCancelLoad waits for decoder jobs and flushes
                    // the Engine. Keep this before destroyAsset / ResourceLoader teardown.
                    resourceLoader.asyncCancelLoad();
                    asyncResourceLoadInFlight = false;
                    Log.i(TAG, "Filament async resource cancellation completed");
                }
                clearBulletDecals();
                destroyBuildingRenders();
                destroyBuildingPreview();
                for (int[] entities : ownedEntitySets) {
                    try { scene.removeEntities(entities); } catch (Throwable ignored) { }
                }
                ownedEntitySets.clear();
                weaponInstance = null;
                rifleInstance = null;
                for (FilamentAsset asset : ownedAssets) {
                    try { assetLoader.destroyAsset(asset); } catch (Throwable ignored) { }
                }
                ownedAssets.clear();
                if (resourceLoader != null) resourceLoader.destroy();
                if (assetLoader != null) assetLoader.destroy();
                if (materialProvider != null) materialProvider.destroy();
                if (bulletDecalMaterialInstance != null) engine.destroyMaterialInstance(bulletDecalMaterialInstance);
                if (bulletDecalMaterial != null) engine.destroyMaterial(bulletDecalMaterial);
                if (bulletDecalTexture != null) engine.destroyTexture(bulletDecalTexture);
                if (buildingPreviewMaterialInstance != null) engine.destroyMaterialInstance(buildingPreviewMaterialInstance);
                if (buildingPreviewMaterial != null) engine.destroyMaterial(buildingPreviewMaterial);
                if (buildingPreviewBlueTexture != null) engine.destroyTexture(buildingPreviewBlueTexture);
                if (buildingPreviewRedTexture != null) engine.destroyTexture(buildingPreviewRedTexture);
                buildingPreviewMaterialInstance = null; buildingPreviewMaterial = null;
                buildingPreviewBlueTexture = null; buildingPreviewRedTexture = null;
                if (stoneBuildingMaterialInstance != null) engine.destroyMaterialInstance(stoneBuildingMaterialInstance);
                if (stoneBuildingMaterial != null) engine.destroyMaterial(stoneBuildingMaterial);
                if (stoneBaseColorTexture != null) engine.destroyTexture(stoneBaseColorTexture);
                if (stoneArmTexture != null) engine.destroyTexture(stoneArmTexture);
                if (stoneAoTexture != null) engine.destroyTexture(stoneAoTexture);
                bulletDecalMaterialInstance = null; bulletDecalMaterial = null; bulletDecalTexture = null;
                if (indirectLight != null) engine.destroyIndirectLight(indirectLight);
                if (iblCubemap != null) engine.destroyTexture(iblCubemap);
                if (skybox != null) engine.destroySkybox(skybox);
                if (skyboxCubemap != null) engine.destroyTexture(skyboxCubemap);
                if (filamentView != null) {
                    filamentView.setColorGrading(null);
                    engine.destroyView(filamentView);
                }
                if (colorGrading != null) engine.destroyColorGrading(colorGrading);
                colorGrading = null;
                if (scene != null) engine.destroyScene(scene);
                if (renderer != null) engine.destroyRenderer(renderer);
                if (camera != null) engine.destroyCameraComponent(cameraEntity);
                if (sunLightEntity != 0) {
                    engine.destroyEntity(sunLightEntity);
                    EntityManager.get().destroy(sunLightEntity);
                    sunLightEntity = 0;
                }
                if (muzzleLightEntity != 0) {
                    engine.destroyEntity(muzzleLightEntity);
                    EntityManager.get().destroy(muzzleLightEntity);
                    muzzleLightEntity = 0;
                }
                if (cameraEntity != 0) {
                    EntityManager.get().destroy(cameraEntity);
                    cameraEntity = 0;
                }
                if (swapChain != null) engine.destroySwapChain(swapChain);
                engine.destroy();
                engine = null;
                renderer = null;
                scene = null;
                filamentView = null;
                camera = null;
                swapChain = null;
                resourceLoader = null;
                assetLoader = null;
                materialProvider = null;
                indirectLight = null;
                iblCubemap = null;
                skybox = null;
                skyboxCubemap = null;
            }
        } catch (Throwable error) {
            Log.w(TAG, "Filament cleanup incomplete", error);
        }
    }
}
