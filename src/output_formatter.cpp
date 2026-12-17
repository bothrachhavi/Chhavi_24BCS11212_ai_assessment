#include "output_formatter.h"

#include <iomanip>

void formatAlerts(std::ostream& output,
                  const std::vector<Alert>& alerts) {
    for (const Alert& alert : alerts) {
        output << alert.date_text
               << "  "
               << alert.rule_id
               << "  "
               << alert.host
               << "  "
               << alert.description
               << '\n';
    }
}
