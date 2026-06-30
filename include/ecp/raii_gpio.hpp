#pragma once
//
// raii_gpio.hpp
//
// RAII wrapper around a Linux sysfs/gpiod-style GPIO handle. Models the
// pattern used for peripheral resource management in embedded Linux
// firmware: acquire on construction, release on destruction, no manual
// cleanup paths to forget, exception/early-return safe.
//
// This implementation abstracts the actual syscalls behind a small
// GpioBackend interface so it can be unit tested without real hardware
// (see tests/raii_gpio_test.cpp for a fake backend).

#include <stdexcept>
#include <string>
#include <utility>

namespace ecp {

enum class GpioDirection { Input, Output };
enum class GpioValue { Low = 0, High = 1 };

// Abstracts the actual hardware/syscall access so this class is testable
// on a dev machine and swappable for a real gpiod/sysfs backend on target.
class GpioBackend {
public:
    virtual ~GpioBackend() = default;
    virtual int open(int pin, GpioDirection dir) = 0;     // returns a handle/fd, throws on failure
    virtual void close(int handle) noexcept = 0;
    virtual void write(int handle, GpioValue value) = 0;
    virtual GpioValue read(int handle) = 0;
};

class RaiiGpio {
public:
    RaiiGpio(GpioBackend& backend, int pin, GpioDirection dir)
        : backend_(backend), pin_(pin), direction_(dir) {
        handle_ = backend_.open(pin_, direction_);   // may throw; no cleanup needed if it does
        valid_ = true;
    }

    ~RaiiGpio() {
        if (valid_) {
            backend_.close(handle_);
        }
    }

    // Non-copyable: a GPIO handle has exactly one owner.
    RaiiGpio(const RaiiGpio&) = delete;
    RaiiGpio& operator=(const RaiiGpio&) = delete;

    // Movable: ownership can transfer cleanly.
    RaiiGpio(RaiiGpio&& other) noexcept
        : backend_(other.backend_), pin_(other.pin_), direction_(other.direction_),
          handle_(other.handle_), valid_(other.valid_) {
        other.valid_ = false;
    }

    RaiiGpio& operator=(RaiiGpio&& other) noexcept {
        if (this != &other) {
            if (valid_) {
                backend_.close(handle_);
            }
            pin_ = other.pin_;
            direction_ = other.direction_;
            handle_ = other.handle_;
            valid_ = other.valid_;
            other.valid_ = false;
        }
        return *this;
    }

    void write(GpioValue value) {
        if (direction_ != GpioDirection::Output) {
            throw std::logic_error("write() called on input-direction GPIO pin " + std::to_string(pin_));
        }
        backend_.write(handle_, value);
    }

    GpioValue read() {
        return backend_.read(handle_);
    }

    int pin() const noexcept { return pin_; }

private:
    GpioBackend& backend_;
    int pin_;
    GpioDirection direction_;
    int handle_ = -1;
    bool valid_ = false;
};

} // namespace ecp
