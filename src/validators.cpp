#include "validators.h"

#include <cmath>
#include <unordered_map>
#include <unordered_set>

namespace {

bool isFinite(double value) {
    return std::isfinite(value);
}

} // namespace

bool validateSnapshots(const std::vector<Snapshot>& snapshots,
                       std::string& error) {
    std::unordered_set<std::string> host_dates;

    if (snapshots.empty()) {
        error = "CSV file contains no snapshot rows";
        return false;
    }

    for (const Snapshot& snapshot : snapshots) {
        if (snapshot.host.empty()) {
            error = "snapshot host must not be empty";
            return false;
        }
        if (!isFinite(snapshot.used_gb) ||
            !isFinite(snapshot.total_gb) ||
            !isFinite(snapshot.inode_pct)) {
            error = "snapshot values must be finite numbers";
            return false;
        }
        if (snapshot.used_gb < 0.0) {
            error = "negative used_gb is invalid for host '" +
                    snapshot.host + "' on " + snapshot.date_text;
            return false;
        }
        if (snapshot.total_gb <= 0.0) {
            error = "total_gb must be greater than zero for host '" +
                    snapshot.host + "' on " + snapshot.date_text;
            return false;
        }
        if (snapshot.used_gb > snapshot.total_gb) {
            error = "used_gb exceeds total_gb for host '" +
                    snapshot.host + "' on " + snapshot.date_text;
            return false;
        }
        if (snapshot.inode_pct < 0.0 || snapshot.inode_pct > 100.0) {
            error = "inode_pct must be between 0 and 100 for host '" +
                    snapshot.host + "' on " + snapshot.date_text;
            return false;
        }

        std::string key = snapshot.host + "\x1f" + snapshot.date_text;
        if (host_dates.find(key) != host_dates.end()) {
            error = "duplicate snapshot for host '" + snapshot.host +
                    "' on " + snapshot.date_text;
            return false;
        }
        host_dates.insert(key);
    }

    return true;
}

bool validateRules(const std::vector<AlertRule>& rules,
                   const std::vector<Snapshot>& snapshots,
                   std::string& error) {
    if (rules.empty()) {
        error = "rules JSON array must not be empty";
        return false;
    }

    std::unordered_set<std::string> known_hosts;
    for (const Snapshot& snapshot : snapshots) {
        known_hosts.insert(snapshot.host);
    }

    std::unordered_set<std::string> ids;
    for (const AlertRule& rule : rules) {
        if (rule.id.empty()) {
            error = "rule id must not be empty";
            return false;
        }
        if (ids.find(rule.id) != ids.end()) {
            error = "duplicate rule id '" + rule.id + "'";
            return false;
        }
        ids.insert(rule.id);

        if (rule.host.empty()) {
            error = "host must not be empty for rule '" +
                    rule.id + "'";
            return false;
        }
        if (known_hosts.find(rule.host) == known_hosts.end()) {
            error = "rule '" + rule.id + "' references unknown host '" +
                    rule.host + "'";
            return false;
        }

        switch (rule.type) {
        case RuleType::UtilizationPct:
            if (!isFinite(rule.threshold_pct) ||
                rule.threshold_pct < 0.0 ||
                rule.threshold_pct > 100.0) {
                error = "threshold_pct must be between 0 and 100 for rule '" +
                        rule.id + "'";
                return false;
            }
            if (!isFinite(rule.hysteresis_pct) ||
                rule.hysteresis_pct < 0.0 ||
                rule.hysteresis_pct > 100.0) {
                error = "hysteresis_pct must be between 0 and 100 for rule '" +
                        rule.id + "'";
                return false;
            }
            break;

        case RuleType::DailyGrowthGb:
            if (!isFinite(rule.min_delta_gb) ||
                rule.min_delta_gb < 0.0) {
                error = "min_delta_gb must be non-negative for rule '" +
                        rule.id + "'";
                return false;
            }
            if (rule.streak_days < 1) {
                error = "streak_days must be at least 1 for rule '" +
                        rule.id + "'";
                return false;
            }
            break;

        case RuleType::DaysToFull:
            if (rule.lookback_days < 1) {
                error = "lookback_days must be at least 1 for rule '" +
                        rule.id + "'";
                return false;
            }
            if (!isFinite(rule.max_days_left) ||
                rule.max_days_left < 0.0) {
                error = "max_days_left must be non-negative for rule '" +
                        rule.id + "'";
                return false;
            }
            break;

        case RuleType::InodeDivergence:
            if (!isFinite(rule.min_gap_pct) ||
                rule.min_gap_pct < 0.0 ||
                rule.min_gap_pct > 100.0) {
                error = "min_gap_pct must be between 0 and 100 for rule '" +
                        rule.id + "'";
                return false;
            }
            break;
        }
    }

    return true;
}
