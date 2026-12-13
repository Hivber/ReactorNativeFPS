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
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.Color;
import android.util.SparseIntArray;
import android.view.Gravity;
import android.widget.FrameLayout;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;

public final class MainActivity extends Activity {
 private GameView game;private HudView hud;
 @Override public void onCreate(Bundle state){
  super.onCreate(state);
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
  getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
  FrameLayout root=new FrameLayout(this);root.setMotionEventSplittingEnabled(true);
  game=new GameView();root.addView(game,new FrameLayout.LayoutParams(-1,-1));
  hud=new HudView();root.addView(hud,new FrameLayout.LayoutParams(-1,-1));
  setContentView(root);
 }
 @Override protected void onPause(){if(hud!=null)hud.releaseControls();if(game!=null)game.releaseTouches();super.onPause();if(game!=null)game.onPause();}
 @Override protected void onResume(){super.onResume();if(game!=null)game.onResume();}
 private final class GameView extends GLSurfaceView {
  private final GameRenderer renderer;
  GameView(){super(MainActivity.this);setEGLContextClientVersion(3);setPreserveEGLContextOnPause(true);renderer=new GameRenderer(MainActivity.this);setRenderer(renderer);setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
  private void send(int action,int i,MotionEvent e){final int id=e.getPointerId(i);final float x=e.getX(i),y=e.getY(i);final int w=getWidth(),h=getHeight();queueEvent(()->renderer.touch(id,action,x,y,w,h));}
  @Override public boolean onTouchEvent(MotionEvent e){int a=e.getActionMasked(),i=e.getActionIndex();switch(a){case MotionEvent.ACTION_DOWN:case MotionEvent.ACTION_POINTER_DOWN:send(0,i,e);break;case MotionEvent.ACTION_MOVE:for(int p=0;p<e.getPointerCount();p++)send(1,p,e);break;case MotionEvent.ACTION_POINTER_UP:case MotionEvent.ACTION_UP:send(2,i,e);break;case MotionEvent.ACTION_CANCEL:queueEvent(renderer::releaseAllTouches);break;default:break;}return true;}
  void releaseTouches(){queueEvent(renderer::releaseAllTouches);}
  void control(int id,boolean down){queueEvent(()->renderer.control(id,down));}
 }
 private final class HudView extends View {
  private final Paint p=new Paint(3);private final SparseIntArray active=new SparseIntArray();
  HudView(){super(MainActivity.this);setLayerType(View.LAYER_TYPE_SOFTWARE,null);}
  private float radius(){return Math.min(getWidth(),getHeight())*.052f;}
  private int hit(float x,float y){
   float w=getWidth(),h=getHeight(),r=radius();
   if(dist(x,y,w*.875f,h*.58f)<r*1.28f)return 1;
   if(dist(x,y,w*.745f,h*.75f)<r*1.12f)return 2;
   if(dist(x,y,w*.895f,h*.82f)<r*1.08f)return 3;
   if(dist(x,y,w*.785f,h*.90f)<r*1.08f)return 4;
   if(dist(x,y,w*.615f,h*.89f)<r*1.08f)return 5;
   if(dist(x,y,w*.60f,h*.70f)<r*1.08f)return 6;
   return 0;
  }
  private float dist(float x,float y,float cx,float cy){float dx=x-cx,dy=y-cy;return (float)Math.sqrt(dx*dx+dy*dy);}
  private void button(Canvas c,float x,float y,float r,String label,boolean large){
   p.setStyle(Paint.Style.FILL);p.setColor(0x55202b30);c.drawCircle(x,y,r,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2,r*.055f));p.setColor(0xbbe2ece9);c.drawCircle(x,y,r,p);
   p.setStyle(Paint.Style.FILL);p.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));p.setTextAlign(Paint.Align.CENTER);p.setTextSize(large?r*.37f:r*.32f);p.setColor(Color.WHITE);c.drawText(label,x,y+p.getTextSize()*.35f,p);
  }
  @Override protected void onDraw(Canvas c){
   super.onDraw(c);float w=getWidth(),h=getHeight(),r=radius();
   p.setStyle(Paint.Style.FILL);p.setColor(0x38202b30);c.drawCircle(w*.16f,h*.77f,r*2.05f,p);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(3);p.setColor(0x88d6e4df);c.drawCircle(w*.16f,h*.77f,r*2.05f,p);
   p.setStyle(Paint.Style.FILL);p.setColor(0x665f7773);c.drawCircle(w*.16f,h*.77f,r*.82f,p);
   button(c,w*.875f,h*.58f,r*1.35f,"FIRE",true);
   button(c,w*.745f,h*.75f,r,"ADS",false);
   button(c,w*.895f,h*.82f,r,"JUMP",false);
   button(c,w*.785f,h*.90f,r,"C",false);
   button(c,w*.615f,h*.89f,r,"R",false);
   button(c,w*.60f,h*.70f,r,"SWAP",false);
   p.setStyle(Paint.Style.FILL);p.setColor(0x990d171b);c.drawRoundRect(w*.39f,h*.035f,w*.61f,h*.095f,12,12,p);
   p.setColor(0xffdce8e2);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(Math.max(12,h*.022f));p.setTypeface(Typeface.create("sans-serif",Typeface.BOLD));c.drawText("REACTOR   /   SECURE ZONE",w*.5f,h*.075f,p);
   p.setColor(0x990d171b);c.drawRoundRect(w*.78f,h*.035f,w*.97f,h*.10f,10,10,p);
   p.setColor(Color.WHITE);p.setTextAlign(Paint.Align.CENTER);c.drawText("TACTICAL HUD",w*.875f,h*.077f,p);
  }
  void releaseControls(){for(int i=0;i<active.size();i++)game.control(active.valueAt(i),false);active.clear();invalidate();}
  @Override public boolean onTouchEvent(MotionEvent e){
   int a=e.getActionMasked(),idx=e.getActionIndex();
   if(a==MotionEvent.ACTION_DOWN||a==MotionEvent.ACTION_POINTER_DOWN){
    int id=e.getPointerId(idx),control=hit(e.getX(idx),e.getY(idx));
    if(control==0)return false;
    active.put(id,control);game.control(control,true);invalidate();return true;
   }
   if(a==MotionEvent.ACTION_MOVE){return active.size()>0;}
   if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_POINTER_UP){
    int id=e.getPointerId(idx),at=active.indexOfKey(id);
    if(at>=0){int control=active.valueAt(at);active.removeAt(at);game.control(control,false);invalidate();return true;}
    return active.size()>0;
   }
   if(a==MotionEvent.ACTION_CANCEL){releaseControls();return true;}
   return active.size()>0;
  }
 }
 private static final class GameRenderer implements GLSurfaceView.Renderer {
  private final Context context;
  GameRenderer(Context context){this.context=context.getApplicationContext();}
  static{System.loadLibrary("reactor_native");}
  @Override public void onSurfaceCreated(GL10 gl,EGLConfig c){nativeInit();loadModels();}
  private void loadModels(){
   String[][] files={{"rifle","tactical_rifle.glb"},{"pistol","service_pistol.glb"},{"operator","tactical_operator.glb"},{"crate","industrial_supply_crate.glb"}};
   for(String[] item:files){try(InputStream in=context.getAssets().open("models/"+item[1]);ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buffer=new byte[8192];int n;while((n=in.read(buffer))>0)out.write(buffer,0,n);if(!nativeLoadModel(item[0],out.toByteArray()))android.util.Log.w("ReactorFPS","GLB rejected: "+item[1]);}catch(Exception ex){android.util.Log.e("ReactorFPS","GLB load failed: "+item[1],ex);}}
  }
  @Override public void onSurfaceChanged(GL10 gl,int w,int h){nativeResize(w,h);}
  @Override public void onDrawFrame(GL10 gl){nativeFrame();}
  void touch(int id,int a,float x,float y,int w,int h){nativeTouch(id,a,x,y,w,h);}
  void control(int id,boolean down){nativeControl(id,down);}
  void releaseAllTouches(){nativeReleaseTouches();}
  private static native void nativeInit();private static native boolean nativeLoadModel(String name,byte[] data);private static native void nativeResize(int w,int h);private static native void nativeFrame();private static native void nativeTouch(int id,int action,float x,float y,int w,int h);private static native void nativeControl(int control,boolean down);private static native void nativeReleaseTouches();
 }
}
