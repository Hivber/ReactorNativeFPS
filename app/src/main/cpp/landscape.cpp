#include "landscape.h"
#include <GLES3/gl3.h>
#include <android/log.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "stb_image.h"

static GLuint groundProgram=0,groundFallbackProgram=0,shadowProgram=0,groundVao=0,groundVbo=0,groundEbo=0;
static GLuint shadowDepthTexture=0;static float shadowLightVP[16]={};
static GLuint groundBase=0,groundNormal=0,groundOrm=0,groundRoughness=0,groundAO=0,skyHdri=0;
static GLsizei groundIndexCount=0;
static constexpr int GRID=129, TEX=512;
static float clampf(float v,float a,float b){return std::max(a,std::min(b,v));}
static float hash(float x,float z){float v=sinf(x*127.1f+z*311.7f)*43758.5453f;return v-floorf(v);}
static float noise(float x,float z){float ix=floorf(x),iz=floorf(z),fx=x-ix,fz=z-iz;fx=fx*fx*(3-2*fx);fz=fz*fz*(3-2*fz);return (hash(ix,iz)*(1-fx)+hash(ix+1,iz)*fx)*(1-fz)+(hash(ix,iz+1)*(1-fx)+hash(ix+1,iz+1)*fx)*fz;}
static float terrain(float x,float z){float broad=noise(x*.018f+20,z*.018f+30)-.5f;float hills=sinf(x*.043f+z*.019f)*1.65f+cosf(z*.052f-x*.014f)*1.15f;float ridges=fabsf(sinf(x*.027f+z*.035f))*.8f;return hills+broad*5.2f+ridges-1.1f;}
float landscapeHeight(float x,float z){return terrain(x,z);}
bool landscapeCopyCollisionHeights(float* outSamples,int capacity,int* outCount,
                                   float* outOriginX,float* outOriginZ,float* outSpacing){
 if(!outSamples||capacity<GRID*GRID||!outCount||!outOriginX||!outOriginZ||!outSpacing)return false;
 const float origin=-100.0f,spacing=200.0f/(GRID-1);
 for(int z=0;z<GRID;z++)for(int x=0;x<GRID;x++)
  outSamples[z*GRID+x]=terrain(origin+x*spacing,origin+z*spacing);
 *outCount=GRID;*outOriginX=origin;*outOriginZ=origin;*outSpacing=spacing;return true;
}
static GLuint shader(GLenum type,const char* src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024]={};glGetShaderInfoLog(s,1024,nullptr,log);__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","shader compile failed (%u): %s",(unsigned)type,log);glDeleteShader(s);return 0;}return s;}
static GLuint program(const char* vs,const char* fs){GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);if(!a||!b){if(a)glDeleteShader(a);if(b)glDeleteShader(b);return 0;}GLuint p=glCreateProgram();glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[1024]={};glGetProgramInfoLog(p,1024,nullptr,log);__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","program link failed: %s",log);glDeleteProgram(p);return 0;}return p;}
static const char* GVS=R"(#version 300 es
precision highp float;layout(location=0)in vec3 aPos;layout(location=1)in vec3 aNormal;uniform mat4 uVP;uniform mat4 uLightVP;out vec3 vWorld;out vec3 vNormal;out vec4 vShadowCoord;
void main(){vWorld=aPos;vNormal=aNormal;vShadowCoord=uLightVP*vec4(aPos,1.0);gl_Position=uVP*vec4(aPos,1.0);})";
static const char* GFS=R"(#version 300 es
precision highp float;in vec3 vWorld;in vec3 vNormal;in vec4 vShadowCoord;uniform sampler2DShadow uShadowMap;uniform bool uShadowEnabled;uniform sampler2D uBase;uniform sampler2D uNormal;uniform sampler2D uOrm;uniform sampler2D uRough;uniform sampler2D uAO;out vec4 fragColor;
float calcShadow(vec3 n){
 if(!uShadowEnabled)return 1.0;
 vec3 p=vShadowCoord.xyz/max(vShadowCoord.w,0.0001)*0.5+0.5;
 if(p.x<0.0||p.x>1.0||p.y<0.0||p.y>1.0||p.z<0.0||p.z>1.0)return 1.0;
 vec3 L=normalize(vec3(-.42,.82,.31));
 float bias=max(.00025,.0011*(1.0-max(dot(normalize(n),L),0.0)));
 vec2 texel=1.0/vec2(textureSize(uShadowMap,0));
 float sum=0.0;
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)
  sum+=texture(uShadowMap,vec3(p.xy+vec2(float(x),float(y))*texel,p.z-bias));
 return sum/9.0;
}
void main(){vec2 uv=vWorld.xz*.045;vec3 base=texture(uBase,uv).rgb;vec3 geometric=normalize(vNormal);vec3 dp1=dFdx(vWorld),dp2=dFdy(vWorld);vec2 duv1=dFdx(uv),duv2=dFdy(uv);vec3 tangent=normalize(dp1*duv2.y-dp2*duv1.y);vec3 bitangent=normalize(-dp1*duv2.x+dp2*duv1.x);vec3 mapN=texture(uNormal,uv).xyz*2.0-1.0;vec3 n=normalize(mat3(tangent,bitangent,geometric)*mapN);float slope=1.0-clamp(geometric.y,0.0,1.0);float rock=smoothstep(.22,.72,slope+texture(uOrm,uv*1.7).r*.16);vec3 stone=vec3(.34,.35,.32);base=mix(base,stone,rock*.78);float road=1.0-smoothstep(2.4,4.2,abs(vWorld.x-sin(vWorld.z*.026)*3.5));vec3 gravel=vec3(.25,.24,.20)*(0.82+texture(uBase,uv*2.4).r*.5);base=mix(base,gravel,road*(1.0-rock));vec3 lightDir=normalize(vec3(-.42,.82,.31));float ndl=max(dot(n,lightDir),0.0);float shadow=calcShadow(n);float rough=clamp(texture(uRough,uv).r,.08,1.0);float ao=texture(uAO,uv).r;vec3 viewDir=normalize(vec3(0.0,1.0,0.0));vec3 halfDir=normalize(lightDir+viewDir);float spec=pow(max(dot(n,halfDir),0.0),mix(96.0,5.0,rough))*(1.0-rough)*.18;vec3 c=base*(.30+ndl*.78*shadow)*mix(.62,1.0,ao)+vec3(spec)*shadow;c=c/(c+vec3(1));c=pow(max(c,vec3(0)),vec3(1.0/2.2));fragColor=vec4(c,1);})";
static const char* FALLBACK_FS=R"(#version 300 es
precision highp float;in vec3 vWorld;in vec3 vNormal;out vec4 fragColor;
void main(){float n=0.5+0.5*sin(vWorld.x*.11)*cos(vWorld.z*.09);float slope=1.0-clamp(normalize(vNormal).y,0.0,1.0);vec3 grass=mix(vec3(.12,.22,.12),vec3(.24,.31,.17),n);vec3 rock=vec3(.29,.29,.25);vec3 c=mix(grass,rock,smoothstep(.25,.72,slope));float light=.48+.52*max(dot(normalize(vNormal),normalize(vec3(-.4,.82,.31))),0.0);fragColor=vec4(c*light,1.0);}
)";
static void texture(GLuint& id,const std::vector<unsigned char>& data,GLenum internal){glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexImage2D(GL_TEXTURE_2D,0,internal,TEX,TEX,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());glGenerateMipmap(GL_TEXTURE_2D);}
void landscapeInit(){groundProgram=program(GVS,GFS);
 const char* shadowVS=R"(#version 300 es
 precision highp float;layout(location=0)in vec3 aPos;uniform mat4 uMVP;
 void main(){gl_Position=uMVP*vec4(aPos,1.0);})";
 const char* shadowFS=R"(#version 300 es
 precision highp float;void main(){})";
 shadowProgram=program(shadowVS,shadowFS);if(!groundProgram){groundFallbackProgram=program(GVS,FALLBACK_FS);__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","using untextured fallback terrain shader");}
 std::vector<unsigned char> base(TEX*TEX*4),normal(TEX*TEX*4),orm(TEX*TEX*4);std::vector<float> h(TEX*TEX);
 for(int y=0;y<TEX;y++)for(int x=0;x<TEX;x++){float n=noise(x*.035f,y*.035f),m=noise(x*.12f+40,y*.12f+70),grain=noise(x*.42f+9,y*.42f+3);float patch=noise(x*.009f+100,y*.009f+60);float dirt=clampf((patch-.43f)*2.8f,0,1);float green=clampf(.22f+n*.15f+m*.09f+grain*.04f,0,1);float red=.13f+dirt*.22f+grain*.035f,gr=.25f+green*.35f-dirt*.12f,blue=.10f+dirt*.10f+grain*.025f;int o=(y*TEX+x)*4;base[o]=(unsigned char)(clampf(red,0,1)*255);base[o+1]=(unsigned char)(clampf(gr,0,1)*255);base[o+2]=(unsigned char)(clampf(blue,0,1)*255);base[o+3]=255;h[y*TEX+x]=n*.35f+m*.10f+grain*.025f;float rough=.78f+grain*.12f;orm[o]=255;orm[o+1]=(unsigned char)(clampf(rough,.5f,1)*255);orm[o+2]=0;orm[o+3]=255;}
 for(int y=0;y<TEX;y++)for(int x=0;x<TEX;x++){auto at=[&](int xx,int yy){return h[(yy&(TEX-1))*TEX+(xx&(TEX-1))];};float dx=(at(x+1,y)-at(x-1,y))*2.0f,dy=(at(x,y+1)-at(x,y-1))*2.0f;float nx=-dx,ny=-dy,nz=1,inv=1/sqrtf(nx*nx+ny*ny+nz*nz);int o=(y*TEX+x)*4;normal[o]=(unsigned char)((nx*inv*.5f+.5f)*255);normal[o+1]=(unsigned char)((ny*inv*.5f+.5f)*255);normal[o+2]=(unsigned char)((nz*inv*.5f+.5f)*255);normal[o+3]=255;}
 texture(groundBase,base,GL_SRGB8_ALPHA8);texture(groundNormal,normal,GL_RGBA8);texture(groundOrm,orm,GL_RGBA8);
 std::vector<float> verts;std::vector<unsigned int> indices;verts.reserve(GRID*GRID*6);indices.reserve((GRID-1)*(GRID-1)*6);
 for(int z=0;z<GRID;z++)for(int x=0;x<GRID;x++){float wx=-100.f+x*(200.f/(GRID-1)),wz=-100.f+z*(200.f/(GRID-1)),y=terrain(wx,wz);float dx=terrain(wx+.25f,wz)-terrain(wx-.25f,wz),dz=terrain(wx,wz+.25f)-terrain(wx,wz-.25f);float nx=-dx,ny=.5f,nz=-dz,l=sqrtf(nx*nx+ny*ny+nz*nz);verts.insert(verts.end(),{wx,y,wz,nx/l,ny/l,nz/l});}
 for(int z=0;z<GRID-1;z++)for(int x=0;x<GRID-1;x++){unsigned int a=z*GRID+x,b=a+1,c=a+GRID,d=c+1;indices.insert(indices.end(),{a,c,b,b,c,d});}
 groundIndexCount=(GLsizei)indices.size();glGenVertexArrays(1,&groundVao);glBindVertexArray(groundVao);glGenBuffers(1,&groundVbo);glBindBuffer(GL_ARRAY_BUFFER,groundVbo);glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);glGenBuffers(1,&groundEbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,groundEbo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned int),indices.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glEnable(GL_DEPTH_TEST);}
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size){if(!name||!bytes||size==0||size>64*1024*1024)return false;int w=0,h=0,n=0;stbi_uc* pixels=stbi_load_from_memory(bytes,(int)size,&w,&h,&n,4);if(!pixels||w<1||h<1||w>4096||h>4096){if(pixels)stbi_image_free(pixels);return false;}GLuint* target=nullptr;GLenum internal=GL_RGBA8;if(!strcmp(name,"forest_ground_basecolor")){target=&groundBase;internal=GL_SRGB8_ALPHA8;}else if(!strcmp(name,"forest_ground_normal"))target=&groundNormal;else if(!strcmp(name,"forest_ground_roughness"))target=&groundRoughness;else if(!strcmp(name,"forest_ground_ao"))target=&groundAO;else if(!strcmp(name,"cloud_layers_hdri")){target=&skyHdri;internal=GL_SRGB8_ALPHA8;}else if(!strcmp(name,"sparse_grass_basecolor")){target=&groundBase;internal=GL_SRGB8_ALPHA8;}else if(!strcmp(name,"sparse_grass_normal"))target=&groundNormal;else if(!strcmp(name,"sparse_grass_roughness"))target=&groundRoughness;else if(!strcmp(name,"sparse_grass_ao"))target=&groundAO;if(!target){stbi_image_free(pixels);return false;}if(!strcmp(name,"cloud_layers_hdri")){const size_t stride=(size_t)w*4;std::vector<unsigned char> row(stride);for(int y=0;y<h/2;y++){unsigned char* top=pixels+(size_t)y*stride;unsigned char* bottom=pixels+(size_t)(h-1-y)*stride;memcpy(row.data(),top,stride);memcpy(top,bottom,stride);memcpy(bottom,row.data(),stride);}}if(*target)glDeleteTextures(1,target);glGenTextures(1,target);glBindTexture(GL_TEXTURE_2D,*target);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);return glGetError()==GL_NO_ERROR;}
void landscapeSetShadow(const float* lightVP,unsigned int textureId){
 if(lightVP)std::memcpy(shadowLightVP,lightVP,sizeof(shadowLightVP));
 shadowDepthTexture=(GLuint)textureId;
}
void landscapeDrawShadow(const float* lightVP){
 if(!groundVao||!shadowProgram||!lightVP||groundIndexCount<=0)return;
 glDisable(GL_CULL_FACE);glUseProgram(shadowProgram);
 glUniformMatrix4fv(glGetUniformLocation(shadowProgram,"uMVP"),1,GL_FALSE,lightVP);
 glBindVertexArray(groundVao);glDrawElements(GL_TRIANGLES,groundIndexCount,GL_UNSIGNED_INT,0);
 glEnable(GL_CULL_FACE);
}
void landscapeDraw(const float* vp){if(!groundVao||groundIndexCount<=0){static bool reported=false;if(!reported){__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","terrain mesh unavailable: vao=%u indices=%d",groundVao,(int)groundIndexCount);reported=true;}return;}glDisable(GL_CULL_FACE);if(groundProgram){glUseProgram(groundProgram);glUniformMatrix4fv(glGetUniformLocation(groundProgram,"uVP"),1,GL_FALSE,vp);glUniformMatrix4fv(glGetUniformLocation(groundProgram,"uLightVP"),1,GL_FALSE,shadowLightVP);glUniform1i(glGetUniformLocation(groundProgram,"uShadowEnabled"),shadowDepthTexture?1:0);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,shadowDepthTexture);glUniform1i(glGetUniformLocation(groundProgram,"uShadowMap"),6);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,groundBase);glUniform1i(glGetUniformLocation(groundProgram,"uBase"),0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,groundNormal);glUniform1i(glGetUniformLocation(groundProgram,"uNormal"),1);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uOrm"),2);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,groundRoughness?groundRoughness:groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uRough"),3);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,groundAO?groundAO:groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uAO"),4);}else if(groundFallbackProgram){glUseProgram(groundFallbackProgram);glUniformMatrix4fv(glGetUniformLocation(groundFallbackProgram,"uVP"),1,GL_FALSE,vp);}else{glEnable(GL_CULL_FACE);return;}glBindVertexArray(groundVao);glDrawElements(GL_TRIANGLES,groundIndexCount,GL_UNSIGNED_INT,0);GLenum err=glGetError();if(err!=GL_NO_ERROR){static GLenum lastError=GL_NO_ERROR;if(err!=lastError){__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","terrain draw GL error: 0x%x",err);lastError=err;}}glEnable(GL_CULL_FACE);}
GLuint landscapeSkyTexture(){return skyHdri;}
