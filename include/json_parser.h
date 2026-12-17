#ifndef SERVER_DISK_CAPACITY_MONITOR_JSON_PARSER_H
#define SERVER_DISK_CAPACITY_MONITOR_JSON_PARSER_H

#include "models.h"

#include <string>
#include <vector>

bool parseJsonFile(const std::string& path,
                   std::vector<AlertRule>& rules,
                   std::string& error);

#endif
