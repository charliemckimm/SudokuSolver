#include <iostream>
#include <string>
#include <bitset>
#include <chrono>
#include <vector>


#include "solver_algorithms.h"
#include "puzzle.cpp"

#define RUNS 1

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

    std::cout << std::boolalpha; // Print boolean values as true/false instead of 1/0


    try {
        
        Puzzle puzzle(input);

        bool print_debug_data = false;
        bool print_intermediate_steps = false;
        bool single_run_debug_data = true;

        bool update_flag = false;
        bool reduce_candidates_attempted = false;

        std::vector<std::pair<int, std::string>> methods_log; // To store the steps for debugging

        int no_update_count = 0;
        int i{0};

        std::cout << "Starting the solver..." << std::endl << std::endl;
        const auto start = std::chrono::steady_clock::now();

        for (i = 0; i < RUNS; ++i) {

            int step {0};

            std::string method = "hidden single";

            if (single_run_debug_data) {
                methods_log.clear(); // Clear the log for each run
                if (single_run_debug_data) methods_log.push_back({step, method});
            }

            if (print_debug_data) {
                std::cout << "Initial puzzle:" << std::endl;
                puzzle.decimal_print();
            }


            while (true) {

                step++;

                if(print_intermediate_steps) {

                    std::cout << "Step " << step << std::endl << std::endl;
                }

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
                
                if (print_intermediate_steps) {
                    puzzle.decimal_print();
                    std::cout << "Update = " << update_flag << std::endl;
                    std::cout << "Method = " << method << std::endl;
                }

                if (method == "reduce candidates" && update_flag == true) {

                    method = "naked single";
                    if (single_run_debug_data) methods_log.push_back({step, method});
                    if (print_intermediate_steps) std::cout << "Switching to naked single method." << std::endl;

                }


                if (update_flag == false) {

                    no_update_count++;

                    if(no_update_count >= 5) { // Prevent infinite loop
                        if (method != "reduce candidates" && !reduce_candidates_attempted) {
                            method = "reduce candidates";
                            if (single_run_debug_data) methods_log.push_back({step, method});
                            reduce_candidates_attempted = true;
                            no_update_count = 0; // Reset the counter
                            if (print_intermediate_steps) {
                                std::cout << "Switching to reduce candidates method." << std::endl << std::endl;
                            }
                            continue;
                        } else {
                            std::cout << "No further progress can be made. Exiting." << std::endl;
                            break;
                        }
                    }

                    if (method == "naked single") {
                        method = "hidden single";
                        if (single_run_debug_data) methods_log.push_back({step, method});
                        if (print_intermediate_steps) std::cout << "Switching to hidden single method." << std::endl;
                    } 
                    else if (method == "hidden single") {
                        method = "naked single";
                        if (single_run_debug_data) methods_log.push_back({step, method});
                        if (print_intermediate_steps) std::cout << "Switching to naked single method." << std::endl;
                    }
                }
                
                if (print_intermediate_steps) std::cout << std::endl;

                if (puzzle_is_solved(puzzle)) break; // Exit the loop if the puzzle is solved
        

            } // end of while(true) loop



            if (print_debug_data) {
                std::cout << "Puzzle solved!" << std::endl;
                puzzle.decimal_print();
            }

            if (single_run_debug_data) std::cout << "Total steps taken: " << step << std::endl;

            puzzle.reset(); // Reset the puzzle for the next run

        }

        const auto end = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> elapsed = end - start;
        std::cout << std::endl << "Solver finished after " << i << " runs." << std::endl;
        std::cout << "Total Time for " << RUNS << " runs: " << elapsed.count() << " ms" << std::endl;

        std::cout << "Number of Solves: " << RUNS << std::endl;
        std::cout << "Average Time Per Solve: " << elapsed.count() / RUNS << " ms" << std::endl;

        if (single_run_debug_data) {
            std::cout << std::endl << "Roadmap of methods used in the last run:" << std::endl;
            bool first = true;
            for (const auto& method : methods_log) {
                if (!first) {
                    std::cout << " -> ";
                }
                std::cout << method.second << " (" << method.first << ")";
                first = false;
            }
            std::cout << std::endl;
        }

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown exception occurred." << std::endl;
    }     

    std::cout << std::endl;
    return 0;

}
