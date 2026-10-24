#ifndef PUZZLE_H
#define PUZZLE_H

#include <cstdint>

using mask = std::uint16_t;
constexpr mask ALL = 0b1111111110;

class Puzzle {
public:
    mask grid[9][9];
    int number_solved_count[9];
    int row_solved_count[9];
    int col_solved_count[9];
    int box_solved_count[3][3];

    Puzzle();
    explicit Puzzle(const int initial_grid[9][9]);
    void decimal_print();
    void binary_print();
};

#endif // PUZZLE_H
