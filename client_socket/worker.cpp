#include "../common/common.h"
#include <thread>
#include <unordered_map>
#include <fstream>
#include <iostream>


void handle_client(int client_socket);

int main() {
    int port = 9000;
    int server_socket = setup_server_socket(port);

    while (true) {
        socket_t client_socket = accept_connection(server_socket);
        if (client_socket != INVALID_SOCKET) {
            std::cout << "Accepted connection from coordinator." << std::endl;
        }
        // Start a new thread to handle the client
        std::thread(handle_client, client_socket).detach();
    }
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
