#include <cstdint>
#include <iostream>
#include <offsets.hpp>
#include <dobby.h>

#include <hooks.hpp>

using Address = std::uintptr_t;

struct WaitingHybridScriptsJob;
struct ScriptContext;

using StepFunction = int (*)(WaitingHybridScriptsJob*, void* stepStats);

StepFunction originalStep = nullptr;
static int stepHook(WaitingHybridScriptsJob* job, void* stats) {
    std::cout << "Hello World";
    originalStep(job, stats);
}

template<typename Fn>
static void hook(Address address, Fn hook, Fn* original) {
    std::cout << "Hooking: " << address

    const int result = DobbyHook(address, hook, original);

    if (result != 0) {
        std::cerr << "Hook failed at " << address << "; code: " << result;
    }
}

namespace roblox::hooks {
    void init(Address base) {
        hook(base + roblox::functions::WaitingHybridScriptsJob_Step, stepHook, &originalStep);
    }
}