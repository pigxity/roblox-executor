#pragma once

#include <sys/types.h>
#include <sys/user.h>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using Address = std::uintptr_t;

void check(bool condition, const std::string message);

class RemoteProcess {
public:
    explicit RemoteProcess(pid_t pid);
    ~RemoteProcess();

    RemoteProcess(const RemoteProcess&) = delete;
    RemoteProcess& operator=(const RemoteProcess&) = delete;

    Address stack_pointer() const { return rsp_; }
    Address find_symbol(const std::string& name) const;
    Address call_remote(Address function, std::initializer_list<Address> args);
    long read_word(Address addr) const;
    void write_remote(Address addr, const void* buffer, std::size_t size);
    std::string read_remote_string(Address address) const;

private:
    void write_word(Address addr, long value);
    void patch(Address addr, long value);

    pid_t pid_;
    user_regs_struct saved_{};
    Address rsp_{};
    std::vector<std::pair<Address, long>> original_;
};
