#ifndef LIBSERVICE_STATE_TEARDOWN_H_
#define LIBSERVICE_STATE_TEARDOWN_H_

#include <libservice/state/daemon_state.h>

namespace msgbus::service::state {

class Teardown final : public DaemonState {
   public:
    [[nodiscard]] const char* GetName() const override {
        return "teardown";
    }
    [[nodiscard]] int GetType() const override {
        return 2;
    }

    common::Result OnSetupEvent(EventActions&, int, char**) const override;
    common::Result OnTeardownEvent(EventActions&) const override;
    common::Result OnRunEvent(EventActions&) const override;
};

}  // namespace msgbus::service::state

#endif  // LIBSERVICE_STATE_TEARDOWN_H_
