#include <bitset>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <utility>
#include <algorithm>
#include <array>


#include "puzzle.cpp"
#include "solver_algorithms.h"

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
@param m the puzzle to consider
@param box_row the row of the 3x3 box to consider (0, 1, or 2)
@param box_col the column of the 3x3 box to consider (0, 1, or 2)
@return true if any candidates were removed, false otherwise
@brief 
*/
bool reduce_candidates(Puzzle& puzzle, int box_row, int box_col) {
    bool update = false;

    std::vector<std::pair<int, int>> candidates;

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
    return update; // Return whether any updates were made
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
