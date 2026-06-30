#include "ecp/raii_gpio.hpp"
#include <gtest/gtest.h>

namespace {

// Fake backend lets us unit test RAII semantics and error handling
// without any real hardware/sysfs access.
class FakeGpioBackend : public ecp::GpioBackend {
public:
    int open(int pin, ecp::GpioDirection dir) override {
        if (fail_open) {
            throw std::runtime_error("simulated open failure");
        }
        open_count++;
        last_pin = pin;
        last_direction = dir;
        return next_handle++;
    }

    void close(int handle) noexcept override {
        close_count++;
        last_closed_handle = handle;
    }

    void write(int handle, ecp::GpioValue value) override {
        last_write_handle = handle;
        last_write_value = value;
    }

    ecp::GpioValue read(int /*handle*/) override {
        return value_to_return;
    }

    bool fail_open = false;
    int open_count = 0;
    int close_count = 0;
    int next_handle = 1;
    int last_pin = -1;
    ecp::GpioDirection last_direction = ecp::GpioDirection::Input;
    int last_closed_handle = -1;
    int last_write_handle = -1;
    ecp::GpioValue last_write_value = ecp::GpioValue::Low;
    ecp::GpioValue value_to_return = ecp::GpioValue::Low;
};

TEST(RaiiGpio, OpensOnConstructionAndClosesOnDestruction) {
    FakeGpioBackend backend;
    {
        ecp::RaiiGpio gpio(backend, 42, ecp::GpioDirection::Output);
        EXPECT_EQ(backend.open_count, 1);
        EXPECT_EQ(backend.last_pin, 42);
        EXPECT_EQ(backend.close_count, 0);
    }
    EXPECT_EQ(backend.close_count, 1);
}

TEST(RaiiGpio, WriteForwardsToBackendOnOutputPin) {
    FakeGpioBackend backend;
    ecp::RaiiGpio gpio(backend, 5, ecp::GpioDirection::Output);
    gpio.write(ecp::GpioValue::High);
    EXPECT_EQ(backend.last_write_value, ecp::GpioValue::High);
}

TEST(RaiiGpio, WriteOnInputPinThrows) {
    FakeGpioBackend backend;
    ecp::RaiiGpio gpio(backend, 5, ecp::GpioDirection::Input);
    EXPECT_THROW(gpio.write(ecp::GpioValue::High), std::logic_error);
}

TEST(RaiiGpio, ReadReturnsBackendValue) {
    FakeGpioBackend backend;
    backend.value_to_return = ecp::GpioValue::High;
    ecp::RaiiGpio gpio(backend, 5, ecp::GpioDirection::Input);
    EXPECT_EQ(gpio.read(), ecp::GpioValue::High);
}

TEST(RaiiGpio, NoCloseCalledIfOpenThrows) {
    FakeGpioBackend backend;
    backend.fail_open = true;
    EXPECT_THROW(ecp::RaiiGpio(backend, 5, ecp::GpioDirection::Output), std::runtime_error);
    EXPECT_EQ(backend.close_count, 0);
}

TEST(RaiiGpio, MoveTransfersOwnershipAndClosesOnlyOnce) {
    FakeGpioBackend backend;
    {
        ecp::RaiiGpio gpio1(backend, 7, ecp::GpioDirection::Output);
        ecp::RaiiGpio gpio2(std::move(gpio1));
        EXPECT_EQ(gpio2.pin(), 7);
    }
    // Only one close should have happened, from gpio2's destructor.
    EXPECT_EQ(backend.close_count, 1);
}

} // namespace
