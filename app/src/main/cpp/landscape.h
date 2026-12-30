#pragma once
#include <cstddef>
#include <cstdint>
void landscapeInit();
bool landscapeLoadTexture(const char* name,const unsigned char* bytes,size_t size);
unsigned int landscapeSkyTexture();
void landscapeDraw(const float* viewProjection);
float landscapeHeight(float x,float z);
bool landscapeCopyCollisionHeights(float* outSamples, int capacity, int* outCount,
                                   float* outOriginX, float* outOriginZ, float* outSpacing);

#include <cstddef>
#include <cstdint>
size_t landscapeVertexFloatCount();
size_t landscapeIndexCount();
bool landscapeCopyMesh(float* vertices,size_t vertexFloatCapacity,unsigned int* indices,size_t indexCapacity);
bool landscapeCopyVertices(float* vertices,size_t capacity);
bool landscapeCopyIndices(unsigned int* indices,size_t capacity);

void landscapeBuildMesh();
void landscapeSetWorldSeed(std::uint64_t seed);

void landscapeBuildTextures();
size_t landscapeTextureByteCount(int index);
bool landscapeCopyTexture(int index,unsigned char* out,size_t capacity);
