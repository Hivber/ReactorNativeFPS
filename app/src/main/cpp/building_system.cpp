#include "building_system.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>
namespace reactor::building {
namespace {
constexpr float kPi=3.14159265358979323846f;
constexpr float kEpsilon=1.0e-4f;
constexpr PieceSpec kFoundationSpec{3.0f,0.50f,3.0f,0.40f,12.0f};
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
bool foundationsTouchAtCorner(const Transform&a,const Transform&b){
 constexpr float halfPi=1.57079632679489661923f;
 constexpr float halfExtent=1.5f;
 constexpr float contactEpsilon=0.002f;
 if(std::fabs(std::remainder(a.yawRadians-b.yawRadians,halfPi))>0.001f)return false;
 const float c=std::cos(a.yawRadians),s=std::sin(a.yawRadians);
 const float dx=b.x-a.x,dz=b.z-a.z;
 const float localX=dx*c+dz*s,localZ=-dx*s+dz*c;
 return std::fabs(std::fabs(localX)-2.0f*halfExtent)<=contactEpsilon
     &&std::fabs(std::fabs(localZ)-2.0f*halfExtent)<=contactEpsilon;
}
}
const PieceSpec& pieceSpec(PieceType type){return type==PieceType::Foundation?kFoundationSpec:kWallSpec;}
const char* materialTierName(MaterialTier tier){
 switch(tier){case MaterialTier::Thatch:return "茅草";case MaterialTier::Wood:return "木质";case MaterialTier::Stone:return "石头";case MaterialTier::Brick:return "砖";case MaterialTier::Iron:return "铁质";case MaterialTier::Steel:return "钢制";case MaterialTier::TitaniumAlloy:return "钛合金";case MaterialTier::DiamondComposite:return "金刚复合";}return "未知";
}
bool isValidMaterialTier(MaterialTier tier){return static_cast<std::uint8_t>(tier)<=static_cast<std::uint8_t>(MaterialTier::DiamondComposite);}
Footprint makeFootprint(PieceType type,const Transform&t){const PieceSpec&s=pieceSpec(type);return {t.x,t.z,s.length*.5f,s.depth*.5f,t.yawRadians};}
bool resolveFoundationSocket(const Transform& foundation,float targetX,float targetZ,int quarterTurns,FoundationSocket* out){
 if(!out||!std::isfinite(foundation.x)||!std::isfinite(foundation.z)||!std::isfinite(foundation.yawRadians)||!std::isfinite(targetX)||!std::isfinite(targetZ))return false;
 constexpr float three=3.0f,quarterPi=1.57079632679489661923f;
 const float c=std::cos(foundation.yawRadians),s=std::sin(foundation.yawRadians);
 const float dx=targetX-foundation.x,dz=targetZ-foundation.z;
 const float lx=dx*c+dz*s,lz=-dx*s+dz*c;
 // Select the edge explicitly indicated by the aim target. Rotation changes
 // the square foundation's yaw, not the edge selected by the aim direction.
 const int side=(std::fabs(lx)>std::fabs(lz))?(lx>=0?1:3):(lz>=0?0:2);
 float ox=0,oz=0;
 if(side==0)oz=three;else if(side==1)ox=three;else if(side==2)oz=-three;else ox=-three;
 out->x=foundation.x+ox*c-oz*s;out->z=foundation.z+ox*s+oz*c;
 out->yawRadians=foundation.yawRadians+static_cast<float>(quarterTurns)*quarterPi;
 out->edge=static_cast<FoundationEdge>(side);return true;
}
bool foundationsConnected(const Transform&a,float baseYA,const Transform&b,float baseYB,float tolerance){
 if(!std::isfinite(a.x)||!std::isfinite(a.z)||!std::isfinite(a.yawRadians)||!std::isfinite(baseYA)||!std::isfinite(b.x)||!std::isfinite(b.z)||!std::isfinite(b.yawRadians)||!std::isfinite(baseYB)||!std::isfinite(tolerance)||tolerance<=0)return false;
 constexpr float halfPi=1.57079632679489661923f;
 if(std::fabs(std::remainder(a.yawRadians-b.yawRadians,halfPi))>tolerance||std::fabs(baseYA-baseYB)>tolerance)return false;
 const float c=std::cos(a.yawRadians),s=std::sin(a.yawRadians),dx=b.x-a.x,dz=b.z-a.z;
 const float lx=dx*c+dz*s,lz=-dx*s+dz*c;
 return (std::fabs(std::fabs(lx)-3.0f)<=tolerance&&std::fabs(lz)<=tolerance)
     ||(std::fabs(std::fabs(lz)-3.0f)<=tolerance&&std::fabs(lx)<=tolerance);
}
std::vector<std::uint32_t> buildNetworkComponentIds(const NetworkPiece* pieces,std::size_t count,float tolerance){
 std::vector<std::uint32_t> result(count,0);
 if(!pieces||count==0||count>100000||!std::isfinite(tolerance)||tolerance<=0)return result;
 std::vector<std::size_t> parent(count);
 for(std::size_t i=0;i<count;i++)parent[i]=i;
 auto root=[&](std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
 auto join=[&](std::size_t a,std::size_t b){a=root(a);b=root(b);if(a!=b)parent[std::max(a,b)]=std::min(a,b);};
 // Building connections are local (one 3 m foundation edge or one wall
 // support). A 3 m uniform grid limits graph checks to nearby cells instead
 // of comparing every pair in a large base.
 constexpr float cellSize=3.0f;
 auto cellKey=[](int x,int z)->std::uint64_t{
  return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x))<<32)
       | static_cast<std::uint32_t>(z);
 };
 std::unordered_map<std::uint64_t,std::vector<std::size_t>> cells;
 cells.reserve(count*2);
 for(std::size_t i=0;i<count;i++){
  const auto&a=pieces[i];
  if(!a.id||!std::isfinite(a.transform.x)||!std::isfinite(a.transform.z)
     ||!std::isfinite(a.transform.yawRadians)||!std::isfinite(a.baseY))continue;
  const int cx=static_cast<int>(std::floor(a.transform.x/cellSize));
  const int cz=static_cast<int>(std::floor(a.transform.z/cellSize));
  for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++){
   const auto found=cells.find(cellKey(cx+dx,cz+dz));
   if(found==cells.end())continue;
   for(const std::size_t j:found->second){
    const auto&b=pieces[j];
    bool connected=false;
    if(a.type==PieceType::Foundation&&b.type==PieceType::Foundation)
     connected=foundationsConnected(a.transform,a.baseY,b.transform,b.baseY,tolerance);
    else if(a.type==PieceType::Wall&&b.type==PieceType::Foundation)
     connected=wallSupportedByFoundation(a.transform,a.baseY,b.transform,b.baseY,tolerance);
    else if(a.type==PieceType::Foundation&&b.type==PieceType::Wall)
     connected=wallSupportedByFoundation(b.transform,b.baseY,a.transform,a.baseY,tolerance);
    else if(a.type==PieceType::Wall&&b.type==PieceType::Wall)
     connected=wallSupportedByWall(a.transform,a.baseY,b.transform,b.baseY,tolerance)
         ||wallSupportedByWall(b.transform,b.baseY,a.transform,a.baseY,tolerance)
         ||wallSegmentsConnectedAtSameLevel(a.transform,a.baseY,b.transform,b.baseY,tolerance);
    if(connected)join(i,j);
   }
  }
  cells[cellKey(cx,cz)].push_back(i);
 }
 std::vector<std::uint32_t> representative(count,UINT32_MAX);
 for(std::size_t i=0;i<count;i++){
  if(!pieces[i].id)continue;
  const std::size_t r=root(i);
  representative[r]=std::min(representative[r],pieces[i].id);
 }
 for(std::size_t i=0;i<count;i++){
  if(pieces[i].id){const auto id=representative[root(i)];if(id!=UINT32_MAX)result[i]=id;}
 }
 return result;
}
bool resolveWallSocket(const Transform& foundation,float targetX,float targetZ,int quarterTurns,WallSocket* out,float maxSnapDistance){
 if(!out||!std::isfinite(foundation.x)||!std::isfinite(foundation.z)||!std::isfinite(foundation.yawRadians)
    ||!std::isfinite(targetX)||!std::isfinite(targetZ)||!std::isfinite(maxSnapDistance)||maxSnapDistance<=0)return false;
 constexpr float half=1.5f,quarterPi=1.57079632679489661923f;
 const float c=std::cos(foundation.yawRadians),s=std::sin(foundation.yawRadians);
 const float dx=targetX-foundation.x,dz=targetZ-foundation.z;
 const float localX=dx*c+dz*s,localZ=-dx*s+dz*c;
 int side=(std::fabs(localX)>std::fabs(localZ))?(localX>=0?1:3):(localZ>=0?0:2);
 side=(side+(quarterTurns%4)+4)%4;
 float sx=0,sz=0,wallYaw=foundation.yawRadians;
 // A wall occupies the complete foundation edge: its two endpoints must
 // coincide with that edge's two corners. Never slide it along the edge.
 if(side==0){sx=0.0f;sz=half;}
 else if(side==1){sx=half;sz=0.0f;wallYaw+=quarterPi;}
 else if(side==2){sx=0.0f;sz=-half;}
 else{sx=-half;sz=0.0f;wallYaw+=quarterPi;}
 const float wx=foundation.x+sx*c-sz*s,wz=foundation.z+sx*s+sz*c;
 const float ex=targetX-wx,ez=targetZ-wz,distance=std::sqrt(ex*ex+ez*ez);
 if(distance>maxSnapDistance)return false;
 out->x=wx;out->z=wz;out->yawRadians=wallYaw;out->distance=distance;out->edge=static_cast<FoundationEdge>(side);
 return true;
}
bool rayIntersectFoundation(const Transform& f,float baseY,float ox,float oy,float oz,float dx,float dy,float dz,float maxD,float* hx,float* hy,float* hz,float* hd){
 if(!hx||!hy||!hz||!hd||!std::isfinite(f.x)||!std::isfinite(f.z)||!std::isfinite(f.yawRadians)||!std::isfinite(baseY)||!std::isfinite(ox)||!std::isfinite(oy)||!std::isfinite(oz)||!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz)||!std::isfinite(maxD)||maxD<=0)return false;
 const float len=std::sqrt(dx*dx+dy*dy+dz*dz);if(len<1e-6f)return false;dx/=len;dy/=len;dz/=len;
 const float co=std::cos(f.yawRadians),si=std::sin(f.yawRadians),px=ox-f.x,pz=oz-f.z;
 const float o[3]={px*co+pz*si,oy,-px*si+pz*co},d[3]={dx*co+dz*si,dy,-dx*si+dz*co};
 const float mn[3]={-1.5f,baseY,-1.5f},mx[3]={1.5f,baseY+.50f,1.5f};float enter=0,leave=maxD;
 for(int i=0;i<3;i++){if(std::fabs(d[i])<1e-7f){if(o[i]<mn[i]||o[i]>mx[i])return false;continue;}float a=(mn[i]-o[i])/d[i],b=(mx[i]-o[i])/d[i];if(a>b)std::swap(a,b);enter=std::max(enter,a);leave=std::min(leave,b);if(enter>leave+1.0e-5f)return false;}
 if(leave<0||enter>maxD)return false;
 const float distance=enter>=0?enter:leave;
 if(distance<0||distance>maxD)return false;
 *hx=ox+dx*distance;*hy=oy+dy*distance;*hz=oz+dz*distance;*hd=distance;return true;
}
bool wallSupportedByFoundation(const Transform& wall,float wallBaseY,const Transform& foundation,float foundationBaseY,float tolerance){
 if(!std::isfinite(wall.x)||!std::isfinite(wall.z)||!std::isfinite(wall.yawRadians)
    ||!std::isfinite(wallBaseY)||!std::isfinite(foundation.x)||!std::isfinite(foundation.z)
    ||!std::isfinite(foundation.yawRadians)||!std::isfinite(foundationBaseY)
    ||!std::isfinite(tolerance)||tolerance<=0)return false;
 constexpr float half=1.5f,halfPi=1.57079632679489661923f,kPi=3.14159265358979323846f;
 const float c=std::cos(foundation.yawRadians),s=std::sin(foundation.yawRadians);
 const float dx=wall.x-foundation.x,dz=wall.z-foundation.z;
 const float lx=dx*c+dz*s,lz=-dx*s+dz*c;
 // A supported wall must be centered on an entire edge, not merely
 // somewhere along its perimeter. This enforces both corner endpoints.
 const bool onX=std::fabs(std::fabs(lx)-half)<=tolerance&&std::fabs(lz)<=tolerance;
 const bool onZ=std::fabs(std::fabs(lz)-half)<=tolerance&&std::fabs(lx)<=tolerance;
 const float expectedYaw=foundation.yawRadians+(onX?halfPi:0.0f);
 const bool aligned=std::fabs(std::remainder(wall.yawRadians-expectedYaw,kPi))<=tolerance;
 return (onX||onZ)&&aligned&&std::fabs(wallBaseY-(foundationBaseY+0.50f))<=tolerance;
}
float wallYawFacingBuilder(float edgeYaw,float wallX,float wallZ,float builderX,float builderZ){
 if(!std::isfinite(edgeYaw)||!std::isfinite(wallX)||!std::isfinite(wallZ)
    ||!std::isfinite(builderX)||!std::isfinite(builderZ))return edgeYaw;
 const float nx=-std::sin(edgeYaw),nz=std::cos(edgeYaw);
 const float towardX=builderX-wallX,towardZ=builderZ-wallZ;
 return edgeYaw+((towardX*nx+towardZ*nz)<0.0f?kPi:0.0f);
}
bool wallSegmentsShareEndpoint(const Transform&a,const Transform&b,float tolerance){
 if(!std::isfinite(a.x)||!std::isfinite(a.z)||!std::isfinite(a.yawRadians)
    ||!std::isfinite(b.x)||!std::isfinite(b.z)||!std::isfinite(b.yawRadians)
    ||!std::isfinite(tolerance)||tolerance<=0.0f)return false;
 for(int ea=-1;ea<=1;ea+=2)for(int eb=-1;eb<=1;eb+=2){
  const float ax=a.x+static_cast<float>(ea)*1.5f*std::cos(a.yawRadians);
  const float az=a.z+static_cast<float>(ea)*1.5f*std::sin(a.yawRadians);
  const float bx=b.x+static_cast<float>(eb)*1.5f*std::cos(b.yawRadians);
  const float bz=b.z+static_cast<float>(eb)*1.5f*std::sin(b.yawRadians);
  const float dx=ax-bx,dz=az-bz;
  if(dx*dx+dz*dz<=tolerance*tolerance)return true;
 }
 return false;
}
bool wallSegmentsConnectedAtSameLevel(const Transform&a,float baseYA,const Transform&b,float baseYB,float tolerance){
 if(!std::isfinite(baseYA)||!std::isfinite(baseYB)||!std::isfinite(tolerance)||tolerance<=0.0f)return false;
 return std::fabs(baseYA-baseYB)<=tolerance&&wallSegmentsShareEndpoint(a,b,tolerance);
}
bool footprintsOverlap(const Footprint&a,const Footprint&b,float clearance){
 if(!finiteFootprint(a)||!finiteFootprint(b)||!std::isfinite(clearance)||clearance<0)return false;
 const auto aa=axes(a.yawRadians),ba=axes(b.yawRadians);
 return overlapOnAxis(a,b,aa[0],clearance)&&overlapOnAxis(a,b,aa[1],clearance)&&overlapOnAxis(a,b,ba[0],clearance)&&overlapOnAxis(a,b,ba[1],clearance);
}
bool wallSupportedByWall(const Transform& upper,float upperBaseY,const Transform& lower,float lowerBaseY,float tolerance){
 if(!std::isfinite(upper.x)||!std::isfinite(upper.z)||!std::isfinite(upper.yawRadians)||!std::isfinite(upperBaseY)
    ||!std::isfinite(lower.x)||!std::isfinite(lower.z)||!std::isfinite(lower.yawRadians)||!std::isfinite(lowerBaseY)
    ||!std::isfinite(tolerance)||tolerance<=0.0f)return false;
 constexpr float kPi=3.14159265358979323846f,kWallHeight=3.0f;
 const float dx=upper.x-lower.x,dz=upper.z-lower.z;
 const bool sameCenter=dx*dx+dz*dz<=tolerance*tolerance;
 const bool aligned=std::fabs(std::remainder(upper.yawRadians-lower.yawRadians,kPi))<=tolerance;
 return sameCenter&&aligned&&std::fabs(upperBaseY-(lowerBaseY+kWallHeight))<=tolerance;
}
bool rebuildFoundationSocketStates(const NetworkPiece* pieces,std::size_t count,std::vector<FoundationSocketState>* out){
 if(!out||(!pieces&&count)||count>100000)return false;
 out->assign(count,FoundationSocketState{});
 auto occupy=[&](std::size_t index,int edge,std::uint32_t id){
  if(edge<0||edge>=4||!id)return false;
  auto& slot=(*out)[index].occupantIds[edge];
  if(slot&&slot!=id)return false;
  slot=id;return true;
 };
 // Socket contacts are confined to the same 3 m neighbourhood used by the
 // building grid. Index all valid pieces once, then inspect nearby cells only.
 constexpr float cellSize=3.0f;
 auto cellKey=[](int x,int z)->std::uint64_t{
  return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x))<<32)
       | static_cast<std::uint32_t>(z);
 };
 std::unordered_map<std::uint64_t,std::vector<std::size_t>> cells;
 cells.reserve(count*2);
 for(std::size_t j=0;j<count;j++){
  const auto& p=pieces[j];
  if(!p.id||!std::isfinite(p.transform.x)||!std::isfinite(p.transform.z))continue;
  const int cx=static_cast<int>(std::floor(p.transform.x/cellSize));
  const int cz=static_cast<int>(std::floor(p.transform.z/cellSize));
  cells[cellKey(cx,cz)].push_back(j);
 }
 for(std::size_t i=0;i<count;i++){
  const auto& f=pieces[i];if(f.type!=PieceType::Foundation)continue;
  if(!f.id||!std::isfinite(f.transform.x)||!std::isfinite(f.transform.z)||!std::isfinite(f.transform.yawRadians)||!std::isfinite(f.baseY))return false;
  const float c=std::cos(f.transform.yawRadians),s=std::sin(f.transform.yawRadians);
  const int cx=static_cast<int>(std::floor(f.transform.x/cellSize));
  const int cz=static_cast<int>(std::floor(f.transform.z/cellSize));
  for(int dz=-2;dz<=2;dz++)for(int dxCell=-2;dxCell<=2;dxCell++){
   const auto found=cells.find(cellKey(cx+dxCell,cz+dz));
   if(found==cells.end())continue;
   for(const std::size_t j:found->second){
    if(i==j)continue;
    const auto& o=pieces[j];const float dx=o.transform.x-f.transform.x,dz=o.transform.z-f.transform.z;
    const float lx=dx*c+dz*s,lz=-dx*s+dz*c;int edge=-1;
    if(o.type==PieceType::Foundation&&foundationsConnected(f.transform,f.baseY,o.transform,o.baseY)){
     if(std::fabs(lx-3.0f)<=0.055f&&std::fabs(lz)<=0.055f)edge=1;
     else if(std::fabs(lx+3.0f)<=0.055f&&std::fabs(lz)<=0.055f)edge=3;
     else if(std::fabs(lz-3.0f)<=0.055f&&std::fabs(lx)<=0.055f)edge=0;
     else if(std::fabs(lz+3.0f)<=0.055f&&std::fabs(lx)<=0.055f)edge=2;
    }else if(o.type==PieceType::Wall&&wallSupportedByFoundation(o.transform,o.baseY,f.transform,f.baseY)){
     if(std::fabs(lz-1.5f)<=0.08f&&std::fabs(lx)<=0.08f)edge=0;
     else if(std::fabs(lx-1.5f)<=0.08f&&std::fabs(lz)<=0.08f)edge=1;
     else if(std::fabs(lz+1.5f)<=0.08f&&std::fabs(lx)<=0.08f)edge=2;
     else if(std::fabs(lx+1.5f)<=0.08f&&std::fabs(lz)<=0.08f)edge=3;
    }
    if(edge>=0&&!occupy(i,edge,o.id))return false;
   }
  }
 }
 return true;
}

bool piecesOverlap3D(PieceType aType,const Transform&a,float aBaseY,PieceType bType,const Transform&b,float bBaseY,float clearance){
 if(!std::isfinite(aBaseY)||!std::isfinite(bBaseY)||!std::isfinite(clearance)||clearance<0.0f)return false;
 // A diagonal corner touch has zero area and must not be inflated into a collision.
 if(aType==PieceType::Foundation&&bType==PieceType::Foundation
    &&std::fabs(aBaseY-bBaseY)<=0.055f&&foundationsTouchAtCorner(a,b))return false;
 const float aHeight=pieceSpec(aType).height,bHeight=pieceSpec(bType).height;
 if(aBaseY+aHeight<=bBaseY+clearance||bBaseY+bHeight<=aBaseY+clearance)return false;
 return footprintsOverlap(makeFootprint(aType,a),makeFootprint(bType,b),clearance);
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
TerrainResult validateTerrain(PieceType type,const Transform&t,float placementBaseY,HeightQuery query){
 TerrainResult r{PlacementCode::InvalidTransform,std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),0,0};
 if(!std::isfinite(t.x)||!std::isfinite(t.z)||!std::isfinite(t.yawRadians)||!std::isfinite(placementBaseY))return r;
 const Footprint f=makeFootprint(type,t);
 if(!footprintInsideWorld(f)){r.code=PlacementCode::OutsideWorld;return r;}
 if(!query){r.code=PlacementCode::TerrainUnavailable;return r;}
 // Validate the full footprint against a bounded terrain envelope.
 const PieceSpec& spec=pieceSpec(type);
 const auto basis=axes(t.yawRadians);
 constexpr int kLongitudinalSamples=4,kLateralSamples=2;
 std::array<float,(kLongitudinalSamples+1)*(kLateralSamples+1)> heights{};
 for(int iz=0;iz<=kLateralSamples;++iz){
  const float across=-spec.depth*.5f+spec.depth*static_cast<float>(iz)/kLateralSamples;
  for(int ix=0;ix<=kLongitudinalSamples;++ix){
   const float along=-spec.length*.5f+spec.length*static_cast<float>(ix)/kLongitudinalSamples;
   const float x=t.x+basis[0].x*along+basis[1].x*across;
   const float z=t.z+basis[0].z*along+basis[1].z*across;
   float y=0.0f;
   if(!query(x,z,&y)||!std::isfinite(y)){r.code=PlacementCode::TerrainUnavailable;return r;}
   heights[static_cast<std::size_t>(iz*(kLongitudinalSamples+1)+ix)]=y;
   r.minHeight=std::min(r.minHeight,y);r.maxHeight=std::max(r.maxHeight,y);++r.sampleCount;
  }
 }
 // Estimate the steepest local terrain gradient from adjacent samples.
 // This is deliberately independent of total relief: a long gentle slope
 // and a short abrupt ledge must not be treated as the same terrain.
 const float stepLong=spec.length/static_cast<float>(kLongitudinalSamples);
 const float stepLateral=spec.depth/static_cast<float>(kLateralSamples);
 float maxGradient=0.0f;
 for(int iz=0;iz<=kLateralSamples;++iz)for(int ix=0;ix<=kLongitudinalSamples;++ix){
  const auto index=static_cast<std::size_t>(iz*(kLongitudinalSamples+1)+ix);
  if(ix<kLongitudinalSamples){
   const float delta=std::fabs(heights[index+1]-heights[index]);
   maxGradient=std::max(maxGradient,delta/stepLong);
  }
  if(iz<kLateralSamples){
   const float delta=std::fabs(heights[index+(kLongitudinalSamples+1)]-heights[index]);
   maxGradient=std::max(maxGradient,delta/stepLateral);
  }
 }
 r.maxSlopeDegrees=std::atan(maxGradient)*(180.0f/kPi);
 if(r.maxSlopeDegrees>spec.maxSlopeDegrees){r.code=PlacementCode::TerrainTooSteep;return r;}
 // Anchor the foundation datum at the highest sampled point. This avoids
 // burying the uphill edge while allowing a bounded clearance over downhill
 // terrain. Reject severe relief and rays that are far above/below the site.
 constexpr float kMaxFoundationRelief=0.75f;
 const float relief=r.maxHeight-r.minHeight;
 if(relief>kMaxFoundationRelief){r.code=PlacementCode::TerrainTooUneven;return r;}
 if(std::fabs(placementBaseY-r.maxHeight)>kMaxFoundationRelief){
  r.code=PlacementCode::MissingSupport;return r;
 }
 r.code=PlacementCode::Valid;
 return r;
}
}
