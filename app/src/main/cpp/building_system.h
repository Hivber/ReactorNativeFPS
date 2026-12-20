#pragma once
#include <cstddef>
#include <cstdint>
namespace reactor::building {
enum class PieceType : std::uint8_t { Foundation=0, Wall=1 };
enum class MaterialTier : std::uint8_t { Thatch=0, Wood=1, Stone=2, Brick=3, Iron=4, Steel=5, TitaniumAlloy=6, DiamondComposite=7 };
enum class PlacementCode : std::uint8_t { Valid=0, InvalidTransform, OutsideWorld, TerrainUnavailable, TerrainTooUneven, TerrainTooSteep, ProtectedFacility, Collision, MissingSupport };
struct PieceSpec { float length,height,thickness,maxHeightVariance,maxSlopeDegrees; };
struct Transform { float x,z,yawRadians; };
struct Footprint { float x,z,halfLength,halfWidth,yawRadians; };
struct MonumentZone { float x,z,halfLength,halfWidth,yawRadians; };
struct TerrainResult { PlacementCode code; float minHeight,maxHeight,maxSlopeDegrees; std::size_t sampleCount; };
using HeightQuery=bool(*)(float,float,float*);
const PieceSpec& pieceSpec(PieceType type);
const char* materialTierName(MaterialTier tier);
bool isValidMaterialTier(MaterialTier tier);
Footprint makeFootprint(PieceType type,const Transform& transform);
bool footprintsOverlap(const Footprint& a,const Footprint& b,float clearance=0.0f);
bool footprintIntersectsZone(const Footprint& footprint,const MonumentZone& zone);
bool footprintInsideWorld(const Footprint& footprint,float worldMin=-98.0f,float worldMax=98.0f);
TerrainResult validateTerrain(PieceType type,const Transform& transform,HeightQuery heightQuery);
}
