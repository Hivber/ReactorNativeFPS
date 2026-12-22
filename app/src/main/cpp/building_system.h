#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace reactor::building {
enum class PieceType : std::uint8_t { Foundation=0, Wall=1 };
enum class MaterialTier : std::uint8_t { Thatch=0, Wood=1, Stone=2, Brick=3, Iron=4, Steel=5, TitaniumAlloy=6, DiamondComposite=7 };
enum class PlacementCode : std::uint8_t { Valid=0, InvalidTransform, OutsideWorld, TerrainUnavailable, TerrainTooUneven, TerrainTooSteep, ProtectedFacility, Collision, MissingSupport };
struct PieceSpec { float length,height,depth,maxHeightVariance,maxSlopeDegrees; };
struct Transform { float x,z,yawRadians; };
enum class FoundationEdge : std::uint8_t { PositiveZ=0, PositiveX=1, NegativeZ=2, NegativeX=3 };
struct WallSocket { float x,z,yawRadians,distance; FoundationEdge edge; };
struct FoundationSocket { float x,z,yawRadians; FoundationEdge edge; };
struct NetworkPiece { std::uint32_t id; PieceType type; Transform transform; float baseY; };
struct FoundationSocketState { std::uint32_t occupantIds[4]{}; };
bool rebuildFoundationSocketStates(const NetworkPiece* pieces,std::size_t count,std::vector<FoundationSocketState>* out);
std::vector<std::uint32_t> buildNetworkComponentIds(const NetworkPiece* pieces,std::size_t count,float tolerance=0.055f);
bool resolveFoundationSocket(const Transform& foundation,float targetX,float targetZ,int quarterTurns,FoundationSocket* out);
bool foundationsConnected(const Transform& a,float baseYA,const Transform& b,float baseYB,float tolerance=0.055f);
struct Footprint { float x,z,halfLength,halfWidth,yawRadians; };
struct MonumentZone { float x,z,halfLength,halfWidth,yawRadians; };
struct TerrainResult { PlacementCode code; float minHeight,maxHeight,maxSlopeDegrees; std::size_t sampleCount; };
using HeightQuery=bool(*)(float,float,float*);
const PieceSpec& pieceSpec(PieceType type);
const char* materialTierName(MaterialTier tier);
bool isValidMaterialTier(MaterialTier tier);
Footprint makeFootprint(PieceType type,const Transform& transform);
bool resolveWallSocket(const Transform& foundation,float targetX,float targetZ,int quarterTurns,WallSocket* out,float maxSnapDistance=2.45f);
bool rayIntersectFoundation(const Transform&,float,float,float,float,float,float,float,float,float*,float*,float*,float*);
bool wallSupportedByFoundation(const Transform& wall,float wallBaseY,const Transform& foundation,float foundationBaseY,float tolerance=0.055f);
bool wallSupportedByWall(const Transform& upper,float upperBaseY,const Transform& lower,float lowerBaseY,float tolerance=0.055f);
bool wallSegmentsConnectedAtSameLevel(const Transform& a,float baseYA,const Transform& b,float baseYB,float tolerance=0.08f);
bool piecesOverlap3D(PieceType aType,const Transform& a,float aBaseY,PieceType bType,const Transform& b,float bBaseY,float clearance=0.015f);
// Returns an edge-aligned yaw whose local +Z face points toward the builder.
float wallYawFacingBuilder(float edgeYaw,float wallX,float wallZ,float builderX,float builderZ);
bool wallSegmentsShareEndpoint(const Transform& a,const Transform& b,float tolerance=0.08f);
bool footprintsOverlap(const Footprint& a,const Footprint& b,float clearance=0.0f);
bool footprintIntersectsZone(const Footprint& footprint,const MonumentZone& zone);
bool footprintInsideWorld(const Footprint& footprint,float worldMin=-98.0f,float worldMax=98.0f);
TerrainResult validateTerrain(PieceType type,const Transform& transform,float placementBaseY,HeightQuery heightQuery);
}
