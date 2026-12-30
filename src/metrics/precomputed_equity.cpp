#include <array>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <unordered_map>
#include <vector>

#include "constants/constants.h"
#include "evaluation/hand_evaluation.h"
#include "evaluation/score_loader.h"
#include "evaluation/suit_isomorphism.h"

#include "metrics/load_equity.h"


const std::pair<float, RiverHistogram> river_equity
(
    const Cards gameCards
);

const double turn_equity
(
    const TurnCards gameCards
);

const double flop_equity
(
    const FlopCards gameCards
);


template <std::size_t STREET_SIZE, std::size_t NUM_BOARDS, std::size_t BATCH_SIZE>
void write_precomputed_equity()
{
    std::filesystem::path filePath {};
    std::filesystem::path filePathHistogram {};
    if constexpr (STREET_SIZE == RIVER_SIZE)
    {
        filePath = "src/metrics/bin/precomputed_river_equity.bin";
        filePathHistogram = "data/bin/histograms/river_histograms.bin";
    }
    else if constexpr (STREET_SIZE == TURN_SIZE)
        filePath = "src/metrics/bin/precomputed_turn_equity.bin";
    else if constexpr (STREET_SIZE == FLOP_SIZE)
        filePath = "src/metrics/bin/precomputed_flop_equity.bin";

    std::filesystem::create_directories(filePath.parent_path());
    std::ofstream output(filePath, std::ios::binary);

    std::ofstream outputHistogram;
    if constexpr (STREET_SIZE == RIVER_SIZE)
    {
        std::filesystem::create_directories(filePathHistogram.parent_path());
        outputHistogram.open(filePathHistogram, std::ios::binary);
    }

    constexpr std::size_t NUM_BATCHES = (NUM_BOARDS + BATCH_SIZE - 1) / BATCH_SIZE;

    #pragma omp parallel for ordered schedule(static)
    for (int batch = 0; batch < NUM_BATCHES; ++batch)
    {
        const int start = batch * BATCH_SIZE;
        const int batchSize = std::min(BATCH_SIZE, NUM_BOARDS - start);

        std::vector<float> localEquity(batchSize);
        std::vector<RiverHistogram> localHistograms(batchSize);

        for (int i = 0; i < batchSize; ++i)
        {
            const int boardIndex = start + i;

            if constexpr (STREET_SIZE == RIVER_SIZE)
            {
                const Cards cards = unindex<RIVER_SIZE>(boardIndex);
                const std::pair<float, RiverHistogram> river = river_equity(cards);
                localEquity[i] = river.first;
                localHistograms[i] = river.second;
            }
            else if constexpr (STREET_SIZE == TURN_SIZE)
            {
                const TurnCards cards = unindex<TURN_SIZE>(boardIndex);
                localEquity[i] = static_cast<float>(turn_equity(cards));
            }
            else if constexpr (STREET_SIZE == FLOP_SIZE)
            {
                const FlopCards cards = unindex<FLOP_SIZE>(boardIndex);
                localEquity[i] = static_cast<float>(flop_equity(cards));
            }
        }

        #pragma omp ordered
        {
            output.write(
                reinterpret_cast<const char*>(localEquity.data()),
                static_cast<std::streamsize>(localEquity.size() * sizeof(float)));
            
            if constexpr (STREET_SIZE == RIVER_SIZE)
            {
                for (int i = 0; i < batchSize; ++i)
                    outputHistogram.write(
                        reinterpret_cast<const char*>(localHistograms[i].data()),
                        static_cast<std::streamsize>(localHistograms[i].size() * sizeof(float)));
            }
        }
    }
}


int main()
{
    load_scores();


    std::cout << "Generating precomputed river equity..." << '\n';

    auto start = std::chrono::high_resolution_clock::now();

    write_precomputed_equity<RIVER_SIZE, NUM_RIVER_BOARDS, 1024>();

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;

    std::cout << "Complete.\t" << duration.count() << " s.\n";
    std::unordered_map<uint64_t, uint32_t>().swap(PRECOMPUTED_SCORES);

    
    load_equity<RIVER_SIZE, NUM_RIVER_BOARDS>();

    std::cout << "Generating precomputed turn equity..." << '\n';

    start = std::chrono::high_resolution_clock::now();

    write_precomputed_equity<TURN_SIZE, NUM_TURN_BOARDS, 1024>();
    
    end = std::chrono::high_resolution_clock::now();
    duration = end - start;

    std::cout << "Complete.\t" << duration.count() << " s.\n";
    std::vector<float>().swap(PRECOMPUTED_RIVER_EQUITY);


    load_equity<TURN_SIZE, NUM_TURN_BOARDS>();

    std::cout << "Generating precomputed flop equity..." << '\n';

    start = std::chrono::high_resolution_clock::now();

    write_precomputed_equity<FLOP_SIZE, NUM_FLOP_BOARDS, 1024>();

    end = std::chrono::high_resolution_clock::now();
    duration = end - start;

    std::cout << "Complete.\t" << duration.count() << " s.\n";

    return 0;
}




const std::pair<float, RiverHistogram> river_equity
(
    const Cards gameCards
)
{
    const Cards p1BaseCards = gameCards;
    const Cards p2BaseCards = gameCards;

    std::array<uint32_t, NUM_SUITS> rankMasks {};
    for (uint32_t card: p1BaseCards)
    {
        const int suit = __builtin_ctz(card >> NUM_RANKS);
        rankMasks[suit] |= (card &  0x1FFFu);
    }

    const uint32_t p1Score = get_score(p1BaseCards);

    RiverHistogram histogram {};

    float equity = 0.0;
    int count = 0;

    for (int i = 0; i < NUM_CARDS - 1; ++i)
    {
        Cards p2Cards = p2BaseCards;

        std::array<uint32_t, NUM_SUITS> p2RankMasks = rankMasks;
        const int p2FirstCardSuit = i / NUM_RANKS;
        const int p2FirstCardRank = i % NUM_RANKS;
        const uint32_t p2FirstCard = bitwise_card(static_cast<Ranks>(p2FirstCardRank), static_cast<Suits>(p2FirstCardSuit));

        if ((p2FirstCard & p2RankMasks[p2FirstCardSuit]) != 0) continue;
        p2Cards[0] = p2FirstCard;

        for (int j = i + 1; j < NUM_CARDS; ++j)
        {
            const int p2SecondCardSuit = j / NUM_RANKS;
            const int p2SecondCardRank = j % NUM_RANKS;
            const uint32_t p2SecondCard = bitwise_card(static_cast<Ranks>(p2SecondCardRank), static_cast<Suits>(p2SecondCardSuit));

            if ((p2SecondCard & p2RankMasks[p2SecondCardSuit]) != 0) continue;
            p2Cards[1] = p2SecondCard;

            const uint32_t p2Score = get_score(p2Cards);

            const winStatus result = compare_hand_index(p1Score, p2Score);
            ++histogram[result];
            if (result == WIN) equity += 1.0;
            if (result == DRAW) equity += 0.5;
            ++count;
        }
    }
        
    equity /= count;
    return std::pair<float, RiverHistogram> {equity, histogram};
}


const double turn_equity
(
    const TurnCards gameCards
)
{
    const Cards p1BaseCards = 
    {
        gameCards[0],
        gameCards[1],
        gameCards[2],
        gameCards[3],
        gameCards[4],
        gameCards[5]
    };

    std::array<uint32_t, NUM_SUITS> rankMasks {};
    for (int i = 0; i < HOLE_SIZE + TURN_SIZE; ++i)
    {
        const uint32_t card = p1BaseCards[i];
        const int suit = __builtin_ctz(card >> NUM_RANKS);
        rankMasks[suit] |= (card &  0x1FFFu);
    }

    double equity{};
    int count {};

    for (int i = 0; i < NUM_CARDS; ++i)
    {
        Cards p1Cards = p1BaseCards;

        const int riverSuit = i / NUM_RANKS;
        const int riverRank = i % NUM_RANKS;
        const uint32_t riverCard = bitwise_card(static_cast<Ranks>(riverRank), static_cast<Suits>(riverSuit));

        if ((riverCard & rankMasks[riverSuit]) != 0) continue;

        p1Cards[HOLE_SIZE + TURN_SIZE] = riverCard;
        equity += static_cast<double>(get_river_equity(p1Cards));
        ++count;
    }
        
    return equity / count;
}


const double flop_equity
(
    const FlopCards gameCards
)
{
    const TurnCards p1BaseCards = 
    {
        gameCards[0],
        gameCards[1],
        gameCards[2],
        gameCards[3],
        gameCards[4],
    };

    std::array<uint32_t, NUM_SUITS> rankMasks {};
    for (int i = 0; i < HOLE_SIZE + FLOP_SIZE; ++i)
    {
        const uint32_t card = p1BaseCards[i];
        const int suit = __builtin_ctz(card >> NUM_RANKS);
        rankMasks[suit] |= (card &  0x1FFFu);
    }

    double equity{};
    int count {};

    for (int i = 0; i < NUM_CARDS; ++i)
    {
        TurnCards p1Cards = p1BaseCards;

        const int turnSuit = i / NUM_RANKS;
        const int turnRank = i % NUM_RANKS;
        const uint32_t turnCard = bitwise_card(static_cast<Ranks>(turnRank), static_cast<Suits>(turnSuit));

        if ((turnCard & rankMasks[turnSuit]) != 0) continue;

        p1Cards[HOLE_SIZE + FLOP_SIZE] = turnCard;
        equity += static_cast<double>(get_turn_equity(p1Cards));
        ++count;
    }
        
    return equity / count;
}

