#pragma once
//
// device_state_machine.hpp
//
// A small, explicit finite-state machine modeled on a device's
// provisioning/connectivity lifecycle in IoT hub firmware:
//
//   Unprovisioned -> Provisioning -> Connecting -> Connected
//        ^                                |  ^         |
//        |                                v  |         v
//        +------------------------------ Faulted <-- Disconnected
//
// Transitions are validated against an explicit table rather than
// scattered if/else checks: invalid transitions are rejected centrally
// and the valid-transition table doubles as living documentation of
// the protocol.

#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

namespace ecp {

enum class DeviceState {
    Unprovisioned,
    Provisioning,
    Connecting,
    Connected,
    Disconnected,
    Faulted
};

inline std::string to_string(DeviceState s) {
    switch (s) {
        case DeviceState::Unprovisioned: return "Unprovisioned";
        case DeviceState::Provisioning:  return "Provisioning";
        case DeviceState::Connecting:    return "Connecting";
        case DeviceState::Connected:     return "Connected";
        case DeviceState::Disconnected:  return "Disconnected";
        case DeviceState::Faulted:       return "Faulted";
    }
    return "Unknown";
}

class DeviceStateMachine {
public:
    using TransitionCallback = std::function<void(DeviceState from, DeviceState to)>;

    DeviceStateMachine() : current_(DeviceState::Unprovisioned) {
        build_transition_table();
    }

    DeviceState current() const noexcept { return current_; }

    // Throws std::logic_error if the transition isn't allowed from the
    // current state, rather than silently ignoring it -- a swallowed
    // illegal transition is exactly the kind of bug that surfaces as a
    // field issue weeks later.
    void transition_to(DeviceState target) {
        auto allowed_it = transitions_.find(current_);
        if (allowed_it == transitions_.end() ||
            allowed_it->second.find(target) == allowed_it->second.end()) {
            throw std::logic_error(
                "Illegal transition: " + to_string(current_) + " -> " + to_string(target));
        }
        DeviceState from = current_;
        current_ = target;
        if (on_transition_) {
            on_transition_(from, target);
        }
    }

    bool can_transition_to(DeviceState target) const noexcept {
        auto it = transitions_.find(current_);
        return it != transitions_.end() && it->second.count(target) > 0;
    }

    void set_transition_callback(TransitionCallback cb) {
        on_transition_ = std::move(cb);
    }

private:
    void build_transition_table() {
        transitions_[DeviceState::Unprovisioned] = {DeviceState::Provisioning};
        transitions_[DeviceState::Provisioning]  = {DeviceState::Connecting, DeviceState::Faulted};
        transitions_[DeviceState::Connecting]    = {DeviceState::Connected, DeviceState::Faulted,
                                                      DeviceState::Disconnected};
        transitions_[DeviceState::Connected]     = {DeviceState::Disconnected, DeviceState::Faulted};
        transitions_[DeviceState::Disconnected]  = {DeviceState::Connecting, DeviceState::Faulted};
        transitions_[DeviceState::Faulted]       = {DeviceState::Provisioning};
    }

    DeviceState current_;
    std::map<DeviceState, std::set<DeviceState>> transitions_;
    TransitionCallback on_transition_;
};

} // namespace ecp
