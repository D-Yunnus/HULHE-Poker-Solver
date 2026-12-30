#include <algorithm>
#include <cstdint>
#include <vector>
#include <array>

#include <filesystem>
#include <fstream>
#include <iostream>

#include <chrono>


#include "metrics/histogram.h"
#include "evaluation/score_loader.h"
#include "evaluation/suit_isomorphism.h"


using Histogram = std::array<float, NUM_BINS>;

template <const std::size_t STREET_SIZE, const std::size_t NUM_BOARDS, const std::size_t BATCH_SIZE>
void write_precomputed_histograms()
{
    std::filesystem::path filePath {};
    if constexpr (STREET_SIZE == FLOP_SIZE)
        filePath = "data/bin/histograms/flop_histograms.bin";
    else if constexpr (STREET_SIZE == TURN_SIZE)
        filePath = "data/bin/histograms/turn_histograms.bin";

    std::filesystem::create_directories(filePath.parent_path());
    std::ofstream output(filePath, std::ios::binary);

    constexpr std::size_t NUM_BATCHES = (NUM_BOARDS + BATCH_SIZE - 1) / BATCH_SIZE;

    #pragma omp parallel for ordered schedule(static)
    for (int batch = 0; batch < NUM_BATCHES; ++batch)
    {
        const int start = batch * BATCH_SIZE;
        const int batchSize = std::min(BATCH_SIZE, NUM_BOARDS - start);

        std::vector<Histogram> localHistograms(batchSize);

        for (int i = 0; i < batchSize; ++i)
        {
            const int boardIndex = start + i;

            if constexpr (STREET_SIZE == FLOP_SIZE)
            {
                const FlopCards cards = unindex<FLOP_SIZE>(boardIndex);
                localHistograms[i] = equity_histogram<NUM_BINS, STREET_SIZE>(cards);
            }
            else if constexpr (STREET_SIZE == TURN_SIZE)
            {
                const TurnCards cards = unindex<TURN_SIZE>(boardIndex);
                localHistograms[i] = equity_histogram<NUM_BINS, STREET_SIZE>(cards);
            }
        }

        #pragma omp ordered
        {
            for (int i = 0; i < batchSize; ++i)
                output.write(
                    reinterpret_cast<const char*>(localHistograms[i].data()),
                    static_cast<std::streamsize>(localHistograms[i].size() * sizeof(float)));
        }
    }
}

int main()
{
    load_equity<RIVER_SIZE, NUM_RIVER_BOARDS>();

    std::cout << "Generating turn histograms..." << '\n';

    auto start = std::chrono::high_resolution_clock::now();

    write_precomputed_histograms<TURN_SIZE, NUM_TURN_BOARDS, 1024>();

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;
    std::cout << "Complete.\t" << duration.count() << " s.\n";
    std::vector<float>().swap(PRECOMPUTED_RIVER_EQUITY);


    load_equity<TURN_SIZE, NUM_TURN_BOARDS>();

    std::cout << "Generating flop histograms..." << '\n';

    start = std::chrono::high_resolution_clock::now();

    write_precomputed_histograms<FLOP_SIZE, NUM_FLOP_BOARDS, 1024>();

    end = std::chrono::high_resolution_clock::now();
    duration = end - start;
    std::cout << "Complete.\t" << duration.count() << " s.\n";

    return 0;
}