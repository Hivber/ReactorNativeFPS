#pragma once

// Native static-world collision backend. Character control is migrated in a
// subsequent step after terrain collision data is exposed by the landscape.
bool physicsWorldInit();
void physicsWorldShutdown();
void physicsWorldClearStatic();
bool physicsWorldAddStaticBox(float centerX, float centerY, float centerZ,
                              float halfX, float halfY, float halfZ,
                              float yawRadians, float friction);
bool physicsWorldSetTerrain(const float* samples, unsigned int sampleCount,
                            float originX, float originZ, float spacing);
bool physicsWorldCreateCharacter(float x, float feetY, float z);
bool physicsWorldMoveCharacter(float velocityX, float velocityZ, bool jump,
                               float deltaTime, float* outX, float* outFeetY,
                               float* outZ, bool* outGrounded);
bool physicsWorldReady();
