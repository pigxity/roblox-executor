#include "execution.hpp"
#include "../offsets.hpp"

#include <Luau/Compiler.h>
#include <string>
#include <cstdlib>
#include <iostream>
#include <cstring>

#include "utils.hpp"

static void lua_error(std::string prefix, roblox::lua_State* L, roblox::RobloxFunctions rbx) {
    auto error = rbx.lua_tolstring(L, -1, nullptr);
    
    const auto text = "[" + prefix + "]: " + error;
    std::cerr << text << "\n";

    //roblox accepts empty objects for the last two and always uses 4 for the third
    alignas(8) std::array<std::uint64_t, 2> sharedContext{};
    alignas(8) std::array<std::uint64_t, 3> metadataString{};
    rbx.emitMessage(3, text.c_str(), 4, sharedContext.data(), metadataString.data());
}

static auto readPointer (std::uintptr_t address) {
    std::uintptr_t value;
    std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
    return value;
};

//same as game script
static const std::uint64_t gameCapabilities = 0x003FFFFFFFFFFF00ULL;

namespace execution {
    bool execute(roblox::RobloxFunctions rbx, roblox::lua_State* L_parent, std::string script) {
        // compile it with open source luau as roblox doesn't compile it.
        ClientEncoder encoder;
        std::string bytecode = Luau::compile(script, {}, {}, &encoder);
        std::string scriptName = "Script_" + randomString(12);

        //child thread avoids errors stopping main thread
        const auto L = rbx.lua_newthread(L_parent);

        //set permissions to be the same as game scripts
        std::uint64_t identity[4]{2, 0, 0, 0}; // identity 2
        std::uint64_t scriptReference[2]{};    // no associated Script
        std::uint64_t capabilityOverride[4]{}; // override disabled

        rbx.configureThread(L, identity, scriptReference, capabilityOverride);

        //load script bytecode into the stack
        if (rbx.luau_load(L, scriptName.c_str(), bytecode.c_str(), bytecode.size(), 0) != 0) {
            lua_error("luau_load", L, rbx);
            return false;
        };

        //more permissions
        auto top     = readPointer(reinterpret_cast<std::uintptr_t>(L) + 0x70); //top of lua stack
        auto closure = readPointer(top - 0x10);
        auto proto   = readPointer(closure + 0x18); //proto is compiled function created by luau_load

        rbx.setProtoCaps(reinterpret_cast<void*>(proto), &gameCapabilities);

        //resume runs the script
        const auto status = rbx.lua_resume(L, nullptr, 0);

        switch (status) {
            case 0: // LUA_OK
                break;
            case 1: // LUA_YIELD
                break;
            case 6: // LUA_BREAK.
                break;
            default:
                lua_error("lua_resume", L, rbx); // Keep formatter null-safe.
                return false;
        };

        return true;
    }
}