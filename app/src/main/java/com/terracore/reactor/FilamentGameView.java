package com.terracore.reactor;

import android.content.Context;
import android.opengl.Matrix;
import android.util.Log;
import android.view.Choreographer;
import android.view.Surface;
import android.view.SurfaceView;

import com.google.android.filament.Box;
import com.google.android.filament.Camera;
import com.google.android.filament.Engine;
import com.google.android.filament.EntityManager;
import com.google.android.filament.Filament;
import com.google.android.filament.IndexBuffer;
import com.google.android.filament.LightManager;
import com.google.android.filament.Material;
import com.google.android.filament.MaterialInstance;
import com.google.android.filament.MathUtils;
import com.google.android.filament.RenderableManager;
import com.google.android.filament.Renderer;
import com.google.android.filament.Scene;
import com.google.android.filament.Skybox;
import com.google.android.filament.VertexBuffer;
import com.google.android.filament.View;
import com.google.android.filament.Viewport;
import com.google.android.filament.android.UiHelper;
import com.google.android.filament.filamat.MaterialBuilder;
import com.google.android.filament.filamat.MaterialPackage;
import com.google.android.filament.gltfio.AssetLoader;
import com.google.android.filament.gltfio.FilamentAsset;
import com.google.android.filament.gltfio.FilamentInstance;
import com.google.android.filament.gltfio.ResourceLoader;
import com.google.android.filament.gltfio.UbershaderProvider;
import com.google.android.filament.utils.Utils;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * Main gameplay renderer. C++ continues to own simulation, input, collision and world placement.
 * Filament owns the visible scene, GLB materials, camera, lighting and GPU resources.
 */
public final class FilamentGameView extends SurfaceView
        implements UiHelper.RendererCallback, Choreographer.FrameCallback {
    private static final String TAG = "ReactorFilament";
    private static final String[] MODEL_FILES = {
            "barrel.glb", "ammo_box.glb", "treasure_chest.glb", "stone.glb",
            "iron_ore_free.glb", "coal_burlap.glb", "wooden_box.glb", "wooden_storage_box.glb",
            "lowpoly_bonfire.glb", "cliff_shrub_for_terrain.glb", "dry_grass.glb",
            "an_abandoned_garage.glb", "low_poly_-_industrial_warehouse.glb",
            "low_poly_-_soviet__apartment_building_8k.glb", "low_poly_-_dumpster.glb",
            "low_poly_forest_tree_pack.glb", "apple.glb", "001wa_high_explosive_grenade.glb",
            "001wc_em_grenade.glb", "flashbang_grenade.glb", "half_life_inspired_explosive_barrel.glb",
            "m67_fragmentation_grenade.glb", "military_style_grenade_crate.glb",
            "mossy_rocks_10_3d_model_free.glb", "mossy_rocks_5_3d_model_free.glb",
            "mossy_rocks_7_3d_model_free.glb"
    };
    private static final int[][] TREE_NODES = {
            {4}, {6}, {8}, {10}, {12}, {14}, {16}, {18},
            {48,58}, {50,56}, {52,60}, {54,62}
    };
    private static final float[] TARGET_HEIGHT = {
            1.25f,.62f,.82f,.62f,.78f,.55f,.82f,.72f,.58f,.82f,.42f,
            6f,9f,18f,1.45f,8f,.14f,.16f,.16f,.16f,1.1f,.16f,.75f,1.2f,1.2f,1.2f
    };

    static { Utils.init(); }

    private final Context appContext;
    private final MainActivity.GameView legacySimulationView;
    private int lastShotEventCount;
    private int lastReloadEventCount;
    private long performanceWindowStartNanos;
    private long performanceWindowFrames;
    private final UiHelper uiHelper = new UiHelper(UiHelper.ContextErrorPolicy.DONT_CHECK);
    private Engine engine;
    private Renderer renderer;
    private Scene scene;
    private View filamentView;
    private Camera camera;
    private com.google.android.filament.SwapChain swapChain;
    private Skybox skybox;
    private int sunEntity;
    private AssetLoader assetLoader;
    private UbershaderProvider materialProvider;
    private ResourceLoader resourceLoader;
    private Material terrainMaterial;
    private MaterialInstance terrainMaterialInstance;
    private VertexBuffer terrainVertexBuffer;
    private IndexBuffer terrainIndexBuffer;
    private int terrainEntity;
    private FilamentAsset gunAsset;
    private FilamentInstance gunInstance;
    private boolean gunVisible;
    private boolean sceneReady;
    private boolean resumed;
    private boolean destroyed;
    private long lastSnapshotNanos;
    private final List<FilamentAsset> ownedAssets = new ArrayList<>();
    private final List<PropInstance> props = new ArrayList<>();
    private final float[] viewMatrix = new float[16];
    private final float[] cameraWorld = new float[16];
    private final float[] localGun = new float[16];
    private final float[] tempMatrix = new float[16];
    private final float[] weaponBasis = new float[16];
    private final float[] weaponPose = new float[16];
    private final float[] rotationZ = new float[16];
    private final float[] rotationX = new float[16];

    private static final class PropInstance {
        final float x, z;
        final int[] entities;
        boolean inScene;
        PropInstance(float x, float z, int[] entities) {
            this.x=x; this.z=z; this.entities=entities;
        }
    }

    public FilamentGameView(Context context, MainActivity.GameView legacyView) {
        super(context);
        appContext=context.getApplicationContext();
        legacySimulationView=legacyView;
        setZOrderMediaOverlay(true);
        setFocusable(false);
        try {
            engine=Engine.create();
            renderer=engine.createRenderer();
            scene=engine.createScene();
            filamentView=engine.createView();
            camera=engine.createCamera(EntityManager.get().create());
            filamentView.setCamera(camera);
            filamentView.setScene(scene);
            filamentView.setPostProcessingEnabled(true);
            camera.setExposure(16.0f,1.0f/125.0f,100.0f);
            materialProvider=new UbershaderProvider(engine);
            assetLoader=new AssetLoader(engine,materialProvider,EntityManager.get());
            resourceLoader=new ResourceLoader(engine,true);
            uiHelper.setRenderCallback(this);
            uiHelper.attachTo(this);
            buildLighting();
        } catch(Throwable error) {
            Log.e(TAG,"Filament main-scene initialization failed",error);
        }
    }

    private void buildLighting() {
        skybox=new Skybox.Builder().color(0.34f,0.48f,0.59f,1.0f).build(engine);
        scene.setSkybox(skybox);
        sunEntity=EntityManager.get().create();
        new LightManager.Builder(LightManager.Type.DIRECTIONAL)
                .color(1.0f,0.96f,0.88f).intensity(95000.0f)
                .direction(-0.42f,-0.82f,0.31f).castShadows(true)
                .build(engine,sunEntity);
        scene.addEntity(sunEntity);
    }

    private byte[] readAsset(String path) throws Exception {
        try(InputStream input=appContext.getAssets().open(path);
            ByteArrayOutputStream output=new ByteArrayOutputStream()) {
            byte[] buffer=new byte[16384]; int count;
            while((count=input.read(buffer))!=-1) output.write(buffer,0,count);
            return output.toByteArray();
        }
    }

    private void tryLoadScene() {
        if(sceneReady || destroyed || engine==null) return;
        float[] world=nativeGetWorldProps();
        if(world==null || world.length<7 || world.length%7!=0) return;
        float[] terrain=nativeGetTerrainVertices();
        int[] indices=nativeGetTerrainIndices();
        float[] modelInfo=nativeGetPropModelInfo();
        if(terrain==null || terrain.length<18 || indices==null || indices.length<3 ||
                modelInfo==null || modelInfo.length<38*4) return;
        try {
            legacySimulationView.enableFilamentMode();
            nativeSetGameViewport(Math.max(1,getWidth()),Math.max(1,getHeight()));
            buildTerrain(terrain,indices);
            loadWorldProps(world,modelInfo);
            loadGun();
            sceneReady=true;
            Log.i(TAG,"Filament main scene ready: props="+props.size()+" terrainVertices="+(terrain.length/6));
        } catch(Throwable error) {
            Log.e(TAG,"Filament scene build failed",error);
        }
    }

    private void buildTerrain(float[] source,int[] indices) {
        int count=source.length/6;
        final int stride=28;
        ByteBuffer vertices=ByteBuffer.allocateDirect(count*stride).order(ByteOrder.nativeOrder());
        float[] tangentFrame=new float[4];
        for(int i=0;i<count;i++) {
            int p=i*6;
            float nx=source[p+3],ny=source[p+4],nz=source[p+5];
            float tx=1.0f-nx*nx,ty=-nx*ny,tz=-nx*nz;
            float tl=(float)Math.sqrt(tx*tx+ty*ty+tz*tz);
            if(tl<1.0e-5f){tx=0;ty=0;tz=1;tl=1;}
            tx/=tl;ty/=tl;tz/=tl;
            float bx=ny*tz-nz*ty,by=nz*tx-nx*tz,bz=nx*ty-ny*tx;
            MathUtils.packTangentFrame(tx,ty,tz,bx,by,bz,nx,ny,nz,tangentFrame);
            vertices.putFloat(source[p]).putFloat(source[p+1]).putFloat(source[p+2]);
            for(float value:tangentFrame) vertices.putFloat(value);
        }
        vertices.flip();
        terrainVertexBuffer=new VertexBuffer.Builder().vertexCount(count).bufferCount(1)
                .attribute(VertexBuffer.VertexAttribute.POSITION,0,VertexBuffer.AttributeType.FLOAT3,0,stride)
                .attribute(VertexBuffer.VertexAttribute.TANGENTS,0,VertexBuffer.AttributeType.FLOAT4,12,stride)
                .build(engine);
        terrainVertexBuffer.setBufferAt(engine,0,vertices);
        ByteBuffer indexData=ByteBuffer.allocateDirect(indices.length*4).order(ByteOrder.nativeOrder());
        for(int value:indices) indexData.putInt(value);
        indexData.flip();
        terrainIndexBuffer=new IndexBuffer.Builder().indexCount(indices.length)
                .bufferType(IndexBuffer.Builder.IndexType.UINT).build(engine);
        terrainIndexBuffer.setBuffer(engine,indexData);
        buildTerrainMaterial();
        terrainEntity=EntityManager.get().create();
        new RenderableManager.Builder(1)
                .boundingBox(new Box(0,0,0,244,8,149))
                .geometry(0,RenderableManager.PrimitiveType.TRIANGLES,terrainVertexBuffer,terrainIndexBuffer,0,indices.length)
                .material(0,terrainMaterialInstance)
                .castShadows(true).receiveShadows(true)
                .build(engine,terrainEntity);
        scene.addEntity(terrainEntity);
    }

    private void buildTerrainMaterial() {
        MaterialBuilder.init();
        MaterialPackage pack=new MaterialBuilder()
                .platform(MaterialBuilder.Platform.MOBILE)
                .name("Reactor terrain")
                .shading(MaterialBuilder.Shading.LIT)
                .require(MaterialBuilder.VertexAttribute.POSITION)
                .require(MaterialBuilder.VertexAttribute.TANGENTS)
                .uniformParameter(MaterialBuilder.UniformType.FLOAT3,"baseColor")
                .material("void material(inout MaterialInputs material) { prepareMaterial(material); material.baseColor.rgb = materialParams.baseColor; material.roughness = 0.94; material.metallic = 0.0; }")
                .optimization(MaterialBuilder.Optimization.NONE)
                .build(engine);
        if(!pack.isValid()) throw new IllegalStateException("Filament terrain material compilation failed");
        ByteBuffer payload=pack.getBuffer();
        terrainMaterial=new Material.Builder().payload(payload,payload.remaining()).build(engine);
        terrainMaterialInstance=terrainMaterial.createInstance();
        terrainMaterialInstance.setParameter("baseColor",com.google.android.filament.Colors.RgbType.SRGB,.31f,.39f,.25f);
        MaterialBuilder.shutdown();
    }

    private void loadWorldProps(float[] world,float[] modelInfo) throws Exception {
        Map<Integer,List<float[]>> grouped=new HashMap<>();
        for(int i=0;i<world.length;i+=7) {
            int model=(int)world[i];
            int assetModel=model>=26?15:model;
            grouped.computeIfAbsent(assetModel,k->new ArrayList<>()).add(new float[]{
                    model,world[i+1],world[i+2],world[i+3],world[i+4],world[i+5],world[i+6]});
        }
        for(Map.Entry<Integer,List<float[]>> entry:grouped.entrySet()) {
            int assetModel=entry.getKey();
            String file=MODEL_FILES[assetModel];
            byte[] bytes=readAsset("models/"+file);
            FilamentAsset asset=assetLoader.createAsset(ByteBuffer.wrap(bytes));
            if(asset==null) throw new IllegalStateException("GLB parse failed: "+file);
            ownedAssets.add(asset);
            resourceLoader.loadResources(asset);
            List<float[]> instances=entry.getValue();
            for(int i=0;i<instances.size();i++) {
                FilamentInstance instance=(i==0)?asset.getInstance():assetLoader.createInstance(asset);
                if(instance==null) throw new IllegalStateException("GLB instance creation failed: "+file);
                float[] prop=instances.get(i);
                int model=(int)prop[0];
                float x=prop[1],z=prop[2],yaw=prop[3],scale=prop[4];
                float y=prop[6]>0.5f?prop[5]:nativeGetTerrainHeight(x,z);
                int[] all=instance.getEntities();
                int[] selected;
                if(model>=26 && model<=37) {
                    int[] nodeIds=TREE_NODES[model-26];
                    selected=new int[nodeIds.length];
                    int used=0;
                    for(int node:nodeIds) if(node>=0 && node<all.length) selected[used++]=all[node];
                    if(used!=selected.length){int[] trimmed=new int[used];System.arraycopy(selected,0,trimmed,0,used);selected=trimmed;}
                } else selected=all;
                if(selected.length==0) continue;
                int root=instance.getRoot();
                float cx=modelInfo[model*4],cz=modelInfo[model*4+1],minY=modelInfo[model*4+2],baseScale=modelInfo[model*4+3];
                float worldScale=baseScale*scale;
                float[] transform=new float[16];
                Matrix.setIdentityM(transform,0);
                Matrix.translateM(transform,0,x,y,z);
                Matrix.rotateM(transform,0,(float)Math.toDegrees(yaw),0,1,0);
                Matrix.scaleM(transform,0,worldScale,worldScale,worldScale);
                Matrix.translateM(transform,0,-cx,-minY,-cz);
                engine.getTransformManager().setTransform(engine.getTransformManager().getInstance(root),transform);
                props.add(new PropInstance(x,z,selected));
            }
            asset.releaseSourceData();
        }
    }

    private void loadGun() throws Exception {
        byte[] bytes=readAsset("models/m1911.glb");
        gunAsset=assetLoader.createAsset(ByteBuffer.wrap(bytes));
        if(gunAsset==null) throw new IllegalStateException("M1911 GLB parse failed");
        ownedAssets.add(gunAsset);
        resourceLoader.loadResources(gunAsset);
        gunInstance=gunAsset.getInstance();
        scene.addEntities(gunInstance.getEntities());
        gunVisible=true;
        gunAsset.releaseSourceData();
    }

    private void updateCameraAndGun() {
        float[] state=nativeGetCameraState();
        if(state==null || state.length<11) return;
        float ex=state[0],ey=state[1],ez=state[2],tx=state[3],ty=state[4],tz=state[5];
        float fov=(float)Math.toDegrees(state[9]);
        camera.lookAt(ex,ey,ez,tx,ty,tz,state[6],state[7],state[8]);
        camera.setProjection(fov,(double)Math.max(1,getWidth())/Math.max(1,getHeight()),0.08,700.0,Camera.Fov.VERTICAL);
        if(gunInstance==null) return;
        boolean visible=state[10]<0.5f;
        if(visible!=gunVisible) {
            int[] entities=gunInstance.getEntities();
            if(visible) scene.addEntities(entities); else scene.removeEntities(entities);
            gunVisible=visible;
        }
        if(!visible) return;
        Matrix.setLookAtM(viewMatrix,0,ex,ey,ez,tx,ty,tz,state[6],state[7],state[8]);
        if(!Matrix.invertM(cameraWorld,0,viewMatrix,0)) return;
        Matrix.setIdentityM(weaponBasis,0);
        float gs=.22f;
        weaponBasis[0]=0;weaponBasis[1]=0;weaponBasis[2]=-gs;
        weaponBasis[4]=0;weaponBasis[5]=gs;weaponBasis[6]=0;
        weaponBasis[8]=gs;weaponBasis[9]=0;weaponBasis[10]=0;
        Matrix.setRotateM(rotationZ,0,0f,0,0,1);
        Matrix.setRotateM(rotationX,0,0f,1,0,0);
        Matrix.multiplyMM(weaponPose,0,rotationZ,0,rotationX,0);
        Matrix.multiplyMM(tempMatrix,0,weaponBasis,0,weaponPose,0);
        Matrix.setIdentityM(localGun,0);
        Matrix.translateM(localGun,0,.20f,-.14f,-.36f);
        Matrix.multiplyMM(tempMatrix,0,localGun,0,tempMatrix,0);
        Matrix.multiplyMM(localGun,0,cameraWorld,0,tempMatrix,0);
        engine.getTransformManager().setTransform(
                engine.getTransformManager().getInstance(gunInstance.getRoot()),localGun);
    }

    private void updateDistanceVisibility(float eyeX,float eyeZ) {
        for(PropInstance prop:props) {
            float dx=prop.x-eyeX,dz=prop.z-eyeZ;
            boolean visible=dx*dx+dz*dz<=10000.0f;
            if(visible!=prop.inScene) {
                if(visible) scene.addEntities(prop.entities); else scene.removeEntities(prop.entities);
                prop.inScene=visible;
            }
        }
    }

    @Override public void doFrame(long frameTimeNanos) {
        if(!resumed || destroyed) return;
        captureNativeEvents();
        if(performanceWindowStartNanos==0L) performanceWindowStartNanos=frameTimeNanos;
        try {
            if(!sceneReady) tryLoadScene();
            if(sceneReady && uiHelper.isReadyToRender() && swapChain!=null) {
                nativeSetGameViewport(Math.max(1,getWidth()),Math.max(1,getHeight()));
                updateCameraAndGun();
                float[] state=nativeGetCameraState();
                if(state!=null && state.length>=3) updateDistanceVisibility(state[0],state[2]);
                resourceLoader.asyncUpdateLoad();
                assetLoader.gc();
                if(renderer.beginFrame(swapChain,frameTimeNanos)) {
                    renderer.render(filamentView);
                    renderer.endFrame();
                    performanceWindowFrames++;
                }
            }
        } catch(Throwable error) {
            Log.e(TAG,"Filament frame failed",error);
            AnalyticsBridge.captureRenderError("filament_frame",error.getClass().getSimpleName());
        }
        capturePerformanceSample(frameTimeNanos);
        Choreographer.getInstance().postFrameCallback(this);
    }

    private void captureNativeEvents() {
        int[] counters=legacySimulationView.eventCounters();
        if(counters==null || counters.length<2) return;
        int shots=counters[0],reloads=counters[1];
        if(shots>lastShotEventCount) {
            AnalyticsBridge.captureCountEvent("game_weapon_fired",shots-lastShotEventCount);
            lastShotEventCount=shots;
        } else if(shots<lastShotEventCount) lastShotEventCount=shots;
        if(reloads>lastReloadEventCount) {
            AnalyticsBridge.captureCountEvent("game_weapon_reloaded",reloads-lastReloadEventCount);
            lastReloadEventCount=reloads;
        } else if(reloads<lastReloadEventCount) lastReloadEventCount=reloads;
    }

    private void capturePerformanceSample(long frameTimeNanos) {
        if(performanceWindowStartNanos==0L) performanceWindowStartNanos=frameTimeNanos;
        long elapsed=frameTimeNanos-performanceWindowStartNanos;
        if(elapsed<15_000_000_000L) return;
        if(performanceWindowFrames>0L) {
            double seconds=elapsed/1_000_000_000.0;
            double fps=performanceWindowFrames/seconds;
            double frameTimeMs=1000.0/fps;
            Runtime runtime=Runtime.getRuntime();
            long usedMb=(runtime.totalMemory()-runtime.freeMemory())/(1024L*1024L);
            AnalyticsBridge.capturePerformance(fps,frameTimeMs,usedMb);
        }
        performanceWindowStartNanos=frameTimeNanos;
        performanceWindowFrames=0L;
    }

    @Override public void onNativeWindowChanged(Surface surface) {
        if(engine==null || destroyed) return;
        if(swapChain!=null) engine.destroySwapChain(swapChain);
        swapChain=engine.createSwapChain(surface);
    }

    @Override public void onDetachedFromSurface() {
        if(engine==null || swapChain==null) return;
        engine.destroySwapChain(swapChain);
        engine.flushAndWait();
        swapChain=null;
    }

    @Override public void onResized(int width,int height) {
        if(filamentView!=null) filamentView.setViewport(new Viewport(0,0,width,height));
        if(camera!=null) camera.setProjection(67.6,(double)Math.max(1,width)/Math.max(1,height),0.08,700.0,Camera.Fov.VERTICAL);
        nativeSetGameViewport(width,height);
    }

    public void resumeRenderer() {
        if(destroyed || resumed) return;
        resumed=true;
        Choreographer.getInstance().removeFrameCallback(this);
        Choreographer.getInstance().postFrameCallback(this);
    }

    public void pauseRenderer() {
        resumed=false;
        Choreographer.getInstance().removeFrameCallback(this);
        if(engine!=null) {
            try { engine.flushAndWait(); } catch(Throwable error) { Log.w(TAG,"GPU flush failed",error); }
        }
    }

    public void destroyRenderer() {
        if(destroyed) return;
        destroyed=true;
        resumed=false;
        Choreographer.getInstance().removeFrameCallback(this);
        try {
            uiHelper.detach();
            if(engine!=null) {
                if(terrainEntity!=0) { scene.removeEntity(terrainEntity);engine.destroyEntity(terrainEntity);EntityManager.get().destroy(terrainEntity); }
                if(sunEntity!=0) { scene.removeEntity(sunEntity);engine.destroyEntity(sunEntity);EntityManager.get().destroy(sunEntity); }
                if(skybox!=null) engine.destroySkybox(skybox);
                for(FilamentAsset asset:ownedAssets) assetLoader.destroyAsset(asset);
                if(resourceLoader!=null) resourceLoader.destroy();
                if(assetLoader!=null) assetLoader.destroy();
                if(materialProvider!=null) materialProvider.destroyMaterials();
                if(terrainMaterialInstance!=null) engine.destroyMaterialInstance(terrainMaterialInstance);
                if(terrainMaterial!=null) engine.destroyMaterial(terrainMaterial);
                if(terrainVertexBuffer!=null) engine.destroyVertexBuffer(terrainVertexBuffer);
                if(terrainIndexBuffer!=null) engine.destroyIndexBuffer(terrainIndexBuffer);
                if(filamentView!=null) engine.destroyView(filamentView);
                if(scene!=null) engine.destroyScene(scene);
                if(renderer!=null) engine.destroyRenderer(renderer);
                if(camera!=null) { engine.destroyCameraComponent(camera.getEntity());EntityManager.get().destroy(camera.getEntity()); }
                engine.destroy();
            }
        } catch(Throwable error) { Log.w(TAG,"Filament cleanup failed",error); }
    }

    @Override protected void onDetachedFromWindow() {
        pauseRenderer();
        super.onDetachedFromWindow();
    }

    static native void nativeSetFilamentSceneMode(boolean enabled);
    private static native void nativeSetGameViewport(int width,int height);
    private static native float[] nativeGetWorldProps();
    private static native float[] nativeGetPropModelInfo();
    private static native float[] nativeGetCameraState();
    private static native float nativeGetTerrainHeight(float x,float z);
    private static native float[] nativeGetTerrainVertices();
    private static native int[] nativeGetTerrainIndices();
}
