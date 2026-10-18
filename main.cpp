#include <iostream>
#include <string>
#include <bitset>

#include "solver_algorithms.h"

void binary_print(mask m) {
    std::cout << std::bitset<10>(m);
}

void binary_print_puzzle (mask m[9][9]) {
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            binary_print(m[i][j]);
            std::cout << " ";
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;
}

/*
 * @exception unsolved cells print as 0
 */
void decimal_print_puzzle (mask m[9][9]) {
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            std::cout << single_digit(m[i][j]) << " ";
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;
}


int main () {

    try {
        int a[9][9] = {
            {0,1,0, 7,0,0, 0,0,5},
            {0,0,0, 9,0,0, 0,6,0},
            {2,0,0, 0,1,6, 0,0,4},

            {0,0,0, 0,7,0, 0,0,0},
            {9,0,0, 0,0,0, 5,0,0},
            {0,5,0, 0,4,1, 0,8,0},

            {0,0,3, 0,0,0, 0,0,2},
            {0,0,0, 6,0,0, 0,0,0},
            {0,9,0, 0,5,8, 0,4,0}
        };

        mask puzzle [9][9];

        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 9; ++col) {
                if (a[row][col] == 0) {
                    puzzle[row][col] = 0b1111111111;
                } else {
                    puzzle[row][col] = digit_mask(a[row][col]);
                }
            }
        }

        /*
        ALGORITHM
        */

        
        bool update_flag;
        int no_update_count = 0;
        int i{0};
        std::string input;
        std::string method = "naked single";

        std::cout << "Initial puzzle:" << std::endl;
        decimal_print_puzzle(puzzle);

        while (true) {

            update_flag = false;

                if (method == "naked single") {
                    for (int row = 0; row < 9; ++row) {
                        for (int col = 0; col < 9; ++col) {
                            if (find_naked_single(puzzle, row, col)) update_flag = true;
                        }
                    }
                } else if (method == "hidden single") {
                    for (int row = 0; row < 9; ++row) {
                        for (int col = 0; col < 9; ++col) {
                            if (find_hidden_single(puzzle, row, col)) update_flag = true;
                        }
                    }
                }
            
            decimal_print_puzzle(puzzle);
            std::cout << ++i << " cycles ran." << std::endl;
            std::cout << "Update = " << update_flag << std::endl;
            std::cout << "Method = " << method << std::endl;

            if (update_flag == false) {
                no_update_count++;
                if(no_update_count >= 10) { // Prevent infinite loop
                    std::cout << "No updates made for 10 consecutive iterations. Exiting." << std::endl;
                    break;
                }
                if(puzzle_is_solved(puzzle)) {
                    std::cout << "Puzzle solved!" << std::endl;
                    break;
                }
                if (method == "naked single") {
                    method = "hidden single";
                    std::cout << "Switching to hidden single method." << std::endl;
                } else if (method == "hidden single") {
                    method = "naked single";
                    std::cout << "Switching to naked single method." << std::endl;
                } else {
                    std::cout << "No updates made. Exiting." << std::endl;
                    break;
                }
            }

            std::cout << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown exception occurred." << std::endl;
    }     

    return 0;
}