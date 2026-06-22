#pragma once

#include <algorithm>
#include <concepts>
#include <functional>
#include <iomanip>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

struct Expense {
    std::string date;      // "2026-06-04"
    std::string category;  // "food", "transport", "books"
    std::string detail;
    double amount{};
};

using ExpenseList = std::vector<Expense>;

template<class T>
concept ExpenseExporter =
    requires(T exporter, const ExpenseList& expenses) {
        { exporter.export_expenses(expenses) } -> std::same_as<std::string>;
    };

using ExportFunction = std::function<std::string(const ExpenseList&)>;

template<class R, class Cmp>
concept SortStrategy =
    std::ranges::random_access_range<R> &&
    std::sortable<std::ranges::iterator_t<R>, Cmp>;

void sort_with(auto& values, auto cmp)
    requires SortStrategy<decltype(values), decltype(cmp)>
{
    std::ranges::sort(values, cmp);
}

template<ExpenseExporter E, class... Args>
ExportFunction make_exporter(Args&&... args) {
    E exporter{std::forward<Args>(args)...};
    return [exporter = std::move(exporter)](const ExpenseList& expenses) {
        return exporter.export_expenses(expenses);
    };
}

namespace expenses_detail {

inline std::string format_amount(double amount) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << amount;
    return out.str();
}

inline std::string csv_escape(const std::string& value) {
    const bool needs_quotes = value.find_first_of(",\n\r\"") != std::string::npos;
    if (!needs_quotes) {
        return value;
    }

    std::string escaped;
    escaped.reserve(value.size() + 2);
    escaped.push_back('"');
    for (char ch : value) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped.push_back(ch);
        }
    }
    escaped.push_back('"');
    return escaped;
}

inline std::string json_escape(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());

    for (char ch : value) {
        switch (ch) {
            case '"': escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default: escaped.push_back(ch); break;
        }
    }

    return escaped;
}

inline double total_amount(const ExpenseList& expenses) {
    return std::accumulate(
        expenses.begin(),
        expenses.end(),
        0.0,
        [](double total, const Expense& expense) {
            return total + expense.amount;
        }
    );
}

}  // namespace expenses_detail

struct CsvExporter {
    std::string export_expenses(const ExpenseList& expenses) const {
        std::ostringstream out;
        out << "date,category,detail,amount\n";

        for (const auto& expense : expenses) {
            out << expenses_detail::csv_escape(expense.date) << ','
                << expenses_detail::csv_escape(expense.category) << ','
                << expenses_detail::csv_escape(expense.detail) << ','
                << expenses_detail::format_amount(expense.amount) << '\n';
        }

        return out.str();
    }
};

struct JsonExporter {
    std::string export_expenses(const ExpenseList& expenses) const {
        std::ostringstream out;
        out << "[\n";

        for (std::size_t index = 0; index < expenses.size(); ++index) {
            const auto& expense = expenses[index];
            out << "  {"
                << "\"date\":\"" << expenses_detail::json_escape(expense.date) << "\","
                << "\"category\":\"" << expenses_detail::json_escape(expense.category) << "\","
                << "\"detail\":\"" << expenses_detail::json_escape(expense.detail) << "\","
                << "\"amount\":" << expenses_detail::format_amount(expense.amount)
                << "}";

            if (index + 1 < expenses.size()) {
                out << ',';
            }
            out << '\n';
        }

        out << "]";
        return out.str();
    }
};

struct TextExporter {
    std::string export_expenses(const ExpenseList& expenses) const {
        std::ostringstream out;
        out << "expenses\n";

        for (const auto& expense : expenses) {
            out << expense.date << " | "
                << expense.category << " | "
                << expense.detail << " | "
                << expenses_detail::format_amount(expense.amount) << '\n';
        }

        return out.str();
    }
};

template<ExpenseExporter Inner>
struct AuditedExporter {
    Inner inner;

    std::string export_expenses(const ExpenseList& expenses) const {
        std::ostringstream out;
        out << inner.export_expenses(expenses);
        out << "\naudit: exported " << expenses.size() << " expenses";
        return out.str();
    }
};

template<ExpenseExporter Inner>
AuditedExporter(Inner) -> AuditedExporter<Inner>;

template<ExpenseExporter Inner>
struct SummaryExporter {
    Inner inner;

    std::string export_expenses(const ExpenseList& expenses) const {
        std::ostringstream out;
        out << inner.export_expenses(expenses);
        out << "\nsummary: count=" << expenses.size()
            << ", total=" << expenses_detail::format_amount(expenses_detail::total_amount(expenses));
        return out.str();
    }
};

template<ExpenseExporter Inner>
SummaryExporter(Inner) -> SummaryExporter<Inner>;

struct SortByDateAscending {
    bool operator()(const Expense& left, const Expense& right) const {
        return left.date < right.date;
    }
};

struct SortByCategoryThenDate {
    bool operator()(const Expense& left, const Expense& right) const {
        return std::tie(left.category, left.date) < std::tie(right.category, right.date);
    }
};

struct SortByAmountDescending {
    bool operator()(const Expense& left, const Expense& right) const {
        return left.amount > right.amount;
    }
};

static_assert(ExpenseExporter<CsvExporter>);
static_assert(ExpenseExporter<JsonExporter>);
static_assert(ExpenseExporter<TextExporter>);
static_assert(ExpenseExporter<AuditedExporter<CsvExporter>>);
static_assert(ExpenseExporter<SummaryExporter<TextExporter>>);
