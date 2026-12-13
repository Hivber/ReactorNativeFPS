#pragma once
#include <GLES3/gl3.h>
#include <cstddef>
bool glbLoadModel(const char* name,const unsigned char* bytes,size_t size);
bool glbDrawModel(const char* name,const float* viewProjection,const float* world,const float* viewPosition);
void glbReleaseModels();
