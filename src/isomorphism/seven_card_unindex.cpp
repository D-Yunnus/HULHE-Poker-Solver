#include <array>

#include "constants/constants.h"
#include "isomorphism/seven_card_index.h"
#include "isomorphism/seven_card_unindex.h"

using Configuration = std::array<int, NUM_SUITS>;


struct LocalIndexData
{
    Configuration config {};
    int localIndex = 0;
};


LocalIndexData get_local_index
(
    const int index
)
{
    LocalIndexData local {};

    for (int i = NUM_SUIT_CONFIGS - 1; i >= 0; --i)
    {
        if (index < SUIT_CONFIG_OFFSETS[i]) continue;
        local.localIndex = index - SUIT_CONFIG_OFFSETS[i];
        local.config = SUIT_CONFIGS[i];
        return local;
    }

    return local;
}


struct SuitConfigData
{
    Configuration reducedConfig {};
    std::array<int, NUM_SUITS> multiplicities {};
    int countUniqueRanksets = 0;
};


const SuitConfigData get_reduced_config
(
    const Configuration& config
)
{
    SuitConfigData reduced {};

    int i = 0;
    while (i < NUM_SUITS)
    {
        int j = i;
        while (j < NUM_SUITS && config[i] == config[j])
            ++j;

        if (config[i] != 0)
        {
            reduced.reducedConfig[reduced.countUniqueRanksets] = config[i];
            reduced.multiplicities[reduced.countUniqueRanksets] = j - i;
            ++reduced.countUniqueRanksets;
        }
        i = j;
    }

    return reduced;
}


using RankSetIndices = std::array<int, NUM_SUITS>;


const RankSetIndices get_rankset_indices
(
    const int localIndex,
    const SuitConfigData& reduced
)
{
    RankSetIndices indices {};
    if (reduced.countUniqueRanksets == 0)
        return indices;

    int index = localIndex;
    for (int i = reduced.countUniqueRanksets - 1; i > 0; --i)
    {
        int size = 1;
        for (int j = 0; j < i; ++j)
            size *= multiset_colex(reduced.reducedConfig[j], reduced.multiplicities[j]);

        indices[i] = index / size;
        index = index % size;
    }

    indices[0] = index;
    return indices;
}


using SuitedIndices = std::array<int, NUM_SUITS>;


const SuitedIndices get_suited_indices
(
    const int ranksetIndex,
    const int multiplicity
)
{
    SuitedIndices indices {};

    if (multiplicity == 1)
    {
        indices[0] = ranksetIndex;
        return indices;
    }

    int index = ranksetIndex;
    for (int i = multiplicity; i > 0; --i)
    {
        int k = i - 1;
        while (helper::binCoeff(k + 1, i) <= index)
            ++k;

        indices[i - 1] = k - (i - 1);
        index -= helper::binCoeff(k, i);
    }

    return indices;
}


struct RankSet
{
    std::array<int, HOLE_SIZE + RIVER_SIZE> ranks {};
    int numRanks = 0;
};

const RankSet get_suited_card_ranks
(
    const int suitIndex,
    const int M
)
{
    RankSet rankset {};

    int index = suitIndex;
    for (int i = M; i > 0; --i)
    {
        int j = i - 1;
        while (helper::binCoeff(j + 1, i) <= index)
            ++j;

        rankset.ranks[rankset.numRanks++] = j;
        index -= helper::binCoeff(j, i);
    }

    return rankset;
}


const Cards unindex_seven_card_hand
(
    const int index
)
{
    const LocalIndexData local = get_local_index(index);
    const SuitConfigData reduced = get_reduced_config(local.config);
    const RankSetIndices ranksetIndices = get_rankset_indices(local.localIndex, reduced);

    SuitedIndices suitIndices {};
    int suitIndexCount = 0;
    for (int i = 0; i < reduced.countUniqueRanksets; ++i)
    {
        const SuitedIndices indices = get_suited_indices(ranksetIndices[i], reduced.multiplicities[i]);
        for (int k = reduced.multiplicities[i] - 1; k >=0; --k)
            suitIndices[suitIndexCount++] = indices[k];
    }

    Cards cards {};
    int writer = 0;
    for (int i = 0; i < NUM_SUITS; ++i)
    {
        const int M = local.config[i];
        if (M == 0) continue;

        const RankSet rankset = get_suited_card_ranks(suitIndices[i], M);

        for (int j = 0; j < rankset.numRanks; ++j)
            cards[writer++] = (1u << (i + NUM_RANKS)) | (1u << rankset.ranks[j]);
    }

    return cards;
}