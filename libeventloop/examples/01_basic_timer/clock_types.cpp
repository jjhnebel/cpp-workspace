#include <sys/timerfd.h>

#include <iostream>
#include <thread>

#include "core/event_loop.h"
#include "timers/simple_timer.h"

// Modified timer to accept clock type
class ClockTestTimer : public SimpleTimer {
   public:
    using SimpleTimer::SimpleTimer;

    Result InitWithClock(unsigned int interval_ms, int clock_type) {
        fd_ = ::timerfd_create(clock_type, TFD_NONBLOCK);
        if (fd_ < 0) {
            std::cerr << "timerfd_create failed\n";
            return kResultBad;
        }

        // Rest of init code...
        Config config;
        config.interval_ms = interval_ms;
        config.max_count = 5;
        config.verbose = true;
        config.stop_action = StopAction::kStopLoop;
        config_ = config;
        max_count_ = 5;

        struct itimerspec spec {};
        spec.it_value.tv_sec = interval_ms / 1000;
        spec.it_value.tv_nsec = (interval_ms % 1000) * 1000000;
        spec.it_interval = spec.it_value;

        return ::timerfd_settime(fd_, 0, &spec, nullptr) == 0 ? kResultOk : kResultBad;
    }

   private:
    using SimpleTimer::fd_;  // Access protected member
};

int main() {
    std::cout << "Clock Type Comparison\n\n";

    EventLoop loop;

    ClockTestTimer monotonic(&loop);
    ClockTestTimer realtime(&loop);

    monotonic.InitWithClock(1000, CLOCK_MONOTONIC);
    realtime.InitWithClock(1000, CLOCK_REALTIME);

    loop.AddEventSource(monotonic);
    loop.AddEventSource(realtime);

    std::cout << "Both timers running at 1s intervals\n";
    std::cout << "Try changing system time while running:\n";
    std::cout << "  sudo date -s '+1 hour'\n";
    std::cout << "MONOTONIC should be unaffected, REALTIME may jump\n\n";

    loop.Run();

    return 0;
}