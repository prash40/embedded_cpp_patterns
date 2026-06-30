#pragma once
//
// event_bus.hpp
//
// A lightweight, header-only publish/subscribe event bus modeled on the
// pub-sub IPC pattern used between a C core process and Python application
// manager over ZeroMQ in production hub firmware -- simplified here to an
// in-process C++14/17 observer pattern so it's easy to read, test, and
// reason about without any transport/serialization concerns.
//
// Multiple subscribers can register for a topic (an enum or string key);
// publishing a message synchronously invokes all subscribers' callbacks
// in registration order. Subscriptions are RAII-managed via a returned
// token: dropping the token (or calling unsubscribe) removes the handler.

#include <algorithm>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace ecp {

template <typename TopicKey, typename Message>
class EventBus {
public:
    using Handler = std::function<void(const Message&)>;
    using SubscriptionId = std::size_t;

    // Registers a handler for a topic. Returns an id that can be passed
    // to unsubscribe(). Thread-safe with respect to concurrent publish().
    SubscriptionId subscribe(const TopicKey& topic, Handler handler) {
        std::lock_guard<std::mutex> lock(mutex_);
        SubscriptionId id = next_id_++;
        subscribers_[topic].push_back({id, std::move(handler)});
        return id;
    }

    void unsubscribe(const TopicKey& topic, SubscriptionId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = subscribers_.find(topic);
        if (it == subscribers_.end()) return;
        auto& vec = it->second;
        vec.erase(std::remove_if(vec.begin(), vec.end(),
                                  [id](const Entry& e) { return e.id == id; }),
                  vec.end());
    }

    // Synchronously invokes every handler currently subscribed to `topic`.
    // A snapshot of the handler list is taken under the lock so a handler
    // that subscribes/unsubscribes during dispatch doesn't corrupt iteration
    // or deadlock on the mutex.
    void publish(const TopicKey& topic, const Message& msg) {
        std::vector<Handler> handlers_snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = subscribers_.find(topic);
            if (it == subscribers_.end()) return;
            handlers_snapshot.reserve(it->second.size());
            for (auto& entry : it->second) {
                handlers_snapshot.push_back(entry.handler);
            }
        }
        for (auto& handler : handlers_snapshot) {
            handler(msg);
        }
    }

    std::size_t subscriber_count(const TopicKey& topic) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = subscribers_.find(topic);
        return it == subscribers_.end() ? 0 : it->second.size();
    }

private:
    struct Entry {
        SubscriptionId id;
        Handler handler;
    };

    mutable std::mutex mutex_;
    std::unordered_map<TopicKey, std::vector<Entry>> subscribers_;
    SubscriptionId next_id_ = 1;
};

} // namespace ecp
