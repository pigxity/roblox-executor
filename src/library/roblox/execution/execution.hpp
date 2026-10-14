#include <string>
#include "../offsets.hpp"

namespace execution {
    bool execute(Address base, roblox::lua_State* L, std::string script);
}