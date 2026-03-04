#pragma once
#include "Logger.h"
#include "BitReader.h"
#include "Server.h"

class PreyHandler
{
public:
    static void CreateServerPacket(BitReader *reader, sockaddr_in sender);
    static void CreateHeartbeatPacket(sockaddr_in sender);
    static bool ReadHeader(BitReader *reader, std::string *command);

    static void ProcessPacket(const uint8_t *data, int byteSize, sockaddr_in sender);
};