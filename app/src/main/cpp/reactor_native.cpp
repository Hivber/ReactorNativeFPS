#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <atomic>
#include <cstring>
#include <cstdint>
#include "glb_models.h"
#include "landscape.h"
#include "physics_world.h"
#include "shadow_map.h"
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
static M4 ortho(float l,float r,float b,float t,float n,float f){M4 m=ident();m.v[0]=2.f/(r-l);m.v[5]=2.f/(t-b);m.v[10]=-2.f/(f-n);m.v[12]=-(r+l)/(r-l);m.v[13]=-(t+b)/(t-b);m.v[14]=-(f+n)/(f-n);return m;}
static V3 norm(V3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return {a.x/l,a.y/l,a.z/l};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static M4 look(V3 e,V3 c,V3 up){V3 f=norm(sub(c,e)),s=norm(cross(f,up)),u=cross(s,f);M4 m=ident();m.v[0]=s.x;m.v[1]=u.x;m.v[2]=-f.x;m.v[4]=s.y;m.v[5]=u.y;m.v[6]=-f.y;m.v[8]=s.z;m.v[9]=u.z;m.v[10]=-f.z;m.v[12]=-(s.x*e.x+s.y*e.y+s.z*e.z);m.v[13]=-(u.x*e.x+u.y*e.y+u.z*e.z);m.v[14]=f.x*e.x+f.y*e.y+f.z*e.z;return m;}
static float px=0,pz=13,yaw=0,pitch=0,aspect=1;static int viewportWidth=1,viewportHeight=1;static bool thirdPersonView=false;static int shotFlashTicks=0;static int ammo=30,reserveAmmo=120,kills=0;static std::atomic<int> hudAmmo{30},hudReserve{120},hudKills{0},hudHealth{100},hudReloadTicks{0};static int playerHealth=100,enemyAttackCooldown=0,healthRegenDelay=0,healthRegenTick=0;static bool moving=false,lookActive=false,fireHeld=false,hudFireHeld=false,aimHeld=false,crouched=false,jumpRequested=false;static float joyX=0,joyY=0,lastX=0,lastY=0;static int cooldown=0;static std::atomic<int> shotEvents{0},reloadEvents{0};static bool pistolSelected=true;static float jumpOffset=0,jumpVelocity=0,playerFloorOffset=0,recoilKick=0,weaponKick=0,animClock=0;static int reloadTicks=0;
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
 case 3: if(down)jumpRequested=true;break;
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
struct WorldProp{int modelIndex;float x,z,yaw,scale;};
struct PropModelInfo{const char* name;float targetHeight,centerX,centerZ,minY,baseScale;bool ready;GLBColliderBox modelBounds{};GLBColliderBox colliderBoxes[64]{};int colliderCount=0;};
static PropModelInfo propModelInfo[12]={
 {"barrel",1.25f,0,0,0,1,false},
 {"ammo_box",.62f,0,0,0,1,false},
 {"treasure_chest",.82f,0,0,0,1,false},
 {"stone",.62f,0,0,0,1,false},
 {"iron_ore",.78f,0,0,0,1,false},
 {"coal_burlap",.55f,0,0,0,1,false},
 {"wooden_box",.82f,0,0,0,1,false},
 {"wooden_storage_box",.72f,0,0,0,1,false},
 {"bonfire",.58f,0,0,0,1,false},
 {"cliff_shrub",2.10f,0,0,0,1,false},
 {"dry_grass",.50f,0,0,0,1,false},
 {"tree_animate",8.0f,0,0,0,1,false}
};
static std::vector<WorldProp> worldProps;
static uint64_t activeWorldSeed=0;
static uint64_t nextPropRandom(uint64_t& state){if(state==0)state=0x9e3779b97f4a7c15ULL;state^=state>>12;state^=state<<25;state^=state>>27;return state*2685821657736338717ULL;}
static float propRandom01(uint64_t& state){return (float)((nextPropRandom(state)>>40)&0xffffffu)/16777216.0f;}
static float propRange(uint64_t& state,float lo,float hi){return lo+(hi-lo)*propRandom01(state);}
static void preparePropModels(){
 for(auto& info:propModelInfo){
  info.colliderCount=0;info.ready=false;
  // Rendering/normalization uses the complete visible model bounds, never the
  // filtered collision bounds. A missing trunk collider must not hide a tree.
  if(!glbGetModelBounds(info.name,&info.modelBounds)){LOGI("world prop visual bounds unavailable: %s",info.name);continue;}
  const float height=info.modelBounds.maxY-info.modelBounds.minY;
  if(!(height>.001f)||!std::isfinite(height)){LOGI("world prop model has invalid visual bounds: %s",info.name);continue;}
  info.centerX=(info.modelBounds.minX+info.modelBounds.maxX)*.5f;
  info.centerZ=(info.modelBounds.minZ+info.modelBounds.maxZ)*.5f;
  info.minY=info.modelBounds.minY;info.baseScale=info.targetHeight/height;info.ready=true;
  int count=glbGetModelColliderBoxes(info.name,info.colliderBoxes,64);
  info.colliderCount=count>0?std::min(count,64):0;
  LOGI("world prop model ready: %s visualHeight=%.3f scale=%.4f colliders=%d",info.name,height,info.baseScale,info.colliderCount);
 }
}
static void addPropRegion(uint64_t& rng,int modelIndex,int amount,float minX,float maxX,float minZ,float maxZ){
 if(modelIndex<0||modelIndex>=12||!propModelInfo[modelIndex].ready)return;
 for(int item=0;item<amount;item++){
  bool placed=false;
  for(int attempt=0;attempt<100&&!placed;attempt++){
   float x=propRange(rng,minX,maxX),z=propRange(rng,minZ,maxZ);
   float sx=x,sz=z-13.f;if(sx*sx+sz*sz<14.f*14.f)continue;
   bool clear=true;for(const auto& old:worldProps){float dx=x-old.x,dz=z-old.z;if(dx*dx+dz*dz<4.0f*4.0f){clear=false;break;}}
   if(!clear)continue;
   worldProps.push_back({modelIndex,x,z,propRange(rng,0.f,6.2831853f),propRange(rng,.92f,1.08f)});placed=true;
  }
 }
}
static void generateWorldProps(uint64_t seed){
 worldProps.clear();preparePropModels();uint64_t rng=seed?seed:0x4d595df4d0f33173ULL;
 // Existing industrial service and supply areas.
 addPropRegion(rng,0,8,-34.f,34.f,-45.f,-18.f);
 addPropRegion(rng,1,4,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,1,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,2,1,-26.f,-20.f,30.f,40.f);
 addPropRegion(rng,2,1,20.f,26.f,30.f,40.f);
 // User-supplied static resource and storage assets.
 addPropRegion(rng,3,10,-42.f,-20.f,-42.f,-12.f);
 addPropRegion(rng,4,8,20.f,42.f,-42.f,-12.f);
 addPropRegion(rng,5,4,-36.f,-20.f,-48.f,-25.f);
 addPropRegion(rng,6,5,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,7,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,8,2,-12.f,12.f,36.f,52.f);
 // Natural authored vegetation assets; no procedural meshes or foliage geometry.
 addPropRegion(rng,9,8,-44.f,-36.f,-10.f,45.f);
 addPropRegion(rng,9,8,36.f,44.f,-10.f,45.f);
 addPropRegion(rng,10,10,-42.f,42.f,-45.f,48.f);
 addPropRegion(rng,11,6,-45.f,45.f,-50.f,55.f);
 // Register the same approved model-space collision primitives in Jolt.
 // Render and collision transforms use identical scale, yaw and terrain anchoring.
 physicsWorldClearStatic();
 float terrainSamples[129*129];int terrainSampleCount=0;float terrainOriginX=0,terrainOriginZ=0,terrainSpacing=0;
 if(landscapeCopyCollisionHeights(terrainSamples,129*129,&terrainSampleCount,&terrainOriginX,&terrainOriginZ,&terrainSpacing))
  physicsWorldSetTerrain(terrainSamples,(unsigned int)terrainSampleCount,terrainOriginX,terrainOriginZ,terrainSpacing);
 int physicsBodies=0;
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];
  if(!info.ready||prop.modelIndex==9||prop.modelIndex==10)continue;
  const float s=info.baseScale*prop.scale,c=cosf(prop.yaw),sn=sinf(prop.yaw);
  for(int i=0;i<info.colliderCount;i++){
   const auto& b=info.colliderBoxes[i];
   const float lx=((b.minX+b.maxX)*.5f-info.centerX)*s;
   const float lz=((b.minZ+b.maxZ)*.5f-info.centerZ)*s;
   const float cx=prop.x+c*lx+sn*lz;
   const float cz=prop.z-sn*lx+c*lz;
   const float cy=landscapeHeight(prop.x,prop.z)+((b.minY+b.maxY)*.5f-info.minY)*s;
   if(physicsWorldAddStaticBox(cx,cy,cz,(b.maxX-b.minX)*.5f*s,
       (b.maxY-b.minY)*.5f*s,(b.maxZ-b.minZ)*.5f*s,prop.yaw,.82f))physicsBodies++;
  }
 }
 LOGI("Jolt static collision bodies registered: %d",physicsBodies);
 if(!physicsWorldCreateCharacter(px,landscapeHeight(px,pz),pz))LOGI("Jolt character creation failed");
 LOGI("world props generated: seed=%llu instances=%zu",static_cast<unsigned long long>(seed),worldProps.size());
}
static void drawWorldPropsShadow(const M4& lightVP){
 const float shadowCenterX=px,shadowCenterZ=pz;
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  float dx=prop.x-shadowCenterX,dz=prop.z-shadowCenterZ;
  if(dx*dx+dz*dz>115.f*115.f)continue;
  float s=info.baseScale*prop.scale;
  M4 local=trans(-info.centerX,-info.minY,-info.centerZ);
  M4 world=mul(trans(prop.x,landscapeHeight(prop.x,prop.z),prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));
  const bool animatedTree=prop.modelIndex==11;
  glbDrawModelShadow(info.name,lightVP.v,world.v,animatedTree?animClock:0.f,animatedTree?0:-1,true);
 }
}
static void drawWorldProps(M4 vp,V3 eye){
 const float viewPos[3]={eye.x,eye.y,eye.z};
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  float dx=prop.x-eye.x,dz=prop.z-eye.z;
  float maxDistance=prop.modelIndex==2?52.f:(prop.modelIndex==11?140.f:(prop.modelIndex==10?65.f:92.f));
  if(dx*dx+dz*dz>maxDistance*maxDistance)continue;
  float s=info.baseScale*prop.scale;
  M4 local=trans(-info.centerX,-info.minY,-info.centerZ);
  M4 world=mul(trans(prop.x,landscapeHeight(prop.x,prop.z),prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));
  const bool animatedTree=prop.modelIndex==11;
  glbDrawModel(info.name,vp.v,world.v,viewPos,animatedTree?animClock:0.f,animatedTree?0:-1,true);
 }
}


static bool collidesAt(float x,float z){
 const float playerRadius=.42f;
 if(x < -244.f+playerRadius || x > 244.f-playerRadius || z < -149.f+playerRadius || z > 149.f-playerRadius)return true;
 // Test the player's circular footprint against each solid GLB primitive's
 // model-space bounds, transformed by the exact instance scale and yaw.
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];
  if(!info.ready||prop.modelIndex==9||prop.modelIndex==10||info.colliderCount<=0)continue; // shrub and grass remain walk-through
  const float s=info.baseScale*prop.scale,c=cosf(prop.yaw),sn=sinf(prop.yaw);
  const float dx=x-prop.x,dz=z-prop.z;
  for(int i=0;i<info.colliderCount;i++){
   const auto& b=info.colliderBoxes[i];
   const float colliderTop=(b.maxY-info.minY)*s;
   if(colliderTop<=playerFloorOffset+jumpOffset+.16f)continue; // feet are already above this obstacle
   const float localCenterX=((b.minX+b.maxX)*.5f-info.centerX)*s;
   const float localCenterZ=((b.minZ+b.maxZ)*.5f-info.centerZ)*s;
   const float worldCenterX=prop.x+c*localCenterX+sn*localCenterZ;
   const float worldCenterZ=prop.z-sn*localCenterX+c*localCenterZ;
   const float relX=x-worldCenterX,relZ=z-worldCenterZ;
   const float boxX=c*relX-sn*relZ;
   const float boxZ=sn*relX+c*relZ;
   const float halfX=(b.maxX-b.minX)*.5f*s;
   const float halfZ=(b.maxZ-b.minZ)*.5f*s;
   const float nearestX=std::max(-halfX,std::min(halfX,boxX));
   const float nearestZ=std::max(-halfZ,std::min(halfZ,boxZ));
   const float ox=boxX-nearestX,oz=boxZ-nearestZ;
   if(ox*ox+oz*oz<playerRadius*playerRadius)return true;
  }
 }
 return false;
}
static bool isWalkableStorageBox(int modelIndex){return modelIndex==6||modelIndex==7;}
static void propLocalPosition(const WorldProp& prop,const PropModelInfo& info,float& localX,float& localZ){
 const float s=info.baseScale*prop.scale,c=cosf(prop.yaw),sn=sinf(prop.yaw);
 const float dx=px-prop.x,dz=pz-prop.z;
 localX=(c*dx-sn*dz)/s+info.centerX;localZ=(sn*dx+c*dz)/s+info.centerZ;
}
static float propPlatformTop(const WorldProp& prop,const PropModelInfo& info){
 return (info.modelBounds.maxY-info.minY)*info.baseScale*prop.scale;
}
static bool insideStoragePlatform(const WorldProp& prop,const PropModelInfo& info,float margin){
 float lx,lz;propLocalPosition(prop,info,lx,lz);
 return lx>=info.modelBounds.minX-margin&&lx<=info.modelBounds.maxX+margin&&
        lz>=info.modelBounds.minZ-margin&&lz<=info.modelBounds.maxZ+margin;
}
static void landOnPropTop(float previousJumpOffset){
 if(jumpVelocity>=0.f)return;
 float best=playerFloorOffset;
 for(const auto& prop:worldProps){
  if(!isWalkableStorageBox(prop.modelIndex))continue;
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  const float top=propPlatformTop(prop,info);
  const float relativeTop=top-playerFloorOffset;
  // Use the full visible crate footprint and a player-radius margin. This avoids
  // landing on a tiny individual mesh fragment or on decorative handles.
  if(!insideStoragePlatform(prop,info,.32f))continue;
  if(relativeTop>.12f&&previousJumpOffset>relativeTop&&jumpOffset<=relativeTop&&top>best)best=top;
 }
 if(best>playerFloorOffset){playerFloorOffset=best;jumpOffset=0.f;jumpVelocity=0.f;}
}
static void updatePropSupport(){
 if(playerFloorOffset<=0.f||jumpOffset>.001f||jumpVelocity>.001f)return;
 bool supported=false;
 for(const auto& prop:worldProps){
  if(!isWalkableStorageBox(prop.modelIndex))continue;
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  const float top=propPlatformTop(prop,info);
  // Hysteresis: keep support while the player's footprint is near the edge.
  if(fabsf(top-playerFloorOffset)<.18f&&insideStoragePlatform(prop,info,.42f)){supported=true;break;}
 }
 // Gravity-like descent instead of a large per-frame height snap. This removes
 // visible bobbing when the player crosses a platform edge.
 if(!supported)playerFloorOffset=std::max(0.f,playerFloorOffset-.025f);
}
static void movePlayer(float dx,float dz){
 // Small swept substeps; prefer the intended diagonal move, then slide along
 // the unblocked tangent. This avoids axis-order bias at corners.
 const float distance=sqrtf(dx*dx+dz*dz);
 const int steps=std::max(1,std::min(16,(int)ceilf(distance/.018f)));
 const float sx=dx/(float)steps,sz=dz/(float)steps;
 for(int i=0;i<steps;i++){
  if(!collidesAt(px+sx,pz+sz)){px+=sx;pz+=sz;continue;}
  const bool canX=!collidesAt(px+sx,pz),canZ=!collidesAt(px,pz+sz);
  if(canX&&canZ){if(fabsf(sx)>=fabsf(sz))px+=sx;else pz+=sz;}
  else if(canX)px+=sx;else if(canZ)pz+=sz;
 }
}
static void shoot(){if(ammo<=0||cooldown>0)return;ammo--;hudAmmo.store(ammo);cooldown=8;shotFlashTicks=4;recoilKick=std::min(.18f,recoilKick+(aimHeld?.004f:.012f));weaponKick=std::min(.22f,weaponKick+.075f);shotEvents.fetch_add(1);float shotPitch=pitch+recoilKick;float dx=-sinf(yaw)*cosf(shotPitch),dy=sinf(shotPitch),dz=-cosf(yaw)*cosf(shotPitch);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadLandscapeTexture(JNIEnv* env,jclass,jstring name,jbyteArray data){if(!name||!data)return JNI_FALSE;const char* key=env->GetStringUTFChars(name,nullptr);jsize n=env->GetArrayLength(data);jbyte* bytes=env->GetByteArrayElements(data,nullptr);bool ok=landscapeLoadTexture(key,reinterpret_cast<const unsigned char*>(bytes),(size_t)n);env->ReleaseByteArrayElements(data,bytes,JNI_ABORT);env->ReleaseStringUTFChars(name,key);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInit(JNIEnv*,jclass){glbReleaseModels();worldProps.clear();physicsWorldShutdown();physicsWorldInit();shadowMapInit();hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);landscapeInit();createSkybox();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.065f,.07f,1);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadModel(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){if(!jname||!jdata)return JNI_FALSE;const char* name=env->GetStringUTFChars(jname,nullptr);jsize len=env->GetArrayLength(jdata);std::vector<unsigned char> bytes((size_t)len);env->GetByteArrayRegion(jdata,0,len,reinterpret_cast<jbyte*>(bytes.data()));bool ok=glbLoadModel(name,bytes.data(),bytes.size());env->ReleaseStringUTFChars(jname,name);return ok?JNI_TRUE:JNI_FALSE;}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetWorldSeed(JNIEnv*,jclass,jlong seed){activeWorldSeed=static_cast<uint64_t>(seed);if(activeWorldSeed==0)activeWorldSeed=0x4d595df4d0f33173ULL;generateWorldProps(activeWorldSeed);}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeResize(JNIEnv*,jclass,jint w,jint h){viewportWidth=std::max(1,(int)w);viewportHeight=std::max(1,(int)h);aspect=(float)viewportWidth/(float)viewportHeight;glViewport(0,0,viewportWidth,viewportHeight);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeFrame(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawSkybox();
 float moveVX=0.0f,moveVZ=0.0f;
 if(moving){float speed=crouched?3.3f:6.3f,fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);moveVX=(joyY*fx+joyX*rx)*speed;moveVZ=(joyY*fz+joyX*rz)*speed;}
 float physicsX=px,physicsFeetY=landscapeHeight(px,pz)+playerFloorOffset+jumpOffset,physicsZ=pz;bool physicsGrounded=false;
 if(physicsWorldMoveCharacter(moveVX,moveVZ,jumpRequested,.016f,&physicsX,&physicsFeetY,&physicsZ,&physicsGrounded)){
  px=std::max(-98.0f,std::min(98.0f,physicsX));pz=std::max(-98.0f,std::min(98.0f,physicsZ));
  playerFloorOffset=std::max(0.0f,physicsFeetY-landscapeHeight(px,pz));jumpOffset=0.0f;
 }
 jumpRequested=false;
 // Render a camera-following directional shadow map before the main color pass.
 V3 shadowCenter{px,landscapeHeight(px,pz)+1.0f,pz};
 V3 sunDirection=norm(V3{-.42f,.82f,.31f});
 V3 shadowEye{shadowCenter.x+sunDirection.x*110.0f,shadowCenter.y+sunDirection.y*110.0f,shadowCenter.z+sunDirection.z*110.0f};
 M4 lightVP=mul(ortho(-78.f,78.f,-78.f,78.f,1.f,230.f),look(shadowEye,shadowCenter,{0,1,0}));
 shadowMapBegin(viewportWidth,viewportHeight);
 landscapeDrawShadow(lightVP.v);
 drawWorldPropsShadow(lightVP);
 shadowMapEnd(viewportWidth,viewportHeight);
 landscapeSetShadow(lightVP.v,shadowMapTexture());
 glbSetShadowMap(lightVP.v,shadowMapTexture());if(cooldown>0)cooldown--;if(reloadTicks>0){--reloadTicks;hudReloadTicks.store(reloadTicks);if(reloadTicks==0){int n=std::min(30-ammo,reserveAmmo);ammo+=n;reserveAmmo-=n;hudAmmo.store(ammo);hudReserve.store(reserveAmmo);}}if(enemyAttackCooldown>0)enemyAttackCooldown--;if(healthRegenDelay>0)healthRegenDelay--;else if(playerHealth<100&&++healthRegenTick>=30){playerHealth++;hudHealth.store(playerHealth);healthRegenTick=0;}if(fireHeld&&cooldown==0&&reloadTicks==0)shoot();animClock+=.016f;weaponKick*=.72f;M4 proj=perspective((aimHeld&&!thirdPersonView)?.78f:1.18f,aspect,.08f,700);V3 playerEye{px,landscapeHeight(px,pz)+playerFloorOffset+(crouched?1.12f:1.65f),pz};playerEye.y+=jumpOffset;float renderPitch=std::min(1.25f,std::max(-1.25f,pitch+recoilKick));recoilKick*=.82f;V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};V3 eye=playerEye;V3 cameraTarget{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};cameraTarget={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}M4 vp=mul(proj,look(eye,cameraTarget,{0,1,0}));landscapeDraw(vp.v);drawWorldProps(vp,eye);float viewPos[3]={eye.x,eye.y,eye.z};
float walkBob=moving?sinf(animClock*12.f)*.025f:sinf(animClock*1.8f)*.006f;float sway=moving?sinf(animClock*6.f)*.014f:sinf(animClock*1.4f)*.003f;float reloadPhase=reloadTicks>0?1.f-(float)reloadTicks/72.f:0.f;float reloadDip=reloadTicks>0?sinf(reloadPhase*3.1415926f):0.f;// First-person weapon pass: camera-space transform, independent of player world position/yaw.
// Preserve the supplied M1911 asset basis: its muzzle is local -X, +Y is up, and -Z is right.
float gs=.22f;M4 weaponPose=mul(rotZ(sway*1.8f),rotX(-weaponKick*1.8f+reloadDip*.42f));M4 pistolBasis=ident();pistolBasis.v[0]=0.f;pistolBasis.v[1]=0.f;pistolBasis.v[2]=-gs;pistolBasis.v[4]=0.f;pistolBasis.v[5]=gs;pistolBasis.v[6]=0.f;pistolBasis.v[8]=gs;pistolBasis.v[9]=0.f;pistolBasis.v[10]=0.f;M4 pistolGun=mul(trans(.20f+sway,-.14f-walkBob-.07f*reloadDip,-.36f-weaponKick*.20f),mul(pistolBasis,weaponPose));if(!thirdPersonView){glClear(GL_DEPTH_BUFFER_BIT);glbSetShadowMap(nullptr,0);const float cameraOrigin[3]={0.f,0.f,0.f};glbDrawModel("m1911",proj.v,pistolGun.v,cameraOrigin,0.f,-1,true);}
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeTouch(JNIEnv*,jclass,jint id,jint action,jfloat x,jfloat y,jint w,jint h){updateTouch(id,action,x,y,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeReleaseTouches(JNIEnv*,jclass){clearTouches();}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeControl(JNIEnv*,jclass,jint control,jboolean down){hudControl(control,down==JNI_TRUE);}

extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetShotEventCount(JNIEnv*,jclass){return shotEvents.load();}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetReloadEventCount(JNIEnv*,jclass){return reloadEvents.load();}

extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStats(JNIEnv* env,jclass){jint values[5]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load()};jintArray out=env->NewIntArray(5);if(out)env->SetIntArrayRegion(out,0,5,values);return out;}
