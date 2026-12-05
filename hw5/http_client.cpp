#include "send_all.h"
#include <ws2tcpip.h>
#include <iostream>

int main() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;

    addrinfo hints{};
    hints.ai_family = AF_INET; //ip4
    hints.ai_socktype = SOCK_STREAM; //потоковый сокет
    addrinfo* addresses = nullptr;
    if (getaddrinfo("example.com", "80", &hints, &addresses) != 0) {
        std::cerr << "Cannot find the IPv4 address of example.com\n";
        WSACleanup();
        return 1;
    }

    // Берём первый IPv4-адрес и пробуем подключиться один раз.
    const SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); //Создаём IPv4 сокет для потока TCP
    const bool connected = client != INVALID_SOCKET &&
        connect(client, addresses->ai_addr, static_cast<int>(addresses->ai_addrlen)) == 0; //сокет, айпи и порт, размер структуры
    if (connected) {
        char ip[INET_ADDRSTRLEN]{}; //буфер адреса
        if (getnameinfo(addresses->ai_addr, static_cast<int>(addresses->ai_addrlen),
                        ip, sizeof(ip), nullptr, 0, NI_NUMERICHOST) == 0) {
            std::cout << "example.com -> " << ip << '\n';
        }
    }
    freeaddrinfo(addresses); //освобождает память, которую getaddrinfo выделила для списка адресов example.com

    const std::string request = "GET /index.html HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n";
    bool ok = false;
    if (connected && send_all(client, request)) {
        char buffer[4096];
        int count;
        while ((count = recv(client, buffer, sizeof(buffer), 0)) > 0)
            std::cout.write(buffer, count);  // Печатаем ровно полученные байты.
        ok = (count == 0);  // Сервер завершил передачу.
    }

    if (client != INVALID_SOCKET) closesocket(client);

    if (!ok) std::cerr << "HTTP request failed\n";


    WSACleanup();
    return ok ? 0 : 1;
}
