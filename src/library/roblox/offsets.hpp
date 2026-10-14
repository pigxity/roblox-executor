#pragma once
#include <cstdint>

using Address = std::uintptr_t;
using Offset = std::uintptr_t;

namespace roblox {
    struct WaitingHybridScriptsJob;
    struct ScriptContext;
    struct lua_State;

    namespace functions {
        constexpr Address WaitingHybridScriptsJob_Step = 0x027FB408;
        constexpr Address luau_load = 0x027547F2;
        constexpr Address luau_resume = 0x027590A2;
    }

    namespace offsets {
        namespace WaitingHybridScriptsJob {
            constexpr Offset ScriptContext = 0x1A8;
        }
        namespace ScriptContext {
            constexpr Offset lua_State = 0x470;
        }
    }

    inline lua_State* getLuaState(ScriptContext* context) {
        auto address = reinterpret_cast<std::uintptr_t>(context) + offsets::ScriptContext::lua_State;
        auto words = reinterpret_cast<const std::uint32_t*>(address);
        auto key = static_cast<std::uint32_t>(address);

        auto low  = std::uint32_t(words[0] - key);
        auto high = std::uint32_t(words[1] - key);

        return reinterpret_cast<lua_State*>((std::uint64_t(high) << 32) | low);
    }
}