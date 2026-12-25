#include "finance/user_repository.hpp"
#include "finance/validation.hpp"

#include <sodium.h>
#include <sqlite3.h>

#include <array>
#include <stdexcept>

namespace finance {

namespace {

std::size_t password_length(const std::string& password) {
    return utf8_character_count(password);
}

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
    bool bind(const std::string& username) {
        return sqlite3_bind_text(statement_, 1, username.c_str(), -1, SQLITE_TRANSIENT) ==
               SQLITE_OK;
    }
    bool bind_password(const std::string& password) {
        return sqlite3_bind_text(statement_, 2, password.c_str(), -1, SQLITE_TRANSIENT) ==
               SQLITE_OK;
    }

   private:
    sqlite3* db_;
    sqlite3_stmt* statement_ = nullptr;
};

}  // namespace

UserRepository::UserRepository(std::filesystem::path path) : database_(std::move(path)) {
    if (sodium_init() < 0) {
        throw std::runtime_error("Could not initialize libsodium.");
    }
}

bool UserRepository::authenticate(const std::string& username, const std::string& password) const {
    Statement query(database_.handle(), "SELECT password_hash FROM users WHERE username=?1;");
    if (!query.bind(username)) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    const int result = sqlite3_step(query.get());
    if (result == SQLITE_DONE) {
        return false;
    }
    if (result != SQLITE_ROW) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    const auto* stored = sqlite3_column_text(query.get(), 0);
    return stored != nullptr && crypto_pwhash_str_verify(reinterpret_cast<const char*>(stored),
                                                         password.c_str(), password.size()) == 0;
}

bool UserRepository::register_user(const std::string& username, const std::string& password) {
    if (username.empty() || password_length(password) < 8) {
        return false;
    }
    std::array<char, crypto_pwhash_STRBYTES> hash{};
    if (crypto_pwhash_str(hash.data(), password.c_str(), password.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        throw std::runtime_error("Could not hash the password.");
    }
    Statement insert(database_.handle(),
                     "INSERT INTO users(username,password_hash) VALUES(?1,?2);");
    if (!insert.bind(username) || !insert.bind_password(hash.data())) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    const int result = sqlite3_step(insert.get());
    if (result == SQLITE_DONE) {
        return true;
    }
    if (sqlite3_errcode(database_.handle()) == SQLITE_CONSTRAINT) {
        return false;
    }
    throw std::runtime_error(sqlite3_errmsg(database_.handle()));
}

bool UserRepository::import_legacy_user(const std::string& username, const std::string& password) {
    if (username.empty()) {
        return false;
    }
    std::array<char, crypto_pwhash_STRBYTES> hash{};
    if (crypto_pwhash_str(hash.data(), password.c_str(), password.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        throw std::runtime_error("Could not hash the imported password.");
    }
    Statement insert(database_.handle(),
                     "INSERT OR IGNORE INTO users(username,password_hash) VALUES(?1,?2);");
    if (!insert.bind(username) || !insert.bind_password(hash.data())) {
        throw std::runtime_error(sqlite3_errmsg(database_.handle()));
    }
    return sqlite3_step(insert.get()) == SQLITE_DONE;
}

}  // namespace finance
