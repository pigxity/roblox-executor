#include "memory.hpp"

#include <cstdio>
#include <fstream>
#include <string>
#include <sys/types.h>
#include <cstdint>

namespace memory {
    uintptr_t find_lib(const std::string& library, pid_t pid) {
        std::ifstream maps("/proc/" + std::to_string(pid) + "/maps");
        std::string line;
        uintptr_t start, end, offset;

        while (std::getline(maps, line)) {
            if (line.find(library) != std::string::npos && 
                std::sscanf(line.c_str(), "%lx-%lx %*s %lx", &start, &end, &offset) == 3 && 
                offset == 0
            ) return start;
        }

        return 0;
    }

    uintptr_t rebase(const std::string& library, uintptr_t offset) {
        return find_lib(library) + offset;
    }
}