#ifndef LIBSERVICE_STATE_RUNNING_H_
#define LIBSERVICE_STATE_RUNNING_H_

#include <libservice/state/daemon_state.h>

namespace msgbus::service::state {

class Running final : public DaemonState {
   public:
    [[nodiscard]] const char* GetName() const override {
        return "running";
    }
    [[nodiscard]] int GetType() const override {
        return 1;
    }

    common::Result OnSetupEvent(EventActions&, int, char**) const override;
    common::Result OnTeardownEvent(EventActions&) const override;
    common::Result OnRunEvent(EventActions&) const override;
};

}  // namespace msgbus::service::state

#endif  // LIBSERVICE_STATE_RUNNING_H_
