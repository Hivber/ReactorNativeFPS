#define USE_VRMC_VRM_0_0
#define USE_VRMC_VRM_1_0
#include <nlohmann/json.hpp>
#include <VRMC/VRM.h>
#include "vrm_loader.h"
#include "cgltf.h"
#include <android/log.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>
#define VRMLOG(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS-VRM",__VA_ARGS__)
using nlohmann::json;

static const cgltf_extension* findExtension(const cgltf_extension* e,cgltf_size n,const char* name){
 if(!e||!name)return nullptr;for(cgltf_size i=0;i<n;i++)if(e[i].name&&std::strcmp(e[i].name,name)==0)return &e[i];return nullptr;
}
static int nodeIndex(const cgltf_data* d,int raw){return raw>=0&&d&&(cgltf_size)raw<d->nodes_count?raw:-1;}
static int jsonInt(const json& j,const char* k,int fallback=-1){return j.is_object()&&j.contains(k)&&j[k].is_number_integer()?j[k].get<int>():fallback;}
static float jsonFloat(const json& j,const char* k,float fallback){return j.is_object()&&j.contains(k)&&j[k].is_number()?j[k].get<float>():fallback;}
static std::string jsonString(const json& j,const char* k){return j.is_object()&&j.contains(k)&&j[k].is_string()?j[k].get<std::string>():std::string();}
static VRMLookAtRange parseLookAtRange(const json& source,const char* key){VRMLookAtRange r;if(source.is_object()&&source.contains(key)&&source[key].is_object()){r.inputMaxValue=jsonFloat(source[key],"inputMaxValue",90.f);r.outputScale=jsonFloat(source[key],"outputScale",10.f);}return r;}
static void parseVrm1Humanoid(const json& source,VRMInfo& out){
 if(!source.contains("humanoid")||!source["humanoid"].is_object())return;
 const auto& h=source["humanoid"];if(!h.contains("humanBones")||!h["humanBones"].is_object())return;
 for(auto it=h["humanBones"].begin();it!=h["humanBones"].end();++it){int n=jsonInt(it.value(),"node");if(n>=0)out.humanoidBones.push_back({it.key(),n});}
}
static void parseVrm0Humanoid(const json& source,VRMInfo& out){
 if(!source.contains("humanoid")||!source["humanoid"].is_object())return;
 const auto& h=source["humanoid"];if(!h.contains("humanBones")||!h["humanBones"].is_array())return;
 for(const auto& b:h["humanBones"])if(b.is_object()){int n=jsonInt(b,"node");std::string name=jsonString(b,"bone");if(n>=0&&!name.empty())out.humanoidBones.push_back({name,n});}
}
static void parseExpressionSet(const json& set,const std::string& prefix,VRMInfo& out,bool legacy,const cgltf_data* data){
 if(!set.is_object())return;
 for(auto it=set.begin();it!=set.end();++it){
  if(!it.value().is_object())continue;VRMExpression ex;ex.name=prefix.empty()?it.key():prefix+"."+it.key();ex.isBinary=it.value().value("isBinary",false);
  const auto& binds=it.value().contains("morphTargetBinds")?it.value()["morphTargetBinds"]:json::array();
  if(binds.is_array())for(const auto& b:binds){if(!b.is_object())continue;VRMMorphBind bind;bind.expression=ex.name;bind.targetIndex=jsonInt(b,"index",-1);bind.weight=jsonFloat(b,"weight",1.f)*(legacy?.01f:1.f);bind.legacyMeshBinding=legacy;
   if(legacy){bind.mesh=jsonInt(b,"mesh",-1);if(data&&bind.mesh>=0&&(cgltf_size)bind.mesh<data->meshes_count)for(cgltf_size ni=0;ni<data->nodes_count;ni++)if(data->nodes[ni].mesh&&data->nodes[ni].mesh==&data->meshes[bind.mesh]){bind.node=(int)ni;break;}}
   else bind.node=jsonInt(b,"node",-1);
   if((legacy?bind.mesh>=0:bind.node>=0)&&bind.targetIndex>=0)ex.morphBinds.push_back(std::move(bind));
  }
  if(!legacy&&it.value().contains("materialColorBinds")&&it.value()["materialColorBinds"].is_array())for(const auto& raw:it.value()["materialColorBinds"]){if(!raw.is_object())continue;VRMMaterialColorBind b;b.material=jsonInt(raw,"material",-1);b.type=jsonString(raw,"type");if(raw.contains("targetValue")&&raw["targetValue"].is_array())for(int k=0;k<4&&k<(int)raw["targetValue"].size();k++)if(raw["targetValue"][k].is_number())b.targetValue[k]=raw["targetValue"][k].get<float>();if(b.material>=0&&!b.type.empty())ex.materialColorBinds.push_back(b);}
  if(!legacy&&it.value().contains("textureTransformBinds")&&it.value()["textureTransformBinds"].is_array())for(const auto& raw:it.value()["textureTransformBinds"]){if(!raw.is_object())continue;VRMTextureTransformBind b;b.material=jsonInt(raw,"material",-1);if(raw.contains("scale")&&raw["scale"].is_array()&&raw["scale"].size()==2)for(int k=0;k<2;k++)if(raw["scale"][k].is_number())b.scale[k]=raw["scale"][k].get<float>();if(raw.contains("offset")&&raw["offset"].is_array()&&raw["offset"].size()==2)for(int k=0;k<2;k++)if(raw["offset"][k].is_number())b.offset[k]=raw["offset"][k].get<float>();if(b.material>=0)ex.textureTransformBinds.push_back(b);}
  out.expressions.push_back(std::move(ex));
 }
}
static void parseVrm1Expressions(const json& source,VRMInfo& out,const cgltf_data* data){
 if(!source.contains("expressions")||!source["expressions"].is_object())return;const auto& e=source["expressions"];
 if(e.contains("preset"))parseExpressionSet(e["preset"],"preset",out,false,data);
 if(e.contains("custom"))parseExpressionSet(e["custom"],"custom",out,false,data);
}
static void parseVrm0Expressions(const json& source,VRMInfo& out,const cgltf_data* data){
 if(!source.contains("blendShapeMaster")||!source["blendShapeMaster"].is_object())return;const auto& b=source["blendShapeMaster"];
 if(!b.contains("blendShapeGroups")||!b["blendShapeGroups"].is_array())return;
 for(const auto& group:b["blendShapeGroups"]){if(!group.is_object())continue;VRMExpression ex;ex.name=jsonString(group,"name");if(ex.name.empty())ex.name="legacy_"+std::to_string(out.expressions.size());
  if(group.contains("binds")&&group["binds"].is_array())for(const auto& item:group["binds"]){if(!item.is_object())continue;VRMMorphBind bind;bind.expression=ex.name;bind.mesh=jsonInt(item,"mesh",-1);bind.targetIndex=jsonInt(item,"index",-1);bind.weight=jsonFloat(item,"weight",100.f)*.01f;bind.legacyMeshBinding=true;
   if(data&&bind.mesh>=0&&(cgltf_size)bind.mesh<data->meshes_count)for(cgltf_size ni=0;ni<data->nodes_count;ni++)if(data->nodes[ni].mesh==&data->meshes[bind.mesh]){bind.node=(int)ni;break;}
   if(bind.mesh>=0&&bind.targetIndex>=0)ex.morphBinds.push_back(std::move(bind));
  if(data&&group.contains("materialValues")&&group["materialValues"].is_array())for(const auto& raw:group["materialValues"]){if(!raw.is_object())continue;std::string materialName=jsonString(raw,"materialName"),property=jsonString(raw,"propertyName");int material=-1;for(cgltf_size mi=0;mi<data->materials_count;mi++)if(data->materials[mi].name&&materialName==data->materials[mi].name){material=(int)mi;break;}if(material<0)continue;VRMMaterialColorBind bind;bind.material=material;bind.type=property=="_ShadeColor"?"shadeColor":"color";if(raw.contains("targetValue")&&raw["targetValue"].is_array())for(int k=0;k<4&&k<(int)raw["targetValue"].size();k++)if(raw["targetValue"][k].is_number())bind.targetValue[k]=raw["targetValue"][k].get<float>();ex.materialColorBinds.push_back(bind);}
  }out.expressions.push_back(std::move(ex));
 }
}
static void parseSpring1(const json& source,VRMInfo& out){
 if(!source.is_object())return;
 if(source.contains("colliders")&&source["colliders"].is_array()){
  for(const auto& raw:source["colliders"]){
   VRMSpringCollider col;
   if(raw.is_object()&&raw.contains("shape")&&raw["shape"].is_object()){
    col.node=jsonInt(raw,"node");
    const auto& shape=raw["shape"];
    const json* data=nullptr;
    if(shape.contains("sphere")&&shape["sphere"].is_object())data=&shape["sphere"];
    else if(shape.contains("capsule")&&shape["capsule"].is_object()){data=&shape["capsule"];col.capsule=true;}
    if(data){
     col.radius=jsonFloat(*data,"radius",0.f);
     auto readVec=[&](const char* key,float* dst){if(data->contains(key)&&(*data)[key].is_array()&&(*data)[key].size()==3)for(int k=0;k<3;k++)if((*data)[key][k].is_number())dst[k]=(*data)[key][k].get<float>();};
     readVec("offset",col.offset);
     readVec("tail",col.tail);
    }
   }
   // Keep source indices stable; invalid colliders remain inert placeholders.
   out.springColliders.push_back(col);
  }
 }
 if(source.contains("colliderGroups")&&source["colliderGroups"].is_array())for(const auto& raw:source["colliderGroups"]){VRMSpringColliderGroup group;if(raw.is_object()){group.name=jsonString(raw,"name");if(raw.contains("colliders")&&raw["colliders"].is_array())for(const auto& x:raw["colliders"])if(x.is_number_integer())group.colliders.push_back(x.get<int>());}out.springColliderGroups.push_back(std::move(group));}
 if(!source.contains("springs")||!source["springs"].is_array())return;
 for(const auto& s:source["springs"]){if(!s.is_object())continue;VRMSpringChain chain;chain.name=jsonString(s,"name");
  if(s.contains("colliderGroups")&&s["colliderGroups"].is_array())for(const auto& g:s["colliderGroups"])if(g.is_number_integer())chain.colliderGroups.push_back(g.get<int>());
  if(s.contains("joints")&&s["joints"].is_array())for(const auto& j:s["joints"]){VRMSpringJoint x;x.node=jsonInt(j,"node");x.hitRadius=jsonFloat(j,"hitRadius",0.f);x.stiffness=jsonFloat(j,"stiffness",1.f);x.gravityPower=jsonFloat(j,"gravityPower",0.f);x.dragForce=jsonFloat(j,"dragForce",.4f);
   if(j.contains("gravityDir")&&j["gravityDir"].is_array()&&j["gravityDir"].size()==3)for(int k=0;k<3;k++)if(j["gravityDir"][k].is_number())x.gravityDir[k]=j["gravityDir"][k].get<float>();
   if(x.node>=0)chain.joints.push_back(x);
  }if(!chain.joints.empty())out.springChains.push_back(std::move(chain));
 }
}
static void collectLegacySpringPaths(const cgltf_data* data,int node,std::vector<int>& path,std::vector<unsigned char>& visiting,std::vector<std::vector<int>>& paths){
 if(!data||node<0||(cgltf_size)node>=data->nodes_count||visiting[(size_t)node])return;
 visiting[(size_t)node]=1;
 path.push_back(node);
 const auto& current=data->nodes[(size_t)node];
 bool extended=false;
 for(cgltf_size i=0;i<current.children_count;i++){
  int child=(int)(current.children[i]-data->nodes);
  if(child<0||(cgltf_size)child>=data->nodes_count)continue;
  extended=true;
  collectLegacySpringPaths(data,child,path,visiting,paths);
 }
 if(!extended&&!path.empty())paths.push_back(path);
 path.pop_back();
 visiting[(size_t)node]=0;
}
static void parseSpring0(const json& source,const cgltf_data* data,VRMInfo& out){
 if(!source.contains("secondaryAnimation")||!source["secondaryAnimation"].is_object())return;
 const auto& sec=source["secondaryAnimation"];
 if(sec.contains("colliderGroups")&&sec["colliderGroups"].is_array()){
  for(const auto& raw:sec["colliderGroups"]){
   VRMSpringColliderGroup group;
   group.name="legacy_collider_"+std::to_string(out.springColliderGroups.size());
   if(raw.is_object()){
    int node=jsonInt(raw,"node");
    if(raw.contains("colliders")&&raw["colliders"].is_array()){
     for(const auto& item:raw["colliders"]){
      if(!item.is_object())continue;
      VRMSpringCollider col;
      col.node=node;
      col.radius=jsonFloat(item,"radius",0.f);
      if(item.contains("offset")&&item["offset"].is_array()&&item["offset"].size()==3)
       for(int k=0;k<3;k++)if(item["offset"][k].is_number())col.offset[k]=item["offset"][k].get<float>();
      if(node>=0&&col.radius>0.f){
       group.colliders.push_back((int)out.springColliders.size());
       out.springColliders.push_back(col);
      }
     }
    }
   }
   // Preserve empty entries because VRM 0.x colliderGroups are index-addressed.
   out.springColliderGroups.push_back(std::move(group));
  }
 }
 if(!sec.contains("boneGroups")||!sec["boneGroups"].is_array()||!data)return;
 for(const auto& s:sec["boneGroups"]){
  if(!s.is_object())continue;
  const float stiffness=std::max(0.f,jsonFloat(s,"stiffiness",1.f));
  const float gravity=jsonFloat(s,"gravityPower",0.f);
  const float drag=std::max(0.f,std::min(1.f,jsonFloat(s,"dragForce",.4f)));
  const float hitRadius=std::max(0.f,jsonFloat(s,"hitRadius",.02f));
  float gravityDir[3]={0.f,-1.f,0.f};
  if(s.contains("gravityDir")&&s["gravityDir"].is_array()&&s["gravityDir"].size()==3){
   for(int k=0;k<3;k++)if(s["gravityDir"][k].is_number())gravityDir[k]=s["gravityDir"][k].get<float>();
  }else{
   gravityDir[0]=jsonFloat(s,"gravityDirX",0.f);
   gravityDir[1]=jsonFloat(s,"gravityDirY",-1.f);
   gravityDir[2]=jsonFloat(s,"gravityDirZ",0.f);
  }
  std::vector<int> colliderRefs;
  if(s.contains("colliderGroups")&&s["colliderGroups"].is_array())
   for(const auto& g:s["colliderGroups"])if(g.is_number_integer()){
    int index=g.get<int>();
    if(index>=0&&(size_t)index<out.springColliderGroups.size())colliderRefs.push_back(index);
   }
  if(!s.contains("bones")||!s["bones"].is_array())continue;
  for(const auto& rootValue:s["bones"]){
   if(!rootValue.is_number_integer())continue;
   int root=rootValue.get<int>();
   if(root<0||(cgltf_size)root>=data->nodes_count)continue;
   std::vector<std::vector<int>> paths;
   std::vector<int> path;
   std::vector<unsigned char> visiting(data->nodes_count,0);
   collectLegacySpringPaths(data,root,path,visiting,paths);
   for(const auto& nodes:paths){
    if(nodes.empty())continue;
    VRMSpringChain chain;
    chain.name="legacy_"+std::to_string(out.springChains.size());
    chain.colliderGroups=colliderRefs;
    for(int node:nodes){
     VRMSpringJoint joint;
     joint.node=node;
     joint.stiffness=stiffness;
     joint.gravityPower=gravity;
     joint.dragForce=drag;
     joint.hitRadius=hitRadius;
     std::memcpy(joint.gravityDir,gravityDir,sizeof(gravityDir));
     chain.joints.push_back(joint);
    }
    VRMSpringJoint virtualTail;
    virtualTail.node=nodes.back();
    virtualTail.virtualTail=true;
    chain.joints.push_back(virtualTail);
    out.springChains.push_back(std::move(chain));
   }
  }
 }
}
static void parseVrm0Mtoon(const json& source,VRMInfo& out){if(!source.contains("materialProperties")||!source["materialProperties"].is_array())return;for(size_t i=0;i<source["materialProperties"].size();i++){const auto& m=source["materialProperties"][i];if(!m.is_object()||jsonString(m,"shader").find("MToon")==std::string::npos)continue;VRMMtoonMaterialInfo x;x.materialIndex=(uint32_t)i;if(m.contains("floatProperties")&&m["floatProperties"].is_object()){const auto& f=m["floatProperties"];x.shadingToonyFactor=f.value("_ToonyFactor",.9f);x.shadingShiftFactor=f.value("_ShadeShift",0.f);x.parametricRimFresnelPower=f.value("_RimFresnelPower",5.f);x.parametricRimLift=f.value("_RimLift",0.f);x.outlineWidthFactor=f.value("_OutlineWidth",0.f);}if(m.contains("vectorProperties")&&m["vectorProperties"].is_object()){const auto& v=m["vectorProperties"];if(v.contains("_ShadeColor")&&v["_ShadeColor"].is_array()&&v["_ShadeColor"].size()>=3)for(int k=0;k<3;k++)if(v["_ShadeColor"][k].is_number())x.shadeColor[k]=v["_ShadeColor"][k].get<float>();}out.mtoonMaterials.push_back(x);}}
static void parseMtoon(const cgltf_data* data,VRMInfo& out){
 if(!data||!data->materials)return;for(cgltf_size i=0;i<data->materials_count;i++){const auto& m=data->materials[i];auto* ext=findExtension(m.extensions,m.extensions_count,"VRMC_materials_mtoon");if(!ext||!ext->data)continue;
  try{json j=json::parse(ext->data);VRMMtoonMaterialInfo x;x.materialIndex=(uint32_t)i;x.shadingToonyFactor=jsonFloat(j,"shadingToonyFactor",.9f);x.shadingShiftFactor=jsonFloat(j,"shadingShiftFactor",0.f);x.giEqualizationFactor=jsonFloat(j,"giEqualizationFactor",.9f);x.outlineWidthFactor=jsonFloat(j,"outlineWidthFactor",0.f);
   if(j.contains("shadeColorFactor")&&j["shadeColorFactor"].is_object()&&j["shadeColorFactor"].contains("rgb"))for(int k=0;k<3;k++)x.shadeColor[k]=j["shadeColorFactor"]["rgb"][k].get<float>();
   if(j.contains("parametricRimFresnelPower"))x.parametricRimFresnelPower=jsonFloat(j,"parametricRimFresnelPower",5.f);
   if(j.contains("parametricRimLift"))x.parametricRimLift=jsonFloat(j,"parametricRimLift",0.f);out.mtoonMaterials.push_back(x);
  }catch(const std::exception& e){VRMLOG("MToon material %u parse failed: %s",(unsigned)i,e.what());}
 }
}
static void validateRuntimeIndices(const cgltf_data* data,VRMInfo& out){if(!data)return;
 out.animationHumanoidBones.erase(std::remove_if(out.animationHumanoidBones.begin(),out.animationHumanoidBones.end(),[&](const VRMHumanoidBone& b){return b.node<0||(cgltf_size)b.node>=data->nodes_count;}),out.animationHumanoidBones.end());
 out.animationExpressions.erase(std::remove_if(out.animationExpressions.begin(),out.animationExpressions.end(),[&](const VRMExpressionNode& e){return e.node<0||(cgltf_size)e.node>=data->nodes_count;}),out.animationExpressions.end());
 if(out.lookAtNode<0||(cgltf_size)out.lookAtNode>=data->nodes_count)out.lookAtNode=-1;
 out.humanoidBones.erase(std::remove_if(out.humanoidBones.begin(),out.humanoidBones.end(),[&](const VRMHumanoidBone& b){return b.node<0||(cgltf_size)b.node>=data->nodes_count;}),out.humanoidBones.end());
 for(auto& ex:out.expressions){ex.materialColorBinds.erase(std::remove_if(ex.materialColorBinds.begin(),ex.materialColorBinds.end(),[&](const VRMMaterialColorBind& b){return b.material<0||(cgltf_size)b.material>=data->materials_count;}),ex.materialColorBinds.end());ex.textureTransformBinds.erase(std::remove_if(ex.textureTransformBinds.begin(),ex.textureTransformBinds.end(),[&](const VRMTextureTransformBind& b){return b.material<0||(cgltf_size)b.material>=data->materials_count;}),ex.textureTransformBinds.end());ex.morphBinds.erase(std::remove_if(ex.morphBinds.begin(),ex.morphBinds.end(),[&](const VRMMorphBind& b){if(b.node<0||(cgltf_size)b.node>=data->nodes_count||b.targetIndex<0)return true;const auto* node=&data->nodes[b.node];if(!node->mesh)return true;for(cgltf_size p=0;p<node->mesh->primitives_count;p++)if((cgltf_size)b.targetIndex<node->mesh->primitives[p].targets_count)return false;return true;}),ex.morphBinds.end());}
 for(auto& g:out.springColliderGroups)g.colliders.erase(std::remove_if(g.colliders.begin(),g.colliders.end(),[&](int i){return i<0||(size_t)i>=out.springColliders.size()||out.springColliders[(size_t)i].node<0||(cgltf_size)out.springColliders[(size_t)i].node>=data->nodes_count;}),g.colliders.end());
 
 out.springChains.erase(std::remove_if(out.springChains.begin(),out.springChains.end(),[&](VRMSpringChain& s){s.colliderGroups.erase(std::remove_if(s.colliderGroups.begin(),s.colliderGroups.end(),[&](int i){return i<0||(size_t)i>=out.springColliderGroups.size();}),s.colliderGroups.end());s.joints.erase(std::remove_if(s.joints.begin(),s.joints.end(),[&](const VRMSpringJoint& j){return j.node<0||(cgltf_size)j.node>=data->nodes_count;}),s.joints.end());return s.joints.empty();}),out.springChains.end());
 out.nodeConstraints.erase(std::remove_if(out.nodeConstraints.begin(),out.nodeConstraints.end(),[&](const VRMNodeConstraint& c){return c.node<0||(cgltf_size)c.node>=data->nodes_count||c.source<0||(cgltf_size)c.source>=data->nodes_count;}),out.nodeConstraints.end());
}
static void parseVrmAnimation(const json& source,VRMInfo& out){out.hasVrmAnimation=true;out.isVrmAnimationAsset=true;if(source.contains("humanoid")&&source["humanoid"].is_object()){const auto& h=source["humanoid"];if(h.contains("humanBones")&&h["humanBones"].is_object())for(auto it=h["humanBones"].begin();it!=h["humanBones"].end();++it){int n=jsonInt(it.value(),"node");if(n>=0)out.animationHumanoidBones.push_back({it.key(),n});}}if(source.contains("expressions")&&source["expressions"].is_object()){const auto& e=source["expressions"];for(const char* group:{"preset","custom"})if(e.contains(group)&&e[group].is_object())for(auto it=e[group].begin();it!=e[group].end();++it){int n=jsonInt(it.value(),"node");if(n>=0)out.animationExpressions.push_back({std::string(group)+"."+it.key(),n});}}if(source.contains("lookAt")&&source["lookAt"].is_object()){const auto& look=source["lookAt"];out.lookAtNode=jsonInt(look,"node");if(look.contains("offsetFromHeadBone")&&look["offsetFromHeadBone"].is_array()&&look["offsetFromHeadBone"].size()==3)for(int i=0;i<3;i++)if(look["offsetFromHeadBone"][i].is_number())out.lookAtOffset[i]=look["offsetFromHeadBone"][i].get<float>();}}
bool vrmInspectExtensions(const cgltf_data* data,VRMInfo* out){
 if(!data||!out)return false;*out=VRMInfo{};auto* v0=findExtension(data->data_extensions,data->data_extensions_count,"VRM");auto* v1=findExtension(data->data_extensions,data->data_extensions_count,"VRMC_vrm");
 try{
  if(v1&&v1->data){json j=json::parse(v1->data);out->valid=true;out->version=1;out->specVersion=jsonString(j,"specVersion");
   if(j.contains("meta")&&j["meta"].is_object()){out->title=jsonString(j["meta"],"name");if(j["meta"].contains("authors")&&j["meta"]["authors"].is_array())for(const auto& a:j["meta"]["authors"])if(a.is_string()){if(!out->author.empty())out->author+=", ";out->author+=a.get<std::string>();}}
   parseVrm1Humanoid(j,*out);parseVrm1Expressions(j,*out,data);if(j.contains("lookAt")&&j["lookAt"].is_object()){const auto& look=j["lookAt"];out->lookAtType=jsonString(look,"type");if(look.contains("offsetFromHeadBone")&&look["offsetFromHeadBone"].is_array()&&look["offsetFromHeadBone"].size()==3)for(int k=0;k<3;k++)if(look["offsetFromHeadBone"][k].is_number())out->lookAtOffset[k]=look["offsetFromHeadBone"][k].get<float>();out->lookAtHorizontalInner=parseLookAtRange(look,"rangeMapHorizontalInner");out->lookAtHorizontalOuter=parseLookAtRange(look,"rangeMapHorizontalOuter");out->lookAtVerticalDown=parseLookAtRange(look,"rangeMapVerticalDown");out->lookAtVerticalUp=parseLookAtRange(look,"rangeMapVerticalUp");}
  }else if(v0&&v0->data){json j=json::parse(v0->data);out->valid=true;out->version=0;out->specVersion=jsonString(j,"specVersion");if(j.contains("meta")&&j["meta"].is_object()){out->title=jsonString(j["meta"],"title");out->author=jsonString(j["meta"],"author");}
   parseVrm0Humanoid(j,*out);parseVrm0Expressions(j,*out,data);parseSpring0(j,data,*out);parseVrm0Mtoon(j,*out);
  }else {auto* onlyAnim=findExtension(data->data_extensions,data->data_extensions_count,"VRMC_vrm_animation");if(!onlyAnim||!onlyAnim->data)return false;out->valid=true;out->version=1;out->specVersion="1.0";}
  auto* spring=findExtension(data->data_extensions,data->data_extensions_count,"VRMC_springBone");if(spring&&spring->data&&out->version==1)parseSpring1(json::parse(spring->data),*out);
  auto* anim=findExtension(data->data_extensions,data->data_extensions_count,"VRMC_vrm_animation");if(anim&&anim->data)parseVrmAnimation(json::parse(anim->data),*out);
  for(cgltf_size i=0;i<data->nodes_count;i++){auto* c=findExtension(data->nodes[i].extensions,data->nodes[i].extensions_count,"VRMC_node_constraint");if(c&&c->data){json j=json::parse(c->data);VRMNodeConstraint x;x.node=(int)i;x.type=j.contains("roll")?"roll":j.contains("aim")?"aim":j.contains("rotation")?"rotation":"";const json* spec=x.type.empty()?nullptr:&j[x.type];if(spec){x.source=jsonInt(*spec,"source");x.weight=jsonFloat(*spec,"weight",1.f);const char* axisKey=x.type=="roll"?"rollAxis":"aimAxis";if(spec->contains(axisKey)&&(*spec)[axisKey].is_array()&&(*spec)[axisKey].size()==3)for(int k=0;k<3;k++)if((*spec)[axisKey][k].is_number())x.axis[k]=(*spec)[axisKey][k].get<float>();}out->nodeConstraints.push_back(x);}}
  if(out->version==1)parseMtoon(data,*out);
  validateRuntimeIndices(data,*out);
  out->humanoidBoneCount=out->humanoidBones.size();out->expressionCount=out->expressions.size();out->springChainCount=out->springChains.size();for(const auto& s:out->springChains)out->springJointCount+=s.joints.size();out->mtoonMaterialCount=out->mtoonMaterials.size();out->nodeConstraintCount=out->nodeConstraints.size();
  VRMLOG("VRM %d %s: humanoid=%zu expressions=%zu springs=%zu/%zu MToon=%zu VRMA=%d constraints=%zu",out->version,out->title.c_str(),out->humanoidBoneCount,out->expressionCount,out->springChainCount,out->springJointCount,out->mtoonMaterialCount,out->hasVrmAnimation?1:0,out->nodeConstraintCount);return true;
 }catch(const std::exception& e){VRMLOG("VRM extension parse failed: %s",e.what());*out=VRMInfo{};return false;}
}
bool vrmParserSelfTest(){
 try{
  json j1=json::parse(R"({"specVersion":"1.0","humanoid":{"humanBones":{"hips":{"node":0},"head":{"node":1}}},"expressions":{"preset":{"happy":{"morphTargetBinds":[{"node":1,"index":0,"weight":0.8}],"materialColorBinds":[{"material":0,"type":"color","targetValue":[1,0.5,0.5,1]}],"textureTransformBinds":[{"material":0,"scale":[1.2,1.2],"offset":[0.1,0.0]}]}}}})");
  VRMInfo a;parseVrm1Humanoid(j1,a);parseVrm1Expressions(j1,a,nullptr);if(a.humanoidBones.size()!=2||a.expressions.size()!=1||a.expressions[0].morphBinds.size()!=1||a.expressions[0].morphBinds[0].node!=1||a.expressions[0].materialColorBinds.size()!=1||a.expressions[0].textureTransformBinds.size()!=1||std::fabs(a.expressions[0].morphBinds[0].weight-.8f)>.001f)return false;
  json j0=json::parse(R"({"specVersion":"0.0","humanoid":{"humanBones":[{"bone":"hips","node":0}]},"blendShapeMaster":{"blendShapeGroups":[{"name":"Joy","binds":[{"mesh":0,"index":1,"weight":75}]}]}})");
  VRMInfo b;parseVrm0Humanoid(j0,b);parseVrm0Expressions(j0,b,nullptr);if(b.humanoidBones.size()!=1||b.expressions.size()!=1||b.expressions[0].morphBinds[0].weight<.749f||b.expressions[0].morphBinds[0].weight>.751f)return false;
  json s=json::parse(R"({"specVersion":"1.0","colliders":[{},{"node":1,"shape":{"sphere":{"offset":[0,0,0],"radius":0.2}}}],"colliderGroups":[{},{"colliders":[1]}],"springs":[{"name":"hair","colliderGroups":[1],"joints":[{"node":2,"stiffness":1.2,"gravityPower":0.3},{"node":3}]}]})");VRMInfo c;parseSpring1(s,c);if(c.springChains.size()!=1||c.springChains[0].joints.size()!=2||c.springColliders.size()!=2||c.springColliderGroups.size()!=2||c.springChains[0].colliderGroups.size()!=1||c.springChains[0].colliderGroups[0]!=1||c.springColliderGroups[1].colliders[0]!=1||std::fabs(c.springChains[0].joints[0].gravityPower-.3f)>.001f)return false;
  json va=json::parse(R"({"specVersion":"1.0","humanoid":{"humanBones":{"hips":{"node":0}}},"expressions":{"preset":{"happy":{"node":3}}},"lookAt":{"node":4,"offsetFromHeadBone":[0,0.06,0]}})");VRMInfo d;parseVrmAnimation(va,d);if(!d.hasVrmAnimation||d.animationHumanoidBones.size()!=1||d.animationExpressions.size()!=1||d.lookAtNode!=4)return false;
  cgltf_data legacyData{};
  cgltf_node legacyNodes[4]{};
  cgltf_node* legacyChildren0[]={&legacyNodes[1]};
  cgltf_node* legacyChildren1[]={&legacyNodes[2]};
  legacyNodes[0].children=legacyChildren0;legacyNodes[0].children_count=1;
  legacyNodes[1].children=legacyChildren1;legacyNodes[1].children_count=1;
  legacyData.nodes=legacyNodes;legacyData.nodes_count=4;
  json legacy=json::parse(R"({"secondaryAnimation":{"colliderGroups":[null,{"node":0,"colliders":[]}],"boneGroups":[{"bones":[0,3],"colliderGroups":[1],"stiffiness":1.5,"gravityPower":0.25,"gravityDir":[1,0,0],"dragForce":0.3,"hitRadius":0.04}]}})");
  VRMInfo legacyInfo;parseSpring0(legacy,&legacyData,legacyInfo);
  if(legacyInfo.springChains.size()!=2||legacyInfo.springChains[0].joints.size()!=4||
     !legacyInfo.springChains[0].joints.back().virtualTail||
     legacyInfo.springChains[0].joints.back().node!=2||
     legacyInfo.springChains[1].joints.size()!=2||!legacyInfo.springChains[1].joints.back().virtualTail||
     legacyInfo.springChains[1].joints[0].node!=3||
     legacyInfo.springColliderGroups.size()!=2||legacyInfo.springChains[0].colliderGroups.size()!=1||legacyInfo.springChains[0].colliderGroups[0]!=1||
     std::fabs(legacyInfo.springChains[0].joints[0].hitRadius-.04f)>.001f||
     std::fabs(legacyInfo.springChains[0].joints[0].gravityDir[0]-1.f)>.001f)return false;
  return true;
 }catch(...){return false;}
}
