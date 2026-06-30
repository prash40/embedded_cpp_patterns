# embedded-cpp-patterns

Small, focused C++14/17 examples demonstrating object-oriented design
patterns as actually used in embedded/IoT firmware -- each one unit
tested with GoogleTest and built with CMake + GitHub Actions CI.

These aren't textbook GoF re-implementations for their own sake; each
pattern here is a simplified, hardware-agnostic version of something
I've built or maintained in production firmware, so the design
rationale in the comments reflects real tradeoffs, not just "because
the pattern says so."

## What's in here

| Header | Pattern | Modeled on |
|---|---|---|
| `include/ecp/raii_gpio.hpp` | RAII resource management | Peripheral handle lifecycle (GPIO/I2C/SPI fd ownership) on embedded Linux |
| `include/ecp/event_bus.hpp` | Observer / pub-sub | In-process simplification of a ZeroMQ-based core-process <-> app-manager IPC bus |
| `include/ecp/device_state_machine.hpp` | Explicit FSM with a transition table | Device provisioning/connectivity lifecycle on an IoT hub |

Each header is self-contained and documented with the design reasoning
inline -- read the comment block at the top of each file before the
code itself.

## Design notes worth raising in an interview

- **`RaiiGpio`** takes its hardware access behind a `GpioBackend`
  interface so the class is unit-testable on a dev machine with a fake
  backend, and swappable for a real `gpiod`/sysfs implementation on
  target without touching the RAII logic itself. Move-only semantics
  model the fact that a hardware handle has exactly one owner.

- **`EventBus`** takes a snapshot of subscriber handlers under the lock
  before invoking them, specifically so a handler that
  subscribes/unsubscribes during dispatch doesn't deadlock on the mutex
  or corrupt the iteration -- a real bug class in naive pub-sub
  implementations.

- **`DeviceStateMachine`** centralizes legal transitions in an explicit
  table instead of scattering `if/else` checks through the codebase.
  Illegal transitions throw rather than being silently ignored, on the
  premise that a swallowed illegal state transition is exactly the kind
  of bug that turns into a field issue weeks later.

## Building and running tests

Requires CMake >= 3.14 and a C++17 compiler. GoogleTest is fetched
automatically via `FetchContent` -- no manual install needed.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

CI (`.github/workflows/ci.yml`) runs this on every push to `main`.

## Background

16 years embedded firmware (C primary, ~5 years C++), most recently on
an IoT hub platform using ZeroMQ IPC between a C core process and a
Python application manager. Contact: pghadgesg@gmail.com
