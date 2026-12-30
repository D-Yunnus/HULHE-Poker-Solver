cmake_minimum_required(VERSION 3.16) # minimum CMake requirements to build
project(Poker LANGUAGES CXX) # name and enable C++ 

set(CMAKE_CXX_STANDARD 20) # C++20 language
set(TRAINING_ITERATIONS 10000 CACHE STRING "Number of CFR Training Iterations for each Poker Game")

find_package(OpenMP REQUIRED)

add_library(generate_histories STATIC
    src/cfr/betting.cpp
    src/cfr/generate_histories.cpp)
target_include_directories(generate_histories PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# builds solver.cpp
add_executable(nodemap_generator
    src/cfr/cfr.cpp
    src/cfr/nodemap_main.cpp
    src/cfr/solver.cpp)
# adds the source root so the generator can resolve project headers
target_include_directories(nodemap_generator PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(nodemap_generator PRIVATE generate_histories OpenMP::OpenMP_CXX)
# folder build/generated
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")
# file generated/nodemap.bin
set(GENERATED_MAP_SOURCE "${GENERATED_DIR}/nodemap.bin")
# runs generate_nodemaps code
add_custom_command(
    OUTPUT "${GENERATED_MAP_SOURCE}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${GENERATED_DIR}"
    COMMAND "$<TARGET_FILE:nodemap_generator>"
            "${TRAINING_ITERATIONS}"
            "${GENERATED_MAP_SOURCE}"
    DEPENDS nodemap_generator
    COMMENT "Training: ${TRAINING_ITERATIONS} iterations each"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM
)
add_custom_target(generate_nodemaps DEPENDS "${GENERATED_MAP_SOURCE}")



add_executable(main 
    src/main.cpp
    src/isomorphism/seven_card_index.cpp
    src/isomorphism/seven_card_unindex.cpp)
target_compile_definitions(main PRIVATE POKER_NODEMAP_PATH="${GENERATED_MAP_SOURCE}")
target_include_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(main PRIVATE generate_histories OpenMP::OpenMP_CXX)
target_compile_options(main PRIVATE -O3 -march=native)



add_executable(precomputed_score 
    src/evaluation/precomputed_score.cpp
    src/isomorphism/seven_card_unindex.cpp)
target_include_directories(precomputed_score PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")



add_executable(precomputed_equity 
    src/metrics/precomputed_equity.cpp)
target_compile_definitions(precomputed_equity PRIVATE POKER_NODEMAP_PATH="${GENERATED_MAP_SOURCE}")
target_include_directories(precomputed_equity PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(precomputed_equity PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(precomputed_equity PRIVATE -O3 -march=native)



add_executable(precomputed_histograms
    src/metrics/precomputed_histograms.cpp)
target_include_directories(precomputed_histograms PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(precomputed_histograms PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(precomputed_histograms PRIVATE -O3 -march=native)



add_executable(play src/engine/engine.cpp)
add_dependencies(play generate_nodemaps)
target_compile_definitions(play PRIVATE POKER_NODEMAP_PATH="${GENERATED_MAP_SOURCE}")
target_include_directories(play PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(play PRIVATE generate_histories OpenMP::OpenMP_CXX)

add_executable(exploitability 
    src/cfr/cfr.cpp
    src/exploitability/exploitability.cpp
    src/cfr/solver.cpp)
add_dependencies(exploitability generate_nodemaps)
target_compile_definitions(exploitability PRIVATE POKER_NODEMAP_PATH="${GENERATED_MAP_SOURCE}")
target_include_directories(exploitability PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(exploitability PRIVATE generate_histories OpenMP::OpenMP_CXX)
