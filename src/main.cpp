#include "expenses.h"

#include <iostream>

int main() {
    ExpenseList expenses{
        {"2026-06-01", "food", "lunch", 18.50},
        {"2026-06-02", "transport", "bus", 3.20},
        {"2026-06-03", "books", "cpp", 45.00}
    };

    sort_with(expenses, SortByAmountDescending{});

    auto exporter =
        AuditedExporter{
            SummaryExporter{
                CsvExporter{}
            }
        };

    std::cout << exporter.export_expenses(expenses) << '\n';
    return 0;
}
