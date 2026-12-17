#ifndef SERVER_DISK_CAPACITY_MONITOR_VALIDATORS_H
#define SERVER_DISK_CAPACITY_MONITOR_VALIDATORS_H

#include "models.h"

#include <string>
#include <vector>

bool validateSnapshots(const std::vector<Snapshot>& snapshots,
                       std::string& error);

bool validateRules(const std::vector<AlertRule>& rules,
                   const std::vector<Snapshot>& snapshots,
                   std::string& error);

#endif
