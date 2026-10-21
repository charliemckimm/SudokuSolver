#ifndef SOLVER_ALGORITHMS_H
#define SOLVER_ALGORITHMS_H

#include <cstdint>

using mask = std::uint16_t;
constexpr mask ALL = 0b1111111110;

mask digit_mask(int d);
bool has(mask m, int d);
void remove(mask& m, int d);
int count(mask m);
int single_digit(mask m);
bool cell_is(mask m, int d);

bool row_contains(mask m[9][9], int x, int d);
bool square_contains(mask m[9][9], int x, int y, int d);
bool col_contains(mask m[9][9], int x, int d);

bool find_naked_single(mask m[9][9], int x, int y);
bool find_hidden_single(mask m[9][9], int x, int y);
bool reduce_candidates(mask m[9][9], int box_row, int box_col);

bool puzzle_is_solved(mask m[9][9]);

#endif // SOLVER_ALGORITHMS_H