#include "landscape.h"
#include "world_terrain_generator.h"
#include <GLES3/gl3.h>
#include <android/log.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include "stb_image.h"

static GLuint groundProgram=0,groundFallbackProgram=0,groundVao=0,groundVbo=0,groundEbo=0;
static GLuint groundBase=0,groundNormal=0,groundOrm=0,groundRoughness=0,groundAO=0,skyHdri=0;
static GLsizei groundIndexCount=0;
static std::vector<float> terrainVertexData;
static std::vector<unsigned int> terrainIndexData;
static std::vector<unsigned char> terrainBaseTextureData,terrainNormalTextureData,terrainOrmTextureData;
static constexpr int GRID=129, TEX=512;
static constexpr std::uint64_t DEFAULT_WORLD_SEED=0x4d595df4d0f33173ULL;
static std::unique_ptr<WorldTerrainGenerator> worldTerrain =
    std::make_unique<WorldTerrainGenerator>(DEFAULT_WORLD_SEED);
static bool terrainGpuDirty=false;
static float clampf(float v,float a,float b){return std::max(a,std::min(b,v));}
static float hash(float x,float z){float v=sinf(x*127.1f+z*311.7f)*43758.5453f;return v-floorf(v);}
static float noise(float x,float z){float ix=floorf(x),iz=floorf(z),fx=x-ix,fz=z-iz;fx=fx*fx*(3-2*fx);fz=fz*fz*(3-2*fz);return (hash(ix,iz)*(1-fx)+hash(ix+1,iz)*fx)*(1-fz)+(hash(ix,iz+1)*(1-fx)+hash(ix+1,iz+1)*fx)*fz;}
static float terrain(float x,float z){return static_cast<float>(worldTerrain->sampleHeight(x,z));}
// Sample the exact triangulated surface rendered by the terrain mesh. Sampling the
// analytic height function directly can place props between grid vertices above or
// below the visible triangles, which is especially noticeable at tree roots.
float landscapeHeight(float x,float z){
 const float spacing=200.0f/(GRID-1);
 const float gx=clampf((x+100.0f)/spacing,0.0f,(float)(GRID-1));
 const float gz=clampf((z+100.0f)/spacing,0.0f,(float)(GRID-1));
 const int ix=std::min(GRID-2,(int)floorf(gx));
 const int iz=std::min(GRID-2,(int)floorf(gz));
 const float fx=gx-(float)ix,fz=gz-(float)iz;
 const float x0=-100.0f+(float)ix*spacing,z0=-100.0f+(float)iz*spacing;
 const float h00=terrain(x0,z0),h10=terrain(x0+spacing,z0);
 const float h01=terrain(x0,z0+spacing),h11=terrain(x0+spacing,z0+spacing);
 // Match the mesh index order: (a,c,b) and (b,c,d), split along b-c.
 if(fx+fz<=1.0f) return h00+fx*(h10-h00)+fz*(h01-h00);
 return h11+(1.0f-fx)*(h01-h11)+(1.0f-fz)*(h10-h11);
}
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
precision highp float;layout(location=0)in vec3 aPos;layout(location=1)in vec3 aNormal;uniform mat4 uVP;out vec3 vWorld;out vec3 vNormal;
void main(){vWorld=aPos;vNormal=aNormal;gl_Position=uVP*vec4(aPos,1.0);})";
static const char* GFS=R"(#version 300 es
precision highp float;in vec3 vWorld;in vec3 vNormal;uniform sampler2D uBase;uniform sampler2D uNormal;uniform sampler2D uOrm;uniform sampler2D uRough;uniform sampler2D uAO;out vec4 fragColor;
void main(){vec2 uv=vWorld.xz*.045;vec3 base=texture(uBase,uv).rgb;vec3 geometric=normalize(vNormal);vec3 dp1=dFdx(vWorld),dp2=dFdy(vWorld);vec2 duv1=dFdx(uv),duv2=dFdy(uv);vec3 tangent=normalize(dp1*duv2.y-dp2*duv1.y);vec3 bitangent=normalize(-dp1*duv2.x+dp2*duv1.x);vec3 mapN=texture(uNormal,uv).xyz*2.0-1.0;vec3 n=normalize(mat3(tangent,bitangent,geometric)*mapN);float slope=1.0-clamp(geometric.y,0.0,1.0);float rock=smoothstep(.22,.72,slope+texture(uOrm,uv*1.7).r*.16);vec3 stone=vec3(.34,.35,.32);base=mix(base,stone,rock*.78);float road=1.0-smoothstep(2.4,4.2,abs(vWorld.x-sin(vWorld.z*.026)*3.5));vec3 gravel=vec3(.25,.24,.20)*(0.82+texture(uBase,uv*2.4).r*.5);base=mix(base,gravel,road*(1.0-rock));vec3 lightDir=normalize(vec3(-.42,.82,.31));float ndl=max(dot(n,lightDir),0.0);float rough=clamp(texture(uRough,uv).r,.08,1.0);float ao=texture(uAO,uv).r;vec3 viewDir=normalize(vec3(0.0,1.0,0.0));vec3 halfDir=normalize(lightDir+viewDir);float spec=pow(max(dot(n,halfDir),0.0),mix(96.0,5.0,rough))*(1.0-rough)*.18;vec3 c=base*(.30+ndl*.78)*mix(.62,1.0,ao)+vec3(spec);c=c/(c+vec3(1));c=pow(max(c,vec3(0)),vec3(1.0/2.2));fragColor=vec4(c,1);})";
static const char* FALLBACK_FS=R"(#version 300 es
precision highp float;in vec3 vWorld;in vec3 vNormal;out vec4 fragColor;
void main(){float n=0.5+0.5*sin(vWorld.x*.11)*cos(vWorld.z*.09);float slope=1.0-clamp(normalize(vNormal).y,0.0,1.0);vec3 grass=mix(vec3(.12,.22,.12),vec3(.24,.31,.17),n);vec3 rock=vec3(.29,.29,.25);vec3 c=mix(grass,rock,smoothstep(.25,.72,slope));float light=.48+.52*max(dot(normalize(vNormal),normalize(vec3(-.4,.82,.31))),0.0);fragColor=vec4(c*light,1.0);}
)";
static void texture(GLuint& id,const std::vector<unsigned char>& data,GLenum internal){glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexImage2D(GL_TEXTURE_2D,0,internal,TEX,TEX,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());glGenerateMipmap(GL_TEXTURE_2D);}
static void buildTerrainTextureData(){
 if(!terrainBaseTextureData.empty()&&!terrainNormalTextureData.empty()&&!terrainOrmTextureData.empty())return;
 terrainBaseTextureData.assign(TEX*TEX*4,0);terrainNormalTextureData.assign(TEX*TEX*4,0);terrainOrmTextureData.assign(TEX*TEX*4,0);std::vector<float> h(TEX*TEX);
 for(int y=0;y<TEX;y++)for(int x=0;x<TEX;x++){float n=noise(x*.035f,y*.035f),m=noise(x*.12f+40,y*.12f+70),grain=noise(x*.42f+9,y*.42f+3);float patch=noise(x*.009f+100,y*.009f+60);float dirt=clampf((patch-.43f)*2.8f,0,1);float green=clampf(.22f+n*.15f+m*.09f+grain*.04f,0,1);float red=.13f+dirt*.22f+grain*.035f,gr=.25f+green*.35f-dirt*.12f,blue=.10f+dirt*.10f+grain*.025f;int o=(y*TEX+x)*4;terrainBaseTextureData[o]=(unsigned char)(clampf(red,0,1)*255);terrainBaseTextureData[o+1]=(unsigned char)(clampf(gr,0,1)*255);terrainBaseTextureData[o+2]=(unsigned char)(clampf(blue,0,1)*255);terrainBaseTextureData[o+3]=255;h[y*TEX+x]=n*.35f+m*.10f+grain*.025f;float rough=.78f+grain*.12f;terrainOrmTextureData[o]=255;terrainOrmTextureData[o+1]=(unsigned char)(clampf(rough,.5f,1)*255);terrainOrmTextureData[o+2]=0;terrainOrmTextureData[o+3]=255;}
 for(int y=0;y<TEX;y++)for(int x=0;x<TEX;x++){auto at=[&](int xx,int yy){return h[(yy&(TEX-1))*TEX+(xx&(TEX-1))];};float dx=(at(x+1,y)-at(x-1,y))*2.0f,dy=(at(x,y+1)-at(x,y-1))*2.0f;float nx=-dx,ny=-dy,nz=1,inv=1/sqrtf(nx*nx+ny*ny+nz*nz);int o=(y*TEX+x)*4;terrainNormalTextureData[o]=(unsigned char)((nx*inv*.5f+.5f)*255);terrainNormalTextureData[o+1]=(unsigned char)((ny*inv*.5f+.5f)*255);terrainNormalTextureData[o+2]=(unsigned char)((nz*inv*.5f+.5f)*255);terrainNormalTextureData[o+3]=255;}
}

void landscapeBuildTextures(){buildTerrainTextureData();}

void landscapeBuildMesh(){
 if(!terrainVertexData.empty()&&!terrainIndexData.empty())return;
 terrainVertexData.clear();terrainIndexData.clear();
 terrainVertexData.reserve(GRID*GRID*6);
 terrainIndexData.reserve((GRID-1)*(GRID-1)*6);
 constexpr float origin=-100.0f;
 constexpr float extent=200.0f;
 constexpr float normalStep=0.5f;
 for(int z=0;z<GRID;z++)for(int x=0;x<GRID;x++){
  const float wx=origin+x*(extent/(GRID-1));
  const float wz=origin+z*(extent/(GRID-1));
  const float y=terrain(wx,wz);
  const float dx=(terrain(wx+normalStep,wz)-terrain(wx-normalStep,wz))/(2.0f*normalStep);
  const float dz=(terrain(wx,wz+normalStep)-terrain(wx,wz-normalStep))/(2.0f*normalStep);
  const float nx=-dx,ny=1.0f,nz=-dz;
  const float invLength=1.0f/std::sqrt(nx*nx+ny*ny+nz*nz);
  terrainVertexData.insert(terrainVertexData.end(),
      {wx,y,wz,nx*invLength,ny*invLength,nz*invLength});
 }
 for(int z=0;z<GRID-1;z++)for(int x=0;x<GRID-1;x++){
  const unsigned int a=z*GRID+x,b=a+1,c=a+GRID,d=c+1;
  terrainIndexData.insert(terrainIndexData.end(),{a,c,b,b,c,d});
 }
}

void landscapeSetWorldSeed(std::uint64_t seed){
 if(seed==0)seed=DEFAULT_WORLD_SEED;
 worldTerrain=std::make_unique<WorldTerrainGenerator>(seed);
 terrainVertexData.clear();
 terrainIndexData.clear();
 landscapeBuildMesh();
 // Defer GPU upload to landscapeDraw(), which runs with the GLES context current.
 // CPU mesh data is immediately available to Filament and Jolt after this call.
 terrainGpuDirty=true;
}

static void uploadTerrainMeshBuffers(){
 if(!terrainGpuDirty||!groundVao||!groundVbo||!groundEbo)return;
 glBindVertexArray(groundVao);
 glBindBuffer(GL_ARRAY_BUFFER,groundVbo);
 glBufferData(GL_ARRAY_BUFFER,terrainVertexData.size()*sizeof(float),
              terrainVertexData.data(),GL_DYNAMIC_DRAW);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,groundEbo);
 glBufferData(GL_ELEMENT_ARRAY_BUFFER,terrainIndexData.size()*sizeof(unsigned int),
              terrainIndexData.data(),GL_DYNAMIC_DRAW);
 groundIndexCount=static_cast<GLsizei>(terrainIndexData.size());
 glBindVertexArray(0);
 terrainGpuDirty=false;
}
void landscapeInit(){groundProgram=program(GVS,GFS);if(!groundProgram){groundFallbackProgram=program(GVS,FALLBACK_FS);__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","using untextured fallback terrain shader");}
 buildTerrainTextureData();
 texture(groundBase,terrainBaseTextureData,GL_SRGB8_ALPHA8);texture(groundNormal,terrainNormalTextureData,GL_RGBA8);texture(groundOrm,terrainOrmTextureData,GL_RGBA8);
 landscapeBuildMesh();
 groundIndexCount=(GLsizei)terrainIndexData.size();glGenVertexArrays(1,&groundVao);glBindVertexArray(groundVao);glGenBuffers(1,&groundVbo);glBindBuffer(GL_ARRAY_BUFFER,groundVbo);glBufferData(GL_ARRAY_BUFFER,terrainVertexData.size()*sizeof(float),terrainVertexData.data(),GL_STATIC_DRAW);glGenBuffers(1,&groundEbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,groundEbo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,terrainIndexData.size()*sizeof(unsigned int),terrainIndexData.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));glEnable(GL_DEPTH_TEST);terrainGpuDirty=false;}
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size){
 if(!name||!bytes||size==0||size>64*1024*1024)return false;
 if(!strcmp(name,"kloofendal_48d_puresky")){
  int w=0,h=0,channels=0;float* pixels=stbi_loadf_from_memory(bytes,(int)size,&w,&h,&channels,3);
  if(!pixels||w<1||h<1||w>4096||h>2048){if(pixels)stbi_image_free(pixels);__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-HDRI","HDR decode failed (%dx%d)",w,h);return false;}
  const size_t rowFloats=(size_t)w*3;std::vector<float> row(rowFloats);
  for(int y=0;y<h/2;y++){float* top=pixels+(size_t)y*rowFloats;float* bottom=pixels+(size_t)(h-1-y)*rowFloats;memcpy(row.data(),top,rowFloats*sizeof(float));memcpy(top,bottom,rowFloats*sizeof(float));memcpy(bottom,row.data(),rowFloats*sizeof(float));}
  if(skyHdri)glDeleteTextures(1,&skyHdri);glGenTextures(1,&skyHdri);glBindTexture(GL_TEXTURE_2D,skyHdri);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);while(glGetError()!=GL_NO_ERROR){}
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,pixels);glGenerateMipmap(GL_TEXTURE_2D);
  GLenum error=glGetError();stbi_image_free(pixels);
  if(error!=GL_NO_ERROR){__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-HDRI","HDR upload failed: 0x%x",(unsigned)error);glDeleteTextures(1,&skyHdri);skyHdri=0;return false;}
  __android_log_print(ANDROID_LOG_INFO,"ReactorFPS-HDRI","Loaded Kloofendal HDRI %dx%d as RGB16F",w,h);return true;
 }
 int w=0,h=0,n=0;stbi_uc* pixels=stbi_load_from_memory(bytes,(int)size,&w,&h,&n,4);
 if(!pixels||w<1||h<1||w>4096||h>4096){if(pixels)stbi_image_free(pixels);return false;}
 GLuint* target=nullptr;GLenum internal=GL_RGBA8;
 if(!strcmp(name,"forest_ground_basecolor")){target=&groundBase;internal=GL_SRGB8_ALPHA8;}
 else if(!strcmp(name,"forest_ground_normal"))target=&groundNormal;
 else if(!strcmp(name,"forest_ground_roughness"))target=&groundRoughness;
 else if(!strcmp(name,"forest_ground_ao"))target=&groundAO;
 else if(!strcmp(name,"sparse_grass_basecolor")){target=&groundBase;internal=GL_SRGB8_ALPHA8;}
 else if(!strcmp(name,"sparse_grass_normal"))target=&groundNormal;
 else if(!strcmp(name,"sparse_grass_roughness"))target=&groundRoughness;
 else if(!strcmp(name,"sparse_grass_ao"))target=&groundAO;
 if(!target){stbi_image_free(pixels);return false;}
 if(*target)glDeleteTextures(1,target);glGenTextures(1,target);glBindTexture(GL_TEXTURE_2D,*target);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);glGenerateMipmap(GL_TEXTURE_2D);
 stbi_image_free(pixels);return glGetError()==GL_NO_ERROR;
}
void landscapeDraw(const float* vp){uploadTerrainMeshBuffers();if(!groundVao||groundIndexCount<=0){static bool reported=false;if(!reported){__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","terrain mesh unavailable: vao=%u indices=%d",groundVao,(int)groundIndexCount);reported=true;}return;}glDisable(GL_CULL_FACE);if(groundProgram){glUseProgram(groundProgram);glUniformMatrix4fv(glGetUniformLocation(groundProgram,"uVP"),1,GL_FALSE,vp);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,groundBase);glUniform1i(glGetUniformLocation(groundProgram,"uBase"),0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,groundNormal);glUniform1i(glGetUniformLocation(groundProgram,"uNormal"),1);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uOrm"),2);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,groundRoughness?groundRoughness:groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uRough"),3);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,groundAO?groundAO:groundOrm);glUniform1i(glGetUniformLocation(groundProgram,"uAO"),4);}else if(groundFallbackProgram){glUseProgram(groundFallbackProgram);glUniformMatrix4fv(glGetUniformLocation(groundFallbackProgram,"uVP"),1,GL_FALSE,vp);}else{glEnable(GL_CULL_FACE);return;}glBindVertexArray(groundVao);glDrawElements(GL_TRIANGLES,groundIndexCount,GL_UNSIGNED_INT,0);GLenum err=glGetError();if(err!=GL_NO_ERROR){static GLenum lastError=GL_NO_ERROR;if(err!=lastError){__android_log_print(ANDROID_LOG_ERROR,"ReactorFPS-Terrain","terrain draw GL error: 0x%x",err);lastError=err;}}glEnable(GL_CULL_FACE);}
GLuint landscapeSkyTexture(){return skyHdri;}

size_t landscapeVertexFloatCount(){return terrainVertexData.size();}
size_t landscapeIndexCount(){return terrainIndexData.size();}
bool landscapeCopyMesh(float* vertices,size_t vertexFloatCapacity,unsigned int* indices,size_t indexCapacity){if(!vertices||!indices||vertexFloatCapacity<terrainVertexData.size()||indexCapacity<terrainIndexData.size())return false;memcpy(vertices,terrainVertexData.data(),terrainVertexData.size()*sizeof(float));memcpy(indices,terrainIndexData.data(),terrainIndexData.size()*sizeof(unsigned int));return true;}

bool landscapeCopyVertices(float* vertices,size_t capacity){if(!vertices||capacity<terrainVertexData.size())return false;memcpy(vertices,terrainVertexData.data(),terrainVertexData.size()*sizeof(float));return true;}
bool landscapeCopyIndices(unsigned int* indices,size_t capacity){if(!indices||capacity<terrainIndexData.size())return false;memcpy(indices,terrainIndexData.data(),terrainIndexData.size()*sizeof(unsigned int));return true;}

size_t landscapeTextureByteCount(int index){if(index==0)return terrainBaseTextureData.size();if(index==1)return terrainNormalTextureData.size();if(index==2)return terrainOrmTextureData.size();return 0;}
bool landscapeCopyTexture(int index,unsigned char* out,size_t capacity){const std::vector<unsigned char>* src=index==0?&terrainBaseTextureData:index==1?&terrainNormalTextureData:index==2?&terrainOrmTextureData:nullptr;if(!src||!out||capacity<src->size())return false;memcpy(out,src->data(),src->size());return true;}
