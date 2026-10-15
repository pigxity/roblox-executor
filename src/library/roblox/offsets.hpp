#pragma once
#include <cstdint>

using Address = std::uintptr_t;
using Offset = std::uintptr_t;

namespace roblox {
    struct WaitingHybridScriptsJob;
    struct ScriptContext;
    struct lua_State;

    struct RobloxFunctions {
        using LuauLoad = int (*)(roblox::lua_State*, const char*, const char*, size_t, int);
        using LuaResume = int (*)(roblox::lua_State*, roblox::lua_State*, int);
        using LuaToLString = const char* (*)(roblox::lua_State*, int, size_t*);
        using LuaNewThread = roblox::lua_State* (*)(roblox::lua_State*);
        using ConfigureThread = void (*)(roblox::lua_State*, const void*, const void*, const void*);
        using SetProtoCaps = void (*)(void*, const std::uint64_t*);
        using EmitMessage = void (*)(std::uint32_t, const char*, int, void*, void*);

        Address WaitingHybridScriptsJob_Step;
        Address CheckLuauBytecodeSignature;

        LuauLoad luau_load;
        LuaResume lua_resume;
        LuaToLString lua_tolstring;
        LuaNewThread lua_newthread;
        ConfigureThread configureThread;
        SetProtoCaps setProtoCaps;
        EmitMessage emitMessage;

        explicit RobloxFunctions(Address base)
          : WaitingHybridScriptsJob_Step(base + 0x027FB408),
            CheckLuauBytecodeSignature(base + 0x02754BB8),
            luau_load(reinterpret_cast<LuauLoad>(base + 0x027547F2)),
            lua_resume(reinterpret_cast<LuaResume>(base + 0x027590A2)),
            lua_tolstring(reinterpret_cast<LuaToLString>(base + 0x02755B34)),
            lua_newthread(reinterpret_cast<LuaNewThread>(base + 0x02752147)),
            configureThread(reinterpret_cast<ConfigureThread>(base + 0x027527FC)),
            setProtoCaps(reinterpret_cast<SetProtoCaps>(base + 0x043BC069)),
            emitMessage(reinterpret_cast<EmitMessage>(base + 0x068A2086)) {}

        RobloxFunctions() = default;
    };

    namespace offsets {
        namespace WaitingHybridScriptsJob {
            constexpr Offset ScriptContext = 0x1A8;
        }
        namespace ScriptContext {
            constexpr Offset lua_State = 0x470;
        }
    }

    inline lua_State* getLuaState(ScriptContext* context) {
        auto address = reinterpret_cast<std::uintptr_t>(context) + offsets::ScriptContext::lua_State;
        auto words = reinterpret_cast<const std::uint32_t*>(address);
        auto key = static_cast<std::uint32_t>(address);

        auto low  = std::uint32_t(words[0] - key);
        auto high = std::uint32_t(words[1] - key);

        return reinterpret_cast<lua_State*>((std::uint64_t(high) << 32) | low);
    }
}