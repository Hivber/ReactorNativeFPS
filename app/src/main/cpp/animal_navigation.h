#pragma once
#include <cstdint>

bool animalNavigationBuild();
void animalNavigationReset();
bool animalNavigationSteer(uint32_t animalId, float startX, float startZ,
                           float targetX, float targetZ,
                           float* outDirectionX, float* outDirectionZ);
