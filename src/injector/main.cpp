#include <dlfcn.h>

#include <filesystem>
#include <iostream>
#include <string>

#include "remote_call.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <PID>\n";
        return 1;
    }

    const auto pid = static_cast<pid_t>(std::stoi(argv[1]));
    const auto path = std::filesystem::canonical(
        std::filesystem::read_symlink("/proc/self/exe").parent_path() / "libpayload.so"
    ).string();

    Address handle{};
    {
        RemoteProcess process(pid);

        const auto remote_dlopen = process.find_symbol("dlopen");
        const auto remote_dlerror = process.find_symbol("dlerror");
        
        const Address remote_path = process.stack_pointer() + 256;

        //copy the filename for dlopen to the target process
        process.write_remote(remote_path, path.c_str(), path.size() + 1);

        //load shared object
        handle = process.call_remote(remote_dlopen, {remote_path, RTLD_NOW});
        if (!handle) {
            const Address error_ptr = process.call_remote(remote_dlerror, {});
            std::cerr << "dlopen failed: " << process.read_remote_string(error_ptr) << '\n';
        }
    }

    check(handle != 0, "dlopen failed");
    std::cout << "Library loaded\n";
    std::cout << "dlopen handle: " << handle << '\n';
    return handle ? 0 : 1;
}
