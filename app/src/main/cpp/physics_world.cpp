#include "physics_world.h"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Core/TempAllocator.h>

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
    Ref<CharacterVirtual> character;
    std::unique_ptr<TempAllocatorImpl> tempAllocator;
    bool initialized = false;
};
PhysicsState gPhysics;
bool gJumpImpulseActive = false;
float gJumpStartY = 0.0f;
float gJumpElapsed = 0.0f;
bool gJoltRegistered = false;
float gTerrainMinX = -98.0f, gTerrainMaxX = 98.0f;
float gTerrainMinZ = -98.0f, gTerrainMaxZ = 98.0f;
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
    const uint threadCount = std::min(2u, std::max(1u, hardwareThreads > 1 ? hardwareThreads - 1 : 1u));
    gPhysics.jobs = std::make_unique<JobSystemThreadPool>(
        cMaxPhysicsJobs, cMaxPhysicsBarriers, threadCount);
    gPhysics.tempAllocator = std::make_unique<TempAllocatorImpl>(2 * 1024 * 1024);
    gPhysics.initialized = true;
    return true;
}

void physicsWorldClearStatic() {
    if (!gPhysics.initialized || !gPhysics.system) return;
    gPhysics.character = nullptr;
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
    gPhysics.character = nullptr;
    gPhysics.tempAllocator.reset();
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

bool physicsWorldSetTerrain(const float* samples, unsigned int sampleCount,
                            float originX, float originZ, float spacing) {
    if (!gPhysics.initialized || !gPhysics.system || !samples ||
        sampleCount < 5 || sampleCount > 513 ||
        !std::isfinite(originX) || !std::isfinite(originZ) ||
        !std::isfinite(spacing) || spacing <= 0.0f)
        return false;
    const size_t sampleTotal = static_cast<size_t>(sampleCount) * sampleCount;
    for (size_t i = 0; i < sampleTotal; ++i) {
        if (!std::isfinite(samples[i])) return false;
    }
    constexpr float edgeMargin = 0.60f; // 0.55 m capsule radius + 0.025 m padding.
    gTerrainMinX = originX + edgeMargin;
    gTerrainMaxX = originX + (sampleCount - 1) * spacing - edgeMargin;
    gTerrainMinZ = originZ + edgeMargin;
    gTerrainMaxZ = originZ + (sampleCount - 1) * spacing - edgeMargin;
    HeightFieldShapeSettings shapeSettings(samples, Vec3(originX, 0.0f, originZ),
        Vec3(spacing, 1.0f, spacing), sampleCount);
    shapeSettings.mBlockSize = 2;
    shapeSettings.mBitsPerSample = 16;
    ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    if (shapeResult.HasError()) return false;
    RefConst<Shape> shape = shapeResult.Get();
    BodyCreationSettings bodySettings(shape, RVec3(0, 0, 0), Quat::sIdentity(),
        EMotionType::Static, Layers::NON_MOVING);
    bodySettings.mFriction = 0.9f;
    BodyID id = gPhysics.system->GetBodyInterface().CreateAndAddBody(
        bodySettings, EActivation::DontActivate);
    if (id.IsInvalid()) return false;
    gPhysics.staticBodies.push_back(id);
    return true;
}

bool physicsWorldCreateCharacter(float x, float feetY, float z) {
    if (!gPhysics.initialized || !gPhysics.system) return false;
    CharacterVirtualSettings settings;
    settings.mShape = new CapsuleShape(0.55f, 0.35f);
    settings.mShapeOffset = Vec3(0.0f, 0.90f, 0.0f);
    settings.mMaxSlopeAngle = DegreesToRadians(50.0f);
    settings.mEnhancedInternalEdgeRemoval = true;
    settings.mCharacterPadding = 0.025f;
    settings.mPredictiveContactDistance = 0.12f;
    settings.mPenetrationRecoverySpeed = 0.8f;
    settings.mMaxCollisionIterations = 6;
    settings.mMaxConstraintIterations = 15;
    settings.mMaxNumHits = 64;
    gPhysics.character = new CharacterVirtual(&settings, RVec3(x, feetY, z),
        Quat::sIdentity(), &*gPhysics.system);
    gJumpImpulseActive = false;
    gJumpStartY = feetY;
    gJumpElapsed = 0.0f;
    gPhysics.character->RefreshContacts(
        gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
        gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
        BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
    return true;
}

bool physicsWorldMoveCharacter(float velocityX, float velocityZ, bool jump,
                               float deltaTime, float* outX, float* outFeetY,
                               float* outZ, bool* outGrounded) {
    if (!gPhysics.character || !gPhysics.system || !gPhysics.tempAllocator ||
        !outX || !outFeetY || !outZ || !outGrounded) return false;
    const float dt = std::max(1.0f / 120.0f, std::min(1.0f / 20.0f, deltaTime));
    const RVec3 startPosition = gPhysics.character->GetPosition();
    float vertical = gPhysics.character->GetLinearVelocity().GetY();
    const bool grounded = gPhysics.character->GetGroundState() == CharacterBase::EGroundState::OnGround;
    // A jump is a single edge-triggered impulse. Keep it locked until a real landing.
    if (grounded && vertical <= 0.15f) {
        gJumpImpulseActive = false;
        gJumpElapsed = 0.0f;
        gJumpStartY = (float)startPosition.GetY();
    }
    if (jump && grounded && !gJumpImpulseActive) {
        vertical = 4.6f;
        gJumpImpulseActive = true;
        gJumpElapsed = 0.0f;
        gJumpStartY = (float)startPosition.GetY();
    } else if (grounded && vertical < 0.0f) {
        vertical = 0.0f;
    }
    if (gJumpImpulseActive) gJumpElapsed += dt;
    vertical = std::max(-18.0f, std::min(vertical, 4.6f));
    // CharacterVirtual::ExtendedUpdate integrates the supplied gravity vector.
    // Applying gravity here as well would accelerate falling twice and shorten jumps.
    gPhysics.character->SetLinearVelocity(Vec3(velocityX, vertical, velocityZ));
    CharacterVirtual::ExtendedUpdateSettings updateSettings;
    // Stick-to-floor is a walking aid, not a jump constraint. Disable it for the
    // entire airborne phase so the capsule cannot be snapped back onto the launch floor.
    updateSettings.mStickToFloorStepDown = gJumpImpulseActive
        ? Vec3::sZero() : Vec3(0.0f, -0.55f, 0.0f);
    updateSettings.mWalkStairsStepUp = Vec3(0.0f, 0.38f, 0.0f);
    updateSettings.mWalkStairsStepForwardTest = 0.16f;
    updateSettings.mWalkStairsMinStepForward = 0.025f;
    gPhysics.character->ExtendedUpdate(dt, Vec3(0.0f, -9.81f, 0.0f), updateSettings,
        gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
        gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
        BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
    RVec3 position = gPhysics.character->GetPosition();
    // Fail-safe against a lost floor contact / gravity integration regression: a normal
    // 4.6 m/s jump must never rise more than 1.65 m or remain airborne over 1.25 s.
    // Restore the launch height and refresh contacts instead of allowing an infinite ascent.
    if (gJumpImpulseActive &&
        ((float)position.GetY() - gJumpStartY > 1.65f || gJumpElapsed > 1.25f)) {
        gPhysics.character->SetPosition(RVec3(position.GetX(), gJumpStartY, position.GetZ()));
        gPhysics.character->SetLinearVelocity(Vec3::sZero());
        gPhysics.character->RefreshContacts(
            gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
            gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
            BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
        gJumpImpulseActive = false;
        gJumpElapsed = 0.0f;
        position = gPhysics.character->GetPosition();
    }
    const float clampedX = std::max(gTerrainMinX, std::min(gTerrainMaxX, (float)position.GetX()));
    const float clampedZ = std::max(gTerrainMinZ, std::min(gTerrainMaxZ, (float)position.GetZ()));
    if (clampedX != (float)position.GetX() || clampedZ != (float)position.GetZ()) {
        gPhysics.character->SetPosition(RVec3(clampedX, position.GetY(), clampedZ));
        gPhysics.character->RefreshContacts(
            gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
            gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
            BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
    }
    *outX = clampedX;
    *outFeetY = (float)position.GetY();
    *outZ = clampedZ;
    *outGrounded = gPhysics.character->GetGroundState() == CharacterBase::EGroundState::OnGround;
    return true;
}

bool physicsWorldReady() { return gPhysics.initialized && gPhysics.system != nullptr; }
