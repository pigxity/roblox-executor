#include <cstdint>
#include <string>
#include <unistd.h>

namespace memory {
    uintptr_t find_lib(const std::string& library, pid_t pid = getpid());
    uintptr_t rebase(const std::string& library, uintptr_t offset);
}