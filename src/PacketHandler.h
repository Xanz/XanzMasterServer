#pragma once
#include <cstdint>
#include "BitReader.h"
#include "BitWriter.h"
#include <vector>
#include <chrono>
#include "Server.h"

struct game_server_t
{
    std::string address;
    int16_t port;
    std::chrono::steady_clock::time_point last_heart_beat;
};

class PacketHandler
{
public:
    static void ParsePacket(const uint8_t *data, int byteSize, sockaddr_in sender);
    static void GetServersPacket(BitReader *reader, sockaddr_in sender);
    static void GetHeartbeatPacket(BitReader *reader, sockaddr_in sender);

    static int GetGameServer(std::string address, int16_t port);

    static game_server_t ConvertToGameServer(sockaddr_in sender);

    static void WriteAddress(BitWriter *writer, game_server_t *server);

    static void CleanupGameServers();

private:
    static std::vector<game_server_t> m_GameServers;
};