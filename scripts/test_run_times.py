"""Run an executable repeatedly and save its reported times to Excel."""

import re
import subprocess
from datetime import datetime
from pathlib import Path
import argparse

from openpyxl import Workbook

# Edit these settings before running the script.
PROJECT_ROOT = Path(__file__).resolve().parent.parent
EXECUTABLE = PROJECT_ROOT / "main.exe"
EXE_ARGS = ["easy", "1"]  # Use the same puzzle for comparable timings.

# Matches a line like "Elapsed time: 12.34 ms".
# The first group in parentheses must capture the number.
TIME_PATTERN = re.compile(
    r"^\s*Average Time Per Solve:\s*(\d+(?:\.\d+)?)\s*ms\s*$",
    re.IGNORECASE | re.MULTILINE,
)
TIME_UNIT = "ms"


def main():

    parser = argparse.ArgumentParser(
        description="Run an executable repeatedly and save its reported times to Excel."
    )
    parser.add_argument(
        "-r", "--runs",
        type=int,
        default=10,
        help=f"Number of runs to perform (default: 10)",
    )
    parser.add_argument(
        "--log_file",
        action="store_true",
        help="Log the output of each run to a text file (default: False)"
    )

    args = parser.parse_args()
    RUNS = args.runs
    LOG_FILE = args.log_file

    executable = EXECUTABLE.expanduser().resolve()
    if not executable.is_file():
        raise SystemExit(f"Executable not found: {executable}")
    if RUNS < 1:
        raise SystemExit("RUNS must be at least 1.")

    if LOG_FILE:
        workbook = Workbook()
        sheet = workbook.active
        sheet.title = "Run Times"
        sheet.append(["Run", f"Elapsed time ({TIME_UNIT})", "Status"])
        sheet.column_dimensions["B"].width = 18
        sheet.column_dimensions["D"].width = 13

    try:

        average = 0

        for run in range(1, RUNS + 1):
            result = subprocess.run(
                [str(executable), *EXE_ARGS],
                cwd=PROJECT_ROOT,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                errors="replace",
            )

            match = TIME_PATTERN.search(result.stdout)
            elapsed = None
            if result.returncode != 0:
                status = f"Exit code {result.returncode}"
            elif match is None:
                status = "Timing line missing"
            else:
                elapsed = float(match.group(1))
                status = "OK"

            if LOG_FILE:
                sheet.append([run, elapsed, status])
            if elapsed is None:
                print(f"Run {run}/{RUNS}: {status}")
                print(result.stdout.strip() or "(No console output)")
            else:
                print(f"Run {run}/{RUNS}: {elapsed} {TIME_UNIT}")
                average += (elapsed - average) / run
            
    except KeyboardInterrupt:
        print("\nStopped early. Saving completed runs.")
    except OSError as error:
        print(f"Could not launch the executable: {error}")
    finally:

        print(f"\nAverage time per run: {average:.7f} {TIME_UNIT}\n")

        if LOG_FILE:
            timestamp = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
            output_dir = PROJECT_ROOT / "RunTimes"
            output_dir.mkdir(exist_ok=True)
            output = output_dir / f"run_times_{timestamp}.xlsx"

            last_run_row = sheet.max_row
            sheet["D1"] = f"Average ({TIME_UNIT})"

            if last_run_row > 1:
                time_range = f"B2:B{last_run_row}"
                sheet[f"D2"] = f"=AVERAGE(B2:B{last_run_row})"

            with output.open("xb") as file:
                workbook.save(file)

            print(f"Saved {sheet.max_row - 1} run(s) to {output}")

if __name__ == "__main__":
    main()
