#include <iostream>

#include "core/event_loop.h"
#include "timers/simple_timer.h"

int main() {
    std::cout << "One-Shot Timer Example\n\n";

    EventLoop loop;

    // Create timers with different delays
    SimpleTimer timer1(&loop);
    SimpleTimer timer2(&loop);
    SimpleTimer timer3(&loop);

    // Initialize as one-shot timers
    SimpleTimer::Config config;
    config.verbose = true;

    config.interval_ms = 1000;
    config.max_count = 1;  // Fire once
    timer1.Init(config);

    config.interval_ms = 2500;
    config.max_count = 1;
    timer2.Init(config);

    config.interval_ms = 4000;
    config.max_count = 1;
    config.stop_action = SimpleTimer::StopAction::kStopLoop;
    timer3.Init(config);

    loop.AddEventSource(timer1);
    loop.AddEventSource(timer2);
    loop.AddEventSource(timer3);

    std::cout << "Starting: Timers will fire at 1s, 2.5s, 4s (then exit)\n";
    loop.Run();

    return 0;
}