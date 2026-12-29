// Test-only adapter for the exports of the older Mango build. No game code.
#include "vice.hpp"
using namespace guide;
static Hook api{};
#define EXPORT extern "C" __declspec(dllexport)
EXPORT Hook* mockApi() { return &api; }
EXPORT void scriptRegister(HMODULE m,void(*main)()) { api.reg(m,main); }
EXPORT void scriptUnregister(HMODULE m) { api.unreg(m); }
EXPORT void scriptWait(DWORD ms) { api.wait(ms); }
EXPORT void logLine(const char* line) { api.log(line); }
EXPORT U32 getGameVersion() { return api.build(); }
EXPORT void* getGameBase() { return api.image(); }
EXPORT BOOL nativeExists(U64 hash) { return api.exists(hash); }
EXPORT void nativeInit(U64 hash) { api.begin(hash); }
EXPORT void nativePush64(U64 value) { api.push(value); }
EXPORT U64* nativeCall() { return api.call(); }
EXPORT BOOL gameInView() { return api.inView(); }
