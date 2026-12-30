#ifndef GENERATE_HISTORIES_H
#define GENERATE_HISTORIES_H

#include <map>
#include <array>
#include <vector>
#include <algorithm>

#include "cfr/generate_histories.h"
#include "constants/constants.h"

enum Streets
{
    PREFLOP = 0,
    FLOP,
    TURN,
    RIVER
};

enum Actions
{
    FOLD = 0,
    CALL,
    RAISE
};

// global map of possible betting action histories on a single street
// each history of bet actions correspond to a number
inline std::map<std::vector<Actions>, int> HISTORIES;



std::array<bool, NUM_ACTIONS> get_legal_actions
(
    const std::vector<Actions>& streetHistory
);

void load_histories();

#endif