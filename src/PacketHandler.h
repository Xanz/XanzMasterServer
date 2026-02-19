#pragma once
#include <cstdint>
#include "BitReader.h"
#include "BitWriter.h"
#include <vector>
#include <chrono>
#include "Server.h"

enum game_type_e
{
    GAME_TYPE_PREY,
    GAME_TYPE_QUAKE3,
    GAME_TYPE_SNOWTECH
};

class PacketHandler
{
public:
    static void ParsePacket(const uint8_t *data, int byteSize, sockaddr_in sender);

    static void SetGame(std::string game);

    static game_type_e GetGame() { return m_Game; };

private:
    static game_type_e m_Game;
};