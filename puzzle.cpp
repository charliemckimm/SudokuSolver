#ifndef PUZZLE_CPP
#define PUZZLE_CPP

#include <cstdint>

#include <stdexcept>
#include <iostream>
#include <bitset>

using mask = std::uint16_t;
constexpr mask ALL = 0b1111111110;

int single_digit(mask m);

class Puzzle {
public:
    mask grid[9][9];
    mask unsolved_grid[9][9];
    int number_solved_count[9];
    int row_solved_count[9];
    int col_solved_count[9];
    int box_solved_count[3][3];

    Puzzle() : grid{}, number_solved_count{} {
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                grid[row][col] = ALL | 1;
            }
        }
    }

    explicit Puzzle(const int initial_grid[9][9]) : grid{}, number_solved_count{} {
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                const int value = initial_grid[row][col];
                if (value < 0 || value > 9) {
                    throw std::invalid_argument("Puzzle values must be between 0 and 9");
                }

                if (value == 0) {
                    grid[row][col] = ALL | 1;
                    unsolved_grid[row][col] = ALL | 1;
                } else {
                    grid[row][col] = mask(1u << value);
                    unsolved_grid[row][col] = mask(1u << value);
                    ++number_solved_count[value - 1];
                }
            }
        }
    }

    void decimal_print(){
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

    void binary_print() {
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

    void reset() {
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                grid[row][col] = unsolved_grid[row][col];
            }
    }
}

private:
    static void binary_print_mask(mask m) {
        std::cout << std::bitset<10>(m);
    }
};

#endif // PUZZLE_CPP
