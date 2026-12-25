#pragma once

#include <filesystem>
#include <string>

namespace finance {

class UserRepository {
public:
    explicit UserRepository(std::filesystem::path path);
    bool authenticate(const std::string& username, const std::string& password) const;
    bool register_user(const std::string& username, const std::string& password);

private:
    std::filesystem::path path_;
};

}
