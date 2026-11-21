#pragma once

#include <vector>

#include "puzzle.h"

mask digit_mask(int d);
bool has(mask m, int d);
void remove(mask& m, int d);
int count(mask m);
int single_digit(mask m);
bool cell_is(mask m, int d);

std::vector<int> inspect_cell(Puzzle& puzzle, int x, int y);

bool row_contains(const Puzzle& puzzle, int x, int d);
bool square_contains(const Puzzle& puzzle, int x, int y, int d);
bool col_contains(const Puzzle& puzzle, int x, int d);

bool find_naked_single(Puzzle& puzzle, int x, int y);
bool find_hidden_single(Puzzle& puzzle, int x, int y);
bool locked_candidates_claiming(Puzzle& puzzle);
bool locked_candidates_pointing(Puzzle& puzzle);
bool find_naked_pairs(Puzzle& puzzle);
bool find_hidden_pairs(Puzzle& puzzle);
// Return true when candidates are removed; leave new singles unsolved.
bool find_naked_triplets(Puzzle& puzzle);
bool find_hidden_triplets(Puzzle& puzzle);
bool find_xy_wing(Puzzle& puzzle);
// Remove Z from common peers of an XYZ pivot and its XZ/YZ pincers.
// Returns true if candidates were removed; leaves new singles unsolved.
bool find_xyz_wing(Puzzle& puzzle);

// Trace static cell/unit strong and weak links from every candidate in a cell.
// Apply common consequences (or reject contradictory branches). Return true on
// candidate removal; leave new singles unsolved and digit caches unchanged.
bool find_cell_forcing_chain(Puzzle& puzzle);

bool puzzle_is_solved(const Puzzle& puzzle);
