package com.terracore.reactor;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.MotionEvent;
import android.view.View;
import android.widget.Toast;
import java.util.Locale;
/** Optional square-corner performance panel; touches outside its controls pass through. */
final class PerformanceMonitorView extends View {
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);private boolean open,tracking;private float downX,downY;
 PerformanceMonitorView(Context c){super(c);setClickable(true);}
 private void rect(Canvas c,float l,float t,float r,float b,int color){GameUiTheme.rect(c,p,l,t,r,b,color,false,1f);}
 private void label(Canvas c,String s,float x,float y,float size,int color,boolean bold){GameUiTheme.text(c,p,s,x,y,size,color,bold,Paint.Align.LEFT);}
 @Override protected void onDraw(Canvas c){super.onDraw(c);float w=getWidth(),h=getHeight(),u=Math.min(w/16f,h/9f),l=w*.715f,t=h*.075f,r=w*.805f,b=h*.165f;
  rect(c,l,t,r,b,GameUiTheme.PANEL);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);p.setColor(open?GameUiTheme.ACCENT_TEXT:GameUiTheme.TEXT_MUTED);c.drawRect(l,t,r,b,p);label(c,"性能",l+(r-l)*.22f,t+(b-t)*.65f,Math.max(11,u*.17f),GameUiTheme.TEXT_PRIMARY,true);if(!open)return;
  PerformanceMonitor.Snapshot s=PerformanceMonitor.snapshot();float pl=w*.31f,pt=h*.205f,pr=w*.805f,pb=h*.805f;rect(c,pl,pt,pr,pb,GameUiTheme.PANEL);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);p.setColor(GameUiTheme.BORDER);c.drawRect(pl,pt,pr,pb,p);
  float x=pl+u*.18f,y=pt+u*.28f,line=u*.205f;label(c,"性能诊断 / 回调 "+s.samples+" / 提交 "+s.renderedFrames,x,y,u*.17f,GameUiTheme.ACCENT_TEXT,true);y+=line*1.25f;
  label(c,String.format(Locale.US,"提交 FPS %.1f / VSync %.1f Hz",s.fps,s.vsyncFps),x,y,u*.15f,GameUiTheme.TEXT_PRIMARY,true);y+=line;
  label(c,String.format(Locale.US,"P95 %.2f ms   P99 %.2f ms",s.p95FrameMs,s.p99FrameMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"卡顿帧 >25ms：%d   未提交帧：%d",s.hitches,s.renderMisses),x,y,u*.13f,GameUiTheme.DANGER_TEXT,false);y+=line*1.2f;
  label(c,String.format(Locale.US,"渲染线程 CPU：%.2f ms",s.callbackMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"模拟入口：%.2f ms",s.simulationMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"场景同步：%.2f ms",s.worldSyncMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"可见性剔除：%.3f ms",s.cullingMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"Filament 提交调用：%.2f ms",s.renderSubmitMs),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line;
  label(c,String.format(Locale.US,"PSS：%s   Native Heap：%s",s.pssMb<0?"—":String.format(Locale.US,"%.0fMB",s.pssMb),s.nativeHeapMb<0?"—":String.format(Locale.US,"%.0fMB",s.nativeHeapMb)),x,y,u*.13f,GameUiTheme.TEXT_SECONDARY,false);y+=line*1.15f;
  label(c,"GPU 实际耗时：当前未取得硬件计时数据",x,y,u*.12f,GameUiTheme.ACCENT_TEXT,false);
  float bl=pr-u*2,bt=pb-u*.43f,br=pr-u*.18f,bb=pb-u*.13f;rect(c,bl,bt,br,bb,GameUiTheme.PANEL_HEADER);p.setStyle(Paint.Style.STROKE);p.setColor(GameUiTheme.ACCENT);c.drawRect(bl,bt,br,bb,p);label(c,"保存诊断 CSV",bl+u*.12f,bb-u*.11f,u*.12f,GameUiTheme.ACCENT_TEXT,true);postInvalidateDelayed(250);
 }
 @Override public boolean onTouchEvent(MotionEvent e){float w=getWidth(),h=getHeight(),x=e.getX(),y=e.getY(),pl=w*.31f,pt=h*.205f,pr=w*.805f,pb=h*.805f,bl=w*.715f,bt=h*.075f,br=w*.805f,bb=h*.165f;
  if(e.getActionMasked()==MotionEvent.ACTION_DOWN){boolean button=x>=bl&&x<=br&&y>=bt&&y<=bb,panel=open&&x>=pl&&x<=pr&&y>=pt&&y<=pb;if(!button&&!panel)return false;tracking=true;downX=x;downY=y;return true;}
  if(!tracking)return false;if(e.getActionMasked()==MotionEvent.ACTION_UP){tracking=false;if(Math.abs(x-downX)>20||Math.abs(y-downY)>20)return true;if(downX>=bl&&downX<=br&&downY>=bt&&downY<=bb){open=!open;invalidate();return true;}if(open&&downX>=pr-w*.13f&&downY>=pb-h*.12f){java.io.File f=PerformanceMonitor.export(getContext());Toast.makeText(getContext(),f==null?"性能日志保存失败":"已保存："+f.getAbsolutePath(),Toast.LENGTH_LONG).show();return true;}return true;}if(e.getActionMasked()==MotionEvent.ACTION_CANCEL){tracking=false;return true;}return true;
 }
}
