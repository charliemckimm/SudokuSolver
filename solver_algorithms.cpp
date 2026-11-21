#include "solver_algorithms.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

/*
bits: 9 8 7 6 5 4 3 2 1 0
      1 1 1 1 1 1 1 1 1 0/SOLVED FLAG

      LSB = 0 --> cell is solved
      LSB = 1 --> cell is not solved
*/

mask digit_mask(int d) {
    return mask(1u << d);
}

/*
Returns true if bit d is set in m.
*/
bool has(mask m, int d) {
    return (m & digit_mask(d)) != 0;
}

std::vector<int> inspect_cell(Puzzle& puzzle, const int x, const int y) {

    if (x > 8 || x < 0 || y < 0 || y > 8) {
        throw std::invalid_argument("Invalid cell coordinate");
    }
    const auto& cell = puzzle.grid[x][y];
    std::vector<int> candidates;

    for (int num = 1; num < 10; num++) {
        if (has(cell, num)) {
            candidates.push_back(num);
        }
    }

    return candidates;

}

/*
 * @param m the binary value to consider
 * @param d the index to remove
*/
void remove(mask& m, int d) {
    m &= ~digit_mask(d);
}

int count(mask m){
    return __builtin_popcount(m);
}

/*
@return the digit if there is only one candidate, otherwise return 0
*/
int single_digit(mask m) {
    if (count(m) != 1) {
        return 0;
    }
    for (int i = 1; i <= 9; i++){
        if (has(m, i)) return i;
    }
    return 0;
}


bool cell_is(mask m, int d) {
    return !has(m, 0) && has(m, d);
}

/*
 * @param m the puzzle
 * @param x the row to search
 * @param d the number to search for
 */
bool row_contains(const Puzzle& puzzle, int x, int d) {

    if (x < 0 || x > 8) throw std::invalid_argument("row number must be between 0 and 8");
    return has(puzzle.row_cache[x], d);
}

/*
 * @param x the row of a cell in the square of interest
 * @param y the column of a cell in the square of interest
 * @param d the number to search for
 */
bool square_contains(const Puzzle& puzzle, int x, int y, int d) {

    if (x < 0 || x > 8 || y < 0 || y > 8) throw std::invalid_argument("row and column values must be between 0 and 8");
    return has(puzzle.box_cache[x / 3][y / 3], d);
}

/*
 * @param x the column to search
 * @param d the number to search for
 */
bool col_contains(const Puzzle& puzzle, int x, int d) {

    if (x < 0 || x > 8) throw std::invalid_argument("column number must be between 0 and 8");
    return has(puzzle.col_cache[x], d);
}
/*
 * @return true if candidates are changed (removed), false otherwise
 * @param m the puzzle to consider
 * @param x the row of the cell of interest
 * @param y the column of the cell of interest
 * @brief This function removes candidates from a cell if they are already present in the same row, column, or square.
 * If the cell is already solved, it returns false. If the cell has only one candidate left after removal, it will not remove that candidate.
 * If the cell has no candidates left after removal, it throws a logic_error.
 * A naked single is a cell that has only one candidate left, and this function will not remove that candidate.
*/
bool find_naked_single(Puzzle& puzzle, int x, int y) {

    mask& cell = puzzle.grid[x][y];

    if ((cell & 1u) == 0) { // Solved cells need no candidate elimination.
        return false;
    }

    mask before = cell;

    mask forbidden =
        puzzle.row_cache[x] |
        puzzle.col_cache[y] |
        puzzle.box_cache[x / 3][y / 3];

    cell &= static_cast<mask>(~forbidden);

    bool update = (cell != before);


    if (count(puzzle.grid[x][y]) == 2 && has(puzzle.grid[x][y], 0)) {
        remove(puzzle.grid[x][y], 0);
        puzzle.record_solved_digit(x, y);
        update = true;
    }

    if ((puzzle.grid[x][y] & ALL) == 0) {
        throw std::logic_error("Cell has no candidates left");
    }

    return update;


}

/*
@param m the puzzle to consider
@param x the row of the cell of interest
@param y the column of the cell of interest
@brief This function checks if a cell has a hidden single candidate. A hidden single is a
    candidate that is the only possible candidate for a number in a row, column, or square. If a hidden single is found,
    it sets the cell to that candidate and returns true. If no hidden single is found, it returns false.
@return true if a hidden single is found and the cell is updated, false otherwise.
*/
bool find_hidden_single(Puzzle& puzzle, int x, int y) {
    if (x < 0 || x >= 9 || y < 0 || y >= 9) {
        throw std::invalid_argument("row and column values must be between 0 and 8");
    }

    if (count(puzzle.grid[x][y]) == 1) {
        return false;
    }

    if (count(puzzle.grid[x][y]) == 2 && has(puzzle.grid[x][y], 0)) {
        remove(puzzle.grid[x][y], 0);
        puzzle.record_solved_digit(x, y);
        return true; // Removed the solved flag, indicating an update
    }

    if ((puzzle.grid[x][y] & ALL) == 0) {
        throw std::logic_error("Cell has no candidates left");
    }

    int box_row = (x / 3) * 3;
    int box_col = (y / 3) * 3;

    for (int value = 1; value < 10; ++value) { // loop through candidates 1-9

        if (!has(puzzle.grid[x][y], value)) {
            continue; // skip if the candidate is not present in the cell
        }

        int row_count = 0;
        int col_count = 0;
        int box_count = 0;



        for (int j = 0; j < 9; ++j) {
            if (has(puzzle.grid[x][j], value)) row_count++;
            if (has(puzzle.grid[j][y], value)) col_count++;

        }

        for (int dr = 0; dr < 3; ++dr) {
            for (int dc = 0; dc < 3; ++dc) {
                if (has(puzzle.grid[box_row + dr][box_col + dc], value)) box_count++;
            }
        }

        if (row_count == 1 || col_count == 1 || box_count == 1) {
            // This candidate is a hidden single in this cell
            puzzle.grid[x][y] = digit_mask(value); // Set the cell to this candidate only
            puzzle.record_solved_digit(x, y);
            return true; // Hidden single found and updated
        }
    }

    return false; // No hidden single found for this cell
}

/*
@param puzzle the puzzle to consider
@return true if any candidates were removed, false otherwise
@brief implements pointing locked_candidates method across all nine boxes
*/
bool locked_candidates_pointing(Puzzle& puzzle) {
    bool update = false;

    std::vector<std::pair<int, int>> candidates;

    for (int box_row = 0; box_row < 3; ++box_row) {
        for (int box_col = 0; box_col < 3; ++box_col) {
            for (int value = 1; value < 10; ++value) {

                candidates.clear();

                // Check each cell in the 3x3 box for the current candidate value

                for (int i = box_row*3; i < (box_row+1)*3; ++i) {
                    for (int j = box_col*3; j < (box_col+1)*3; ++j) {

                        if (has(puzzle.grid[i][j], value)) {
                            candidates.push_back(std::make_pair(i, j));
                        }

                    }

                }

                // If the candidate appears in more than one cell, check if they are all in the same row or column

                if (candidates.size() > 1) {
                    const int row = candidates.front().first;
                    const bool all_in_row = std::all_of(
                        candidates.begin(),
                        candidates.end(),
                        [row](const std::pair<int, int>& p) { return p.first == row; }
                    );

                    const int col = candidates.front().second;
                    const bool all_in_col = std::all_of(
                        candidates.begin(),
                        candidates.end(),
                        [col](const std::pair<int, int>& p) { return p.second == col; }
                    );

                    // If all candidates are in the same row, remove this candidate from other cells in that row outside the box
                    if (all_in_row) {
                        for (int j = 0; j < 9; ++j) {
                            if (j < box_col*3 || j >= (box_col+1)*3) { // Outside the box
                                if (has(puzzle.grid[row][j], value)) {
                                    remove(puzzle.grid[row][j], value);
                                    update = true;
                                }
                            }
                        }
                    }
                    // If all candidates are in the same column, remove this candidate from other cells in that column outside the box
                    if (all_in_col) {
                        for (int i = 0; i < 9; ++i) {
                            if (i < box_row*3 || i >= (box_row+1)*3) { // Outside the box
                                if (has(puzzle.grid[i][col], value)) {
                                    remove(puzzle.grid[i][col], value);
                                    update = true;
                                }
                            }
                        }
                    }
                }

            }
        }
    }
    return update; // Return whether any updates were made
}

bool locked_candidates_claiming(Puzzle& puzzle) {
    using Unit = std::array<std::pair<int, int>, 9>;
    bool update = false;

    std::vector<std::pair<int, int>> candidates;

    const auto eliminate_candidates_in_unit = [&puzzle, &update, &candidates](const Unit& unit) {
        for (int n = 1; n < 10; n++) {
            if (std::any_of(unit.begin(), unit.end(),
                [&puzzle, n](const std::pair<int, int>& p) {
                    return cell_is(puzzle.grid[p.first][p.second], n);
                })) continue;

            candidates.clear();

            for (const auto& cell : unit) {
                if (!has(puzzle.grid[cell.first][cell.second], 0)) continue; // skip if already solved
                if (has(puzzle.grid[cell.first][cell.second], n)) candidates.push_back(cell); // increment counter if found
            }

            if (candidates.size() > 3 || candidates.size() < 2) continue;

            const int box_row = candidates.front().first / 3;
            const int box_col = candidates.front().second / 3;

            const bool same_box = std::all_of(
                candidates.begin(), candidates.end(),
                [box_row, box_col](const std::pair<int, int>& p) {
                    return p.first / 3 == box_row && p.second / 3 == box_col;
                }
            );

            if (!same_box) continue;

            // Determine whether this unit is a row or column.
            const bool is_row = unit.front().first == unit.back().first;
            const int line = is_row ? unit.front().first : unit.front().second;

            for (int row = box_row * 3; row < box_row * 3 + 3; ++row) {
                for (int col = box_col * 3; col < box_col * 3 + 3; ++col) {
                    if (is_row ? row == line : col == line) continue;

                    mask& cell = puzzle.grid[row][col];
                    if (!has(cell, 0) || !has(cell, n)) continue;

                    remove(cell, n);
                    update = true;
                }
            }

        }
        
    };

    for (int index = 0; index < 9; ++index) {
        Unit row, col;
        for (int offset = 0; offset < 9; ++offset) {
            row[offset] = {index, offset};
            col[offset] = {offset, index};
        }
        eliminate_candidates_in_unit(row);
        eliminate_candidates_in_unit(col);
    }

    return update;
}

// Remove a naked pair's digits from other cells in its row, column, or box.
bool find_naked_pairs(Puzzle& puzzle) {
    using Unit = std::array<std::pair<int, int>, 9>;
    bool update = false;

    const auto eliminate_pairs = [&puzzle, &update](const Unit& unit) {
        for (int first = 0; first < 9; ++first) {
            const auto position = unit[first];
            const mask cell = puzzle.grid[position.first][position.second];
            const mask pair = cell & ALL;
            if (!has(cell, 0) || count(pair) != 2) continue; // skip unless it is unsolved and has two candidates

            int matches = 0;
            for (const auto& other : unit) {
                const mask candidate = puzzle.grid[other.first][other.second];
                if (has(candidate, 0) && (candidate & ALL) == pair) ++matches;
            }
            if (matches != 2) continue;

            // The two matching cells reserve these digits within this unit.
            for (const auto& other : unit) {
                mask& candidate = puzzle.grid[other.first][other.second];
                if (!has(candidate, 0) || (candidate & ALL) == pair) continue;
                const mask before = candidate;
                candidate &= static_cast<mask>(~pair);
                if ((candidate & ALL) == 0) {
                    throw std::logic_error("Cell has no candidates left");
                }
                update |= candidate != before;
            }
        }
    }; 

    for (int index = 0; index < 9; ++index) {
        Unit row, col, box;
        for (int offset = 0; offset < 9; ++offset) {
            row[offset] = {index, offset};
            col[offset] = {offset, index};
            box[offset] = {(index / 3) * 3 + offset / 3,
                           (index % 3) * 3 + offset % 3};
        }
        eliminate_pairs(row);
        eliminate_pairs(col);
        eliminate_pairs(box);
    }
    return update;
}

// Restrict two cells to digits that occur only in those cells within a unit.
// Returns true only when candidates are removed; solved flags are preserved.
bool find_hidden_pairs(Puzzle& puzzle) {
    using Unit = std::array<std::pair<int, int>, 9>;
    bool update = false;

    const auto restrict_pairs = [&puzzle, &update](const Unit& unit) {
        mask solved = 0;
        for (const auto& position : unit) {
            const mask cell = puzzle.grid[position.first][position.second];
            if (!has(cell, 0)) solved |= cell & ALL;
        }

        for (int first = 1; first < 9; ++first) {
            if (has(solved, first)) continue;
            for (int second = first + 1; second <= 9; ++second) {
                if (has(solved, second)) continue;
                unsigned first_positions = 0;
                unsigned second_positions = 0;
                for (int offset = 0; offset < 9; ++offset) {
                    const auto position = unit[offset];
                    const mask cell = puzzle.grid[position.first][position.second];
                    if (!has(cell, 0)) continue;
                    if (has(cell, first)) first_positions |= 1u << offset;
                    if (has(cell, second)) second_positions |= 1u << offset;
                }
                if (first_positions != second_positions ||
                    __builtin_popcount(first_positions) != 2) continue;

                const mask keep = digit_mask(first) | digit_mask(second) | 1u;
                for (int offset = 0; offset < 9; ++offset) {
                    if ((first_positions & (1u << offset)) == 0) continue;
                    const auto position = unit[offset];
                    mask& cell = puzzle.grid[position.first][position.second];
                    const mask before = cell;
                    cell &= keep;
                    update |= cell != before;
                }
            }
        }
    };

    for (int index = 0; index < 9; ++index) {
        Unit row, col, box;
        for (int offset = 0; offset < 9; ++offset) {
            row[offset] = {index, offset};
            col[offset] = {offset, index};
            box[offset] = {(index / 3) * 3 + offset / 3,
                           (index % 3) * 3 + offset % 3};
        }
        restrict_pairs(row);
        restrict_pairs(col);
        restrict_pairs(box);
    }
    return update;
}

namespace {
using TripletUnit = std::array<std::pair<int, int>, 9>;

// Units 0-8 are rows, 9-17 columns, and 18-26 boxes.
TripletUnit triplet_unit(int index) {
    TripletUnit unit;
    for (int offset = 0; offset < 9; ++offset) {
        if (index < 9) unit[offset] = {index, offset};
        else if (index < 18) unit[offset] = {offset, index - 9};
        else unit[offset] = {((index - 18) / 3) * 3 + offset / 3,
                             ((index - 18) % 3) * 3 + offset % 3};
    }
    return unit;
}
}

// Three unsolved cells with two or three candidates each reserve their
// combined three digits. Stop after one productive pattern to rescan masks.
bool find_naked_triplets(Puzzle& puzzle) {
    for (int index = 0; index < 27; ++index) {
        const auto unit = triplet_unit(index);
        std::array<mask, 9> candidates{};
        mask solved = 0;
        for (int offset = 0; offset < 9; ++offset) {
            const auto position = unit[offset];
            const mask cell = puzzle.grid[position.first][position.second];
            if (!has(cell, 0)) solved |= cell & ALL;
            else if (count(cell & ALL) >= 2 && count(cell & ALL) <= 3)
                candidates[offset] = cell & ALL;
        }

        for (int first = 0; first < 7; ++first) {
            if (candidates[first] == 0) continue;
            for (int second = first + 1; second < 8; ++second) {
                if (candidates[second] == 0) continue;
                for (int third = second + 1; third < 9; ++third) {
                    if (candidates[third] == 0) continue;
                    const mask digits = candidates[first] | candidates[second] | candidates[third];
                    if (count(digits) != 3 || (digits & solved) != 0) continue;

                    // Validate all targets before changing any of them.
                    for (int offset = 0; offset < 9; ++offset) {
                        if (offset == first || offset == second || offset == third) continue;
                        const auto position = unit[offset];
                        const mask cell = puzzle.grid[position.first][position.second];
                        if (has(cell, 0) && (cell & ALL & ~digits) == 0)
                            throw std::logic_error("Naked triplet would leave a cell with no candidates");
                    }
                    bool update = false;
                    for (int offset = 0; offset < 9; ++offset) {
                        if (offset == first || offset == second || offset == third) continue;
                        const auto position = unit[offset];
                        mask& cell = puzzle.grid[position.first][position.second];
                        if (!has(cell, 0)) continue;
                        const mask before = cell;
                        cell &= static_cast<mask>(~digits);
                        update |= cell != before;
                    }
                    if (update) return true;
                }
            }
        }
    }
    return false;
}

// Three digits occurring only in three unsolved cells reserve those cells;
// each digit may occur in a different subset of the three cells.
bool find_hidden_triplets(Puzzle& puzzle) {
    for (int index = 0; index < 27; ++index) {
        const auto unit = triplet_unit(index);
        std::array<unsigned, 10> positions{};
        mask solved = 0;
        for (int offset = 0; offset < 9; ++offset) {
            const auto position = unit[offset];
            const mask cell = puzzle.grid[position.first][position.second];
            if (!has(cell, 0)) {
                solved |= cell & ALL;
                continue;
            }
            for (int digit = 1; digit <= 9; ++digit)
                if (has(cell, digit)) positions[digit] |= 1u << offset;
        }

        for (int first = 1; first < 8; ++first) {
            if (has(solved, first) || positions[first] == 0) continue;
            for (int second = first + 1; second < 9; ++second) {
                if (has(solved, second) || positions[second] == 0) continue;
                for (int third = second + 1; third <= 9; ++third) {
                    if (has(solved, third) || positions[third] == 0) continue;
                    const unsigned cells = positions[first] | positions[second] | positions[third];
                    if (__builtin_popcount(cells) != 3) continue;
                    const mask keep = 1u | digit_mask(first) | digit_mask(second) | digit_mask(third);
                    bool update = false;
                    for (int offset = 0; offset < 9; ++offset) {
                        if ((cells & (1u << offset)) == 0) continue;
                        const auto position = unit[offset];
                        mask& cell = puzzle.grid[position.first][position.second];
                        const mask before = cell;
                        cell &= keep;
                        update |= cell != before;
                    }
                    if (update) return true;
                }
            }
        }
    }
    return false;
}

// Remove the wings' shared digit from cells that see both wings.
// Stop after the first productive pattern so changed masks are rescanned
// on the next call. Newly created singles are left to find_naked_single.
bool find_xy_wing(Puzzle& puzzle) {
    const auto sees = [](int first, int second) { // cells represented using an index between 0 and 80
        return first != second &&
            (first / 9 == second / 9 || first % 9 == second % 9 || // first and second cells share a row
             (first / 27 == second / 27 && first % 9 / 3 == second % 9 / 3)); // first and second cells share a column or box
    };

    std::vector<int> bivalue_cells;
    for (int index = 0; index < 81; ++index) {
        const mask cell = puzzle.grid[index / 9][index % 9];
        if (has(cell, 0) && count(cell & ALL) == 2)
            bivalue_cells.push_back(index);
    }

    for (int pivot : bivalue_cells) { // every bivalue cell is tried as a pivot
        const mask xy = puzzle.grid[pivot / 9][pivot % 9] & ALL;

        for (std::size_t first = 0; first < bivalue_cells.size(); ++first) {

            const int wing1 = bivalue_cells[first];
            if (!sees(pivot, wing1)) continue; // skip bivalue cells that don't see the pivot

            const mask xz = puzzle.grid[wing1 / 9][wing1 % 9] & ALL;
            const mask x = xy & xz;
            const mask z = xz & static_cast<mask>(~xy);
            const mask y = xy & static_cast<mask>(~x);

            if (count(x) != 1 || count(z) != 1) continue;

            for (std::size_t second = first + 1; second < bivalue_cells.size(); ++second) {

                const int wing2 = bivalue_cells[second];
                if (!sees(pivot, wing2)) continue;

                const mask yz = puzzle.grid[wing2 / 9][wing2 % 9] & ALL;

                if (yz != static_cast<mask>(y | z)) continue;

                bool update = false;

                for (int target = 0; target < 81; ++target) {
                    if (target == pivot || target == wing1 || target == wing2 ||
                        !sees(target, wing1) || !sees(target, wing2)) continue;

                    mask& cell = puzzle.grid[target / 9][target % 9];
                    if (!has(cell, 0) || (cell & z) == 0) continue;
                    if ((cell & ALL) == z)
                        throw std::logic_error("XY-wing would leave a cell with no candidates");
                    cell &= static_cast<mask>(~z);
                    update = true;
                }
                if (update) return true;
            }
        }
    }
    return false;
}

// Stop after the first productive pattern, as eliminations may change later
// pivots or pincers. Leave new singles for find_naked_single to solve/cache.
bool find_xyz_wing(Puzzle& puzzle) {
    const auto sees = [](int first, int second) {
        return first != second &&
            (first / 9 == second / 9 || first % 9 == second % 9 ||
             (first / 27 == second / 27 && first % 9 / 3 == second % 9 / 3));
    };

    std::vector<int> bivalue_cells;
    for (int index = 0; index < 81; ++index) {
        const mask cell = puzzle.grid[index / 9][index % 9];
        if (has(cell, 0) && count(cell & ALL) == 2)
            bivalue_cells.push_back(index);
    }

    for (int pivot = 0; pivot < 81; ++pivot) {
        const mask pivot_cell = puzzle.grid[pivot / 9][pivot % 9];
        const mask xyz = pivot_cell & ALL;
        if (!has(pivot_cell, 0) || count(xyz) != 3) continue;

        for (std::size_t first = 0; first < bivalue_cells.size(); ++first) {
            const int wing1 = bivalue_cells[first];
            if (!sees(pivot, wing1)) continue;
            const mask xz = puzzle.grid[wing1 / 9][wing1 % 9] & ALL;
            if ((xz & xyz) != xz) continue;

            for (std::size_t second = first + 1; second < bivalue_cells.size(); ++second) {
                const int wing2 = bivalue_cells[second];
                if (!sees(pivot, wing2)) continue;
                const mask yz = puzzle.grid[wing2 / 9][wing2 % 9] & ALL;
                const mask z = xz & yz;
                // Distinct bivalue subsets cover XYZ and share exactly Z.
                if ((xz | yz) != xyz || count(z) != 1) continue;

                bool update = false;
                for (int target = 0; target < 81; ++target) {
                    // sees excludes each pattern cell from being a target.
                    if (!sees(target, pivot) || !sees(target, wing1) ||
                        !sees(target, wing2)) continue;
                    mask& cell = puzzle.grid[target / 9][target % 9];
                    if (!has(cell, 0) || (cell & z) == 0) continue;
                    if ((cell & ALL) == z)
                        throw std::logic_error("XYZ-wing would leave a cell with no candidates");
                    cell &= static_cast<mask>(~z);
                    update = true;
                }
                if (update) return true;
            }
        }
    }
    return false;
}

/*
@param puzzle the puzzle to consider
@return true if the puzzle is solved, false otherwise
@brief This function checks if each cell has exactly one candidate and is marked solved.
*/
bool puzzle_is_solved(const Puzzle& puzzle) {
    for (int row = 0; row < 9; ++row) {
        for (int col = 0; col < 9; ++col) {
            const auto& cell = puzzle.grid[row][col];
            if ((cell & 1u) != 0 || count(cell) != 1) { // If the cell is not solved or has more than one candidate
                return false;
            }
        }
    }
    return true;
}

bool find_cell_forcing_chain(Puzzle& puzzle) {
    // Each candidate has two literals: OFF (even) and ON (odd).
    // Links are built once from the original grid, so these are chains rather
    // than recursive guessing or dynamically discovered forcing nets.
    constexpr int literal_count = 81 * 9 * 2;
    using Consequences = std::array<bool, literal_count>;
    std::array<std::vector<int>, literal_count> links;
    std::vector<int> seeds;
    const auto on = [](int cell, int digit) {
        return (cell * 9 + digit - 1) * 2 + 1;
    };
    const auto add_group = [&links, &seeds](const std::vector<int>& group) {
        if (group.empty())
            throw std::logic_error("Cell forcing chain found an empty cell or unit digit");
        // Exactly one candidate in each cell, and one position per unit/digit.
        for (int first : group)
            for (int second : group)
                if (first != second) links[first].push_back(second ^ 1);
        if (group.size() == 2) {
            links[group[0] ^ 1].push_back(group[1]);
            links[group[1] ^ 1].push_back(group[0]);
        } else if (group.size() == 1) {
            seeds.push_back(group.front());
        }
    };

    for (int cell = 0; cell < 81; ++cell) {
        const mask value = puzzle.grid[cell / 9][cell % 9];
        if (!has(value, 0) && count(value & ALL) != 1)
            throw std::logic_error("Cell forcing chain found an invalid solved cell");
        std::vector<int> group;
        for (int digit = 1; digit <= 9; ++digit)
            if (has(value, digit)) group.push_back(on(cell, digit));
        add_group(group);
    }
    for (int index = 0; index < 27; ++index) {
        const auto unit = triplet_unit(index);
        for (int digit = 1; digit <= 9; ++digit) {
            std::vector<int> group;
            for (const auto& position : unit)
                if (has(puzzle.grid[position.first][position.second], digit))
                    group.push_back(on(position.first * 9 + position.second, digit));
            add_group(group);
        }
    }

    const auto trace = [&links](Consequences& reached, std::vector<int> pending) {
        for (std::size_t next = 0; next < pending.size(); ++next) {
            const int literal = pending[next];
            if (reached[literal ^ 1]) return false;
            if (reached[literal]) continue;
            reached[literal] = true;
            for (int consequence : links[literal])
                if (!reached[consequence]) pending.push_back(consequence);
        }
        return true;
    };
    Consequences baseline{};
    if (!trace(baseline, seeds))
        throw std::logic_error("Cell forcing chain found contradictory givens or candidates");

    for (int start = 0; start < 81; ++start) {
        const mask cell = puzzle.grid[start / 9][start % 9];
        if (!has(cell, 0) || count(cell & ALL) < 2) continue;
        Consequences common{};
        int viable = 0;
        for (int digit = 1; digit <= 9; ++digit) {
            if (!has(cell, digit)) continue;
            Consequences branch = baseline;
            // A contradiction proves this alternative impossible. It must not
            // contribute conflicting literals to the common consequences.
            if (!trace(branch, {on(start, digit)})) continue;
            if (viable++ == 0) common = branch;
            else for (int literal = 0; literal < literal_count; ++literal)
                common[literal] = common[literal] && branch[literal];
        }
        if (viable == 0)
            throw std::logic_error("Cell forcing chain found no viable starting candidate");

        std::array<mask, 81> remaining{};
        bool update = false;
        for (int target = 0; target < 81; ++target) {
            const mask value = puzzle.grid[target / 9][target % 9];
            remaining[target] = value;
            if (!has(value, 0)) continue;
            for (int digit = 1; digit <= 9; ++digit) {
                if (common[on(target, digit) ^ 1]) remove(remaining[target], digit);
                if (common[on(target, digit)])
                    remaining[target] &= static_cast<mask>(digit_mask(digit) | 1u);
            }
            if ((remaining[target] & ALL) == 0)
                throw std::logic_error("Cell forcing chain would empty a cell");
            update |= remaining[target] != value;
        }
        if (update) {
            // Commit together, preserving flags, caches and the original grid.
            for (int target = 0; target < 81; ++target)
                puzzle.grid[target / 9][target % 9] = remaining[target];
            return true;
        }
    }
    return false;
}
