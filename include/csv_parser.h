#ifndef SERVER_DISK_CAPACITY_MONITOR_CSV_PARSER_H
#define SERVER_DISK_CAPACITY_MONITOR_CSV_PARSER_H

#include "models.h"

#include <string>
#include <vector>

bool parseIsoDate(const std::string& text,
                  CalendarDate& date,
                  std::string& error);

bool parseCsvFile(const std::string& path,
                  std::vector<Snapshot>& snapshots,
                  std::string& error);

#endif
