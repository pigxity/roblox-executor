#pragma once
#include <cstdint>

using Address = std::uintptr_t;
using Offset = std::uintptr_t;

namespace roblox {
    namespace functions {
        //constexpr Address luau_execute = 0x0275927B + 1;
        constexpr Address WaitingHybridScriptsJob_Step = 0x027FB408;
    }

    namespace offsets {
        namespace ScriptContext {
            constexpr Offset lua_State_pointer = 0x470;
        }
    }
}