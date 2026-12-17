#ifndef SERVER_DISK_CAPACITY_MONITOR_MODELS_H
#define SERVER_DISK_CAPACITY_MONITOR_MODELS_H

#include <chrono>
#include <cstdint>
#include <ratio>
#include <string>

using CalendarDay = std::chrono::duration<std::int64_t, std::ratio<86400>>;
using CalendarDate = std::chrono::time_point<std::chrono::system_clock, CalendarDay>;

enum class RuleType {
    UtilizationPct,
    DailyGrowthGb,
    DaysToFull,
    InodeDivergence
};

struct Snapshot {
    std::string date_text;
    CalendarDate date;
    std::string host;
    double used_gb = 0.0;
    double total_gb = 0.0;
    double inode_pct = 0.0;
};

struct AlertRule {
    std::string id;
    std::string host;
    RuleType type = RuleType::UtilizationPct;

    double threshold_pct = 0.0;
    double hysteresis_pct = 0.0;
    double min_delta_gb = 0.0;
    int streak_days = 0;
    int lookback_days = 0;
    double max_days_left = 0.0;
    double min_gap_pct = 0.0;
};

struct Alert {
    CalendarDate date;
    std::string date_text;
    std::string rule_id;
    std::string host;
    std::string description;
};

#endif
