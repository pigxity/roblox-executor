#pragma once
#include <cstdint>

using Address = std::uintptr_t;

namespace hooks {
    void init(Address base);
}