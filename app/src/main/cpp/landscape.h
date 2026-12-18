#pragma once
#include <cstddef>
inline constexpr float LANDSCAPE_HALF_WIDTH = 244.0f;
inline constexpr float LANDSCAPE_HALF_DEPTH = 149.0f;
void landscapeInit();
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size);
unsigned int landscapeSkyTexture();
void landscapeDraw(const float* viewProjection,const float* lightViewProjection,unsigned int shadowTexture);
void landscapeDrawShadow(const float* lightViewProjection);
float landscapeHeight(float x,float z);

size_t landscapeVertexFloatCount();
size_t landscapeIndexCount();
void landscapeCopyMesh(float* vertices,size_t vertexCapacity,unsigned int* indices,size_t indexCapacity);

void landscapeReleaseGpuResources();
