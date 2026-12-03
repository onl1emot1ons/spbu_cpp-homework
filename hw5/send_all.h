#pragma once
#include <winsock2.h>
#include <algorithm>
#include <string>

// send может принять только часть байтов. Следующий вызов начинает с остатка.
inline bool send_all(SOCKET socket, const std::string& bytes) {
    std::size_t sent = 0;
    while (sent < bytes.size()) {
        const int chunk = static_cast<int>(std::min<std::size_t>(4096, bytes.size() - sent));
        const int count = send(socket, bytes.data() + sent, chunk, 0);
        if (count <= 0) return false;
        sent += count;
    }
    return true;
}
