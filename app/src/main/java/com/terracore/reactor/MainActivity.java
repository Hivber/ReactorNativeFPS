package com.terracore.reactor;
import android.app.Activity;
import android.os.Bundle;
import android.os.Build;
import android.view.MotionEvent;
import android.view.Display;
import android.view.View;
import android.view.WindowManager;
import android.opengl.GLSurfaceView;
import android.content.pm.ActivityInfo;
import android.content.Intent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.Color;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.LinearGradient;
import android.graphics.Shader;
import android.util.SparseIntArray;
import android.util.Log;
import android.util.Base64;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.util.ArrayList;
import java.util.Iterator;
import java.io.IOException;
import android.media.AudioAttributes;
import android.media.SoundPool;
import java.security.SecureRandom;

public final class MainActivity extends Activity {
 private enum GameState { LOBBY, LOADING, GAMEPLAY }
 private static final boolean ENABLE_HUD_STATE_REFRESH_FOR_AB = true;
 private FilamentGameView game;private HudView hud;private GameSettingsView settingsView;private LoadingView loading;private CheatOverlayView cheatOverlay;private PerformanceMonitorView performanceMonitor;private GameRenderer audioBridge;private long lastHudRefreshNanos;private float requestedDisplayRefreshRate;
 private FrameLayout root;private StartMenuView startMenu;private GameState gameState=GameState.LOBBY;
 private final float[] renderedCameraState=new float[11];private final Object renderedCameraStateLock=new Object();
 @Override public void onCreate(Bundle state){
  super.onCreate(state);
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  applyPreferredDisplayRefreshRate();
  WindowManager.LayoutParams frameRateParams=getWindow().getAttributes();frameRateParams.preferredRefreshRate=0.0f;getWindow().setAttributes(frameRateParams);
  setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
  getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
  root=new FrameLayout(this);root.setMotionEventSplittingEnabled(true);
  startMenu=new StartMenuView(this,this::startGameplay);
  root.addView(startMenu,new FrameLayout.LayoutParams(-1,-1));
  setContentView(root);
  LocalAssetSource.setProgressListener((assetPath,received,total)->runOnUiThread(()->{if(loading!=null)loading.setDownloadProgress(assetPath,received,total);}));
 }
 private void startGameplay(){
  if(gameState!=GameState.LOBBY||root==null||isFinishing())return;
  gameState=GameState.LOADING;
  final StartMenuView menu=startMenu;
  loading=new LoadingView(()->{
   if(gameState==GameState.LOADING){
    gameState=GameState.GAMEPLAY;
    Log.i("ReactorLifecycle","Internal state transition: LOADING -> GAMEPLAY");
   }
  });
  root.addView(loading,new FrameLayout.LayoutParams(-1,-1));
  loading.setProgress(1,"正在连接本机资源服务器");
  loading.armStartupWatchdog();
  loading.animate().alpha(1f).setDuration(120L).start();
  Log.i("ReactorLifecycle","Internal state transition: LOBBY -> LOADING (resource preflight)");
  Thread preflight=new Thread(()->{
   try{
    int entries=LocalAssetSource.checkServer();
    runOnUiThread(()->{
     if(isFinishing()||gameState!=GameState.LOADING)return;
     loading.setProgress(3,"资源清单校验完成  /  "+entries+" 项，正在初始化游戏");
     launchGameplay(menu);
    });
   }catch(Exception error){
    Log.e("ReactorLifecycle","Local resource server preflight failed",error);
    runOnUiThread(()->{
     if(gameState!=GameState.LOADING)return;
     loading.setProgress(100,"渲染初始化失败：无法连接本机资源服务器，请启动 Termux 服务");
     gameState=GameState.LOBBY;
     loading.postDelayed(()->{
      if(loading!=null){root.removeView(loading);loading=null;}
      if(menu!=null){menu.setVisibility(View.VISIBLE);menu.setAlpha(1f);}
     },4500L);
    });
   }
  },"Reactor-Resource-Preflight");
  preflight.setDaemon(true);
  preflight.start();
 }
 private void launchGameplay(StartMenuView menu){
  if(gameState!=GameState.LOADING||isFinishing())return;
  audioBridge=new GameRenderer(this);
  game=new FilamentGameView(this);root.addView(game,new FrameLayout.LayoutParams(-1,-1));
  cheatOverlay=new CheatOverlayView(this);cheatOverlay.setVisibility(View.GONE);root.addView(cheatOverlay,new FrameLayout.LayoutParams(-1,-1));
  hud=new HudView();root.addView(hud,new FrameLayout.LayoutParams(-1,-1));
  performanceMonitor=new PerformanceMonitorView(this);root.addView(performanceMonitor,new FrameLayout.LayoutParams(-1,-1));
  settingsView=new GameSettingsView(this,game);root.addView(settingsView,new FrameLayout.LayoutParams(-1,-1));
  if(menu!=null)menu.animate().alpha(0f).setDuration(180L).withEndAction(()->{
   root.removeView(menu);
   if(startMenu==menu)startMenu=null;
  }).start();
  loading.bringToFront();
  if(cheatOverlay!=null)cheatOverlay.onResume();
  if(game!=null)game.onResume();
  Log.i("ReactorLifecycle","Resource manifest accepted; Filament runtime initialization started");
 }
 @Override protected void onPause(){if(loading!=null)loading.pauseStartupWatchdog();PerformanceMonitor.stopBackgroundSampler();if(hud!=null)hud.releaseControls();if(game!=null)game.releaseTouches();if(cheatOverlay!=null)cheatOverlay.onPause();super.onPause();if(game!=null){game.onPause();game.savePersistentState(true);}else if(audioBridge!=null)audioBridge.savePersistentState(true);}
 @Override protected void onResume(){super.onResume();applyPreferredDisplayRefreshRate();PerformanceMonitor.startBackgroundSampler();if(game!=null)game.onResume();if(loading!=null)loading.armStartupWatchdog();if(cheatOverlay!=null){cheatOverlay.onResume();requestCheatOverlayRender();}}
 @Override protected void onDestroy(){if(loading!=null)loading.pauseStartupWatchdog();PerformanceMonitor.stopBackgroundSampler();if(game!=null)game.shutdown();if(audioBridge!=null)audioBridge.release();PerformanceMonitor.shutdownStartupDiagnostics();super.onDestroy();}
 private void applyPreferredDisplayRefreshRate(){
  Display display=getWindowManager().getDefaultDisplay();
  if(display==null)return;
  float best=display.getRefreshRate();
  if(Build.VERSION.SDK_INT>=23){
   Display.Mode current=display.getMode();
   int width=current.getPhysicalWidth(),height=current.getPhysicalHeight();
   for(Display.Mode mode:display.getSupportedModes()){
    if(mode.getPhysicalWidth()==width&&mode.getPhysicalHeight()==height)
     best=Math.max(best,mode.getRefreshRate());
   }
  }
  if(!(best>0.0f))return;
  requestedDisplayRefreshRate=best;
  WindowManager.LayoutParams params=getWindow().getAttributes();
  if(Math.abs(params.preferredRefreshRate-best)>0.1f){
   params.preferredRefreshRate=best;
   getWindow().setAttributes(params);
  }
  Log.i("ReactorPerf","Requested highest supported display refresh rate="+best+"Hz");
 }
 float getRequestedDisplayRefreshRate(){return requestedDisplayRefreshRate;}
 void initializeNativeGameState(){GameRenderer.nativeInitializeFilamentState();if(audioBridge!=null)audioBridge.restorePersistentState();}
 void restorePersistentWorldState(){if(audioBridge!=null)audioBridge.restorePersistentWorldState();}
 void savePersistentStateIfDue(){if(audioBridge!=null)audioBridge.savePersistentStateIfDue();}
 void savePersistentStateNow(boolean durable){if(audioBridge!=null)audioBridge.savePersistentState(durable);}
 void restoreSavedBuildings(){
  try{
   String encoded=getSharedPreferences("reactor_player_save",Context.MODE_PRIVATE).getString("building_state_v1",null);
   if(encoded==null||encoded.isEmpty())return;
   byte[] raw=Base64.decode(encoded,Base64.DEFAULT);if(raw.length<12||(raw.length%4)!=0)return;
   ByteBuffer b=ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);int[] state=new int[raw.length/4];
   for(int i=0;i<state.length;i++)state[i]=b.getInt();
   if(!GameRenderer.nativeRestoreBuildingState(state))android.util.Log.e("ReactorFPS-Save","Building state failed validation after world initialization");
  }catch(RuntimeException error){android.util.Log.e("ReactorFPS-Save","Unable to restore building state",error);}
 }
 void pollAudio(long audioState){int shotEvent=audioBridge!=null?audioBridge.pollAudio(audioState):-1;long now=System.nanoTime();if(hud!=null&&ENABLE_HUD_STATE_REFRESH_FOR_AB&&(lastHudRefreshNanos==0L||now-lastHudRefreshNanos>=100_000_000L)){lastHudRefreshNanos=now;hud.refreshIfChanged(shotEvent);}}
 void publishFilamentLoading(int progress,String message){runOnUiThread(()->{if(loading!=null)loading.setProgress(progress,message);});}
 void publishFilamentFirstFrame(){if(loading!=null)loading.markFirstFrameReady();}
 void publishFilamentTargetProp(float[] state){runOnUiThread(()->{if(hud!=null)hud.setTargetProp(state);});}
 void publishRenderedCameraState(float[] state){
  if(state==null||state.length<8)return;
  synchronized(renderedCameraStateLock){System.arraycopy(state,0,renderedCameraState,0,Math.min(state.length,renderedCameraState.length));}
 }
 void copyRenderedCameraState(float[] out){
  if(out==null||out.length<8)return;
  synchronized(renderedCameraStateLock){System.arraycopy(renderedCameraState,0,out,0,Math.min(out.length,renderedCameraState.length));}
 }
 static void filamentPrepareTerrain(){GameRenderer.nativePrepareFilament();}
 static boolean filamentLoadModel(String name,byte[] bytes){return GameRenderer.nativeLoadModel(name,bytes);}
 static boolean filamentScanModelGeometry(String name,byte[] bytes){return GameRenderer.nativeScanModelGeometry(name,bytes);}
 static void filamentSetWorldSeed(long seed){GameRenderer.nativeSetWorldSeed(seed);}
 static void filamentRebuildWorldPhysics(){GameRenderer.nativeRebuildWorldPhysics();}
 static boolean filamentSetModelBounds(String name,float minX,float minY,float minZ,float maxX,float maxY,float maxZ){return GameRenderer.nativeSetModelBounds(name,minX,minY,minZ,maxX,maxY,maxZ);}
 static float[] filamentWorldProps(){return GameRenderer.nativeGetWorldProps();}
 static float[] filamentCameraState(){return GameRenderer.nativeGetCameraState();}
 static float[] filamentWeaponTransform(){return GameRenderer.nativeGetWeaponTransform();}
 static void filamentCameraStateInto(float[] out){GameRenderer.nativeGetCameraStateInto(out);}
 static float[] filamentTargetProp(){return GameRenderer.nativeGetTargetProp();}
 static void filamentWeaponTransformInto(float[] out){GameRenderer.nativeGetWeaponTransformInto(out);}
 static float[] filamentTerrainVertices(){return GameRenderer.nativeGetTerrainVertices();}
 static int[] filamentTerrainIndices(){return GameRenderer.nativeGetTerrainIndices();}
 static byte[] filamentTerrainTexture(int index){return GameRenderer.nativeGetTerrainTexture(index);}
 static int[] filamentHudStats(){return GameRenderer.nativeGetHudStats();}
 static boolean filamentUseItem(int item){return GameRenderer.nativeUseItem(item);}
 static boolean filamentCraftAmmo(){return GameRenderer.nativeCraftAmmo();}
 static boolean filamentCraftRecipe(int recipe){return GameRenderer.nativeCraftRecipe(recipe);}
 static void filamentInventorySlotsInto(int[] out){GameRenderer.nativeGetInventorySlotsInto(out);}
 static boolean filamentQueueInventoryMove(int from,int to){return GameRenderer.nativeQueueInventoryMove(from,to);}
 static boolean filamentQueueInventoryDrop(int slot){return GameRenderer.nativeQueueInventoryDrop(slot);}
 static boolean filamentQueueInventorySplit(int from,int to,int amount){return GameRenderer.nativeQueueInventorySplit(from,to,amount);}
 static void filamentHudStatsInto(int[] out){GameRenderer.nativeGetHudStatsInto(out);}
 static int filamentShotEventCount(){return GameRenderer.nativeGetShotEventCount();}
 static long filamentImpactAudioState(){return GameRenderer.nativeGetImpactAudioState();}
 void pollFilamentAudio(long state){if(audioBridge!=null)audioBridge.pollAudio(state);}
 static int filamentPickupEventCount(){return GameRenderer.nativeGetPickupEventCount();}
 static float[] filamentCombatEvents(){return GameRenderer.nativeGetCombatEvents();}
 static int filamentAnimalStatesInto(float[] out){return GameRenderer.nativeGetAnimalStatesInto(out);}
 static int filamentAnimalDropStatesInto(float[] out){return GameRenderer.nativeGetAnimalDropStatesInto(out);}
 static int filamentCheatDropStatesInto(float[] out){return GameRenderer.nativeGetCheatDropStatesInto(out);}
 static void filamentPhysicsTimingInto(long[] out){GameRenderer.nativeGetPhysicsTimingInto(out);}
 static int filamentSelectedTool(){return GameRenderer.nativeGetSelectedTool();}
 static int filamentToolSwingEventCount(){return GameRenderer.nativeGetToolSwingEventCount();}
 static int filamentBulletMarkRevision(){return GameRenderer.nativeGetBulletMarkRevision();}
 static float[] filamentBulletMarks(){return GameRenderer.nativeGetBulletMarks();}
 static long filamentSimulationTick(float deltaSeconds){return GameRenderer.nativeSimulationTick(deltaSeconds);}
 static void filamentSetRenderSize(int w,int h){GameRenderer.nativeSetRenderSize(w,h);}
 static void filamentTouch(int id,int action,float x,float y,int w,int h){GameRenderer.nativeTouch(id,action,x,y,w,h);}
 static void filamentControl(int id,boolean down){GameRenderer.nativeControl(id,down);}
 static int filamentAddBuildingCollider(float x,float y,float z,float halfX,float halfY,float halfZ,float yaw){return GameRenderer.nativeAddBuildingCollider(x,y,z,halfX,halfY,halfZ,yaw);}
 static boolean filamentRemoveBuildingCollider(int handle){return GameRenderer.nativeRemoveBuildingCollider(handle);}
 static boolean filamentPlaceBuilding(int type){return GameRenderer.nativePlaceBuilding(type);}
 static boolean filamentCommitBuildingPlacement(int type,float x,float z,float yaw,float baseY,int supportId){return GameRenderer.nativeCommitBuildingPlacement(type,x,z,yaw,baseY,supportId);}
 static int[] filamentBuildingPreview(int type){return GameRenderer.nativeGetBuildingPreview(type);}
 static int[] filamentBuildingState(){return GameRenderer.nativeGetBuildingState();}
 static void filamentRotateBuilding(){GameRenderer.nativeRotateBuilding();}
 static void filamentSetCheatFlags(int flags){GameRenderer.nativeSetCheatFlags(flags);}
 static int filamentGetCheatFlags(){return GameRenderer.nativeGetCheatFlags();}
 static void filamentDrawCheatConsole(int w,int h,boolean open,boolean spawnPage){GameRenderer.nativeDrawCheatConsole(w,h,open,spawnPage);}
 static void filamentDrawCheatConsoleOverlay(int w,int h,boolean open,boolean spawnPage){GameRenderer.nativeDrawCheatConsoleOverlay(w,h,open,spawnPage);}
 static float[] filamentCheatDropStates(){return GameRenderer.nativeGetCheatDropStates();}
 static boolean filamentSpawnCheatItem(int model){return GameRenderer.nativeSpawnCheatItem(model)>0;}
 static void filamentSetCheatConsoleFontAtlas(Bitmap atlas){GameRenderer.nativeSetCheatConsoleFontAtlas(atlas);}
 static int filamentHitCheatConsole(float x,float y,int w,int h,boolean spawnPage){return GameRenderer.nativeHitCheatConsole(x,y,w,h,spawnPage);}
 void requestCheatOverlayRender(){if(cheatOverlay==null)return;boolean visible=cheatConsoleOpen||(hud!=null&&hud.spawnMenuOpen);int visibility=visible?View.VISIBLE:View.GONE;if(cheatOverlay.getVisibility()!=visibility)cheatOverlay.setVisibility(visibility);if(visible)cheatOverlay.requestRender();}
 boolean isManagementOpen(){return cheatConsoleOpen;}
 boolean isCheatSpawnMenuOpen(){return hud!=null&&hud.spawnMenuOpen;}
 static void filamentReleaseTouches(){GameRenderer.nativeReleaseTouches();}

 private final class CheatOverlayView extends GLSurfaceView {
  CheatOverlayView(Context context){
   super(context);
   setEGLContextClientVersion(3);
   setEGLConfigChooser(8,8,8,8,16,0);
   getHolder().setFormat(android.graphics.PixelFormat.TRANSLUCENT);
   setZOrderMediaOverlay(true);
   setPreserveEGLContextOnPause(true);
   setRenderer(new GLSurfaceView.Renderer(){
    @Override public void onSurfaceCreated(GL10 gl,EGLConfig config){
     android.opengl.GLES20.glClearColor(0f,0f,0f,0f);
     android.opengl.GLES20.glDisable(android.opengl.GLES20.GL_DEPTH_TEST);
     android.opengl.GLES20.glDisable(android.opengl.GLES20.GL_CULL_FACE);
    }
    @Override public void onSurfaceChanged(GL10 gl,int width,int height){
     android.opengl.GLES20.glViewport(0,0,width,height);
    }
    @Override public void onDrawFrame(GL10 gl){
     android.opengl.GLES20.glClear(android.opengl.GLES20.GL_COLOR_BUFFER_BIT|android.opengl.GLES20.GL_DEPTH_BUFFER_BIT);
     MainActivity.filamentDrawCheatConsoleOverlay(getWidth(),getHeight(),isManagementOpen(),isCheatSpawnMenuOpen());
    }
   });
   setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
  }
 }
 private final class LoadingView extends View {
  private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
  private Runnable onComplete;
  private int progress=0;
  private String message="正在初始化渲染器";
  private long finishAt=0;
  private final StartupGate startupGate=new StartupGate();
  private static final long STARTUP_WATCHDOG_MS=120000L;
  private final Runnable startupWatchdog=()->{
   if(gameState!=GameState.LOADING||!startupGate.shouldWaitForFirstFrame())return;
   startupGate.markFailed();
   message="渲染帧异常：首帧等待超时（120秒），未跳过首帧门控；请检查 ReactorFilament 启动日志";
   Log.e("ReactorLifecycle","Startup watchdog expired: progress="+progress+", stage="+message+", firstFrameReady="+startupGate.isFirstFrameReady());
   invalidate();
  };
  LoadingView(Runnable onComplete){super(MainActivity.this);this.onComplete=onComplete;setLayerType(View.LAYER_TYPE_SOFTWARE,null);setClickable(true);}
  void armStartupWatchdog(){removeCallbacks(startupWatchdog);if(gameState==GameState.LOADING&&startupGate.shouldWaitForFirstFrame())postDelayed(startupWatchdog,STARTUP_WATCHDOG_MS);}
  void pauseStartupWatchdog(){removeCallbacks(startupWatchdog);}
  void setProgress(int value,String text){
   if(startupGate.isFailed())return;
   progress=Math.max(0,Math.min(100,value));
   message=text==null||text.trim().isEmpty()?"正在初始化渲染器":text;
   if(message.startsWith("渲染初始化失败")||message.startsWith("渲染帧异常"))startupGate.markFailed();
   if(startupGate.isFailed()||startupGate.isFirstFrameReady())removeCallbacks(startupWatchdog);
   if(startupGate.isComplete(progress)&&finishAt==0)finishAt=System.currentTimeMillis();
   if(startupGate.shouldWaitForFirstFrame())armStartupWatchdog();
   invalidate();
  }
  void setDownloadProgress(String assetPath,long received,long total){
   if(startupGate.isFailed()||startupGate.isFirstFrameReady())return;
   double done=total>0?Math.min(100.0,received*100.0/total):0.0;
   message="正在下载 "+assetPath+"  "+String.format(java.util.Locale.ROOT,"%.1f / %.1f MB",received/1048576.0,total/1048576.0)+" ("+String.format(java.util.Locale.ROOT,"%.0f%%",done)+")";
   invalidate();
  }
  void markFirstFrameReady(){
   removeCallbacks(startupWatchdog);
   startupGate.markFirstFrameReady();
   if(startupGate.isComplete(progress)&&finishAt==0)finishAt=System.currentTimeMillis();
   invalidate();
  }
  private void label(Canvas c,String value,float x,float y,float size,int color,boolean bold){
   p.setShader(null);p.setStyle(Paint.Style.FILL);p.setColor(color);
   p.setTypeface(Typeface.create("sans-serif-condensed",bold?Typeface.BOLD:Typeface.NORMAL));
   p.setTextSize(size);p.setTextAlign(Paint.Align.LEFT);c.drawText(value,x,y,p);
  }
  private String displayStage(){
   if(startupGate.isFailed())return message;
   if(message.contains("正在上传模型和材质资源")||message.contains("正在上传模型和材质资源"))
    return "正在加载模型与材质";
   if(message.startsWith("Filament 主场景已加载"))return startupGate.isFirstFrameReady()?"场景加载完成":"正在等待首帧渲染";
   return message;
  }
  @Override protected void onDraw(Canvas c){
   super.onDraw(c);
   float w=getWidth(),h=getHeight(),u=Math.min(w/16f,h/9f);
   p.setShader(new LinearGradient(0,0,w,h,new int[]{0xff101b1d,0xff203431,0xff0b1214},null,Shader.TileMode.CLAMP));
   c.drawRect(0,0,w,h,p);p.setShader(null);
   p.setColor(0xff172624);c.drawRect(0,h*.13f,w,h*.87f,p);
   p.setColor(0xff2c4039);c.drawRect(0,h*.13f,w,h*.135f,p);c.drawRect(0,h*.865f,w,h*.87f,p);
   label(c,"REACTOR",w*.075f,h*.22f,u*.28f,0xfff0eee4,true);
   label(c,"NATIVE SURVIVAL  /  WORLD INITIALIZATION",w*.075f,h*.265f,u*.13f,0xff91a39a,false);
   label(c,"正在部署",w*.075f,h*.43f,u*.48f,0xfff0eee4,true);
   label(c,"隔离区  /  单人行动",w*.075f,h*.82f,u*.14f,0xff87968e,false);
   label(c,"请保持游戏运行，首次进入可能需要更长时间",w*.075f,h*.86f,u*.12f,0xff6f8178,false);

   // Bottom-anchored loading strip. Width is driven only by the real renderer callback.
   float left=w*.055f,right=w*.945f,barY=h*.965f,barH=Math.max(3.0f,u*.055f);
   String stage=displayStage();
   label(c,stage,left,h*.925f,u*.19f,startupGate.isFailed()?0xffff9c88:0xffd8dfd8,true);
   p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));
   p.setTextSize(u*.19f);p.setTextAlign(Paint.Align.RIGHT);
   p.setColor(startupGate.isFailed()?0xffff9c88:0xffe3b66f);
   c.drawText(progress+"%",right,h*.925f,p);
   p.setTextAlign(Paint.Align.LEFT);

   p.setShader(null);p.setStyle(Paint.Style.FILL);p.setColor(0xff344943);
   c.drawRect(left,barY,right,barY+barH,p);
   float filled=left+(right-left)*(progress/100.0f);
   if(filled>left){
    p.setShader(new LinearGradient(left,barY,Math.max(left+1f,filled),barY,
      new int[]{0xffa9783d,0xffffd18a,0xffd5a45d},null,Shader.TileMode.CLAMP));
    c.drawRect(left,barY,filled,barY+barH,p);p.setShader(null);
   }
   // Fine end marker and restrained track divisions.
   p.setColor(0x66899a8e);p.setStrokeWidth(1f);
   for(int i=1;i<20;i++){float tick=left+(right-left)*i/20f;c.drawLine(tick,barY,tick,barY+barH,p);}
   p.setColor(startupGate.isFailed()?0xffff9c88:0xffffd18a);
   c.drawRect(Math.max(left,filled-1f),barY-1f,Math.min(right,filled+1f),barY+barH+1f,p);
   p.setStyle(Paint.Style.FILL);

   if(startupGate.isComplete(progress)){
    if(System.currentTimeMillis()-finishAt>550){setVisibility(View.GONE);if(onComplete!=null){Runnable callback=onComplete;onComplete=null;callback.run();}return;}
    postInvalidateDelayed(80);
   }else if(progress>=100){
    label(c,startupGate.isFailed()?"渲染初始化异常，请检查日志":"正在等待首帧渲染",
      left,h*.885f,u*.14f,startupGate.isFailed()?0xffff9c88:0xffffd18a,false);
    postInvalidateDelayed(250);
   }
  }
 }
 private final class LegacyGameView extends GLSurfaceView {
  private final GameRenderer renderer;
  LegacyGameView(){super(MainActivity.this);setEGLContextClientVersion(3);setPreserveEGLContextOnPause(true);renderer=new GameRenderer(MainActivity.this);setRenderer(renderer);setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
  private void send(int action,int i,MotionEvent e){final int id=e.getPointerId(i);final float x=e.getX(i),y=e.getY(i);final int w=getWidth(),h=getHeight();queueEvent(()->renderer.touch(id,action,x,y,w,h));}
  @Override public boolean onTouchEvent(MotionEvent e){int a=e.getActionMasked(),i=e.getActionIndex();switch(a){case MotionEvent.ACTION_DOWN:case MotionEvent.ACTION_POINTER_DOWN:send(0,i,e);break;case MotionEvent.ACTION_MOVE:for(int p=0;p<e.getPointerCount();p++)send(1,p,e);break;case MotionEvent.ACTION_POINTER_UP:case MotionEvent.ACTION_UP:send(2,i,e);break;case MotionEvent.ACTION_CANCEL:queueEvent(renderer::releaseAllTouches);break;default:break;}return true;}
  void releaseTouches(){queueEvent(renderer::releaseAllTouches);}
  void control(int id,boolean down){queueEvent(()->renderer.control(id,down));}
  int[] hudStats(){return renderer.hudStats();}
  void touchExternal(int id,int action,float x,float y){int w=getWidth(),h=getHeight();queueEvent(()->renderer.touch(id,action,x,y,w,h));}
 }
 private volatile boolean cheatConsoleOpen=false;
 private final class HudView extends View {
  private float compassSmoothedHeading=0f;
  private boolean compassHeadingInitialized=false;
  private long compassLastFrameNanos=0L;
  private final Paint p=new Paint(3);private final SparseIntArray active=new SparseIntArray();private final int[] lastHudStats=new int[14];private final int[] currentHudStats=new int[14];private final ArrayList<CombatText> combatTexts=new ArrayList<>();private final ArrayList<PickupNotice> pickupNotices=new ArrayList<>();private long hitMarkerUntilMs=0,damageVignetteUntilMs=0;private boolean lastHitWasKill=false;private boolean hasHudSnapshot=false;private int lastObservedShotEvent=-1,lastObservedPickupEvent=-1;private float stickX,stickY;private int stickPointer=-1;private boolean thirdPersonMode=false,inventoryOpen=false,buildingMode=false,managementOpen=false,freeBuildCheat=false,godModeCheat=false,freezeSurvivalCheat=false,infiniteAmmoCheat=false,noRecoilCheat=false,noSpreadCheat=false,damageBoostCheat=false,rapidFireCheat=false,speedBoostCheat=false,highJumpCheat=false,rocketAmmoCheat=false;
  private volatile boolean spawnMenuOpen=false;private int selectedBuildType=-1;private int lastShotFlashEvent=0;private long flashUntilMs=0,smokeUntilMs=0;private volatile Bitmap muzzleVfx,sparkVfx,smokeVfx;private final float[] muzzleWeaponTransform=new float[16],muzzleCameraState=new float[8],muzzleScreenPoint=new float[2];private final float[] targetPropState=new float[13];private boolean hasTargetProp=false;
  private static final class CombatText{float x,y;int damage;long born;boolean kill;CombatText(float x,float y,int damage,long born,boolean kill){this.x=x;this.y=y;this.damage=damage;this.born=born;this.kill=kill;}}
  private static final class PickupNotice{int itemId,amount,inventoryTotal;long expiresAtMs;PickupNotice(int itemId,int amount,int inventoryTotal,long expiresAtMs){this.itemId=itemId;this.amount=amount;this.inventoryTotal=inventoryTotal;this.expiresAtMs=expiresAtMs;}}
  HudView(){super(MainActivity.this);initNativeCheatFontAtlas();loadVfx("vfx/kenney/muzzle_01.png",0);loadVfx("vfx/kenney/spark_04.png",1);loadVfx("vfx/kenney/smoke_05.png",2);}
  private void initNativeCheatFontAtlas(){Bitmap atlas=Bitmap.createBitmap(1024,1024,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(atlas);Paint font=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG);font.setTypeface(Typeface.create("sans-serif",Typeface.BOLD));font.setTextSize(31f);font.setColor(0xffffd27a);canvas.drawText("单机调试控制台",8,43,font);String[] labels={"关闭建造限制","无敌模式","停止饥饿与口渴","无限弹药","无后坐力","无散布","伤害倍率 ×5","快速射击","移动速度增强","跳跃高度增强","火箭弹模式"};font.setTextSize(27f);font.setColor(0xffe8eee8);for(int i=0;i<labels.length;i++)canvas.drawText(labels[i],8,64+i*40+30,font);font.setTextSize(27f);font.setColor(0xff79c99a);canvas.drawText("开启",560,40,font);font.setColor(0xffc0c9c1);canvas.drawText("关闭",560,104,font);font.setColor(0xffe8eee8);canvas.drawText("刷出物品",560,168,font);font.setColor(0xffffd27a);canvas.drawText("模型物品刷出",8,543,font);String[] spawnNames={"油桶","弹药箱","宝箱","苹果","鸡","郊狼","鸽子","北极熊","AK-47"};font.setTextSize(27f);font.setColor(0xffe8eee8);for(int i=0;i<spawnNames.length;i++)canvas.drawText(spawnNames[i],8,560+i*40+30,font);canvas.drawText("返回",700,168,font);MainActivity.filamentSetCheatConsoleFontAtlas(atlas);atlas.recycle();}
  void setTargetProp(float[] target){int model=target!=null&&target.length>=13?(int)target[0]:-1;boolean valid=target!=null&&target.length>=13&&(model==1||model==2||model==3||model==4||model==5||model==6||model==7||(model>=11&&model<=13)||model==17||model==18||model==20||model==21||model==22)&&target[8]<0.5f;boolean changed=valid!=hasTargetProp;if(valid){for(int i=0;i<13;i++){if(Math.abs(targetPropState[i]-target[i])>0.025f){changed=true;break;}}System.arraycopy(target,0,targetPropState,0,13);}hasTargetProp=valid;if(changed)postInvalidate();}
  void refreshIfChanged(int shot){boolean changed=!hasHudSnapshot||shot!=lastObservedShotEvent;int pickups=MainActivity.filamentPickupEventCount();if(pickups!=lastObservedPickupEvent){lastObservedPickupEvent=pickups;changed=true;}synchronized(currentHudStats){game.hudStatsInto(currentHudStats);for(int i=0;i<currentHudStats.length;i++){int value=currentHudStats[i];if(i==4)value=value>0?1:0;if(!hasHudSnapshot||lastHudStats[i]!=value)changed=true;lastHudStats[i]=value;}}if(changed){hasHudSnapshot=true;lastObservedShotEvent=shot;postInvalidate();}}
  private void loadVfx(String asset,int slot){Thread worker=new Thread(()->{try{byte[] bytes=LocalAssetSource.read(MainActivity.this,asset,8*1024*1024);BitmapFactory.Options options=new BitmapFactory.Options();options.inPreferredConfig=Bitmap.Config.ARGB_8888;options.inSampleSize=2;Bitmap bitmap=BitmapFactory.decodeByteArray(bytes,0,bytes.length,options);post(()->{if(slot==0)muzzleVfx=bitmap;else if(slot==1)sparkVfx=bitmap;else smokeVfx=bitmap;invalidate();});}catch(Exception error){android.util.Log.e("ReactorVFX","External VFX unavailable: "+asset,error);}},"Reactor-VFX-"+slot);worker.setDaemon(true);worker.start();}
  private float radius(){return Math.min(getWidth(),getHeight())*.052f;}
  private boolean isPlayerDead(){
   synchronized(currentHudStats){return hasHudSnapshot&&currentHudStats[3]<=0;}
  }
  private int hit(float x,float y){
   if(isPlayerDead())return 12;
   float w=getWidth(),h=getHeight(),r=radius();
   if(inventoryOpen){if(x>w*.86f&&y<h*.14f)return 9;return 10;}
   if(managementOpen){int nativeControl=MainActivity.filamentHitCheatConsole(x,y,(int)w,(int)h,spawnMenuOpen);if(nativeControl!=0)return nativeControl;}
   if(rectHit(x,y,w*.405f,h*.095f,w*.535f,h*.165f))return 13;
   if(rectHit(x,y,w*.555f,h*.095f,w*.695f,h*.165f))return 19;
   if(rectHit(x,y,w*.815f,h*.075f,w*.985f,h*.165f))return 7;
   if(buildingMode&&rectHit(x,y,w*.35f,h*.185f,w*.72f,h*.295f)){
    if(rectHit(x,y,w*.35f,h*.185f,w*.47f,h*.255f))return 14;
    if(rectHit(x,y,w*.48f,h*.185f,w*.60f,h*.255f))return 15;
    if(rectHit(x,y,w*.61f,h*.185f,w*.72f,h*.255f))return 16;
    if(selectedBuildType>=0&&rectHit(x,y,w*.405f,h*.265f,w*.60f,h*.325f))return x<w*.50f?17:18;
   }
   for(int slot=0;slot<3;slot++){float cx=w*(.40f+slot*.10f);if(rectHit(x,y,cx-w*.045f,h*.875f,cx+w*.045f,h*.985f))return 50+slot;}
   if(circleHit(x,y,w*.29f,h*.075f,r*.68f))return 9;
   if(circleHit(x,y,w*.085f,h*.56f,r*.92f))return 1;
   if(circleHit(x,y,w*.90f,h*.70f,r*1.30f))return 1;
   if(circleHit(x,y,w*.78f,h*.69f,r*1.02f))return 2;
   if(circleHit(x,y,w*.91f,h*.855f,r*1.00f))return 3;
   if(circleHit(x,y,w*.81f,h*.90f,r*.98f))return 4;
   if(circleHit(x,y,w*.70f,h*.90f,r*.98f))return 5;
   if(circleHit(x,y,w*.52f,h*.77f,r*.92f))return 8;
   if(isContainerTarget()){float unit=Math.min(w,h),left=w*.5f+unit*.055f,top=h*.5f+unit*.012f,right=left+unit*.112f,bottom=top+unit*.060f;if(x>=left&&x<=right&&y>=top&&y<=bottom)return 11;}
   return 0;
  }
  private void applyCheatFlags(){MainActivity.filamentSetCheatFlags((freeBuildCheat?1:0)|(godModeCheat?2:0)|(freezeSurvivalCheat?4:0)|(infiniteAmmoCheat?8:0)|(noRecoilCheat?16:0)|(noSpreadCheat?32:0)|(damageBoostCheat?64:0)|(rapidFireCheat?128:0)|(speedBoostCheat?256:0)|(highJumpCheat?512:0)|(rocketAmmoCheat?1024:0));}
  private boolean rectHit(float x,float y,float l,float t,float r,float b){return x>=l&&x<=r&&y>=t&&y<=b;}
  private boolean circleHit(float x,float y,float cx,float cy,float radius){float dx=x-cx,dy=y-cy;return dx*dx+dy*dy<=radius*radius;}
  private float dist(float x,float y,float cx,float cy){float dx=x-cx,dy=y-cy;return (float)Math.sqrt(dx*dx+dy*dy);}
  private void icon(Canvas c,float x,float y,float r,int type){
   p.setColor(Color.WHITE);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2.4f,r*.105f));p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);
   float u=r*.48f;
   if(type==1){c.save();c.rotate(-42,x,y);android.graphics.RectF bullet=new android.graphics.RectF(x-u*.22f,y-u*.72f,x+u*.22f,y+u*.50f);c.drawRoundRect(bullet,u*.12f,u*.12f,p);c.drawArc(new android.graphics.RectF(x-u*.22f,y-u*.88f,x+u*.22f,y-u*.38f),180,180,false,p);c.drawLine(x-u*.22f,y+u*.18f,x+u*.22f,y+u*.18f,p);c.drawLine(x-u*.22f,y+u*.38f,x+u*.22f,y+u*.38f,p);c.restore();}
   else if(type==2){c.drawCircle(x,y,u*.68f,p);c.drawLine(x-u,y,x-u*.3f,y,p);c.drawLine(x+u*.3f,y,x+u,y,p);c.drawLine(x,y-u,x,y-u*.3f,p);c.drawLine(x,y+u*.3f,x,y+u,p);c.drawCircle(x,y,u*.16f,p);}
   else if(type==3){c.drawLine(x,y+u*.9f,x,y-u*.35f,p);c.drawLine(x,y-u*.35f,x-u*.38f,y+u*.05f,p);c.drawLine(x,y-u*.35f,x+u*.38f,y+u*.05f,p);c.drawCircle(x,y+u*.55f,u*.15f,p);}
   else if(type==4){c.drawCircle(x-u*.2f,y-u*.48f,u*.17f,p);c.drawLine(x-u*.1f,y-u*.25f,x+u*.25f,y+u*.12f,p);c.drawLine(x+u*.25f,y+u*.12f,x+u*.68f,y+u*.12f,p);c.drawLine(x+u*.05f,y-u*.02f,x-u*.45f,y+u*.48f,p);c.drawLine(x+u*.25f,y+u*.12f,x+u*.5f,y+u*.55f,p);}
   else if(type==5){android.graphics.RectF a=new android.graphics.RectF(x-u,y-u,x+u,y+u);c.drawArc(a,35,285,false,p);c.drawLine(x+u*.83f,y-u*.1f,x+u*.35f,y-u*.12f,p);c.drawLine(x+u*.83f,y-u*.1f,x+u*.72f,y-u*.58f,p);}
   else if(type==6){c.drawLine(x-u,y-u*.35f,x+u*.75f,y-u*.35f,p);c.drawLine(x+u*.75f,y-u*.35f,x+u*.4f,y-u*.68f,p);c.drawLine(x+u*.75f,y-u*.35f,x+u*.4f,y-u*.02f,p);c.drawLine(x+u,y+u*.35f,x-u*.75f,y+u*.35f,p);c.drawLine(x-u*.75f,y+u*.35f,x-u*.4f,y+u*.02f,p);c.drawLine(x-u*.75f,y+u*.35f,x-u*.4f,y+u*.68f,p);}
   else if(type==8){android.graphics.Path hand=new android.graphics.Path();hand.moveTo(x-u*.62f,y+u*.08f);hand.lineTo(x-u*.62f,y-u*.30f);hand.quadTo(x-u*.62f,y-u*.48f,x-u*.45f,y-u*.48f);hand.quadTo(x-u*.30f,y-u*.48f,x-u*.30f,y-u*.20f);hand.lineTo(x-u*.30f,y-u*.62f);hand.quadTo(x-u*.30f,y-u*.80f,x-u*.13f,y-u*.80f);hand.quadTo(x+u*.03f,y-u*.80f,x+u*.03f,y-u*.60f);hand.lineTo(x+u*.03f,y-u*.20f);hand.lineTo(x+u*.17f,y-u*.50f);hand.quadTo(x+u*.26f,y-u*.68f,x+u*.40f,y-u*.59f);hand.quadTo(x+u*.52f,y-u*.51f,x+u*.43f,y-u*.31f);hand.lineTo(x+u*.22f,y+u*.34f);hand.quadTo(x+u*.10f,y+u*.62f,x-u*.18f,y+u*.62f);hand.quadTo(x-u*.43f,y+u*.60f,x-u*.62f,y+u*.08f);c.drawPath(hand,p);}
   else if(type==9){c.drawRect(x-u*.68f,y-u*.38f,x+u*.68f,y+u*.68f,p);c.drawLine(x-u*.42f,y-u*.38f,x-u*.32f,y-u*.76f,p);c.drawLine(x-u*.32f,y-u*.76f,x+u*.32f,y-u*.76f,p);c.drawLine(x+u*.32f,y-u*.76f,x+u*.42f,y-u*.38f,p);c.drawLine(x-u*.68f,y-u*.05f,x+u*.68f,y-u*.05f,p);}
  }
  private boolean isPressed(int type){for(int i=0;i<active.size();i++)if(active.valueAt(i)==type)return true;return false;}
  private void button(Canvas c,float x,float y,float r,int type,boolean large){
   boolean down=isPressed(type);float br=r*(large?1.22f:1.06f);
   p.setShader(null);p.setStyle(Paint.Style.FILL);
   p.setColor(0x30000000);c.drawCircle(x,y+Math.max(1.5f,r*.10f),br*1.08f,p);
   p.setColor(down?0xb34c5146:0x80202a31);c.drawCircle(x,y,br,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.2f,r*.045f));
   p.setColor(down?0xffe7bd70:0x99e1e9ed);c.drawCircle(x,y,br,p);
   p.setStrokeWidth(Math.max(1f,r*.018f));p.setColor(0x557f9098);c.drawCircle(x,y,br*.84f,p);
   icon(c,x,y,r*.78f,type);p.setStyle(Paint.Style.FILL);p.setShader(null);
  }
  @Override protected void onDraw(Canvas c){
   super.onDraw(c);float w=getWidth(),h=getHeight(),r=radius();consumeCombatEvents(w,h);
   int magazine,reserve,kills,health,stone,iron,coal,hunger,thirst,food,water,wood,selectedTool;boolean reloading;
   synchronized(currentHudStats){magazine=currentHudStats[0];reserve=currentHudStats[1];kills=currentHudStats[2];health=currentHudStats[3];reloading=currentHudStats[4]>0;stone=currentHudStats[5];iron=currentHudStats[6];coal=currentHudStats[7];hunger=currentHudStats[8];thirst=currentHudStats[9];food=currentHudStats[10];water=currentHudStats[11];wood=currentHudStats[12];selectedTool=currentHudStats[13];}
   p.setShader(null);p.setStyle(Paint.Style.FILL);
   // Compact survival panel: translucent glass-like plate, quiet labels and readable bars.
   p.setColor(0x70202a30);c.drawRoundRect(w*.022f,h*.025f,w*.245f,h*.205f,h*.014f,h*.014f,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1f,h*.0016f));p.setColor(0x668f9da3);c.drawRoundRect(w*.022f,h*.025f,w*.245f,h*.205f,h*.014f,h*.014f,p);
   final float statusL=w*.038f,statusR=w*.228f;
   final float rowY[]={h*.071f,h*.126f,h*.181f};
   final int vals[]={health,hunger,thirst};final String labels[]={"生命","饥饿","口渴"};
   final int fills[]={0xff80cba0,0xffd9b36a,0xff78bed3};
   for(int i=0;i<3;i++){
    float value=Math.max(0,Math.min(100,vals[i]));
    p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.LEFT);p.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));p.setTextSize(h*.017f);p.setColor(0xffe8eef0);c.drawText(labels[i],statusL,rowY[i],p);
    p.setTextAlign(Paint.Align.RIGHT);p.setTypeface(Typeface.create("sans-serif",Typeface.BOLD));p.setColor(i==0&&value<=25?0xffff786b:0xffe8eef0);c.drawText(String.format(java.util.Locale.US,"%d%%",Math.round(value)),statusR,rowY[i],p);
    float by=rowY[i]+h*.012f,bh=Math.max(3f,h*.006f);p.setColor(0x663c484e);c.drawRoundRect(statusL,by,statusR,by+bh,bh,bh,p);
    p.setColor(i==0&&value<=25?0xffe76e62:fills[i]);if(value>0)c.drawRoundRect(statusL,by,statusL+(statusR-statusL)*value/100f,by+bh,bh,bh,p);
   }
   // Compass remains camera-driven and centered along the top edge.
   drawCompass(c,w,h);
   // Top utility controls use the same restrained capsule treatment.
   hudPill(c,w*.405f,h*.095f,w*.535f,h*.165f,buildingMode?0xffe2b76d:0xffe7edf0,buildingMode?"退出建造":"建造");
   hudPill(c,w*.555f,h*.095f,w*.695f,h*.165f,managementOpen?0xffe2b76d:0xffe7edf0,managementOpen?"关闭管理":"单机管理");
   hudPill(c,w*.815f,h*.075f,w*.985f,h*.165f,0xffe7edf0,thirdPersonMode?"第三人称":"第一人称");
   if(buildingMode){
    hudPill(c,w*.35f,h*.185f,w*.47f,h*.255f,selectedBuildType==0?0xffffd27a:0xffe7edf0,"石地基");
    hudPill(c,w*.48f,h*.185f,w*.60f,h*.255f,selectedBuildType==1?0xffffd27a:0xffe7edf0,"石墙");
    hudPill(c,w*.61f,h*.185f,w*.72f,h*.255f,0xffe7edf0,"旋转");
    if(selectedBuildType>=0){hudPill(c,w*.405f,h*.265f,w*.50f,h*.325f,0xffffd27a,"确认放置");hudPill(c,w*.505f,h*.265f,w*.60f,h*.325f,0xffe7edf0,"取消选择");}
   }
   // Left movement stick and independent left fire control.
   p.setStyle(Paint.Style.FILL);p.setColor(0x30000000);c.drawCircle(w*.15f,h*.77f,r*2.12f,p);
   p.setColor(0x75202b33);c.drawCircle(w*.15f,h*.77f,r*1.96f,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.3f,r*.045f));p.setColor(0x88e0e8ec);c.drawCircle(w*.15f,h*.77f,r*1.96f,p);
   p.setStyle(Paint.Style.FILL);p.setColor(0x665b747d);float sx=stickPointer>=0?stickX:w*.15f,sy=stickPointer>=0?stickY:h*.77f;c.drawCircle(sx,sy,r*.80f,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1f,r*.035f));p.setColor(0x667d929a);c.drawCircle(sx,sy,r*.80f,p);p.setStyle(Paint.Style.FILL);
   button(c,w*.085f,h*.56f,r*.78f,1,false);
   // Right combat cluster: fire, aim, jump, crouch, prone, reload and interaction.
   button(c,w*.90f,h*.70f,r*1.30f,1,true);
   button(c,w*.78f,h*.69f,r,2,false);
   button(c,w*.91f,h*.855f,r*.98f,3,false);
   button(c,w*.81f,h*.90f,r*.94f,4,false);
   button(c,w*.70f,h*.90f,r*.94f,5,false);
   button(c,w*.52f,h*.77f,r*.88f,8,false);
   button(c,w*.29f,h*.075f,r*.62f,9,false);
   // Weapon/equipment strip: centered, compact and highlighted with the signature amber selection.
   String[] weaponSlots={"AK-47","石镐","石斧"};int[] slotTools={2,0,1};
   for(int slot=0;slot<3;slot++){
    float cx=w*(.40f+slot*.10f),left=cx-w*.045f,top=h*.875f,right=cx+w*.045f,bottom=h*.985f;
    boolean selected=selectedTool==slotTools[slot];
    p.setStyle(Paint.Style.FILL);p.setColor(selected?0x9b75552b:0x70202a30);c.drawRoundRect(left,top,right,bottom,h*.010f,h*.010f,p);
    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.2f,h*.0018f));p.setColor(selected?0xffe5bd70:0x7795a2a7);c.drawRoundRect(left,top,right,bottom,h*.010f,h*.010f,p);
    p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));p.setTextSize(Math.max(10,h*.021f));p.setColor(0xfff0f3f3);c.drawText(weaponSlots[slot],cx,top+h*.039f,p);
    if(slot==0){p.setTextSize(Math.max(9,h*.018f));p.setColor(magazine<=5?0xffff8277:0xffe3c27d);c.drawText(magazine+" / "+reserve,cx,top+h*.077f,p);if(reloading){p.setTextSize(h*.012f);p.setColor(0xffffd27a);c.drawText("换弹中",cx,bottom-h*.006f,p);}}
   }
   // Contextual selected tool label stays close to the equipment strip, not floating on the screen edge.
   p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));p.setTextSize(h*.018f);p.setColor(0xffe8eef0);
   c.drawText(selectedTool==2?"自动步枪":selectedTool==1?"石斧":"石镐",w*.72f,h*.855f,p);
   if(selectedTool==2&&magazine==0&&!reloading){p.setTextSize(h*.014f);p.setColor(0xffff786b);c.drawText("弹匣为空",w*.72f,h*.875f,p);}
   // Minimal center reticle and interaction feedback.
   long reticleNow=System.currentTimeMillis();float shotPulse=reticleNow<flashUntilMs?1f-(flashUntilMs-reticleNow)/105f:0f;float reticleGap=h*(.004f+shotPulse*.004f),reticleArm=h*(.012f+shotPulse*.004f);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.5f,h*.0018f));p.setColor(reticleNow<hitMarkerUntilMs?0xffffe8b0:reticleNow<flashUntilMs?0xffffd27a:0x99e7eef0);
   c.drawLine(w*.5f-reticleArm,h*.5f,w*.5f-reticleGap,h*.5f,p);c.drawLine(w*.5f+reticleGap,h*.5f,w*.5f+reticleArm,h*.5f,p);c.drawLine(w*.5f,h*.5f-reticleArm,w*.5f,h*.5f-reticleGap,p);c.drawLine(w*.5f,h*.5f+reticleGap,w*.5f,h*.5f+reticleArm,p);
   if(hasTargetProp&&(Math.round(targetPropState[0])==21||Math.round(targetPropState[0])==22)&&!inventoryOpen){
    float ratio=Math.max(0f,Math.min(1f,targetPropState[9]/Math.max(1f,targetPropState[10]))),bw=w*.105f,bh=Math.max(4f,h*.008f),cx=w*.5f,by=h*.5f+h*.062f;
    if(Math.round(targetPropState[0])==22){p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));p.setTextSize(h*.017f);p.setColor(0xffe7d2a8);c.drawText(String.format(java.util.Locale.US,"耐久 %.0f / %.0f",targetPropState[9],targetPropState[10]),cx,by-h*.010f,p);}
    p.setStyle(Paint.Style.FILL);p.setColor(0x99070b0d);c.drawRoundRect(cx-bw*.5f,by,cx+bw*.5f,by+bh,bh,bh,p);p.setColor(Math.round(targetPropState[0])==22?0xffd6ad62:0xffd95f52);if(ratio>0)c.drawRoundRect(cx-bw*.5f,by,cx-bw*.5f+bw*ratio,by+bh,bh,bh,p);
    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1f);p.setColor(0x99e5e9e4);c.drawRoundRect(cx-bw*.5f,by,cx+bw*.5f,by+bh,bh,bh,p);
   }
   if(isContainerTarget()&&!inventoryOpen)drawOpenButton(c,w,h);
   drawPickupNotices(c,w,h);
   drawMuzzleFlash(c,w,h);drawCombatFeedback(c,w,h);
   if(inventoryOpen&&!isPlayerDead())drawInventory(c,w,h,health,stone,iron,coal,wood,magazine,reserve,hunger,thirst,food,water);
   if(isPlayerDead()){
    p.setShader(null);p.setStyle(Paint.Style.FILL);p.setColor(0xb9000000);c.drawRect(0,0,w,h,p);
    float panelW=w*.72f,panelH=h*.34f,left=(w-panelW)*.5f,top=(h-panelH)*.5f;
    p.setColor(0xe20d1416);c.drawRoundRect(left,top,left+panelW,top+panelH,h*.018f,h*.018f,p);
    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2f,h*.0025f));p.setColor(0xffa85b52);c.drawRoundRect(left,top,left+panelW,top+panelH,h*.018f,h*.018f,p);
    p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));p.setTextSize(h*.060f);p.setColor(0xfff0e8e2);c.drawText("你已死亡",w*.5f,top+panelH*.43f,p);
    p.setTypeface(Typeface.create("sans-serif",Typeface.NORMAL));p.setTextSize(h*.023f);p.setColor(0xffc0aaa4);c.drawText("生命值已归零，本次生存结束",w*.5f,top+panelH*.66f,p);
   }
   postInvalidateOnAnimation();
  }
  private void hudPill(Canvas c,float l,float t,float r,float b,int color,String label){
   float viewHeight=getHeight();float radius=Math.min(b-t,viewHeight*.018f);
   p.setShader(null);p.setStyle(Paint.Style.FILL);p.setColor(0x70202a30);c.drawRoundRect(l,t,r,b,radius,radius,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.1f,getHeight()*.0016f));p.setColor(0x7796a4aa);c.drawRoundRect(l,t,r,b,radius,radius,p);
   p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));p.setTextSize(Math.max(11f,(b-t)*.31f));p.setColor(color);c.drawText(label,(l+r)*.5f,(t+b)*.5f+(b-t)*.11f,p);
  }
    private void panel(Canvas c,float l,float t,float r,float b,boolean accent){
   p.setStyle(Paint.Style.FILL);p.setColor(0xe00b1113);c.drawRect(l,t,r,b,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);p.setColor(accent?0xffc49a55:0xff65756f);c.drawRect(l,t,r,b,p);
   p.setStyle(Paint.Style.FILL);
  }
  private int selectedInventorySlot=-1;private final int[] inventoryItemTypes=new int[7];
  private int inventoryPointerId=-1,inventoryDragSource=-1,inventoryDragTarget=-1;
  private float inventoryPointerX,inventoryPointerY,inventoryDownX,inventoryDownY;
  private boolean inventoryDragging=false;
  private final int[] inventorySlotData=new int[48];
  private int inventoryVisibleCount=24;
  private void rounded(Canvas c,float l,float t,float r,float b,float radius,int color,boolean stroke){
   p.setStyle(stroke?Paint.Style.STROKE:Paint.Style.FILL);p.setStrokeWidth(stroke?Math.max(1.5f,getHeight()*.0022f):1f);p.setColor(color);c.drawRoundRect(l,t,r,b,radius,radius,p);p.setStyle(Paint.Style.FILL);
  }
  private void inventoryBox(Canvas c,float l,float t,float r,float b,float radius,int color,boolean stroke){
   p.setStyle(stroke?Paint.Style.STROKE:Paint.Style.FILL);
   p.setStrokeWidth(stroke?Math.max(1.2f,getHeight()*.0018f):1f);
   p.setColor(color);c.drawRect(l,t,r,b,p);p.setStyle(Paint.Style.FILL);
  }
  private void inventoryText(Canvas c,String value,float x,float y,float size,int color,boolean bold,Paint.Align align){
   p.setStyle(Paint.Style.FILL);p.setColor(color);p.setTextAlign(align);p.setTypeface(Typeface.create("sans-serif",bold?Typeface.BOLD:Typeface.NORMAL));p.setTextSize(size);c.drawText(value,x,y,p);
  }
  private void drawItemGlyph(Canvas c,float cx,float cy,float size,int itemId){
   final String resourceName=InventoryItemCatalog.iconResourceName(itemId);
   final int resourceId=getResources().getIdentifier(resourceName,"drawable",getContext().getPackageName());
   if(resourceId!=0){
    android.graphics.drawable.Drawable icon=getContext().getDrawable(resourceId);
    if(icon!=null){int half=Math.round(size*.48f);icon.setBounds(Math.round(cx)-half,Math.round(cy)-half,Math.round(cx)+half,Math.round(cy)+half);icon.draw(c);return;}
   }
   p.setStyle(Paint.Style.FILL);p.setColor(0xff89958f);
   c.drawRoundRect(cx-size*.34f,cy-size*.34f,cx+size*.34f,cy+size*.34f,size*.08f,size*.08f,p);
  }
  private void drawInventory(Canvas c,float w,float h,int health,int stone,int iron,int coal,int wood,int mag,int reserve,int hunger,int thirst,int food,int water){
   p.setStyle(Paint.Style.FILL);p.setShader(null);p.setColor(0x68030a0d);c.drawRect(0,0,w,h,p);
   float l=w*.035f,t=h*.045f,r=w*.965f,b=h*.955f,rad=h*.018f;
   inventoryBox(c,l,t,r,b,rad,0x8f1a2020,false);inventoryBox(c,l,t,r,b,rad,0x99a8b6ad,true);
   inventoryText(c,"物资与装备",l+w*.022f,t+h*.052f,h*.034f,0xffedf2ed,true,Paint.Align.LEFT);
   inventoryText(c,"生存装备  /  背包",l+w*.022f,t+h*.082f,h*.018f,0xff9eaea5,false,Paint.Align.LEFT);
   float closeL=r-w*.095f,closeT=t+h*.018f,closeR=r-w*.018f,closeB=t+h*.078f;
   inventoryBox(c,closeL,closeT,closeR,closeB,h*.012f,0x553b4945,false);
   inventoryText(c,"关闭  ×",(closeL+closeR)*.5f,closeT+h*.041f,h*.021f,0xffe4eae5,true,Paint.Align.CENTER);
   float ropeL=r-w*.645f,ropeR=r-w*.552f;
   inventoryBox(c,ropeL,closeT,ropeR,closeB,h*.012f,0x66516b5c,false);
   inventoryBox(c,ropeL,closeT,ropeR,closeB,h*.012f,0xff8ca996,true);
   inventoryText(c,"制作绳索",(ropeL+ropeR)*.5f,closeT+h*.041f,h*.018f,0xffe4eee6,true,Paint.Align.CENTER);
   float bandageL=r-w*.535f,bandageR=r-w*.442f;
   inventoryBox(c,bandageL,closeT,bandageR,closeB,h*.012f,0x66516b5c,false);
   inventoryBox(c,bandageL,closeT,bandageR,closeB,h*.012f,0xff8ca996,true);
   inventoryText(c,"制作绷带",(bandageL+bandageR)*.5f,closeT+h*.041f,h*.018f,0xffe4eee6,true,Paint.Align.CENTER);
   float medkitL=r-w*.425f,medkitR=r-w*.332f;
   inventoryBox(c,medkitL,closeT,medkitR,closeB,h*.012f,0x66516b5c,false);
   inventoryBox(c,medkitL,closeT,medkitR,closeB,h*.012f,0xff8ca996,true);
   inventoryText(c,"制作急救包",(medkitL+medkitR)*.5f,closeT+h*.041f,h*.017f,0xffe4eee6,true,Paint.Align.CENTER);
   float craftL=r-w*.205f,craftR=r-w*.112f;
   inventoryBox(c,craftL,closeT,craftR,closeB,h*.012f,0x66516b5c,false);
   inventoryBox(c,craftL,closeT,craftR,closeB,h*.012f,0xff8ca996,true);
   inventoryText(c,"制作弹药",(craftL+craftR)*.5f,closeT+h*.041f,h*.019f,0xffe4eee6,true,Paint.Align.CENTER);
   float splitL=r-w*.315f,splitR=r-w*.222f;
   inventoryBox(c,splitL,closeT,splitR,closeB,h*.012f,0x66516b5c,false);
   inventoryBox(c,splitL,closeT,splitR,closeB,h*.012f,0xff8ca996,true);
   inventoryText(c,"拆分堆叠",(splitL+splitR)*.5f,closeT+h*.041f,h*.019f,0xffe4eee6,true,Paint.Align.CENTER);
   p.setColor(0x557d9187);p.setStrokeWidth(1.4f);c.drawLine(l+w*.018f,t+h*.105f,r-w*.018f,t+h*.105f,p);
   float bodyTop=t+h*.125f,bodyBottom=b-h*.145f;
   float charL=l+w*.018f,charR=l+w*.405f,invL=l+w*.425f,invR=r-w*.018f;
   inventoryBox(c,charL,bodyTop,charR,bodyBottom,h*.012f,0x33394340,false);
   inventoryText(c,"装备",charL+w*.014f,bodyTop+h*.042f,h*.024f,0xffe1e9e3,true,Paint.Align.LEFT);
   inventoryText(c,"空槽位可用于后续装备",charL+w*.014f,bodyTop+h*.069f,h*.016f,0xffaebbb3,false,Paint.Align.LEFT);
   String[] gear={"头部","胸部","腿部","石镐","石斧","背包"};
   for(int i=0;i<gear.length;i++){
    int col=i%2,row=i/2;
    float gx=charL+w*(.014f+col*.188f),gy=bodyTop+h*(.18f+row*.14f);
    float gw=w*.176f,gh=h*.095f;
    inventoryBox(c,gx,gy,gx+gw,gy+gh,h*.009f,0x443f4944,false);
    inventoryBox(c,gx,gy,gx+gw,gy+gh,h*.009f,0x667f9187,true);
    inventoryText(c,gear[i],gx+gw*.5f,gy+gh*.60f,h*.018f,0xffd4ddd7,false,Paint.Align.CENTER);
   }
   int safeHealth=Math.max(0,Math.min(100,health));
   inventoryText(c,"生命状态",charL+w*.014f,bodyBottom-h*.072f,h*.017f,0xff9eaea5,false,Paint.Align.LEFT);
   inventoryText(c,"饥饿 "+hunger+"%   口渴 "+thirst+"%",charL+w*.014f,bodyBottom-h*.095f,h*.017f,0xffd7e2da,false,Paint.Align.LEFT);
   inventoryBox(c,charL+w*.014f,bodyBottom-h*.056f,charR-w*.014f,bodyBottom-h*.040f,h*.006f,0xff34443e,false);
   float healthWidth=(charR-charL-w*.028f)*(safeHealth/100f);
   if(healthWidth>0)inventoryBox(c,charL+w*.014f,bodyBottom-h*.056f,charL+w*.014f+healthWidth,bodyBottom-h*.040f,h*.006f,0xff79b98d,false);
   inventoryText(c,safeHealth+"%",charR-w*.014f,bodyBottom-h*.064f,h*.017f,0xffd7e2da,true,Paint.Align.RIGHT);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2f,w*.0017f));p.setColor(0x997ea98b);
   c.drawLine(charL+w*.392f,bodyTop+h*.02f,charL+w*.392f,bodyBottom-h*.02f,p);p.setStyle(Paint.Style.FILL);
   inventoryBox(c,invL,bodyTop,invR,bodyBottom,h*.012f,0x55303c39,false);
   inventoryText(c,"背包物品",invL+w*.014f,bodyTop+h*.042f,h*.024f,0xffe1e9e3,true,Paint.Align.LEFT);
   inventoryText(c,"弹匣 "+mag+"  /  备用 "+reserve,invR-w*.014f,bodyTop+h*.040f,h*.016f,0xff91a39a,false,Paint.Align.RIGHT);
   float gridL=invL+w*.014f,gridR=invR-w*.014f,gridTop=bodyTop+h*.075f;
   float gap=w*.006f,cellW=(gridR-gridL-gap*5)/6f,cellH=(bodyBottom-gridTop-h*.018f-gap*3)/4f;
   MainActivity.filamentInventorySlotsInto(inventorySlotData);
   inventoryVisibleCount=24;
   for(int i=0;i<24;i++){
    int row=i/6,col=i%6;float x=gridL+col*(cellW+gap),y=gridTop+row*(cellH+gap);
    boolean selected=i==selectedInventorySlot;
    boolean dragTarget=inventoryDragging&&i==inventoryDragTarget&&i!=inventoryDragSource;
    int fill=dragTarget?0x995b8067:(selected?0x99536c60:0x443f4944);
    int outline=dragTarget?0xfff0f4ef:(selected?0xffb4d0b9:0x667d8b82);
    inventoryBox(c,x,y,x+cellW,y+cellH,h*.008f,fill,false);
    inventoryBox(c,x,y,x+cellW,y+cellH,h*.008f,outline,true);
    int item=inventorySlotData[i*2],count=inventorySlotData[i*2+1];
    if(item>0&&count>0&&!(inventoryDragging&&i==inventoryDragSource)){
     String itemName=InventoryItemCatalog.name(item);
     drawItemGlyph(c,x+cellW*.5f,y+cellH*.43f,Math.min(cellW,cellH)*.48f,item);
     inventoryText(c,itemName,x+cellW*.5f,y+cellH*.79f,h*.0155f,0xffd5dfd8,false,Paint.Align.CENTER);
     inventoryText(c,String.valueOf(count),x+cellW*.91f,y+cellH*.94f,h*.016f,0xfff0d49b,true,Paint.Align.RIGHT);
    }
   }
   float qy=b-h*.125f,qx=charL;
   inventoryText(c,"快捷栏",qx,qy-h*.018f,h*.018f,0xffc9d8cd,true,Paint.Align.LEFT);
   float qw=w*.047f,qgap=w*.009f,qh=h*.075f;
   for(int i=0;i<6;i++){
    float x=qx+i*(qw+qgap);
    inventoryBox(c,x,qy,x+qw,qy+qh,h*.009f,0x443b4640,false);
    inventoryBox(c,x,qy,x+qw,qy+qh,h*.009f,0x66849388,true);
    inventoryText(c,String.valueOf(i+1),x+qw*.5f,qy+qh*.76f,h*.018f,0xffdce6df,true,Paint.Align.CENTER);
   }
   if(inventoryDragging&&inventoryDragSource>=0){
    int dragItem=inventorySlotData[inventoryDragSource*2],dragCount=inventorySlotData[inventoryDragSource*2+1];
    if(dragItem>0&&dragCount>0){
     float half=Math.min(cellW,cellH)*.48f;
     inventoryBox(c,inventoryPointerX-half,inventoryPointerY-half,inventoryPointerX+half,inventoryPointerY+half,h*.006f,0xdd17221d,false);
     inventoryBox(c,inventoryPointerX-half,inventoryPointerY-half,inventoryPointerX+half,inventoryPointerY+half,h*.006f,0xfff0f4ef,true);
     drawItemGlyph(c,inventoryPointerX,inventoryPointerY,Math.min(cellW,cellH)*.48f,dragItem);
     inventoryText(c,String.valueOf(dragCount),inventoryPointerX+half*.82f,inventoryPointerY+half*.9f,h*.016f,0xfff0d49b,true,Paint.Align.RIGHT);
     postInvalidateOnAnimation();
    }
   }
   int selectedItem=selectedInventorySlot>=0?inventorySlotData[selectedInventorySlot*2]:0;
   int selectedCount=selectedInventorySlot>=0?inventorySlotData[selectedInventorySlot*2+1]:0;
   String selectedName=InventoryItemCatalog.name(selectedItem);
   inventoryText(c,selectedInventorySlot>=0?selectedName+"  ×"+selectedCount:"按住物品并拖动至目标格，可移动、合并或交换",invL,b-h*.055f,h*.018f,0xffb7c5bc,false,Paint.Align.LEFT);
  }
  private int inventorySlotAt(float x,float y){
   float w=getWidth(),h=getHeight(),l=w*.035f,t=h*.045f,r=w*.965f,b=h*.955f;
   float invL=l+w*.425f,invR=r-w*.018f,bodyTop=t+h*.125f,bodyBottom=b-h*.145f;
   float gridL=invL+w*.014f,gridR=invR-w*.014f,gridTop=bodyTop+h*.075f,gap=w*.006f;
   float cellW=(gridR-gridL-gap*5)/6f,cellH=(bodyBottom-gridTop-h*.018f-gap*3)/4f;
   if(x<gridL||x>gridR||y<gridTop||y>gridTop+4*cellH+3*gap)return -1;
   int col=(int)((x-gridL)/(cellW+gap)),row=(int)((y-gridTop)/(cellH+gap));
   if(col<0||col>=6||row<0||row>=4)return -1;
   float localX=x-(gridL+col*(cellW+gap)),localY=y-(gridTop+row*(cellH+gap));
   if(localX>cellW||localY>cellH)return -1;
   return row*6+col;
  }
  private boolean inventoryPanelContains(float x,float y){
   float w=getWidth(),h=getHeight();
   return x>=w*.035f&&x<=w*.965f&&y>=h*.045f&&y<=h*.955f;
  }
  private void beginInventoryPointer(int pointerId,float x,float y){
   inventoryPointerId=pointerId;inventoryPointerX=x;inventoryPointerY=y;
   inventoryDownX=x;inventoryDownY=y;inventoryDragTarget=-1;inventoryDragging=false;
   inventoryDragSource=inventorySlotAt(x,y);
   if(inventoryDragSource>=0){
    MainActivity.filamentInventorySlotsInto(inventorySlotData);
    if(inventorySlotData[inventoryDragSource*2]<=0)inventoryDragSource=-1;
   }
  }
  private void updateInventoryPointer(float x,float y){
   if(inventoryPointerId<0)return;
   inventoryPointerX=x;inventoryPointerY=y;
   float dx=x-inventoryDownX,dy=y-inventoryDownY;
   float threshold=Math.max(10f,getResources().getDisplayMetrics().density*7f);
   if(!inventoryDragging&&inventoryDragSource>=0&&dx*dx+dy*dy>=threshold*threshold)inventoryDragging=true;
   inventoryDragTarget=inventoryDragging?inventorySlotAt(x,y):-1;
   if(inventoryDragging)invalidate();
  }
  private void finishInventoryPointer(float x,float y){
   if(inventoryPointerId<0)return;
   updateInventoryPointer(x,y);
   if(inventoryDragging){
    int target=inventorySlotAt(x,y);
    if(target>=0&&target!=inventoryDragSource){
     MainActivity.filamentQueueInventoryMove(inventoryDragSource,target);
    }else if(!inventoryPanelContains(x,y)){
     MainActivity.filamentQueueInventoryDrop(inventoryDragSource);
    }
   }else handleInventoryTap(inventoryDownX,inventoryDownY);
   clearInventoryPointer();
   invalidate();
  }
  private void clearInventoryPointer(){
   inventoryPointerId=-1;inventoryDragSource=-1;inventoryDragTarget=-1;inventoryDragging=false;
  }
  private void handleInventoryTap(float x,float y){
   float w=getWidth(),h=getHeight(),l=w*.035f,t=h*.045f,r=w*.965f,b=h*.955f;
   if(x>r-w*.105f&&y<t+h*.09f){inventoryOpen=false;selectedInventorySlot=-1;invalidate();return;}
   if(x>r-w*.315f&&x<r-w*.222f&&y>t+h*.018f&&y<t+h*.078f){
    if(selectedInventorySlot<0){invalidate();return;}
    MainActivity.filamentInventorySlotsInto(inventorySlotData);
    int item=inventorySlotData[selectedInventorySlot*2],count=inventorySlotData[selectedInventorySlot*2+1],empty=-1;
    for(int i=0;i<24;i++)if(inventorySlotData[i*2]==0){empty=i;break;}
    if(item>0&&count>=2&&empty>=0)MainActivity.filamentQueueInventorySplit(selectedInventorySlot,empty,count/2);
    selectedInventorySlot=-1;invalidate();return;
   }

   if(y>t+h*.018f&&y<t+h*.078f&&x>r-w*.645f&&x<r-w*.552f){
    MainActivity.filamentCraftRecipe(3);invalidate();return;
   }
   if(y>t+h*.018f&&y<t+h*.078f&&x>r-w*.535f&&x<r-w*.442f){
    MainActivity.filamentCraftRecipe(1);invalidate();return;
   }
   if(y>t+h*.018f&&y<t+h*.078f&&x>r-w*.425f&&x<r-w*.332f){
    MainActivity.filamentCraftRecipe(2);invalidate();return;
   }
   if(x>r-w*.205f&&x<r-w*.112f&&y>t+h*.018f&&y<t+h*.078f){
    MainActivity.filamentCraftAmmo();
    invalidate();return;
   }
   float invL=l+w*.425f,invR=r-w*.018f,bodyTop=t+h*.125f,bodyBottom=b-h*.145f;
   float gridL=invL+w*.014f,gridR=invR-w*.014f,gridTop=bodyTop+h*.075f,gap=w*.006f;
   float cellW=(gridR-gridL-gap*5)/6f,cellH=(bodyBottom-gridTop-h*.018f-gap*3)/4f;
   if(x>=gridL&&x<=gridR&&y>=gridTop&&y<=bodyBottom){
    int slot=inventorySlotAt(x,y);
    if(slot<0)return;
    int item=inventorySlotData[slot*2];
    if(selectedInventorySlot>=0&&selectedInventorySlot!=slot){
     MainActivity.filamentQueueInventoryMove(selectedInventorySlot,slot);
     selectedInventorySlot=-1;
    }else if(InventoryItemCatalog.isUsable(item)){
     boolean used=MainActivity.filamentUseItem(item);
     if(used)selectedInventorySlot=-1;
    }else selectedInventorySlot=selectedInventorySlot==slot?-1:slot;
    invalidate();
   }
  }
  private boolean projectMuzzleToScreen(float w,float h,float[] out){
   if(w<=0||h<=0||thirdPersonMode)return false;
   MainActivity.filamentWeaponTransformInto(muzzleWeaponTransform);
   MainActivity.this.copyRenderedCameraState(muzzleCameraState);
   if(muzzleCameraState[7]>.5f)return false;
   final float mx=.683f,my=.594f,mz=.002f;
   final float[] m=muzzleWeaponTransform;
   float x=m[0]*mx+m[4]*my+m[8]*mz+m[12];
   float y=m[1]*mx+m[5]*my+m[9]*mz+m[13];
   float z=m[2]*mx+m[6]*my+m[10]*mz+m[14];
   float depth=-z,fov=muzzleCameraState[6];
   if(!Float.isFinite(x)||!Float.isFinite(y)||!Float.isFinite(depth)
       ||!Float.isFinite(fov)||depth<.05f||fov<=.05f||fov>=3.0f)return false;
   float tanHalf=(float)Math.tan(fov*.5f),aspect=w/h;
   if(tanHalf<=1.0e-5f||aspect<=0)return false;
   float ndcX=x/(depth*tanHalf*aspect);
   float ndcY=y/(depth*tanHalf);
   out[0]=(ndcX*.5f+.5f)*w;
   out[1]=(.5f-ndcY*.5f)*h;
   return Float.isFinite(out[0])&&Float.isFinite(out[1])
       &&out[0]>=-w*.1f&&out[0]<=w*1.1f&&out[1]>=-h*.1f&&out[1]<=h*1.1f;
  }
  private boolean projectWorldPoint(float x,float y,float z,float w,float h,float[] out){
   MainActivity.filamentCameraStateInto(muzzleCameraState);
   float ex=muzzleCameraState[0],ey=muzzleCameraState[1],ez=muzzleCameraState[2];
   float fx=muzzleCameraState[3]-ex,fy=muzzleCameraState[4]-ey,fz=muzzleCameraState[5]-ez;
   float fl=(float)Math.sqrt(fx*fx+fy*fy+fz*fz);if(fl<1e-5f)return false;fx/=fl;fy/=fl;fz/=fl;
   float rx=-fz,rz=fx,rl=(float)Math.sqrt(rx*rx+rz*rz);if(rl<1e-5f)return false;rx/=rl;rz/=rl;
   float ux=-fy*rz,uy=rz*fx-rx*fz,uz=-fy*rx;
   float vx=x-ex,vy=y-ey,vz=z-ez,depth=vx*fx+vy*fy+vz*fz;if(depth<=.05f)return false;
   float tan=(float)Math.tan(muzzleCameraState[6]*.5f),aspect=w/h;
   float nx=(vx*rx+vy*0f+vz*rz)/(depth*tan*aspect),ny=(vx*ux+vy*uy+vz*uz)/(depth*tan);
   out[0]=(nx*.5f+.5f)*w;out[1]=(.5f-ny*.5f)*h;
   return Float.isFinite(out[0])&&Float.isFinite(out[1])&&out[0]>=0&&out[0]<=w&&out[1]>=0&&out[1]<=h;
  }
  private void consumeCombatEvents(float w,float h){
   float[] events=MainActivity.filamentCombatEvents();if(events==null)return;long now=System.currentTimeMillis();
   for(int i=0;i+6<events.length;i+=7){
    int kind=Math.round(events[i]),damage=Math.round(events[i+1]),itemId=Math.round(events[i+2]);
    if(kind==2){damageVignetteUntilMs=now+520;continue;}
    if(kind==3){addPickupNotice(itemId,damage,Math.round(events[i+6]),now);continue;}
    boolean kill=kind==1;hitMarkerUntilMs=now+220;lastHitWasKill=kill;
    float[] screen=new float[2];if(projectWorldPoint(events[i+3],events[i+4],events[i+5],w,h,screen))
     combatTexts.add(new CombatText(screen[0],screen[1],damage,now,kill));
   }
   while(combatTexts.size()>12)combatTexts.remove(0);
  }
  private void addPickupNotice(int itemId,int amount,int inventoryTotal,long now){
   if(itemId<=0||amount<=0)return;
   for(PickupNotice notice:pickupNotices)if(notice.itemId==itemId){
    notice.amount+=amount;notice.inventoryTotal=inventoryTotal;notice.expiresAtMs=now+1800L;return;
   }
   if(pickupNotices.size()>=5)pickupNotices.remove(0);
   pickupNotices.add(new PickupNotice(itemId,amount,inventoryTotal,now+1800L));
  }
  private void drawPickupNotices(Canvas c,float w,float h){
   if(pickupNotices.isEmpty())return;
   long now=System.currentTimeMillis();
   for(int i=pickupNotices.size()-1;i>=0;i--)if(now>=pickupNotices.get(i).expiresAtMs)pickupNotices.remove(i);
   if(pickupNotices.isEmpty())return;
   float unit=Math.min(w,h),cardW=Math.min(w*.34f,unit*.46f),cardH=unit*.060f,gap=unit*.008f;
   float left=(w-cardW)*.5f,top=h*.54f;
   for(int i=0;i<pickupNotices.size();i++){
    PickupNotice notice=pickupNotices.get(i);float y=top+i*(cardH+gap);
    float remaining=notice.expiresAtMs-now;int alpha=(int)(255f*Math.min(1f,remaining/350f));
    int layer=c.saveLayerAlpha(left,y,left+cardW,y+cardH,Math.max(0,Math.min(255,alpha)));
    p.setStyle(Paint.Style.FILL);p.setColor(0xe51a2424);c.drawRect(left,y,left+cardW,y+cardH,p);
    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1f,unit*.0018f));p.setColor(0xff87978d);c.drawRect(left,y,left+cardW,y+cardH,p);
    p.setStyle(Paint.Style.FILL);drawItemGlyph(c,left+unit*.030f,y+cardH*.5f,unit*.040f,notice.itemId);
    p.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));p.setTextAlign(Paint.Align.LEFT);p.setTextSize(unit*.020f);p.setColor(0xffedf2ed);
    c.drawText(InventoryItemCatalog.name(notice.itemId),left+unit*.060f,y+cardH*.39f,p);
    p.setTextAlign(Paint.Align.RIGHT);p.setTextSize(unit*.020f);p.setColor(0xffffd27a);c.drawText("+"+notice.amount,left+cardW-unit*.012f,y+cardH*.39f,p);
    p.setTextAlign(Paint.Align.LEFT);p.setTextSize(unit*.016f);p.setColor(0xffc3cec5);c.drawText("背包累计  "+notice.inventoryTotal,left+unit*.060f,y+cardH*.79f,p);
    c.restoreToCount(layer);
   }
  }
  private void drawCombatFeedback(Canvas c,float w,float h){
   long now=System.currentTimeMillis();
   if(now<damageVignetteUntilMs){
    float fade=(damageVignetteUntilMs-now)/520f,alpha=Math.min(.62f,.62f*fade);
    int edge=0x00ff0000|((int)(190*alpha)<<24)|0x00a02020;
    p.setShader(new RadialGradient(w*.5f,h*.5f,(float)Math.sqrt(w*w+h*h)*.62f,new int[]{0x00ff0000,0x00ff0000,edge},new float[]{0f,.58f,1f},Shader.TileMode.CLAMP));
    p.setStyle(Paint.Style.FILL);c.drawRect(0,0,w,h,p);p.setShader(null);
   }
   Iterator<CombatText> it=combatTexts.iterator();
   while(it.hasNext()){
    CombatText t=it.next();float progress=(now-t.born)/650f;if(progress>=1f){it.remove();continue;}
    float rise=progress*h*.075f,alpha=1f-progress;
    p.setShader(null);p.setStyle(Paint.Style.FILL);p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));
    p.setTextAlign(Paint.Align.CENTER);p.setTextSize(Math.max(15f,h*.030f));
    p.setColor(((int)(255*alpha)<<24)|(t.kill?0x00ff665b:0x00ffe2a4));
    c.drawText("-"+t.damage,t.x,t.y-rise,p);
   }
   if(now<hitMarkerUntilMs){
    float alpha=(hitMarkerUntilMs-now)/220f,unit=Math.min(w,h);
    p.setShader(null);p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeWidth(Math.max(2f,unit*.003f));
    p.setColor(((int)(255*alpha)<<24)|(lastHitWasKill?0x00ff6258:0x00f2f4ef));
    float cx=w*.5f,cy=h*.5f,s=unit*.014f,g=unit*.006f;
    c.drawLine(cx-s,cy-s,cx-g,cy-g,p);c.drawLine(cx+s,cy-s,cx+g,cy-g,p);
    c.drawLine(cx-s,cy+s,cx-g,cy+g,p);c.drawLine(cx+s,cy+s,cx+g,cy+g,p);
   }
   if(now<damageVignetteUntilMs||now<hitMarkerUntilMs||!combatTexts.isEmpty())postInvalidateDelayed(16);
  }
  private void drawCompass(Canvas c,float w,float h){
   MainActivity.filamentCameraStateInto(muzzleCameraState);
   float dx=muzzleCameraState[3]-muzzleCameraState[0];
   float dz=muzzleCameraState[5]-muzzleCameraState[2];
   float rawHeading=(float)Math.toDegrees(Math.atan2(-dx,-dz));
   if(rawHeading<0)rawHeading+=360f;
   long now=System.nanoTime();
   if(!compassHeadingInitialized){compassSmoothedHeading=rawHeading;compassHeadingInitialized=true;}
   else{
    float delta=((rawHeading-compassSmoothedHeading+540f)%360f)-180f;
    float dt=compassLastFrameNanos==0L?1f/60f:Math.min(.05f,(now-compassLastFrameNanos)*1.0e-9f);
    float alpha=1f-(float)Math.exp(-dt*24f);
    compassSmoothedHeading=(compassSmoothedHeading+delta*alpha+360f)%360f;
   }
   compassLastFrameNanos=now;
   float heading=compassSmoothedHeading,center=w*.5f,half=w*.18f,scale=half/90f;
   p.setShader(null);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.2f,h*.002f));p.setColor(0xbfdce8e2);
   c.drawLine(center,h*.018f,center,h*.032f,p);
   p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));
   for(int bearing=0;bearing<360;bearing+=15){
    float relative=((bearing-heading+540f)%360f)-180f;
    if(Math.abs(relative)>90f)continue;
    float x=center+relative*scale;boolean major=bearing%45==0;
    p.setColor(Math.abs(relative)<7.5f?0xffffd27a:0xffdce8e2);p.setStrokeWidth(major?2.2f:1.2f);p.setStyle(Paint.Style.STROKE);
    c.drawLine(x,h*.035f,x,h*(major?.052f:.044f),p);
    if(major){
     String label;
     switch((bearing/45)%8){case 0:label="N";break;case 1:label="NE";break;case 2:label="E";break;case 3:label="SE";break;case 4:label="S";break;case 5:label="SW";break;case 6:label="W";break;default:label="NW";break;}
     p.setStyle(Paint.Style.FILL);p.setColor(Math.abs(relative)<22.5f?0xffffd27a:0xffdce8e2);p.setTextSize(h*.019f);c.drawText(label,x,h*.078f,p);
    }
   }
   p.setStyle(Paint.Style.FILL);p.setTextSize(h*.014f);p.setColor(0xffffd27a);
   c.drawText(String.format(java.util.Locale.US,"%03.0f°",heading),center,h*.03f,p);
  }
  private boolean isContainerTarget(){if(!hasTargetProp)return false;int model=Math.round(targetPropState[0]);return model==1||model==2||model==6||model==7||model==17||model==18||model==20;}
  private void drawOpenButton(Canvas c,float w,float h){
   float unit=Math.min(w,h),left=w*.5f+unit*.055f,top=h*.5f+unit*.012f,right=left+unit*.112f,bottom=top+unit*.060f;
   p.setShader(null);p.setStyle(Paint.Style.FILL);p.setColor(0x99535b60);c.drawRect(left,top,right,bottom,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1.1f,unit*.0022f));p.setColor(0x99d8dddf);c.drawRect(left,top,right,bottom,p);
   float corner=unit*.012f;p.setStrokeWidth(Math.max(1.4f,unit*.0028f));p.setColor(0xbfe4e8e9);
   c.drawLine(left,top,left+corner,top,p);c.drawLine(left,top,left,top+corner,p);
   c.drawLine(right-corner,bottom,right,bottom,p);c.drawLine(right,bottom-corner,right,bottom,p);
   p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));p.setTextSize(Math.max(11f,unit*.031f));p.setColor(0xe8f0f1f1);
   p.setTextSize(Math.max(11f,unit*.031f));
   c.drawText(Math.round(targetPropState[0])==20?"拾取":"打开",(left+right)*.5f,(top+bottom)*.5f-(p.ascent()+p.descent())*.5f,p);
  }
  private void drawMuzzleFlash(Canvas c,float w,float h){
   int shot=MainActivity.filamentShotEventCount();
   if(shot!=lastShotFlashEvent){lastShotFlashEvent=shot;flashUntilMs=System.currentTimeMillis()+105;smokeUntilMs=System.currentTimeMillis()+310;}
   if(!projectMuzzleToScreen(w,h,muzzleScreenPoint))return;
   long now=System.currentTimeMillis(),remaining=flashUntilMs-now,smokeRemaining=smokeUntilMs-now;
   float cx=muzzleScreenPoint[0],cy=muzzleScreenPoint[1],unit=Math.min(w,h);
   p.setStyle(Paint.Style.FILL);p.setShader(null);p.setFilterBitmap(true);
   if(remaining>0){
    float fade=Math.min(1f,remaining/105f),size=unit*.205f;
    if(muzzleVfx!=null){p.setAlpha((int)(255*fade));c.drawBitmap(muzzleVfx,null,new android.graphics.RectF(cx-size*1.15f,cy-size*.58f,cx+size*1.15f,cy+size*.58f),p);}
    else{float radius=size*.62f;p.setAlpha((int)(255*fade));p.setShader(new RadialGradient(cx,cy,radius,new int[]{0xffffffff,0xffffe3a0,0xffff9b32,0x00ff6a00},null,Shader.TileMode.CLAMP));c.drawCircle(cx,cy,radius,p);p.setShader(null);}
    if(sparkVfx!=null){p.setAlpha((int)(235*fade));c.save();c.rotate(-14,cx,cy);c.drawBitmap(sparkVfx,null,new android.graphics.RectF(cx-size*.78f,cy-size*.78f,cx+size*.78f,cy+size*.78f),p);c.restore();}
   }
   if(smokeRemaining>0&&smokeVfx!=null){float fade=Math.min(1f,smokeRemaining/310f),rise=(1f-fade)*unit*.045f,size=unit*.16f;p.setAlpha((int)(150*fade));c.drawBitmap(smokeVfx,null,new android.graphics.RectF(cx-size*.65f,cy-size*.72f-rise,cx+size*.65f,cy+size*.58f-rise),p);}
   p.setAlpha(255);p.setShader(null);p.setStyle(Paint.Style.FILL);if(remaining>0||smokeRemaining>0)postInvalidateDelayed(16);
  }
  void releaseControls(){for(int i=0;i<active.size();i++){int id=active.keyAt(i),control=active.valueAt(i);if(control==0)game.touchExternal(id,2,0,0);else game.control(control,false);}active.clear();stickPointer=-1;invalidate();}
  @Override public boolean onTouchEvent(MotionEvent e){
   int a=e.getActionMasked(),idx=e.getActionIndex();
   if(isPlayerDead()){
    if(a==MotionEvent.ACTION_DOWN||a==MotionEvent.ACTION_POINTER_DOWN)active.put(e.getPointerId(idx),12);
    else if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_POINTER_UP)active.delete(e.getPointerId(idx));
    else if(a==MotionEvent.ACTION_CANCEL)active.clear();
    return true;
   }
   if(a==MotionEvent.ACTION_DOWN||a==MotionEvent.ACTION_POINTER_DOWN){
    int id=e.getPointerId(idx),control=hit(e.getX(idx),e.getY(idx));
    active.put(id,control);if(control==0&&e.getX(idx)<getWidth()*.38f&&e.getY(idx)>getHeight()*.48f){stickPointer=id;stickX=e.getX(idx);stickY=e.getY(idx);}
    if(control==0)game.touchExternal(id,0,e.getX(idx),e.getY(idx));else if(control==9){inventoryOpen=!inventoryOpen;selectedInventorySlot=-1;clearInventoryPointer();invalidate();}else if(control==10){beginInventoryPointer(id,e.getX(idx),e.getY(idx));}else if(control==11){if(isContainerTarget())game.control(8,true);}else if(control==13){buildingMode=!buildingMode;selectedBuildType=-1;game.setBuildingPreviewType(-1);invalidate();}else if(control==14||control==15){selectedBuildType=control==14?0:1;game.setBuildingPreviewType(selectedBuildType);invalidate();}else if(control==16){if(selectedBuildType>=0)game.rotateBuilding();}else if(control==17){if(selectedBuildType>=0)game.placeBuilding(selectedBuildType);}else if(control==18){selectedBuildType=-1;game.setBuildingPreviewType(-1);invalidate();}else if(control==19){managementOpen=!managementOpen;cheatConsoleOpen=managementOpen;spawnMenuOpen=false;invalidate();}else if(control==30){rocketAmmoCheat=!rocketAmmoCheat;applyCheatFlags();invalidate();}else if(control==31){spawnMenuOpen=true;invalidate();}else if(control==39){spawnMenuOpen=false;invalidate();}else if(control>=40&&control<=48){boolean spawned=MainActivity.filamentSpawnCheatItem(control-40);android.widget.Toast.makeText(getContext(),spawned?"模型物品已生成并掉落到地面":"模型实例池已满或生成失败",android.widget.Toast.LENGTH_SHORT).show();invalidate();}else if(control>=20&&control<=29){switch(control){case 20:freeBuildCheat=!freeBuildCheat;break;case 21:godModeCheat=!godModeCheat;break;case 22:freezeSurvivalCheat=!freezeSurvivalCheat;break;case 23:infiniteAmmoCheat=!infiniteAmmoCheat;break;case 24:noRecoilCheat=!noRecoilCheat;break;case 25:noSpreadCheat=!noSpreadCheat;break;case 26:damageBoostCheat=!damageBoostCheat;break;case 27:rapidFireCheat=!rapidFireCheat;break;case 28:speedBoostCheat=!speedBoostCheat;break;case 29:highJumpCheat=!highJumpCheat;break;}applyCheatFlags();invalidate();}else{game.control(control,true);if(control==7){thirdPersonMode=!thirdPersonMode;invalidate();}if(control==1)game.touchExternal(id,0,e.getX(idx),e.getY(idx));}
    invalidate();requestCheatOverlayRender();return true;
   }
   if(a==MotionEvent.ACTION_MOVE){
    for(int i=0;i<e.getPointerCount();i++){
     int id=e.getPointerId(i),at=active.indexOfKey(id);
     if(id==inventoryPointerId)updateInventoryPointer(e.getX(i),e.getY(i));
     if(at>=0&&(active.valueAt(at)==0||active.valueAt(at)==1)){
      game.touchExternal(id,1,e.getX(i),e.getY(i));
      if(active.valueAt(at)==0&&id==stickPointer){float dx=e.getX(i)-getWidth()*.15f,dy=e.getY(i)-getHeight()*.77f,max=radius()*1.2f,len=(float)Math.sqrt(dx*dx+dy*dy);if(len>max){dx*=max/len;dy*=max/len;}stickX=getWidth()*.15f+dx;stickY=getHeight()*.77f+dy;}
     }
    }
    invalidate();return true;
   }
   if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_POINTER_UP){
    int id=e.getPointerId(idx),at=active.indexOfKey(id);
    if(at>=0){int control=active.valueAt(at);active.removeAt(at);if(id==inventoryPointerId&&control==10)finishInventoryPointer(e.getX(idx),e.getY(idx));else if(control==0)game.touchExternal(id,2,e.getX(idx),e.getY(idx));else if(control==11){game.control(8,false);}else if(control!=9&&control!=10&&control!=13&&control!=14&&control!=15&&control!=16&&control!=17&&control!=18&&control!=19&&control!=31&&control!=39&&(control<20||control>30)&&(control<40||control>48)){if(control==1)game.touchExternal(id,2,e.getX(idx),e.getY(idx));game.control(control,false);}if(id==stickPointer)stickPointer=-1;invalidate();requestCheatOverlayRender();}
    return true;
   }
   if(a==MotionEvent.ACTION_CANCEL){clearInventoryPointer();releaseControls();requestCheatOverlayRender();return true;}
   return true;
  }
 }
 static final class GameRenderer implements GLSurfaceView.Renderer {
  private final Context context;private final MainActivity activity;private SoundPool soundPool;private volatile int shotSound=0,lastShotEvent=0;private long lastPersistentSaveNanos=0L;
  GameRenderer(MainActivity activity){this.activity=activity;this.context=activity.getApplicationContext();setupAudio();}
  private void setupAudio(){
   try{
    AudioAttributes attrs=new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
    soundPool=new SoundPool.Builder().setMaxStreams(8).setAudioAttributes(attrs).build();
    soundPool.setOnLoadCompleteListener((pool,id,status)->{if(status!=0)android.util.Log.e("ReactorFPS","SFX load failed: "+id);});
    loadSfx("gunshot.wav");loadSfx("reload.mp3");loadSfx("dry_fire.mp3");loadSfx("footsteps.mp3");loadSfx("mining.mp3");loadSfx("chopping.mp3");loadSfx("building_hit.mp3");
    // All runtime audio is loaded from the same-device loopback asset server.
   }catch(Exception e){android.util.Log.e("ReactorFPS","Audio initialization failed",e);}
  }
  private volatile int reloadSound=0,drySound=0,footstepSound=0,lastReloadEvent=0;
  private volatile int miningSound=0,choppingSound=0,buildingHitSound=0;
  private int lastStoneImpactEvent=0,lastWoodImpactEvent=0,lastBuildingImpactEvent=0;
  private int loadSfx(String file){Thread worker=new Thread(()->{try{byte[] bytes=LocalAssetSource.read(context,"audio/"+file,8*1024*1024);File target=new File(context.getCacheDir(),file);try(FileOutputStream out=new FileOutputStream(target)){out.write(bytes);}int id=soundPool.load(target.getAbsolutePath(),1);switch(file){case "gunshot.wav":shotSound=id;break;case "reload.mp3":reloadSound=id;break;case "dry_fire.mp3":drySound=id;break;case "footsteps.mp3":footstepSound=id;break;case "mining.mp3":miningSound=id;break;case "chopping.mp3":choppingSound=id;break;case "building_hit.mp3":buildingHitSound=id;break;default:break;}}catch(Exception e){android.util.Log.e("ReactorFPS","External SFX missing: "+file,e);}},"Reactor-SFX-"+file);worker.setDaemon(true);worker.start();return 0;}
  private int loadRemoteSfx(String key,String sourceUrl){
   File target=new File(context.getCacheDir(),"network_"+key+".mp3");
   if(target.isFile()&&target.length()>1024)return soundPool.load(target.getAbsolutePath(),1);
   Thread loader=new Thread(()->{
    java.io.File temporary=new File(target.getAbsolutePath()+".part");
    java.net.HttpURLConnection connection=null;
    try{
     connection=(java.net.HttpURLConnection)new java.net.URL(sourceUrl).openConnection();
     connection.setConnectTimeout(8000);connection.setReadTimeout(12000);connection.setInstanceFollowRedirects(true);
     connection.setRequestProperty("User-Agent","ReactorNativeFPS/1.0 Android");
     int status=connection.getResponseCode();
     if(status!=200)throw new java.io.IOException("HTTP "+status);
     String type=connection.getContentType();
     if(type!=null&&!type.toLowerCase(java.util.Locale.ROOT).startsWith("audio/")&&!type.toLowerCase(java.util.Locale.ROOT).contains("octet-stream"))throw new java.io.IOException("Unexpected audio content type: "+type);
     long total=0;
     try(InputStream input=connection.getInputStream();FileOutputStream output=new FileOutputStream(temporary)){
      byte[] buffer=new byte[8192];int count;
      while((count=input.read(buffer))!=-1){total+=count;if(total>8L*1024L*1024L)throw new java.io.IOException("SFX exceeds 8 MB limit");output.write(buffer,0,count);}
     }
     if(total<1024)throw new java.io.IOException("Downloaded audio is too small: "+total);
     try(InputStream check=new java.io.FileInputStream(temporary)){
      int a=check.read(),b=check.read(),c=check.read();
      if(!((a=='I'&&b=='D'&&c=='3')||(a==0xff&&(b&0xe0)==0xe0)))throw new java.io.IOException("Downloaded file is not an MP3 stream");
     }
     if(target.exists()&&!target.delete())throw new java.io.IOException("Cannot replace cached audio");
     if(!temporary.renameTo(target))throw new java.io.IOException("Cannot finalize cached audio");
     int sample=soundPool==null?0:soundPool.load(target.getAbsolutePath(),1);
     if("mining".equals(key))miningSound=sample;else if("chopping".equals(key))choppingSound=sample;else if("building-hit".equals(key))buildingHitSound=sample;
     android.util.Log.i("ReactorFPS","CC0 network SFX cached: "+key+" bytes="+total);
    }catch(Exception error){android.util.Log.w("ReactorFPS","Network SFX unavailable: "+key,error);temporary.delete();}
    finally{if(connection!=null)connection.disconnect();}
   },"ReactorSfx-"+key);loader.setDaemon(true);loader.start();
   return 0;
  }
  static{System.loadLibrary("reactor_native");}
  @Override public void onSurfaceCreated(GL10 gl,EGLConfig c){publishLoading(2,"正在初始化图形环境");nativeInit();restorePersistentState();lastPersistentSaveNanos=System.nanoTime();loadModels();}
  private void publishLoading(int progress,String message){activity.runOnUiThread(()->{if(activity.loading!=null)activity.loading.setProgress(progress,message);});}
  void savePersistentStateIfDue(){long now=System.nanoTime();if(lastPersistentSaveNanos==0L){lastPersistentSaveNanos=now;return;}if(now-lastPersistentSaveNanos>=15_000_000_000L){lastPersistentSaveNanos=now;savePersistentState(false);}}
   void savePersistentState(boolean durable){
   try{
    int[] state=nativeGetPersistentState();
    android.content.SharedPreferences.Editor editor=context.getSharedPreferences("reactor_player_save",Context.MODE_PRIVATE).edit();
    int[] buildingState=nativeGetBuildingState();
    if(buildingState!=null){ByteBuffer buildingBuffer=ByteBuffer.allocate(buildingState.length*4).order(ByteOrder.LITTLE_ENDIAN);for(int value:buildingState)buildingBuffer.putInt(value);editor.putString("building_state_v1",Base64.encodeToString(buildingBuffer.array(),Base64.NO_WRAP));}
    if(state!=null&&state.length==62){
     ByteBuffer buffer=ByteBuffer.allocate(state.length*4).order(ByteOrder.LITTLE_ENDIAN);
     for(int value:state)buffer.putInt(value);
     editor.putString("player_state_v1",Base64.encodeToString(buffer.array(),Base64.NO_WRAP));
    }else if(state!=null)android.util.Log.e("ReactorFPS-Save","Native save snapshot has an invalid size");
    editor.putLong("saved_at",System.currentTimeMillis());
    int[] worldState=nativeGetPersistentWorldState();
    if(worldState!=null&&worldState.length>=10){
     ByteBuffer worldBuffer=ByteBuffer.allocate(worldState.length*4).order(ByteOrder.LITTLE_ENDIAN);
     for(int value:worldState)worldBuffer.putInt(value);
     editor.putString("world_state_v1",Base64.encodeToString(worldBuffer.array(),Base64.NO_WRAP));
    }
    boolean saved=true;
    if(durable)saved=editor.commit();else editor.apply();
    if(!saved)android.util.Log.e("ReactorFPS-Save","Player save commit failed");
   }catch(RuntimeException error){android.util.Log.e("ReactorFPS-Save","Unable to save player state",error);}
  }
  void restorePersistentState(){
   try{
    String encoded=context.getSharedPreferences("reactor_player_save",Context.MODE_PRIVATE).getString("player_state_v1",null);
    if(encoded==null||encoded.isEmpty())return;
    byte[] raw=Base64.decode(encoded,Base64.DEFAULT);
    if(raw.length!=62*4){android.util.Log.e("ReactorFPS-Save","Saved player state has an invalid byte length");return;}
    ByteBuffer buffer=ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
    int[] state=new int[62];for(int i=0;i<state.length;i++)state[i]=buffer.getInt();
    if(!nativeRestorePersistentState(state))android.util.Log.e("ReactorFPS-Save","Saved player state failed validation");
   }catch(RuntimeException error){android.util.Log.e("ReactorFPS-Save","Unable to restore player state",error);}
  }
  void restorePersistentWorldState(){
   try{String encoded=context.getSharedPreferences("reactor_player_save",Context.MODE_PRIVATE).getString("building_state_v1",null);if(encoded!=null&&!encoded.isEmpty()){byte[] raw=Base64.decode(encoded,Base64.DEFAULT);if(raw.length>=12&&(raw.length%4)==0){ByteBuffer b=ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);int[] state=new int[raw.length/4];for(int i=0;i<state.length;i++)state[i]=b.getInt();if(!nativeRestoreBuildingState(state))android.util.Log.e("ReactorFPS-Save","Building state failed validation");}}}catch(RuntimeException error){android.util.Log.e("ReactorFPS-Save","Unable to restore building state",error);}
   try{
    String encoded=context.getSharedPreferences("reactor_player_save",Context.MODE_PRIVATE).getString("world_state_v1",null);
    if(encoded==null||encoded.isEmpty())return;
    byte[] raw=Base64.decode(encoded,Base64.DEFAULT);
    if(raw.length<76||(raw.length%4)!=0){android.util.Log.e("ReactorFPS-Save","Saved world state has an invalid byte length");return;}
    ByteBuffer buffer=ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
    int[] state=new int[raw.length/4];for(int i=0;i<state.length;i++)state[i]=buffer.getInt();
    if(!nativeRestorePersistentWorldState(state))android.util.Log.e("ReactorFPS-Save","Saved world state failed validation; deterministic world seed remains active");
   }catch(RuntimeException error){android.util.Log.e("ReactorFPS-Save","Unable to restore world state",error);}
  }
  private void loadModels(){
   publishLoading(5,"正在加载武器与角色");
   String[][] files={
    {"ak47","models/ak47.glb"},
    {"barrel","models/barrel.glb"},
    {"ammo_box","models/ammo_box.glb"},
    {"treasure_chest","models/treasure_chest.glb"},
    {"stone","models/stone.glb"},
    {"iron_ore","models/iron_ore_free.glb"},
    {"coal_burlap","models/coal_burlap.glb"},
    {"wooden_box","models/wooden_box.glb"},
    {"wooden_storage_box","models/wooden_storage_box.glb"},
    {"bonfire","models/lowpoly_bonfire.glb"},
    {"cliff_shrub","models/cliff_shrub_for_terrain.glb"},
    {"dry_grass","models/dry_grass.glb"},
   };
   int completed=0;for(String[] item:files){try(InputStream in=context.getAssets().open(item[1]);ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buffer=new byte[8192];int n;while((n=in.read(buffer))>0)out.write(buffer,0,n);if(!nativeLoadModel(item[0],out.toByteArray()))android.util.Log.w("ReactorFPS","GLB rejected: "+item[1]);}catch(Exception ex){android.util.Log.e("ReactorFPS","GLB load failed: "+item[1],ex);}completed++;publishLoading(5+(completed*90/files.length),"正在加载资源  "+completed+" / "+files.length);}
   long worldSeed=context.getSharedPreferences("reactor_world",Context.MODE_PRIVATE).getLong("seed",0L);if(worldSeed==0L){worldSeed=new SecureRandom().nextLong();if(worldSeed==0L)worldSeed=1L;context.getSharedPreferences("reactor_world",Context.MODE_PRIVATE).edit().putLong("seed",worldSeed).apply();}nativeSetWorldSeed(worldSeed);restorePersistentWorldState();android.util.Log.i("ReactorFPS","Persistent world prop seed: "+worldSeed);
   String[][] terrainMaps={{"forest_ground_basecolor","forest_ground_basecolor.jpg"},{"forest_ground_normal","forest_ground_normal.jpg"},{"forest_ground_roughness","forest_ground_roughness.jpg"},{"forest_ground_ao","forest_ground_ao.jpg"}};
   int mapDone=0;for(String[] item:terrainMaps){try(InputStream in=context.getAssets().open("environment/polyhaven/"+item[1]);ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buffer=new byte[8192];int n;while((n=in.read(buffer))>0)out.write(buffer,0,n);if(!nativeLoadLandscapeTexture(item[0],out.toByteArray()))android.util.Log.w("ReactorFPS","PBR map rejected: "+item[1]);}catch(Exception ex){android.util.Log.e("ReactorFPS","PBR map load failed: "+item[1],ex);}mapDone++;publishLoading(95+(mapDone*5/terrainMaps.length),"正在加载地表 PBR 贴图  "+mapDone+" / "+terrainMaps.length);}
   try(InputStream in=context.getAssets().open("hdri/kloofendal_48d_partly_cloudy_puresky_1k.hdr");ByteArrayOutputStream out=new ByteArrayOutputStream()){
    byte[] buffer=new byte[8192];int n;while((n=in.read(buffer))>0)out.write(buffer,0,n);
    if(!nativeLoadLandscapeTexture("kloofendal_48d_puresky",out.toByteArray()))android.util.Log.e("ReactorFPS-HDRI","Kloofendal HDRI decode/upload rejected");
    else android.util.Log.i("ReactorFPS-HDRI","Kloofendal 48d HDRI environment active");
   }catch(Exception ex){android.util.Log.e("ReactorFPS-HDRI","HDRI asset load failed",ex);}

   publishLoading(100,"部署完成");
  }
  @Override public void onSurfaceChanged(GL10 gl,int w,int h){nativeResize(w,h);}
  @Override public void onDrawFrame(GL10 gl){nativeFrame();pollAudio();long now=System.nanoTime();if(now-lastPersistentSaveNanos>=15_000_000_000L){lastPersistentSaveNanos=now;savePersistentState(false);}}
  void release(){if(soundPool!=null){soundPool.release();soundPool=null;}}
  int pollAudio(){return pollAudio(nativeGetAudioEventState());}
  int pollAudio(long state){int events=(int)state;int reloads=(int)(state>>>32);if(events!=lastShotEvent){lastShotEvent=events;if(soundPool!=null&&shotSound!=0)soundPool.play(shotSound,1f,1f,1,0,1f);}if(reloads!=lastReloadEvent){lastReloadEvent=reloads;if(soundPool!=null&&reloadSound!=0)soundPool.play(reloadSound,.9f,.9f,1,0,1f);}
   long impact=nativeGetImpactAudioState();int stone=(int)(impact&0xffffL),wood=(int)((impact>>>16)&0xffffL),building=(int)((impact>>>32)&0xffffL);
   if(stone!=lastStoneImpactEvent){lastStoneImpactEvent=stone;playImpact(miningSound,1.0f);}
   if(wood!=lastWoodImpactEvent){lastWoodImpactEvent=wood;playImpact(choppingSound,1.0f);}
   if(building!=lastBuildingImpactEvent){lastBuildingImpactEvent=building;playImpact(buildingHitSound,.95f);}
   return events;}
  private void playImpact(int sound,float volume){if(soundPool!=null&&sound!=0)soundPool.play(sound,volume,volume,1,0,1.0f);}
  void touch(int id,int a,float x,float y,int w,int h){nativeTouch(id,a,x,y,w,h);}
  void control(int id,boolean down){nativeControl(id,down);}
  int[] hudStats(){return nativeGetHudStats();}
  float[] cameraState(){return nativeGetCameraState();}
  float[] worldProps(){return nativeGetWorldProps();}
  void setRenderSize(int w,int h){nativeSetRenderSize(w,h);}
  void releaseAllTouches(){nativeReleaseTouches();}
  private static native int[] nativeGetPersistentState();private static native boolean nativeRestorePersistentState(int[] state);private static native int[] nativeGetPersistentWorldState();private static native boolean nativeRestorePersistentWorldState(int[] state);private static native boolean nativeSetModelBounds(String name,float minX,float minY,float minZ,float maxX,float maxY,float maxZ);private static native void nativePrepareFilament();private static native float[] nativeGetTerrainVertices();private static native int[] nativeGetTerrainIndices();private static native byte[] nativeGetTerrainTexture(int index);private static native long nativeSimulationTick(float deltaSeconds);private static native int nativeGetShotEventCount();private static native float[] nativeGetTargetProp();private static native int nativeGetPickupEventCount();private static native int nativeGetSelectedTool();private static native int nativeGetToolSwingEventCount();private static native int nativeGetReloadEventCount();private static native long nativeGetAudioEventState();private static native long nativeGetImpactAudioState();private static native boolean nativeLoadLandscapeTexture(String name,byte[] data);private static native int[] nativeGetHudStats();private static native float[] nativeGetCombatEvents();private static native float[] nativeGetAnimalStates();private static native float[] nativeGetAnimalDropStates();private static native int nativeGetAnimalStatesInto(float[] out);private static native int nativeGetAnimalDropStatesInto(float[] out);private static native int nativeGetCheatDropStatesInto(float[] out);private static native void nativeGetPhysicsTimingInto(long[] out);private static native boolean nativeUseItem(int item);private static native boolean nativeCraftAmmo();private static native boolean nativeCraftRecipe(int recipe);private static native void nativeGetInventorySlotsInto(int[] out);private static native boolean nativeQueueInventoryMove(int from,int to);private static native boolean nativeQueueInventoryDrop(int slot);private static native boolean nativeQueueInventorySplit(int from,int to,int amount);private static native int nativeGetBulletMarkRevision();private static native float[] nativeGetBulletMarks();private static native void nativeGetHudStatsInto(int[] out);private static native float[] nativeGetCameraState();private static native float[] nativeGetWeaponTransform();private static native void nativeGetCameraStateInto(float[] out);private static native void nativeGetWeaponTransformInto(float[] out);private static native float[] nativeGetWorldProps();private static native void nativeSetRenderSize(int w,int h);private static native void nativeInit();private static native void nativeInitializeFilamentState();private static native boolean nativeLoadModel(String name,byte[] data);private static native boolean nativeScanModelGeometry(String name,byte[] data);private static native void nativeSetWorldSeed(long seed);private static native void nativeRebuildWorldPhysics();private static native void nativeResize(int w,int h);private static native void nativeFrame();private static native void nativeTouch(int id,int action,float x,float y,int w,int h);private static native void nativeControl(int control,boolean down);private static native int nativeAddBuildingCollider(float x,float y,float z,float halfX,float halfY,float halfZ,float yaw);private static native boolean nativeRemoveBuildingCollider(int handle);private static native boolean nativePlaceBuilding(int type);private static native boolean nativeCommitBuildingPlacement(int type,float x,float z,float yaw,float baseY,int supportId);private static native int[] nativeGetBuildingPreview(int type);private static native void nativeRotateBuilding();private static native void nativeSetCheatFlags(int flags);private static native int nativeGetCheatFlags();private static native void nativeDrawCheatConsole(int width,int height,boolean open,boolean spawnPage);private static native void nativeDrawCheatConsoleOverlay(int width,int height,boolean open,boolean spawnPage);private static native int nativeSpawnCheatItem(int model);private static native float[] nativeGetCheatDropStates();private static native boolean nativeSetCheatConsoleFontAtlas(Bitmap atlas);private static native int nativeHitCheatConsole(float x,float y,int width,int height,boolean spawnPage);private static native int[] nativeGetBuildingState();private static native boolean nativeRestoreBuildingState(int[] state);private static native void nativeReleaseTouches();
 }
}
