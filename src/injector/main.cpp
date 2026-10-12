
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <dlfcn.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "memory.hpp"

using Address = std::uintptr_t;

[[noreturn]] void fail(std::string_view message) {
    std::cerr << message << ": " << std::strerror(errno) << '\n';
    std::exit(1);
}

//find dlopen in the target process through the injector's own dlopen
//todo: find symbol only through the target's memory
Address find_symbol(pid_t pid, std::string name) {
    auto* symbol = dlsym(RTLD_DEFAULT, name.c_str());
    
    Dl_info info{};
    const auto base = memory::find_lib("libc.so.6", pid);

    if (!symbol || !dladdr(symbol, &info) || !base) 
        fail("could not find symbol: " + name);

    return base + reinterpret_cast<Address>(symbol) - reinterpret_cast<Address>(info.dli_fbase);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <PID>\n";
        return 1;
    }

    const auto pid = static_cast<pid_t>(std::stoi(argv[1]));
    const auto path = std::filesystem::canonical(
        std::filesystem::read_symlink("/proc/self/exe").parent_path() / "libpayload.so"
    ).string();

    const auto remote_dlopen = find_symbol(pid, "dlopen");

    //attach to pid
    if (ptrace(PTRACE_ATTACH, pid, nullptr, nullptr) == -1)
        fail("attach");

    //wait until it stopped
    int status{};
    if (waitpid(pid, &status, 0) != pid || !WIFSTOPPED(status))
        fail("waitpid");

    //get registries
    user_regs_struct saved{}, regs{};
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &saved) == -1)
        fail("getregs");

    const auto read = [&](Address addr) {
        errno = 0;
        auto value = ptrace(PTRACE_PEEKDATA, pid, reinterpret_cast<void*>(addr), nullptr);
        if (errno) fail("peekdata");
        return value;
    };

    const auto write = [&](Address addr, long value) {
        if (ptrace(PTRACE_POKEDATA, pid,
                   reinterpret_cast<void*>(addr),
                   reinterpret_cast<void*>(static_cast<Address>(value))) == -1)
            fail("pokedata");
    };

    std::vector<std::pair<Address, long>> original;

    //wrapper of write that stores changed memory for restore
    const auto patch = [&](Address addr, long value) {
        original.emplace_back(addr, read(addr));
        write(addr, value);
    };

    const Address rsp = ((saved.rsp - 2048) & ~Address{15}) - 8;
    const Address remote_path = rsp + 256;

    //copy the filename for dlopen to the target process
    for (std::size_t i = 0; i <= path.size(); i += sizeof(long)) {
        auto word = read(remote_path + i);
        
        std::memcpy(
            &word, 
            path.c_str() + i, 
            std::min(sizeof(long), path.size() + 1 - i)
        );
        
        patch(remote_path + i, word);
    }

    patch(rsp, 0); // intentionally cause SIGSEGV as a breakpoint (bad idea)

    regs = saved;

    regs.rip = remote_dlopen;   // next instruction is dlopen
    regs.rsp = rsp;             // stack pointer
    regs.rdi = remote_path;     // first argument = filename
    regs.rsi = RTLD_NOW;        // second argument = flags
    regs.orig_rax = -1;

    //apply registers and resumes process
    if (ptrace(PTRACE_SETREGS, pid, nullptr, &regs) == -1 ||
        ptrace(PTRACE_CONT, pid, nullptr, nullptr) == -1)
        fail("resume");

    if (waitpid(pid, &status, 0) != pid || !WIFSTOPPED(status))
        fail("waitpid");

    //check regs again
    if (ptrace(PTRACE_GETREGS, pid, nullptr, &regs) == -1)
        fail("getregs");

    const bool returned = WSTOPSIG(status) == SIGSEGV && regs.rip == 0;
    const auto handle = regs.rax; // return value

    //restore original state
    for (const auto& [address, value] : std::views::reverse(original))
        write(address, value);

    if (ptrace(PTRACE_SETREGS, pid, nullptr, &saved) == -1 || ptrace(PTRACE_DETACH, pid, nullptr, nullptr) == -1)
        fail("restore");

    std::cout << "dlopen handle: " << handle << '\n';

    return returned && handle ? 0 : 1;
}
