#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace finance {

struct ImportReport {
    bool imported = false;
    bool shared_file = false;
    std::size_t transactions_imported = 0;
    std::size_t budgets_imported = 0;
    std::size_t malformed_lines = 0;
    bool scientific_amounts_seen = false;
    std::vector<std::string> warnings;
};

class LegacyImporter {
public:
    explicit LegacyImporter(std::filesystem::path database_directory = {});
    ImportReport import_account(const std::filesystem::path& legacy_directory,
                                const std::string& username,
                                bool confirm_shared_file = false);
private:
    std::filesystem::path database_directory_;
};

}
