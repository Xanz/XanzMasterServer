#pragma once
#include "Logger.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <winsock2.h>
#include <WS2tcpip.h>
#else
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#endif
#include "BitWriter.h"
#include <chrono>
#include <algorithm>

struct game_server_t
{
    std::string address;
    int16_t port;
    std::chrono::steady_clock::time_point last_heart_beat;
};

struct client_info_t
{
    std::string address;
    std::chrono::steady_clock::time_point last_request;
    int num_requests = 0; // Stores the number of requests before last timeout.
};

/// @brief A multiplatform server. Allows for both Linux/Windows
class Server
{
public:
    static void Create(int port);
    static int Receive(char *buffer, int buffer_size, sockaddr_in *sender);
    static void Close();
    static void Send(BitWriter *writer, sockaddr_in remote);

    static void WriteAddress(BitWriter *writer, game_server_t *server);

    static int GetGameServer(std::string address, int16_t port);

    static int GetClient(std::string address);

    static game_server_t ConvertToGameServer(sockaddr_in sender);

    static void Cleanup();

    static std::vector<game_server_t> m_GameServers;

    static bool HandleClient(sockaddr_in sender);

private:
    static Server m_Server;

    // Xanz - Used to track clients.
    std::vector<client_info_t> m_Clients;

#ifdef _WIN32
    SOCKET m_Socket;
#else
    int m_Socket;
#endif
};