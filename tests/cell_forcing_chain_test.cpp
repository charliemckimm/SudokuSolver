#include "solver_algorithms.h"

#include <initializer_list>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

mask candidates(std::initializer_list<int> digits) {
    mask result = 1u;
    for (int digit : digits) result |= digit_mask(digit);
    return result;
}

void require_unchanged(const Puzzle& before, const Puzzle& after) {
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 9; ++col)
            require(before.grid[row][col] == after.grid[row][col], "Unexpected grid change");
}

void test_common_outcomes(bool transpose, int branches) {
    Puzzle puzzle;
    const auto cell = [&puzzle, transpose](int row, int col) -> mask& {
        return transpose ? puzzle.grid[col][row] : puzzle.grid[row][col];
    };
    // Each alternative forces a 5 somewhere else in the same row/column.
    cell(0, 0) = 1u;
    for (int digit = 1; digit <= branches; ++digit) {
        cell(0, 0) |= digit_mask(digit);
        cell(0, digit) = candidates({digit, 5});
    }
    cell(0, 8) = candidates({5, 6});
    cell(0, 7) = candidates({5, 7, 8});
    const Puzzle before = puzzle;
    require(find_cell_forcing_chain(puzzle), "Common consequence was missed");
    require(cell(0, 8) == candidates({6}), "Common forced digit was missed");
    require(cell(0, 7) == candidates({7, 8}), "Common elimination was missed");
    require(cell(0, 0) == before.grid[0][0], "Branch assumptions leaked into the pivot");
    for (int row = 0; row < 9; ++row) {
        require(puzzle.row_cache[row] == before.row_cache[row], "Row cache changed");
        require(puzzle.col_cache[row] == before.col_cache[row], "Column cache changed");
        for (int col = 0; col < 9; ++col)
            require(puzzle.unsolved_grid[row][col] == before.unsolved_grid[row][col],
                    "Original puzzle changed");
    }
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            require(puzzle.box_cache[row][col] == before.box_cache[row][col], "Box cache changed");
}

void test_unit_strong_link(bool transpose) {
    Puzzle puzzle;
    const auto cell = [&puzzle, transpose](int row, int col) -> mask& {
        return transpose ? puzzle.grid[col][row] : puzzle.grid[row][col];
    };
    cell(0, 0) = candidates({1, 2});
    cell(0, 8) = candidates({1, 2});
    // Only two positions for 2 in column 4, neither a bivalue cell.
    for (int row = 1; row < 9; ++row)
        if (row != 4) remove(cell(row, 4), 2);
    cell(4, 8) = candidates({2, 3, 4});
    require(find_cell_forcing_chain(puzzle), "Unit strong link was missed");
    require(cell(4, 8) == candidates({3, 4}), "Conjugate chain did not eliminate 2");
}

void test_no_common_outcome() {
    Puzzle puzzle;
    require(!find_cell_forcing_chain(puzzle), "Empty grid reported a deduction");
    puzzle.grid[0][0] = candidates({1, 2, 3});
    puzzle.grid[0][1] = candidates({1, 5});
    puzzle.grid[0][2] = candidates({2, 5});
    puzzle.grid[0][8] = candidates({5, 6});
    const Puzzle before = puzzle;
    require(!find_cell_forcing_chain(puzzle), "Ignored the third starting candidate");
    require_unchanged(before, puzzle);
    // The ninth alternative must also be explored and prevents elimination.
    Puzzle nine;
    for (int digit = 1; digit <= 8; ++digit)
        nine.grid[0][digit] = candidates({digit, 9});
    find_cell_forcing_chain(nine);
    require(has(nine.grid[0][0], 9), "Ignored the ninth starting candidate");
}

void test_contradictions() {
    Puzzle puzzle;
    puzzle.grid[0][0] = candidates({1, 2});
    puzzle.grid[0][4] = candidates({1, 3});
    puzzle.grid[4][0] = candidates({1, 3});
    puzzle.grid[4][4] = candidates({3, 4});
    puzzle.grid[0][8] = candidates({3, 4});
    puzzle.grid[4][8] = candidates({3, 4});
    // Assuming 1 at the pivot forces two 3s in row 4; reject that branch.
    require(find_cell_forcing_chain(puzzle), "Contradictory branch was not rejected");
    require(puzzle.grid[0][0] == candidates({2}), "Impossible pivot candidate survived");

    Puzzle invalid;
    invalid.grid[0][0] = candidates({1, 2});
    invalid.grid[0][1] = digit_mask(1);
    invalid.grid[1][0] = digit_mask(2);
    invalid.rebuild_caches();
    const Puzzle before = invalid;
    bool threw = false;
    try { find_cell_forcing_chain(invalid); }
    catch (const std::logic_error&) { threw = true; }
    require(threw, "Contradictory puzzle was accepted");
    require_unchanged(before, invalid);
}

void test_solution_preserved() {
    for (int variant = 0; variant < 3; ++variant) {
        Puzzle puzzle;
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                const int answer = (row * 3 + row / 3 + col) % 9 + 1;
                // A known valid completed grid, with varying extra candidates.
                puzzle.grid[row][col] = candidates({answer});
                if (variant == 0) puzzle.grid[row][col] = digit_mask(answer);
                else for (int digit = 1; digit <= 9; ++digit)
                    if ((row * 17 + col * 11 + digit * 7 + variant) % 5 < variant)
                        puzzle.grid[row][col] |= digit_mask(digit);
            }
        }
        puzzle.rebuild_caches();
        for (int pass = 0; pass < 81; ++pass) {
            const bool changed = find_cell_forcing_chain(puzzle);
            for (int row = 0; row < 9; ++row)
                for (int col = 0; col < 9; ++col)
                    require(has(puzzle.grid[row][col], (row * 3 + row / 3 + col) % 9 + 1),
                            "Removed a digit from a known valid solution");
            if (variant == 0) require(!changed, "Solved grid reported a change");
            if (!changed) break;
        }
    }
}

int main() {
    try {
        for (bool transpose : {false, true}) {
            for (int branches : {2, 3, 4}) test_common_outcomes(transpose, branches);
            test_unit_strong_link(transpose);
        }
        test_no_common_outcome();
        test_contradictions();
        test_solution_preserved();
        std::cout << "Cell forcing chain tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
