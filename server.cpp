#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <cstring>
#pragma comment(lib, "ws2_32.lib")   // MSVC only; MinGW needs -lws2_32

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == INVALID_SOCKET) {
        std::cerr << "socket: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&val, sizeof(val));

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // 127.0.0.1 only

    if (bind(fd, (const sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "bind: " << WSAGetLastError() << "\n";
        closesocket(fd);
        WSACleanup();
        return 1;
    }

    if (listen(fd, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "listen: " << WSAGetLastError() << "\n";
        closesocket(fd);
        WSACleanup();
        return 1;
    }

    std::cout << "Listening on 127.0.0.1:1234...\n";

    while (true) {
        SOCKET connfd = accept(fd, nullptr, nullptr);
        if (connfd == INVALID_SOCKET) {
            std::cerr << "accept: " << WSAGetLastError() << "\n";
            continue;                    // keep serving
        }

        char rbuf[64] = {};
        int n = recv(connfd, rbuf, sizeof(rbuf) - 1, 0);

        if (n == SOCKET_ERROR) {
            std::cerr << "recv: " << WSAGetLastError() << "\n";
        } else if (n == 0) {
            std::cout << "(client disconnected)\n";
        } else {
            std::cout << "client says: " << rbuf << "\n";
            const char wbuf[] = "Hello World";
            send(connfd, wbuf, (int)strlen(wbuf), 0);   // no trailing NUL
        }

        closesocket(connfd);             // close this client's socket
    }

    closesocket(fd);
    WSACleanup();
}