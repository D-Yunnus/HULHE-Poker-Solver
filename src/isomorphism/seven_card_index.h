#ifndef SEVEN_CARD_INDEX_H
#define SEVEN_CARD_INDEX_H

#include <array>
#include <algorithm>
#include <cstdint>

#include "constants/constants.h"
#include "constants/helper.h"

using Cards = std::array<uint32_t, HOLE_SIZE + RIVER_SIZE>;
using Configuration = std::array<int, NUM_SUITS>;

constexpr std::size_t COUNT_SUIT_CONFIGS()
{

    const auto min =
    [](
        const int a,
        const int b
    )
    {
        return a > b ? b : a;
    };

    std::size_t count = 0;
    constexpr int HAND_SIZE = HOLE_SIZE + RIVER_SIZE;

    for (int c1 = HAND_SIZE; c1 > -1; --c1)
        for (int c2 = min(c1, HAND_SIZE - c1); c2 > -1; --c2)
            for (int c3 = min(c2, HAND_SIZE - c1 - c2); c3 > -1; --c3)
            {
                const int c4 = HAND_SIZE - c1 - c2 - c3;
                if (c4 > c3) continue;
                ++count;
            }

    return count;
}


constexpr std::size_t NUM_SUIT_CONFIGS = COUNT_SUIT_CONFIGS();


constexpr std::array<Configuration, NUM_SUIT_CONFIGS> LIST_SUIT_CONFIGS()
{
    std::array<Configuration, NUM_SUIT_CONFIGS> list {};
    std::size_t count = 0;

    const auto min =
    [](
        const int a,
        const int b
    )
    {
        return a > b ? b : a;
    };

    constexpr int HAND_SIZE = HOLE_SIZE + RIVER_SIZE;
    for (int c1 = HAND_SIZE; c1 > -1; --c1)
        for (int c2 = min(c1, HAND_SIZE - c1); c2 > -1; --c2)
            for (int c3 = min(c2, HAND_SIZE - c1 - c2); c3 > -1; --c3)
            {
                const int c4 = HAND_SIZE - c1 - c2 - c3;
                if (c4 > c3) continue;
                Configuration config = {c1, c2, c3, c4};
                list[count++] = config;
            }
    
    return list;
}


constexpr std::array<Configuration, NUM_SUIT_CONFIGS> SUIT_CONFIGS = LIST_SUIT_CONFIGS();


constexpr int colex
(
    const int N,
    const int M
)
{
    return helper::binCoeff(N, M);
}


constexpr int multiset_colex
(
    const int M,
    const int multiplicity
)
{
    return helper::binCoeff(colex(NUM_RANKS, M) + multiplicity - 1, multiplicity);
}


constexpr std::array<int, NUM_SUIT_CONFIGS + 1> LIST_SUIT_CONFIG_OFFSETS()
{
    std::array<int, NUM_SUIT_CONFIGS + 1> list {};
    int offset = 0;
    list[0] = offset;

    for (int k = 0; k < NUM_SUIT_CONFIGS; ++k)
    {
        const Configuration config = SUIT_CONFIGS[k];
        int size = 1;
        int i = 0;

        while (i < NUM_SUITS)
        {
            const int M = config[i];
            int j = i;

            while (j < NUM_SUITS && config[j] == M)
                ++j;

            const int diff = j - i;
            i = j;

            size *= helper::binCoeff(colex(NUM_RANKS, M) + diff - 1, diff);
        }
        offset += size;
        list[k + 1] = offset;
    }

    return list;
}

constexpr std::array<int, NUM_SUIT_CONFIGS + 1> SUIT_CONFIG_OFFSETS = LIST_SUIT_CONFIG_OFFSETS();

const int index_seven_card_hand
(
    const Cards& cards
);

#endif