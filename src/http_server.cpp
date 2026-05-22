#include "http_server.hpp"
#include "util.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <iostream>
#include <mutex>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <thread>

namespace {

#ifdef _WIN32
using Socket = SOCKET;
constexpr Socket INVALID_SOCKET_VALUE = INVALID_SOCKET;
void closeSocket(Socket socket) { closesocket(socket); }
#else
using Socket = int;
constexpr Socket INVALID_SOCKET_VALUE = -1;
void closeSocket(Socket socket) { close(socket); }
#endif

std::mutex registry_mutex;

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
};

std::string extractJsonString(const std::string& body, const std::string& key) {
    std::regex pattern("\"" + key + "\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"");
    std::smatch match;
    if (std::regex_search(body, match, pattern)) {
        return jsonUnescape(match[1].str());
    }
    return "";
}

std::vector<std::string> extractJsonStringArray(const std::string& body, const std::string& key) {
    std::regex pattern("\"" + key + "\"\\s*:\\s*\\[([^\\]]*)\\]");
    std::smatch match;
    if (!std::regex_search(body, match, pattern)) {
        return {};
    }

    std::vector<std::string> values;
    std::string raw = match[1].str();
    std::regex string_pattern("\"((?:\\\\.|[^\"])*)\"");
    auto begin = std::sregex_iterator(raw.begin(), raw.end(), string_pattern);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        values.push_back(jsonUnescape((*it)[1].str()));
    }
    return values;
}

std::string response(
    int status,
    const std::string& content_type,
    const std::string& body
) {
    std::string reason = status == 200 ? "OK" : "Error";
    std::ostringstream stream;
    stream << "HTTP/1.1 " << status << " " << reason << "\r\n"
           << "Content-Type: " << content_type << "\r\n"
           << "Content-Length: " << body.size() << "\r\n"
           << "Connection: close\r\n\r\n"
           << body;
    return stream.str();
}

std::string textResponse(const std::string& body, int status = 200) {
    return response(status, "text/plain; charset=utf-8", body + "\n");
}

std::string jsonResponse(const std::string& body, int status = 200) {
    return response(status, "application/json; charset=utf-8", body);
}

HttpRequest readRequest(Socket client) {
    std::string data;
    char buffer[4096];

    while (data.find("\r\n\r\n") == std::string::npos) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            throw std::runtime_error("client disconnected");
        }
        data.append(buffer, buffer + received);
    }

    size_t header_end = data.find("\r\n\r\n");
    std::string header = data.substr(0, header_end);
    std::string body = data.substr(header_end + 4);

    size_t content_length = 0;
    std::regex length_regex("Content-Length:\\s*(\\d+)", std::regex_constants::icase);
    std::smatch length_match;
    if (std::regex_search(header, length_match, length_regex)) {
        content_length = static_cast<size_t>(std::stoul(length_match[1].str()));
    }

    while (body.size() < content_length) {
        int received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            throw std::runtime_error("client disconnected while reading body");
        }
        body.append(buffer, buffer + received);
    }

    std::istringstream request_line(header);
    HttpRequest request;
    request_line >> request.method >> request.path;
    request.body = body.substr(0, content_length);
    return request;
}

void sendAll(Socket client, const std::string& data) {
    const char* cursor = data.data();
    size_t remaining = data.size();
    while (remaining > 0) {
        int sent = send(client, cursor, static_cast<int>(remaining), 0);
        if (sent <= 0) {
            return;
        }
        cursor += sent;
        remaining -= static_cast<size_t>(sent);
    }
}

std::string handleRequest(FaceRegistry& registry, const HttpRequest& request) {
    if (request.method == "GET" && request.path == "/health") {
        return textResponse("OK");
    }

    if (request.method == "GET" && request.path == "/people") {
        std::lock_guard<std::mutex> guard(registry_mutex);
        std::vector<std::string> people = registry.listPeople();
        std::ostringstream json;
        json << "{\"people\":[";
        for (size_t i = 0; i < people.size(); ++i) {
            if (i > 0) {
                json << ",";
            }
            json << "\"" << jsonEscape(people[i]) << "\"";
        }
        json << "]}";
        return jsonResponse(json.str());
    }

    if (request.method == "POST" && request.path == "/identify") {
        std::string image_path = extractJsonString(request.body, "image_path");
        if (image_path.empty()) {
            return textResponse("Unknown", 400);
        }
        std::lock_guard<std::mutex> guard(registry_mutex);
        return textResponse(registry.identify(image_path));
    }

    if (request.method == "POST" && request.path == "/train") {
        std::string name = extractJsonString(request.body, "name");
        std::vector<std::string> image_paths = extractJsonStringArray(request.body, "image_paths");
        if (name.empty() || image_paths.empty()) {
            return jsonResponse("{\"ok\":false,\"error\":\"name and image_paths are required\"}", 400);
        }

        try {
            std::lock_guard<std::mutex> guard(registry_mutex);
            registry.registerPerson(name, image_paths);
        } catch (const std::exception& exc) {
            return jsonResponse(
                std::string("{\"ok\":false,\"error\":\"") + jsonEscape(exc.what()) + "\"}",
                500
            );
        }
        return jsonResponse("{\"ok\":true}");
    }

    return textResponse("Not found", 404);
}

void handleClient(FaceRegistry& registry, Socket client) {
    try {
        HttpRequest request = readRequest(client);
        sendAll(client, handleRequest(registry, request));
    } catch (const std::exception& exc) {
        sendAll(client, textResponse(exc.what(), 500));
    }
    closeSocket(client);
}

} // namespace

void runHttpServer(FaceRegistry& registry, const std::string& host, int port) {
#ifdef _WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif

    Socket server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET_VALUE) {
        throw std::runtime_error("Could not create server socket");
    }

    int reuse = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(port));
    inet_pton(AF_INET, host.c_str(), &address.sin_addr);

    if (bind(server_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
        closeSocket(server_socket);
        throw std::runtime_error("Could not bind server socket");
    }

    if (listen(server_socket, 16) != 0) {
        closeSocket(server_socket);
        throw std::runtime_error("Could not listen on server socket");
    }

    std::cerr << "FaceLock C++ server listening on http://" << host << ":" << port << "\n";

    while (true) {
        Socket client = accept(server_socket, nullptr, nullptr);
        if (client == INVALID_SOCKET_VALUE) {
            continue;
        }
        std::thread(handleClient, std::ref(registry), client).detach();
    }
}
