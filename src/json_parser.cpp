#include "json_parser.h"

#include "third_party/json.hpp"

#include <fstream>

using json = nlohmann::json;

namespace {

bool requireField(const json& object,
                  const std::string& field,
                  std::string& error) {
    if (!object.contains(field)) {
        error = "missing required JSON field '" + field + "'";
        return false;
    }
    return true;
}

bool requireString(const json& object,
                   const std::string& field,
                   std::string& value,
                   std::string& error) {
    if (!requireField(object, field, error)) {
        return false;
    }
    if (!object[field].is_string()) {
        error = "JSON field '" + field + "' must be a string";
        return false;
    }
    value = object[field].get<std::string>();
    return true;
}

bool requireNumber(const json& object,
                   const std::string& field,
                   double& value,
                   std::string& error) {
    if (!requireField(object, field, error)) {
        return false;
    }
    if (!object[field].is_number()) {
        error = "JSON field '" + field + "' must be a number";
        return false;
    }
    value = object[field].get<double>();
    return true;
}

bool requireInteger(const json& object,
                    const std::string& field,
                    int& value,
                    std::string& error) {
    if (!requireField(object, field, error)) {
        return false;
    }
    if (!object[field].is_number_integer()) {
        error = "JSON field '" + field + "' must be an integer";
        return false;
    }
    value = object[field].get<int>();
    return true;
}

} // namespace

bool parseJsonFile(const std::string& path,
                   std::vector<AlertRule>& rules,
                   std::string& error) {
    std::ifstream input(path);
    if (!input.is_open()) {
        error = "unable to open rules JSON file '" + path + "'";
        return false;
    }

    json document;
    try {
        input >> document;
    } catch (const json::parse_error& exception) {
        error = "invalid JSON syntax: " +
                std::string(exception.what());
        return false;
    }

    if (!document.is_array()) {
        error = "rules JSON root must be an array";
        return false;
    }
    if (document.empty()) {
        error = "rules JSON array must not be empty";
        return false;
    }

    for (std::size_t i = 0; i < document.size(); ++i) {
        const json& object = document[i];
        if (!object.is_object()) {
            error = "rule at index " + std::to_string(i) +
                    " must be a JSON object";
            return false;
        }

        AlertRule rule;
        std::string type;
        if (!requireString(object, "id", rule.id, error) ||
            !requireString(object, "host", rule.host, error) ||
            !requireString(object, "type", type, error)) {
            return false;
        }

        if (type == "utilization_pct") {
            rule.type = RuleType::UtilizationPct;
            if (!requireNumber(object, "threshold_pct",
                               rule.threshold_pct, error) ||
                !requireNumber(object, "hysteresis_pct",
                               rule.hysteresis_pct, error)) {
                return false;
            }
        } else if (type == "daily_growth_gb") {
            rule.type = RuleType::DailyGrowthGb;
            if (!requireNumber(object, "min_delta_gb",
                               rule.min_delta_gb, error) ||
                !requireInteger(object, "streak_days",
                                rule.streak_days, error)) {
                return false;
            }
        } else if (type == "days_to_full") {
            rule.type = RuleType::DaysToFull;
            if (!requireInteger(object, "lookback_days",
                                rule.lookback_days, error) ||
                !requireNumber(object, "max_days_left",
                               rule.max_days_left, error)) {
                return false;
            }
        } else if (type == "inode_divergence") {
            rule.type = RuleType::InodeDivergence;
            if (!requireNumber(object, "min_gap_pct",
                               rule.min_gap_pct, error)) {
                return false;
            }
        } else {
            error = "unsupported rule type '" + type + "'";
            return false;
        }

        rules.push_back(rule);
    }

    return true;
}
