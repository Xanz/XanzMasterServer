#include "PacketHandler.h"
#include "BitReader.h"
#include "BitWriter.h"
#include <iostream>
#include "Logger.h"
#include <algorithm>
#include "PreyHandler.h"
#include "SnowTechHandler.h"

#define MAX_MESSAGE_SIZE 16384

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
        else if (game == "doom3") // Doom 3 is the same as prey
        {
            m_Game = GAME_TYPE_PREY;
        }
        else if (game == "quake3") // Quake 3 is the same as SnowTech for now
        {
            m_Game = GAME_TYPE_SNOWTECH;
        }
        else if (game == "snowtech")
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
    case GAME_TYPE_SNOWTECH:
        SnowTechHandler::ProcessPacket(data, byteSize, sender);
        break;
    }
}
