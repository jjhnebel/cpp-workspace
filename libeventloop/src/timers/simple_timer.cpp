#include "timers/simple_timer.h"

#include <sys/timerfd.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>

#include "core/event_loop.h"

SimpleTimer::SimpleTimer(EventLoop* loop)
    : fd_(-1),
      config_(),
      max_count_(0),
      count_(0),
      total_expirations_(0),
      missed_expirations_(0),
      stop_action_(StopAction::kNone),
      loop_(loop) {}

SimpleTimer::~SimpleTimer() {
    if (fd_ != -1) {
        ::close(fd_);
    }
}

Result SimpleTimer::Init(const Config& config) {
    config_ = config;
    max_count_ = config.max_count;
    stop_action_ = config.stop_action;

    // Validate interval
    if (config.interval_ms == 0) {
        std::cerr << "Error: Timer interval must be > 0\n";
        return kResultBad;
    }

    fd_ = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);
    if (fd_ < 0) {
        std::cerr << "Error: timerfd_create failed: " << std::strerror(errno) << "\n";
        return kResultBad;
    }

    struct itimerspec spec {};
    spec.it_value.tv_sec = config.interval_ms / 1000;
    spec.it_value.tv_nsec = (config.interval_ms % 1000) * 1000000;
    spec.it_interval = spec.it_value;

    if (::timerfd_settime(fd_, 0, &spec, nullptr) < 0) {
        std::cerr << "Error: timerfd_settime failed: " << std::strerror(errno) << "\n";
        ::close(fd_);
        fd_ = -1;
        return kResultBad;
    }

    return kResultOk;
}

Result SimpleTimer::Init(unsigned int interval_ms, int max_count, StopAction action) {
    Config config;
    config.interval_ms = interval_ms;
    config.max_count = max_count;
    config.stop_action = action;
    config.verbose = true;
    return Init(config);
}

Result SimpleTimer::Stop() const {
    if (fd_ == -1) {
        return kResultBad;
    }

    struct itimerspec spec {};  // All zeros stops the timer
    if (::timerfd_settime(fd_, 0, &spec, nullptr) < 0) {
        return kResultBad;
    }

    return kResultOk;
}

std::vector<zmq::pollitem_t> SimpleTimer::GetFds() {
    return {{nullptr, fd_, ZMQ_POLLIN, 0}};
}

Result SimpleTimer::OnFd(const zmq::pollitem_t& item) {
    if (item.fd != fd_) {
        return kResultBad;
    }

    uint64_t expirations;
    ssize_t bytes_read = ::read(fd_, &expirations, sizeof(expirations));

    if (bytes_read == -1) {
        if (errno == EAGAIN) {
            return kResultOk;  // No data yet, normal condition
        }
        std::cerr << "Error reading timerfd: " << std::strerror(errno) << "\n";
        return kResultBad;
    }

    if (bytes_read != sizeof(expirations)) {
        std::cerr << "Error: Partial read from timerfd\n";
        return kResultBad;
    }

    return HandleExpirations(expirations);
}

Result SimpleTimer::HandleExpirations(uint64_t expirations) {
    total_expirations_ += expirations;

    // Track missed expirations
    if (expirations > 1) {
        missed_expirations_ += (expirations - 1);
        if (config_.verbose) {
            std::cout << "Timer: " << expirations << " expirations delivered at once\n";
        }
    }

    // Update count
    count_ += static_cast<int>(expirations);

    // Log timing if enabled
    if (config_.track_intervals) {
        LogTiming(expirations);
    } else if (config_.verbose) {
        std::cout << "Timer fired! Count: " << count_ << "\n";
    }

    // Check stop condition
    if (max_count_ > 0 && count_ >= max_count_) {
        return ApplyStopAction();
    }

    return kResultOk;
}

void SimpleTimer::LogTiming(uint64_t expirations) {
    auto now = std::chrono::steady_clock::now();

    if (count_ == static_cast<int>(expirations)) {
        // First expiration(s)
        std::cout << "Timer fired! Count: " << count_ << " (first)\n";
    } else {
        auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - last_fire_time_).count();

        std::stringstream ss;
        ss << "Timer fired! Count: " << count_ << " (interval: " << elapsed << "ms";

        if (expirations > 1) {
            ss << ", caught up " << expirations << " expirations";
        }

        ss << ")\n";
        std::cout << ss.str();
    }

    last_fire_time_ = now;
}

Result SimpleTimer::ApplyStopAction() {
    switch (stop_action_) {
        case StopAction::kStopTimer:
            if (config_.verbose) {
                std::cout << "Timer: Stopping after " << count_ << " iterations\n";
            }
            return Stop();

        case StopAction::kStopLoop:
            if (loop_) {
                if (config_.verbose) {
                    std::cout << "Timer: Stopping event loop after " << count_ << " iterations\n";
                }
                loop_->Stop();
            }
            return kResultOk;

        case StopAction::kNone:
            return kResultOk;
    }

    return kResultOk;
}
