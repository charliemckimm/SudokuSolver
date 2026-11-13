#include <iostream>
#include <string>
#include <bitset>
#include <chrono>
#include <vector>


#include "solver_algorithms.h"
#include "load_puzzle.h"
#include "puzzle.cpp"

#define RUNS 1

//   const auto start = std::chrono::steady_clock::now();

void print_breaker() {
    std::cout << "--------------------------------------------------" << std::endl;
}

int main (int argc, char* argv[]) {
    try {

        bool print_intermediate_steps = false;
        bool single_run_debug_data = false;
        bool print_puzzle_data = true;

        // Load Puzzle
        const LoadedPuzzle loaded = load_puzzle(argc, argv);
        Puzzle puzzle(loaded.grid);

        std::cout << std::boolalpha << std::endl; // Print boolean values as true/false instead of 1/0

        std::vector<std::pair<int, std::string>> methods_log; // To store the steps for debugging

        int i{0};

        if (print_puzzle_data) {
            std::cout << "Puzzle ID: " << loaded.id << std::endl;
            std::cout << "Difficulty Value: " << loaded.difficulty_value << std::endl;
            std::cout << "File Location: " << loaded.filename << std::endl << std::endl;
            std::cout << "Initial puzzle:" << std::endl << std::endl;
            puzzle.decimal_print();
        }

        std::cout << "Starting the solver..." << std::endl << std::endl;
        const auto start = std::chrono::steady_clock::now();

        for (i = 0; i < RUNS; ++i) {

            int step {0};
            int no_update_count = 0;

            bool update_flag = false;
            bool reduce_candidates_attempted = false;

            std::string method = "hidden single";

            if (single_run_debug_data) {
                methods_log.clear(); // Clear the log for each run
                if (single_run_debug_data) methods_log.push_back({step, method});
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
                                if (find_naked_single(puzzle, row, col)) {
                                    update_flag = true;
                                    no_update_count = 0;
                                }
                            }
                        }
                    } else if (method == "hidden single") {
                        for (int row = 0; row < 9; ++row) {
                            for (int col = 0; col < 9; ++col) {
                                if (find_hidden_single(puzzle, row, col)) {
                                    update_flag = true;
                                    no_update_count = 0;
                                }
                            }
                        }
                    } else if (method == "reduce candidates") {
                        for (int box_row = 0; box_row < 3; ++box_row) {
                            for (int box_col = 0; box_col < 3; ++box_col) {
                                if (reduce_candidates(puzzle, box_row, box_col)) {
                                    update_flag = true;
                                    no_update_count = 0;
                                }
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

            if (single_run_debug_data) {
                std::cout << std::endl << "Puzzle solved: " << puzzle_is_solved(puzzle) << std::endl;
                std::cout << "Total steps taken: " << step << std::endl;
            }

            if (i + 1 < RUNS) puzzle.reset(); // Reset the puzzle for the next run

        }

        const auto end = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> elapsed = end - start;

        std::cout <<  "Solver finished after " << i << " runs." << std::endl << std::endl;
        std::cout << "Final puzzle state after last run:" << std::endl << std::endl;
        puzzle.decimal_print();
        std::cout << "Puzzle solved: " << puzzle_is_solved(puzzle) << std::endl << std::endl;

        if (puzzle_is_solved(puzzle)){
            print_breaker();
            std::cout << "SOLVER RUN TIME STATISTICS:" << std::endl;
            std::cout << "Total Time for " << RUNS << " runs: " << elapsed.count() << " ms" << std::endl;

            std::cout << "Number of Solves: " << RUNS << std::endl;
            std::cout << "Average Time Per Solve: " << elapsed.count() / RUNS << " ms" << std::endl;
        }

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
        std::cerr << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown exception occurred." << std::endl;
        return 1;
    }     
    return 0;

}
