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
    mask grid[9][9]; // working grid, where puzzle is solved
    mask unsolved_grid[9][9]; // original unsolved grid, used for resetting the puzzle
    int puzzle_ID; // Unique identifier for the puzzle
    double difficulty_value; // Difficulty value of the puzzle
    std::string filename; // Filename from which the puzzle was read


    // Digit caches
    mask row_cache[9]{};
    mask col_cache[9]{};
    mask box_cache[3][3]{};

    Puzzle() 
    : grid{}, unsolved_grid{} {
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                grid[row][col] = ALL | 1;
                unsolved_grid[row][col] = ALL | 1;
            }
        }
        rebuild_caches();
    }

    explicit Puzzle(const int initial_grid[9][9]) 
    : grid{}, unsolved_grid{} {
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
                }
            }
        }
        rebuild_caches();
    }

    void reset() {
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                grid[row][col] = unsolved_grid[row][col];
            }
        }
        rebuild_caches();
    }

    void record_solved_digit(int row, int col) {
        const mask cell = grid[row][col];
        const mask digit = cell & ALL;
        if ((cell & 1u) != 0 || digit == 0 || (digit & (digit - 1)) != 0) {
            throw std::logic_error("Only a solved cell can be added to digit caches");
        }

        row_cache[row] |= digit;
        col_cache[col] |= digit;
        box_cache[row / 3][col / 3] |= digit;

    }

    void rebuild_caches() {
        for (int i = 0; i < 9; ++i) {
            row_cache[i] = 0;
            col_cache[i] = 0;
        }

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                box_cache[r][c] = 0;
            }
        }

        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                mask cell = grid[row][col];

                if ((cell & 1u) == 0) {
                    record_solved_digit(row, col);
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

private:
    static void binary_print_mask(mask m) {
        std::cout << std::bitset<10>(m);
    }
};

#endif // PUZZLE_CPP
