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
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS",__VA_ARGS__)
static const char* VS=R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec3 aNormal;
uniform mat4 uMVP; uniform mat4 uModel; out vec3 vNormal; out vec3 vWorld;
void main(){vec4 w=uModel*vec4(aPos,1.0);vWorld=w.xyz;vNormal=normalize(transpose(inverse(mat3(uModel)))*aNormal);gl_Position=uMVP*vec4(aPos,1.0);})";
static const char* FS=R"(#version 300 es
precision highp float;
in vec3 vNormal; in vec3 vWorld;
uniform vec4 uColor; uniform sampler2D uSurfaceBase; uniform sampler2D uSurfaceNormal; uniform sampler2D uSurfaceOrm;
uniform vec3 uCameraPos;
out vec4 fragColor;
vec3 mappedNormal(vec3 n,vec3 p,vec2 uv){
 vec3 q1=dFdx(p),q2=dFdy(p);vec2 st1=dFdx(uv),st2=dFdy(uv);
 vec3 T=normalize(q1*st2.y-q2*st1.y);vec3 B=normalize(-q1*st2.x+q2*st1.x);
 vec3 m=texture(uSurfaceNormal,uv).xyz*2.0-1.0;
 return normalize(mat3(T,B,n)*normalize(vec3(m.xy*.48,m.z)));
}
void main(){
 vec3 n=normalize(vNormal);vec3 w=vWorld*.62;
 vec3 blend=pow(abs(n),vec3(4.0));blend/=max(blend.x+blend.y+blend.z,.0001);
 vec2 uvX=w.zy,uvY=w.xz,uvZ=w.xy;
 vec3 base=texture(uSurfaceBase,uvX).rgb*blend.x+texture(uSurfaceBase,uvY).rgb*blend.y+texture(uSurfaceBase,uvZ).rgb*blend.z;
 vec3 orm=texture(uSurfaceOrm,uvX).rgb*blend.x+texture(uSurfaceOrm,uvY).rgb*blend.y+texture(uSurfaceOrm,uvZ).rgb*blend.z;
 vec3 nx=mappedNormal(n,vWorld,uvX),ny=mappedNormal(n,vWorld,uvY),nz=mappedNormal(n,vWorld,uvZ);
 n=normalize(nx*blend.x+ny*blend.y+nz*blend.z);
 vec3 albedo=uColor.rgb*mix(vec3(.72),base,.72);
 float ao=clamp(orm.r,.35,1.0),rough=clamp(orm.g,.12,1.0),metal=clamp(orm.b,0.0,1.0);
 vec3 l=normalize(vec3(-.4,.8,.3)),v=normalize(uCameraPos-vWorld),h=normalize(l+v);
 float ndl=max(dot(n,l),0.0),ndv=max(dot(n,v),.001),ndh=max(dot(n,h),0.0),vdh=max(dot(v,h),0.0);
 float a=rough*rough,a2=a*a,denom=ndh*ndh*(a2-1.0)+1.0;
 float D=a2/(3.14159265*denom*denom+.0001);
 float k=(rough+1.0)*(rough+1.0)/8.0;
 float Gv=ndv/(ndv*(1.0-k)+k),Gl=ndl/(ndl*(1.0-k)+k);
 vec3 F0=mix(vec3(.04),albedo,metal),F=F0+(1.0-F0)*pow(1.0-vdh,5.0);
 vec3 spec=(D*Gv*Gl*F)/(4.0*ndv*max(ndl,.001)+.001);
 vec3 diffuse=(1.0-F)*(1.0-metal)*albedo/3.14159265;
 vec3 color=albedo*(.12*ao)+((diffuse+spec)*ndl*2.1)*ao;
 float fog=clamp((length(vWorld.xz)-12.0)/48.0,0.0,.72);
 color=mix(color,vec3(.055,.085,.085),fog);
 color=color/(color+vec3(1.0));
 color=pow(max(color,vec3(0.0)),vec3(1.0/2.2));
 fragColor=vec4(color,uColor.a);
})";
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
    float haze=pow(1.0-abs(rd.y),5.0);
    sky=mix(sky,vec3(0.82,0.82,0.77),haze*0.16);
    fragColor=vec4(sky,1.0);
})";
static void createSkybox();
static void drawSkybox();
static GLuint surfaceBaseTex=0,surfaceNormalTex=0,surfaceOrmTex=0;
static GLint surfaceBaseLoc=-1,surfaceNormalLoc=-1,surfaceOrmLoc=-1,cameraLoc=-1;
static void createIndustrialSurfaceTextures(){
 if(surfaceBaseTex)glDeleteTextures(1,&surfaceBaseTex);if(surfaceNormalTex)glDeleteTextures(1,&surfaceNormalTex);if(surfaceOrmTex)glDeleteTextures(1,&surfaceOrmTex);
 const int size=1024;std::vector<unsigned char> base(size*size*4),normal(size*size*4),orm(size*size*4);std::vector<float> height(size*size);
 auto idx=[&](int x,int y){return (y&(size-1))*size+(x&(size-1));};
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  float seam=((x%128)<3||(y%128)<3)?-.24f:0.f;
  float groove=((x%128)<7||(y%128)<7)?-.075f:0.f;
  float micro=.5f+.25f*sinf(x*1.91f+y*2.37f)+.15f*cosf(y*3.73f-x*2.11f)+.10f*sinf((x-y)*6.17f);float grain=.030f*sinf(x*.173f+y*.031f)+.022f*cosf(y*.231f-x*.017f)+.014f*sinf((x+y)*.47f)+.012f*cosf(x*.071f-y*.093f)+.018f*(micro-.5f);
  float bolt=0.f;int bx=x%128,by=y%128;if((bx-14)*(bx-14)+(by-14)*(by-14)<15)bolt=.13f;
  float h=.075f*sinf(x*.055f)+.045f*cosf(y*.08f)+.025f*sinf((x+y)*.21f)+.012f*sinf(x*.83f+y*.67f)+.008f*cosf(x*1.31f-y*.91f)+seam*.8f+bolt;
  height[idx(x,y)]=h;
  float v=std::max(.18f,std::min(.82f,.47f+grain+seam+groove+bolt));
  size_t o=(size_t)idx(x,y)*4;base[o]=(unsigned char)(v*255);base[o+1]=(unsigned char)(std::max(.0f,std::min(1.f,v*1.035f))*255);base[o+2]=(unsigned char)(std::max(.0f,std::min(1.f,v*1.02f))*255);base[o+3]=255;
  float edge=std::max(std::fabs(seam),std::fabs(groove));float ao=std::max(.48f,1.f-edge*.95f-(bolt>0.f?.12f:0.f));float rough=std::max(.18f,std::min(.96f,.57f+std::fabs(grain)*1.8f+(groove<0.f?.13f:0.f)-(bolt>0.f?.19f:0.f)));float metal=bolt>0.f?.96f:.78f;orm[o]=(unsigned char)(ao*255);orm[o+1]=(unsigned char)(rough*255);orm[o+2]=(unsigned char)(metal*255);orm[o+3]=255;
 }
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  float dx=(height[idx(x+1,y)]-height[idx(x-1,y)])*2.8f,dy=(height[idx(x,y+1)]-height[idx(x,y-1)])*2.8f;
  float nx=-dx,ny=-dy,nz=1.f,inv=1.f/sqrtf(nx*nx+ny*ny+nz*nz);nx*=inv;ny*=inv;nz*=inv;
  size_t o=(size_t)idx(x,y)*4;normal[o]=(unsigned char)((nx*.5f+.5f)*255);normal[o+1]=(unsigned char)((ny*.5f+.5f)*255);normal[o+2]=(unsigned char)((nz*.5f+.5f)*255);normal[o+3]=255;
 }
 glGenTextures(1,&surfaceBaseTex);glBindTexture(GL_TEXTURE_2D,surfaceBaseTex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,base.data());glGenerateMipmap(GL_TEXTURE_2D);
 glGenTextures(1,&surfaceNormalTex);glBindTexture(GL_TEXTURE_2D,surfaceNormalTex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,normal.data());glGenerateMipmap(GL_TEXTURE_2D);
 glGenTextures(1,&surfaceOrmTex);glBindTexture(GL_TEXTURE_2D,surfaceOrmTex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,orm.data());glGenerateMipmap(GL_TEXTURE_2D);
 LOGI("generated 1024x1024 detailed industrial albedo, tangent-space normal and packed AO-roughness-metallic maps");
}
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
static GLuint program=0,vao=0,vbo=0;static GLint lm,lo,lc;static float px=0,pz=13,yaw=0,pitch=0,aspect=1;static int ammo=30,reserveAmmo=120,kills=0;static std::atomic<int> hudAmmo{30},hudReserve{120},hudKills{0},hudHealth{100},hudReloadTicks{0};static int playerHealth=100,enemyAttackCooldown=0,healthRegenDelay=0,healthRegenTick=0;static bool moving=false,lookActive=false,fireHeld=false,hudFireHeld=false,aimHeld=false,crouched=false;static float joyX=0,joyY=0,lastX=0,lastY=0;static int cooldown=0;static std::atomic<int> shotEvents{0},reloadEvents{0};static bool pistolSelected=true;static float jumpOffset=0,jumpVelocity=0,recoilKick=0,weaponKick=0,animClock=0;static int reloadTicks=0;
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
 default:break;
 }
}

static float verts[]={
-.5f,-.5f,.5f,0,0,1,.5f,-.5f,.5f,0,0,1,.5f,.5f,.5f,0,0,1,-.5f,-.5f,.5f,0,0,1,.5f,.5f,.5f,0,0,1,-.5f,.5f,.5f,0,0,1,
.5f,-.5f,-.5f,0,0,-1,-.5f,-.5f,-.5f,0,0,-1,-.5f,.5f,-.5f,0,0,-1,.5f,-.5f,-.5f,0,0,-1,-.5f,.5f,-.5f,0,0,-1,.5f,.5f,-.5f,0,0,-1,
-.5f,.5f,.5f,-1,0,0,-.5f,.5f,-.5f,-1,0,0,-.5f,-.5f,-.5f,-1,0,0,-.5f,.5f,.5f,-1,0,0,-.5f,-.5f,-.5f,-1,0,0,-.5f,-.5f,.5f,-1,0,0,
.5f,.5f,-.5f,1,0,0,.5f,.5f,.5f,1,0,0,.5f,-.5f,.5f,1,0,0,.5f,.5f,-.5f,1,0,0,.5f,-.5f,.5f,1,0,0,.5f,-.5f,-.5f,1,0,0,
-.5f,.5f,-.5f,0,1,0,.5f,.5f,-.5f,0,1,0,.5f,.5f,.5f,0,1,0,-.5f,.5f,-.5f,0,1,0,.5f,.5f,.5f,0,1,0,-.5f,.5f,.5f,0,1,0,
-.5f,-.5f,.5f,0,-1,0,.5f,-.5f,.5f,0,-1,0,.5f,-.5f,-.5f,0,-1,0,-.5f,-.5f,.5f,0,-1,0,.5f,-.5f,-.5f,0,-1,0,-.5f,-.5f,-.5f,0,-1,0};
static GLuint sh(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,nullptr);glCompileShader(x);GLint ok=0;glGetShaderiv(x,GL_COMPILE_STATUS,&ok);if(!ok){char b[1024];glGetShaderInfoLog(x,1024,nullptr,b);LOGI("shader %s",b);}return x;}
static void createSkybox(){GLuint vs=sh(GL_VERTEX_SHADER,SKY_VS),fs=sh(GL_FRAGMENT_SHADER,SKY_FS);skyProgram=glCreateProgram();glAttachShader(skyProgram,vs);glAttachShader(skyProgram,fs);glLinkProgram(skyProgram);glDeleteShader(vs);glDeleteShader(fs);GLint ok=0;glGetProgramiv(skyProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(skyProgram,sizeof(log),nullptr,log);LOGI("skybox link: %s",log);glDeleteProgram(skyProgram);skyProgram=0;return;}skyPitchLoc=glGetUniformLocation(skyProgram,"uPitch");skyYawLoc=glGetUniformLocation(skyProgram,"uYaw");skyAspectLoc=glGetUniformLocation(skyProgram,"uAspect");skyFovLoc=glGetUniformLocation(skyProgram,"uFov");skyHdriLoc=glGetUniformLocation(skyProgram,"uHdri");skyUseHdriLoc=glGetUniformLocation(skyProgram,"uUseHdri");}
static void drawSkybox(){if(!skyProgram)return;glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glUseProgram(skyProgram);glUniform1f(skyPitchLoc,pitch);glUniform1f(skyYawLoc,yaw);glUniform1f(skyAspectLoc,aspect);glUniform1f(skyFovLoc,aimHeld?.78f:1.18f);GLuint hdri=landscapeSkyTexture();glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,hdri);glUniform1i(skyHdriLoc,5);glUniform1i(skyUseHdriLoc,hdri?1:0);glDrawArrays(GL_TRIANGLES,0,3);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);}
static void draw(M4 vp,float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){glUseProgram(program);M4 model=mul(trans(x,y,z),scale(sx,sy,sz)),mvp=mul(vp,model);glUniformMatrix4fv(lm,1,GL_FALSE,mvp.v);glUniformMatrix4fv(lo,1,GL_FALSE,model.v);glUniform4f(lc,r,g,b,1);glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,36);}
static GLuint pipeVao=0,pipeVbo=0,pipeEbo=0;static GLsizei pipeIndexCount=0;
static void createCylinderMesh(){const int seg=32;std::vector<float> v;std::vector<unsigned short> ix;for(int i=0;i<=seg;i++){float a=6.2831853f*i/seg,x=cosf(a)*.5f,z=sinf(a)*.5f;v.insert(v.end(),{x,-.5f,z,x*2.f,0,z*2.f,x,.5f,z,x*2.f,0,z*2.f});}for(int i=0;i<seg;i++){unsigned short b=(unsigned short)(i*2),t=(unsigned short)(b+1),bn=(unsigned short)(b+2),tn=(unsigned short)(b+3);ix.insert(ix.end(),{b,t,tn,b,tn,bn});}unsigned short bottomCenter=(unsigned short)(v.size()/6);v.insert(v.end(),{0,-.5f,0,0,-1,0});unsigned short topCenter=(unsigned short)(bottomCenter+1);v.insert(v.end(),{0,.5f,0,0,1,0});unsigned short bottomRing=(unsigned short)(v.size()/6);for(int i=0;i<seg;i++){float a=6.2831853f*i/seg,x=cosf(a)*.5f,z=sinf(a)*.5f;v.insert(v.end(),{x,-.5f,z,0,-1,0});}unsigned short topRing=(unsigned short)(v.size()/6);for(int i=0;i<seg;i++){float a=6.2831853f*i/seg,x=cosf(a)*.5f,z=sinf(a)*.5f;v.insert(v.end(),{x,.5f,z,0,1,0});}for(int i=0;i<seg;i++){unsigned short n=(unsigned short)((i+1)%seg);ix.insert(ix.end(),{bottomCenter,(unsigned short)(bottomRing+i),(unsigned short)(bottomRing+n),topCenter,(unsigned short)(topRing+n),(unsigned short)(topRing+i)});}pipeIndexCount=(GLsizei)ix.size();glGenVertexArrays(1,&pipeVao);glBindVertexArray(pipeVao);glGenBuffers(1,&pipeVbo);glBindBuffer(GL_ARRAY_BUFFER,pipeVbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);glGenBuffers(1,&pipeEbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,pipeEbo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*sizeof(unsigned short),ix.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));}
static void bindIndustrialMaterial(){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,surfaceBaseTex);glUniform1i(surfaceBaseLoc,0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,surfaceNormalTex);glUniform1i(surfaceNormalLoc,1);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,surfaceOrmTex);glUniform1i(surfaceOrmLoc,2);}
static void drawCylinder(M4 vp,M4 model,float r,float g,float b){M4 mvp=mul(vp,model);glUseProgram(program);glUniformMatrix4fv(lm,1,GL_FALSE,mvp.v);glUniformMatrix4fv(lo,1,GL_FALSE,model.v);glUniform4f(lc,r,g,b,1);bindIndustrialMaterial();glBindVertexArray(pipeVao);glDrawElements(GL_TRIANGLES,pipeIndexCount,GL_UNSIGNED_SHORT,0);}
static void drawPart(M4 vp,M4 world,float r,float g,float b){glUseProgram(program);M4 mvp=mul(vp,world);glUniformMatrix4fv(lm,1,GL_FALSE,mvp.v);glUniformMatrix4fv(lo,1,GL_FALSE,world.v);glUniform4f(lc,r,g,b,1);bindIndustrialMaterial();glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,36);}
struct WorldProp{int modelIndex;float x,z,yaw,scale;};
struct PropModelInfo{const char* name;float targetHeight,centerX,centerZ,minY,baseScale;bool ready;};
static PropModelInfo propModelInfo[3]={{"barrel",1.25f,0,0,0,1,false},{"ammo_box",.62f,0,0,0,1,false},{"treasure_chest",.82f,0,0,0,1,false}};
static std::vector<WorldProp> worldProps;
static uint64_t activeWorldSeed=0;
static uint64_t nextPropRandom(uint64_t& state){if(state==0)state=0x9e3779b97f4a7c15ULL;state^=state>>12;state^=state<<25;state^=state>>27;return state*2685821657736338717ULL;}
static float propRandom01(uint64_t& state){return (float)((nextPropRandom(state)>>40)&0xffffffu)/16777216.0f;}
static float propRange(uint64_t& state,float lo,float hi){return lo+(hi-lo)*propRandom01(state);}
static void preparePropModels(){
 for(auto& info:propModelInfo){
  GLBColliderBox boxes[64];int count=glbGetModelColliderBoxes(info.name,boxes,64);if(count<=0){info.ready=false;LOGI("world prop model bounds unavailable: %s",info.name);continue;}
  float minX=1e30f,maxX=-1e30f,minY=1e30f,maxY=-1e30f,minZ=1e30f,maxZ=-1e30f;
  for(int i=0;i<std::min(count,64);i++){minX=std::min(minX,boxes[i].minX);maxX=std::max(maxX,boxes[i].maxX);minY=std::min(minY,boxes[i].minY);maxY=std::max(maxY,boxes[i].maxY);minZ=std::min(minZ,boxes[i].minZ);maxZ=std::max(maxZ,boxes[i].maxZ);}
  float height=maxY-minY;if(!(height>.001f)||!std::isfinite(height)){info.ready=false;LOGI("world prop model has invalid bounds: %s",info.name);continue;}
  info.centerX=(minX+maxX)*.5f;info.centerZ=(minZ+maxZ)*.5f;info.minY=minY;info.baseScale=info.targetHeight/height;info.ready=true;
  LOGI("world prop model ready: %s height=%.3f scale=%.4f",info.name,height,info.baseScale);
 }
}
static void addPropRegion(uint64_t& rng,int modelIndex,int amount,float minX,float maxX,float minZ,float maxZ){
 if(modelIndex<0||modelIndex>=3||!propModelInfo[modelIndex].ready)return;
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
 // Industrial service zone: barrels around the perimeter, clear of the spawn and main structure.
 addPropRegion(rng,0,8,-34.f,34.f,-45.f,-18.f);
 // Military/supply outposts on both sides of the island.
 addPropRegion(rng,1,4,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,1,4,20.f,35.f,20.f,48.f);
 // Rare exploration containers are deliberately sparse because this source model is high-poly.
 addPropRegion(rng,2,1,-26.f,-20.f,30.f,40.f);
 addPropRegion(rng,2,1,20.f,26.f,30.f,40.f);
 LOGI("world props generated: seed=%llu instances=%zu",static_cast<unsigned long long>(seed),worldProps.size());
}
static void drawWorldProps(M4 vp,V3 eye){
 const float viewPos[3]={eye.x,eye.y,eye.z};
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready)continue;
  float dx=prop.x-eye.x,dz=prop.z-eye.z;float maxDistance=prop.modelIndex==2?52.f:92.f;
  if(dx*dx+dz*dz>maxDistance*maxDistance)continue;
  float s=info.baseScale*prop.scale;
  M4 local=trans(-info.centerX,-info.minY,-info.centerZ);
  M4 world=mul(trans(prop.x,landscapeHeight(prop.x,prop.z),prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));
  glbDrawModel(info.name,vp.v,world.v,viewPos,0.f,-1,true);
 }
}


// Detailed first-person handgun and animated arms. All pieces share the camera-aligned viewmodel basis.
static void drawFirstPersonHands(M4 vp,M4 gun,float sway,float walkBob,float reloadDip,float kick){
 auto part=[&](float x,float y,float z,float sx,float sy,float sz,float r,float g,float b,float rz=0.f,float rx=0.f){drawPart(vp,mul(gun,trs(x,y,z,rx,0,rz,sx,sy,sz)),r,g,b);};
 // Arms and gloves only; firearm geometry comes exclusively from the supplied M1911 GLB.
 // Forearms, gloves and support hand; subtle gait and a pronounced reload wrist dip.
 float armBob=walkBob*1.6f, wrist=reloadDip*.42f-kick*.22f;
 part(-.40f,-.18f,-.43f,.27f,.28f,.68f,.18f,.205f,.18f, sway*.8f,wrist);
 part(.38f,-.19f,-.38f,.27f,.28f,.62f,.18f,.205f,.18f,-sway*.6f,-wrist*.6f);
 part(-.25f,-.035f,.015f,.27f,.17f,.30f,.16f,.17f,.145f,sway*.6f,wrist);
 part(.20f,-.02f,.04f,.25f,.17f,.29f,.16f,.17f,.145f,-sway*.5f,-wrist*.6f);
 part(-.20f,-.02f,.12f,.16f,.12f,.22f,.11f,.12f,.105f);
 part(.16f,-.01f,.16f,.16f,.12f,.22f,.11f,.12f,.105f);
 // Reload motion visibly pulls the support hand down and away from the magazine.
 if(reloadDip>.02f){
  part(-.43f,-.30f,-.02f-reloadDip*.22f,.22f,.16f,.23f,.15f,.16f,.14f,-.22f);
 }
}
static M4 limb(M4 root,float px,float py,float pz,float angle,float length,float width,float depth){return mul(root,mul(trans(px,py,pz),mul(rotX(angle),mul(trans(0,-length*.5f,0),scale(width,length,depth)))));}
static void drawOperator(M4 vp,float x,float z,float phase,float facing,bool walking,float attack){
 M4 root=mul(trans(x,0,z),rotY(facing));float gait=walking?sinf(phase)*.62f:0.f,armSwing=-gait*.72f;
 M4 leftLeg=limb(root,-.17f,1.02f,0,gait,.55f,.22f,.25f),rightLeg=limb(root,.17f,1.02f,0,-gait,.55f,.22f,.25f);
 drawPart(vp,leftLeg,.20f,.25f,.20f);drawPart(vp,rightLeg,.20f,.25f,.20f);
 drawPart(vp,mul(leftLeg,mul(trans(0,-.34f,-.015f),scale(1.08f,.22f,1.16f))),.12f,.15f,.14f);
 drawPart(vp,mul(rightLeg,mul(trans(0,-.34f,-.015f),scale(1.08f,.22f,1.16f))),.12f,.15f,.14f);
 drawPart(vp,mul(root,trs(-.17f,.14f,-.10f,0,0,0,.28f,.20f,.43f)),.055f,.065f,.065f);
 drawPart(vp,mul(root,trs(.17f,.14f,-.10f,0,0,0,.28f,.20f,.43f)),.055f,.065f,.065f);
 drawPart(vp,mul(root,trs(0,1.48f,0,0,0,0,.63f,.78f,.34f)),.19f,.24f,.20f);
 drawPart(vp,mul(root,trs(0,1.52f,-.19f,0,0,0,.49f,.58f,.10f)),.10f,.13f,.12f);
 drawPart(vp,mul(root,trs(0,1.53f,-.25f,0,0,0,.31f,.36f,.035f)),.24f,.28f,.24f);
 drawPart(vp,mul(root,trs(0,1.55f,.22f,0,0,0,.39f,.58f,.25f)),.12f,.16f,.14f);
 for(int side=-1;side<=1;side+=2){
  drawPart(vp,mul(root,trs(side*.34f,1.78f,0,0,0,0,.27f,.27f,.30f)),.23f,.27f,.22f);
  drawPart(vp,mul(root,trs(side*.24f,1.34f,-.255f,0,0,0,.15f,.19f,.06f)),.07f,.085f,.08f);
  drawPart(vp,mul(root,trs(side*.24f,1.08f,-.255f,0,0,0,.15f,.16f,.06f)),.07f,.085f,.08f);
 }
 float aimPose=attack>.01f?-.52f:0.f;
 M4 lu=limb(root,-.43f,1.78f,0,armSwing+aimPose,.43f,.19f,.21f),ru=limb(root,.43f,1.78f,0,-armSwing+aimPose,.43f,.19f,.21f);
 drawPart(vp,lu,.20f,.25f,.20f);drawPart(vp,ru,.20f,.25f,.20f);
 M4 lf=limb(root,-.44f,1.36f,-.01f,armSwing*.35f+.12f,.39f,.16f,.18f),rf=limb(root,.44f,1.36f,-.01f,-armSwing*.35f+.12f,.39f,.16f,.18f);
 drawPart(vp,lf,.16f,.20f,.17f);drawPart(vp,rf,.16f,.20f,.17f);
 drawPart(vp,mul(root,trs(-.44f,1.12f,-.025f,0,0,0,.17f,.13f,.18f)),.045f,.05f,.05f);
 drawPart(vp,mul(root,trs(.44f,1.12f,-.025f,0,0,0,.17f,.13f,.18f)),.045f,.05f,.05f);
 drawPart(vp,mul(root,trs(0,1.99f,0,0,0,0,.19f,.18f,.19f)),.36f,.29f,.22f);
 drawPart(vp,mul(root,trs(0,2.20f,0,0,0,0,.40f,.35f,.36f)),.18f,.23f,.19f);
 drawPart(vp,mul(root,trs(0,2.30f,-.035f,0,0,0,.43f,.13f,.39f)),.11f,.15f,.13f);
 drawPart(vp,mul(root,trs(0,2.20f,-.185f,0,0,0,.27f,.12f,.035f)),.055f,.12f,.13f);
 drawPart(vp,mul(root,trs(-.205f,2.15f,0,0,0,0,.07f,.14f,.16f)),.09f,.10f,.09f);
 drawPart(vp,mul(root,trs(.205f,2.15f,0,0,0,0,.07f,.14f,.16f)),.09f,.10f,.09f);
}
static bool collidesAt(float x,float z){
 const float radius=.42f;
 if(x < -244.f+radius || x > 244.f-radius || z < -149.f+radius || z > 149.f-radius)return true;
 return false;
}
static void movePlayer(float dx,float dz){
 float nx=px+dx,nz=pz+dz;
 if(!collidesAt(nx,pz))px=nx;
 if(!collidesAt(px,nz))pz=nz;
}
static void shoot(){if(ammo<=0||cooldown>0)return;ammo--;hudAmmo.store(ammo);cooldown=8;recoilKick=std::min(.18f,recoilKick+(aimHeld?.004f:.012f));weaponKick=std::min(.22f,weaponKick+.075f);shotEvents.fetch_add(1);float shotPitch=pitch+recoilKick;float dx=-sinf(yaw)*cosf(shotPitch),dy=sinf(shotPitch),dz=-cosf(yaw)*cosf(shotPitch);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadLandscapeTexture(JNIEnv* env,jclass,jstring name,jbyteArray data){if(!name||!data)return JNI_FALSE;const char* key=env->GetStringUTFChars(name,nullptr);jsize n=env->GetArrayLength(data);jbyte* bytes=env->GetByteArrayElements(data,nullptr);bool ok=landscapeLoadTexture(key,reinterpret_cast<const unsigned char*>(bytes),(size_t)n);env->ReleaseByteArrayElements(data,bytes,JNI_ABORT);env->ReleaseStringUTFChars(name,key);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInit(JNIEnv*,jclass){glbReleaseModels();worldProps.clear();hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);GLuint a=sh(GL_VERTEX_SHADER,VS),b=sh(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);glDeleteShader(a);glDeleteShader(b);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok)LOGI("program link failed");lm=glGetUniformLocation(program,"uMVP");lo=glGetUniformLocation(program,"uModel");lc=glGetUniformLocation(program,"uColor");surfaceBaseLoc=glGetUniformLocation(program,"uSurfaceBase");surfaceNormalLoc=glGetUniformLocation(program,"uSurfaceNormal");surfaceOrmLoc=glGetUniformLocation(program,"uSurfaceOrm");cameraLoc=glGetUniformLocation(program,"uCameraPos");createIndustrialSurfaceTextures();landscapeInit();createSkybox();glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));createCylinderMesh();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.065f,.07f,1);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadModel(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){if(!jname||!jdata)return JNI_FALSE;const char* name=env->GetStringUTFChars(jname,nullptr);jsize len=env->GetArrayLength(jdata);std::vector<unsigned char> bytes((size_t)len);env->GetByteArrayRegion(jdata,0,len,reinterpret_cast<jbyte*>(bytes.data()));bool ok=glbLoadModel(name,bytes.data(),bytes.size());env->ReleaseStringUTFChars(jname,name);return ok?JNI_TRUE:JNI_FALSE;}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetWorldSeed(JNIEnv*,jclass,jlong seed){activeWorldSeed=static_cast<uint64_t>(seed);if(activeWorldSeed==0)activeWorldSeed=0x4d595df4d0f33173ULL;generateWorldProps(activeWorldSeed);}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeResize(JNIEnv*,jclass,jint w,jint h){aspect=(float)w/(float)std::max(1,h);glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeFrame(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(!program)return;drawSkybox();if(moving){float sp=crouched?.055f:.105f,fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);movePlayer((joyY*fx+joyX*rx)*sp,(joyY*fz+joyX*rz)*sp);}if(cooldown>0)cooldown--;if(reloadTicks>0){--reloadTicks;hudReloadTicks.store(reloadTicks);if(reloadTicks==0){int n=std::min(30-ammo,reserveAmmo);ammo+=n;reserveAmmo-=n;hudAmmo.store(ammo);hudReserve.store(reserveAmmo);}}if(enemyAttackCooldown>0)enemyAttackCooldown--;if(healthRegenDelay>0)healthRegenDelay--;else if(playerHealth<100&&++healthRegenTick>=30){playerHealth++;hudHealth.store(playerHealth);healthRegenTick=0;}if(fireHeld&&cooldown==0&&reloadTicks==0)shoot();animClock+=.016f;weaponKick*=.72f;if(jumpOffset>0||jumpVelocity>0){jumpOffset+=jumpVelocity;jumpVelocity-=.012f;if(jumpOffset<=0){jumpOffset=0;jumpVelocity=0;}}M4 proj=perspective(aimHeld?.78f:1.18f,aspect,.08f,700);V3 eye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f),pz};eye.y+=jumpOffset;float renderPitch=std::min(1.25f,std::max(-1.25f,pitch+recoilKick));recoilKick*=.82f;V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};M4 vp=mul(proj,look(eye,{eye.x+dir.x,eye.y+dir.y,eye.z+dir.z},{0,1,0}));float terrainCamera[3]={eye.x,eye.y,eye.z};landscapeDraw(vp.v,terrainCamera);drawWorldProps(vp,eye);glUseProgram(program);glUniform3f(cameraLoc,eye.x,eye.y,eye.z);glBindVertexArray(vao);
float viewPos[3]={eye.x,eye.y,eye.z};
float walkBob=moving?sinf(animClock*12.f)*.025f:sinf(animClock*1.8f)*.006f;float sway=moving?sinf(animClock*6.f)*.014f:sinf(animClock*1.4f)*.003f;float reloadPhase=reloadTicks>0?1.f-(float)reloadTicks/72.f:0.f;float reloadDip=reloadTicks>0?sinf(reloadPhase*3.1415926f):0.f;V3 right{cosf(yaw),0,-sinf(yaw)},back{-dir.x,-dir.y,-dir.z},up=norm(cross(back,right));V3 gunPos{eye.x+dir.x*(.60f+weaponKick*.42f)+right.x*(.27f+sway)+up.x*(-.22f-walkBob-.10f*reloadDip),eye.y+dir.y*(.60f+weaponKick*.42f)+right.y*(.27f+sway)+up.y*(-.22f-walkBob-.10f*reloadDip),eye.z+dir.z*(.60f+weaponKick*.42f)+right.z*(.27f+sway)+up.z*(-.22f-walkBob-.10f*reloadDip)};float gs=.62f;M4 weaponPose=mul(rotZ(sway*1.8f),rotX(-weaponKick*1.8f+reloadDip*.42f));/* The only equipped firearm is the user-provided M1911 GLB. */M4 pistolBasis=ident();pistolBasis.v[0]=dir.x*gs;pistolBasis.v[1]=dir.y*gs;pistolBasis.v[2]=dir.z*gs;pistolBasis.v[4]=-up.x*gs;pistolBasis.v[5]=-up.y*gs;pistolBasis.v[6]=-up.z*gs;pistolBasis.v[8]=-right.x*gs;pistolBasis.v[9]=-right.y*gs;pistolBasis.v[10]=-right.z*gs;M4 pistolGun=mul(trans(gunPos.x,gunPos.y,gunPos.z),mul(pistolBasis,weaponPose));glbDrawModel("m1911",vp.v,pistolGun.v,viewPos,0.f,-1,true);drawFirstPersonHands(vp,pistolGun,sway,walkBob,reloadDip,weaponKick);
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeTouch(JNIEnv*,jclass,jint id,jint action,jfloat x,jfloat y,jint w,jint h){updateTouch(id,action,x,y,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeReleaseTouches(JNIEnv*,jclass){clearTouches();}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeControl(JNIEnv*,jclass,jint control,jboolean down){hudControl(control,down==JNI_TRUE);}

extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetShotEventCount(JNIEnv*,jclass){return shotEvents.load();}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetReloadEventCount(JNIEnv*,jclass){return reloadEvents.load();}

extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStats(JNIEnv* env,jclass){jint values[5]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load()};jintArray out=env->NewIntArray(5);if(out)env->SetIntArrayRegion(out,0,5,values);return out;}
