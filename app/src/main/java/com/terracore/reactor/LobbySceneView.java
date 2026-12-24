package com.terracore.reactor;

import android.content.Context;
import android.util.Log;
import android.view.Choreographer;
import android.view.SurfaceView;

import com.google.android.filament.Engine;
import com.google.android.filament.EntityManager;
import com.google.android.filament.LightManager;
import com.google.android.filament.Skybox;
import com.google.android.filament.android.UiHelper;
import com.google.android.filament.utils.Float3;
import com.google.android.filament.utils.Manipulator;
import com.google.android.filament.utils.ModelViewer;
import com.google.android.filament.utils.Utils;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;

/** Lightweight Filament character stage used behind the native lobby UI. */
final class LobbySceneView extends SurfaceView {
    private static final String TAG = "ReactorLobby3D";
    static { Utils.init(); }

    private ModelViewer viewer;
    private Skybox skybox;
    private int[] lights = new int[0];
    private boolean resumed;
    private boolean released;

    private final Choreographer.FrameCallback frameCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (released || !resumed || viewer == null) return;
            try {
                if (viewer.getAnimator() != null && viewer.getAnimator().getAnimationCount() > 0) {
                    float seconds = (frameTimeNanos % 60_000_000_000L) / 1_000_000_000f;
                    viewer.getAnimator().applyAnimation(0, seconds);
                    viewer.getAnimator().updateBoneMatrices();
                }
                viewer.render(frameTimeNanos);
            } catch (Throwable error) {
                Log.e(TAG, "Lobby frame failed", error);
                resumed = false;
                return;
            }
            Choreographer.getInstance().postFrameCallback(this);
        }
    };

    LobbySceneView(Context context) {
        super(context);

        // Register before ModelViewer so app-owned scene resources are released
        // before ModelViewer's own detach listener destroys the Engine.
        addOnAttachStateChangeListener(new android.view.View.OnAttachStateChangeListener() {
            @Override public void onViewAttachedToWindow(android.view.View view) {}
            @Override public void onViewDetachedFromWindow(android.view.View view) {
                release();
            }
        });
        setFocusable(false);
        setClickable(false);
        setZOrderOnTop(false);
        Engine engine = Engine.create();
        UiHelper helper = new UiHelper(UiHelper.ContextErrorPolicy.DONT_CHECK);
        Manipulator camera = new Manipulator.Builder()
                .targetPosition(0.0f, 0.0f, -4.0f)
                .viewport(Math.max(1, getWidth()), Math.max(1, getHeight()))
                .build(Manipulator.Mode.ORBIT);
        viewer = new ModelViewer(this, engine, helper, camera);
        configureStudio(engine);
        loadCharacter();
    }

    private void configureStudio(Engine engine) {
        skybox = new Skybox.Builder().color(0.16f, 0.20f, 0.19f, 1.0f).build(engine);
        viewer.getScene().setSkybox(skybox);
        int key = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f, 0.91f, 0.78f).intensity(115000.0f)
                .direction(-0.35f, -0.82f, -0.44f).castShadows(true).build(engine, key);
        viewer.getScene().addEntity(key);
        int fill = EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(0.62f, 0.76f, 0.88f).intensity(42000.0f)
                .direction(0.65f, -0.22f, 0.70f).castShadows(false).build(engine, fill);
        viewer.getScene().addEntity(fill);
        lights = new int[] { key, fill };
    }

    private void loadCharacter() {
        try (InputStream input = getContext().getAssets().open("models/tactical_operator.glb");
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] chunk = new byte[16384];
            int count;
            while ((count = input.read(chunk)) != -1) output.write(chunk, 0, count);
            byte[] bytes = output.toByteArray();
            viewer.loadModelGlb(ByteBuffer.wrap(bytes));
            viewer.transformToUnitCube(new Float3(0.0f, 0.0f, -4.0f));
            Log.i(TAG, "Loaded lobby operator GLB, bytes=" + bytes.length);
        } catch (Throwable error) {
            Log.e(TAG, "Unable to load lobby operator", error);
        }
    }

    void onHostResume() {
        if (released || viewer == null) return;
        resumed = true;
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        Choreographer.getInstance().postFrameCallback(frameCallback);
    }

    void onHostPause() {
        resumed = false;
        Choreographer.getInstance().removeFrameCallback(frameCallback);
        if (viewer != null) {
            try { viewer.getEngine().flushAndWait(); }
            catch (Throwable error) { Log.w(TAG, "Lobby GPU drain failed", error); }
        }
    }

    void release() {
        if (released) return;

        // Stop all frame work before touching any Filament-owned resources.
        onHostPause();
        released = true;

        if (viewer == null) return;

        try {
            Engine engine = viewer.getEngine();

            for (int entity : lights) {
                viewer.getScene().removeEntity(entity);
                engine.destroyEntity(entity);
                EntityManager.get().destroy(entity);
            }
            lights = new int[0];

            if (skybox != null) {
                viewer.getScene().setSkybox(null);
                engine.destroySkybox(skybox);
                skybox = null;
            }
        } catch (Throwable error) {
            Log.w(TAG, "Lobby scene cleanup failed", error);
        }

        // ModelViewer owns its Engine and its SurfaceView detach listener.
        // Do not call viewer.destroy() here: the listener performs the sole
        // ModelViewer destruction when the Activity window detaches.
        viewer = null;
    }
}
