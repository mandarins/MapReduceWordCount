#include "common.h"
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

socket_t create_server_socket(int port) {
    SOCK_INIT();
    socket_t server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << SOCK_ERRNO << std::endl;
        exit(1);
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed: " << SOCK_ERRNO << std::endl;
        CLOSESOCKET(server_fd);
        exit(1);
    }
    if (listen(server_fd, 5) == SOCKET_ERROR) {
        std::cerr << "Listen failed: " << SOCK_ERRNO << std::endl;
        CLOSESOCKET(server_fd);
        exit(1);
    }
    return server_fd;
}

socket_t accept_connection(socket_t server_socket) {
    sockaddr_in client_addr{};
    int len = sizeof(client_addr);
    socket_t client_fd = accept(server_socket, (sockaddr*)&client_addr, &len);
    if (client_fd == INVALID_SOCKET) {
        std::cerr << "Accept failed: " << SOCK_ERRNO << std::endl;
    }
    return client_fd;
}


std::string receive_chunk(socket_t client_socket) {
    // Step 1: Read 4-byte size header
    uint32_t chunk_size_net = 0;
    int received = recv(client_socket, reinterpret_cast<char*>(&chunk_size_net), sizeof(chunk_size_net), MSG_WAITALL);
    if (received != sizeof(chunk_size_net)) {
        return "";
    }
    uint32_t chunk_size = ntohl(chunk_size_net);

    // Step 2: Read the chunk data
    std::string buffer(chunk_size, '\0');
    size_t total_received = 0;
    while (total_received < chunk_size) {
        int bytes = recv(client_socket, &buffer[total_received], static_cast<int>(chunk_size - total_received), 0);
        if (bytes <= 0) break;
        total_received += bytes;
    }
    if (total_received != chunk_size) {
        return "";
    }
    return buffer;
}

// Sending result pairs :  Words and Counts
void send_result(socket_t client_socket, const std::unordered_map<std::string, int>& word_count) {
    std::ostringstream oss;
    // put each word into a map
    for (const auto& pair : word_count) {
        oss << pair.first << " " << pair.second << "\n";
    }
    std::string result = oss.str();
    send(client_socket, result.c_str(), static_cast<int>(result.size()), 0);
}


// MAP Reduce Function for counting words in map
std::unordered_map<std::string, int> count_words(const std::string& text) {
    std::unordered_map<std::string, int> counts;
    // Split text into words and count them using istringstream::iss 
    std::istringstream iss(text);
    std::string word;
    while (iss >> word) {
        ++counts[word];
    }
    return counts;
}


int setup_server_socket(int port) {
    SOCK_INIT();
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        throw std::runtime_error("Failed to create socket");
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt)) == SOCKET_ERROR) {
        CLOSESOCKET(server_fd);
        throw std::runtime_error("setsockopt failed");
    }

    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        CLOSESOCKET(server_fd);
        throw std::runtime_error("Bind failed");
    }

    if (listen(server_fd, SOMAXCONN) == SOCKET_ERROR) {
        CLOSESOCKET(server_fd);
        throw std::runtime_error("Listen failed");
    }

    return static_cast<int>(server_fd);
}


std::string getLocalIPAddress() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return {};
    }

    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) != 0) {
        std::cerr << "gethostname failed." << std::endl;
        WSACleanup();
        return {};
    }

    struct addrinfo hints = {}, * res = nullptr;
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(hostname, nullptr, &hints, &res) != 0) {
        std::cerr << "getaddrinfo failed." << std::endl;
        WSACleanup();
        return {};
    }

    std::string ipAddress;
    for (struct addrinfo* p = res; p != nullptr; p = p->ai_next) {
        sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(p->ai_addr);
        char ipstr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(ipv4->sin_addr), ipstr, sizeof(ipstr));
        ipAddress = ipstr;
        break; // Return the first valid address
    }

    freeaddrinfo(res);
    WSACleanup();
    return ipAddress;
}