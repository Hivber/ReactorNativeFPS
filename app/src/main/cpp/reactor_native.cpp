#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <mutex>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <atomic>
#include <cstring>
#include <cstdint>
#include "glb_models.h"
#include "landscape.h"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS",__VA_ARGS__)
static GLuint skyProgram=0;static GLint skyPitchLoc=-1,skyYawLoc=-1,skyAspectLoc=-1,skyFovLoc=-1,skyHdriLoc=-1,skyUseHdriLoc=-1;
static const char* SKY_VS=R"(#version 300 es
precision highp float;
out vec2 vUV;
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);vUV=p;gl_Position=vec4(p*2.0-1.0,1.0,1.0);})";
static const char* SKY_FS=R"(#version 300 es
precision highp float;
in vec2 vUV;
uniform float uPitch;
uniform float uYaw;
uniform float uAspect;
uniform float uFov;
uniform sampler2D uHdri;
uniform int uUseHdri;
out vec4 fragColor;

float hash3(vec3 p){
    p=fract(p*0.1031);
    p+=dot(p,p.yxz+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 i=floor(p),f=fract(p);
    f=f*f*(3.0-2.0*f);
    float n000=hash3(i+vec3(0,0,0));
    float n100=hash3(i+vec3(1,0,0));
    float n010=hash3(i+vec3(0,1,0));
    float n110=hash3(i+vec3(1,1,0));
    float n001=hash3(i+vec3(0,0,1));
    float n101=hash3(i+vec3(1,0,1));
    float n011=hash3(i+vec3(0,1,1));
    float n111=hash3(i+vec3(1,1,1));
    return mix(mix(mix(n000,n100,f.x),mix(n010,n110,f.x),f.y),
               mix(mix(n001,n101,f.x),mix(n011,n111,f.x),f.y),f.z);
}
float cloudFbm(vec3 p){
    float value=0.0,amp=0.5;
    for(int i=0;i<4;i++){
        value+=noise3(p)*amp;
        p=p*2.02+vec3(17.1,9.2,13.7);
        amp*=0.5;
    }
    return value/0.9375;
}
void main(){
    vec2 q=vUV*2.0-1.0;
    float fov=tan(uFov*0.5);
    vec3 cameraRay=normalize(vec3(q.x*uAspect*fov,q.y*fov,-1.0));

    // Build the same camera basis used by look(): sky directions remain world-anchored.
    float cp=cos(uPitch),sp=sin(uPitch),cy=cos(uYaw),sy=sin(uYaw);
    vec3 right=vec3(cy,0.0,-sy);
    vec3 up=vec3(sy*sp,cp,cy*sp);
    vec3 forward=vec3(-sy*cp,sp,-cy*cp);
    vec3 rd=normalize(right*cameraRay.x+up*cameraRay.y-forward*cameraRay.z);

    float h=clamp(rd.y*0.5+0.5,0.0,1.0);
    vec3 horizon=vec3(0.70,0.79,0.84);
    vec3 zenith=vec3(0.105,0.255,0.39);
    vec3 sky=mix(horizon,zenith,pow(h,0.78));
    if(uUseHdri==1){vec2 hdriUV=vec2(atan(rd.z,rd.x)*0.15915494+0.5,asin(clamp(rd.y,-1.0,1.0))*0.31830989+0.5);sky=texture(uHdri,hdriUV).rgb;}

    // 3D directional cloud field avoids the stretched 2D projection at the horizon.
    vec3 cloudCoord=rd*vec3(5.2,3.15,5.2)+vec3(13.0,7.0,19.0);
    float broad=cloudFbm(cloudCoord);
    float detail=cloudFbm(cloudCoord*1.85+vec3(4.1,11.3,2.7));
    float cloudDensity=smoothstep(0.505,0.69,broad*0.78+detail*0.22);
    float cloudBand=smoothstep(-0.04,0.28,rd.y)*(1.0-smoothstep(0.88,0.99,rd.y));
    float cloudMask=cloudDensity*cloudBand*0.72;
    float cloudShade=0.90+0.10*clamp(rd.y,0.0,1.0);
    sky=mix(sky,vec3(0.91,0.94,0.95)*cloudShade,cloudMask);

    vec3 sunDir=normalize(vec3(-0.38,0.58,-0.72));
    float sun=max(dot(rd,sunDir),0.0);
    sky+=vec3(1.0,0.79,0.56)*pow(sun,420.0)*2.0;
    sky+=vec3(1.0,0.70,0.48)*pow(sun,20.0)*0.16;
        fragColor=vec4(sky,1.0);
})";
static void createSkybox();
static void drawSkybox();
struct M4{float v[16];}; struct V3{float x,y,z;};
static M4 ident(){M4 m{};m.v[0]=m.v[5]=m.v[10]=m.v[15]=1;return m;}
static M4 mul(M4 a,M4 b){M4 r{};for(int c=0;c<4;c++)for(int y=0;y<4;y++)for(int k=0;k<4;k++)r.v[c*4+y]+=a.v[k*4+y]*b.v[c*4+k];return r;}
static M4 trans(float x,float y,float z){M4 m=ident();m.v[12]=x;m.v[13]=y;m.v[14]=z;return m;}
static M4 scale(float x,float y,float z){M4 m=ident();m.v[0]=x;m.v[5]=y;m.v[10]=z;return m;}
static M4 rotX(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[5]=c;m.v[6]=s;m.v[9]=-s;m.v[10]=c;return m;}
static M4 rotY(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[0]=c;m.v[2]=-s;m.v[8]=s;m.v[10]=c;return m;}
static M4 rotZ(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[0]=c;m.v[1]=s;m.v[4]=-s;m.v[5]=c;return m;}
static M4 trs(float x,float y,float z,float rx,float ry,float rz,float sx,float sy,float sz){return mul(trans(x,y,z),mul(rotY(ry),mul(rotZ(rz),mul(rotX(rx),scale(sx,sy,sz)))));}
static M4 perspective(float f,float a,float n,float z){M4 m{};float q=1/tanf(f*.5f);m.v[0]=q/a;m.v[5]=q;m.v[10]=(z+n)/(n-z);m.v[11]=-1;m.v[14]=2*z*n/(n-z);return m;}
static V3 norm(V3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return {a.x/l,a.y/l,a.z/l};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static M4 look(V3 e,V3 c,V3 up){V3 f=norm(sub(c,e)),s=norm(cross(f,up)),u=cross(s,f);M4 m=ident();m.v[0]=s.x;m.v[1]=u.x;m.v[2]=-f.x;m.v[4]=s.y;m.v[5]=u.y;m.v[6]=-f.y;m.v[8]=s.z;m.v[9]=u.z;m.v[10]=-f.z;m.v[12]=-(s.x*e.x+s.y*e.y+s.z*e.z);m.v[13]=-(u.x*e.x+u.y*e.y+u.z*e.z);m.v[14]=f.x*e.x+f.y*e.y+f.z*e.z;return m;}
static M4 ortho(float l,float r,float b,float t,float nearZ,float farZ){M4 m=ident();m.v[0]=2.f/(r-l);m.v[5]=2.f/(t-b);m.v[10]=-2.f/(farZ-nearZ);m.v[12]=-(r+l)/(r-l);m.v[13]=-(t+b)/(t-b);m.v[14]=-(farZ+nearZ)/(farZ-nearZ);return m;}
static float px=0,pz=13,yaw=0,pitch=0,aspect=1;static bool thirdPersonView=false;static int shotFlashTicks=0;static int ammo=30,reserveAmmo=120,kills=0;static std::atomic<int> hudAmmo{30},hudReserve{120},hudKills{0},hudHealth{100},hudReloadTicks{0};static int playerHealth=100,enemyAttackCooldown=0,healthRegenDelay=0,healthRegenTick=0;static bool moving=false,lookActive=false,fireHeld=false,hudFireHeld=false,aimHeld=false,crouched=false;static float joyX=0,joyY=0,lastX=0,lastY=0;static int cooldown=0;static std::atomic<int> shotEvents{0},reloadEvents{0};static bool pistolSelected=true;static float jumpOffset=0,jumpVelocity=0,recoilKick=0,weaponKick=0,animClock=0;static int reloadTicks=0;
struct TouchState{bool active=false;int mode=0;float originX=0,originY=0,lastX=0,lastY=0;};static TouchState touches[32];
static void clearTouches(){for(auto &t:touches)t=TouchState{};moving=lookActive=false;fireHeld=hudFireHeld;aimHeld=false;joyX=joyY=0;}
static void updateTouch(int id,int action,float x,float y,int w,int h){
 if(id<0||id>=32)return;float nx=x/(float)std::max(1,w),ny=y/(float)std::max(1,h);TouchState &t=touches[id];
 if(action==0){t=TouchState{};t.active=true;t.originX=t.lastX=x;t.originY=t.lastY=y;if(nx<.38f&&ny>.48f){t.mode=1;t.originX=w*.16f;t.originY=h*.77f;moving=true;joyX=std::max(-1.f,std::min(1.f,(x-t.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(t.originY-y)/std::max(1.f,h*.22f)));}else{t.mode=2;lookActive=true;}}
 else if(action==1&&t.active){if(t.mode==1){joyX=std::max(-1.f,std::min(1.f,(x-t.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(t.originY-y)/std::max(1.f,h*.22f)));}else if(t.mode==2){float dx=x-t.lastX,dy=y-t.lastY;yaw-=dx*.006f;pitch=std::max(-1.25f,std::min(1.25f,pitch-dy*.005f));}t.lastX=x;t.lastY=y;}
 else if(action==2){t=TouchState{};moving=lookActive=false;fireHeld=hudFireHeld;joyX=joyY=0;for(const auto &p:touches)if(p.active){if(p.mode==1)moving=true;if(p.mode==2)lookActive=true;if(p.mode==3)fireHeld=true;}for(const auto &p:touches)if(p.active&&p.mode==1){joyX=std::max(-1.f,std::min(1.f,(p.lastX-p.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(p.originY-p.lastY)/std::max(1.f,h*.22f)));break;}}
}
static void hudControl(int control,bool down){
 switch(control){
 case 1: hudFireHeld=down;fireHeld=hudFireHeld;for(const auto &p:touches)if(p.active&&p.mode==3)fireHeld=true;break;
 case 2: aimHeld=down;break;
 case 3: if(down&&jumpOffset<=0.001f)jumpVelocity=.13f;break;
 case 4: if(down)crouched=!crouched;break;
 case 5: if(down&&ammo<30&&reserveAmmo>0&&reloadTicks==0){reloadTicks=72;reloadEvents.fetch_add(1);hudReloadTicks.store(reloadTicks);}break;
 case 6: if(down)pistolSelected=true;break;
 case 7: if(down)thirdPersonView=!thirdPersonView;break;
 default:break;
 }
}

static GLuint sh(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,nullptr);glCompileShader(x);GLint ok=0;glGetShaderiv(x,GL_COMPILE_STATUS,&ok);if(!ok){char b[1024];glGetShaderInfoLog(x,1024,nullptr,b);LOGI("shader %s",b);}return x;}
static void createSkybox(){GLuint vs=sh(GL_VERTEX_SHADER,SKY_VS),fs=sh(GL_FRAGMENT_SHADER,SKY_FS);skyProgram=glCreateProgram();glAttachShader(skyProgram,vs);glAttachShader(skyProgram,fs);glLinkProgram(skyProgram);glDeleteShader(vs);glDeleteShader(fs);GLint ok=0;glGetProgramiv(skyProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(skyProgram,sizeof(log),nullptr,log);LOGI("skybox link: %s",log);glDeleteProgram(skyProgram);skyProgram=0;return;}skyPitchLoc=glGetUniformLocation(skyProgram,"uPitch");skyYawLoc=glGetUniformLocation(skyProgram,"uYaw");skyAspectLoc=glGetUniformLocation(skyProgram,"uAspect");skyFovLoc=glGetUniformLocation(skyProgram,"uFov");skyHdriLoc=glGetUniformLocation(skyProgram,"uHdri");skyUseHdriLoc=glGetUniformLocation(skyProgram,"uUseHdri");}
static void drawSkybox(){if(!skyProgram)return;glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glUseProgram(skyProgram);glUniform1f(skyPitchLoc,pitch);glUniform1f(skyYawLoc,yaw);glUniform1f(skyAspectLoc,aspect);glUniform1f(skyFovLoc,aimHeld?.78f:1.18f);GLuint hdri=landscapeSkyTexture();glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,hdri);glUniform1i(skyHdriLoc,5);glUniform1i(skyUseHdriLoc,hdri?1:0);glDrawArrays(GL_TRIANGLES,0,3);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);}
struct WorldProp{int modelIndex;float x,z,yaw,scale;float baseY=0.f;bool useBaseY=false;};
static constexpr int PROP_MODEL_COUNT=38;
struct PropModelInfo{const char* name;float targetHeight,centerX,centerZ,minY,baseScale;bool ready;float halfX=0.f,halfZ=0.f;bool solid=false;int nodeFilter[2]={-1,-1};int nodeFilterCount=0;int colliderFilter[2]={-1,-1};int colliderFilterCount=0;bool atlasTree=false;std::vector<GLBColliderBox> colliderBoxes;};
static PropModelInfo propModelInfo[PROP_MODEL_COUNT]={
 {"barrel",1.25f,0,0,0,1,false},
 {"ammo_box",.62f,0,0,0,1,false},
 {"treasure_chest",.82f,0,0,0,1,false},
 {"stone",.62f,0,0,0,1,false},
 {"iron_ore",.78f,0,0,0,1,false},
 {"coal_burlap",.55f,0,0,0,1,false},
 {"wooden_box",.82f,0,0,0,1,false},
 {"wooden_storage_box",.72f,0,0,0,1,false},
 {"bonfire",.58f,0,0,0,1,false},
 {"cliff_shrub",.82f,0,0,0,1,false},
 {"dry_grass",.42f,0,0,0,1,false},
 {"abandoned_garage",6.0f,0,0,0,1,false},
 {"industrial_warehouse",9.0f,0,0,0,1,false},
 {"apartment_building",18.0f,0,0,0,1,false},
 {"dumpster",1.45f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"apple",.14f,0,0,0,1,false},
 {"high_explosive_grenade",.16f,0,0,0,1,false},
 {"em_grenade",.16f,0,0,0,1,false},
 {"flashbang",.16f,0,0,0,1,false},
 {"explosive_barrel",1.1f,0,0,0,1,false},
 {"m67_grenade",.16f,0,0,0,1,false},
 {"grenade_crate",.75f,0,0,0,1,false},
 {"mossy_rocks_10",1.2f,0,0,0,1,false},
 {"mossy_rocks_5",1.2f,0,0,0,1,false},
 {"mossy_rocks_7",1.2f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
 {"forest_tree_pack",8.0f,0,0,0,1,false},
};
static std::vector<WorldProp> worldProps;
static uint64_t activeWorldSeed=0;
static uint64_t nextPropRandom(uint64_t& state){if(state==0)state=0x9e3779b97f4a7c15ULL;state^=state>>12;state^=state<<25;state^=state>>27;return state*2685821657736338717ULL;}
static float propRandom01(uint64_t& state){return (float)((nextPropRandom(state)>>40)&0xffffffu)/16777216.0f;}
static float propRange(uint64_t& state,float lo,float hi){return lo+(hi-lo)*propRandom01(state);}
static void preparePropModels(){
 static const int renderNodes[12][2]={{4,-1},{6,-1},{8,-1},{10,-1},{12,-1},{14,-1},{16,-1},{18,-1},{48,58},{50,56},{52,60},{54,62}};
 static const int colliderNodes[12]={-1,-1,-1,-1,-1,-1,-1,-1,58,56,60,62};
 for(size_t modelIndex=0;modelIndex<PROP_MODEL_COUNT;modelIndex++){
  auto& info=propModelInfo[modelIndex];info.colliderBoxes.clear();info.nodeFilterCount=0;info.colliderFilterCount=0;info.atlasTree=false;
  if(modelIndex>=26){int ti=(int)modelIndex-26;info.nodeFilter[0]=renderNodes[ti][0];info.nodeFilterCount=1;if(renderNodes[ti][1]>=0){info.nodeFilter[1]=renderNodes[ti][1];info.nodeFilterCount=2;}info.colliderFilterCount=colliderNodes[ti]>=0?1:0;if(info.colliderFilterCount)info.colliderFilter[0]=colliderNodes[ti];info.atlasTree=ti<8;}
  const int* renderFilter=info.nodeFilterCount?info.nodeFilter:nullptr;int renderCount=info.nodeFilterCount;
  GLBModelBounds bounds{};
  if(!glbGetModelBounds(info.name,&bounds,renderFilter,renderCount)){info.ready=false;LOGI("world prop render bounds unavailable: %s/%zu",info.name,modelIndex);continue;}
  const int* colliderFilter=info.colliderFilterCount?info.colliderFilter:(renderCount?renderFilter:nullptr);int colliderFilterCount=info.colliderFilterCount?info.colliderFilterCount:renderCount;
  int count=glbGetModelColliderBoxes(info.name,nullptr,0,colliderFilter,colliderFilterCount);
  if(count>0){info.colliderBoxes.resize((size_t)count);int written=glbGetModelColliderBoxes(info.name,info.colliderBoxes.data(),count,colliderFilter,colliderFilterCount);if(written>0)info.colliderBoxes.resize((size_t)std::min(written,count));else info.colliderBoxes.clear();}
  float height=bounds.maxY-bounds.minY;
  if(!(height>.001f)||!std::isfinite(height)){info.ready=false;info.colliderBoxes.clear();LOGI("world prop model has invalid render bounds: %s",info.name);continue;}
  info.centerX=(bounds.minX+bounds.maxX)*.5f;info.centerZ=(bounds.minZ+bounds.maxZ)*.5f;info.minY=bounds.minY;info.halfX=(bounds.maxX-bounds.minX)*.5f;info.halfZ=(bounds.maxZ-bounds.minZ)*.5f;info.baseScale=info.targetHeight/height;
  bool wantsSolid=(modelIndex<=8)||(modelIndex>=11&&modelIndex<=14)||(modelIndex>=16&&modelIndex<=25)||(modelIndex>=26&&modelIndex<38);
  info.solid=wantsSolid;
  if(info.atlasTree){info.colliderBoxes.clear();float hx=std::max(.16f,info.halfX*.075f),hz=std::max(.16f,info.halfZ*.075f);info.colliderBoxes.push_back({info.centerX-hx,info.centerX+hx,info.minY,info.minY+height*.24f,info.centerZ-hz,info.centerZ+hz});}
  else if(wantsSolid&&info.colliderBoxes.empty())info.colliderBoxes.push_back({bounds.minX,bounds.maxX,bounds.minY,bounds.maxY,bounds.minZ,bounds.maxZ});
  info.ready=true;
  LOGI("world prop ready: %s/%zu height=%.3f scale=%.4f colliders=%zu solid=%d nodes=%d",info.name,modelIndex,height,info.baseScale,info.colliderBoxes.size(),info.solid?1:0,info.nodeFilterCount);
 }
}
static void addPropRegion(uint64_t& rng,int modelIndex,int amount,float minX,float maxX,float minZ,float maxZ){
 if(modelIndex<0||modelIndex>=PROP_MODEL_COUNT||!propModelInfo[modelIndex].ready)return;
 const auto& info=propModelInfo[modelIndex];
 const float newRadius=std::max(info.halfX,info.halfZ)*info.baseScale;
 for(int item=0;item<amount;item++){
  bool placed=false;
  for(int attempt=0;attempt<140&&!placed;attempt++){
   float x=propRange(rng,minX,maxX),z=propRange(rng,minZ,maxZ);
   if(x*x+(z-13.f)*(z-13.f)<14.f*14.f)continue;
   bool clear=true;
   for(const auto& old:worldProps){
    const auto& oldInfo=propModelInfo[old.modelIndex];
    float oldRadius=std::max(oldInfo.halfX,oldInfo.halfZ)*oldInfo.baseScale*old.scale;
    float spacing=std::max(2.4f,newRadius+oldRadius+.65f);
    float dx=x-old.x,dz=z-old.z;if(dx*dx+dz*dz<spacing*spacing){clear=false;break;}
   }
   if(!clear)continue;
   worldProps.push_back({modelIndex,x,z,propRange(rng,0.f,6.2831853f),propRange(rng,.92f,1.08f)});placed=true;
  }
 }
}
static void addPropFixed(int modelIndex,float x,float z,float yaw,float scaleValue=1.f){
 if(modelIndex<0||modelIndex>=PROP_MODEL_COUNT||!propModelInfo[modelIndex].ready)return;
 worldProps.push_back({modelIndex,x,z,yaw,scaleValue});
}
static bool addBuildingOnTerrain(int modelIndex,float preferredX,float preferredZ,float yaw,float scaleValue){
 if(modelIndex<0||modelIndex>=PROP_MODEL_COUNT||!propModelInfo[modelIndex].ready)return false;
 const auto& info=propModelInfo[modelIndex];float c=fabsf(cosf(yaw)),s=fabsf(sinf(yaw));
 float ex=(c*info.halfX+s*info.halfZ)*info.baseScale*scaleValue,ez=(s*info.halfX+c*info.halfZ)*info.baseScale*scaleValue;
 float bestScore=1e30f,bestX=preferredX,bestZ=preferredZ,bestY=0.f,bestRange=1e30f;bool found=false;
 for(int ring=0;ring<=24;ring+=2)for(int ix=-ring;ix<=ring;ix+=2)for(int iz=-ring;iz<=ring;iz+=2){if(ring>0&&std::max(abs(ix),abs(iz))!=ring)continue;
  float x=preferredX+(float)ix,z=preferredZ+(float)iz;if(x-ex<-LANDSCAPE_HALF_WIDTH||x+ex>LANDSCAPE_HALF_WIDTH||z-ez<-LANDSCAPE_HALF_DEPTH||z+ez>LANDSCAPE_HALF_DEPTH)continue;
  float h[9]={landscapeHeight(x-ex,z-ez),landscapeHeight(x,z-ez),landscapeHeight(x+ex,z-ez),landscapeHeight(x-ex,z),landscapeHeight(x,z),landscapeHeight(x+ex,z),landscapeHeight(x-ex,z+ez),landscapeHeight(x,z+ez),landscapeHeight(x+ex,z+ez)};
  float lo=*std::min_element(h,h+9),hi=*std::max_element(h,h+9),range=hi-lo;float distance=sqrtf((float)(ix*ix+iz*iz));
  if(range>1.45f)continue;bool clear=true;float radius=std::max(ex,ez);
  for(const auto& old:worldProps){if(old.modelIndex<11||old.modelIndex>13)continue;const auto& oi=propModelInfo[old.modelIndex];float rr=std::max(oi.halfX,oi.halfZ)*oi.baseScale*old.scale+radius+2.f;float dx=x-old.x,dz=z-old.z;if(dx*dx+dz*dz<rr*rr){clear=false;break;}}
  if(!clear)continue;float score=range*4.f+distance*.025f;if(score<bestScore){bestScore=score;bestX=x;bestZ=z;bestY=(lo+hi)*.5f;bestRange=range;found=true;}
 }
 if(!found){LOGI("building skipped: no level terrain footprint model=%d at %.1f,%.1f",modelIndex,preferredX,preferredZ);return false;}
 worldProps.push_back({modelIndex,bestX,bestZ,yaw,scaleValue,bestY,true});LOGI("building terrain-fit model=%d pos=(%.1f,%.1f) heightRange=%.2f",modelIndex,bestX,bestZ,bestRange);return true;
}
static void generateWorldProps(uint64_t seed){
 worldProps.clear();preparePropModels();uint64_t rng=seed?seed:0x4d595df4d0f33173ULL;
 // Existing supply and resource props.
 addPropRegion(rng,0,8,-34.f,34.f,-45.f,-18.f);
 addPropRegion(rng,1,4,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,1,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,2,1,-26.f,-20.f,30.f,40.f);
 addPropRegion(rng,2,1,20.f,26.f,30.f,40.f);
 addPropRegion(rng,3,10,-42.f,-20.f,-42.f,-12.f);
 addPropRegion(rng,4,8,20.f,42.f,-42.f,-12.f);
 addPropRegion(rng,5,4,-36.f,-20.f,-48.f,-25.f);
 addPropRegion(rng,6,5,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,7,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,8,2,-12.f,12.f,36.f,52.f);
 addPropRegion(rng,9,14,-58.f,-34.f,-30.f,65.f);
 addPropRegion(rng,9,14,34.f,58.f,-30.f,65.f);
 addPropRegion(rng,10,18,-105.f,105.f,-120.f,120.f);
 addPropRegion(rng,10,12,-225.f,-175.f,-125.f,125.f);
 addPropRegion(rng,10,12,175.f,225.f,-125.f,125.f);
 // Authored structures occupy separate districts on the expanded terrain.
 addBuildingOnTerrain(11,-122.f,-66.f,0.f,1.f);
 addBuildingOnTerrain(12,122.f,-66.f,1.5707963f,1.f);
 addBuildingOnTerrain(13,0.f,112.f,0.f,1.f);
 // Distribute the supplied forest-tree pack across several natural belts instead of four isolated map corners.
 // The approved forest pack is split into 12 independently rendered tree variants.
 for(int tree=26;tree<38;tree++){addPropRegion(rng,tree,2,-220.f,-150.f,-132.f,132.f);addPropRegion(rng,tree,2,150.f,220.f,-132.f,132.f);}
 // Reuse the approved building assets to make the industrial zone read as a district.
 addBuildingOnTerrain(11,-145.f,-70.f,.15f,.88f);addBuildingOnTerrain(11,-102.f,-78.f,-.2f,.92f);
 addBuildingOnTerrain(12,145.f,-70.f,1.45f,.92f);addBuildingOnTerrain(12,105.f,-80.f,1.55f,.82f);
 addBuildingOnTerrain(13,34.f,112.f,.12f,.86f);
 // Service-yard props, food, and loot placed around the authored buildings.
 addPropRegion(rng,14,3,-155.f,-95.f,-95.f,-35.f);
 addPropRegion(rng,14,3,95.f,155.f,-95.f,-35.f);
 addPropRegion(rng,16,8,-110.f,110.f,-15.f,95.f);
 addPropRegion(rng,17,3,92.f,145.f,-82.f,-38.f);
 addPropRegion(rng,18,2,92.f,145.f,-82.f,-38.f);
 addPropRegion(rng,19,2,92.f,145.f,-82.f,-38.f);
 addPropRegion(rng,20,4,92.f,155.f,-105.f,-35.f);
 addPropRegion(rng,21,3,92.f,145.f,-82.f,-38.f);
 addPropRegion(rng,22,2,92.f,145.f,-82.f,-38.f);
 // Natural rock clusters use the supplied GLB assets and ground-height sampling.
 addPropRegion(rng,23,7,-220.f,220.f,-135.f,135.f);
 addPropRegion(rng,24,7,-220.f,220.f,-135.f,135.f);
 addPropRegion(rng,25,7,-220.f,220.f,-135.f,135.f);
 LOGI("world props generated: seed=%llu instances=%zu",static_cast<unsigned long long>(seed),worldProps.size());
}
static void drawWorldProps(M4 vp,V3 eye){
 const float viewPos[3]={eye.x,eye.y,eye.z};
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  float dx=prop.x-eye.x,dz=prop.z-eye.z;
  float maxDistance=100.f;
  if(dx*dx+dz*dz>maxDistance*maxDistance)continue;
  float s=info.baseScale*prop.scale;
  M4 local=trans(-info.centerX,-info.minY,-info.centerZ);
  M4 world=mul(trans(prop.x,prop.useBaseY?prop.baseY:landscapeHeight(prop.x,prop.z),prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));
  glbDrawModel(info.name,vp.v,world.v,viewPos,0.f,-1,true,info.nodeFilterCount?info.nodeFilter:nullptr,info.nodeFilterCount);
 }
}
static GLuint shadowFbo=0,shadowDepthTexture=0;static constexpr int SHADOW_SIZE=1024;static int screenWidth=1,screenHeight=1,shadowFrame=0;static bool filamentSceneMode=false;static std::mutex gameStateMutex;static M4 cachedShadowVP=ident();static bool shadowReady=false;
static void initShadowResources(){
 if(shadowFbo)glDeleteFramebuffers(1,&shadowFbo);if(shadowDepthTexture)glDeleteTextures(1,&shadowDepthTexture);
 glGenTextures(1,&shadowDepthTexture);glBindTexture(GL_TEXTURE_2D,shadowDepthTexture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,SHADOW_SIZE,SHADOW_SIZE,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glGenFramebuffers(1,&shadowFbo);glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadowDepthTexture,0);
 GLenum none=GL_NONE;glDrawBuffers(1,&none);glReadBuffer(GL_NONE);GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);shadowReady=status==GL_FRAMEBUFFER_COMPLETE;
 glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,screenWidth,screenHeight);LOGI("shadow map %s size=%d status=0x%x",shadowReady?"ready":"disabled",SHADOW_SIZE,(unsigned)status);
}
static M4 makeShadowVP(V3 target){V3 ld=norm({-.42f,.82f,.31f});V3 lightEye{target.x+ld.x*155.f,target.y+ld.y*155.f,target.z+ld.z*155.f};M4 lv=look(lightEye,target,{0,1,0});return mul(ortho(-112.f,112.f,-112.f,112.f,1.f,360.f),lv);}
static void renderShadowMap(const M4& lightVP,V3 center){
 if(!shadowReady)return;glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);glViewport(0,0,SHADOW_SIZE,SHADOW_SIZE);glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
 glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glClearDepthf(1.f);glClear(GL_DEPTH_BUFFER_BIT);landscapeDrawShadow(lightVP.v);
 for(const auto& prop:worldProps){const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;float dx=prop.x-center.x,dz=prop.z-center.z;if(dx*dx+dz*dz>108.f*108.f)continue;
  float s=info.baseScale*prop.scale;M4 local=trans(-info.centerX,-info.minY,-info.centerZ);M4 world=mul(trans(prop.x,prop.useBaseY?prop.baseY:landscapeHeight(prop.x,prop.z),prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));glbDrawModelShadow(info.name,lightVP.v,world.v,info.nodeFilterCount?info.nodeFilter:nullptr,info.nodeFilterCount);
 }
 glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,screenWidth,screenHeight);
}



static bool collidesAt(float x,float z){
 const float radius=.42f,playerHeight=crouched?1.18f:1.72f,feet=landscapeHeight(x,z),head=feet+playerHeight;
 if(x < -LANDSCAPE_HALF_WIDTH+radius || x > LANDSCAPE_HALF_WIDTH-radius || z < -LANDSCAPE_HALF_DEPTH+radius || z > LANDSCAPE_HALF_DEPTH-radius)return true;
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready||!info.solid||info.colliderBoxes.empty())continue;
  float worldScale=info.baseScale*prop.scale;if(worldScale<=1e-6f)continue;
  float propGround=prop.useBaseY?prop.baseY:landscapeHeight(prop.x,prop.z),dx=x-prop.x,dz=z-prop.z,c=cosf(prop.yaw),s=sinf(prop.yaw);
  float localX=(dx*c-dz*s)/worldScale,localZ=(dx*s+dz*c)/worldScale,padding=radius/worldScale;
  for(const auto& box:info.colliderBoxes){
   float boxBottom=propGround+(box.minY-info.minY)*worldScale,boxTop=propGround+(box.maxY-info.minY)*worldScale;
   if(head<boxBottom-.04f||feet>boxTop+.04f)continue;
   if(localX>=box.minX-info.centerX-padding&&localX<=box.maxX-info.centerX+padding&&localZ>=box.minZ-info.centerZ-padding&&localZ<=box.maxZ-info.centerZ+padding)return true;
  }
 }
 return false;
}
static void movePlayer(float dx,float dz){
 float nx=px+dx,nz=pz+dz;
 if(!collidesAt(nx,pz))px=nx;
 if(!collidesAt(px,nz))pz=nz;
}
static void shoot(){if(ammo<=0||cooldown>0)return;ammo--;hudAmmo.store(ammo);cooldown=8;shotFlashTicks=4;recoilKick=std::min(.18f,recoilKick+(aimHeld?.004f:.012f));weaponKick=std::min(.22f,weaponKick+.075f);shotEvents.fetch_add(1);float shotPitch=pitch+recoilKick;float dx=-sinf(yaw)*cosf(shotPitch),dy=sinf(shotPitch),dz=-cosf(yaw)*cosf(shotPitch);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadLandscapeTexture(JNIEnv* env,jclass,jstring name,jbyteArray data){if(!name||!data)return JNI_FALSE;const char* key=env->GetStringUTFChars(name,nullptr);jsize n=env->GetArrayLength(data);jbyte* bytes=env->GetByteArrayElements(data,nullptr);bool ok=landscapeLoadTexture(key,reinterpret_cast<const unsigned char*>(bytes),(size_t)n);env->ReleaseByteArrayElements(data,bytes,JNI_ABORT);env->ReleaseStringUTFChars(name,key);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInit(JNIEnv*,jclass){glbReleaseModels();worldProps.clear();hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);landscapeInit();createSkybox();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.065f,.07f,1);initShadowResources();}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadModel(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){if(!jname||!jdata)return JNI_FALSE;const char* name=env->GetStringUTFChars(jname,nullptr);jsize len=env->GetArrayLength(jdata);std::vector<unsigned char> bytes((size_t)len);env->GetByteArrayRegion(jdata,0,len,reinterpret_cast<jbyte*>(bytes.data()));bool ok=glbLoadModel(name,bytes.data(),bytes.size());env->ReleaseStringUTFChars(jname,name);return ok?JNI_TRUE:JNI_FALSE;}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetWorldSeed(JNIEnv*,jclass,jlong seed){std::lock_guard<std::mutex> stateLock(gameStateMutex);activeWorldSeed=static_cast<uint64_t>(seed);if(activeWorldSeed==0)activeWorldSeed=0x4d595df4d0f33173ULL;generateWorldProps(activeWorldSeed);}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeResize(JNIEnv*,jclass,jint w,jint h){screenWidth=std::max(1,(int)w);screenHeight=std::max(1,(int)h);aspect=(float)screenWidth/(float)screenHeight;glViewport(0,0,screenWidth,screenHeight);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeFrame(JNIEnv*,jclass){std::lock_guard<std::mutex> stateLock(gameStateMutex);if(!filamentSceneMode){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawSkybox();}if(moving){float sp=crouched?.055f:.105f,fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);movePlayer((joyY*fx+joyX*rx)*sp,(joyY*fz+joyX*rz)*sp);}if(cooldown>0)cooldown--;if(reloadTicks>0){--reloadTicks;hudReloadTicks.store(reloadTicks);if(reloadTicks==0){int n=std::min(30-ammo,reserveAmmo);ammo+=n;reserveAmmo-=n;hudAmmo.store(ammo);hudReserve.store(reserveAmmo);}}if(enemyAttackCooldown>0)enemyAttackCooldown--;if(healthRegenDelay>0)healthRegenDelay--;else if(playerHealth<100&&++healthRegenTick>=30){playerHealth++;hudHealth.store(playerHealth);healthRegenTick=0;}if(fireHeld&&cooldown==0&&reloadTicks==0)shoot();animClock+=.016f;weaponKick*=.72f;if(jumpOffset>0||jumpVelocity>0){jumpOffset+=jumpVelocity;jumpVelocity-=.012f;if(jumpOffset<=0){jumpOffset=0;jumpVelocity=0;}}if(filamentSceneMode)return;M4 proj=perspective((aimHeld&&!thirdPersonView)?.78f:1.18f,aspect,.08f,700);V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f),pz};playerEye.y+=jumpOffset;float renderPitch=std::min(1.25f,std::max(-1.25f,pitch+recoilKick));recoilKick*=.82f;V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};V3 eye=playerEye;V3 cameraTarget{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};cameraTarget={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}M4 vp=mul(proj,look(eye,cameraTarget,{0,1,0}));V3 shadowCenter{px,landscapeHeight(px,pz),pz};if(shadowFrame++%2==0){cachedShadowVP=makeShadowVP(shadowCenter);renderShadowMap(cachedShadowVP,shadowCenter);}glbSetEnvironmentTexture(landscapeSkyTexture());glbSetShadowMap(shadowReady?shadowDepthTexture:0,cachedShadowVP.v,shadowReady);landscapeDraw(vp.v,cachedShadowVP.v,shadowReady?shadowDepthTexture:0);drawWorldProps(vp,eye);glbSetShadowMap(0,nullptr,false);float viewPos[3]={eye.x,eye.y,eye.z};
float walkBob=moving?sinf(animClock*12.f)*.025f:sinf(animClock*1.8f)*.006f;float sway=moving?sinf(animClock*6.f)*.014f:sinf(animClock*1.4f)*.003f;float reloadPhase=reloadTicks>0?1.f-(float)reloadTicks/72.f:0.f;float reloadDip=reloadTicks>0?sinf(reloadPhase*3.1415926f):0.f;// First-person weapon pass: camera-space transform, independent of player world position/yaw.
// Preserve the supplied M1911 asset basis: its muzzle is local -X, +Y is up, and -Z is right.
float gs=.22f;M4 weaponPose=mul(rotZ(sway*1.8f),rotX(-weaponKick*1.8f+reloadDip*.42f));M4 pistolBasis=ident();pistolBasis.v[0]=0.f;pistolBasis.v[1]=0.f;pistolBasis.v[2]=-gs;pistolBasis.v[4]=0.f;pistolBasis.v[5]=gs;pistolBasis.v[6]=0.f;pistolBasis.v[8]=gs;pistolBasis.v[9]=0.f;pistolBasis.v[10]=0.f;M4 pistolGun=mul(trans(.20f+sway,-.14f-walkBob-.07f*reloadDip,-.36f-weaponKick*.20f),mul(pistolBasis,weaponPose));if(!thirdPersonView){glClear(GL_DEPTH_BUFFER_BIT);const float cameraOrigin[3]={0.f,0.f,0.f};glbDrawModel("m1911",proj.v,pistolGun.v,cameraOrigin,0.f,-1,true);}
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeTouch(JNIEnv*,jclass,jint id,jint action,jfloat x,jfloat y,jint w,jint h){std::lock_guard<std::mutex> stateLock(gameStateMutex);updateTouch(id,action,x,y,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeReleaseTouches(JNIEnv*,jclass){clearTouches();}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeControl(JNIEnv*,jclass,jint control,jboolean down){std::lock_guard<std::mutex> stateLock(gameStateMutex);hudControl(control,down==JNI_TRUE);}

extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetShotEventCount(JNIEnv*,jclass){return shotEvents.load();}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetReloadEventCount(JNIEnv*,jclass){return reloadEvents.load();}

extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStats(JNIEnv* env,jclass){jint values[5]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load()};jintArray out=env->NewIntArray(5);if(out)env->SetIntArrayRegion(out,0,5,values);return out;}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_FilamentGameView_nativeSetFilamentSceneMode(JNIEnv*,jclass,jboolean enabled){std::lock_guard<std::mutex> stateLock(gameStateMutex);filamentSceneMode=enabled==JNI_TRUE;if(filamentSceneMode){glbReleaseGpuResources();landscapeReleaseGpuResources();if(skyProgram){glDeleteProgram(skyProgram);skyProgram=0;}if(shadowFbo){glDeleteFramebuffers(1,&shadowFbo);shadowFbo=0;}if(shadowDepthTexture){glDeleteTextures(1,&shadowDepthTexture);shadowDepthTexture=0;}shadowReady=false;}}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetWorldProps(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> stateLock(gameStateMutex);std::vector<jfloat> data;data.reserve(worldProps.size()*7);
 for(const auto& prop:worldProps){data.push_back((jfloat)prop.modelIndex);data.push_back(prop.x);data.push_back(prop.z);data.push_back(prop.yaw);data.push_back(prop.scale);data.push_back(prop.baseY);data.push_back(prop.useBaseY?1.f:0.f);}
 jfloatArray out=env->NewFloatArray((jsize)data.size());if(out&&!data.empty())env->SetFloatArrayRegion(out,0,(jsize)data.size(),data.data());return out;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetPropModelInfo(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> stateLock(gameStateMutex);std::vector<jfloat> data;data.reserve(PROP_MODEL_COUNT*4);
 for(const auto& info:propModelInfo){data.push_back(info.centerX);data.push_back(info.centerZ);data.push_back(info.minY);data.push_back(info.baseScale);}
 jfloatArray out=env->NewFloatArray((jsize)data.size());if(out&&!data.empty())env->SetFloatArrayRegion(out,0,(jsize)data.size(),data.data());return out;
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_FilamentGameView_nativeSetGameViewport(JNIEnv*,jclass,jint w,jint h){std::lock_guard<std::mutex> stateLock(gameStateMutex);screenWidth=std::max(1,(int)w);screenHeight=std::max(1,(int)h);aspect=(float)screenWidth/(float)screenHeight;}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetCameraState(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> stateLock(gameStateMutex);float eyeX=px,eyeY=landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,eyeZ=pz;
 float renderPitch=std::min(1.25f,std::max(-1.25f,pitch+recoilKick));
 float dx=-sinf(yaw)*cosf(renderPitch),dy=sinf(renderPitch),dz=-cosf(yaw)*cosf(renderPitch);
 float tx=eyeX+dx,ty=eyeY+dy,tz=eyeZ+dz;
 if(thirdPersonView){eyeX-=dx*3.6f;eyeY+=1.05f;eyeZ-=dz*3.6f;tx=px+dx*2.2f;ty=landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset+dy*1.45f;tz=pz+dz*2.2f;}
 jfloat values[11]={eyeX,eyeY,eyeZ,tx,ty,tz,0.f,1.f,0.f,(aimHeld&&!thirdPersonView)?.78f:1.18f,thirdPersonView?1.f:0.f};
 jfloatArray out=env->NewFloatArray(11);if(out)env->SetFloatArrayRegion(out,0,11,values);return out;
}
extern "C" JNIEXPORT jfloat JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetTerrainHeight(JNIEnv*,jclass,jfloat x,jfloat z){return landscapeHeight(x,z);}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetTerrainVertices(JNIEnv* env,jclass){
 size_t count=landscapeVertexFloatCount();if(count>static_cast<size_t>(INT_MAX))return nullptr;std::vector<float> data(count);landscapeCopyMesh(data.data(),data.size(),nullptr,0);
 jfloatArray out=env->NewFloatArray((jsize)count);if(out&&count)env->SetFloatArrayRegion(out,0,(jsize)count,data.data());return out;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_FilamentGameView_nativeGetTerrainIndices(JNIEnv* env,jclass){
 size_t count=landscapeIndexCount();if(count>static_cast<size_t>(INT_MAX))return nullptr;std::vector<unsigned int> data(count);landscapeCopyMesh(nullptr,0,data.data(),data.size());
 jintArray out=env->NewIntArray((jsize)count);if(out&&count){std::vector<jint> values(count);for(size_t i=0;i<count;i++)values[i]=(jint)data[i];env->SetIntArrayRegion(out,0,(jsize)count,values.data());}return out;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetMapData(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> stateLock(gameStateMutex);std::vector<jfloat> data;data.reserve(4+worldProps.size()*3);data.push_back(px);data.push_back(pz);data.push_back(yaw);data.push_back((jfloat)worldProps.size());
 for(const auto& prop:worldProps){data.push_back(prop.x);data.push_back(prop.z);data.push_back((jfloat)prop.modelIndex);}
 jfloatArray out=env->NewFloatArray((jsize)data.size());if(out&&!data.empty())env->SetFloatArrayRegion(out,0,(jsize)data.size(),data.data());return out;
}
