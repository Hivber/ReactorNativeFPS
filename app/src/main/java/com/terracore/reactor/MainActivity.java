package com.terracore.reactor;
import android.app.Activity;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.opengl.GLSurfaceView;
import android.content.pm.ActivityInfo;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
public final class MainActivity extends Activity {
 private GameView game;
 @Override public void onCreate(Bundle state){super.onCreate(state);getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);game=new GameView();setContentView(game);}
 @Override protected void onPause(){if(game!=null)game.releaseTouches();super.onPause();if(game!=null)game.onPause();}
 @Override protected void onResume(){super.onResume();if(game!=null)game.onResume();}
 private final class GameView extends GLSurfaceView {
  private final GameRenderer renderer;
  GameView(){super(MainActivity.this);setEGLContextClientVersion(3);setPreserveEGLContextOnPause(true);renderer=new GameRenderer();setRenderer(renderer);setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
  private void send(int action,int i,MotionEvent e){final int id=e.getPointerId(i);final float x=e.getX(i),y=e.getY(i);final int w=getWidth(),h=getHeight();queueEvent(()->renderer.touch(id,action,x,y,w,h));}
  @Override public boolean onTouchEvent(MotionEvent e){int a=e.getActionMasked(),i=e.getActionIndex();switch(a){case MotionEvent.ACTION_DOWN:case MotionEvent.ACTION_POINTER_DOWN:send(0,i,e);break;case MotionEvent.ACTION_MOVE:for(int p=0;p<e.getPointerCount();p++)send(1,p,e);break;case MotionEvent.ACTION_POINTER_UP:case MotionEvent.ACTION_UP:send(2,i,e);break;case MotionEvent.ACTION_CANCEL:queueEvent(renderer::releaseAllTouches);break;default:break;}return true;}
  void releaseTouches(){queueEvent(renderer::releaseAllTouches);}
 }
 private static final class GameRenderer implements GLSurfaceView.Renderer {
  static{System.loadLibrary("reactor_native");}
  @Override public void onSurfaceCreated(GL10 gl,EGLConfig c){nativeInit();}
  @Override public void onSurfaceChanged(GL10 gl,int w,int h){nativeResize(w,h);}
  @Override public void onDrawFrame(GL10 gl){nativeFrame();}
  void touch(int id,int a,float x,float y,int w,int h){nativeTouch(id,a,x,y,w,h);}
  void releaseAllTouches(){nativeReleaseTouches();}
  private static native void nativeInit();private static native void nativeResize(int w,int h);private static native void nativeFrame();private static native void nativeTouch(int id,int action,float x,float y,int w,int h);private static native void nativeReleaseTouches();
 }
}