#pragma once
#include <cstdint>
#include <string>
#include "Logger.h"

/// @brief bitreader to handle different id tech packets
class BitReader
{
public:
    BitReader(const uint8_t *data, size_t byteSize)
        : data(data),
          totalBits(byteSize * 8),
          bitIndex(0) {}

    uint32_t ReadBits(int numBits)
    {
        if (bitIndex + numBits > totalBits)
            LOG_WARNING("Read past end of buffer");

        uint32_t value = 0;

        for (int i = 0; i < numBits; ++i)
        {
            size_t byteIndex = bitIndex / 8;
            int bitOffset = bitIndex % 8;

            uint8_t bit = (data[byteIndex] >> bitOffset) & 1;
            value |= (bit << i);

            bitIndex++;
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

        while ((c = static_cast<char>(ReadBits(8))) != '\0')
        {
            result += c;
        }

        return result;
    }

private:
    const uint8_t *data;
    size_t totalBits;
    size_t bitIndex;
};