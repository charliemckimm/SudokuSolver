#include "puzzle.h"
#include "solver_algorithms.h"

#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <utility>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

mask candidates(std::initializer_list<int> digits) {
    mask result = 1u;
    for (int digit : digits) result |= digit_mask(digit);
    return result;
}

std::pair<int, int> position(int kind, int offset) {
    if (kind == 0) return {5, offset};
    if (kind == 1) return {offset, 5};
    return {3 + offset / 3, 3 + offset % 3};
}

mask& cell(Puzzle& puzzle, int kind, int offset) {
    const auto p = position(kind, offset);
    return puzzle.grid[p.first][p.second];
}

void require_equal(const Puzzle& expected, const Puzzle& actual) {
    for (int row = 0; row < 9; ++row) {
        require(expected.row_cache[row] == actual.row_cache[row], "Row cache changed");
        require(expected.col_cache[row] == actual.col_cache[row], "Column cache changed");
        for (int col = 0; col < 9; ++col)
            require(expected.grid[row][col] == actual.grid[row][col], "Unexpected candidates");
    }
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            require(expected.box_cache[row][col] == actual.box_cache[row][col], "Box cache changed");
}

void test_naked(int kind, int variant) {
    Puzzle puzzle;
    const mask digits = candidates({1, 2, 3}) & ALL;
    cell(puzzle, kind, 0) = variant == 0 ? candidates({1, 2, 3}) : candidates({1, 2});
    cell(puzzle, kind, 4) = variant == 1 ? candidates({2, 3}) : candidates({1, 2, 3});
    cell(puzzle, kind, 8) = variant == 0 ? candidates({1, 2, 3}) : candidates({1, 3});
    cell(puzzle, kind, 1) = candidates({1, 2, 3, 4});
    cell(puzzle, kind, 2) = candidates({2, 5, 8});
    cell(puzzle, kind, 3) = digit_mask(9);
    puzzle.rebuild_caches();
    Puzzle expected = puzzle;
    for (int offset = 0; offset < 9; ++offset) {
        if (offset == 0 || offset == 4 || offset == 8 || offset == 3) continue;
        cell(expected, kind, offset) &= static_cast<mask>(~digits);
    }
    require(find_naked_triplets(puzzle), "Naked triplet was missed");
    require_equal(expected, puzzle);
    require(cell(puzzle, kind, 1) == candidates({4}), "New single or unsolved flag was lost");
    require(!find_naked_triplets(puzzle), "Unproductive naked triplet reported an update");
}

void test_hidden(int kind, bool all_three) {
    Puzzle puzzle;
    for (int offset = 0; offset < 9; ++offset)
        cell(puzzle, kind, offset) = candidates({4, 5, 6, 7, 8, 9});
    cell(puzzle, kind, 0) = candidates({1, 2, 4, 5});
    cell(puzzle, kind, 4) = candidates({2, 3, 5, 6});
    cell(puzzle, kind, 8) = candidates({1, 3, 7, 8});
    if (all_three) {
        for (int offset : {0, 4, 8}) cell(puzzle, kind, offset) |= candidates({1, 2, 3});
    }
    cell(puzzle, kind, 3) = digit_mask(9);
    puzzle.rebuild_caches();
    Puzzle expected = puzzle;
    for (int offset : {0, 4, 8})
        cell(expected, kind, offset) &= candidates({1, 2, 3});
    require(find_hidden_triplets(puzzle), "Hidden triplet was missed");
    require_equal(expected, puzzle);
    require(!find_hidden_triplets(puzzle), "Unproductive hidden triplet reported an update");
}

void test_invalid() {
    for (int variant = 0; variant < 4; ++variant) {
        Puzzle puzzle;
        cell(puzzle, 0, 0) = candidates({1, 2});
        cell(puzzle, 0, 4) = candidates({2, 3});
        cell(puzzle, 0, 8) = candidates({3, 4}); // Union has four digits.
        if (variant == 1) cell(puzzle, 0, 8) = digit_mask(1); // Solved cell.
        if (variant == 2) cell(puzzle, 0, 8) = candidates({1}); // Pending single.
        if (variant == 3) {
            cell(puzzle, 0, 8) = candidates({1, 3});
            cell(puzzle, 0, 3) = digit_mask(1); // Digit already solved in unit.
        }
        const Puzzle before = puzzle;
        require(!find_naked_triplets(puzzle), "Invalid naked triplet accepted");
        require_equal(before, puzzle);
    }
    for (int variant = 0; variant < 3; ++variant) {
        Puzzle puzzle;
        for (int offset = 0; offset < 9; ++offset)
            cell(puzzle, 0, offset) = candidates({4, 5, 6, 7, 8, 9});
        cell(puzzle, 0, 0) = candidates({1, 2, 4, 5});
        cell(puzzle, 0, 4) = candidates({2, 3, 5, 6});
        cell(puzzle, 0, 8) = candidates({1, 3, 7, 8});
        if (variant == 0) cell(puzzle, 0, 2) |= digit_mask(3); // Four positions.
        if (variant == 1) { // A missing digit cannot form a triplet.
            cell(puzzle, 0, 4) = candidates({1, 2, 5, 6});
            cell(puzzle, 0, 8) = candidates({1, 2, 7, 8});
        }
        if (variant == 2) cell(puzzle, 0, 3) = digit_mask(1); // Already solved.
        const Puzzle before = puzzle;
        require(!find_hidden_triplets(puzzle), "Invalid hidden triplet accepted");
        require_equal(before, puzzle);
    }
}

int main() {
    try {
        for (int kind = 0; kind < 3; ++kind) {
            for (int variant = 0; variant < 3; ++variant) test_naked(kind, variant);
            test_hidden(kind, false);
            test_hidden(kind, true);
        }
        test_invalid();
        {
            Puzzle puzzle;
            const Puzzle before = puzzle;
            require(!find_naked_triplets(puzzle), "Empty grid reported a naked triplet");
            require(!find_hidden_triplets(puzzle), "Empty grid reported a hidden triplet");
            require_equal(before, puzzle);
        }
        {
            Puzzle puzzle;
            for (int offset : {0, 4, 8}) cell(puzzle, 0, offset) = candidates({1, 2, 3});
            cell(puzzle, 0, 1) = candidates({1, 2});
            const Puzzle before = puzzle;
            bool threw = false;
            try {
                find_naked_triplets(puzzle);
            } catch (const std::logic_error&) {
                threw = true;
            }
            require(threw, "Contradictory naked triplet was not rejected");
            require_equal(before, puzzle);
        }
        std::cout << "Triplet tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
