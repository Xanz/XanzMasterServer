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
        std::memset(m_Buffer, 0, MAX_MESSAGE_SIZE);
        m_BitIndex = 0;
    }

    void WriteByte(const uint8_t value)
    {
        WriteBits(value, 8);
    }

    void WriteBits(const uint32_t value, const int numBits)
    {
        if (m_BitIndex + numBits > MAX_MESSAGE_SIZE * 8)
        {
            LOG_ERROR("Message overflow!");
        }

        for (int i = 0; i < numBits; ++i)
        {
            const size_t byteIndex = m_BitIndex / 8;
            const int bitOffset = m_BitIndex % 8;

            const uint8_t bit = (value >> i) & 1;

            if (bit)
                m_Buffer[byteIndex] |= (1 << bitOffset);

            m_BitIndex++;
        }
    }

    void WriteShort(const int16_t value)
    {
        WriteBits(static_cast<uint16_t>(value), 16);
    }

    void WriteInt(const int32_t value)
    {
        WriteBits(static_cast<uint32_t>(value), 32);
    }

    void WriteString(const std::string &str)
    {
        size_t requiredBits = (str.size() + 1) * 8;

        // Xanz - This is a potential bug? I need to have a closer look.
        if (m_BitIndex + requiredBits > MAX_MESSAGE_SIZE * 8)
        {
            LOG_ERROR("Message overflow (string too large)");
        }

        // Xanz - Not a massive fan of this
        for (char c : str)
        {
            WriteBits(static_cast<uint8_t>(c), 8);
        }

        // Xanz - null terminator for c string
        WriteBits(0, 8);
    }

    const uint8_t *GetData() const
    {
        return m_Buffer;
    }

    size_t GetSizeBytes() const
    {
        return (m_BitIndex + 7) / 8;
    }

private:
    uint8_t m_Buffer[MAX_MESSAGE_SIZE];
    size_t m_BitIndex = 0;
};