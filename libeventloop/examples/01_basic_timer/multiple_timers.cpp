#include <signal.h>
#include <unistd.h>

#include <iostream>
#include <zmq.hpp>

#include "core/event_loop.h"
#include "core/ievent_source.h"
#include "core/result.h"
#include "timers/simple_timer.h"

// Global event loop pointer for signal handling
EventLoop* g_loop = nullptr;

// Signal handler to stop the loop
void SignalHandler(int sig) {
    if (g_loop) {
        std::cout << "\nReceived signal " << sig << ", stopping...\n";
        g_loop->Stop();
    }
}

// Simple stdin reader
class StdinReader : public IEventSource {
   public:
    explicit StdinReader(EventLoop* loop) : loop_(loop) {}

    std::vector<zmq::pollitem_t> GetFds() override {
        return {{nullptr, STDIN_FILENO, ZMQ_POLLIN, 0}};
    }

    Result OnFd(const zmq::pollitem_t& item) override {
        if (item.fd != STDIN_FILENO) {
            return kResultBad;
        }

        std::string line;
        if (!std::getline(std::cin, line)) {
            return kResultBad;
        }

        std::cout << "You typed: " << line << std::endl;

        if (line == "quit" && loop_) {
            std::cout << "Quit command received\n";
            loop_->Stop();
        }

        return kResultOk;
    }

   private:
    EventLoop* loop_;
};

int main() {
    std::cout << "Event Loop Study - Basic Example\n";
    std::cout << "Type 'quit' to exit or use Ctrl+C\n\n";

    EventLoop loop;
    g_loop = &loop;

    // Set up signal handling
    signal(SIGINT, SignalHandler);
    signal(SIGTERM, SignalHandler);

    // Simple usage (backwards compatible, but runs silently)
    SimpleTimer timer1(&loop);
    timer1.Init(1000, 5);

    // Advanced usage with config
    SimpleTimer timer2(&loop);
    SimpleTimer::Config config;
    config.interval_ms = 500;
    config.max_count = 10;
    config.track_intervals = true;
    config.verbose = true;
    config.stop_action = SimpleTimer::StopAction::kStopTimer;
    timer2.Init(config);

    StdinReader reader(&loop);

    if (loop.AddEventSource(timer1) != kResultOk) {
        std::cerr << "Failed to add timer 1\n";
        return 1;
    }

    if (loop.AddEventSource(timer2) != kResultOk) {
        std::cerr << "Failed to add timer 2\n";
        return 1;
    }

    if (loop.AddEventSource(reader) != kResultOk) {
        std::cerr << "Failed to add stdin reader\n";
        return 1;
    }

    std::cout << "Starting event loop...\n";
    loop.Run();

    std::cout << "Event loop stopped, exiting.\n";
    return 0;
}