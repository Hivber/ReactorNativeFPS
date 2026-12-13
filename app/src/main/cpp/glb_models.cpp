#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include "glb_models.h"
#include <android/log.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <cstring>
#include <algorithm>
#include <cstddef>
#include <climits>
#define GLBLOG(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS-GLB",__VA_ARGS__)
struct GLBVertex{float p[3];float n[3];};
struct GLBPrimitive{GLuint vao=0,vbo=0,ebo=0;GLsizei count=0;float node[16]{};float color[4]={1,1,1,1};float metallic=0.f;float roughness=1.f;};
struct GLBModel{std::vector<GLBPrimitive> parts;};
static std::unordered_map<std::string,GLBModel> gModels;
static GLuint gProgram=0;static GLint gMvp=-1,gModel=-1,gColor=-1,gMetallic=-1,gRoughness=-1,gViewPos=-1;
static const char* GVS=R"(#version 300 es
layout(location=0) in vec3 aPos;layout(location=1) in vec3 aNormal;
uniform mat4 uMVP;uniform mat4 uModel;out vec3 vNormal;
out vec3 vWorld;void main(){vec4 w=uModel*vec4(aPos,1.0);vWorld=w.xyz;vNormal=transpose(inverse(mat3(uModel)))*aNormal;gl_Position=uMVP*vec4(aPos,1.0);})";
static const char* GFS=R"(#version 300 es
precision mediump float;
in vec3 vNormal;in vec3 vWorld;
uniform vec4 uColor;uniform float uMetallic;uniform float uRoughness;uniform vec3 uViewPos;
out vec4 fragColor;
void main(){
 vec3 N=normalize(vNormal);
 vec3 L=normalize(vec3(-.35,.82,.42));
 vec3 V=normalize(uViewPos-vWorld);
 vec3 H=normalize(L+V);
 float ndotl=max(dot(N,L),0.0);
 float metal=clamp(uMetallic,0.0,1.0);
 float rough=clamp(uRoughness,.08,1.0);
 float specPower=mix(128.0,4.0,rough*rough);
 float spec=pow(max(dot(N,H),0.0),specPower);
 vec3 f0=mix(vec3(.04),uColor.rgb,metal);
 vec3 diffuse=uColor.rgb*(1.0-metal)*(.18+.82*ndotl);
 vec3 specular=f0*spec*(.12+.88*ndotl);
 fragColor=vec4(diffuse+specular,uColor.a);
})";
static GLuint compile(GLenum type,const char* source){GLuint s=glCreateShader(type);glShaderSource(s,1,&source,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024];glGetShaderInfoLog(s,sizeof(log),nullptr,log);GLBLOG("shader compile: %s",log);glDeleteShader(s);return 0;}return s;}
static bool ensureProgram(){if(gProgram)return true;GLuint vs=compile(GL_VERTEX_SHADER,GVS),fs=compile(GL_FRAGMENT_SHADER,GFS);if(!vs||!fs)return false;gProgram=glCreateProgram();glAttachShader(gProgram,vs);glAttachShader(gProgram,fs);glLinkProgram(gProgram);glDeleteShader(vs);glDeleteShader(fs);GLint ok=0;glGetProgramiv(gProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(gProgram,sizeof(log),nullptr,log);GLBLOG("program link: %s",log);glDeleteProgram(gProgram);gProgram=0;return false;}gMvp=glGetUniformLocation(gProgram,"uMVP");gModel=glGetUniformLocation(gProgram,"uModel");gColor=glGetUniformLocation(gProgram,"uColor");gMetallic=glGetUniformLocation(gProgram,"uMetallic");gRoughness=glGetUniformLocation(gProgram,"uRoughness");gViewPos=glGetUniformLocation(gProgram,"uViewPos");return true;}
static void multiply(const float* a,const float* b,float* out){float r[16]{};for(int c=0;c<4;c++)for(int row=0;row<4;row++)for(int k=0;k<4;k++)r[c*4+row]+=a[k*4+row]*b[c*4+k];std::memcpy(out,r,sizeof(r));}
static bool buildPrimitive(cgltf_primitive* src,const float* node,GLBPrimitive& out){
 cgltf_accessor* pa=nullptr;cgltf_accessor* na=nullptr;
 for(cgltf_size i=0;i<src->attributes_count;i++){if(src->attributes[i].type==cgltf_attribute_type_position)pa=src->attributes[i].data;else if(src->attributes[i].type==cgltf_attribute_type_normal)na=src->attributes[i].data;}
 if(!pa||pa->type!=cgltf_type_vec3||pa->count==0)return false;
 std::vector<float> positions(pa->count*3);if(cgltf_accessor_unpack_floats(pa,positions.data(),positions.size())!=positions.size())return false;
 std::vector<float> normals(pa->count*3,0.f);if(na&&na->count==pa->count)cgltf_accessor_unpack_floats(na,normals.data(),normals.size());else for(cgltf_size i=0;i<pa->count;i++)normals[i*3+1]=1.f;
 std::vector<GLBVertex> vertices(pa->count);for(cgltf_size i=0;i<pa->count;i++){for(int k=0;k<3;k++){vertices[i].p[k]=positions[i*3+k];vertices[i].n[k]=normals[i*3+k];}}
 std::vector<unsigned int> indices;if(src->indices){indices.resize(src->indices->count);for(cgltf_size i=0;i<src->indices->count;i++)indices[i]=(unsigned int)cgltf_accessor_read_index(src->indices,i);}else{indices.resize(pa->count);for(cgltf_size i=0;i<pa->count;i++)indices[i]=(unsigned int)i;}
 if(indices.empty()||indices.size()>static_cast<size_t>(INT_MAX))return false;
 std::memcpy(out.node,node,sizeof(out.node));if(src->material){auto& pbr=src->material->pbr_metallic_roughness;for(int i=0;i<4;i++)out.color[i]=pbr.base_color_factor[i];out.metallic=pbr.metallic_factor;out.roughness=pbr.roughness_factor;}
 glGenVertexArrays(1,&out.vao);glBindVertexArray(out.vao);glGenBuffers(1,&out.vbo);glBindBuffer(GL_ARRAY_BUFFER,out.vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(GLBVertex),vertices.data(),GL_STATIC_DRAW);glGenBuffers(1,&out.ebo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,out.ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned int),indices.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,p));glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(GLBVertex),(void*)offsetof(GLBVertex,n));out.count=(GLsizei)indices.size();return true;
}
bool glbLoadModel(const char* name,const unsigned char* bytes,size_t size){
 if(!name||!bytes||size<20||!ensureProgram())return false;
 cgltf_options options{};cgltf_data* data=nullptr;cgltf_result result=cgltf_parse(&options,bytes,size,&data);if(result!=cgltf_result_success||!data){GLBLOG("parse failed %s (%d)",name,(int)result);return false;}
 result=cgltf_load_buffers(&options,data,nullptr);if(result!=cgltf_result_success){GLBLOG("buffer load failed %s (%d)",name,(int)result);cgltf_free(data);return false;}
 GLBModel model;float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 for(cgltf_size i=0;i<data->nodes_count;i++){cgltf_node* node=&data->nodes[i];if(!node->mesh)continue;float transform[16];cgltf_node_transform_world(node,transform);for(cgltf_size p=0;p<node->mesh->primitives_count;p++){GLBPrimitive part;if(buildPrimitive(&node->mesh->primitives[p],transform,part))model.parts.push_back(part);}}
 if(model.parts.empty()){for(cgltf_size m=0;m<data->meshes_count;m++)for(cgltf_size p=0;p<data->meshes[m].primitives_count;p++){GLBPrimitive part;if(buildPrimitive(&data->meshes[m].primitives[p],identity,part))model.parts.push_back(part);}}
 cgltf_free(data);
 if(model.parts.empty()){GLBLOG("no drawable mesh in %s",name);return false;}
 auto old=gModels.find(name);if(old!=gModels.end()){for(auto& p:old->second.parts){glDeleteBuffers(1,&p.vbo);glDeleteBuffers(1,&p.ebo);glDeleteVertexArrays(1,&p.vao);}gModels.erase(old);}
 GLBLOG("loaded %s: %zu primitives",name,model.parts.size());gModels.emplace(name,std::move(model));return true;
}
bool glbDrawModel(const char* name,const float* vp,const float* world,const float* viewPos){
 auto it=gModels.find(name?name:"");if(it==gModels.end()||!vp||!world||!viewPos||!ensureProgram())return false;
 glUseProgram(gProgram);
 for(const auto& p:it->second.parts){float model[16],mvp[16];multiply(world,p.node,model);multiply(vp,model,mvp);glUniformMatrix4fv(gMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(gModel,1,GL_FALSE,model);glUniform4fv(gColor,1,p.color);glUniform1f(gMetallic,p.metallic);glUniform1f(gRoughness,p.roughness);glUniform3fv(gViewPos,1,viewPos);glBindVertexArray(p.vao);glDrawElements(GL_TRIANGLES,p.count,GL_UNSIGNED_INT,0);}
 return true;
}
void glbReleaseModels(){for(auto& entry:gModels)for(auto& p:entry.second.parts){glDeleteBuffers(1,&p.vbo);glDeleteBuffers(1,&p.ebo);glDeleteVertexArrays(1,&p.vao);}gModels.clear();if(gProgram){glDeleteProgram(gProgram);gProgram=0;}}
