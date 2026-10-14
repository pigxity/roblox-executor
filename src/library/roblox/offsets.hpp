#pragma once
#include <cstdint>
#include <lua.h>

using Address = std::uintptr_t;
using Offset = std::uintptr_t;

namespace roblox {
    struct WaitingHybridScriptsJob;
    struct ScriptContext;

    namespace functions {
        //constexpr Address luau_execute = 0x0275927B + 1;
        constexpr Address WaitingHybridScriptsJob_Step = 0x027FB408;
    }

    namespace offsets {
        namespace ScriptContext {
            constexpr Offset lua_State_pointer = 0x470;
        }
    }

    inline lua_State* getLuaState(ScriptContext* context) {
        auto address = reinterpret_cast<std::uintptr_t>(context) + 0x470;
        auto words = reinterpret_cast<const std::uint32_t*>(address);
        auto key = static_cast<std::uint32_t>(address);

        auto low  = std::uint32_t(words[0] - key);
        auto high = std::uint32_t(words[1] - key);

        return reinterpret_cast<lua_State*>((std::uint64_t(high) << 32) | low);
    }
}