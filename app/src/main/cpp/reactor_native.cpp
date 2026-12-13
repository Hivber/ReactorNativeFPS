#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <atomic>
#include "glb_models.h"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS",__VA_ARGS__)
static const char* VS=R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec3 aNormal;
uniform mat4 uMVP; uniform mat4 uModel; out vec3 vNormal; out vec3 vWorld;
void main(){vec4 w=uModel*vec4(aPos,1.0);vWorld=w.xyz;vNormal=mat3(uModel)*aNormal;gl_Position=uMVP*vec4(aPos,1.0);})";
static const char* FS=R"(#version 300 es
precision mediump float; in vec3 vNormal; in vec3 vWorld; uniform vec4 uColor; out vec4 fragColor;
void main(){vec3 n=normalize(vNormal);vec3 l=normalize(vec3(-.4,.8,.3));float d=max(dot(n,l),0.0);float fog=clamp((length(vWorld.xz)-12.0)/48.0,0.0,.72);vec3 c=uColor.rgb*(.30+.72*d);c=mix(c,vec3(.055,.085,.085),fog);fragColor=vec4(c,uColor.a);})";
struct M4{float v[16];}; struct V3{float x,y,z;};
static M4 ident(){M4 m{};m.v[0]=m.v[5]=m.v[10]=m.v[15]=1;return m;}
static M4 mul(M4 a,M4 b){M4 r{};for(int c=0;c<4;c++)for(int y=0;y<4;y++)for(int k=0;k<4;k++)r.v[c*4+y]+=a.v[k*4+y]*b.v[c*4+k];return r;}
static M4 trans(float x,float y,float z){M4 m=ident();m.v[12]=x;m.v[13]=y;m.v[14]=z;return m;}
static M4 scale(float x,float y,float z){M4 m=ident();m.v[0]=x;m.v[5]=y;m.v[10]=z;return m;}
static M4 perspective(float f,float a,float n,float z){M4 m{};float q=1/tanf(f*.5f);m.v[0]=q/a;m.v[5]=q;m.v[10]=(z+n)/(n-z);m.v[11]=-1;m.v[14]=2*z*n/(n-z);return m;}
static V3 norm(V3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return {a.x/l,a.y/l,a.z/l};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static M4 look(V3 e,V3 c,V3 up){V3 f=norm(sub(c,e)),s=norm(cross(f,up)),u=cross(s,f);M4 m=ident();m.v[0]=s.x;m.v[1]=u.x;m.v[2]=-f.x;m.v[4]=s.y;m.v[5]=u.y;m.v[6]=-f.y;m.v[8]=s.z;m.v[9]=u.z;m.v[10]=-f.z;m.v[12]=-(s.x*e.x+s.y*e.y+s.z*e.z);m.v[13]=-(u.x*e.x+u.y*e.y+u.z*e.z);m.v[14]=f.x*e.x+f.y*e.y+f.z*e.z;return m;}
static GLuint program=0,vao=0,vbo=0;static GLint lm,lo,lc;static float px=0,pz=13,yaw=0,pitch=0,aspect=1;static int ammo=30,reserveAmmo=120,kills=0;static std::atomic<int> hudAmmo{30},hudReserve{120},hudKills{0},hudHealth{100},hudReloadTicks{0};static int playerHealth=100,enemyAttackCooldown=0,healthRegenDelay=0,healthRegenTick=0;static bool moving=false,lookActive=false,fireHeld=false,hudFireHeld=false,aimHeld=false,crouched=false;static float joyX=0,joyY=0,lastX=0,lastY=0;static int cooldown=0;static bool pistolSelected=false;static float jumpOffset=0,jumpVelocity=0,recoilKick=0;static int reloadTicks=0;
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
 case 5: if(down&&ammo<30&&reserveAmmo>0&&reloadTicks==0){reloadTicks=72;hudReloadTicks.store(reloadTicks);}break;
 case 6: if(down)pistolSelected=!pistolSelected;break;
 default:break;
 }
}
struct Enemy{float x,z,y,phase;int hp;bool alive;};static Enemy enemies[5]={{-7,-8,1.4f,0,3,true},{7,-15,1.4f,1,3,true},{-5,-23,1.4f,2,3,true},{9,-29,1.4f,3,3,true},{0,2,1.4f,4,3,true}};
static float verts[]={
-.5f,-.5f,.5f,0,0,1,.5f,-.5f,.5f,0,0,1,.5f,.5f,.5f,0,0,1,-.5f,-.5f,.5f,0,0,1,.5f,.5f,.5f,0,0,1,-.5f,.5f,.5f,0,0,1,
.5f,-.5f,-.5f,0,0,-1,-.5f,-.5f,-.5f,0,0,-1,-.5f,.5f,-.5f,0,0,-1,.5f,-.5f,-.5f,0,0,-1,-.5f,.5f,-.5f,0,0,-1,.5f,.5f,-.5f,0,0,-1,
-.5f,.5f,.5f,-1,0,0,-.5f,.5f,-.5f,-1,0,0,-.5f,-.5f,-.5f,-1,0,0,-.5f,.5f,.5f,-1,0,0,-.5f,-.5f,-.5f,-1,0,0,-.5f,-.5f,.5f,-1,0,0,
.5f,.5f,-.5f,1,0,0,.5f,.5f,.5f,1,0,0,.5f,-.5f,.5f,1,0,0,.5f,.5f,-.5f,1,0,0,.5f,-.5f,.5f,1,0,0,.5f,-.5f,-.5f,1,0,0,
-.5f,.5f,-.5f,0,1,0,.5f,.5f,-.5f,0,1,0,.5f,.5f,.5f,0,1,0,-.5f,.5f,-.5f,0,1,0,.5f,.5f,.5f,0,1,0,-.5f,.5f,.5f,0,1,0,
-.5f,-.5f,.5f,0,-1,0,.5f,-.5f,.5f,0,-1,0,.5f,-.5f,-.5f,0,-1,0,-.5f,-.5f,.5f,0,-1,0,.5f,-.5f,-.5f,0,-1,0,-.5f,-.5f,-.5f,0,-1,0};
static GLuint sh(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,nullptr);glCompileShader(x);GLint ok=0;glGetShaderiv(x,GL_COMPILE_STATUS,&ok);if(!ok){char b[1024];glGetShaderInfoLog(x,1024,nullptr,b);LOGI("shader %s",b);}return x;}
static void draw(M4 vp,float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){glUseProgram(program);M4 model=mul(trans(x,y,z),scale(sx,sy,sz)),mvp=mul(vp,model);glUniformMatrix4fv(lm,1,GL_FALSE,mvp.v);glUniformMatrix4fv(lo,1,GL_FALSE,model.v);glUniform4f(lc,r,g,b,1);glDrawArrays(GL_TRIANGLES,0,36);}
static void shoot(){if(ammo<=0||cooldown>0)return;ammo--;hudAmmo.store(ammo);cooldown=8;recoilKick=std::min(.18f,recoilKick+(aimHeld?.004f:.012f));float shotPitch=pitch+recoilKick;float dx=-sinf(yaw)*cosf(shotPitch),dy=sinf(shotPitch),dz=-cosf(yaw)*cosf(shotPitch);for(auto&e:enemies){if(!e.alive)continue;float vx=e.x-px,vy=e.y-1.55f,vz=e.z-pz,t=vx*dx+vy*dy+vz*dz;if(t<0||t>38)continue;float qx=vx-dx*t,qy=vy-dy*t,qz=vz-dz*t;if(qx*qx+qy*qy+qz*qz<1.15f&&--e.hp<=0){e.alive=false;kills++;hudKills.store(kills);} }}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInit(JNIEnv*,jclass){glbReleaseModels();hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);GLuint a=sh(GL_VERTEX_SHADER,VS),b=sh(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);glDeleteShader(a);glDeleteShader(b);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok)LOGI("program link failed");lm=glGetUniformLocation(program,"uMVP");lo=glGetUniformLocation(program,"uModel");lc=glGetUniformLocation(program,"uColor");glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.065f,.07f,1);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadModel(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){if(!jname||!jdata)return JNI_FALSE;const char* name=env->GetStringUTFChars(jname,nullptr);jsize len=env->GetArrayLength(jdata);std::vector<unsigned char> bytes((size_t)len);env->GetByteArrayRegion(jdata,0,len,reinterpret_cast<jbyte*>(bytes.data()));bool ok=glbLoadModel(name,bytes.data(),bytes.size());env->ReleaseStringUTFChars(jname,name);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeResize(JNIEnv*,jclass,jint w,jint h){aspect=(float)w/(float)std::max(1,h);glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeFrame(JNIEnv*,jclass){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(!program)return;if(moving){float sp=crouched?.055f:.105f,fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);px+=(joyY*fx+joyX*rx)*sp;pz+=(joyY*fz+joyX*rz)*sp;px=std::max(-14.5f,std::min(14.5f,px));pz=std::max(-36.f,std::min(22.f,pz));}if(cooldown>0)cooldown--;if(reloadTicks>0){--reloadTicks;hudReloadTicks.store(reloadTicks);if(reloadTicks==0){int n=std::min(30-ammo,reserveAmmo);ammo+=n;reserveAmmo-=n;hudAmmo.store(ammo);hudReserve.store(reserveAmmo);}}if(enemyAttackCooldown>0)enemyAttackCooldown--;if(healthRegenDelay>0)healthRegenDelay--;else if(playerHealth<100&&++healthRegenTick>=30){playerHealth++;hudHealth.store(playerHealth);healthRegenTick=0;}if(fireHeld&&cooldown==0&&reloadTicks==0)shoot();if(jumpOffset>0||jumpVelocity>0){jumpOffset+=jumpVelocity;jumpVelocity-=.012f;if(jumpOffset<=0){jumpOffset=0;jumpVelocity=0;}}M4 proj=perspective(aimHeld?.78f:1.18f,aspect,.08f,100);V3 eye{px,crouched?1.12f:1.65f,pz};eye.y+=jumpOffset;float renderPitch=std::min(1.25f,std::max(-1.25f,pitch+recoilKick));recoilKick*=.82f;V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};M4 vp=mul(proj,look(eye,{eye.x+dir.x,eye.y+dir.y,eye.z+dir.z},{0,1,0}));glUseProgram(program);glBindVertexArray(vao);
draw(vp,0,-.35f,-7,34,.5f,62,.17f,.22f,.21f);draw(vp,0,9,-7,34,.4f,62,.08f,.12f,.12f);draw(vp,-17,4.3f,-7,.5f,9,62,.25f,.29f,.27f);draw(vp,17,4.3f,-7,.5f,9,62,.25f,.29f,.27f);draw(vp,0,4.3f,-38,34,9,.5f,.24f,.29f,.27f);
draw(vp,0,2.1f,-27,8.2f,4.8f,8.2f,.31f,.38f,.37f);draw(vp,0,4.8f,-27,6.4f,1,6.4f,.47f,.53f,.49f);draw(vp,0,5.5f,-27,4.4f,.45f,4.4f,.12f,.19f,.19f);
for(int z=-32;z<22;z+=8){draw(vp,0,7,(float)z,30,.22f,.22f,.43f,.49f,.46f);draw(vp,-10,6.6f,(float)z,.22f,1,.22f,.62f,.51f,.25f);draw(vp,10,6.6f,(float)z,.22f,1,.22f,.62f,.51f,.25f);}
for(int z=-18;z<19;z+=9)for(int x=-10;x<=10;x+=20){draw(vp,(float)x,1.5f,(float)z,3.2f,3,3.8f,.10f,.16f,.16f);draw(vp,(float)x,3.1f,(float)z,3.4f,.15f,4,.38f,.45f,.42f);draw(vp,(float)x,2.25f,z-1.94f,.9f,.12f,.05f,.13f,.85f,.62f);}
for(int z=-32;z<22;z+=7)draw(vp,0,.01f,(float)z,1,.04f,2,.86f,.58f,.12f);for(int z=-30;z<20;z+=12)draw(vp,0,8,(float)z,2,.1f,.45f,.55f,.83f,.72f);
float viewPos[3]={eye.x,eye.y,eye.z};for(auto&e:enemies)if(e.alive){e.phase+=.025f;float dx=px-e.x,dz=pz-e.z,dist=sqrtf(dx*dx+dz*dz);if(dist>1.65f){float step=std::min(.035f,dist-1.65f);e.x+=dx/dist*step;e.z+=dz/dist*step;}else if(enemyAttackCooldown<=0&&playerHealth>0){playerHealth=std::max(0,playerHealth-8);hudHealth.store(playerHealth);enemyAttackCooldown=48;healthRegenDelay=300;healthRegenTick=0;}float bob=sinf(e.phase)*.15f;M4 op=mul(trans(e.x,bob,e.z),scale(.72f,.72f,.72f));if(!glbDrawModel("operator",vp.v,op.v,viewPos)){draw(vp,e.x,e.y+bob,e.z,1,.85f,.9f,.26f,.48f,.45f);draw(vp,e.x,e.y+bob,e.z-.48f,.25f,.22f,.08f,1,.12f,.08f);}}
M4 crateA=mul(trans(-11.f,0.f,-10.f),scale(1.25f,1.25f,1.25f));M4 crateB=mul(trans(11.f,0.f,-21.f),scale(1.25f,1.25f,1.25f));glbDrawModel("crate",vp.v,crateA.v,viewPos);glbDrawModel("crate",vp.v,crateB.v,viewPos);
V3 right{cosf(yaw),0,-sinf(yaw)},back{-dir.x,-dir.y,-dir.z},up=norm(cross(back,right));V3 gunPos{eye.x+dir.x*.82f+right.x*.34f+up.x*(-.26f),eye.y+dir.y*.82f+right.y*.34f+up.y*(-.26f),eye.z+dir.z*.82f+right.z*.34f+up.z*(-.26f)};M4 gun=ident();float gs=pistolSelected?.82f:.86f;/* Source GLBs define +Z as the muzzle/front. Rotate the asset 180 degrees around local Y so +Z maps to camera forward (-Z at yaw=0); negate X as required to keep a right-handed basis. */gun.v[0]=-right.x*gs;gun.v[1]=-right.y*gs;gun.v[2]=-right.z*gs;gun.v[4]=up.x*gs;gun.v[5]=up.y*gs;gun.v[6]=up.z*gs;gun.v[8]=dir.x*gs;gun.v[9]=dir.y*gs;gun.v[10]=dir.z*gs;gun.v[12]=gunPos.x;gun.v[13]=gunPos.y;gun.v[14]=gunPos.z;if(!glbDrawModel(pistolSelected?"pistol":"rifle",vp.v,gun.v,viewPos)){float wx=gunPos.x,wy=gunPos.y,wz=gunPos.z;draw(vp,wx,wy,wz,.22f,.20f,.72f,.10f,.13f,.14f);draw(vp,wx,wy-.17f,wz+.13f,.14f,.27f,.20f,.04f,.055f,.055f);}}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeTouch(JNIEnv*,jclass,jint id,jint action,jfloat x,jfloat y,jint w,jint h){updateTouch(id,action,x,y,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeReleaseTouches(JNIEnv*,jclass){clearTouches();}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeControl(JNIEnv*,jclass,jint control,jboolean down){hudControl(control,down==JNI_TRUE);}

extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStats(JNIEnv* env,jclass){jint values[5]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load()};jintArray out=env->NewIntArray(5);if(out)env->SetIntArrayRegion(out,0,5,values);return out;}
