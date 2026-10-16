#include <cstdint>
#include <iostream>
#include <dobby.h>

#include "../offsets.hpp"
#include "../utils.hpp"
#include "../../messages.hpp"
#include "../execution/execution.hpp"

#include "hooks.hpp"
#include "stepHookUtils.hpp"

roblox::RobloxFunctions rbx{};

using StepFunction = int (*)(roblox::WaitingHybridScriptsJob*, void*);
StepFunction originalStep = nullptr;

//should run every frame
static int stepHook(roblox::WaitingHybridScriptsJob* job, void* stats) {
    if (!messages::messages.empty()) {
        const auto placeId = hooks::getPlaceId(job);

        // roblox luau ui has placeId as 0.
        // Sometimes when rejoining a game the luau UI thread is still active. Not sure why, so we just retry on the next call.
        if (placeId > 0) {
            const auto message = messages::getMessage().value();

            std::cout << "[WaitingHybridScriptsJob]: executing script, placeId=" << placeId << "\n";
            hooks::executeFromJob(rbx, job, message);
        }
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