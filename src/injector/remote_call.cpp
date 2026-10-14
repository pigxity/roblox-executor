#include <initializer_list>
#include <array>
#include <csignal>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "remote_call.hpp"

using Address = std::uintptr_t;

void check(bool ok, const std::string message) {
    if (!ok) {
        std::cerr << message << ": "
                  << (errno ? std::strerror(errno) : "unexpected result") << '\n';
        std::exit(1);
    }
}

namespace remote {
    long read_word(pid_t pid, Address addr) {
        errno = 0;
        const auto value = ptrace(PTRACE_PEEKDATA, pid, reinterpret_cast<void*>(addr), nullptr);
        check(errno == 0, "peekdata");
        return value;
    }

    void write_word(pid_t pid, Address addr, long value) {
        check(ptrace(PTRACE_POKEDATA, pid, reinterpret_cast<void*>(addr),
                    reinterpret_cast<void*>(static_cast<Address>(value))) != -1, "pokedata");
    }

    
    Address call_remote(pid_t pid, const user_regs_struct& saved, Address function, Address rsp, std::initializer_list<Address> args) {
        check(args.size() <= 6, "too many arguments");

        // intentionally trigger SIGSEGV (todo: write int3 for the return address for a breakpoint)
        const auto old_return = read_word(pid, rsp);
        write_word(pid, rsp, 0);

        auto regs = saved;
        regs.rip = function; // next instruction is target function
        regs.rsp = rsp;      // stack pointer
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
        check(ptrace(PTRACE_SETREGS, pid, nullptr, &regs) != -1, "setregs");
        check(ptrace(PTRACE_CONT, pid, nullptr, nullptr) != -1, "continue");

        int status{};
        check(waitpid(pid, &status, 0) == pid && WIFSTOPPED(status), "waitpid");

        //check regs again
        check(ptrace(PTRACE_GETREGS, pid, nullptr, &regs) != -1, "getregs");

        const bool returned = WSTOPSIG(status) == SIGSEGV && regs.rip == 0;
        const auto result = regs.rax; // return value

        //restore original state
        write_word(pid, rsp, old_return);
        check(returned, "unexpected stop before SIGSEGV");
        check(ptrace(PTRACE_SETREGS, pid, nullptr, &saved) != -1, "restore registers");

        return result;
    }

    std::string read_remote_string(pid_t pid, Address address) {
        if (!address)
            return "(no error message)";

        std::string result;

        for (std::size_t i = 0; i < 4096; i += sizeof(long)) {
            const long word = remote::read_word(pid, address + i);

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
}