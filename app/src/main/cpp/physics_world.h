#pragma once

// Native static-world collision backend. Character control is migrated in a
// subsequent step after terrain collision data is exposed by the landscape.
bool physicsWorldInit();
void physicsWorldShutdown();
void physicsWorldClearStatic();
bool physicsWorldAddStaticBox(float centerX, float centerY, float centerZ,
                              float halfX, float halfY, float halfZ,
                              float yawRadians, float friction);
bool physicsWorldReady();
