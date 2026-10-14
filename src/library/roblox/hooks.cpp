#include <cstdint>
#include <iostream>
#include <dobby.h>

#include "hooks.hpp"
#include "offsets.hpp"

using Address = std::uintptr_t;

struct WaitingHybridScriptsJob;
struct ScriptContext;

using StepFunction = int (*)(WaitingHybridScriptsJob*, void*);

StepFunction originalStep = nullptr;
static int stepHook(WaitingHybridScriptsJob* job, void* stats) {
    std::cout << "Hello World";
    return originalStep(job, stats);
}

template<typename Fn>
static void hook(Address address, Fn hook, Fn* original) {
    std::cout << "Hooking: " << address;

    const int result = DobbyHook(
        reinterpret_cast<void*>(address),
        reinterpret_cast<void*>(hook),
        reinterpret_cast<void**>(original)
    );

    if (result != 0) {
        std::cerr << "Hook failed at " << address << "; code: " << result;
    }
}

namespace hooks {
    void init(Address base) {
        hook(base + roblox::functions::WaitingHybridScriptsJob_Step, stepHook, &originalStep);
    }
}