#include <unistd.h>

#include <csignal>
#include <iostream>

#include "core/event_loop.h"
#include "io/isignal_listener.h"
#include "io/signal_handler.h"
#include "timers/simple_timer.h"

class SignalPrinter : public ISignalListener {
   public:
    explicit SignalPrinter(EventLoop* loop) : loop_(loop) {}

    Result OnSignal(IEventSource*, int signal) override {
        std::cout << "\nReceived signal: " << signal;

        switch (signal) {
            case SIGINT:
                std::cout << " (SIGINT - Ctrl+C)\n";
                std::cout << "Stopping event loop...\n";
                loop_->Stop();
                break;
            case SIGTERM:
                std::cout << " (SIGTERM)\n";
                loop_->Stop();
                break;
            case SIGUSR1:
                std::cout << " (SIGUSR1 - User signal)\n";
                break;
            default:
                std::cout << " (Unknown)\n";
        }

        return kResultOk;
    }

   private:
    EventLoop* loop_;
};

class SimpleStdinReader : public IEventSource {
   public:
    explicit SimpleStdinReader(EventLoop* loop) : loop_(loop) {}

    std::vector<zmq::pollitem_t> GetFds() override {
        return {{nullptr, STDIN_FILENO, ZMQ_POLLIN, 0}};
    }

    Result OnFd(const zmq::pollitem_t&) override {
        std::string line;
        if (std::getline(std::cin, line)) {
            if (line == "quit") {
                loop_->Stop();
            }
        }
        return kResultOk;
    }

   private:
    EventLoop* loop_;
};

int main() {
    std::cout << "Signal Handling Example\n";
    std::cout << "Press Ctrl+C to stop cleanly\n";
    std::cout << "In another terminal: kill -USR1 " << getpid() << "\n\n";

    EventLoop loop;

    SimpleStdinReader reader(&loop);
    loop.AddEventSource(reader);

    // Set up signal handling
    SignalHandler signals;
    SignalPrinter printer(&loop);

    if (signals.Init({SIGINT, SIGTERM, SIGUSR1}) != kResultOk) {
        std::cerr << "Failed to initialize signal handler\n";
        return 1;
    }
    std::cout << "Signal handler initialized\n";
    signals.AddListener(&printer);

    // Add a timer for visual feedback
    SimpleTimer timer(&loop);
    timer.Init(1000, 0);  // Every second, forever

    loop.AddEventSource(signals);
    loop.AddEventSource(timer);

    std::cout << "Starting event loop...\n";
    loop.Run();

    std::cout << "Event loop stopped cleanly\n";
    return 0;
}
