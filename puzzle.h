#pragma once

#include <cstdint>
#include <string>

using mask = std::uint16_t;
constexpr mask ALL = 0b1111111110;

class Puzzle {
public:
    mask grid[9][9]; // Working grid, where the puzzle is solved.
    mask unsolved_grid[9][9]; // Original grid, used for resetting.
    int puzzle_ID;
    double difficulty_value;
    std::string filename;

    // Digit caches.
    mask row_cache[9]{};
    mask col_cache[9]{};
    mask box_cache[3][3]{};

    Puzzle();
    explicit Puzzle(const int initial_grid[9][9]);

    void reset();
    void record_solved_digit(int row, int col);
    void rebuild_caches();
    void decimal_print();
    void binary_print();

private:
    static void binary_print_mask(mask m);
};
