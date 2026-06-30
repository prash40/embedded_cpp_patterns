#include "ecp/event_bus.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

enum class Topic { SensorData, ConnectionStatus };

TEST(EventBus, SingleSubscriberReceivesPublishedMessage) {
    ecp::EventBus<Topic, std::string> bus;
    std::string received;
    bus.subscribe(Topic::SensorData, [&](const std::string& msg) { received = msg; });

    bus.publish(Topic::SensorData, "temperature=42");

    EXPECT_EQ(received, "temperature=42");
}

TEST(EventBus, MultipleSubscribersAllReceiveMessage) {
    ecp::EventBus<Topic, std::string> bus;
    int call_count = 0;
    bus.subscribe(Topic::SensorData, [&](const std::string&) { call_count++; });
    bus.subscribe(Topic::SensorData, [&](const std::string&) { call_count++; });
    bus.subscribe(Topic::SensorData, [&](const std::string&) { call_count++; });

    bus.publish(Topic::SensorData, "ping");

    EXPECT_EQ(call_count, 3);
}

TEST(EventBus, SubscribersOnDifferentTopicsAreIsolated) {
    ecp::EventBus<Topic, std::string> bus;
    bool sensor_called = false;
    bool conn_called = false;
    bus.subscribe(Topic::SensorData, [&](const std::string&) { sensor_called = true; });
    bus.subscribe(Topic::ConnectionStatus, [&](const std::string&) { conn_called = true; });

    bus.publish(Topic::SensorData, "x");

    EXPECT_TRUE(sensor_called);
    EXPECT_FALSE(conn_called);
}

TEST(EventBus, UnsubscribeStopsFurtherDelivery) {
    ecp::EventBus<Topic, std::string> bus;
    int call_count = 0;
    auto id = bus.subscribe(Topic::SensorData, [&](const std::string&) { call_count++; });

    bus.publish(Topic::SensorData, "first");
    bus.unsubscribe(Topic::SensorData, id);
    bus.publish(Topic::SensorData, "second");

    EXPECT_EQ(call_count, 1);
}

TEST(EventBus, PublishWithNoSubscribersIsNoop) {
    ecp::EventBus<Topic, std::string> bus;
    EXPECT_NO_THROW(bus.publish(Topic::SensorData, "no one listening"));
}

TEST(EventBus, SubscriberCountReflectsActiveSubscriptions) {
    ecp::EventBus<Topic, std::string> bus;
    EXPECT_EQ(bus.subscriber_count(Topic::SensorData), 0u);
    auto id1 = bus.subscribe(Topic::SensorData, [](const std::string&) {});
    auto id2 = bus.subscribe(Topic::SensorData, [](const std::string&) {});
    EXPECT_EQ(bus.subscriber_count(Topic::SensorData), 2u);
    bus.unsubscribe(Topic::SensorData, id1);
    EXPECT_EQ(bus.subscriber_count(Topic::SensorData), 1u);
    bus.unsubscribe(Topic::SensorData, id2);
    EXPECT_EQ(bus.subscriber_count(Topic::SensorData), 0u);
}

TEST(EventBus, HandlerThatUnsubscribesDuringDispatchDoesNotCrash) {
    ecp::EventBus<Topic, std::string> bus;
    ecp::EventBus<Topic, std::string>::SubscriptionId self_id = 0;
    int call_count = 0;

    self_id = bus.subscribe(Topic::SensorData, [&](const std::string&) {
        call_count++;
        bus.unsubscribe(Topic::SensorData, self_id);
    });

    EXPECT_NO_THROW(bus.publish(Topic::SensorData, "x"));
    EXPECT_EQ(call_count, 1);
    EXPECT_EQ(bus.subscriber_count(Topic::SensorData), 0u);
}

} // namespace
