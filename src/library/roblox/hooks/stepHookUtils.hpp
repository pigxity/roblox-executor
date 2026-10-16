#include "../execution/execution.hpp"
#include "../../messages.hpp"
#include "../utils.hpp"

namespace hooks {
    inline int getPlaceId(roblox::WaitingHybridScriptsJob* job) {
        const auto dataModel = readPointer(reinterpret_cast<Address>(job) + roblox::offsets::WaitingHybridScriptsJob::DataModel);
        return readPointer(dataModel + roblox::offsets::DataModel::PlaceId);
    }

    inline void executeFromJob(roblox::RobloxFunctions rbx, roblox::WaitingHybridScriptsJob* job, std::string message) {
        //obtain lua_State
        auto context = *reinterpret_cast<roblox::ScriptContext**>(
            reinterpret_cast<Address>(job) + roblox::offsets::WaitingHybridScriptsJob::ScriptContext
        );

        auto lua_State = roblox::getLuaState(context);
        if (!lua_State) {
            std::cerr << "lua_State not found at " << lua_State << "\n";
        }

        execution::execute(rbx, lua_State, message);
    }
}