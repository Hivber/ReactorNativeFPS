package com.terracore.reactor;
import android.app.Activity;import android.os.Bundle;import android.view.MotionEvent;import android.view.View;import android.view.WindowManager;import android.opengl.GLSurfaceView;import android.content.pm.ActivityInfo;
public final class MainActivity extends Activity {
 private GameView game;
 @Override public void onCreate(Bundle state){super.onCreate(state);getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);game=new GameView();setContentView(game);}
 @Override protected void onPause(){super.onPause();if(game!=null)game.onPause();}
 @Override protected void onResume(){super.onResume();if(game!=null)game.onResume();}
 private final class GameView extends GLSurfaceView {private final GameRenderer renderer;GameView(){super(MainActivity.this);setEGLContextClientVersion(3);setPreserveEGLContextOnPause(true);renderer=new GameRenderer();setRenderer(renderer);setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
 @Override public boolean onTouchEvent(MotionEvent e){int a=e.getActionMasked(),i=e.getActionIndex();float x=e.getX(i),y=e.getY(i);queueEvent(()->renderer.touch(a,x,y,getWidth(),getHeight()));return true;}}
 private static final class GameRenderer implements GLSurfaceView.Renderer {static{System.loadLibrary("reactor_native");}
 @Override public void onSurfaceCreated(javax.microedition.khronos.egl.EGLConfig c){nativeInit();}
 @Override public void onSurfaceChanged(javax.microedition.khronos.egl.EGLConfig c,int w,int h){nativeResize(w,h);}
 @Override public void onDrawFrame(javax.microedition.khronos.opengles.GL10 gl){nativeFrame();}
 void touch(int a,float x,float y,int w,int h){nativeTouch(a,x,y,w,h);}
 private static native void nativeInit();private static native void nativeResize(int w,int h);private static native void nativeFrame();private static native void nativeTouch(int a,float x,float y,int w,int h);
 }}
