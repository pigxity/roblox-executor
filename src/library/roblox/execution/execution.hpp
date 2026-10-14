#include <string>
#include <lua.h>

namespace execution {
    bool execute(lua_State* lua_State, std::string script);
}