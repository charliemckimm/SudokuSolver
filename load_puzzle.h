// get_puzzle.h
#pragma once
#include <string>

struct LoadedPuzzle {
    int grid[9][9]{};
    std::string id;
    double difficulty_value{};
    std::string filename;
};

LoadedPuzzle load_puzzle(int argc, char* argv[]);