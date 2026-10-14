#pragma once

#include <sys/types.h>
#include <sys/user.h>
#include <cstdint>
#include <initializer_list>
#include <string>

using Address = std::uintptr_t;

void check(bool condition, const std::string message);

namespace remote {
    long read_word(pid_t pid, Address addr);
    void write_word(pid_t pid, Address addr, long value);

    Address call_remote(
        pid_t pid,
        const user_regs_struct& saved,
        Address function,
        Address rsp,
        std::initializer_list<Address> args
    );

    std::string read_remote_string(pid_t pid, Address address);
}