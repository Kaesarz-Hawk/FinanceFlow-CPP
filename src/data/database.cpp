#include "finance/database.hpp"

#include "finance/paths.hpp"

#include <stdexcept>

namespace finance {

Database::Database(std::filesystem::path path) {
    if (path.empty()) {
        path_ = user_data_directory() / "financeflow.sqlite3";
    } else if (path.has_extension()) {
        path_ = std::move(path);
    } else {
        std::filesystem::create_directories(path);
        path_ = path / "financeflow.sqlite3";
    }
    if (path_.has_parent_path()) {
        std::filesystem::create_directories(path_.parent_path());
    }
    if (sqlite3_open(path_.string().c_str(), &handle_) != SQLITE_OK) {
        const std::string error =
            handle_ == nullptr ? "unknown SQLite error" : sqlite3_errmsg(handle_);
        if (handle_ != nullptr) {
            sqlite3_close(handle_);
            handle_ = nullptr;
        }
        throw std::runtime_error("Could not open finance database: " + error);
    }
    try {
        execute("PRAGMA foreign_keys = ON;");
        execute("CREATE TABLE IF NOT EXISTS schema_info(version INTEGER NOT NULL);");
        execute(
            "INSERT INTO schema_info(version) SELECT 1 WHERE NOT EXISTS "
            "(SELECT 1 FROM schema_info);");
        execute(
            "CREATE TABLE IF NOT EXISTS users("
            "id INTEGER PRIMARY KEY, username TEXT NOT NULL UNIQUE, password_hash TEXT NOT NULL);");
        execute(
            "CREATE TABLE IF NOT EXISTS transactions("
            "id TEXT PRIMARY KEY, user_id INTEGER NOT NULL, type TEXT NOT NULL "
            "CHECK(type IN ('Income','Expense')), amount_minor INTEGER NOT NULL "
            "CHECK(amount_minor>0), "
            "category TEXT NOT NULL, note TEXT NOT NULL, date TEXT NOT NULL, "
            "FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE);");
        execute("CREATE INDEX IF NOT EXISTS transactions_user_date ON transactions(user_id,date);");
        execute(
            "CREATE TABLE IF NOT EXISTS budgets("
            "user_id INTEGER NOT NULL, category_key TEXT NOT NULL, category TEXT NOT NULL, "
            "limit_minor INTEGER NOT NULL CHECK(limit_minor>0), "
            "PRIMARY KEY(user_id,category_key), "
            "FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE);");
        execute(
            "CREATE TABLE IF NOT EXISTS legacy_imports("
            "username TEXT PRIMARY KEY, imported_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);");
        sqlite3_stmt* version = nullptr;
        if (sqlite3_prepare_v2(handle_, "SELECT version FROM schema_info LIMIT 1;", -1, &version,
                               nullptr) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(handle_));
        }
        const int version_result = sqlite3_step(version);
        const int schema_version =
            version_result == SQLITE_ROW ? sqlite3_column_int(version, 0) : 0;
        sqlite3_finalize(version);
        if (version_result != SQLITE_ROW || schema_version != 1) {
            throw std::runtime_error("Unsupported finance database schema version.");
        }
    } catch (...) {
        sqlite3_close(handle_);
        handle_ = nullptr;
        throw;
    }
}

Database::~Database() {
    if (handle_ != nullptr) {
        sqlite3_close(handle_);
    }
}

sqlite3* Database::handle() const {
    return handle_;
}
const std::filesystem::path& Database::path() const {
    return path_;
}

void Database::execute(const char* sql) const {
    char* message = nullptr;
    if (sqlite3_exec(handle_, sql, nullptr, nullptr, &message) != SQLITE_OK) {
        const std::string error = message == nullptr ? sqlite3_errmsg(handle_) : message;
        sqlite3_free(message);
        throw std::runtime_error("SQLite error: " + error);
    }
}

}  // namespace finance
