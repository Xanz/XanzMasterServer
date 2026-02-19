#include "PacketHandler.h"
#include "BitReader.h"
#include "BitWriter.h"
#include <iostream>
#include "Logger.h"
#include <algorithm>
#include "PreyHandler.h"

#define MAX_MESSAGE_SIZE 16384

// Define these to print debug messages for the packet types.
// #define DEBUG_PACKET_HEADER
// #define DEBUG_GET_SERVERS_PACKET

game_type_e PacketHandler::m_Game;

void PacketHandler::SetGame(std::string game)
{
    if (!game.empty())
    {
        LOG_INFO("Attempting to select game: %s", game.c_str());

        if (game == "prey")
        {
            m_Game = GAME_TYPE_PREY;
        }
        else if (game == "q3")
        {
            m_Game = GAME_TYPE_QUAKE3;
        }
        else if (game == "st")
        {
            m_Game = GAME_TYPE_SNOWTECH;
        }
        else
        {
            LOG_WARNING("Could not find game: %s setting to SnowTech.", game.c_str());
            m_Game = GAME_TYPE_SNOWTECH;
        }
    }
    else
    {
        m_Game = GAME_TYPE_SNOWTECH;
        LOG_INFO("No game specified. Setting to SnowTech.");
    }
}

void PacketHandler::ParsePacket(const uint8_t *data, int byteSize, sockaddr_in sender)
{
    switch (m_Game)
    {
    case GAME_TYPE_PREY:
        PreyHandler::ProcessPacket(data, byteSize, sender);
        break;
    }
}
