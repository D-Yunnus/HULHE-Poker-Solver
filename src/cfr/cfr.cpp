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

#include "cfr/cfr.h"
#include "cfr/betting.h"
#include "evaluation/suit_isomorphism.h"
#include "cfr/read_buckets.h"
#include "metrics/equity.h"
#include "constants/constants.h"

using Cards = std::array<uint32_t, HOLE_SIZE + RIVER_SIZE>;




// compute the weight factors for the iterations
void compute_weight_factors
(
    const int iterations,
    const double alpha,
    const double beta,
    const double gamma
)
{
    LOG_ALPHA_FACTORS.assign(iterations + 1, 0.0);
    LOG_BETA_FACTORS.assign(iterations + 1, 0.0);
    LOG_GAMMA_FACTORS.assign(iterations + 1, 0.0);

    for (int t = 1; t <= iterations; ++t)
    {
        const double logt = std::log(static_cast<double>(t));
        // log positive regret discount factor : a log(t) - log(1 + t^a)
        LOG_ALPHA_FACTORS[t] = LOG_ALPHA_FACTORS[t - 1] + (alpha * logt - std::log1p(std::exp(alpha * logt)));
        // log negative regret discount factor : b log(t) - log(1 + t^b)
        LOG_BETA_FACTORS[t] = LOG_BETA_FACTORS[t - 1] + (beta * logt - std::log1p(std::exp(alpha * logt)));
        // log strategy discount factor : gamma (log(t) - log(1 + t))
        LOG_GAMMA_FACTORS[t] = LOG_GAMMA_FACTORS[t - 1] + gamma * (logt - std::log1p(static_cast<double>(t)));
    }
}



// when a node is visited, discount the previous accumulated regrets and strategy
void discount_node
(
    Node& node,
    const int t
)
{
    for (int a = 0; a < NUM_ACTIONS; ++a)
    {
        
        const double factor = node.regretSum[a] > 0.0 
            ? std::exp(LOG_ALPHA_FACTORS[t] - LOG_ALPHA_FACTORS[node.lastDiscountIter]) // t^a / (1 + t^a)
            : std::exp(LOG_BETA_FACTORS[t] - LOG_BETA_FACTORS[node.lastDiscountIter]); // t^b / (1 + t^b)

        // discount regret sum
        node.regretSum[a] *= factor;
        // discount strat sum
        node.stratSum[a] *= std::exp(LOG_GAMMA_FACTORS[t] - LOG_GAMMA_FACTORS[node.lastDiscountIter]); // (t / (1 + t))^y
    }

    node.lastDiscountIter = t;
}



std::array<double, NUM_ACTIONS> regret_matching
(
    const Node& gameNode,
    const std::array<bool, NUM_ACTIONS>& legalActions
)
{
    
    std::array<double, NUM_ACTIONS> strategy {};
    double normalisation = 0;
    for (int a = 0; a < NUM_ACTIONS; ++a)
    {
        strategy[a] = legalActions[a]
            ? std::max(gameNode.regretSum[a], 0.0)
            : 0.0;
        normalisation += strategy[a];
    }
    const int legalActionCount = static_cast<int>(std::count(legalActions.begin(), legalActions.end(), true));
    for (int a = 0; a < NUM_ACTIONS; ++a)
    {
        strategy[a] = !legalActions[a]
            ? 0.0
            : (normalisation > 0.0 ? strategy[a] / normalisation : 1.0 / legalActionCount);
    }
    return strategy;
}



// identify the corresponding bucket
int get_bucket
(
    const Streets& currStreet,
    const Cards& cards
)
{
    if (currStreet == RIVER)
    {
        return RIVER_BUCKETS[index_cards<RIVER_SIZE>(cards)];
    }
    else if (currStreet == TURN)
    {
        std::array<uint32_t, HOLE_SIZE + TURN_SIZE> temp = {cards[0], cards[1], cards[2], cards[3], cards[4], cards[5]};
        return TURN_BUCKETS[index_cards<TURN_SIZE>(temp)];
    }
    else if (currStreet == FLOP)
    {
        std::array<uint32_t, HOLE_SIZE + FLOP_SIZE> temp = {cards[0], cards[1], cards[2], cards[3], cards[4]};
        return FLOP_BUCKETS[index_cards<FLOP_SIZE>(temp)];
    }
    else
        return index_hole_cards(cards);
}



// check if the betting round has ended
bool check_round_end
(
    const std::vector<Actions>& currStreetActions
)
{
    return currStreetActions.size() >= 2 && currStreetActions.back() == CALL;
}



// check if the most recent action was a fold
bool check_if_folded
(
    const std::vector<Actions>& currStreetActions
)
{
    return !currStreetActions.empty() && currStreetActions.back() == FOLD;
}



// cfr algorithm
double cfr_min
(
    const Cards& sb,
    const Cards& bb,
    History& history,
    const double reach_prob_sb,
    const double reach_prob_bb,
    const int t
)
{
    // current street actions
    const Streets currStreet = history.street;
    std::vector<Actions>& currStreetActions = history.betHistories[currStreet];

    // identifies current player to make the decision and the opposing player thats already made the recent decision
    const int actingPlayer = currStreet == PREFLOP ? currStreetActions.size() % 2 : 1 - currStreetActions.size() % 2;
    const int oppPlayer = 1 - actingPlayer;

    // calculate the bets wagered by both players
    const std::array<double, 2> bets = calculate_bets(history);
    const double actingBet = actingPlayer == 0 ? bets[0] : bets[1];
    const double oppBet = actingPlayer == 0 ? bets[1] : bets[0];

    // current player and opposing players cards
    const std::array<uint32_t, 7>& actingCards = actingPlayer == 0 ? sb : bb;
    const std::array<uint32_t, 7>& oppCards = actingPlayer == 0 ? bb : sb;

    // TERMINAL NODE:
    // 1. previous player folded
    if (check_if_folded(currStreetActions))
        return oppBet;
    // 2. both players call at the river
    const bool isRoundEnd = check_round_end(currStreetActions);
    if (isRoundEnd && currStreet == RIVER)
    {
        const winStatus handResult = compare_hands(determine_score(actingCards), determine_score(oppCards));
        if (handResult == WIN) return oppBet;
        if (handResult == LOSS) return -actingBet;
        return 0.0;
    }

    // CHANCE NODE:
    // when the street ends, start the next betting round
    if (isRoundEnd)
    {
        // iterate to the next betting round
        history.street = static_cast<Streets>(static_cast<int>(currStreet) + 1);
        // recursive cfr
        const double val = cfr_min(sb, bb, history, reach_prob_sb, reach_prob_bb, t);

        // identify the next streets acting player
        const std::vector<Actions>& nextStreetActions = history.betHistories[history.street];
        const int nextActingPlayer = history.street == PREFLOP
            ? static_cast<int>(nextStreetActions.size() % 2)
            : 1 - static_cast<int>(nextStreetActions.size() % 2);

        // return to orginial position
        history.street = currStreet;

        // return cfr value
        return actingPlayer == nextActingPlayer ? val : -val;
    }

    // CFR REGRET MATCHING:
    // index the infoset
    const int bucket = get_bucket(currStreet, actingCards);
    const InfoSet info = {history, bucket};
    const uint64_t infoIndex = index_infoset(info);

    // temporarily store node
    Node nodeTemp {};
    #pragma omp critical(node_map_access) // mutex
    {
        Node& currNode = NODEMAP.try_emplace(infoIndex).first->second; // find/create node
        discount_node(currNode, t); // discount the previous accumulated regrets/strategies
        nodeTemp = currNode; // store the current state as a temp
    }

    // find the legal actions the acting player can do
    const std::array<bool, NUM_ACTIONS> legalActions = get_legal_actions(currStreetActions);
    // regret match strategy
    std::array<double, NUM_ACTIONS> strategy = regret_matching(nodeTemp, legalActions);

    // identify player reach probabilities using the same SB/BB mapping as the game state
    const double currPlayerReachProb = actingPlayer == 0 ? reach_prob_sb : reach_prob_bb;
    const double oppPlayerReachProb = actingPlayer == 1 ? reach_prob_sb : reach_prob_bb;

    // update stratSum in the node using the current strategy and reach probability
    #pragma omp critical(node_map_access) // mutex
    {
        Node& currNode = NODEMAP.try_emplace(infoIndex).first->second;;
        for (int i = 0; i < NUM_ACTIONS; ++i)
            currNode.stratSum[i] += currPlayerReachProb * strategy[i];
    }

    // CFR VALUE UTILITY:
    std::array<double, NUM_ACTIONS> util {};
    double expected_util = 0.0;

    // enumerate over the legal actions and find the utility for the new history recursively
    for (int i = 0; i < NUM_ACTIONS; ++i)
    {
        if (!legalActions[i]) continue; // ensure legal action
        currStreetActions.push_back(static_cast<Actions>(i)); // add action to history
        // recursive cfr for new history returning utility for that action
        if (actingPlayer == 0)
            util[i] = - cfr_min(sb, bb, history, reach_prob_sb * strategy[i], reach_prob_bb, t);
        else
            util[i] = - cfr_min(sb, bb, history, reach_prob_sb, reach_prob_bb * strategy[i], t);

        // compute expected utility
        expected_util += strategy[i] * util[i];

        currStreetActions.pop_back();
    }

    // use utility to compute regrets and then update regret sums
    #pragma omp critical(node_map_access)
    {
        Node& currNode = NODEMAP.try_emplace(infoIndex).first->second;;
        for (int i = 0; i < NUM_ACTIONS; ++i)
        {
            if (!legalActions[i]) continue;
            double regret = util[i] - expected_util;
            currNode.regretSum[i] += oppPlayerReachProb * regret;
        }
    }

    // return expected utility
    return expected_util;
}