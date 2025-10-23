#include <libservice/state/running.h>

#include <cstdio>
using namespace msgbus::service;

common::Result state::Running::OnSetupEvent(EventActions&, int, char**) const {
    std::puts("[Running] OnSetupEvent ignored");
    return common::kResultOk;
}
common::Result state::Running::OnTeardownEvent(EventActions& a) const {
    std::puts("[Running] → PerformAction_ServiceTeardown");
    return a.PerformAction_ServiceTeardown();
}
common::Result state::Running::OnRunEvent(EventActions&) const {
    std::puts("[Running] OnRunEvent ignored");
    return common::kResultOk;
}
