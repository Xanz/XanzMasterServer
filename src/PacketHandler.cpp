#include "PacketHandler.h"
#include "BitReader.h"
#include "BitWriter.h"
#include <iostream>
#include "Logger.h"
#include <algorithm>
#include "PreyHandler.h"
#include "Quake3Handler.h"
#include "Quake4Handler.h"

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
        else if (game == "doom3") // Xanz - Doom 3 is the same as prey
        {
            m_Game = GAME_TYPE_PREY;
        }
        else if (game == "quake3") // Xanz - Quake 3
        {
            m_Game = GAME_TYPE_QUAKE3;
        }
        else if (game == "quake4") // Xanz - Quake 4
        {
            m_Game = GAME_TYPE_QUAKE4;
        }
        else
        {
            LOG_WARNING("Could not find game: %s setting to Doom 3/Prey.", game.c_str());
            m_Game = GAME_TYPE_PREY;
        }
    }
    else
    {
        m_Game = GAME_TYPE_PREY;
        LOG_INFO("No game specified. Setting to Doom 3/Prey.");
    }
}

void PacketHandler::ParsePacket(const uint8_t *data, int byteSize, sockaddr_in sender)
{
    switch (m_Game)
    {
    case GAME_TYPE_PREY:
        PreyHandler::ProcessPacket(data, byteSize, sender);
        break;
    case GAME_TYPE_QUAKE3:
        Quake3Handler::ProcessPacket(data, byteSize, sender);
        break;
    case GAME_TYPE_QUAKE4:
        Quake4Handler::ProcessPacket(data, byteSize, sender);
        break;
    }
}
