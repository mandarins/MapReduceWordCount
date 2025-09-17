#include "../common/common.h"
#include <fstream>
#include <vector>
#include <thread>
#include <unordered_map>
#include <iostream>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <conio.h> // For getch()

// Function to split file into chunks
std::vector<std::string> split_file(const std::string& filename, size_t chunk_size);

// Function to send chunk to worker and receive result
std::unordered_map<std::string, int> process_chunk(const std::string& chunk, const std::string& worker_ip, int port);

int main() {
    int nKeyPress = 0;
    SetConsoleTitleA("Socket Server Text Provider Application");
    std::cout << "PRESS ANY KEY TO START PROCESSING: " << std::endl;
    nKeyPress =  _getch();

    std::string filename = "c:\\x\\test1.txt";
    size_t chunk_size = 1024 * 1024; // 1MB per chunk
    //std::vector<std::string> worker_ips = { "192.168.50.178" };
    std::vector<std::string> worker_ips = {"192.168.50.202", "192.168.50.51", "192.168.50.178"};
    int port = 9000;

    auto chunks = split_file(filename, chunk_size);
    std::vector<std::thread> threads;
    std::vector<std::unordered_map<std::string, int>> results(chunks.size());

    // Distribute chunks to workers though threads
    // set up a thread for each chunk   
    for (size_t i = 0; i < chunks.size(); ++i) {
        if (i <= 2 ) {
        std::cout << "Connecting to worker at IP: " << worker_ips[i % worker_ips.size()] << std::endl;
        std::cout << "Press ANY Key to Continue.." << std::endl;
        nKeyPress= _getch();
        }
        threads.emplace_back([&, i] {
            results[i] = process_chunk(chunks[i], worker_ips[i % worker_ips.size()], port);
        });
    }
    for (auto& t : threads) t.join();

    // Aggregate results
    std::unordered_map<std::string, int> final_count;
    for (const auto& partial : results) {
        for (const auto& [word, count] : partial) {
            final_count[word] += count;
        }
    }

    // Output result
    for (const auto& [word, count] : final_count) {
        std::cout << word << ": " << count << std::endl;
    }
    
    int total_words = 0;
    for (const auto& [word, count] : final_count) {
        total_words += count;
    }
    std::cout << "Total words: " << total_words << std::endl;

    return 0;
}

std::vector<std::string> split_file(const std::string& filename, size_t chunk_size) {
    std::vector<std::string> chunks;
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return chunks;
    }

    while (!file.eof()) {
        std::string buffer(chunk_size, '\0');
        file.read(&buffer[0], chunk_size);
        std::streamsize bytes_read = file.gcount();
        if (bytes_read > 0) {
            buffer.resize(static_cast<size_t>(bytes_read));
            chunks.push_back(std::move(buffer));
        }
    }
    return chunks;
}


std::unordered_map<std::string, int> process_chunk(const std::string& chunk, const std::string& worker_ip, int port) {
    // Initialize Winsock
    SOCK_INIT();

    // Create socket
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << SOCK_ERRNO << std::endl;
        return {};
    }

    // Setup address structure
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, worker_ip.c_str(), &server_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address: " << worker_ip << std::endl;
        CLOSESOCKET(sock);
        return {};
    }

    // Connect to worker
    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Connection to worker failed: " << SOCK_ERRNO << std::endl;
        CLOSESOCKET(sock);
        return {};
    }

    // Send chunk size and chunk data
    uint32_t chunk_size = static_cast<uint32_t>(chunk.size());
    uint32_t chunk_size_net = htonl(chunk_size);
    if (send(sock, reinterpret_cast<const char*>(&chunk_size_net), sizeof(chunk_size_net), 0) != sizeof(chunk_size_net)) {
        std::cerr << "Failed to send chunk size" << std::endl;
        CLOSESOCKET(sock);
        return {};
    }
    if (send(sock, chunk.data(), chunk.size(), 0) != static_cast<int>(chunk.size())) {
        std::cerr << "Failed to send chunk data" << std::endl;
        CLOSESOCKET(sock);
        return {};
    }

    // Receive result from worker
    std::string result;
    char buffer[4096];
    int bytes_received = 0;
    do {
        bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            result += buffer;
        }
    } while (bytes_received > 0);

    CLOSESOCKET(sock);

    // Parse result into word count map
    std::unordered_map<std::string, int> word_count;
    std::istringstream iss(result);
    std::string word;
    int count;
    while (iss >> word >> count) {
        word_count[word] = count;
    }
    return word_count;
}