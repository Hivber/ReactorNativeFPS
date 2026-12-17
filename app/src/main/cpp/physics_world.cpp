#include "physics_world.h"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <thread>
#include <vector>

namespace {
using namespace JPH;
namespace Layers { constexpr ObjectLayer NON_MOVING = 0; constexpr ObjectLayer MOVING = 1; }
namespace BroadLayers { constexpr BroadPhaseLayer NON_MOVING(0); constexpr BroadPhaseLayer MOVING(1); }

class GameBroadPhaseLayerInterface final : public BroadPhaseLayerInterface {
public:
    uint GetNumBroadPhaseLayers() const override { return 2; }
    BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer layer) const override {
        return layer == Layers::MOVING ? BroadLayers::MOVING : BroadLayers::NON_MOVING;
    }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(BroadPhaseLayer layer) const override {
        return layer == BroadLayers::MOVING ? "MOVING" : "NON_MOVING";
    }
#endif
};
class GameObjectVsBroadPhaseFilter final : public ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(ObjectLayer layer, BroadPhaseLayer broadLayer) const override {
        return layer == Layers::MOVING || broadLayer == BroadLayers::MOVING;
    }
};
class GameObjectLayerPairFilter final : public ObjectLayerPairFilter {
public:
    bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override {
        return a == Layers::MOVING || b == Layers::MOVING;
    }
};
struct PhysicsState {
    GameBroadPhaseLayerInterface broadPhase;
    GameObjectVsBroadPhaseFilter objectVsBroadPhase;
    GameObjectLayerPairFilter objectPairs;
    std::unique_ptr<PhysicsSystem> system;
    std::unique_ptr<JobSystemThreadPool> jobs;
    std::vector<BodyID> staticBodies;
    bool initialized = false;
};
PhysicsState gPhysics;
bool gJoltRegistered = false;
}

bool physicsWorldInit() {
    if (gPhysics.initialized) return true;
    if (!gJoltRegistered) {
        RegisterDefaultAllocator();
        if (Factory::sInstance == nullptr) Factory::sInstance = new Factory();
        RegisterTypes();
        gJoltRegistered = true;
    }
    gPhysics.system = std::make_unique<PhysicsSystem>();
    gPhysics.system->Init(8192, 0, 8192, 2048,
                          gPhysics.broadPhase,
                          gPhysics.objectVsBroadPhase,
                          gPhysics.objectPairs);
    const uint hardwareThreads = std::thread::hardware_concurrency();
    const uint threadCount = std::max(1u, hardwareThreads > 1 ? hardwareThreads - 1 : 1u);
    gPhysics.jobs = std::make_unique<JobSystemThreadPool>(
        cMaxPhysicsJobs, cMaxPhysicsBarriers, threadCount);
    gPhysics.initialized = true;
    return true;
}

void physicsWorldClearStatic() {
    if (!gPhysics.initialized || !gPhysics.system) return;
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    for (const BodyID& id : gPhysics.staticBodies) {
        if (bodies.IsAdded(id)) bodies.RemoveBody(id);
        bodies.DestroyBody(id);
    }
    gPhysics.staticBodies.clear();
}

void physicsWorldShutdown() {
    if (!gPhysics.initialized) return;
    physicsWorldClearStatic();
    gPhysics.system.reset();
    gPhysics.jobs.reset();
    gPhysics.initialized = false;
}

bool physicsWorldAddStaticBox(float cx, float cy, float cz,
                              float hx, float hy, float hz,
                              float yawRadians, float friction) {
    if (!gPhysics.initialized || !gPhysics.system) return false;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cz) ||
        !std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz) ||
        !std::isfinite(yawRadians)) return false;
    const Vec3 halfExtent(std::max(0.02f, hx), std::max(0.02f, hy),
                          std::max(0.02f, hz));
    RefConst<Shape> shape = new BoxShape(halfExtent);
    BodyCreationSettings settings(shape, RVec3(cx, cy, cz),
        Quat::sRotation(Vec3::sAxisY(), yawRadians),
        EMotionType::Static, Layers::NON_MOVING);
    settings.mFriction = std::max(0.0f, std::min(1.5f, friction));
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    BodyID id = bodies.CreateAndAddBody(settings, EActivation::DontActivate);
    if (id.IsInvalid()) return false;
    gPhysics.staticBodies.push_back(id);
    return true;
}
bool physicsWorldReady() { return gPhysics.initialized && gPhysics.system != nullptr; }
