#pragma once

#include <sqlite3.h>

#include <filesystem>
#include <string>

namespace finance {

class Database {
   public:
    explicit Database(std::filesystem::path path = {});
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    sqlite3* handle() const;
    const std::filesystem::path& path() const;
    void execute(const char* sql) const;

   private:
    std::filesystem::path path_;
    sqlite3* handle_ = nullptr;
};

}  // namespace finance
