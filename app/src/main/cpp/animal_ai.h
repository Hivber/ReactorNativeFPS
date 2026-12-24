#pragma once

namespace reactor::ai {

// Animal states are kept compatible with the existing save/render representation:
// 0 = calm/returning, 1 = fleeing, 2 = chasing.
struct AnimalAwareness {
    bool returningToHome = false;
    bool fleeing = false;
    bool chasing = false;
};

// Pure decision layer: no JNI, rendering, physics, world globals, or allocation.
// This keeps perception/state hysteresis independently testable and replaceable
// by a BehaviorTree.CPP policy after the Android dependency build is verified.
AnimalAwareness evaluateAnimalAwareness(
    int species,
    bool provoked,
    int currentState,
    float playerDistance,
    float homeDistance) noexcept;

}  // namespace reactor::ai
