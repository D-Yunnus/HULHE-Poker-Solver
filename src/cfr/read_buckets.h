#ifndef READ_BUCKET_H
#define READ_BUCKET_H

#include <fstream>
#include <iostream>
#include <filesystem>
#include <array>
#include <bit>
#include <cstdint>
#include <string>
#include <stdexcept>

#include "constants/constants.h"
#include "cfr/betting.h"

// Load raw little-endian int32 bucket IDs, one per board index.
template <std::size_t BOARD_NUM>
inline std::array<std::int32_t, BOARD_NUM> get_buckets_from_bin()
{
    static_assert(std::endian::native == std::endian::little,
                  "Bucket binary files require a little-endian host");

    // The binary files directory for each street.
    std::filesystem::path path {};
    if (BOARD_NUM == NUM_FLOP_BOARDS)
        path = "data/abstractions/flop_buckets.bin";
    if (BOARD_NUM == NUM_TURN_BOARDS)
        path = "data/abstractions/turn_buckets.bin";
    if (BOARD_NUM == NUM_RIVER_BOARDS)
        path = "data/abstractions/river_buckets.bin";

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Unable to open bucket file: " + path.string());

    std::array<std::int32_t, BOARD_NUM> bucketList {};
    file.read(reinterpret_cast<char*>(bucketList.data()),
              static_cast<std::streamsize>(sizeof(bucketList)));
    if (file.gcount() != static_cast<std::streamsize>(sizeof(bucketList)))
        throw std::runtime_error("Bucket file has an unexpected size: " + path.string());

    return bucketList;
}

#ifndef BUCKETS
#define BUCKETS

const std::array<std::int32_t, NUM_FLOP_BOARDS> FLOP_BUCKETS = get_buckets_from_bin<NUM_FLOP_BOARDS>();
const std::array<std::int32_t, NUM_TURN_BOARDS> TURN_BUCKETS = get_buckets_from_bin<NUM_TURN_BOARDS>();
const std::array<std::int32_t, NUM_RIVER_BOARDS> RIVER_BUCKETS = get_buckets_from_bin<NUM_RIVER_BOARDS>();

#endif

#endif