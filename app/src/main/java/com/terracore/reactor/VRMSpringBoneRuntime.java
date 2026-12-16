package com.terracore.reactor;

import com.google.android.filament.Engine;
import com.google.android.filament.TransformManager;
import com.google.android.filament.gltfio.FilamentAsset;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** Runtime VRM Spring Bone simulation applied to Filament's glTF node transforms. */
final class VRMSpringBoneRuntime {
    private static final class Joint {
        int node;
        float stiffness=1f, gravityPower=0f, drag=.4f, hitRadius=0f;
        float gx=0f, gy=-1f, gz=0f;
        float[] current=new float[3], previous=new float[3];
        boolean initialized=false;
    }
    private static final class Chain {
        final List<Joint> joints=new ArrayList<>();
    }
    private final TransformManager tm;
    private final int[] entities;
    private final int[] instances;
    private final JSONArray nodes;
    private final List<Chain> chains=new ArrayList<>();
    private final float[][] basePose;
    private final float[][] basePose;
    private boolean enabled=true;
    private int jointCount=0;

    VRMSpringBoneRuntime(Engine engine, FilamentAsset asset, byte[] glb) throws Exception {
        tm=engine.getTransformManager();
        entities=asset.getEntities();
        instances=new int[entities.length];
        for(int i=0;i<entities.length;i++) instances[i]=tm.getInstance(entities[i]);
        basePose=new float[entities.length][];
        for(int i=0;i<entities.length;i++) basePose[i]=tm.getTransform(instances[i],new float[16]);
        basePose=new float[entities.length][];
        for(int i=0;i<entities.length;i++) basePose[i]=tm.getTransform(instances[i],new float[16]);
        JSONObject root=new JSONObject(readJsonChunk(glb));
        nodes=root.optJSONArray("nodes");
        if(nodes==null) throw new IllegalArgumentException("GLB 缺少 nodes");
        JSONObject extensions=root.optJSONObject("extensions");
        if(extensions==null) return;
        JSONObject spring=extensions.optJSONObject("VRMC_springBone");
        if(spring!=null) parseV1(spring);
        else {
            JSONObject vrm=extensions.optJSONObject("VRM");
            if(vrm!=null) parseV0(vrm);
        }
    }
    int getJointCount(){return jointCount;}
    int getChainCount(){return chains.size();}
    void setEnabled(boolean value){enabled=value;if(value)reset();else restorePose();}
    void restorePose(){for(Chain chain:chains)for(Joint j:chain.joints)if(validNode(j.node))tm.setTransform(instances[j.node],basePose[j.node]);}
    void captureBasePose(){for(Chain chain:chains)for(Joint j:chain.joints)if(validNode(j.node))basePose[j.node]=tm.getTransform(instances[j.node],new float[16]);}
    boolean isEnabled(){return enabled;}
    void reset(){for(Chain c:chains)for(Joint j:c.joints)j.initialized=false;}

    private static String readJsonChunk(byte[] bytes) {
        ByteBuffer b=ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
        if(bytes.length<20||b.getInt(0)!=0x46546c67||b.getInt(4)!=2) throw new IllegalArgumentException("无效 GLB");
        int declared=b.getInt(8),off=12;
        while(off+8<=Math.min(declared,bytes.length)){
            int len=b.getInt(off),type=b.getInt(off+4);off+=8;
            if(len<0||off+len>bytes.length) throw new IllegalArgumentException("GLB chunk 长度错误");
            if(type==0x4e4f534a) return new String(bytes,off,len,StandardCharsets.UTF_8).trim();
            off+=len;
        }
        throw new IllegalArgumentException("GLB 中没有 JSON chunk");
    }
    private void parseV1(JSONObject ext) throws Exception {
        JSONArray springs=ext.optJSONArray("springs");if(springs==null)return;
        for(int i=0;i<springs.length();i++){
            JSONObject s=springs.optJSONObject(i);if(s==null)continue;
            JSONArray joints=s.optJSONArray("joints");if(joints==null||joints.length()==0)continue;
            Chain chain=new Chain();
            for(int k=0;k<joints.length();k++){
                JSONObject raw=joints.optJSONObject(k);if(raw==null)continue;
                Joint j=new Joint();j.node=raw.optInt("node",-1);
                j.stiffness=raw.optDouble("stiffness",1.0)>100?1f:(float)raw.optDouble("stiffness",1.0);
                j.gravityPower=(float)raw.optDouble("gravityPower",0.0);
                j.drag=(float)raw.optDouble("dragForce",.4);
                j.hitRadius=(float)raw.optDouble("hitRadius",0.0);
                JSONArray gd=raw.optJSONArray("gravityDir");
                if(gd!=null&&gd.length()>=3){j.gx=(float)gd.optDouble(0,0);j.gy=(float)gd.optDouble(1,-1);j.gz=(float)gd.optDouble(2,0);}
                if(validNode(j.node)){chain.joints.add(j);jointCount++;}
            }
            if(!chain.joints.isEmpty())chains.add(chain);
        }
    }
    private void parseV0(JSONObject ext) throws Exception {
        JSONObject secondary=ext.optJSONObject("secondaryAnimation");if(secondary==null)return;
        JSONArray groups=secondary.optJSONArray("boneGroups");if(groups==null)return;
        for(int i=0;i<groups.length();i++){
            JSONObject raw=groups.optJSONObject(i);if(raw==null)continue;
            JSONArray bones=raw.optJSONArray("bones");if(bones==null)continue;
            Chain chain=new Chain();
            for(int k=0;k<bones.length();k++){
                Joint j=new Joint();j.node=bones.optInt(k,-1);
                j.stiffness=(float)raw.optDouble("stiffiness",1.0);
                j.gravityPower=(float)raw.optDouble("gravityPower",0.0);
                j.drag=(float)raw.optDouble("dragForce",.4);
                j.gx=(float)raw.optDouble("gravityDirX",0.0);
                j.gy=(float)raw.optDouble("gravityDirY",-1.0);
                j.gz=(float)raw.optDouble("gravityDirZ",0.0);
                if(validNode(j.node)){chain.joints.add(j);jointCount++;}
            }
            if(!chain.joints.isEmpty())chains.add(chain);
        }
    }
    private boolean validNode(int n){return n>=0&&n<nodes.length()&&n<instances.length;}

    void update(float frameDt) {
        if(!enabled||chains.isEmpty())return;
        float dt=Math.max(0f,Math.min(.05f,frameDt));
        int steps=Math.max(1,Math.min(3,(int)Math.ceil(dt/(1f/60f))));
        float sub=dt/steps;
        for(Chain chain:chains) for(int ji=0;ji<chain.joints.size();ji++){
            Joint j=chain.joints.get(ji);int child=-1;
            if(ji+1<chain.joints.size()){
                int candidate=chain.joints.get(ji+1).node;
                if(parentOf(candidate)==j.node)child=candidate;
            }
            if(child<0)child=firstChild(j.node);
            if(child<0||!validNode(child))continue;
            float[] jointWorld=tm.getWorldTransform(instances[j.node],new float[16]);
            float[] childWorld=tm.getWorldTransform(instances[child],new float[16]);
            float[] childLocal=tm.getTransform(instances[child],new float[16]);
            float[] origin={jointWorld[12],jointWorld[13],jointWorld[14]};
            float[] tail={childWorld[12],childWorld[13],childWorld[14]};
            float[] rest={tail[0]-origin[0],tail[1]-origin[1],tail[2]-origin[2]};
            float length=len(rest);if(length<1e-5f)continue;normalize(rest);
            if(!j.initialized){System.arraycopy(tail,0,j.current,0,3);System.arraycopy(tail,0,j.previous,0,3);j.initialized=true;}
            for(int step=0;step<steps;step++){
                if(sub<=0f)break;
                float drag=clamp(j.drag,0f,.99f),next[]=new float[3];
                for(int a=0;a<3;a++){
                    float gravity=a==0?j.gx:(a==1?j.gy:j.gz);
                    next[a]=j.current[a]+(j.current[a]-j.previous[a])*(1f-drag)
                            +(rest[a]*j.stiffness+gravity*j.gravityPower)*sub*sub;
                }
                float radial[]={next[0]-origin[0],next[1]-origin[1],next[2]-origin[2]};
                float n=len(radial);if(n>1e-6f)for(int a=0;a<3;a++)next[a]=origin[a]+radial[a]*(length/n);
                System.arraycopy(j.current,0,j.previous,0,3);
                System.arraycopy(next,0,j.current,0,3);
            }
            applyJointRotation(j.node,child,origin,j.current);
        }
    }
    private int parentOf(int node){
        int p=tm.getParent(instances[node]);
        for(int i=0;i<entities.length;i++)if(entities[i]==p)return i;
        return -1;
    }
    private int firstChild(int node){
        JSONArray children=nodes.optJSONObject(node).optJSONArray("children");
        if(children==null||children.length()==0)return -1;
        int child=children.optInt(0,-1);return validNode(child)?child:-1;
    }
    private void applyJointRotation(int node,int child,float[] jointPos,float[] targetPos){
        float[] parentWorld=parentOf(node)>=0?tm.getWorldTransform(instances[parentOf(node)],new float[16]):identity();
        float[] parentQ=quatFromMatrix(parentWorld),invParent={-parentQ[0],-parentQ[1],-parentQ[2],parentQ[3]};
        float[] desired={targetPos[0]-jointPos[0],targetPos[1]-jointPos[1],targetPos[2]-jointPos[2]};normalize(desired);
        float[] desiredLocal=rotate(invParent,desired);
        float[] local=tm.getTransform(instances[node],new float[16]);
        float[] baseQ=quatFromMatrix(local);
        float[] childLocal=tm.getTransform(instances[child],new float[16]);
        float[] localTail={childLocal[12],childLocal[13],childLocal[14]};
        float[] baseDir=rotate(baseQ,localTail);normalize(baseDir);
        float[] delta=fromTo(baseDir,desiredLocal),q=multiply(delta,baseQ);
        float[] updated=compose(local,q);
        tm.setTransform(instances[node],updated);
    }
    private static float[] compose(float[] original,float[] q){
        float[] m=identity();float x=q[0],y=q[1],z=q[2],w=q[3];
        float[] r={1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,
                   2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,
                   2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,0,0,0,1};
        for(int c=0;c<3;c++){float scale=(float)Math.sqrt(original[c*4]*original[c*4]+original[c*4+1]*original[c*4+1]+original[c*4+2]*original[c*4+2]);for(int a=0;a<3;a++)m[c*4+a]=r[c*4+a]*scale;}
        m[12]=original[12];m[13]=original[13];m[14]=original[14];return m;
    }
    private static float[] quatFromMatrix(float[] m){
        float sx=(float)Math.sqrt(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]),sy=(float)Math.sqrt(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]),sz=(float)Math.sqrt(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);
        float a=sx>1e-6f?m[0]/sx:m[0],b=sx>1e-6f?m[1]/sx:m[1],c=sx>1e-6f?m[2]/sx:m[2];
        float d=sy>1e-6f?m[4]/sy:m[4],e=sy>1e-6f?m[5]/sy:m[5],f=sy>1e-6f?m[6]/sy:m[6];
        float g=sz>1e-6f?m[8]/sz:m[8],h=sz>1e-6f?m[9]/sz:m[9],i=sz>1e-6f?m[10]/sz:m[10];
        float trace=a+e+i,x,y,z,w;
        if(trace>0){float s=(float)Math.sqrt(trace+1)*2;w=.25f*s;x=(h-f)/s;y=(c-g)/s;z=(d-b)/s;}
        else if(a>e&&a>i){float s=(float)Math.sqrt(1+a-e-i)*2;w=(h-f)/s;x=.25f*s;y=(b+d)/s;z=(c+g)/s;}
        else if(e>i){float s=(float)Math.sqrt(1+e-a-i)*2;w=(c-g)/s;x=(b+d)/s;y=.25f*s;z=(f+h)/s;}
        else{float s=(float)Math.sqrt(1+i-a-e)*2;w=(d-b)/s;x=(c+g)/s;y=(f+h)/s;z=.25f*s;}
        return normalizeQ(new float[]{x,y,z,w});
    }
    private static float[] fromTo(float[] a,float[] b){
        float dot=clamp(a[0]*b[0]+a[1]*b[1]+a[2]*b[2],-1f,1f);
        if(dot<-.9999f){float[] axis=Math.abs(a[0])<.8f?new float[]{0,-a[2],a[1]}:new float[]{-a[1],a[0],0};normalize(axis);return new float[]{axis[0],axis[1],axis[2],0};}
        float[] c={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
        return normalizeQ(new float[]{c[0],c[1],c[2],1f+dot});
    }
    private static float[] rotate(float[] q,float[] v){
        float[] u={q[0],q[1],q[2]};float dot=u[0]*v[0]+u[1]*v[1]+u[2]*v[2],uu=u[0]*u[0]+u[1]*u[1]+u[2]*u[2];
        float[] cross={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
        return new float[]{2*dot*u[0]+(q[3]*q[3]-uu)*v[0]+2*q[3]*cross[0],2*dot*u[1]+(q[3]*q[3]-uu)*v[1]+2*q[3]*cross[1],2*dot*u[2]+(q[3]*q[3]-uu)*v[2]+2*q[3]*cross[2]};
    }
    private static float[] multiply(float[] a,float[] b){return normalizeQ(new float[]{a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]});}
    private static float[] normalizeQ(float[] q){float n=(float)Math.sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);if(n<1e-8f)return new float[]{0,0,0,1};for(int i=0;i<4;i++)q[i]/=n;return q;}
    private static float[] identity(){return new float[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
    private static float len(float[] v){return (float)Math.sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);}
    private static void normalize(float[] v){float n=len(v);if(n>1e-8f)for(int i=0;i<3;i++)v[i]/=n;}
    private static float clamp(float v,float lo,float hi){return Math.max(lo,Math.min(hi,v));}
}
