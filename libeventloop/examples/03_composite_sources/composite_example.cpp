#include <signal.h>
#include <unistd.h>

#include <iostream>

#include "core/composite_event_source.h"
#include "core/event_loop.h"
#include "core/result.h"
#include "io/isignal_listener.h"
#include "io/signal_handler.h"
#include "timers/simple_timer.h"

// A "Service" that combines multiple event sources
class MyService : public CompositeEventSource, public ISignalListener {
   public:
    explicit MyService(EventLoop* loop) : loop_(loop) {}

    Result Init() {
        // Set up internal timer
        timer_ = std::make_unique<SimpleTimer>();
        SimpleTimer::Config timer_config;
        timer_config.interval_ms = 2000;
        timer_config.verbose = false;  // We'll handle output
        timer_->Init(timer_config);

        // Set up signal handler
        signals_ = std::make_unique<SignalHandler>();
        signals_->Init({SIGINT, SIGTERM});
        signals_->AddListener(this);

        // Add them as children
        if (AddChild(*timer_) != kResultOk) {
            return kResultBad;
        }
        if (AddChild(*signals_) != kResultOk) {
            return kResultBad;
        }

        std::cout << "Service initialized with timer and signal handler\n";
        return kResultOk;
    }

    // Override OnFd to add service-specific behavior
    Result OnFd(const zmq::pollitem_t& item) override {
        // Log which component is active
        if (timer_ && timer_->GetFds()[0].fd == item.fd) {
            std::cout << "[Service] Timer tick (count: " << timer_->GetCount() << ")\n";
        }

        // Delegate to the appropriate child
        return CompositeEventSource::OnFd(item);
    }

    // ISignalListener implementation
    Result OnSignal(IEventSource*, int signal) override {
        std::cout << "[Service] Received signal " << signal << ", shutting down service\n";
        loop_->Stop();
        return kResultOk;
    }

   private:
    EventLoop* loop_;
    std::unique_ptr<SimpleTimer> timer_;
    std::unique_ptr<SignalHandler> signals_;
};

// Another composite that adds stdin
class InteractiveService : public CompositeEventSource {
   public:
    explicit InteractiveService(EventLoop* loop) : loop_(loop) {}

    Result Init() {
        // Create the base service
        service_ = std::make_unique<MyService>(loop_);
        service_->Init();

        // Create stdin reader
        stdin_reader_ = std::make_unique<StdinReader>(loop_);

        // Compose them
        AddChild(*service_);
        AddChild(*stdin_reader_);

        std::cout << "Interactive service ready (type 'quit' to exit)\n";
        return kResultOk;
    }

   private:
    // Simple stdin reader
    class StdinReader : public IEventSource {
       public:
        explicit StdinReader(EventLoop* loop) : loop_(loop) {}

        std::vector<zmq::pollitem_t> GetFds() override {
            return {{nullptr, STDIN_FILENO, ZMQ_POLLIN, 0}};
        }

        Result OnFd(const zmq::pollitem_t&) override {
            std::string line;
            if (std::getline(std::cin, line)) {
                std::cout << "[StdinReader] Got: " << line << "\n";
                if (line == "quit") {
                    loop_->Stop();
                }
            }
            return kResultOk;
        }

       private:
        EventLoop* loop_;
    };

    EventLoop* loop_;
    std::unique_ptr<MyService> service_;
    std::unique_ptr<StdinReader> stdin_reader_;
};

int main() {
    std::cout << "Composite Event Source Example\n";
    std::cout << "This demonstrates nested composition of event sources\n\n";

    EventLoop loop;

    // Create the interactive service (which contains MyService + stdin)
    InteractiveService interactive(&loop);
    interactive.Init();

    // Add the whole composite to the event loop as ONE source
    loop.AddEventSource(interactive);

    std::cout << "\nStarting event loop...\n";
    loop.Run();

    std::cout << "Event loop stopped\n";
    return 0;
}
