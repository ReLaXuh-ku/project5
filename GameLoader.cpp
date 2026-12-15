#include "GameLoader.h"

#include "FileValidator.h"
#include "GameMementoCodec.h"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

GameMemento GameLoader::load(const std::string& filename) const
{
    if (filename.empty()) throw std::invalid_argument("Save filename is empty");

    std::ifstream input(filename, std::ios::binary | std::ios::in);
    if (!input.is_open()) throw std::runtime_error("Could not open save file: " + filename);

    input.seekg(0, std::ios::end);
    if (!input) throw std::runtime_error("Could not determine save file size: " + filename);
    const std::streampos end = input.tellg();
    if (end < 0) throw std::runtime_error("Could not determine save file size: " + filename);
    const auto file_size = static_cast<std::uint64_t>(end);
    if (file_size > FileValidator::maximum_file_size)
        throw std::length_error("Save file exceeds 64 MiB limit: " + filename);
    if (file_size < FileValidator::header_size)
        throw std::runtime_error("Truncated save header: " + filename);
    if (file_size > static_cast<std::uint64_t>((std::numeric_limits<std::size_t>::max)()))
        throw std::length_error("Save file size cannot be represented in memory: " + filename);

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file_size));
    input.seekg(0, std::ios::beg);
    if (!input) throw std::runtime_error("Could not seek to save file start: " + filename);
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (input.gcount() != static_cast<std::streamsize>(bytes.size()) || input.bad())
        throw std::runtime_error("Incomplete read from save file: " + filename);
    char extra = 0;
    if (input.get(extra)) throw std::runtime_error("Save file changed while being read or contains trailing data: " + filename);
    if (!input.eof() && input.fail()) throw std::runtime_error("Read error in save file: " + filename);

    const ValidatedPayloadView payload = FileValidator::validate_container(bytes.data(), bytes.size());
    return GameMementoCodec::decode_payload(payload.data, payload.size);
}
