#pragma once
#include <cstdint>
#include <string>
#include "Logger.h"

/// @brief bitreader to handle different id tech packets
class BitReader
{
public:
    BitReader(const uint8_t *data, const size_t byteSize)
        : m_Data(data),
          m_TotalBits(byteSize * 8),
          m_BitIndex(0) {}

    uint32_t ReadBits(const int numBits)
    {
        if (m_BitIndex + numBits > m_TotalBits)
        {
            // Xanz - This is technically fine I guess - Quake 3 packets seem to trigger this more
            LOG_WARNING("Read past end of buffer");
        }

        uint32_t value = 0;

        for (int i = 0; i < numBits; ++i)
        {
            size_t byteIndex = m_BitIndex / 8;
            int bitOffset = m_BitIndex % 8;

            uint8_t bit = (m_Data[byteIndex] >> bitOffset) & 1;
            value |= (bit << i);

            m_BitIndex++;
        }

        return value;
    }

    int16_t ReadShort()
    {
        return static_cast<int16_t>(ReadBits(16));
    }

    int32_t ReadInt()
    {
        return static_cast<int32_t>(ReadBits(32));
    }

    std::string ReadString()
    {
        std::string result;
        char c;

        // Xanz - Read until end of string
        while ((c = static_cast<char>(ReadBits(8))) != '\0')
        {
            result += c;
        }

        return result;
    }

private:
    const uint8_t *m_Data;
    size_t m_TotalBits;
    size_t m_BitIndex;
};