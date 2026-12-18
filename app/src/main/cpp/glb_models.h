#pragma once
#include <GLES3/gl3.h>
#include <cstddef>
#include "vrm_loader.h"
bool glbLoadModel(const char* name,const unsigned char* bytes,size_t size);
int glbFindAnimation(const char* modelName,const char* clipName);
bool glbDrawModel(const char* name,const float* viewProjection,const float* world,const float* viewPosition,float animationTime=0.f,int clipIndex=-1,bool loop=true);
void glbReleaseModels();
void glbSetShadowMap(const float* lightViewProjection, unsigned int shadowTexture);
bool glbDrawModelShadow(const char* name,const float* lightViewProjection,const float* world,
                        float animationTime=0.f,int clipIndex=-1,bool loop=true);
bool glbSetExpression(const char* modelName,const char* expression,float weight);
bool glbGetVRMInfo(const char* modelName,VRMInfo* out);
void glbClearExpressions(const char* modelName);
bool glbApplyVRMA(const char* targetModelName,const char* animationModelName,int clipIndex,float time,bool loop=true);
void glbClearVRMA(const char* targetModelName);

struct GLBColliderBox{float minX,maxX,minY,maxY,minZ,maxZ;};
int glbGetModelColliderBoxes(const char* name,GLBColliderBox* out,int capacity);
bool glbGetModelBounds(const char* name,GLBColliderBox* out);
