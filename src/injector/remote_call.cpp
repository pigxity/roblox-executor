#include "remote_call.hpp"
#include "memory.hpp"

#include <sys/ptrace.h>
#include <sys/wait.h>
#include <dlfcn.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <ranges>

void check(bool ok, const std::string message) {
    if (!ok) {
        std::cerr << message << ": "
                  << (errno ? std::strerror(errno) : "unexpected result") << '\n';
        std::exit(1);
    }
}

//find dlopen in the target process through the injector's own dlopen
//todo: find symbol only through the target's memory
Address RemoteProcess::find_symbol(const std::string& name) const {
    auto* symbol = dlsym(RTLD_DEFAULT, name.c_str());

    Dl_info info{};
    const auto base = memory::find_lib("libc.so.6", pid_);

    check(symbol && dladdr(symbol, &info) && base,
        "could not find symbol: " + name);

    return base + reinterpret_cast<Address>(symbol) - reinterpret_cast<Address>(info.dli_fbase);
}

RemoteProcess::RemoteProcess(pid_t pid) : pid_(pid) {
    //attach to pid
    check(ptrace(PTRACE_ATTACH, pid_, nullptr, nullptr) != -1, "attach");

    //wait until it stopped
    int status{};
    check(waitpid(pid_, &status, 0) == pid_ && WIFSTOPPED(status), "waitpid");

    //get registries
    check(ptrace(PTRACE_GETREGS, pid_, nullptr, &saved_) != -1, "getregs");

    //arbitrary stack data
    rsp_ = ((saved_.rsp - 2048) & ~Address{15}) - 8;
}

RemoteProcess::~RemoteProcess() {
    //restore original state
    for (const auto& [address, value] : std::views::reverse(original_))
        write_word(address, value);

    check(ptrace(PTRACE_DETACH, pid_, nullptr, nullptr) != -1, "detach");
}

//wrapper of write that stores changed memory for restore
void RemoteProcess::patch(Address addr, long value) {
    original_.emplace_back(addr, read_word(addr));
    write_word(addr, value);
}

void RemoteProcess::write_remote(Address addr, const void* buffer, std::size_t size) {
    for (std::size_t i = 0; i < size; i += sizeof(long)) {
        auto word = read_word(addr + i);
        std::memcpy(&word, static_cast<const char*>(buffer) + i,
                    std::min(sizeof(long), size - i));
        patch(addr + i, word);
    }
}

long RemoteProcess::read_word(Address addr) const {
    errno = 0;
    const auto value = ptrace(PTRACE_PEEKDATA, pid_, reinterpret_cast<void*>(addr), nullptr);
    check(errno == 0, "peekdata");
    return value;
}

void RemoteProcess::write_word(Address addr, long value) {
    check(ptrace(PTRACE_POKEDATA, pid_, reinterpret_cast<void*>(addr),
                reinterpret_cast<void*>(static_cast<Address>(value))) != -1, "pokedata");
}

Address RemoteProcess::call_remote(Address function, std::initializer_list<Address> args) {
    check(args.size() <= 6, "too many arguments");

    // intentionally trigger SIGSEGV (todo: write int3 for the return address for a breakpoint)
    const auto old_return = read_word(rsp_);
    write_word(rsp_, 0);

    auto regs = saved_;
    regs.rip = function; // next instruction is target function
    regs.rsp = rsp_;     // stack pointer
    regs.orig_rax = -1;

    const auto slots = std::array{
        &user_regs_struct::rdi, &user_regs_struct::rsi,
        &user_regs_struct::rdx, &user_regs_struct::rcx,
        &user_regs_struct::r8,  &user_regs_struct::r9
    };

    std::size_t i = 0;
    for (auto arg : args)
        regs.*slots[i++] = arg;

    //apply registers and resumes process
    check(ptrace(PTRACE_SETREGS, pid_, nullptr, &regs) != -1, "setregs");
    check(ptrace(PTRACE_CONT, pid_, nullptr, nullptr) != -1, "continue");

    int status{};
    check(waitpid(pid_, &status, 0) == pid_ && WIFSTOPPED(status), "waitpid");

    //check regs again
    check(ptrace(PTRACE_GETREGS, pid_, nullptr, &regs) != -1, "getregs");

    const bool returned = WSTOPSIG(status) == SIGSEGV && regs.rip == 0;
    const auto result = regs.rax; // return value

    //restore original state
    write_word(rsp_, old_return);
    check(returned, "unexpected stop before SIGSEGV");
    check(ptrace(PTRACE_SETREGS, pid_, nullptr, &saved_) != -1, "restore registers");

    return result;
}

std::string RemoteProcess::read_remote_string(Address address) const {
    if (!address)
        return "(no error message)";

    std::string result;

    for (std::size_t i = 0; i < 4096; i += sizeof(long)) {
        const long word = read_word(address + i);

        char bytes[sizeof(long)];
        std::memcpy(bytes, &word, sizeof(bytes));

        for (char c : bytes) {
            if (c == '\0')
                return result;

            result += c;
        }
    }

    return result + " [truncated]";
}
