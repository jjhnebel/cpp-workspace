#ifndef LIBSERVICE_STATE_EVENT_ACTIONS_H_
#define LIBSERVICE_STATE_EVENT_ACTIONS_H_

#include <common/result.h>

namespace msgbus::service {

// Forward-declare the state type used in the callbacks.
namespace state {
class DaemonState;
}

class EventActions {
   public:
    virtual ~EventActions() = default;
    virtual common::Result PerformAction_ServiceCommandLineOptions(int, char**) = 0;
    virtual common::Result PerformAction_ServiceSetup() = 0;
    virtual common::Result PerformAction_ServiceTeardown() = 0;
    virtual common::Result PerformAction_ServiceRun() = 0;
    virtual common::Result PerformAction_StateEntry(const state::DaemonState*) = 0;
    virtual common::Result PerformAction_StateExit(const state::DaemonState*) = 0;
};

}  // namespace msgbus::service

#endif  // LIBSERVICE_STATE_EVENT_ACTIONS_H_
