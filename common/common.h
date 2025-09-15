#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <unordered_map>

#pragma comment(lib, "ws2_32.lib")
typedef SOCKET socket_t;
#define CLOSESOCKET closesocket
#define SOCK_ERRNO WSAGetLastError()
#define SOCK_INIT()   \
{ WSADATA wsaData; WSAStartup(MAKEWORD(2,2), &wsaData); }
#define SOCK_CLEANUP() WSACleanup()


socket_t create_server_socket(int port);
int setup_server_socket(int port);
socket_t accept_connection(socket_t server_socket);
std::string receive_chunk(socket_t client_socket);
void send_result(socket_t client_socket, const std::unordered_map<std::string, int>& word_count);
std::unordered_map<std::string, int> count_words(const std::string& text);
std::string getLocalIPAddress();