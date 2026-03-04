#include <iostream>
#include "BitReader.h"
#include "BitWriter.h"
#include "PacketHandler.h"
#include "Server.h"
#include <thread>

#define DEFAULT_MASTER_SERVER_PORT 27650

int main(int argc, char *argv[])
{
    // Xanz - We might want to add some additional parsing checks for this
    std::string gameValue;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        const std::string prefix = "-game=";

        if (arg.rfind(prefix, 0) == 0)
        {
            gameValue = arg.substr(prefix.length());
        }
    }

    // Xanz - Set the game to parsed value
    PacketHandler::SetGame(gameValue);

    // Xanz - Quake 3 expects a special port
    if (PacketHandler::GetGame() == GAME_TYPE_QUAKE3)
    {
        Server::Create(27950);
    }
    // Xanz - Everything else
    else
    {
        Server::Create(DEFAULT_MASTER_SERVER_PORT);
    }

    char buffer[MAX_MESSAGE_SIZE];
    while (true)
    {
        sockaddr_in sender{};

        // Xanz - We need the bytes size for later
        int bytes_size = Server::Receive(buffer, sizeof(buffer), &sender);

        // Xanz - We could potentially move this to another thread but the data traffic is so low its not worth the complexity.
        PacketHandler::ParsePacket(reinterpret_cast<uint8_t *>(buffer), bytes_size, sender);

        // Xanz - Clean up any dead servers and reset rate limits.
        Server::Cleanup();

        // Xanz - Yield to reduce CPU spinning
        std::this_thread::yield();
    }

    // Xanz - Cleanup server
    Server::Close();
}