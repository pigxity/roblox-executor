#pragma once
#include <cstdint>
#include <array>

using Address = std::uintptr_t;
using Offset = std::uintptr_t;

namespace roblox {
    struct WaitingHybridScriptsJob;
    struct ScriptContext;
    struct lua_State;

    using ProtectedCallback = void (*)(lua_State* L, void* userdata);

    struct RobloxFunctions {
        using LuauLoad = int (*)(roblox::lua_State*, const char*, const char*, size_t, int);
        using LuaToLString = const char* (*)(roblox::lua_State*, int, size_t*);
        using LuaNewThread = roblox::lua_State* (*)(roblox::lua_State*);
        using ConfigureThread = void (*)(roblox::lua_State*, const void*, const void*, const void*);
        using SetProtoCaps = void (*)(void*, const std::uint64_t*);
        using EmitMessage = void (*)(std::uint32_t, const char*, int, void*, void*);
        using TaskSpawn = int (*)(lua_State* L);
        using RawRunProtected = int (*)(lua_State* L, ProtectedCallback callback, void* userdata);

        Address WaitingHybridScriptsJob_Step;
        Address CheckLuauBytecodeSignature;

        LuauLoad luau_load;
        LuaToLString lua_tolstring;
        LuaNewThread lua_newthread;
        ConfigureThread configureThread;
        SetProtoCaps setProtoCaps;
        EmitMessage emitMessage;
        TaskSpawn taskSpawn;
        RawRunProtected rawRunProtected;

        explicit RobloxFunctions(Address base)
          : WaitingHybridScriptsJob_Step(base + 0x027FB408),
            CheckLuauBytecodeSignature(base + 0x02754BB8),
            luau_load(reinterpret_cast<LuauLoad>(base + 0x027547F2)),
            lua_tolstring(reinterpret_cast<LuaToLString>(base + 0x02755B34)),
            lua_newthread(reinterpret_cast<LuaNewThread>(base + 0x02752147)),
            configureThread(reinterpret_cast<ConfigureThread>(base + 0x027527FC)),
            setProtoCaps(reinterpret_cast<SetProtoCaps>(base + 0x043BC069)),
            emitMessage(reinterpret_cast<EmitMessage>(base + 0x068A2086)),
            taskSpawn(reinterpret_cast<TaskSpawn>(base + 0x027A8ADA)),
            rawRunProtected(reinterpret_cast<RawRunProtected>(base + 0x026F2B23)) {}

        RobloxFunctions() = default;

        void printError(std::string text) {
            //roblox accepts empty objects for the last two and always uses 4 for the third
            alignas(8) std::array<std::uint64_t, 2> sharedContext{};
            alignas(8) std::array<std::uint64_t, 3> metadataString{};
            emitMessage(3, text.c_str(), 4, sharedContext.data(), metadataString.data());
        }
    };

    namespace offsets {
        namespace WaitingHybridScriptsJob {
            constexpr Offset ScriptContext = 0x1A8;
            constexpr Offset DataModel = 0x188;
        }
        namespace DataModel {
            constexpr Offset PlaceId = 0x368;
        }
        namespace ScriptContext {
            constexpr Offset lua_State = 0x470;
        }
    }
}