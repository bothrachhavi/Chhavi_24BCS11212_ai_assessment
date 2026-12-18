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

## AI usage and development log

AI was used as an engineering assistant for architecture, implementation, tests, and presentation preparation. The project does not rely on AI at runtime.

**Genuine mistake observed:** an initial JSON parser implementation tried to read the rule `type` through an unnecessary lambda in a required-string expression. This could make field handling inconsistent and was corrected to direct `id`, `host`, and `type` string parsing followed by type-specific field parsing. This mistake was caught through code review before tests were completed.
