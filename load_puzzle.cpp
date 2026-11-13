#include <iostream>
#include <fstream>
#include <random>
#include <string>
#include <cctype>
#include <stdexcept>
#include <chrono>
#include "load_puzzle.h"

#define EASYMAXLINE         100000
#define MEDIUMMAXLINE       352643
#define HARDMAXLINE         321592
#define DIABOLICALMAXLINE   119681

/*
* @brief This program reads a Sudoku puzzle from a text file based on the specified difficulty level and line number.
* @param difficulty The difficulty level of the puzzle (easy, medium, hard, diabolical).
* @param line The line number of the puzzle in the file (random if omitted).
* @return The loaded puzzle grid and metadata. Throws on failure.
*/
LoadedPuzzle load_puzzle (int argc, char* argv[]) {

    // Accept a random selection, a difficulty, or a difficulty and line number.
    if (argc < 2 || argc > 3) {
        throw std::runtime_error("Wrong Number of arguments: " + std::to_string(argc));
    }

    std::string difficulty = argv[1];
    std::random_device rd;
    // Some implementations of random_device return the same seed each launch.
    const auto clock_seed = static_cast<std::mt19937::result_type>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::mt19937 gen(rd() ^ clock_seed);
    if (difficulty == "--random" || difficulty == "-r") {
        if (argc != 2) {
            throw std::runtime_error("--random and -r do not accept a line number.");
        }
        const char* difficulties[] = {"easy", "medium", "hard", "diabolical"};
        std::uniform_int_distribution<> pick_difficulty(0, 3);
        difficulty = difficulties[pick_difficulty(gen)];
    }

    int max_line;
    if (difficulty == "easy") {
        max_line = EASYMAXLINE;
    } else if (difficulty == "medium") {
        max_line = MEDIUMMAXLINE;
    } else if (difficulty == "hard") {
        max_line = HARDMAXLINE;
    } else if (difficulty == "diabolical") {
        max_line = DIABOLICALMAXLINE;
    } else {
        throw std::runtime_error("Unknown difficulty level: " + difficulty);
    }

    int target_line;
    if (argc == 3) {
        try {
            std::size_t parsed;
            target_line = std::stoi(argv[2], &parsed);
            if (parsed != std::string(argv[2]).size() || target_line < 1 || target_line > max_line) {
                throw std::out_of_range("line number");
            }
        } catch (const std::exception&) {
            throw std::runtime_error("Line number must be an integer between 1 and " + std::to_string(max_line));
        }
    } else {
        std::uniform_int_distribution<> pick_line(1, max_line);
        target_line = pick_line(gen);
    }

    const std::string puzzle_file = "sudoku-exchange-puzzle-bank/" + difficulty + ".txt";
    std::ifstream file(puzzle_file, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Error opening file: " + puzzle_file);
    }

    // Read the puzzle from the file
    std::string line_content;

    // Measure a record in binary mode so both LF and CRLF checkouts work.
    if (!std::getline(file, line_content)) {
        throw std::runtime_error("Error reading file: " + puzzle_file);
    }
    const std::streamoff bytes_per_line = file.tellg();
    file.seekg(static_cast<std::streamoff>(target_line - 1) * bytes_per_line, std::ios::beg);
    if (!std::getline(file, line_content)) {
        throw std::runtime_error("Error reading line " + std::to_string(target_line) + " from file " + puzzle_file);
    }
    
    LoadedPuzzle loaded;
    loaded.id = line_content.substr(0, 12); // First 12 characters are the puzzle ID
    loaded.filename = puzzle_file;
    std::string puzzle_string = line_content.substr(13, 81); // Characters 13 to 93 are the puzzle string
    loaded.difficulty_value = std::stod(line_content.substr(96, 3));

    // std::cout << "Puzzle ID:" << puzzle_ID << std::endl;
    // std::cout << "Puzzle String:" << puzzle_string << std::endl;
    // std::cout << "Difficulty Value:" << difficulty_value << std::endl;

    if (puzzle_string.size() != 81) {
        throw std::runtime_error("Puzzle string must contain 81 digits.");
    }
    int row = 0;
    int i = 0;
    for (char c : puzzle_string) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw std::runtime_error(std::string("Invalid character in puzzle string: ") + c);
        }
        if (i % 9 == 0 && i != 0) ++row;
        loaded.grid[row][i % 9] = c - '0'; // Convert char to int
        ++i;
    }

    // for (int r = 0; r < 9; ++r) {
    //     for (int c = 0; c < 9; ++c) {
    //         std::cout << grid[r][c] << ' ';
    //     }
    //     std::cout << '\n';
    // }
    return loaded;
}
