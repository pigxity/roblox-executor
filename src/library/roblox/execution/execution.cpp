#include "execution.hpp"
#include "../offsets.hpp"

#include <Luau/Compiler.h>
#include <string>
#include <cstdlib>
#include <iostream>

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

namespace execution {
    bool execute(Address base, roblox::lua_State* L, std::string script) {
        // compile it with open source luau as roblox doesn't compile it.
        ClientEncoder encoder;
        std::string bytecode = Luau::compile(script, {}, {}, &encoder);
        std::string scriptName = "Script_" + randomString(12);

        const auto rbx_luau_load = reinterpret_cast<LuauLoad>(base + roblox::functions::luau_load);
        
        if (rbx_luau_load(L, scriptName.c_str(), bytecode.c_str(), bytecode.size(), 0) != 0) {
            std::cerr << "luau_load failed\n";
            return false;
        };

        const auto rbx_lua_resume = reinterpret_cast<LuaResume>(base + roblox::functions::luau_resume);

        if (rbx_lua_resume(L, nullptr, 0) != 0) {
            std::cerr << "luau_resume failed\n";
            return false;
        };

        return true;
    }
}