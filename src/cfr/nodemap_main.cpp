#include "cfr/cfr.h"
#include "cfr/solver.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    try
    {
        const int iterations = std::stoi(argv[1]);
        NODEMAP.clear();
        NODEMAP.reserve(4'200'000);
        load_histories();
        compute_weight_factors(iterations);

        trainer(iterations, 0);
        write_generated_binary(argv[2]);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Map generation failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
