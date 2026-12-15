#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "GameMemento.h"

class GameMementoCodec
{
public:
    static constexpr std::size_t header_size = 26;
    static constexpr std::uint64_t maximum_file_size = 64ULL * 1024ULL * 1024ULL;

    static std::uint32_t crc32(const std::uint8_t* data, std::size_t size);
    static std::vector<std::uint8_t> encode_payload(const GameMemento& memento);
    static GameMemento decode_payload(const std::uint8_t* data, std::size_t size);
    static std::vector<std::uint8_t> encode_file(const GameMemento& memento);
    static GameMemento decode_file(const std::uint8_t* data, std::size_t size);
};
