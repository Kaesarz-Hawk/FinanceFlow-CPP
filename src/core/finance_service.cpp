#include "finance/finance_service.hpp"

#include "finance/dates.hpp"
#include "finance/money.hpp"
#include "finance/paths.hpp"
#include "finance/validation.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace finance {
namespace {

std::string file_key(const std::string& username) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (const unsigned char ch : username) {
        result.push_back(digits[ch >> 4]);
        result.push_back(digits[ch & 0x0f]);
    }
    return result.empty() ? "00" : result;
}

std::string encode(const std::string& value) {
    std::string result;
    for (char ch : value) {
        switch (ch) {
        case '\\': result += "\\\\"; break;
        case '|': result += "\\p"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        default: result.push_back(ch); break;
        }
    }
    return result;
}

std::vector<std::string> split_escaped(const std::string& line) {
    std::vector<std::string> fields(1);
    bool escaped = false;
    for (char ch : line) {
        if (escaped) {
            switch (ch) {
            case '\\': fields.back().push_back('\\'); break;
            case 'p': fields.back().push_back('|'); break;
            case 'n': fields.back().push_back('\n'); break;
            case 'r': fields.back().push_back('\r'); break;
            default: fields.back().push_back(ch); break;
            }
            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else if (ch == '|') {
            fields.emplace_back();
        } else {
            fields.back().push_back(ch);
        }
    }
    if (escaped) {
        fields.back().push_back('\\');
    }
    return fields;
}

void atomic_write(const std::filesystem::path& path,
                  const std::function<void(std::ostream&)>& write) {
    static std::atomic<unsigned long> sequence{0};
    const auto temporary = path.string() + ".tmp." + std::to_string(++sequence);
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not open temporary data file for writing.");
        }
        write(output);
        output.flush();
        if (!output) {
            throw std::runtime_error("Could not write finance data.");
        }
    }
#ifdef _WIN32
    if (!MoveFileExW(std::filesystem::path(temporary).c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::filesystem::remove(temporary);
        throw std::runtime_error("Could not atomically replace finance data.");
    }
#else
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary);
        throw std::runtime_error("Could not atomically replace finance data: " + error.message());
    }
#endif
}

std::string csv_cell(std::string value) {
    if (!value.empty() && (value.front() == '=' || value.front() == '+' ||
                           value.front() == '-' || value.front() == '@')) {
        value.insert(value.begin(), '\'');
    }
    if (value.find_first_of(",\"\r\n") != std::string::npos) {
        std::string escaped;
        for (char ch : value) {
            if (ch == '"') {
                escaped.push_back('"');
            }
            escaped.push_back(ch);
        }
        return '"' + escaped + '"';
    }
    return value;
}

void validate_transaction(Transaction& transaction) {
    transaction.category = trim(transaction.category);
    transaction.note = trim(transaction.note);
    if (transaction.amount_minor <= 0) {
        throw std::invalid_argument("Amount must be greater than zero.");
    }
    if (transaction.category.empty()) {
        throw std::invalid_argument("Category is required.");
    }
    if (!is_valid_date(transaction.date)) {
        throw std::invalid_argument("Date must be a real date in YYYY-MM-DD format.");
    }
}

std::string make_id() {
    static std::atomic<unsigned long> counter{0};
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::to_string(ticks) + "-" + std::to_string(++counter);
}

}

std::string transaction_type_name(TransactionType type) {
    return type == TransactionType::income ? "Income" : "Expense";
}

TransactionType parse_transaction_type(const std::string& type) {
    if (type == "Income") {
        return TransactionType::income;
    }
    if (type == "Expense") {
        return TransactionType::expense;
    }
    throw std::invalid_argument("Unknown transaction type.");
}

FinanceService::FinanceService(std::string username, std::filesystem::path directory) {
    if (directory.empty()) {
        directory = user_data_directory();
    }
    std::filesystem::create_directories(directory);
    const std::string key = file_key(username);
    transactions_path_ = directory / ("finance_db_" + key + ".txt");
    budgets_path_ = directory / ("budget_db_" + key + ".txt");
    load();
}

void FinanceService::load() {
    std::ifstream tx_file(transactions_path_);
    std::string line;
    while (std::getline(tx_file, line)) {
        const auto fields = split_escaped(line);
        if (fields.size() != 6) {
            std::cerr << "Skipping malformed transaction record during load.\n";
            continue;
        }
        try {
            Transaction tx;
            tx.id = fields[0];
            tx.type = parse_transaction_type(fields[1]);
            tx.amount_minor = parse_money(fields[2]);
            tx.category = fields[3];
            tx.note = fields[4];
            tx.date = fields[5];
            if (tx.amount_minor > 0 && is_valid_date(tx.date) && !trim(tx.category).empty()) {
                transactions_.push_back(std::move(tx));
            }
        } catch (const std::exception&) {
            std::cerr << "Skipping malformed transaction record during load.\n";
        }
    }
    std::ifstream budget_file(budgets_path_);
    while (std::getline(budget_file, line)) {
        const auto fields = split_escaped(line);
        if (fields.size() != 2) {
            std::cerr << "Skipping malformed budget record during load.\n";
            continue;
        }
        try {
            const auto amount = parse_money(fields[1]);
            if (amount > 0 && !trim(fields[0]).empty()) {
                budgets_.push_back({trim(fields[0]), amount, 0});
            }
        } catch (const std::exception&) {
            std::cerr << "Skipping malformed budget record during load.\n";
        }
    }
}

void FinanceService::add_transaction(Transaction transaction) {
    validate_transaction(transaction);
    if (transaction.id.empty()) {
        transaction.id = make_id();
    }
    transactions_.push_back(std::move(transaction));
    save_transactions();
}

bool FinanceService::edit_transaction(const std::string& id, const Transaction& value) {
    Transaction transaction = value;
    validate_transaction(transaction);
    const auto found = std::find_if(transactions_.begin(), transactions_.end(),
                                    [&](const Transaction& current) { return current.id == id; });
    if (found == transactions_.end()) {
        return false;
    }
    transaction.id = id;
    *found = std::move(transaction);
    save_transactions();
    return true;
}

bool FinanceService::delete_transaction(const std::string& id) {
    const auto end = std::remove_if(transactions_.begin(), transactions_.end(),
                                    [&](const Transaction& tx) { return tx.id == id; });
    if (end == transactions_.end()) {
        return false;
    }
    transactions_.erase(end, transactions_.end());
    save_transactions();
    return true;
}

const std::vector<Transaction>& FinanceService::transactions() const { return transactions_; }

std::vector<Transaction> FinanceService::filtered_transactions(const std::string& type) const {
    if (type == "All") {
        return transactions_;
    }
    std::vector<Transaction> result;
    std::copy_if(transactions_.begin(), transactions_.end(), std::back_inserter(result),
                 [&](const Transaction& tx) { return transaction_type_name(tx.type) == type; });
    return result;
}

ReportStats FinanceService::balance_info() const {
    ReportStats result;
    for (const auto& tx : transactions_) {
        (tx.type == TransactionType::income ? result.income_minor : result.expense_minor) +=
            tx.amount_minor;
    }
    result.savings_minor = result.income_minor - result.expense_minor;
    return result;
}

void FinanceService::set_budget(const std::string& category, std::int64_t limit_minor) {
    const std::string clean = trim(category);
    if (clean.empty() || limit_minor <= 0) {
        throw std::invalid_argument("Enter a category and a positive budget limit.");
    }
    const auto found = std::find_if(budgets_.begin(), budgets_.end(), [&](const Budget& item) {
        return category_key(item.category) == category_key(clean);
    });
    if (found == budgets_.end()) {
        budgets_.push_back({clean, limit_minor, 0});
    } else {
        found->limit_minor = limit_minor;
    }
    save_budgets();
}

std::vector<Budget> FinanceService::budget_status(const std::string& requested_month) const {
    const std::string month = requested_month.empty() ? current_month() : requested_month;
    std::map<std::string, std::int64_t> spent;
    for (const auto& tx : transactions_) {
        if (tx.type == TransactionType::expense && tx.date.substr(0, 7) == month) {
            spent[category_key(tx.category)] += tx.amount_minor;
        }
    }
    auto result = budgets_;
    for (auto& item : result) {
        item.spent_minor = spent[category_key(item.category)];
    }
    return result;
}

std::vector<std::string> FinanceService::available_years() const {
    std::map<std::string, bool, std::greater<>> years;
    for (const auto& tx : transactions_) {
        years[tx.date.substr(0, 4)] = true;
    }
    years[current_date().substr(0, 4)] = true;
    std::vector<std::string> result;
    for (const auto& year : years) {
        result.push_back(year.first);
    }
    return result;
}

ReportStats FinanceService::report_for_period(const std::string& year, int month,
                                              std::vector<Transaction>& period) const {
    ReportStats result;
    period.clear();
    for (const auto& tx : transactions_) {
        if (tx.date.substr(0, 4) != year ||
            (month != 0 && tx.date.substr(5, 2) !=
                               (month < 10 ? "0" : "") + std::to_string(month))) {
            continue;
        }
        period.push_back(tx);
        (tx.type == TransactionType::income ? result.income_minor : result.expense_minor) +=
            tx.amount_minor;
    }
    result.savings_minor = result.income_minor - result.expense_minor;
    return result;
}

void FinanceService::export_csv(const std::filesystem::path& path) const {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        throw std::runtime_error("Could not open CSV file for writing.");
    }
    file << "ID,Date,Type,Category,Amount,Note\r\n";
    for (const auto& tx : transactions_) {
        file << csv_cell(tx.id) << ',' << csv_cell(tx.date) << ','
             << csv_cell(transaction_type_name(tx.type)) << ',' << csv_cell(tx.category) << ','
             << csv_cell(format_money(tx.amount_minor)) << ',' << csv_cell(tx.note) << "\r\n";
    }
    if (!file) {
        throw std::runtime_error("Could not finish writing the CSV file.");
    }
}

void FinanceService::save_transactions() const {
    atomic_write(transactions_path_, [&](std::ostream& file) {
        for (const auto& tx : transactions_) {
            file << encode(tx.id) << '|' << transaction_type_name(tx.type) << '|'
                 << format_money(tx.amount_minor) << '|' << encode(tx.category) << '|'
                 << encode(tx.note) << '|' << tx.date << '\n';
        }
    });
}

void FinanceService::save_budgets() const {
    atomic_write(budgets_path_, [&](std::ostream& file) {
        for (const auto& item : budgets_) {
            file << encode(item.category) << '|' << format_money(item.limit_minor) << '\n';
        }
    });
}

}
