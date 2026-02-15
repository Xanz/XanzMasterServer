#include <iostream>
#include "BitReader.h"
#include "BitWriter.h"
#include "PacketHandler.h"
#include "Server.h"
#include <thread>

#define MASTER_SERVER_PORT 27650

int main()
{
    Server::Create(MASTER_SERVER_PORT);

    char buffer[MAX_MESSAGE_SIZE];
    while (true)
    {
        sockaddr_in sender{};

        int bytes_size = Server::Receive(buffer, sizeof(buffer), &sender);

        PacketHandler::ParsePacket(reinterpret_cast<uint8_t *>(buffer), bytes_size, sender);

        PacketHandler::CleanupGameServers();

        // Yield to reduce CPU spinning
        std::this_thread::yield();
    }

    // Cleanup server
    Server::Close();
}