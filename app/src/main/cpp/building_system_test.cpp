#include "building_system.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
using namespace reactor::building;
namespace { enum class Mode{Flat,Slope,Step,SevereSlope}; Mode mode=Mode::Flat;
bool height(float x,float,float*out){if(!out)return false;if(mode==Mode::Flat)*out=0;else if(mode==Mode::Slope)*out=x*.20f;else if(mode==Mode::SevereSlope)*out=x*.40f;else *out=x>0?.5f:0;return true;} }
int main(){
 const PieceSpec&w=pieceSpec(PieceType::Wall);assert(std::fabs(w.length-3)<1e-5f&&std::fabs(w.height-3)<1e-5f&&std::fabs(w.depth-.30f)<1e-5f);
 Transform t{0,0,0};mode=Mode::Flat;auto flat=validateTerrain(PieceType::Wall,t,0.0f,height);assert(flat.code==PlacementCode::Valid&&flat.sampleCount==15);
 mode=Mode::Slope;auto slope=validateTerrain(PieceType::Wall,t,0.0f,height);assert(slope.code==PlacementCode::Valid&&slope.sampleCount==15&&slope.maxSlopeDegrees>11.0f&&slope.maxSlopeDegrees<12.0f);
 mode=Mode::Step;auto step=validateTerrain(PieceType::Wall,t,0.0f,height);assert(step.code==PlacementCode::TerrainTooSteep&&step.sampleCount==15&&step.maxSlopeDegrees>12.0f);
 auto steppedFoundation=validateTerrain(PieceType::Foundation,t,0.0f,height);
 assert(steppedFoundation.code==PlacementCode::TerrainTooSteep&&std::fabs(steppedFoundation.maxHeight-0.5f)<1e-5f);
 mode=Mode::Flat;
 auto floating=validateTerrain(PieceType::Foundation,t,1.0f,height);assert(floating.code==PlacementCode::MissingSupport);
 auto buried=validateTerrain(PieceType::Foundation,t,-1.0f,height);assert(buried.code==PlacementCode::MissingSupport);
 mode=Mode::SevereSlope;auto steep=validateTerrain(PieceType::Foundation,t,0.0f,height);assert(steep.code==PlacementCode::TerrainTooSteep&&steep.maxSlopeDegrees>12.0f);
 mode=Mode::Flat;auto highFloating=validateTerrain(PieceType::Foundation,t,0.8f,height);assert(highFloating.code==PlacementCode::MissingSupport);
 Footprint a{0,0,1.5f,.15f,0},touch{0,.30f,1.5f,.15f,0},gap{0,.36f,1.5f,.15f,0};
 // Regression: a 4x4 foundation grid must connect as one building network,
 // and every outside edge must accept a complete wall segment.
 std::vector<NetworkPiece> grid;
 for(int z=0;z<4;++z)for(int x=0;x<4;++x){
  const std::uint32_t id=static_cast<std::uint32_t>(1+z*4+x);
  grid.push_back({id,PieceType::Foundation,{x*3.0f,z*3.0f,0.0f},0.0f});
 }

 // Persistable four-edge socket occupancy: internal foundation edges point
 // to the neighboring foundation ID; perimeter edges point to wall IDs.
 std::vector<NetworkPiece> socketGrid=grid;
 std::uint32_t wallId=100;
 for(int z=0;z<4;++z)for(int x=0;x<4;++x){
  const float fx=x*3.0f,fz=z*3.0f;
  if(z==0)socketGrid.push_back({wallId++,PieceType::Wall,{fx,fz-1.5f,0.0f},0.50f});
  if(z==3)socketGrid.push_back({wallId++,PieceType::Wall,{fx,fz+1.5f,0.0f},0.50f});
  if(x==0)socketGrid.push_back({wallId++,PieceType::Wall,{fx-1.5f,fz,1.57079632679f},0.50f});
  if(x==3)socketGrid.push_back({wallId++,PieceType::Wall,{fx+1.5f,fz,1.57079632679f},0.50f});
 }
 std::vector<FoundationSocketState> socketStates;
 assert(rebuildFoundationSocketStates(socketGrid.data(),socketGrid.size(),&socketStates));
 assert(socketStates.size()==socketGrid.size());
 for(std::size_t i=0;i<16;i++)for(int edge=0;edge<4;edge++)assert(socketStates[i].occupantIds[edge]!=0);
 // A second wall cannot claim an already occupied edge.
 auto conflictingSockets=socketGrid;
 conflictingSockets.push_back({999,PieceType::Wall,{0.0f,-1.5f,0.0f},0.50f});
 assert(!rebuildFoundationSocketStates(conflictingSockets.data(),conflictingSockets.size(),&socketStates));
 auto gridComponents=buildNetworkComponentIds(grid.data(),grid.size());
 assert(gridComponents.size()==16);
 for(const auto id:gridComponents)assert(id==1);
 int perimeterWalls=0;
 for(int z=0;z<4;++z)for(int x=0;x<4;++x){
  const Transform foundation{x*3.0f,z*3.0f,0.0f};
  const float baseY=0.0f;
  if(z==0){assert(wallSupportedByFoundation({foundation.x,foundation.z-1.5f,0.0f},.50f,foundation,baseY));++perimeterWalls;}
  if(z==3){assert(wallSupportedByFoundation({foundation.x,foundation.z+1.5f,0.0f},.50f,foundation,baseY));++perimeterWalls;}
  if(x==0){assert(wallSupportedByFoundation({foundation.x-1.5f,foundation.z,1.5707963f},.50f,foundation,baseY));++perimeterWalls;}
  if(x==3){assert(wallSupportedByFoundation({foundation.x+1.5f,foundation.z,1.5707963f},.50f,foundation,baseY));++perimeterWalls;}
 }
 assert(perimeterWalls==16);
 // A 32x32 base remains one connected component without a quadratic all-pairs scan.
 std::vector<NetworkPiece> largeGrid;
 largeGrid.reserve(1024);
 for(int z=0;z<32;++z)for(int x=0;x<32;++x){
  const auto id=static_cast<std::uint32_t>(1+z*32+x);
  largeGrid.push_back({id,PieceType::Foundation,{x*3.0f,z*3.0f,0.0f},0.0f});
 }
 const auto largeComponents=buildNetworkComponentIds(largeGrid.data(),largeGrid.size());
 assert(largeComponents.size()==1024);
 for(const auto id:largeComponents)assert(id==1);
 // Exercise the raised practical capacity with a 100x100 foundation grid.
 std::vector<NetworkPiece> cityGrid;
 cityGrid.reserve(10000);
 for(int z=0;z<100;++z)for(int x=0;x<100;++x){
  const auto id=static_cast<std::uint32_t>(1+z*100+x);
  cityGrid.push_back({id,PieceType::Foundation,{x*3.0f,z*3.0f,0.0f},0.0f});
 }
 const auto cityComponents=buildNetworkComponentIds(cityGrid.data(),cityGrid.size());
 assert(cityComponents.size()==10000);
 for(const auto id:cityComponents)assert(id==1);
 // Wall preview face points toward the builder on all four edges; camera yaw is absent.
 const float pi=3.14159265358979323846f;
 assert(std::fabs(wallYawFacingBuilder(0,0,0,0,2)-0)<1e-5f);
 assert(std::fabs(wallYawFacingBuilder(0,0,0,0,-2)-pi)<1e-5f);
 assert(std::fabs(wallYawFacingBuilder(1.57079632679f,0,0,-2,0)-1.57079632679f)<1e-5f);
 assert(std::fabs(wallYawFacingBuilder(1.57079632679f,0,0,2,0)-(1.57079632679f+pi))<1e-5f);
 assert(wallSegmentsShareEndpoint({0,1.5f,0},{1.5f,0,1.57079632679f}));
 assert(!wallSegmentsShareEndpoint({0,1.5f,0},{3.5f,1.5f,0}));

 // Foundation sockets snap square foundations exactly edge-to-edge.
 FoundationSocket fs{};
 assert(resolveFoundationSocket({0,0,0},0,1.5f,0,&fs));
 assert(std::fabs(fs.x)<1e-5f&&std::fabs(fs.z-3.0f)<1e-5f);
 assert(resolveFoundationSocket({0,0,0},1.5f,0,0,&fs));
 assert(std::fabs(fs.x-3.0f)<1e-5f&&std::fabs(fs.z)<1e-5f);
 // Every approach side must select its own edge, not always the same edge.
 assert(resolveFoundationSocket({0,0,0},0,2.0f,0,&fs));
 assert(fs.edge==FoundationEdge::PositiveZ&&std::fabs(fs.x)<1e-5f&&std::fabs(fs.z-3.0f)<1e-5f);
 assert(resolveFoundationSocket({0,0,0},2.0f,0,0,&fs));
 assert(fs.edge==FoundationEdge::PositiveX&&std::fabs(fs.x-3.0f)<1e-5f&&std::fabs(fs.z)<1e-5f);
 assert(resolveFoundationSocket({0,0,0},0,-2.0f,0,&fs));
 assert(fs.edge==FoundationEdge::NegativeZ&&std::fabs(fs.x)<1e-5f&&std::fabs(fs.z+3.0f)<1e-5f);
 assert(resolveFoundationSocket({0,0,0},-2.0f,0,0,&fs));
 assert(fs.edge==FoundationEdge::NegativeX&&std::fabs(fs.x+3.0f)<1e-5f&&std::fabs(fs.z)<1e-5f);
 // Rotating a square foundation must not move the selected socket to another edge.
 assert(resolveFoundationSocket({0,0,0},0,2.0f,1,&fs));
 assert(fs.edge==FoundationEdge::PositiveZ&&std::fabs(fs.x)<1e-5f&&std::fabs(fs.z-3.0f)<1e-5f);
 assert(std::fabs(fs.yawRadians-1.5707963f)<1e-5f);
 // Regression: after the second foundation, all three remaining edges
 // must permit expansion, including diagonal corner-only contact with base 1.
 assert(!piecesOverlap3D(PieceType::Foundation,{0,0,0},0,PieceType::Foundation,{3,3,0},0,0.015f));
 assert(!piecesOverlap3D(PieceType::Foundation,{0,0,0},0,PieceType::Foundation,{-3,3,0},0,0.015f));
 assert(!piecesOverlap3D(PieceType::Foundation,{0,0,0},0,PieceType::Foundation,{0,6,0},0,0.015f));
 assert(piecesOverlap3D(PieceType::Foundation,{0,0,0},0,PieceType::Foundation,{0,0,0},0,0.015f));
 assert(piecesOverlap3D(PieceType::Foundation,{0,0,0},0,PieceType::Foundation,{2.99f,2.99f,0},0,0.015f));
 NetworkPiece twoBases[]={{1,PieceType::Foundation,{0,0,0},0},{2,PieceType::Foundation,{0,3,0},0}};
 std::vector<FoundationSocketState> twoBaseSockets;
 assert(rebuildFoundationSocketStates(twoBases,2,&twoBaseSockets));
 assert(twoBaseSockets[0].occupantIds[0]==2);
 assert(twoBaseSockets[0].occupantIds[1]==0&&twoBaseSockets[0].occupantIds[2]==0&&twoBaseSockets[0].occupantIds[3]==0);
 assert(twoBaseSockets[1].occupantIds[2]==1);
 assert(twoBaseSockets[1].occupantIds[0]==0&&twoBaseSockets[1].occupantIds[1]==0&&twoBaseSockets[1].occupantIds[3]==0);
 assert(foundationsConnected(twoBases[1].transform,0,{3,3,0},0));
 assert(foundationsConnected(twoBases[1].transform,0,{-3,3,0},0));
 assert(foundationsConnected(twoBases[1].transform,0,{0,6,0},0));
 // All four adjacent directions are valid foundation connections.
 assert(foundationsConnected({0,0,0},0,{0,3,0},0));
 assert(foundationsConnected({0,0,0},0,{0,-3,0},0));
 assert(foundationsConnected({0,0,0},0,{3,0,1.5707963f},0));
 assert(foundationsConnected({0,0,0},0,{-3,0,1.5707963f},0));
 assert(foundationsConnected({0,0,0},0,{3,0,1.5707963f},0));
 assert(!foundationsConnected({0,0,0},0,{3,0.3f,0},0));
 assert(!foundationsConnected({0,0,0},0,{3,0,0},0.2f));
 // Network components follow actual foundation edges and wall support.
 NetworkPiece network[]={
  {1,PieceType::Foundation,{0,0,0},0},
  {2,PieceType::Foundation,{0,3,0},0},
  {3,PieceType::Wall,{0,1.5f,0},0.50f},
  {4,PieceType::Foundation,{3,3,1.5707963f},0},
  {5,PieceType::Foundation,{0,6.2f,0},0},
  {6,PieceType::Wall,{0,1.5f,0},3.50f}
 };
 auto components=buildNetworkComponentIds(network,6);
 assert(components.size()==6);
 assert(components[0]==1&&components[1]==1&&components[2]==1&&components[3]==1);
 assert(components[4]==5&&components[5]==1);
 NetworkPiece invalid[]={{0,PieceType::Foundation,{0,0,0},0}};
 assert(buildNetworkComponentIds(invalid,1)[0]==0);
 // Four perimeter sockets must be exactly on the foundation boundary and oriented along the edge.
 WallSocket socket{};
 assert(resolveWallSocket({0,0,0},0,1.5f,0,&socket));
 assert(std::fabs(socket.x)<1e-5f&&std::fabs(socket.z-1.5f)<1e-5f&&std::fabs(socket.yawRadians)<1e-5f);
 // Aiming near either end still selects the same full-edge wall socket.
 assert(resolveWallSocket({0,0,0},1.20f,1.35f,0,&socket));
 assert(std::fabs(socket.x)<1e-5f&&std::fabs(socket.z-1.5f)<1e-5f);
 assert(resolveWallSocket({0,0,0},-1.20f,1.35f,0,&socket));
 assert(std::fabs(socket.x)<1e-5f&&std::fabs(socket.z-1.5f)<1e-5f);
 assert(socket.edge==FoundationEdge::PositiveZ);
 assert(resolveWallSocket({0,0,0},1.5f,0,0,&socket));
 assert(std::fabs(socket.x-1.5f)<1e-5f&&std::fabs(socket.z)<1e-5f&&std::fabs(socket.yawRadians-1.5707963f)<1e-5f);
 assert(socket.edge==FoundationEdge::PositiveX);
 assert(resolveWallSocket({0,0,0},0,-1.5f,0,&socket));
 assert(std::fabs(socket.z+1.5f)<1e-5f&&socket.edge==FoundationEdge::NegativeZ);
 assert(resolveWallSocket({0,0,0},-1.5f,0,0,&socket));
 assert(std::fabs(socket.x+1.5f)<1e-5f&&socket.edge==FoundationEdge::NegativeX);
 assert(resolveWallSocket({0,0,0},0,1.5f,1,&socket));
 assert(socket.edge==FoundationEdge::PositiveX);
 assert(!resolveWallSocket({0,0,0},0,5.0f,0,&socket));
 // Aim rays intersect foundation OBBs, including rotated foundations.
 float hx=0,hy=0,hz=0,hd=0;
 assert(rayIntersectFoundation({0,0,0},0,0,2,0,0,-1,0,8,&hx,&hy,&hz,&hd));
 assert(std::fabs(hy-.50f)<1e-4f&&std::fabs(hz)<1e-4f);
 assert(!rayIntersectFoundation({0,0,0},0,4,2,2,0,-.5f,-1,8,&hx,&hy,&hz,&hd));
 const float halfPi=1.57079632679f;
 assert(rayIntersectFoundation({4,-2,halfPi},1,4,3,-2,0,-1,0,8,&hx,&hy,&hz,&hd));
 assert(std::fabs(hx-4)<1e-4f&&std::fabs(hz+2)<1e-4f&&std::fabs(hy-1.50f)<1e-4f);
 assert(wallSupportedByFoundation({0,1.5f,0},0.50f,{0,0,0},0));
 assert(!wallSupportedByFoundation({0.8f,1.5f,0},0.50f,{0,0,0},0));
 // A second wall tier must sit directly on the lower wall, with a 3 m rise.
 assert(wallSupportedByWall({0,1.5f,0},3.50f,{0,1.5f,0},0.50f));
 assert(!wallSupportedByWall({0,1.5f,0},3.35f,{0,1.5f,0},0.50f));
 assert(!wallSupportedByWall({0.2f,1.5f,0},3.50f,{0,1.5f,0},0.50f));
 assert(wallSegmentsConnectedAtSameLevel({0,0,0},3.50f,{3,0,0},3.50f));
 assert(!wallSegmentsConnectedAtSameLevel({0,0,0},3.50f,{3,0,0},3.25f));
 NetworkPiece sameTierWalls[]={{20,PieceType::Wall,{0,0,0},3.50f},{21,PieceType::Wall,{3,0,0},3.50f}};
 const auto sameTierComponents=buildNetworkComponentIds(sameTierWalls,2);
 assert(sameTierComponents[0]==20&&sameTierComponents[1]==20);
 assert(!piecesOverlap3D(PieceType::Wall,{0,1.5f,0},3.50f,PieceType::Wall,{0,1.5f,0},0.50f));
 assert(piecesOverlap3D(PieceType::Wall,{0,1.5f,0},3.45f,PieceType::Wall,{0,1.5f,0},0.50f));
 assert(!wallSupportedByFoundation({0,1.5f,0.4f},0.50f,{0,0,0},0));
 assert(wallSupportedByFoundation({1.5f,0,1.5707963f},0.50f,{0,0,0},0));
 assert(!wallSupportedByFoundation({0,1.66f,0},0.50f,{0,0,0},0));
 assert(!wallSupportedByFoundation({0,1.5f,0},0.75f,{0,0,0},0));
 assert(footprintsOverlap(a,touch));assert(!footprintsOverlap(a,gap));
 MonumentZone facility{2,0,2,2,0},distant{20,20,2,2,0};assert(footprintIntersectsZone(a,facility));assert(!footprintIntersectsZone(a,distant));
 assert(!footprintInsideWorld(Footprint{97,0,1.5f,.15f,0}));
 assert(isValidMaterialTier(MaterialTier::Thatch)&&isValidMaterialTier(MaterialTier::DiamondComposite));assert(!isValidMaterialTier(static_cast<MaterialTier>(8)));
 assert(std::string(materialTierName(MaterialTier::Brick))=="砖");
 std::cout<<"Building footprint, terrain sampling, facility protection and tier tests passed.\n";
}
