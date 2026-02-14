#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include "BitReader.h"
#include "BitWriter.h"
#include "PacketHandler.h"

int main()
{
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(27650);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr *)&addr, sizeof(addr));

    // Set non-blocking mode
    u_long mode = 1; // 1 = non-blocking
    ioctlsocket(sock, FIONBIO, &mode);

    char buffer[MAX_MESSAGE_SIZE];
    while (true)
    {
        sockaddr_in sender{};
        int senderSize = sizeof(sender);

        int result = recvfrom(sock, buffer, sizeof(buffer), 0,
                              (sockaddr *)&sender, &senderSize);

        PacketHandler::ParsePacket(sock, reinterpret_cast<uint8_t *>(buffer), result, sender);

        PacketHandler::CleanupGameServers();
        // Prevent 100% CPU spin
        Sleep(1); // 1 millisecond
    }

    closesocket(sock);
    WSACleanup();
}