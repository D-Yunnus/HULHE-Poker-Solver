#include "cfr/cfr.h"
#include "cfr/solver.h"

#include <chrono>
#include <array>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

double max(const std::array<double, NUM_ACTIONS>& strategy)
{
    double maxRegret = 0.0;
    for (int a = 0; a < NUM_ACTIONS; ++a)
        maxRegret = std::max(maxRegret, strategy[a]);
    return maxRegret;
}

void trainer
(
    const int iterations,
    const int batchnum
)
{   
    // start timer
    const auto start = std::chrono::high_resolution_clock::now();

    #pragma omp parallel for schedule(dynamic, 16)
    for (int i = 0; i < iterations; ++i)
    {
        // Give every training iteration its own reproducible, distinct deal.
        // Seeding with a constant here repeated the exact same deal on every pass.
        std::seed_seq seed
        {
            static_cast<std::uint32_t>(SEED),
            static_cast<std::uint32_t>(batchnum),
            static_cast<std::uint32_t>(i)
        };
        std::mt19937 randGen(seed);
        std::vector<uint32_t> deck = construct_deck(std::array<uint32_t, 0> {});

        // chance node:

        // deal small blind hole cards
        std::array<uint32_t, HOLE_SIZE + RIVER_SIZE> sbPlayer {};
        sbPlayer[0] = draw_card(deck, randGen);
        sbPlayer[1] = draw_card(deck, randGen);
            
        // deal big blind hole
        std::array<uint32_t, HOLE_SIZE + RIVER_SIZE> bbPlayer {};
        bbPlayer[0] = draw_card(deck, randGen);
        bbPlayer[1] = draw_card(deck, randGen);

        for (int c = 0; c < RIVER_SIZE; ++c)
        {
            sbPlayer[c + HOLE_SIZE] = draw_card(deck, randGen);
            bbPlayer[c + HOLE_SIZE] = sbPlayer[c + HOLE_SIZE];
        }

        // initial history
        History history {};

        // cfr algorithm
        cfr_min(sbPlayer, bbPlayer, history, 1.0, 1.0, batchnum * iterations + i + 1);

        // diagnostics
        if (i % 5000 == 5000 - 1)
        {
            double sumRegret = 0.0;

            for (const auto& [key, node] : NODEMAP)
                sumRegret += max(node.regretSum);

            std::cout << "\tAverage Positive Regret: " << sumRegret / i << '\n';
        }
    }

    // stop timer
    const auto end = std::chrono::high_resolution_clock::now();
    
    // output training time
    const std::chrono::duration<double> duration = end - start;
    std::cout << "\tTraining (cfr) time: " << duration.count() << '\n';
    std::cout << "\tTrained (cfr) Nodes: " << NODEMAP.size() << '\n';
    
}

// write to a binary file
void write_generated_binary
(
    const std::string& outputPath
)
{
    std::ofstream output(outputPath, std::ios::binary);

    const uint64_t numGameStates = static_cast<uint64_t>(NODEMAP.size());
    output.write(reinterpret_cast<const char*>(&numGameStates), sizeof(numGameStates));

    for (const auto& [idx, source] : NODEMAP)
    {
        output.write(reinterpret_cast<const char*>(&idx), sizeof(idx));

        for (const double regrets : source.regretSum)
            output.write(reinterpret_cast<const char*>(&regrets), sizeof(regrets));

        for (const double num : source.stratSum)
            output.write(reinterpret_cast<const char*>(&num), sizeof(num));
    }
}