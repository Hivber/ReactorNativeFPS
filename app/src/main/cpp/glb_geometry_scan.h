#pragma once
#include <cstddef>

struct GLBColliderBox {
    float minX, maxX, minY, maxY, minZ, maxZ;
};

// CPU-only GLB geometry inspection. This API must never create or use GLES objects.
bool glbScanModelGeometry(const char* name, const unsigned char* bytes, size_t size,
                          char* diagnostic, size_t diagnosticCapacity);
int glbGetScannedModelColliderBoxes(const char* name, GLBColliderBox* out, int capacity);
bool glbGetScannedModelGroundAnchor(const char* name, float* outX, float* outY, float* outZ);
void glbClearScannedModelGeometry();
