#pragma once
struct cgltf_data;
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct VRMHumanoidBone { std::string name; int node=-1; };
struct VRMMorphBind { std::string expression; int node=-1; int mesh=-1; int targetIndex=-1; float weight=0.f; bool legacyMeshBinding=false; };
struct VRMMaterialColorBind { int material=-1; std::string type; float targetValue[4]={1.f,1.f,1.f,1.f}; };
struct VRMTextureTransformBind { int material=-1; float scale[2]={1.f,1.f}; float offset[2]={0.f,0.f}; };
struct VRMExpression { std::string name; bool isBinary=false; std::vector<VRMMorphBind> morphBinds; std::vector<VRMMaterialColorBind> materialColorBinds; std::vector<VRMTextureTransformBind> textureTransformBinds; };
struct VRMExpressionNode { std::string name; int node=-1; };
struct VRMSpringJoint { int node=-1; bool virtualTail=false; float hitRadius=0.f; float stiffness=1.f; float gravityPower=0.f; float gravityDir[3]={0.f,-1.f,0.f}; float dragForce=.4f; };
struct VRMSpringCollider { int node=-1; bool capsule=false; float offset[3]={0.f,0.f,0.f}; float tail[3]={0.f,0.f,0.f}; float radius=0.f; };
struct VRMSpringColliderGroup { std::string name; std::vector<int> colliders; };
struct VRMSpringChain { std::string name; std::vector<VRMSpringJoint> joints; std::vector<int> colliderGroups; };
struct VRMNodeConstraint { int node=-1; int source=-1; std::string type; float weight=1.f; float axis[3]={0.f,1.f,0.f}; };
struct VRMLookAtRange { float inputMaxValue=90.f; float outputScale=10.f; };
struct VRMMtoonMaterialInfo {
    uint32_t materialIndex=0;
    float shadingToonyFactor=.9f, shadingShiftFactor=0.f, giEqualizationFactor=.9f;
    float rimLightingMixFactor=1.f, outlineWidthFactor=0.f;
    float shadeColor[3]={.5f,.5f,.5f};
    float parametricRimFresnelPower=5.f, parametricRimLift=.0f;
};
struct VRMInfo {
    bool valid=false;
    int version=0;
    std::string specVersion,title,author;
    size_t humanoidBoneCount=0,springChainCount=0,springJointCount=0,expressionCount=0,mtoonMaterialCount=0,nodeConstraintCount=0;
    bool hasVrmAnimation=false;
    bool isVrmAnimationAsset=false;
    int lookAtNode=-1;
    std::string lookAtType;
    float lookAtOffset[3]={0.f,0.f,0.f};
    VRMLookAtRange lookAtHorizontalInner,lookAtHorizontalOuter,lookAtVerticalDown,lookAtVerticalUp;
    std::vector<VRMHumanoidBone> animationHumanoidBones;
    std::vector<VRMExpressionNode> animationExpressions;
    std::vector<VRMHumanoidBone> humanoidBones;
    std::vector<VRMExpression> expressions;
    std::vector<VRMSpringChain> springChains;
    std::vector<VRMSpringCollider> springColliders;
    std::vector<VRMSpringColliderGroup> springColliderGroups;
    std::vector<VRMNodeConstraint> nodeConstraints;
    std::vector<VRMMtoonMaterialInfo> mtoonMaterials;
};
// Extension payloads are copied into owned runtime structures before cgltf_data is freed.
bool vrmInspectExtensions(const cgltf_data* data, VRMInfo* outInfo);
bool vrmParserSelfTest();
