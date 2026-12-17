#ifndef SERVER_DISK_CAPACITY_MONITOR_OUTPUT_FORMATTER_H
#define SERVER_DISK_CAPACITY_MONITOR_OUTPUT_FORMATTER_H

#include "models.h"

#include <ostream>
#include <vector>

void formatAlerts(std::ostream& output,
                  const std::vector<Alert>& alerts);

#endif
