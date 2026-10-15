#include <cstdint>
#include <iostream>
#include <thread>
#include <httplib.h>

#include "memory.hpp"
#include "roblox/hooks.hpp"
#include "messages.hpp"

constexpr std::string ADDRESS = "127.0.0.1";
constexpr int PORT = 21523;

void start_http() {
    httplib::Server server;

    server.Post("/", [](const auto& req, auto& res) {
        {
            std::lock_guard<std::mutex> lock(messages::messagesMutex);
            //std::cout << "Received: " << req.body << std::endl;
            messages::messages.push(req.body);
        }

        res.status = 202;
    });

    std::cout << "HTTP server listening at http://" << ADDRESS << ":" << PORT << "\n";
    server.listen(ADDRESS, PORT);
}

extern "C" void run() {
    std::cout << "Checking for libroblox.so\n";
    uintptr_t base = memory::find_lib("libroblox.so");
    
    if (!base) {
        std::cerr << "libroblox.so not loaded in current process.\n";
        return;
    }

    std::cout << "Starting HTTP server thread\n";
    std::thread(start_http).detach();

    std::cout << "Found libroblox.so: " << base << "\n";
    hooks::init(base);
}

__attribute__((constructor))
static void load() {
    run();
}