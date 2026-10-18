#include "execution.hpp"
#include "../offsets.hpp"
#include "../utils.hpp"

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

    rbx.printError(text);
}

//identity 7
static constexpr std::uint64_t capabilities = 0x203FFFFFFFFFFF3F;

namespace execution {
    bool execute(roblox::RobloxFunctions rbx, roblox::lua_State* L_parent, std::string script) {
        // compile it with open source luau as roblox doesn't compile it.
        ClientEncoder encoder;
        std::string bytecode = Luau::compile(script, {}, {}, &encoder);
        std::string scriptName = "Script_" + randomString(12);

        //child thread avoids errors stopping main thread
        const auto L = rbx.lua_newthread(L_parent);

        //set permissions to identity 7 scripts
        std::uint64_t identity[4]{7, 0, 0, 0}; // identity 7
        std::uint64_t scriptReference[2]{};    // no associated Script
        std::uint64_t capabilityOverride[4]{capabilities, 0, 0, 1};

        rbx.configureThread(L, identity, scriptReference, capabilityOverride);

        //load script bytecode into the stack
        if (rbx.luau_load(L, scriptName.c_str(), bytecode.c_str(), bytecode.size(), 0) != 0) {
            lua_error("luau_load", L, rbx);
            return false;
        };

        //set proto caps
        auto top     = readPointer(reinterpret_cast<std::uintptr_t>(L) + 0x70); //top of lua stack
        auto closure = readPointer(top - 0x10);
        auto proto   = readPointer(closure + 0x18); //proto is compiled function created by luau_load

        rbx.setProtoCaps(reinterpret_cast<void*>(proto), &capabilities);

        //task.spawn creates the security scope required for id 7
        const int status = rbx.rawRunProtected(L,
            +[](roblox::lua_State* state, void* userdata) {
                (*static_cast<roblox::RobloxFunctions::TaskSpawn*>(userdata))(state);
            },
            &rbx.taskSpawn
        );

        //rawRunProtected returns errors to lua stack
        if (status != 0) {
            lua_error("task.spawn", L, rbx);
            return false;
        }

        return true;
    }
}