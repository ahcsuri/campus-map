#pragma once
#include <functional>
#include <map>
#include <string>

struct Request {
    std::string path;
    std::map<std::string, std::string> query;
};

struct Response {
    std::string type;
    std::string body;
    std::string status = "200 OK";
};

using Handler = std::function<Response(const Request&)>;
void serve(int port, const Handler& handle, bool openBrowser = false);
