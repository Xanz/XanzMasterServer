#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <stdexcept>

#ifndef MAX_MESSAGE_SIZE
#define MAX_MESSAGE_SIZE 16384
#endif

/// @brief bitwriter to handle different id tech packets
class BitWriter
{
public:
    BitWriter() { Clear(); }

    void Clear()
    {
        std::memset(buffer, 0, MAX_MESSAGE_SIZE);
        bitIndex = 0;
    }

    void WriteByte(uint8_t value)
    {
        WriteBits(value, 8);
    }

    void WriteBits(uint32_t value, int numBits)
    {
        if (bitIndex + numBits > MAX_MESSAGE_SIZE * 8)
            LOG_ERROR("Message overflow!");

        for (int i = 0; i < numBits; ++i)
        {
            size_t byteIndex = bitIndex / 8;
            int bitOffset = bitIndex % 8;

            uint8_t bit = (value >> i) & 1;

            if (bit)
                buffer[byteIndex] |= (1 << bitOffset);

            bitIndex++;
        }
    }

    void WriteShort(int16_t value)
    {
        WriteBits(static_cast<uint16_t>(value), 16);
    }

    void WriteInt(int32_t value)
    {
        WriteBits(static_cast<uint32_t>(value), 32);
    }

    void WriteString(const std::string &str)
    {
        size_t requiredBits = (str.size() + 1) * 8;

        // This is a potential bug? I need to have a closer look.
        if (bitIndex + requiredBits > MAX_MESSAGE_SIZE * 8)
            LOG_ERROR("Message overflow (string too large)");

        for (char c : str)
            WriteBits(static_cast<uint8_t>(c), 8);

        // null terminator for c string
        WriteBits(0, 8);
    }

    void WriteByteAlign()
    {
        if (bitIndex % 8 != 0)
            bitIndex += (8 - (bitIndex % 8));
    }

    const uint8_t *GetData() const
    {
        return buffer;
    }

    size_t GetSizeBytes() const
    {
        return (bitIndex + 7) / 8;
    }

private:
    uint8_t buffer[MAX_MESSAGE_SIZE];
    size_t bitIndex = 0;
};