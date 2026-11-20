#ifndef SOLVER_ALGORITHMS_H
#define SOLVER_ALGORITHMS_H

#include "puzzle.cpp"

mask digit_mask(int d);
bool has(mask m, int d);
void remove(mask& m, int d);
int count(mask m);
int single_digit(mask m);
bool cell_is(mask m, int d);

bool row_contains(const Puzzle& puzzle, int x, int d);
bool square_contains(const Puzzle& puzzle, int x, int y, int d);
bool col_contains(const Puzzle& puzzle, int x, int d);

bool find_naked_single(Puzzle& puzzle, int x, int y);
bool find_hidden_single(Puzzle& puzzle, int x, int y);
bool reduce_candidates(Puzzle& puzzle, int box_row, int box_col);
bool find_naked_pairs(Puzzle& puzzle);
bool find_hidden_pairs(Puzzle& puzzle);

bool puzzle_is_solved(const Puzzle& puzzle);

#endif // SOLVER_ALGORITHMS_H
