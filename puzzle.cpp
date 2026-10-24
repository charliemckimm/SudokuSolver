#include "puzzle.h"
#include "solver_algorithms.h"

#include <stdexcept>
#include <iostream>
#include <bitset>

void binary_print_mask(mask m) {
    std::cout << std::bitset<10>(m);
}

Puzzle::Puzzle() : grid{}, number_solved_count{} {
    for (int row = 0; row < 9; ++row) {
        for (int col = 0; col < 9; ++col) {
            grid[row][col] = ALL | 1;
        }
    }
}

Puzzle::Puzzle(const int initial_grid[9][9])
    : grid{}, number_solved_count{} {
    for (int row = 0; row < 9; ++row) {
        for (int col = 0; col < 9; ++col) {
            const int value = initial_grid[row][col];
            if (value < 0 || value > 9) {
                throw std::invalid_argument("Puzzle values must be between 0 and 9");
            }

            if (value == 0) {
                grid[row][col] = ALL | 1;
            } else {
                grid[row][col] = mask(1u << value);
                ++number_solved_count[value - 1];
            }
        }
    }
}

void Puzzle::decimal_print(){
    const char* separator = "|-------|-------|-------|";
    std::cout << separator << std::endl;
    for (int i = 0; i < 9; ++i) {
        std::cout << "|";
        for (int j = 0; j < 9; ++j) {
            if (single_digit(grid[i][j]) == 0) {
                std::cout << "  ";
            } else {
                std::cout << " " << single_digit(grid[i][j]);
            }
            
            if (j % 3 == 2) {
                std::cout << " |";
            }
        }
        std::cout << std::endl;
        if (i % 3 == 2) {
            std::cout << separator << std::endl;
        }
    }
    std::cout << std::endl;
}

void Puzzle::binary_print() {
    const char* separator = "|-------------------------------|-------------------------------|-------------------------------|";
    std::cout << separator << std::endl;
    for (int i = 0; i < 9; ++i) {
        std::cout << "|";
        for (int j = 0; j < 9; ++j) {
            binary_print_mask(grid[i][j]);
            
            if (j % 3 == 2) {
                std::cout << " |";
            }
        }
        std::cout << std::endl;
        if (i % 3 == 2) {
            std::cout << separator << std::endl;
        }
    }
    std::cout << std::endl;
}

