#include "PacketHandler.h"
#include "BitReader.h"
#include "BitWriter.h"
#include <iostream>
#include <winsock.h>
#include <ws2ipdef.h>
#include <WS2tcpip.h>

#define MAX_MESSAGE_SIZE 16384
#define CONNECTIONLESS_MESSAGE_ID -1

std::vector<game_server_t> PacketHandler::m_GameServers;

void PacketHandler::ParsePacket(SOCKET sock, const uint8_t *data, int byteSize, sockaddr_in sender)
{
    if (byteSize > 0)
    {
        BitReader reader(data, byteSize);

        int16_t connectionlessId = reader.ReadShort();
        std::string command = reader.ReadString();

        std::cout << "connectionless: " << connectionlessId << "\n";
        std::cout << "command: " << command << "\n";

        if (command == "getServers")
        {
            GetServersPacket(sock, &reader, sender);
        }
        else if (command == "heartbeat")
        {
            GetHeartbeatPacket(sock, &reader, sender);
        }
    }
    else if (byteSize == SOCKET_ERROR)
    {
        std::runtime_error("error here");
    }
}

void PacketHandler::GetServersPacket(SOCKET sock, BitReader *reader, sockaddr_in sender)
{
    int32_t protocol = reader->ReadInt();
    std::string fs_game = reader->ReadString();

    uint32_t filter_password = reader->ReadBits(2);
    uint32_t filter_players = reader->ReadBits(2);
    uint32_t filter_gameType = reader->ReadBits(2);

    std::cout << "protocol: " << protocol << "\n";
    std::cout << "fs_game: " << fs_game << "\n";
    std::cout << "filter_password: " << filter_password << "\n";
    std::cout << "filter_players: " << filter_players << "\n";
    std::cout << "filter_gameType: " << filter_gameType << "\n";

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
            std::cerr << "sendto failed: " << err << "\n";
        }
        else
        {
            std::cout << "Sent " << bytesSent << " bytes back to sender\n";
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
        throw std::runtime_error("Invalid IP address");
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
        std::cout << "removed server: " << iter->address << std::endl;
    }

    // Actually erase them
    m_GameServers.erase(it, m_GameServers.end());
}
