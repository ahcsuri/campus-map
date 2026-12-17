#include "server.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>
using Socket = SOCKET;
const Socket invalidSocket = INVALID_SOCKET;
#else
#include <csignal>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
using Socket = int;
const Socket invalidSocket = -1;
void closesocket(Socket s) { close(s); }
#endif

// Split the URL into a path and the settings after '?'.
static Request parseUrl(const std::string& url) {
    Request req;
    std::istringstream input(url);
    std::getline(input, req.path, '?');
    std::string pair;
    while (std::getline(input, pair, '&')) {
        auto pos = pair.find('=');
        if (pos == std::string::npos) throw std::invalid_argument("missing value");
        req.query[pair.substr(0, pos)] = pair.substr(pos + 1);
    }
    return req;
}

// A browser can send the headers over several reads.
static Response receiveRequest(Socket client, const Handler& handle) {
    std::string headers;
    char buffer[4096];
    while (headers.find("\r\n\r\n") == std::string::npos) {
        int count = recv(client, buffer, sizeof(buffer), 0);
        if (count <= 0 || headers.size() + count > 32768)
            return {"text/plain", "Invalid request", "400 Bad Request"};
        headers.append(buffer, count);
    }
    std::istringstream input(headers);
    std::string method, url;
    input >> method >> url;
    if (method != "GET") return {"text/plain", "GET only", "405 Method Not Allowed"};
    try {
        return handle(parseUrl(url));
    } catch (const std::invalid_argument&) {
        return {"text/plain", "Invalid settings", "400 Bad Request"};
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return {"text/plain", "Route failed", "500 Internal Server Error"};
    }
}

static void sendResponse(Socket client, const Response& response) {
    std::string data = "HTTP/1.1 " + response.status + "\r\nContent-Type: " +
        response.type + "; charset=utf-8\r\nContent-Length: " +
        std::to_string(response.body.size()) +
        "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" + response.body;

    size_t sent = 0;
    while (sent < data.size()) {
        int count = send(client, data.data() + sent, static_cast<int>(data.size() - sent), 0);
        if (count <= 0) break;
        sent += count;
    }
}

// Only accept connections from this computer.
void serve(int port, const Handler& handle, bool openBrowser) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        throw std::runtime_error("Could not start Winsock");
    DWORD timeout = 1500;
#else
    std::signal(SIGPIPE, SIG_IGN);
    timeval timeout{1, 500000};
#endif
    Socket server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == invalidSocket) throw std::runtime_error("Could not create socket");
#ifndef _WIN32
    int reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        listen(server, 16) != 0) {
        closesocket(server);
        throw std::runtime_error("Cannot listen on port " + std::to_string(port));
    }

    const std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
    std::cout << "Open " << url << "  (Ctrl+C to stop)" << std::endl;
    if (openBrowser) {
#ifdef _WIN32
        std::system(("start \"\" " + url).c_str());
#elif defined(__APPLE__)
        std::system(("open " + url).c_str());
#endif
    }
    while (true) {
        Socket client = accept(server, nullptr, nullptr);
        if (client == invalidSocket) break;
        // Don't let an idle browser connection block the next request.
        for (int option : {SO_RCVTIMEO, SO_SNDTIMEO})
            setsockopt(client, SOL_SOCKET, option, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        sendResponse(client, receiveRequest(client, handle));
        closesocket(client);
    }
    closesocket(server);
#ifdef _WIN32
    WSACleanup();
#endif
}
