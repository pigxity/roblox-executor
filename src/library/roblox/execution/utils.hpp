#include <algorithm>
#include <string>
#include <random>
#include <Luau/BytecodeBuilder.h>
#include <Luau/BytecodeUtils.h>

namespace execution {
    inline std::string randomString(size_t n) {
        static constexpr char chars[] =
            "abcdefghijklmnopqrstuvwxyz"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "0123456789";

        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<size_t> dist(0, sizeof(chars) - 2);

        std::string s(n, '\0');
        std::generate(s.begin(), s.end(), [&] {
            return chars[dist(rng)];
        });
        return s;
    }

    // roblox requires bytecode to be multiplied by 227 for some reason
    class ClientEncoder : public Luau::BytecodeEncoder {
    public:
        void encode(uint32_t* code, size_t count) override {
            for (size_t i = 0; i < count;) {
                auto op = LuauOpcode(code[i] & 0xFF);
                size_t length = Luau::getOpLength(op);
                
                code[i] = (code[i] & 0xFFFFFF00u) 
                    | uint8_t(unsigned(op) * 227u);

                i += length;
            }
        }
    };
}