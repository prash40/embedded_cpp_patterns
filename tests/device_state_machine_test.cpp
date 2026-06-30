#include "ecp/device_state_machine.hpp"
#include <gtest/gtest.h>

namespace {

using ecp::DeviceState;
using ecp::DeviceStateMachine;

TEST(DeviceStateMachine, StartsUnprovisioned) {
    DeviceStateMachine sm;
    EXPECT_EQ(sm.current(), DeviceState::Unprovisioned);
}

TEST(DeviceStateMachine, ValidTransitionSucceeds) {
    DeviceStateMachine sm;
    sm.transition_to(DeviceState::Provisioning);
    EXPECT_EQ(sm.current(), DeviceState::Provisioning);
}

TEST(DeviceStateMachine, InvalidTransitionThrowsAndStateUnchanged) {
    DeviceStateMachine sm;
    EXPECT_THROW(sm.transition_to(DeviceState::Connected), std::logic_error);
    EXPECT_EQ(sm.current(), DeviceState::Unprovisioned);
}

TEST(DeviceStateMachine, FullHappyPathLifecycle) {
    DeviceStateMachine sm;
    sm.transition_to(DeviceState::Provisioning);
    sm.transition_to(DeviceState::Connecting);
    sm.transition_to(DeviceState::Connected);
    EXPECT_EQ(sm.current(), DeviceState::Connected);
}

TEST(DeviceStateMachine, FaultFromAnyOperationalStateThenRecoveryViaProvisioning) {
    DeviceStateMachine sm;
    sm.transition_to(DeviceState::Provisioning);
    sm.transition_to(DeviceState::Connecting);
    sm.transition_to(DeviceState::Faulted);
    EXPECT_EQ(sm.current(), DeviceState::Faulted);

    // Faulted devices must re-provision; can't jump straight to Connecting.
    EXPECT_THROW(sm.transition_to(DeviceState::Connecting), std::logic_error);
    sm.transition_to(DeviceState::Provisioning);
    EXPECT_EQ(sm.current(), DeviceState::Provisioning);
}

TEST(DeviceStateMachine, CanTransitionToReflectsTableWithoutMutatingState) {
    DeviceStateMachine sm;
    EXPECT_TRUE(sm.can_transition_to(DeviceState::Provisioning));
    EXPECT_FALSE(sm.can_transition_to(DeviceState::Connected));
    EXPECT_EQ(sm.current(), DeviceState::Unprovisioned); // unchanged
}

TEST(DeviceStateMachine, TransitionCallbackFiresWithFromAndTo) {
    DeviceStateMachine sm;
    DeviceState seen_from = DeviceState::Faulted;
    DeviceState seen_to = DeviceState::Faulted;
    sm.set_transition_callback([&](DeviceState from, DeviceState to) {
        seen_from = from;
        seen_to = to;
    });

    sm.transition_to(DeviceState::Provisioning);

    EXPECT_EQ(seen_from, DeviceState::Unprovisioned);
    EXPECT_EQ(seen_to, DeviceState::Provisioning);
}

TEST(DeviceStateMachine, DisconnectedCanReconnectOrFault) {
    DeviceStateMachine sm;
    sm.transition_to(DeviceState::Provisioning);
    sm.transition_to(DeviceState::Connecting);
    sm.transition_to(DeviceState::Connected);
    sm.transition_to(DeviceState::Disconnected);

    EXPECT_TRUE(sm.can_transition_to(DeviceState::Connecting));
    EXPECT_TRUE(sm.can_transition_to(DeviceState::Faulted));
    EXPECT_FALSE(sm.can_transition_to(DeviceState::Connected));
}

} // namespace
