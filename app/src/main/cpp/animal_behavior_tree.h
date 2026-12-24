#pragma once

#include "animal_ai.h"

#include <memory>

namespace reactor::ai {

// One reusable high-level behavior tree for the small animal population.
// Call from the simulation thread; this class is not thread-safe.
class AnimalBehaviorTree final {
public:
    AnimalBehaviorTree();
    ~AnimalBehaviorTree();

    AnimalBehaviorTree(AnimalBehaviorTree&&) noexcept;
    AnimalBehaviorTree& operator=(AnimalBehaviorTree&&) noexcept;

    AnimalAwareness evaluate(
        int species,
        bool provoked,
        int currentState,
        float playerDistance,
        float homeDistance);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace reactor::ai
