#include <bitset>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <utility>
#include <algorithm>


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

    if (puzzle.row_solved_count[x] == 9) return false; // If the row is fully solved, no need to check
    if (x > 8) throw std::invalid_argument("row number must be less than 9");

    for (int i = 0; i < 9; ++i) {
        if (cell_is(puzzle.grid[x][i], d)) return true;
    }
    return false;
}

/*
 * @param x the row of a cell in the square of interest
 * @param y the column of a cell in the square of interest
 * @param d the number to search for
 */
bool square_contains(const Puzzle& puzzle, int x, int y, int d) {

    if(puzzle.box_solved_count[x / 3][y / 3] == 9) return false; // If the box is fully solved, no need to check
    if (x > 8 || y > 8) throw std::invalid_argument ("row and column values must not exceed 8");

    int a = x/3;
    int b = y/3;

    for (int i = 3*a; i < 3*(a+1); ++i) {
        for (int j = 3*b; j < 3*(b+1); ++j) {
            if (cell_is(puzzle.grid[i][j], d)) return true;
        }
    }
    return false;
}

/*
 * @param x the column to search
 * @param d the number to search for
 */
bool col_contains(const Puzzle& puzzle, int x, int d) {
    
    if (puzzle.col_solved_count[x] == 9) return false; // If the column is fully solved, no need to check
    if (x > 8) throw std::invalid_argument("column number must be less than 9");
    
    for (int i = 0; i < 9; ++i) {
        if (cell_is(puzzle.grid[i][x], d)) return true;
    }
    return false;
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
    bool update = false;

    if (count(puzzle.grid[x][y]) == 1) {
        return false;
    } else {

        for (int i = 1; i < 10; ++i) {

            if ((row_contains(puzzle, x, i)) && has(puzzle.grid[x][y], i)) {
                remove(puzzle.grid[x][y], i);
                update = true;
            }

            if ((col_contains(puzzle, y, i)) && has(puzzle.grid[x][y], i)) {
                remove(puzzle.grid[x][y], i);
                update = true;
            }

            if ((square_contains(puzzle, x, y, i)) && has(puzzle.grid[x][y], i)) {
                remove(puzzle.grid[x][y], i);
                update = true;
            }
        }

        if (count(puzzle.grid[x][y]) == 2 && has(puzzle.grid[x][y], 0)) {
            remove(puzzle.grid[x][y], 0);
            ++puzzle.number_solved_count[single_digit(puzzle.grid[x][y]) - 1];
            ++puzzle.row_solved_count[x];
            ++puzzle.col_solved_count[y];
            ++puzzle.box_solved_count[x / 3][y / 3];
            update = true;
        }

        if ((puzzle.grid[x][y] & ALL) == 0) {
            throw std::logic_error("Cell has no candidates left");
        }

        return update;
    }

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

    if (count(puzzle.grid[x][y]) == 1) {
        return false;
    }
    
    if (count(puzzle.grid[x][y]) == 2 && has(puzzle.grid[x][y], 0)) {
        remove(puzzle.grid[x][y], 0);
        ++puzzle.number_solved_count[single_digit(puzzle.grid[x][y]) - 1];
        ++puzzle.row_solved_count[x];
        ++puzzle.col_solved_count[y];
        ++puzzle.box_solved_count[x / 3][y / 3];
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

        for (int r = box_row; r < box_row + 3; ++r) {
            for (int c = box_col; c < box_col + 3; ++c) {
                if (has(puzzle.grid[r][c], value)) box_count++;
            }
        }

        if (row_count == 1 || col_count == 1 || box_count == 1) {
            // This candidate is a hidden single in this cell
            puzzle.grid[x][y] = digit_mask(value); // Set the cell to this candidate only
            ++puzzle.number_solved_count[value - 1];
            ++puzzle.row_solved_count[x];
            ++puzzle.col_solved_count[y];
            ++puzzle.box_solved_count[x / 3][y / 3];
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
@brief This function checks each candidate in a 3x3 box to see if it is a hidden single. If a candidate is found to be a hidden single, 
it removes that candidate from other cells in the same row or column outside of the box. If any candidates are removed, it returns true; otherwise, it returns false.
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
                        remove(puzzle.grid[i][col], value);
                        update = true;
                    }
                }
            }
        }

    }
    return update; // Return whether any updates were made
}
/*
@param m the puzzle to consider
@return true if the puzzle is solved, false otherwise
@brief This function checks if the puzzle is solved by checking if each cell has exactly one candidate.
*/
bool puzzle_is_solved(const Puzzle& puzzle) {
    for (int row = 0; row < 9; ++row) {
        for (int col = 0; col < 9; ++col) {
            if (count(puzzle.grid[row][col]) != 1) {
                return false;
            }
        }
    }
    return true;
}
