package com.terracore.reactor;
import android.content.Context;
import android.os.Debug;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Log;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileWriter;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.Locale;
/** Low-allocation rolling frame-time and game-phase profiler. */
final class PerformanceMonitor {
 private static final String TAG="ReactorPerf"; private static final int CAPACITY=600;
 private static HandlerThread startupDiagnosticsThread; private static Handler startupDiagnosticsHandler;
 private static final long startupDiagnosticsOriginNanos=System.nanoTime();
 private static final long[] times=new long[CAPACITY],vsyncIntervals=new long[CAPACITY],intervals=new long[CAPACITY],callback=new long[CAPACITY],simulation=new long[CAPACITY],worldSync=new long[CAPACITY],culling=new long[CAPACITY],renderSubmit=new long[CAPACITY];
 private static final boolean[] rendered=new boolean[CAPACITY]; private static int next,count; private static long previousFrameNanos,previousRenderedFrameNanos; private static long latestPssKb=-1,latestNativeHeapKb=-1; private static HandlerThread samplerThread; private static Handler samplerHandler; private static long lastMemorySampleNanos;
 private PerformanceMonitor(){}
 static synchronized void resetFrameClock(){previousFrameNanos=0L;previousRenderedFrameNanos=0L;}
 static synchronized void recordFrame(long frameNanos,long callbackNanos,long simulationNanos,long worldNanos,long cullNanos,long submitNanos,boolean didRender){
  long vsyncInterval=previousFrameNanos==0?0:Math.max(0,frameNanos-previousFrameNanos);previousFrameNanos=frameNanos;
  long submittedInterval=didRender&&previousRenderedFrameNanos!=0?Math.max(0,frameNanos-previousRenderedFrameNanos):0L;
  if(didRender)previousRenderedFrameNanos=frameNanos;
  times[next]=frameNanos;vsyncIntervals[next]=vsyncInterval;intervals[next]=submittedInterval;callback[next]=Math.max(0,callbackNanos);simulation[next]=Math.max(0,simulationNanos);worldSync[next]=Math.max(0,worldNanos);culling[next]=Math.max(0,cullNanos);renderSubmit[next]=Math.max(0,submitNanos);rendered[next]=didRender;
  next=(next+1)%CAPACITY;if(count<CAPACITY)count++;
 }
 static synchronized void startBackgroundSampler(){
  if(samplerThread!=null)return;
  samplerThread=new HandlerThread("ReactorPerformanceSampler");
  samplerThread.start();
  samplerHandler=new Handler(samplerThread.getLooper());
  samplerHandler.post(backgroundSampler);
 }
 static synchronized void stopBackgroundSampler(){
  if(samplerHandler!=null){samplerHandler.removeCallbacks(backgroundSampler);samplerHandler=null;}
  if(samplerThread!=null){samplerThread.quitSafely();samplerThread=null;}
 }
 private static final Runnable backgroundSampler=new Runnable(){
  @Override public void run(){
   long now=System.nanoTime();
   if(lastMemorySampleNanos==0L||now-lastMemorySampleNanos>=10_000_000_000L){
    sampleMemory();
    lastMemorySampleNanos=now;
   }
   Snapshot s=snapshot();
   long[] physicsTiming=new long[5];
   try{MainActivity.filamentPhysicsTimingInto(physicsTiming);}catch(Throwable ignored){}
   Log.i(TAG,String.format(Locale.US,"submittedFps=%.1f vsync=%.1fHz submitted=%d/%d avgFrame=%.2fms p95=%.2fms p99=%.2fms hitches=%d renderMisses=%d callback=%.2fms sim=%.2fms world=%.2fms cull=%.3fms renderSubmit=%.2fms joltLockAvg=%.3fms joltLockMax=%.3fms joltMoveAvg=%.3fms joltMoveMax=%.3fms joltSamples=%d pss=%.1fMB nativeHeap=%.1fMB",s.fps,s.vsyncFps,s.renderedFrames,s.samples,s.avgFrameMs,s.p95FrameMs,s.p99FrameMs,s.hitches,s.renderMisses,s.callbackMs,s.simulationMs,s.worldSyncMs,s.cullingMs,s.renderSubmitMs,physicsTiming[0]/1e6,physicsTiming[1]/1e6,physicsTiming[2]/1e6,physicsTiming[3]/1e6,physicsTiming[4],s.pssMb,s.nativeHeapMb));
   Handler h;
   synchronized(PerformanceMonitor.class){h=samplerHandler;}
   if(h!=null)h.postDelayed(this,5000L);
  }
 };
 static void recordStartupStage(Context context,String stage,long assetBytes,int assetCount,int pendingResources){
  if(context==null||stage==null)return;
  final Context app=context.getApplicationContext();
  final String safeStage=stage.replace(',','_').replace('\n','_').replace('\r','_');
  final long elapsedMs=(System.nanoTime()-startupDiagnosticsOriginNanos)/1_000_000L;
  final Handler handler;
  synchronized(PerformanceMonitor.class){
   if(startupDiagnosticsThread==null){
    startupDiagnosticsThread=new HandlerThread("ReactorStartupDiagnostics");
    startupDiagnosticsThread.start();
    startupDiagnosticsHandler=new Handler(startupDiagnosticsThread.getLooper());
   }
   handler=startupDiagnosticsHandler;
  }
  if(handler==null)return;
  handler.post(()->{
   long pssKb=-1L,nativeHeapKb=-1L;
   long javaUsedKb=-1L,javaFreeKb=-1L,javaMaxKb=-1L;
   try{nativeHeapKb=Debug.getNativeHeapAllocatedSize()/1024L;}
   catch(Throwable error){Log.w(TAG,"Startup native heap sample unavailable at "+safeStage,error);}
   try{
    Debug.MemoryInfo info=new Debug.MemoryInfo();
    Debug.getMemoryInfo(info);
    pssKb=info.getTotalPss();
   }catch(Throwable error){Log.w(TAG,"Startup PSS sample unavailable at "+safeStage,error);}
   try{
    Runtime runtime=Runtime.getRuntime();
    javaUsedKb=(runtime.totalMemory()-runtime.freeMemory())/1024L;
    javaFreeKb=runtime.freeMemory()/1024L;
    javaMaxKb=runtime.maxMemory()/1024L;
   }catch(Throwable error){Log.w(TAG,"Startup Java heap sample unavailable at "+safeStage,error);}
   String row=String.format(Locale.US,"%s,%d,%d,%d,%d,%d,%d,%d,%d,%d",
    safeStage,elapsedMs,pssKb,nativeHeapKb,javaUsedKb,javaFreeKb,javaMaxKb,assetBytes,assetCount,pendingResources);
   Log.i("ReactorStartupMemory",row);
   File dir=new File(app.getFilesDir(),"logs");
   if(!dir.exists()&&!dir.mkdirs()){Log.e(TAG,"Unable to create startup diagnostics directory: "+dir);return;}
   File out=new File(dir,"startup_memory.csv");
   boolean header=!out.exists()||out.length()==0L;
   try(BufferedWriter writer=new BufferedWriter(new FileWriter(out,true))){
    if(header)writer.write("stage,elapsed_ms,pss_kb,native_heap_kb,java_used_kb,java_free_kb,java_max_kb,asset_bytes_read,assets_read,pending_resources\n");
    writer.write(row);writer.newLine();writer.flush();
   }catch(Throwable error){Log.e(TAG,"Unable to append startup diagnostics: "+out,error);}
  });
 }
 static synchronized void shutdownStartupDiagnostics(){
  startupDiagnosticsHandler=null;
  if(startupDiagnosticsThread!=null){startupDiagnosticsThread.quitSafely();startupDiagnosticsThread=null;}
 }
 static void sampleMemory(){
  long pss,nativeHeap;
  try{
   Debug.MemoryInfo info=new Debug.MemoryInfo();
   Debug.getMemoryInfo(info);
   pss=info.getTotalPss();
   nativeHeap=Debug.getNativeHeapAllocatedSize()/1024;
  }catch(RuntimeException ignored){return;}
  // Never hold the frame-recorder monitor while the OS collects memory stats.
  synchronized(PerformanceMonitor.class){latestPssKb=pss;latestNativeHeapKb=nativeHeap;}
 }
 static synchronized Snapshot snapshot(){return snapshotLocked();}
 private static Snapshot snapshotLocked(){
  Snapshot s=new Snapshot();if(count==0)return s;long[] vals=new long[count];long cb=0,sim=0,world=0,cul=0,sub=0,vsyncTotal=0;int n=0,h=0,miss=0,submitted=0,vsyncCount=0;
  for(int i=0;i<count;i++){int k=(next-count+i+CAPACITY)%CAPACITY;long v=intervals[k],vSync=vsyncIntervals[k];if(rendered[k])submitted++;if(v>0){vals[n++]=v;if(v>25_000_000L)h++;}if(vSync>0){vsyncTotal+=vSync;vsyncCount++;}cb+=callback[k];sim+=simulation[k];world+=worldSync[k];cul+=culling[k];sub+=renderSubmit[k];if(!rendered[k])miss++;}
  s.samples=count;s.renderedFrames=submitted;s.renderMisses=miss;s.vsyncFps=vsyncCount>0?vsyncCount*1_000_000_000.0/vsyncTotal:0.0;if(n>0){long total=0;for(int i=0;i<n;i++)total+=vals[i];s.avgFrameMs=total/(double)n/1e6;s.fps=1000/s.avgFrameMs;Arrays.sort(vals,0,n);s.p95FrameMs=vals[Math.min(n-1,(int)Math.ceil(n*.95)-1)]/1e6;s.p99FrameMs=vals[Math.min(n-1,(int)Math.ceil(n*.99)-1)]/1e6;}
  s.callbackMs=cb/(double)count/1e6;s.simulationMs=sim/(double)count/1e6;s.worldSyncMs=submitted>0?world/(double)submitted/1e6:0.0;s.cullingMs=submitted>0?cul/(double)submitted/1e6:0.0;s.renderSubmitMs=submitted>0?sub/(double)submitted/1e6:0.0;s.hitches=h;s.pssMb=latestPssKb<0?-1:latestPssKb/1024.0;s.nativeHeapMb=latestNativeHeapKb<0?-1:latestNativeHeapKb/1024.0;return s;
 }
 static synchronized File export(Context c){
  File root=c.getExternalFilesDir(null);if(root==null)root=c.getFilesDir();File dir=new File(root,"logs");if(!dir.exists()&&!dir.mkdirs())return null;
  File out=new File(dir,"performance_"+new SimpleDateFormat("yyyyMMdd_HHmmss",Locale.US).format(new Date())+".csv");
  try(BufferedWriter w=new BufferedWriter(new FileWriter(out))){w.write("elapsed_nanos,vsync_interval_ms,submitted_frame_interval_ms,callback_cpu_ms,simulation_cpu_ms,world_sync_cpu_ms,visibility_culling_cpu_ms,render_submit_cpu_ms,frame_rendered\n");for(int i=0;i<count;i++){int k=(next-count+i+CAPACITY)%CAPACITY;w.write(String.format(Locale.US,"%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%s\n",times[k],vsyncIntervals[k]/1e6,intervals[k]/1e6,callback[k]/1e6,simulation[k]/1e6,worldSync[k]/1e6,culling[k]/1e6,renderSubmit[k]/1e6,rendered[k]));}w.flush();return out;}catch(Exception e){Log.e(TAG,"Unable to export performance trace",e);return null;}
 }
 static final class Snapshot {double fps,avgFrameMs,p95FrameMs,p99FrameMs,callbackMs,simulationMs,worldSyncMs,cullingMs,renderSubmitMs,pssMb,nativeHeapMb;int samples,renderedFrames,hitches,renderMisses;double vsyncFps;}
}
