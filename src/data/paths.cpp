#include "finance/paths.hpp"

#include <cstdlib>
#include <stdexcept>

namespace finance {

std::filesystem::path user_data_directory() {
#ifdef _WIN32
    const char* base = std::getenv("APPDATA");
    if (base == nullptr || *base == '\0') {
        throw std::runtime_error("APPDATA is not set; cannot locate FinanceFlow data.");
    }
    const auto path = std::filesystem::path(base) / "FinanceFlow";
#else
    const char* xdg = std::getenv("XDG_DATA_HOME");
    const char* home = std::getenv("HOME");
    const auto path = (xdg != nullptr && *xdg != '\0') ? std::filesystem::path(xdg) / "FinanceFlow"
                      : (home != nullptr && *home != '\0')
                          ? std::filesystem::path(home) / ".local" / "share" / "FinanceFlow"
                          : throw std::runtime_error("HOME is not set; cannot locate data.");
#endif
    std::filesystem::create_directories(path);
    return path;
}

}  // namespace finance
