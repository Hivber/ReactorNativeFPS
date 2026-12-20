#include "glb_geometry_scan.h"
#include "cgltf.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
struct Point3 { float x, y, z; };
struct ScanRecord {
    std::vector<GLBColliderBox> boxes;
    float groundX = 0.f, groundY = 0.f, groundZ = 0.f;
    bool groundValid = false;
    size_t primitiveCount = 0;
    size_t vertexCount = 0;
    size_t supportVertexCount = 0;
};
std::unordered_map<std::string, ScanRecord> gScannedGeometry;

uint32_t readU32LE(const unsigned char* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
void diagnostic(char* out, size_t capacity, const char* message) {
    if (!out || capacity == 0) return;
    std::snprintf(out, capacity, "%s", message ? message : "unknown error");
    out[capacity - 1] = '\0';
}
float median(std::vector<float>& values) {
    const size_t middle = values.size() / 2;
    std::nth_element(values.begin(), values.begin() + middle, values.end());
    const float upper = values[middle];
    if (values.size() & 1U) return upper;
    const float lower = *std::max_element(values.begin(), values.begin() + middle);
    return (lower + upper) * 0.5f;
}
bool finiteMatrix(const float* matrix) {
    for (int i = 0; i < 16; ++i) if (!std::isfinite(matrix[i])) return false;
    return true;
}
bool transformPoint(const float* m, const float* p, Point3& out) {
    const float x = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12];
    const float y = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13];
    const float z = m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14];
    const float w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15];
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        !std::isfinite(w) || std::fabs(w) < 1.0e-8f) return false;
    out = {x / w, y / w, z / w};
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}
}

bool glbScanModelGeometry(const char* name, const unsigned char* bytes, size_t size,
                          char* diagnosticOut, size_t diagnosticCapacity) {
    if (name && *name) gScannedGeometry.erase(name);
    if (!name || !*name || !bytes || size < 20) {
        diagnostic(diagnosticOut, diagnosticCapacity, "header: missing name/data or truncated GLB");
        return false;
    }
    if (std::memcmp(bytes, "glTF", 4) != 0) {
        diagnostic(diagnosticOut, diagnosticCapacity, "header: GLB magic is not glTF");
        return false;
    }
    if (readU32LE(bytes + 4) != 2U) {
        diagnostic(diagnosticOut, diagnosticCapacity, "header: only GLB version 2 is supported");
        return false;
    }
    const uint32_t declaredLength = readU32LE(bytes + 8);
    if (declaredLength < 20U || static_cast<uint64_t>(declaredLength) > size) {
        diagnostic(diagnosticOut, diagnosticCapacity, "header: declared GLB length exceeds supplied data");
        return false;
    }

    cgltf_options options{};
    cgltf_data* rawData = nullptr;
    const cgltf_result parseResult = cgltf_parse(&options, bytes, size, &rawData);
    if (parseResult != cgltf_result_success || !rawData) {
        char message[160];
        std::snprintf(message, sizeof(message), "parse: cgltf_parse failed (%d)", static_cast<int>(parseResult));
        diagnostic(diagnosticOut, diagnosticCapacity, message);
        if (rawData) cgltf_free(rawData);
        return false;
    }
    const cgltf_result bufferResult = cgltf_load_buffers(&options, rawData, nullptr);
    if (bufferResult != cgltf_result_success) {
        char message[160];
        std::snprintf(message, sizeof(message), "buffers: cgltf_load_buffers failed (%d)", static_cast<int>(bufferResult));
        diagnostic(diagnosticOut, diagnosticCapacity, message);
        cgltf_free(rawData);
        return false;
    }

    ScanRecord record;
    std::vector<Point3> allVertices;
    bool failed = false;
    std::string failure;
    const auto processMesh = [&](cgltf_mesh* mesh, const float* world, int nodeIndex) -> bool {
        if (!mesh) return true;
        for (cgltf_size primitiveIndex = 0; primitiveIndex < mesh->primitives_count; ++primitiveIndex) {
            const cgltf_primitive& primitive = mesh->primitives[primitiveIndex];
            const cgltf_accessor* position = nullptr;
            for (cgltf_size ai = 0; ai < primitive.attributes_count; ++ai) {
                const cgltf_attribute& attribute = primitive.attributes[ai];
                if (attribute.type == cgltf_attribute_type_position && attribute.index == 0) {
                    position = attribute.data;
                    break;
                }
            }
            if (!position) {
                char message[192];
                std::snprintf(message, sizeof(message), "accessor: mesh primitive has no POSITION (node=%d primitive=%zu)",
                              nodeIndex, static_cast<size_t>(primitiveIndex));
                failure = message;
                return false;
            }
            if (position->type != cgltf_type_vec3 || position->count == 0 ||
                position->count > static_cast<cgltf_size>(std::numeric_limits<size_t>::max() / 3U)) {
                char message[192];
                std::snprintf(message, sizeof(message), "accessor: invalid POSITION VEC3/count (node=%d primitive=%zu)",
                              nodeIndex, static_cast<size_t>(primitiveIndex));
                failure = message;
                return false;
            }
            const size_t floatCount = static_cast<size_t>(position->count) * 3U;
            std::vector<float> positions(floatCount);
            const cgltf_size unpacked = cgltf_accessor_unpack_floats(position, positions.data(),
                                                                      static_cast<cgltf_size>(positions.size()));
            if (unpacked != static_cast<cgltf_size>(positions.size())) {
                char message[192];
                std::snprintf(message, sizeof(message), "accessor: POSITION unpack incomplete (node=%d primitive=%zu got=%zu expected=%zu)",
                              nodeIndex, static_cast<size_t>(primitiveIndex), static_cast<size_t>(unpacked), positions.size());
                failure = message;
                return false;
            }

            GLBColliderBox box{
                std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
                std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
                std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()
            };
            for (cgltf_size vi = 0; vi < position->count; ++vi) {
                const size_t offset = static_cast<size_t>(vi) * 3U;
                const float local[3] = {positions[offset], positions[offset + 1U], positions[offset + 2U]};
                if (!std::isfinite(local[0]) || !std::isfinite(local[1]) || !std::isfinite(local[2])) {
                    char message[192];
                    std::snprintf(message, sizeof(message), "vertices: non-finite POSITION (node=%d primitive=%zu vertex=%zu)",
                                  nodeIndex, static_cast<size_t>(primitiveIndex), static_cast<size_t>(vi));
                    failure = message;
                    return false;
                }
                Point3 point{};
                if (!transformPoint(world, local, point)) {
                    char message[192];
                    std::snprintf(message, sizeof(message), "transform: invalid world vertex (node=%d primitive=%zu vertex=%zu)",
                                  nodeIndex, static_cast<size_t>(primitiveIndex), static_cast<size_t>(vi));
                    failure = message;
                    return false;
                }
                box.minX = std::min(box.minX, point.x); box.maxX = std::max(box.maxX, point.x);
                box.minY = std::min(box.minY, point.y); box.maxY = std::max(box.maxY, point.y);
                box.minZ = std::min(box.minZ, point.z); box.maxZ = std::max(box.maxZ, point.z);
                allVertices.push_back(point);
            }
            const float sx = box.maxX - box.minX;
            const float sy = box.maxY - box.minY;
            const float sz = box.maxZ - box.minZ;
            if (!std::isfinite(sx) || !std::isfinite(sy) || !std::isfinite(sz) ||
                sx <= 0.f || sy <= 0.f || sz <= 0.f) {
                char message[192];
                std::snprintf(message, sizeof(message), "geometry: degenerate transformed primitive bounds (node=%d primitive=%zu)",
                              nodeIndex, static_cast<size_t>(primitiveIndex));
                failure = message;
                return false;
            }
            record.boxes.push_back(box);
            ++record.primitiveCount;
            record.vertexCount += static_cast<size_t>(position->count);
        }
        return true;
    };

    size_t meshNodeCount = 0;
    for (cgltf_size ni = 0; ni < rawData->nodes_count && !failed; ++ni) {
        cgltf_node* node = &rawData->nodes[ni];
        if (!node->mesh) continue;
        ++meshNodeCount;
        float world[16];
        cgltf_node_transform_world(node, world);
        if (!finiteMatrix(world)) {
            char message[160];
            std::snprintf(message, sizeof(message), "transform: non-finite node matrix (node=%zu)", static_cast<size_t>(ni));
            failure = message;
            failed = true;
            break;
        }
        if (!processMesh(node->mesh, world, static_cast<int>(ni))) failed = true;
    }
    if (!failed && meshNodeCount == 0) {
        const float identity[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        for (cgltf_size mi = 0; mi < rawData->meshes_count && !failed; ++mi) {
            if (!processMesh(&rawData->meshes[mi], identity, -1)) failed = true;
        }
    }
    cgltf_free(rawData);

    if (failed) {
        diagnostic(diagnosticOut, diagnosticCapacity, failure.c_str());
        return false;
    }
    if (record.primitiveCount == 0 || allVertices.empty() || record.boxes.empty()) {
        diagnostic(diagnosticOut, diagnosticCapacity, "geometry: no valid mesh primitives or POSITION vertices");
        return false;
    }

    float minY = std::numeric_limits<float>::infinity();
    float maxY = -std::numeric_limits<float>::infinity();
    for (const Point3& point : allVertices) {
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }
    const float height = maxY - minY;
    if (!std::isfinite(height) || height <= 0.001f) {
        diagnostic(diagnosticOut, diagnosticCapacity, "anchor: transformed geometry has no usable vertical extent");
        return false;
    }

    // The bottom support sample is computed from transformed source vertices.
    // A 5% band normally captures the base; expand to 10% only when the asset
    // has too few low vertices for a stable median. No synthetic trunk is made.
    const float contactTolerance = std::max(0.005f, height * 0.001f);
    size_t contactCount = 0;
    for (const Point3& point : allVertices) if (point.y <= minY + contactTolerance) ++contactCount;
    float supportBand = std::max(contactTolerance, height * 0.05f);
    std::vector<float> supportX, supportZ;
    auto collectSupport = [&](float band) {
        supportX.clear(); supportZ.clear();
        for (const Point3& point : allVertices) {
            if (point.y <= minY + band) {
                supportX.push_back(point.x);
                supportZ.push_back(point.z);
            }
        }
    };
    collectSupport(supportBand);
    if (supportX.size() < 6U) {
        supportBand = std::max(contactTolerance, height * 0.10f);
        collectSupport(supportBand);
    }
    if (supportX.size() < 3U) {
        diagnostic(diagnosticOut, diagnosticCapacity, "anchor: fewer than three vertices in the bottom support region");
        return false;
    }

    record.groundX = median(supportX);
    record.groundY = minY;
    record.groundZ = median(supportZ);
    record.groundValid = std::isfinite(record.groundX) && std::isfinite(record.groundY) &&
                         std::isfinite(record.groundZ);
    record.supportVertexCount = supportX.size();
    if (!record.groundValid || contactCount == 0U) {
        diagnostic(diagnosticOut, diagnosticCapacity, "anchor: ground support center is not finite or has no contact vertices");
        return false;
    }

    char summary[256];
    std::snprintf(summary, sizeof(summary),
                  "ok primitives=%zu vertices=%zu contact=%zu support=%zu band=%.5f boundsY=[%.5f,%.5f] anchor=(%.5f,%.5f,%.5f)",
                  record.primitiveCount, record.vertexCount, contactCount, record.supportVertexCount,
                  supportBand, minY, maxY, record.groundX, record.groundY, record.groundZ);
    diagnostic(diagnosticOut, diagnosticCapacity, summary);
    gScannedGeometry.emplace(name, std::move(record));
    return true;
}

int glbGetScannedModelColliderBoxes(const char* name, GLBColliderBox* out, int capacity) {
    if (!name) return 0;
    const auto it = gScannedGeometry.find(name);
    if (it == gScannedGeometry.end()) return 0;
    const int count = static_cast<int>(it->second.boxes.size());
    if (out && capacity > 0) {
        const size_t copied = std::min(static_cast<size_t>(capacity), it->second.boxes.size());
        std::copy_n(it->second.boxes.begin(), copied, out);
    }
    return count;
}

bool glbGetScannedModelGroundAnchor(const char* name, float* outX, float* outY, float* outZ) {
    if (!name || !outX || !outY || !outZ) return false;
    const auto it = gScannedGeometry.find(name);
    if (it == gScannedGeometry.end() || !it->second.groundValid) return false;
    *outX = it->second.groundX;
    *outY = it->second.groundY;
    *outZ = it->second.groundZ;
    return true;
}

void glbClearScannedModelGeometry() {
    gScannedGeometry.clear();
}
