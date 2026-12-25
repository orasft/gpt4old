#pragma once

#include <string>
#include <functional>
#include <map>
#include <vector>
#include <atomic>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using socket_t = SOCKET;
#define INVALID_SOCK INVALID_SOCKET
#define CLOSE_SOCK closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
using socket_t = int;
#define INVALID_SOCK (-1)
#define CLOSE_SOCK close
#endif

class MiniHttpServer {
public:
    using Handler = std::function<std::string(const std::string& path, const std::map<std::string, std::string>& headers, const std::string& body)>;

    MiniHttpServer() = default;
    ~MiniHttpServer() { stop(); }

    bool start(int port, Handler handler) {
        handler_ = std::move(handler);
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif
        sock_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock_ == INVALID_SOCK) return false;

        int opt = 1;
        setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons((u_short)port);

        if (bind(sock_, (sockaddr*)&addr, sizeof(addr)) != 0) {
            CLOSE_SOCK(sock_);
            return false;
        }
        if (listen(sock_, 16) != 0) {
            CLOSE_SOCK(sock_);
            return false;
        }

        running_ = true;
        accept_thread_ = std::thread([this]() { accept_loop(); });
        return true;
    }

    void stop() {
        if (!running_) return;
        running_ = false;
        if (sock_ != INVALID_SOCK) {
            CLOSE_SOCK(sock_);
            sock_ = INVALID_SOCK;
        }
        if (accept_thread_.joinable()) accept_thread_.join();
#ifdef _WIN32
        WSACleanup();
#endif
    }

    bool is_running() const { return running_; }

private:
    void accept_loop() {
        while (running_) {
            sockaddr_in client{};
            socklen_t len = sizeof(client);
            socket_t client_sock = accept(sock_, (sockaddr*)&client, &len);
            if (client_sock == INVALID_SOCK) {
                if (running_) continue;
                break;
            }
            std::thread([this, client_sock]() { handle_client(client_sock); }).detach();
        }
    }

    void handle_client(socket_t client_sock) {
        char buffer[8192];
        std::string request;
        int total = 0;
        while (true) {
            int n = recv(client_sock, buffer + total, sizeof(buffer) - total - 1, 0);
            if (n <= 0) break;
            total += n;
            buffer[total] = '\0';
            request.assign(buffer, total);
            std::string lower;
            for (char c : request) lower += (char)tolower(c);
            size_t header_end = lower.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                size_t content_length = 0;
                size_t cl_pos = lower.find("content-length:");
                if (cl_pos != std::string::npos) {
                    content_length = (size_t)atoi(request.c_str() + cl_pos + 15);
                }
                if (request.size() >= header_end + 4 + content_length) break;
            }
        }

        std::string method, path;
        size_t sp1 = request.find(' ');
        size_t sp2 = request.find(' ', sp1 + 1);
        if (sp1 != std::string::npos && sp2 != std::string::npos) {
            method = request.substr(0, sp1);
            path = request.substr(sp1 + 1, sp2 - sp1 - 1);
        }

        size_t header_end = request.find("\r\n\r\n");
        std::string body = header_end != std::string::npos ? request.substr(header_end + 4) : "";

        std::map<std::string, std::string> headers;
        size_t pos = request.find("\r\n");
        while (pos != std::string::npos && pos < header_end) {
            size_t next = request.find("\r\n", pos + 2);
            std::string line = request.substr(pos + 2, next - pos - 2);
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(0, colon);
                std::string val = line.substr(colon + 1);
                while (!val.empty() && val[0] == ' ') val.erase(0, 1);
                for (auto& c : key) c = (char)tolower(c);
                headers[key] = val;
            }
            pos = next;
        }

        std::string response = handler_(path, headers, body);

        std::string http_response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Content-Length: " + std::to_string(response.size()) + "\r\n"
            "Connection: close\r\n"
            "\r\n" + response;

        send(client_sock, http_response.c_str(), (int)http_response.size(), 0);
        CLOSE_SOCK(client_sock);
    }

    socket_t sock_ = INVALID_SOCK;
    std::atomic<bool> running_{false};
    std::thread accept_thread_;
    Handler handler_;
};
