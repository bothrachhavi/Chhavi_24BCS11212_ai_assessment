#include "alert_evaluator.h"
#include "csv_parser.h"
#include "json_parser.h"
#include "output_formatter.h"
#include "validators.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

void printUsage(std::ostream& output) {
    output << "Usage:\n"
           << "  alerts disk_usage.csv rules.json\n"
           << "  alerts --help\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 &&
        std::string(argv[1]) == "--help") {
        printUsage(std::cout);
        return 0;
    }

    if (argc != 3) {
        printUsage(std::cerr);
        return 1;
    }

    std::vector<Snapshot> snapshots;
    std::string error;
    if (!parseCsvFile(argv[1], snapshots, error)) {
        std::cerr << "Error: " << error << '\n';
        return 1;
    }
    if (!validateSnapshots(snapshots, error)) {
        std::cerr << "Error: " << error << '\n';
        return 1;
    }

    std::vector<AlertRule> rules;
    if (!parseJsonFile(argv[2], rules, error)) {
        std::cerr << "Error: " << error << '\n';
        return 1;
    }
    if (!validateRules(rules, snapshots, error)) {
        std::cerr << "Error: " << error << '\n';
        return 1;
    }

    std::vector<Alert> alerts =
        evaluateRules(snapshots, rules);
    formatAlerts(std::cout, alerts);
    return 0;
}
