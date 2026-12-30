#ifndef SOLVER_H
#define SOLVER_H

#include <string>

void trainer
(
    const int iterations,
    const int batchnum
);

void write_generated_binary
(
    const std::string& outputPath
);

#endif