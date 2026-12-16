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
 * Isolated Filament GLB preview. It owns a separate SurfaceView and Filament Engine;
 * it never shares the game's GLSurfaceView EGL context.
 */
public final class FilamentPreviewActivity extends Activity {
    private static final String TAG = "FilamentPreview";
    private static final String[] MODEL_IDS = {"m1911", "barrel"};
    private static final String[] MODEL_FILES = {"m1911.glb", "barrel.glb"};
    private static final int REQUEST_IMPORT_MODEL = 4107;
    private static final int REQUEST_IMPORT_VRMA = 4108;
    private static final int MAX_IMPORT_BYTES = 128 * 1024 * 1024;

    static {
        Utils.init();
    }

    private SurfaceView surfaceView;
    private ModelViewer viewer;
    private TextView status;
    private int selectedModel = 0;
    private boolean resumed = false;
    private int[] previewLights = new int[0];
    private com.google.android.filament.Skybox previewSkybox;
    private VRMSpringBoneRuntime springRuntime;
    private VRMAPlaybackRuntime vrmaRuntime;
    private byte[] currentModelBytes;
    private long previousFrameNanos = 0L;
    private long animationStartNanos = 0L;
    private long lastFrameNanos = 0L;
    private float playbackElapsedSeconds = 0f;
    private boolean animationPaused = false;
    private Button physicsButton;
    private Button playbackButton;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (!resumed || viewer == null) return;
            try {
                float dt = previousFrameNanos == 0L ? 0f : (frameTimeNanos - previousFrameNanos) / 1_000_000_000f;
                previousFrameNanos = frameTimeNanos;
                lastFrameNanos = frameTimeNanos;
                if (springRuntime != null) springRuntime.restorePose();
                if (vrmaRuntime != null) {
                    if (animationStartNanos == 0L) animationStartNanos = frameTimeNanos;
                    if (!animationPaused) playbackElapsedSeconds =
                            Math.max(0f, (frameTimeNanos - animationStartNanos) / 1_000_000_000f);
                    vrmaRuntime.update(playbackElapsedSeconds, true);
                } else if (viewer.getAnimator() != null && viewer.getAnimator().getAnimationCount() > 0) {
                    if (animationStartNanos == 0L) animationStartNanos = frameTimeNanos;
                    viewer.getAnimator().applyAnimation(0, (frameTimeNanos - animationStartNanos) / 1_000_000_000f);
                }
                if (springRuntime != null) springRuntime.update(dt);
                if (viewer.getAnimator() != null) viewer.getAnimator().updateBoneMatrices();
                viewer.render(frameTimeNanos);
            } catch (Throwable error) {
                Log.e(TAG, "Filament frame failed", error);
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
                View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);

        FrameLayout root = new FrameLayout(this);
        surfaceView = new SurfaceView(this);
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
        importModel.setText("导入模型");
        importModel.setOnClickListener(v -> openModelPicker());
        panel.addView(importModel);

        Button importVrma = new Button(this);
        importVrma.setText("导入 VRMA");
        importVrma.setOnClickListener(v -> openVrmaPicker());
        panel.addView(importVrma);

        physicsButton = new Button(this);
        physicsButton.setText("物理：开");
        physicsButton.setOnClickListener(v -> {
            if (springRuntime == null || springRuntime.getJointCount() == 0) {
                status.setText("当前模型没有可用的 Spring Bone 骨骼");
                return;
            }
            boolean enabled = !springRuntime.isEnabled();
            springRuntime.setEnabled(enabled);
            physicsButton.setText(enabled ? "物理：开" : "物理：关");
            status.setText("Spring Bone " + (enabled ? "已启用" : "已暂停") + " | 链 " + springRuntime.getChainCount() + " | 关节 " + springRuntime.getJointCount());
        });
        panel.addView(physicsButton);

        Button back = new Button(this);
        back.setText("返回游戏");
        back.setOnClickListener(v -> finish());
        panel.addView(back);

        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        panelParams.topMargin = 12;
        root.addView(panel, panelParams);

        playbackButton = new Button(this);
        playbackButton.setText("动画未加载");
        playbackButton.setEnabled(false);
        playbackButton.setOnClickListener(v -> {
            if (vrmaRuntime == null) return;
            if (!animationPaused) {
                if (animationStartNanos != 0L && lastFrameNanos >= animationStartNanos) {
                    playbackElapsedSeconds = (lastFrameNanos - animationStartNanos) / 1_000_000_000f;
                }
                animationPaused = true;
                playbackButton.setText("继续动画");
            } else {
                animationPaused = false;
                animationStartNanos = lastFrameNanos -
                        (long) (playbackElapsedSeconds * 1_000_000_000L);
                playbackButton.setText("暂停动画");
            }
        });
        FrameLayout.LayoutParams playbackParams = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END);
        playbackParams.topMargin = 76;
        playbackParams.rightMargin = 12;
        root.addView(playbackButton, playbackParams);

        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setTextSize(13);
        status.setTypeface(Typeface.MONOSPACE);
        status.setPadding(12, 7, 12, 7);
        status.setBackgroundColor(0xAA10191D);
        status.setText("Filament 1.75.0 / 正在初始化");
        FrameLayout.LayoutParams statusParams = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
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
            configurePreviewStudioLights(engine);
            surfaceView.setOnTouchListener((view, event) -> {
                if (viewer != null) viewer.onTouchEvent(event);
                return true;
            });
            loadModel(selectedModel);
        } catch (Throwable error) {
            Log.e(TAG, "Filament initialization failed", error);
            status.setText("Filament 初始化失败: " + error.getClass().getSimpleName());
        }
    }

    /** Adds explicit studio lighting so models remain readable without an external IBL. */
    private void configurePreviewStudioLights(Engine engine) {
        previewSkybox = new com.google.android.filament.Skybox.Builder()
                .color(0.20f, 0.23f, 0.25f, 1.0f)
                .build(engine);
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
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
                "model/gltf-binary", "model/gltf+json", "application/octet-stream"
        });
        startActivityForResult(intent, REQUEST_IMPORT_MODEL);
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null || data.getData() == null) return;
        if (requestCode == REQUEST_IMPORT_MODEL) importModel(data.getData());
        else if (requestCode == REQUEST_IMPORT_VRMA) importVrma(data.getData());
    }

    private void importModel(Uri uri) {
        if (viewer == null) return;
        String name = uri.getLastPathSegment();
        if (name == null || name.trim().isEmpty()) name = "external-model";
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IllegalStateException("无法读取所选文件");
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) {
                if (output.size() + count > MAX_IMPORT_BYTES) throw new IllegalArgumentException("模型超过 128 MB 导入上限");
                output.write(chunk, 0, count);
            }
            byte[] bytes = output.toByteArray();
            if (bytes.length < 20 || ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN).getInt() != 0x46546C67)
                throw new IllegalArgumentException("文件不是有效的 GLB/VRM（二进制 glTF）");
            int version = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN).getInt(4);
            long declaredLength = Integer.toUnsignedLong(ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN).getInt(8));
            if (version != 2 || declaredLength > bytes.length || declaredLength < 20)
                throw new IllegalArgumentException("GLB 版本或文件长度无效");
            clearVrmaRuntime();
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            currentModelBytes = bytes;
            attachSpringRuntime(bytes);
            String lower = name.toLowerCase(Locale.ROOT);
            String kind = lower.endsWith(".vrm") ? "VRM 网格预览" : "GLB 模型预览";
            status.setText("导入成功 | " + name + " | " + kind + " | " + bytes.length / 1024 + " KB");
            Log.i(TAG, "Imported model " + name + " bytes=" + bytes.length + " GLB v" + version);
        } catch (Throwable error) {
            Log.e(TAG, "External model import failed: " + name, error);
            status.setText("导入失败 | " + name + " | " + error.getMessage());
        }
    }

    private void openVrmaPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
                "model/gltf-binary", "application/octet-stream"
        });
        startActivityForResult(intent, REQUEST_IMPORT_VRMA);
    }

    private void importVrma(Uri uri) {
        if (viewer == null || viewer.getAsset() == null || currentModelBytes == null) {
            status.setText("请先加载 VRM 模型，再导入 VRMA");
            return;
        }
        String name = uri.getLastPathSegment();
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IllegalStateException("无法读取 VRMA 文件");
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) {
                if (output.size() + count > MAX_IMPORT_BYTES) throw new IllegalArgumentException("VRMA 超过 128 MB 导入上限");
                output.write(chunk, 0, count);
            }
            byte[] bytes = output.toByteArray();
            if (bytes.length < 20 || ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN).getInt() != 0x46546C67)
                throw new IllegalArgumentException("文件不是有效的 VRMA/GLB");
            clearVrmaRuntime();
            vrmaRuntime = new VRMAPlaybackRuntime(viewer.getEngine(), viewer.getAsset(), currentModelBytes, bytes);
            if (springRuntime != null) springRuntime.reset();
            animationStartNanos = 0L;
            playbackElapsedSeconds = 0f;
            animationPaused = false;
            playbackButton.setEnabled(true);
            playbackButton.setText("暂停动画");
            status.setText("VRMA 已加载 | " + (name == null ? "动画" : name) +
                    " | 时长 " + String.format(Locale.ROOT, "%.2f", vrmaRuntime.getDuration()) +
                    " 秒 | 匹配骨骼 " + vrmaRuntime.getMappedBoneCount());
            Log.i(TAG, "VRMA loaded: " + name + " mappedBones=" + vrmaRuntime.getMappedBoneCount());
        } catch (Throwable error) {
            clearVrmaRuntime();
            Log.e(TAG, "VRMA import failed", error);
            status.setText("VRMA 导入失败 | " + error.getMessage());
        }
    }

    private void clearVrmaRuntime() {
        if (vrmaRuntime != null) {
            try { vrmaRuntime.destroy(); } catch (Throwable error) { Log.w(TAG, "VRMA cleanup failed", error); }
            vrmaRuntime = null;
        }
        animationStartNanos = 0L;
        playbackElapsedSeconds = 0f;
        animationPaused = false;
        if (playbackButton != null) {
            playbackButton.setEnabled(false);
            playbackButton.setText("动画未加载");
        }
    }

    private void attachSpringRuntime(byte[] bytes) {
        springRuntime = null;
        previousFrameNanos = 0L;
        animationStartNanos = 0L;
        try {
            if (viewer.getAsset() != null) springRuntime = new VRMSpringBoneRuntime(viewer.getEngine(), viewer.getAsset(), bytes);
            int chains = springRuntime == null ? 0 : springRuntime.getChainCount();
            int joints = springRuntime == null ? 0 : springRuntime.getJointCount();
            physicsButton.setEnabled(joints > 0);
            physicsButton.setText("物理：开");
            Log.i(TAG, "VRM Spring Bone runtime: chains=" + chains + " joints=" + joints);
            if (joints == 0) status.setText("模型已加载 | 未发现 Spring Bone");
            else status.setText("Spring Bone 已连接 | 链 " + chains + " | 关节 " + joints);
        } catch (Throwable error) {
            physicsButton.setEnabled(false);
            Log.e(TAG, "Spring Bone initialization failed", error);
            status.setText("模型已显示 | Spring Bone 初始化失败：" + error.getClass().getSimpleName());
        }
    }

    private void loadModel(int index) {
        if (viewer == null) return;
        selectedModel = Math.max(0, Math.min(MODEL_FILES.length - 1, index));
        try (InputStream input = getAssets().open("models/" + MODEL_FILES[selectedModel]);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) output.write(chunk, 0, count);
            byte[] bytes = output.toByteArray();
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            attachSpringRuntime(bytes);
            status.setText("Filament 1.75.0 | " + MODEL_IDS[selectedModel] +
                    " | GLB " + bytes.length / 1024 + " KB");
            Log.i(TAG, "Loaded " + MODEL_FILES[selectedModel] + " (" + bytes.length + " bytes)");
        } catch (Throwable error) {
            Log.e(TAG, "Model load failed: " + MODEL_FILES[selectedModel], error);
            status.setText("模型加载失败: " + MODEL_FILES[selectedModel]);
        }
    }

    @Override protected void onResume() {
        super.onResume();
        resumed = true;
        previousFrameNanos = 0L;
        if (springRuntime != null) springRuntime.reset();
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        Choreographer.getInstance().postFrameCallback(frameCallback);
    }

    @Override protected void onPause() {
        resumed = false;
        if (vrmaRuntime != null && !animationPaused) {
            if (animationStartNanos != 0L && lastFrameNanos >= animationStartNanos) {
                playbackElapsedSeconds = (lastFrameNanos - animationStartNanos) / 1_000_000_000f;
            }
            animationPaused = true;
            if (playbackButton != null) playbackButton.setText("继续动画");
        }
        previousFrameNanos = 0L;
        if (springRuntime != null) springRuntime.reset();
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        if (viewer != null) {
            try { viewer.getEngine().flushAndWait(); }
            catch (Throwable error) { Log.w(TAG, "GPU drain failed", error); }
        }
        super.onPause();
    }

    @Override protected void onDestroy() {
        resumed = false;
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        clearVrmaRuntime();
        if (viewer != null) {
            try {
                Engine engine = viewer.getEngine();
                for (int entity : previewLights) {
                    engine.destroyEntity(entity);
                    EntityManager.get().destroy(entity);
                }
                previewLights = new int[0];
                if (previewSkybox != null) { engine.destroySkybox(previewSkybox); previewSkybox = null; }
                viewer.destroy();
            }
            catch (Throwable error) { Log.w(TAG, "Filament cleanup failed", error); }
            viewer = null;
        }
        super.onDestroy();
    }
}
