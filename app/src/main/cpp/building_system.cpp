#include "building_system.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
namespace reactor::building {
namespace {
constexpr float kPi=3.14159265358979323846f;
constexpr float kEpsilon=1.0e-4f;
constexpr PieceSpec kFoundationSpec{3.0f,0.25f,3.0f,0.24f,8.0f};
constexpr PieceSpec kWallSpec{3.0f,3.0f,0.30f,0.20f,12.0f};
struct Vec2{float x,z;};
std::array<Vec2,2> axes(float yaw){const float c=std::cos(yaw),s=std::sin(yaw);return {{{c,s},{-s,c}}};}
float dot(const Vec2&a,const Vec2&b){return a.x*b.x+a.z*b.z;}
bool finiteFootprint(const Footprint&f){return std::isfinite(f.x)&&std::isfinite(f.z)&&std::isfinite(f.halfLength)&&std::isfinite(f.halfWidth)&&std::isfinite(f.yawRadians)&&f.halfLength>0&&f.halfWidth>0;}
bool overlapOnAxis(const Footprint&a,const Footprint&b,const Vec2&axis,float clearance){
 const auto aa=axes(a.yawRadians),ba=axes(b.yawRadians);
 const float ra=a.halfLength*std::fabs(dot(aa[0],axis))+a.halfWidth*std::fabs(dot(aa[1],axis));
 const float rb=b.halfLength*std::fabs(dot(ba[0],axis))+b.halfWidth*std::fabs(dot(ba[1],axis));
 const Vec2 delta{b.x-a.x,b.z-a.z};return std::fabs(dot(delta,axis))<=ra+rb+clearance;
}
Footprint zoneFootprint(const MonumentZone&z){return {z.x,z.z,z.halfLength,z.halfWidth,z.yawRadians};}
}
const PieceSpec& pieceSpec(PieceType type){return type==PieceType::Foundation?kFoundationSpec:kWallSpec;}
const char* materialTierName(MaterialTier tier){
 switch(tier){case MaterialTier::Thatch:return "茅草";case MaterialTier::Wood:return "木质";case MaterialTier::Stone:return "石头";case MaterialTier::Brick:return "砖";case MaterialTier::Iron:return "铁质";case MaterialTier::Steel:return "钢制";case MaterialTier::TitaniumAlloy:return "钛合金";case MaterialTier::DiamondComposite:return "金刚复合";}return "未知";
}
bool isValidMaterialTier(MaterialTier tier){return static_cast<std::uint8_t>(tier)<=static_cast<std::uint8_t>(MaterialTier::DiamondComposite);}
Footprint makeFootprint(PieceType type,const Transform&t){const PieceSpec&s=pieceSpec(type);return {t.x,t.z,s.length*.5f,s.thickness*.5f,t.yawRadians};}
bool footprintsOverlap(const Footprint&a,const Footprint&b,float clearance){
 if(!finiteFootprint(a)||!finiteFootprint(b)||!std::isfinite(clearance)||clearance<0)return false;
 const auto aa=axes(a.yawRadians),ba=axes(b.yawRadians);
 return overlapOnAxis(a,b,aa[0],clearance)&&overlapOnAxis(a,b,aa[1],clearance)&&overlapOnAxis(a,b,ba[0],clearance)&&overlapOnAxis(a,b,ba[1],clearance);
}
bool footprintIntersectsZone(const Footprint&f,const MonumentZone&z){
 if(!finiteFootprint(f)||!std::isfinite(z.x)||!std::isfinite(z.z)||!std::isfinite(z.halfLength)||!std::isfinite(z.halfWidth)||!std::isfinite(z.yawRadians)||z.halfLength<=0||z.halfWidth<=0)return false;
 return footprintsOverlap(f,zoneFootprint(z));
}
bool footprintInsideWorld(const Footprint&f,float worldMin,float worldMax){
 if(!finiteFootprint(f)||!std::isfinite(worldMin)||!std::isfinite(worldMax)||worldMin>=worldMax)return false;
 const auto a=axes(f.yawRadians);const float ex=f.halfLength*std::fabs(a[0].x)+f.halfWidth*std::fabs(a[1].x);const float ez=f.halfLength*std::fabs(a[0].z)+f.halfWidth*std::fabs(a[1].z);
 return f.x-ex>=worldMin&&f.x+ex<=worldMax&&f.z-ez>=worldMin&&f.z+ez<=worldMax;
}
TerrainResult validateTerrain(PieceType type,const Transform&t,HeightQuery query){
 TerrainResult r{PlacementCode::InvalidTransform,std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),0,0};
 if(!std::isfinite(t.x)||!std::isfinite(t.z)||!std::isfinite(t.yawRadians))return r;
 const Footprint f=makeFootprint(type,t);if(!footprintInsideWorld(f)){r.code=PlacementCode::OutsideWorld;return r;}
 if(!query){r.code=PlacementCode::TerrainUnavailable;return r;}
 const PieceSpec&s=pieceSpec(type);const auto a=axes(t.yawRadians);constexpr int nx=4,nz=2;float h[nx+1][nz+1]{};
 for(int iz=0;iz<=nz;++iz){const float across=-s.thickness*.5f+s.thickness*static_cast<float>(iz)/nz;
  for(int ix=0;ix<=nx;++ix){const float along=-s.length*.5f+s.length*static_cast<float>(ix)/nx;
   const float x=t.x+a[0].x*along+a[1].x*across,z=t.z+a[0].z*along+a[1].z*across;float y=0;
   if(!query(x,z,&y)||!std::isfinite(y)){r.code=PlacementCode::TerrainUnavailable;return r;}
   h[ix][iz]=y;r.minHeight=std::min(r.minHeight,y);r.maxHeight=std::max(r.maxHeight,y);++r.sampleCount;
  }
 }
 if(r.maxHeight-r.minHeight>s.maxHeightVariance+kEpsilon){r.code=PlacementCode::TerrainTooUneven;return r;}
 float gradient=0;const float dx=s.length/nx,dz=s.thickness/nz;
 for(int iz=0;iz<=nz;++iz)for(int ix=0;ix<nx;++ix)gradient=std::max(gradient,std::fabs(h[ix+1][iz]-h[ix][iz])/dx);
 for(int ix=0;ix<=nx;++ix)for(int iz=0;iz<nz;++iz)gradient=std::max(gradient,std::fabs(h[ix][iz+1]-h[ix][iz])/dz);
 r.maxSlopeDegrees=std::atan(gradient)*(180.0f/kPi);
 r.code=r.maxSlopeDegrees>s.maxSlopeDegrees+kEpsilon?PlacementCode::TerrainTooSteep:PlacementCode::Valid;return r;
}
}
