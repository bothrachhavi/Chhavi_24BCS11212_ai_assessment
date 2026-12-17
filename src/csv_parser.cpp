#include "csv_parser.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace {

bool parseIsoDateImpl(const std::string& text, CalendarDate& date) {
    if (text.size() != 10 ||
        text[4] != '-' ||
        text[7] != '-') {
        return false;
    }

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }

    int year = 0;
    int month = 0;
    int day = 0;

    try {
        year = std::stoi(text.substr(0, 4));
        month = std::stoi(text.substr(5, 2));
        day = std::stoi(text.substr(8, 2));
    } catch (...) {
        return false;
    }

    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    bool leap = (year % 4 == 0) && (year % 100 != 0 || year % 400 == 0);
    const int days_in_month[] = {
        31, leap ? 29 : 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (day > days_in_month[month - 1]) {
        return false;
    }

    int adjusted_year = year - (month <= 2 ? 1 : 0);
    int era = (adjusted_year >= 0 ? adjusted_year : adjusted_year - 399) / 400;
    unsigned year_of_era = static_cast<unsigned>(adjusted_year - era * 400);
    unsigned adjusted_month = static_cast<unsigned>(month + (month > 2 ? -3 : 9));
    unsigned year_day = year_of_era * 365U +
                        year_of_era / 4U -
                        year_of_era / 100U +
                        (153U * adjusted_month + 2U) / 5U +
                        static_cast<unsigned>(day - 1);
    long long serial = static_cast<long long>(era) * 146097LL +
                       static_cast<long long>(year_day) - 719468LL;
    date = CalendarDate{CalendarDay{serial}};
    return true;
}

std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];

        if (ch == '"') {
            if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                in_quotes = !in_quotes;
            }
        } else if (ch == ',' && !in_quotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field.push_back(ch);
        }
    }

    fields.push_back(field);
    return fields;
}

bool parseDouble(const std::string& text, double& value) {
    if (text.empty()) {
        return false;
    }

    std::size_t consumed = 0;
    try {
        value = std::stod(text, &consumed);
    } catch (...) {
        return false;
    }

    if (consumed != text.size()) {
        return false;
    }
    return true;
}

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }

    std::size_t end = text.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

} // namespace

bool parseIsoDate(const std::string& text,
                  CalendarDate& date,
                  std::string& error) {
    if (!parseIsoDateImpl(text, date)) {
        error = "invalid ISO date '" + text + "'; expected YYYY-MM-DD";
        return false;
    }
    return true;
}

bool parseCsvFile(const std::string& path,
                  std::vector<Snapshot>& snapshots,
                  std::string& error) {
    std::ifstream input(path);
    if (!input.is_open()) {
        error = "unable to open CSV file '" + path + "'";
        return false;
    }

    std::string header_line;
    if (!std::getline(input, header_line)) {
        error = "CSV file is empty";
        return false;
    }

    if (!header_line.empty() && header_line.back() == '\r') {
        header_line.pop_back();
    }

    std::vector<std::string> headers = parseCsvRow(header_line);
    std::unordered_map<std::string, std::size_t> columns;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        std::string name = trim(headers[i]);
        if (!name.empty()) {
            if (columns.find(name) != columns.end()) {
                error = "duplicate CSV header '" + name + "'";
                return false;
            }
            columns[name] = i;
        }
    }

    const char* required_headers[] = {
        "date", "host", "used_gb", "total_gb", "inode_pct"
    };
    for (const char* required : required_headers) {
        if (columns.find(required) == columns.end()) {
            error = "missing required CSV header '" +
                    std::string(required) + "'";
            return false;
        }
    }

    std::size_t line_number = 1;
    std::string line;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (trim(line).empty()) {
            continue;
        }

        std::vector<std::string> fields = parseCsvRow(line);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i] = trim(fields[i]);
        }

        auto field_at = [&](const char* name) -> const std::string* {
            auto it = columns.find(name);
            if (it == columns.end() || it->second >= fields.size()) {
                return nullptr;
            }
            return &fields[it->second];
        };

        const std::string* date_text = field_at("date");
        const std::string* host = field_at("host");
        const std::string* used_text = field_at("used_gb");
        const std::string* total_text = field_at("total_gb");
        const std::string* inode_text = field_at("inode_pct");

        if (!date_text || !host || !used_text ||
            !total_text || !inode_text ||
            date_text->empty() || host->empty() ||
            used_text->empty() || total_text->empty() ||
            inode_text->empty()) {
            error = "malformed CSV row at line " +
                    std::to_string(line_number);
            return false;
        }

        CalendarDate date;
        std::string date_error;
        if (!parseIsoDate(*date_text, date, date_error)) {
            error = "CSV line " + std::to_string(line_number) +
                    ": " + date_error;
            return false;
        }

        double used_gb = 0.0;
        double total_gb = 0.0;
        double inode_pct = 0.0;
        if (!parseDouble(*used_text, used_gb) ||
            !parseDouble(*total_text, total_gb) ||
            !parseDouble(*inode_text, inode_pct)) {
            error = "invalid numeric value in CSV row at line " +
                    std::to_string(line_number);
            return false;
        }

        snapshots.push_back(Snapshot{
            *date_text,
            date,
            *host,
            used_gb,
            total_gb,
            inode_pct
        });
    }

    if (snapshots.empty()) {
        error = "CSV file contains no snapshot rows";
        return false;
    }

    return true;
}
