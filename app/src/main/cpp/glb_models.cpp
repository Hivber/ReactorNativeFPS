#define CGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "cgltf.h"
#include "stb_image.h"
#include "glb_models.h"
#include "vrm_loader.h"
#include <array>
#include <android/log.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <cstring>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <cmath>
#include <chrono>
#include <cstdint>
#define GLBLOG(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS-GLB",__VA_ARGS__)
struct GLBVertex{float p[3];float n[3];float uv[2];float color[4]={1,1,1,1};unsigned short joints[4]{};float weights[4]{};};
struct GLBPrimitive{GLuint vao=0,vbo=0,ebo=0;GLsizei count=0;int node=-1,skin=-1,meshIndex=-1,materialIndex=-1;std::vector<GLBVertex> sourceVertices;float color[4]={1,1,1,1};float metallic=0.f,roughness=1.f,normalScale=1.f,alphaCutoff=.5f,aoStrength=1.f;int alphaMode=0;bool doubleSided=false;GLuint baseTex=0,mrTex=0,normalTex=0,aoTex=0;std::vector<std::array<std::vector<float>,2>> morphTargets;bool useMtoon=false;float toony=.9f,shift=0.f,shadeColor[3]={.5f,.5f,.5f},rimPower=5.f,rimLift=0.f;};
struct GLBNode{int parent=-1;float t[3]={0,0,0},q[4]={0,0,0,1},s[3]={1,1,1};bool hasMatrix=false;float matrix[16]{};};
struct GLBAnimChannel{int node=-1,path=0,interpolation=0,components=3;bool cubic=false;std::vector<float> times,values;};
struct GLBClip{std::string name;float duration=0;std::vector<GLBAnimChannel> channels;};
struct GLBSkin{std::vector<int> joints;std::vector<float> inverseBind;};
struct SpringState{float current[3]={0,0,0};float previous[3]={0,0,0};float lastOrigin[3]={0,0,0};float lastWorldRotation[4]={0,0,0,1};bool initialized=false;};
struct GLBModel{std::vector<GLBPrimitive> parts;std::vector<GLBNode> nodes;std::vector<GLBSkin> skins;std::vector<GLBClip> clips;VRMInfo vrm;std::unordered_map<std::string,float> expressionWeights;std::vector<GLBNode> externalPose;bool externalPoseActive=false;std::vector<std::vector<SpringState>> springStates;std::chrono::steady_clock::time_point lastSpringUpdate{};bool springClockInitialized=false;};
static std::unordered_map<std::string,GLBModel> gModels;
static std::unordered_map<std::string,GLuint> gTextureCache;
static GLuint gProgram=0,gDepthProgram=0,gShadowTexture=0,gEnvironmentTexture=0;static float gShadowMatrix[16]{};static bool gShadowEnabled=false;static GLint gMvp=-1,gModel=-1,gColor=-1,gMetallic=-1,gRoughness=-1,gViewPos=-1,gBaseTex=-1,gMrTex=-1,gNormalTex=-1,gHasBase=-1,gHasMr=-1,gHasNormal=-1,gNormalScale=-1,gUseMtoon=-1,gToony=-1,gShift=-1,gShadeColor=-1,gRimPower=-1,gRimLift=-1,gUvScale=-1,gUvOffset=-1,gAlphaMode=-1,gAlphaCutoff=-1,gLightVP=-1,gShadowMapLoc=-1,gHasShadow=-1,gEnvironmentLoc=-1,gHasEnvironment=-1,gAoTex=-1,gHasAo=-1,gAoStrength=-1;
static const char* GVS=R"(#version 300 es
layout(location=0) in vec3 aPos;layout(location=1) in vec3 aNormal;layout(location=2) in vec2 aUV;layout(location=3) in vec4 aColor;
uniform mat4 uMVP;uniform mat4 uModel;out vec3 vNormal;out vec3 vWorld;out vec2 vUV;out vec4 vColor;out vec4 vShadowCoord;uniform mat4 uLightVP;
void main(){vec4 w=uModel*vec4(aPos,1.0);vWorld=w.xyz;vNormal=transpose(inverse(mat3(uModel)))*aNormal;vUV=aUV;vColor=aColor;vShadowCoord=uLightVP*w;gl_Position=uMVP*vec4(aPos,1.0);})";
static const char* GFS=R"(#version 300 es
precision highp float;
in vec3 vNormal;in vec3 vWorld;in vec2 vUV;in vec4 vColor;in vec4 vShadowCoord;
uniform vec4 uColor;uniform float uMetallic;uniform float uRoughness;uniform vec3 uViewPos;
uniform sampler2D uBaseTex;uniform sampler2D uMrTex;uniform sampler2D uNormalTex;uniform sampler2D uAoTex;uniform sampler2D uShadowMap;uniform sampler2D uEnvironment;uniform bool uHasAo;uniform float uAoStrength;uniform bool uHasShadow;uniform bool uHasEnvironment;
uniform bool uHasBase;uniform bool uHasMr;uniform bool uHasNormal;uniform float uNormalScale;uniform int uAlphaMode;uniform float uAlphaCutoff;uniform bool uUseMtoon;uniform float uToony;uniform float uShift;uniform vec3 uShadeColor;uniform float uRimPower;uniform float uRimLift;uniform vec2 uUvScale;uniform vec2 uUvOffset;
out vec4 fragColor;
void main(){
 vec2 uv=vUV*uUvScale+uUvOffset;
 vec4 base=uColor*vColor;if(uHasBase)base*=texture(uBaseTex,uv);
 if(uAlphaMode==1&&base.a<uAlphaCutoff)discard;
 if(uAlphaMode==0)base.a=1.0;
 vec3 N=normalize(vNormal);if(!gl_FrontFacing)N=-N;
 if(uHasNormal){vec3 mapN=texture(uNormalTex,uv).xyz*2.0-1.0;mapN.xy*=uNormalScale;vec3 Q1=dFdx(vWorld),Q2=dFdy(vWorld);vec2 st1=dFdx(uv),st2=dFdy(uv);vec3 T=normalize(Q1*st2.y-Q2*st1.y);vec3 B=normalize(-Q1*st2.x+Q2*st1.x);mat3 TBN=mat3(T,B,N);N=normalize(TBN*mapN);}
 vec3 L=normalize(vec3(-.35,.82,.42));vec3 V=normalize(uViewPos-vWorld);vec3 H=normalize(L+V);
 float metal=clamp(uMetallic,0.0,1.0),rough=clamp(uRoughness,.08,1.0);
 if(uHasMr){vec4 mr=texture(uMrTex,uv);rough*=mr.g;metal*=mr.b;}
 rough=clamp(rough,.08,1.0);float ndotl=max(dot(N,L),0.0);
 float a=rough*rough,a2=a*a,ndotv=max(dot(N,V),.001),ndoth=max(dot(N,H),0.0),vdoth=max(dot(V,H),0.0);
 float denom=ndoth*ndoth*(a2-1.0)+1.0;float D=a2/(3.14159265*denom*denom+.0001);
 float k=(rough+1.0)*(rough+1.0)/8.0;float Gv=ndotv/(ndotv*(1.0-k)+k),Gl=ndotl/(ndotl*(1.0-k)+k);
 vec3 f0=mix(vec3(.04),base.rgb,metal);vec3 F=f0+(1.0-f0)*pow(1.0-vdoth,5.0);
 vec3 spec=(D*Gv*Gl*F)/(4.0*ndotv*max(ndotl,.001)+.001);
 vec3 diffuse=(1.0-F)*(1.0-metal)*base.rgb/3.14159265;
 // Metallic-roughness workflow: metals contribute no diffuse ambient; keep fill light restrained.
 vec3 ambient=base.rgb*(1.0-metal)*(.075+.025*max(N.y,0.0));
 vec3 environmentSpec=mix(vec3(.018),base.rgb*.07,metal);
 vec3 reflected=reflect(-V,N);vec2 envUV=vec2(atan(reflected.z,reflected.x)*0.15915494+0.5,asin(clamp(reflected.y,-1.0,1.0))*0.31830989+0.5);
 vec3 envReflection=uHasEnvironment?textureLod(uEnvironment,envUV,rough*5.0).rgb:vec3(0.0);
 float shadow=1.0;
 if(uHasShadow){vec3 sc=vShadowCoord.xyz/vShadowCoord.w;sc=sc*0.5+0.5;if(sc.x>0.002&&sc.x<0.998&&sc.y>0.002&&sc.y<0.998&&sc.z>0.0&&sc.z<1.0){float bias=max(0.00045,0.0018*(1.0-ndotl));vec2 texel=1.0/vec2(textureSize(uShadowMap,0));float sum=0.0;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float depth=texture(uShadowMap,sc.xy+vec2(float(x),float(y))*texel).r;sum+=sc.z-bias<=depth?1.0:0.0;}shadow=sum/9.0;}}
 vec3 color=ambient+environmentSpec+(diffuse+spec)*ndotl*1.08;
 if(uUseMtoon){float width=max(.025,1.0-clamp(uToony,0.0,1.0));float shade=smoothstep(uShift-width*.5,uShift+width*.5,ndotl);float rim=pow(1.0-max(dot(N,V),0.0),max(1.0,uRimPower));color=mix(uShadeColor,base.rgb,shade)+base.rgb*rim*max(0.0,uRimLift);}
 // ACES fitted tone mapping keeps bright albedo and metal highlights from washing out.
 color=clamp((color*(2.51*color+0.03))/(color*(2.43*color+0.59)+0.14),0.0,1.0);
 // Android's default SurfaceView framebuffer is linear unless an sRGB EGL colorspace is requested.
 color=pow(max(color,vec3(0.0)),vec3(1.0/2.2));
 fragColor=vec4(color,base.a);
})";
static GLuint compile(GLenum type,const char* source){GLuint s=glCreateShader(type);glShaderSource(s,1,&source,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024];glGetShaderInfoLog(s,sizeof(log),nullptr,log);GLBLOG("shader compile: %s",log);glDeleteShader(s);return 0;}return s;}
static bool ensureProgram(){if(gProgram)return true;GLuint vs=compile(GL_VERTEX_SHADER,GVS),fs=compile(GL_FRAGMENT_SHADER,GFS);if(!vs||!fs)return false;gProgram=glCreateProgram();glAttachShader(gProgram,vs);glAttachShader(gProgram,fs);glLinkProgram(gProgram);glDeleteShader(vs);glDeleteShader(fs);GLint ok=0;glGetProgramiv(gProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(gProgram,sizeof(log),nullptr,log);GLBLOG("program link: %s",log);glDeleteProgram(gProgram);gProgram=0;return false;}gMvp=glGetUniformLocation(gProgram,"uMVP");gModel=glGetUniformLocation(gProgram,"uModel");gColor=glGetUniformLocation(gProgram,"uColor");gMetallic=glGetUniformLocation(gProgram,"uMetallic");gRoughness=glGetUniformLocation(gProgram,"uRoughness");gViewPos=glGetUniformLocation(gProgram,"uViewPos");gBaseTex=glGetUniformLocation(gProgram,"uBaseTex");gMrTex=glGetUniformLocation(gProgram,"uMrTex");gNormalTex=glGetUniformLocation(gProgram,"uNormalTex");gHasBase=glGetUniformLocation(gProgram,"uHasBase");gHasMr=glGetUniformLocation(gProgram,"uHasMr");gHasNormal=glGetUniformLocation(gProgram,"uHasNormal");gNormalScale=glGetUniformLocation(gProgram,"uNormalScale");gUseMtoon=glGetUniformLocation(gProgram,"uUseMtoon");gToony=glGetUniformLocation(gProgram,"uToony");gShift=glGetUniformLocation(gProgram,"uShift");gShadeColor=glGetUniformLocation(gProgram,"uShadeColor");gRimPower=glGetUniformLocation(gProgram,"uRimPower");gRimLift=glGetUniformLocation(gProgram,"uRimLift");gUvScale=glGetUniformLocation(gProgram,"uUvScale");gUvOffset=glGetUniformLocation(gProgram,"uUvOffset");gAlphaMode=glGetUniformLocation(gProgram,"uAlphaMode");gAlphaCutoff=glGetUniformLocation(gProgram,"uAlphaCutoff");gLightVP=glGetUniformLocation(gProgram,"uLightVP");gShadowMapLoc=glGetUniformLocation(gProgram,"uShadowMap");gHasShadow=glGetUniformLocation(gProgram,"uHasShadow");gEnvironmentLoc=glGetUniformLocation(gProgram,"uEnvironment");gHasEnvironment=glGetUniformLocation(gProgram,"uHasEnvironment");gAoTex=glGetUniformLocation(gProgram,"uAoTex");gHasAo=glGetUniformLocation(gProgram,"uHasAo");gAoStrength=glGetUniformLocation(gProgram,"uAoStrength");return true;}
static void multiply(const float* a,const float* b,float* out){float r[16]{};for(int c=0;c<4;c++)for(int row=0;row<4;row++)for(int k=0;k<4;k++)r[c*4+row]+=a[k*4+row]*b[c*4+k];std::memcpy(out,r,sizeof(r));}
static GLuint loadTexture(cgltf_texture_view* view,bool srgb=false){if(!view||!view->texture||!view->texture->image)return 0;cgltf_image* image=view->texture->image;const GLint wrapS=view->texture->sampler?(GLint)view->texture->sampler->wrap_s:GL_REPEAT;const GLint wrapT=view->texture->sampler?(GLint)view->texture->sampler->wrap_t:GL_REPEAT;const std::string key=std::to_string(reinterpret_cast<uintptr_t>(image))+":"+(srgb?"s":"l")+":"+std::to_string(wrapS)+":"+std::to_string(wrapT);auto cached=gTextureCache.find(key);if(cached!=gTextureCache.end()){GLBLOG("texture cache hit: %s",image->name?image->name:"unnamed");return cached->second;}const unsigned char* bytes=nullptr;cgltf_size size=0;if(image->buffer_view){bytes=cgltf_buffer_view_data(image->buffer_view);size=image->buffer_view->size;}if(!bytes||size==0||size>static_cast<cgltf_size>(INT_MAX)){GLBLOG("texture image not embedded or invalid");return 0;}const auto decodeStart=std::chrono::steady_clock::now();int w=0,h=0,channels=0;stbi_uc* pixels=stbi_load_from_memory(bytes,(int)size,&w,&h,&channels,4);const auto decodeEnd=std::chrono::steady_clock::now();if(!pixels||w<=0||h<=0){GLBLOG("texture decode failed: %s",image->name?image->name:"unnamed");if(pixels)stbi_image_free(pixels);return 0;}const int originalW=w,originalH=h;GLint maxTextureSize=2048;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTextureSize);maxTextureSize=std::max(256,std::min(maxTextureSize,2048));const unsigned char* uploadPixels=pixels;std::vector<unsigned char> reduced,next;while(w>maxTextureSize||h>maxTextureSize){int nw=std::max(1,w/2),nh=std::max(1,h/2);next.resize((size_t)nw*nh*4);for(int y=0;y<nh;y++)for(int x=0;x<nw;x++)for(int ch=0;ch<4;ch++){unsigned int sum=0,count=0;for(int oy=0;oy<2;oy++)for(int ox=0;ox<2;ox++){int sx=std::min(w-1,x*2+ox),sy=std::min(h-1,y*2+oy);sum+=uploadPixels[((size_t)sy*w+sx)*4+ch];count++;}next[((size_t)y*nw+x)*4+ch]=(unsigned char)(sum/count);}reduced.swap(next);next.clear();uploadPixels=reduced.data();w=nw;h=nh;}GLuint tex=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);const char* textureExts=(const char*)glGetString(GL_EXTENSIONS);if(textureExts&&std::strstr(textureExts,"GL_EXT_texture_filter_anisotropic")){GLfloat maxAniso=1.f;glGetFloatv(0x84FF,&maxAniso);glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(8.f,maxAniso));}glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrapS);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrapT);glPixelStorei(GL_UNPACK_ALIGNMENT,1);const auto uploadStart=std::chrono::steady_clock::now();glTexImage2D(GL_TEXTURE_2D,0,srgb?GL_SRGB8_ALPHA8:GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,uploadPixels);glGenerateMipmap(GL_TEXTURE_2D);const auto uploadEnd=std::chrono::steady_clock::now();GLenum uploadError=glGetError();stbi_image_free(pixels);const auto decodeMs=std::chrono::duration_cast<std::chrono::milliseconds>(decodeEnd-decodeStart).count();const auto uploadMs=std::chrono::duration_cast<std::chrono::milliseconds>(uploadEnd-uploadStart).count();GLBLOG("texture %s: %dx%d -> %dx%d decode=%lldms upload+mipmap=%lldms glError=0x%x",image->name?image->name:"unnamed",originalW,originalH,w,h,(long long)decodeMs,(long long)uploadMs,(unsigned)uploadError);if(uploadError!=GL_NO_ERROR){glDeleteTextures(1,&tex);return 0;}gTextureCache.emplace(key,tex);return tex;}
static bool buildPrimitive(cgltf_primitive* src,int nodeIndex,int skinIndex,GLBPrimitive& out){
 cgltf_accessor *pa=nullptr,*na=nullptr,*ua=nullptr,*ca=nullptr,*ja=nullptr,*wa=nullptr;
 for(cgltf_size i=0;i<src->attributes_count;i++){auto& a=src->attributes[i];if(a.type==cgltf_attribute_type_position)pa=a.data;else if(a.type==cgltf_attribute_type_normal)na=a.data;else if(a.type==cgltf_attribute_type_texcoord&&a.index==0)ua=a.data;else if(a.type==cgltf_attribute_type_color&&a.index==0)ca=a.data;else if(a.type==cgltf_attribute_type_joints&&a.index==0)ja=a.data;else if(a.type==cgltf_attribute_type_weights&&a.index==0)wa=a.data;}
 if(!pa||pa->type!=cgltf_type_vec3||pa->count==0)return false;
 std::vector<float> positions(pa->count*3),normals(pa->count*3,0.f),uvs(pa->count*2,0.f),colors(pa->count*4,1.f),weights(pa->count*4,0.f);std::vector<unsigned short> joints(pa->count*4,0);
 if(cgltf_accessor_unpack_floats(pa,positions.data(),positions.size())!=positions.size())return false;
 if(na&&na->count==pa->count)cgltf_accessor_unpack_floats(na,normals.data(),normals.size());else for(cgltf_size i=0;i<pa->count;i++)normals[i*3+1]=1.f;
 if(ua&&ua->count==pa->count&&ua->type==cgltf_type_vec2)cgltf_accessor_unpack_floats(ua,uvs.data(),uvs.size());if(ca&&ca->count==pa->count&&(ca->type==cgltf_type_vec3||ca->type==cgltf_type_vec4)){int cc=ca->type==cgltf_type_vec4?4:3;std::vector<float> rawColors(pa->count*(size_t)cc);if(cgltf_accessor_unpack_floats(ca,rawColors.data(),rawColors.size())==rawColors.size())for(cgltf_size i=0;i<pa->count;i++)for(int k=0;k<cc;k++)colors[i*4+k]=rawColors[i*(size_t)cc+k];}if(ja&&wa&&ja->count==pa->count&&wa->count==pa->count&&ja->type==cgltf_type_vec4&&wa->type==cgltf_type_vec4){cgltf_accessor_unpack_floats(wa,weights.data(),weights.size());for(cgltf_size i=0;i<pa->count;i++){cgltf_uint ji[4]={};if(cgltf_accessor_read_uint(ja,i,ji,4))for(int k=0;k<4;k++)joints[i*4+k]=(unsigned short)std::min(65535u,ji[k]);float sum=weights[i*4]+weights[i*4+1]+weights[i*4+2]+weights[i*4+3];if(sum>1e-6f)for(int k=0;k<4;k++)weights[i*4+k]/=sum;}}
 if(src->targets_count>0){out.morphTargets.resize(src->targets_count);for(cgltf_size ti=0;ti<src->targets_count;ti++){for(cgltf_size ai=0;ai<src->targets[ti].attributes_count;ai++){const auto& attr=src->targets[ti].attributes[ai];if(!attr.data||attr.data->count!=pa->count)continue;if(attr.type==cgltf_attribute_type_position||attr.type==cgltf_attribute_type_normal){auto& values=out.morphTargets[ti][attr.type==cgltf_attribute_type_position?0:1];values.resize(pa->count*3);cgltf_accessor_unpack_floats(attr.data,values.data(),values.size());}}}}
 std::vector<GLBVertex> vertices(pa->count);for(cgltf_size i=0;i<pa->count;i++){for(int k=0;k<3;k++){vertices[i].p[k]=positions[i*3+k];vertices[i].n[k]=normals[i*3+k];}vertices[i].uv[0]=uvs[i*2];vertices[i].uv[1]=uvs[i*2+1];for(int k=0;k<4;k++)vertices[i].color[k]=colors[i*4+k];for(int k=0;k<4;k++){vertices[i].joints[k]=joints[i*4+k];vertices[i].weights[k]=weights[i*4+k];}}
 std::vector<unsigned int> indices;if(src->indices){indices.resize(src->indices->count);for(cgltf_size i=0;i<src->indices->count;i++)indices[i]=(unsigned int)cgltf_accessor_read_index(src->indices,i);}else{indices.resize(pa->count);for(cgltf_size i=0;i<pa->count;i++)indices[i]=(unsigned int)i;}
 if(indices.empty()||indices.size()>static_cast<size_t>(INT_MAX))return false;out.node=nodeIndex;out.skin=(ja&&wa)?skinIndex:-1;out.sourceVertices=vertices;
 if(src->material){out.doubleSided=src->material->double_sided;out.alphaMode=(int)src->material->alpha_mode;out.alphaCutoff=src->material->alpha_cutoff>0.f?src->material->alpha_cutoff:.5f;if(src->material->has_pbr_specular_glossiness){auto& pbr=src->material->pbr_specular_glossiness;for(int i=0;i<4;i++)out.color[i]=pbr.diffuse_factor[i];out.metallic=0.f;out.roughness=std::max(.08f,1.f-pbr.glossiness_factor);out.baseTex=loadTexture(&pbr.diffuse_texture,true);out.mrTex=loadTexture(&pbr.specular_glossiness_texture);}else{auto& pbr=src->material->pbr_metallic_roughness;for(int i=0;i<4;i++)out.color[i]=pbr.base_color_factor[i];out.metallic=pbr.metallic_factor;out.roughness=pbr.roughness_factor;out.baseTex=loadTexture(&pbr.base_color_texture,true);out.mrTex=loadTexture(&pbr.metallic_roughness_texture);}out.normalScale=src->material->normal_texture.scale;out.normalTex=loadTexture(&src->material->normal_texture);out.aoStrength=src->material->occlusion_texture.scale;out.aoTex=loadTexture(&src->material->occlusion_texture);GLBLOG("primitive material %s: baseTex=%u mrTex=%u normalTex=%u alphaMode=%d cutoff=%.3f baseColor=(%.2f,%.2f,%.2f,%.2f) metallic=%.2f roughness=%.2f",src->material->name?src->material->name:"unnamed",out.baseTex,out.mrTex,out.normalTex,out.alphaMode,out.alphaCutoff,out.color[0],out.color[1],out.color[2],out.color[3],out.metallic,out.roughness);}else{GLBLOG("primitive has no material; using neutral fallback");}
 glGenVertexArrays(1,&out.vao);glBindVertexArray(out.vao);glGenBuffers(1,&out.vbo);glBindBuffer(GL_ARRAY_BUFFER,out.vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(GLBVertex),vertices.data(),GL_STATIC_DRAW);glGenBuffers(1,&out.ebo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,out.ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned int),indices.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,p));glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,n));glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,uv));glEnableVertexAttribArray(3);glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,color));out.count=(GLsizei)indices.size();return true;
}
static void applyMtoon(GLBPrimitive& p,int materialIndex,const VRMInfo& info){for(const auto& m:info.mtoonMaterials)if((int)m.materialIndex==materialIndex){p.useMtoon=true;p.toony=m.shadingToonyFactor;p.shift=m.shadingShiftFactor;std::memcpy(p.shadeColor,m.shadeColor,sizeof(p.shadeColor));p.rimPower=m.parametricRimFresnelPower;p.rimLift=m.parametricRimLift;return;}}
static void nodeLocal(const GLBNode& n,float* m){if(n.hasMatrix){std::memcpy(m,n.matrix,sizeof(float)*16);return;}float x=n.q[0],y=n.q[1],z=n.q[2],w=n.q[3],sx=n.s[0],sy=n.s[1],sz=n.s[2];float xx=x*x,yy=y*y,zz=z*z,xy=x*y,xz=x*z,yz=y*z,wx=w*x,wy=w*y,wz=w*z;float r[16]={ (1-2*(yy+zz))*sx,(2*(xy+wz))*sx,(2*(xz-wy))*sx,0,(2*(xy-wz))*sy,(1-2*(xx+zz))*sy,(2*(yz+wx))*sy,0,(2*(xz+wy))*sz,(2*(yz-wx))*sz,(1-2*(xx+yy))*sz,0,n.t[0],n.t[1],n.t[2],1};std::memcpy(m,r,sizeof(r));}
static void slerp(const float* a,const float* b,float t,float* o){float d=a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3],bb[4];for(int i=0;i<4;i++)bb[i]=b[i];if(d<0){d=-d;for(float& v:bb)v=-v;}if(d>.9995f){float l=0;for(int i=0;i<4;i++){o[i]=a[i]+t*(bb[i]-a[i]);l+=o[i]*o[i];}l=sqrtf(l);for(int i=0;i<4;i++)o[i]/=l;return;}float th=acosf(std::max(-1.f,std::min(1.f,d))),sn=sinf(th),u=sinf((1-t)*th)/sn,v=sinf(t*th)/sn;for(int i=0;i<4;i++)o[i]=u*a[i]+v*bb[i];}
static void normalizeQuat(float* q){float len=sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);if(len<1e-8f){q[0]=q[1]=q[2]=0.f;q[3]=1.f;return;}for(int i=0;i<4;i++)q[i]/=len;}
static void sampleClip(const GLBModel& model,int clipIndex,float time,bool loop,std::vector<GLBNode>& nodes){
 nodes=model.nodes;
 if(clipIndex<0||clipIndex>=(int)model.clips.size())return;
 const auto& clip=model.clips[clipIndex];
 if(clip.duration<=0)return;
 time=loop?fmodf(std::max(0.f,time),clip.duration):std::min(clip.duration,std::max(0.f,time));
 for(const auto& ch:clip.channels){
  if(ch.node<0||ch.node>=(int)nodes.size()||ch.times.empty())continue;
  // Select the last key at or before time. This also makes STEP channels switch
  // exactly on their keyframe instead of one sample late.
  size_t hi=0;
  while(hi<ch.times.size()&&ch.times[hi]<=time)hi++;
  size_t a=hi==0?0:hi-1,b=std::min(hi,ch.times.size()-1);
  float t=0.f,dt=0.f;
  if(a!=b&&ch.interpolation!=cgltf_interpolation_type_step){dt=ch.times[b]-ch.times[a];if(dt>1e-6f)t=std::max(0.f,std::min(1.f,(time-ch.times[a])/dt));}
  auto& n=nodes[ch.node];
  if(ch.path==cgltf_animation_path_type_rotation&&ch.components==4){
   const float* va=ch.cubic?&ch.values[(a*3+1)*4]:&ch.values[a*4];
   const float* vb=ch.cubic?&ch.values[(b*3+1)*4]:&ch.values[b*4];
   if(ch.cubic&&a!=b){
    const float* outTangent=&ch.values[(a*3+2)*4];
    const float* inTangent=&ch.values[(b*3)*4];
    float t2=t*t,t3=t2*t;
    float h00=2.f*t3-3.f*t2+1.f,h10=t3-2.f*t2+t,h01=-2.f*t3+3.f*t2,h11=t3-t2;
    for(int k=0;k<4;k++)n.q[k]=h00*va[k]+h10*dt*outTangent[k]+h01*vb[k]+h11*dt*inTangent[k];
    normalizeQuat(n.q);
   }else if(ch.interpolation==cgltf_interpolation_type_step){std::memcpy(n.q,va,sizeof(float)*4);normalizeQuat(n.q);}
   else{slerp(va,vb,t,n.q);normalizeQuat(n.q);}
   continue;
  }
  float* dst=ch.path==cgltf_animation_path_type_translation?n.t:ch.path==cgltf_animation_path_type_scale?n.s:nullptr;
  if(!dst||ch.components!=3)continue;
  const float* va=ch.cubic?&ch.values[(a*3+1)*3]:&ch.values[a*3];
  const float* vb=ch.cubic?&ch.values[(b*3+1)*3]:&ch.values[b*3];
  if(ch.cubic&&a!=b){
   const float* outTangent=&ch.values[(a*3+2)*3];
   const float* inTangent=&ch.values[(b*3)*3];
   float t2=t*t,t3=t2*t;
   float h00=2.f*t3-3.f*t2+1.f,h10=t3-2.f*t2+t,h01=-2.f*t3+3.f*t2,h11=t3-t2;
   for(int k=0;k<3;k++)dst[k]=h00*va[k]+h10*dt*outTangent[k]+h01*vb[k]+h11*dt*inTangent[k];
  }else if(ch.interpolation==cgltf_interpolation_type_step){std::memcpy(dst,va,sizeof(float)*3);}
  else for(int k=0;k<3;k++)dst[k]=va[k]+(vb[k]-va[k])*t;
 }
}
static bool invert4(const float* m,float* o){float a[16];std::memcpy(a,m,sizeof(a));float inv[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};for(int c=0;c<4;c++){int pivot=c;for(int r=c+1;r<4;r++)if(fabsf(a[c*4+r])>fabsf(a[c*4+pivot]))pivot=r;if(fabsf(a[c*4+pivot])<1e-9f)return false;if(pivot!=c)for(int k=0;k<4;k++){std::swap(a[k*4+c],a[k*4+pivot]);std::swap(inv[k*4+c],inv[k*4+pivot]);}float d=a[c*4+c];for(int k=0;k<4;k++){a[k*4+c]/=d;inv[k*4+c]/=d;}for(int r=0;r<4;r++)if(r!=c){float f=a[c*4+r];for(int k=0;k<4;k++){a[k*4+r]-=f*a[k*4+c];inv[k*4+r]-=f*inv[k*4+c];}}}std::memcpy(o,inv,sizeof(inv));return true;}
static void transform4(const float* m,const float* p,float* o){for(int r=0;r<4;r++)o[r]=m[r]*p[0]+m[4+r]*p[1]+m[8+r]*p[2]+m[12+r]*p[3];}
static void worldNode(int i,const std::vector<GLBNode>& nodes,std::vector<float>& worlds,std::vector<unsigned char>& done){if(i<0||i>=(int)nodes.size()||done[i])return;float local[16];nodeLocal(nodes[i],local);if(nodes[i].parent>=0){worldNode(nodes[i].parent,nodes,worlds,done);multiply(&worlds[nodes[i].parent*16],local,&worlds[i*16]);}else std::memcpy(&worlds[i*16],local,sizeof(local));done[i]=1;}

static void quatMul(const float* a,const float* b,float* o){float r[4]={a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};std::memcpy(o,r,sizeof(r));}
static void quatInv(const float* q,float* o){o[0]=-q[0];o[1]=-q[1];o[2]=-q[2];o[3]=q[3];}
static void matrixQuat(const float* m,float* q){float sx=sqrtf(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]),sy=sqrtf(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]),sz=sqrtf(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);float a=m[0]/std::max(sx,1e-8f),b=m[4]/std::max(sy,1e-8f),cc=m[8]/std::max(sz,1e-8f),d=m[1]/std::max(sx,1e-8f),e=m[5]/std::max(sy,1e-8f),f=m[9]/std::max(sz,1e-8f),g=m[2]/std::max(sx,1e-8f),h=m[6]/std::max(sy,1e-8f),i=m[10]/std::max(sz,1e-8f);float trace=a+e+i;if(trace>0.f){float s=sqrtf(trace+1.f)*2.f;q[3]=.25f*s;q[0]=(h-f)/s;q[1]=(cc-g)/s;q[2]=(d-b)/s;}else if(a>e&&a>i){float s=sqrtf(1.f+a-e-i)*2.f;q[3]=(h-f)/s;q[0]=.25f*s;q[1]=(b+d)/s;q[2]=(cc+g)/s;}else if(e>i){float s=sqrtf(1.f+e-a-i)*2.f;q[3]=(cc-g)/s;q[0]=(b+d)/s;q[1]=.25f*s;q[2]=(f+h)/s;}else{float s=sqrtf(1.f+i-a-e)*2.f;q[3]=(d-b)/s;q[0]=(cc+g)/s;q[1]=(f+h)/s;q[2]=.25f*s;}normalizeQuat(q);}
static void localQuat(const GLBNode& n,float* q){if(n.hasMatrix)matrixQuat(n.matrix,q);else std::memcpy(q,n.q,sizeof(float)*4);}
static void worldQuat(int index,const std::vector<GLBNode>& nodes,std::vector<float>& cache,std::vector<unsigned char>& done){if(index<0||index>=(int)nodes.size()||done[index])return;float local[4];localQuat(nodes[index],local);if(nodes[index].parent>=0){worldQuat(nodes[index].parent,nodes,cache,done);float out[4];quatMul(&cache[nodes[index].parent*4],local,out);std::memcpy(&cache[index*4],out,sizeof(out));}else std::memcpy(&cache[index*4],local,sizeof(local));done[index]=1;}
static void ensureNodeTRS(GLBNode& n){if(!n.hasMatrix)return;const float* m=n.matrix;n.t[0]=m[12];n.t[1]=m[13];n.t[2]=m[14];n.s[0]=sqrtf(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]);n.s[1]=sqrtf(m[4]*m[4]+m[5]*m[5]+m[6]*m[6]);n.s[2]=sqrtf(m[8]*m[8]+m[9]*m[9]+m[10]*m[10]);matrixQuat(m,n.q);n.hasMatrix=false;}
static float worldY(const std::vector<GLBNode>& nodes,int index){if(index<0||index>=(int)nodes.size())return 0.f;std::vector<float> w(nodes.size()*16);std::vector<unsigned char> d(nodes.size(),0);for(size_t i=0;i<nodes.size();i++)worldNode((int)i,nodes,w,d);return w[index*16+13];}

static float lookAtMap(float angle,const VRMLookAtRange& range){float a=fabsf(angle);if(range.inputMaxValue<=0.f)return a<=1e-6f?0.f:range.outputScale;return std::min(a,range.inputMaxValue)/range.inputMaxValue*range.outputScale*(angle<0.f?-1.f:1.f);}
static void lookAtQuaternion(float yaw,float pitch,float* out){const float rad=.01745329251994329577f;float qy[4]={0.f,sinf(yaw*rad*.5f),0.f,cosf(yaw*rad*.5f)},qx[4]={sinf(pitch*rad*.5f),0.f,0.f,cosf(pitch*rad*.5f)};quatMul(qy,qx,out);normalizeQuat(out);}
static void applyVRMALookAt(GLBModel& target,const GLBModel& animation,const std::vector<GLBNode>& sourcePose,size_t& applied){int node=animation.vrm.lookAtNode;if(node<0||(size_t)node>=sourcePose.size()||target.vrm.lookAtType.empty())return;float q[4];localQuat(sourcePose[(size_t)node],q);float yaw=atan2f(2.f*(q[3]*q[1]+q[0]*q[2]),1.f-2.f*(q[1]*q[1]+q[0]*q[0]))*57.2957795f;float sinp=2.f*(q[3]*q[0]-q[2]*q[1]);float pitch=asinf(std::max(-1.f,std::min(1.f,sinp)))*57.2957795f;
 if(target.vrm.lookAtType=="expression"){auto set=[&](const char* name,float value){std::string key=std::string("preset.")+name;for(const auto& ex:target.vrm.expressions)if(ex.name==key){target.expressionWeights[key]=std::max(0.f,std::min(1.f,value));break;}};set("lookLeft",yaw>0.f?lookAtMap(yaw,target.vrm.lookAtHorizontalOuter):0.f);set("lookRight",yaw<0.f?lookAtMap(yaw,target.vrm.lookAtHorizontalOuter)*-1.f:0.f);set("lookDown",pitch>0.f?lookAtMap(pitch,target.vrm.lookAtVerticalDown):0.f);set("lookUp",pitch<0.f?lookAtMap(pitch,target.vrm.lookAtVerticalUp)*-1.f:0.f);return;}
 if(target.vrm.lookAtType=="bone"){for(const auto& b:target.vrm.humanoidBones){if(b.name!="leftEye"&&b.name!="rightEye")continue;if(b.node<0||(size_t)b.node>=target.externalPose.size())continue;float eyeYaw=0.f;if(b.name=="leftEye")eyeYaw=yaw>0.f?lookAtMap(yaw,target.vrm.lookAtHorizontalOuter):lookAtMap(yaw,target.vrm.lookAtHorizontalInner);else eyeYaw=yaw>0.f?lookAtMap(yaw,target.vrm.lookAtHorizontalInner):lookAtMap(yaw,target.vrm.lookAtHorizontalOuter);float eyePitch=pitch>0.f?lookAtMap(pitch,target.vrm.lookAtVerticalDown):lookAtMap(pitch,target.vrm.lookAtVerticalUp);float gaze[4],base[4],result[4];lookAtQuaternion(eyeYaw,eyePitch,gaze);ensureNodeTRS(target.externalPose[(size_t)b.node]);localQuat(target.nodes[(size_t)b.node],base);quatMul(base,gaze,result);std::memcpy(target.externalPose[(size_t)b.node].q,result,sizeof(result));applied++;}}
}
bool glbApplyVRMA(const char* targetName,const char* animationName,int clipIndex,float time,bool loop){
 if(!targetName||!animationName)return false;auto ti=gModels.find(targetName),ai=gModels.find(animationName);if(ti==gModels.end()||ai==gModels.end())return false;GLBModel& target=ti->second;const GLBModel& animation=ai->second;if(!target.vrm.valid||!animation.vrm.hasVrmAnimation||clipIndex<0||clipIndex>=(int)animation.clips.size())return false;
 std::vector<GLBNode> sourcePose;sampleClip(animation,clipIndex,time,loop,sourcePose);target.externalPose=target.nodes;target.expressionWeights.clear();size_t applied=0;
 std::vector<float> sourceWorld(animation.nodes.size()*4),targetWorld(target.nodes.size()*4);std::vector<unsigned char> sd(animation.nodes.size(),0),td(target.nodes.size(),0);for(size_t i=0;i<animation.nodes.size();i++)worldQuat((int)i,animation.nodes,sourceWorld,sd);for(size_t i=0;i<target.nodes.size();i++)worldQuat((int)i,target.nodes,targetWorld,td);
 for(const auto& sourceBone:animation.vrm.animationHumanoidBones){if(sourceBone.node<0||(size_t)sourceBone.node>=sourcePose.size())continue;const VRMHumanoidBone* targetBone=nullptr;for(const auto& b:target.vrm.humanoidBones)if(b.name==sourceBone.name){targetBone=&b;break;}if(!targetBone||targetBone->node<0||(size_t)targetBone->node>=target.externalPose.size())continue;
  int sn=sourceBone.node,dn=targetBone->node;float sl[4],sa[4],si[4],sw[4],swi[4],norm[4],tl[4],twi[4],tw[4],tmp[4],result[4];localQuat(animation.nodes[sn],sl);localQuat(sourcePose[sn],sa);quatInv(sl,si);std::memcpy(sw,&sourceWorld[sn*4],sizeof(sw));quatInv(sw,swi);quatMul(sw,si,tmp);quatMul(tmp,sa,norm);quatMul(norm,swi,tmp);std::memcpy(norm,tmp,sizeof(norm));
  localQuat(target.nodes[dn],tl);std::memcpy(tw,&targetWorld[dn*4],sizeof(tw));quatInv(tw,twi);quatMul(tl,twi,tmp);quatMul(tmp,norm,result);quatMul(result,tw,tmp);std::memcpy(result,tmp,sizeof(result));ensureNodeTRS(target.externalPose[dn]);std::memcpy(target.externalPose[dn].q,result,sizeof(result));applied++;
  if(sourceBone.name=="hips"){ensureNodeTRS(target.externalPose[dn]);float sy=worldY(animation.nodes,sn),ty=worldY(target.nodes,dn);float scale=(sy>1e-4f&&ty>1e-4f)?std::max(.1f,std::min(10.f,ty/sy)):1.f;for(int k=0;k<3;k++)target.externalPose[dn].t[k]=target.nodes[dn].t[k]+(sourcePose[sn].t[k]-animation.nodes[sn].t[k])*scale;}
 }
 for(const auto& expr:animation.vrm.animationExpressions){if(expr.node<0||(size_t)expr.node>=sourcePose.size())continue;float weight=std::max(0.f,std::min(1.f,sourcePose[expr.node].t[0]));for(const auto& targetExpr:target.vrm.expressions)if(targetExpr.name==expr.name){target.expressionWeights[targetExpr.name]=weight;break;}}
 applyVRMALookAt(target,animation,sourcePose,applied);
 target.externalPoseActive=applied>0||!target.expressionWeights.empty();return target.externalPoseActive;
}
void glbClearVRMA(const char* targetName){if(!targetName)return;auto it=gModels.find(targetName);if(it!=gModels.end()){it->second.externalPose.clear();it->second.externalPoseActive=false;it->second.expressionWeights.clear();}}

static float springV3Length(const float* v){return sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);}
static void springV3Normalize(float* v){float l=springV3Length(v);if(l>1e-8f){v[0]/=l;v[1]/=l;v[2]/=l;}}
static void springQuatRotate(const float* q,const float* v,float* out){float u[3]={q[0],q[1],q[2]},uv[3]={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]},uuv[3]={u[1]*uv[2]-u[2]*uv[1],u[2]*uv[0]-u[0]*uv[2],u[0]*uv[1]-u[1]*uv[0]};for(int i=0;i<3;i++)out[i]=v[i]+2.f*(q[3]*uv[i]+uuv[i]);}
static void springQuatFromTo(const float* from,const float* to,float* out){float a[3]={from[0],from[1],from[2]},b[3]={to[0],to[1],to[2]};springV3Normalize(a);springV3Normalize(b);float d=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];if(d>.99999f){out[0]=out[1]=out[2]=0.f;out[3]=1.f;return;}if(d<-.9999f){float axis[3]={fabsf(a[0])<.8f?1.f:0.f,fabsf(a[0])<.8f?0.f:1.f,0.f};out[0]=a[1]*axis[2]-a[2]*axis[1];out[1]=a[2]*axis[0]-a[0]*axis[2];out[2]=a[0]*axis[1]-a[1]*axis[0];springV3Normalize(out);out[3]=0.f;return;}out[0]=a[1]*b[2]-a[2]*b[1];out[1]=a[2]*b[0]-a[0]*b[2];out[2]=a[0]*b[1]-a[1]*b[0];out[3]=1.f+d;normalizeQuat(out);}
static int springFindChild(const std::vector<GLBNode>& nodes,int parent){for(size_t i=0;i<nodes.size();i++)if(nodes[i].parent==parent)return (int)i;return -1;}
static void springApplyColliders(const GLBModel& model,const VRMSpringChain& chain,const std::vector<float>& worlds,const VRMSpringJoint& joint,const float* jointPos,float boneLength,float* tail){
 for(int pass=0;pass<3;pass++)for(int groupIndex:chain.colliderGroups){if(groupIndex<0||(size_t)groupIndex>=model.vrm.springColliderGroups.size())continue;const auto& group=model.vrm.springColliderGroups[(size_t)groupIndex];for(int colliderIndex:group.colliders){if(colliderIndex<0||(size_t)colliderIndex>=model.vrm.springColliders.size())continue;const auto& col=model.vrm.springColliders[(size_t)colliderIndex];if(col.node<0||(size_t)col.node>=model.nodes.size()||col.radius<=0.f)continue;float a[4]={col.offset[0],col.offset[1],col.offset[2],1.f},center[4];transform4(&worlds[(size_t)col.node*16],a,center);float delta[3]={tail[0]-center[0],tail[1]-center[1],tail[2]-center[2]};if(col.capsule){float b[4]={col.tail[0],col.tail[1],col.tail[2],1.f},end[4];transform4(&worlds[(size_t)col.node*16],b,end);float axis[3]={end[0]-center[0],end[1]-center[1],end[2]-center[2]};float denom=axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2];float t=denom>1e-8f?(delta[0]*axis[0]+delta[1]*axis[1]+delta[2]*axis[2])/denom:0.f;t=std::max(0.f,std::min(1.f,t));for(int k=0;k<3;k++)delta[k]-=axis[k]*t;}const float* colliderWorld=&worlds[(size_t)col.node*16];const float* jointWorld=&worlds[(size_t)joint.node*16];float colliderScale=std::max(springV3Length(colliderWorld),std::max(springV3Length(colliderWorld+4),springV3Length(colliderWorld+8)));float jointScale=std::max(springV3Length(jointWorld),std::max(springV3Length(jointWorld+4),springV3Length(jointWorld+8)));float dist=springV3Length(delta),minimum=col.radius*colliderScale+joint.hitRadius*jointScale;if(dist<minimum){float direction[3];if(dist<1e-6f){for(int k=0;k<3;k++)direction[k]=tail[k]-jointPos[k];if(springV3Length(direction)<1e-8f){direction[0]=0.f;direction[1]=0.f;direction[2]=1.f;}}else for(int k=0;k<3;k++)direction[k]=delta[k]/dist;springV3Normalize(direction);float penetration=minimum-dist;for(int k=0;k<3;k++)tail[k]+=direction[k]*penetration;float radial[3]={tail[0]-jointPos[0],tail[1]-jointPos[1],tail[2]-jointPos[2]};float l=springV3Length(radial);if(l>1e-8f)for(int k=0;k<3;k++)tail[k]=jointPos[k]+radial[k]*(boneLength/l);}}}
}
static void updateSpringBones(GLBModel& model,std::vector<GLBNode>& nodes){
 if(model.vrm.springChains.empty()||nodes.empty())return;
 auto now=std::chrono::steady_clock::now();
 float frameDt=model.springClockInitialized?std::chrono::duration<float>(now-model.lastSpringUpdate).count():0.f;
 model.lastSpringUpdate=now;
 model.springClockInitialized=true;
 frameDt=std::max(0.f,std::min(.1f,frameDt));
 if(model.springStates.size()!=model.vrm.springChains.size())model.springStates.resize(model.vrm.springChains.size());
 const float fixedStep=1.f/60.f;
 int steps=std::max(1,std::min(6,(int)ceilf(frameDt/fixedStep)));
 float dt=frameDt>0.f?frameDt/(float)steps:0.f;

 for(size_t ci=0;ci<model.vrm.springChains.size();ci++){
  const auto& chain=model.vrm.springChains[ci];
  auto& states=model.springStates[ci];
  if(states.size()!=chain.joints.size())states.resize(chain.joints.size());

  // The final node in a VRM spring chain is a tail marker, not a simulated joint.
  for(size_t ji=0;ji+1<chain.joints.size();ji++){
   const auto& joint=chain.joints[ji];
   const auto& tailJoint=chain.joints[ji+1];
   const int node=joint.node;
   const int tailNode=tailJoint.node;
   if(node<0||tailNode<0||(size_t)node>=nodes.size()||(size_t)tailNode>=nodes.size())continue;

   std::vector<float> worlds(nodes.size()*16);
   std::vector<unsigned char> worldDone(nodes.size(),0);
   for(size_t n=0;n<nodes.size();n++)worldNode((int)n,nodes,worlds,worldDone);
   std::vector<float> worldRotations(nodes.size()*4);
   std::vector<unsigned char> rotationDone(nodes.size(),0);
   for(size_t n=0;n<nodes.size();n++)worldQuat((int)n,nodes,worldRotations,rotationDone);

   float jointPos[3]={worlds[(size_t)node*16+12],worlds[(size_t)node*16+13],worlds[(size_t)node*16+14]};
   float tailPos[3];
   if(tailJoint.virtualTail){
    int previousNode=ji>0?chain.joints[ji-1].node:nodes[(size_t)node].parent;
    float direction[3]={0.f,1.f,0.f};
    if(previousNode>=0&&(size_t)previousNode<nodes.size()){
     for(int k=0;k<3;k++)direction[k]=jointPos[k]-worlds[(size_t)previousNode*16+12+k];
    }
    if(springV3Length(direction)<1e-8f){
     const float up[3]={0.f,1.f,0.f};
     springQuatRotate(&worldRotations[(size_t)node*4],up,direction);
    }
    springV3Normalize(direction);
    for(int k=0;k<3;k++)tailPos[k]=jointPos[k]+direction[k]*.07f;
   }else{
    for(int k=0;k<3;k++)tailPos[k]=worlds[(size_t)tailNode*16+12+k];
   }
   float restDir[3]={tailPos[0]-jointPos[0],tailPos[1]-jointPos[1],tailPos[2]-jointPos[2]};
   float boneLength=springV3Length(restDir);
   if(boneLength<1e-6f)continue;
   springV3Normalize(restDir);

   auto& state=states[ji];
   float jointWorldQ[4];
   std::memcpy(jointWorldQ,&worldRotations[(size_t)node*4],sizeof(jointWorldQ));
   if(!state.initialized){
    std::memcpy(state.current,tailPos,sizeof(tailPos));
    std::memcpy(state.previous,tailPos,sizeof(tailPos));
    std::memcpy(state.lastOrigin,jointPos,sizeof(jointPos));
    std::memcpy(state.lastWorldRotation,jointWorldQ,sizeof(jointWorldQ));
    state.initialized=true;
   }else{
    // Carry the Verlet state with animated/root motion so turning and translation
    // do not leave the spring tail behind in stale world space.
    float inverseLast[4],deltaQ[4];
    quatInv(state.lastWorldRotation,inverseLast);
    quatMul(jointWorldQ,inverseLast,deltaQ);
    float currentOffset[3]={state.current[0]-state.lastOrigin[0],state.current[1]-state.lastOrigin[1],state.current[2]-state.lastOrigin[2]};
    float previousOffset[3]={state.previous[0]-state.lastOrigin[0],state.previous[1]-state.lastOrigin[1],state.previous[2]-state.lastOrigin[2]};
    float rotatedCurrent[3],rotatedPrevious[3];
    springQuatRotate(deltaQ,currentOffset,rotatedCurrent);
    springQuatRotate(deltaQ,previousOffset,rotatedPrevious);
    for(int k=0;k<3;k++){
     state.current[k]=jointPos[k]+rotatedCurrent[k];
     state.previous[k]=jointPos[k]+rotatedPrevious[k];
    }
    std::memcpy(state.lastOrigin,jointPos,sizeof(jointPos));
    std::memcpy(state.lastWorldRotation,jointWorldQ,sizeof(jointWorldQ));
   }

   for(int step=0;step<steps;step++){
    if(dt<=0.f)break;
    float drag=std::max(0.f,std::min(1.f,joint.dragForce));
    float gravityDir[3]={joint.gravityDir[0],joint.gravityDir[1],joint.gravityDir[2]};
    springV3Normalize(gravityDir);
    float next[3];
    for(int k=0;k<3;k++){
     float inertia=(state.current[k]-state.previous[k])*(1.f-drag);
     float force=restDir[k]*joint.stiffness+gravityDir[k]*joint.gravityPower;
     next[k]=state.current[k]+inertia+force*dt;
    }
    float radial[3]={next[0]-jointPos[0],next[1]-jointPos[1],next[2]-jointPos[2]};
    float radialLength=springV3Length(radial);
    if(radialLength>1e-8f)for(int k=0;k<3;k++)next[k]=jointPos[k]+radial[k]*(boneLength/radialLength);
    springApplyColliders(model,chain,worlds,joint,jointPos,boneLength,next);
    std::memcpy(state.previous,state.current,sizeof(state.current));
    std::memcpy(state.current,next,sizeof(next));
   }

   float desiredWorld[3]={state.current[0]-jointPos[0],state.current[1]-jointPos[1],state.current[2]-jointPos[2]};
   springV3Normalize(desiredWorld);
   float parentWorldQ[4]={0,0,0,1};
   int parent=nodes[(size_t)node].parent;
   if(parent>=0&&(size_t)parent<nodes.size())std::memcpy(parentWorldQ,&worldRotations[(size_t)parent*4],sizeof(parentWorldQ));
   float inverseParent[4],desiredParent[3];
   quatInv(parentWorldQ,inverseParent);
   springQuatRotate(inverseParent,desiredWorld,desiredParent);

   // Use the actual vector from this joint to the next listed joint. This also
   // handles valid VRM chains that skip intermediate glTF nodes.
   float inverseJoint[4],worldTailVector[3]={tailPos[0]-jointPos[0],tailPos[1]-jointPos[1],tailPos[2]-jointPos[2]},localTail[3];
   quatInv(jointWorldQ,inverseJoint);
   springQuatRotate(inverseJoint,worldTailVector,localTail);
   float baseQ[4],baseDir[3],deltaQ[4],newQ[4];
   localQuat(nodes[(size_t)node],baseQ);
   springQuatRotate(baseQ,localTail,baseDir);
   springV3Normalize(baseDir);
   springQuatFromTo(baseDir,desiredParent,deltaQ);
   quatMul(deltaQ,baseQ,newQ);
   normalizeQuat(newQ);
   ensureNodeTRS(nodes[(size_t)node]);
   std::memcpy(nodes[(size_t)node].q,newQ,sizeof(newQ));
  }
 }
}
bool glbLoadModel(const char* name,const unsigned char* bytes,size_t size){
 const auto modelLoadStart=std::chrono::steady_clock::now();gTextureCache.clear();
 if(!name||!bytes||size<20||!ensureProgram())return false;cgltf_options options{};cgltf_data* data=nullptr;cgltf_result result=cgltf_parse(&options,bytes,size,&data);if(result!=cgltf_result_success||!data){GLBLOG("parse failed %s (%d)",name,(int)result);return false;}static bool vrmSelfTestDone=false;if(!vrmSelfTestDone){vrmSelfTestDone=true;GLBLOG("VRM parser self-test: %s",vrmParserSelfTest()?"PASS":"FAIL");}VRMInfo vrmInfo;vrmInspectExtensions(data,&vrmInfo);result=cgltf_load_buffers(&options,data,nullptr);if(result!=cgltf_result_success){GLBLOG("buffer load failed %s (%d)",name,(int)result);cgltf_free(data);return false;}
 GLBModel model;model.vrm=std::move(vrmInfo);model.nodes.resize(data->nodes_count);for(cgltf_size i=0;i<data->nodes_count;i++){auto* src=&data->nodes[i];auto& n=model.nodes[i];n.parent=src->parent?(int)(src->parent-data->nodes):-1;n.hasMatrix=src->has_matrix;if(src->has_matrix)std::memcpy(n.matrix,src->matrix,sizeof(n.matrix));else{if(src->has_translation)std::memcpy(n.t,src->translation,sizeof(n.t));if(src->has_rotation)std::memcpy(n.q,src->rotation,sizeof(n.q));if(src->has_scale)std::memcpy(n.s,src->scale,sizeof(n.s));}if(src->mesh)for(cgltf_size p=0;p<src->mesh->primitives_count;p++){GLBPrimitive part;int skinIndex=src->skin?(int)(src->skin-data->skins):-1;if(buildPrimitive(&src->mesh->primitives[p],(int)i,skinIndex,part)){int mi=src->mesh->primitives[p].material?(int)(src->mesh->primitives[p].material-data->materials):-1;part.meshIndex=(int)(src->mesh-data->meshes);part.materialIndex=mi;applyMtoon(part,mi,model.vrm);model.parts.push_back(std::move(part));}}}
 for(cgltf_size si=0;si<data->skins_count;si++){auto& src=data->skins[si];GLBSkin skin;for(cgltf_size j=0;j<src.joints_count;j++)skin.joints.push_back((int)(src.joints[j]-data->nodes));skin.inverseBind.resize(src.joints_count*16);for(cgltf_size j=0;j<src.joints_count;j++)for(int k=0;k<16;k++)skin.inverseBind[j*16+k]=(k%5==0)?1.f:0.f;if(src.inverse_bind_matrices&&src.inverse_bind_matrices->count==src.joints_count)cgltf_accessor_unpack_floats(src.inverse_bind_matrices,skin.inverseBind.data(),skin.inverseBind.size());model.skins.push_back(std::move(skin));}
 for(cgltf_size ai=0;ai<data->animations_count;ai++){auto& src=data->animations[ai];GLBClip clip;clip.name=src.name?src.name:"animation";for(cgltf_size ci=0;ci<src.channels_count;ci++){auto& channel=src.channels[ci];if(!channel.sampler||!channel.sampler->input||!channel.sampler->output||!channel.target_node)continue;GLBAnimChannel ch;ch.node=(int)(channel.target_node-data->nodes);ch.path=(int)channel.target_path;ch.interpolation=(int)channel.sampler->interpolation;ch.components=(int)cgltf_num_components(channel.sampler->output->type);ch.cubic=channel.sampler->interpolation==cgltf_interpolation_type_cubic_spline;if((channel.target_path==cgltf_animation_path_type_rotation&&ch.components!=4)||((channel.target_path==cgltf_animation_path_type_translation||channel.target_path==cgltf_animation_path_type_scale)&&ch.components!=3)||(channel.target_path!=cgltf_animation_path_type_rotation&&channel.target_path!=cgltf_animation_path_type_translation&&channel.target_path!=cgltf_animation_path_type_scale))continue;ch.times.resize(channel.sampler->input->count);ch.values.resize(channel.sampler->output->count*(cgltf_size)ch.components);if(ch.cubic&&channel.sampler->output->count!=channel.sampler->input->count*3)continue;if(!ch.cubic&&channel.sampler->output->count!=channel.sampler->input->count)continue;cgltf_accessor_unpack_floats(channel.sampler->input,ch.times.data(),ch.times.size());cgltf_accessor_unpack_floats(channel.sampler->output,ch.values.data(),ch.values.size());if(!ch.times.empty())clip.duration=std::max(clip.duration,ch.times.back());clip.channels.push_back(std::move(ch));}if(!clip.channels.empty()){GLBLOG("%s animation %zu: %s (%.2fs)",name,model.clips.size(),clip.name.c_str(),clip.duration);model.clips.push_back(std::move(clip));}}
 if(model.parts.empty()){float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};for(cgltf_size m=0;m<data->meshes_count;m++)for(cgltf_size p=0;p<data->meshes[m].primitives_count;p++){GLBPrimitive part;if(buildPrimitive(&data->meshes[m].primitives[p],-1,-1,part)){part.node=-1;part.meshIndex=(int)m;int mi=data->meshes[m].primitives[p].material?(int)(data->meshes[m].primitives[p].material-data->materials):-1;part.materialIndex=mi;applyMtoon(part,mi,model.vrm);model.parts.push_back(std::move(part));}}(void)identity;}
 cgltf_free(data);if(model.parts.empty()){GLBLOG("no drawable mesh in %s",name);return false;}float minX=1e30f,maxX=-1e30f,minY=1e30f,maxY=-1e30f,minZ=1e30f,maxZ=-1e30f;for(const auto& part:model.parts)for(const auto& vertex:part.sourceVertices){minX=std::min(minX,vertex.p[0]);maxX=std::max(maxX,vertex.p[0]);minY=std::min(minY,vertex.p[1]);maxY=std::max(maxY,vertex.p[1]);minZ=std::min(minZ,vertex.p[2]);maxZ=std::max(maxZ,vertex.p[2]);}GLBLOG("%s local bounds X[%.3f,%.3f] Y[%.3f,%.3f] Z[%.3f,%.3f]",name,minX,maxX,minY,maxY,minZ,maxZ);auto old=gModels.find(name);if(old!=gModels.end()){for(auto& p:old->second.parts){glDeleteBuffers(1,&p.vbo);glDeleteBuffers(1,&p.ebo);glDeleteVertexArrays(1,&p.vao);if(p.baseTex)glDeleteTextures(1,&p.baseTex);if(p.mrTex)glDeleteTextures(1,&p.mrTex);if(p.normalTex)glDeleteTextures(1,&p.normalTex);if(p.aoTex)glDeleteTextures(1,&p.aoTex);}gModels.erase(old);}const auto modelLoadMs=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-modelLoadStart).count();GLBLOG("loaded %s: %zu primitives, %zu nodes, %zu animation clips in %lldms",name,model.parts.size(),model.nodes.size(),model.clips.size(),(long long)modelLoadMs);gModels.emplace(name,std::move(model));return true;
}
bool glbSetExpression(const char* modelName,const char* expression,float weight){if(!modelName||!expression)return false;auto it=gModels.find(modelName);if(it==gModels.end()||!it->second.vrm.valid)return false;std::string key(expression);for(const auto& ex:it->second.vrm.expressions){if(ex.name==key||ex.name=="preset."+key||ex.name=="custom."+key){it->second.expressionWeights[ex.name]=std::max(0.f,std::min(1.f,weight));return true;}}return false;}
bool glbGetVRMInfo(const char* modelName,VRMInfo* out){if(!modelName||!out)return false;auto it=gModels.find(modelName);if(it==gModels.end()||!it->second.vrm.valid)return false;*out=it->second.vrm;return true;}
void glbClearExpressions(const char* modelName){if(!modelName)return;auto it=gModels.find(modelName);if(it!=gModels.end())it->second.expressionWeights.clear();}
int glbFindAnimation(const char* modelName,const char* clipName){
 if(!modelName||!clipName)return -1;
 auto it=gModels.find(modelName);if(it==gModels.end())return -1;
 for(size_t i=0;i<it->second.clips.size();i++)if(it->second.clips[i].name==clipName)return (int)i;
 return -1;
}

static void applyNodeConstraints(const GLBModel& model,std::vector<GLBNode>& nodes){if(model.vrm.nodeConstraints.empty())return;for(const auto& constraint:model.vrm.nodeConstraints){int target=constraint.node,source=constraint.source;if(target<0||source<0||(size_t)target>=nodes.size()||(size_t)source>=nodes.size()||target==source)continue;float weight=std::max(0.f,std::min(1.f,constraint.weight));if(weight<=0.f)continue;std::vector<float> world(nodes.size()*16),qworld(nodes.size()*4);std::vector<unsigned char> done(nodes.size(),0),qdone(nodes.size(),0);for(size_t i=0;i<nodes.size();i++){worldNode((int)i,nodes,world,done);worldQuat((int)i,nodes,qworld,qdone);}float sourceWorldQ[4],parentQ[4]={0,0,0,1};std::memcpy(sourceWorldQ,&qworld[(size_t)source*4],sizeof(sourceWorldQ));int parent=nodes[(size_t)target].parent;if(parent>=0)std::memcpy(parentQ,&qworld[(size_t)parent*4],sizeof(parentQ));float invParent[4];quatInv(parentQ,invParent);float desiredLocal[4];quatMul(invParent,sourceWorldQ,desiredLocal);float current[4];localQuat(nodes[(size_t)target],current);float desired[4];if(constraint.type=="rotation"){std::memcpy(desired,desiredLocal,sizeof(desired));}
 else if(constraint.type=="roll"){float axis[3]={constraint.axis[0],constraint.axis[1],constraint.axis[2]};springV3Normalize(axis);float projected=desiredLocal[0]*axis[0]+desiredLocal[1]*axis[1]+desiredLocal[2]*axis[2];float twist[4]={axis[0]*projected,axis[1]*projected,axis[2]*projected,desiredLocal[3]};normalizeQuat(twist);std::memcpy(desired,twist,sizeof(desired));}
 else if(constraint.type=="aim"){float targetPos[3]={world[(size_t)target*16+12],world[(size_t)target*16+13],world[(size_t)target*16+14]},sourcePos[3]={world[(size_t)source*16+12],world[(size_t)source*16+13],world[(size_t)source*16+14]},direction[3]={sourcePos[0]-targetPos[0],sourcePos[1]-targetPos[1],sourcePos[2]-targetPos[2]};springV3Normalize(direction);float desiredParent[3];springQuatRotate(invParent,direction,desiredParent);float currentAxis[3];springQuatRotate(current,constraint.axis,currentAxis);springV3Normalize(currentAxis);float delta[4];springQuatFromTo(currentAxis,desiredParent,delta);quatMul(delta,current,desired);}
 else continue;float result[4];slerp(current,desired,weight,result);ensureNodeTRS(nodes[(size_t)target]);std::memcpy(nodes[(size_t)target].q,result,sizeof(result));}}
static bool glbNodeIncluded(int node,const int* filter,int count){if(!filter||count<=0)return true;for(int i=0;i<count;i++)if(filter[i]==node)return true;return false;}
bool glbDrawModel(const char* name,const float* vp,const float* world,const float* viewPos,float animTime,int clipIndex,bool loop,const int* nodeFilter,int nodeFilterCount){
 auto it=gModels.find(name?name:"");if(it==gModels.end()){GLBLOG("draw skipped: model not loaded: %s",name?name:"(null)");return false;}if(!vp||!world||!viewPos||!ensureProgram()){GLBLOG("draw skipped: invalid matrices or GLB shader unavailable for %s",name);return false;}auto& model=it->second;std::vector<GLBNode> nodes;if(model.externalPoseActive)nodes=model.externalPose;else sampleClip(model,clipIndex,animTime,loop,nodes);applyNodeConstraints(model,nodes);updateSpringBones(model,nodes);if(model.externalPoseActive)model.externalPose=nodes;std::vector<float> worlds(nodes.size()*16);std::vector<unsigned char> done(nodes.size(),0);for(size_t i=0;i<nodes.size();i++)worldNode((int)i,nodes,worlds,done);
 glUseProgram(gProgram);glUniform1i(gBaseTex,0);glUniform1i(gMrTex,1);glUniform1i(gNormalTex,2);glUniform1i(gAoTex,3);glUniformMatrix4fv(gLightVP,1,GL_FALSE,gShadowMatrix);glUniform1i(gHasShadow,gShadowEnabled?1:0);glUniform1i(gShadowMapLoc,5);glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,gShadowTexture);glUniform1i(gEnvironmentLoc,4);glUniform1i(gHasEnvironment,gEnvironmentTexture?1:0);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,gEnvironmentTexture);
 std::vector<const GLBPrimitive*> drawParts;drawParts.reserve(model.parts.size());for(const auto& part:model.parts)if(glbNodeIncluded(part.node,nodeFilter,nodeFilterCount))drawParts.push_back(&part);auto partDistance=[&](const GLBPrimitive* part){float x=0.f,y=0.f,z=0.f;if(part->node>=0&&(size_t)part->node<nodes.size()){x=worlds[(size_t)part->node*16+12];y=worlds[(size_t)part->node*16+13];z=worlds[(size_t)part->node*16+14];}float wx=world[0]*x+world[4]*y+world[8]*z+world[12],wy=world[1]*x+world[5]*y+world[9]*z+world[13],wz=world[2]*x+world[6]*y+world[10]*z+world[14];float dx=wx-viewPos[0],dy=wy-viewPos[1],dz=wz-viewPos[2];return dx*dx+dy*dy+dz*dz;};std::stable_sort(drawParts.begin(),drawParts.end(),[&](const GLBPrimitive* a,const GLBPrimitive* b){bool ab=a->alphaMode==cgltf_alpha_mode_blend,bb=b->alphaMode==cgltf_alpha_mode_blend;if(ab!=bb)return !ab;return ab?partDistance(a)>partDistance(b):false;});for(const auto* partPtr:drawParts){const auto& p=*partPtr;float drawColor[4],drawShadeColor[3],uvScale[2]={1.f,1.f},uvOffset[2]={0.f,0.f};std::memcpy(drawColor,p.color,sizeof(drawColor));std::memcpy(drawShadeColor,p.shadeColor,sizeof(drawShadeColor));for(const auto& ex:model.vrm.expressions){auto wi=model.expressionWeights.find(ex.name);if(wi==model.expressionWeights.end()||wi->second<=0.f)continue;float ew=ex.isBinary?(wi->second>.5f?1.f:0.f):std::max(0.f,std::min(1.f,wi->second));for(const auto& bind:ex.materialColorBinds)if(bind.material==p.materialIndex){if(bind.type=="color")for(int k=0;k<4;k++)drawColor[k]+=(bind.targetValue[k]-p.color[k])*ew;else if(bind.type=="shadeColor")for(int k=0;k<3;k++)drawShadeColor[k]+=(bind.targetValue[k]-p.shadeColor[k])*ew;}for(const auto& bind:ex.textureTransformBinds)if(bind.material==p.materialIndex){for(int k=0;k<2;k++){uvScale[k]+=(bind.scale[k]-1.f)*ew;uvOffset[k]+=bind.offset[k]*ew;}}}if(p.doubleSided)glDisable(GL_CULL_FACE);else glEnable(GL_CULL_FACE);float nodeWorld[16],m[16],mvp[16];if(p.node>=0&&!nodes.empty())std::memcpy(nodeWorld,&worlds[p.node*16],sizeof(nodeWorld));else{for(int k=0;k<16;k++)nodeWorld[k]=(k%5==0)?1.f:0.f;}bool hasMorph=false;for(const auto& bind:model.vrm.expressions)for(const auto& mb:bind.morphBinds){auto w=model.expressionWeights.find(bind.name);if(w!=model.expressionWeights.end()&&w->second>0.f&&(mb.node==p.node||(mb.legacyMeshBinding&&mb.mesh==p.meshIndex))&&mb.targetIndex>=0&&(size_t)mb.targetIndex<p.morphTargets.size())hasMorph=true;}bool hasSkin=p.skin>=0&&p.skin<(int)model.skins.size()&&p.node>=0;if(hasMorph||hasSkin){std::vector<GLBVertex> deformed=p.sourceVertices;if(hasMorph){for(const auto& ex:model.vrm.expressions){auto wi=model.expressionWeights.find(ex.name);if(wi==model.expressionWeights.end()||wi->second<=0.f)continue;float ew=ex.isBinary?(wi->second>.5f?1.f:0.f):std::max(0.f,std::min(1.f,wi->second));for(const auto& bind:ex.morphBinds){if((bind.node!=p.node&&!(bind.legacyMeshBinding&&bind.mesh==p.meshIndex))||bind.targetIndex<0||(size_t)bind.targetIndex>=p.morphTargets.size())continue;const auto& target=p.morphTargets[(size_t)bind.targetIndex];float weight=ew*bind.weight;if(weight<=0.f)continue;for(size_t vi=0;vi<deformed.size();vi++){if(target[0].size()==deformed.size()*3)for(int k=0;k<3;k++)deformed[vi].p[k]+=target[0][vi*3+k]*weight;if(target[1].size()==deformed.size()*3)for(int k=0;k<3;k++)deformed[vi].n[k]+=target[1][vi*3+k]*weight;}}}}if(hasSkin){float invMesh[16];if(invert4(nodeWorld,invMesh)){const auto& skin=model.skins[p.skin];for(size_t vi=0;vi<deformed.size();vi++){float pos[4]={0,0,0,0},normal[4]={0,0,0,0};for(int k=0;k<4;k++){float w=deformed[vi].weights[k];int ji=deformed[vi].joints[k];if(w<=0||ji<0||ji>=(int)skin.joints.size())continue;int jointNode=skin.joints[ji];if(jointNode<0||jointNode>=(int)nodes.size())continue;float temp[16],sm[16];multiply(&worlds[jointNode*16],&skin.inverseBind[ji*16],temp);multiply(invMesh,temp,sm);float v[4]={deformed[vi].p[0],deformed[vi].p[1],deformed[vi].p[2],1},n[4]={deformed[vi].n[0],deformed[vi].n[1],deformed[vi].n[2],0},tv[4],tn[4];transform4(sm,v,tv);transform4(sm,n,tn);for(int q=0;q<3;q++){pos[q]+=tv[q]*w;normal[q]+=tn[q]*w;}}float nl=sqrtf(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);for(int q=0;q<3;q++){deformed[vi].p[q]=pos[q];deformed[vi].n[q]=nl>1e-6f?normal[q]/nl:deformed[vi].n[q];}}}}glBindBuffer(GL_ARRAY_BUFFER,p.vbo);glBufferSubData(GL_ARRAY_BUFFER,0,deformed.size()*sizeof(GLBVertex),deformed.data());}multiply(world,nodeWorld,m);multiply(vp,m,mvp);glUniformMatrix4fv(gMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(gModel,1,GL_FALSE,m);glUniform4fv(gColor,1,drawColor);glUniform1f(gMetallic,p.metallic);glUniform1f(gRoughness,p.roughness);glUniform1f(gNormalScale,p.normalScale);glUniform1i(gUseMtoon,p.useMtoon?1:0);glUniform1f(gToony,p.toony);glUniform1f(gShift,p.shift);glUniform3fv(gShadeColor,1,drawShadeColor);glUniform2fv(gUvScale,1,uvScale);glUniform2fv(gUvOffset,1,uvOffset);glUniform1f(gRimPower,p.rimPower);glUniform1f(gRimLift,p.rimLift);glUniform1i(gAlphaMode,p.alphaMode);glUniform1f(gAlphaCutoff,p.alphaCutoff);glUniform3fv(gViewPos,1,viewPos);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,p.baseTex);glUniform1i(gHasBase,p.baseTex?1:0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,p.mrTex);glUniform1i(gHasMr,p.mrTex?1:0);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,p.normalTex);glUniform1i(gHasNormal,p.normalTex?1:0);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,p.aoTex);glUniform1i(gHasAo,p.aoTex?1:0);glUniform1f(gAoStrength,p.aoStrength);if(p.alphaMode==cgltf_alpha_mode_blend){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}else{glDisable(GL_BLEND);glDepthMask(GL_TRUE);}glBindVertexArray(p.vao);glDrawElements(GL_TRIANGLES,p.count,GL_UNSIGNED_INT,0);glDepthMask(GL_TRUE);glDisable(GL_BLEND);}
 glActiveTexture(GL_TEXTURE0);glEnable(GL_CULL_FACE);return true;
}

static GLuint ensureDepthProgram(){
 if(gDepthProgram)return gDepthProgram;
 const char* vs=R"(#version 300 es
 layout(location=0)in vec3 aPos;layout(location=2)in vec2 aUV;uniform mat4 uLightMVP;out vec2 vUV;void main(){vUV=aUV;gl_Position=uLightMVP*vec4(aPos,1.0);})";
 const char* fs=R"(#version 300 es
 precision highp float;in vec2 vUV;uniform sampler2D uBaseTex;uniform int uAlphaMode;uniform int uHasBase;uniform float uCutoff;void main(){if(uAlphaMode>0&&uHasBase==1){float a=texture(uBaseTex,vUV).a;if(a<uCutoff)discard;}})";
 GLuint v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);if(!v||!f)return 0;
 gDepthProgram=glCreateProgram();glAttachShader(gDepthProgram,v);glAttachShader(gDepthProgram,f);glLinkProgram(gDepthProgram);glDeleteShader(v);glDeleteShader(f);GLint ok=0;glGetProgramiv(gDepthProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(gDepthProgram,sizeof(log),nullptr,log);GLBLOG("shadow depth program: %s",log);glDeleteProgram(gDepthProgram);gDepthProgram=0;}return gDepthProgram;
}
void glbSetShadowMap(GLuint texture,const float* matrix,bool enabled){gShadowTexture=texture;gShadowEnabled=enabled&&texture&&matrix;if(matrix)std::memcpy(gShadowMatrix,matrix,sizeof(gShadowMatrix));}
void glbSetEnvironmentTexture(GLuint texture){gEnvironmentTexture=texture;}
bool glbDrawModelShadow(const char* name,const float* lightVP,const float* world,const int* nodeFilter,int nodeFilterCount){
 auto it=gModels.find(name?name:"");if(it==gModels.end()||!lightVP||!world||!ensureDepthProgram())return false;
 auto& model=it->second;std::vector<GLBNode> nodes=model.nodes;std::vector<float> worlds(nodes.size()*16);std::vector<unsigned char> done(nodes.size(),0);for(size_t i=0;i<nodes.size();i++)worldNode((int)i,nodes,worlds,done);
 glUseProgram(gDepthProgram);GLint mvpLoc=glGetUniformLocation(gDepthProgram,"uLightMVP"),baseLoc=glGetUniformLocation(gDepthProgram,"uBaseTex"),alphaLoc=glGetUniformLocation(gDepthProgram,"uAlphaMode"),hasBaseLoc=glGetUniformLocation(gDepthProgram,"uHasBase"),cutLoc=glGetUniformLocation(gDepthProgram,"uCutoff");glUniform1i(baseLoc,0);
 for(const auto& p:model.parts){if(!glbNodeIncluded(p.node,nodeFilter,nodeFilterCount))continue;float nodeWorld[16],m[16],mvp[16];if(p.node>=0&&!nodes.empty())std::memcpy(nodeWorld,&worlds[(size_t)p.node*16],sizeof(nodeWorld));else for(int k=0;k<16;k++)nodeWorld[k]=(k%5==0)?1.f:0.f;multiply(world,nodeWorld,m);multiply(lightVP,m,mvp);glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mvp);glUniform1i(alphaLoc,p.alphaMode);glUniform1i(hasBaseLoc,p.baseTex?1:0);glUniform1f(cutLoc,p.alphaCutoff);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,p.baseTex);if(p.doubleSided)glDisable(GL_CULL_FACE);else glEnable(GL_CULL_FACE);glBindVertexArray(p.vao);glDrawElements(GL_TRIANGLES,p.count,GL_UNSIGNED_INT,0);}
 glEnable(GL_CULL_FACE);glActiveTexture(GL_TEXTURE0);return true;
}
bool glbGetModelBounds(const char* name,GLBModelBounds* out,const int* nodeFilter,int nodeFilterCount){
 auto it=gModels.find(name?name:"");if(it==gModels.end()||it->second.parts.empty())return false;
 const auto& model=it->second;std::vector<GLBNode> nodes=model.nodes;
 std::vector<float> worlds(nodes.size()*16);std::vector<unsigned char> done(nodes.size(),0);
 for(size_t i=0;i<nodes.size();i++)worldNode((int)i,nodes,worlds,done);
 GLBModelBounds b{1e30f,-1e30f,1e30f,-1e30f,1e30f,-1e30f};bool any=false;
 for(const auto& part:model.parts){if(!glbNodeIncluded(part.node,nodeFilter,nodeFilterCount)||part.sourceVertices.empty())continue;float nodeWorld[16];
  if(part.node>=0&&!nodes.empty())std::memcpy(nodeWorld,&worlds[(size_t)part.node*16],sizeof(nodeWorld));
  else for(int k=0;k<16;k++)nodeWorld[k]=(k%5==0)?1.f:0.f;
  for(const auto& vertex:part.sourceVertices){float v[4]={vertex.p[0],vertex.p[1],vertex.p[2],1.f},t[4];transform4(nodeWorld,v,t);
   b.minX=std::min(b.minX,t[0]);b.maxX=std::max(b.maxX,t[0]);b.minY=std::min(b.minY,t[1]);b.maxY=std::max(b.maxY,t[1]);b.minZ=std::min(b.minZ,t[2]);b.maxZ=std::max(b.maxZ,t[2]);any=true;
  }
 }
 if(!any||!std::isfinite(b.minX)||!std::isfinite(b.maxY)||b.maxY-b.minY<.001f)return false;
 if(out)*out=b;return true;
}
int glbGetModelColliderBoxes(const char* name,GLBColliderBox* out,int capacity,const int* nodeFilter,int nodeFilterCount){
 auto it=gModels.find(name?name:"");if(it==gModels.end())return 0;
 const auto& model=it->second;std::vector<GLBNode> nodes=model.nodes;
 std::vector<float> worlds(nodes.size()*16);std::vector<unsigned char> done(nodes.size(),0);
 for(size_t i=0;i<nodes.size();i++)worldNode((int)i,nodes,worlds,done);
 int count=0;
 for(const auto& part:model.parts){
  if(!glbNodeIncluded(part.node,nodeFilter,nodeFilterCount)||part.sourceVertices.empty())continue;
  float nodeWorld[16];if(part.node>=0&&!nodes.empty())std::memcpy(nodeWorld,&worlds[part.node*16],sizeof(nodeWorld));else for(int k=0;k<16;k++)nodeWorld[k]=(k%5==0)?1.f:0.f;
  GLBColliderBox b{1e30f,-1e30f,1e30f,-1e30f,1e30f,-1e30f};
  for(const auto& vertex:part.sourceVertices){float v[4]={vertex.p[0],vertex.p[1],vertex.p[2],1.f},t[4];transform4(nodeWorld,v,t);b.minX=std::min(b.minX,t[0]);b.maxX=std::max(b.maxX,t[0]);b.minY=std::min(b.minY,t[1]);b.maxY=std::max(b.maxY,t[1]);b.minZ=std::min(b.minZ,t[2]);b.maxZ=std::max(b.maxZ,t[2]);}
  float sx=b.maxX-b.minX,sy=b.maxY-b.minY,sz=b.maxZ-b.minZ;
  // Ignore ground planes and paper-thin decorative surfaces; retain solid mesh bounds.
  if((sx>80.f&&sz>80.f)||sy<.12f||sx<.18f||sz<.18f)continue;
  if(out&&count<capacity)out[count]=b;count++;
 }
 return count;
}
void glbReleaseGpuResources(){
 for(auto& entry:gModels)for(auto& part:entry.second.parts){
  if(part.vao){glDeleteVertexArrays(1,&part.vao);part.vao=0;}
  if(part.vbo){glDeleteBuffers(1,&part.vbo);part.vbo=0;}
  if(part.ebo){glDeleteBuffers(1,&part.ebo);part.ebo=0;}
 }
 for(auto& entry:gTextureCache)if(entry.second)glDeleteTextures(1,&entry.second);
 gTextureCache.clear();
 if(gProgram){glDeleteProgram(gProgram);gProgram=0;}
 if(gDepthProgram){glDeleteProgram(gDepthProgram);gDepthProgram=0;}
 gShadowTexture=0;gEnvironmentTexture=0;gShadowEnabled=false;
}
void glbReleaseModels(){for(auto& entry:gModels)for(auto& p:entry.second.parts){glDeleteBuffers(1,&p.vbo);glDeleteBuffers(1,&p.ebo);glDeleteVertexArrays(1,&p.vao);if(p.baseTex)glDeleteTextures(1,&p.baseTex);if(p.mrTex)glDeleteTextures(1,&p.mrTex);if(p.normalTex)glDeleteTextures(1,&p.normalTex);}gModels.clear();if(gProgram){glDeleteProgram(gProgram);gProgram=0;}if(gDepthProgram){glDeleteProgram(gDepthProgram);gDepthProgram=0;}gShadowTexture=0;gEnvironmentTexture=0;gShadowEnabled=false;}
