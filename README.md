# Server Disk Capacity Monitor

Reads daily disk/inode snapshots and JSON alert rules, evaluates four rule types, and prints fired alerts in deterministic date and rule-ID order.

## Requirements

- C++17 compiler
- CMake 3.16 or newer
- No external runtime package is needed; `third_party/json.hpp` is included.

## Build and run

```text
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/alerts sample_data/disk_usage.csv sample_data/rules.json
```

### Windows (MSVC)

1. Install Visual Studio 2022 Build Tools with the **Desktop development with C++** workload. This provides the MSVC compiler and NMake.
2. Install CMake 3.16 or newer if it is not already available.
3. Open **Developer PowerShell for VS 2022** so `cl` and `nmake` are available.
4. In the repository folder, configure and build:

```text
cmake --version
cmake -S . -B build-msvc -G "NMake Makefiles"
cmake --build build-msvc
ctest --test-dir build-msvc --output-on-failure
build-msvc\alerts.exe sample_data\disk_usage.csv sample_data\rules.json
```

Use a new build folder such as `build-msvc` when switching generators; CMake caches the generator in each build folder.

## Alert types

- `utilization_pct`: Fires at `used_gb / total_gb * 100 >= threshold_pct`, then remains latched until utilization is strictly below `threshold_pct - hysteresis_pct`.
- `daily_growth_gb`: Fires once when `streak_days` consecutive calendar-day increases meet `min_delta_gb`. Missing dates and low/negative growth reset the streak.
- `days_to_full`: Uses the latest `lookback_days` transitions, normalizes irregular intervals to GB/day, and fires on a false-to-true prediction crossing.
- `inode_divergence`: Fires when `inode_pct - used_gb / total_gb * 100` crosses from below to at/above `min_gap_pct`.

## Architecture

- `models.h`: shared C++ data types.
- `csv_parser` / `json_parser`: file parsing.
- `validators`: range, duplicate, host, and rule validation.
- `alert_evaluator`: host grouping, chronological evaluation, independent rule state.
- `output_formatter` / `main`: deterministic output and CLI.

CSV requires `date,host,used_gb,total_gb,inode_pct`. Dates use `YYYY-MM-DD`. Rules are a non-empty JSON array with a unique string `id`, host, supported `type`, and type-specific fields.

## Assumptions

Missing/irregular calendar dates reset daily-growth streaks. Daily growth requires exact consecutive dates. Days-to-full means exactly the latest `lookback_days` transitions and uses elapsed calendar days for irregular intervals. Duplicate host/date snapshots, over-capacity disk usage, unknown hosts, malformed input, empty rule arrays, and duplicate rule IDs are invalid. Insufficient history is a valid non-alert state. Rule IDs sort lexicographically. Floating-point boundaries use direct comparisons without an epsilon.

## AI Usage & Development Log

### AI Prompts Used

I used AI as a development assistant during the project. Some of the key prompts included:

1. **Requirement Analysis:**  
   "Analyse the Server Disk Capacity Monitor problem statement and identify the functional requirements, four alert rules, edge cases, and possible assumptions."

2. **Project Architecture:**  
   "Suggest a modular C++17 project structure for a command-line disk monitoring application using CSV input and JSON-based alert configuration."

3. **Implementation Guidance:**  
   "Help me implement the four alert rules: utilization percentage with hysteresis, consecutive daily growth, days-to-full prediction, and inode divergence."

4. **Edge Case Identification:**  
   "Identify edge cases involving unordered CSV records, multiple hosts, missing historical data, threshold boundaries, and repeated alerts."

5. **Testing:**  
   "Suggest unit and integration test cases to verify the correctness of each alert rule, including boundary conditions."

6. **Code Review:**  
   "Review the implementation for logical errors, incorrect assumptions, and potential improvements. Explain the reasoning behind each suggested change."

### What AI Got Wrong and How I Fixed It

AI initially suggested evaluating daily growth directly from CSV row order. I identified that input records could be unordered, so I grouped records by host, sorted them chronologically, and then calculated growth between consecutive records.

### My Learning

AI helped accelerate development and identify potential edge cases, but I independently reviewed the suggested logic and verified changes through testing. This helped me understand the importance of validating AI-generated solutions rather than blindly accepting them.
