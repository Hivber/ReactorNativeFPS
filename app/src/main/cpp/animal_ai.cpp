#include "animal_ai.h"

#include <algorithm>

namespace reactor::ai {

AnimalAwareness evaluateAnimalAwareness(
    int species,
    bool provoked,
    int currentState,
    float playerDistance,
    float homeDistance) noexcept {
    AnimalAwareness result;

    const float territoryRadius = species == 3 ? 10.0f : (species == 2 ? 14.0f : 12.0f);
    result.returningToHome = homeDistance > territoryRadius;

    if (result.returningToHome) {
        return result;
    }

    const bool passive = species <= 1;
    if (passive) {
        const bool wasFleeing = currentState == 1;
        const float enterDistance = provoked ? 18.0f : 10.0f;
        const float exitDistance = provoked ? 21.0f : 12.0f;
        result.fleeing = playerDistance < (wasFleeing ? exitDistance : enterDistance);
    } else {
        const bool wasChasing = currentState == 2;
        const float enterDistance = species == 2 ? 8.0f : 6.0f;
        const float exitDistance = enterDistance + 2.0f;
        result.chasing = playerDistance < (wasChasing ? exitDistance : enterDistance);
    }

    return result;
}

}  // namespace reactor::ai
