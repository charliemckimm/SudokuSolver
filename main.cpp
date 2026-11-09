#include <iostream>
#include <string>
#include <bitset>
#include <chrono>

#include "solver_algorithms.h"
#include "puzzle.cpp"

#define RUNS 1000

//   const auto start = std::chrono::steady_clock::now();

int main () {

    int input[9][9] = {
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


    try {
        
        Puzzle puzzle(input);

        bool print_debug_data = false;
        bool update_flag = false;
        bool reduce_candidates_attempted = false;

        int no_update_count = 0;
        int i{0};

        const auto start = std::chrono::steady_clock::now();

        for (i = 0; i < RUNS; ++i) {

            std::string method = "naked single";

            if (print_debug_data) {
                std::cout << "Initial puzzle:" << std::endl;
                puzzle.decimal_print();
            }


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
                    } else if (method == "reduce candidates") {
                        for (int box_row = 0; box_row < 3; ++box_row) {
                            for (int box_col = 0; box_col < 3; ++box_col) {
                                if (reduce_candidates(puzzle, box_row, box_col)) update_flag = true;
                            }
                        }
                    } else {
                        std::cerr << "Unknown method: " << method << std::endl;
                        break;
                    }
                
                if (print_debug_data) {
                    puzzle.decimal_print();
                    std::cout << i << " iterations ran." << std::endl;
                    std::cout << "Update = " << update_flag << std::endl;
                    std::cout << "Method = " << method << std::endl;
                    for (int num = 1; num <= 9; ++num) {
                        std::cout << "Number " << num << " solved count: " << puzzle.number_solved_count[num - 1] << std::endl;
                    }
                }

                if (method == "reduce candidates" && update_flag == true) {

                    method = "naked single";
                    if (print_debug_data) std::cout << "Switching to naked single method." << std::endl;

                }


                if (update_flag == false) {

                    no_update_count++;

                    if(no_update_count >= 5) { // Prevent infinite loop
                        if (method != "reduce candidates" && !reduce_candidates_attempted) {
                            method = "reduce candidates";
                            reduce_candidates_attempted = true;
                            no_update_count = 0; // Reset the counter
                            // std::cout << "Switching to reduce candidates method." << std::endl;
                            // std::cout << std::endl;
                            continue;
                        } else {
                            // std::cout << "No further progress can be made. Exiting." << std::endl;
                            break;
                        }
                    }

                    if (method == "naked single") {
                        method = "hidden single";
                        if (print_debug_data) std::cout << "Switching to hidden single method." << std::endl;
                    } 
                    else if (method == "hidden single") {
                        method = "naked single";
                        if (print_debug_data) std::cout << "Switching to naked single method." << std::endl;
                    }
                }
                
                if (print_debug_data) std::cout << std::endl;

                if (puzzle_is_solved(puzzle)) break; // Exit the loop if the puzzle is solved

            } // end of while(true) loop



            if (print_debug_data) {
                std::cout << "Puzzle solved!" << std::endl;
                puzzle.decimal_print();
                std::cout << "Total iterations: " << i << std::endl;
            }

            puzzle.reset(); // Reset the puzzle for the next run

        }

        const auto end = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> elapsed = end - start;

        std::cout << "Number of Solves: " << RUNS << std::endl;
        std::cout << "Average Time Per Solve: " << elapsed.count() / RUNS << " ms" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown exception occurred." << std::endl;
    }     

    return 0;

}
