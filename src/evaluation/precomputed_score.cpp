#include <filesystem>
#include <fstream>
#include <iostream>

#include "evaluation/hand_evaluation.h"
#include "isomorphism/seven_card_unindex.h"

void write_precomputed_scores()
{

    const std::filesystem::path filePath = "src/evaluation/bin/precomputed_score.bin";
    std::filesystem::create_directories(filePath.parent_path());
    std::ofstream output(filePath, std::ios::binary);

    for (int i = 0; i < NUM_SEVEN_CARD_HANDS; ++i)
    {
        const std::array<uint32_t, HOLE_SIZE + RIVER_SIZE> cards = unindex_seven_card_hand(i);
        const uint64_t key = key_hand(cards);
        const uint32_t score = index_hand_info(determine_score(cards));

        output.write(reinterpret_cast<const char*>(&key), sizeof(key));
        output.write(reinterpret_cast<const char*>(&score), sizeof(score));
    }
}

int main()
{

    std::cout << "Generating precomputed scores..." << '\n';

    const auto start = std::chrono::high_resolution_clock::now();

    write_precomputed_scores();

    const auto end = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double> duration = end - start;

    std::cout << "Complete.\t" << duration.count() << " s.\n";

    return 0;
}