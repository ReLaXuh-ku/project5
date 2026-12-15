#pragma once

#include <cstddef>
#include <cstdint>

struct ValidatedPayloadView
{
    const std::uint8_t* data;
    std::size_t size;
};

class FileValidator
{
public:
    static constexpr std::uint16_t current_format_version = 1;
    static constexpr std::size_t header_size = 26;
    static constexpr std::uint64_t maximum_file_size = 64ULL * 1024ULL * 1024ULL;

    static ValidatedPayloadView validate_container(const std::uint8_t* data, std::size_t size);
};
