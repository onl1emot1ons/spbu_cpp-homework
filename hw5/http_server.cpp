#include "send_all.h"
#include "site_path.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

void reply(SOCKET client, const fs::path& root) { // сокет браузера и путь к странице
    std::string request;
    char buffer[4096];
    while (request.find("\r\n\r\n") == std::string::npos) {  // Пустая строка завершает заголовки GET.
        const int count = recv(client, buffer, sizeof(buffer), 0);
        if (count <= 0) return;
        request.append(buffer, count);
    }
    std::istringstream first_line(request.substr(0, request.find("\r\n")));
    std::string method, target, version;
    if (!(first_line >> method >> target >> version) || method != "GET") return;

    const fs::path path = site_file(root, target);
    std::ifstream file(path, std::ios::binary);
    const bool found = file.is_open();
    if (!found) file.open(site_file(root, "/404.html"), std::ios::binary);
    std::ostringstream contents;
    contents << file.rdbuf();  // Копируем байты файла, включая возможные нулевые байты.
    const std::string body = contents.str();
    const std::string status = found ? "200 OK" : "404 Not Found";
    const std::string type = !found || path.extension() == ".html" ? "text/html; charset=utf-8" : "application/octet-stream";
    const std::string header = "HTTP/1.1 " + status + "\r\nContent-Type: " + type +
        "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
    if (send_all(client, header)) send_all(client, body);
}

int main(int argc, char* argv[]) {
    std::error_code ec;
    if (argc != 2 || !fs::is_directory(argv[1], ec)) {
        std::cerr << "Usage: http_server <site directory>\n";
        return 1;
    }
    const fs::path root = fs::canonical(argv[1], ec);
    if (ec) return 1;

    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;

    const SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{};
    address.sin_family = AF_INET; // ipv4
    address.sin_port = htons(80); // 16-битный номер порта
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // 127.0.0.1, доступ с этого компьютера.
    if (bind(server, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0 &&
        listen(server, SOMAXCONN) == 0) {  // Занимаем порт и начинаем слушать.
        std::cout << "Listening on http://127.0.0.1:80/\n" << std::flush;
        while (true) {
            const SOCKET client = accept(server, nullptr, nullptr);  // Новый сокет для одного браузера.
            if (client == INVALID_SOCKET) {
                if (WSAGetLastError() == WSAECONNRESET) continue; //соединение сбросилось, возвращаемся к ассепт
                break;
            }
            std::thread([client, root] {
                reply(client, root);
                closesocket(client);
            }).detach();  // Основной поток сразу возвращается к accept.
        }
    }
    std::cerr << "Server socket error: " << WSAGetLastError() << '\n';
    closesocket(server);
    WSACleanup();
    return 1;
}
