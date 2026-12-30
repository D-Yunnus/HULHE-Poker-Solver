#ifndef LOAD_RIVER_EQUITY_H
#define LOAD_RIVER_EQUITY_H

#include <filesystem>
#include <fstream>
#include <iostream>

#include <vector>

#include "constants/constants.h"

using Cards = std::array<uint32_t, HOLE_SIZE + RIVER_SIZE>;
using TurnCards = std::array<uint32_t, HOLE_SIZE + TURN_SIZE>;
using FlopCards = std::array<uint32_t, HOLE_SIZE + FLOP_SIZE>;

using RiverHistogram = std::array<float, 3>;

inline std::vector<float> PRECOMPUTED_RIVER_EQUITY(NUM_RIVER_BOARDS);
inline std::vector<float> PRECOMPUTED_TURN_EQUITY(NUM_TURN_BOARDS);
inline std::vector<float> PRECOMPUTED_FLOP_EQUITY(NUM_FLOP_BOARDS);

template <std::size_t STREET_SIZE, std::size_t NUM_BOARDS>
void load_equity()
{
    std::filesystem::path filePath {};

    if constexpr (STREET_SIZE == RIVER_SIZE)
        filePath = "src/metrics/bin/precomputed_river_equity.bin";
    else if constexpr (STREET_SIZE == TURN_SIZE)
        filePath = "src/metrics/bin/precomputed_turn_equity.bin";
    else if constexpr (STREET_SIZE == FLOP_SIZE)
        filePath = "src/metrics/bin/precomputed_flop_equity.bin";

    std::ifstream input(filePath, std::ios::binary);

    for (int i = 0; i < NUM_BOARDS; ++i)
    {
        float equity = 0.0;
        input.read(reinterpret_cast<char*>(&equity), sizeof(equity));
        
        if constexpr (STREET_SIZE == RIVER_SIZE)
            PRECOMPUTED_RIVER_EQUITY[i] = equity;
        else if constexpr (STREET_SIZE == TURN_SIZE)
            PRECOMPUTED_TURN_EQUITY[i] = equity;
        else if constexpr (STREET_SIZE == FLOP_SIZE)
            PRECOMPUTED_FLOP_EQUITY[i] = equity;
    }
}


const double get_river_equity
(
    const Cards& cards
)
{
    const int index = index_cards<RIVER_SIZE>(cards);
    return PRECOMPUTED_RIVER_EQUITY[index];
}


const double get_turn_equity
(
    const TurnCards& cards
)
{
    const int index = index_cards<TURN_SIZE>(cards);
    return PRECOMPUTED_TURN_EQUITY[index];
}


const double get_flop_equity
(
    const FlopCards& cards
)
{
    const int index = index_cards<FLOP_SIZE>(cards);
    return PRECOMPUTED_FLOP_EQUITY[index];
}

template <const std::size_t STREET_SIZE>
const double get_equity
(
    const std::array<uint32_t, HOLE_SIZE + STREET_SIZE>& cards
)
{
    if constexpr (STREET_SIZE == FLOP_SIZE)
        return get_flop_equity(cards);
    else if constexpr (STREET_SIZE == TURN_SIZE)
        return get_turn_equity(cards);
    else if constexpr (STREET_SIZE == RIVER_SIZE)
        return get_river_equity(cards);

    return 0.0;
}

#endif