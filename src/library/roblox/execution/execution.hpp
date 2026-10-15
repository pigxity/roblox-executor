#include <string>
#include "../offsets.hpp"

namespace execution {
    bool execute(roblox::RobloxFunctions base, roblox::lua_State* L, std::string script);
}