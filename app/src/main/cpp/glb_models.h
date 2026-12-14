#pragma once
#include <GLES3/gl3.h>
#include <cstddef>
bool glbLoadModel(const char* name,const unsigned char* bytes,size_t size);
int glbFindAnimation(const char* modelName,const char* clipName);
bool glbDrawModel(const char* name,const float* viewProjection,const float* world,const float* viewPosition,float animationTime=0.f,int clipIndex=-1,bool loop=true);
void glbReleaseModels();

struct GLBColliderBox{float minX,maxX,minY,maxY,minZ,maxZ;};
int glbGetModelColliderBoxes(const char* name,GLBColliderBox* out,int capacity);
