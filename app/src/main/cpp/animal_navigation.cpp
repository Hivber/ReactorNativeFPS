#include "animal_navigation.h"
#include "landscape.h"

#include <Recast.h>
#include <DetourAlloc.h>
#include <DetourCommon.h>
#include <DetourNavMesh.h>
#include <DetourNavMeshBuilder.h>
#include <DetourNavMeshQuery.h>
#include <DetourStatus.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace {
constexpr float kCellSize = 1.0f;
constexpr float kCellHeight = 0.20f;
constexpr float kAgentHeight = 1.80f;
constexpr float kAgentRadius = 0.35f;
constexpr float kAgentClimb = 0.45f;
constexpr float kWaypointRadius = 0.65f;
constexpr int kMaxCorridorPolys = 256;
constexpr int kMaxStraightPoints = 32;
constexpr unsigned short kWalkableFlag = 0x0001;

struct AnimalRoute {
    std::vector<std::array<float, 3>> points;
    std::size_t nextPoint = 0;
    float targetX = 0.0f;
    float targetZ = 0.0f;
    int tick = 0;
    int nextPlanTick = 0;
    bool hasPath = false;
};

std::mutex gMutex;
dtNavMesh* gNavMesh = nullptr;
dtNavMeshQuery* gQuery = nullptr;
std::unordered_map<uint32_t, AnimalRoute> gRoutes;

void clearNavMeshLocked() {
    gRoutes.clear();
    if (gQuery) {
        dtFreeNavMeshQuery(gQuery);
        gQuery = nullptr;
    }
    if (gNavMesh) {
        dtFreeNavMesh(gNavMesh);
        gNavMesh = nullptr;
    }
}

bool finite3(const float* p) {
    return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
}

bool planRouteLocked(AnimalRoute& route, float sx, float sz, float tx, float tz) {
    if (!gQuery) return false;
    const float start[3] = {sx, landscapeHeight(sx, sz) + 0.12f, sz};
    const float end[3] = {tx, landscapeHeight(tx, tz) + 0.12f, tz};
    const float extents[3] = {2.5f, 4.0f, 2.5f};
    float nearestStart[3] = {}, nearestEnd[3] = {};
    dtPolyRef startRef = 0, endRef = 0;
    dtQueryFilter filter;
    filter.setIncludeFlags(kWalkableFlag);
    filter.setExcludeFlags(0);
    const dtStatus startStatus = gQuery->findNearestPoly(start, extents, &filter, &startRef, nearestStart);
    const dtStatus endStatus = gQuery->findNearestPoly(end, extents, &filter, &endRef, nearestEnd);
    if (dtStatusFailed(startStatus) || dtStatusFailed(endStatus) || !startRef || !endRef) return false;

    dtPolyRef corridor[kMaxCorridorPolys] = {};
    int corridorCount = 0;
    const dtStatus pathStatus = gQuery->findPath(startRef, endRef, nearestStart, nearestEnd,
                                                  &filter, corridor, &corridorCount,
                                                  kMaxCorridorPolys);
    if (dtStatusFailed(pathStatus) || corridorCount <= 0) return false;
    if (corridor[corridorCount - 1] != endRef) return false;

    float straight[kMaxStraightPoints * 3] = {};
    unsigned char straightFlags[kMaxStraightPoints] = {};
    dtPolyRef straightRefs[kMaxStraightPoints] = {};
    int straightCount = 0;
    const dtStatus straightStatus = gQuery->findStraightPath(
        nearestStart, nearestEnd, corridor, corridorCount,
        straight, straightFlags, straightRefs, &straightCount,
        kMaxStraightPoints, 0);
    if (dtStatusFailed(straightStatus) || straightCount <= 0) return false;

    route.points.clear();
    route.points.reserve(static_cast<std::size_t>(straightCount));
    for (int i = 0; i < straightCount; ++i) {
        const float* p = &straight[i * 3];
        if (!finite3(p)) continue;
        route.points.push_back({p[0], p[1], p[2]});
    }
    if (route.points.empty()) return false;
    route.nextPoint = route.points.size() > 1 ? 1 : 0;
    route.targetX = tx;
    route.targetZ = tz;
    route.hasPath = true;
    return true;
}
} // namespace

bool animalNavigationBuild() {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gNavMesh && gQuery) return true;

    landscapeBuildMesh();
    const std::size_t floatCount = landscapeVertexFloatCount();
    const std::size_t indexCount = landscapeIndexCount();
    if (floatCount < 18 || floatCount % 6 != 0 || indexCount < 3 || indexCount % 3 != 0)
        return false;

    const std::size_t vertexCount = floatCount / 6;
    const std::size_t triangleCount = indexCount / 3;
    if (vertexCount > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        triangleCount > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        return false;

    std::vector<float> sourceVertices(floatCount);
    std::vector<unsigned int> sourceIndices(indexCount);
    if (!landscapeCopyMesh(sourceVertices.data(), sourceVertices.size(),
                           sourceIndices.data(), sourceIndices.size()))
        return false;

    std::vector<float> vertices(vertexCount * 3);
    float meshMin[3] = {std::numeric_limits<float>::max(),
                        std::numeric_limits<float>::max(),
                        std::numeric_limits<float>::max()};
    float meshMax[3] = {std::numeric_limits<float>::lowest(),
                        std::numeric_limits<float>::lowest(),
                        std::numeric_limits<float>::lowest()};
    for (std::size_t i = 0; i < vertexCount; ++i) {
        const float x = sourceVertices[i * 6];
        const float y = sourceVertices[i * 6 + 1];
        const float z = sourceVertices[i * 6 + 2];
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
        vertices[i * 3] = x;
        vertices[i * 3 + 1] = y;
        vertices[i * 3 + 2] = z;
        meshMin[0] = std::min(meshMin[0], x);
        meshMin[1] = std::min(meshMin[1], y);
        meshMin[2] = std::min(meshMin[2], z);
        meshMax[0] = std::max(meshMax[0], x);
        meshMax[1] = std::max(meshMax[1], y);
        meshMax[2] = std::max(meshMax[2], z);
    }

    std::vector<int> triangles(indexCount);
    for (std::size_t i = 0; i < indexCount; ++i) {
        if (sourceIndices[i] >= vertexCount) return false;
        triangles[i] = static_cast<int>(sourceIndices[i]);
    }

    rcContext context;
    rcConfig cfg{};
    cfg.cs = kCellSize;
    cfg.ch = kCellHeight;
    cfg.walkableSlopeAngle = 48.0f;
    cfg.walkableHeight = static_cast<int>(std::ceil(kAgentHeight / cfg.ch));
    cfg.walkableClimb = static_cast<int>(std::floor(kAgentClimb / cfg.ch));
    cfg.walkableRadius = static_cast<int>(std::ceil(kAgentRadius / cfg.cs));
    cfg.maxEdgeLen = 12;
    cfg.maxSimplificationError = 1.3f;
    cfg.minRegionArea = 8 * 8;
    cfg.mergeRegionArea = 20 * 20;
    cfg.maxVertsPerPoly = DT_VERTS_PER_POLYGON;
    cfg.detailSampleDist = 6.0f;
    cfg.detailSampleMaxError = 1.0f;
    cfg.borderSize = cfg.walkableRadius + 3;
    cfg.bmin[0] = meshMin[0] - cfg.borderSize * cfg.cs;
    cfg.bmin[1] = meshMin[1] - 2.0f;
    cfg.bmin[2] = meshMin[2] - cfg.borderSize * cfg.cs;
    cfg.bmax[0] = meshMax[0] + cfg.borderSize * cfg.cs;
    cfg.bmax[1] = meshMax[1] + 2.0f;
    cfg.bmax[2] = meshMax[2] + cfg.borderSize * cfg.cs;
    rcCalcGridSize(cfg.bmin, cfg.bmax, cfg.cs, &cfg.width, &cfg.height);

    std::unique_ptr<rcHeightfield, decltype(&rcFreeHeightField)> solid(
        rcAllocHeightfield(), &rcFreeHeightField);
    if (!solid || !rcCreateHeightfield(&context, *solid, cfg.width, cfg.height,
                                        cfg.bmin, cfg.bmax, cfg.cs, cfg.ch))
        return false;

    std::vector<unsigned char> triangleAreas(triangleCount, RC_NULL_AREA);
    rcMarkWalkableTriangles(&context, cfg.walkableSlopeAngle, vertices.data(),
                            static_cast<int>(vertexCount), triangles.data(),
                            static_cast<int>(triangleCount), triangleAreas.data());
    if (!rcRasterizeTriangles(&context, vertices.data(), static_cast<int>(vertexCount),
                              triangles.data(), triangleAreas.data(),
                              static_cast<int>(triangleCount), *solid, cfg.walkableClimb))
        return false;

    rcFilterLowHangingWalkableObstacles(&context, cfg.walkableClimb, *solid);
    rcFilterLedgeSpans(&context, cfg.walkableHeight, cfg.walkableClimb, *solid);
    rcFilterWalkableLowHeightSpans(&context, cfg.walkableHeight, *solid);

    std::unique_ptr<rcCompactHeightfield, decltype(&rcFreeCompactHeightfield)> compact(
        rcAllocCompactHeightfield(), &rcFreeCompactHeightfield);
    if (!compact || !rcBuildCompactHeightfield(&context, cfg.walkableHeight,
                                                cfg.walkableClimb, *solid, *compact))
        return false;
    if (!rcErodeWalkableArea(&context, cfg.walkableRadius, *compact) ||
        !rcBuildDistanceField(&context, *compact) ||
        !rcBuildRegions(&context, *compact, cfg.borderSize,
                        cfg.minRegionArea, cfg.mergeRegionArea))
        return false;

    std::unique_ptr<rcContourSet, decltype(&rcFreeContourSet)> contours(
        rcAllocContourSet(), &rcFreeContourSet);
    if (!contours || !rcBuildContours(&context, *compact, cfg.maxSimplificationError,
                                       cfg.maxEdgeLen, *contours, RC_CONTOUR_TESS_WALL_EDGES))
        return false;

    std::unique_ptr<rcPolyMesh, decltype(&rcFreePolyMesh)> polyMesh(
        rcAllocPolyMesh(), &rcFreePolyMesh);
    if (!polyMesh || !rcBuildPolyMesh(&context, *contours, cfg.maxVertsPerPoly, *polyMesh) ||
        polyMesh->npolys <= 0 || polyMesh->nverts <= 0)
        return false;
    for (int i = 0; i < polyMesh->npolys; ++i) polyMesh->flags[i] = kWalkableFlag;

    std::unique_ptr<rcPolyMeshDetail, decltype(&rcFreePolyMeshDetail)> detailMesh(
        rcAllocPolyMeshDetail(), &rcFreePolyMeshDetail);
    if (!detailMesh || !rcBuildPolyMeshDetail(&context, *polyMesh, *compact,
                                               cfg.detailSampleDist, cfg.detailSampleMaxError,
                                               *detailMesh))
        return false;

    dtNavMeshCreateParams params{};
    params.verts = polyMesh->verts;
    params.vertCount = polyMesh->nverts;
    params.polys = polyMesh->polys;
    params.polyAreas = polyMesh->areas;
    params.polyFlags = polyMesh->flags;
    params.polyCount = polyMesh->npolys;
    params.nvp = polyMesh->nvp;
    params.detailMeshes = detailMesh->meshes;
    params.detailVerts = detailMesh->verts;
    params.detailVertsCount = detailMesh->nverts;
    params.detailTris = detailMesh->tris;
    params.detailTriCount = detailMesh->ntris;
    params.walkableHeight = kAgentHeight;
    params.walkableRadius = kAgentRadius;
    params.walkableClimb = kAgentClimb;
    params.tileX = 0;
    params.tileY = 0;
    params.tileLayer = 0;
    params.bmin[0] = polyMesh->bmin[0];
    params.bmin[1] = polyMesh->bmin[1];
    params.bmin[2] = polyMesh->bmin[2];
    params.bmax[0] = polyMesh->bmax[0];
    params.bmax[1] = polyMesh->bmax[1];
    params.bmax[2] = polyMesh->bmax[2];
    params.cs = cfg.cs;
    params.ch = cfg.ch;
    params.buildBvTree = true;

    unsigned char* navData = nullptr;
    int navDataSize = 0;
    if (!dtCreateNavMeshData(&params, &navData, &navDataSize) || !navData || navDataSize <= 0) {
        if (navData) dtFree(navData);
        return false;
    }

    dtNavMesh* newNavMesh = dtAllocNavMesh();
    if (!newNavMesh) {
        dtFree(navData);
        return false;
    }
    const dtStatus initStatus = newNavMesh->init(navData, navDataSize, DT_TILE_FREE_DATA);
    if (dtStatusFailed(initStatus)) {
        dtFree(navData);
        dtFreeNavMesh(newNavMesh);
        return false;
    }

    dtNavMeshQuery* newQuery = dtAllocNavMeshQuery();
    if (!newQuery || dtStatusFailed(newQuery->init(newNavMesh, 4096))) {
        if (newQuery) dtFreeNavMeshQuery(newQuery);
        dtFreeNavMesh(newNavMesh);
        return false;
    }

    clearNavMeshLocked();
    gNavMesh = newNavMesh;
    gQuery = newQuery;
    return true;
}

void animalNavigationReset() {
    std::lock_guard<std::mutex> lock(gMutex);
    gRoutes.clear();
}

bool animalNavigationSteer(uint32_t animalId, float startX, float startZ,
                           float targetX, float targetZ,
                           float* outDirectionX, float* outDirectionZ) {
    if (!outDirectionX || !outDirectionZ || animalId == 0 ||
        !std::isfinite(startX) || !std::isfinite(startZ) ||
        !std::isfinite(targetX) || !std::isfinite(targetZ))
        return false;

    std::lock_guard<std::mutex> lock(gMutex);
    if (!gQuery) return false;
    AnimalRoute& route = gRoutes[animalId];
    ++route.tick;
    const float targetDx = targetX - route.targetX;
    const float targetDz = targetZ - route.targetZ;
    const bool targetMoved = !route.hasPath ||
        targetDx * targetDx + targetDz * targetDz > 2.25f;
    if (route.tick >= route.nextPlanTick && targetMoved) {
        route.hasPath = planRouteLocked(route, startX, startZ, targetX, targetZ);
        route.nextPlanTick = route.tick + 30;
        if (!route.hasPath) return false;
    }
    if (!route.hasPath || route.points.empty()) return false;

    while (route.nextPoint < route.points.size()) {
        const auto& point = route.points[route.nextPoint];
        const float dx = point[0] - startX;
        const float dz = point[2] - startZ;
        if (dx * dx + dz * dz > kWaypointRadius * kWaypointRadius) break;
        ++route.nextPoint;
    }
    if (route.nextPoint >= route.points.size()) {
        route.hasPath = false;
        return false;
    }

    const auto& waypoint = route.points[route.nextPoint];
    const float dx = waypoint[0] - startX;
    const float dz = waypoint[2] - startZ;
    const float length = std::sqrt(dx * dx + dz * dz);
    if (!std::isfinite(length) || length < 1.0e-4f) return false;
    *outDirectionX = dx / length;
    *outDirectionZ = dz / length;
    return true;
}
