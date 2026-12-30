#include <array>
#include <algorithm>
#include <cstdint>

#include "constants/constants.h"
#include "constants/helper.h"
#include "isomorphism/seven_card_index.h"

using Cards = std::array<uint32_t, HOLE_SIZE + RIVER_SIZE>;
using Configuration = std::array<int, NUM_SUITS>;


struct SuitConfigData
{
    int count = 0;
    uint16_t rankMask = 0;
};


constexpr void sort_suit_config
(
    std::array<SuitConfigData, NUM_SUITS>& suitConfig
)
{
    const auto order = 
    [](
        const SuitConfigData& a,
        const SuitConfigData&b
    )
    {
        return a.count > b.count;
    };

    for (int i = 1; i < NUM_SUITS; ++i)
    {
        SuitConfigData key = suitConfig[i];
        int j = i - 1;
        while (j >= 0 && order(key, suitConfig[j]))
        {
            suitConfig[j + 1] = suitConfig[j];
            --j;
        }
        suitConfig[j + 1] = key;
    }
}


constexpr std::array<SuitConfigData, NUM_SUITS> get_suit_config
(
    const Cards& cards
)
{
    std::array<SuitConfigData, NUM_SUITS> suitConfig {};

    for (const uint32_t card : cards)
    {
        const int suit = __builtin_ctz(card >> NUM_RANKS);
        suitConfig[suit].count += 1;
        suitConfig[suit].rankMask |= (card & 0x1FFFu);
    }

    sort_suit_config(suitConfig);
    return suitConfig;
}


template <std::size_t N>
struct MultisetData
{
    std::array<int, N> multisetSuitIndices {};
    std::size_t multiplicity = 0;
};


template <std::size_t N>
constexpr int index_multiset
(
    MultisetData<N>& multiset
)
{
    for (int i = 1; i < multiset.multiplicity; ++i)
    {
        int key = multiset.multisetSuitIndices[i];
        int j = i - 1;
        while (j >= 0 && multiset.multisetSuitIndices[j] > key)
        {
            multiset.multisetSuitIndices[j + 1] = multiset.multisetSuitIndices[j];
            --j;
        }
        multiset.multisetSuitIndices[j + 1] = key;
    }

    int val = 0;
    for (int i = 0; i < multiset.multiplicity; ++i)
        val += helper::binCoeff(multiset.multisetSuitIndices[i] + i, i + 1);

    return val;
}


constexpr int index_rankset
(
    uint16_t rankMask
)
{
    const int M = __builtin_popcount(rankMask);
    std::array<int, NUM_RANKS> rankSet {};

    for (int i = 0; i < M; ++i)
    {
        const int rank = 31u - __builtin_clz(rankMask);
        rankSet[i] = rank;
        rankMask &= ~(1u << rank);
    }

    int sum = 0;
    for (int i = 1; i <= M; ++i)
        sum += helper::binCoeff(rankSet[i - 1], M - i + 1);

    return sum;
}


const int index_seven_card_hand
(
    const Cards& cards
)
{
    const std::array<SuitConfigData, NUM_SUITS> suitConfig = get_suit_config(cards);
    std::array<int, NUM_SUITS> configIndices {};
    for (int i = 0; i < NUM_SUITS; ++i)
        configIndices[i] = index_rankset(suitConfig[i].rankMask);

    int i = 0;
    int size = 1;
    int localIndex = 0;

    while (i < NUM_SUITS)
    {
        const int M = suitConfig[i].count;
        MultisetData<NUM_SUITS> multiset {};

        int j = i;
        while (j < NUM_SUITS && suitConfig[j].count == M)
            multiset.multisetSuitIndices[multiset.multiplicity++] = configIndices[j++];
        i = j;

        localIndex += size * index_multiset(multiset);
        size *= multiset_colex(M, multiset.multiplicity);
    }

    const Configuration config = 
    {
        suitConfig[0].count,
        suitConfig[1].count,
        suitConfig[2].count,
        suitConfig[3].count
    };

    int offset = 0;
    for (int i = 0; i < NUM_SUIT_CONFIGS; ++i)
    {
        if (config != SUIT_CONFIGS[i]) continue;
        offset = SUIT_CONFIG_OFFSETS[i];
    }

    return offset + localIndex;
}