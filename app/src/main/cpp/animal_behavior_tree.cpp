#include "animal_behavior_tree.h"

#include <behaviortree_cpp/bt_factory.h>

#include <string>
#include <utility>

namespace reactor::ai {

struct AnimalBehaviorTree::Impl {
    BT::BehaviorTreeFactory factory;
    BT::Blackboard::Ptr blackboard = BT::Blackboard::create();
    BT::Tree tree;
    bool ready = false;

    Impl() {
        factory.registerSimpleCondition(
            "FlagSet",
            [](BT::TreeNode& node) {
                const auto value = node.getInput<bool>("value");
                if (!value) return BT::NodeStatus::FAILURE;
                return value.value() ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
            },
            {BT::InputPort<bool>("value")});

        factory.registerSimpleAction(
            "SetMode",
            [](BT::TreeNode& node) {
                const auto value = node.getInput<int>("value");
                if (!value) return BT::NodeStatus::FAILURE;
                node.setOutput("result", value.value());
                return BT::NodeStatus::SUCCESS;
            },
            {BT::InputPort<int>("value"), BT::OutputPort<int>("result")});

        static const char* kTreeXml = R"(
            <root BTCPP_format="4">
              <BehaviorTree ID="AnimalAwareness">
                <ReactiveFallback>
                  <Sequence>
                    <FlagSet value="{returning}"/>
                    <SetMode value="3" result="{mode}"/>
                  </Sequence>
                  <Sequence>
                    <FlagSet value="{fleeing}"/>
                    <SetMode value="1" result="{mode}"/>
                  </Sequence>
                  <Sequence>
                    <FlagSet value="{chasing}"/>
                    <SetMode value="2" result="{mode}"/>
                  </Sequence>
                  <SetMode value="0" result="{mode}"/>
                </ReactiveFallback>
              </BehaviorTree>
            </root>)";
        try {
            tree = factory.createTreeFromText(kTreeXml, blackboard);
            ready = true;
        } catch (...) {
            ready = false;
        }
    }
};

AnimalBehaviorTree::AnimalBehaviorTree() : impl_(std::make_unique<Impl>()) {}
AnimalBehaviorTree::~AnimalBehaviorTree() = default;
AnimalBehaviorTree::AnimalBehaviorTree(AnimalBehaviorTree&&) noexcept = default;
AnimalBehaviorTree& AnimalBehaviorTree::operator=(AnimalBehaviorTree&&) noexcept = default;

AnimalAwareness AnimalBehaviorTree::evaluate(
    int species,
    bool provoked,
    int currentState,
    float playerDistance,
    float homeDistance) {
    const AnimalAwareness perception = evaluateAnimalAwareness(
        species, provoked, currentState, playerDistance, homeDistance);
    if (!impl_->ready) return perception;

    impl_->blackboard->set("returning", perception.returningToHome);
    impl_->blackboard->set("fleeing", perception.fleeing);
    impl_->blackboard->set("chasing", perception.chasing);
    impl_->blackboard->set("mode", 0);

    BT::NodeStatus status = BT::NodeStatus::FAILURE;
    int mode = 0;
    try {
        status = impl_->tree.tickOnce();
        mode = impl_->blackboard->get<int>("mode");
        impl_->tree.haltTree();
    } catch (...) {
        return perception;
    }

    if (status != BT::NodeStatus::SUCCESS) {
        return perception;
    }

    return AnimalAwareness{mode == 3, mode == 1, mode == 2};
}

}  // namespace reactor::ai
