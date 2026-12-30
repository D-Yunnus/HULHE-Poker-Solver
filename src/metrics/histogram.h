#ifndef EQUITY_HISTOGRAM_H
#define EQUITY_HISTOGRAM_H

#include <cstdint>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

#include "evaluation/hand_evaluation.h"
#include "evaluation/suit_isomorphism.h"
#include "constants/helper.h"
#include "metrics/load_equity.h"


// construct the equity histogram
template <const std::size_t BIN_NUMS, const std::size_t STREET_SIZE>
inline std::array<float, BIN_NUMS> equity_histogram
(
    const std::array<uint32_t, HOLE_SIZE + STREET_SIZE>& cards
)
{
    static_assert(STREET_SIZE == TURN_SIZE || STREET_SIZE == FLOP_SIZE,
        "equity histograms are supported only for flop and turn boards");
    static_assert(BIN_NUMS > 0, "an equity histogram must have at least one bin");

    std::array<uint32_t, HOLE_SIZE + STREET_SIZE + 1> nextCards {};
    for (int i = 0; i < HOLE_SIZE + STREET_SIZE; ++i)
        nextCards[i] = cards[i];

    // construct a rank mask for all ranks present for each suit
    std::array<uint32_t, NUM_SUITS> suitRankMask {};
    for (const uint32_t card : cards)
    {
        const int suit = __builtin_ctz(card >> NUM_RANKS);
        suitRankMask[suit] |= (card & 0x1FFFu);
    }

    constexpr float increment = 1.0f / static_cast<float>(NUM_CARDS - HOLE_SIZE - STREET_SIZE);
    
    // equity falls in interval [0,1]
    // divide this interval into bins
    std::array<float, BIN_NUMS> histogram {};

    // enumerate over drawing one additional community card
    for (int i = 0; i < NUM_CARDS; ++i)
    {
        std::array<uint32_t, HOLE_SIZE + STREET_SIZE + 1> next = nextCards;

        const int suit = i / NUM_RANKS;
        const int rank = i % NUM_RANKS;
        const uint32_t card = bitwise_card(static_cast<Ranks>(rank), static_cast<Suits>(suit));

        if ((card & suitRankMask[suit]) != 0) continue;

        next[HOLE_SIZE + STREET_SIZE] = card;
        const double equity = get_equity<STREET_SIZE + 1>(next);

        int binIndex = static_cast<int>(equity * static_cast<double>(BIN_NUMS));
        if (binIndex < 0)
            binIndex = 0;
        if (binIndex >= static_cast<int>(BIN_NUMS))
            binIndex = static_cast<int>(BIN_NUMS) - 1;

        histogram[binIndex] += increment;
    }

    return histogram;
}

// computes Earth Mover's Distance (Wasserstein metric) between two equity histograms
template <typename Value, const std::size_t BINNUMS>
double compute_EDM(
    const std::array<Value, BINNUMS>& histogram1,
    const std::array<Value, BINNUMS>& histogram2)
{
    constexpr double binWidth = 1.0 / static_cast<double>(BINNUMS);
    double cumulativeDifference = 0.0;
    double EDM = 0.0;

    // standard procedural EDM calculator for 1D ordered sets
    for (std::size_t i = 0; i < BINNUMS; ++i)
    {
        cumulativeDifference += histogram1[i] - histogram2[i];
        EDM += std::abs(cumulativeDifference);
    }

    return binWidth * EDM;
}

#endif