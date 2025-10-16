#include <iostream>
#include <string>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8080

std::string urlDecode(const std::string &src) {
    std::string ret;
    char ch;
    int i, ii;
    for (i = 0; i < (int)src.length(); i++) {
        if (src[i] == '%') {
            sscanf(src.substr(i + 1, 2).c_str(), "%x", &ii);
            ch = static_cast<char>(ii);
            ret += ch;
            i += 2;
        } else if (src[i] == '+') {
            ret += ' ';
        } else {
            ret += src[i];
        }
    }
    return ret;
}

std::string htmlPage1() {
    return R"(
        <html>
        <body style="font-family: sans-serif; text-align: center; margin-top: 50px;">
            <h2>Введите имя пользователя</h2>
            <form action="/hello" method="GET">
                <input type="text" name="name" placeholder="Ваше имя" required>
                <br><br>
                <button type="submit">Перейти</button>
            </form>
        </body>
        </html>
    )";
}

std::string htmlPage2(const std::string& name) {
    std::ostringstream oss;
    oss << R"(
        <html>
        <body style="font-family: sans-serif; text-align: center; margin-top: 50px;">
            <h2>Привет, )" << name << R"(!</h2>
            <form action="/" method="GET">
                <button type="submit">Назад</button>
            </form>
        </body>
        </html>
    )";
    return oss.str();
}

int main() {
    WSADATA wsaData;
    SOCKET server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[4096] = {0};

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Ошибка WSAStartup" << std::endl;
        return 1;
    }

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        std::cerr << "Ошибка socket()" << std::endl;
        WSACleanup();
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Ошибка bind()" << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    if (listen(server_fd, 3) == SOCKET_ERROR) {
        std::cerr << "Ошибка listen()" << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    std::cout << "Сервер запущен: http://localhost:" << PORT << std::endl;

    while (true) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (new_socket == INVALID_SOCKET) {
            std::cerr << "Ошибка accept()" << std::endl;
            continue;
        }

        int valread = recv(new_socket, buffer, sizeof(buffer), 0);
        if (valread <= 0) {
            closesocket(new_socket);
            continue;
        }

        std::string request(buffer);
        std::string response_body;
        std::string response_header;

        if (request.find("GET /hello") == 0) {
            size_t pos = request.find("name=");
            std::string name = "Гость";
            if (pos != std::string::npos) {
                size_t end = request.find(' ', pos);
                std::string param = request.substr(pos + 5, end - (pos + 5));
                name = urlDecode(param);
            }
            response_body = htmlPage2(name);
        } else {
            response_body = htmlPage1();
        }

        response_header = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Length: " + std::to_string(response_body.size()) + "\r\n\r\n";

        std::string full_response = response_header + response_body;
        send(new_socket, full_response.c_str(), (int)full_response.size(), 0);

        closesocket(new_socket);
        memset(buffer, 0, sizeof(buffer));
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}