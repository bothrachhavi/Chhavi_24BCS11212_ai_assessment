#include "alert_evaluator.h"
#include "csv_parser.h"
#include "validators.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int passed = 0;
int failed = 0;

void check(bool condition,
           const std::string& test_name,
           const std::string& detail) {
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cerr << "FAIL: " << test_name
                  << " - " << detail << '\n';
    }
}

Snapshot makeSnapshot(const std::string& date_text,
                      const std::string& host,
                      double used,
                      double total,
                      double inode) {
    Snapshot snapshot;
    snapshot.date_text = date_text;
    snapshot.host = host;
    snapshot.used_gb = used;
    snapshot.total_gb = total;
    snapshot.inode_pct = inode;
    std::string error;
    parseIsoDate(date_text, snapshot.date, error);
    return snapshot;
}

void testUtilization() {
    AlertRule rule;
    rule.id = "u";
    rule.host = "server";
    rule.type = RuleType::UtilizationPct;
    rule.threshold_pct = 85.0;
    rule.hysteresis_pct = 3.0;

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 84, 100, 0),
        makeSnapshot("2026-01-02", "server", 85, 100, 0),
        makeSnapshot("2026-01-03", "server", 82, 100, 0),
        makeSnapshot("2026-01-04", "server", 81, 100, 0),
        makeSnapshot("2026-01-05", "server", 86, 100, 0),
        makeSnapshot("2026-01-06", "server", 90, 100, 0)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 2,
          "utilization boundary and hysteresis",
          "expected 2 alerts, got " + std::to_string(alerts.size()));
    if (alerts.size() == 2) {
        check(alerts[0].date_text == "2026-01-02",
              "first utilization crossing",
              "unexpected date " + alerts[0].date_text);
        check(alerts[1].date_text == "2026-01-05",
              "second utilization crossing",
              "unexpected date " + alerts[1].date_text);
    }
}

void testDailyGrowth() {
    AlertRule rule;
    rule.id = "g";
    rule.host = "server";
    rule.type = RuleType::DailyGrowthGb;
    rule.min_delta_gb = 40.0;
    rule.streak_days = 2;

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 100, 1000, 0),
        makeSnapshot("2026-01-02", "server", 145, 1000, 0),
        makeSnapshot("2026-01-03", "server", 195, 1000, 0),
        makeSnapshot("2026-01-04", "server", 210, 1000, 0),
        makeSnapshot("2026-01-05", "server", 258, 1000, 0),
        makeSnapshot("2026-01-06", "server", 308, 1000, 0)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 2,
          "daily growth streak",
          "expected 2 alerts, got " + std::to_string(alerts.size()));
    if (!alerts.empty()) {
        check(alerts[0].date_text == "2026-01-03",
              "first daily growth crossing",
              "unexpected date " + alerts[0].date_text);
    }
}

void testMissingDateGrowth() {
    AlertRule rule;
    rule.id = "g";
    rule.host = "server";
    rule.type = RuleType::DailyGrowthGb;
    rule.min_delta_gb = 40.0;
    rule.streak_days = 2;

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 100, 1000, 0),
        makeSnapshot("2026-01-02", "server", 140, 1000, 0),
        makeSnapshot("2026-01-04", "server", 180, 1000, 0),
        makeSnapshot("2026-01-05", "server", 220, 1000, 0)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 1,
          "missing date resets growth streak",
          "expected 1 alert, got " + std::to_string(alerts.size()));
    if (!alerts.empty()) {
        check(alerts[0].date_text == "2026-01-05",
              "post-gap streak completion",
              "unexpected date " + alerts[0].date_text);
    }
}

void testDaysToFull() {
    AlertRule rule;
    rule.id = "d";
    rule.host = "server";
    rule.type = RuleType::DaysToFull;
    rule.lookback_days = 4;
    rule.max_days_left = 5.0;

    std::vector<Snapshot> snapshots;
    for (int i = 0; i < 7; ++i) {
        std::string date = "2026-01-0" + std::to_string(i + 1);
        snapshots.push_back(
            makeSnapshot(date, "server",
                         900.0 + i * 20.0,
                         1000.0, 0.0));
    }

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 1,
          "days to full sustained condition",
          "expected 1 alert, got " + std::to_string(alerts.size()));
}

void testIrregularDaysToFull() {
    AlertRule rule;
    rule.id = "d";
    rule.host = "server";
    rule.type = RuleType::DaysToFull;
    rule.lookback_days = 2;
    rule.max_days_left = 2.0;

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 970, 1000, 0),
        makeSnapshot("2026-01-03", "server", 980, 1000, 0),
        makeSnapshot("2026-01-04", "server", 1000, 1000, 0)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 1,
          "irregular interval days to full",
          "expected 1 alert, got " + std::to_string(alerts.size()));
}

void testInodeDivergence() {
    AlertRule rule;
    rule.id = "i";
    rule.host = "server";
    rule.type = RuleType::InodeDivergence;
    rule.min_gap_pct = 25.0;

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 10, 100, 20),
        makeSnapshot("2026-01-02", "server", 20, 100, 40),
        makeSnapshot("2026-01-03", "server", 30, 100, 58),
        makeSnapshot("2026-01-04", "server", 40, 100, 68),
        makeSnapshot("2026-01-05", "server", 50, 100, 60),
        makeSnapshot("2026-01-06", "server", 60, 100, 85)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {rule});
    check(alerts.size() == 2,
          "inode false-to-true crossings",
          "expected 2 alerts, got " + std::to_string(alerts.size()));
    if (alerts.size() == 2) {
        check(alerts[0].date_text == "2026-01-03",
              "first inode crossing",
              "unexpected date " + alerts[0].date_text);
        check(alerts[1].date_text == "2026-01-06",
              "second inode crossing",
              "unexpected date " + alerts[1].date_text);
    }
}

void testSorting() {
    AlertRule first;
    first.id = "2";
    first.host = "server";
    first.type = RuleType::UtilizationPct;
    first.threshold_pct = 50.0;
    first.hysteresis_pct = 0.0;

    AlertRule second = first;
    second.id = "10";

    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-02-02", "server", 50, 100, 0),
        makeSnapshot("2026-02-01", "server", 50, 100, 0)
    };

    std::vector<Alert> alerts =
        evaluateRules(snapshots, {second, first});
    check(alerts.size() == 4,
          "sorted alert collection",
          "expected 4 alerts, got " + std::to_string(alerts.size()));
    if (alerts.size() >= 2) {
        check(alerts[0].date_text == "2026-02-01",
              "date ascending sort",
              "first alert is " + alerts[0].date_text);
        check(alerts[0].rule_id == "10",
              "lexical rule ID sort",
              "first rule is " + alerts[0].rule_id);
    }
}

void testValidation() {
    std::vector<Snapshot> snapshots{
        makeSnapshot("2026-01-01", "server", 101, 100, 0)
    };
    std::string error;
    check(!validateSnapshots(snapshots, error),
          "reject used_gb over total",
          "validation unexpectedly succeeded");

    std::vector<Snapshot> valid{
        makeSnapshot("2026-01-01", "server", 50, 100, 0)
    };
    AlertRule rule;
    rule.id = "x";
    rule.host = "missing";
    rule.type = RuleType::InodeDivergence;
    rule.min_gap_pct = 25.0;
    check(!validateRules({rule}, valid, error),
          "reject unknown host",
          "validation unexpectedly succeeded");
}

} // namespace

int main() {
    testUtilization();
    testDailyGrowth();
    testMissingDateGrowth();
    testDaysToFull();
    testIrregularDaysToFull();
    testInodeDivergence();
    testSorting();
    testValidation();

    std::cout << passed << " passed, "
              << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
