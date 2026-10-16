#pragma once

#include <queue>
#include <mutex>
#include <string>

namespace messages {
    inline std::queue<std::string> messages;
    inline std::mutex messagesMutex;

    inline std::optional<std::string> getMessage() {
        std::string msg;

        {
            std::lock_guard<std::mutex> lock(messagesMutex);

            if (messages.empty())
                return std::nullopt;

            msg = std::move(messages.front());
            messages.pop();
        }

        return msg;
    }
    
    inline void sendMessage(std::string text) {
        {
            std::lock_guard<std::mutex> lock(messages::messagesMutex);
            messages::messages.push(text);
        }
    }
}