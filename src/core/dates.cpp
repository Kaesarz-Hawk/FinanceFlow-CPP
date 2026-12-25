#include "finance/dates.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace finance {

bool is_valid_date(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t index = 0; index < date.size(); ++index) {
        if (index != 4 && index != 7 && (date[index] < '0' || date[index] > '9')) {
            return false;
        }
    }
    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int lengths[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return day >= 1 && day <= lengths[month - 1];
}

std::string current_date() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    char buffer[11]{};
    if (local != nullptr) {
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    }
    return buffer;
}

std::string current_month() {
    return current_date().substr(0, 7);
}

}  // namespace finance
