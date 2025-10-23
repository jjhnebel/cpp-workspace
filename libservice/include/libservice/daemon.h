#ifndef LIBSERVICE_DAEMON_H_
#define LIBSERVICE_DAEMON_H_

#include <libservice/state/daemon_state.h>
#include <libservice/state/event_actions.h>
#include <libservice/state/running.h>
#include <libservice/state/setup.h>
#include <libservice/state/teardown.h>

namespace msgbus::service {

class Daemon : public EventActions {
   public:
    Daemon(const state::Setup* s, const state::Running* r, const state::Teardown* t)
        : setup_state_(s), running_state_(r), teardown_state_(t), current_state_(t) {}

    ~Daemon() override = default;

    common::Result Setup(int argc = 0, char** argv = nullptr) {
        return current_state_->OnSetupEvent(*this, argc, argv);
    }
    common::Result Run() {
        return current_state_->OnRunEvent(*this);
    }
    common::Result Teardown() {
        return current_state_->OnTeardownEvent(*this);
    }

    // EventActions default wiring
    common::Result PerformAction_ServiceCommandLineOptions(int, char**) override {
        return common::kResultOk;
    }
    common::Result PerformAction_ServiceSetup() override {
        return HandleServiceSetup();
    }
    common::Result PerformAction_ServiceTeardown() override {
        return HandleServiceTeardown();
    }
    common::Result PerformAction_ServiceRun() override {
        return HandleServiceRun();
    }
    common::Result PerformAction_StateEntry(const state::DaemonState* s) override {
        return HandleStateEntry(s);
    }
    common::Result PerformAction_StateExit(const state::DaemonState* s) override {
        return HandleStateExit(s);
    }

    common::Result SetState(const state::DaemonState* next) {
        if (next == current_state_) {
            return common::kResultOk;
        }
        current_state_->Exit(*this);
        current_state_ = next;
        return current_state_->Enter(*this);
    }

   protected:
    // Hooks implemented by your concrete daemon
    virtual common::Result HandleServiceSetup() = 0;
    virtual common::Result HandleServiceTeardown() = 0;
    virtual common::Result HandleServiceRun() = 0;

    virtual common::Result HandleStateEntry(const state::DaemonState*) {
        return common::kResultOk;
    }
    virtual common::Result HandleStateExit(const state::DaemonState*) {
        return common::kResultOk;
    }

   private:
    const state::Setup* setup_state_;
    const state::Running* running_state_;
    const state::Teardown* teardown_state_;
    const state::DaemonState* current_state_;
};

}  // namespace msgbus::service

#endif  // LIBSERVICE_DAEMON_H_
