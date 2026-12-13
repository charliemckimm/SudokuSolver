import subprocess
import argparse
from pathlib import Path

EASY_LINE = 100000
MEDIUM_LINE = 352643
HARD_LINE = 321592
DIABOLICAL_LINE = 119681

# Resolve paths from this script rather than the terminal's working directory.
PROJECT_ROOT = Path(__file__).resolve().parent.parent
EXECUTABLE = PROJECT_ROOT / "main.exe"


def main():

    parser = argparse.ArgumentParser(
        description="Solve all puzzles in a given file in sudoku-exchange-puzzle-bank"
    )
    parser.add_argument(
        "difficulty",
        help = "Options: easy, medium, hard, or diabolical"
    )
    parser.add_argument(
        "--num_puzzles", "-n",
        type = int,
        default=None,
        help="Amount of puzzles to solve from the file. Defaults to all lines available"
    )

    args = parser.parse_args()

    num_lines = 0

    if (args.difficulty == "easy"):
        num_lines = EASY_LINE
    elif (args.difficulty == "medium"):
        num_lines = MEDIUM_LINE
    elif (args.difficulty == "hard"):
        num_lines = HARD_LINE
    elif (args.difficulty == "diabolical"):
        num_lines = DIABOLICAL_LINE
    else:
        raise SystemExit("Difficulty must be either easy, medium, hard, or diabolical")

    if args.num_puzzles is not None:
        if not 1 <= args.num_puzzles <= num_lines:
            parser.error(f"--num_puzzles must be between 1 and {num_lines}")
        num_lines = args.num_puzzles

    executable = EXECUTABLE.expanduser().resolve()

    if not executable.is_file():
        raise SystemExit(f"Executable not found: {executable}")
    if num_lines < 1:
        raise SystemExit("RUNS must be at least 1.")

    num_solved = 0

    unsolved_puzzle_lines = []

    for line in range(1, num_lines + 1):
        result = subprocess.run(
            [str(executable), args.difficulty, str(line)],
            cwd=PROJECT_ROOT,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
        )
        
        if result.returncode != 0:
            print(f"Puzzle {line}/{num_lines}: execution failed")
            print(result.stdout)
        elif "Puzzle solved: true" in result.stdout:
            print(f"Puzzle {line}/{num_lines}: Solved")
            num_solved += 1
        else:
            print(f"Puzzle {line}/{num_lines}: Couldn't Solve")
            unsolved_puzzle_lines.append(line)

        # if (line % 1000 == 0):
        #     print(f"Solved {num_solved}/{num_lines}")

    success = (num_solved/num_lines) * 100

    print(f"\n\nSolved {num_solved}/{num_lines} Puzzles ({success}%)")
    print(f"Difficulty: {args.difficulty}")
    # if (success != 100):
    #     print(unsolved_puzzle_lines)


if __name__ == "__main__":
    main()
