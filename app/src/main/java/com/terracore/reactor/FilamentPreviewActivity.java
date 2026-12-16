package com.terracore.reactor;

import android.app.Activity;
import android.os.Bundle;
import android.view.Choreographer;
import android.view.Gravity;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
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
import com.google.android.filament.LightManager;
import com.google.android.filament.EntityManager;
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

/**
 * Isolated Filament GLB preview. It owns a separate SurfaceView and Filament Engine;
 * it never shares the game's GLSurfaceView EGL context.
 */
public final class FilamentPreviewActivity extends Activity {
    private static final String TAG = "FilamentPreview";
    private static final String[] MODEL_IDS = {"m1911", "barrel"};
    private static final String[] MODEL_FILES = {"m1911.glb", "barrel.glb"};

    static {
        Utils.init();
    }

    private SurfaceView surfaceView;
    private ModelViewer viewer;
    private TextView status;
    private int selectedModel = 0;
    private boolean resumed = false;
    private int keyLight = 0;
    private int fillLight = 0;
    private int[] previewLights = new int[0];
    private int keyLightEntity = 0;
    private int fillLightEntity = 0;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (!resumed || viewer == null) return;
            try {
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

        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setTextSize(13);
        status.setTypeface(Typeface.MONOSPACE);
        status.setPadding(12, 7, 12, 7);
        status.setBackgroundColor(0xAA10191D);
        status.setText("Filament 1.82.0 / 正在初始化");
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
            addPreviewLighting(engine);
            installPreviewLighting(engine);
            installPreviewLighting(engine);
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

    private void installPreviewLighting(Engine engine) {
        // ModelViewer's default environment can be too dim for assets with no baked lighting.
        // Add broad, shadow-free key and fill lights so base-color textures remain readable.
        keyLightEntity = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.96f, 0.90f)
                .intensity(65000.0f)
                .direction(-0.35f, -1.0f, -0.45f)
                .build(engine, keyLightEntity);
        viewer.getScene().addEntity(keyLightEntity);

        fillLightEntity = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(0.72f, 0.82f, 1.0f)
                .intensity(18000.0f)
                .direction(0.55f, -0.25f, 0.60f)
                .build(engine, fillLightEntity);
        viewer.getScene().addEntity(fillLightEntity);
    }


    /** Adds explicit studio lighting so models remain readable without an external IBL. */
    private void installPreviewLighting(Engine engine) {
        int key = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.96f, 0.90f)
                .intensity(90000.0f)
                .direction(-0.45f, -0.72f, -0.52f)
                .castShadows(false)
                .build(engine, key);
        viewer.getScene().addEntity(key);

        int fill = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(0.72f, 0.82f, 1.0f)
                .intensity(30000.0f)
                .direction(0.65f, -0.35f, 0.68f)
                .castShadows(false)
                .build(engine, fill);
        viewer.getScene().addEntity(fill);
        previewLights = new int[] { key, fill };
    }

    private void addPreviewLighting(Engine engine) {
        // Explicit studio lighting keeps dark and metallic GLB materials readable.
        keyLight = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.96f, 0.90f)
                .intensity(65000.0f)
                .direction(-0.35f, -0.82f, -0.45f)
                .castShadows(true)
                .build(engine, keyLight);
        viewer.getScene().addEntity(keyLight);

        fillLight = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(0.78f, 0.86f, 1.0f)
                .intensity(18000.0f)
                .direction(0.55f, -0.35f, 0.75f)
                .build(engine, fillLight);
        viewer.getScene().addEntity(fillLight);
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
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        Choreographer.getInstance().postFrameCallback(frameCallback);
    }

    @Override protected void onPause() {
        resumed = false;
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
        if (viewer != null) {
            try {
                Engine engine = viewer.getEngine();
                for (int entity : previewLights) {
                    engine.destroyEntity(entity);
                    EntityManager.get().destroy(entity);
                }
                previewLights = new int[0];
                viewer.destroy();
            }
            catch (Throwable error) { Log.w(TAG, "Filament cleanup failed", error); }
            viewer = null;
        }
        super.onDestroy();
    }
}
