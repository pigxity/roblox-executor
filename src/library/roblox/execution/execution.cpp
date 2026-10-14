#include "execution.hpp"

#include <lua.h>
#include <lualib.h>
#include <luacode.h>

#include <string>
#include <cstdlib>
#include <iostream>

static void error(lua_State* L) {
    std::cerr << lua_tostring(L, -1) << '\n';
    lua_pop(L, 1);
}

static bool check(bool status, lua_State* L) {
    if (status != LUA_OK) {
        error(L);
        return false;
    }
    return true;
}

namespace execution {
    bool execute(lua_State* L, std::string script) {
        std::string source = "print(\"Hello World\")";
        
        size_t bytecodeSize = 0;

        char* bytecode = luau_compile(
            source.data(),
            source.size(),
            nullptr,
            &bytecodeSize
        );
       
        int status = luau_load(L, "testScript1", bytecode, bytecodeSize, 0);
        free(bytecode);

        if (!check(status, L))
            return false;
        
        return true;
        
        return check(lua_pcall(L, 0, 0, 0), L);
    }
}