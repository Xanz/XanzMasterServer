#include "PacketHandler.h"
#include "BitReader.h"
#include "BitWriter.h"
#include <iostream>
#include <winsock.h>
#include <ws2ipdef.h>
#include <WS2tcpip.h>
#include "Logger.h"

#define MAX_MESSAGE_SIZE 16384
#define CONNECTIONLESS_MESSAGE_ID -1

// Define these to print debug messages for the packet types.
// #define DEBUG_PACKET_HEADER
// #define DEBUG_GET_SERVERS_PACKET

std::vector<game_server_t> PacketHandler::m_GameServers;

void PacketHandler::ParsePacket(SOCKET sock, const uint8_t *data, int byteSize, sockaddr_in sender)
{
    if (byteSize > 0)
    {
        BitReader reader(data, byteSize);

        int16_t connectionlessId = reader.ReadShort();
        std::string command = reader.ReadString();

#ifdef DEBUG_PACKET_HEADER
        LOG_INFO("connectionless: %i", connectionlessId);
        LOG_INFO("command: %s", command.c_str());
#endif

        if (command == "getServers")
        {
            GetServersPacket(sock, &reader, sender);
        }
        else if (command == "heartbeat")
        {
            GetHeartbeatPacket(sock, &reader, sender);
        }
    }
}

void PacketHandler::GetServersPacket(SOCKET sock, BitReader *reader, sockaddr_in sender)
{
    int32_t protocol = reader->ReadInt();
    std::string fs_game = reader->ReadString();

    uint32_t filter_password = reader->ReadBits(2);
    uint32_t filter_players = reader->ReadBits(2);
    uint32_t filter_gameType = reader->ReadBits(2);
#ifdef DEBUG_GET_SERVERS_PACKET
    LOG_INFO("protocol: %i", protocol);
    LOG_INFO("fs_game: %s", fs_game.c_str());
    LOG_INFO("filter_password: %i", filter_password);
    LOG_INFO("filter_players: %i", filter_players);
    LOG_INFO("filter_gameType: %i", filter_gameType);
#endif

    if (m_GameServers.size() > 0)
    {

        BitWriter writer;
        writer.WriteShort(CONNECTIONLESS_MESSAGE_ID);
        writer.WriteString("servers");
        for (int i = 0; i < m_GameServers.size(); i++)
        {
            WriteAddress(&writer, &m_GameServers[i]);
        }

        int bytesSent = sendto(sock,
                               reinterpret_cast<const char *>(writer.GetData()),
                               writer.GetSizeBytes(),
                               0,
                               (sockaddr *)&sender,
                               sizeof(sender));

        if (bytesSent == SOCKET_ERROR)
        {
            int err = WSAGetLastError();
            LOG_ERROR("Send to failed: %i", err);
        }
        else
        {
            LOG_INFO("Sent: %i bytes back to sender", bytesSent);
        }
    }
}

void PacketHandler::GetHeartbeatPacket(SOCKET sock, BitReader *reader, sockaddr_in sender)
{
    game_server_t server = ConvertToGameServer(sender);

    int index = GetGameServer(server.address, server.port);

    if (index == -1)
    {
        server.last_heart_beat = std::chrono::steady_clock::now();
        m_GameServers.push_back(server);
        LOG_INFO("Added game server: %s:%i", server.address.c_str(), server.port);
    }
    else
    {
        // Reset the heartbeat for this server.
        m_GameServers[index].last_heart_beat = std::chrono::steady_clock::now();
    }
}

int PacketHandler::GetGameServer(std::string address, int16_t port)
{
    for (int i = 0; i < m_GameServers.size(); i++)
    {
        game_server_t game_server = m_GameServers[i];

        // String comp is slow but whatever its unlikely we will be doing this a ton.
        if (game_server.address == address && game_server.port == port)
        {
            // Return this index - We are single threaded so no need to worry about changing indexes.
            return i;
        }
    }
    return -1;
}

game_server_t PacketHandler::ConvertToGameServer(sockaddr_in sender)
{
    game_server_t result;
    char buffer[INET_ADDRSTRLEN]; // Enough for IPv4

    // Convert IP address to string
    inet_ntop(AF_INET, &sender.sin_addr, buffer, INET_ADDRSTRLEN);
    result.address = std::string(buffer);

    // Convert port from network byte order to host byte order
    result.port = ntohs(sender.sin_port);
    return result;
}

void PacketHandler::WriteAddress(BitWriter *writer, game_server_t *server)
{
    in_addr addr{};

    // Convert string IP back to binary form
    if (inet_pton(AF_INET, server->address.c_str(), &addr) != 1)
    {
        LOG_ERROR("Invalid IP address, failed to convert to bin form");
    }

    uint32_t ipBinary = addr.s_addr;

    // Write 4 bytes of IP
    writer->WriteByte(ipBinary & 0xFF);
    writer->WriteByte((ipBinary >> 8) & 0xFF);
    writer->WriteByte((ipBinary >> 16) & 0xFF);
    writer->WriteByte((ipBinary >> 24) & 0xFF);

    // Write port - Prey requires short
    writer->WriteShort(server->port);
}

void PacketHandler::CleanupGameServers()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    auto timeout = std::chrono::minutes(12);

    auto it = std::remove_if(
        m_GameServers.begin(), m_GameServers.end(),
        [&](const game_server_t &s)
        {
            return (now - s.last_heart_beat) > timeout;
        });

    // Print removed servers
    for (auto iter = it; iter != m_GameServers.end(); ++iter)
    {
        LOG_INFO("Removed server: %s:%i", iter->address.c_str(), iter->port);
    }

    // Actually erase them
    m_GameServers.erase(it, m_GameServers.end());
}
