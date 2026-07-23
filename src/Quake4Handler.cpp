#include "Quake4Handler.h"

#define CONNECTIONLESS_MESSAGE_ID -1

// Define these to print debug messages for the packet types.
// #define DEBUG_PACKET_HEADER
// #define DEBUG_GET_SERVERS_PACKET

/// @brief Create servers packet will only send a response if there is servers to reduce traffic.
/// @param reader
/// @param sender
void Quake4Handler::CreateServerPacket(BitReader *reader, sockaddr_in sender)
{
    int32_t protocol = reader->ReadInt();
    std::string fs_game = reader->ReadString();

    // Xanz - Kind of pointless parsing this data atm - In the future expand prey fork to allow for more filtering.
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

        // Xanz - For each server write in the address and port.
        for (int i = 0; i < Server::m_GameServers.size(); i++)
        {
            Server::WriteAddress(&writer, &Server::m_GameServers[i]);
            // Xanz - Write port - Prey requires short
            writer.WriteShort(Server::m_GameServers[i].port);
        }

        // Xanz - Send server list...
        Server::Send(&writer, sender);
    }
}

/// @brief Handle the different packet types
/// @param data
/// @param byteSize
/// @param sender
void Quake4Handler::ProcessPacket(const uint8_t *data, int byteSize, sockaddr_in sender)
{
    if (byteSize > 0)
    {
        BitReader reader(data, byteSize);
        std::string command;

        // Xanz - Check if the packet header is valid
        if (ReadHeader(&reader, &command))
        {
            if (command == "getServers")
            {
                CreateServerPacket(&reader, sender);
            }
            else if (command == "heartbeat")
            {
                CreateHeartbeatPacket(sender);
            }
            else if (command == "gameAuth") // Xanz - Server side CD-Key checks
            {
                CreateAuthPacket(sender);
            }
            else if (command == "clAuth") // Xanz -Client side CD-Key check
            {
                CreateAuthPacket(sender);
            }
            else if (command == "clHtbt")
            {
                // Xanz - This is a known command, We don't handle this as its used to verify the cd keys.
                // We would need to reverse the cd key check which I don't think is a good idea because it technically helps pirates.
                // I'm leaving this out but this is required to fully implement key verification.
            }
            else
            {
                LOG_WARNING("Unexpected command. %s", command.c_str());
            }
        }
    }
}

/// @brief Resets a servers heartbeat timer
/// @param reader Bytes - Not used
/// @param sender Server sending
void Quake4Handler::CreateHeartbeatPacket(sockaddr_in sender)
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
        // Xanz - Reset the heartbeat for this server.
        Server::m_GameServers[index].last_heart_beat = std::chrono::steady_clock::now();
    }
}

/// @brief Handles the auth key request
/// @param sender
void Quake4Handler::CreateAuthPacket(sockaddr_in sender)
{
    // Xanz - We are essentially forcing the OK check for cd keys so that the key check window disappears for users.
    const int AUTH_KEY_GUID = 1;

    BitWriter writer;
    writer.WriteShort(CONNECTIONLESS_MESSAGE_ID);
    writer.WriteString("authKey");
    writer.WriteByte(AUTH_KEY_GUID);
    writer.WriteString("test123"); // Xanz - This can literally be anything - We don't actually verify these.

    // Xanz - Send auth message
    Server::Send(&writer, sender);
}

/// @brief Read the packet header.
/// @param reader
/// @param command
bool Quake4Handler::ReadHeader(BitReader *reader, std::string *command)
{
    int16_t connectionlessId = reader->ReadShort();
    *command = reader->ReadString();

    // Xanz - It should always be this!
    if (connectionlessId != -1)
    {
        return false;
    }

#ifdef DEBUG_PACKET_HEADER
    LOG_INFO("connectionless: %i", connectionlessId);
    LOG_INFO("command: %s", command.c_str());
#endif

    return true;
}
