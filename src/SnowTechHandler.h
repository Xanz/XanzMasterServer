#pragma once
#include "Logger.h"
#include "BitReader.h"
#include "Server.h"

class SnowTechHandler
{
public:
    static void GetServersPacket(BitReader *reader, sockaddr_in sender);
    static void GetHeartbeatPacket(BitReader *reader, sockaddr_in sender);
    static void ReadHeader(BitReader *reader, std::string *command);

    static void ProcessPacket(const uint8_t *data, int byteSize, sockaddr_in sender);
};