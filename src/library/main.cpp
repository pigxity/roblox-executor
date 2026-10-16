#include <cstdint>
#include <iostream>
#include <thread>
#include <httplib.h>
#include <fstream>

#include "memory.hpp"
#include "roblox/hooks/hooks.hpp"
#include "messages.hpp"

constexpr std::string ADDRESS = "127.0.0.1";
constexpr int PORT = 21523;

void start_http() {
    httplib::Server server;

    server.Post("/run-text", [](const auto& req, auto& res) {
        messages::sendMessage(req.body);
        res.status = 202;
    });

    server.Post("/run-file", [](const auto& req, auto& res) {
        std::ifstream file(req.body);
        if (!file) {
            res.body = "Filepath not found";
            res.status = 400;
            return;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        messages::sendMessage(buffer.str());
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