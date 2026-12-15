#pragma once
#include <cstddef>
void landscapeInit();
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size);
unsigned int landscapeSkyTexture();
void landscapeDraw(const float* viewProjection,const float* cameraPosition);
float landscapeHeight(float x,float z);
