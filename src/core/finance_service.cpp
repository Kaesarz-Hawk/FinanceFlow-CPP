#include "finance/finance_service.hpp"

#include "finance/dates.hpp"
#include "finance/money.hpp"
#include "finance/validation.hpp"

#include <sqlite3.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <map>
#include <stdexcept>

namespace finance {
namespace {

class Statement {
   public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db, sql, -1, &statement_, nullptr) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
    }
    ~Statement() {
        sqlite3_finalize(statement_);
    }
    sqlite3_stmt* get() const {
        return statement_;
    }
    void text(int index, const std::string& value) {
        if (sqlite3_bind_text(statement_, index, value.c_str(), -1, SQLITE_TRANSIENT) !=
            SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
    }
    void integer(int index, std::int64_t value) {
        if (sqlite3_bind_int64(statement_, index, value) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
    }
    void run() {
        if (sqlite3_step(statement_) != SQLITE_DONE) {
            throw std::runtime_error(sqlite3_errmsg(db_));
        }
        sqlite3_reset(statement_);
        sqlite3_clear_bindings(statement_);
    }

   private:
    sqlite3* db_;
    sqlite3_stmt* statement_ = nullptr;
};

void check(sqlite3* db, int result) {
    if (result != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
}

std::string column_text(sqlite3_stmt* statement, int column) {
    const auto* value = sqlite3_column_text(statement, column);
    return value == nullptr ? std::string() : reinterpret_cast<const char*>(value);
}

std::string csv_cell(std::string value) {
    if (!value.empty() && (value.front() == '=' || value.front() == '+' || value.front() == '-' ||
                           value.front() == '@')) {
        value.insert(value.begin(), '\'');
    }
    if (value.find_first_of(",\"\r\n") == std::string::npos) {
        return value;
    }
    std::string escaped;
    for (char ch : value) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    return '"' + escaped + '"';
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
    return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
           std::to_string(++counter);
}

}  // namespace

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

FinanceService::FinanceService(std::string username, std::filesystem::path directory)
    : database_(std::move(directory)) {
    Statement user(database_.handle(), "SELECT id FROM users WHERE username=?1;");
    user.text(1, username);
    const int result = sqlite3_step(user.get());
    if (result == SQLITE_DONE) {
        throw std::runtime_error("Account was not found in the finance database.");
    }
    if (result != SQLITE_ROW) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    user_id_ = sqlite3_column_int64(user.get(), 0);
    load();
}

void FinanceService::load() {
    transactions_.clear();
    Statement tx(
        database_.handle(),
        "SELECT id,type,amount_minor,category,note,date FROM transactions WHERE user_id=?1 "
        "ORDER BY rowid;");
    tx.integer(1, user_id_);
    int result = SQLITE_ROW;
    while ((result = sqlite3_step(tx.get())) == SQLITE_ROW) {
        Transaction item;
        item.id = column_text(tx.get(), 0);
        item.type = parse_transaction_type(column_text(tx.get(), 1));
        item.amount_minor = sqlite3_column_int64(tx.get(), 2);
        item.category = column_text(tx.get(), 3);
        item.note = column_text(tx.get(), 4);
        item.date = column_text(tx.get(), 5);
        transactions_.push_back(std::move(item));
    }
    if (result != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    budgets_.clear();
    Statement budget(database_.handle(),
                     "SELECT category,limit_minor FROM budgets WHERE user_id=?1;");
    budget.integer(1, user_id_);
    result = SQLITE_ROW;
    while ((result = sqlite3_step(budget.get())) == SQLITE_ROW) {
        budgets_.push_back(
            {column_text(budget.get(), 0), sqlite3_column_int64(budget.get(), 1), 0});
    }
    if (result != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
}

void FinanceService::add_transaction(Transaction transaction) {
    validate_transaction(transaction);
    if (transaction.id.empty()) {
        transaction.id = make_id();
    }
    transactions_.push_back(std::move(transaction));
    try {
        save_transactions();
    } catch (...) {
        transactions_.pop_back();
        throw;
    }
}

bool FinanceService::edit_transaction(const std::string& id, const Transaction& value) {
    const auto found = std::find_if(transactions_.begin(), transactions_.end(),
                                    [&](const Transaction& current) { return current.id == id; });
    if (found == transactions_.end()) {
        return false;
    }
    Transaction replacement = value;
    validate_transaction(replacement);
    replacement.id = id;
    const Transaction previous = *found;
    *found = std::move(replacement);
    try {
        save_transactions();
    } catch (...) {
        *found = previous;
        throw;
    }
    return true;
}

bool FinanceService::delete_transaction(const std::string& id) {
    const auto previous = transactions_;
    const auto end = std::remove_if(transactions_.begin(), transactions_.end(),
                                    [&](const Transaction& tx) { return tx.id == id; });
    if (end == transactions_.end()) {
        return false;
    }
    transactions_.erase(end, transactions_.end());
    try {
        save_transactions();
    } catch (...) {
        transactions_ = previous;
        throw;
    }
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
    const auto previous = budgets_;
    if (found == budgets_.end()) {
        budgets_.push_back({clean, limit_minor, 0});
    } else {
        found->limit_minor = limit_minor;
    }
    try {
        save_budgets();
    } catch (...) {
        budgets_ = previous;
        throw;
    }
}

bool FinanceService::delete_budget(const std::string& category) {
    const std::string key = category_key(category);
    const auto previous = budgets_;
    const auto end = std::remove_if(budgets_.begin(), budgets_.end(), [&](const Budget& item) {
        return category_key(item.category) == key;
    });
    if (end == budgets_.end()) {
        return false;
    }
    budgets_.erase(end, budgets_.end());
    try {
        save_budgets();
    } catch (...) {
        budgets_ = previous;
        throw;
    }
    return true;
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
            (month != 0 &&
             tx.date.substr(5, 2) != (month < 10 ? "0" : "") + std::to_string(month))) {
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
    sqlite3* db = database_.handle();
    check(db, sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, nullptr));
    try {
        Statement remove(db, "DELETE FROM transactions WHERE user_id=?1;");
        remove.integer(1, user_id_);
        remove.run();
        Statement insert(
            db,
            "INSERT INTO transactions(id,user_id,type,amount_minor,category,note,date) "
            "VALUES(?1,?2,?3,?4,?5,?6,?7);");
        for (const auto& tx : transactions_) {
            insert.text(1, tx.id);
            insert.integer(2, user_id_);
            insert.text(3, transaction_type_name(tx.type));
            insert.integer(4, tx.amount_minor);
            insert.text(5, tx.category);
            insert.text(6, tx.note);
            insert.text(7, tx.date);
            insert.run();
        }
        check(db, sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr));
    } catch (...) {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}

void FinanceService::save_budgets() const {
    sqlite3* db = database_.handle();
    check(db, sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, nullptr));
    try {
        Statement remove(db, "DELETE FROM budgets WHERE user_id=?1;");
        remove.integer(1, user_id_);
        remove.run();
        Statement insert(db,
                         "INSERT INTO budgets(user_id,category_key,category,limit_minor) "
                         "VALUES(?1,?2,?3,?4);");
        for (const auto& item : budgets_) {
            insert.integer(1, user_id_);
            insert.text(2, category_key(item.category));
            insert.text(3, item.category);
            insert.integer(4, item.limit_minor);
            insert.run();
        }
        check(db, sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr));
    } catch (...) {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}

}  // namespace finance
