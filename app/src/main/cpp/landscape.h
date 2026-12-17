#pragma once
#include <cstddef>
void landscapeInit();
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size);
unsigned int landscapeSkyTexture();
void landscapeDraw(const float* viewProjection);
float landscapeHeight(float x,float z);
bool landscapeCopyCollisionHeights(float* outSamples, int capacity, int* outCount,
                                   float* outOriginX, float* outOriginZ, float* outSpacing);
