#include <libservice/state/setup.h>

#include <cstdio>
using namespace msgbus::service;

common::Result state::Setup::OnSetupEvent(EventActions&, int, char**) const {
    std::puts("[Setup] OnSetupEvent ignored (already in Setup)");
    return common::kResultOk;
}
common::Result state::Setup::OnTeardownEvent(EventActions& a) const {
    std::puts("[Setup] → PerformAction_ServiceTeardown");
    return a.PerformAction_ServiceTeardown();
}
common::Result state::Setup::OnRunEvent(EventActions& a) const {
    std::puts("[Setup] → PerformAction_ServiceRun");
    return a.PerformAction_ServiceRun();
}
