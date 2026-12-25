#pragma once

#include <cstdint>
#include <string>

namespace finance {
std::int64_t parse_money(const std::string& text);
std::string format_money(std::int64_t minor_units);
}  // namespace finance
