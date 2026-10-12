#include <cstdint>
#include <iostream>
#include "memory.hpp"

extern "C" void run() {
    std::cout << "Checking for libroblox.so\n";
    uintptr_t base = memory::find_lib("libroblox.so");
    
    if (!base) {
        std::cerr << "libroblox.so not loaded in current process.";
        return;
    }

    std::cout << "Found libroblox.so: " << base << "\n";
}

__attribute__((constructor))
static void load() {
    run();
}