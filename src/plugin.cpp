#include "runtime.hpp"

namespace guide {
static Runtime app;
static DWORD tick(bool first) {
    __try {
        if (first && !app.start()) return INFINITE;
        return app.step(GetTickCount64());
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return INFINITE; }
}
static void stop() {
    __try {
        if (app.scene.any() && app.hook.build()==gameBuild &&
            reinterpret_cast<Addr>(app.hook.image())==app.gps.base)
            app.scene.clear(app.hook,app.gps);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void run() {
    DWORD delay=tick(true);
    while (delay!=INFINITE) {
        app.hook.wait(delay);
        delay=tick(false);
    }
    stop();
    app.hook.log("RouteGuide: disabled until reload.");
    for (;;) app.hook.wait(5000);
}
} // namespace guide

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID terminating) {
    auto& hook = guide::app.hook;
    if (reason==DLL_PROCESS_ATTACH) {
        if (!hook.attach() || !modhost::sameProvider(hook.reg)) return FALSE;
        hook.reg(module,guide::run);
    } else if (reason==DLL_PROCESS_DETACH && !terminating && hook.unreg) {
        hook.unreg(module);
    }
    return TRUE;
}
