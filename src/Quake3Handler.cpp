#include "Quake3Handler.h"
#include <sstream>

// Define these to print debug messages for the packet types.
#define DEBUG_PACKET_HEADER
// #define DEBUG_GET_SERVERS_PACKET

void WriteAddress(BitWriter *writer, game_server_t *server)
{
    in_addr addr{};
    if (inet_pton(AF_INET, server->address.c_str(), &addr) != 1)
    {
        LOG_ERROR("Invalid IP address");
        return;
    }

    // Xanz - Server block indicator
    writer->WriteByte('\\'); // Xanz - first backslash 0x5C

    uint8_t *ipBytes = reinterpret_cast<uint8_t *>(&addr.s_addr);

    // Xanz - Write IP
    Server::WriteAddress(writer, server);

    // Xanz - This works but displays in a debugger as: 14445
    // Xanz - Port (big-endian)
    // Xanz - writer->WriteShort(server->port);
    writer->WriteByte((server->port >> 8) & 0xFF); // Xanz - high byte
    writer->WriteByte(server->port & 0xFF);        // Xanz - low bytes
}

/// @brief Creates a servers packet - Quake 3 is unique in that even if there is no servers it still expects a response
/// @param reader
/// @param sender
void Quake3Handler::CreateServerPacket(BitReader *reader, sockaddr_in sender)
{
    BitWriter writer;
    // Xanz - Packet header
    writer.WriteInt(-1);

    // Xanz - command type
    writer.WriteString("getserversResponse");

    // Xanz - Write out all servers
    for (int i = 0; i < Server::m_GameServers.size(); i++)
    {
        // Xanz - Write ip
        WriteAddress(&writer, &Server::m_GameServers[i]);
    }

    // Xanz - This has to be included otherwise quake 3 just refuses to display the server list...
    writer.WriteByte('\\');
    writer.WriteByte('E');
    writer.WriteByte('O');
    writer.WriteByte('T');

    // Xanz - We always send a response even if there are no servers!
    Server::Send(&writer, sender);
}

/// @brief Updates the servers heartbeat
/// @param reader
/// @param sender
void Quake3Handler::CreateHeartbeatPacket(BitReader *reader, sockaddr_in sender)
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

/// @brief Reads the packet headers
/// @param reader
/// @param command
void Quake3Handler::ReadHeader(BitReader *reader, std::string *command)
{
    // Xanz - For some reason Quake 3 appends this to the packet headers and hard code it -1
    int header = reader->ReadInt();

    if (header != -1)
    {
        LOG_WARNING("Could not parse Quake 3 header.");
    }
#ifdef DEBUG_PACKET_HEADER
    else
    {
        LOG_INFO("Header: %i", header);
    }
#endif

    *command = reader->ReadString();
}

std::vector<std::string> SplitBySpace(const std::string &input)
{
    std::istringstream iss(input);
    std::vector<std::string> tokens;
    std::string token;

    while (iss >> token) // Xanz - automatically splits on whitespace
    {
        tokens.push_back(token);
    }

    return tokens;
}

void Quake3Handler::ProcessPacket(const uint8_t *data, int byteSize, sockaddr_in sender)
{
    if (byteSize > 0)
    {
        BitReader reader(data, byteSize);
        std::string command;

        ReadHeader(&reader, &command);

        LOG_INFO("Remaining packet %s", command.c_str());

        std::vector<std::string> tokens = SplitBySpace(command);

        if (!tokens.empty())
        {
            if (tokens[0] == "getservers")
            {
                CreateServerPacket(&reader, sender);
            }
            else if (tokens[0] == "heartbeat")
            {
                CreateHeartbeatPacket(&reader, sender);
            }
        }
    }
}
