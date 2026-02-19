#include <iostream>
#include "BitReader.h"
#include "BitWriter.h"
#include "PacketHandler.h"
#include "Server.h"
#include <thread>

#define DEFAULT_MASTER_SERVER_PORT 27650

int main(int argc, char *argv[])
{
    std::string gameValue;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        const std::string prefix = "-game=";

        if (arg.rfind(prefix, 0) == 0) // starts with "-game="
        {
            gameValue = arg.substr(prefix.length());
        }
    }

    PacketHandler::SetGame(gameValue);

    if (PacketHandler::GetGame() == GAME_TYPE_QUAKE3 || PacketHandler::GetGame() == GAME_TYPE_SNOWTECH)
    {
        Server::Create(27950);
    }
    else
    {
        Server::Create(DEFAULT_MASTER_SERVER_PORT);
    }

    char buffer[MAX_MESSAGE_SIZE];
    while (true)
    {
        sockaddr_in sender{};

        int bytes_size = Server::Receive(buffer, sizeof(buffer), &sender);

#ifdef 0
        if (bytes_size > 0)
        {
            LOG_INFO("Bytes: %s", buffer);
        }
#endif

        PacketHandler::ParsePacket(reinterpret_cast<uint8_t *>(buffer), bytes_size, sender);

        Server::CleanupGameServers();

        // Yield to reduce CPU spinning
        std::this_thread::yield();
    }

    // Cleanup server
    Server::Close();
}