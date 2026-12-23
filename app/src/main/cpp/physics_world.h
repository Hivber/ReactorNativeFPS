#pragma once

#include <cstdint>

// Jolt-backed collision world shared by the native gameplay simulation.
bool physicsWorldInit();
void physicsWorldShutdown();
void physicsWorldClearStatic();
bool physicsWorldAddStaticBox(float centerX, float centerY, float centerZ,
                              float halfX, float halfY, float halfZ,
                              float yawRadians, float friction);
// Individually managed player-built structures; handles remain valid until removal/clear.
bool physicsWorldAddBuildingBox(float centerX, float centerY, float centerZ,
                                float halfX, float halfY, float halfZ,
                                float yawRadians, float friction,
                                std::uint32_t* outHandle);
bool physicsWorldRemoveBuilding(std::uint32_t handle);
bool physicsWorldAddManagedStaticBox(float centerX, float centerY, float centerZ,
                                     float halfX, float halfY, float halfZ,
                                     float yawRadians, float friction,
                                     std::uint32_t* outHandle);
bool physicsWorldAddManagedStaticCylinder(float centerX, float centerY, float centerZ,
                                          float radius, float halfHeight, float friction,
                                          std::uint32_t* outHandle);
bool physicsWorldRemoveManagedStatic(std::uint32_t handle);
bool physicsWorldAddStaticCylinder(float centerX, float centerY, float centerZ,
                                   float radius, float halfHeight, float friction);
bool physicsWorldSetTerrain(const float* samples, unsigned int sampleCount,
                            float originX, float originZ, float spacing);
bool physicsWorldCreateCharacter(float x, float feetY, float z);
bool physicsWorldMoveCharacter(float velocityX, float velocityZ, bool jump,
                               float deltaTime, float jumpMultiplier,
                               float* outX, float* outFeetY,
                               float* outZ, bool* outGrounded);
bool physicsWorldReady();
// Atomically consume rolling timing counters for the Jolt character update path.
void physicsWorldConsumeTimingStats(std::uint64_t* averageLockWaitNanos,
                                    std::uint64_t* maxLockWaitNanos,
                                    std::uint64_t* averageMoveNanos,
                                    std::uint64_t* maxMoveNanos,
                                    std::uint64_t* samples);
