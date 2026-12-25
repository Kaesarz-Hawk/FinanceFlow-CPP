#pragma once

#include "finance/database.hpp"

#include <filesystem>
#include <string>

namespace finance {

class UserRepository {
   public:
    explicit UserRepository(std::filesystem::path path);
    bool authenticate(const std::string& username, const std::string& password) const;
    bool register_user(const std::string& username, const std::string& password);
    bool import_legacy_user(const std::string& username, const std::string& password);

   private:
    Database database_;
};

}  // namespace finance
