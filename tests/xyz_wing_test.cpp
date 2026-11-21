#include "puzzle.h"
#include "solver_algorithms.h"

#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

mask pair(int first, int second) {
    return static_cast<mask>(1u | digit_mask(first) | digit_mask(second));
}

mask triple() {
    return static_cast<mask>(pair(1, 2) | digit_mask(3));
}

void require_unchanged(const Puzzle& before, const Puzzle& after) {
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 9; ++col)
            require(before.grid[row][col] == after.grid[row][col],
                    "Unexpected grid change");
}

void test_eliminations(bool transpose, bool swap_wings) {
    Puzzle puzzle;
    const auto cell = [&puzzle, transpose](int row, int col) -> mask& {
        return transpose ? puzzle.grid[col][row] : puzzle.grid[row][col];
    };
    cell(0, 0) = triple();
    cell(1, 1) = swap_wings ? pair(2, 3) : pair(1, 3);
    cell(0, 4) = swap_wings ? pair(1, 3) : pair(2, 3);
    cell(0, 1) = pair(3, 4);
    cell(0, 2) = static_cast<mask>(pair(3, 5) | digit_mask(6));
    cell(2, 2) = digit_mask(3); // Solved peer is never modified.
    puzzle.rebuild_caches();
    Puzzle expected = puzzle;
    const auto expected_cell = [&expected, transpose](int row, int col) -> mask& {
        return transpose ? expected.grid[col][row] : expected.grid[row][col];
    };
    expected_cell(0, 1) &= static_cast<mask>(~digit_mask(3));
    expected_cell(0, 2) &= static_cast<mask>(~digit_mask(3));

    require(find_xyz_wing(puzzle), "Valid XYZ-wing did not report an update");
    require_unchanged(expected, puzzle);
    require(has(cell(0, 1), 0), "New single lost its unsolved flag");
    require(has(cell(1, 4), 3), "Target seeing only the pincers changed");
    require(has(cell(0, 8), 3), "Target seeing only pivot and one pincer changed");
    for (int i = 0; i < 9; ++i) {
        require(puzzle.row_cache[i] == expected.row_cache[i], "Row cache changed");
        require(puzzle.col_cache[i] == expected.col_cache[i], "Column cache changed");
        require(puzzle.box_cache[i / 3][i % 3] == expected.box_cache[i / 3][i % 3],
                "Box cache changed");
    }
    require(!find_xyz_wing(puzzle), "Repeated pattern reported a spurious update");
}

void test_invalid_patterns() {
    for (int variant = 0; variant < 8; ++variant) {
        Puzzle puzzle;
        puzzle.grid[0][0] = triple();
        puzzle.grid[1][1] = pair(1, 3);
        puzzle.grid[0][4] = pair(2, 3);
        if (variant == 0) puzzle.grid[0][0] = pair(1, 2); // XY pivot.
        if (variant == 1) puzzle.grid[0][0] |= digit_mask(4); // Four candidates.
        if (variant == 2) puzzle.grid[0][4] = pair(2, 4); // Outside pivot set.
        if (variant == 3) puzzle.grid[0][4] = pair(1, 3); // Identical pincers.
        if (variant == 4) puzzle.grid[0][4] |= digit_mask(4); // Not bivalue.
        if (variant == 5) {
            puzzle.grid[0][4] = ALL | 1u;
            puzzle.grid[4][4] = pair(2, 3); // Does not see pivot.
        }
        if (variant == 6) puzzle.grid[0][4] = digit_mask(3); // Solved pincer.
        if (variant == 7) puzzle.grid[0][4] = 1u | digit_mask(3); // Pending single.
        const Puzzle before = puzzle;
        require(!find_xyz_wing(puzzle), "Invalid pattern reported an update");
        require_unchanged(before, puzzle);
    }
}

int main() {
    try {
        for (bool transpose : {false, true})
            for (bool swap_wings : {false, true})
                test_eliminations(transpose, swap_wings);
        test_invalid_patterns();
        {
            Puzzle puzzle;
            puzzle.grid[0][0] = triple();
            puzzle.grid[1][1] = pair(1, 3);
            puzzle.grid[0][4] = pair(2, 3);
            // Both common peers are solved: the pattern has no eliminations.
            puzzle.grid[0][1] = digit_mask(3);
            puzzle.grid[0][2] = digit_mask(3);
            const Puzzle before = puzzle;
            require(!find_xyz_wing(puzzle), "Solved targets reported an update");
            require_unchanged(before, puzzle);
        }
        {
            Puzzle puzzle;
            const Puzzle before = puzzle;
            require(!find_xyz_wing(puzzle), "Empty puzzle reported an XYZ-wing");
            require_unchanged(before, puzzle);
        }
        {
            Puzzle puzzle;
            puzzle.grid[0][0] = triple();
            puzzle.grid[1][1] = pair(1, 3);
            puzzle.grid[0][4] = pair(2, 3);
            puzzle.grid[0][1] = 1u | digit_mask(3);
            bool threw = false;
            try {
                find_xyz_wing(puzzle);
            } catch (const std::logic_error&) {
                threw = true;
            }
            require(threw, "Contradictory elimination was not rejected");
            require(puzzle.grid[0][1] == (1u | digit_mask(3)),
                    "Contradictory elimination emptied the target");
        }
        std::cout << "XYZ-wing tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
