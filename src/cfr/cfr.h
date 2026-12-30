#ifndef CFR_H
#define CFR_H

#include <array>
#include <vector>
#include <map>
#include <cstdint>
#include <bit>
#include <cmath>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <mutex>

#include "cfr/betting.h"
#include "evaluation/suit_isomorphism.h"
#include "cfr/read_buckets.h"
#include "metrics/equity.h"
#include "constants/constants.h"

using Cards = std::array<uint32_t, HOLE_SIZE + RIVER_SIZE>;

// each infoset corresponds to a node
// the variables in this structure can be used to define the strategy after training
struct Node
{
    std::array<double, NUM_ACTIONS> regretSum {}; // how much each action is regreted for the node (cumulative)
    std::array<double, NUM_ACTIONS> stratSum {}; // weighted regret via reach probability
    int lastDiscountIter = 0; // last time the node is discounted
};

// define a map between infoset indices and associated nodes containing the strategies
inline std::unordered_map<uint64_t, Node> NODEMAP;

// (log) weight factors for DCFR
inline std::vector<double> LOG_ALPHA_FACTORS;
inline std::vector<double> LOG_BETA_FACTORS;
inline std::vector<double> LOG_GAMMA_FACTORS;



void compute_weight_factors
(
    const int iterations,
    const double alpha = ALPHA,
    const double beta = BETA,
    const double gamma = GAMMA
);

int get_bucket
(
    const Streets& currStreet,
    const Cards& card
);

bool check_round_end
(
    const std::vector<Actions>& currStreetActions
);

bool check_if_folded
(
    const std::vector<Actions>& currStreetActions
);

double cfr_min
(
    const Cards& sb,
    const Cards& bb,
    History& history,
    const double reach_prob_sb,
    const double reach_prob_bb,
    const int t
);

#endif