#include "alert_evaluator.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>

namespace {

std::string formatNumber(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(10) << value;
    std::string text = stream.str();
    while (text.size() > 1 &&
           text.back() == '0') {
        text.pop_back();
    }
    if (text.back() == '.') {
        text.pop_back();
    }
    if (text == "-0") {
        text = "0";
    }
    return text;
}

std::vector<Alert> evaluateUtilization(
    const AlertRule& rule,
    const std::vector<Snapshot>& snapshots) {
    std::vector<Alert> alerts;
    bool alert_active = false;

    for (const Snapshot& snapshot : snapshots) {
        double utilization =
            snapshot.total_gb == 0.0
                ? 0.0
                : snapshot.used_gb / snapshot.total_gb * 100.0;

        if (alert_active) {
            if (utilization < rule.threshold_pct - rule.hysteresis_pct) {
                alert_active = false;
            }
            continue;
        }

        if (utilization >= rule.threshold_pct) {
            alert_active = true;
            alerts.push_back(Alert{
                snapshot.date,
                snapshot.date_text,
                rule.id,
                rule.host,
                "utilization_pct >= " +
                    formatNumber(rule.threshold_pct) + "%"
            });
        }
    }

    return alerts;
}

std::vector<Alert> evaluateDailyGrowth(
    const AlertRule& rule,
    const std::vector<Snapshot>& snapshots) {
    std::vector<Alert> alerts;
    int qualifying_streak = 0;
    bool streak_alert_active = false;

    for (std::size_t i = 1; i < snapshots.size(); ++i) {
        const Snapshot& previous = snapshots[i - 1];
        const Snapshot& current = snapshots[i];

        CalendarDay elapsed =
            current.date - previous.date;
        long long elapsed_days =
            elapsed.count();

        if (elapsed_days != 1) {
            qualifying_streak = 0;
            streak_alert_active = false;
            continue;
        }

        double growth = current.used_gb - previous.used_gb;
        if (growth < rule.min_delta_gb) {
            qualifying_streak = 0;
            streak_alert_active = false;
            continue;
        }

        ++qualifying_streak;
        if (qualifying_streak >= rule.streak_days &&
            !streak_alert_active) {
            streak_alert_active = true;
            alerts.push_back(Alert{
                current.date,
                current.date_text,
                rule.id,
                rule.host,
                "daily_growth_gb >= " +
                    formatNumber(rule.min_delta_gb) + "GB (" +
                    std::to_string(rule.streak_days) + "d)"
            });
        }
    }

    return alerts;
}

std::vector<Alert> evaluateDaysToFull(
    const AlertRule& rule,
    const std::vector<Snapshot>& snapshots) {
    std::vector<Alert> alerts;
    bool has_previous_condition = false;
    bool previous_condition = false;

    for (std::size_t i = 1; i < snapshots.size(); ++i) {
        if (i < static_cast<std::size_t>(rule.lookback_days)) {
            continue;
        }

        const std::size_t first_transition =
            i - static_cast<std::size_t>(rule.lookback_days);
        double growth_sum = 0.0;
        bool valid_window = true;

        for (std::size_t j = first_transition + 1;
             j <= i;
             ++j) {
            const Snapshot& previous = snapshots[j - 1];
            const Snapshot& current = snapshots[j];
            long long elapsed_days =
                (current.date - previous.date).count();
            if (elapsed_days <= 0) {
                valid_window = false;
                break;
            }

            double daily_growth =
                (current.used_gb - previous.used_gb) /
                static_cast<double>(elapsed_days);
            growth_sum += daily_growth;
        }

        if (!valid_window) {
            continue;
        }

        double average_growth =
            growth_sum /
            static_cast<double>(rule.lookback_days);

        bool current_condition = false;
        double remaining_gb = snapshots[i].total_gb -
                              snapshots[i].used_gb;
        double days_to_full = 0.0;

        if (average_growth > 0.0) {
            days_to_full = remaining_gb / average_growth;
            current_condition =
                days_to_full <= rule.max_days_left;
        }

        if (has_previous_condition &&
            !previous_condition &&
            current_condition) {
            alerts.push_back(Alert{
                snapshots[i].date,
                snapshots[i].date_text,
                rule.id,
                rule.host,
                "days_to_full <= " +
                    formatNumber(rule.max_days_left) + "d (" +
                    formatNumber(days_to_full) + "d)"
            });
        } else if (!has_previous_condition &&
                   current_condition) {
            alerts.push_back(Alert{
                snapshots[i].date,
                snapshots[i].date_text,
                rule.id,
                rule.host,
                "days_to_full <= " +
                    formatNumber(rule.max_days_left) + "d (" +
                    formatNumber(days_to_full) + "d)"
            });
        }

        previous_condition = current_condition;
        has_previous_condition = true;
    }

    return alerts;
}

std::vector<Alert> evaluateInodeDivergence(
    const AlertRule& rule,
    const std::vector<Snapshot>& snapshots) {
    std::vector<Alert> alerts;
    bool has_previous_condition = false;
    bool previous_condition = false;

    for (const Snapshot& snapshot : snapshots) {
        double disk_utilization =
            snapshot.used_gb / snapshot.total_gb * 100.0;
        double inode_gap =
            snapshot.inode_pct - disk_utilization;
        bool current_condition =
            inode_gap >= rule.min_gap_pct;

        if (has_previous_condition &&
            !previous_condition &&
            current_condition) {
            alerts.push_back(Alert{
                snapshot.date,
                snapshot.date_text,
                rule.id,
                rule.host,
                "inode_divergence >= " +
                    formatNumber(rule.min_gap_pct) + "%"
            });
        }

        previous_condition = current_condition;
        has_previous_condition = true;
    }

    return alerts;
}

} // namespace

std::vector<Alert> evaluateRules(
    const std::vector<Snapshot>& snapshots,
    const std::vector<AlertRule>& rules) {
    std::map<std::string, std::vector<Snapshot>> snapshots_by_host;
    for (const Snapshot& snapshot : snapshots) {
        snapshots_by_host[snapshot.host].push_back(snapshot);
    }

    for (auto& entry : snapshots_by_host) {
        std::sort(entry.second.begin(), entry.second.end(),
                  [](const Snapshot& left, const Snapshot& right) {
                      return left.date < right.date;
                  });
    }

    std::vector<Alert> alerts;
    for (const AlertRule& rule : rules) {
        auto host_it = snapshots_by_host.find(rule.host);
        if (host_it == snapshots_by_host.end()) {
            continue;
        }

        std::vector<Alert> rule_alerts;
        switch (rule.type) {
        case RuleType::UtilizationPct:
            rule_alerts =
                evaluateUtilization(rule, host_it->second);
            break;
        case RuleType::DailyGrowthGb:
            rule_alerts =
                evaluateDailyGrowth(rule, host_it->second);
            break;
        case RuleType::DaysToFull:
            rule_alerts =
                evaluateDaysToFull(rule, host_it->second);
            break;
        case RuleType::InodeDivergence:
            rule_alerts =
                evaluateInodeDivergence(rule, host_it->second);
            break;
        }

        alerts.insert(alerts.end(),
                      rule_alerts.begin(),
                      rule_alerts.end());
    }

    std::sort(alerts.begin(), alerts.end(),
              [](const Alert& left, const Alert& right) {
                  if (left.date != right.date) {
                      return left.date < right.date;
                  }
                  if (left.rule_id != right.rule_id) {
                      return left.rule_id < right.rule_id;
                  }
                  return left.host < right.host;
              });

    return alerts;
}
