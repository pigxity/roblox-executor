#include <cstdint>
#include <iostream>
#include <dobby.h>

#include "hooks.hpp"
#include "offsets.hpp"
#include "utils.hpp"
#include "../messages.hpp"
#include "./execution/execution.hpp"

roblox::RobloxFunctions rbx{};

using StepFunction = int (*)(roblox::WaitingHybridScriptsJob*, void*);
StepFunction originalStep = nullptr;
//should run every frame
static int stepHook(roblox::WaitingHybridScriptsJob* job, void* stats) {
    //read one entry from the messages queue, then execute it
    const auto message = messages::getMessage();

    if (message.has_value()) {
        //obtain lua_State
        auto context = *reinterpret_cast<roblox::ScriptContext**>(
            reinterpret_cast<Address>(job) + roblox::offsets::WaitingHybridScriptsJob::ScriptContext
        );

        auto lua_State = roblox::getLuaState(context);
        if (!lua_State) {
            std::cerr << "lua_State not found at " << lua_State << "\n";
        }

        std::cout << "[WaitingHybridScriptsJob]: executing script\n";
        execution::execute(rbx, lua_State, message.value());
    }

    return originalStep(job, stats);
}

std::uint32_t checkBytecodeHook(void* guard, const void* input, void* result) {
    //disable roblox's bytecode validation. TODO: only disable for custom scripts
    return 0;
};

template<typename Fn>
static void hook(Address address, Fn hook, std::type_identity_t<Fn*> original) {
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
        rbx = roblox::RobloxFunctions(base);
        hook(rbx.WaitingHybridScriptsJob_Step, stepHook, &originalStep);
        hook(rbx.CheckLuauBytecodeSignature, checkBytecodeHook, nullptr);
    }
}