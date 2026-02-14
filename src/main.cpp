#include <iostream>
#include "BitReader.h"
#include "BitWriter.h"
#include "PacketHandler.h"
#include "Server.h"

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
        // Prevent 100% CPU spin
        Sleep(1); // 1 millisecond
    }

    // Cleanup server
    Server::Close();
}