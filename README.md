# SudokuSolver
A console-based C++ Sudoku solver that uses bitmasks to track candidates and applies naked- and hidden-single strategies. The `Puzzle` class stores the 9x9 candidate grid and caches of solved digits for each row, column, and box.

To build from a terminal opened in the project folder, run:

```powershell
.\build.bat
```

This compiles `main.cpp` and `solver_algorithms.cpp` into `main.exe`, including the Puzzle class from `puzzle.cpp`. It requires `g++` to be installed and available on your `PATH`. In VS Code, **Ctrl+Shift+B** runs the same build script.
