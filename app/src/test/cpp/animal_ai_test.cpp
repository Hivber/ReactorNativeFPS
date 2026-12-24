#include "animal_ai.h"

#include <cassert>

int main() {
    using reactor::ai::evaluateAnimalAwareness;

    // Passive animal perception keeps the original enter/exit hysteresis.
    auto awareness = evaluateAnimalAwareness(0, false, 0, 9.5f, 0.0f);
    assert(awareness.fleeing && !awareness.chasing && !awareness.returningToHome);
    awareness = evaluateAnimalAwareness(0, false, 1, 11.5f, 0.0f);
    assert(awareness.fleeing);
    awareness = evaluateAnimalAwareness(0, false, 1, 12.1f, 0.0f);
    assert(!awareness.fleeing);

    // Provocation extends the passive-animal alert radius.
    awareness = evaluateAnimalAwareness(1, true, 0, 17.5f, 0.0f);
    assert(awareness.fleeing);
    awareness = evaluateAnimalAwareness(1, true, 1, 21.1f, 0.0f);
    assert(!awareness.fleeing);

    // Predators retain their chase hysteresis.
    awareness = evaluateAnimalAwareness(2, false, 0, 7.5f, 0.0f);
    assert(awareness.chasing);
    awareness = evaluateAnimalAwareness(2, false, 2, 9.5f, 0.0f);
    assert(awareness.chasing);
    awareness = evaluateAnimalAwareness(2, false, 2, 10.1f, 0.0f);
    assert(!awareness.chasing);

    // Leaving the species-specific territory overrides flee/chase.
    awareness = evaluateAnimalAwareness(3, true, 2, 1.0f, 10.1f);
    assert(awareness.returningToHome);
    assert(!awareness.fleeing && !awareness.chasing);

    return 0;
}
