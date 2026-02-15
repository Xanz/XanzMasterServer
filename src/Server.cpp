#include "Server.h"

Server Server::m_Server;

/// @brief Create a UDP server. Supports both linux and windows.
/// @param port The port the server should be created on.
void Server::Create(int port)
{
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // Create UDP socket
    m_Server.m_Socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(m_Server.m_Socket, (sockaddr *)&addr, sizeof(addr));

    // Set non-blocking mode
    u_long mode = 1;
    ioctlsocket(m_Server.m_Socket, FIONBIO, &mode);
#else
    // Create UDP socket
    m_Server.m_Socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_Server.m_Socket < 0)
    {
        LOG_ERROR("Failed to create socket!");
        return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_Server.m_Socket, (sockaddr *)&addr, sizeof(addr)) < 0)
    {
        LOG_ERROR("Failed to bind socket!");
        close(m_Server.m_Socket);
        return;
    }

    // Set non-blocking mode
    int flags = fcntl(m_Server.m_Socket, F_GETFL, 0);
    fcntl(m_Server.m_Socket, F_SETFL, flags | O_NONBLOCK);
#endif
}

int Server::Receive(char *buffer, int buffer_size, sockaddr_in *sender)
{
    int result = 0;
#ifdef _WIN32
    int senderSize = sizeof(sockaddr_in);
    result = recvfrom(m_Server.m_Socket, buffer, buffer_size, 0,
                      (sockaddr *)sender, &senderSize);

    if (result == -1)
    {
        int err = WSAGetLastError();

        if (err != WSAEWOULDBLOCK)
        {
            LOG_ERROR("recvfrom failed: %d", err);
        }
    }
#else
    socklen_t senderSize = sizeof(sockaddr_in);

    result = recvfrom(m_Server.m_Socket, buffer, buffer_size, 0,
                      (sockaddr *)sender, &senderSize);

    if (result < 0)
    {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
        {
            LOG_ERROR("Failed to recv: %i errno: %s", result, strerror(errno));
        }
    }

#endif

    return result;
}

void Server::Close()
{
#ifdef _WIN32
    closesocket(m_Server.m_Socket);
    WSACleanup();
#else
    close(m_Server.m_Socket);
#endif
}

void Server::Send(BitWriter *writer, sockaddr_in remote)
{
#ifdef _WIN32
    int bytesSent = sendto(m_Server.m_Socket,
                           reinterpret_cast<const char *>(writer->GetData()),
                           writer->GetSizeBytes(),
                           0,
                           (sockaddr *)&remote,
                           sizeof(remote));

    if (bytesSent == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        LOG_ERROR("Send to failed: %i", err);
    }
    else
    {
        LOG_INFO("Sent: %i bytes back to sender", bytesSent);
    }
#else
    int bytesSent = sendto(m_Server.m_Socket,
                           reinterpret_cast<const char *>(writer->GetData()),
                           writer->GetSizeBytes(),
                           0,
                           (struct sockaddr *)&remote,
                           sizeof(remote));

    if (bytesSent == -1) // SOCKET_ERROR
    {
        int err = errno;
        LOG_ERROR("Send to failed: %i", err);
    }
    else
    {
        LOG_INFO("Sent: %i bytes back to sender", bytesSent);
    }
#endif
}
