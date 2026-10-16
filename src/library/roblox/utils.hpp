#pragma once

#include "offsets.hpp"
#include <cstring>

namespace roblox {
    inline lua_State* getLuaState(ScriptContext* context) {
        auto address = reinterpret_cast<std::uintptr_t>(context) + offsets::ScriptContext::lua_State;
        auto words = reinterpret_cast<const std::uint32_t*>(address);
        auto key = static_cast<std::uint32_t>(address);

        auto low  = std::uint32_t(words[0] - key);
        auto high = std::uint32_t(words[1] - key);

        return reinterpret_cast<lua_State*>((std::uint64_t(high) << 32) | low);
    }
}

inline auto readPointer (std::uintptr_t address) {
    std::uintptr_t value;
    std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
    return value;
};