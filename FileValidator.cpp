#include "FileValidator.h"

#include "GameMementoCodec.h"

#include <stdexcept>

namespace
{
    constexpr char signature[] = "GAME_SAVE_V1";

    std::uint16_t read_u16(const std::uint8_t* data)
    {
        return static_cast<std::uint16_t>(data[0] | (static_cast<std::uint16_t>(data[1]) << 8));
    }

    std::uint32_t read_u32(const std::uint8_t* data)
    {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) value |= static_cast<std::uint32_t>(data[i]) << (8 * i);
        return value;
    }

    std::uint64_t read_u64(const std::uint8_t* data)
    {
        std::uint64_t value = 0;
        for (int i = 0; i < 8; ++i) value |= static_cast<std::uint64_t>(data[i]) << (8 * i);
        return value;
    }
}

ValidatedPayloadView FileValidator::validate_container(const std::uint8_t* data, std::size_t size)
{
    if (size > maximum_file_size) throw std::length_error("Save file exceeds 64 MiB limit");
    if (size < header_size) throw std::runtime_error("Truncated save header");
    if (data == nullptr) throw std::invalid_argument("Null save file buffer");

    for (std::size_t i = 0; i < 12; ++i)
        if (data[i] != static_cast<std::uint8_t>(signature[i]))
            throw std::runtime_error("Invalid save signature");

    const std::uint16_t version = read_u16(data + 12);
    if (version != current_format_version) throw std::runtime_error("Unsupported file format version");

    const std::uint64_t payload_size = read_u64(data + 14);
    if (payload_size > maximum_file_size - header_size)
        throw std::length_error("Payload exceeds maximum save file size");
    if (payload_size != static_cast<std::uint64_t>(size - header_size))
        throw std::runtime_error("Payload size does not match file length");

    const std::uint32_t expected_crc = read_u32(data + 22);
    const std::uint8_t* payload = data + header_size;
    const std::uint32_t actual_crc = GameMementoCodec::crc32(payload, static_cast<std::size_t>(payload_size));
    if (actual_crc != expected_crc) throw std::runtime_error("Payload CRC32 mismatch");
    return { payload, static_cast<std::size_t>(payload_size) };
}
