#pragma once
#include <cstdint>
#include <winsock2.h>
#include "BitReader.h"
#include "BitWriter.h"
#include <vector>
#include <chrono>

struct game_server_t
{
    std::string address;
    int16_t port;
    std::chrono::steady_clock::time_point last_heart_beat;
};

class PacketHandler
{
public:
    static void ParsePacket(SOCKET sock, const uint8_t *data, int byteSize, sockaddr_in sender);
    static void GetServersPacket(SOCKET sock, BitReader *reader, sockaddr_in sender);
    static void GetHeartbeatPacket(SOCKET sock, BitReader *reader, sockaddr_in sender);

    static int GetGameServer(std::string address, int16_t port);

    static game_server_t ConvertToGameServer(sockaddr_in sender);

    static void WriteAddress(BitWriter *writer, game_server_t *server);

    static void CleanupGameServers();

private:
    static std::vector<game_server_t> m_GameServers;
};