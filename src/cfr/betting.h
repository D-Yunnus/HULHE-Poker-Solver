#ifndef BETTING_H
#define BETTING_H

#include <vector>
#include <array>
#include <unordered_map>
#include <algorithm>
#include <cstdint>
#include <stdexcept>


#include "evaluation/hand_evaluation.h"
#include "cfr/generate_histories.h"

struct History
{
    Streets street {}; // current street
    std::array<std::vector<Actions>, NUM_BETTING_ROUNDS> betHistories {}; // current and past betting actions
};

// infosets encode all information available to the player
// each infoset corresponds to a specific strategy
struct InfoSet
{
    History history {}; // history
    int bucketindex {}; // abstract bucket the current board belongs to
};



// helper function which returns corresponding bucket size for each street
inline int bucket_size
(
    const Streets street
)
{
    switch (street)
    {
    case PREFLOP: return NUM_PREFLOP_HOLES;
    case FLOP: return NUM_FLOP_BUCKETS;
    case TURN: return NUM_TURN_BUCKETS;
    case RIVER: return NUM_RIVER_BUCKETS;
    default: throw std::invalid_argument("Invalid street");
    }
}


uint64_t index_infoset
(
    const InfoSet& info
);

std::array<double, NUM_PLAYERS> calculate_bets 
(
    const History& history
);

#endif