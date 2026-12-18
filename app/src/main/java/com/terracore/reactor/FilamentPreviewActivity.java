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
import android.widget.HorizontalScrollView;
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
 * GLB-only model preview. VRM/VRMA runtimes remain in the source tree but are
 * intentionally not connected to the application runtime.
 */
public final class FilamentPreviewActivity extends Activity {
    private static final String TAG = "FilamentPreview";
    private static final String[] MODEL_IDS = {
            "m1911", "barrel", "ammo_box", "treasure_chest",
            "001wa_high_explosive_grenade", "001wc_em_grenade", "an_abandoned_garage", "apple",
            "chicken_-_stylized_3d_model", "coyote_-_stylized_3d_model", "flashbang_grenade",
            "half_life_inspired_explosive_barrel", "low_poly_-_dumpster",
            "low_poly_-_industrial_warehouse", "low_poly_-_soviet__apartment_building_8k",
            "low_poly_forest_tree_pack", "lowpoly_-_remington_shotgun_-_ps1__psx_style",
            "m67_fragmentation_grenade", "medieval_sword", "military_style_grenade_crate",
            "mossy_rocks_10_3d_model_free", "mossy_rocks_5_3d_model_free",
            "mossy_rocks_7_3d_model_free", "pigeon_-_stylized_3d_model",
            "polarbear_-_stylized_3d_model", "soldier"
    };
    private static final String[] MODEL_FILES = {
            "m1911.glb", "barrel.glb", "ammo_box.glb", "treasure_chest.glb",
            "001wa_high_explosive_grenade.glb", "001wc_em_grenade.glb", "an_abandoned_garage.glb", "apple.glb",
            "chicken_-_stylized_3d_model.glb", "coyote_-_stylized_3d_model.glb", "flashbang_grenade.glb",
            "half_life_inspired_explosive_barrel.glb", "low_poly_-_dumpster.glb",
            "low_poly_-_industrial_warehouse.glb", "low_poly_-_soviet__apartment_building_8k.glb",
            "low_poly_forest_tree_pack.glb", "lowpoly_-_remington_shotgun_-_ps1__psx_style.glb",
            "m67_fragmentation_grenade.glb", "medieval_sword.glb", "military_style_grenade_crate.glb",
            "mossy_rocks_10_3d_model_free.glb", "mossy_rocks_5_3d_model_free.glb",
            "mossy_rocks_7_3d_model_free.glb", "pigeon_-_stylized_3d_model.glb",
            "polarbear_-_stylized_3d_model.glb", "soldier.glb"
    };
    private static final String[] MODEL_LABELS = {
            "M1911", "油桶", "弹药箱", "宝箱", "高爆手雷", "电磁手雷", "废弃车库", "苹果",
            "鸡", "郊狼", "闪光弹", "爆炸桶", "垃圾箱", "工业仓库", "公寓楼", "森林树木",
            "霰弹枪", "M67手雷", "剑", "手雷箱", "苔藓岩石10", "苔藓岩石5",
            "苔藓岩石7", "鸽子", "北极熊", "士兵"
    };
    private static final int REQUEST_IMPORT_MODEL = 4107;
    private static final int MAX_IMPORT_BYTES = 128 * 1024 * 1024;

    static { Utils.init(); }

    private SurfaceView surfaceView;
    private ModelViewer viewer;
    private TextView status;
    private int selectedModel = 0;
    private boolean resumed = false;
    private boolean staticVrmPreview = false;
    private int[] previewLights = new int[0];
    private com.google.android.filament.Skybox previewSkybox;
    private long animationStartNanos = 0L;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (!resumed || viewer == null) return;
            try {
                if (animationStartNanos == 0L) animationStartNanos = frameTimeNanos;
                if (!staticVrmPreview && viewer.getAnimator() != null && viewer.getAnimator().getAnimationCount() > 0) {
                    float seconds = (frameTimeNanos - animationStartNanos) / 1_000_000_000f;
                    viewer.getAnimator().applyAnimation(0, seconds);
                    viewer.getAnimator().updateBoneMatrices();
                }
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
        root.addView(surfaceView, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.HORIZONTAL);
        panel.setGravity(Gravity.CENTER_VERTICAL);
        panel.setPadding(12, 8, 12, 8);
        panel.setBackgroundColor(0xCC10191D);

        HorizontalScrollView modelScroll = new HorizontalScrollView(this);
        modelScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout modelChoices = new LinearLayout(this);
        modelChoices.setOrientation(LinearLayout.HORIZONTAL);
        for (int i = 0; i < MODEL_IDS.length; i++) {
            final int modelIndex = i;
            Button choice = new Button(this);
            choice.setText(MODEL_LABELS[i]);
            choice.setOnClickListener(v -> loadModel(modelIndex));
            modelChoices.addView(choice);
        }
        modelScroll.addView(modelChoices);
        panel.addView(modelScroll, new LinearLayout.LayoutParams(
                Math.max(240, getResources().getDisplayMetrics().widthPixels * 55 / 100), -2));

        Button importModel = new Button(this);
        importModel.setText("导入 GLB / VRM 模型");
        importModel.setOnClickListener(v -> openModelPicker());
        panel.addView(importModel);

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
        status.setText("Filament 1.75.0 / GLB 加载器初始化");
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
                new String[] {"model/gltf-binary", "model/vrm", "application/octet-stream"});
        startActivityForResult(intent, REQUEST_IMPORT_MODEL);
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQUEST_IMPORT_MODEL && resultCode == RESULT_OK &&
                data != null && data.getData() != null) importGlbModel(data.getData());
    }

    private void importGlbModel(Uri uri) {
        if (viewer == null) return;
        String name = uri.getLastPathSegment();
        if (name == null) name = "character.glb";
        String lowerName = name.toLowerCase(Locale.ROOT);
        boolean isVrm = lowerName.endsWith(".vrm");
        if (!isVrm && !lowerName.endsWith(".glb")) {
            status.setText("当前支持 GLB 与 VRM 静态模型；VRMA 动画入口尚未接入");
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
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            staticVrmPreview = isVrm;
            animationStartNanos = 0L;
            int clips = viewer.getAnimator() == null ? 0 : viewer.getAnimator().getAnimationCount();
            status.setText((isVrm ? "VRM 静态模型已提交 Filament 加载" : "GLB 人物模型加载成功") +
                    " | " + name + " | " + bytes.length / 1024 + " KB | 动画片段 " + clips +
                    (isVrm ? " | 暂不运行骨骼动画与 Spring Bone" : ""));
            Log.i(TAG, "Imported GLB " + name + " bytes=" + bytes.length + " clips=" + clips);
        } catch (Throwable error) {
            Log.e(TAG, "GLB import failed: " + name, error);
            status.setText("GLB 导入失败 | " + error.getMessage());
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
        if (viewer == null) return;
        selectedModel = Math.max(0, Math.min(MODEL_FILES.length - 1, index));
        staticVrmPreview = false;
        try (InputStream input = getAssets().open("models/" + MODEL_FILES[selectedModel]);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) output.write(chunk, 0, count);
            byte[] bytes = output.toByteArray();
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            animationStartNanos = 0L;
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
        animationStartNanos = 0L;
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
                if (previewSkybox != null) {
                    engine.destroySkybox(previewSkybox);
                    previewSkybox = null;
                }
                viewer.destroy();
            } catch (Throwable error) {
                Log.w(TAG, "Filament cleanup failed", error);
            }
            viewer = null;
        }
        super.onDestroy();
    }
}
