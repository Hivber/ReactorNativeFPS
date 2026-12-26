package com.terracore.reactor;

import android.app.Activity;
import android.os.Bundle;
import android.view.Choreographer;
import android.view.Gravity;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.net.Uri;
import android.content.Intent;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.graphics.Color;
import android.graphics.Typeface;
import android.util.Log;

import com.google.android.filament.Engine;
import com.google.android.filament.EntityManager;
import com.google.android.filament.LightManager;
import com.google.android.filament.android.UiHelper;
import com.google.android.filament.utils.ModelViewer;
import com.google.android.filament.utils.Manipulator;
import com.google.android.filament.utils.Float3;
import com.google.android.filament.utils.Utils;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Locale;

/**
 * Filament model preview for GLB and static VRM assets, with optional VRMA retargeting and Spring Bone.
 */
public final class FilamentPreviewActivity extends Activity {
    private static final String TAG = "FilamentPreview";
    private static final String[] MODEL_IDS = {"m1911", "barrel"};
    private static final String[] MODEL_FILES = {"models/m1911.glb", "models/barrel.glb"};
    private static final int REQUEST_IMPORT_MODEL = 4107;
    private static final int REQUEST_IMPORT_VRMA = 4108;
    private static final int MAX_IMPORT_BYTES = 128 * 1024 * 1024;

    static { Utils.init(); }

    private SurfaceView surfaceView;
    private ModelViewer viewer;
    private TextView status;
    private int selectedModel = 0;
    private boolean resumed = false;
    private boolean destroyed = false;
    private boolean filamentResourcesReleased = false;
    private int[] previewLights = new int[0];
    private com.google.android.filament.Skybox previewSkybox;
    private long animationStartNanos = 0L;
    private long lastSpringFrameNanos = 0L;
    private byte[] importedVrmBytes;
    private VRMSpringBoneRuntime springBoneRuntime;
    private VRMAPlaybackRuntime vrmaRuntime;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (destroyed || !resumed || viewer == null) return;
            try {
                if (animationStartNanos == 0L) animationStartNanos = frameTimeNanos;
                float seconds = (frameTimeNanos - animationStartNanos) / 1_000_000_000f;
                float delta = lastSpringFrameNanos == 0L ? 1.0f / 60.0f
                        : Math.max(0.0f, Math.min(0.10f, (frameTimeNanos - lastSpringFrameNanos) / 1_000_000_000f));
                lastSpringFrameNanos = frameTimeNanos;
                if (vrmaRuntime != null) {
                    vrmaRuntime.update(seconds, true);
                } else if (importedVrmBytes == null && viewer.getAnimator() != null && viewer.getAnimator().getAnimationCount() > 0) {
                    viewer.getAnimator().applyAnimation(0, seconds);
                    viewer.getAnimator().updateBoneMatrices();
                }
                if (springBoneRuntime != null && vrmaRuntime != null) springBoneRuntime.update(delta);
                viewer.render(frameTimeNanos);
            } catch (Throwable error) {
                Log.e(TAG, "GLB preview frame failed", error);
                status.setText("渲染错误: " + error.getClass().getSimpleName());
                resumed = false;
                return;
            }
            Choreographer.getInstance().postFrameCallback(this);
        }
    };

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);

        FrameLayout root = new FrameLayout(this);
        surfaceView = new SurfaceView(this);
        // Register before ModelViewer: detach cleanup must run before its
        // internal listener destroys the Engine and ResourceLoader.
        surfaceView.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener() {
            @Override public void onViewAttachedToWindow(View view) {}
            @Override public void onViewDetachedFromWindow(View view) {
                destroyed = true;
                releaseFilamentResources();
            }
        });
        root.addView(surfaceView, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.HORIZONTAL);
        panel.setGravity(Gravity.CENTER_VERTICAL);
        panel.setPadding(12, 8, 12, 8);
        panel.setBackgroundColor(0xCC10191D);

        Button pistol = new Button(this);
        pistol.setText("M1911");
        pistol.setOnClickListener(v -> loadModel(0));
        panel.addView(pistol);

        Button barrel = new Button(this);
        barrel.setText("油桶");
        barrel.setOnClickListener(v -> loadModel(1));
        panel.addView(barrel);

        Button importModel = new Button(this);
        importModel.setText("导入 VRM/GLB 人物");
        importModel.setOnClickListener(v -> openModelPicker());
        panel.addView(importModel);

        Button importVrma = new Button(this);
        importVrma.setText("导入 VRMA 动作");
        importVrma.setOnClickListener(v -> openVrmaPicker());
        panel.addView(importVrma);

        Button back = new Button(this);
        back.setText("返回游戏");
        back.setOnClickListener(v -> finish());
        panel.addView(back);

        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        panelParams.topMargin = 12;
        root.addView(panel, panelParams);

        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setTextSize(13);
        status.setTypeface(Typeface.MONOSPACE);
        status.setPadding(12, 7, 12, 7);
        status.setBackgroundColor(0xAA10191D);
        status.setText("Filament 1.75.0 / GLB + VRM / VRMA");
        FrameLayout.LayoutParams statusParams = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        statusParams.bottomMargin = 12;
        root.addView(status, statusParams);
        setContentView(root);

        try {
            Engine engine = Engine.create();
            UiHelper uiHelper = new UiHelper(UiHelper.ContextErrorPolicy.DONT_CHECK);
            Manipulator camera = new Manipulator.Builder()
                    .targetPosition(0.0f, 0.0f, -4.0f)
                    .viewport(Math.max(1, surfaceView.getWidth()), Math.max(1, surfaceView.getHeight()))
                    .build(Manipulator.Mode.ORBIT);
            viewer = new ModelViewer(surfaceView, engine, uiHelper, camera);
            viewer.setAutoPlayAnimations(false);
            configurePreviewStudioLights(engine);
            surfaceView.setOnTouchListener((view, event) -> {
                if (!destroyed && viewer != null) viewer.onTouchEvent(event);
                return true;
            });
            loadModel(selectedModel);
        } catch (Throwable error) {
            Log.e(TAG, "Filament initialization failed", error);
            status.setText("Filament 初始化失败: " + error.getClass().getSimpleName());
        }
    }

    private void configurePreviewStudioLights(Engine engine) {
        previewSkybox = new com.google.android.filament.Skybox.Builder()
                .color(0.20f, 0.23f, 0.25f, 1.0f).build(engine);
        viewer.getScene().setSkybox(previewSkybox);
        int key = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.97f, 0.92f).intensity(125000.0f)
                .direction(-0.35f, -0.82f, -0.44f).castShadows(false).build(engine, key);
        viewer.getScene().addEntity(key);
        int fill = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(0.72f, 0.82f, 1.0f).intensity(52000.0f)
                .direction(0.65f, -0.22f, 0.70f).castShadows(false).build(engine, fill);
        viewer.getScene().addEntity(fill);
        int rim = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.72f, 0.48f).intensity(38000.0f)
                .direction(0.1f, -0.25f, -0.96f).castShadows(false).build(engine, rim);
        viewer.getScene().addEntity(rim);
        previewLights = new int[] { key, fill, rim };
    }

    private void openModelPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES,
                new String[] {"model/gltf-binary", "application/octet-stream"});
        startActivityForResult(intent, REQUEST_IMPORT_MODEL);
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQUEST_IMPORT_MODEL && resultCode == RESULT_OK &&
                data != null && data.getData() != null) importGlbModel(data.getData());
        if (requestCode == REQUEST_IMPORT_VRMA && resultCode == RESULT_OK &&
                data != null && data.getData() != null) importVrma(data.getData());
    }

    private void importGlbModel(Uri uri) {
        if (viewer == null) return;
        String name = uri.getLastPathSegment();
        if (name == null) name = "character.vrm";
        String lowerName = name.toLowerCase(Locale.ROOT);
        boolean isVrm = lowerName.endsWith(".vrm");
        if (!isVrm && !lowerName.endsWith(".glb")) {
            status.setText("请选择 .vrm 或 .glb 人物文件");
            return;
        }
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IllegalStateException("无法读取所选文件");
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) {
                if (output.size() + count > MAX_IMPORT_BYTES)
                    throw new IllegalArgumentException("模型超过 128 MB 导入上限");
                output.write(chunk, 0, count);
            }
            byte[] bytes = output.toByteArray();
            validateGlb(bytes);
            if (vrmaRuntime != null) { vrmaRuntime.destroy(); vrmaRuntime = null; }
            springBoneRuntime = null;
            importedVrmBytes = isVrm ? bytes : null;
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            animationStartNanos = 0L;
            lastSpringFrameNanos = 0L;
            int clips = viewer.getAnimator() == null ? 0 : viewer.getAnimator().getAnimationCount();
            if (isVrm && viewer.getAsset() != null) {
                try {
                    springBoneRuntime = new VRMSpringBoneRuntime(viewer.getEngine(), viewer.getAsset(), bytes);
                    status.setText("VRM 静态姿态加载成功 | " + name + " | Spring Bone 已预备 " +
                            springBoneRuntime.getJointCount() + " joints / " + springBoneRuntime.getChainCount() + " chains（VRMA 导入后启用）");
                } catch (Throwable springError) {
                    Log.e(TAG, "VRM Spring Bone initialization failed", springError);
                    status.setText("VRM 静态模型已加载 | Spring Bone 初始化失败：" + springError.getMessage());
                }
            } else {
                status.setText("GLB 人物模型加载成功 | " + name + " | " +
                        bytes.length / 1024 + " KB | 动画片段 " + clips);
            }
            Log.i(TAG, "Imported " + (isVrm ? "VRM " : "GLB ") + name + " bytes=" + bytes.length + " clips=" + clips);
        } catch (Throwable error) {
            Log.e(TAG, "GLB import failed: " + name, error);
            status.setText("GLB 导入失败 | " + error.getMessage());
        }
    }


    private void openVrmaPicker() {
        if (importedVrmBytes == null || viewer == null || viewer.getAsset() == null) {
            status.setText("请先导入 VRM 人物，再导入 VRMA 动作");
            return;
        }
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES,
                new String[] {"model/gltf-binary", "application/octet-stream"});
        startActivityForResult(intent, REQUEST_IMPORT_VRMA);
    }

    private void importVrma(Uri uri) {
        if (viewer == null || importedVrmBytes == null || viewer.getAsset() == null) return;
        String name = uri.getLastPathSegment();
        if (name == null) name = "motion.vrma";
        if (!name.toLowerCase(Locale.ROOT).endsWith(".vrma")) {
            status.setText("请选择 .vrma 动作文件");
            return;
        }
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IllegalStateException("无法读取 VRMA 文件");
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) {
                if (output.size() + count > MAX_IMPORT_BYTES)
                    throw new IllegalArgumentException("VRMA 超过 128 MB 导入上限");
                output.write(chunk, 0, count);
            }
            byte[] bytes = output.toByteArray();
            validateGlb(bytes);
            VRMAPlaybackRuntime next = new VRMAPlaybackRuntime(
                    viewer.getEngine(), viewer.getAsset(), importedVrmBytes, bytes);
            if (vrmaRuntime != null) vrmaRuntime.destroy();
            vrmaRuntime = next;
            animationStartNanos = 0L;
            lastSpringFrameNanos = 0L;
            if (springBoneRuntime != null) springBoneRuntime.reset();
            status.setText("VRMA 重定向成功 | " + name + " | " +
                    vrmaRuntime.getMappedBoneCount() + " bones | " +
                    String.format(Locale.ROOT, "%.2f", vrmaRuntime.getDuration()) + " s");
            Log.i(TAG, "Imported VRMA " + name + " mappedBones=" + vrmaRuntime.getMappedBoneCount());
        } catch (Throwable error) {
            Log.e(TAG, "VRMA import failed: " + name, error);
            status.setText("VRMA 导入失败 | " + error.getMessage());
        }
    }

    private static void validateGlb(byte[] bytes) {
        if (bytes.length < 20) throw new IllegalArgumentException("GLB 文件过短");
        ByteBuffer header = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
        if (header.getInt() != 0x46546C67) throw new IllegalArgumentException("文件不是 GLB");
        int version = header.getInt(4);
        long declaredLength = Integer.toUnsignedLong(header.getInt(8));
        if (version != 2 || declaredLength != bytes.length)
            throw new IllegalArgumentException("GLB 版本或文件长度无效");
    }

    private void loadModel(int index) {
        if (destroyed || viewer == null) return;
        selectedModel = Math.max(0, Math.min(MODEL_FILES.length - 1, index));
        final int requestedIndex = selectedModel;
        status.setText("正在从本机资源服务器读取 " + MODEL_IDS[requestedIndex] + "…");
        Thread worker = new Thread(() -> {
            try {
                byte[] bytes = LocalAssetSource.read(FilamentPreviewActivity.this,
                        MODEL_FILES[requestedIndex], MAX_IMPORT_BYTES);
                runOnUiThread(() -> {
                    if (destroyed || viewer == null || selectedModel != requestedIndex) return;
                    try {
                        if (vrmaRuntime != null) { vrmaRuntime.destroy(); vrmaRuntime = null; }
                        springBoneRuntime = null;
                        importedVrmBytes = null;
                        viewer.loadModelGlb(ByteBuffer.wrap(bytes));
                        viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
                        animationStartNanos = 0L;
                        status.setText("Filament 1.75.0 | " + MODEL_IDS[requestedIndex] +
                                " | 已校验 GLB " + bytes.length / 1024 + " KB");
                        Log.i(TAG, "Loaded external " + MODEL_FILES[requestedIndex] +
                                " (" + bytes.length + " bytes)");
                    } catch (Throwable error) {
                        Log.e(TAG, "Model viewer rejected " + MODEL_FILES[requestedIndex], error);
                        status.setText("模型解析失败: " + MODEL_FILES[requestedIndex]);
                    }
                });
            } catch (Throwable error) {
                Log.e(TAG, "External model load failed: " + MODEL_FILES[requestedIndex], error);
                runOnUiThread(() -> {
                    if (!destroyed && selectedModel == requestedIndex && status != null)
                        status.setText("本机资源加载失败: " + MODEL_FILES[requestedIndex] +
                                "（请启动 Termux 资源服务器）");
                });
            }
        }, "FilamentPreview-ExternalAsset");
        worker.setDaemon(true);
        worker.start();
    }

    @Override protected void onResume() {
        super.onResume();
        if (destroyed) return;
        resumed = true;
        animationStartNanos = 0L;
        lastSpringFrameNanos = 0L;
        if (springBoneRuntime != null) springBoneRuntime.reset();
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        Choreographer.getInstance().postFrameCallback(frameCallback);
    }

    @Override protected void onPause() {
        resumed = false;
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        if (!destroyed && viewer != null) {
            try { viewer.getEngine().flushAndWait(); }
            catch (Throwable error) { Log.w(TAG, "GPU drain failed", error); }
        }
        super.onPause();
    }

    private void releaseFilamentResources() {
        if (filamentResourcesReleased) return;
        filamentResourcesReleased = true;
        resumed = false;
        Choreographer.getInstance().removeFrameCallback(frameCallback);

        if (viewer != null) {
            Engine engine = viewer.getEngine();
            try {
                engine.flushAndWait();
            } catch (Throwable error) {
                Log.w(TAG, "GPU drain failed during Filament release", error);
            }

            if (vrmaRuntime != null) {
                try { vrmaRuntime.destroy(); }
                catch (Throwable error) { Log.w(TAG, "VRMA cleanup failed", error); }
                vrmaRuntime = null;
            }
            springBoneRuntime = null;
            importedVrmBytes = null;

            try {
                for (int entity : previewLights) {
                    viewer.getScene().removeEntity(entity);
                    engine.destroyEntity(entity);
                    EntityManager.get().destroy(entity);
                }
                previewLights = new int[0];

                if (previewSkybox != null) {
                    viewer.getScene().setSkybox(null);
                    engine.destroySkybox(previewSkybox);
                    previewSkybox = null;
                }
            } catch (Throwable error) {
                Log.w(TAG, "Filament app-owned resource cleanup failed", error);
            }

            // The ModelViewer detach listener, registered after ours, now owns
            // the sole destruction of ModelViewer and its Engine.
            viewer = null;
        } else {
            if (vrmaRuntime != null) {
                try { vrmaRuntime.destroy(); }
                catch (Throwable error) { Log.w(TAG, "VRMA cleanup failed", error); }
                vrmaRuntime = null;
            }
            springBoneRuntime = null;
            importedVrmBytes = null;
        }
    }

    @Override protected void onDestroy() {
        destroyed = true;
        releaseFilamentResources();
        super.onDestroy();
    }
}
