# SudokuSolver
A console-based C++ Sudoku solver that uses bitmasks to track candidates and applies naked- and hidden-single strategies. The `Puzzle` class stores the 9x9 candidate grid and caches of solved digits for each row, column, and box.

To build from a terminal opened in the project folder, run:

```powershell
.\build.bat
```

This compiles `main.cpp`, `solver_algorithms.cpp`, and `load_puzzle.cpp` into `main.exe`, including the Puzzle class from `puzzle.cpp`. It requires `g++` to be installed and available on your `PATH`. In VS Code, **Ctrl+Shift+B** runs the same build script.

Initialize the puzzle bank after cloning:

```powershell
git submodule update --init --recursive
```

Run the solver from the project folder with a difficulty and an optional one-based line number:

```powershell
.\main.exe easy 1
.\main.exe medium
.\main.exe --random
```

Supported difficulties are `easy`, `medium`, `hard`, and `diabolical`. Omitting the line number selects a random puzzle from that difficulty; `--random` (or `-r`) selects both randomly. The current strategies may leave harder puzzles unsolved.

`python test_run_times.py` benchmarks the first easy puzzle by default. Edit `EXE_ARGS` in that script to benchmark a different puzzle.
