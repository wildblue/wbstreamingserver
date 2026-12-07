#include "config/config_manager.h"
#include "web/web_interface.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        std::exit(1);
    }
}

int reserve_loopback_port() {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    require(fd >= 0, "create temporary socket");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    require(bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0,
            "bind temporary socket");
    socklen_t length = sizeof(address);
    require(getsockname(fd, reinterpret_cast<sockaddr*>(&address), &length) == 0,
            "read temporary port");
    const int port = ntohs(address.sin_port);
    close(fd);
    return port;
}

std::string exchange_http(int port, const std::string& request) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    require(fd >= 0, "create HTTP client socket");
    timeval timeout{5, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    require(connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0,
            "connect to loopback management server");

    size_t sent = 0;
    while (sent < request.size()) {
        const ssize_t count = send(fd, request.data() + sent, request.size() - sent, 0);
        require(count > 0, "send complete HTTP request");
        sent += static_cast<size_t>(count);
    }
    shutdown(fd, SHUT_WR);

    std::string response;
    char buffer[2048];
    for (;;) {
        const ssize_t count = recv(fd, buffer, sizeof(buffer), 0);
        if (count == 0) break;
        if (count < 0) break;
        response.append(buffer, static_cast<size_t>(count));
    }
    close(fd);
    return response;
}

bool can_connect_to_non_loopback(int port) {
    ifaddrs* interfaces = nullptr;
    if (getifaddrs(&interfaces) != 0) return false;
    bool tested = false;
    bool connected = false;
    for (ifaddrs* item = interfaces; item; item = item->ifa_next) {
        if (!item->ifa_addr || item->ifa_addr->sa_family != AF_INET ||
            (item->ifa_flags & IFF_LOOPBACK)) continue;
        sockaddr_in address = *reinterpret_cast<sockaddr_in*>(item->ifa_addr);
        if (address.sin_addr.s_addr == htonl(INADDR_ANY)) continue;
        address.sin_port = htons(port);
        const int fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) continue;
        tested = true;
        if (connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) {
            connected = true;
        }
        close(fd);
        break;
    }
    freeifaddrs(interfaces);
    // If the runner has no non-loopback IPv4 interface, the binding check is
    // skipped; otherwise a successful connection means the listener is exposed.
    return tested && connected;
}
} // namespace

int main() {
    fpv_streamer::ConfigManager config;
    auto web = config.get_web_config();
    require(web.auth_username.empty() && web.auth_password.empty(),
            "no built-in default web credentials");
    web.port = reserve_loopback_port();
    web.enable_authentication = false;
    web.enable_cors = true; // even legacy opt-in must not emit wildcard CORS
    config.update_web_config(web);

    fpv_streamer::WebInterface server(config);
    require(server.initialize(), "start localhost-only management server");

    const std::string body = "{\"inputFormat\":\"raw\"}";
    const std::string request =
        "POST /api/config HTTP/1.1\r\nHost: localhost\r\nContent-Length: " +
        std::to_string(body.size()) + "\r\n\r\n" + body;
    const std::string response = exchange_http(web.port, request);
    require(response.find("HTTP/1.1 200 OK") != std::string::npos,
            "correct HTTP method/version parsing");
    require(response.find("Configuration updated successfully") != std::string::npos,
            "complete POST body delivered to config handler");
    require(config.get_video_config().input_format == "raw",
            "POST body changed the expected configuration field");
    require(response.find("Access-Control-Allow-Origin") == std::string::npos,
            "wildcard CORS header is absent");
    require(!can_connect_to_non_loopback(web.port),
            "management listener is not reachable on non-loopback interfaces");

    const std::string oversized =
        "POST /api/config HTTP/1.1\r\nHost: localhost\r\nContent-Length: 1048577\r\n\r\n";
    require(exchange_http(web.port, oversized).find("413 Payload Too Large") != std::string::npos,
            "oversized request bodies are rejected before allocation");
    const std::string duplicate_length =
        "POST /api/config HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n";
    require(exchange_http(web.port, duplicate_length).find("400 Bad Request") != std::string::npos,
            "duplicate Content-Length headers are rejected");
    const std::string chunked =
        "POST /api/config HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n";
    require(exchange_http(web.port, chunked).find("501 Not Implemented") != std::string::npos,
            "unsupported chunked transfer encoding is rejected");

    const std::string extra_request_token =
        "GET /api/status EXTRA HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n";
    require(exchange_http(web.port, extra_request_token).find("400 Bad Request") != std::string::npos,
            "extra request-line tokens are rejected");
    const std::string invalid_method =
        "G@T /api/status HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n";
    require(exchange_http(web.port, invalid_method).find("400 Bad Request") != std::string::npos,
            "invalid method tokens are rejected");
    const std::string absolute_target =
        "GET http://localhost/api/status HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n";
    require(exchange_http(web.port, absolute_target).find("400 Bad Request") != std::string::npos,
            "only origin-form request targets are accepted");
    const std::string malformed_header =
        "GET /api/status HTTP/1.1\\r\\nHost: localhost\\r\\nBad Header: value\\r\\n\\r\\n";
    require(exchange_http(web.port, malformed_header).find("400 Bad Request") != std::string::npos,
            "malformed header names are rejected");
    const std::string duplicate_host =
        "GET /api/status HTTP/1.1\\r\\nHost: localhost\\r\\nHost: example.test\\r\\n\\r\\n";
    require(exchange_http(web.port, duplicate_host).find("400 Bad Request") != std::string::npos,
            "duplicate headers are rejected");
    const std::string missing_host =
        "GET /api/status HTTP/1.1\\r\\n\\r\\n";
    require(exchange_http(web.port, missing_host).find("400 Bad Request") != std::string::npos,
            "HTTP/1.1 requires Host");
    const std::string invalid_escape =
        "GET /api/%GG HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n";
    require(exchange_http(web.port, invalid_escape).find("400 Bad Request") != std::string::npos,
            "malformed percent escapes are rejected");
    const std::string encoded_nul =
        "GET /api/%00status HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n";
    require(exchange_http(web.port, encoded_nul).find("400 Bad Request") != std::string::npos,
            "decoded NUL and control bytes are rejected");
    const std::string wrong_status_method =
        "POST /api/status HTTP/1.1\\r\\nHost: localhost\\r\\nContent-Length: 0\\r\\n\\r\\n";
    const std::string wrong_status_response = exchange_http(web.port, wrong_status_method);
    require(wrong_status_response.find("405 Method Not Allowed") != std::string::npos &&
            wrong_status_response.find("Allow: GET") != std::string::npos,
            "known API endpoints enforce method allowlists");
    const std::string wrong_config_method =
        "PUT /api/config HTTP/1.1\\r\\nHost: localhost\\r\\nContent-Length: 0\\r\\n\\r\\n";
    const std::string wrong_config_response = exchange_http(web.port, wrong_config_method);
    require(wrong_config_response.find("405 Method Not Allowed") != std::string::npos &&
            wrong_config_response.find("Allow: GET, POST") != std::string::npos,
            "configuration endpoint reports its allowed methods");
    const std::string trailing_body =
        "POST /api/config HTTP/1.1\\r\\nHost: localhost\\r\\nContent-Length: 1\\r\\n\\r\\nxy";
    require(exchange_http(web.port, trailing_body).find("400 Bad Request") != std::string::npos,
            "bytes beyond declared Content-Length are rejected");
    server.stop();

    web.enable_authentication = true;
    config.update_web_config(web);
    fpv_streamer::WebInterface auth_required(config);
    require(!auth_required.initialize(),
            "server refuses to claim authentication support before it exists");

    std::cout << "All web management containment tests passed" << std::endl;
    return 0;
}
