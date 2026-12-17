#ifndef SERVER_DISK_CAPACITY_MONITOR_ALERT_EVALUATOR_H
#define SERVER_DISK_CAPACITY_MONITOR_ALERT_EVALUATOR_H

#include "models.h"

#include <string>
#include <vector>

std::vector<Alert> evaluateRules(
    const std::vector<Snapshot>& snapshots,
    const std::vector<AlertRule>& rules);

#endif
