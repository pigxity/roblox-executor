#include "execution.hpp"
#include "../offsets.hpp"

#include <Luau/Compiler.h>
#include <string>
#include <cstdlib>
#include <iostream>
#include <cstring>

#include "utils.hpp"

using LuauLoad = int (*)(
    roblox::lua_State* L,
    const char* chunkname,
    const char* bytecode,
    size_t bytecodeSize,
    int env
);

using LuaResume = int (*)(
    roblox::lua_State* L,
    roblox::lua_State* from,
    int nargs
);

using LuaToLString  = const char* (*)(
    roblox::lua_State*, 
    int, 
    size_t*
);

using LuaNewThread = roblox::lua_State* (*)(
    roblox::lua_State* parent
);

using ConfigureThread = void (*)(
    roblox::lua_State*, const void*, const void*, const void*
);

static void lua_error(roblox::lua_State* L, LuaToLString lua_tolstring) {
    auto error = lua_tolstring(L, -1, nullptr);
    std::cerr << "[Script]: " << error << "\n";
}

static const std::uint64_t gameCapabilities = 0x003FFFFFFFFFFF00ULL;

static auto readPointer (std::uintptr_t address) {
    std::uintptr_t value;
    std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
    return value;
};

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

        if (rbx.luau_load(L, scriptName.c_str(), bytecode.c_str(), bytecode.size(), 0) != 0) {
            lua_error(L, rbx.lua_tolstring);
            return false;
        };

        //more permissions
        auto top     = readPointer(reinterpret_cast<std::uintptr_t>(L) + 0x70);
        auto closure = readPointer(top - 0x10);
        auto proto   = readPointer(closure + 0x18);

        rbx.setProtoCaps(reinterpret_cast<void*>(proto), &gameCapabilities);

        if (rbx.lua_resume(L, nullptr, 0) != 0) {
            lua_error(L, rbx.lua_tolstring);
            return false;
        };

        return true;
    }
}