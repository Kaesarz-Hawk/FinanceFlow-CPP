#pragma once

#include <string>

namespace finance {
bool is_valid_date(const std::string& date);
std::string current_date();
std::string current_month();
}  // namespace finance
