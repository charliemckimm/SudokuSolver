#include "load_puzzle.h"
#include "puzzle.h"
#include "solver_algorithms.h"

#include <cctype>
#include <chrono>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#define RUNS 1

//   const auto start = std::chrono::steady_clock::now();

void print_breaker() {
    std::cout << "--------------------------------------------------" << std::endl;
}

int main (int argc, char* argv[]) {
    std::cout << std::endl;
    try {

        // Output controls: edit these flags, then rebuild main.exe.
        const bool print_solved_status =        true;   // Final "Puzzle solved:" line.
        
        const bool print_puzzle_data =          false;  // Puzzle ID, difficulty, and file.
        const bool print_initial_puzzle =       false;  // Grid before solving.
        const bool print_solver_messages =      false;   // Start, finish, and stalled solver.
        const bool print_intermediate_steps =   false;  // Step number, update, and method.
        const bool print_intermediate_puzzles = false;  // Grid after each step.
        const bool print_method_changes =       false;  // Strategy switches.
        const bool print_run_summary =          false;  // Solved status and steps per run.
        const bool print_method_roadmap =       false;  // Strategy history for the last run.
        const bool print_final_puzzle =         false;  // Grid after the last run.
        const bool print_run_times =            true;   // Timing statistics for solved puzzles.

        const bool debug_mode =                 false;

        // Load Puzzle
        const LoadedPuzzle loaded = load_puzzle(argc, argv);
        Puzzle puzzle(loaded.grid);

        std::cout << std::boolalpha; // Print boolean values as true/false instead of 1/0

        std::vector<std::pair<int, std::string>> methods_log; // To store the steps for debugging

        int i{0};

        if (print_puzzle_data) {
            std::cout << "Puzzle ID: " << loaded.id << std::endl;
            std::cout << "Difficulty Value: " << loaded.difficulty_value << std::endl;
            std::cout << "File Location: " << loaded.filename << std::endl << std::endl;
        }
        if (print_initial_puzzle) {
            std::cout << "Initial puzzle:" << std::endl << std::endl;
            puzzle.decimal_print();
        }

        if (print_solver_messages) std::cout << "Starting the solver..." << std::endl << std::endl;
        const auto start = std::chrono::steady_clock::now();

        for (i = 0; i < RUNS; ++i) {

            int step {0};

            bool update_flag = false;

            std::string method = "naked single";

            if (print_method_roadmap) {
                methods_log.clear(); // Clear the log for each run
                methods_log.push_back({step, method});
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
                                }
                            }
                        }
                    } else if (method == "hidden single") {
                        for (int row = 0; row < 9; ++row) {
                            for (int col = 0; col < 9; ++col) {
                                if (find_hidden_single(puzzle, row, col)) {
                                    update_flag = true;
                                }
                            }
                        }
                    } else if (method == "naked pairs") {
                        update_flag = find_naked_pairs(puzzle);
                    } else if (method == "hidden pairs"){
                        update_flag = find_hidden_pairs(puzzle);
                    } else if (method == "naked triplets") {
                        update_flag = find_naked_triplets(puzzle);
                    } else if (method == "hidden triplets") {
                        update_flag = find_hidden_triplets(puzzle);
                    } else if (method == "locked candidates pointing") {
                        update_flag = locked_candidates_pointing(puzzle);
                    } else if (method == "locked candidates claiming") {
                        update_flag = locked_candidates_claiming(puzzle);
                    } else if (method == "xy-wing") {
                        update_flag = find_xy_wing(puzzle);
                    } else if (method == "xyz-wing") {
                        update_flag = find_xyz_wing(puzzle);
                    } else if (method == "find cell forcing chain") {
                        update_flag = find_cell_forcing_chain(puzzle);
                    } else {
                        std::cerr << "Unknown method: " << method << std::endl;
                        break;
                    }

                if (print_intermediate_puzzles) puzzle.decimal_print();
                if (print_intermediate_steps) {
                    std::cout << "Update = " << update_flag << std::endl;
                    std::cout << "Method = " << method << std::endl;
                }

                if (method != "naked single" && update_flag) {

                    method = "naked single";
                    if (print_method_roadmap) methods_log.push_back({step, method});
                    if (print_method_changes) std::cout << "Switching to naked single method." << std::endl;

                }


                if (update_flag == false) {

                    if (method == "naked single") {
                        method = "hidden single";
                    } else if (method == "hidden single") {
                        method = "naked pairs";
                    } else if (method == "naked pairs") {
                        method = "locked candidates pointing";
                    } else if (method == "locked candidates pointing") {
                        method = "locked candidates claiming";
                    } else if (method == "locked candidates claiming") {
                        method = "hidden pairs";
                    } else if (method == "hidden pairs") {
                        method = "naked triplets";
                    } else if (method == "naked triplets") {
                        method = "hidden triplets";
                    } else if (method == "hidden triplets") {
                        method = "xy-wing";
                    } else if (method == "xy-wing") {
                        method = "xyz-wing";
                    } else if (method == "xyz-wing") {
                        method = "find cell forcing chain";
                    } else {
                        if (print_solver_messages) std::cout << "No further progress can be made. Exiting." << std::endl;
                        break;
                    }
                    if (print_method_roadmap) methods_log.push_back({step, method});
                    if (print_method_changes) {
                        std::cout << "Switching to " << method << " method." << std::endl;
                    }
                }

                if (print_intermediate_steps) std::cout << std::endl;

                if (puzzle_is_solved(puzzle)) break; // Exit the loop if the puzzle is solved


            } // end of while(true) loop

            if (print_run_summary) {
                std::cout << std::endl << "Puzzle solved: " << puzzle_is_solved(puzzle) << std::endl;
                std::cout << "Total steps taken: " << step << std::endl;
            }

            if (i + 1 < RUNS) puzzle.reset(); // Reset the puzzle for the next run

        }

        const auto end = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> elapsed = end - start;

        if (print_solver_messages) std::cout << "Solver finished after " << i << " runs." << std::endl << std::endl;
        if (print_final_puzzle) {
            std::cout << "Final puzzle state after last run:" << std::endl << std::endl;
            puzzle.decimal_print();
        }
        if (print_solved_status) std::cout << "Puzzle solved: " << puzzle_is_solved(puzzle) << std::endl << std::endl;

        if (print_run_times && puzzle_is_solved(puzzle)) {
            print_breaker();
            std::cout << "SOLVER RUN TIME STATISTICS:" << std::endl;
            std::cout << "Total Time for " << RUNS << " runs: " << elapsed.count() << " ms" << std::endl;

            std::cout << "Number of Solves: " << RUNS << std::endl;
            std::cout << "Average Time Per Solve: " << elapsed.count() / RUNS << " ms" << std::endl;
        }

        if (print_method_roadmap) {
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

        while (debug_mode) {
            std::string input;
            std::string command;

            std::cout << "Enter Command: ";
            std::getline(std::cin, input);
            std::istringstream iss(input);

            if (!(iss >> command)) {
                continue;
            }

            if (command == "inspect_cell") {
                std::string coordinates;
                if (iss >> coordinates) {
                    if (coordinates.length() == 1) {
                        std::string second;
                        if (iss >> second && second.length() == 1) {
                            coordinates += second;
                        }
                    }

                    if (coordinates.length() == 2 && std::isdigit(coordinates[0]) && std::isdigit(coordinates[1])) {
                        int x = coordinates[0] - '0';
                        int y = coordinates[1] - '0';
                        if (x > 8 || y > 8) {
                            std::cout << "Invalid coordinates for inspect_cell" << std::endl;
                            continue;
                        }
                        std::cout << "x=" << x << " y=" << y <<std::endl;
                        std::vector<int> candidates = inspect_cell(puzzle, x, y);
                        for (int candidate : candidates) {
                            std::cout << candidate << ' ';
                        }
                        std::cout << std::endl;
                    } else {
                        std::cout << "Invalid coordinates for inspect_cell" << std::endl;
                        continue;
                    }
                } else {
                    std::cout << "inspect_cell requires coordinates" << std::endl;
                    continue;
                }
            } else {
                std::cout << "invalid command" << std::endl;
                continue;
            }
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
