#ifndef LIBSERVICE_STATE_DAEMON_STATE_H_
#define LIBSERVICE_STATE_DAEMON_STATE_H_

#include <common/result.h>
#include <libservice/state/event_actions.h>

namespace msgbus::service::state {

class DaemonState {
   public:
    virtual ~DaemonState() = default;
    [[nodiscard]] virtual const char* GetName() const = 0;
    [[nodiscard]] virtual int GetType() const = 0;

    common::Result Enter(EventActions& a) const {
        return a.PerformAction_StateEntry(this);
    }
    common::Result Exit(EventActions& a) const {
        return a.PerformAction_StateExit(this);
    }

    virtual common::Result OnSetupEvent(EventActions&, int, char**) const = 0;
    virtual common::Result OnTeardownEvent(EventActions&) const = 0;
    virtual common::Result OnRunEvent(EventActions&) const = 0;
};

}  // namespace msgbus::service::state

#endif  // LIBSERVICE_STATE_DAEMON_STATE_H_
