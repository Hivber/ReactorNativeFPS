#include "physics_world.h"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Core/TempAllocator.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <mutex>
#include <shared_mutex>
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
    struct BuildingBody { std::uint32_t handle; BodyID body; };
    std::vector<BuildingBody> buildingBodies;
    std::uint32_t nextBuildingHandle = 1;
    Ref<CharacterVirtual> character;
    std::unique_ptr<TempAllocatorImpl> tempAllocator;
    bool initialized = false;
};
PhysicsState gPhysics;
// Exclusive access protects PhysicsSystem lifetime and bulk world mutations.
// CharacterVirtual::ExtendedUpdate and building-body insertion must not overlap:
// both operate on the same PhysicsSystem / broad phase, and Jolt's internal locks
// do not make the complete CharacterVirtual update transaction externally atomic.
// Keep their shared-world operations serialized while retaining the lifecycle lock.
std::shared_mutex gPhysicsMutex;
std::mutex gPhysicsStepMutex;
std::mutex gCharacterMutex;
std::mutex gBuildingBodiesMutex;
std::atomic<std::uint64_t> gPhysicsLockWaitTotalNanos{0}, gPhysicsLockWaitMaxNanos{0};
std::atomic<std::uint64_t> gPhysicsMoveTotalNanos{0}, gPhysicsMoveMaxNanos{0}, gPhysicsMoveSamples{0};
void updateAtomicMax(std::atomic<std::uint64_t>& target, std::uint64_t value) {
    std::uint64_t previous = target.load(std::memory_order_relaxed);
    while (previous < value && !target.compare_exchange_weak(previous, value,
            std::memory_order_relaxed, std::memory_order_relaxed)) {}
}
bool gJumpImpulseActive = false;
bool gJoltRegistered = false;
float gTerrainMinX = -98.0f, gTerrainMaxX = 98.0f;
float gTerrainMinZ = -98.0f, gTerrainMaxZ = 98.0f;
}

bool physicsWorldInit() {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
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

namespace {
void clearStaticLocked() {
    if (!gPhysics.initialized || !gPhysics.system) return;
    // CharacterVirtual is owned through JPH::Ref's intrusive reference count.
    // Clear the Ref to release our ownership and let Jolt destroy the object when
    // its final reference is released. Never delete the raw pointer directly.
    gPhysics.character = nullptr;
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    for (const BodyID& id : gPhysics.staticBodies) {
        if (bodies.IsAdded(id)) bodies.RemoveBody(id);
        bodies.DestroyBody(id);
    }
    gPhysics.staticBodies.clear();
    for (const auto& building : gPhysics.buildingBodies) {
        if (bodies.IsAdded(building.body)) bodies.RemoveBody(building.body);
        bodies.DestroyBody(building.body);
    }
    gPhysics.buildingBodies.clear();
}
} // namespace

void physicsWorldClearStatic() {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    clearStaticLocked();
}

void physicsWorldShutdown() {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    if (!gPhysics.initialized) return;
    clearStaticLocked();
    gPhysics.character = nullptr;
    gPhysics.tempAllocator.reset();
    gPhysics.system.reset();
    gPhysics.jobs.reset();
    gPhysics.initialized = false;
}

bool physicsWorldAddStaticBox(float cx, float cy, float cz,
                              float hx, float hy, float hz,
                              float yawRadians, float friction) {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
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

bool physicsWorldAddBuildingBox(float cx, float cy, float cz,
                                float hx, float hy, float hz,
                                float yawRadians, float friction,
                                std::uint32_t* outHandle) {
    std::shared_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    // Serialize broad-phase body insertion against CharacterVirtual::ExtendedUpdate.
    std::lock_guard<std::mutex> physicsStepLock(gPhysicsStepMutex);
    std::lock_guard<std::mutex> buildingBodiesLock(gBuildingBodiesMutex);
    if (!gPhysics.initialized || !gPhysics.system || !outHandle) return false;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cz) ||
        !std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz) ||
        !std::isfinite(yawRadians) || hx <= 0.0f || hy <= 0.0f || hz <= 0.0f)
        return false;
    RefConst<Shape> shape = new BoxShape(Vec3(hx, hy, hz));
    // Filament building vertices use x'=c*x-s*z, z'=s*x+c*z.
    // Jolt's right-handed +Y quaternion rotates in the opposite X/Z sign convention,
    // so negate yaw here or the visible wall and its rectangular collider diverge.
    BodyCreationSettings settings(shape, RVec3(cx, cy, cz),
        Quat::sRotation(Vec3::sAxisY(), -yawRadians),
        EMotionType::Static, Layers::NON_MOVING);
    settings.mFriction = std::max(0.0f, std::min(1.5f, friction));
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    BodyID body = bodies.CreateAndAddBody(settings, EActivation::DontActivate);
    if (body.IsInvalid()) return false;
    std::uint32_t handle = gPhysics.nextBuildingHandle++;
    if (handle == 0) handle = gPhysics.nextBuildingHandle++;
    gPhysics.buildingBodies.push_back({handle, body});
    *outHandle = handle;
    return true;
}

bool physicsWorldAddManagedStaticBox(float cx, float cy, float cz,
                                     float hx, float hy, float hz,
                                     float yawRadians, float friction,
                                     std::uint32_t* outHandle) {
    std::shared_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    std::lock_guard<std::mutex> physicsStepLock(gPhysicsStepMutex);
    std::lock_guard<std::mutex> managedBodiesLock(gBuildingBodiesMutex);
    if (!gPhysics.initialized || !gPhysics.system || !outHandle) return false;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cz) ||
        !std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz) ||
        !std::isfinite(yawRadians) || hx <= 0.0f || hy <= 0.0f || hz <= 0.0f)
        return false;
    RefConst<Shape> shape = new BoxShape(Vec3(hx, hy, hz));
    BodyCreationSettings settings(shape, RVec3(cx, cy, cz),
        Quat::sRotation(Vec3::sAxisY(), yawRadians),
        EMotionType::Static, Layers::NON_MOVING);
    settings.mFriction = std::max(0.0f, std::min(1.5f, friction));
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    BodyID body = bodies.CreateAndAddBody(settings, EActivation::DontActivate);
    if (body.IsInvalid()) return false;
    std::uint32_t handle = gPhysics.nextBuildingHandle++;
    if (handle == 0) handle = gPhysics.nextBuildingHandle++;
    gPhysics.buildingBodies.push_back({handle, body});
    *outHandle = handle;
    return true;
}

bool physicsWorldAddManagedStaticCylinder(float cx, float cy, float cz,
                                          float radius, float halfHeight, float friction,
                                          std::uint32_t* outHandle) {
    std::shared_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    std::lock_guard<std::mutex> physicsStepLock(gPhysicsStepMutex);
    std::lock_guard<std::mutex> managedBodiesLock(gBuildingBodiesMutex);
    if (!gPhysics.initialized || !gPhysics.system || !outHandle) return false;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cz) ||
        !std::isfinite(radius) || !std::isfinite(halfHeight) ||
        radius <= 0.0f || halfHeight <= 0.0f) return false;
    const float safeRadius = std::max(0.05f, radius);
    const float safeHalfHeight = std::max(0.10f, halfHeight);
    CylinderShapeSettings shapeSettings(safeHalfHeight, safeRadius,
                                         std::min(0.02f, safeRadius * 0.1f));
    ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    if (shapeResult.HasError()) return false;
    RefConst<Shape> shape = shapeResult.Get();
    BodyCreationSettings settings(shape, RVec3(cx, cy, cz),
        Quat::sIdentity(), EMotionType::Static, Layers::NON_MOVING);
    settings.mFriction = std::max(0.0f, std::min(1.5f, friction));
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    BodyID body = bodies.CreateAndAddBody(settings, EActivation::DontActivate);
    if (body.IsInvalid()) return false;
    std::uint32_t handle = gPhysics.nextBuildingHandle++;
    if (handle == 0) handle = gPhysics.nextBuildingHandle++;
    gPhysics.buildingBodies.push_back({handle, body});
    *outHandle = handle;
    return true;
}

bool physicsWorldRemoveManagedStatic(std::uint32_t handle) {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    if (!gPhysics.initialized || !gPhysics.system || handle == 0) return false;
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    for (auto it = gPhysics.buildingBodies.begin(); it != gPhysics.buildingBodies.end(); ++it) {
        if (it->handle != handle) continue;
        if (bodies.IsAdded(it->body)) bodies.RemoveBody(it->body);
        bodies.DestroyBody(it->body);
        gPhysics.buildingBodies.erase(it);
        return true;
    }
    return false;
}

bool physicsWorldRemoveBuilding(std::uint32_t handle) {
    return physicsWorldRemoveManagedStatic(handle);
}

bool physicsWorldAddStaticCylinder(float cx, float cy, float cz,
                                   float radius, float halfHeight, float friction) {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    if (!gPhysics.initialized || !gPhysics.system) return false;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cz) ||
        !std::isfinite(radius) || !std::isfinite(halfHeight) ||
        radius <= 0.0f || halfHeight <= 0.0f) return false;
    const float safeRadius = std::max(0.05f, radius);
    const float safeHalfHeight = std::max(0.10f, halfHeight);
    CylinderShapeSettings shapeSettings(safeHalfHeight, safeRadius,
                                         std::min(0.02f, safeRadius * 0.1f));
    ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    if (shapeResult.HasError()) return false;
    RefConst<Shape> shape = shapeResult.Get();
    BodyCreationSettings settings(shape, RVec3(cx, cy, cz),
        Quat::sIdentity(), EMotionType::Static, Layers::NON_MOVING);
    settings.mFriction = std::max(0.0f, std::min(1.5f, friction));
    BodyInterface& bodies = gPhysics.system->GetBodyInterface();
    BodyID id = bodies.CreateAndAddBody(settings, EActivation::DontActivate);
    if (id.IsInvalid()) return false;
    gPhysics.staticBodies.push_back(id);
    return true;
}

bool physicsWorldSetTerrain(const float* samples, unsigned int sampleCount,
                            float originX, float originZ, float spacing) {
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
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
    std::unique_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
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
    gPhysics.character->RefreshContacts(
        gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
        gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
        BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
    return true;
}

bool physicsWorldMoveCharacter(float velocityX, float velocityZ, bool jump,
                               float deltaTime, float jumpMultiplier,
                               float* outX, float* outFeetY,
                               float* outZ, bool* outGrounded) {
    const auto moveStart = std::chrono::steady_clock::now();
    std::shared_lock<std::shared_mutex> physicsLock(gPhysicsMutex);
    // Keep the full virtual-character query/update transaction exclusive with
    // asynchronous building-body insertion into the same Jolt world.
    std::lock_guard<std::mutex> physicsStepLock(gPhysicsStepMutex);
    std::lock_guard<std::mutex> characterLock(gCharacterMutex);
    const auto locksAcquired = std::chrono::steady_clock::now();
    if (!gPhysics.character || !gPhysics.system || !gPhysics.tempAllocator ||
        !outX || !outFeetY || !outZ || !outGrounded) return false;

    const float dt = std::max(1.0f / 120.0f, std::min(1.0f / 20.0f, deltaTime));
    const float safeJumpMultiplier = std::max(1.0f, std::min(2.5f, jumpMultiplier));
    const RVec3 startPosition = gPhysics.character->GetPosition();
    Vec3 currentVelocity = gPhysics.character->GetLinearVelocity();
    const bool grounded =
        gPhysics.character->GetGroundState() == CharacterBase::EGroundState::OnGround;

    // A jump is edge-triggered and remains active until Jolt reports a real landing.
    // Never use a height or elapsed-time threshold to reposition the character.
    if (grounded && currentVelocity.GetY() <= 0.15f) {
        gJumpImpulseActive = false;
    }

    float vertical = currentVelocity.GetY();
    if (jump && grounded && !gJumpImpulseActive) {
        vertical = 4.6f * safeJumpMultiplier;
        gJumpImpulseActive = true;
    } else if (grounded && vertical < 0.0f) {
        vertical = 0.0f;
    }

    // CharacterVirtual::ExtendedUpdate does NOT integrate gravity while airborne.
    // Jolt's gravity argument is used for support against moving platforms; the
    // application must integrate airborne velocity explicitly every fixed step.
    vertical -= 9.81f * dt;
    vertical = std::max(-18.0f, std::min(vertical, 4.6f * safeJumpMultiplier));

    // Ground locomotion uses acceleration and braking instead of snapping the
    // character to the joystick velocity. This keeps starts and direction changes
    // responsive while removing the old instant-stop / instant-reverse feel.
    float horizontalX = velocityX;
    float horizontalZ = velocityZ;
    const float dx = velocityX - currentVelocity.GetX();
    const float dz = velocityZ - currentVelocity.GetZ();
    const float difference = std::sqrt(dx * dx + dz * dz);
    if (gJumpImpulseActive) {
        // Preserve the existing air-control tuning and jump behavior.
        constexpr float airAcceleration = 18.0f;
        const float maxChange = airAcceleration * dt;
        if (difference > maxChange && difference > 1.0e-5f) {
            const float scale = maxChange / difference;
            horizontalX = currentVelocity.GetX() + dx * scale;
            horizontalZ = currentVelocity.GetZ() + dz * scale;
        }
    } else {
        // About 0.19 s to reach full ground speed; slightly stronger braking
        // gives touch controls a crisp release without an abrupt velocity snap.
        constexpr float groundAcceleration = 34.0f;
        constexpr float groundBraking = 38.0f;
        const bool hasInput = velocityX * velocityX + velocityZ * velocityZ > 1.0e-4f;
        const float maxChange = (hasInput ? groundAcceleration : groundBraking) * dt;
        if (difference > maxChange && difference > 1.0e-5f) {
            const float scale = maxChange / difference;
            horizontalX = currentVelocity.GetX() + dx * scale;
            horizontalZ = currentVelocity.GetZ() + dz * scale;
        }
    }

    // ExtendedUpdate resolves movement and contacts; vertical gravity was integrated above.
    gPhysics.character->SetLinearVelocity(Vec3(horizontalX, vertical, horizontalZ));
    CharacterVirtual::ExtendedUpdateSettings updateSettings;
    // Stick-to-floor is a walking aid, not a jump constraint.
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
    const float clampedX = std::max(gTerrainMinX, std::min(gTerrainMaxX, (float)position.GetX()));
    const float clampedZ = std::max(gTerrainMinZ, std::min(gTerrainMaxZ, (float)position.GetZ()));
    if (clampedX != (float)position.GetX() || clampedZ != (float)position.GetZ()) {
        gPhysics.character->SetPosition(RVec3(clampedX, position.GetY(), clampedZ));
        gPhysics.character->RefreshContacts(
            gPhysics.system->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
            gPhysics.system->GetDefaultLayerFilter(Layers::MOVING),
            BodyFilter(), ShapeFilter(), *gPhysics.tempAllocator);
        position = gPhysics.character->GetPosition();
    }

    *outX = clampedX;
    *outFeetY = (float)position.GetY();
    *outZ = clampedZ;
    *outGrounded =
        gPhysics.character->GetGroundState() == CharacterBase::EGroundState::OnGround;
    const auto moveEnd = std::chrono::steady_clock::now();
    const auto lockWait = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(locksAcquired - moveStart).count());
    const auto moveTotal = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(moveEnd - moveStart).count());
    gPhysicsLockWaitTotalNanos.fetch_add(lockWait, std::memory_order_relaxed);
    updateAtomicMax(gPhysicsLockWaitMaxNanos, lockWait);
    gPhysicsMoveTotalNanos.fetch_add(moveTotal, std::memory_order_relaxed);
    updateAtomicMax(gPhysicsMoveMaxNanos, moveTotal);
    gPhysicsMoveSamples.fetch_add(1, std::memory_order_relaxed);
    return true;
}

void physicsWorldConsumeTimingStats(std::uint64_t* averageLockWaitNanos,
                                    std::uint64_t* maxLockWaitNanos,
                                    std::uint64_t* averageMoveNanos,
                                    std::uint64_t* maxMoveNanos,
                                    std::uint64_t* samples) {
    const std::uint64_t count = gPhysicsMoveSamples.exchange(0, std::memory_order_acq_rel);
    const std::uint64_t lockTotal = gPhysicsLockWaitTotalNanos.exchange(0, std::memory_order_acq_rel);
    const std::uint64_t moveTotal = gPhysicsMoveTotalNanos.exchange(0, std::memory_order_acq_rel);
    if (averageLockWaitNanos) *averageLockWaitNanos = count ? lockTotal / count : 0;
    if (maxLockWaitNanos) *maxLockWaitNanos = gPhysicsLockWaitMaxNanos.exchange(0, std::memory_order_acq_rel);
    if (averageMoveNanos) *averageMoveNanos = count ? moveTotal / count : 0;
    if (maxMoveNanos) *maxMoveNanos = gPhysicsMoveMaxNanos.exchange(0, std::memory_order_acq_rel);
    if (samples) *samples = count;
}

bool physicsWorldReady() {
    std::shared_lock<std::shared_mutex> physicsLock(gPhysicsMutex); return gPhysics.initialized && gPhysics.system != nullptr; }
