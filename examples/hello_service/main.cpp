#include <libservice/daemon.h>
#include <libservice/state/running.h>
#include <libservice/state/setup.h>
#include <libservice/state/teardown.h>

#include <cstdio>
#include <exception>

using namespace msgbus::service;

struct DemoService final : Daemon {
    static state::Setup s_setup;
    static state::Running s_running;
    static state::Teardown s_teardown;

    DemoService() : Daemon(&s_setup, &s_running, &s_teardown) {}

    auto HandleServiceSetup() -> common::Result override {
        std::puts("setup");
        return SetState(&s_setup);
    }
    auto HandleServiceRun() -> common::Result override {
        std::puts("run");
        return SetState(&s_running);
    }
    auto HandleServiceTeardown() -> common::Result override {
        std::puts("teardown");
        return SetState(&s_teardown);
    }
};

state::Setup DemoService::s_setup{};
state::Running DemoService::s_running{};
state::Teardown DemoService::s_teardown{};

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main(int argc, char** argv) -> int {
    try {
        DemoService svc;
        svc.Setup(argc, argv);
        svc.Run();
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