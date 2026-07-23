#include "Server.h"

Server Server::m_Server;
std::vector<game_server_t> Server::m_GameServers;

/// @brief Create a UDP server. Supports both linux and windows.
/// @param port The port the server should be created on.
void Server::Create(int port)
{
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // Xanz - Create UDP socket
    m_Server.m_Socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(m_Server.m_Socket, (sockaddr *)&addr, sizeof(addr));

    // Xanz - Set non-blocking mode
    u_long mode = 1;
    ioctlsocket(m_Server.m_Socket, FIONBIO, &mode);
#else
    // Xanz - Create UDP socket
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

    // Xanz - Set non-blocking mode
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
    else
    {
        if (!HandleClient(*sender))
        {
            LOG_INFO("Ignored incoming client data");
            // Xanz - Return -1 and do not process the data.
            return -1;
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
    else
    {
        if (!HandleClient(*sender))
        {
            LOG_INFO("Ignored incoming client data");
            // Xanz - Return -1 and do not process the data.
            return -1;
        }
    }
#endif

    return result;
}

int Server::GetGameServer(std::string address, int16_t port)
{
    for (int i = 0; i < m_GameServers.size(); i++)
    {
        game_server_t game_server = m_GameServers[i];

        // Xanz - String comp is slow but whatever its unlikely we will be doing this a ton.
        if (game_server.address == address && game_server.port == port)
        {
            // Xanz - Return this index - We are single threaded so no need to worry about changing indexes.
            return i;
        }
    }
    return -1;
}

int Server::GetClient(std::string address)
{
    for (int i = 0; i < m_Server.m_Clients.size(); i++)
    {
        client_info_t client = m_Server.m_Clients[i];

        // Xanz - String comp is slow but whatever its unlikely we will be doing this a ton.
        if (client.address == address)
        {
            // Xanz - Return this index - We are single threaded so no need to worry about changing indexes.
            return i;
        }
    }
    return -1;
}

game_server_t Server::ConvertToGameServer(sockaddr_in sender)
{
    game_server_t result;
    char buffer[INET_ADDRSTRLEN]; // Xanz - Enough for IPv4

    // Xanz - Convert IP address to string
    inet_ntop(AF_INET, &sender.sin_addr, buffer, INET_ADDRSTRLEN);
    result.address = std::string(buffer);

    // Xanz - Convert port from network byte order to host byte order
    result.port = ntohs(sender.sin_port);
    return result;
}

void Server::Cleanup()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    std::chrono::minutes timeout = std::chrono::minutes(12);

    std::vector<game_server_t>::iterator it = std::remove_if(
        m_GameServers.begin(), m_GameServers.end(),
        [&](const game_server_t &s)
        {
            return (now - s.last_heart_beat) > timeout;
        });

    // Xanz - Print removed servers
    for (std::vector<game_server_t>::iterator iter = it; iter != m_GameServers.end(); ++iter)
    {
        LOG_INFO("Removed server: %s:%i", iter->address.c_str(), iter->port);
    }

    // Xanz - Actually erase them
    m_GameServers.erase(it, m_GameServers.end());

    // Xanz - We should clean up the collected clients every so often.
    std::vector<client_info_t>::iterator it_clients = std::remove_if(
        m_Server.m_Clients.begin(), m_Server.m_Clients.end(),
        [&](const client_info_t &s)
        {
            return (now - s.last_request) > timeout;
        });

    // Xanz - Print removed clients
    for (std::vector<client_info_t>::iterator iter = it_clients; iter != m_Server.m_Clients.end(); ++iter)
    {
        LOG_INFO("Removed client: %s", iter->address.c_str());
    }

    // Xanz - Actually erase them
    m_Server.m_Clients.erase(it_clients, m_Server.m_Clients.end());
}

bool Server::HandleClient(sockaddr_in sender)
{
    client_info_t client;

    // Xanz - IPV4 only we don't support IPV6
    char ip_buffer[INET_ADDRSTRLEN];

    // Xanz - Convert IP address to string
    inet_ntop(AF_INET, &sender.sin_addr, ip_buffer, INET_ADDRSTRLEN);
    client.address = std::string(ip_buffer);

    const int index = Server::GetClient(client.address);

    if (index == -1)
    {
        client.last_request = std::chrono::steady_clock::now();
        m_Server.m_Clients.push_back(client);
        LOG_INFO("Added client: %s", client.address.c_str());
    }
    else
    {
        // Xanz - Handle rate limiting
        std::chrono::seconds timeout = std::chrono::seconds(15);

        std::chrono::steady_clock::time_point current_time = std::chrono::steady_clock::now();

        // If the timeout is exceeded reset timer.
        if ((current_time - m_Server.m_Clients[index].last_request) >= timeout)
        {
            // Xanz - Reset the heartbeat for this client and allow for data to processed.
            m_Server.m_Clients[index].last_request = current_time;
            m_Server.m_Clients[index].num_requests = 1;
            return true;
        }

        // Xanz - If the timeout is not exceeded do not reset the heartbeat.
        if (m_Server.m_Clients[index].num_requests >= 5)
        {
            LOG_INFO("Client is rate limited %i, num requests %i", index, m_Server.m_Clients[index].num_requests);
            return false;
        }

        // Increment the number of requests.
        m_Server.m_Clients[index].num_requests++;
    }

    return true;
}

void Server::WriteAddress(BitWriter *writer, game_server_t *server)
{
    in_addr addr{};

    // Xanz - Convert string IP back to binary form
    if (inet_pton(AF_INET, server->address.c_str(), &addr) != 1)
    {
        LOG_ERROR("Invalid IP address, failed to convert to bin form");
    }

    uint8_t *ipBytes = reinterpret_cast<uint8_t *>(&addr.s_addr);

    // Xanz - Write 4 bytes of IP
    for (int i = 0; i < 4; ++i)
        writer->WriteByte(ipBytes[i]);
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

    if (bytesSent == -1) // Xanz - SOCKET_ERROR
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
