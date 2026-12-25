#include "finance/finance_service.hpp"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace finance {
namespace {

std::string safe_name(const std::string& username) {
    std::string result;
    for (unsigned char ch : username) {
        result.push_back((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                 (ch >= '0' && ch <= '9') || ch == '-' || ch == '_'
                             ? static_cast<char>(ch)
                             : '_');
    }
    return result.empty() ? "user" : result;
}

std::string make_id() {
    static unsigned long counter = 0;
    return std::to_string(static_cast<unsigned long>(std::time(nullptr))) + "-" +
           std::to_string(++counter);
}

}

std::string transaction_type_name(TransactionType type) {
    return type == TransactionType::income ? "Income" : "Expense";
}

TransactionType parse_transaction_type(const std::string& type) {
    return type == "Income" ? TransactionType::income : TransactionType::expense;
}

FinanceService::FinanceService(std::string username, std::filesystem::path directory) {
    const std::string safe = safe_name(username);
    transactions_path_ = std::move(directory) / ("finance_db_" + safe + ".txt");
    budgets_path_ = transactions_path_.parent_path() / ("budget_db_" + safe + ".txt");
    load();
}

void FinanceService::load() {
    std::ifstream tx_file(transactions_path_);
    std::string line;
    while (std::getline(tx_file, line)) {
        std::istringstream row(line);
        Transaction tx;
        std::string type;
        std::string amount;
        if (std::getline(row, tx.id, '|') && std::getline(row, type, '|') &&
            std::getline(row, amount, '|') && std::getline(row, tx.category, '|') &&
            std::getline(row, tx.note, '|') && std::getline(row, tx.date, '|')) {
            try {
                tx.type = parse_transaction_type(type);
                tx.amount = std::stod(amount);
                transactions_.push_back(std::move(tx));
            } catch (const std::exception&) {
            }
        }
    }

    std::ifstream budget_file(budgets_path_);
    while (std::getline(budget_file, line)) {
        const auto separator = line.find('|');
        if (separator == std::string::npos) {
            continue;
        }
        try {
            budgets_.push_back({line.substr(0, separator),
                                std::stod(line.substr(separator + 1)), 0.0});
        } catch (const std::exception&) {
        }
    }
}

void FinanceService::add_transaction(Transaction transaction) {
    if (transaction.id.empty()) {
        transaction.id = make_id();
    }
    transactions_.push_back(std::move(transaction));
    save_transactions();
}

bool FinanceService::edit_transaction(const std::string& id, const Transaction& transaction) {
    const auto found = std::find_if(transactions_.begin(), transactions_.end(),
                                    [&](const Transaction& current) { return current.id == id; });
    if (found == transactions_.end()) {
        return false;
    }
    const std::string retained_id = found->id;
    *found = transaction;
    found->id = retained_id;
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

const std::vector<Transaction>& FinanceService::transactions() const {
    return transactions_;
}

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
        if (tx.type == TransactionType::income) {
            result.income += tx.amount;
        } else {
            result.expense += tx.amount;
        }
    }
    result.savings = result.income - result.expense;
    return result;
}

void FinanceService::set_budget(const std::string& category, double limit) {
    const auto found = std::find_if(budgets_.begin(), budgets_.end(),
                                    [&](const Budget& item) { return item.category == category; });
    if (found == budgets_.end()) {
        budgets_.push_back({category, limit, 0.0});
    } else {
        found->limit = limit;
    }
    save_budgets();
}

std::vector<Budget> FinanceService::budget_status() const {
    std::map<std::string, double> spent;
    for (const auto& tx : transactions_) {
        if (tx.type == TransactionType::expense) {
            spent[tx.category] += tx.amount;
        }
    }
    std::vector<Budget> result = budgets_;
    for (auto& item : result) {
        item.spent = spent[item.category];
    }
    return result;
}

std::vector<std::string> FinanceService::available_years() const {
    std::map<std::string, bool, std::greater<>> years;
    for (const auto& tx : transactions_) {
        if (tx.date.size() >= 4) {
            years[tx.date.substr(0, 4)] = true;
        }
    }
    const auto now = std::time(nullptr);
    const auto* local = std::localtime(&now);
    if (local != nullptr) {
        years[std::to_string(local->tm_year + 1900)] = true;
    }
    std::vector<std::string> result;
    for (const auto& item : years) {
        result.push_back(item.first);
    }
    return result;
}

ReportStats FinanceService::report_for_period(const std::string& year, int month,
                                              std::vector<Transaction>& period) const {
    ReportStats result;
    period.clear();
    for (const auto& tx : transactions_) {
        if (tx.date.size() < 7 || tx.date.substr(0, 4) != year ||
            (month != 0 && tx.date.substr(5, 2) != (month < 10 ? "0" : "") +
                                                         std::to_string(month))) {
            continue;
        }
        period.push_back(tx);
        if (tx.type == TransactionType::income) {
            result.income += tx.amount;
        } else {
            result.expense += tx.amount;
        }
    }
    result.savings = result.income - result.expense;
    return result;
}

void FinanceService::export_csv(const std::filesystem::path& path) const {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open CSV file for writing.");
    }
    file << "ID,Date,Type,Category,Amount,Note\n";
    for (const auto& tx : transactions_) {
        file << tx.id << ',' << tx.date << ',' << transaction_type_name(tx.type) << ','
             << tx.category << ',' << tx.amount << ',' << tx.note << '\n';
    }
    if (!file) {
        throw std::runtime_error("Could not finish writing the CSV file.");
    }
}

void FinanceService::save_transactions() const {
    std::ofstream file(transactions_path_);
    for (const auto& tx : transactions_) {
        file << tx.id << '|' << transaction_type_name(tx.type) << '|' << tx.amount << '|'
             << tx.category << '|' << tx.note << '|' << tx.date << '\n';
    }
}

void FinanceService::save_budgets() const {
    std::ofstream file(budgets_path_);
    for (const auto& item : budgets_) {
        file << item.category << '|' << item.limit << '\n';
    }
}

}
