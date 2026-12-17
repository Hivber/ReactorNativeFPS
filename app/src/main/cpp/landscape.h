#pragma once
#include <cstddef>
void landscapeInit();
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size);
unsigned int landscapeSkyTexture();
void landscapeDraw(const float* viewProjection);
void landscapeDrawShadow(const float* lightViewProjection);
void landscapeSetShadow(const float* lightViewProjection, unsigned int shadowTexture);
float landscapeHeight(float x,float z);
bool landscapeCopyCollisionHeights(float* outSamples, int capacity, int* outCount,
                                   float* outOriginX, float* outOriginZ, float* outSpacing);
