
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
#include "remote_call.hpp"

using Address = std::uintptr_t;

//find dlopen in the target process through the injector's own dlopen
//todo: find symbol only through the target's memory
Address find_symbol(pid_t pid, std::string name) {
    auto* symbol = dlsym(RTLD_DEFAULT, name.c_str());
    
    Dl_info info{};
    const auto base = memory::find_lib("libc.so.6", pid);

    check(symbol && dladdr(symbol, &info) && base, 
        "could not find symbol: " + name);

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
    const auto remote_dlsym = find_symbol(pid, "dlsym");

    check(remote_dlopen != 0, "dlopen not found");
    check(remote_dlsym != 0, "dlsym not found");

    //attach to pid
    check(ptrace(PTRACE_ATTACH, pid, nullptr, nullptr) != -1, "attach");

    //wait until it stopped
    int status{};
    check(waitpid(pid, &status, 0) == pid && WIFSTOPPED(status), "waitpid");

    //get registries
    user_regs_struct saved{};
    check(ptrace(PTRACE_GETREGS, pid, nullptr, &saved) != -1, "getregs");

    //arbitrary stack data
    const Address rsp = ((saved.rsp - 2048) & ~Address{15}) - 8;
    const Address remote_path = rsp + 256;

    std::vector<std::pair<Address, long>> original;

    //wrapper of write that stores changed memory for restore
    const auto patch = [&](Address addr, long value) {
        original.emplace_back(addr, remote::read_word(pid, addr));
        remote::write_word(pid, addr, value);
    };

    const auto write_remote = [&](Address addr, const void* buffer, std::size_t size) {
        for (std::size_t i = 0; i < size; i += sizeof(long)) {
            auto word = remote::read_word(pid, addr + i);

            std::memcpy(
                &word,
                static_cast<const char*>(buffer) + i,
                std::min(sizeof(long), size - i)
            );

            patch(addr + i, word);
        }
    };

    //copy the filename for dlopen to the target process
    write_remote(remote_path, path.c_str(), path.size() + 1);

    //check without loading the library
    const auto existing = remote::call_remote(
        pid, saved, remote_dlopen, rsp,
        {remote_path, RTLD_NOW | RTLD_NOLOAD}
    );

    Address handle{};

    if (existing) {
        std::cout << "Library already loaded\n";

        //call main() function in library
        constexpr char symbol[] = "run";
        write_remote(remote_path, symbol, sizeof(symbol));
        
        const auto remote_run = remote::call_remote(
            pid, saved, remote_dlsym, rsp, {existing, remote_path}
        );

        check(remote_run != 0, "run not found");
        remote::call_remote(pid, saved, remote_run, rsp, {});

        handle = existing;
    } else {
        handle = remote::call_remote(
            pid, saved, remote_dlopen, rsp,
            {remote_path, RTLD_NOW}
        );

        check(handle != 0, "dlopen failed");
        std::cout << "Library loaded\n";
    }

    //restore original state
    for (const auto& [address, value] : std::views::reverse(original))
        remote::write_word(pid, address, value);

    check(ptrace(PTRACE_DETACH, pid, nullptr, nullptr) != -1, "detach");

    std::cout << "dlopen handle: " << handle << '\n';
    return handle ? 0 : 1;
}