#ifndef SCORE_LOADER_H
#define SCORE_LOADER_H

#include <array>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <unordered_map>

#include "constants/constants.h"
#include "isomorphism/seven_card_index.h"

inline std::unordered_map<uint64_t, uint32_t> PRECOMPUTED_SCORES {};

inline void load_scores()
{
    const std::filesystem::path filePath = "src/evaluation/bin/precomputed_score.bin";
    std::ifstream input(filePath, std::ios::binary);

    if (!input)
        throw std::runtime_error("Could not open precomputed score file");

    for (int i = 0; i < NUM_SEVEN_CARD_HANDS; ++i)
    {
        uint64_t key = 0;
        input.read(reinterpret_cast<char*>(&key), sizeof(key));

        uint32_t score = 0;
        input.read(reinterpret_cast<char*>(&score), sizeof(score));

        if (!input)
            throw std::runtime_error("Precomputed score file is incomplete");

        PRECOMPUTED_SCORES.emplace(key, score);
    }
}

inline uint32_t get_score(const Cards& cards)
{
    const uint64_t key = key_hand(cards);
    return PRECOMPUTED_SCORES.find(key)->second;
}

#endif