# cpp-workspace

**C++20 event loop + daemon lifecycle libraries**, with working examples.

- **libeventloop** — single-threaded `poll`-driven loop with pluggable event sources:
  timers, POSIX signals, and ZeroMQ sockets.
- **libservice** — tiny service framework: a daemon base + 3-state lifecycle
  (`setup → running → teardown`) with explicit transitions.
- **examples/** — minimal programs showing how to compose the two libraries.

> Built for Linux (Yocto or desktop). Uses Google C++ style (4 spaces).

---

## Features

- Event loop (`EventLoop`) that polls **file descriptors + ZMQ sockets**.
- Event sources implement:
    - `GetFds() -> std::vector<zmq::pollitem_t>` – descriptors/sockets + interest mask
    - `OnFd(pollitem)` – handle readiness for that fd/socket
- Included sources:
    - `SimpleTimer` (timerfd wrapper; periodic/oneshot)
    - `SignalHandler` (SIGINT/SIGTERM delivered via self-pipe)
    - `SimplePublisher` / `SimpleSubscriber` / `Endpoint` (ZeroMQ)
- Service framework:
    - `msgbus::service::Daemon` base class (implements the state wiring)
    - States: `Setup`, `Running`, `Teardown` (each overrides `On*Event`)
- Examples:
    - `hello_service` – skeleton daemon
    - `timer_service` – periodic timer + clean shutdown on Ctrl-C
    - `01_basic_timer` – multiple timers / oneshot / clock types
    - `02_signal_handling`
    - `03_composite_sources`
    - `04_zmq_messaging` – pub/sub + endpoint examples
    - `05_chat_application` – tiny ZMQ chat (server/client)

---

## Requirements

- **Compiler:** GCC ≥ 9 (or Clang with C++20)
- **CMake:** ≥ 3.16
- **Ninja:** recommended (you can use Unix Makefiles too)
- **ZeroMQ:** `libzmq` + C++ headers (`zmq.hpp`)
- **(Optional) Tools:** `clang-format`, `clang-tidy`

Install on Ubuntu/Debian:
```bash
sudo apt-get update
sudo apt-get install -y build-essential ninja-build cmake pkg-config \
                        libzmq3-dev libczmq-dev \
                        clang-format clang-tidy
