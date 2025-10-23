#include <libservice/state/teardown.h>

#include <cstdio>

using namespace msgbus::service;

common::Result state::Teardown::OnSetupEvent(EventActions& a, int argc, char** argv) const {
    std::puts("[Teardown] → Parse CLI, then setup");
    if (a.PerformAction_ServiceCommandLineOptions(argc, argv) != common::kResultOk) {
        return common::kResultBad;
    }

    return a.PerformAction_ServiceSetup();
}
common::Result state::Teardown::OnTeardownEvent(EventActions&) const {
    std::puts("[Teardown] OnTeardownEvent no-op");
    return common::kResultOk;
}
common::Result state::Teardown::OnRunEvent(EventActions& a) const {
    std::puts("[Teardown] → Setup then Run");
    if (a.PerformAction_ServiceSetup() != common::kResultOk) {
        return common::kResultBad;
    }

    return a.PerformAction_ServiceRun();
}
