#include "../common/common.h"
#include <thread>
#include <unordered_map>
#include <fstream>
#include <iostream>


void handle_client(int client_socket);

int main() {
    SetConsoleTitleA("Socket Server Text Provider Application");
    int port = 9000;
    int server_socket = setup_server_socket(port);

    std::string ip = getLocalIPAddress();
    if (!ip.empty()) {
        std::string title = "Socket Client - " + ip;
        SetConsoleTitleA(title.c_str());
        std::cout << "Waiting to count..." << std::endl;
        std::cout << "Local IP Address: " << ip << std::endl;
    }
    else {
        std::cerr << "Could not retrieve IP address." << std::endl;
    }

    while (true) {
        socket_t client_socket = accept_connection(server_socket);
        if (client_socket != INVALID_SOCKET) {
            std::cout << "Accepted connection from coordinator." << std::endl;
        }
        // Start a new thread to handle the client
        std::thread(handle_client, client_socket).detach();
    }

    std::cout << "Chunk processed ...Waiting to count more..." << std::endl;
    std::cout << "Local IP Address: " << ip << std::endl;
    return 0;
}

void handle_client(int client_socket) {
    std::string chunk = receive_chunk(client_socket);

    // Debug: print the received chunk
    std::cout << "Received chunk:\n" << chunk << std::endl;

    auto word_count = count_words(chunk);
    send_result(client_socket, word_count);
    closesocket(client_socket);
}
