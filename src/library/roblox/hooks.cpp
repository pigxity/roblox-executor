#include <cstdint>
#include <iostream>
#include <dobby.h>

#include "hooks.hpp"
#include "offsets.hpp"
#include "../messages.hpp"
#include "./execution/execution.hpp"

using Address = std::uintptr_t;

using StepFunction = int (*)(roblox::WaitingHybridScriptsJob*, void*);

StepFunction originalStep = nullptr;
//should run every frame
static int stepHook(roblox::WaitingHybridScriptsJob* job, void* stats) {
    //read one entry from the messages queue, then execute it
    const auto message = messages::getMessage();
    if (message.has_value()) {
        std::cout << "[WaitingHybridScriptsJob]: " << message.value() << "\n";

        //obtain lua_State
        auto context = *reinterpret_cast<roblox::ScriptContext**>(reinterpret_cast<std::uintptr_t>(job) + 0x1A8);
        auto lua_State = roblox::getLuaState(context);

        execution::execute(lua_State, message.value());
    }

    return originalStep(job, stats);
}

template<typename Fn>
static void hook(Address address, Fn hook, Fn* original) {
    std::cout << "Hooking: " << address << "\n";

    const int result = DobbyHook(
        reinterpret_cast<void*>(address),
        reinterpret_cast<void*>(hook),
        reinterpret_cast<void**>(original)
    );

    if (result != 0) {
        std::cerr << "Hook failed at " << address << "; code: " << result << "\n";
    }
}

namespace hooks {
    void init(Address base) {
        hook(base + roblox::functions::WaitingHybridScriptsJob_Step, stepHook, &originalStep);
    }
}