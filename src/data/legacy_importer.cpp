#include "finance/legacy_importer.hpp"

#include "finance/database.hpp"
#include "finance/dates.hpp"
#include "finance/money.hpp"
#include "finance/user_repository.hpp"
#include "finance/validation.hpp"

#include <sqlite3.h>

#include <fstream>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <stdexcept>
#include <vector>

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

std::string legacy_key(const std::string& username) {
    std::string value;
    for (unsigned char ch : username) {
        value.push_back((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                (ch >= '0' && ch <= '9') || ch == '-' || ch == '_'
                            ? static_cast<char>(ch)
                            : '_');
    }
    return value.empty() ? "user" : value;
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> fields;
    std::istringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '|')) {
        fields.push_back(field);
    }
    return fields;
}

std::int64_t parse_legacy_amount(const std::string& input, bool& scientific) {
    std::string text = trim(input);
    const auto exp_pos = text.find_first_of("eE");
    int exponent = 0;
    if (exp_pos != std::string::npos) {
        scientific = true;
        std::size_t used = 0;
        exponent = std::stoi(text.substr(exp_pos + 1), &used);
        if (used != text.size() - exp_pos - 1) {
            throw std::invalid_argument("Bad exponent.");
        }
        text.resize(exp_pos);
    }
    bool negative = !text.empty() && text.front() == '-';
    if (!text.empty() && (text.front() == '+' || text.front() == '-')) {
        text.erase(text.begin());
    }
    const auto dot = text.find('.');
    const std::size_t integer_digits = dot == std::string::npos ? text.size() : dot;
    std::string digits;
    for (char ch : text) {
        if (ch != '.') {
            if (ch < '0' || ch > '9') {
                throw std::invalid_argument("Bad amount.");
            }
            digits.push_back(ch);
        }
    }
    if (digits.empty()) {
        throw std::invalid_argument("Bad amount.");
    }
    const long long decimal_pos = static_cast<long long>(integer_digits) + exponent;
    if (decimal_pos > 19 || decimal_pos < -18) {
        throw std::out_of_range("Amount too large.");
    }
    std::string whole =
        decimal_pos <= 0 ? "0" : digits.substr(0, static_cast<std::size_t>(decimal_pos));
    if (decimal_pos > static_cast<long long>(digits.size())) {
        whole.append(static_cast<std::size_t>(decimal_pos) - digits.size(), '0');
    }
    if (whole.empty()) {
        whole = "0";
    }
    std::string fraction;
    if (decimal_pos < 0) {
        fraction.assign(static_cast<std::size_t>(-decimal_pos), '0');
        fraction += digits;
    } else if (decimal_pos < static_cast<long long>(digits.size())) {
        fraction = digits.substr(static_cast<std::size_t>(decimal_pos));
    }
    fraction.resize(std::max<std::size_t>(fraction.size(), 3), '0');
    int cents = (fraction[0] - '0') * 10 + (fraction[1] - '0') + (fraction[2] >= '5' ? 1 : 0);
    if (cents == 100) {
        for (auto digit = whole.rbegin(); digit != whole.rend(); ++digit) {
            if (*digit == '9') {
                *digit = '0';
            } else {
                ++*digit;
                break;
            }
        }
        if (whole.front() == '0' &&
            std::all_of(whole.begin(), whole.end(), [](char ch) { return ch == '0'; })) {
            whole.insert(whole.begin(), '1');
        }
        cents = 0;
    }
    std::string normalized = whole + "." + (cents < 10 ? "0" : "") + std::to_string(cents);
    const std::int64_t value = parse_money(normalized);
    return negative ? -value : value;
}

}  // namespace

LegacyImporter::LegacyImporter(std::filesystem::path database_directory)
    : database_directory_(std::move(database_directory)) {}

ImportReport LegacyImporter::import_account(const std::filesystem::path& directory,
                                            const std::string& username, bool confirm_shared_file) {
    ImportReport report;
    const auto users_path = directory / "users.txt";
    std::ifstream users(users_path);
    std::string line;
    std::string password;
    std::vector<std::string> same_file;
    while (std::getline(users, line)) {
        auto fields = split(line);
        if (fields.size() < 2) {
            ++report.malformed_lines;
            continue;
        }
        if (legacy_key(fields[0]) == legacy_key(username)) {
            same_file.push_back(fields[0]);
        }
        if (fields[0] == username) {
            password = fields[1];
        }
    }
    if (password.empty()) {
        report.warnings.emplace_back("Legacy account was not found or had an empty password.");
        return report;
    }
    report.shared_file = same_file.size() > 1;
    if (report.shared_file && !confirm_shared_file) {
        report.warnings.emplace_back(
            "Multiple usernames map to the same legacy files; choose the account that receives "
            "these records.");
        return report;
    }

    Database database(database_directory_);
    Statement imported(database.handle(), "SELECT 1 FROM legacy_imports WHERE username=?1;");
    imported.text(1, username);
    if (sqlite3_step(imported.get()) == SQLITE_ROW) {
        report.warnings.emplace_back("Legacy account was already imported.");
        return report;
    }
    UserRepository repository(database_directory_);
    repository.import_legacy_user(username, password);
    Statement user(database.handle(), "SELECT id FROM users WHERE username=?1;");
    user.text(1, username);
    if (sqlite3_step(user.get()) != SQLITE_ROW) {
        throw std::runtime_error("Could not locate imported account.");
    }
    const std::int64_t user_id = sqlite3_column_int64(user.get(), 0);
    database.execute("BEGIN IMMEDIATE;");
    try {
        const auto tx_path = directory / ("finance_db_" + legacy_key(username) + ".txt");
        std::ifstream transactions(tx_path);
        Statement add_tx(
            database.handle(),
            "INSERT OR IGNORE INTO transactions(id,user_id,type,amount_minor,category,note,date) "
            "VALUES(?1,?2,?3,?4,?5,?6,?7);");
        while (std::getline(transactions, line)) {
            auto fields = split(line);
            if (fields.size() != 6 || (fields[1] != "Income" && fields[1] != "Expense") ||
                !is_valid_date(fields[5]) || trim(fields[3]).empty()) {
                ++report.malformed_lines;
                continue;
            }
            try {
                bool scientific = false;
                const auto amount = parse_legacy_amount(fields[2], scientific);
                report.scientific_amounts_seen = report.scientific_amounts_seen || scientific;
                if (amount <= 0) {
                    ++report.malformed_lines;
                    continue;
                }
                add_tx.text(1, fields[0]);
                add_tx.integer(2, user_id);
                add_tx.text(3, fields[1]);
                add_tx.integer(4, amount);
                add_tx.text(5, trim(fields[3]));
                add_tx.text(6, fields[4]);
                add_tx.text(7, fields[5]);
                add_tx.run();
                ++report.transactions_imported;
            } catch (const std::exception&) {
                ++report.malformed_lines;
            }
        }
        const auto budget_path = directory / ("budget_db_" + legacy_key(username) + ".txt");
        std::ifstream budgets(budget_path);
        Statement add_budget(
            database.handle(),
            "INSERT OR IGNORE INTO budgets(user_id,category_key,category,limit_minor) "
            "VALUES(?1,?2,?3,?4);");
        while (std::getline(budgets, line)) {
            auto fields = split(line);
            if (fields.size() != 2 || trim(fields[0]).empty()) {
                ++report.malformed_lines;
                continue;
            }
            try {
                bool scientific = false;
                const auto amount = parse_legacy_amount(fields[1], scientific);
                report.scientific_amounts_seen = report.scientific_amounts_seen || scientific;
                if (amount <= 0) {
                    ++report.malformed_lines;
                    continue;
                }
                add_budget.integer(1, user_id);
                add_budget.text(2, category_key(fields[0]));
                add_budget.text(3, trim(fields[0]));
                add_budget.integer(4, amount);
                add_budget.run();
                ++report.budgets_imported;
            } catch (const std::exception&) {
                ++report.malformed_lines;
            }
        }
        Statement mark(database.handle(), "INSERT INTO legacy_imports(username) VALUES(?1);");
        mark.text(1, username);
        mark.run();
        database.execute("COMMIT;");
        report.imported = true;
    } catch (...) {
        sqlite3_exec(database.handle(), "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
    if (report.scientific_amounts_seen) {
        report.warnings.emplace_back(
            "Scientific-notation amounts were imported, but legacy text precision may already be "
            "lost.");
    }
    if (report.malformed_lines != 0) {
        report.warnings.emplace_back("Malformed legacy lines were skipped.");
    }
    return report;
}

}  // namespace finance
