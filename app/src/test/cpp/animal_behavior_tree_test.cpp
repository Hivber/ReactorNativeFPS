#include "animal_behavior_tree.h"

#include <cassert>

int main() {
    reactor::ai::AnimalBehaviorTree tree;

    auto result = tree.evaluate(0, false, 0, 9.0f, 0.0f);
    assert(result.fleeing && !result.chasing && !result.returningToHome);

    // Repeated ticks must reset terminal BT nodes and evaluate the new input.
    result = tree.evaluate(0, false, 1, 13.0f, 0.0f);
    assert(!result.fleeing && !result.chasing && !result.returningToHome);

    result = tree.evaluate(2, false, 0, 5.0f, 0.0f);
    assert(result.chasing && !result.fleeing && !result.returningToHome);

    result = tree.evaluate(3, true, 2, 1.0f, 11.0f);
    assert(result.returningToHome && !result.fleeing && !result.chasing);

    result = tree.evaluate(1, true, 0, 17.0f, 0.0f);
    assert(result.fleeing && !result.chasing && !result.returningToHome);

    return 0;
}
