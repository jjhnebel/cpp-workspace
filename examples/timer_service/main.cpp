#include <core/event_loop.h>
#include <io/isignal_listener.h>
#include <io/signal_handler.h>
#include <libservice/daemon.h>
#include <libservice/state/running.h>
#include <libservice/state/setup.h>
#include <libservice/state/teardown.h>
#include <timers/simple_timer.h>

#include <csignal>
#include <cstdio>
#include <memory>

class TimerService final : public msgbus::service::Daemon, public ISignalListener {
   public:
    // Static states for the 3-state lifecycle.
    static msgbus::service::state::Setup setup_state;
    static msgbus::service::state::Running running_state;
    static msgbus::service::state::Teardown teardown_state;

    TimerService() : msgbus::service::Daemon(&setup_state, &running_state, &teardown_state) {}

    // ISignalListener: stop the loop on SIGINT/SIGTERM.
    auto OnSignal([[maybe_unused]] IEventSource* source, [[maybe_unused]] int signal)
        -> Result override {
        if (loop_) {
            loop_->Stop();
        }
        return kResultOk;
    }

   protected:
    // libservice hooks
    auto HandleServiceSetup() -> common::Result override {
        std::puts("[TimerService] setup");

        loop_ = std::make_unique<EventLoop>();
        timer_ = std::make_unique<SimpleTimer>(loop_.get());  // ctor takes EventLoop*
        signals_ = std::make_unique<SignalHandler>();         // default ctor

        // Periodic timer: 1000 ms period, 0 = unlimited repeats.
        if (timer_->Init(1000, 0) != kResultOk) {
            std::puts("timer init failed");
            return common::kResultBad;
        }

        // Listen for SIGINT/SIGTERM and deliver to this listener.
        if (signals_->Init({SIGINT, SIGTERM}) != kResultOk) {
            std::puts("signal handler init failed");
            return common::kResultBad;
        }
        signals_->AddListener(this);

        // Register both sources with the event loop.
        if (loop_->AddEventSource(*timer_) != kResultOk) {
            return common::kResultBad;
        }
        if (loop_->AddEventSource(*signals_) != kResultOk) {
            return common::kResultBad;
        }

        return SetState(&setup_state);
    }

    auto HandleServiceRun() -> common::Result override {
        std::puts("[TimerService] run");
        SetState(&running_state);
        loop_->Run();  // blocks until Stop()
        std::puts("[TimerService] loop exited");
        return common::kResultOk;
    }

    auto HandleServiceTeardown() -> common::Result override {
        std::puts("[TimerService] teardown");
        if (timer_) {
            (void)timer_->Stop();
        }
        if (loop_) {
            loop_->Stop();
        }
        signals_.reset();
        timer_.reset();
        loop_.reset();
        return SetState(&teardown_state);
    }

   private:
    // Event-loop objects (member names end with underscore).
    std::unique_ptr<EventLoop> loop_;
    std::unique_ptr<SimpleTimer> timer_;
    std::unique_ptr<SignalHandler> signals_;
};

// Define the static state instances.
msgbus::service::state::Setup TimerService::setup_state{};
msgbus::service::state::Running TimerService::running_state{};
msgbus::service::state::Teardown TimerService::teardown_state{};

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main(int argc, char** argv) -> int {
    try {
        TimerService svc;
        svc.Setup(argc, argv);
        svc.Run();  // Ctrl+C to stop
        svc.Teardown();
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    } catch (...) {
        std::fprintf(stderr, "fatal: unknown exception\n");
        return 1;
    }
}
