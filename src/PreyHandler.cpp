#include "PreyHandler.h"

#define CONNECTIONLESS_MESSAGE_ID -1

// Define these to print debug messages for the packet types.
// #define DEBUG_PACKET_HEADER
// #define DEBUG_GET_SERVERS_PACKET

void PreyHandler::GetServersPacket(BitReader *reader, sockaddr_in sender)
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

    if (Server::m_GameServers.size() > 0)
    {
        BitWriter writer;
        writer.WriteShort(CONNECTIONLESS_MESSAGE_ID);
        writer.WriteString("servers");
        for (int i = 0; i < Server::m_GameServers.size(); i++)
        {
            Server::WriteAddress(&writer, &Server::m_GameServers[i]);
            // Write port - Prey requires short
            writer.WriteShort(Server::m_GameServers[i].port);
        }

        Server::Send(&writer, sender);
    }
}

void PreyHandler::ProcessPacket(const uint8_t *data, int byteSize, sockaddr_in sender)
{
    if (byteSize > 0)
    {
        BitReader reader(data, byteSize);
        std::string command;

        ReadHeader(&reader, &command);

        if (command == "getServers")
        {
            GetServersPacket(&reader, sender);
        }
        else if (command == "heartbeat")
        {
            GetHeartbeatPacket(&reader, sender);
        }
    }
}

void PreyHandler::GetHeartbeatPacket(BitReader *reader, sockaddr_in sender)
{
    game_server_t server = Server::ConvertToGameServer(sender);

    int index = Server::GetGameServer(server.address, server.port);

    if (index == -1)
    {
        server.last_heart_beat = std::chrono::steady_clock::now();
        Server::m_GameServers.push_back(server);
        LOG_INFO("Added game server: %s:%i", server.address.c_str(), server.port);
    }
    else
    {
        // Reset the heartbeat for this server.
        Server::m_GameServers[index].last_heart_beat = std::chrono::steady_clock::now();
    }
}

void PreyHandler::ReadHeader(BitReader *reader, std::string *command)
{
    int16_t connectionlessId = reader->ReadShort();
    *command = reader->ReadString();

#ifdef DEBUG_PACKET_HEADER
    LOG_INFO("connectionless: %i", connectionlessId);
    LOG_INFO("command: %s", command.c_str());
#endif
}
