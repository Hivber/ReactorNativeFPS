#include "building_world.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace reactor::building_v2;

int main(){
    BuildingWorld world;
    // 4x4 foundations: adjacency is valid, but overlap is not.
    for(int z=0;z<4;z++)for(int x=0;x<4;x++){
        Piece p;p.id=static_cast<std::uint32_t>(1+z*4+x);p.kind=PieceKind::Foundation;
        p.transform={x*3.0f,0.0f,z*3.0f,0.0f};
        assert(world.place(p));
    }
    assert(world.pieces().size()==16);
    Piece overlap;overlap.id=99;overlap.kind=PieceKind::Foundation;overlap.transform={0,0,0,0};
    assert(world.place(overlap).reason==RejectReason::Collision);

    // Full-edge wall placement on the outer perimeter.
    Piece wall;wall.id=100;wall.kind=PieceKind::Wall;wall.transform={0,0.5f,-1.5f,0};
    assert(world.place(wall));
    assert(world.find(100)!=nullptr);
    assert(world.find(100)->supportCount==1);

    // Perpendicular perimeter walls may meet at a shared endpoint. This
    // is a legal structural corner joint, not a collision.
    Piece eastWall;eastWall.id=101;eastWall.kind=PieceKind::Wall;
    eastWall.transform={1.5f,0.5f,0.0f,1.57079632679f};
    assert(world.place(eastWall));
    assert(world.validate(&error));

    // Material upgrade, damage resistance and repair are stateful operations.
    assert(world.upgrade(100,Material::Stone,0));
    assert(std::fabs(world.find(100)->maxHealth-500.0f)<0.001f);
    assert(std::fabs(maximumHealth(Material::Titanium)-3000.0f)<0.001f);
    auto bullet=world.damage(100,DamageKind::Firearm,100.0f);
    assert(bullet.operation&&!bullet.destroyed&&bullet.applied<100.0f);
    assert(world.repair(100,25.0f,0));
    assert(world.find(100)->health>world.find(100)->maxHealth-100.0f);

    // A supporting foundation cannot be removed while dependants remain,
    // unless the caller explicitly requests cascading structural removal.
    assert(world.remove(1,false).reason==RejectReason::Unsupported);
    assert(world.remove(1,true));
    assert(world.find(100)==nullptr);

    // Save/load is versioned, validated and transactional.
    const auto bytes=world.serialize();
    BuildingWorld restored;
    std::string error;
    assert(restored.deserialize(bytes.data(),bytes.size(),&error));
    assert(restored.pieces().size()==world.pieces().size());
    assert(restored.validate(&error));
    const auto before=restored.pieces().size();
    const std::uint8_t corrupt[]={0,1,2,3};
    assert(!restored.deserialize(corrupt,sizeof(corrupt),&error));
    assert(restored.pieces().size()==before);

    // Destroying a support also removes dependent pieces deterministically.
    BuildingWorld collapse;
    Piece base;base.id=800;base.kind=PieceKind::Foundation;base.transform={0,0,0,0};
    assert(collapse.place(base));
    Piece dependent;dependent.id=801;dependent.kind=PieceKind::Wall;dependent.transform={0,0.5f,1.5f,0};
    assert(collapse.place(dependent));
    const auto destroyed=collapse.damage(800,DamageKind::Explosive,1000.0f);
    assert(destroyed.operation&&destroyed.destroyed);
    assert(collapse.find(800)==nullptr&&collapse.find(801)==nullptr);

    // A wall supported by two independent foundations must survive the
    // removal of either one; it collapses only after its final support is gone.
    BuildingWorld multiSupport;
    Piece left;left.id=900;left.kind=PieceKind::Foundation;left.transform={0,0,0,0};
    Piece right;right.id=901;right.kind=PieceKind::Foundation;right.transform={3,0,0,0};
    assert(multiSupport.place(left));
    assert(multiSupport.place(right));
    Piece sharedWall;sharedWall.id=902;sharedWall.kind=PieceKind::Wall;
    sharedWall.transform={1.5f,0.5f,0,0};
    assert(multiSupport.place(sharedWall));
    assert(multiSupport.find(902)->supportCount==2);
    assert(multiSupport.remove(900,false));
    assert(multiSupport.find(902)!=nullptr);
    assert(multiSupport.find(902)->supportCount==1);
    assert(multiSupport.remove(901,false).reason==RejectReason::Unsupported);
    assert(multiSupport.remove(901,true));
    assert(multiSupport.find(902)==nullptr);
    assert(multiSupport.validate(&error));

    // Stacked wall segments must be supported by the lower wall and
    // collapse from the top when that lower segment is removed.
    BuildingWorld stacked;
    Piece stackBase;stackBase.id=950;stackBase.kind=PieceKind::Foundation;
    stackBase.transform={0,0,0,0};assert(stacked.place(stackBase));
    Piece lower;lower.id=951;lower.kind=PieceKind::Wall;lower.transform={0,0.5f,1.5f,0};
    assert(stacked.place(lower));
    Piece upper;upper.id=952;upper.kind=PieceKind::Wall;upper.transform={0,3.5f,1.5f,0};
    assert(stacked.place(upper));
    assert(stacked.find(952)->supportCount==1&&stacked.find(952)->supports[0]==951);
    assert(stacked.remove(951,false).reason==RejectReason::Unsupported);
    assert(stacked.remove(951,true));
    assert(stacked.find(951)==nullptr&&stacked.find(952)==nullptr);
    assert(stacked.validate(&error));

    // Ownership gates upgrade and repair; an unrelated actor cannot mutate
    // a claimed structure, while its owner can.
    BuildingWorld ownership;
    Piece owned;owned.id=960;owned.kind=PieceKind::Foundation;
    owned.ownerId=77;owned.transform={0,0,0,0};assert(ownership.place(owned));
    assert(ownership.upgrade(960,Material::Stone,78).reason==RejectReason::Unsupported);
    assert(ownership.upgrade(960,Material::Stone,77));
    assert(ownership.damage(960,DamageKind::Melee,100).operation);
    assert(ownership.repair(960,25,78).reason==RejectReason::Unsupported);
    assert(ownership.repair(960,25,77));

    // Save a minimal world and verify stable transform/material data.
    BuildingWorld small;
    Piece foundation;foundation.id=700;foundation.kind=PieceKind::Foundation;
    foundation.material=Material::Wood;foundation.transform={12.0f,2.0f,-9.0f,0.5f};
    assert(small.place(foundation));
    const auto save=small.serialize();
    BuildingWorld loaded;
    assert(loaded.deserialize(save.data(),save.size(),&error));
    const Piece*copy=loaded.find(700);
    assert(copy&&copy->material==Material::Wood);
    assert(std::fabs(copy->transform.x-12.0f)<0.001f);
    assert(std::fabs(copy->transform.y-2.0f)<0.001f);
    assert(std::fabs(copy->transform.z+9.0f)<0.001f);
    assert(std::fabs(copy->transform.yaw-0.5f)<0.001f);

    std::cout<<"Replacement BuildingWorld regression tests passed.\\n";
}
